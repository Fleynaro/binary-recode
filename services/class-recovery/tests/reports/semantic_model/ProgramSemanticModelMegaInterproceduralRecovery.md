# ProgramSemanticModelMegaInterproceduralRecovery

Composed whole-program fixture: two discriminator-based object families and two untagged standalone types, guarded subtype fields, nested object pointers, an affine array, a fifth Win64 stack argument, a packed XMM round trip, and a bounded three-function recursive call component. The source sketches are independent oracles; the analyzer receives only Low P-code, ABI effects, and Graph service inputs.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `program-semantic-model-mega-fixture-v1` |
| Model identity | `psm-model-sha256-v20-986dd6fea067fb0ff2c28eec2a2b2e087b84b04492294d4cf1878d9e2cd80a22` |
| Rule set | `program-semantic-model.rules.v22` |
| Global DFG target epoch | 14 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 14 / 109 / 174 |
| Memory accesses / transparent queries | 26 / 4 |
| Current memory-state facts | 0 |
| Call input / return queries | 12 / 6 |
| Relations / fields / type uses / frontiers | 335 / 54 / 285 / 11 |
| Source instructions / exact encodings / observed bytes | 24 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `psm_unknown_guard_caller` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `psm_stack_pointer_callee` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `psm_recursive_A` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `psm_shared_device_reader` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `psm_recursive_C` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `psm_weapon_guarded_caller` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `psm_ped_guarded_caller` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `psm_stack_pointer_caller` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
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
| `psm_recursive_A` at `ram:0x915000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `psm_shared_device_reader` at `ram:0x921000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `psm_recursive_C` at `ram:0x917000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `psm_weapon_guarded_caller` at `ram:0x922000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `psm_ped_guarded_caller` at `ram:0x912000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `psm_stack_pointer_caller` at `ram:0x914000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | psm-mega-fixture-win64-v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: none; volatile: none; register writes: none |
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

## Function psm_vehicle_guarded_caller

Entry: `ram:0x911000`; graph revision: 2; operations: 10; values: 15.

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
  ENTRY_F1([function entry])
  B_F1_1["block 1"]
  B_F1_2["block 2"]
  B_F1_3["block 3"]
  ENTRY_F1 -->|entry e1| B_F1_1
  B_F1_1 -->|e2 / guarded| B_F1_3
  B_F1_1 -->|e3 / guarded| B_F1_2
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

Entry: `ram:0x912000`; graph revision: 3; operations: 10; values: 16.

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
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  B_F2_2["block 2"]
  B_F2_3["block 3"]
  ENTRY_F2 -->|entry e1| B_F2_1
  B_F2_1 -->|e2 / guarded| B_F2_3
  B_F2_1 -->|e3 / guarded| B_F2_2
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

Entry: `ram:0x919000`; graph revision: 4; operations: 3; values: 4.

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

## Function psm_shared_device_reader

Entry: `ram:0x921000`; graph revision: 5; operations: 8; values: 13.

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
  ENTRY_F4([function entry])
  B_F4_1["block 1"]
  ENTRY_F4 -->|entry e1| B_F4_1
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

Entry: `ram:0x922000`; graph revision: 6; operations: 10; values: 15.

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
  ENTRY_F5([function entry])
  B_F5_1["block 1"]
  B_F5_2["block 2"]
  B_F5_3["block 3"]
  ENTRY_F5 -->|entry e1| B_F5_1
  B_F5_1 -->|e2 / guarded| B_F5_3
  B_F5_1 -->|e3 / guarded| B_F5_2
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

Entry: `ram:0x923000`; graph revision: 7; operations: 10; values: 16.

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
| 2 | 1 | 3 | `value:v3[unique:9580808:4] == const:4:4` | no |
| 3 | 1 | 2 | `value:v3[unique:9580808:4] != const:4:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 8 | 4 bytes | read | 36 | yes |

## Function psm_standalone_configuration

Entry: `ram:0x924000`; graph revision: 8; operations: 5; values: 8.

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
  ENTRY_F7([function entry])
  B_F7_1["block 1"]
  ENTRY_F7 -->|entry e1| B_F7_1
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

Entry: `ram:0x913000`; graph revision: 9; operations: 6; values: 10.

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
| 1 | 2 | 8 bytes | read | 40 | no |
| 2 | 4 | 8 bytes | read | 48 | no |

## Function psm_stack_pointer_caller

Entry: `ram:0x914000`; graph revision: 10; operations: 5; values: 8.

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
  ENTRY_F9([function entry])
  B_F9_1["block 1"]
  ENTRY_F9 -->|entry e1| B_F9_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 8 bytes | write | 32 | no |

## Function psm_recursive_A

Entry: `ram:0x915000`; graph revision: 11; operations: 8; values: 11.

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
| 2 | 1 | 3 | `value:v2[unique:9523464:4] == const:0:4` | no |
| 3 | 1 | 2 | `value:v2[unique:9523464:4] != const:0:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |

## Function psm_recursive_B

Entry: `ram:0x916000`; graph revision: 12; operations: 5; values: 9.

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
| 1 | 2 | 4 bytes | read | 24 | no |

## Function psm_recursive_C

Entry: `ram:0x917000`; graph revision: 13; operations: 5; values: 9.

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
| 1 | 2 | 4 bytes | read | 32 | no |

## Function psm_packed_lane_transform

Entry: `ram:0x918000`; graph revision: 14; operations: 9; values: 15.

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
| 1 | 2 | 16 bytes | read | 96 | no |
| 2 | 7 | 16 bytes | write | 112 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O3 (F0/V1), O4 (F0/V2) |
| 1 | O16 (F1/V4), O17 (F1/V5) |
| 2 | O34 (F2/V4), O41 (F2/V11) |
| 3 | O55 (F3/V6), O56 (F3/V7) |
| 4 | O68 (F4/V1), O71 (F4/V4) |
| 5 | O133 (F7/V1), O135 (F7/V3) |
| 6 | O157 (F8/V2), O169 (F8/V14) |
| 7 | O186 (F9/V1), O189 (F9/V4) |
| 8 | O207 (F10/V4), O210 (F10/V7) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O3, O4 | `copy.same-width.bits.v1` |
| 1 | O16, O17 | `copy.same-width.bits.v1` |
| 2 | O34, O41 | `copy.same-width.bits.v1` |
| 3 | O55, O56 | `copy.same-width.bits.v1` |
| 4 | O68, O71 | `copy.same-width.bits.v1` |
| 5 | O92, O93 | `integer.constant.quantity_update.v1` |
| 6 | O117, O118 | `integer.constant.quantity_update.v1` |
| 7 | O133, O135 | `copy.same-width.bits.v1` |
| 8 | O157, O169 | `copy.same-width.bits.v1` |
| 9 | O186, O189 | `copy.same-width.bits.v1` |
| 10 | O207, O210 | `copy.same-width.bits.v1` |
| 11 | O247, O248 | `integer.constant.quantity_update.v1` |
| 12 | O272, O273 | `float.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 48 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G1 | 24 | 4 bytes | whole access |  | read | unknown (no typed use) | `value:v2[unique:9523464:4] != const:0:4` | may | prior row #16 / original machine field #16 / source guard context C10 `true` via call O5 / actual O5 / delta 0 |
| G1 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `value:v2[unique:9523464:4] != const:0:4` | may | prior row #37 / original machine field #5 / source guard context C3 `true` via call O5 / actual O5 / delta 0 |
| G2 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C2: true)<br/>data pointer (unspecified width, must, C60: (true && value:v3[unique:9576712:4] == const:3:4)) | `(true && value:v3[unique:9576712:4] == const:3:4)` | must | machine observation |
| G2 | 24 | 8 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v3[unique:9576712:4] == const:3:4)` | must | machine observation |
| G3 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G4 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O3 / actual O5 / delta 0 |
| G4 | 24 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #50 / original machine field #16 / source guard context C10 `true` via call O3 / actual O5 / delta 0 |
| G4 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G5 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G5 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C2: true)<br/>data pointer (unspecified width, must, C60: (true && value:v3[unique:9576712:4] == const:3:4)) | `value:v3[unique:9576712:4] == const:3:4` | may | prior row #2 / original machine field #2 / source guard context C60 `(true && value:v3[unique:9576712:4] == const:3:4)` via call O6 / actual O8 / delta 0 |
| G5 | 24 | 8 bytes | whole access |  | read | unknown (no typed use) | `value:v3[unique:9576712:4] == const:3:4` | may | prior row #4 / original machine field #4 / source guard context C60 `(true && value:v3[unique:9576712:4] == const:3:4)` via call O6 / actual O8 / delta 0 |
| G6 | 32 | 8 bytes | whole access |  | read | integer (64 bits, must) | `(true && value:v3[unique:slot1:4] == const:3:4)` | must | machine observation |
| G7 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G7 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C9: true)<br/>data pointer (unspecified width, must, C62: (true && value:v3[unique:9507080:4] == const:1:4)) | `value:v3[unique:9511176:4] == const:2:4` | may | prior row #12 / original machine field #12 / source guard context C62 `(true && value:v3[unique:9507080:4] == const:1:4)` via call O6 / actual O8 / delta 0 |
| G7 | 24 | 8 bytes | whole access |  | read | unknown (no typed use) | `value:v3[unique:9511176:4] == const:2:4` | may | prior row #11 / original machine field #11 / source guard context C62 `(true && value:v3[unique:9507080:4] == const:1:4)` via call O6 / actual O8 / delta 0 |
| G7 | 56 | 4 bytes | whole access |  | read | unknown (no typed use) | `value:v3[unique:9511176:4] == const:2:4` | may | prior row #15 / original machine field #15 / source guard context C62 `(true && value:v3[unique:9507080:4] == const:1:4)` via call O6 / actual O8 / delta 0 |
| G7 | 64 | 4 bytes | whole access | O176 * 4 | read | unknown (no typed use) | `value:v3[unique:9511176:4] == const:2:4` | may | prior row #14 / original machine field #14 / source guard context C9 `true` via call O6 / actual O8 / delta 0 |
| G8 | 88 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(true && value:v3[unique:slot1:4] == const:2:4)` | must | machine observation |
| G9 | 32 | 8 bytes | whole access |  | write | data pointer (64 bits, must, C23: callsite(psm-function-sha256-v1-7ac855b7f546f646ccebd3cdf78734155ff1abcaf7b5d523b9cf01ee214966d5,op=4) && (true)) | `true` | must | machine observation |
| G10 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C9: true)<br/>data pointer (unspecified width, must, C62: (true && value:v3[unique:9507080:4] == const:1:4)) | `(true && value:v3[unique:9507080:4] == const:1:4)` | must | machine observation |
| G10 | 24 | 8 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v3[unique:9507080:4] == const:1:4)` | must | machine observation |
| G10 | 56 | 4 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v3[unique:9507080:4] == const:1:4)` | must | machine observation |
| G10 | 64 | 4 bytes | whole access | O176 * 4 | read | unknown (no typed use) | `true` | must | machine observation |
| G11 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G12 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | may | prior row #32 / original machine field #1 / source guard context C1 `true` via call O3 / actual O5 / delta 0 |
| G12 | 24 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G12 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #5 / original machine field #5 / source guard context C3 `true` via call O3 / actual O5 / delta 0 |
| G13 | 96 | 16 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G13 | 96 | 16 bytes | memory[0,32) |  | read | unknown (no typed use) | `true` | must | machine observation |
| G13 | 96 | 16 bytes | value[0,32) -> memory[32,64) |  | read | floating point (32 logical bits, must) | `true` | must | machine observation |
| G13 | 96 | 16 bytes | memory[64,128) |  | read | unknown (no typed use) | `true` | must | machine observation |
| G13 | 112 | 16 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G13 | 112 | 16 bytes | memory[0,32) |  | write | unknown (no typed use) | `true` | must | machine observation |
| G13 | 112 | 16 bytes | value[0,32) -> memory[32,64) |  | write | floating point (32 logical bits, must) | `true` | must | machine observation |
| G13 | 112 | 16 bytes | memory[64,128) |  | write | unknown (no typed use) | `true` | must | machine observation |
| G14 | 0 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G14 | 8 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G15 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G15 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C9: true)<br/>data pointer (unspecified width, must, C62: (true && value:v3[unique:9507080:4] == const:1:4)) | `value:v3[unique:9507080:4] == const:1:4` | may | prior row #12 / original machine field #12 / source guard context C62 `(true && value:v3[unique:9507080:4] == const:1:4)` via call O6 / actual O8 / delta 0 |
| G15 | 24 | 8 bytes | whole access |  | read | unknown (no typed use) | `value:v3[unique:9507080:4] == const:1:4` | may | prior row #11 / original machine field #11 / source guard context C62 `(true && value:v3[unique:9507080:4] == const:1:4)` via call O6 / actual O8 / delta 0 |
| G15 | 56 | 4 bytes | whole access |  | read | unknown (no typed use) | `value:v3[unique:9507080:4] == const:1:4` | may | prior row #15 / original machine field #15 / source guard context C62 `(true && value:v3[unique:9507080:4] == const:1:4)` via call O6 / actual O8 / delta 0 |
| G15 | 64 | 4 bytes | whole access | O176 * 4 | read | unknown (no typed use) | `value:v3[unique:9507080:4] == const:1:4` | may | prior row #14 / original machine field #14 / source guard context C9 `true` via call O6 / actual O8 / delta 0 |
| G16 | 80 | 8 bytes | whole access |  | read | integer (64 bits, must) | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | machine observation |
| G17 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G17 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C2: true)<br/>data pointer (unspecified width, must, C60: (true && value:v3[unique:9576712:4] == const:3:4)) | `value:v3[unique:9580808:4] == const:4:4` | may | prior row #2 / original machine field #2 / source guard context C60 `(true && value:v3[unique:9576712:4] == const:3:4)` via call O6 / actual O8 / delta 0 |
| G17 | 24 | 8 bytes | whole access |  | read | unknown (no typed use) | `value:v3[unique:9580808:4] == const:4:4` | may | prior row #4 / original machine field #4 / source guard context C60 `(true && value:v3[unique:9576712:4] == const:3:4)` via call O6 / actual O8 / delta 0 |
| G18 | 36 | 4 bytes | whole access |  | read | floating point (32 bits, must) | `(true && value:v3[unique:slot1:4] == const:4:4)` | must | machine observation |
| G19 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C9: true)<br/>data pointer (unspecified width, must, C62: (true && value:v3[unique:9507080:4] == const:1:4)) | `true` | may | prior row #12 / original machine field #12 / source guard context C62 `(true && value:v3[unique:9507080:4] == const:1:4)` via call O2 / actual O2 / delta 0 |
| G19 | 24 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #11 / original machine field #11 / source guard context C62 `(true && value:v3[unique:9507080:4] == const:1:4)` via call O2 / actual O2 / delta 0 |
| G19 | 56 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #15 / original machine field #15 / source guard context C62 `(true && value:v3[unique:9507080:4] == const:1:4)` via call O2 / actual O2 / delta 0 |
| G19 | 64 | 4 bytes | whole access | O176 * 4 | read | unknown (no typed use) | `true` | may | prior row #14 / original machine field #14 / source guard context C9 `true` via call O2 / actual O2 / delta 0 |
| G33 | 48 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | prior row #0 / original machine field #0 / source guard context C0 `true` via call O4 / actual O1 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G33 | 1 | yes | +0x30/8B / R | F0, F31 |
| S1 | G1, G4, G12 | 3 | yes | +0x8/4B / R / integer<br>+0x18/4B / R<br>+0x20/4B / R | F1, F5, F16, F32, F37, F50, F51, F52, F53 |
| S2 | G2 | 2 | yes | +0x10/8B / R / data pointer<br>+0x18/8B / R | F2, F4 |
| S3 | G3, G11 | 1 | yes | +0x20/4B / R | F3, F13 |
| S4 | G5, G17 | 3 | yes | +0x8/4B / R / integer<br>+0x10/8B / R / data pointer<br>+0x18/8B / R | F6, F23, F33, F34, F35, F36 |
| S5 | G6 | 1 | yes | +0x20/8B / R / integer | F7 |
| S6 | G7, G15 | 5 | yes | +0x8/4B / R / integer<br>+0x10/8B / R / data pointer<br>+0x18/8B / R<br>+0x38/4B / R<br>+0x40/4B strides{4} / R | F8, F21, F39, F40, F42, F43, F45, F46, F48, F49 |
| S7 | G8 | 1 | yes | +0x58/4B / R / integer | F9 |
| S8 | G9 | 1 | yes | +0x20/8B / W / data pointer | F10 |
| S9 | G10, G19 | 4 | yes | +0x10/8B / R / data pointer<br>+0x18/8B / R<br>+0x38/4B / R<br>+0x40/4B strides{4} / R | F11, F12, F14, F15, F38, F41, F44, F47 |
| S10 | G13 | 8 | yes | +0x60/16B / R<br>+0x60/16B memory[0,32) / R<br>+0x60/16B map{V[0,32)->M[32,64)} / R / floating point<br>+0x60/16B memory[64,128) / R<br>+0x70/16B / W<br>+0x70/16B memory[0,32) / W<br>+0x70/16B map{V[0,32)->M[32,64)} / W / floating point<br>+0x70/16B memory[64,128) / W | F17, F18, F25, F26, F27, F28, F29, F30 |
| S11 | G14 | 2 | yes | +0x0/4B / R<br>+0x8/8B / W | F19, F20 |
| S12 | G16 | 1 | yes | +0x50/8B / R / integer | F22 |
| S13 | G18 | 1 | yes | +0x24/4B / R / floating point | F24 |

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
| G9 | stack frame activation | - | F7 / psm_stack_pointer_caller | must |
| G10 | unknown origin | - | - | unknown |
| G11 | unknown origin | - | - | unknown |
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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path agreed on the current value, while each alternative still preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|
| `O14 (psm_stack_pointer_callee / V2)` | data pointer | 64 bits | lower alternative | none | must | C0 / `true` | `O10 (psm_stack_pointer_callee / op4)` |
| `O14 (psm_stack_pointer_callee / V2)` | data pointer | 64 bits | upper requirement | none | must | C0 / `true` | `O10 (psm_stack_pointer_callee / op4)` |
| `O15 (psm_stack_pointer_callee / V3)` | data pointer | 64 bits | lower alternative | none | must | C0 / `true` | `O10 (psm_stack_pointer_callee / op4)` |
| `O15 (psm_stack_pointer_callee / V3)` | data pointer | 64 bits | upper requirement | none | must | C0 / `true` | `O10 (psm_stack_pointer_callee / op4)` |
| `O35 (psm_recursive_A / V5)` | data pointer | 64 bits | lower alternative | none | must | C1 / `true` | `O24 (psm_recursive_A / op2)` |
| `O35 (psm_recursive_A / V5)` | data pointer | 64 bits | upper requirement | none | must | C1 / `true` | `O24 (psm_recursive_A / op2)` |
| `O31 (psm_recursive_A / V1)` | data pointer | 64 bits | lower alternative | none | must | C1 / `true` | `O24 (psm_recursive_A / op2)` |
| `O31 (psm_recursive_A / V1)` | data pointer | 64 bits | upper requirement | none | must | C1 / `true` | `O24 (psm_recursive_A / op2)` |
| `O57 (psm_shared_device_reader / V8)` | data pointer | 64 bits | lower alternative | none | must | C2 / `true` | `O43 (psm_shared_device_reader / op2)` |
| `O57 (psm_shared_device_reader / V8)` | data pointer | 64 bits | upper requirement | none | must | C2 / `true` | `O43 (psm_shared_device_reader / op2)` |
| `O50 (psm_shared_device_reader / V1)` | data pointer | 64 bits | lower alternative | none | must | C2 / `true` | `O43 (psm_shared_device_reader / op2)` |
| `O50 (psm_shared_device_reader / V1)` | data pointer | 64 bits | upper requirement | none | must | C2 / `true` | `O43 (psm_shared_device_reader / op2)` |
| `O51 (psm_shared_device_reader / V2)` | data pointer | 64 bits | lower alternative | none | must | C2 / `true` | `O45 (psm_shared_device_reader / op4)` |
| `O51 (psm_shared_device_reader / V2)` | data pointer | 64 bits | upper requirement | none | must | C2 / `true` | `O45 (psm_shared_device_reader / op4)` |
| `O52 (psm_shared_device_reader / V3)` | data pointer | 64 bits | lower alternative | none | must | C2 / `true` | `O45 (psm_shared_device_reader / op4)` |
| `O52 (psm_shared_device_reader / V3)` | data pointer | 64 bits | upper requirement | none | must | C2 / `true` | `O45 (psm_shared_device_reader / op4)` |
| `O57 (psm_shared_device_reader / V8)` | data pointer | 64 bits | lower alternative | none | must | C2 / `true` | `O47 (psm_shared_device_reader / op6)` |
| `O57 (psm_shared_device_reader / V8)` | data pointer | 64 bits | upper requirement | none | must | C2 / `true` | `O47 (psm_shared_device_reader / op6)` |
| `O54 (psm_shared_device_reader / V5)` | data pointer | 64 bits | lower alternative | none | must | C2 / `true` | `O47 (psm_shared_device_reader / op6)` |
| `O54 (psm_shared_device_reader / V5)` | data pointer | 64 bits | upper requirement | none | must | C2 / `true` | `O47 (psm_shared_device_reader / op6)` |
| `O72 (psm_recursive_C / V5)` | data pointer | 64 bits | lower alternative | none | must | C3 / `true` | `O64 (psm_recursive_C / op2)` |
| `O72 (psm_recursive_C / V5)` | data pointer | 64 bits | upper requirement | none | must | C3 / `true` | `O64 (psm_recursive_C / op2)` |
| `O69 (psm_recursive_C / V2)` | data pointer | 64 bits | lower alternative | none | must | C3 / `true` | `O64 (psm_recursive_C / op2)` |
| `O69 (psm_recursive_C / V2)` | data pointer | 64 bits | upper requirement | none | must | C3 / `true` | `O64 (psm_recursive_C / op2)` |
| `O94 (psm_weapon_guarded_caller / V8)` | data pointer | 64 bits | lower alternative | none | must | C4 / `true` | `O78 (psm_weapon_guarded_caller / op2)` |
| `O94 (psm_weapon_guarded_caller / V8)` | data pointer | 64 bits | upper requirement | none | must | C4 / `true` | `O78 (psm_weapon_guarded_caller / op2)` |
| `O88 (psm_weapon_guarded_caller / V2)` | data pointer | 64 bits | lower alternative | none | must | C4 / `true` | `O78 (psm_weapon_guarded_caller / op2)` |
| `O88 (psm_weapon_guarded_caller / V2)` | data pointer | 64 bits | upper requirement | none | must | C4 / `true` | `O78 (psm_weapon_guarded_caller / op2)` |
| `O87 (psm_weapon_guarded_caller / V1)` | data pointer | 64 bits | lower alternative | none | must | C5 / `(true && value:v3[unique:slot1:4] == const:3:4)` | `O84 (psm_weapon_guarded_caller / op8)` |
| `O87 (psm_weapon_guarded_caller / V1)` | data pointer | 64 bits | upper requirement | none | must | C5 / `(true && value:v3[unique:slot1:4] == const:3:4)` | `O84 (psm_weapon_guarded_caller / op8)` |
| `O91 (psm_weapon_guarded_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C5 / `(true && value:v3[unique:slot1:4] == const:3:4)` | `O84 (psm_weapon_guarded_caller / op8)` |
| `O91 (psm_weapon_guarded_caller / V5)` | data pointer | 64 bits | upper requirement | none | must | C5 / `(true && value:v3[unique:slot1:4] == const:3:4)` | `O84 (psm_weapon_guarded_caller / op8)` |
| `O119 (psm_ped_guarded_caller / V8)` | data pointer | 64 bits | lower alternative | none | must | C6 / `true` | `O103 (psm_ped_guarded_caller / op2)` |
| `O119 (psm_ped_guarded_caller / V8)` | data pointer | 64 bits | upper requirement | none | must | C6 / `true` | `O103 (psm_ped_guarded_caller / op2)` |
| `O113 (psm_ped_guarded_caller / V2)` | data pointer | 64 bits | lower alternative | none | must | C6 / `true` | `O103 (psm_ped_guarded_caller / op2)` |
| `O113 (psm_ped_guarded_caller / V2)` | data pointer | 64 bits | upper requirement | none | must | C6 / `true` | `O103 (psm_ped_guarded_caller / op2)` |
| `O112 (psm_ped_guarded_caller / V1)` | data pointer | 64 bits | lower alternative | none | must | C7 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O109 (psm_ped_guarded_caller / op8)` |
| `O112 (psm_ped_guarded_caller / V1)` | data pointer | 64 bits | upper requirement | none | must | C7 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O109 (psm_ped_guarded_caller / op8)` |
| `O116 (psm_ped_guarded_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C7 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O109 (psm_ped_guarded_caller / op8)` |
| `O116 (psm_ped_guarded_caller / V5)` | data pointer | 64 bits | upper requirement | none | must | C7 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O109 (psm_ped_guarded_caller / op8)` |
| `O136 (psm_stack_pointer_caller / V4)` | data pointer | 64 bits | lower alternative | none | must | C8 / `true` | `O130 (psm_stack_pointer_caller / op3)` |
| `O136 (psm_stack_pointer_caller / V4)` | data pointer | 64 bits | upper requirement | none | must | C8 / `true` | `O130 (psm_stack_pointer_caller / op3)` |
| `O134 (psm_stack_pointer_caller / V2)` | data pointer | 64 bits | lower alternative | none | must | C8 / `true` | `O130 (psm_stack_pointer_caller / op3)` |
| `O134 (psm_stack_pointer_caller / V2)` | data pointer | 64 bits | upper requirement | none | must | C8 / `true` | `O130 (psm_stack_pointer_caller / op3)` |
| `O170 (psm_shared_object_reader / V15)` | data pointer | 64 bits | lower alternative | none | must | C9 / `true` | `O142 (psm_shared_object_reader / op2)` |
| `O170 (psm_shared_object_reader / V15)` | data pointer | 64 bits | upper requirement | none | must | C9 / `true` | `O142 (psm_shared_object_reader / op2)` |
| `O156 (psm_shared_object_reader / V1)` | data pointer | 64 bits | lower alternative | none | must | C9 / `true` | `O142 (psm_shared_object_reader / op2)` |
| `O156 (psm_shared_object_reader / V1)` | data pointer | 64 bits | upper requirement | none | must | C9 / `true` | `O142 (psm_shared_object_reader / op2)` |
| `O170 (psm_shared_object_reader / V15)` | data pointer | 64 bits | lower alternative | none | must | C9 / `true` | `O144 (psm_shared_object_reader / op4)` |
| `O170 (psm_shared_object_reader / V15)` | data pointer | 64 bits | upper requirement | none | must | C9 / `true` | `O144 (psm_shared_object_reader / op4)` |
| `O158 (psm_shared_object_reader / V3)` | data pointer | 64 bits | lower alternative | none | must | C9 / `true` | `O144 (psm_shared_object_reader / op4)` |
| `O158 (psm_shared_object_reader / V3)` | data pointer | 64 bits | upper requirement | none | must | C9 / `true` | `O144 (psm_shared_object_reader / op4)` |
| `O159 (psm_shared_object_reader / V4)` | data pointer | 64 bits | lower alternative | none | must | C9 / `true` | `O146 (psm_shared_object_reader / op6)` |
| `O159 (psm_shared_object_reader / V4)` | data pointer | 64 bits | upper requirement | none | must | C9 / `true` | `O146 (psm_shared_object_reader / op6)` |
| `O160 (psm_shared_object_reader / V5)` | data pointer | 64 bits | lower alternative | none | must | C9 / `true` | `O146 (psm_shared_object_reader / op6)` |
| `O160 (psm_shared_object_reader / V5)` | data pointer | 64 bits | upper requirement | none | must | C9 / `true` | `O146 (psm_shared_object_reader / op6)` |
| `O170 (psm_shared_object_reader / V15)` | data pointer | 64 bits | lower alternative | none | must | C9 / `true` | `O150 (psm_shared_object_reader / op10)` |
| `O170 (psm_shared_object_reader / V15)` | data pointer | 64 bits | upper requirement | none | must | C9 / `true` | `O150 (psm_shared_object_reader / op10)` |
| `O164 (psm_shared_object_reader / V9)` | data pointer | 64 bits | lower alternative | none | must | C9 / `true` | `O150 (psm_shared_object_reader / op10)` |
| `O164 (psm_shared_object_reader / V9)` | data pointer | 64 bits | upper requirement | none | must | C9 / `true` | `O150 (psm_shared_object_reader / op10)` |
| `O170 (psm_shared_object_reader / V15)` | data pointer | 64 bits | lower alternative | none | must | C9 / `true` | `O153 (psm_shared_object_reader / op13)` |
| `O170 (psm_shared_object_reader / V15)` | data pointer | 64 bits | upper requirement | none | must | C9 / `true` | `O153 (psm_shared_object_reader / op13)` |
| `O167 (psm_shared_object_reader / V12)` | data pointer | 64 bits | lower alternative | none | must | C9 / `true` | `O153 (psm_shared_object_reader / op13)` |
| `O167 (psm_shared_object_reader / V12)` | data pointer | 64 bits | upper requirement | none | must | C9 / `true` | `O153 (psm_shared_object_reader / op13)` |
| `O190 (psm_recursive_B / V5)` | data pointer | 64 bits | lower alternative | none | must | C10 / `true` | `O182 (psm_recursive_B / op2)` |
| `O190 (psm_recursive_B / V5)` | data pointer | 64 bits | upper requirement | none | must | C10 / `true` | `O182 (psm_recursive_B / op2)` |
| `O187 (psm_recursive_B / V2)` | data pointer | 64 bits | lower alternative | none | must | C10 / `true` | `O182 (psm_recursive_B / op2)` |
| `O187 (psm_recursive_B / V2)` | data pointer | 64 bits | upper requirement | none | must | C10 / `true` | `O182 (psm_recursive_B / op2)` |
| `O211 (psm_packed_lane_transform / V8)` | data pointer | 64 bits | lower alternative | none | must | C11 / `true` | `O196 (psm_packed_lane_transform / op2)` |
| `O211 (psm_packed_lane_transform / V8)` | data pointer | 64 bits | upper requirement | none | must | C11 / `true` | `O196 (psm_packed_lane_transform / op2)` |
| `O204 (psm_packed_lane_transform / V1)` | data pointer | 64 bits | lower alternative | none | must | C11 / `true` | `O196 (psm_packed_lane_transform / op2)` |
| `O204 (psm_packed_lane_transform / V1)` | data pointer | 64 bits | upper requirement | none | must | C11 / `true` | `O196 (psm_packed_lane_transform / op2)` |
| `O211 (psm_packed_lane_transform / V8)` | data pointer | 64 bits | lower alternative | none | must | C11 / `true` | `O201 (psm_packed_lane_transform / op7)` |
| `O211 (psm_packed_lane_transform / V8)` | data pointer | 64 bits | upper requirement | none | must | C11 / `true` | `O201 (psm_packed_lane_transform / op7)` |
| `O209 (psm_packed_lane_transform / V6)` | data pointer | 64 bits | lower alternative | none | must | C11 / `true` | `O201 (psm_packed_lane_transform / op7)` |
| `O209 (psm_packed_lane_transform / V6)` | data pointer | 64 bits | upper requirement | none | must | C11 / `true` | `O201 (psm_packed_lane_transform / op7)` |
| `O227 (psm_standalone_configuration / V4)` | data pointer | 64 bits | lower alternative | none | must | C12 / `true` | `O220 (psm_standalone_configuration / op2)` |
| `O227 (psm_standalone_configuration / V4)` | data pointer | 64 bits | upper requirement | none | must | C12 / `true` | `O220 (psm_standalone_configuration / op2)` |
| `O224 (psm_standalone_configuration / V1)` | data pointer | 64 bits | lower alternative | none | must | C12 / `true` | `O220 (psm_standalone_configuration / op2)` |
| `O224 (psm_standalone_configuration / V1)` | data pointer | 64 bits | upper requirement | none | must | C12 / `true` | `O220 (psm_standalone_configuration / op2)` |
| `O227 (psm_standalone_configuration / V4)` | data pointer | 64 bits | lower alternative | none | must | C12 / `true` | `O222 (psm_standalone_configuration / op4)` |
| `O227 (psm_standalone_configuration / V4)` | data pointer | 64 bits | upper requirement | none | must | C12 / `true` | `O222 (psm_standalone_configuration / op4)` |
| `O226 (psm_standalone_configuration / V3)` | data pointer | 64 bits | lower alternative | none | must | C12 / `true` | `O222 (psm_standalone_configuration / op4)` |
| `O226 (psm_standalone_configuration / V3)` | data pointer | 64 bits | upper requirement | none | must | C12 / `true` | `O222 (psm_standalone_configuration / op4)` |
| `O249 (psm_vehicle_guarded_caller / V8)` | data pointer | 64 bits | lower alternative | none | must | C13 / `true` | `O233 (psm_vehicle_guarded_caller / op2)` |
| `O249 (psm_vehicle_guarded_caller / V8)` | data pointer | 64 bits | upper requirement | none | must | C13 / `true` | `O233 (psm_vehicle_guarded_caller / op2)` |
| `O243 (psm_vehicle_guarded_caller / V2)` | data pointer | 64 bits | lower alternative | none | must | C13 / `true` | `O233 (psm_vehicle_guarded_caller / op2)` |
| `O243 (psm_vehicle_guarded_caller / V2)` | data pointer | 64 bits | upper requirement | none | must | C13 / `true` | `O233 (psm_vehicle_guarded_caller / op2)` |
| `O242 (psm_vehicle_guarded_caller / V1)` | data pointer | 64 bits | lower alternative | none | must | C14 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O239 (psm_vehicle_guarded_caller / op8)` |
| `O242 (psm_vehicle_guarded_caller / V1)` | data pointer | 64 bits | upper requirement | none | must | C14 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O239 (psm_vehicle_guarded_caller / op8)` |
| `O246 (psm_vehicle_guarded_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C14 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O239 (psm_vehicle_guarded_caller / op8)` |
| `O246 (psm_vehicle_guarded_caller / V5)` | data pointer | 64 bits | upper requirement | none | must | C14 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O239 (psm_vehicle_guarded_caller / op8)` |
| `O274 (psm_tool_guarded_caller / V8)` | data pointer | 64 bits | lower alternative | none | must | C15 / `true` | `O258 (psm_tool_guarded_caller / op2)` |
| `O274 (psm_tool_guarded_caller / V8)` | data pointer | 64 bits | upper requirement | none | must | C15 / `true` | `O258 (psm_tool_guarded_caller / op2)` |
| `O268 (psm_tool_guarded_caller / V2)` | data pointer | 64 bits | lower alternative | none | must | C15 / `true` | `O258 (psm_tool_guarded_caller / op2)` |
| `O268 (psm_tool_guarded_caller / V2)` | data pointer | 64 bits | upper requirement | none | must | C15 / `true` | `O258 (psm_tool_guarded_caller / op2)` |
| `O267 (psm_tool_guarded_caller / V1)` | data pointer | 64 bits | lower alternative | none | must | C16 / `(true && value:v3[unique:slot1:4] == const:4:4)` | `O264 (psm_tool_guarded_caller / op8)` |
| `O267 (psm_tool_guarded_caller / V1)` | data pointer | 64 bits | upper requirement | none | must | C16 / `(true && value:v3[unique:slot1:4] == const:4:4)` | `O264 (psm_tool_guarded_caller / op8)` |
| `O271 (psm_tool_guarded_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C16 / `(true && value:v3[unique:slot1:4] == const:4:4)` | `O264 (psm_tool_guarded_caller / op8)` |
| `O271 (psm_tool_guarded_caller / V5)` | data pointer | 64 bits | upper requirement | none | must | C16 / `(true && value:v3[unique:slot1:4] == const:4:4)` | `O264 (psm_tool_guarded_caller / op8)` |
| `O5 (psm_unknown_guard_caller / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O1 (psm_unknown_guard_caller / op2)` |
| `O13 (psm_stack_pointer_callee / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | - | `O8 (psm_stack_pointer_callee / op2)` |
| `O15 (psm_stack_pointer_callee / V3)` | data pointer | 64 bits | upper requirement | read pointee | must | C0 / `true` | `O10 (psm_stack_pointer_callee / op4)` |
| `O33 (psm_recursive_A / V3)` | boolean | 8 bits | lower alternative | none | must | - | `O25 (psm_recursive_A / op3)` |
| `O32 (psm_recursive_A / V2)` | integer | 32 bits | upper requirement | none | must | - | `O25 (psm_recursive_A / op3)` |
| `O33 (psm_recursive_A / V3)` | boolean | 8 bits | upper requirement | none | must | - | `O26 (psm_recursive_A / op4)` |
| `O31 (psm_recursive_A / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C1 / `true` | `O24 (psm_recursive_A / op2)` |
| `O40 (psm_recursive_A / V10)` | code pointer | unspecified | upper requirement | none | must | - | `O27 (psm_recursive_A / op5)` |
| `O50 (psm_shared_device_reader / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C2 / `true` | `O43 (psm_shared_device_reader / op2)` |
| `O52 (psm_shared_device_reader / V3)` | data pointer | 64 bits | upper requirement | read pointee | must | C2 / `true` | `O45 (psm_shared_device_reader / op4)` |
| `O54 (psm_shared_device_reader / V5)` | data pointer | 64 bits | upper requirement | read pointee | must | C2 / `true` | `O47 (psm_shared_device_reader / op6)` |
| `O69 (psm_recursive_C / V2)` | data pointer | 64 bits | upper requirement | read pointee | must | C3 / `true` | `O64 (psm_recursive_C / op2)` |
| `O75 (psm_recursive_C / V8)` | code pointer | unspecified | upper requirement | none | must | - | `O65 (psm_recursive_C / op3)` |
| `O90 (psm_weapon_guarded_caller / V4)` | boolean | 8 bits | lower alternative | none | must | - | `O79 (psm_weapon_guarded_caller / op3)` |
| `O89 (psm_weapon_guarded_caller / V3)` | integer | 32 bits | upper requirement | none | must | - | `O79 (psm_weapon_guarded_caller / op3)` |
| `O90 (psm_weapon_guarded_caller / V4)` | boolean | 8 bits | upper requirement | none | must | - | `O80 (psm_weapon_guarded_caller / op4)` |
| `O93 (psm_weapon_guarded_caller / V7)` | integer | 64 bits | lower alternative | none | must | - | `O85 (psm_weapon_guarded_caller / op9)` |
| `O92 (psm_weapon_guarded_caller / V6)` | integer | 64 bits | upper requirement | none | must | - | `O85 (psm_weapon_guarded_caller / op9)` |
| `O88 (psm_weapon_guarded_caller / V2)` | data pointer | 64 bits | upper requirement | read pointee | must | C4 / `true` | `O78 (psm_weapon_guarded_caller / op2)` |
| `O91 (psm_weapon_guarded_caller / V5)` | data pointer | 64 bits | upper requirement | read pointee | must | C5 / `(true && value:v3[unique:slot1:4] == const:3:4)` | `O84 (psm_weapon_guarded_caller / op8)` |
| `O100 (psm_weapon_guarded_caller / V14)` | code pointer | unspecified | upper requirement | none | must | - | `O82 (psm_weapon_guarded_caller / op6)` |
| `O115 (psm_ped_guarded_caller / V4)` | boolean | 8 bits | lower alternative | none | must | - | `O104 (psm_ped_guarded_caller / op3)` |
| `O114 (psm_ped_guarded_caller / V3)` | integer | 32 bits | upper requirement | none | must | - | `O104 (psm_ped_guarded_caller / op3)` |
| `O115 (psm_ped_guarded_caller / V4)` | boolean | 8 bits | upper requirement | none | must | - | `O105 (psm_ped_guarded_caller / op4)` |
| `O118 (psm_ped_guarded_caller / V7)` | integer | 32 bits | lower alternative | none | must | - | `O110 (psm_ped_guarded_caller / op9)` |
| `O117 (psm_ped_guarded_caller / V6)` | integer | 32 bits | upper requirement | none | must | - | `O110 (psm_ped_guarded_caller / op9)` |
| `O113 (psm_ped_guarded_caller / V2)` | data pointer | 64 bits | upper requirement | read pointee | must | C6 / `true` | `O103 (psm_ped_guarded_caller / op2)` |
| `O116 (psm_ped_guarded_caller / V5)` | data pointer | 64 bits | upper requirement | read pointee | must | C7 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O109 (psm_ped_guarded_caller / op8)` |
| `O125 (psm_ped_guarded_caller / V14)` | code pointer | unspecified | upper requirement | none | must | - | `O107 (psm_ped_guarded_caller / op6)` |
| `O134 (psm_stack_pointer_caller / V2)` | data pointer | 64 bits | upper requirement | write pointee | must | C8 / `true` | `O130 (psm_stack_pointer_caller / op3)` |
| `O139 (psm_stack_pointer_caller / V7)` | code pointer | unspecified | upper requirement | none | must | - | `O131 (psm_stack_pointer_caller / op4)` |
| `O156 (psm_shared_object_reader / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C9 / `true` | `O142 (psm_shared_object_reader / op2)` |
| `O158 (psm_shared_object_reader / V3)` | data pointer | 64 bits | upper requirement | read pointee | must | C9 / `true` | `O144 (psm_shared_object_reader / op4)` |
| `O160 (psm_shared_object_reader / V5)` | data pointer | 64 bits | upper requirement | read pointee | must | C9 / `true` | `O146 (psm_shared_object_reader / op6)` |
| `O164 (psm_shared_object_reader / V9)` | data pointer | 64 bits | upper requirement | read pointee | must | C9 / `true` | `O150 (psm_shared_object_reader / op10)` |
| `O167 (psm_shared_object_reader / V12)` | data pointer | 64 bits | upper requirement | read pointee | must | C9 / `true` | `O153 (psm_shared_object_reader / op13)` |
| `O187 (psm_recursive_B / V2)` | data pointer | 64 bits | upper requirement | read pointee | must | C10 / `true` | `O182 (psm_recursive_B / op2)` |
| `O193 (psm_recursive_B / V8)` | code pointer | unspecified | upper requirement | none | must | - | `O183 (psm_recursive_B / op3)` |
| `O207 (psm_packed_lane_transform / V4)` | floating point | 32 bits | lower alternative | none | must | - | `O198 (psm_packed_lane_transform / op4)` |
| `O206 (psm_packed_lane_transform / V3)` | floating point | 32 bits | upper requirement | none | must | - | `O198 (psm_packed_lane_transform / op4)` |
| `O204 (psm_packed_lane_transform / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C11 / `true` | `O196 (psm_packed_lane_transform / op2)` |
| `O209 (psm_packed_lane_transform / V6)` | data pointer | 64 bits | upper requirement | write pointee | must | C11 / `true` | `O201 (psm_packed_lane_transform / op7)` |
| `O224 (psm_standalone_configuration / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C12 / `true` | `O220 (psm_standalone_configuration / op2)` |
| `O226 (psm_standalone_configuration / V3)` | data pointer | 64 bits | upper requirement | write pointee | must | C12 / `true` | `O222 (psm_standalone_configuration / op4)` |
| `O245 (psm_vehicle_guarded_caller / V4)` | boolean | 8 bits | lower alternative | none | must | - | `O234 (psm_vehicle_guarded_caller / op3)` |
| `O244 (psm_vehicle_guarded_caller / V3)` | integer | 32 bits | upper requirement | none | must | - | `O234 (psm_vehicle_guarded_caller / op3)` |
| `O245 (psm_vehicle_guarded_caller / V4)` | boolean | 8 bits | upper requirement | none | must | - | `O235 (psm_vehicle_guarded_caller / op4)` |
| `O248 (psm_vehicle_guarded_caller / V7)` | integer | 64 bits | lower alternative | none | must | - | `O240 (psm_vehicle_guarded_caller / op9)` |
| `O247 (psm_vehicle_guarded_caller / V6)` | integer | 64 bits | upper requirement | none | must | - | `O240 (psm_vehicle_guarded_caller / op9)` |
| `O243 (psm_vehicle_guarded_caller / V2)` | data pointer | 64 bits | upper requirement | read pointee | must | C13 / `true` | `O233 (psm_vehicle_guarded_caller / op2)` |
| `O246 (psm_vehicle_guarded_caller / V5)` | data pointer | 64 bits | upper requirement | read pointee | must | C14 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O239 (psm_vehicle_guarded_caller / op8)` |
| `O255 (psm_vehicle_guarded_caller / V14)` | code pointer | unspecified | upper requirement | none | must | - | `O237 (psm_vehicle_guarded_caller / op6)` |
| `O270 (psm_tool_guarded_caller / V4)` | boolean | 8 bits | lower alternative | none | must | - | `O259 (psm_tool_guarded_caller / op3)` |
| `O269 (psm_tool_guarded_caller / V3)` | integer | 32 bits | upper requirement | none | must | - | `O259 (psm_tool_guarded_caller / op3)` |
| `O270 (psm_tool_guarded_caller / V4)` | boolean | 8 bits | upper requirement | none | must | - | `O260 (psm_tool_guarded_caller / op4)` |
| `O273 (psm_tool_guarded_caller / V7)` | floating point | 32 bits | lower alternative | none | must | - | `O265 (psm_tool_guarded_caller / op9)` |
| `O272 (psm_tool_guarded_caller / V6)` | floating point | 32 bits | upper requirement | none | must | - | `O265 (psm_tool_guarded_caller / op9)` |
| `O268 (psm_tool_guarded_caller / V2)` | data pointer | 64 bits | upper requirement | read pointee | must | C15 / `true` | `O258 (psm_tool_guarded_caller / op2)` |
| `O271 (psm_tool_guarded_caller / V5)` | data pointer | 64 bits | upper requirement | read pointee | must | C16 / `(true && value:v3[unique:slot1:4] == const:4:4)` | `O264 (psm_tool_guarded_caller / op8)` |
| `O280 (psm_tool_guarded_caller / V14)` | code pointer | unspecified | upper requirement | none | must | - | `O262 (psm_tool_guarded_caller / op6)` |
| `O133 (psm_stack_pointer_caller / V1)` | data pointer | 64 bits | upper requirement | none | must | C23 / `callsite(psm-function-sha256-v1-7ac855b7f546f646ccebd3cdf78734155ff1abcaf7b5d523b9cf01ee214966d5,op=4) && (true)` | `O131 (psm_stack_pointer_caller / op4)` |
| `O190 (psm_recursive_B / V5)` | data pointer | 64 bits | lower alternative | none | may | C18 / `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | `O27 (psm_recursive_A / op5)` |
| `O72 (psm_recursive_C / V5)` | data pointer | 64 bits | upper requirement | none | may | C19 / `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | `O65 (psm_recursive_C / op3)` |
| `O94 (psm_weapon_guarded_caller / V8)` | data pointer | 64 bits | upper requirement | none | may | C21 / `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | `O82 (psm_weapon_guarded_caller / op6)` |
| `O274 (psm_tool_guarded_caller / V8)` | data pointer | 64 bits | upper requirement | none | may | C27 / `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | `O262 (psm_tool_guarded_caller / op6)` |
| `O35 (psm_recursive_A / V5)` | data pointer | 64 bits | lower alternative | none | may | C19 / `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | `O65 (psm_recursive_C / op3)` |
| `O190 (psm_recursive_B / V5)` | data pointer | 64 bits | upper requirement | none | may | C24 / `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | `O183 (psm_recursive_B / op3)` |
| `O57 (psm_shared_device_reader / V8)` | data pointer | 64 bits | lower alternative | none | may | C21 / `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | `O82 (psm_weapon_guarded_caller / op6)` |
| `O170 (psm_shared_object_reader / V15)` | data pointer | 64 bits | lower alternative | none | may | C22 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O107 (psm_ped_guarded_caller / op6)` |
| `O162 (psm_shared_object_reader / V7)` | data pointer | 64 bits | lower alternative | none | must | C9 / `true` | `O150 (psm_shared_object_reader / op10)` |
| `O166 (psm_shared_object_reader / V11)` | data pointer | 64 bits | lower alternative | none | must | C9 / `true` | `O153 (psm_shared_object_reader / op13)` |
| `O4 (psm_unknown_guard_caller / V2)` | data pointer | 64 bits | upper requirement | none | may | C17 / `callsite(psm-function-sha256-v1-0046ffaffefdd7c4176415501461e62b8a82d13834b58333b06d8fa8e1b46b31,op=2) && (true)` | `O1 (psm_unknown_guard_caller / op2)` |
| `O119 (psm_ped_guarded_caller / V8)` | data pointer | 64 bits | upper requirement | none | may | C22 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O107 (psm_ped_guarded_caller / op6)` |
| `O249 (psm_vehicle_guarded_caller / V8)` | data pointer | 64 bits | upper requirement | none | may | C26 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O237 (psm_vehicle_guarded_caller / op6)` |
| `O166 (psm_shared_object_reader / V11)` | data pointer | 64 bits | upper requirement | none | must | C9 / `true` | `O153 (psm_shared_object_reader / op13)` |
| `O72 (psm_recursive_C / V5)` | data pointer | 64 bits | lower alternative | none | may | C24 / `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | `O183 (psm_recursive_B / op3)` |
| `O35 (psm_recursive_A / V5)` | data pointer | 64 bits | upper requirement | none | may | C18 / `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | `O27 (psm_recursive_A / op5)` |
| `O170 (psm_shared_object_reader / V15)` | data pointer | 64 bits | lower alternative | none | may | C26 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O237 (psm_vehicle_guarded_caller / op6)` |
| `O57 (psm_shared_device_reader / V8)` | data pointer | 64 bits | lower alternative | none | may | C27 / `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | `O262 (psm_tool_guarded_caller / op6)` |
| `O14 (psm_stack_pointer_callee / V2)` | data pointer | 64 bits | upper requirement | read pointee | must | C0 / `true` | `O10 (psm_stack_pointer_callee / op4)` |
| `O35 (psm_recursive_A / V5)` | data pointer | 64 bits | upper requirement | read pointee | must | C1 / `true` | `O24 (psm_recursive_A / op2)` |
| `O57 (psm_shared_device_reader / V8)` | data pointer | 64 bits | upper requirement | read pointee | must | C2 / `true` | `O43 (psm_shared_device_reader / op2)` |
| `O51 (psm_shared_device_reader / V2)` | data pointer | 64 bits | upper requirement | read pointee | must | C2 / `true` | `O45 (psm_shared_device_reader / op4)` |
| `O72 (psm_recursive_C / V5)` | data pointer | 64 bits | upper requirement | read pointee | must | C3 / `true` | `O64 (psm_recursive_C / op2)` |
| `O94 (psm_weapon_guarded_caller / V8)` | data pointer | 64 bits | upper requirement | read pointee | must | C4 / `true` | `O78 (psm_weapon_guarded_caller / op2)` |
| `O87 (psm_weapon_guarded_caller / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C5 / `(true && value:v3[unique:slot1:4] == const:3:4)` | `O84 (psm_weapon_guarded_caller / op8)` |
| `O119 (psm_ped_guarded_caller / V8)` | data pointer | 64 bits | upper requirement | read pointee | must | C6 / `true` | `O103 (psm_ped_guarded_caller / op2)` |
| `O112 (psm_ped_guarded_caller / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C7 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O109 (psm_ped_guarded_caller / op8)` |
| `O136 (psm_stack_pointer_caller / V4)` | data pointer | 64 bits | upper requirement | write pointee | must | C8 / `true` | `O130 (psm_stack_pointer_caller / op3)` |
| `O170 (psm_shared_object_reader / V15)` | data pointer | 64 bits | upper requirement | read pointee | must | C9 / `true` | `O142 (psm_shared_object_reader / op2)` |
| `O159 (psm_shared_object_reader / V4)` | data pointer | 64 bits | upper requirement | read pointee | must | C9 / `true` | `O146 (psm_shared_object_reader / op6)` |
| `O166 (psm_shared_object_reader / V11)` | data pointer | 64 bits | upper requirement | read pointee | must | C9 / `true` | `O153 (psm_shared_object_reader / op13)` |
| `O190 (psm_recursive_B / V5)` | data pointer | 64 bits | upper requirement | read pointee | must | C10 / `true` | `O182 (psm_recursive_B / op2)` |
| `O211 (psm_packed_lane_transform / V8)` | data pointer | 64 bits | upper requirement | read pointee | must | C11 / `true` | `O196 (psm_packed_lane_transform / op2)` |
| `O211 (psm_packed_lane_transform / V8)` | data pointer | 64 bits | upper requirement | write pointee | must | C11 / `true` | `O201 (psm_packed_lane_transform / op7)` |
| `O227 (psm_standalone_configuration / V4)` | data pointer | 64 bits | upper requirement | read pointee | must | C12 / `true` | `O220 (psm_standalone_configuration / op2)` |
| `O227 (psm_standalone_configuration / V4)` | data pointer | 64 bits | upper requirement | write pointee | must | C12 / `true` | `O222 (psm_standalone_configuration / op4)` |
| `O249 (psm_vehicle_guarded_caller / V8)` | data pointer | 64 bits | upper requirement | read pointee | must | C13 / `true` | `O233 (psm_vehicle_guarded_caller / op2)` |
| `O242 (psm_vehicle_guarded_caller / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C14 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O239 (psm_vehicle_guarded_caller / op8)` |
| `O274 (psm_tool_guarded_caller / V8)` | data pointer | 64 bits | upper requirement | read pointee | must | C15 / `true` | `O258 (psm_tool_guarded_caller / op2)` |
| `O267 (psm_tool_guarded_caller / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C16 / `(true && value:v3[unique:slot1:4] == const:4:4)` | `O264 (psm_tool_guarded_caller / op8)` |
| `O135 (psm_stack_pointer_caller / V3)` | data pointer | 64 bits | upper requirement | none | must | C23 / `callsite(psm-function-sha256-v1-7ac855b7f546f646ccebd3cdf78734155ff1abcaf7b5d523b9cf01ee214966d5,op=4) && (true)` | `O128 (psm_stack_pointer_caller / op1)` |
| `O187 (psm_recursive_B / V2)` | data pointer | 64 bits | lower alternative | none | may | C10 / `true` | `O182 (psm_recursive_B / op2)` |
| `O31 (psm_recursive_A / V1)` | data pointer | 64 bits | lower alternative | none | may | C1 / `true` | `O24 (psm_recursive_A / op2)` |
| `O50 (psm_shared_device_reader / V1)` | data pointer | 64 bits | lower alternative | none | may | C2 / `true` | `O43 (psm_shared_device_reader / op2)` |
| `O54 (psm_shared_device_reader / V5)` | data pointer | 64 bits | lower alternative | none | may | C2 / `true` | `O47 (psm_shared_device_reader / op6)` |
| `O156 (psm_shared_object_reader / V1)` | data pointer | 64 bits | lower alternative | none | may | C9 / `true` | `O142 (psm_shared_object_reader / op2)` |
| `O158 (psm_shared_object_reader / V3)` | data pointer | 64 bits | lower alternative | none | may | C9 / `true` | `O144 (psm_shared_object_reader / op4)` |
| `O162 (psm_shared_object_reader / V7)` | data pointer | 64 bits | lower alternative | none | may | C9 / `true` | `O150 (psm_shared_object_reader / op10)` |
| `O166 (psm_shared_object_reader / V11)` | data pointer | 64 bits | lower alternative | none | may | C9 / `true` | `O153 (psm_shared_object_reader / op13)` |
| `O69 (psm_recursive_C / V2)` | data pointer | 64 bits | lower alternative | none | may | C3 / `true` | `O64 (psm_recursive_C / op2)` |
| `O133 (psm_stack_pointer_caller / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C23 / `callsite(psm-function-sha256-v1-7ac855b7f546f646ccebd3cdf78734155ff1abcaf7b5d523b9cf01ee214966d5,op=4) && (true)` | `O131 (psm_stack_pointer_caller / op4)` |
| `O72 (psm_recursive_C / V5)` | data pointer | 64 bits | upper requirement | read pointee | may | C19 / `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | `O65 (psm_recursive_C / op3)` |
| `O94 (psm_weapon_guarded_caller / V8)` | data pointer | 64 bits | upper requirement | read pointee | may | C21 / `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | `O82 (psm_weapon_guarded_caller / op6)` |
| `O274 (psm_tool_guarded_caller / V8)` | data pointer | 64 bits | upper requirement | read pointee | may | C27 / `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | `O262 (psm_tool_guarded_caller / op6)` |
| `O190 (psm_recursive_B / V5)` | data pointer | 64 bits | upper requirement | read pointee | may | C24 / `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | `O183 (psm_recursive_B / op3)` |
| `O4 (psm_unknown_guard_caller / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C17 / `callsite(psm-function-sha256-v1-0046ffaffefdd7c4176415501461e62b8a82d13834b58333b06d8fa8e1b46b31,op=2) && (true)` | `O1 (psm_unknown_guard_caller / op2)` |
| `O119 (psm_ped_guarded_caller / V8)` | data pointer | 64 bits | upper requirement | read pointee | may | C22 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O107 (psm_ped_guarded_caller / op6)` |
| `O249 (psm_vehicle_guarded_caller / V8)` | data pointer | 64 bits | upper requirement | read pointee | may | C26 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O237 (psm_vehicle_guarded_caller / op6)` |
| `O35 (psm_recursive_A / V5)` | data pointer | 64 bits | upper requirement | read pointee | may | C18 / `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | `O27 (psm_recursive_A / op5)` |
| `O167 (psm_shared_object_reader / V12)` | data pointer | 64 bits | lower alternative | none | may | C9 / `true` | `O153 (psm_shared_object_reader / op13)` |
| `O135 (psm_stack_pointer_caller / V3)` | data pointer | 64 bits | upper requirement | read pointee | must | C23 / `callsite(psm-function-sha256-v1-7ac855b7f546f646ccebd3cdf78734155ff1abcaf7b5d523b9cf01ee214966d5,op=4) && (true)` | `O128 (psm_stack_pointer_caller / op1)` |
| `O210 (psm_packed_lane_transform / V7)` | floating point | 32 bits | lower alternative | none | must | - | `O202 (psm_packed_lane_transform / op8)` |
| `O18 (psm_stack_pointer_callee / V6)` | data pointer | 64 bits | upper requirement | none | must | C28 / `true` | `O7 (psm_stack_pointer_callee / op1)` |
| `O31 (psm_recursive_A / V1)` | data pointer | 64 bits | lower alternative | none | may | C18 / `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | `O23 (psm_recursive_A / op1)` |
| `O31 (psm_recursive_A / V1)` | data pointer | 64 bits | lower alternative | none | may | C19 / `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | `O23 (psm_recursive_A / op1)` |
| `O35 (psm_recursive_A / V5)` | data pointer | 64 bits | upper requirement | none | may | C19 / `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | `O23 (psm_recursive_A / op1)` |
| `O50 (psm_shared_device_reader / V1)` | data pointer | 64 bits | lower alternative | none | may | C21 / `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | `O42 (psm_shared_device_reader / op1)` |
| `O50 (psm_shared_device_reader / V1)` | data pointer | 64 bits | lower alternative | none | may | C27 / `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | `O42 (psm_shared_device_reader / op1)` |
| `O54 (psm_shared_device_reader / V5)` | data pointer | 64 bits | lower alternative | none | may | C21 / `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | `O46 (psm_shared_device_reader / op5)` |
| `O54 (psm_shared_device_reader / V5)` | data pointer | 64 bits | lower alternative | none | may | C27 / `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | `O46 (psm_shared_device_reader / op5)` |
| `O57 (psm_shared_device_reader / V8)` | data pointer | 64 bits | upper requirement | none | may | C21 / `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | `O42 (psm_shared_device_reader / op1)` |
| `O57 (psm_shared_device_reader / V8)` | data pointer | 64 bits | upper requirement | none | may | C27 / `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | `O42 (psm_shared_device_reader / op1)` |
| `O69 (psm_recursive_C / V2)` | data pointer | 64 bits | lower alternative | none | may | C19 / `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | `O63 (psm_recursive_C / op1)` |
| `O69 (psm_recursive_C / V2)` | data pointer | 64 bits | lower alternative | none | may | C24 / `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | `O63 (psm_recursive_C / op1)` |
| `O72 (psm_recursive_C / V5)` | data pointer | 64 bits | upper requirement | none | may | C24 / `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | `O63 (psm_recursive_C / op1)` |
| `O88 (psm_weapon_guarded_caller / V2)` | data pointer | 64 bits | lower alternative | none | may | C21 / `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | `O77 (psm_weapon_guarded_caller / op1)` |
| `O91 (psm_weapon_guarded_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C37 / `(true && value:v3[unique:slot1:4] == const:3:4)` | `O83 (psm_weapon_guarded_caller / op7)` |
| `O87 (psm_weapon_guarded_caller / V1)` | data pointer | 64 bits | upper requirement | none | must | C37 / `(true && value:v3[unique:slot1:4] == const:3:4)` | `O83 (psm_weapon_guarded_caller / op7)` |
| `O113 (psm_ped_guarded_caller / V2)` | data pointer | 64 bits | lower alternative | none | may | C22 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O102 (psm_ped_guarded_caller / op1)` |
| `O116 (psm_ped_guarded_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C40 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O108 (psm_ped_guarded_caller / op7)` |
| `O112 (psm_ped_guarded_caller / V1)` | data pointer | 64 bits | upper requirement | none | must | C40 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O108 (psm_ped_guarded_caller / op7)` |
| `O156 (psm_shared_object_reader / V1)` | data pointer | 64 bits | lower alternative | none | may | C22 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O141 (psm_shared_object_reader / op1)` |
| `O156 (psm_shared_object_reader / V1)` | data pointer | 64 bits | lower alternative | none | may | C26 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O141 (psm_shared_object_reader / op1)` |
| `O158 (psm_shared_object_reader / V3)` | data pointer | 64 bits | lower alternative | none | may | C22 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O143 (psm_shared_object_reader / op3)` |
| `O158 (psm_shared_object_reader / V3)` | data pointer | 64 bits | lower alternative | none | may | C26 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O143 (psm_shared_object_reader / op3)` |
| `O162 (psm_shared_object_reader / V7)` | data pointer | 64 bits | lower alternative | none | may | C22 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O147 (psm_shared_object_reader / op7)` |
| `O162 (psm_shared_object_reader / V7)` | data pointer | 64 bits | lower alternative | none | may | C26 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O147 (psm_shared_object_reader / op7)` |
| `O166 (psm_shared_object_reader / V11)` | data pointer | 64 bits | lower alternative | none | may | C22 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O151 (psm_shared_object_reader / op11)` |
| `O166 (psm_shared_object_reader / V11)` | data pointer | 64 bits | lower alternative | none | may | C26 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O151 (psm_shared_object_reader / op11)` |
| `O170 (psm_shared_object_reader / V15)` | data pointer | 64 bits | upper requirement | none | may | C22 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O141 (psm_shared_object_reader / op1)` |
| `O170 (psm_shared_object_reader / V15)` | data pointer | 64 bits | upper requirement | none | may | C26 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O141 (psm_shared_object_reader / op1)` |
| `O166 (psm_shared_object_reader / V11)` | data pointer | 64 bits | upper requirement | none | may | C22 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O152 (psm_shared_object_reader / op12)` |
| `O166 (psm_shared_object_reader / V11)` | data pointer | 64 bits | upper requirement | none | may | C26 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O152 (psm_shared_object_reader / op12)` |
| `O187 (psm_recursive_B / V2)` | data pointer | 64 bits | lower alternative | none | may | C18 / `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | `O181 (psm_recursive_B / op1)` |
| `O187 (psm_recursive_B / V2)` | data pointer | 64 bits | lower alternative | none | may | C24 / `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | `O181 (psm_recursive_B / op1)` |
| `O190 (psm_recursive_B / V5)` | data pointer | 64 bits | upper requirement | none | may | C18 / `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | `O181 (psm_recursive_B / op1)` |
| `O243 (psm_vehicle_guarded_caller / V2)` | data pointer | 64 bits | lower alternative | none | may | C26 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O232 (psm_vehicle_guarded_caller / op1)` |
| `O246 (psm_vehicle_guarded_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C55 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O238 (psm_vehicle_guarded_caller / op7)` |
| `O242 (psm_vehicle_guarded_caller / V1)` | data pointer | 64 bits | upper requirement | none | must | C55 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O238 (psm_vehicle_guarded_caller / op7)` |
| `O268 (psm_tool_guarded_caller / V2)` | data pointer | 64 bits | lower alternative | none | may | C27 / `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | `O257 (psm_tool_guarded_caller / op1)` |
| `O271 (psm_tool_guarded_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C58 / `(true && value:v3[unique:slot1:4] == const:4:4)` | `O263 (psm_tool_guarded_caller / op7)` |
| `O267 (psm_tool_guarded_caller / V1)` | data pointer | 64 bits | upper requirement | none | must | C58 / `(true && value:v3[unique:slot1:4] == const:4:4)` | `O263 (psm_tool_guarded_caller / op7)` |
| `O18 (psm_stack_pointer_callee / V6)` | data pointer | 64 bits | upper requirement | read pointee | must | C28 / `true` | `O7 (psm_stack_pointer_callee / op1)` |
| `O35 (psm_recursive_A / V5)` | data pointer | 64 bits | upper requirement | read pointee | may | C19 / `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | `O23 (psm_recursive_A / op1)` |
| `O57 (psm_shared_device_reader / V8)` | data pointer | 64 bits | upper requirement | read pointee | may | C21 / `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | `O42 (psm_shared_device_reader / op1)` |
| `O57 (psm_shared_device_reader / V8)` | data pointer | 64 bits | upper requirement | read pointee | may | C27 / `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | `O42 (psm_shared_device_reader / op1)` |
| `O72 (psm_recursive_C / V5)` | data pointer | 64 bits | upper requirement | read pointee | may | C24 / `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | `O63 (psm_recursive_C / op1)` |
| `O87 (psm_weapon_guarded_caller / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C37 / `(true && value:v3[unique:slot1:4] == const:3:4)` | `O83 (psm_weapon_guarded_caller / op7)` |
| `O112 (psm_ped_guarded_caller / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C40 / `(true && value:v3[unique:slot1:4] == const:2:4)` | `O108 (psm_ped_guarded_caller / op7)` |
| `O170 (psm_shared_object_reader / V15)` | data pointer | 64 bits | upper requirement | read pointee | may | C22 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O141 (psm_shared_object_reader / op1)` |
| `O170 (psm_shared_object_reader / V15)` | data pointer | 64 bits | upper requirement | read pointee | may | C26 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O141 (psm_shared_object_reader / op1)` |
| `O166 (psm_shared_object_reader / V11)` | data pointer | 64 bits | upper requirement | read pointee | may | C22 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O152 (psm_shared_object_reader / op12)` |
| `O166 (psm_shared_object_reader / V11)` | data pointer | 64 bits | upper requirement | read pointee | may | C26 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O152 (psm_shared_object_reader / op12)` |
| `O190 (psm_recursive_B / V5)` | data pointer | 64 bits | upper requirement | read pointee | may | C18 / `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | `O181 (psm_recursive_B / op1)` |
| `O242 (psm_vehicle_guarded_caller / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C55 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O238 (psm_vehicle_guarded_caller / op7)` |
| `O267 (psm_tool_guarded_caller / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C58 / `(true && value:v3[unique:slot1:4] == const:4:4)` | `O263 (psm_tool_guarded_caller / op7)` |
| `O167 (psm_shared_object_reader / V12)` | data pointer | 64 bits | lower alternative | none | may | C22 / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | `O152 (psm_shared_object_reader / op12)` |
| `O167 (psm_shared_object_reader / V12)` | data pointer | 64 bits | lower alternative | none | may | C26 / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | `O152 (psm_shared_object_reader / op12)` |
| `O170 (psm_shared_object_reader / V15)` | data pointer | 64 bits | upper requirement | none | may | C9 / `true` | `O153 (psm_shared_object_reader / op13)` |
| `O170 (psm_shared_object_reader / V15)` | data pointer | 64 bits | upper requirement | read pointee | may | C9 / `true` | `O153 (psm_shared_object_reader / op13)` |
| `O51 (psm_shared_device_reader / V2)` | data pointer | unspecified | lower alternative | none | must | C60 / `(true && value:v3[unique:9576712:4] == const:3:4)` | `O43 (psm_shared_device_reader / op2)` |
| `O51 (psm_shared_device_reader / V2)` | data pointer | unspecified | upper requirement | none | must | C60 / `(true && value:v3[unique:9576712:4] == const:3:4)` | `O43 (psm_shared_device_reader / op2)` |
| `O159 (psm_shared_object_reader / V4)` | data pointer | unspecified | lower alternative | none | must | C62 / `(true && value:v3[unique:9507080:4] == const:1:4)` | `O144 (psm_shared_object_reader / op4)` |
| `O159 (psm_shared_object_reader / V4)` | data pointer | unspecified | upper requirement | none | must | C62 / `(true && value:v3[unique:9507080:4] == const:1:4)` | `O144 (psm_shared_object_reader / op4)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / psm_stack_pointer_callee / G0 +0x30 / 8 bytes / operation psm_stack_pointer_callee O4 / constant address / original guard C0 `true` | field #31 / psm_stack_pointer_caller / G33 +0x30 / 8 bytes (delta +0x0, must; constant address) | psm_stack_pointer_caller O1 -> psm_stack_pointer_callee O2 | C23 / psm_stack_pointer_caller / `callsite(psm-function-sha256-v1-7ac855b7f546f646ccebd3cdf78734155ff1abcaf7b5d523b9cf01ee214966d5,op=4) && (true)` |
| field #1 / local observation / psm_recursive_A / G1 +0x8 / 4 bytes / operation psm_recursive_A O2 / constant address / original guard C1 `true` | field #32 / psm_recursive_C / G4 +0x8 / 4 bytes (delta +0x0, may; constant address) | psm_recursive_C O5 -> psm_recursive_A O5 | C19 / psm_recursive_C / `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` |
| field #2 / local observation / psm_shared_device_reader / G2 +0x10 / 8 bytes / operation psm_shared_device_reader O2 / constant address / original guard C60 `(true && value:v3[unique:9576712:4] == const:3:4)` | field #33 / psm_weapon_guarded_caller / G5 +0x10 / 8 bytes (delta +0x0, may; constant address) | psm_weapon_guarded_caller O8 -> psm_shared_device_reader O8 | C21 / psm_weapon_guarded_caller / `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` |
| field #2 / local observation / psm_shared_device_reader / G2 +0x10 / 8 bytes / operation psm_shared_device_reader O2 / constant address / original guard C60 `(true && value:v3[unique:9576712:4] == const:3:4)` | field #34 / psm_tool_guarded_caller / G17 +0x10 / 8 bytes (delta +0x0, may; constant address) | psm_tool_guarded_caller O8 -> psm_shared_device_reader O8 | C27 / psm_tool_guarded_caller / `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` |
| field #4 / local observation / psm_shared_device_reader / G2 +0x18 / 8 bytes / operation psm_shared_device_reader O6 / constant address / original guard C60 `(true && value:v3[unique:9576712:4] == const:3:4)` | field #35 / psm_weapon_guarded_caller / G5 +0x18 / 8 bytes (delta +0x0, may; constant address) | psm_weapon_guarded_caller O8 -> psm_shared_device_reader O8 | C21 / psm_weapon_guarded_caller / `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` |
| field #4 / local observation / psm_shared_device_reader / G2 +0x18 / 8 bytes / operation psm_shared_device_reader O6 / constant address / original guard C60 `(true && value:v3[unique:9576712:4] == const:3:4)` | field #36 / psm_tool_guarded_caller / G17 +0x18 / 8 bytes (delta +0x0, may; constant address) | psm_tool_guarded_caller O8 -> psm_shared_device_reader O8 | C27 / psm_tool_guarded_caller / `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` |
| field #5 / local observation / psm_recursive_C / G4 +0x20 / 4 bytes / operation psm_recursive_C O2 / constant address / original guard C3 `true` | field #37 / psm_recursive_B / G12 +0x20 / 4 bytes (delta +0x0, may; constant address) | psm_recursive_B O5 -> psm_recursive_C O5 | C24 / psm_recursive_B / `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` |
| field #11 / local observation / psm_shared_object_reader / G10 +0x18 / 8 bytes / operation psm_shared_object_reader O2 / constant address / original guard C62 `(true && value:v3[unique:9507080:4] == const:1:4)` | field #38 / psm_unknown_guard_caller / G19 +0x18 / 8 bytes (delta +0x0, may; constant address) | psm_unknown_guard_caller O2 -> psm_shared_object_reader O15 | C17 / psm_unknown_guard_caller / `callsite(psm-function-sha256-v1-0046ffaffefdd7c4176415501461e62b8a82d13834b58333b06d8fa8e1b46b31,op=2) && (true)` |
| field #11 / local observation / psm_shared_object_reader / G10 +0x18 / 8 bytes / operation psm_shared_object_reader O2 / constant address / original guard C62 `(true && value:v3[unique:9507080:4] == const:1:4)` | field #39 / psm_ped_guarded_caller / G7 +0x18 / 8 bytes (delta +0x0, may; constant address) | psm_ped_guarded_caller O8 -> psm_shared_object_reader O15 | C22 / psm_ped_guarded_caller / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` |
| field #11 / local observation / psm_shared_object_reader / G10 +0x18 / 8 bytes / operation psm_shared_object_reader O2 / constant address / original guard C62 `(true && value:v3[unique:9507080:4] == const:1:4)` | field #40 / psm_vehicle_guarded_caller / G15 +0x18 / 8 bytes (delta +0x0, may; constant address) | psm_vehicle_guarded_caller O8 -> psm_shared_object_reader O15 | C26 / psm_vehicle_guarded_caller / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` |
| field #12 / local observation / psm_shared_object_reader / G10 +0x10 / 8 bytes / operation psm_shared_object_reader O4 / constant address / original guard C62 `(true && value:v3[unique:9507080:4] == const:1:4)` | field #41 / psm_unknown_guard_caller / G19 +0x10 / 8 bytes (delta +0x0, may; constant address) | psm_unknown_guard_caller O2 -> psm_shared_object_reader O15 | C17 / psm_unknown_guard_caller / `callsite(psm-function-sha256-v1-0046ffaffefdd7c4176415501461e62b8a82d13834b58333b06d8fa8e1b46b31,op=2) && (true)` |
| field #12 / local observation / psm_shared_object_reader / G10 +0x10 / 8 bytes / operation psm_shared_object_reader O4 / constant address / original guard C62 `(true && value:v3[unique:9507080:4] == const:1:4)` | field #42 / psm_ped_guarded_caller / G7 +0x10 / 8 bytes (delta +0x0, may; constant address) | psm_ped_guarded_caller O8 -> psm_shared_object_reader O15 | C22 / psm_ped_guarded_caller / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` |
| field #12 / local observation / psm_shared_object_reader / G10 +0x10 / 8 bytes / operation psm_shared_object_reader O4 / constant address / original guard C62 `(true && value:v3[unique:9507080:4] == const:1:4)` | field #43 / psm_vehicle_guarded_caller / G15 +0x10 / 8 bytes (delta +0x0, may; constant address) | psm_vehicle_guarded_caller O8 -> psm_shared_object_reader O15 | C26 / psm_vehicle_guarded_caller / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` |
| field #14 / local observation / psm_shared_object_reader / G10 +0x40 / 4 bytes / operation psm_shared_object_reader O10 / index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O176 (psm_shared_object_reader / V21)) * +0x4 bytes / original guard C9 `true` | field #44 / psm_unknown_guard_caller / G19 +0x40 / 4 bytes (delta +0x0, may; index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O176 (psm_shared_object_reader / V21)) * +0x4 bytes) | psm_unknown_guard_caller O2 -> psm_shared_object_reader O15 | C17 / psm_unknown_guard_caller / `callsite(psm-function-sha256-v1-0046ffaffefdd7c4176415501461e62b8a82d13834b58333b06d8fa8e1b46b31,op=2) && (true)` |
| field #14 / local observation / psm_shared_object_reader / G10 +0x40 / 4 bytes / operation psm_shared_object_reader O10 / index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O176 (psm_shared_object_reader / V21)) * +0x4 bytes / original guard C9 `true` | field #45 / psm_ped_guarded_caller / G7 +0x40 / 4 bytes (delta +0x0, may; index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O176 (psm_shared_object_reader / V21)) * +0x4 bytes) | psm_ped_guarded_caller O8 -> psm_shared_object_reader O15 | C22 / psm_ped_guarded_caller / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` |
| field #14 / local observation / psm_shared_object_reader / G10 +0x40 / 4 bytes / operation psm_shared_object_reader O10 / index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O176 (psm_shared_object_reader / V21)) * +0x4 bytes / original guard C9 `true` | field #46 / psm_vehicle_guarded_caller / G15 +0x40 / 4 bytes (delta +0x0, may; index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O176 (psm_shared_object_reader / V21)) * +0x4 bytes) | psm_vehicle_guarded_caller O8 -> psm_shared_object_reader O15 | C26 / psm_vehicle_guarded_caller / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` |
| field #15 / local observation / psm_shared_object_reader / G10 +0x38 / 4 bytes / operation psm_shared_object_reader O13 / constant address / original guard C62 `(true && value:v3[unique:9507080:4] == const:1:4)` | field #47 / psm_unknown_guard_caller / G19 +0x38 / 4 bytes (delta +0x0, may; constant address) | psm_unknown_guard_caller O2 -> psm_shared_object_reader O15 | C17 / psm_unknown_guard_caller / `callsite(psm-function-sha256-v1-0046ffaffefdd7c4176415501461e62b8a82d13834b58333b06d8fa8e1b46b31,op=2) && (true)` |
| field #15 / local observation / psm_shared_object_reader / G10 +0x38 / 4 bytes / operation psm_shared_object_reader O13 / constant address / original guard C62 `(true && value:v3[unique:9507080:4] == const:1:4)` | field #48 / psm_ped_guarded_caller / G7 +0x38 / 4 bytes (delta +0x0, may; constant address) | psm_ped_guarded_caller O8 -> psm_shared_object_reader O15 | C22 / psm_ped_guarded_caller / `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` |
| field #15 / local observation / psm_shared_object_reader / G10 +0x38 / 4 bytes / operation psm_shared_object_reader O13 / constant address / original guard C62 `(true && value:v3[unique:9507080:4] == const:1:4)` | field #49 / psm_vehicle_guarded_caller / G15 +0x38 / 4 bytes (delta +0x0, may; constant address) | psm_vehicle_guarded_caller O8 -> psm_shared_object_reader O15 | C26 / psm_vehicle_guarded_caller / `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` |
| field #16 / local observation / psm_recursive_B / G12 +0x18 / 4 bytes / operation psm_recursive_B O2 / constant address / original guard C10 `true` | field #50 / psm_recursive_A / G1 +0x18 / 4 bytes (delta +0x0, may; constant address) | psm_recursive_A O5 -> psm_recursive_B O5 | C18 / psm_recursive_A / `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` |
| field #32 / immediate parent #1 / psm_recursive_C / G4 +0x8 / 4 bytes / operation psm_recursive_A O2 / constant address / original guard C1 `true` | field #51 / psm_recursive_B / G12 +0x8 / 4 bytes (delta +0x0, may; constant address) | psm_recursive_B O5 -> psm_recursive_C O5 | C24 / psm_recursive_B / `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` |
| field #37 / immediate parent #5 / psm_recursive_B / G12 +0x20 / 4 bytes / operation psm_recursive_C O2 / constant address / original guard C3 `true` | field #52 / psm_recursive_A / G1 +0x20 / 4 bytes (delta +0x0, may; constant address) | psm_recursive_A O5 -> psm_recursive_B O5 | C18 / psm_recursive_A / `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` |
| field #50 / immediate parent #16 / psm_recursive_A / G1 +0x18 / 4 bytes / operation psm_recursive_B O2 / constant address / original guard C10 `true` | field #53 / psm_recursive_C / G4 +0x18 / 4 bytes (delta +0x0, may; constant address) | psm_recursive_C O5 -> psm_recursive_A O5 | C19 / psm_recursive_C / `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` |
| field #51 / immediate parent #32 / psm_recursive_B / G12 +0x8 / 4 bytes / operation psm_recursive_A O2 / constant address / original guard C1 `true` | — | psm_recursive_A O5 -> psm_recursive_B O5 | C18 / psm_recursive_A / `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` |
| field #52 / immediate parent #37 / psm_recursive_A / G1 +0x20 / 4 bytes / operation psm_recursive_C O2 / constant address / original guard C3 `true` | — | psm_recursive_C O5 -> psm_recursive_A O5 | C19 / psm_recursive_C / `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` |
| field #53 / immediate parent #50 / psm_recursive_C / G4 +0x18 / 4 bytes / operation psm_recursive_B O2 / constant address / original guard C10 `true` | — | psm_recursive_B O5 -> psm_recursive_C O5 | C24 / psm_recursive_B / `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C5 | 0 | yes | F5 | - | B1 | e2 | `==` | O89 (32) | O97 (32) | O79 | may |
| C7 | 0 | yes | F6 | - | B1 | e2 | `==` | O114 (32) | O122 (32) | O104 | may |
| C14 | 0 | yes | F12 | - | B1 | e2 | `==` | O244 (32) | O252 (32) | O234 | may |
| C16 | 0 | yes | F13 | - | B1 | e2 | `==` | O269 (32) | O277 (32) | O259 | may |
| C17 | 0 | yes | F0 | O170 | - | - | No typed atoms | - | - | - | - |
| C18 | 0 | yes | F2 | O32 | B1 | e3 | `!=` | O32 (32) | O38 (32) | O25 | may |
| C19 | 0 | yes | F4 | O35 | - | - | No typed atoms | - | - | - | - |
| C20 | 0 | yes | F4 | O68 | - | - | No typed atoms | - | - | - | - |
| C21 | 0 | yes | F5 | O89 | B1 | e2 | `==` | O89 (32) | O97 (32) | O79 | may |
| C22 | 0 | yes | F6 | O114 | B1 | e2 | `==` | O114 (32) | O122 (32) | O104 | may |
| C23 | 0 | yes | F7 | O14 | - | - | No typed atoms | - | - | - | - |
| C24 | 0 | yes | F9 | O72 | - | - | No typed atoms | - | - | - | - |
| C25 | 0 | yes | F9 | O186 | - | - | No typed atoms | - | - | - | - |
| C26 | 0 | yes | F12 | O244 | B1 | e2 | `==` | O244 (32) | O252 (32) | O234 | may |
| C27 | 0 | yes | F13 | O269 | B1 | e2 | `==` | O269 (32) | O277 (32) | O259 | may |
| C36 | 0 | yes | F5 | - | B1 | e2 | `==` | O89 (32) | O97 (32) | O79 | may |
| C37 | 0 | yes | F5 | - | B1 | e2 | `==` | O89 (32) | O97 (32) | O79 | may |
| C39 | 0 | yes | F6 | - | B1 | e2 | `==` | O114 (32) | O122 (32) | O104 | may |
| C40 | 0 | yes | F6 | - | B1 | e2 | `==` | O114 (32) | O122 (32) | O104 | may |
| C54 | 0 | yes | F12 | - | B1 | e2 | `==` | O244 (32) | O252 (32) | O234 | may |
| C55 | 0 | yes | F12 | - | B1 | e2 | `==` | O244 (32) | O252 (32) | O234 | may |
| C57 | 0 | yes | F13 | - | B1 | e2 | `==` | O269 (32) | O277 (32) | O259 | may |
| C58 | 0 | yes | F13 | - | B1 | e2 | `==` | O269 (32) | O277 (32) | O259 | may |
| C59 | 0 | yes | F3 | O57 | - | - | No typed atoms | - | - | - | - |
| C60 | 0 | yes | F3 | O57 | - | - | No typed atoms | - | - | - | - |
| C61 | 0 | yes | F8 | O170 | - | - | No typed atoms | - | - | - | - |
| C62 | 0 | yes | F8 | O170 | - | - | No typed atoms | - | - | - | - |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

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
  O31["F2 / V1"]
  O32["F2 / V2"]
  O33["F2 / V3"]
  O34["F2 / V4"]
  O35["F2 / V5"]
  O36["F2 / V6"]
  O37["F2 / V7"]
  O38["F2 / V8"]
  O41["F2 / V11"]
  O50["F3 / V1"]
  O51["F3 / V2"]
  O52["F3 / V3"]
  O53["F3 / V4"]
  O54["F3 / V5"]
  O55["F3 / V6"]
  O56["F3 / V7"]
  O57["F3 / V8"]
  O58["F3 / V9"]
  O59["F3 / V10"]
  O60["F3 / V11"]
  O61["F3 / V12"]
  O68["F4 / V1"]
  O69["F4 / V2"]
  O70["F4 / V3"]
  O71["F4 / V4"]
  O72["F4 / V5"]
  O73["F4 / V6"]
  O74["F4 / V7"]
  O87["F5 / V1"]
  O88["F5 / V2"]
  O89["F5 / V3"]
  O90["F5 / V4"]
  O91["F5 / V5"]
  O92["F5 / V6"]
  O93["F5 / V7"]
  O94["F5 / V8"]
  O95["F5 / V9"]
  O96["F5 / V10"]
  O97["F5 / V11"]
  O101["F5 / V15"]
  O112["F6 / V1"]
  O113["F6 / V2"]
  O114["F6 / V3"]
  O115["F6 / V4"]
  O116["F6 / V5"]
  O117["F6 / V6"]
  O118["F6 / V7"]
  O119["F6 / V8"]
  O120["F6 / V9"]
  O121["F6 / V10"]
  O122["F6 / V11"]
  O126["F6 / V15"]
  O127["F6 / V16"]
  O133["F7 / V1"]
  O134["F7 / V2"]
  O135["F7 / V3"]
  O136["F7 / V4"]
  O137["F7 / V5"]
  O156["F8 / V1"]
  O157["F8 / V2"]
  O158["F8 / V3"]
  O159["F8 / V4"]
  O160["F8 / V5"]
  O161["F8 / V6"]
  O162["F8 / V7"]
  O163["F8 / V8"]
  O164["F8 / V9"]
  O165["F8 / V10"]
  O166["F8 / V11"]
  O167["F8 / V12"]
  O168["F8 / V13"]
  O169["F8 / V14"]
  O170["F8 / V15"]
  O171["F8 / V16"]
  O172["F8 / V17"]
  O173["F8 / V18"]
  O174["F8 / V19"]
  O175["F8 / V20"]
  O176["F8 / V21"]
  O177["F8 / V22"]
  O178["F8 / V23"]
  O179["F8 / V24"]
  O186["F9 / V1"]
  O187["F9 / V2"]
  O188["F9 / V3"]
  O189["F9 / V4"]
  O190["F9 / V5"]
  O191["F9 / V6"]
  O192["F9 / V7"]
  O201["F10 / op7"]
  O204["F10 / V1"]
  O205["F10 / V2"]
  O206["F10 / V3"]
  O207["F10 / V4"]
  O208["F10 / V5"]
  O209["F10 / V6"]
  O210["F10 / V7"]
  O211["F10 / V8"]
  O212["F10 / V9"]
  O213["F10 / V10"]
  O214["F10 / V11"]
  O215["F10 / V12"]
  O216["F10 / V13"]
  O217["F10 / V14"]
  O224["F11 / V1"]
  O225["F11 / V2"]
  O226["F11 / V3"]
  O227["F11 / V4"]
  O228["F11 / V5"]
  O229["F11 / V6"]
  O230["F11 / V7"]
  O242["F12 / V1"]
  O243["F12 / V2"]
  O244["F12 / V3"]
  O245["F12 / V4"]
  O246["F12 / V5"]
  O247["F12 / V6"]
  O248["F12 / V7"]
  O249["F12 / V8"]
  O250["F12 / V9"]
  O251["F12 / V10"]
  O252["F12 / V11"]
  O256["F12 / V15"]
  O267["F13 / V1"]
  O268["F13 / V2"]
  O269["F13 / V3"]
  O270["F13 / V4"]
  O271["F13 / V5"]
  O272["F13 / V6"]
  O273["F13 / V7"]
  O274["F13 / V8"]
  O275["F13 / V9"]
  O276["F13 / V10"]
  O277["F13 / V11"]
  O281["F13 / V15"]
  O282["F13 / V16"]
  O14 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O15
  O35 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O24| O31
  O57 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O43| O50
  O51 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O45| O52
  O57 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O47| O54
  O72 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O64| O69
  O94 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O78| O88
  O87 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O84| O91
  O119 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O103| O113
  O112 -->|address expression / delta +88 bytes / address calculation / unspecified to unspecified / c7 / boundary O109| O116
  O136 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c8 / boundary O130| O134
  O170 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c9 / boundary O142| O156
  O170 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c9 / boundary O144| O158
  O159 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c9 / boundary O146| O160
  O170 -->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c9 / boundary O150| O162
  O170 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c9 / boundary O153| O166
  O166 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c9 / boundary O153| O167
  O190 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c10 / boundary O182| O187
  O211 -->|address expression / delta +96 bytes / address calculation / unspecified to unspecified / c11 / boundary O196| O204
  O211 -->|address expression / delta +112 bytes / address calculation / unspecified to unspecified / c11 / boundary O201| O209
  O227 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c12 / boundary O220| O224
  O227 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c12 / boundary O222| O226
  O249 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c13 / boundary O233| O243
  O242 -->|address expression / delta +80 bytes / address calculation / unspecified to unspecified / c14 / boundary O239| O246
  O274 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c15 / boundary O258| O268
  O267 -->|address expression / delta +36 bytes / address calculation / unspecified to unspecified / c16 / boundary O264| O271
  O135 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O128| O133
  O205 -->|exact bits / extraction / 32..64 to 0..32 / c- / boundary O197| O206
  O205 -->|exact bits / composition / 0..32 to 0..32 / c- / boundary O199| O208
  O205 -->|exact bits / composition / 64..128 to 64..128 / c- / boundary O199| O208
  O206 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O198| O207
  O207 -->|exact bits / composition / 0..32 to 32..64 / c- / boundary O199| O208
  O207 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O202| O210
  O208 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O201| O201
  O208 -->|exact bits / exact identity / 32..64 to 32..64 / c- / boundary O201| O201
  O208 -->|exact bits / exact identity / 64..128 to 64..128 / c- / boundary O201| O201
  O215 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O198| O207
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
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O31
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O31
  O37 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O24| O32
  O31 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O24| O32
  O32 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O25| O33
  O38 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O25| O33
  O41 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O29| O34
  O57 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O42| O50
  O58 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O42| O50
  O59 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O43| O51
  O50 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O43| O51
  O51 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O44| O52
  O60 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O44| O52
  O59 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O45| O53
  O52 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O45| O53
  O57 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O46| O54
  O61 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O46| O54
  O59 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O47| O55
  O54 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O47| O55
  O55 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O48| O56
  O72 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O63| O69
  O73 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O63| O69
  O74 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O64| O70
  O69 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O64| O70
  O68 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O66| O71
  O94 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O77| O88
  O95 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O77| O88
  O96 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O78| O89
  O88 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O78| O89
  O89 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O79| O90
  O97 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O79| O90
  O87 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O83| O91
  O101 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O83| O91
  O96 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O84| O92
  O91 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O84| O92
  O92 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O85| O93
  O92 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O85| O93
  O96 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O85| O93
  O119 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O102| O113
  O120 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O102| O113
  O121 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O103| O114
  O113 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O103| O114
  O114 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O104| O115
  O122 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O104| O115
  O112 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O108| O116
  O126 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O108| O116
  O121 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O109| O117
  O116 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O109| O117
  O117 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O110| O118
  O117 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O110| O118
  O127 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O110| O118
  O136 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O129| O134
  O137 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O129| O134
  O170 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O141| O156
  O171 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O141| O156
  O172 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O142| O157
  O156 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O142| O157
  O170 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O143| O158
  O173 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O143| O158
  O172 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O144| O159
  O158 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O144| O159
  O159 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O145| O160
  O174 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O145| O160
  O172 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O146| O161
  O160 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O146| O161
  O170 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O147| O162
  O175 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O147| O162
  O176 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O148| O163
  O177 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O148| O163
  O162 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O149| O164
  O163 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O149| O164
  O172 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O150| O165
  O164 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O150| O165
  O170 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O151| O166
  O178 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O151| O166
  O166 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O152| O167
  O179 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O152| O167
  O172 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O153| O168
  O167 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O153| O168
  O157 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O154| O169
  O190 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O181| O187
  O191 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O181| O187
  O192 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O182| O188
  O187 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O182| O188
  O186 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O184| O189
  O211 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O195| O204
  O212 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O195| O204
  O213 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O196| O205
  O204 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O196| O205
  O205 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O197| O206
  O214 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O197| O206
  O206 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O198| O207
  O215 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O198| O207
  O205 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O199| O208
  O207 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O199| O208
  O216 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O199| O208
  O211 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O200| O209
  O217 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O200| O209
  O227 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O219| O224
  O228 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O219| O224
  O229 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O220| O225
  O224 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O220| O225
  O227 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O221| O226
  O230 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O221| O226
  O249 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O232| O243
  O250 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O232| O243
  O251 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O233| O244
  O243 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O233| O244
  O244 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O234| O245
  O252 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O234| O245
  O242 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O238| O246
  O256 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O238| O246
  O251 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O239| O247
  O246 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O239| O247
  O247 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O240| O248
  O247 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O240| O248
  O251 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O240| O248
  O274 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O257| O268
  O275 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O257| O268
  O276 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O258| O269
  O268 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O258| O269
  O269 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O259| O270
  O277 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O259| O270
  O267 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O263| O271
  O281 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O263| O271
  O276 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O264| O272
  O271 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O264| O272
  O272 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O265| O273
  O272 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O265| O273
  O282 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O265| O273
  O4 -.->|call argument / call argument transfer / 0..64 to 0..64 / c17 / boundary O1| O170
  O4 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c17 / boundary O1| O170
  O35 -.->|call argument / call argument transfer / 0..64 to 0..64 / c18 / boundary O27| O190
  O35 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c18 / boundary O27| O190
  O72 -.->|call argument / call argument transfer / 0..64 to 0..64 / c19 / boundary O65| O35
  O72 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c19 / boundary O65| O35
  O34 -.->|call return / call return transfer / 0..64 to 0..64 / c20 / boundary O65| O68
  O34 -.->|exact bits / call return transfer / 0..64 to 0..64 / c20 / boundary O65| O68
  O94 -.->|call argument / call argument transfer / 0..64 to 0..64 / c21 / boundary O82| O57
  O94 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c21 / boundary O82| O57
  O119 -.->|call argument / call argument transfer / 0..64 to 0..64 / c22 / boundary O107| O170
  O119 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c22 / boundary O107| O170
  O133 -.->|call argument / call argument transfer / 0..64 to 0..64 / c23 / boundary O131| O14
  O133 -->|exact bits / call argument transfer / 0..64 to 0..64 / c23 / boundary O131| O14
  O190 -.->|call argument / call argument transfer / 0..64 to 0..64 / c24 / boundary O183| O72
  O190 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c24 / boundary O183| O72
  O34 -.->|call return / call return transfer / 0..64 to 0..64 / c25 / boundary O183| O186
  O34 -.->|exact bits / call return transfer / 0..64 to 0..64 / c25 / boundary O183| O186
  O249 -.->|call argument / call argument transfer / 0..64 to 0..64 / c26 / boundary O237| O170
  O249 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c26 / boundary O237| O170
  O274 -.->|call argument / call argument transfer / 0..64 to 0..64 / c27 / boundary O262| O57
  O274 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c27 / boundary O262| O57
  O135 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O128| O133
  O4 -.->|same object / call argument transfer / 0..64 to 0..64 / c17 / boundary O1| O170
  O35 -.->|same object / call argument transfer / 0..64 to 0..64 / c18 / boundary O27| O190
  O72 -.->|same object / call argument transfer / 0..64 to 0..64 / c19 / boundary O65| O35
  O94 -.->|same object / call argument transfer / 0..64 to 0..64 / c21 / boundary O82| O57
  O119 -.->|same object / call argument transfer / 0..64 to 0..64 / c22 / boundary O107| O170
  O133 -.->|same object / call argument transfer / 0..64 to 0..64 / c23 / boundary O131| O14
  O190 -.->|same object / call argument transfer / 0..64 to 0..64 / c24 / boundary O183| O72
  O249 -.->|same object / call argument transfer / 0..64 to 0..64 / c26 / boundary O237| O170
  O274 -.->|same object / call argument transfer / 0..64 to 0..64 / c27 / boundary O262| O57
  O14 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O15
  O35 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O24| O31
  O57 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O43| O50
  O51 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O45| O52
  O57 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O47| O54
  O72 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O64| O69
  O94 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O78| O88
  O87 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O84| O91
  O119 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O103| O113
  O112 -->|subobject / delta +88 bytes / address calculation / unspecified to unspecified / c7 / boundary O109| O116
  O136 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c8 / boundary O130| O134
  O170 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c9 / boundary O142| O156
  O170 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c9 / boundary O144| O158
  O159 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c9 / boundary O146| O160
  O170 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c9 / boundary O150| O162
  O170 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c9 / boundary O153| O166
  O166 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c9 / boundary O153| O167
  O190 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c10 / boundary O182| O187
  O211 -->|subobject / delta +96 bytes / address calculation / unspecified to unspecified / c11 / boundary O196| O204
  O211 -->|subobject / delta +112 bytes / address calculation / unspecified to unspecified / c11 / boundary O201| O209
  O227 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c12 / boundary O222| O226
  O249 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c13 / boundary O233| O243
  O242 -->|subobject / delta +80 bytes / address calculation / unspecified to unspecified / c14 / boundary O239| O246
  O274 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c15 / boundary O258| O268
  O267 -->|subobject / delta +36 bytes / address calculation / unspecified to unspecified / c16 / boundary O264| O271
  O18 -->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c28 / boundary O7| O13
  O14 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c0 / boundary O9| O15
  O35 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O23| O31
  O35 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c18 / boundary O23| O31
  O35 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c19 / boundary O23| O31
  O57 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O42| O50
  O57 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c21 / boundary O42| O50
  O57 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c27 / boundary O42| O50
  O51 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O44| O52
  O57 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O46| O54
  O57 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c21 / boundary O46| O54
  O57 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c27 / boundary O46| O54
  O72 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O63| O69
  O72 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c19 / boundary O63| O69
  O72 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c24 / boundary O63| O69
  O94 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O77| O88
  O94 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c21 / boundary O77| O88
  O87 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c37 / boundary O83| O91
  O119 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O102| O113
  O119 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c22 / boundary O102| O113
  O112 -->|address expression / delta +88 bytes / address calculation / unspecified to unspecified / c40 / boundary O108| O116
  O136 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c8 / boundary O129| O134
  O170 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c9 / boundary O141| O156
  O170 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c22 / boundary O141| O156
  O170 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c26 / boundary O141| O156
  O170 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c9 / boundary O143| O158
  O170 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c22 / boundary O143| O158
  O170 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c26 / boundary O143| O158
  O159 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c9 / boundary O145| O160
  O170 -->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c9 / boundary O147| O162
  O170 -.->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c22 / boundary O147| O162
  O170 -.->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c26 / boundary O147| O162
  O170 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c9 / boundary O151| O166
  O170 -.->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c22 / boundary O151| O166
  O170 -.->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c26 / boundary O151| O166
  O166 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c9 / boundary O152| O167
  O166 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c22 / boundary O152| O167
  O166 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c26 / boundary O152| O167
  O190 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c10 / boundary O181| O187
  O190 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c18 / boundary O181| O187
  O190 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c24 / boundary O181| O187
  O211 -->|address expression / delta +96 bytes / address calculation / unspecified to unspecified / c11 / boundary O195| O204
  O211 -->|address expression / delta +112 bytes / address calculation / unspecified to unspecified / c11 / boundary O200| O209
  O227 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c12 / boundary O219| O224
  O227 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c12 / boundary O221| O226
  O249 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c13 / boundary O232| O243
  O249 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c26 / boundary O232| O243
  O242 -->|address expression / delta +80 bytes / address calculation / unspecified to unspecified / c55 / boundary O238| O246
  O274 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c15 / boundary O257| O268
  O274 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c27 / boundary O257| O268
  O267 -->|address expression / delta +36 bytes / address calculation / unspecified to unspecified / c58 / boundary O263| O271
  O18 -->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c28 / boundary O7| O13
  O14 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c0 / boundary O9| O15
  O35 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O23| O31
  O35 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c18 / boundary O23| O31
  O35 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c19 / boundary O23| O31
  O57 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O42| O50
  O57 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c21 / boundary O42| O50
  O57 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c27 / boundary O42| O50
  O51 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O44| O52
  O57 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O46| O54
  O57 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c21 / boundary O46| O54
  O57 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c27 / boundary O46| O54
  O72 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O63| O69
  O72 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c19 / boundary O63| O69
  O72 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c24 / boundary O63| O69
  O94 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O77| O88
  O94 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c21 / boundary O77| O88
  O87 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c37 / boundary O83| O91
  O119 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O102| O113
  O119 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c22 / boundary O102| O113
  O112 -->|subobject / delta +88 bytes / address calculation / unspecified to unspecified / c40 / boundary O108| O116
  O136 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c8 / boundary O129| O134
  O170 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c9 / boundary O141| O156
  O170 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c22 / boundary O141| O156
  O170 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c26 / boundary O141| O156
  O170 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c9 / boundary O143| O158
  O170 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c22 / boundary O143| O158
  O170 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c26 / boundary O143| O158
  O159 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c9 / boundary O145| O160
  O170 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c9 / boundary O147| O162
  O170 -.->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c22 / boundary O147| O162
  O170 -.->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c26 / boundary O147| O162
  O170 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c9 / boundary O151| O166
  O170 -.->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c22 / boundary O151| O166
  O170 -.->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c26 / boundary O151| O166
  O166 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c9 / boundary O152| O167
  O166 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c22 / boundary O152| O167
  O166 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c26 / boundary O152| O167
  O190 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c10 / boundary O181| O187
  O190 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c18 / boundary O181| O187
  O190 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c24 / boundary O181| O187
  O211 -->|subobject / delta +96 bytes / address calculation / unspecified to unspecified / c11 / boundary O195| O204
  O211 -->|subobject / delta +112 bytes / address calculation / unspecified to unspecified / c11 / boundary O200| O209
  O227 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c12 / boundary O221| O226
  O249 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c13 / boundary O232| O243
  O249 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c26 / boundary O232| O243
  O242 -->|subobject / delta +80 bytes / address calculation / unspecified to unspecified / c55 / boundary O238| O246
  O274 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c15 / boundary O257| O268
  O274 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c27 / boundary O257| O268
  O267 -->|subobject / delta +36 bytes / address calculation / unspecified to unspecified / c58 / boundary O263| O271
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +48 bytes | address calculation | O14 | unspecified | O15 | unspecified | 0 | `true` | must | 10 |
| address expression / delta +8 bytes | address calculation | O35 | unspecified | O31 | unspecified | 1 | `true` | must | 24 |
| address expression / delta +16 bytes | address calculation | O57 | unspecified | O50 | unspecified | 2 | `true` | must | 43 |
| address expression / delta +32 bytes | address calculation | O51 | unspecified | O52 | unspecified | 2 | `true` | must | 45 |
| address expression / delta +24 bytes | address calculation | O57 | unspecified | O54 | unspecified | 2 | `true` | must | 47 |
| address expression / delta +32 bytes | address calculation | O72 | unspecified | O69 | unspecified | 3 | `true` | must | 64 |
| address expression / delta +8 bytes | address calculation | O94 | unspecified | O88 | unspecified | 4 | `true` | must | 78 |
| address expression / delta +32 bytes | address calculation | O87 | unspecified | O91 | unspecified | 5 | `(true && value:v3[unique:slot1:4] == const:3:4)` | must | 84 |
| address expression / delta +8 bytes | address calculation | O119 | unspecified | O113 | unspecified | 6 | `true` | must | 103 |
| address expression / delta +88 bytes | address calculation | O112 | unspecified | O116 | unspecified | 7 | `(true && value:v3[unique:slot1:4] == const:2:4)` | must | 109 |
| address expression / delta +32 bytes | address calculation | O136 | unspecified | O134 | unspecified | 8 | `true` | must | 130 |
| address expression / delta +24 bytes | address calculation | O170 | unspecified | O156 | unspecified | 9 | `true` | must | 142 |
| address expression / delta +16 bytes | address calculation | O170 | unspecified | O158 | unspecified | 9 | `true` | must | 144 |
| address expression / delta +32 bytes | address calculation | O159 | unspecified | O160 | unspecified | 9 | `true` | must | 146 |
| address expression / delta +64 bytes | address calculation | O170 | unspecified | O162 | unspecified | 9 | `true` | must | 150 |
| address expression / delta +48 bytes | address calculation | O170 | unspecified | O166 | unspecified | 9 | `true` | must | 153 |
| address expression / delta +8 bytes | address calculation | O166 | unspecified | O167 | unspecified | 9 | `true` | must | 153 |
| address expression / delta +24 bytes | address calculation | O190 | unspecified | O187 | unspecified | 10 | `true` | must | 182 |
| address expression / delta +96 bytes | address calculation | O211 | unspecified | O204 | unspecified | 11 | `true` | must | 196 |
| address expression / delta +112 bytes | address calculation | O211 | unspecified | O209 | unspecified | 11 | `true` | must | 201 |
| address expression / delta +0 bytes | address calculation | O227 | unspecified | O224 | unspecified | 12 | `true` | must | 220 |
| address expression / delta +8 bytes | address calculation | O227 | unspecified | O226 | unspecified | 12 | `true` | must | 222 |
| address expression / delta +8 bytes | address calculation | O249 | unspecified | O243 | unspecified | 13 | `true` | must | 233 |
| address expression / delta +80 bytes | address calculation | O242 | unspecified | O246 | unspecified | 14 | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | 239 |
| address expression / delta +8 bytes | address calculation | O274 | unspecified | O268 | unspecified | 15 | `true` | must | 258 |
| address expression / delta +36 bytes | address calculation | O267 | unspecified | O271 | unspecified | 16 | `(true && value:v3[unique:slot1:4] == const:4:4)` | must | 264 |
| exact bits | exact identity | O135 | [0,64) | O133 | [0,64) | - | `true` | must | 128 |
| exact bits | extraction | O205 | [32,64) | O206 | [0,32) | - | `true` | must | 197 |
| exact bits | composition | O205 | [0,32) | O208 | [0,32) | - | `true` | must | 199 |
| exact bits | composition | O205 | [64,128) | O208 | [64,128) | - | `true` | must | 199 |
| computed dependency | computed | O206 | [0,32) | O207 | [0,32) | - | `true` | must | 198 |
| exact bits | composition | O207 | [0,32) | O208 | [32,64) | - | `true` | must | 199 |
| exact bits | exact identity | O207 | [0,32) | O210 | [0,32) | - | `true` | must | 202 |
| exact bits | exact identity | O208 | [0,32) | O201 | [0,32) | - | `true` | must | 201 |
| exact bits | exact identity | O208 | [32,64) | O201 | [32,64) | - | `true` | must | 201 |
| exact bits | exact identity | O208 | [64,128) | O201 | [64,128) | - | `true` | must | 201 |
| computed dependency | computed | O215 | [0,32) | O207 | [0,32) | - | `true` | must | 198 |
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
| computed dependency | address calculation | O35 | unspecified | O31 | unspecified | - | `true` | may | 23 |
| computed dependency | address calculation | O36 | unspecified | O31 | unspecified | - | `true` | may | 23 |
| computed dependency | memory load | O37 | unspecified | O32 | unspecified | - | `true` | may | 24 |
| computed dependency | memory load | O31 | unspecified | O32 | unspecified | - | `true` | may | 24 |
| computed dependency | computed | O32 | unspecified | O33 | unspecified | - | `true` | may | 25 |
| computed dependency | computed | O38 | unspecified | O33 | unspecified | - | `true` | may | 25 |
| exact bits | exact identity | O41 | [0,64) | O34 | [0,64) | - | `true` | must | 29 |
| computed dependency | address calculation | O57 | unspecified | O50 | unspecified | - | `true` | may | 42 |
| computed dependency | address calculation | O58 | unspecified | O50 | unspecified | - | `true` | may | 42 |
| computed dependency | address calculation | O59 | unspecified | O51 | unspecified | - | `true` | may | 43 |
| computed dependency | address calculation | O50 | unspecified | O51 | unspecified | - | `true` | may | 43 |
| computed dependency | address calculation | O51 | unspecified | O52 | unspecified | - | `true` | may | 44 |
| computed dependency | address calculation | O60 | unspecified | O52 | unspecified | - | `true` | may | 44 |
| computed dependency | memory load | O59 | unspecified | O53 | unspecified | - | `true` | may | 45 |
| computed dependency | memory load | O52 | unspecified | O53 | unspecified | - | `true` | may | 45 |
| computed dependency | address calculation | O57 | unspecified | O54 | unspecified | - | `true` | may | 46 |
| computed dependency | address calculation | O61 | unspecified | O54 | unspecified | - | `true` | may | 46 |
| computed dependency | memory load | O59 | unspecified | O55 | unspecified | - | `true` | may | 47 |
| computed dependency | memory load | O54 | unspecified | O55 | unspecified | - | `true` | may | 47 |
| exact bits | exact identity | O55 | [0,64) | O56 | [0,64) | - | `true` | must | 48 |
| computed dependency | address calculation | O72 | unspecified | O69 | unspecified | - | `true` | may | 63 |
| computed dependency | address calculation | O73 | unspecified | O69 | unspecified | - | `true` | may | 63 |
| computed dependency | memory load | O74 | unspecified | O70 | unspecified | - | `true` | may | 64 |
| computed dependency | memory load | O69 | unspecified | O70 | unspecified | - | `true` | may | 64 |
| exact bits | exact identity | O68 | [0,64) | O71 | [0,64) | - | `true` | must | 66 |
| computed dependency | address calculation | O94 | unspecified | O88 | unspecified | - | `true` | may | 77 |
| computed dependency | address calculation | O95 | unspecified | O88 | unspecified | - | `true` | may | 77 |
| computed dependency | memory load | O96 | unspecified | O89 | unspecified | - | `true` | may | 78 |
| computed dependency | memory load | O88 | unspecified | O89 | unspecified | - | `true` | may | 78 |
| computed dependency | computed | O89 | unspecified | O90 | unspecified | - | `true` | may | 79 |
| computed dependency | computed | O97 | unspecified | O90 | unspecified | - | `true` | may | 79 |
| computed dependency | address calculation | O87 | unspecified | O91 | unspecified | - | `true` | may | 83 |
| computed dependency | address calculation | O101 | unspecified | O91 | unspecified | - | `true` | may | 83 |
| computed dependency | memory load | O96 | unspecified | O92 | unspecified | - | `true` | may | 84 |
| computed dependency | memory load | O91 | unspecified | O92 | unspecified | - | `true` | may | 84 |
| computed dependency | computed | O92 | unspecified | O93 | unspecified | - | `true` | may | 85 |
| semantic quantity | computed | O92 | unspecified | O93 | unspecified | - | `true` | hypothesis | 85 |
| computed dependency | computed | O96 | unspecified | O93 | unspecified | - | `true` | may | 85 |
| computed dependency | address calculation | O119 | unspecified | O113 | unspecified | - | `true` | may | 102 |
| computed dependency | address calculation | O120 | unspecified | O113 | unspecified | - | `true` | may | 102 |
| computed dependency | memory load | O121 | unspecified | O114 | unspecified | - | `true` | may | 103 |
| computed dependency | memory load | O113 | unspecified | O114 | unspecified | - | `true` | may | 103 |
| computed dependency | computed | O114 | unspecified | O115 | unspecified | - | `true` | may | 104 |
| computed dependency | computed | O122 | unspecified | O115 | unspecified | - | `true` | may | 104 |
| computed dependency | address calculation | O112 | unspecified | O116 | unspecified | - | `true` | may | 108 |
| computed dependency | address calculation | O126 | unspecified | O116 | unspecified | - | `true` | may | 108 |
| computed dependency | memory load | O121 | unspecified | O117 | unspecified | - | `true` | may | 109 |
| computed dependency | memory load | O116 | unspecified | O117 | unspecified | - | `true` | may | 109 |
| computed dependency | computed | O117 | unspecified | O118 | unspecified | - | `true` | may | 110 |
| semantic quantity | computed | O117 | unspecified | O118 | unspecified | - | `true` | hypothesis | 110 |
| computed dependency | computed | O127 | unspecified | O118 | unspecified | - | `true` | may | 110 |
| computed dependency | address calculation | O136 | unspecified | O134 | unspecified | - | `true` | may | 129 |
| computed dependency | address calculation | O137 | unspecified | O134 | unspecified | - | `true` | may | 129 |
| computed dependency | address calculation | O170 | unspecified | O156 | unspecified | - | `true` | may | 141 |
| computed dependency | address calculation | O171 | unspecified | O156 | unspecified | - | `true` | may | 141 |
| computed dependency | memory load | O172 | unspecified | O157 | unspecified | - | `true` | may | 142 |
| computed dependency | memory load | O156 | unspecified | O157 | unspecified | - | `true` | may | 142 |
| computed dependency | address calculation | O170 | unspecified | O158 | unspecified | - | `true` | may | 143 |
| computed dependency | address calculation | O173 | unspecified | O158 | unspecified | - | `true` | may | 143 |
| computed dependency | address calculation | O172 | unspecified | O159 | unspecified | - | `true` | may | 144 |
| computed dependency | address calculation | O158 | unspecified | O159 | unspecified | - | `true` | may | 144 |
| computed dependency | address calculation | O159 | unspecified | O160 | unspecified | - | `true` | may | 145 |
| computed dependency | address calculation | O174 | unspecified | O160 | unspecified | - | `true` | may | 145 |
| computed dependency | memory load | O172 | unspecified | O161 | unspecified | - | `true` | may | 146 |
| computed dependency | memory load | O160 | unspecified | O161 | unspecified | - | `true` | may | 146 |
| computed dependency | address calculation | O170 | unspecified | O162 | unspecified | - | `true` | may | 147 |
| computed dependency | address calculation | O175 | unspecified | O162 | unspecified | - | `true` | may | 147 |
| computed dependency | address calculation | O176 | unspecified | O163 | unspecified | - | `true` | may | 148 |
| computed dependency | address calculation | O177 | unspecified | O163 | unspecified | - | `true` | may | 148 |
| computed dependency | address calculation | O162 | unspecified | O164 | unspecified | - | `true` | may | 149 |
| computed dependency | address calculation | O163 | unspecified | O164 | unspecified | - | `true` | may | 149 |
| computed dependency | memory load | O172 | unspecified | O165 | unspecified | - | `true` | may | 150 |
| computed dependency | memory load | O164 | unspecified | O165 | unspecified | - | `true` | may | 150 |
| computed dependency | address calculation | O170 | unspecified | O166 | unspecified | - | `true` | may | 151 |
| computed dependency | address calculation | O178 | unspecified | O166 | unspecified | - | `true` | may | 151 |
| computed dependency | address calculation | O166 | unspecified | O167 | unspecified | - | `true` | may | 152 |
| computed dependency | address calculation | O179 | unspecified | O167 | unspecified | - | `true` | may | 152 |
| computed dependency | memory load | O172 | unspecified | O168 | unspecified | - | `true` | may | 153 |
| computed dependency | memory load | O167 | unspecified | O168 | unspecified | - | `true` | may | 153 |
| exact bits | exact identity | O157 | [0,64) | O169 | [0,64) | - | `true` | must | 154 |
| computed dependency | address calculation | O190 | unspecified | O187 | unspecified | - | `true` | may | 181 |
| computed dependency | address calculation | O191 | unspecified | O187 | unspecified | - | `true` | may | 181 |
| computed dependency | memory load | O192 | unspecified | O188 | unspecified | - | `true` | may | 182 |
| computed dependency | memory load | O187 | unspecified | O188 | unspecified | - | `true` | may | 182 |
| exact bits | exact identity | O186 | [0,64) | O189 | [0,64) | - | `true` | must | 184 |
| computed dependency | address calculation | O211 | unspecified | O204 | unspecified | - | `true` | may | 195 |
| computed dependency | address calculation | O212 | unspecified | O204 | unspecified | - | `true` | may | 195 |
| computed dependency | memory load | O213 | unspecified | O205 | unspecified | - | `true` | may | 196 |
| computed dependency | memory load | O204 | unspecified | O205 | unspecified | - | `true` | may | 196 |
| computed dependency | extraction | O205 | unspecified | O206 | unspecified | - | `true` | may | 197 |
| computed dependency | extraction | O214 | unspecified | O206 | unspecified | - | `true` | may | 197 |
| computed dependency | computed | O206 | unspecified | O207 | unspecified | - | `true` | may | 198 |
| computed dependency | computed | O215 | unspecified | O207 | unspecified | - | `true` | may | 198 |
| computed dependency | composition | O205 | unspecified | O208 | unspecified | - | `true` | may | 199 |
| computed dependency | composition | O207 | unspecified | O208 | unspecified | - | `true` | may | 199 |
| computed dependency | composition | O216 | unspecified | O208 | unspecified | - | `true` | may | 199 |
| computed dependency | address calculation | O211 | unspecified | O209 | unspecified | - | `true` | may | 200 |
| computed dependency | address calculation | O217 | unspecified | O209 | unspecified | - | `true` | may | 200 |
| computed dependency | address calculation | O227 | unspecified | O224 | unspecified | - | `true` | may | 219 |
| computed dependency | address calculation | O228 | unspecified | O224 | unspecified | - | `true` | may | 219 |
| computed dependency | memory load | O229 | unspecified | O225 | unspecified | - | `true` | may | 220 |
| computed dependency | memory load | O224 | unspecified | O225 | unspecified | - | `true` | may | 220 |
| computed dependency | address calculation | O227 | unspecified | O226 | unspecified | - | `true` | may | 221 |
| computed dependency | address calculation | O230 | unspecified | O226 | unspecified | - | `true` | may | 221 |
| computed dependency | address calculation | O249 | unspecified | O243 | unspecified | - | `true` | may | 232 |
| computed dependency | address calculation | O250 | unspecified | O243 | unspecified | - | `true` | may | 232 |
| computed dependency | memory load | O251 | unspecified | O244 | unspecified | - | `true` | may | 233 |
| computed dependency | memory load | O243 | unspecified | O244 | unspecified | - | `true` | may | 233 |
| computed dependency | computed | O244 | unspecified | O245 | unspecified | - | `true` | may | 234 |
| computed dependency | computed | O252 | unspecified | O245 | unspecified | - | `true` | may | 234 |
| computed dependency | address calculation | O242 | unspecified | O246 | unspecified | - | `true` | may | 238 |
| computed dependency | address calculation | O256 | unspecified | O246 | unspecified | - | `true` | may | 238 |
| computed dependency | memory load | O251 | unspecified | O247 | unspecified | - | `true` | may | 239 |
| computed dependency | memory load | O246 | unspecified | O247 | unspecified | - | `true` | may | 239 |
| computed dependency | computed | O247 | unspecified | O248 | unspecified | - | `true` | may | 240 |
| semantic quantity | computed | O247 | unspecified | O248 | unspecified | - | `true` | hypothesis | 240 |
| computed dependency | computed | O251 | unspecified | O248 | unspecified | - | `true` | may | 240 |
| computed dependency | address calculation | O274 | unspecified | O268 | unspecified | - | `true` | may | 257 |
| computed dependency | address calculation | O275 | unspecified | O268 | unspecified | - | `true` | may | 257 |
| computed dependency | memory load | O276 | unspecified | O269 | unspecified | - | `true` | may | 258 |
| computed dependency | memory load | O268 | unspecified | O269 | unspecified | - | `true` | may | 258 |
| computed dependency | computed | O269 | unspecified | O270 | unspecified | - | `true` | may | 259 |
| computed dependency | computed | O277 | unspecified | O270 | unspecified | - | `true` | may | 259 |
| computed dependency | address calculation | O267 | unspecified | O271 | unspecified | - | `true` | may | 263 |
| computed dependency | address calculation | O281 | unspecified | O271 | unspecified | - | `true` | may | 263 |
| computed dependency | memory load | O276 | unspecified | O272 | unspecified | - | `true` | may | 264 |
| computed dependency | memory load | O271 | unspecified | O272 | unspecified | - | `true` | may | 264 |
| computed dependency | computed | O272 | unspecified | O273 | unspecified | - | `true` | may | 265 |
| semantic quantity | computed | O272 | unspecified | O273 | unspecified | - | `true` | hypothesis | 265 |
| computed dependency | computed | O282 | unspecified | O273 | unspecified | - | `true` | may | 265 |
| call argument | call argument transfer | O4 | [0,64) | O170 | [0,64) | 17 | `true` | may | 1 |
| exact bits | call argument transfer | O4 | [0,64) | O170 | [0,64) | 17 | `true` | may | 1 |
| call argument | call argument transfer | O35 | [0,64) | O190 | [0,64) | 18 | `value:v2[unique:slot1:4] != const:0:4` | may | 27 |
| exact bits | call argument transfer | O35 | [0,64) | O190 | [0,64) | 18 | `value:v2[unique:slot1:4] != const:0:4` | may | 27 |
| call argument | call argument transfer | O72 | [0,64) | O35 | [0,64) | 19 | `true` | may | 65 |
| exact bits | call argument transfer | O72 | [0,64) | O35 | [0,64) | 19 | `true` | may | 65 |
| call return | call return transfer | O34 | [0,64) | O68 | [0,64) | 20 | `(target(psm_recursive_A@ram:9523200) && (true && value:v2[unique:9523464:4] == const:0:4))` | may | 65 |
| exact bits | call return transfer | O34 | [0,64) | O68 | [0,64) | 20 | `(target(psm_recursive_A@ram:9523200) && (true && value:v2[unique:9523464:4] == const:0:4))` | may | 65 |
| call argument | call argument transfer | O94 | [0,64) | O57 | [0,64) | 21 | `value:v3[unique:slot1:4] == const:3:4` | may | 82 |
| exact bits | call argument transfer | O94 | [0,64) | O57 | [0,64) | 21 | `value:v3[unique:slot1:4] == const:3:4` | may | 82 |
| call argument | call argument transfer | O119 | [0,64) | O170 | [0,64) | 22 | `value:v3[unique:slot1:4] == const:2:4` | may | 107 |
| exact bits | call argument transfer | O119 | [0,64) | O170 | [0,64) | 22 | `value:v3[unique:slot1:4] == const:2:4` | may | 107 |
| call argument | call argument transfer | O133 | [0,64) | O14 | [0,64) | 23 | `true` | must | 131 |
| exact bits | call argument transfer | O133 | [0,64) | O14 | [0,64) | 23 | `true` | must | 131 |
| call argument | call argument transfer | O190 | [0,64) | O72 | [0,64) | 24 | `true` | may | 183 |
| exact bits | call argument transfer | O190 | [0,64) | O72 | [0,64) | 24 | `true` | may | 183 |
| call return | call return transfer | O34 | [0,64) | O186 | [0,64) | 25 | `(target(psm_recursive_C@ram:9531392) && (target(psm_recursive_A@ram:9523200) && (true && value:v2[unique:9523464:4] == const:0:4)))` | may | 183 |
| exact bits | call return transfer | O34 | [0,64) | O186 | [0,64) | 25 | `(target(psm_recursive_C@ram:9531392) && (target(psm_recursive_A@ram:9523200) && (true && value:v2[unique:9523464:4] == const:0:4)))` | may | 183 |
| call argument | call argument transfer | O249 | [0,64) | O170 | [0,64) | 26 | `value:v3[unique:slot1:4] == const:1:4` | may | 237 |
| exact bits | call argument transfer | O249 | [0,64) | O170 | [0,64) | 26 | `value:v3[unique:slot1:4] == const:1:4` | may | 237 |
| call argument | call argument transfer | O274 | [0,64) | O57 | [0,64) | 27 | `value:v3[unique:slot1:4] == const:4:4` | may | 262 |
| exact bits | call argument transfer | O274 | [0,64) | O57 | [0,64) | 27 | `value:v3[unique:slot1:4] == const:4:4` | may | 262 |
| same object | exact identity | O135 | [0,64) | O133 | [0,64) | - | `true` | must | 128 |
| same object | call argument transfer | O4 | [0,64) | O170 | [0,64) | 17 | `true` | may | 1 |
| same object | call argument transfer | O35 | [0,64) | O190 | [0,64) | 18 | `value:v2[unique:slot1:4] != const:0:4` | may | 27 |
| same object | call argument transfer | O72 | [0,64) | O35 | [0,64) | 19 | `true` | may | 65 |
| same object | call argument transfer | O94 | [0,64) | O57 | [0,64) | 21 | `value:v3[unique:slot1:4] == const:3:4` | may | 82 |
| same object | call argument transfer | O119 | [0,64) | O170 | [0,64) | 22 | `value:v3[unique:slot1:4] == const:2:4` | may | 107 |
| same object | call argument transfer | O133 | [0,64) | O14 | [0,64) | 23 | `true` | must | 131 |
| same object | call argument transfer | O190 | [0,64) | O72 | [0,64) | 24 | `true` | may | 183 |
| same object | call argument transfer | O249 | [0,64) | O170 | [0,64) | 26 | `value:v3[unique:slot1:4] == const:1:4` | may | 237 |
| same object | call argument transfer | O274 | [0,64) | O57 | [0,64) | 27 | `value:v3[unique:slot1:4] == const:4:4` | may | 262 |
| subobject / delta +48 bytes | address calculation | O14 | unspecified | O15 | unspecified | 0 | `true` | must | 10 |
| subobject / delta +8 bytes | address calculation | O35 | unspecified | O31 | unspecified | 1 | `true` | must | 24 |
| subobject / delta +16 bytes | address calculation | O57 | unspecified | O50 | unspecified | 2 | `true` | must | 43 |
| subobject / delta +32 bytes | address calculation | O51 | unspecified | O52 | unspecified | 2 | `true` | must | 45 |
| subobject / delta +24 bytes | address calculation | O57 | unspecified | O54 | unspecified | 2 | `true` | must | 47 |
| subobject / delta +32 bytes | address calculation | O72 | unspecified | O69 | unspecified | 3 | `true` | must | 64 |
| subobject / delta +8 bytes | address calculation | O94 | unspecified | O88 | unspecified | 4 | `true` | must | 78 |
| subobject / delta +32 bytes | address calculation | O87 | unspecified | O91 | unspecified | 5 | `(true && value:v3[unique:slot1:4] == const:3:4)` | must | 84 |
| subobject / delta +8 bytes | address calculation | O119 | unspecified | O113 | unspecified | 6 | `true` | must | 103 |
| subobject / delta +88 bytes | address calculation | O112 | unspecified | O116 | unspecified | 7 | `(true && value:v3[unique:slot1:4] == const:2:4)` | must | 109 |
| subobject / delta +32 bytes | address calculation | O136 | unspecified | O134 | unspecified | 8 | `true` | must | 130 |
| subobject / delta +24 bytes | address calculation | O170 | unspecified | O156 | unspecified | 9 | `true` | must | 142 |
| subobject / delta +16 bytes | address calculation | O170 | unspecified | O158 | unspecified | 9 | `true` | must | 144 |
| subobject / delta +32 bytes | address calculation | O159 | unspecified | O160 | unspecified | 9 | `true` | must | 146 |
| subobject / delta +64 bytes | address calculation | O170 | unspecified | O162 | unspecified | 9 | `true` | must | 150 |
| subobject / delta +48 bytes | address calculation | O170 | unspecified | O166 | unspecified | 9 | `true` | must | 153 |
| subobject / delta +8 bytes | address calculation | O166 | unspecified | O167 | unspecified | 9 | `true` | must | 153 |
| subobject / delta +24 bytes | address calculation | O190 | unspecified | O187 | unspecified | 10 | `true` | must | 182 |
| subobject / delta +96 bytes | address calculation | O211 | unspecified | O204 | unspecified | 11 | `true` | must | 196 |
| subobject / delta +112 bytes | address calculation | O211 | unspecified | O209 | unspecified | 11 | `true` | must | 201 |
| subobject / delta +8 bytes | address calculation | O227 | unspecified | O226 | unspecified | 12 | `true` | must | 222 |
| subobject / delta +8 bytes | address calculation | O249 | unspecified | O243 | unspecified | 13 | `true` | must | 233 |
| subobject / delta +80 bytes | address calculation | O242 | unspecified | O246 | unspecified | 14 | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | 239 |
| subobject / delta +8 bytes | address calculation | O274 | unspecified | O268 | unspecified | 15 | `true` | must | 258 |
| subobject / delta +36 bytes | address calculation | O267 | unspecified | O271 | unspecified | 16 | `(true && value:v3[unique:slot1:4] == const:4:4)` | must | 264 |
| address expression / delta +40 bytes | address calculation | O18 | unspecified | O13 | unspecified | 28 | `true` | must | 7 |
| address expression / delta +48 bytes | address calculation | O14 | unspecified | O15 | unspecified | 0 | `true` | must | 9 |
| address expression / delta +8 bytes | address calculation | O35 | unspecified | O31 | unspecified | 1 | `true` | must | 23 |
| address expression / delta +8 bytes | address calculation | O35 | unspecified | O31 | unspecified | 18 | `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | may | 23 |
| address expression / delta +8 bytes | address calculation | O35 | unspecified | O31 | unspecified | 19 | `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | may | 23 |
| address expression / delta +16 bytes | address calculation | O57 | unspecified | O50 | unspecified | 2 | `true` | must | 42 |
| address expression / delta +16 bytes | address calculation | O57 | unspecified | O50 | unspecified | 21 | `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | may | 42 |
| address expression / delta +16 bytes | address calculation | O57 | unspecified | O50 | unspecified | 27 | `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | may | 42 |
| address expression / delta +32 bytes | address calculation | O51 | unspecified | O52 | unspecified | 2 | `true` | must | 44 |
| address expression / delta +24 bytes | address calculation | O57 | unspecified | O54 | unspecified | 2 | `true` | must | 46 |
| address expression / delta +24 bytes | address calculation | O57 | unspecified | O54 | unspecified | 21 | `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | may | 46 |
| address expression / delta +24 bytes | address calculation | O57 | unspecified | O54 | unspecified | 27 | `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | may | 46 |
| address expression / delta +32 bytes | address calculation | O72 | unspecified | O69 | unspecified | 3 | `true` | must | 63 |
| address expression / delta +32 bytes | address calculation | O72 | unspecified | O69 | unspecified | 19 | `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | may | 63 |
| address expression / delta +32 bytes | address calculation | O72 | unspecified | O69 | unspecified | 24 | `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | may | 63 |
| address expression / delta +8 bytes | address calculation | O94 | unspecified | O88 | unspecified | 4 | `true` | must | 77 |
| address expression / delta +8 bytes | address calculation | O94 | unspecified | O88 | unspecified | 21 | `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | may | 77 |
| address expression / delta +32 bytes | address calculation | O87 | unspecified | O91 | unspecified | 37 | `(true && value:v3[unique:slot1:4] == const:3:4)` | must | 83 |
| address expression / delta +8 bytes | address calculation | O119 | unspecified | O113 | unspecified | 6 | `true` | must | 102 |
| address expression / delta +8 bytes | address calculation | O119 | unspecified | O113 | unspecified | 22 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 102 |
| address expression / delta +88 bytes | address calculation | O112 | unspecified | O116 | unspecified | 40 | `(true && value:v3[unique:slot1:4] == const:2:4)` | must | 108 |
| address expression / delta +32 bytes | address calculation | O136 | unspecified | O134 | unspecified | 8 | `true` | must | 129 |
| address expression / delta +24 bytes | address calculation | O170 | unspecified | O156 | unspecified | 9 | `true` | must | 141 |
| address expression / delta +24 bytes | address calculation | O170 | unspecified | O156 | unspecified | 22 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 141 |
| address expression / delta +24 bytes | address calculation | O170 | unspecified | O156 | unspecified | 26 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 141 |
| address expression / delta +16 bytes | address calculation | O170 | unspecified | O158 | unspecified | 9 | `true` | must | 143 |
| address expression / delta +16 bytes | address calculation | O170 | unspecified | O158 | unspecified | 22 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 143 |
| address expression / delta +16 bytes | address calculation | O170 | unspecified | O158 | unspecified | 26 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 143 |
| address expression / delta +32 bytes | address calculation | O159 | unspecified | O160 | unspecified | 9 | `true` | must | 145 |
| address expression / delta +64 bytes | address calculation | O170 | unspecified | O162 | unspecified | 9 | `true` | must | 147 |
| address expression / delta +64 bytes | address calculation | O170 | unspecified | O162 | unspecified | 22 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 147 |
| address expression / delta +64 bytes | address calculation | O170 | unspecified | O162 | unspecified | 26 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 147 |
| address expression / delta +48 bytes | address calculation | O170 | unspecified | O166 | unspecified | 9 | `true` | must | 151 |
| address expression / delta +48 bytes | address calculation | O170 | unspecified | O166 | unspecified | 22 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 151 |
| address expression / delta +48 bytes | address calculation | O170 | unspecified | O166 | unspecified | 26 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 151 |
| address expression / delta +8 bytes | address calculation | O166 | unspecified | O167 | unspecified | 9 | `true` | must | 152 |
| address expression / delta +8 bytes | address calculation | O166 | unspecified | O167 | unspecified | 22 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 152 |
| address expression / delta +8 bytes | address calculation | O166 | unspecified | O167 | unspecified | 26 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 152 |
| address expression / delta +24 bytes | address calculation | O190 | unspecified | O187 | unspecified | 10 | `true` | must | 181 |
| address expression / delta +24 bytes | address calculation | O190 | unspecified | O187 | unspecified | 18 | `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | may | 181 |
| address expression / delta +24 bytes | address calculation | O190 | unspecified | O187 | unspecified | 24 | `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | may | 181 |
| address expression / delta +96 bytes | address calculation | O211 | unspecified | O204 | unspecified | 11 | `true` | must | 195 |
| address expression / delta +112 bytes | address calculation | O211 | unspecified | O209 | unspecified | 11 | `true` | must | 200 |
| address expression / delta +0 bytes | address calculation | O227 | unspecified | O224 | unspecified | 12 | `true` | must | 219 |
| address expression / delta +8 bytes | address calculation | O227 | unspecified | O226 | unspecified | 12 | `true` | must | 221 |
| address expression / delta +8 bytes | address calculation | O249 | unspecified | O243 | unspecified | 13 | `true` | must | 232 |
| address expression / delta +8 bytes | address calculation | O249 | unspecified | O243 | unspecified | 26 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 232 |
| address expression / delta +80 bytes | address calculation | O242 | unspecified | O246 | unspecified | 55 | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | 238 |
| address expression / delta +8 bytes | address calculation | O274 | unspecified | O268 | unspecified | 15 | `true` | must | 257 |
| address expression / delta +8 bytes | address calculation | O274 | unspecified | O268 | unspecified | 27 | `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | may | 257 |
| address expression / delta +36 bytes | address calculation | O267 | unspecified | O271 | unspecified | 58 | `(true && value:v3[unique:slot1:4] == const:4:4)` | must | 263 |
| subobject / delta +40 bytes | address calculation | O18 | unspecified | O13 | unspecified | 28 | `true` | must | 7 |
| subobject / delta +48 bytes | address calculation | O14 | unspecified | O15 | unspecified | 0 | `true` | must | 9 |
| subobject / delta +8 bytes | address calculation | O35 | unspecified | O31 | unspecified | 1 | `true` | must | 23 |
| subobject / delta +8 bytes | address calculation | O35 | unspecified | O31 | unspecified | 18 | `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | may | 23 |
| subobject / delta +8 bytes | address calculation | O35 | unspecified | O31 | unspecified | 19 | `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | may | 23 |
| subobject / delta +16 bytes | address calculation | O57 | unspecified | O50 | unspecified | 2 | `true` | must | 42 |
| subobject / delta +16 bytes | address calculation | O57 | unspecified | O50 | unspecified | 21 | `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | may | 42 |
| subobject / delta +16 bytes | address calculation | O57 | unspecified | O50 | unspecified | 27 | `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | may | 42 |
| subobject / delta +32 bytes | address calculation | O51 | unspecified | O52 | unspecified | 2 | `true` | must | 44 |
| subobject / delta +24 bytes | address calculation | O57 | unspecified | O54 | unspecified | 2 | `true` | must | 46 |
| subobject / delta +24 bytes | address calculation | O57 | unspecified | O54 | unspecified | 21 | `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | may | 46 |
| subobject / delta +24 bytes | address calculation | O57 | unspecified | O54 | unspecified | 27 | `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | may | 46 |
| subobject / delta +32 bytes | address calculation | O72 | unspecified | O69 | unspecified | 3 | `true` | must | 63 |
| subobject / delta +32 bytes | address calculation | O72 | unspecified | O69 | unspecified | 19 | `callsite(psm-function-sha256-v1-4f3e21ad86516777a5124c8d08505d8749e2a03da5387e0ed6f13e54eb412597,op=3) && (true)` | may | 63 |
| subobject / delta +32 bytes | address calculation | O72 | unspecified | O69 | unspecified | 24 | `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | may | 63 |
| subobject / delta +8 bytes | address calculation | O94 | unspecified | O88 | unspecified | 4 | `true` | must | 77 |
| subobject / delta +8 bytes | address calculation | O94 | unspecified | O88 | unspecified | 21 | `callsite(psm-function-sha256-v1-65e4199addabb968515773c63b325a159e55905b60836a7fc05bae157ef72fa5,op=6) && (value:v3[unique:slot1:4] == const:3:4)` | may | 77 |
| subobject / delta +32 bytes | address calculation | O87 | unspecified | O91 | unspecified | 37 | `(true && value:v3[unique:slot1:4] == const:3:4)` | must | 83 |
| subobject / delta +8 bytes | address calculation | O119 | unspecified | O113 | unspecified | 6 | `true` | must | 102 |
| subobject / delta +8 bytes | address calculation | O119 | unspecified | O113 | unspecified | 22 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 102 |
| subobject / delta +88 bytes | address calculation | O112 | unspecified | O116 | unspecified | 40 | `(true && value:v3[unique:slot1:4] == const:2:4)` | must | 108 |
| subobject / delta +32 bytes | address calculation | O136 | unspecified | O134 | unspecified | 8 | `true` | must | 129 |
| subobject / delta +24 bytes | address calculation | O170 | unspecified | O156 | unspecified | 9 | `true` | must | 141 |
| subobject / delta +24 bytes | address calculation | O170 | unspecified | O156 | unspecified | 22 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 141 |
| subobject / delta +24 bytes | address calculation | O170 | unspecified | O156 | unspecified | 26 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 141 |
| subobject / delta +16 bytes | address calculation | O170 | unspecified | O158 | unspecified | 9 | `true` | must | 143 |
| subobject / delta +16 bytes | address calculation | O170 | unspecified | O158 | unspecified | 22 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 143 |
| subobject / delta +16 bytes | address calculation | O170 | unspecified | O158 | unspecified | 26 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 143 |
| subobject / delta +32 bytes | address calculation | O159 | unspecified | O160 | unspecified | 9 | `true` | must | 145 |
| subobject / delta +64 bytes | address calculation | O170 | unspecified | O162 | unspecified | 9 | `true` | must | 147 |
| subobject / delta +64 bytes | address calculation | O170 | unspecified | O162 | unspecified | 22 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 147 |
| subobject / delta +64 bytes | address calculation | O170 | unspecified | O162 | unspecified | 26 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 147 |
| subobject / delta +48 bytes | address calculation | O170 | unspecified | O166 | unspecified | 9 | `true` | must | 151 |
| subobject / delta +48 bytes | address calculation | O170 | unspecified | O166 | unspecified | 22 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 151 |
| subobject / delta +48 bytes | address calculation | O170 | unspecified | O166 | unspecified | 26 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 151 |
| subobject / delta +8 bytes | address calculation | O166 | unspecified | O167 | unspecified | 9 | `true` | must | 152 |
| subobject / delta +8 bytes | address calculation | O166 | unspecified | O167 | unspecified | 22 | `callsite(psm-function-sha256-v1-664ba2ccb1dbae99e0a8420a6b4a46138d88f3914a1873031510f6f17f7daaf4,op=6) && (value:v3[unique:slot1:4] == const:2:4)` | may | 152 |
| subobject / delta +8 bytes | address calculation | O166 | unspecified | O167 | unspecified | 26 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 152 |
| subobject / delta +24 bytes | address calculation | O190 | unspecified | O187 | unspecified | 10 | `true` | must | 181 |
| subobject / delta +24 bytes | address calculation | O190 | unspecified | O187 | unspecified | 18 | `callsite(psm-function-sha256-v1-3ea5c0bcb0bc067c83a6021bfa076a5dc40bd00f6c14a05ad2a367bd0b30ab9d,op=5) && (value:v2[unique:slot1:4] != const:0:4)` | may | 181 |
| subobject / delta +24 bytes | address calculation | O190 | unspecified | O187 | unspecified | 24 | `callsite(psm-function-sha256-v1-961ddf7a9654ae1992c293f33572db6a835b1c0f375fe73d09ddab27251c19e2,op=3) && (true)` | may | 181 |
| subobject / delta +96 bytes | address calculation | O211 | unspecified | O204 | unspecified | 11 | `true` | must | 195 |
| subobject / delta +112 bytes | address calculation | O211 | unspecified | O209 | unspecified | 11 | `true` | must | 200 |
| subobject / delta +8 bytes | address calculation | O227 | unspecified | O226 | unspecified | 12 | `true` | must | 221 |
| subobject / delta +8 bytes | address calculation | O249 | unspecified | O243 | unspecified | 13 | `true` | must | 232 |
| subobject / delta +8 bytes | address calculation | O249 | unspecified | O243 | unspecified | 26 | `callsite(psm-function-sha256-v1-fb1afedc1f56a6190bc59940feba6f97171e576e1141466197c3319b7e84d653,op=6) && (value:v3[unique:slot1:4] == const:1:4)` | may | 232 |
| subobject / delta +80 bytes | address calculation | O242 | unspecified | O246 | unspecified | 55 | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | 238 |
| subobject / delta +8 bytes | address calculation | O274 | unspecified | O268 | unspecified | 15 | `true` | must | 257 |
| subobject / delta +8 bytes | address calculation | O274 | unspecified | O268 | unspecified | 27 | `callsite(psm-function-sha256-v1-fb7afe19f77041d273b61263706724604974811d70d171d6b0db1879e82cca5d,op=6) && (value:v3[unique:slot1:4] == const:4:4)` | may | 257 |
| subobject / delta +36 bytes | address calculation | O267 | unspecified | O271 | unspecified | 58 | `(true && value:v3[unique:slot1:4] == const:4:4)` | must | 263 |

## Independent machine oracle

### MUST

- All fourteen independent machine bodies are indexed without source declarations or caller-selected roots.
- The shared guarded Entity reader exposes direct, embedded-subobject, nested-pointer, and affine-array accesses with their physical offsets.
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

- **no_caller_for_implicit_entry** at `psm_standalone_configuration/O4` / context C12: Backward transparent value flow could not reach a complete source for the stored value.
- **call_depth_or_cycle** at `psm_recursive_C/V1` / context C20 / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
- **storage_is_not_a_return_register** at `psm_weapon_guarded_caller/V1`: Callee return binding includes an unresolved target, clobber, or execution path.
- **storage_is_not_a_return_register** at `psm_ped_guarded_caller/V1`: Callee return binding includes an unresolved target, clobber, or execution path.
- **call_depth_or_cycle** at `psm_recursive_B/V1` / context C25 / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
- **storage_is_not_a_return_register** at `psm_vehicle_guarded_caller/V1`: Callee return binding includes an unresolved target, clobber, or execution path.
- **storage_is_not_a_return_register** at `psm_tool_guarded_caller/V1`: Callee return binding includes an unresolved target, clobber, or execution path.
- **stale_local_discriminator_evidence** at `psm_weapon_guarded_caller/V1` / G6: Same-object discriminator and caller-context analysis returned an open frontier.
- **stale_local_discriminator_evidence** at `psm_ped_guarded_caller/V1` / G8: Same-object discriminator and caller-context analysis returned an open frontier.
- **stale_local_discriminator_evidence** at `psm_vehicle_guarded_caller/V1` / G16: Same-object discriminator and caller-context analysis returned an open frontier.
- **stale_local_discriminator_evidence** at `psm_tool_guarded_caller/V1` / G18: Same-object discriminator and caller-context analysis returned an open frontier.
