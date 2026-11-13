# ProgramSemanticModelMegaInterproceduralRecovery

Composed whole-program fixture: two discriminator-based object families and two untagged standalone types, guarded subtype fields, nested object pointers, an affine array, a fifth Win64 stack argument, a packed XMM round trip, exact and adjusted guarded caller relays, and a bounded three-function recursive call component. The source sketches are independent oracles; the analyzer receives only Low P-code, ABI effects, and Graph service inputs.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `program-semantic-model-mega-fixture-v1` |
| Global DFG target epoch | 18 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 18 / 136 / 215 |
| Symbolic implicit-entry ports | 7 |
| Memory accesses / transparent queries | 30 / 4 |
| Current memory-state facts | 0 |
| Call input / return queries | 20 / 8 |
| Relations / fields / type uses / frontiers | 439 / 74 / 374 / 16 |
| Source instructions / exact encodings / observed bytes | 32 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `psm_unknown_guard_caller` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `psm_stack_pointer_callee` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `psm_shared_object_relay` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `psm_vehicle_relay_guarded_caller` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `psm_recursive_A` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `psm_shared_device_reader` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `psm_adjusted_object_relay` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `psm_recursive_C` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `psm_weapon_guarded_caller` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `psm_ped_guarded_caller` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `psm_stack_pointer_caller` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `psm_ped_adjusted_relay_caller` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `psm_shared_object_reader` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `psm_recursive_B` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `psm_packed_lane_transform` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `psm_standalone_configuration` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `psm_vehicle_guarded_caller` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `psm_tool_guarded_caller` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `psm_unknown_guard_caller` at `ram:0x919000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `psm_stack_pointer_callee` at `ram:0x913000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | psm-mega-fixture-win64-v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: none; volatile: none; register writes: none |
| `psm_shared_object_relay` at `ram:0x91a000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `psm_vehicle_relay_guarded_caller` at `ram:0x91c000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `psm_recursive_A` at `ram:0x915000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `psm_shared_device_reader` at `ram:0x921000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `psm_adjusted_object_relay` at `ram:0x91b000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `psm_recursive_C` at `ram:0x917000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `psm_weapon_guarded_caller` at `ram:0x922000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `psm_ped_guarded_caller` at `ram:0x912000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `psm_stack_pointer_caller` at `ram:0x914000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | psm-mega-fixture-win64-v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: none; volatile: none; register writes: none |
| `psm_ped_adjusted_relay_caller` at `ram:0x91d000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `psm_shared_object_reader` at `ram:0x910000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `psm_recursive_B` at `ram:0x916000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `psm_packed_lane_transform` at `ram:0x918000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `psm_standalone_configuration` at `ram:0x924000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `psm_vehicle_guarded_caller` at `ram:0x911000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `psm_tool_guarded_caller` at `ram:0x923000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function psm_shared_object_reader

Entry: `ram:0x910000`; graph revision: 1; operations: 15; values: 25.

### Independent source-model oracle

```c
struct MegaNested { unsigned int value_0x20; };
struct MegaEmbedded { unsigned int value_0x08; };
struct MegaEntity { unsigned int kind_0x08; MegaNested *nested_0x10; MegaEmbedded embedded_0x30; unsigned long long direct_0x18; unsigned int samples_0x40[8]; };
struct MegaVehicle : MegaEntity { unsigned long long vehicle_value_0x50; };
struct MegaPed : MegaEntity { unsigned int ped_value_0x58; };
unsigned long long inspect(MegaEntity *p, unsigned int i) {
    return p->direct_0x18 + p->nested_0x10->value_0x20 + p->embedded_0x30.value_0x08 + p->samples_0x40[i];
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x910000 | 0 | INT_ADD | unique:0x910140:8 | register:0x8:8, const:0x18:8 |
| ram:0x910000 | 1 | LOAD | unique:0x910148:8 | const:0x1:8, unique:0x910140:8 |
| ram:0x910000 | 2 | INT_ADD | unique:0x910100:8 | register:0x8:8, const:0x10:8 |
| ram:0x910000 | 3 | LOAD | unique:0x910108:8 | const:0x1:8, unique:0x910100:8 |
| ram:0x910000 | 4 | INT_ADD | unique:0x910110:8 | unique:0x910108:8, const:0x20:8 |
| ram:0x910000 | 5 | LOAD | unique:0x910118:4 | const:0x1:8, unique:0x910110:8 |
| ram:0x910000 | 6 | INT_ADD | unique:0x910120:8 | register:0x8:8, const:0x40:8 |
| ram:0x910000 | 7 | INT_MULT | unique:0x910128:8 | register:0x10:4, const:0x4:8 |
| ram:0x910000 | 8 | INT_ADD | unique:0x910130:8 | unique:0x910120:8, unique:0x910128:8 |
| ram:0x910000 | 9 | LOAD | unique:0x910138:4 | const:0x1:8, unique:0x910130:8 |
| ram:0x910000 | 10 | INT_ADD | unique:0x910150:8 | register:0x8:8, const:0x30:8 |
| ram:0x910000 | 11 | INT_ADD | unique:0x910158:8 | unique:0x910150:8, const:0x8:8 |
| ram:0x910000 | 12 | LOAD | unique:0x910160:4 | const:0x1:8, unique:0x910158:8 |
| ram:0x910000 | 13 | COPY | register:0x0:8 | unique:0x910148:8 |
| ram:0x910000 | 14 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 24 | no |
| 2 | 4 | 8 bytes | read | 16 | no |
| 3 | 6 | 4 bytes | read | 32 | no |
| 4 | 10 | 4 bytes | read | unknown | no |
| 5 | 13 | 4 bytes | read | 56 | no |

## Function psm_shared_object_relay

Entry: `ram:0x91a000`; graph revision: 2; operations: 3; values: 4.

### Independent source-model oracle

```c
unsigned long long relay(MegaEntity *p, unsigned int i) {
    return inspect(p, i);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x91a000 | 0 | COPY | unique:0x91a100:8 | register:0x8:8 |
| ram:0x91a000 | 1 | CALL | - | const:0x910000:8 |
| ram:0x91a000 | 2 | RETURN | - | const:0x0:8 |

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

## Function psm_adjusted_object_relay

Entry: `ram:0x91b000`; graph revision: 3; operations: 4; values: 6.

### Independent source-model oracle

```c
unsigned long long adjusted_relay(MegaEntity *p, unsigned int i) {
    return inspect((unsigned char *)p + 0x10, i);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x91b000 | 0 | INT_ADD | unique:0x91b100:8 | register:0x8:8, const:0x10:8 |
| ram:0x91b000 | 1 | COPY | register:0x8:8 | unique:0x91b100:8 |
| ram:0x91b000 | 2 | CALL | - | const:0x910000:8 |
| ram:0x91b000 | 3 | RETURN | - | const:0x0:8 |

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

## Function psm_vehicle_guarded_caller

Entry: `ram:0x911000`; graph revision: 4; operations: 10; values: 15.

### Independent source-model oracle

```c
void vehicle_path(MegaEntity *p, unsigned int i) {
    if (p->kind_0x08 == 1) { inspect(p, i); use(p->vehicle_value_0x50); }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x911000 | 0 | INT_ADD | unique:0x911100:8 | register:0x8:8, const:0x8:8 |
| ram:0x911000 | 1 | LOAD | unique:0x911108:4 | const:0x1:8, unique:0x911100:8 |
| ram:0x911000 | 2 | INT_EQUAL | unique:0x911110:1 | unique:0x911108:4, const:0x1:4 |
| ram:0x911000 | 3 | CBRANCH | - | const:0x911002:8, unique:0x911110:1 |
| ram:0x911001 | 0 | RETURN | - | const:0x0:8 |
| ram:0x911002 | 0 | CALL | - | const:0x910000:8 |
| ram:0x911002 | 1 | INT_ADD | unique:0x911118:8 | register:0x8:8, const:0x50:8 |
| ram:0x911002 | 2 | LOAD | unique:0x911120:8 | const:0x1:8, unique:0x911118:8 |
| ram:0x911002 | 3 | INT_ADD | unique:0x911128:8 | unique:0x911120:8, const:0x1:8 |
| ram:0x911002 | 4 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F3([function entry])
  B_F3_1["block 1"]
  B_F3_2["block 2"]
  B_F3_3["block 3"]
  ENTRY_F3 -->|entry e1| B_F3_1
  B_F3_1 -->|e2 / guarded| B_F3_3
  B_F3_1 -->|e3 / guarded| B_F3_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v3[unique:9507080:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v3[unique:9507080:4] != const:1:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 8 | 8 bytes | read | 80 | yes |

## Function psm_ped_guarded_caller

Entry: `ram:0x912000`; graph revision: 5; operations: 10; values: 16.

### Independent source-model oracle

```c
void pedestrian_path(MegaEntity *p, unsigned int i) {
    if (p->kind_0x08 == 2) { inspect(p, i); use(p->ped_value_0x58); }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x912000 | 0 | INT_ADD | unique:0x912100:8 | register:0x8:8, const:0x8:8 |
| ram:0x912000 | 1 | LOAD | unique:0x912108:4 | const:0x1:8, unique:0x912100:8 |
| ram:0x912000 | 2 | INT_EQUAL | unique:0x912110:1 | unique:0x912108:4, const:0x2:4 |
| ram:0x912000 | 3 | CBRANCH | - | const:0x912002:8, unique:0x912110:1 |
| ram:0x912001 | 0 | RETURN | - | const:0x0:8 |
| ram:0x912002 | 0 | CALL | - | const:0x910000:8 |
| ram:0x912002 | 1 | INT_ADD | unique:0x912118:8 | register:0x8:8, const:0x58:8 |
| ram:0x912002 | 2 | LOAD | unique:0x912120:4 | const:0x1:8, unique:0x912118:8 |
| ram:0x912002 | 3 | INT_ADD | unique:0x912128:4 | unique:0x912120:4, const:0x1:4 |
| ram:0x912002 | 4 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F4([function entry])
  B_F4_1["block 1"]
  B_F4_2["block 2"]
  B_F4_3["block 3"]
  ENTRY_F4 -->|entry e1| B_F4_1
  B_F4_1 -->|e2 / guarded| B_F4_3
  B_F4_1 -->|e3 / guarded| B_F4_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v3[unique:9511176:4] == const:2:4` | no |
| 3 | 1 | 2 | `value:v3[unique:9511176:4] != const:2:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 8 | 4 bytes | read | 88 | yes |

## Function psm_unknown_guard_caller

Entry: `ram:0x919000`; graph revision: 6; operations: 3; values: 4.

### Independent source-model oracle

```c
void unrefined_path(MegaEntity *p, unsigned int i) {
    inspect(p, i); // No discriminator is established at this callsite.
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x919000 | 0 | COPY | unique:0x919100:8 | register:0x8:8 |
| ram:0x919000 | 1 | CALL | - | const:0x910000:8 |
| ram:0x919000 | 2 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F5([function entry])
  B_F5_1["block 1"]
  ENTRY_F5 -->|entry e1| B_F5_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Function psm_vehicle_relay_guarded_caller

Entry: `ram:0x91c000`; graph revision: 7; operations: 10; values: 15.

### Independent source-model oracle

```c
void vehicle_relay_path(MegaEntity *p, unsigned int i) {
    if (p->kind_0x08 == 1) { relay(p, i); use(p->vehicle_value_0x50); }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x91c000 | 0 | INT_ADD | unique:0x91c100:8 | register:0x8:8, const:0x8:8 |
| ram:0x91c000 | 1 | LOAD | unique:0x91c108:4 | const:0x1:8, unique:0x91c100:8 |
| ram:0x91c000 | 2 | INT_EQUAL | unique:0x91c110:1 | unique:0x91c108:4, const:0x1:4 |
| ram:0x91c000 | 3 | CBRANCH | - | const:0x91c002:8, unique:0x91c110:1 |
| ram:0x91c001 | 0 | RETURN | - | const:0x0:8 |
| ram:0x91c002 | 0 | CALL | - | const:0x91a000:8 |
| ram:0x91c002 | 1 | INT_ADD | unique:0x91c118:8 | register:0x8:8, const:0x50:8 |
| ram:0x91c002 | 2 | LOAD | unique:0x91c120:8 | const:0x1:8, unique:0x91c118:8 |
| ram:0x91c002 | 3 | INT_ADD | unique:0x91c128:8 | unique:0x91c120:8, const:0x1:8 |
| ram:0x91c002 | 4 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F6([function entry])
  B_F6_1["block 1"]
  B_F6_2["block 2"]
  B_F6_3["block 3"]
  ENTRY_F6 -->|entry e1| B_F6_1
  B_F6_1 -->|e2 / guarded| B_F6_3
  B_F6_1 -->|e3 / guarded| B_F6_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v3[unique:9552136:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v3[unique:9552136:4] != const:1:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 8 | 8 bytes | read | 80 | yes |

## Function psm_ped_adjusted_relay_caller

Entry: `ram:0x91d000`; graph revision: 8; operations: 10; values: 16.

### Independent source-model oracle

```c
void adjusted_ped_path(MegaEntity *p, unsigned int i) {
    if (p->kind_0x08 == 2) { adjusted_relay(p, i); use(p->ped_value_0x58); }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x91d000 | 0 | INT_ADD | unique:0x91d100:8 | register:0x8:8, const:0x8:8 |
| ram:0x91d000 | 1 | LOAD | unique:0x91d108:4 | const:0x1:8, unique:0x91d100:8 |
| ram:0x91d000 | 2 | INT_EQUAL | unique:0x91d110:1 | unique:0x91d108:4, const:0x2:4 |
| ram:0x91d000 | 3 | CBRANCH | - | const:0x91d002:8, unique:0x91d110:1 |
| ram:0x91d001 | 0 | RETURN | - | const:0x0:8 |
| ram:0x91d002 | 0 | CALL | - | const:0x91b000:8 |
| ram:0x91d002 | 1 | INT_ADD | unique:0x91d118:8 | register:0x8:8, const:0x58:8 |
| ram:0x91d002 | 2 | LOAD | unique:0x91d120:4 | const:0x1:8, unique:0x91d118:8 |
| ram:0x91d002 | 3 | INT_ADD | unique:0x91d128:4 | unique:0x91d120:4, const:0x1:4 |
| ram:0x91d002 | 4 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F7([function entry])
  B_F7_1["block 1"]
  B_F7_2["block 2"]
  B_F7_3["block 3"]
  ENTRY_F7 -->|entry e1| B_F7_1
  B_F7_1 -->|e2 / guarded| B_F7_3
  B_F7_1 -->|e3 / guarded| B_F7_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v3[unique:9556232:4] == const:2:4` | no |
| 3 | 1 | 2 | `value:v3[unique:9556232:4] != const:2:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 8 | 4 bytes | read | 88 | yes |

## Function psm_shared_device_reader

Entry: `ram:0x921000`; graph revision: 9; operations: 8; values: 13.

### Independent source-model oracle

```c
struct MegaNested { unsigned int value_0x20; };
struct MegaDevice { unsigned int type_0x08; unsigned int reserved_0c; MegaNested *nested_0x10; unsigned long long common_value_0x18; };
struct MegaWeapon : MegaDevice { unsigned long long ammo_0x20; };
struct MegaTool : MegaDevice { float charge_0x24; };
unsigned long long inspect_device(MegaDevice *p) { return p->common_value_0x18; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x921000 | 0 | INT_ADD | unique:0x921100:8 | register:0x8:8, const:0x10:8 |
| ram:0x921000 | 1 | LOAD | unique:0x921108:8 | const:0x1:8, unique:0x921100:8 |
| ram:0x921000 | 2 | INT_ADD | unique:0x921110:8 | unique:0x921108:8, const:0x20:8 |
| ram:0x921000 | 3 | LOAD | unique:0x921118:4 | const:0x1:8, unique:0x921110:8 |
| ram:0x921000 | 4 | INT_ADD | unique:0x921120:8 | register:0x8:8, const:0x18:8 |
| ram:0x921000 | 5 | LOAD | unique:0x921128:8 | const:0x1:8, unique:0x921120:8 |
| ram:0x921000 | 6 | COPY | register:0x0:8 | unique:0x921128:8 |
| ram:0x921000 | 7 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F8([function entry])
  B_F8_1["block 1"]
  ENTRY_F8 -->|entry e1| B_F8_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 8 bytes | read | 16 | no |
| 2 | 4 | 4 bytes | read | 32 | no |
| 3 | 6 | 8 bytes | read | 24 | no |

## Function psm_weapon_guarded_caller

Entry: `ram:0x922000`; graph revision: 10; operations: 10; values: 15.

### Independent source-model oracle

```c
void weapon_path(MegaDevice *p) {
    if (p->type_0x08 == 3) { inspect_device(p); use(p->ammo_0x20); }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x922000 | 0 | INT_ADD | unique:0x922100:8 | register:0x8:8, const:0x8:8 |
| ram:0x922000 | 1 | LOAD | unique:0x922108:4 | const:0x1:8, unique:0x922100:8 |
| ram:0x922000 | 2 | INT_EQUAL | unique:0x922110:1 | unique:0x922108:4, const:0x3:4 |
| ram:0x922000 | 3 | CBRANCH | - | const:0x922002:8, unique:0x922110:1 |
| ram:0x922001 | 0 | RETURN | - | const:0x0:8 |
| ram:0x922002 | 0 | CALL | - | const:0x921000:8 |
| ram:0x922002 | 1 | INT_ADD | unique:0x922118:8 | register:0x8:8, const:0x20:8 |
| ram:0x922002 | 2 | LOAD | unique:0x922120:8 | const:0x1:8, unique:0x922118:8 |
| ram:0x922002 | 3 | INT_ADD | unique:0x922128:8 | unique:0x922120:8, const:0x1:8 |
| ram:0x922002 | 4 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F9([function entry])
  B_F9_1["block 1"]
  B_F9_2["block 2"]
  B_F9_3["block 3"]
  ENTRY_F9 -->|entry e1| B_F9_1
  B_F9_1 -->|e2 / guarded| B_F9_3
  B_F9_1 -->|e3 / guarded| B_F9_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v3[unique:9576712:4] == const:3:4` | no |
| 3 | 1 | 2 | `value:v3[unique:9576712:4] != const:3:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 8 | 8 bytes | read | 32 | yes |

## Function psm_tool_guarded_caller

Entry: `ram:0x923000`; graph revision: 11; operations: 10; values: 16.

### Independent source-model oracle

```c
void tool_path(MegaDevice *p) {
    if (p->type_0x08 == 4) { inspect_device(p); use(p->charge_0x24 + 1.0f); }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x923000 | 0 | INT_ADD | unique:0x923100:8 | register:0x8:8, const:0x8:8 |
| ram:0x923000 | 1 | LOAD | unique:0x923108:4 | const:0x1:8, unique:0x923100:8 |
| ram:0x923000 | 2 | INT_EQUAL | unique:0x923110:1 | unique:0x923108:4, const:0x4:4 |
| ram:0x923000 | 3 | CBRANCH | - | const:0x923002:8, unique:0x923110:1 |
| ram:0x923001 | 0 | RETURN | - | const:0x0:8 |
| ram:0x923002 | 0 | CALL | - | const:0x921000:8 |
| ram:0x923002 | 1 | INT_ADD | unique:0x923118:8 | register:0x8:8, const:0x24:8 |
| ram:0x923002 | 2 | LOAD | unique:0x923120:4 | const:0x1:8, unique:0x923118:8 |
| ram:0x923002 | 3 | FLOAT_ADD | unique:0x923128:4 | unique:0x923120:4, const:0x3f800000:4 |
| ram:0x923002 | 4 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F10([function entry])
  B_F10_1["block 1"]
  B_F10_2["block 2"]
  B_F10_3["block 3"]
  ENTRY_F10 -->|entry e1| B_F10_1
  B_F10_1 -->|e2 / guarded| B_F10_3
  B_F10_1 -->|e3 / guarded| B_F10_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v3[unique:9580808:4] == const:4:4` | no |
| 3 | 1 | 2 | `value:v3[unique:9580808:4] != const:4:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 8 | 4 bytes | read | 36 | yes |

## Function psm_standalone_configuration

Entry: `ram:0x924000`; graph revision: 12; operations: 5; values: 8.

### Independent source-model oracle

```c
struct MegaConfiguration { unsigned int enabled_0x00; unsigned int reserved_04; unsigned long long mask_0x08; };
void configure(MegaConfiguration *p, unsigned long long mask) {
    read(p->enabled_0x00); p->mask_0x08 = mask;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x924000 | 0 | INT_ADD | unique:0x924100:8 | register:0x8:8, const:0x0:8 |
| ram:0x924000 | 1 | LOAD | unique:0x924108:4 | const:0x1:8, unique:0x924100:8 |
| ram:0x924000 | 2 | INT_ADD | unique:0x924110:8 | register:0x8:8, const:0x8:8 |
| ram:0x924000 | 3 | STORE | - | const:0x1:8, unique:0x924110:8, register:0x10:8 |
| ram:0x924000 | 4 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F11([function entry])
  B_F11_1["block 1"]
  ENTRY_F11 -->|entry e1| B_F11_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 0 | no |
| 2 | 4 | 8 bytes | write | 8 | no |

## Function psm_stack_pointer_callee

Entry: `ram:0x913000`; graph revision: 13; operations: 6; values: 10.

### Independent source-model oracle

```c
struct MegaPayload { unsigned char reserved[0x30]; unsigned long long value_0x30; };
unsigned long long inspect_fifth(void *, void *, void *, void *, MegaPayload *p) {
    return p->value_0x30;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x913000 | 0 | INT_ADD | unique:0x913100:8 | register:0x20:8, const:0x28:8 |
| ram:0x913000 | 1 | LOAD | unique:0x913108:8 | const:0x1:8, unique:0x913100:8 |
| ram:0x913000 | 2 | INT_ADD | unique:0x913110:8 | unique:0x913108:8, const:0x30:8 |
| ram:0x913000 | 3 | LOAD | unique:0x913118:8 | const:0x1:8, unique:0x913110:8 |
| ram:0x913000 | 4 | COPY | register:0x0:8 | unique:0x913118:8 |
| ram:0x913000 | 5 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F12([function entry])
  B_F12_1["block 1"]
  ENTRY_F12 -->|entry e1| B_F12_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 8 bytes | read | 40 | no |
| 2 | 4 | 8 bytes | read | 48 | no |

## Function psm_stack_pointer_caller

Entry: `ram:0x914000`; graph revision: 14; operations: 5; values: 8.

### Independent source-model oracle

```c
void pass_fifth(MegaPayload *p) {
    inspect_fifth(nullptr, nullptr, nullptr, nullptr, p);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x914000 | 0 | COPY | unique:0x914108:8 | const:0x920000:8 |
| ram:0x914000 | 1 | INT_ADD | unique:0x914100:8 | register:0x20:8, const:0x20:8 |
| ram:0x914000 | 2 | STORE | - | const:0x1:8, unique:0x914100:8, unique:0x914108:8 |
| ram:0x914000 | 3 | CALL | - | const:0x913000:8 |
| ram:0x914000 | 4 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F13([function entry])
  B_F13_1["block 1"]
  ENTRY_F13 -->|entry e1| B_F13_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 8 bytes | write | 32 | no |

## Function psm_recursive_A

Entry: `ram:0x915000`; graph revision: 15; operations: 8; values: 11.

### Independent source-model oracle

```c
unsigned long long recurse(MegaEntity *p) {
    return recurse_next(p);
} // The A -> B -> C -> A machine call component has an explicit stop edge in A.
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x915000 | 0 | INT_ADD | unique:0x915100:8 | register:0x8:8, const:0x8:8 |
| ram:0x915000 | 1 | LOAD | unique:0x915108:4 | const:0x1:8, unique:0x915100:8 |
| ram:0x915000 | 2 | INT_EQUAL | unique:0x915110:1 | unique:0x915108:4, const:0x0:4 |
| ram:0x915000 | 3 | CBRANCH | - | const:0x915002:8, unique:0x915110:1 |
| ram:0x915001 | 0 | CALL | - | const:0x916000:8 |
| ram:0x915001 | 1 | RETURN | - | const:0x0:8 |
| ram:0x915002 | 0 | COPY | register:0x0:8 | const:0x0:8 |
| ram:0x915002 | 1 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F14([function entry])
  B_F14_1["block 1"]
  B_F14_2["block 2"]
  B_F14_3["block 3"]
  ENTRY_F14 -->|entry e1| B_F14_1
  B_F14_1 -->|e2 / guarded| B_F14_3
  B_F14_1 -->|e3 / guarded| B_F14_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:9523464:4] == const:0:4` | no |
| 3 | 1 | 2 | `value:v2[unique:9523464:4] != const:0:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |

## Function psm_recursive_B

Entry: `ram:0x916000`; graph revision: 16; operations: 5; values: 9.

### Independent source-model oracle

```c
unsigned long long recurse(MegaEntity *p) {
    return recurse_next(p);
} // The A -> B -> C -> A machine call component has an explicit stop edge in A.
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x916000 | 0 | INT_ADD | unique:0x916100:8 | register:0x8:8, const:0x18:8 |
| ram:0x916000 | 1 | LOAD | unique:0x916108:4 | const:0x1:8, unique:0x916100:8 |
| ram:0x916000 | 2 | CALL | - | const:0x917000:8 |
| ram:0x916000 | 3 | COPY | unique:0x916110:8 | register:0x0:8 |
| ram:0x916000 | 4 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F15([function entry])
  B_F15_1["block 1"]
  ENTRY_F15 -->|entry e1| B_F15_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 24 | no |

## Function psm_recursive_C

Entry: `ram:0x917000`; graph revision: 17; operations: 5; values: 9.

### Independent source-model oracle

```c
unsigned long long recurse(MegaEntity *p) {
    return recurse_next(p);
} // The A -> B -> C -> A machine call component has an explicit stop edge in A.
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x917000 | 0 | INT_ADD | unique:0x917100:8 | register:0x8:8, const:0x20:8 |
| ram:0x917000 | 1 | LOAD | unique:0x917108:4 | const:0x1:8, unique:0x917100:8 |
| ram:0x917000 | 2 | CALL | - | const:0x915000:8 |
| ram:0x917000 | 3 | COPY | unique:0x917110:8 | register:0x0:8 |
| ram:0x917000 | 4 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F16([function entry])
  B_F16_1["block 1"]
  ENTRY_F16 -->|entry e1| B_F16_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 32 | no |

## Function psm_packed_lane_transform

Entry: `ram:0x918000`; graph revision: 18; operations: 9; values: 15.

### Independent source-model oracle

```c
struct MegaVector { float lane_0; float lane_1; float lane_2; float lane_3; };
void transform(MegaVector *p) {
    MegaVector value = load_16_bytes(p + 0x60);
    value.lane_1 *= 2.0f;
    store_16_bytes(p + 0x70, value);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x918000 | 0 | INT_ADD | unique:0x918100:8 | register:0x8:8, const:0x60:8 |
| ram:0x918000 | 1 | LOAD | register:0x100:16 | const:0x1:8, unique:0x918100:8 |
| ram:0x918000 | 2 | SUBPIECE | unique:0x918110:4 | register:0x100:16, const:0x4:4 |
| ram:0x918000 | 3 | FLOAT_MULT | unique:0x918114:4 | unique:0x918110:4, const:0x40000000:4 |
| ram:0x918000 | 4 | INSERT | register:0x108:16 | register:0x100:16, unique:0x918114:4, const:0x20:4, const:0x20:4 |
| ram:0x918000 | 5 | INT_ADD | unique:0x918120:8 | register:0x8:8, const:0x70:8 |
| ram:0x918000 | 6 | STORE | - | const:0x1:8, unique:0x918120:8, register:0x108:16 |
| ram:0x918000 | 7 | COPY | register:0x0:4 | unique:0x918114:4 |
| ram:0x918000 | 8 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F17([function entry])
  B_F17_1["block 1"]
  ENTRY_F17 -->|entry e1| B_F17_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 16 bytes | read | 96 | no |
| 2 | 7 | 16 bytes | write | 112 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O3 (F0/V1), O4 (F0/V2) |
| 1 | O16 (F1/V4), O17 (F1/V5) |
| 2 | O26 (F2/V1), O27 (F2/V2) |
| 3 | O66 (F4/V4), O73 (F4/V11) |
| 4 | O87 (F5/V6), O88 (F5/V7) |
| 5 | O99 (F6/V1), O100 (F6/V2) |
| 6 | O110 (F7/V1), O113 (F7/V4) |
| 7 | O175 (F10/V1), O177 (F10/V3) |
| 8 | O225 (F12/V2), O237 (F12/V14) |
| 9 | O254 (F13/V1), O257 (F13/V4) |
| 10 | O275 (F14/V4), O278 (F14/V7) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O3, O4 | `copy.same-width.bits.v1` |
| 1 | O16, O17 | `copy.same-width.bits.v1` |
| 2 | O26, O27 | `copy.same-width.bits.v1` |
| 3 | O45, O46 | `integer.constant.quantity_update.v1` |
| 4 | O66, O73 | `copy.same-width.bits.v1` |
| 5 | O87, O88 | `copy.same-width.bits.v1` |
| 6 | O99, O100 | `copy.same-width.bits.v1` |
| 7 | O110, O113 | `copy.same-width.bits.v1` |
| 8 | O134, O135 | `integer.constant.quantity_update.v1` |
| 9 | O159, O160 | `integer.constant.quantity_update.v1` |
| 10 | O175, O177 | `copy.same-width.bits.v1` |
| 11 | O198, O199 | `integer.constant.quantity_update.v1` |
| 12 | O225, O237 | `copy.same-width.bits.v1` |
| 13 | O254, O257 | `copy.same-width.bits.v1` |
| 14 | O275, O278 | `copy.same-width.bits.v1` |
| 15 | O315, O316 | `integer.constant.quantity_update.v1` |
| 16 | O340, O341 | `float.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 48 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G1 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C13: true)<br/>data pointer (unspecified width, must, C13: true) | `value:v3[unique:9552136:4] == const:1:4` | may | prior row #48 / original machine field #16 / source guard context C13 `true` via call O6 / actual O8 / delta 0 |
| G1 | 24 | 8 bytes | whole access |  | read | unknown (no typed use) | `value:v3[unique:9552136:4] == const:1:4` | may | prior row #43 / original machine field #15 / source guard context C13 `true` via call O6 / actual O8 / delta 0 |
| G1 | 56 | 4 bytes | whole access |  | read | unknown (no typed use) | `value:v3[unique:9552136:4] == const:1:4` | may | prior row #58 / original machine field #19 / source guard context C13 `true` via call O6 / actual O8 / delta 0 |
| G1 | 64 | 4 bytes | whole access | O353 * 4 | read | unknown (no typed use) | `value:v3[unique:9552136:4] == const:1:4` | may | prior row #53 / original machine field #18 / source guard context C13 `true` via call O6 / actual O8 / delta 0 |
| G2 | 80 | 8 bytes | whole access |  | read | integer (64 bits, must) | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | machine observation |
| G3 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G3 | 24 | 4 bytes | whole access |  | read | unknown (no typed use) | `value:v2[unique:9523464:4] != const:0:4` | may | prior row #20 / original machine field #20 / source guard context C14 `true` via call O5 / actual O5 / delta 0 |
| G3 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `value:v2[unique:9523464:4] != const:0:4` | may | prior row #41 / original machine field #7 / source guard context C5 `true` via call O5 / actual O5 / delta 0 |
| G4 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C4: true)<br/>data pointer (unspecified width, must, C4: true) | `true` | must | machine observation |
| G4 | 24 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G5 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G6 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | may | prior row #3 / original machine field #3 / source guard context C3 `true` via call O3 / actual O5 / delta 0 |
| G6 | 24 | 4 bytes | whole access |  | read | unknown (no typed use) | `value:v2[unique:9523464:4] != const:0:4` | may | prior row #62 / original machine field #20 / source guard context C14 `true` via call O3 / actual O5 / delta 0 |
| G6 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G7 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G7 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C4: true)<br/>data pointer (unspecified width, must, C4: true) | `value:v3[unique:9576712:4] == const:3:4` | may | prior row #4 / original machine field #4 / source guard context C4 `true` via call O6 / actual O8 / delta 0 |
| G7 | 24 | 8 bytes | whole access |  | read | unknown (no typed use) | `value:v3[unique:9576712:4] == const:3:4` | may | prior row #6 / original machine field #6 / source guard context C4 `true` via call O6 / actual O8 / delta 0 |
| G8 | 32 | 8 bytes | whole access |  | read | integer (64 bits, must) | `(true && value:v3[unique:slot1:4] == const:3:4)` | must | machine observation |
| G9 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G9 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C13: true)<br/>data pointer (unspecified width, must, C13: true) | `value:v3[unique:9511176:4] == const:2:4` | may | prior row #16 / original machine field #16 / source guard context C13 `true` via call O6 / actual O8 / delta 0 |
| G9 | 24 | 8 bytes | whole access |  | read | unknown (no typed use) | `value:v3[unique:9511176:4] == const:2:4` | may | prior row #15 / original machine field #15 / source guard context C13 `true` via call O6 / actual O8 / delta 0 |
| G9 | 56 | 4 bytes | whole access |  | read | unknown (no typed use) | `value:v3[unique:9511176:4] == const:2:4` | may | prior row #19 / original machine field #19 / source guard context C13 `true` via call O6 / actual O8 / delta 0 |
| G9 | 64 | 4 bytes | whole access | O355 * 4 | read | unknown (no typed use) | `value:v3[unique:9511176:4] == const:2:4` | may | prior row #18 / original machine field #18 / source guard context C13 `true` via call O6 / actual O8 / delta 0 |
| G10 | 88 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(true && value:v3[unique:slot1:4] == const:2:4)` | must | machine observation |
| G11 | 32 | 8 bytes | whole access |  | write | data pointer (64 bits, must, C30: callsite(psm-function-sha256-v1-7ac855b7f546f646ccebd3cdf78734155ff1abcaf7b5d523b9cf01ee214966d5,op=4) && (true)) | `true` | must | machine observation |
| G12 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G12 | 32 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C13: true)<br/>data pointer (unspecified width, must, C13: true) | `value:v3[unique:9556232:4] == const:2:4` | may | prior row #49 / original machine field #16 / source guard context C13 `true` via call O6 / actual O8 / delta 0 |
| G12 | 40 | 8 bytes | whole access |  | read | unknown (no typed use) | `value:v3[unique:9556232:4] == const:2:4` | may | prior row #44 / original machine field #15 / source guard context C13 `true` via call O6 / actual O8 / delta 0 |
| G12 | 72 | 4 bytes | whole access |  | read | unknown (no typed use) | `value:v3[unique:9556232:4] == const:2:4` | may | prior row #59 / original machine field #19 / source guard context C13 `true` via call O6 / actual O8 / delta 0 |
| G12 | 80 | 4 bytes | whole access | O356 * 4 | read | unknown (no typed use) | `value:v3[unique:9556232:4] == const:2:4` | may | prior row #54 / original machine field #18 / source guard context C13 `true` via call O6 / actual O8 / delta 0 |
| G13 | 88 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(true && value:v3[unique:slot1:4] == const:2:4)` | must | machine observation |
| G14 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C13: true)<br/>data pointer (unspecified width, must, C13: true) | `true` | must | machine observation |
| G14 | 24 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G14 | 56 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G14 | 64 | 4 bytes | whole access | O244 * 4 | read | unknown (no typed use) | `true` | must | machine observation |
| G15 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G16 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | may | prior row #36 / original machine field #3 / source guard context C3 `true` via call O3 / actual O5 / delta 0 |
| G16 | 24 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G16 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #7 / original machine field #7 / source guard context C5 `true` via call O3 / actual O5 / delta 0 |
| G17 | 96 | 16 bytes | whole access |  | read | floating point (subject bits [32,64), 32 bits, must) | `true` | must | machine observation |
| G17 | 96 | 16 bytes | memory[0,32) |  | read | floating point (subject bits [32,64), 32 logical bits, must) | `true` | must | machine observation |
| G17 | 96 | 16 bytes | value[0,32) -> memory[32,64) |  | read | floating point (32 logical bits, must) | `true` | must | machine observation |
| G17 | 96 | 16 bytes | memory[64,128) |  | read | floating point (subject bits [32,64), 64 logical bits, 32-bit carrier, must) | `true` | must | machine observation |
| G17 | 112 | 16 bytes | whole access |  | write | floating point (subject bits [32,64), 32 bits, must) | `true` | must | machine observation |
| G17 | 112 | 16 bytes | memory[0,32) |  | write | floating point (subject bits [32,64), 32 logical bits, must) | `true` | must | machine observation |
| G17 | 112 | 16 bytes | value[0,32) -> memory[32,64) |  | write | floating point (32 logical bits, must) | `true` | must | machine observation |
| G17 | 112 | 16 bytes | memory[64,128) |  | write | floating point (subject bits [32,64), 64 logical bits, 32-bit carrier, must) | `true` | must | machine observation |
| G18 | 0 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G18 | 8 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G19 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G19 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C13: true)<br/>data pointer (unspecified width, must, C13: true) | `value:v3[unique:9507080:4] == const:1:4` | may | prior row #16 / original machine field #16 / source guard context C13 `true` via call O6 / actual O8 / delta 0 |
| G19 | 24 | 8 bytes | whole access |  | read | unknown (no typed use) | `value:v3[unique:9507080:4] == const:1:4` | may | prior row #15 / original machine field #15 / source guard context C13 `true` via call O6 / actual O8 / delta 0 |
| G19 | 56 | 4 bytes | whole access |  | read | unknown (no typed use) | `value:v3[unique:9507080:4] == const:1:4` | may | prior row #19 / original machine field #19 / source guard context C13 `true` via call O6 / actual O8 / delta 0 |
| G19 | 64 | 4 bytes | whole access | O357 * 4 | read | unknown (no typed use) | `value:v3[unique:9507080:4] == const:1:4` | may | prior row #18 / original machine field #18 / source guard context C13 `true` via call O6 / actual O8 / delta 0 |
| G20 | 80 | 8 bytes | whole access |  | read | integer (64 bits, must) | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | machine observation |
| G21 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G21 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C4: true)<br/>data pointer (unspecified width, must, C4: true) | `value:v3[unique:9580808:4] == const:4:4` | may | prior row #4 / original machine field #4 / source guard context C4 `true` via call O6 / actual O8 / delta 0 |
| G21 | 24 | 8 bytes | whole access |  | read | unknown (no typed use) | `value:v3[unique:9580808:4] == const:4:4` | may | prior row #6 / original machine field #6 / source guard context C4 `true` via call O6 / actual O8 / delta 0 |
| G22 | 36 | 4 bytes | whole access |  | read | floating point (32 bits, must) | `(true && value:v3[unique:slot1:4] == const:4:4)` | must | machine observation |
| G23 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C13: true)<br/>data pointer (unspecified width, must, C13: true) | `true` | may | prior row #16 / original machine field #16 / source guard context C13 `true` via call O2 / actual O2 / delta 0 |
| G23 | 24 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #15 / original machine field #15 / source guard context C13 `true` via call O2 / actual O2 / delta 0 |
| G23 | 56 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #19 / original machine field #19 / source guard context C13 `true` via call O2 / actual O2 / delta 0 |
| G23 | 64 | 4 bytes | whole access | O351 * 4 | read | unknown (no typed use) | `true` | may | prior row #18 / original machine field #18 / source guard context C13 `true` via call O2 / actual O2 / delta 0 |
| G27 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C13: true)<br/>data pointer (unspecified width, must, C13: true) | `true` | may | prior row #16 / original machine field #16 / source guard context C13 `true` via call O2 / actual O2 / delta 0 |
| G27 | 24 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #15 / original machine field #15 / source guard context C13 `true` via call O2 / actual O2 / delta 0 |
| G27 | 56 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #19 / original machine field #19 / source guard context C13 `true` via call O2 / actual O2 / delta 0 |
| G27 | 64 | 4 bytes | whole access | O352 * 4 | read | unknown (no typed use) | `true` | may | prior row #18 / original machine field #18 / source guard context C13 `true` via call O2 / actual O2 / delta 0 |
| G36 | 32 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C13: true)<br/>data pointer (unspecified width, must, C13: true) | `true` | may | prior row #16 / original machine field #16 / source guard context C13 `true` via call O3 / actual O2 / delta 16 |
| G36 | 40 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #15 / original machine field #15 / source guard context C13 `true` via call O3 / actual O2 / delta 16 |
| G36 | 72 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #19 / original machine field #19 / source guard context C13 `true` via call O3 / actual O2 / delta 16 |
| G36 | 80 | 4 bytes | whole access | O354 * 4 | read | unknown (no typed use) | `true` | may | prior row #18 / original machine field #18 / source guard context C13 `true` via call O3 / actual O2 / delta 16 |
| G44 | 48 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | prior row #0 / original machine field #0 / source guard context C0 `true` via call O4 / actual O1 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G44 | 1 | yes | +0x30/8B / R | F0, F35 |
| S1 | G1, G9, G19 | 5 | yes | +0x8/4B / R / integer<br>+0x10/8B / R / data pointer<br>+0x18/8B / R<br>+0x38/4B / R<br>+0x40/4B strides{4} / R | F1, F10, F25, F45, F46, F50, F51, F55, F56, F60, F61, F65, F67, F69, F71 |
| S2 | G2, G20 | 1 | yes | +0x50/8B / R / integer | F2, F26 |
| S3 | G3, G6, G16 | 3 | yes | +0x8/4B / R / integer<br>+0x18/4B / R<br>+0x20/4B / R | F3, F7, F20, F36, F41, F62, F63, F64, F73 |
| S4 | G4 | 2 | yes | +0x10/8B / R / data pointer<br>+0x18/8B / R | F4, F6 |
| S5 | G5, G15 | 1 | yes | +0x20/4B / R | F5, F17 |
| S6 | G7, G21 | 3 | yes | +0x8/4B / R / integer<br>+0x10/8B / R / data pointer<br>+0x18/8B / R | F8, F27, F37, F38, F39, F40 |
| S7 | G8 | 1 | yes | +0x20/8B / R / integer | F9 |
| S8 | G10, G13 | 1 | yes | +0x58/4B / R / integer | F11, F14 |
| S9 | G11 | 1 | yes | +0x20/8B / W / data pointer | F12 |
| S10 | G12 | 5 | yes | +0x8/4B / R / integer<br>+0x20/8B / R / data pointer<br>+0x28/8B / R<br>+0x48/4B / R<br>+0x50/4B strides{4} / R | F13, F66, F68, F70, F72 |
| S11 | G14, G23, G27 | 4 | yes | +0x10/8B / R / data pointer<br>+0x18/8B / R<br>+0x38/4B / R<br>+0x40/4B strides{4} / R | F15, F16, F18, F19, F42, F43, F47, F48, F52, F53, F57, F58 |
| S12 | G17 | 8 | yes | +0x60/16B / R<br>+0x60/16B memory[0,32) / R<br>+0x60/16B map{V[0,32)->M[32,64)} / R / floating point<br>+0x60/16B memory[64,128) / R<br>+0x70/16B / W<br>+0x70/16B memory[0,32) / W<br>+0x70/16B map{V[0,32)->M[32,64)} / W / floating point<br>+0x70/16B memory[64,128) / W | F21, F22, F29, F30, F31, F32, F33, F34 |
| S13 | G18 | 2 | yes | +0x0/4B / R<br>+0x8/8B / W | F23, F24 |
| S14 | G22 | 1 | yes | +0x24/4B / R / floating point | F28 |
| S15 | G36 | 4 | yes | +0x20/8B / R / data pointer<br>+0x28/8B / R<br>+0x48/4B / R<br>+0x50/4B strides{4} / R | F44, F49, F54, F59 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |
| G5 | unknown origin | - | - | unknown |
| G6 | unknown origin | - | - | unknown |
| G7 | unknown origin | - | - | unknown |
| G8 | unknown origin | - | - | unknown |
| G9 | unknown origin | - | - | unknown |
| G10 | unknown origin | - | - | unknown |
| G11 | stack frame activation | - | F10 / psm_stack_pointer_caller | must |
| G12 | unknown origin | - | - | unknown |
| G13 | unknown origin | - | - | unknown |
| G14 | unknown origin | - | - | unknown |
| G15 | unknown origin | - | - | unknown |
| G16 | unknown origin | - | - | unknown |
| G17 | unknown origin | - | - | unknown |
| G18 | unknown origin | - | - | unknown |
| G19 | unknown origin | - | - | unknown |
| G20 | unknown origin | - | - | unknown |
| G21 | unknown origin | - | - | unknown |
| G22 | unknown origin | - | - | unknown |
| G23 | unknown origin | - | - | unknown |
| G24 | unknown origin | - | - | unknown |
| G25 | unknown origin | - | - | unknown |
| G26 | unknown origin | - | - | unknown |
| G27 | unknown origin | - | - | unknown |
| G28 | unknown origin | - | - | unknown |
| G29 | unknown origin | - | - | unknown |
| G30 | unknown origin | - | - | unknown |
| G31 | unknown origin | - | - | unknown |
| G32 | unknown origin | - | - | unknown |
| G33 | unknown origin | - | - | unknown |
| G34 | unknown origin | - | - | unknown |
| G35 | unknown origin | - | - | unknown |
| G36 | unknown origin | - | - | unknown |
| G37 | unknown origin | - | - | unknown |
| G38 | unknown origin | - | - | unknown |
| G39 | unknown origin | - | - | unknown |
| G40 | unknown origin | - | - | unknown |
| G41 | unknown origin | - | - | unknown |
| G42 | unknown origin | - | - | unknown |
| G43 | unknown origin | - | - | unknown |
| G44 | unknown origin | - | - | unknown |
| G45 | unknown origin | - | - | unknown |
| G46 | unknown origin | - | - | unknown |
| G47 | unknown origin | - | - | unknown |
| G48 | unknown origin | - | - | unknown |
| G49 | unknown origin | - | - | unknown |
| G50 | unknown origin | - | - | unknown |
| G51 | unknown origin | - | - | unknown |
| G52 | unknown origin | - | - | unknown |
| G53 | unknown origin | - | - | unknown |
| G54 | unknown origin | - | - | unknown |
| G55 | unknown origin | - | - | unknown |
| G56 | unknown origin | - | - | unknown |
| G57 | unknown origin | - | - | unknown |
| G58 | unknown origin | - | - | unknown |
| G59 | unknown origin | - | - | unknown |
| G60 | unknown origin | - | - | unknown |
| G61 | unknown origin | - | - | unknown |
| G62 | unknown origin | - | - | unknown |
| G63 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O14 (psm_stack_pointer_callee / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O10 (psm_stack_pointer_callee / op4)` |
| `O14 (psm_stack_pointer_callee / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O10 (psm_stack_pointer_callee / op4)` |
| `O15 (psm_stack_pointer_callee / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O10 (psm_stack_pointer_callee / op4)` |
| `O15 (psm_stack_pointer_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O10 (psm_stack_pointer_callee / op4)` |
| `O47 (psm_vehicle_relay_guarded_caller / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O31 (psm_vehicle_relay_guarded_caller / op2)` |
| `O47 (psm_vehicle_relay_guarded_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O31 (psm_vehicle_relay_guarded_caller / op2)` |
| `O41 (psm_vehicle_relay_guarded_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O31 (psm_vehicle_relay_guarded_caller / op2)` |
| `O41 (psm_vehicle_relay_guarded_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O31 (psm_vehicle_relay_guarded_caller / op2)` |
| `O40 (psm_vehicle_relay_guarded_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O37 (psm_vehicle_relay_guarded_caller / op8)` |
| `O40 (psm_vehicle_relay_guarded_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O37 (psm_vehicle_relay_guarded_caller / op8)` |
| `O44 (psm_vehicle_relay_guarded_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O37 (psm_vehicle_relay_guarded_caller / op8)` |
| `O44 (psm_vehicle_relay_guarded_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O37 (psm_vehicle_relay_guarded_caller / op8)` |
| `O67 (psm_recursive_A / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O56 (psm_recursive_A / op2)` |
| `O67 (psm_recursive_A / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O56 (psm_recursive_A / op2)` |
| `O63 (psm_recursive_A / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O56 (psm_recursive_A / op2)` |
| `O63 (psm_recursive_A / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O56 (psm_recursive_A / op2)` |
| `O89 (psm_shared_device_reader / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O75 (psm_shared_device_reader / op2)` |
| `O89 (psm_shared_device_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O75 (psm_shared_device_reader / op2)` |
| `O82 (psm_shared_device_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O75 (psm_shared_device_reader / op2)` |
| `O82 (psm_shared_device_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O75 (psm_shared_device_reader / op2)` |
| `O83 (psm_shared_device_reader / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O77 (psm_shared_device_reader / op4)` |
| `O83 (psm_shared_device_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O77 (psm_shared_device_reader / op4)` |
| `O84 (psm_shared_device_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O77 (psm_shared_device_reader / op4)` |
| `O84 (psm_shared_device_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O77 (psm_shared_device_reader / op4)` |
| `O89 (psm_shared_device_reader / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O79 (psm_shared_device_reader / op6)` |
| `O89 (psm_shared_device_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O79 (psm_shared_device_reader / op6)` |
| `O86 (psm_shared_device_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O79 (psm_shared_device_reader / op6)` |
| `O86 (psm_shared_device_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O79 (psm_shared_device_reader / op6)` |
| `O114 (psm_recursive_C / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `true` | `O106 (psm_recursive_C / op2)` |
| `O114 (psm_recursive_C / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `true` | `O106 (psm_recursive_C / op2)` |
| `O111 (psm_recursive_C / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `true` | `O106 (psm_recursive_C / op2)` |
| `O111 (psm_recursive_C / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `true` | `O106 (psm_recursive_C / op2)` |
| `O136 (psm_weapon_guarded_caller / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C6 / `true` | `O120 (psm_weapon_guarded_caller / op2)` |
| `O136 (psm_weapon_guarded_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C6 / `true` | `O120 (psm_weapon_guarded_caller / op2)` |
| `O130 (psm_weapon_guarded_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C6 / `true` | `O120 (psm_weapon_guarded_caller / op2)` |
| `O130 (psm_weapon_guarded_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C6 / `true` | `O120 (psm_weapon_guarded_caller / op2)` |
| `O129 (psm_weapon_guarded_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `(true && value:v3[unique:slot1:4] == const:3:4)` | `O126 (psm_weapon_guarded_caller / op8)` |
| `O129 (psm_weapon_guarded_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `(true && value:v3[unique:slot1:4] == const:3:4)` | `O126 (psm_weapon_guarded_caller / op8)` |
| `O133 (psm_weapon_guarded_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `(true && value:v3[unique:slot1:4] == const:3:4)` | `O126 (psm_weapon_guarded_caller / op8)` |
| `O133 (psm_weapon_guarded_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `(true && value:v3[unique:slot1:4] == const:3:4)` | `O126 (psm_weapon_guarded_caller / op8)` |
| `O161 (psm_ped_guarded_caller / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C8 / `true` | `O145 (psm_ped_guarded_caller / op2)` |
| `O161 (psm_ped_guarded_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C8 / `true` | `O145 (psm_ped_guarded_caller / op2)` |
| `O155 (psm_ped_guarded_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C8 / `true` | `O145 (psm_ped_guarded_caller / op2)` |
| `O155 (psm_ped_guarded_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C8 / `true` | `O145 (psm_ped_guarded_caller / op2)` |
| `O154 (psm_ped_guarded_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C9 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O151 (psm_ped_guarded_caller / op8)` |
| `O154 (psm_ped_guarded_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C9 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O151 (psm_ped_guarded_caller / op8)` |
| `O158 (psm_ped_guarded_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C9 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O151 (psm_ped_guarded_caller / op8)` |
| `O158 (psm_ped_guarded_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C9 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O151 (psm_ped_guarded_caller / op8)` |
| `O178 (psm_stack_pointer_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C10 / `true` | `O172 (psm_stack_pointer_caller / op3)` |
| `O178 (psm_stack_pointer_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C10 / `true` | `O172 (psm_stack_pointer_caller / op3)` |
| `O176 (psm_stack_pointer_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C10 / `true` | `O172 (psm_stack_pointer_caller / op3)` |
| `O176 (psm_stack_pointer_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C10 / `true` | `O172 (psm_stack_pointer_caller / op3)` |
| `O200 (psm_ped_adjusted_relay_caller / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C11 / `true` | `O184 (psm_ped_adjusted_relay_caller / op2)` |
| `O200 (psm_ped_adjusted_relay_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C11 / `true` | `O184 (psm_ped_adjusted_relay_caller / op2)` |
| `O194 (psm_ped_adjusted_relay_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C11 / `true` | `O184 (psm_ped_adjusted_relay_caller / op2)` |
| `O194 (psm_ped_adjusted_relay_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C11 / `true` | `O184 (psm_ped_adjusted_relay_caller / op2)` |
| `O193 (psm_ped_adjusted_relay_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C12 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O190 (psm_ped_adjusted_relay_caller / op8)` |
| `O193 (psm_ped_adjusted_relay_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C12 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O190 (psm_ped_adjusted_relay_caller / op8)` |
| `O197 (psm_ped_adjusted_relay_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C12 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O190 (psm_ped_adjusted_relay_caller / op8)` |
| `O197 (psm_ped_adjusted_relay_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C12 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O190 (psm_ped_adjusted_relay_caller / op8)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `true` | `O210 (psm_shared_object_reader / op2)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `true` | `O210 (psm_shared_object_reader / op2)` |
| `O224 (psm_shared_object_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `true` | `O210 (psm_shared_object_reader / op2)` |
| `O224 (psm_shared_object_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `true` | `O210 (psm_shared_object_reader / op2)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `true` | `O212 (psm_shared_object_reader / op4)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `true` | `O212 (psm_shared_object_reader / op4)` |
| `O226 (psm_shared_object_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `true` | `O212 (psm_shared_object_reader / op4)` |
| `O226 (psm_shared_object_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `true` | `O212 (psm_shared_object_reader / op4)` |
| `O227 (psm_shared_object_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `true` | `O214 (psm_shared_object_reader / op6)` |
| `O227 (psm_shared_object_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `true` | `O214 (psm_shared_object_reader / op6)` |
| `O228 (psm_shared_object_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `true` | `O214 (psm_shared_object_reader / op6)` |
| `O228 (psm_shared_object_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `true` | `O214 (psm_shared_object_reader / op6)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `true` | `O218 (psm_shared_object_reader / op10)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `true` | `O218 (psm_shared_object_reader / op10)` |
| `O232 (psm_shared_object_reader / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `true` | `O218 (psm_shared_object_reader / op10)` |
| `O232 (psm_shared_object_reader / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `true` | `O218 (psm_shared_object_reader / op10)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `true` | `O221 (psm_shared_object_reader / op13)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `true` | `O221 (psm_shared_object_reader / op13)` |
| `O235 (psm_shared_object_reader / V12)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `true` | `O221 (psm_shared_object_reader / op13)` |
| `O235 (psm_shared_object_reader / V12)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `true` | `O221 (psm_shared_object_reader / op13)` |
| `O258 (psm_recursive_B / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C14 / `true` | `O250 (psm_recursive_B / op2)` |
| `O258 (psm_recursive_B / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C14 / `true` | `O250 (psm_recursive_B / op2)` |
| `O255 (psm_recursive_B / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C14 / `true` | `O250 (psm_recursive_B / op2)` |
| `O255 (psm_recursive_B / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C14 / `true` | `O250 (psm_recursive_B / op2)` |
| `O279 (psm_packed_lane_transform / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C15 / `true` | `O264 (psm_packed_lane_transform / op2)` |
| `O279 (psm_packed_lane_transform / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C15 / `true` | `O264 (psm_packed_lane_transform / op2)` |
| `O272 (psm_packed_lane_transform / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C15 / `true` | `O264 (psm_packed_lane_transform / op2)` |
| `O272 (psm_packed_lane_transform / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C15 / `true` | `O264 (psm_packed_lane_transform / op2)` |
| `O279 (psm_packed_lane_transform / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C15 / `true` | `O269 (psm_packed_lane_transform / op7)` |
| `O279 (psm_packed_lane_transform / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C15 / `true` | `O269 (psm_packed_lane_transform / op7)` |
| `O277 (psm_packed_lane_transform / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C15 / `true` | `O269 (psm_packed_lane_transform / op7)` |
| `O277 (psm_packed_lane_transform / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C15 / `true` | `O269 (psm_packed_lane_transform / op7)` |
| `O295 (psm_standalone_configuration / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C16 / `true` | `O288 (psm_standalone_configuration / op2)` |
| `O295 (psm_standalone_configuration / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C16 / `true` | `O288 (psm_standalone_configuration / op2)` |
| `O292 (psm_standalone_configuration / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C16 / `true` | `O288 (psm_standalone_configuration / op2)` |
| `O292 (psm_standalone_configuration / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C16 / `true` | `O288 (psm_standalone_configuration / op2)` |
| `O295 (psm_standalone_configuration / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C16 / `true` | `O290 (psm_standalone_configuration / op4)` |
| `O295 (psm_standalone_configuration / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C16 / `true` | `O290 (psm_standalone_configuration / op4)` |
| `O294 (psm_standalone_configuration / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C16 / `true` | `O290 (psm_standalone_configuration / op4)` |
| `O294 (psm_standalone_configuration / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C16 / `true` | `O290 (psm_standalone_configuration / op4)` |
| `O317 (psm_vehicle_guarded_caller / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C17 / `true` | `O301 (psm_vehicle_guarded_caller / op2)` |
| `O317 (psm_vehicle_guarded_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C17 / `true` | `O301 (psm_vehicle_guarded_caller / op2)` |
| `O311 (psm_vehicle_guarded_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C17 / `true` | `O301 (psm_vehicle_guarded_caller / op2)` |
| `O311 (psm_vehicle_guarded_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C17 / `true` | `O301 (psm_vehicle_guarded_caller / op2)` |
| `O310 (psm_vehicle_guarded_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C18 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O307 (psm_vehicle_guarded_caller / op8)` |
| `O310 (psm_vehicle_guarded_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C18 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O307 (psm_vehicle_guarded_caller / op8)` |
| `O314 (psm_vehicle_guarded_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C18 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O307 (psm_vehicle_guarded_caller / op8)` |
| `O314 (psm_vehicle_guarded_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C18 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O307 (psm_vehicle_guarded_caller / op8)` |
| `O342 (psm_tool_guarded_caller / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C19 / `true` | `O326 (psm_tool_guarded_caller / op2)` |
| `O342 (psm_tool_guarded_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C19 / `true` | `O326 (psm_tool_guarded_caller / op2)` |
| `O336 (psm_tool_guarded_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C19 / `true` | `O326 (psm_tool_guarded_caller / op2)` |
| `O336 (psm_tool_guarded_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C19 / `true` | `O326 (psm_tool_guarded_caller / op2)` |
| `O335 (psm_tool_guarded_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C20 / `(true && value:v3[unique:slot1:4] == const:4:4)` | `O332 (psm_tool_guarded_caller / op8)` |
| `O335 (psm_tool_guarded_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C20 / `(true && value:v3[unique:slot1:4] == const:4:4)` | `O332 (psm_tool_guarded_caller / op8)` |
| `O339 (psm_tool_guarded_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C20 / `(true && value:v3[unique:slot1:4] == const:4:4)` | `O332 (psm_tool_guarded_caller / op8)` |
| `O339 (psm_tool_guarded_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C20 / `(true && value:v3[unique:slot1:4] == const:4:4)` | `O332 (psm_tool_guarded_caller / op8)` |
| `O43 (psm_vehicle_relay_guarded_caller / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O32 (psm_vehicle_relay_guarded_caller / op3)` |
| `O42 (psm_vehicle_relay_guarded_caller / V3)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O32 (psm_vehicle_relay_guarded_caller / op3)` |
| `O43 (psm_vehicle_relay_guarded_caller / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O33 (psm_vehicle_relay_guarded_caller / op4)` |
| `O46 (psm_vehicle_relay_guarded_caller / V7)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O38 (psm_vehicle_relay_guarded_caller / op9)` |
| `O45 (psm_vehicle_relay_guarded_caller / V6)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O38 (psm_vehicle_relay_guarded_caller / op9)` |
| `O65 (psm_recursive_A / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O57 (psm_recursive_A / op3)` |
| `O64 (psm_recursive_A / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O57 (psm_recursive_A / op3)` |
| `O65 (psm_recursive_A / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O58 (psm_recursive_A / op4)` |
| `O132 (psm_weapon_guarded_caller / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O121 (psm_weapon_guarded_caller / op3)` |
| `O131 (psm_weapon_guarded_caller / V3)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O121 (psm_weapon_guarded_caller / op3)` |
| `O132 (psm_weapon_guarded_caller / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O122 (psm_weapon_guarded_caller / op4)` |
| `O135 (psm_weapon_guarded_caller / V7)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O127 (psm_weapon_guarded_caller / op9)` |
| `O134 (psm_weapon_guarded_caller / V6)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O127 (psm_weapon_guarded_caller / op9)` |
| `O157 (psm_ped_guarded_caller / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O146 (psm_ped_guarded_caller / op3)` |
| `O156 (psm_ped_guarded_caller / V3)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O146 (psm_ped_guarded_caller / op3)` |
| `O157 (psm_ped_guarded_caller / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O147 (psm_ped_guarded_caller / op4)` |
| `O160 (psm_ped_guarded_caller / V7)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O152 (psm_ped_guarded_caller / op9)` |
| `O159 (psm_ped_guarded_caller / V6)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O152 (psm_ped_guarded_caller / op9)` |
| `O196 (psm_ped_adjusted_relay_caller / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O185 (psm_ped_adjusted_relay_caller / op3)` |
| `O195 (psm_ped_adjusted_relay_caller / V3)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O185 (psm_ped_adjusted_relay_caller / op3)` |
| `O196 (psm_ped_adjusted_relay_caller / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O186 (psm_ped_adjusted_relay_caller / op4)` |
| `O199 (psm_ped_adjusted_relay_caller / V7)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O191 (psm_ped_adjusted_relay_caller / op9)` |
| `O198 (psm_ped_adjusted_relay_caller / V6)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O191 (psm_ped_adjusted_relay_caller / op9)` |
| `O275 (psm_packed_lane_transform / V4)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O266 (psm_packed_lane_transform / op4)` |
| `O274 (psm_packed_lane_transform / V3)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O266 (psm_packed_lane_transform / op4)` |
| `O313 (psm_vehicle_guarded_caller / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O302 (psm_vehicle_guarded_caller / op3)` |
| `O312 (psm_vehicle_guarded_caller / V3)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O302 (psm_vehicle_guarded_caller / op3)` |
| `O313 (psm_vehicle_guarded_caller / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O303 (psm_vehicle_guarded_caller / op4)` |
| `O316 (psm_vehicle_guarded_caller / V7)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O308 (psm_vehicle_guarded_caller / op9)` |
| `O315 (psm_vehicle_guarded_caller / V6)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O308 (psm_vehicle_guarded_caller / op9)` |
| `O338 (psm_tool_guarded_caller / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O327 (psm_tool_guarded_caller / op3)` |
| `O337 (psm_tool_guarded_caller / V3)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O327 (psm_tool_guarded_caller / op3)` |
| `O338 (psm_tool_guarded_caller / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O328 (psm_tool_guarded_caller / op4)` |
| `O341 (psm_tool_guarded_caller / V7)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O333 (psm_tool_guarded_caller / op9)` |
| `O340 (psm_tool_guarded_caller / V6)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O333 (psm_tool_guarded_caller / op9)` |
| `O5 (psm_unknown_guard_caller / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O1 (psm_unknown_guard_caller / op2)` |
| `O13 (psm_stack_pointer_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | - | `O8 (psm_stack_pointer_callee / op2)` |
| `O15 (psm_stack_pointer_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O10 (psm_stack_pointer_callee / op4)` |
| `O28 (psm_shared_object_relay / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O24 (psm_shared_object_relay / op2)` |
| `O41 (psm_vehicle_relay_guarded_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O31 (psm_vehicle_relay_guarded_caller / op2)` |
| `O44 (psm_vehicle_relay_guarded_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O37 (psm_vehicle_relay_guarded_caller / op8)` |
| `O53 (psm_vehicle_relay_guarded_caller / V14)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O35 (psm_vehicle_relay_guarded_caller / op6)` |
| `O63 (psm_recursive_A / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O56 (psm_recursive_A / op2)` |
| `O72 (psm_recursive_A / V10)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O59 (psm_recursive_A / op5)` |
| `O82 (psm_shared_device_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O75 (psm_shared_device_reader / op2)` |
| `O84 (psm_shared_device_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O77 (psm_shared_device_reader / op4)` |
| `O86 (psm_shared_device_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O79 (psm_shared_device_reader / op6)` |
| `O103 (psm_adjusted_object_relay / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O97 (psm_adjusted_object_relay / op3)` |
| `O111 (psm_recursive_C / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `true` | `O106 (psm_recursive_C / op2)` |
| `O117 (psm_recursive_C / V8)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O107 (psm_recursive_C / op3)` |
| `O130 (psm_weapon_guarded_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C6 / `true` | `O120 (psm_weapon_guarded_caller / op2)` |
| `O133 (psm_weapon_guarded_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C7 / `(true && value:v3[unique:slot1:4] == const:3:4)` | `O126 (psm_weapon_guarded_caller / op8)` |
| `O142 (psm_weapon_guarded_caller / V14)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O124 (psm_weapon_guarded_caller / op6)` |
| `O155 (psm_ped_guarded_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C8 / `true` | `O145 (psm_ped_guarded_caller / op2)` |
| `O158 (psm_ped_guarded_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C9 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O151 (psm_ped_guarded_caller / op8)` |
| `O167 (psm_ped_guarded_caller / V14)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O149 (psm_ped_guarded_caller / op6)` |
| `O176 (psm_stack_pointer_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C10 / `true` | `O172 (psm_stack_pointer_caller / op3)` |
| `O181 (psm_stack_pointer_caller / V7)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O173 (psm_stack_pointer_caller / op4)` |
| `O194 (psm_ped_adjusted_relay_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C11 / `true` | `O184 (psm_ped_adjusted_relay_caller / op2)` |
| `O197 (psm_ped_adjusted_relay_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C12 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O190 (psm_ped_adjusted_relay_caller / op8)` |
| `O206 (psm_ped_adjusted_relay_caller / V14)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O188 (psm_ped_adjusted_relay_caller / op6)` |
| `O224 (psm_shared_object_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C13 / `true` | `O210 (psm_shared_object_reader / op2)` |
| `O226 (psm_shared_object_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C13 / `true` | `O212 (psm_shared_object_reader / op4)` |
| `O228 (psm_shared_object_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C13 / `true` | `O214 (psm_shared_object_reader / op6)` |
| `O232 (psm_shared_object_reader / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C13 / `true` | `O218 (psm_shared_object_reader / op10)` |
| `O235 (psm_shared_object_reader / V12)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C13 / `true` | `O221 (psm_shared_object_reader / op13)` |
| `O255 (psm_recursive_B / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C14 / `true` | `O250 (psm_recursive_B / op2)` |
| `O261 (psm_recursive_B / V8)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O251 (psm_recursive_B / op3)` |
| `O272 (psm_packed_lane_transform / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C15 / `true` | `O264 (psm_packed_lane_transform / op2)` |
| `O277 (psm_packed_lane_transform / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C15 / `true` | `O269 (psm_packed_lane_transform / op7)` |
| `O292 (psm_standalone_configuration / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C16 / `true` | `O288 (psm_standalone_configuration / op2)` |
| `O294 (psm_standalone_configuration / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C16 / `true` | `O290 (psm_standalone_configuration / op4)` |
| `O311 (psm_vehicle_guarded_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C17 / `true` | `O301 (psm_vehicle_guarded_caller / op2)` |
| `O314 (psm_vehicle_guarded_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C18 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O307 (psm_vehicle_guarded_caller / op8)` |
| `O323 (psm_vehicle_guarded_caller / V14)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O305 (psm_vehicle_guarded_caller / op6)` |
| `O336 (psm_tool_guarded_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C19 / `true` | `O326 (psm_tool_guarded_caller / op2)` |
| `O339 (psm_tool_guarded_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C20 / `(true && value:v3[unique:slot1:4] == const:4:4)` | `O332 (psm_tool_guarded_caller / op8)` |
| `O348 (psm_tool_guarded_caller / V14)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O330 (psm_tool_guarded_caller / op6)` |
| `O175 (psm_stack_pointer_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C30 / `callsite(psm-function-sha256-v1-7ac855b7f546f646ccebd3cdf78734155ff1abcaf7b5d523b9cf01ee214966d5,op=4) && (true)` | `O173 (psm_stack_pointer_caller / op4)` |
| `O27 (psm_shared_object_relay / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C23 / `callsite(psm-function-sha256-v1-37476905cdc2170b330db3a5b85aae1af58a15d3c351e69665cea61a4a340a7a,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O35 (psm_vehicle_relay_guarded_caller / op6)` |
| `O258 (psm_recursive_B / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C24 / `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | `O59 (psm_recursive_A / op5)` |
| `O114 (psm_recursive_C / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C26 / `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | `O107 (psm_recursive_C / op3)` |
| `O136 (psm_weapon_guarded_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C28 / `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | `O124 (psm_weapon_guarded_caller / op6)` |
| `O342 (psm_tool_guarded_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C35 / `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | `O330 (psm_tool_guarded_caller / op6)` |
| `O67 (psm_recursive_A / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C26 / `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | `O107 (psm_recursive_C / op3)` |
| `O258 (psm_recursive_B / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C32 / `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | `O251 (psm_recursive_B / op3)` |
| `O89 (psm_shared_device_reader / V8)` | data pointer | 64 bits | whole value | lower alternative | none | may | C28 / `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | `O124 (psm_weapon_guarded_caller / op6)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | lower alternative | none | may | C29 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O149 (psm_ped_guarded_caller / op6)` |
| `O101 (psm_adjusted_object_relay / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C31 / `callsite(psm-function-sha256-v1-828119432484e6422dd94ca20c641fabd924fdb3aef1818d53c51f29b100a132,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O188 (psm_ped_adjusted_relay_caller / op6)` |
| `O230 (psm_shared_object_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `true` | `O218 (psm_shared_object_reader / op10)` |
| `O234 (psm_shared_object_reader / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `true` | `O221 (psm_shared_object_reader / op13)` |
| `O4 (psm_unknown_guard_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C21 / `callsite(psm-function-sha256-v1-0046ffaffefdd7c4176415501461e62b8a82d13834b58333b06d8fa8e1b46b31,op=2) && (true)` | `O1 (psm_unknown_guard_caller / op2)` |
| `O27 (psm_shared_object_relay / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C22 / `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | `O24 (psm_shared_object_relay / op2)` |
| `O100 (psm_adjusted_object_relay / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C25 / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | `O97 (psm_adjusted_object_relay / op3)` |
| `O161 (psm_ped_guarded_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C29 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O149 (psm_ped_guarded_caller / op6)` |
| `O317 (psm_vehicle_guarded_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C34 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O305 (psm_vehicle_guarded_caller / op6)` |
| `O234 (psm_shared_object_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `true` | `O221 (psm_shared_object_reader / op13)` |
| `O114 (psm_recursive_C / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C32 / `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | `O251 (psm_recursive_B / op3)` |
| `O67 (psm_recursive_A / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C24 / `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | `O59 (psm_recursive_A / op5)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | lower alternative | none | may | C34 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O305 (psm_vehicle_guarded_caller / op6)` |
| `O89 (psm_shared_device_reader / V8)` | data pointer | 64 bits | whole value | lower alternative | none | may | C35 / `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | `O330 (psm_tool_guarded_caller / op6)` |
| `O14 (psm_stack_pointer_callee / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O10 (psm_stack_pointer_callee / op4)` |
| `O47 (psm_vehicle_relay_guarded_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O31 (psm_vehicle_relay_guarded_caller / op2)` |
| `O40 (psm_vehicle_relay_guarded_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O37 (psm_vehicle_relay_guarded_caller / op8)` |
| `O67 (psm_recursive_A / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O56 (psm_recursive_A / op2)` |
| `O89 (psm_shared_device_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O75 (psm_shared_device_reader / op2)` |
| `O83 (psm_shared_device_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O77 (psm_shared_device_reader / op4)` |
| `O114 (psm_recursive_C / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `true` | `O106 (psm_recursive_C / op2)` |
| `O136 (psm_weapon_guarded_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C6 / `true` | `O120 (psm_weapon_guarded_caller / op2)` |
| `O129 (psm_weapon_guarded_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C7 / `(true && value:v3[unique:slot1:4] == const:3:4)` | `O126 (psm_weapon_guarded_caller / op8)` |
| `O161 (psm_ped_guarded_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C8 / `true` | `O145 (psm_ped_guarded_caller / op2)` |
| `O154 (psm_ped_guarded_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C9 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O151 (psm_ped_guarded_caller / op8)` |
| `O178 (psm_stack_pointer_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C10 / `true` | `O172 (psm_stack_pointer_caller / op3)` |
| `O200 (psm_ped_adjusted_relay_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C11 / `true` | `O184 (psm_ped_adjusted_relay_caller / op2)` |
| `O193 (psm_ped_adjusted_relay_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C12 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O190 (psm_ped_adjusted_relay_caller / op8)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C13 / `true` | `O210 (psm_shared_object_reader / op2)` |
| `O227 (psm_shared_object_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C13 / `true` | `O214 (psm_shared_object_reader / op6)` |
| `O234 (psm_shared_object_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C13 / `true` | `O221 (psm_shared_object_reader / op13)` |
| `O258 (psm_recursive_B / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C14 / `true` | `O250 (psm_recursive_B / op2)` |
| `O279 (psm_packed_lane_transform / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C15 / `true` | `O264 (psm_packed_lane_transform / op2)` |
| `O279 (psm_packed_lane_transform / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C15 / `true` | `O269 (psm_packed_lane_transform / op7)` |
| `O295 (psm_standalone_configuration / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C16 / `true` | `O288 (psm_standalone_configuration / op2)` |
| `O295 (psm_standalone_configuration / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C16 / `true` | `O290 (psm_standalone_configuration / op4)` |
| `O317 (psm_vehicle_guarded_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C17 / `true` | `O301 (psm_vehicle_guarded_caller / op2)` |
| `O310 (psm_vehicle_guarded_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C18 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O307 (psm_vehicle_guarded_caller / op8)` |
| `O342 (psm_tool_guarded_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C19 / `true` | `O326 (psm_tool_guarded_caller / op2)` |
| `O335 (psm_tool_guarded_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C20 / `(true && value:v3[unique:slot1:4] == const:4:4)` | `O332 (psm_tool_guarded_caller / op8)` |
| `O177 (psm_stack_pointer_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C30 / `callsite(psm-function-sha256-v1-7ac855b7f546f646ccebd3cdf78734155ff1abcaf7b5d523b9cf01ee214966d5,op=4) && (true)` | `O170 (psm_stack_pointer_caller / op1)` |
| `O26 (psm_shared_object_relay / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C23 / `callsite(psm-function-sha256-v1-37476905cdc2170b330db3a5b85aae1af58a15d3c351e69665cea61a4a340a7a,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O23 (psm_shared_object_relay / op1)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | lower alternative | none | may | C22 / `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | `O24 (psm_shared_object_relay / op2)` |
| `O255 (psm_recursive_B / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C14 / `true` | `O250 (psm_recursive_B / op2)` |
| `O63 (psm_recursive_A / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `true` | `O56 (psm_recursive_A / op2)` |
| `O82 (psm_shared_device_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `true` | `O75 (psm_shared_device_reader / op2)` |
| `O86 (psm_shared_device_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `true` | `O79 (psm_shared_device_reader / op6)` |
| `O224 (psm_shared_object_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C13 / `true` | `O210 (psm_shared_object_reader / op2)` |
| `O226 (psm_shared_object_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C13 / `true` | `O212 (psm_shared_object_reader / op4)` |
| `O230 (psm_shared_object_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C13 / `true` | `O218 (psm_shared_object_reader / op10)` |
| `O234 (psm_shared_object_reader / V11)` | data pointer | 64 bits | whole value | lower alternative | none | may | C13 / `true` | `O221 (psm_shared_object_reader / op13)` |
| `O99 (psm_adjusted_object_relay / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C25 / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | `O97 (psm_adjusted_object_relay / op3)` |
| `O47 (psm_vehicle_relay_guarded_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C23 / `callsite(psm-function-sha256-v1-37476905cdc2170b330db3a5b85aae1af58a15d3c351e69665cea61a4a340a7a,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O35 (psm_vehicle_relay_guarded_caller / op6)` |
| `O99 (psm_adjusted_object_relay / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C25 / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | `O96 (psm_adjusted_object_relay / op2)` |
| `O111 (psm_recursive_C / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `true` | `O106 (psm_recursive_C / op2)` |
| `O175 (psm_stack_pointer_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C30 / `callsite(psm-function-sha256-v1-7ac855b7f546f646ccebd3cdf78734155ff1abcaf7b5d523b9cf01ee214966d5,op=4) && (true)` | `O173 (psm_stack_pointer_caller / op4)` |
| `O114 (psm_recursive_C / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C26 / `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | `O107 (psm_recursive_C / op3)` |
| `O136 (psm_weapon_guarded_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C28 / `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | `O124 (psm_weapon_guarded_caller / op6)` |
| `O342 (psm_tool_guarded_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C35 / `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | `O330 (psm_tool_guarded_caller / op6)` |
| `O258 (psm_recursive_B / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C32 / `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | `O251 (psm_recursive_B / op3)` |
| `O4 (psm_unknown_guard_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C21 / `callsite(psm-function-sha256-v1-0046ffaffefdd7c4176415501461e62b8a82d13834b58333b06d8fa8e1b46b31,op=2) && (true)` | `O1 (psm_unknown_guard_caller / op2)` |
| `O27 (psm_shared_object_relay / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C22 / `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | `O24 (psm_shared_object_relay / op2)` |
| `O100 (psm_adjusted_object_relay / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C25 / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | `O97 (psm_adjusted_object_relay / op3)` |
| `O161 (psm_ped_guarded_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C29 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O149 (psm_ped_guarded_caller / op6)` |
| `O317 (psm_vehicle_guarded_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C34 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O305 (psm_vehicle_guarded_caller / op6)` |
| `O67 (psm_recursive_A / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C24 / `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | `O59 (psm_recursive_A / op5)` |
| `O235 (psm_shared_object_reader / V12)` | data pointer | 64 bits | whole value | lower alternative | none | may | C13 / `true` | `O221 (psm_shared_object_reader / op13)` |
| `O100 (psm_adjusted_object_relay / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C25 / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | `O96 (psm_adjusted_object_relay / op2)` |
| `O101 (psm_adjusted_object_relay / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C25 / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | `O97 (psm_adjusted_object_relay / op3)` |
| `O177 (psm_stack_pointer_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C30 / `callsite(psm-function-sha256-v1-7ac855b7f546f646ccebd3cdf78734155ff1abcaf7b5d523b9cf01ee214966d5,op=4) && (true)` | `O170 (psm_stack_pointer_caller / op1)` |
| `O47 (psm_vehicle_relay_guarded_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C23 / `callsite(psm-function-sha256-v1-37476905cdc2170b330db3a5b85aae1af58a15d3c351e69665cea61a4a340a7a,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O35 (psm_vehicle_relay_guarded_caller / op6)` |
| `O99 (psm_adjusted_object_relay / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C25 / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | `O96 (psm_adjusted_object_relay / op2)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | lower alternative | none | may | C25 / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | `O97 (psm_adjusted_object_relay / op3)` |
| `O200 (psm_ped_adjusted_relay_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C31 / `callsite(psm-function-sha256-v1-828119432484e6422dd94ca20c641fabd924fdb3aef1818d53c51f29b100a132,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O188 (psm_ped_adjusted_relay_caller / op6)` |
| `O101 (psm_adjusted_object_relay / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C25 / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | `O97 (psm_adjusted_object_relay / op3)` |
| `O200 (psm_ped_adjusted_relay_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C31 / `callsite(psm-function-sha256-v1-828119432484e6422dd94ca20c641fabd924fdb3aef1818d53c51f29b100a132,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O188 (psm_ped_adjusted_relay_caller / op6)` |
| `O273 (psm_packed_lane_transform / V2)` | floating point | 32 bits | [32,64) | upper requirement | none | must | - | `O265 (psm_packed_lane_transform / op3)` |
| `O276 (psm_packed_lane_transform / V5)` | floating point | 32 bits | [32,64) | lower alternative | none | must | - | `O267 (psm_packed_lane_transform / op5)` |
| `O278 (psm_packed_lane_transform / V7)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O270 (psm_packed_lane_transform / op8)` |
| `O18 (psm_stack_pointer_callee / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C36 / `true` | `O7 (psm_stack_pointer_callee / op1)` |
| `O41 (psm_vehicle_relay_guarded_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C23 / `callsite(psm-function-sha256-v1-37476905cdc2170b330db3a5b85aae1af58a15d3c351e69665cea61a4a340a7a,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O30 (psm_vehicle_relay_guarded_caller / op1)` |
| `O44 (psm_vehicle_relay_guarded_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C40 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O36 (psm_vehicle_relay_guarded_caller / op7)` |
| `O40 (psm_vehicle_relay_guarded_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C40 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O36 (psm_vehicle_relay_guarded_caller / op7)` |
| `O63 (psm_recursive_A / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C24 / `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | `O55 (psm_recursive_A / op1)` |
| `O63 (psm_recursive_A / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C26 / `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | `O55 (psm_recursive_A / op1)` |
| `O67 (psm_recursive_A / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C26 / `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | `O55 (psm_recursive_A / op1)` |
| `O82 (psm_shared_device_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C28 / `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | `O74 (psm_shared_device_reader / op1)` |
| `O82 (psm_shared_device_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C35 / `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | `O74 (psm_shared_device_reader / op1)` |
| `O86 (psm_shared_device_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C28 / `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | `O78 (psm_shared_device_reader / op5)` |
| `O86 (psm_shared_device_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C35 / `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | `O78 (psm_shared_device_reader / op5)` |
| `O89 (psm_shared_device_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C28 / `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | `O74 (psm_shared_device_reader / op1)` |
| `O89 (psm_shared_device_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C35 / `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | `O74 (psm_shared_device_reader / op1)` |
| `O111 (psm_recursive_C / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C26 / `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | `O105 (psm_recursive_C / op1)` |
| `O111 (psm_recursive_C / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C32 / `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | `O105 (psm_recursive_C / op1)` |
| `O114 (psm_recursive_C / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C32 / `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | `O105 (psm_recursive_C / op1)` |
| `O130 (psm_weapon_guarded_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C28 / `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | `O119 (psm_weapon_guarded_caller / op1)` |
| `O133 (psm_weapon_guarded_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C49 / `(true && value:v3[unique:slot1:4] == const:3:4)` | `O125 (psm_weapon_guarded_caller / op7)` |
| `O129 (psm_weapon_guarded_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C49 / `(true && value:v3[unique:slot1:4] == const:3:4)` | `O125 (psm_weapon_guarded_caller / op7)` |
| `O155 (psm_ped_guarded_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C29 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O144 (psm_ped_guarded_caller / op1)` |
| `O158 (psm_ped_guarded_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C52 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O150 (psm_ped_guarded_caller / op7)` |
| `O154 (psm_ped_guarded_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C52 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O150 (psm_ped_guarded_caller / op7)` |
| `O194 (psm_ped_adjusted_relay_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C31 / `callsite(psm-function-sha256-v1-828119432484e6422dd94ca20c641fabd924fdb3aef1818d53c51f29b100a132,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O183 (psm_ped_adjusted_relay_caller / op1)` |
| `O197 (psm_ped_adjusted_relay_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C56 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O189 (psm_ped_adjusted_relay_caller / op7)` |
| `O193 (psm_ped_adjusted_relay_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C56 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O189 (psm_ped_adjusted_relay_caller / op7)` |
| `O224 (psm_shared_object_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C22 / `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | `O209 (psm_shared_object_reader / op1)` |
| `O224 (psm_shared_object_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C25 / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | `O209 (psm_shared_object_reader / op1)` |
| `O224 (psm_shared_object_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C29 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O209 (psm_shared_object_reader / op1)` |
| `O224 (psm_shared_object_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C34 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O209 (psm_shared_object_reader / op1)` |
| `O226 (psm_shared_object_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C22 / `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | `O211 (psm_shared_object_reader / op3)` |
| `O226 (psm_shared_object_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C25 / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | `O211 (psm_shared_object_reader / op3)` |
| `O226 (psm_shared_object_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C29 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O211 (psm_shared_object_reader / op3)` |
| `O226 (psm_shared_object_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C34 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O211 (psm_shared_object_reader / op3)` |
| `O230 (psm_shared_object_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C22 / `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | `O215 (psm_shared_object_reader / op7)` |
| `O230 (psm_shared_object_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C25 / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | `O215 (psm_shared_object_reader / op7)` |
| `O230 (psm_shared_object_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C29 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O215 (psm_shared_object_reader / op7)` |
| `O230 (psm_shared_object_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C34 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O215 (psm_shared_object_reader / op7)` |
| `O234 (psm_shared_object_reader / V11)` | data pointer | 64 bits | whole value | lower alternative | none | may | C22 / `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | `O219 (psm_shared_object_reader / op11)` |
| `O234 (psm_shared_object_reader / V11)` | data pointer | 64 bits | whole value | lower alternative | none | may | C25 / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | `O219 (psm_shared_object_reader / op11)` |
| `O234 (psm_shared_object_reader / V11)` | data pointer | 64 bits | whole value | lower alternative | none | may | C29 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O219 (psm_shared_object_reader / op11)` |
| `O234 (psm_shared_object_reader / V11)` | data pointer | 64 bits | whole value | lower alternative | none | may | C34 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O219 (psm_shared_object_reader / op11)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | upper requirement | none | may | C22 / `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | `O209 (psm_shared_object_reader / op1)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | upper requirement | none | may | C25 / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | `O209 (psm_shared_object_reader / op1)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | upper requirement | none | may | C29 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O209 (psm_shared_object_reader / op1)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | upper requirement | none | may | C34 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O209 (psm_shared_object_reader / op1)` |
| `O234 (psm_shared_object_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | none | may | C22 / `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | `O220 (psm_shared_object_reader / op12)` |
| `O234 (psm_shared_object_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | none | may | C25 / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | `O220 (psm_shared_object_reader / op12)` |
| `O234 (psm_shared_object_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | none | may | C29 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O220 (psm_shared_object_reader / op12)` |
| `O234 (psm_shared_object_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | none | may | C34 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O220 (psm_shared_object_reader / op12)` |
| `O255 (psm_recursive_B / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C24 / `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | `O249 (psm_recursive_B / op1)` |
| `O255 (psm_recursive_B / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C32 / `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | `O249 (psm_recursive_B / op1)` |
| `O258 (psm_recursive_B / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C24 / `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | `O249 (psm_recursive_B / op1)` |
| `O311 (psm_vehicle_guarded_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C34 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O300 (psm_vehicle_guarded_caller / op1)` |
| `O314 (psm_vehicle_guarded_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C70 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O306 (psm_vehicle_guarded_caller / op7)` |
| `O310 (psm_vehicle_guarded_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C70 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O306 (psm_vehicle_guarded_caller / op7)` |
| `O336 (psm_tool_guarded_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C35 / `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | `O325 (psm_tool_guarded_caller / op1)` |
| `O339 (psm_tool_guarded_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C73 / `(true && value:v3[unique:slot1:4] == const:4:4)` | `O331 (psm_tool_guarded_caller / op7)` |
| `O335 (psm_tool_guarded_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C73 / `(true && value:v3[unique:slot1:4] == const:4:4)` | `O331 (psm_tool_guarded_caller / op7)` |
| `O18 (psm_stack_pointer_callee / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C36 / `true` | `O7 (psm_stack_pointer_callee / op1)` |
| `O40 (psm_vehicle_relay_guarded_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C40 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O36 (psm_vehicle_relay_guarded_caller / op7)` |
| `O67 (psm_recursive_A / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C26 / `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | `O55 (psm_recursive_A / op1)` |
| `O89 (psm_shared_device_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C28 / `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | `O74 (psm_shared_device_reader / op1)` |
| `O89 (psm_shared_device_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C35 / `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | `O74 (psm_shared_device_reader / op1)` |
| `O114 (psm_recursive_C / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C32 / `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | `O105 (psm_recursive_C / op1)` |
| `O129 (psm_weapon_guarded_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C49 / `(true && value:v3[unique:slot1:4] == const:3:4)` | `O125 (psm_weapon_guarded_caller / op7)` |
| `O154 (psm_ped_guarded_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C52 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O150 (psm_ped_guarded_caller / op7)` |
| `O193 (psm_ped_adjusted_relay_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C56 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O189 (psm_ped_adjusted_relay_caller / op7)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C22 / `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | `O209 (psm_shared_object_reader / op1)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C25 / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | `O209 (psm_shared_object_reader / op1)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C29 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O209 (psm_shared_object_reader / op1)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C34 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O209 (psm_shared_object_reader / op1)` |
| `O234 (psm_shared_object_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C22 / `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | `O220 (psm_shared_object_reader / op12)` |
| `O234 (psm_shared_object_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C25 / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | `O220 (psm_shared_object_reader / op12)` |
| `O234 (psm_shared_object_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C29 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O220 (psm_shared_object_reader / op12)` |
| `O234 (psm_shared_object_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C34 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O220 (psm_shared_object_reader / op12)` |
| `O258 (psm_recursive_B / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C24 / `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | `O249 (psm_recursive_B / op1)` |
| `O310 (psm_vehicle_guarded_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C70 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O306 (psm_vehicle_guarded_caller / op7)` |
| `O335 (psm_tool_guarded_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C73 / `(true && value:v3[unique:slot1:4] == const:4:4)` | `O331 (psm_tool_guarded_caller / op7)` |
| `O99 (psm_adjusted_object_relay / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C31 / `callsite(psm-function-sha256-v1-828119432484e6422dd94ca20c641fabd924fdb3aef1818d53c51f29b100a132,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O95 (psm_adjusted_object_relay / op1)` |
| `O235 (psm_shared_object_reader / V12)` | data pointer | 64 bits | whole value | lower alternative | none | may | C22 / `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | `O220 (psm_shared_object_reader / op12)` |
| `O235 (psm_shared_object_reader / V12)` | data pointer | 64 bits | whole value | lower alternative | none | may | C25 / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | `O220 (psm_shared_object_reader / op12)` |
| `O235 (psm_shared_object_reader / V12)` | data pointer | 64 bits | whole value | lower alternative | none | may | C29 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O220 (psm_shared_object_reader / op12)` |
| `O235 (psm_shared_object_reader / V12)` | data pointer | 64 bits | whole value | lower alternative | none | may | C34 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O220 (psm_shared_object_reader / op12)` |
| `O101 (psm_adjusted_object_relay / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C31 / `callsite(psm-function-sha256-v1-828119432484e6422dd94ca20c641fabd924fdb3aef1818d53c51f29b100a132,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O95 (psm_adjusted_object_relay / op1)` |
| `O101 (psm_adjusted_object_relay / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C31 / `callsite(psm-function-sha256-v1-828119432484e6422dd94ca20c641fabd924fdb3aef1818d53c51f29b100a132,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O95 (psm_adjusted_object_relay / op1)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | upper requirement | none | may | C13 / `true` | `O221 (psm_shared_object_reader / op13)` |
| `O238 (psm_shared_object_reader / V15)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C13 / `true` | `O221 (psm_shared_object_reader / op13)` |
| `O100 (psm_adjusted_object_relay / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C31 / `callsite(psm-function-sha256-v1-828119432484e6422dd94ca20c641fabd924fdb3aef1818d53c51f29b100a132,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O96 (psm_adjusted_object_relay / op2)` |
| `O83 (psm_shared_device_reader / V2)` | data pointer | unspecified | whole value | lower alternative | none | must | C4 / `true` | `O75 (psm_shared_device_reader / op2)` |
| `O83 (psm_shared_device_reader / V2)` | data pointer | unspecified | whole value | upper requirement | none | must | C4 / `true` | `O75 (psm_shared_device_reader / op2)` |
| `O227 (psm_shared_object_reader / V4)` | data pointer | unspecified | whole value | lower alternative | none | must | C13 / `true` | `O212 (psm_shared_object_reader / op4)` |
| `O227 (psm_shared_object_reader / V4)` | data pointer | unspecified | whole value | upper requirement | none | must | C13 / `true` | `O212 (psm_shared_object_reader / op4)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / psm_stack_pointer_callee / G0 +0x30 / 8 bytes / operation psm_stack_pointer_callee O4 / constant address / original guard C0 `true` | field #35 / psm_stack_pointer_caller / G44 +0x30 / 8 bytes (delta +0x0, must; constant address; context C74: true) | psm_stack_pointer_caller O1 -> psm_stack_pointer_callee O2 | C30 / psm_stack_pointer_caller / `callsite(psm-function-sha256-v1-7ac855b7f546f646ccebd3cdf78734155ff1abcaf7b5d523b9cf01ee214966d5,op=4) && (true)` |
| field #3 / local observation / psm_recursive_A / G3 +0x8 / 4 bytes / operation psm_recursive_A O2 / constant address / original guard C3 `true` | field #36 / psm_recursive_C / G6 +0x8 / 4 bytes (delta +0x0, may; constant address; context C75: true) | psm_recursive_C O5 -> psm_recursive_A O5 | C26 / psm_recursive_C / `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` |
| field #4 / local observation / psm_shared_device_reader / G4 +0x10 / 8 bytes / operation psm_shared_device_reader O2 / constant address / original guard C4 `true` | field #37 / psm_weapon_guarded_caller / G7 +0x10 / 8 bytes (delta +0x0, may; constant address; context C76: value:v3[unique:9576712:4] == const:3:4) | psm_weapon_guarded_caller O8 -> psm_shared_device_reader O8 | C28 / psm_weapon_guarded_caller / `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` |
| field #4 / local observation / psm_shared_device_reader / G4 +0x10 / 8 bytes / operation psm_shared_device_reader O2 / constant address / original guard C4 `true` | field #38 / psm_tool_guarded_caller / G21 +0x10 / 8 bytes (delta +0x0, may; constant address; context C77: value:v3[unique:9580808:4] == const:4:4) | psm_tool_guarded_caller O8 -> psm_shared_device_reader O8 | C35 / psm_tool_guarded_caller / `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` |
| field #6 / local observation / psm_shared_device_reader / G4 +0x18 / 8 bytes / operation psm_shared_device_reader O6 / constant address / original guard C4 `true` | field #39 / psm_weapon_guarded_caller / G7 +0x18 / 8 bytes (delta +0x0, may; constant address; context C76: value:v3[unique:9576712:4] == const:3:4) | psm_weapon_guarded_caller O8 -> psm_shared_device_reader O8 | C28 / psm_weapon_guarded_caller / `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` |
| field #6 / local observation / psm_shared_device_reader / G4 +0x18 / 8 bytes / operation psm_shared_device_reader O6 / constant address / original guard C4 `true` | field #40 / psm_tool_guarded_caller / G21 +0x18 / 8 bytes (delta +0x0, may; constant address; context C77: value:v3[unique:9580808:4] == const:4:4) | psm_tool_guarded_caller O8 -> psm_shared_device_reader O8 | C35 / psm_tool_guarded_caller / `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` |
| field #7 / local observation / psm_recursive_C / G6 +0x20 / 4 bytes / operation psm_recursive_C O2 / constant address / original guard C5 `true` | field #41 / psm_recursive_B / G16 +0x20 / 4 bytes (delta +0x0, may; constant address; context C78: true) | psm_recursive_B O5 -> psm_recursive_C O5 | C32 / psm_recursive_B / `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` |
| field #15 / local observation / psm_shared_object_reader / G14 +0x18 / 8 bytes / operation psm_shared_object_reader O2 / constant address / original guard C13 `true` | field #42 / psm_unknown_guard_caller / G23 +0x18 / 8 bytes (delta +0x0, may; constant address; context C79: true) | psm_unknown_guard_caller O2 -> psm_shared_object_reader O15 | C21 / psm_unknown_guard_caller / `callsite(psm-function-sha256-v1-0046ffaffefdd7c4176415501461e62b8a82d13834b58333b06d8fa8e1b46b31,op=2) && (true)` |
| field #15 / local observation / psm_shared_object_reader / G14 +0x18 / 8 bytes / operation psm_shared_object_reader O2 / constant address / original guard C13 `true` | field #43 / psm_shared_object_relay / G27 +0x18 / 8 bytes (delta +0x0, may; constant address; context C80: true) | psm_shared_object_relay O2 -> psm_shared_object_reader O15 | C22 / psm_shared_object_relay / `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` |
| field #15 / local observation / psm_shared_object_reader / G14 +0x18 / 8 bytes / operation psm_shared_object_reader O2 / constant address / original guard C13 `true` | field #44 / psm_adjusted_object_relay / G36 +0x28 / 8 bytes (delta +0x10, may; constant address; context C81: true) | psm_adjusted_object_relay O2 -> psm_shared_object_reader O15 | C25 / psm_adjusted_object_relay / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` |
| field #15 / local observation / psm_shared_object_reader / G14 +0x18 / 8 bytes / operation psm_shared_object_reader O2 / constant address / original guard C13 `true` | field #45 / psm_ped_guarded_caller / G9 +0x18 / 8 bytes (delta +0x0, may; constant address; context C82: value:v3[unique:9511176:4] == const:2:4) | psm_ped_guarded_caller O8 -> psm_shared_object_reader O15 | C29 / psm_ped_guarded_caller / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` |
| field #15 / local observation / psm_shared_object_reader / G14 +0x18 / 8 bytes / operation psm_shared_object_reader O2 / constant address / original guard C13 `true` | field #46 / psm_vehicle_guarded_caller / G19 +0x18 / 8 bytes (delta +0x0, may; constant address; context C83: value:v3[unique:9507080:4] == const:1:4) | psm_vehicle_guarded_caller O8 -> psm_shared_object_reader O15 | C34 / psm_vehicle_guarded_caller / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` |
| field #16 / local observation / psm_shared_object_reader / G14 +0x10 / 8 bytes / operation psm_shared_object_reader O4 / constant address / original guard C13 `true` | field #47 / psm_unknown_guard_caller / G23 +0x10 / 8 bytes (delta +0x0, may; constant address; context C79: true) | psm_unknown_guard_caller O2 -> psm_shared_object_reader O15 | C21 / psm_unknown_guard_caller / `callsite(psm-function-sha256-v1-0046ffaffefdd7c4176415501461e62b8a82d13834b58333b06d8fa8e1b46b31,op=2) && (true)` |
| field #16 / local observation / psm_shared_object_reader / G14 +0x10 / 8 bytes / operation psm_shared_object_reader O4 / constant address / original guard C13 `true` | field #48 / psm_shared_object_relay / G27 +0x10 / 8 bytes (delta +0x0, may; constant address; context C80: true) | psm_shared_object_relay O2 -> psm_shared_object_reader O15 | C22 / psm_shared_object_relay / `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` |
| field #16 / local observation / psm_shared_object_reader / G14 +0x10 / 8 bytes / operation psm_shared_object_reader O4 / constant address / original guard C13 `true` | field #49 / psm_adjusted_object_relay / G36 +0x20 / 8 bytes (delta +0x10, may; constant address; context C81: true) | psm_adjusted_object_relay O2 -> psm_shared_object_reader O15 | C25 / psm_adjusted_object_relay / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` |
| field #16 / local observation / psm_shared_object_reader / G14 +0x10 / 8 bytes / operation psm_shared_object_reader O4 / constant address / original guard C13 `true` | field #50 / psm_ped_guarded_caller / G9 +0x10 / 8 bytes (delta +0x0, may; constant address; context C82: value:v3[unique:9511176:4] == const:2:4) | psm_ped_guarded_caller O8 -> psm_shared_object_reader O15 | C29 / psm_ped_guarded_caller / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` |
| field #16 / local observation / psm_shared_object_reader / G14 +0x10 / 8 bytes / operation psm_shared_object_reader O4 / constant address / original guard C13 `true` | field #51 / psm_vehicle_guarded_caller / G19 +0x10 / 8 bytes (delta +0x0, may; constant address; context C83: value:v3[unique:9507080:4] == const:1:4) | psm_vehicle_guarded_caller O8 -> psm_shared_object_reader O15 | C34 / psm_vehicle_guarded_caller / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` |
| field #18 / local observation / psm_shared_object_reader / G14 +0x40 / 4 bytes / operation psm_shared_object_reader O10 / index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O244 (psm_shared_object_reader / V21)) * +0x4 bytes / original guard C13 `true` | field #52 / psm_unknown_guard_caller / G23 +0x40 / 4 bytes (delta +0x0, may; index terms: O351 (psm_unknown_guard_caller / V9223372036854776159) * +0x4 bytes; context C79: true) | psm_unknown_guard_caller O2 -> psm_shared_object_reader O15 | C21 / psm_unknown_guard_caller / `callsite(psm-function-sha256-v1-0046ffaffefdd7c4176415501461e62b8a82d13834b58333b06d8fa8e1b46b31,op=2) && (true)` |
| field #18 / local observation / psm_shared_object_reader / G14 +0x40 / 4 bytes / operation psm_shared_object_reader O10 / index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O244 (psm_shared_object_reader / V21)) * +0x4 bytes / original guard C13 `true` | field #53 / psm_shared_object_relay / G27 +0x40 / 4 bytes (delta +0x0, may; index terms: O352 (psm_shared_object_relay / V9223372036854776160) * +0x4 bytes; context C80: true) | psm_shared_object_relay O2 -> psm_shared_object_reader O15 | C22 / psm_shared_object_relay / `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` |
| field #18 / local observation / psm_shared_object_reader / G14 +0x40 / 4 bytes / operation psm_shared_object_reader O10 / index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O244 (psm_shared_object_reader / V21)) * +0x4 bytes / original guard C13 `true` | field #54 / psm_adjusted_object_relay / G36 +0x50 / 4 bytes (delta +0x10, may; index terms: O354 (psm_adjusted_object_relay / V9223372036854776162) * +0x4 bytes; context C81: true) | psm_adjusted_object_relay O2 -> psm_shared_object_reader O15 | C25 / psm_adjusted_object_relay / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` |
| field #18 / local observation / psm_shared_object_reader / G14 +0x40 / 4 bytes / operation psm_shared_object_reader O10 / index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O244 (psm_shared_object_reader / V21)) * +0x4 bytes / original guard C13 `true` | field #55 / psm_ped_guarded_caller / G9 +0x40 / 4 bytes (delta +0x0, may; index terms: O355 (psm_ped_guarded_caller / V9223372036854776163) * +0x4 bytes; context C82: value:v3[unique:9511176:4] == const:2:4) | psm_ped_guarded_caller O8 -> psm_shared_object_reader O15 | C29 / psm_ped_guarded_caller / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` |
| field #18 / local observation / psm_shared_object_reader / G14 +0x40 / 4 bytes / operation psm_shared_object_reader O10 / index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O244 (psm_shared_object_reader / V21)) * +0x4 bytes / original guard C13 `true` | field #56 / psm_vehicle_guarded_caller / G19 +0x40 / 4 bytes (delta +0x0, may; index terms: O357 (psm_vehicle_guarded_caller / V9223372036854776165) * +0x4 bytes; context C83: value:v3[unique:9507080:4] == const:1:4) | psm_vehicle_guarded_caller O8 -> psm_shared_object_reader O15 | C34 / psm_vehicle_guarded_caller / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` |
| field #19 / local observation / psm_shared_object_reader / G14 +0x38 / 4 bytes / operation psm_shared_object_reader O13 / constant address / original guard C13 `true` | field #57 / psm_unknown_guard_caller / G23 +0x38 / 4 bytes (delta +0x0, may; constant address; context C79: true) | psm_unknown_guard_caller O2 -> psm_shared_object_reader O15 | C21 / psm_unknown_guard_caller / `callsite(psm-function-sha256-v1-0046ffaffefdd7c4176415501461e62b8a82d13834b58333b06d8fa8e1b46b31,op=2) && (true)` |
| field #19 / local observation / psm_shared_object_reader / G14 +0x38 / 4 bytes / operation psm_shared_object_reader O13 / constant address / original guard C13 `true` | field #58 / psm_shared_object_relay / G27 +0x38 / 4 bytes (delta +0x0, may; constant address; context C80: true) | psm_shared_object_relay O2 -> psm_shared_object_reader O15 | C22 / psm_shared_object_relay / `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` |
| field #19 / local observation / psm_shared_object_reader / G14 +0x38 / 4 bytes / operation psm_shared_object_reader O13 / constant address / original guard C13 `true` | field #59 / psm_adjusted_object_relay / G36 +0x48 / 4 bytes (delta +0x10, may; constant address; context C81: true) | psm_adjusted_object_relay O2 -> psm_shared_object_reader O15 | C25 / psm_adjusted_object_relay / `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` |
| field #19 / local observation / psm_shared_object_reader / G14 +0x38 / 4 bytes / operation psm_shared_object_reader O13 / constant address / original guard C13 `true` | field #60 / psm_ped_guarded_caller / G9 +0x38 / 4 bytes (delta +0x0, may; constant address; context C82: value:v3[unique:9511176:4] == const:2:4) | psm_ped_guarded_caller O8 -> psm_shared_object_reader O15 | C29 / psm_ped_guarded_caller / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` |
| field #19 / local observation / psm_shared_object_reader / G14 +0x38 / 4 bytes / operation psm_shared_object_reader O13 / constant address / original guard C13 `true` | field #61 / psm_vehicle_guarded_caller / G19 +0x38 / 4 bytes (delta +0x0, may; constant address; context C83: value:v3[unique:9507080:4] == const:1:4) | psm_vehicle_guarded_caller O8 -> psm_shared_object_reader O15 | C34 / psm_vehicle_guarded_caller / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` |
| field #20 / local observation / psm_recursive_B / G16 +0x18 / 4 bytes / operation psm_recursive_B O2 / constant address / original guard C14 `true` | field #62 / psm_recursive_A / G3 +0x18 / 4 bytes (delta +0x0, may; constant address; context C84: value:v2[unique:9523464:4] != const:0:4) | psm_recursive_A O5 -> psm_recursive_B O5 | C24 / psm_recursive_A / `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` |
| field #36 / immediate parent #3 / psm_recursive_C / G6 +0x8 / 4 bytes / operation psm_recursive_A O2 / constant address / original guard C3 `true` | field #63 / psm_recursive_B / G16 +0x8 / 4 bytes (delta +0x0, may; constant address; context C85: true) | psm_recursive_B O5 -> psm_recursive_C O5 | C32 / psm_recursive_B / `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` |
| field #41 / immediate parent #7 / psm_recursive_B / G16 +0x20 / 4 bytes / operation psm_recursive_C O2 / constant address / original guard C5 `true` | field #64 / psm_recursive_A / G3 +0x20 / 4 bytes (delta +0x0, may; constant address; context C86: value:v2[unique:9523464:4] != const:0:4) | psm_recursive_A O5 -> psm_recursive_B O5 | C24 / psm_recursive_A / `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` |
| field #43 / immediate parent #15 / psm_shared_object_relay / G27 +0x18 / 8 bytes / operation psm_shared_object_reader O2 / constant address / original guard C13 `true` | field #65 / psm_vehicle_relay_guarded_caller / G1 +0x18 / 8 bytes (delta +0x0, may; constant address; context C87: value:v3[unique:9552136:4] == const:1:4) | psm_vehicle_relay_guarded_caller O8 -> psm_shared_object_relay O2 | C23 / psm_vehicle_relay_guarded_caller / `callsite(psm-function-sha256-v1-37476905cdc2170b330db3a5b85aae1af58a15d3c351e69665cea61a4a340a7a,op=6) && (value:v3[unique:slot1:4] == const:1:4)` |
| field #44 / immediate parent #15 / psm_adjusted_object_relay / G36 +0x28 / 8 bytes / operation psm_shared_object_reader O2 / constant address / original guard C13 `true` | field #66 / psm_ped_adjusted_relay_caller / G12 +0x28 / 8 bytes (delta +0x0, may; constant address; context C88: value:v3[unique:9556232:4] == const:2:4) | psm_ped_adjusted_relay_caller O8 -> psm_adjusted_object_relay O3 | C31 / psm_ped_adjusted_relay_caller / `callsite(psm-function-sha256-v1-828119432484e6422dd94ca20c641fabd924fdb3aef1818d53c51f29b100a132,op=6) && (value:v3[unique:slot1:4] == const:2:4)` |
| field #48 / immediate parent #16 / psm_shared_object_relay / G27 +0x10 / 8 bytes / operation psm_shared_object_reader O4 / constant address / original guard C13 `true` | field #67 / psm_vehicle_relay_guarded_caller / G1 +0x10 / 8 bytes (delta +0x0, may; constant address; context C87: value:v3[unique:9552136:4] == const:1:4) | psm_vehicle_relay_guarded_caller O8 -> psm_shared_object_relay O2 | C23 / psm_vehicle_relay_guarded_caller / `callsite(psm-function-sha256-v1-37476905cdc2170b330db3a5b85aae1af58a15d3c351e69665cea61a4a340a7a,op=6) && (value:v3[unique:slot1:4] == const:1:4)` |
| field #49 / immediate parent #16 / psm_adjusted_object_relay / G36 +0x20 / 8 bytes / operation psm_shared_object_reader O4 / constant address / original guard C13 `true` | field #68 / psm_ped_adjusted_relay_caller / G12 +0x20 / 8 bytes (delta +0x0, may; constant address; context C88: value:v3[unique:9556232:4] == const:2:4) | psm_ped_adjusted_relay_caller O8 -> psm_adjusted_object_relay O3 | C31 / psm_ped_adjusted_relay_caller / `callsite(psm-function-sha256-v1-828119432484e6422dd94ca20c641fabd924fdb3aef1818d53c51f29b100a132,op=6) && (value:v3[unique:slot1:4] == const:2:4)` |
| field #53 / immediate parent #18 / psm_shared_object_relay / G27 +0x40 / 4 bytes / operation psm_shared_object_reader O10 / index terms: O352 (psm_shared_object_relay / V9223372036854776160) * +0x4 bytes / original guard C13 `true` | field #69 / psm_vehicle_relay_guarded_caller / G1 +0x40 / 4 bytes (delta +0x0, may; index terms: O353 (psm_vehicle_relay_guarded_caller / V9223372036854776161) * +0x4 bytes; context C87: value:v3[unique:9552136:4] == const:1:4) | psm_vehicle_relay_guarded_caller O8 -> psm_shared_object_relay O2 | C23 / psm_vehicle_relay_guarded_caller / `callsite(psm-function-sha256-v1-37476905cdc2170b330db3a5b85aae1af58a15d3c351e69665cea61a4a340a7a,op=6) && (value:v3[unique:slot1:4] == const:1:4)` |
| field #54 / immediate parent #18 / psm_adjusted_object_relay / G36 +0x50 / 4 bytes / operation psm_shared_object_reader O10 / index terms: O354 (psm_adjusted_object_relay / V9223372036854776162) * +0x4 bytes / original guard C13 `true` | field #70 / psm_ped_adjusted_relay_caller / G12 +0x50 / 4 bytes (delta +0x0, may; index terms: O356 (psm_ped_adjusted_relay_caller / V9223372036854776164) * +0x4 bytes; context C88: value:v3[unique:9556232:4] == const:2:4) | psm_ped_adjusted_relay_caller O8 -> psm_adjusted_object_relay O3 | C31 / psm_ped_adjusted_relay_caller / `callsite(psm-function-sha256-v1-828119432484e6422dd94ca20c641fabd924fdb3aef1818d53c51f29b100a132,op=6) && (value:v3[unique:slot1:4] == const:2:4)` |
| field #58 / immediate parent #19 / psm_shared_object_relay / G27 +0x38 / 4 bytes / operation psm_shared_object_reader O13 / constant address / original guard C13 `true` | field #71 / psm_vehicle_relay_guarded_caller / G1 +0x38 / 4 bytes (delta +0x0, may; constant address; context C87: value:v3[unique:9552136:4] == const:1:4) | psm_vehicle_relay_guarded_caller O8 -> psm_shared_object_relay O2 | C23 / psm_vehicle_relay_guarded_caller / `callsite(psm-function-sha256-v1-37476905cdc2170b330db3a5b85aae1af58a15d3c351e69665cea61a4a340a7a,op=6) && (value:v3[unique:slot1:4] == const:1:4)` |
| field #59 / immediate parent #19 / psm_adjusted_object_relay / G36 +0x48 / 4 bytes / operation psm_shared_object_reader O13 / constant address / original guard C13 `true` | field #72 / psm_ped_adjusted_relay_caller / G12 +0x48 / 4 bytes (delta +0x0, may; constant address; context C88: value:v3[unique:9556232:4] == const:2:4) | psm_ped_adjusted_relay_caller O8 -> psm_adjusted_object_relay O3 | C31 / psm_ped_adjusted_relay_caller / `callsite(psm-function-sha256-v1-828119432484e6422dd94ca20c641fabd924fdb3aef1818d53c51f29b100a132,op=6) && (value:v3[unique:slot1:4] == const:2:4)` |
| field #62 / immediate parent #20 / psm_recursive_A / G3 +0x18 / 4 bytes / operation psm_recursive_B O2 / constant address / original guard C14 `true` | field #73 / psm_recursive_C / G6 +0x18 / 4 bytes (delta +0x0, may; constant address; context C89: value:v2[unique:9523464:4] != const:0:4) | psm_recursive_C O5 -> psm_recursive_A O5 | C26 / psm_recursive_C / `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` |
| field #63 / immediate parent #36 / psm_recursive_B / G16 +0x8 / 4 bytes / operation psm_recursive_A O2 / constant address / original guard C3 `true` | — | psm_recursive_A O5 -> psm_recursive_B O5 | C24 / psm_recursive_A / `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` |
| field #64 / immediate parent #41 / psm_recursive_A / G3 +0x20 / 4 bytes / operation psm_recursive_C O2 / constant address / original guard C5 `true` | — | psm_recursive_C O5 -> psm_recursive_A O5 | C26 / psm_recursive_C / `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` |
| field #73 / immediate parent #62 / psm_recursive_C / G6 +0x18 / 4 bytes / operation psm_recursive_B O2 / constant address / original guard C14 `true` | — | psm_recursive_B O5 -> psm_recursive_C O5 | C32 / psm_recursive_B / `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F3 | - | B1 | e2 | `==` | O42 (32) | O50 (32) | O32 | may |
| C7 | 0 | yes | F8 | - | B1 | e2 | `==` | O131 (32) | O139 (32) | O121 | may |
| C9 | 0 | yes | F9 | - | B1 | e2 | `==` | O156 (32) | O164 (32) | O146 | may |
| C12 | 0 | yes | F11 | - | B1 | e2 | `==` | O195 (32) | O203 (32) | O185 | may |
| C18 | 0 | yes | F16 | - | B1 | e2 | `==` | O312 (32) | O320 (32) | O302 | may |
| C20 | 0 | yes | F17 | - | B1 | e2 | `==` | O337 (32) | O345 (32) | O327 | may |
| C21 | 0 | yes | F0 | O238 | - | - | No typed atoms | - | - | - | - |
| C22 | 0 | yes | F2 | O238 | - | - | No typed atoms | - | - | - | - |
| C23 | 0 | yes | F3 | O42 | B1 | e2 | `==` | O42 (32) | O50 (32) | O32 | may |
| C24 | 0 | yes | F4 | O64 | B1 | e3 | `!=` | O64 (32) | O70 (32) | O57 | may |
| C25 | 0 | yes | F6 | O238 | - | - | No typed atoms | - | - | - | - |
| C26 | 0 | yes | F7 | O67 | - | - | No typed atoms | - | - | - | - |
| C27 | 0 | yes | F7 | O110 | - | - | No typed atoms | - | - | - | - |
| C28 | 0 | yes | F8 | O131 | B1 | e2 | `==` | O131 (32) | O139 (32) | O121 | may |
| C29 | 0 | yes | F9 | O156 | B1 | e2 | `==` | O156 (32) | O164 (32) | O146 | may |
| C30 | 0 | yes | F10 | O14 | - | - | No typed atoms | - | - | - | - |
| C31 | 0 | yes | F11 | O195 | B1 | e2 | `==` | O195 (32) | O203 (32) | O185 | may |
| C32 | 0 | yes | F13 | O114 | - | - | No typed atoms | - | - | - | - |
| C33 | 0 | yes | F13 | O254 | - | - | No typed atoms | - | - | - | - |
| C34 | 0 | yes | F16 | O312 | B1 | e2 | `==` | O312 (32) | O320 (32) | O302 | may |
| C35 | 0 | yes | F17 | O337 | B1 | e2 | `==` | O337 (32) | O345 (32) | O327 | may |
| C39 | 0 | yes | F3 | - | B1 | e2 | `==` | O42 (32) | O50 (32) | O32 | may |
| C40 | 0 | yes | F3 | - | B1 | e2 | `==` | O42 (32) | O50 (32) | O32 | may |
| C48 | 0 | yes | F8 | - | B1 | e2 | `==` | O131 (32) | O139 (32) | O121 | may |
| C49 | 0 | yes | F8 | - | B1 | e2 | `==` | O131 (32) | O139 (32) | O121 | may |
| C51 | 0 | yes | F9 | - | B1 | e2 | `==` | O156 (32) | O164 (32) | O146 | may |
| C52 | 0 | yes | F9 | - | B1 | e2 | `==` | O156 (32) | O164 (32) | O146 | may |
| C55 | 0 | yes | F11 | - | B1 | e2 | `==` | O195 (32) | O203 (32) | O185 | may |
| C56 | 0 | yes | F11 | - | B1 | e2 | `==` | O195 (32) | O203 (32) | O185 | may |
| C69 | 0 | yes | F16 | - | B1 | e2 | `==` | O312 (32) | O320 (32) | O302 | may |
| C70 | 0 | yes | F16 | - | B1 | e2 | `==` | O312 (32) | O320 (32) | O302 | may |
| C72 | 0 | yes | F17 | - | B1 | e2 | `==` | O337 (32) | O345 (32) | O327 | may |
| C73 | 0 | yes | F17 | - | B1 | e2 | `==` | O337 (32) | O345 (32) | O327 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C74 | C0 | psm_stack_pointer_callee / F1 | `true` |
| C74 | C30 | psm_stack_pointer_caller / F10 | `callsite(psm-function-sha256-v1-7ac855b7f546f646ccebd3cdf78734155ff1abcaf7b5d523b9cf01ee214966d5,op=4) && (true)` |
| C75 | C3 | psm_recursive_A / F4 | `true` |
| C75 | C26 | psm_recursive_C / F7 | `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` |
| C76 | C4 | psm_shared_device_reader / F5 | `true` |
| C76 | C28 | psm_weapon_guarded_caller / F8 | `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` |
| C77 | C4 | psm_shared_device_reader / F5 | `true` |
| C77 | C35 | psm_tool_guarded_caller / F17 | `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` |
| C78 | C5 | psm_recursive_C / F7 | `true` |
| C78 | C32 | psm_recursive_B / F13 | `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` |
| C79 | C13 | psm_shared_object_reader / F12 | `true` |
| C79 | C21 | psm_unknown_guard_caller / F0 | `callsite(psm-function-sha256-v1-0046ffaffefdd7c4176415501461e62b8a82d13834b58333b06d8fa8e1b46b31,op=2) && (true)` |
| C80 | C13 | psm_shared_object_reader / F12 | `true` |
| C80 | C22 | psm_shared_object_relay / F2 | `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` |
| C81 | C13 | psm_shared_object_reader / F12 | `true` |
| C81 | C25 | psm_adjusted_object_relay / F6 | `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` |
| C82 | C13 | psm_shared_object_reader / F12 | `true` |
| C82 | C29 | psm_ped_guarded_caller / F9 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` |
| C83 | C13 | psm_shared_object_reader / F12 | `true` |
| C83 | C34 | psm_vehicle_guarded_caller / F16 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` |
| C84 | C14 | psm_recursive_B / F13 | `true` |
| C84 | C24 | psm_recursive_A / F4 | `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` |
| C85 | C32 | psm_recursive_B / F13 | `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` |
| C85 | C75 | function-neutral | `projected F7 AND(context#26, context#3)` |
| C86 | C24 | psm_recursive_A / F4 | `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` |
| C86 | C78 | function-neutral | `projected F13 AND(context#32, context#5)` |
| C87 | C23 | psm_vehicle_relay_guarded_caller / F3 | `callsite(psm-function-sha256-v1-37476905cdc2170b330db3a5b85aae1af58a15d3c351e69665cea61a4a340a7a,op=6) && (value:v3[unique:slot1:4] == const:1:4)` |
| C87 | C80 | function-neutral | `projected F2 AND(context#22, context#13)` |
| C88 | C31 | psm_ped_adjusted_relay_caller / F11 | `callsite(psm-function-sha256-v1-828119432484e6422dd94ca20c641fabd924fdb3aef1818d53c51f29b100a132,op=6) && (value:v3[unique:slot1:4] == const:2:4)` |
| C88 | C81 | function-neutral | `projected F6 AND(context#25, context#13)` |
| C89 | C26 | psm_recursive_C / F7 | `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` |
| C89 | C84 | function-neutral | `projected F4 AND(context#24, context#14)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O351 | F0 | `register:0x10:4` |
| O352 | F2 | `register:0x10:4` |
| O353 | F3 | `register:0x10:4` |
| O354 | F6 | `register:0x10:4` |
| O355 | F9 | `register:0x10:4` |
| O356 | F11 | `register:0x10:4` |
| O357 | F16 | `register:0x10:4` |
```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O13["F1 / V1"]
  O14["F1 / V2"]
  O15["F1 / V3"]
  O16["F1 / V4"]
  O17["F1 / V5"]
  O18["F1 / V6"]
  O19["F1 / V7"]
  O20["F1 / V8"]
  O21["F1 / V9"]
  O26["F2 / V1"]
  O27["F2 / V2"]
  O40["F3 / V1"]
  O41["F3 / V2"]
  O42["F3 / V3"]
  O43["F3 / V4"]
  O44["F3 / V5"]
  O45["F3 / V6"]
  O46["F3 / V7"]
  O47["F3 / V8"]
  O48["F3 / V9"]
  O49["F3 / V10"]
  O50["F3 / V11"]
  O54["F3 / V15"]
  O63["F4 / V1"]
  O64["F4 / V2"]
  O65["F4 / V3"]
  O66["F4 / V4"]
  O67["F4 / V5"]
  O68["F4 / V6"]
  O69["F4 / V7"]
  O70["F4 / V8"]
  O73["F4 / V11"]
  O82["F5 / V1"]
  O83["F5 / V2"]
  O84["F5 / V3"]
  O85["F5 / V4"]
  O86["F5 / V5"]
  O87["F5 / V6"]
  O88["F5 / V7"]
  O89["F5 / V8"]
  O90["F5 / V9"]
  O91["F5 / V10"]
  O92["F5 / V11"]
  O93["F5 / V12"]
  O99["F6 / V1"]
  O100["F6 / V2"]
  O101["F6 / V3"]
  O102["F6 / V4"]
  O110["F7 / V1"]
  O111["F7 / V2"]
  O112["F7 / V3"]
  O113["F7 / V4"]
  O114["F7 / V5"]
  O115["F7 / V6"]
  O116["F7 / V7"]
  O129["F8 / V1"]
  O130["F8 / V2"]
  O131["F8 / V3"]
  O132["F8 / V4"]
  O133["F8 / V5"]
  O134["F8 / V6"]
  O135["F8 / V7"]
  O136["F8 / V8"]
  O137["F8 / V9"]
  O138["F8 / V10"]
  O139["F8 / V11"]
  O143["F8 / V15"]
  O154["F9 / V1"]
  O155["F9 / V2"]
  O156["F9 / V3"]
  O157["F9 / V4"]
  O158["F9 / V5"]
  O159["F9 / V6"]
  O160["F9 / V7"]
  O161["F9 / V8"]
  O162["F9 / V9"]
  O163["F9 / V10"]
  O164["F9 / V11"]
  O168["F9 / V15"]
  O169["F9 / V16"]
  O175["F10 / V1"]
  O176["F10 / V2"]
  O177["F10 / V3"]
  O178["F10 / V4"]
  O179["F10 / V5"]
  O193["F11 / V1"]
  O194["F11 / V2"]
  O195["F11 / V3"]
  O196["F11 / V4"]
  O197["F11 / V5"]
  O198["F11 / V6"]
  O199["F11 / V7"]
  O200["F11 / V8"]
  O201["F11 / V9"]
  O202["F11 / V10"]
  O203["F11 / V11"]
  O207["F11 / V15"]
  O208["F11 / V16"]
  O224["F12 / V1"]
  O225["F12 / V2"]
  O226["F12 / V3"]
  O227["F12 / V4"]
  O228["F12 / V5"]
  O229["F12 / V6"]
  O230["F12 / V7"]
  O231["F12 / V8"]
  O232["F12 / V9"]
  O233["F12 / V10"]
  O234["F12 / V11"]
  O235["F12 / V12"]
  O236["F12 / V13"]
  O237["F12 / V14"]
  O238["F12 / V15"]
  O239["F12 / V16"]
  O240["F12 / V17"]
  O241["F12 / V18"]
  O242["F12 / V19"]
  O243["F12 / V20"]
  O244["F12 / V21"]
  O245["F12 / V22"]
  O246["F12 / V23"]
  O247["F12 / V24"]
  O254["F13 / V1"]
  O255["F13 / V2"]
  O256["F13 / V3"]
  O257["F13 / V4"]
  O258["F13 / V5"]
  O259["F13 / V6"]
  O260["F13 / V7"]
  O269["F14 / op7"]
  O272["F14 / V1"]
  O273["F14 / V2"]
  O274["F14 / V3"]
  O275["F14 / V4"]
  O276["F14 / V5"]
  O277["F14 / V6"]
  O278["F14 / V7"]
  O279["F14 / V8"]
  O280["F14 / V9"]
  O281["F14 / V10"]
  O282["F14 / V11"]
  O283["F14 / V12"]
  O284["F14 / V13"]
  O285["F14 / V14"]
  O292["F15 / V1"]
  O293["F15 / V2"]
  O294["F15 / V3"]
  O295["F15 / V4"]
  O296["F15 / V5"]
  O297["F15 / V6"]
  O298["F15 / V7"]
  O310["F16 / V1"]
  O311["F16 / V2"]
  O312["F16 / V3"]
  O313["F16 / V4"]
  O314["F16 / V5"]
  O315["F16 / V6"]
  O316["F16 / V7"]
  O317["F16 / V8"]
  O318["F16 / V9"]
  O319["F16 / V10"]
  O320["F16 / V11"]
  O324["F16 / V15"]
  O335["F17 / V1"]
  O336["F17 / V2"]
  O337["F17 / V3"]
  O338["F17 / V4"]
  O339["F17 / V5"]
  O340["F17 / V6"]
  O341["F17 / V7"]
  O342["F17 / V8"]
  O343["F17 / V9"]
  O344["F17 / V10"]
  O345["F17 / V11"]
  O349["F17 / V15"]
  O350["F17 / V16"]
  O351["F0 / implicit input register:0x10:4"]
  O352["F2 / implicit input register:0x10:4"]
  O353["F3 / implicit input register:0x10:4"]
  O354["F6 / implicit input register:0x10:4"]
  O355["F9 / implicit input register:0x10:4"]
  O356["F11 / implicit input register:0x10:4"]
  O357["F16 / implicit input register:0x10:4"]
  O14 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O15
  O47 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O31| O41
  O40 -->|address expression / delta +80 bytes / address calculation / unspecified to unspecified / c2 / boundary O37| O44
  O67 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O56| O63
  O89 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O75| O82
  O83 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O77| O84
  O89 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O79| O86
  O114 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O106| O111
  O136 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O120| O130
  O129 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c7 / boundary O126| O133
  O161 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O145| O155
  O154 -->|address expression / delta +88 bytes / address calculation / unspecified to unspecified / c9 / boundary O151| O158
  O178 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c10 / boundary O172| O176
  O200 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c11 / boundary O184| O194
  O193 -->|address expression / delta +88 bytes / address calculation / unspecified to unspecified / c12 / boundary O190| O197
  O238 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c13 / boundary O210| O224
  O238 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c13 / boundary O212| O226
  O227 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c13 / boundary O214| O228
  O238 -->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c13 / boundary O218| O230
  O238 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c13 / boundary O221| O234
  O234 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c13 / boundary O221| O235
  O258 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c14 / boundary O250| O255
  O279 -->|address expression / delta +96 bytes / address calculation / unspecified to unspecified / c15 / boundary O264| O272
  O279 -->|address expression / delta +112 bytes / address calculation / unspecified to unspecified / c15 / boundary O269| O277
  O295 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c16 / boundary O288| O292
  O295 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c16 / boundary O290| O294
  O317 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c17 / boundary O301| O311
  O310 -->|address expression / delta +80 bytes / address calculation / unspecified to unspecified / c18 / boundary O307| O314
  O342 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c19 / boundary O326| O336
  O335 -->|address expression / delta +36 bytes / address calculation / unspecified to unspecified / c20 / boundary O332| O339
  O177 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O170| O175
  O273 -->|exact bits / extraction / 32..64 to 0..32 / c- / boundary O265| O274
  O273 -->|exact bits / composition / 0..32 to 0..32 / c- / boundary O267| O276
  O273 -->|exact bits / composition / 64..128 to 64..128 / c- / boundary O267| O276
  O274 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O266| O275
  O275 -->|exact bits / composition / 0..32 to 32..64 / c- / boundary O267| O276
  O275 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O270| O278
  O276 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O269| O269
  O276 -->|exact bits / exact identity / 32..64 to 32..64 / c- / boundary O269| O269
  O276 -->|exact bits / exact identity / 64..128 to 64..128 / c- / boundary O269| O269
  O283 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O266| O275
  O4 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O3
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O13
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O13
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O14
  O13 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O14
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O15
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O15
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O10| O16
  O15 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O10| O16
  O16 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O11| O17
  O27 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O23| O26
  O47 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O30| O41
  O48 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O30| O41
  O49 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O31| O42
  O41 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O31| O42
  O42 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O32| O43
  O50 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O32| O43
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O36| O44
  O54 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O36| O44
  O49 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O37| O45
  O44 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O37| O45
  O45 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O38| O46
  O45 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O38| O46
  O49 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O38| O46
  O67 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O55| O63
  O68 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O55| O63
  O69 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O56| O64
  O63 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O56| O64
  O64 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O57| O65
  O70 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O57| O65
  O73 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O61| O66
  O89 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O74| O82
  O90 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O74| O82
  O91 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O75| O83
  O82 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O75| O83
  O83 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O76| O84
  O92 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O76| O84
  O91 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O77| O85
  O84 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O77| O85
  O89 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O78| O86
  O93 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O78| O86
  O91 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O79| O87
  O86 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O79| O87
  O87 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O80| O88
  O101 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O95| O99
  O102 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O95| O99
  O99 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O96| O100
  O114 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O105| O111
  O115 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O105| O111
  O116 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O106| O112
  O111 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O106| O112
  O110 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O108| O113
  O136 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O119| O130
  O137 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O119| O130
  O138 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O120| O131
  O130 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O120| O131
  O131 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O121| O132
  O139 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O121| O132
  O129 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O125| O133
  O143 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O125| O133
  O138 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O126| O134
  O133 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O126| O134
  O134 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O127| O135
  O134 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O127| O135
  O138 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O127| O135
  O161 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O144| O155
  O162 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O144| O155
  O163 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O145| O156
  O155 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O145| O156
  O156 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O146| O157
  O164 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O146| O157
  O154 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O150| O158
  O168 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O150| O158
  O163 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O151| O159
  O158 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O151| O159
  O159 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O152| O160
  O159 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O152| O160
  O169 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O152| O160
  O178 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O171| O176
  O179 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O171| O176
  O200 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O183| O194
  O201 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O183| O194
  O202 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O184| O195
  O194 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O184| O195
  O195 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O185| O196
  O203 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O185| O196
  O193 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O189| O197
  O207 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O189| O197
  O202 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O190| O198
  O197 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O190| O198
  O198 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O191| O199
  O198 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O191| O199
  O208 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O191| O199
  O238 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O209| O224
  O239 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O209| O224
  O240 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O210| O225
  O224 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O210| O225
  O238 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O211| O226
  O241 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O211| O226
  O240 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O212| O227
  O226 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O212| O227
  O227 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O213| O228
  O242 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O213| O228
  O240 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O214| O229
  O228 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O214| O229
  O238 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O215| O230
  O243 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O215| O230
  O244 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O216| O231
  O245 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O216| O231
  O230 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O217| O232
  O231 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O217| O232
  O240 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O218| O233
  O232 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O218| O233
  O238 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O219| O234
  O246 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O219| O234
  O234 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O220| O235
  O247 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O220| O235
  O240 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O221| O236
  O235 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O221| O236
  O225 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O222| O237
  O258 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O249| O255
  O259 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O249| O255
  O260 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O250| O256
  O255 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O250| O256
  O254 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O252| O257
  O279 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O263| O272
  O280 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O263| O272
  O281 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O264| O273
  O272 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O264| O273
  O273 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O265| O274
  O282 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O265| O274
  O274 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O266| O275
  O283 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O266| O275
  O273 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O267| O276
  O275 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O267| O276
  O284 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O267| O276
  O279 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O268| O277
  O285 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O268| O277
  O295 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O287| O292
  O296 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O287| O292
  O297 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O288| O293
  O292 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O288| O293
  O295 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O289| O294
  O298 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O289| O294
  O317 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O300| O311
  O318 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O300| O311
  O319 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O301| O312
  O311 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O301| O312
  O312 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O302| O313
  O320 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O302| O313
  O310 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O306| O314
  O324 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O306| O314
  O319 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O307| O315
  O314 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O307| O315
  O315 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O308| O316
  O315 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O308| O316
  O319 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O308| O316
  O342 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O325| O336
  O343 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O325| O336
  O344 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O326| O337
  O336 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O326| O337
  O337 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O327| O338
  O345 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O327| O338
  O335 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O331| O339
  O349 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O331| O339
  O344 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O332| O340
  O339 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O332| O340
  O340 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O333| O341
  O340 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O333| O341
  O350 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O333| O341
  O4 -.->|call argument / call argument transfer / 0..64 to 0..64 / c21 / boundary O1| O238
  O4 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c21 / boundary O1| O238
  O351 -.->|call argument / call argument transfer / 0..32 to 0..32 / c21 / boundary O1| O244
  O351 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c21 / boundary O1| O244
  O27 -.->|call argument / call argument transfer / 0..64 to 0..64 / c22 / boundary O24| O238
  O27 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c22 / boundary O24| O238
  O352 -.->|call argument / call argument transfer / 0..32 to 0..32 / c22 / boundary O24| O244
  O352 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c22 / boundary O24| O244
  O47 -.->|call argument / call argument transfer / 0..64 to 0..64 / c23 / boundary O35| O27
  O47 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c23 / boundary O35| O27
  O353 -.->|call argument / call argument transfer / 0..32 to 0..32 / c23 / boundary O35| O352
  O353 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c23 / boundary O35| O352
  O67 -.->|call argument / call argument transfer / 0..64 to 0..64 / c24 / boundary O59| O258
  O67 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c24 / boundary O59| O258
  O100 -.->|call argument / call argument transfer / 0..64 to 0..64 / c25 / boundary O97| O238
  O100 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c25 / boundary O97| O238
  O101 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c25 / boundary O97| O99
  O354 -.->|call argument / call argument transfer / 0..32 to 0..32 / c25 / boundary O97| O244
  O354 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c25 / boundary O97| O244
  O114 -.->|call argument / call argument transfer / 0..64 to 0..64 / c26 / boundary O107| O67
  O114 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c26 / boundary O107| O67
  O66 -.->|call return / call return transfer / 0..64 to 0..64 / c27 / boundary O107| O110
  O66 -.->|exact bits / call return transfer / 0..64 to 0..64 / c27 / boundary O107| O110
  O136 -.->|call argument / call argument transfer / 0..64 to 0..64 / c28 / boundary O124| O89
  O136 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c28 / boundary O124| O89
  O161 -.->|call argument / call argument transfer / 0..64 to 0..64 / c29 / boundary O149| O238
  O161 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c29 / boundary O149| O238
  O355 -.->|call argument / call argument transfer / 0..32 to 0..32 / c29 / boundary O149| O244
  O355 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c29 / boundary O149| O244
  O175 -.->|call argument / call argument transfer / 0..64 to 0..64 / c30 / boundary O173| O14
  O175 -->|exact bits / call argument transfer / 0..64 to 0..64 / c30 / boundary O173| O14
  O200 -.->|call argument / call argument transfer / 0..64 to 0..64 / c31 / boundary O188| O101
  O200 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c31 / boundary O188| O101
  O356 -.->|call argument / call argument transfer / 0..32 to 0..32 / c31 / boundary O188| O354
  O356 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c31 / boundary O188| O354
  O258 -.->|call argument / call argument transfer / 0..64 to 0..64 / c32 / boundary O251| O114
  O258 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c32 / boundary O251| O114
  O66 -.->|call return / call return transfer / 0..64 to 0..64 / c33 / boundary O251| O254
  O66 -.->|exact bits / call return transfer / 0..64 to 0..64 / c33 / boundary O251| O254
  O317 -.->|call argument / call argument transfer / 0..64 to 0..64 / c34 / boundary O305| O238
  O317 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c34 / boundary O305| O238
  O357 -.->|call argument / call argument transfer / 0..32 to 0..32 / c34 / boundary O305| O244
  O357 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c34 / boundary O305| O244
  O342 -.->|call argument / call argument transfer / 0..64 to 0..64 / c35 / boundary O330| O89
  O342 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c35 / boundary O330| O89
  O177 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O170| O175
  O27 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O23| O26
  O99 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O96| O100
  O4 -.->|same object / call argument transfer / 0..64 to 0..64 / c21 / boundary O1| O238
  O27 -.->|same object / call argument transfer / 0..64 to 0..64 / c22 / boundary O24| O238
  O47 -.->|same object / call argument transfer / 0..64 to 0..64 / c23 / boundary O35| O27
  O67 -.->|same object / call argument transfer / 0..64 to 0..64 / c24 / boundary O59| O258
  O100 -.->|same object / call argument transfer / 0..64 to 0..64 / c25 / boundary O97| O238
  O114 -.->|same object / call argument transfer / 0..64 to 0..64 / c26 / boundary O107| O67
  O136 -.->|same object / call argument transfer / 0..64 to 0..64 / c28 / boundary O124| O89
  O161 -.->|same object / call argument transfer / 0..64 to 0..64 / c29 / boundary O149| O238
  O175 -.->|same object / call argument transfer / 0..64 to 0..64 / c30 / boundary O173| O14
  O200 -.->|same object / call argument transfer / 0..64 to 0..64 / c31 / boundary O188| O101
  O258 -.->|same object / call argument transfer / 0..64 to 0..64 / c32 / boundary O251| O114
  O317 -.->|same object / call argument transfer / 0..64 to 0..64 / c34 / boundary O305| O238
  O342 -.->|same object / call argument transfer / 0..64 to 0..64 / c35 / boundary O330| O89
  O14 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O15
  O47 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O31| O41
  O40 -->|subobject / delta +80 bytes / address calculation / unspecified to unspecified / c2 / boundary O37| O44
  O67 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O56| O63
  O89 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O75| O82
  O83 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O77| O84
  O89 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O79| O86
  O114 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O106| O111
  O136 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O120| O130
  O129 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c7 / boundary O126| O133
  O161 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O145| O155
  O154 -->|subobject / delta +88 bytes / address calculation / unspecified to unspecified / c9 / boundary O151| O158
  O178 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c10 / boundary O172| O176
  O200 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c11 / boundary O184| O194
  O193 -->|subobject / delta +88 bytes / address calculation / unspecified to unspecified / c12 / boundary O190| O197
  O238 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c13 / boundary O210| O224
  O238 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c13 / boundary O212| O226
  O227 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c13 / boundary O214| O228
  O238 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c13 / boundary O218| O230
  O238 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c13 / boundary O221| O234
  O234 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c13 / boundary O221| O235
  O258 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c14 / boundary O250| O255
  O279 -->|subobject / delta +96 bytes / address calculation / unspecified to unspecified / c15 / boundary O264| O272
  O279 -->|subobject / delta +112 bytes / address calculation / unspecified to unspecified / c15 / boundary O269| O277
  O295 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c16 / boundary O290| O294
  O317 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c17 / boundary O301| O311
  O310 -->|subobject / delta +80 bytes / address calculation / unspecified to unspecified / c18 / boundary O307| O314
  O342 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c19 / boundary O326| O336
  O335 -->|subobject / delta +36 bytes / address calculation / unspecified to unspecified / c20 / boundary O332| O339
  O101 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c25 / boundary O97| O99
  O18 -->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c36 / boundary O7| O13
  O14 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c0 / boundary O9| O15
  O47 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O30| O41
  O47 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c23 / boundary O30| O41
  O40 -->|address expression / delta +80 bytes / address calculation / unspecified to unspecified / c40 / boundary O36| O44
  O67 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O55| O63
  O67 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c24 / boundary O55| O63
  O67 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c26 / boundary O55| O63
  O89 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O74| O82
  O89 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c28 / boundary O74| O82
  O89 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c35 / boundary O74| O82
  O83 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O76| O84
  O89 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O78| O86
  O89 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c28 / boundary O78| O86
  O89 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c35 / boundary O78| O86
  O101 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c25 / boundary O95| O99
  O101 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c31 / boundary O95| O99
  O114 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O105| O111
  O114 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c26 / boundary O105| O111
  O114 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c32 / boundary O105| O111
  O136 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O119| O130
  O136 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c28 / boundary O119| O130
  O129 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c49 / boundary O125| O133
  O161 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O144| O155
  O161 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c29 / boundary O144| O155
  O154 -->|address expression / delta +88 bytes / address calculation / unspecified to unspecified / c52 / boundary O150| O158
  O178 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c10 / boundary O171| O176
  O200 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c11 / boundary O183| O194
  O200 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c31 / boundary O183| O194
  O193 -->|address expression / delta +88 bytes / address calculation / unspecified to unspecified / c56 / boundary O189| O197
  O238 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c13 / boundary O209| O224
  O238 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c22 / boundary O209| O224
  O238 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c25 / boundary O209| O224
  O238 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c29 / boundary O209| O224
  O238 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c34 / boundary O209| O224
  O238 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c13 / boundary O211| O226
  O238 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c22 / boundary O211| O226
  O238 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c25 / boundary O211| O226
  O238 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c29 / boundary O211| O226
  O238 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c34 / boundary O211| O226
  O227 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c13 / boundary O213| O228
  O238 -->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c13 / boundary O215| O230
  O238 -.->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c22 / boundary O215| O230
  O238 -.->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c25 / boundary O215| O230
  O238 -.->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c29 / boundary O215| O230
  O238 -.->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c34 / boundary O215| O230
  O238 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c13 / boundary O219| O234
  O238 -.->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c22 / boundary O219| O234
  O238 -.->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c25 / boundary O219| O234
  O238 -.->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c29 / boundary O219| O234
  O238 -.->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c34 / boundary O219| O234
  O234 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c13 / boundary O220| O235
  O234 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c22 / boundary O220| O235
  O234 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c25 / boundary O220| O235
  O234 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c29 / boundary O220| O235
  O234 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c34 / boundary O220| O235
  O258 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c14 / boundary O249| O255
  O258 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c24 / boundary O249| O255
  O258 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c32 / boundary O249| O255
  O279 -->|address expression / delta +96 bytes / address calculation / unspecified to unspecified / c15 / boundary O263| O272
  O279 -->|address expression / delta +112 bytes / address calculation / unspecified to unspecified / c15 / boundary O268| O277
  O295 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c16 / boundary O287| O292
  O295 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c16 / boundary O289| O294
  O317 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c17 / boundary O300| O311
  O317 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c34 / boundary O300| O311
  O310 -->|address expression / delta +80 bytes / address calculation / unspecified to unspecified / c70 / boundary O306| O314
  O342 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c19 / boundary O325| O336
  O342 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c35 / boundary O325| O336
  O335 -->|address expression / delta +36 bytes / address calculation / unspecified to unspecified / c73 / boundary O331| O339
  O18 -->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c36 / boundary O7| O13
  O14 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c0 / boundary O9| O15
  O47 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O30| O41
  O47 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c23 / boundary O30| O41
  O40 -->|subobject / delta +80 bytes / address calculation / unspecified to unspecified / c40 / boundary O36| O44
  O67 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O55| O63
  O67 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c24 / boundary O55| O63
  O67 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c26 / boundary O55| O63
  O89 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O74| O82
  O89 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c28 / boundary O74| O82
  O89 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c35 / boundary O74| O82
  O83 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O76| O84
  O89 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O78| O86
  O89 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c28 / boundary O78| O86
  O89 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c35 / boundary O78| O86
  O101 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c25 / boundary O95| O99
  O101 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c31 / boundary O95| O99
  O114 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O105| O111
  O114 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c26 / boundary O105| O111
  O114 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c32 / boundary O105| O111
  O136 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O119| O130
  O136 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c28 / boundary O119| O130
  O129 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c49 / boundary O125| O133
  O161 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O144| O155
  O161 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c29 / boundary O144| O155
  O154 -->|subobject / delta +88 bytes / address calculation / unspecified to unspecified / c52 / boundary O150| O158
  O178 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c10 / boundary O171| O176
  O200 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c11 / boundary O183| O194
  O200 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c31 / boundary O183| O194
  O193 -->|subobject / delta +88 bytes / address calculation / unspecified to unspecified / c56 / boundary O189| O197
  O238 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c13 / boundary O209| O224
  O238 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c22 / boundary O209| O224
  O238 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c25 / boundary O209| O224
  O238 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c29 / boundary O209| O224
  O238 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c34 / boundary O209| O224
  O238 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c13 / boundary O211| O226
  O238 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c22 / boundary O211| O226
  O238 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c25 / boundary O211| O226
  O238 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c29 / boundary O211| O226
  O238 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c34 / boundary O211| O226
  O227 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c13 / boundary O213| O228
  O238 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c13 / boundary O215| O230
  O238 -.->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c22 / boundary O215| O230
  O238 -.->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c25 / boundary O215| O230
  O238 -.->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c29 / boundary O215| O230
  O238 -.->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c34 / boundary O215| O230
  O238 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c13 / boundary O219| O234
  O238 -.->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c22 / boundary O219| O234
  O238 -.->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c25 / boundary O219| O234
  O238 -.->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c29 / boundary O219| O234
  O238 -.->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c34 / boundary O219| O234
  O234 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c13 / boundary O220| O235
  O234 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c22 / boundary O220| O235
  O234 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c25 / boundary O220| O235
  O234 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c29 / boundary O220| O235
  O234 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c34 / boundary O220| O235
  O258 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c14 / boundary O249| O255
  O258 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c24 / boundary O249| O255
  O258 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c32 / boundary O249| O255
  O279 -->|subobject / delta +96 bytes / address calculation / unspecified to unspecified / c15 / boundary O263| O272
  O279 -->|subobject / delta +112 bytes / address calculation / unspecified to unspecified / c15 / boundary O268| O277
  O295 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c16 / boundary O289| O294
  O317 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c17 / boundary O300| O311
  O317 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c34 / boundary O300| O311
  O310 -->|subobject / delta +80 bytes / address calculation / unspecified to unspecified / c70 / boundary O306| O314
  O342 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c19 / boundary O325| O336
  O342 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c35 / boundary O325| O336
  O335 -->|subobject / delta +36 bytes / address calculation / unspecified to unspecified / c73 / boundary O331| O339
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +48 bytes | address calculation | O14 | unspecified | O15 | unspecified | 0 | `true` | must | 10 |
| address expression / delta +8 bytes | address calculation | O47 | unspecified | O41 | unspecified | 1 | `true` | must | 31 |
| address expression / delta +80 bytes | address calculation | O40 | unspecified | O44 | unspecified | 2 | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | 37 |
| address expression / delta +8 bytes | address calculation | O67 | unspecified | O63 | unspecified | 3 | `true` | must | 56 |
| address expression / delta +16 bytes | address calculation | O89 | unspecified | O82 | unspecified | 4 | `true` | must | 75 |
| address expression / delta +32 bytes | address calculation | O83 | unspecified | O84 | unspecified | 4 | `true` | must | 77 |
| address expression / delta +24 bytes | address calculation | O89 | unspecified | O86 | unspecified | 4 | `true` | must | 79 |
| address expression / delta +32 bytes | address calculation | O114 | unspecified | O111 | unspecified | 5 | `true` | must | 106 |
| address expression / delta +8 bytes | address calculation | O136 | unspecified | O130 | unspecified | 6 | `true` | must | 120 |
| address expression / delta +32 bytes | address calculation | O129 | unspecified | O133 | unspecified | 7 | `(true && value:v3[unique:slot1:4] == const:3:4)` | must | 126 |
| address expression / delta +8 bytes | address calculation | O161 | unspecified | O155 | unspecified | 8 | `true` | must | 145 |
| address expression / delta +88 bytes | address calculation | O154 | unspecified | O158 | unspecified | 9 | `(true && value:v3[unique:slot1:4] == const:2:4)` | must | 151 |
| address expression / delta +32 bytes | address calculation | O178 | unspecified | O176 | unspecified | 10 | `true` | must | 172 |
| address expression / delta +8 bytes | address calculation | O200 | unspecified | O194 | unspecified | 11 | `true` | must | 184 |
| address expression / delta +88 bytes | address calculation | O193 | unspecified | O197 | unspecified | 12 | `(true && value:v3[unique:slot1:4] == const:2:4)` | must | 190 |
| address expression / delta +24 bytes | address calculation | O238 | unspecified | O224 | unspecified | 13 | `true` | must | 210 |
| address expression / delta +16 bytes | address calculation | O238 | unspecified | O226 | unspecified | 13 | `true` | must | 212 |
| address expression / delta +32 bytes | address calculation | O227 | unspecified | O228 | unspecified | 13 | `true` | must | 214 |
| address expression / delta +64 bytes | address calculation | O238 | unspecified | O230 | unspecified | 13 | `true` | must | 218 |
| address expression / delta +48 bytes | address calculation | O238 | unspecified | O234 | unspecified | 13 | `true` | must | 221 |
| address expression / delta +8 bytes | address calculation | O234 | unspecified | O235 | unspecified | 13 | `true` | must | 221 |
| address expression / delta +24 bytes | address calculation | O258 | unspecified | O255 | unspecified | 14 | `true` | must | 250 |
| address expression / delta +96 bytes | address calculation | O279 | unspecified | O272 | unspecified | 15 | `true` | must | 264 |
| address expression / delta +112 bytes | address calculation | O279 | unspecified | O277 | unspecified | 15 | `true` | must | 269 |
| address expression / delta +0 bytes | address calculation | O295 | unspecified | O292 | unspecified | 16 | `true` | must | 288 |
| address expression / delta +8 bytes | address calculation | O295 | unspecified | O294 | unspecified | 16 | `true` | must | 290 |
| address expression / delta +8 bytes | address calculation | O317 | unspecified | O311 | unspecified | 17 | `true` | must | 301 |
| address expression / delta +80 bytes | address calculation | O310 | unspecified | O314 | unspecified | 18 | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | 307 |
| address expression / delta +8 bytes | address calculation | O342 | unspecified | O336 | unspecified | 19 | `true` | must | 326 |
| address expression / delta +36 bytes | address calculation | O335 | unspecified | O339 | unspecified | 20 | `(true && value:v3[unique:slot1:4] == const:4:4)` | must | 332 |
| exact bits | exact identity | O177 | [0,64) | O175 | [0,64) | - | `true` | must | 170 |
| exact bits | extraction | O273 | [32,64) | O274 | [0,32) | - | `true` | must | 265 |
| exact bits | composition | O273 | [0,32) | O276 | [0,32) | - | `true` | must | 267 |
| exact bits | composition | O273 | [64,128) | O276 | [64,128) | - | `true` | must | 267 |
| computed dependency | computed | O274 | [0,32) | O275 | [0,32) | - | `true` | must | 266 |
| exact bits | composition | O275 | [0,32) | O276 | [32,64) | - | `true` | must | 267 |
| exact bits | exact identity | O275 | [0,32) | O278 | [0,32) | - | `true` | must | 270 |
| exact bits | exact identity | O276 | [0,32) | O269 | [0,32) | - | `true` | must | 269 |
| exact bits | exact identity | O276 | [32,64) | O269 | [32,64) | - | `true` | must | 269 |
| exact bits | exact identity | O276 | [64,128) | O269 | [64,128) | - | `true` | must | 269 |
| computed dependency | computed | O283 | [0,32) | O275 | [0,32) | - | `true` | must | 266 |
| exact bits | exact identity | O4 | [0,64) | O3 | [0,64) | - | `true` | must | 0 |
| computed dependency | address calculation | O18 | unspecified | O13 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O19 | unspecified | O13 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O20 | unspecified | O14 | unspecified | - | `true` | may | 8 |
| computed dependency | address calculation | O13 | unspecified | O14 | unspecified | - | `true` | may | 8 |
| computed dependency | address calculation | O14 | unspecified | O15 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O21 | unspecified | O15 | unspecified | - | `true` | may | 9 |
| computed dependency | memory load | O20 | unspecified | O16 | unspecified | - | `true` | may | 10 |
| computed dependency | memory load | O15 | unspecified | O16 | unspecified | - | `true` | may | 10 |
| exact bits | exact identity | O16 | [0,64) | O17 | [0,64) | - | `true` | must | 11 |
| exact bits | exact identity | O27 | [0,64) | O26 | [0,64) | - | `true` | must | 23 |
| computed dependency | address calculation | O47 | unspecified | O41 | unspecified | - | `true` | may | 30 |
| computed dependency | address calculation | O48 | unspecified | O41 | unspecified | - | `true` | may | 30 |
| computed dependency | memory load | O49 | unspecified | O42 | unspecified | - | `true` | may | 31 |
| computed dependency | memory load | O41 | unspecified | O42 | unspecified | - | `true` | may | 31 |
| computed dependency | computed | O42 | unspecified | O43 | unspecified | - | `true` | may | 32 |
| computed dependency | computed | O50 | unspecified | O43 | unspecified | - | `true` | may | 32 |
| computed dependency | address calculation | O40 | unspecified | O44 | unspecified | - | `true` | may | 36 |
| computed dependency | address calculation | O54 | unspecified | O44 | unspecified | - | `true` | may | 36 |
| computed dependency | memory load | O49 | unspecified | O45 | unspecified | - | `true` | may | 37 |
| computed dependency | memory load | O44 | unspecified | O45 | unspecified | - | `true` | may | 37 |
| computed dependency | computed | O45 | unspecified | O46 | unspecified | - | `true` | may | 38 |
| semantic quantity | computed | O45 | unspecified | O46 | unspecified | - | `true` | hypothesis | 38 |
| computed dependency | computed | O49 | unspecified | O46 | unspecified | - | `true` | may | 38 |
| computed dependency | address calculation | O67 | unspecified | O63 | unspecified | - | `true` | may | 55 |
| computed dependency | address calculation | O68 | unspecified | O63 | unspecified | - | `true` | may | 55 |
| computed dependency | memory load | O69 | unspecified | O64 | unspecified | - | `true` | may | 56 |
| computed dependency | memory load | O63 | unspecified | O64 | unspecified | - | `true` | may | 56 |
| computed dependency | computed | O64 | unspecified | O65 | unspecified | - | `true` | may | 57 |
| computed dependency | computed | O70 | unspecified | O65 | unspecified | - | `true` | may | 57 |
| exact bits | exact identity | O73 | [0,64) | O66 | [0,64) | - | `true` | must | 61 |
| computed dependency | address calculation | O89 | unspecified | O82 | unspecified | - | `true` | may | 74 |
| computed dependency | address calculation | O90 | unspecified | O82 | unspecified | - | `true` | may | 74 |
| computed dependency | address calculation | O91 | unspecified | O83 | unspecified | - | `true` | may | 75 |
| computed dependency | address calculation | O82 | unspecified | O83 | unspecified | - | `true` | may | 75 |
| computed dependency | address calculation | O83 | unspecified | O84 | unspecified | - | `true` | may | 76 |
| computed dependency | address calculation | O92 | unspecified | O84 | unspecified | - | `true` | may | 76 |
| computed dependency | memory load | O91 | unspecified | O85 | unspecified | - | `true` | may | 77 |
| computed dependency | memory load | O84 | unspecified | O85 | unspecified | - | `true` | may | 77 |
| computed dependency | address calculation | O89 | unspecified | O86 | unspecified | - | `true` | may | 78 |
| computed dependency | address calculation | O93 | unspecified | O86 | unspecified | - | `true` | may | 78 |
| computed dependency | memory load | O91 | unspecified | O87 | unspecified | - | `true` | may | 79 |
| computed dependency | memory load | O86 | unspecified | O87 | unspecified | - | `true` | may | 79 |
| exact bits | exact identity | O87 | [0,64) | O88 | [0,64) | - | `true` | must | 80 |
| computed dependency | address calculation | O101 | unspecified | O99 | unspecified | - | `true` | may | 95 |
| computed dependency | address calculation | O102 | unspecified | O99 | unspecified | - | `true` | may | 95 |
| exact bits | exact identity | O99 | [0,64) | O100 | [0,64) | - | `true` | must | 96 |
| computed dependency | address calculation | O114 | unspecified | O111 | unspecified | - | `true` | may | 105 |
| computed dependency | address calculation | O115 | unspecified | O111 | unspecified | - | `true` | may | 105 |
| computed dependency | memory load | O116 | unspecified | O112 | unspecified | - | `true` | may | 106 |
| computed dependency | memory load | O111 | unspecified | O112 | unspecified | - | `true` | may | 106 |
| exact bits | exact identity | O110 | [0,64) | O113 | [0,64) | - | `true` | must | 108 |
| computed dependency | address calculation | O136 | unspecified | O130 | unspecified | - | `true` | may | 119 |
| computed dependency | address calculation | O137 | unspecified | O130 | unspecified | - | `true` | may | 119 |
| computed dependency | memory load | O138 | unspecified | O131 | unspecified | - | `true` | may | 120 |
| computed dependency | memory load | O130 | unspecified | O131 | unspecified | - | `true` | may | 120 |
| computed dependency | computed | O131 | unspecified | O132 | unspecified | - | `true` | may | 121 |
| computed dependency | computed | O139 | unspecified | O132 | unspecified | - | `true` | may | 121 |
| computed dependency | address calculation | O129 | unspecified | O133 | unspecified | - | `true` | may | 125 |
| computed dependency | address calculation | O143 | unspecified | O133 | unspecified | - | `true` | may | 125 |
| computed dependency | memory load | O138 | unspecified | O134 | unspecified | - | `true` | may | 126 |
| computed dependency | memory load | O133 | unspecified | O134 | unspecified | - | `true` | may | 126 |
| computed dependency | computed | O134 | unspecified | O135 | unspecified | - | `true` | may | 127 |
| semantic quantity | computed | O134 | unspecified | O135 | unspecified | - | `true` | hypothesis | 127 |
| computed dependency | computed | O138 | unspecified | O135 | unspecified | - | `true` | may | 127 |
| computed dependency | address calculation | O161 | unspecified | O155 | unspecified | - | `true` | may | 144 |
| computed dependency | address calculation | O162 | unspecified | O155 | unspecified | - | `true` | may | 144 |
| computed dependency | memory load | O163 | unspecified | O156 | unspecified | - | `true` | may | 145 |
| computed dependency | memory load | O155 | unspecified | O156 | unspecified | - | `true` | may | 145 |
| computed dependency | computed | O156 | unspecified | O157 | unspecified | - | `true` | may | 146 |
| computed dependency | computed | O164 | unspecified | O157 | unspecified | - | `true` | may | 146 |
| computed dependency | address calculation | O154 | unspecified | O158 | unspecified | - | `true` | may | 150 |
| computed dependency | address calculation | O168 | unspecified | O158 | unspecified | - | `true` | may | 150 |
| computed dependency | memory load | O163 | unspecified | O159 | unspecified | - | `true` | may | 151 |
| computed dependency | memory load | O158 | unspecified | O159 | unspecified | - | `true` | may | 151 |
| computed dependency | computed | O159 | unspecified | O160 | unspecified | - | `true` | may | 152 |
| semantic quantity | computed | O159 | unspecified | O160 | unspecified | - | `true` | hypothesis | 152 |
| computed dependency | computed | O169 | unspecified | O160 | unspecified | - | `true` | may | 152 |
| computed dependency | address calculation | O178 | unspecified | O176 | unspecified | - | `true` | may | 171 |
| computed dependency | address calculation | O179 | unspecified | O176 | unspecified | - | `true` | may | 171 |
| computed dependency | address calculation | O200 | unspecified | O194 | unspecified | - | `true` | may | 183 |
| computed dependency | address calculation | O201 | unspecified | O194 | unspecified | - | `true` | may | 183 |
| computed dependency | memory load | O202 | unspecified | O195 | unspecified | - | `true` | may | 184 |
| computed dependency | memory load | O194 | unspecified | O195 | unspecified | - | `true` | may | 184 |
| computed dependency | computed | O195 | unspecified | O196 | unspecified | - | `true` | may | 185 |
| computed dependency | computed | O203 | unspecified | O196 | unspecified | - | `true` | may | 185 |
| computed dependency | address calculation | O193 | unspecified | O197 | unspecified | - | `true` | may | 189 |
| computed dependency | address calculation | O207 | unspecified | O197 | unspecified | - | `true` | may | 189 |
| computed dependency | memory load | O202 | unspecified | O198 | unspecified | - | `true` | may | 190 |
| computed dependency | memory load | O197 | unspecified | O198 | unspecified | - | `true` | may | 190 |
| computed dependency | computed | O198 | unspecified | O199 | unspecified | - | `true` | may | 191 |
| semantic quantity | computed | O198 | unspecified | O199 | unspecified | - | `true` | hypothesis | 191 |
| computed dependency | computed | O208 | unspecified | O199 | unspecified | - | `true` | may | 191 |
| computed dependency | address calculation | O238 | unspecified | O224 | unspecified | - | `true` | may | 209 |
| computed dependency | address calculation | O239 | unspecified | O224 | unspecified | - | `true` | may | 209 |
| computed dependency | memory load | O240 | unspecified | O225 | unspecified | - | `true` | may | 210 |
| computed dependency | memory load | O224 | unspecified | O225 | unspecified | - | `true` | may | 210 |
| computed dependency | address calculation | O238 | unspecified | O226 | unspecified | - | `true` | may | 211 |
| computed dependency | address calculation | O241 | unspecified | O226 | unspecified | - | `true` | may | 211 |
| computed dependency | address calculation | O240 | unspecified | O227 | unspecified | - | `true` | may | 212 |
| computed dependency | address calculation | O226 | unspecified | O227 | unspecified | - | `true` | may | 212 |
| computed dependency | address calculation | O227 | unspecified | O228 | unspecified | - | `true` | may | 213 |
| computed dependency | address calculation | O242 | unspecified | O228 | unspecified | - | `true` | may | 213 |
| computed dependency | memory load | O240 | unspecified | O229 | unspecified | - | `true` | may | 214 |
| computed dependency | memory load | O228 | unspecified | O229 | unspecified | - | `true` | may | 214 |
| computed dependency | address calculation | O238 | unspecified | O230 | unspecified | - | `true` | may | 215 |
| computed dependency | address calculation | O243 | unspecified | O230 | unspecified | - | `true` | may | 215 |
| computed dependency | address calculation | O244 | unspecified | O231 | unspecified | - | `true` | may | 216 |
| computed dependency | address calculation | O245 | unspecified | O231 | unspecified | - | `true` | may | 216 |
| computed dependency | address calculation | O230 | unspecified | O232 | unspecified | - | `true` | may | 217 |
| computed dependency | address calculation | O231 | unspecified | O232 | unspecified | - | `true` | may | 217 |
| computed dependency | memory load | O240 | unspecified | O233 | unspecified | - | `true` | may | 218 |
| computed dependency | memory load | O232 | unspecified | O233 | unspecified | - | `true` | may | 218 |
| computed dependency | address calculation | O238 | unspecified | O234 | unspecified | - | `true` | may | 219 |
| computed dependency | address calculation | O246 | unspecified | O234 | unspecified | - | `true` | may | 219 |
| computed dependency | address calculation | O234 | unspecified | O235 | unspecified | - | `true` | may | 220 |
| computed dependency | address calculation | O247 | unspecified | O235 | unspecified | - | `true` | may | 220 |
| computed dependency | memory load | O240 | unspecified | O236 | unspecified | - | `true` | may | 221 |
| computed dependency | memory load | O235 | unspecified | O236 | unspecified | - | `true` | may | 221 |
| exact bits | exact identity | O225 | [0,64) | O237 | [0,64) | - | `true` | must | 222 |
| computed dependency | address calculation | O258 | unspecified | O255 | unspecified | - | `true` | may | 249 |
| computed dependency | address calculation | O259 | unspecified | O255 | unspecified | - | `true` | may | 249 |
| computed dependency | memory load | O260 | unspecified | O256 | unspecified | - | `true` | may | 250 |
| computed dependency | memory load | O255 | unspecified | O256 | unspecified | - | `true` | may | 250 |
| exact bits | exact identity | O254 | [0,64) | O257 | [0,64) | - | `true` | must | 252 |
| computed dependency | address calculation | O279 | unspecified | O272 | unspecified | - | `true` | may | 263 |
| computed dependency | address calculation | O280 | unspecified | O272 | unspecified | - | `true` | may | 263 |
| computed dependency | memory load | O281 | unspecified | O273 | unspecified | - | `true` | may | 264 |
| computed dependency | memory load | O272 | unspecified | O273 | unspecified | - | `true` | may | 264 |
| computed dependency | extraction | O273 | unspecified | O274 | unspecified | - | `true` | may | 265 |
| computed dependency | extraction | O282 | unspecified | O274 | unspecified | - | `true` | may | 265 |
| computed dependency | computed | O274 | unspecified | O275 | unspecified | - | `true` | may | 266 |
| computed dependency | computed | O283 | unspecified | O275 | unspecified | - | `true` | may | 266 |
| computed dependency | composition | O273 | unspecified | O276 | unspecified | - | `true` | may | 267 |
| computed dependency | composition | O275 | unspecified | O276 | unspecified | - | `true` | may | 267 |
| computed dependency | composition | O284 | unspecified | O276 | unspecified | - | `true` | may | 267 |
| computed dependency | address calculation | O279 | unspecified | O277 | unspecified | - | `true` | may | 268 |
| computed dependency | address calculation | O285 | unspecified | O277 | unspecified | - | `true` | may | 268 |
| computed dependency | address calculation | O295 | unspecified | O292 | unspecified | - | `true` | may | 287 |
| computed dependency | address calculation | O296 | unspecified | O292 | unspecified | - | `true` | may | 287 |
| computed dependency | memory load | O297 | unspecified | O293 | unspecified | - | `true` | may | 288 |
| computed dependency | memory load | O292 | unspecified | O293 | unspecified | - | `true` | may | 288 |
| computed dependency | address calculation | O295 | unspecified | O294 | unspecified | - | `true` | may | 289 |
| computed dependency | address calculation | O298 | unspecified | O294 | unspecified | - | `true` | may | 289 |
| computed dependency | address calculation | O317 | unspecified | O311 | unspecified | - | `true` | may | 300 |
| computed dependency | address calculation | O318 | unspecified | O311 | unspecified | - | `true` | may | 300 |
| computed dependency | memory load | O319 | unspecified | O312 | unspecified | - | `true` | may | 301 |
| computed dependency | memory load | O311 | unspecified | O312 | unspecified | - | `true` | may | 301 |
| computed dependency | computed | O312 | unspecified | O313 | unspecified | - | `true` | may | 302 |
| computed dependency | computed | O320 | unspecified | O313 | unspecified | - | `true` | may | 302 |
| computed dependency | address calculation | O310 | unspecified | O314 | unspecified | - | `true` | may | 306 |
| computed dependency | address calculation | O324 | unspecified | O314 | unspecified | - | `true` | may | 306 |
| computed dependency | memory load | O319 | unspecified | O315 | unspecified | - | `true` | may | 307 |
| computed dependency | memory load | O314 | unspecified | O315 | unspecified | - | `true` | may | 307 |
| computed dependency | computed | O315 | unspecified | O316 | unspecified | - | `true` | may | 308 |
| semantic quantity | computed | O315 | unspecified | O316 | unspecified | - | `true` | hypothesis | 308 |
| computed dependency | computed | O319 | unspecified | O316 | unspecified | - | `true` | may | 308 |
| computed dependency | address calculation | O342 | unspecified | O336 | unspecified | - | `true` | may | 325 |
| computed dependency | address calculation | O343 | unspecified | O336 | unspecified | - | `true` | may | 325 |
| computed dependency | memory load | O344 | unspecified | O337 | unspecified | - | `true` | may | 326 |
| computed dependency | memory load | O336 | unspecified | O337 | unspecified | - | `true` | may | 326 |
| computed dependency | computed | O337 | unspecified | O338 | unspecified | - | `true` | may | 327 |
| computed dependency | computed | O345 | unspecified | O338 | unspecified | - | `true` | may | 327 |
| computed dependency | address calculation | O335 | unspecified | O339 | unspecified | - | `true` | may | 331 |
| computed dependency | address calculation | O349 | unspecified | O339 | unspecified | - | `true` | may | 331 |
| computed dependency | memory load | O344 | unspecified | O340 | unspecified | - | `true` | may | 332 |
| computed dependency | memory load | O339 | unspecified | O340 | unspecified | - | `true` | may | 332 |
| computed dependency | computed | O340 | unspecified | O341 | unspecified | - | `true` | may | 333 |
| semantic quantity | computed | O340 | unspecified | O341 | unspecified | - | `true` | hypothesis | 333 |
| computed dependency | computed | O350 | unspecified | O341 | unspecified | - | `true` | may | 333 |
| call argument | call argument transfer | O4 | [0,64) | O238 | [0,64) | 21 | `true` | may | 1 |
| exact bits | call argument transfer | O4 | [0,64) | O238 | [0,64) | 21 | `true` | may | 1 |
| call argument | call argument transfer | O351 | [0,32) | O244 | [0,32) | 21 | `true` | may | 1 |
| exact bits | call argument transfer | O351 | [0,32) | O244 | [0,32) | 21 | `true` | may | 1 |
| call argument | call argument transfer | O27 | [0,64) | O238 | [0,64) | 22 | `true` | may | 24 |
| exact bits | call argument transfer | O27 | [0,64) | O238 | [0,64) | 22 | `true` | may | 24 |
| call argument | call argument transfer | O352 | [0,32) | O244 | [0,32) | 22 | `true` | may | 24 |
| exact bits | call argument transfer | O352 | [0,32) | O244 | [0,32) | 22 | `true` | may | 24 |
| call argument | call argument transfer | O47 | [0,64) | O27 | [0,64) | 23 | `value:v3[unique:slot1:4] == const:1:4` | may | 35 |
| exact bits | call argument transfer | O47 | [0,64) | O27 | [0,64) | 23 | `value:v3[unique:slot1:4] == const:1:4` | may | 35 |
| call argument | call argument transfer | O353 | [0,32) | O352 | [0,32) | 23 | `value:v3[unique:slot1:4] == const:1:4` | may | 35 |
| exact bits | call argument transfer | O353 | [0,32) | O352 | [0,32) | 23 | `value:v3[unique:slot1:4] == const:1:4` | may | 35 |
| call argument | call argument transfer | O67 | [0,64) | O258 | [0,64) | 24 | `value:v2[unique:slot1:4] != const:0:4` | may | 59 |
| exact bits | call argument transfer | O67 | [0,64) | O258 | [0,64) | 24 | `value:v2[unique:slot1:4] != const:0:4` | may | 59 |
| call argument | call argument transfer | O100 | [0,64) | O238 | [0,64) | 25 | `true` | may | 97 |
| exact bits | call argument transfer | O100 | [0,64) | O238 | [0,64) | 25 | `true` | may | 97 |
| address expression / delta +16 bytes | address calculation | O101 | unspecified | O99 | unspecified | 25 | `true` | may | 97 |
| call argument | call argument transfer | O354 | [0,32) | O244 | [0,32) | 25 | `true` | may | 97 |
| exact bits | call argument transfer | O354 | [0,32) | O244 | [0,32) | 25 | `true` | may | 97 |
| call argument | call argument transfer | O114 | [0,64) | O67 | [0,64) | 26 | `true` | may | 107 |
| exact bits | call argument transfer | O114 | [0,64) | O67 | [0,64) | 26 | `true` | may | 107 |
| call return | call return transfer | O66 | [0,64) | O110 | [0,64) | 27 | `(target(psm_recursive_A@ram:9523200) && (true && value:v2[unique:9523464:4] == const:0:4))` | may | 107 |
| exact bits | call return transfer | O66 | [0,64) | O110 | [0,64) | 27 | `(target(psm_recursive_A@ram:9523200) && (true && value:v2[unique:9523464:4] == const:0:4))` | may | 107 |
| call argument | call argument transfer | O136 | [0,64) | O89 | [0,64) | 28 | `value:v3[unique:slot1:4] == const:3:4` | may | 124 |
| exact bits | call argument transfer | O136 | [0,64) | O89 | [0,64) | 28 | `value:v3[unique:slot1:4] == const:3:4` | may | 124 |
| call argument | call argument transfer | O161 | [0,64) | O238 | [0,64) | 29 | `value:v3[unique:slot1:4] == const:2:4` | may | 149 |
| exact bits | call argument transfer | O161 | [0,64) | O238 | [0,64) | 29 | `value:v3[unique:slot1:4] == const:2:4` | may | 149 |
| call argument | call argument transfer | O355 | [0,32) | O244 | [0,32) | 29 | `value:v3[unique:slot1:4] == const:2:4` | may | 149 |
| exact bits | call argument transfer | O355 | [0,32) | O244 | [0,32) | 29 | `value:v3[unique:slot1:4] == const:2:4` | may | 149 |
| call argument | call argument transfer | O175 | [0,64) | O14 | [0,64) | 30 | `true` | must | 173 |
| exact bits | call argument transfer | O175 | [0,64) | O14 | [0,64) | 30 | `true` | must | 173 |
| call argument | call argument transfer | O200 | [0,64) | O101 | [0,64) | 31 | `value:v3[unique:slot1:4] == const:2:4` | may | 188 |
| exact bits | call argument transfer | O200 | [0,64) | O101 | [0,64) | 31 | `value:v3[unique:slot1:4] == const:2:4` | may | 188 |
| call argument | call argument transfer | O356 | [0,32) | O354 | [0,32) | 31 | `value:v3[unique:slot1:4] == const:2:4` | may | 188 |
| exact bits | call argument transfer | O356 | [0,32) | O354 | [0,32) | 31 | `value:v3[unique:slot1:4] == const:2:4` | may | 188 |
| call argument | call argument transfer | O258 | [0,64) | O114 | [0,64) | 32 | `true` | may | 251 |
| exact bits | call argument transfer | O258 | [0,64) | O114 | [0,64) | 32 | `true` | may | 251 |
| call return | call return transfer | O66 | [0,64) | O254 | [0,64) | 33 | `(target(psm_recursive_C@ram:9531392) && (target(psm_recursive_A@ram:9523200) && (true && value:v2[unique:9523464:4] == const:0:4)))` | may | 251 |
| exact bits | call return transfer | O66 | [0,64) | O254 | [0,64) | 33 | `(target(psm_recursive_C@ram:9531392) && (target(psm_recursive_A@ram:9523200) && (true && value:v2[unique:9523464:4] == const:0:4)))` | may | 251 |
| call argument | call argument transfer | O317 | [0,64) | O238 | [0,64) | 34 | `value:v3[unique:slot1:4] == const:1:4` | may | 305 |
| exact bits | call argument transfer | O317 | [0,64) | O238 | [0,64) | 34 | `value:v3[unique:slot1:4] == const:1:4` | may | 305 |
| call argument | call argument transfer | O357 | [0,32) | O244 | [0,32) | 34 | `value:v3[unique:slot1:4] == const:1:4` | may | 305 |
| exact bits | call argument transfer | O357 | [0,32) | O244 | [0,32) | 34 | `value:v3[unique:slot1:4] == const:1:4` | may | 305 |
| call argument | call argument transfer | O342 | [0,64) | O89 | [0,64) | 35 | `value:v3[unique:slot1:4] == const:4:4` | may | 330 |
| exact bits | call argument transfer | O342 | [0,64) | O89 | [0,64) | 35 | `value:v3[unique:slot1:4] == const:4:4` | may | 330 |
| same object | exact identity | O177 | [0,64) | O175 | [0,64) | - | `true` | must | 170 |
| same object | exact identity | O27 | [0,64) | O26 | [0,64) | - | `true` | must | 23 |
| same object | exact identity | O99 | [0,64) | O100 | [0,64) | - | `true` | must | 96 |
| same object | call argument transfer | O4 | [0,64) | O238 | [0,64) | 21 | `true` | may | 1 |
| same object | call argument transfer | O27 | [0,64) | O238 | [0,64) | 22 | `true` | may | 24 |
| same object | call argument transfer | O47 | [0,64) | O27 | [0,64) | 23 | `value:v3[unique:slot1:4] == const:1:4` | may | 35 |
| same object | call argument transfer | O67 | [0,64) | O258 | [0,64) | 24 | `value:v2[unique:slot1:4] != const:0:4` | may | 59 |
| same object | call argument transfer | O100 | [0,64) | O238 | [0,64) | 25 | `true` | may | 97 |
| same object | call argument transfer | O114 | [0,64) | O67 | [0,64) | 26 | `true` | may | 107 |
| same object | call argument transfer | O136 | [0,64) | O89 | [0,64) | 28 | `value:v3[unique:slot1:4] == const:3:4` | may | 124 |
| same object | call argument transfer | O161 | [0,64) | O238 | [0,64) | 29 | `value:v3[unique:slot1:4] == const:2:4` | may | 149 |
| same object | call argument transfer | O175 | [0,64) | O14 | [0,64) | 30 | `true` | must | 173 |
| same object | call argument transfer | O200 | [0,64) | O101 | [0,64) | 31 | `value:v3[unique:slot1:4] == const:2:4` | may | 188 |
| same object | call argument transfer | O258 | [0,64) | O114 | [0,64) | 32 | `true` | may | 251 |
| same object | call argument transfer | O317 | [0,64) | O238 | [0,64) | 34 | `value:v3[unique:slot1:4] == const:1:4` | may | 305 |
| same object | call argument transfer | O342 | [0,64) | O89 | [0,64) | 35 | `value:v3[unique:slot1:4] == const:4:4` | may | 330 |
| subobject / delta +48 bytes | address calculation | O14 | unspecified | O15 | unspecified | 0 | `true` | must | 10 |
| subobject / delta +8 bytes | address calculation | O47 | unspecified | O41 | unspecified | 1 | `true` | must | 31 |
| subobject / delta +80 bytes | address calculation | O40 | unspecified | O44 | unspecified | 2 | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | 37 |
| subobject / delta +8 bytes | address calculation | O67 | unspecified | O63 | unspecified | 3 | `true` | must | 56 |
| subobject / delta +16 bytes | address calculation | O89 | unspecified | O82 | unspecified | 4 | `true` | must | 75 |
| subobject / delta +32 bytes | address calculation | O83 | unspecified | O84 | unspecified | 4 | `true` | must | 77 |
| subobject / delta +24 bytes | address calculation | O89 | unspecified | O86 | unspecified | 4 | `true` | must | 79 |
| subobject / delta +32 bytes | address calculation | O114 | unspecified | O111 | unspecified | 5 | `true` | must | 106 |
| subobject / delta +8 bytes | address calculation | O136 | unspecified | O130 | unspecified | 6 | `true` | must | 120 |
| subobject / delta +32 bytes | address calculation | O129 | unspecified | O133 | unspecified | 7 | `(true && value:v3[unique:slot1:4] == const:3:4)` | must | 126 |
| subobject / delta +8 bytes | address calculation | O161 | unspecified | O155 | unspecified | 8 | `true` | must | 145 |
| subobject / delta +88 bytes | address calculation | O154 | unspecified | O158 | unspecified | 9 | `(true && value:v3[unique:slot1:4] == const:2:4)` | must | 151 |
| subobject / delta +32 bytes | address calculation | O178 | unspecified | O176 | unspecified | 10 | `true` | must | 172 |
| subobject / delta +8 bytes | address calculation | O200 | unspecified | O194 | unspecified | 11 | `true` | must | 184 |
| subobject / delta +88 bytes | address calculation | O193 | unspecified | O197 | unspecified | 12 | `(true && value:v3[unique:slot1:4] == const:2:4)` | must | 190 |
| subobject / delta +24 bytes | address calculation | O238 | unspecified | O224 | unspecified | 13 | `true` | must | 210 |
| subobject / delta +16 bytes | address calculation | O238 | unspecified | O226 | unspecified | 13 | `true` | must | 212 |
| subobject / delta +32 bytes | address calculation | O227 | unspecified | O228 | unspecified | 13 | `true` | must | 214 |
| subobject / delta +64 bytes | address calculation | O238 | unspecified | O230 | unspecified | 13 | `true` | must | 218 |
| subobject / delta +48 bytes | address calculation | O238 | unspecified | O234 | unspecified | 13 | `true` | must | 221 |
| subobject / delta +8 bytes | address calculation | O234 | unspecified | O235 | unspecified | 13 | `true` | must | 221 |
| subobject / delta +24 bytes | address calculation | O258 | unspecified | O255 | unspecified | 14 | `true` | must | 250 |
| subobject / delta +96 bytes | address calculation | O279 | unspecified | O272 | unspecified | 15 | `true` | must | 264 |
| subobject / delta +112 bytes | address calculation | O279 | unspecified | O277 | unspecified | 15 | `true` | must | 269 |
| subobject / delta +8 bytes | address calculation | O295 | unspecified | O294 | unspecified | 16 | `true` | must | 290 |
| subobject / delta +8 bytes | address calculation | O317 | unspecified | O311 | unspecified | 17 | `true` | must | 301 |
| subobject / delta +80 bytes | address calculation | O310 | unspecified | O314 | unspecified | 18 | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | 307 |
| subobject / delta +8 bytes | address calculation | O342 | unspecified | O336 | unspecified | 19 | `true` | must | 326 |
| subobject / delta +36 bytes | address calculation | O335 | unspecified | O339 | unspecified | 20 | `(true && value:v3[unique:slot1:4] == const:4:4)` | must | 332 |
| subobject / delta +16 bytes | address calculation | O101 | unspecified | O99 | unspecified | 25 | `true` | may | 97 |
| address expression / delta +40 bytes | address calculation | O18 | unspecified | O13 | unspecified | 36 | `true` | must | 7 |
| address expression / delta +48 bytes | address calculation | O14 | unspecified | O15 | unspecified | 0 | `true` | must | 9 |
| address expression / delta +8 bytes | address calculation | O47 | unspecified | O41 | unspecified | 1 | `true` | must | 30 |
| address expression / delta +8 bytes | address calculation | O47 | unspecified | O41 | unspecified | 23 | `callsite(psm-function-sha256-v1-37476905cdc2170b330db3a5b85aae1af58a15d3c351e69665cea61a4a340a7a,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 30 |
| address expression / delta +80 bytes | address calculation | O40 | unspecified | O44 | unspecified | 40 | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | 36 |
| address expression / delta +8 bytes | address calculation | O67 | unspecified | O63 | unspecified | 3 | `true` | must | 55 |
| address expression / delta +8 bytes | address calculation | O67 | unspecified | O63 | unspecified | 24 | `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | may | 55 |
| address expression / delta +8 bytes | address calculation | O67 | unspecified | O63 | unspecified | 26 | `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | may | 55 |
| address expression / delta +16 bytes | address calculation | O89 | unspecified | O82 | unspecified | 4 | `true` | must | 74 |
| address expression / delta +16 bytes | address calculation | O89 | unspecified | O82 | unspecified | 28 | `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | may | 74 |
| address expression / delta +16 bytes | address calculation | O89 | unspecified | O82 | unspecified | 35 | `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | may | 74 |
| address expression / delta +32 bytes | address calculation | O83 | unspecified | O84 | unspecified | 4 | `true` | must | 76 |
| address expression / delta +24 bytes | address calculation | O89 | unspecified | O86 | unspecified | 4 | `true` | must | 78 |
| address expression / delta +24 bytes | address calculation | O89 | unspecified | O86 | unspecified | 28 | `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | may | 78 |
| address expression / delta +24 bytes | address calculation | O89 | unspecified | O86 | unspecified | 35 | `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | may | 78 |
| address expression / delta +16 bytes | address calculation | O101 | unspecified | O99 | unspecified | 25 | `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | may | 95 |
| address expression / delta +16 bytes | address calculation | O101 | unspecified | O99 | unspecified | 31 | `callsite(psm-function-sha256-v1-828119432484e6422dd94ca20c641fabd924fdb3aef1818d53c51f29b100a132,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 95 |
| address expression / delta +32 bytes | address calculation | O114 | unspecified | O111 | unspecified | 5 | `true` | must | 105 |
| address expression / delta +32 bytes | address calculation | O114 | unspecified | O111 | unspecified | 26 | `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | may | 105 |
| address expression / delta +32 bytes | address calculation | O114 | unspecified | O111 | unspecified | 32 | `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | may | 105 |
| address expression / delta +8 bytes | address calculation | O136 | unspecified | O130 | unspecified | 6 | `true` | must | 119 |
| address expression / delta +8 bytes | address calculation | O136 | unspecified | O130 | unspecified | 28 | `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | may | 119 |
| address expression / delta +32 bytes | address calculation | O129 | unspecified | O133 | unspecified | 49 | `(true && value:v3[unique:slot1:4] == const:3:4)` | must | 125 |
| address expression / delta +8 bytes | address calculation | O161 | unspecified | O155 | unspecified | 8 | `true` | must | 144 |
| address expression / delta +8 bytes | address calculation | O161 | unspecified | O155 | unspecified | 29 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 144 |
| address expression / delta +88 bytes | address calculation | O154 | unspecified | O158 | unspecified | 52 | `(true && value:v3[unique:slot1:4] == const:2:4)` | must | 150 |
| address expression / delta +32 bytes | address calculation | O178 | unspecified | O176 | unspecified | 10 | `true` | must | 171 |
| address expression / delta +8 bytes | address calculation | O200 | unspecified | O194 | unspecified | 11 | `true` | must | 183 |
| address expression / delta +8 bytes | address calculation | O200 | unspecified | O194 | unspecified | 31 | `callsite(psm-function-sha256-v1-828119432484e6422dd94ca20c641fabd924fdb3aef1818d53c51f29b100a132,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 183 |
| address expression / delta +88 bytes | address calculation | O193 | unspecified | O197 | unspecified | 56 | `(true && value:v3[unique:slot1:4] == const:2:4)` | must | 189 |
| address expression / delta +24 bytes | address calculation | O238 | unspecified | O224 | unspecified | 13 | `true` | must | 209 |
| address expression / delta +24 bytes | address calculation | O238 | unspecified | O224 | unspecified | 22 | `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | may | 209 |
| address expression / delta +24 bytes | address calculation | O238 | unspecified | O224 | unspecified | 25 | `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | may | 209 |
| address expression / delta +24 bytes | address calculation | O238 | unspecified | O224 | unspecified | 29 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 209 |
| address expression / delta +24 bytes | address calculation | O238 | unspecified | O224 | unspecified | 34 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 209 |
| address expression / delta +16 bytes | address calculation | O238 | unspecified | O226 | unspecified | 13 | `true` | must | 211 |
| address expression / delta +16 bytes | address calculation | O238 | unspecified | O226 | unspecified | 22 | `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | may | 211 |
| address expression / delta +16 bytes | address calculation | O238 | unspecified | O226 | unspecified | 25 | `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | may | 211 |
| address expression / delta +16 bytes | address calculation | O238 | unspecified | O226 | unspecified | 29 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 211 |
| address expression / delta +16 bytes | address calculation | O238 | unspecified | O226 | unspecified | 34 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 211 |
| address expression / delta +32 bytes | address calculation | O227 | unspecified | O228 | unspecified | 13 | `true` | must | 213 |
| address expression / delta +64 bytes | address calculation | O238 | unspecified | O230 | unspecified | 13 | `true` | must | 215 |
| address expression / delta +64 bytes | address calculation | O238 | unspecified | O230 | unspecified | 22 | `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | may | 215 |
| address expression / delta +64 bytes | address calculation | O238 | unspecified | O230 | unspecified | 25 | `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | may | 215 |
| address expression / delta +64 bytes | address calculation | O238 | unspecified | O230 | unspecified | 29 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 215 |
| address expression / delta +64 bytes | address calculation | O238 | unspecified | O230 | unspecified | 34 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 215 |
| address expression / delta +48 bytes | address calculation | O238 | unspecified | O234 | unspecified | 13 | `true` | must | 219 |
| address expression / delta +48 bytes | address calculation | O238 | unspecified | O234 | unspecified | 22 | `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | may | 219 |
| address expression / delta +48 bytes | address calculation | O238 | unspecified | O234 | unspecified | 25 | `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | may | 219 |
| address expression / delta +48 bytes | address calculation | O238 | unspecified | O234 | unspecified | 29 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 219 |
| address expression / delta +48 bytes | address calculation | O238 | unspecified | O234 | unspecified | 34 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 219 |
| address expression / delta +8 bytes | address calculation | O234 | unspecified | O235 | unspecified | 13 | `true` | must | 220 |
| address expression / delta +8 bytes | address calculation | O234 | unspecified | O235 | unspecified | 22 | `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | may | 220 |
| address expression / delta +8 bytes | address calculation | O234 | unspecified | O235 | unspecified | 25 | `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | may | 220 |
| address expression / delta +8 bytes | address calculation | O234 | unspecified | O235 | unspecified | 29 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 220 |
| address expression / delta +8 bytes | address calculation | O234 | unspecified | O235 | unspecified | 34 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 220 |
| address expression / delta +24 bytes | address calculation | O258 | unspecified | O255 | unspecified | 14 | `true` | must | 249 |
| address expression / delta +24 bytes | address calculation | O258 | unspecified | O255 | unspecified | 24 | `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | may | 249 |
| address expression / delta +24 bytes | address calculation | O258 | unspecified | O255 | unspecified | 32 | `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | may | 249 |
| address expression / delta +96 bytes | address calculation | O279 | unspecified | O272 | unspecified | 15 | `true` | must | 263 |
| address expression / delta +112 bytes | address calculation | O279 | unspecified | O277 | unspecified | 15 | `true` | must | 268 |
| address expression / delta +0 bytes | address calculation | O295 | unspecified | O292 | unspecified | 16 | `true` | must | 287 |
| address expression / delta +8 bytes | address calculation | O295 | unspecified | O294 | unspecified | 16 | `true` | must | 289 |
| address expression / delta +8 bytes | address calculation | O317 | unspecified | O311 | unspecified | 17 | `true` | must | 300 |
| address expression / delta +8 bytes | address calculation | O317 | unspecified | O311 | unspecified | 34 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 300 |
| address expression / delta +80 bytes | address calculation | O310 | unspecified | O314 | unspecified | 70 | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | 306 |
| address expression / delta +8 bytes | address calculation | O342 | unspecified | O336 | unspecified | 19 | `true` | must | 325 |
| address expression / delta +8 bytes | address calculation | O342 | unspecified | O336 | unspecified | 35 | `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | may | 325 |
| address expression / delta +36 bytes | address calculation | O335 | unspecified | O339 | unspecified | 73 | `(true && value:v3[unique:slot1:4] == const:4:4)` | must | 331 |
| subobject / delta +40 bytes | address calculation | O18 | unspecified | O13 | unspecified | 36 | `true` | must | 7 |
| subobject / delta +48 bytes | address calculation | O14 | unspecified | O15 | unspecified | 0 | `true` | must | 9 |
| subobject / delta +8 bytes | address calculation | O47 | unspecified | O41 | unspecified | 1 | `true` | must | 30 |
| subobject / delta +8 bytes | address calculation | O47 | unspecified | O41 | unspecified | 23 | `callsite(psm-function-sha256-v1-37476905cdc2170b330db3a5b85aae1af58a15d3c351e69665cea61a4a340a7a,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 30 |
| subobject / delta +80 bytes | address calculation | O40 | unspecified | O44 | unspecified | 40 | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | 36 |
| subobject / delta +8 bytes | address calculation | O67 | unspecified | O63 | unspecified | 3 | `true` | must | 55 |
| subobject / delta +8 bytes | address calculation | O67 | unspecified | O63 | unspecified | 24 | `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | may | 55 |
| subobject / delta +8 bytes | address calculation | O67 | unspecified | O63 | unspecified | 26 | `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | may | 55 |
| subobject / delta +16 bytes | address calculation | O89 | unspecified | O82 | unspecified | 4 | `true` | must | 74 |
| subobject / delta +16 bytes | address calculation | O89 | unspecified | O82 | unspecified | 28 | `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | may | 74 |
| subobject / delta +16 bytes | address calculation | O89 | unspecified | O82 | unspecified | 35 | `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | may | 74 |
| subobject / delta +32 bytes | address calculation | O83 | unspecified | O84 | unspecified | 4 | `true` | must | 76 |
| subobject / delta +24 bytes | address calculation | O89 | unspecified | O86 | unspecified | 4 | `true` | must | 78 |
| subobject / delta +24 bytes | address calculation | O89 | unspecified | O86 | unspecified | 28 | `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | may | 78 |
| subobject / delta +24 bytes | address calculation | O89 | unspecified | O86 | unspecified | 35 | `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | may | 78 |
| subobject / delta +16 bytes | address calculation | O101 | unspecified | O99 | unspecified | 25 | `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | may | 95 |
| subobject / delta +16 bytes | address calculation | O101 | unspecified | O99 | unspecified | 31 | `callsite(psm-function-sha256-v1-828119432484e6422dd94ca20c641fabd924fdb3aef1818d53c51f29b100a132,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 95 |
| subobject / delta +32 bytes | address calculation | O114 | unspecified | O111 | unspecified | 5 | `true` | must | 105 |
| subobject / delta +32 bytes | address calculation | O114 | unspecified | O111 | unspecified | 26 | `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | may | 105 |
| subobject / delta +32 bytes | address calculation | O114 | unspecified | O111 | unspecified | 32 | `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | may | 105 |
| subobject / delta +8 bytes | address calculation | O136 | unspecified | O130 | unspecified | 6 | `true` | must | 119 |
| subobject / delta +8 bytes | address calculation | O136 | unspecified | O130 | unspecified | 28 | `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | may | 119 |
| subobject / delta +32 bytes | address calculation | O129 | unspecified | O133 | unspecified | 49 | `(true && value:v3[unique:slot1:4] == const:3:4)` | must | 125 |
| subobject / delta +8 bytes | address calculation | O161 | unspecified | O155 | unspecified | 8 | `true` | must | 144 |
| subobject / delta +8 bytes | address calculation | O161 | unspecified | O155 | unspecified | 29 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 144 |
| subobject / delta +88 bytes | address calculation | O154 | unspecified | O158 | unspecified | 52 | `(true && value:v3[unique:slot1:4] == const:2:4)` | must | 150 |
| subobject / delta +32 bytes | address calculation | O178 | unspecified | O176 | unspecified | 10 | `true` | must | 171 |
| subobject / delta +8 bytes | address calculation | O200 | unspecified | O194 | unspecified | 11 | `true` | must | 183 |
| subobject / delta +8 bytes | address calculation | O200 | unspecified | O194 | unspecified | 31 | `callsite(psm-function-sha256-v1-828119432484e6422dd94ca20c641fabd924fdb3aef1818d53c51f29b100a132,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 183 |
| subobject / delta +88 bytes | address calculation | O193 | unspecified | O197 | unspecified | 56 | `(true && value:v3[unique:slot1:4] == const:2:4)` | must | 189 |
| subobject / delta +24 bytes | address calculation | O238 | unspecified | O224 | unspecified | 13 | `true` | must | 209 |
| subobject / delta +24 bytes | address calculation | O238 | unspecified | O224 | unspecified | 22 | `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | may | 209 |
| subobject / delta +24 bytes | address calculation | O238 | unspecified | O224 | unspecified | 25 | `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | may | 209 |
| subobject / delta +24 bytes | address calculation | O238 | unspecified | O224 | unspecified | 29 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 209 |
| subobject / delta +24 bytes | address calculation | O238 | unspecified | O224 | unspecified | 34 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 209 |
| subobject / delta +16 bytes | address calculation | O238 | unspecified | O226 | unspecified | 13 | `true` | must | 211 |
| subobject / delta +16 bytes | address calculation | O238 | unspecified | O226 | unspecified | 22 | `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | may | 211 |
| subobject / delta +16 bytes | address calculation | O238 | unspecified | O226 | unspecified | 25 | `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | may | 211 |
| subobject / delta +16 bytes | address calculation | O238 | unspecified | O226 | unspecified | 29 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 211 |
| subobject / delta +16 bytes | address calculation | O238 | unspecified | O226 | unspecified | 34 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 211 |
| subobject / delta +32 bytes | address calculation | O227 | unspecified | O228 | unspecified | 13 | `true` | must | 213 |
| subobject / delta +64 bytes | address calculation | O238 | unspecified | O230 | unspecified | 13 | `true` | must | 215 |
| subobject / delta +64 bytes | address calculation | O238 | unspecified | O230 | unspecified | 22 | `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | may | 215 |
| subobject / delta +64 bytes | address calculation | O238 | unspecified | O230 | unspecified | 25 | `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | may | 215 |
| subobject / delta +64 bytes | address calculation | O238 | unspecified | O230 | unspecified | 29 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 215 |
| subobject / delta +64 bytes | address calculation | O238 | unspecified | O230 | unspecified | 34 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 215 |
| subobject / delta +48 bytes | address calculation | O238 | unspecified | O234 | unspecified | 13 | `true` | must | 219 |
| subobject / delta +48 bytes | address calculation | O238 | unspecified | O234 | unspecified | 22 | `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | may | 219 |
| subobject / delta +48 bytes | address calculation | O238 | unspecified | O234 | unspecified | 25 | `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | may | 219 |
| subobject / delta +48 bytes | address calculation | O238 | unspecified | O234 | unspecified | 29 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 219 |
| subobject / delta +48 bytes | address calculation | O238 | unspecified | O234 | unspecified | 34 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 219 |
| subobject / delta +8 bytes | address calculation | O234 | unspecified | O235 | unspecified | 13 | `true` | must | 220 |
| subobject / delta +8 bytes | address calculation | O234 | unspecified | O235 | unspecified | 22 | `callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | may | 220 |
| subobject / delta +8 bytes | address calculation | O234 | unspecified | O235 | unspecified | 25 | `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | may | 220 |
| subobject / delta +8 bytes | address calculation | O234 | unspecified | O235 | unspecified | 29 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 220 |
| subobject / delta +8 bytes | address calculation | O234 | unspecified | O235 | unspecified | 34 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 220 |
| subobject / delta +24 bytes | address calculation | O258 | unspecified | O255 | unspecified | 14 | `true` | must | 249 |
| subobject / delta +24 bytes | address calculation | O258 | unspecified | O255 | unspecified | 24 | `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | may | 249 |
| subobject / delta +24 bytes | address calculation | O258 | unspecified | O255 | unspecified | 32 | `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | may | 249 |
| subobject / delta +96 bytes | address calculation | O279 | unspecified | O272 | unspecified | 15 | `true` | must | 263 |
| subobject / delta +112 bytes | address calculation | O279 | unspecified | O277 | unspecified | 15 | `true` | must | 268 |
| subobject / delta +8 bytes | address calculation | O295 | unspecified | O294 | unspecified | 16 | `true` | must | 289 |
| subobject / delta +8 bytes | address calculation | O317 | unspecified | O311 | unspecified | 17 | `true` | must | 300 |
| subobject / delta +8 bytes | address calculation | O317 | unspecified | O311 | unspecified | 34 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 300 |
| subobject / delta +80 bytes | address calculation | O310 | unspecified | O314 | unspecified | 70 | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | 306 |
| subobject / delta +8 bytes | address calculation | O342 | unspecified | O336 | unspecified | 19 | `true` | must | 325 |
| subobject / delta +8 bytes | address calculation | O342 | unspecified | O336 | unspecified | 35 | `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | may | 325 |
| subobject / delta +36 bytes | address calculation | O335 | unspecified | O339 | unspecified | 73 | `(true && value:v3[unique:slot1:4] == const:4:4)` | must | 331 |

## Independent machine oracle

### MUST

- All eighteen independent machine bodies are indexed without source declarations or caller-selected roots.
- The shared guarded Entity reader exposes direct, embedded-subobject, nested-pointer, and affine-array accesses with their physical offsets.
- The Vehicle discriminator crosses an exact caller-to-relay-to-reader route, while an adjusted child receiver does not inherit its parent's Ped guard.
- Two independent discriminator families preserve Vehicle/Ped and Weapon/Tool field alternatives at offsets +0x50, +0x58, +0x20, and +0x24.
- Both hierarchies independently expose a +0x10 pointer slot and a separate pointee view with a +0x20 field.
- The independently owned +0x20 pointee views share one observed-layout shape candidate with exact support rows.
- The Entity inline-subobject read remains at +0x38 on the parent view, separate from its +0x10 pointer child.
- MegaPayload and MegaConfiguration remain separate untagged layouts outside either discriminator family.
- The standalone Configuration method retains a four-byte read and an eight-byte write at their exact offsets.
- The Tool's four-byte field retains floating-point use evidence from its arithmetic consumer.
- The fifth pointer argument is resolved through the caller's outgoing stack STORE into callee RSP+0x28.
- The packed transformation loads and stores a full 16-byte vector while selecting lane bits [32,64).
- The packed shape retains lane [32,64) as floating-point read/compute/write evidence alongside neighboring lanes.
- The recursive call component remains bounded and retains the explicit zero-counter stop branch.

### MAY

- The MegaEntity reader has separate kind-one, kind-two, and unrefined callsite alternatives.
- The MegaDevice reader has separate type-three and type-four callsite alternatives.
- The two nested pointee views have a compatible observed field shape, but machine evidence alone does not prove that they share one nominal type.

### MUST NOT

- The source sketches do not establish nominal C++ inheritance or exact class names.
- A pointer field slot is not merged with the contents of its pointee, and an inline subobject is not treated as that pointee.
- Equal observed-layout shapes do not merge object groups or create a SameType relation.
- A computed SIMD lane is not widened into an exact 16-byte copy.

## Unresolved frontiers

- **no_caller_for_implicit_entry** at `psm_standalone_configuration/O4` / context C16: Backward transparent value flow could not reach a complete source for the stored value.
- **storage_is_not_a_return_register** at `psm_vehicle_relay_guarded_caller/V1`: Callee return binding includes an unresolved target, clobber, or execution path.
- **call_depth_or_cycle** at `psm_recursive_C/V1` / context C27 / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
- **storage_is_not_a_return_register** at `psm_weapon_guarded_caller/V1`: Callee return binding includes an unresolved target, clobber, or execution path.
- **storage_is_not_a_return_register** at `psm_ped_guarded_caller/V1`: Callee return binding includes an unresolved target, clobber, or execution path.
- **storage_is_not_a_return_register** at `psm_ped_adjusted_relay_caller/V1`: Callee return binding includes an unresolved target, clobber, or execution path.
- **call_depth_or_cycle** at `psm_recursive_B/V1` / context C33 / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
- **storage_is_not_a_return_register** at `psm_vehicle_guarded_caller/V1`: Callee return binding includes an unresolved target, clobber, or execution path.
- **storage_is_not_a_return_register** at `psm_tool_guarded_caller/V1`: Callee return binding includes an unresolved target, clobber, or execution path.
- **stale_local_discriminator_evidence** at `psm_vehicle_relay_guarded_caller/V1` / G2: Same-object discriminator and caller-context analysis returned an open frontier.
- **stale_local_discriminator_evidence** at `psm_weapon_guarded_caller/V1` / G8: Same-object discriminator and caller-context analysis returned an open frontier.
- **stale_local_discriminator_evidence** at `psm_ped_guarded_caller/V1` / G10: Same-object discriminator and caller-context analysis returned an open frontier.
- **stale_local_discriminator_evidence** at `psm_ped_adjusted_relay_caller/V1` / G13: Same-object discriminator and caller-context analysis returned an open frontier.
- **stale_local_discriminator_evidence** at `psm_vehicle_guarded_caller/V1` / G20: Same-object discriminator and caller-context analysis returned an open frontier.
- **stale_local_discriminator_evidence** at `psm_tool_guarded_caller/V1` / G22: Same-object discriminator and caller-context analysis returned an open frontier.
- **guarded_interprocedural_field_slot_type_constraint_unsupported** at `psm_recursive_B/V3` / G6: An exact projected field crosses a function-local guard that the complete typed caller context does not prove after rebasing exact field operands and full-width scalar ABI operands across every call hop. Scalar argument mappings must be unique for the exact callsite and invocation context. Field and call-boundary provenance remain available, but field-slot type compatibility is withheld. Guard normalization detail: guard route did not match a field of the receiver object.


## Transitive invocation-context routes

Routes are shown outermost-caller first. Exact complete routes combine only their own typed contexts; an adjusted pointer stops at its local object root, so its exact relay-to-reader route does not inherit the parent's guard.

| Queried field | Call route | Guard context chain | Route status |
|---|---|---|---|
| O2 / +0x18 | psm_unknown_guard_caller -> psm_shared_object_reader | `callsite(psm-function-sha256-v1-0046ffaffefdd7c4176415501461e62b8a82d13834b58333b06d8fa8e1b46b31,op=2) && (true)` | exact mapping, may |
| O2 / +0x18 | psm_vehicle_relay_guarded_caller -> psm_shared_object_relay -> psm_shared_object_reader | `callsite(psm-function-sha256-v1-37476905cdc2170b330db3a5b85aae1af58a15d3c351e69665cea61a4a340a7a,op=6) && (value:v3[unique:slot1:4] == const:1:4) AND callsite(psm-function-sha256-v1-2e9d79189f70ed425312efdb7246bc8ff2279e2ed53699510cd9b46506bf176a,op=2) && (true)` | exact mapping, may |
| O2 / +0x18 | psm_adjusted_object_relay -> psm_shared_object_reader | `callsite(psm-function-sha256-v1-4efe71646aea44003e8a5b068c778277d77dbeb8710faaafc4b0c74bd5709255,op=3) && (true)` | exact mapping, may |
| O2 / +0x18 | psm_ped_guarded_caller -> psm_shared_object_reader | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | exact mapping, may |
| O2 / +0x18 | psm_vehicle_guarded_caller -> psm_shared_object_reader | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | exact mapping, may |
| O2 / +0x18 | psm_vehicle_relay_guarded_caller -> psm_shared_object_relay | `callsite(psm-function-sha256-v1-37476905cdc2170b330db3a5b85aae1af58a15d3c351e69665cea61a4a340a7a,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | exact mapping, may |
| O2 / +0x18 | psm_ped_adjusted_relay_caller -> psm_adjusted_object_relay | `callsite(psm-function-sha256-v1-828119432484e6422dd94ca20c641fabd924fdb3aef1818d53c51f29b100a132,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | exact mapping, may |
