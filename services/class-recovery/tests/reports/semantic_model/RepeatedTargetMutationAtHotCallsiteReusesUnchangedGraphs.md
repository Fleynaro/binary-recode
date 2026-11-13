# RepeatedTargetMutationAtHotCallsiteReusesUnchangedGraphs

One indirect callsite receives six successive producer-owned candidate-set replacements while 96 cold functions and three candidate bodies remain installed. Every epoch builds a fresh whole-program semantic model, reuses all 100 unchanged local graph revisions, and retracts argument bindings to removed targets.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `l10-hot-callsite-target-mutation-v1` |
| Global DFG target epoch | 7 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 100 / 204 / 310 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 1 / 0 |
| Relations / fields / type uses / frontiers | 124 / 4 / 21 / 0 |
| Source instructions / exact encodings / observed bytes | 204 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |
| Detail rows per section | Up to 16; oversized sections are evenly sampled |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `l10_unchanged_function_27` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `l10_unchanged_function_85` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `l10_unchanged_function_60` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `l10_unchanged_function_84` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `l10_unchanged_function_80` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `l10_unchanged_function_52` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `l10_unchanged_function_12` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `l10_unchanged_function_21` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `l10_unchanged_function_48` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `l10_unchanged_function_65` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `l10_unchanged_function_34` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `l10_unchanged_function_59` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `l10_unchanged_function_20` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `l10_unchanged_function_28` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `l10_unchanged_function_90` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `l10_unchanged_function_38` | 0 / 2 | 0 B | partial | `unavailable` | 0 |

_Showing 16 evenly sampled rows out of 100; model counts and test assertions cover the complete result._

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `l10_unchanged_function_27` at `ram:0x9e1b00` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l10_unchanged_function_85` at `ram:0x9e5500` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l10_unchanged_function_60` at `ram:0x9e3c00` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l10_unchanged_function_84` at `ram:0x9e5400` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l10_unchanged_function_80` at `ram:0x9e5000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l10_unchanged_function_52` at `ram:0x9e3400` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l10_unchanged_function_12` at `ram:0x9e0c00` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l10_unchanged_function_21` at `ram:0x9e1500` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l10_unchanged_function_48` at `ram:0x9e3000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l10_unchanged_function_65` at `ram:0x9e4100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l10_unchanged_function_34` at `ram:0x9e2200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l10_unchanged_function_59` at `ram:0x9e3b00` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l10_unchanged_function_20` at `ram:0x9e1400` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l10_unchanged_function_28` at `ram:0x9e1c00` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l10_unchanged_function_90` at `ram:0x9e5a00` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l10_unchanged_function_38` at `ram:0x9e2600` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

_Showing 16 evenly sampled rows out of 100; model counts and test assertions cover the complete result._

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F18/O2 | l10_target_A | `ram:0x9d1000` | 0 | no | no |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F18/O2"])
  STATIC_TARGET_0_0(["ram:0x9d1000"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
```

## Function l10_hot_indirect_dispatcher

Entry: `ram:0x9d0000`; graph revision: 1; operations: 3; values: 4.

### Independent source-model oracle

```c
void l10_hot_indirect_dispatcher(Entity *entity, void (*target)(Entity *)) {
    target(entity); // The same Low P-code CALLIND is reinterpreted under each target snapshot.
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9d0000 | 0 | COPY | unique:0x9d0080:8 | register:0x8:8 |
| ram:0x9d0001 | 0 | CALLIND | - | register:0x10:8 |
| ram:0x9d0002 | 0 | RETURN | - | const:0x0:8 |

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

## Function l10_target_A

Entry: `ram:0x9d1000`; graph revision: 2; operations: 3; values: 6.

### Independent source-model oracle

```c
void l10_target_A(Entity *entity) { observe64(entity->field_0x10); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9d1000 | 0 | INT_ADD | unique:0x9d1040:8 | register:0x8:8, const:0x10:8 |
| ram:0x9d1001 | 0 | LOAD | unique:0x9d1048:8 | const:0x1:8, unique:0x9d1040:8 |
| ram:0x9d1002 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 16 | no |

## Function l10_target_B

Entry: `ram:0x9d1100`; graph revision: 3; operations: 3; values: 6.

### Independent source-model oracle

```c
void l10_target_B(Entity *entity) { observe64(entity->field_0x18); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9d1100 | 0 | INT_ADD | unique:0x9d1140:8 | register:0x8:8, const:0x18:8 |
| ram:0x9d1101 | 0 | LOAD | unique:0x9d1148:8 | const:0x1:8, unique:0x9d1140:8 |
| ram:0x9d1102 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 24 | no |

## Function l10_target_C

Entry: `ram:0x9d1200`; graph revision: 4; operations: 3; values: 6.

### Independent source-model oracle

```c
void l10_target_C(Entity *entity) { observe64(entity->field_0x20); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9d1200 | 0 | INT_ADD | unique:0x9d1240:8 | register:0x8:8, const:0x20:8 |
| ram:0x9d1201 | 0 | LOAD | unique:0x9d1248:8 | const:0x1:8, unique:0x9d1240:8 |
| ram:0x9d1202 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 32 | no |

## Function l10_unchanged_function_0

Entry: `ram:0x9e0000`; graph revision: 5; operations: 2; values: 3.

### Independent source-model oracle

```c
void unchanged_helper(Entity *entity) { (void)entity; } // Fixed local machine body.
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e0000 | 0 | COPY | unique:0x9e0040:8 | register:0x8:8 |
| ram:0x9e0001 | 0 | RETURN | - | const:0x0:8 |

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

## Function l10_unchanged_function_48

Entry: `ram:0x9e3000`; graph revision: 53; operations: 2; values: 3.

### Independent source-model oracle

```c
void unchanged_helper(Entity *entity) { (void)entity; } // Fixed local machine body.
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e3000 | 0 | COPY | unique:0x9e3040:8 | register:0x8:8 |
| ram:0x9e3001 | 0 | RETURN | - | const:0x0:8 |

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

## Function l10_unchanged_function_95

Entry: `ram:0x9e5f00`; graph revision: 100; operations: 2; values: 3.

### Independent source-model oracle

```c
void unchanged_helper(Entity *entity) { (void)entity; } // Fixed local machine body.
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e5f00 | 0 | COPY | unique:0x9e5f40:8 | register:0x8:8 |
| ram:0x9e5f01 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F6([function entry])
  B_F6_1["block 1"]
  ENTRY_F6 -->|entry e1| B_F6_1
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
| 0 | O2 (F0/V1), O3 (F0/V2) |
| 6 | O32 (F6/V1), O33 (F6/V2) |
| 12 | O71 (F13/V1), O72 (F13/V2) |
| 19 | O108 (F20/V1), O109 (F20/V2) |
| 25 | O138 (F26/V1), O139 (F26/V2) |
| 32 | O182 (F34/V1), O183 (F34/V2) |
| 38 | O212 (F40/V1), O213 (F40/V2) |
| 44 | O242 (F46/V1), O243 (F46/V2) |
| 51 | O277 (F53/V1), O278 (F53/V2) |
| 57 | O316 (F60/V1), O317 (F60/V2) |
| 64 | O351 (F67/V1), O352 (F67/V2) |
| 70 | O381 (F73/V1), O382 (F73/V2) |
| 76 | O411 (F79/V1), O412 (F79/V2) |
| 83 | O446 (F86/V1), O447 (F86/V2) |
| 89 | O476 (F92/V1), O477 (F92/V2) |
| 96 | O511 (F99/V1), O512 (F99/V2) |

_Showing 16 evenly sampled rows out of 97; model counts and test assertions cover the complete result._

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O2, O3 | `copy.same-width.bits.v1` |
| 6 | O32, O33 | `copy.same-width.bits.v1` |
| 12 | O71, O72 | `copy.same-width.bits.v1` |
| 19 | O108, O109 | `copy.same-width.bits.v1` |
| 25 | O138, O139 | `copy.same-width.bits.v1` |
| 32 | O182, O183 | `copy.same-width.bits.v1` |
| 38 | O212, O213 | `copy.same-width.bits.v1` |
| 44 | O242, O243 | `copy.same-width.bits.v1` |
| 51 | O277, O278 | `copy.same-width.bits.v1` |
| 57 | O316, O317 | `copy.same-width.bits.v1` |
| 64 | O351, O352 | `copy.same-width.bits.v1` |
| 70 | O381, O382 | `copy.same-width.bits.v1` |
| 76 | O411, O412 | `copy.same-width.bits.v1` |
| 83 | O446, O447 | `copy.same-width.bits.v1` |
| 89 | O476, O477 | `copy.same-width.bits.v1` |
| 96 | O511, O512 | `copy.same-width.bits.v1` |

_Showing 16 evenly sampled rows out of 97; model counts and test assertions cover the complete result._

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 24 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G4 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2 / original machine field #2 / source guard context C2 `true` via call O2 / actual O2 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x20/8B / R | F0 |
| S1 | G1 | 1 | yes | +0x18/8B / R | F1 |
| S2 | G2, G4 | 1 | yes | +0x10/8B / R | F2, F3 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O50 (l10_target_C / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O46 (l10_target_C / op2)` |
| `O50 (l10_target_C / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O46 (l10_target_C / op2)` |
| `O48 (l10_target_C / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O46 (l10_target_C / op2)` |
| `O146 (l10_target_B / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O142 (l10_target_B / op2)` |
| `O146 (l10_target_B / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O142 (l10_target_B / op2)` |
| `O144 (l10_target_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O142 (l10_target_B / op2)` |
| `O295 (l10_target_A / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O291 (l10_target_A / op2)` |
| `O295 (l10_target_A / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O291 (l10_target_A / op2)` |
| `O293 (l10_target_A / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O291 (l10_target_A / op2)` |
| `O48 (l10_target_C / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O46 (l10_target_C / op2)` |
| `O99 (l10_hot_indirect_dispatcher / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O95 (l10_hot_indirect_dispatcher / op2)` |
| `O144 (l10_target_B / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O142 (l10_target_B / op2)` |
| `O98 (l10_hot_indirect_dispatcher / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-3aa6a0799735d020aadce3ae1723177ab192f43499bc8ab5f18b2a25cc442ea1,op=2) && (true)` | `O95 (l10_hot_indirect_dispatcher / op2)` |
| `O50 (l10_target_C / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O46 (l10_target_C / op2)` |
| `O146 (l10_target_B / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O142 (l10_target_B / op2)` |
| `O98 (l10_hot_indirect_dispatcher / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-3aa6a0799735d020aadce3ae1723177ab192f43499bc8ab5f18b2a25cc442ea1,op=2) && (true)` | `O95 (l10_hot_indirect_dispatcher / op2)` |

_Showing 16 evenly sampled rows out of 21; model counts and test assertions cover the complete result._

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #2 / local observation / l10_target_A / G2 +0x10 / 8 bytes / operation l10_target_A O2 / constant address / original guard C2 `true` | field #3 / l10_hot_indirect_dispatcher / G4 +0x10 / 8 bytes (delta +0x0, may; constant address; context C7: true) | l10_hot_indirect_dispatcher O2 -> l10_target_A O3 | C3 / l10_hot_indirect_dispatcher / `callsite(psm-function-sha256-v1-3aa6a0799735d020aadce3ae1723177ab192f43499bc8ab5f18b2a25cc442ea1,op=2) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F18 | O295 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C7 | C2 | l10_target_A / F56 | `true` |
| C7 | C3 | l10_hot_indirect_dispatcher / F18 | `callsite(psm-function-sha256-v1-3aa6a0799735d020aadce3ae1723177ab192f43499bc8ab5f18b2a25cc442ea1,op=2) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

The diagram and following table show 16 evenly sampled relations out of 124; all relations remain included in the manifest counts and assertions.

```mermaid
flowchart LR
  O27["F5 / V1"]
  O28["F5 / V2"]
  O48["F9 / V1"]
  O50["F9 / V3"]
  O56["F10 / V1"]
  O57["F10 / V2"]
  O97["F18 / V1"]
  O98["F18 / V2"]
  O138["F26 / V1"]
  O139["F26 / V2"]
  O172["F32 / V1"]
  O173["F32 / V2"]
  O212["F40 / V1"]
  O213["F40 / V2"]
  O252["F48 / V1"]
  O253["F48 / V2"]
  O293["F56 / V1"]
  O295["F56 / V3"]
  O321["F61 / V1"]
  O322["F61 / V2"]
  O366["F70 / V1"]
  O367["F70 / V2"]
  O406["F78 / V1"]
  O407["F78 / V2"]
  O446["F86 / V1"]
  O447["F86 / V2"]
  O486["F94 / V1"]
  O487["F94 / V2"]
  O50 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O46| O48
  O28 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O25| O27
  O57 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O54| O56
  O98 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O94| O97
  O139 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O136| O138
  O173 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O170| O172
  O213 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O210| O212
  O253 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O250| O252
  O295 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O290| O293
  O322 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O319| O321
  O367 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O364| O366
  O407 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O404| O406
  O447 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O444| O446
  O487 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O484| O486
  O98 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O95| O295
  O295 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O290| O293
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O50 | unspecified | O48 | unspecified | 0 | `true` | must | 46 |
| exact bits | exact identity | O28 | [0,64) | O27 | [0,64) | - | `true` | must | 25 |
| exact bits | exact identity | O57 | [0,64) | O56 | [0,64) | - | `true` | must | 54 |
| exact bits | exact identity | O98 | [0,64) | O97 | [0,64) | - | `true` | must | 94 |
| exact bits | exact identity | O139 | [0,64) | O138 | [0,64) | - | `true` | must | 136 |
| exact bits | exact identity | O173 | [0,64) | O172 | [0,64) | - | `true` | must | 170 |
| exact bits | exact identity | O213 | [0,64) | O212 | [0,64) | - | `true` | must | 210 |
| exact bits | exact identity | O253 | [0,64) | O252 | [0,64) | - | `true` | must | 250 |
| computed dependency | address calculation | O295 | unspecified | O293 | unspecified | - | `true` | may | 290 |
| exact bits | exact identity | O322 | [0,64) | O321 | [0,64) | - | `true` | must | 319 |
| exact bits | exact identity | O367 | [0,64) | O366 | [0,64) | - | `true` | must | 364 |
| exact bits | exact identity | O407 | [0,64) | O406 | [0,64) | - | `true` | must | 404 |
| exact bits | exact identity | O447 | [0,64) | O446 | [0,64) | - | `true` | must | 444 |
| exact bits | exact identity | O487 | [0,64) | O486 | [0,64) | - | `true` | must | 484 |
| same object | call argument transfer | O98 | [0,64) | O295 | [0,64) | 3 | `true` | may | 95 |
| subobject / delta +16 bytes | address calculation | O295 | unspecified | O293 | unspecified | 2 | `true` | must | 290 |

## Independent machine oracle

### MUST

- The one CALLIND retains exactly the candidate identities from the last target snapshot.
- All six target changes preserve every source graph revision and trigger zero local DFG rebuilds.
- The full semantic rescan continues to cover all 100 installed function graphs.

### MAY

- Target-specific call argument bindings follow the current exact target list.

### MUST NOT

- A removed candidate retains a stale call-argument binding.
- A producer overlay change silently modifies the CALLIND's canonical local graph.

## Unresolved frontiers

No unresolved frontiers were returned.

## Hot CALLIND target mutation history

The same local CALLIND and all 100 local graph revisions remain fixed. Each row replaces the one producer-owned target fact; the semantic model is then rescanned over all 100 functions.

```mermaid
flowchart LR
SITE["one unchanged CALLIND\n96 cold functions plus 3 candidate bodies"]
E0["epoch 0: {l10_target_A}<br/>residual closed"]
SITE -.-> E0
E1["epoch 1: {l10_target_B}<br/>residual closed"]
SITE -.-> E1
E0 -->|replace same row| E1
E2["epoch 2: {l10_target_A, l10_target_B}<br/>residual open"]
SITE -.-> E2
E1 -->|replace same row| E2
E3["epoch 3: {l10_target_C}<br/>residual closed"]
SITE -.-> E3
E2 -->|replace same row| E3
E4["epoch 4: {}<br/>residual open"]
SITE -.-> E4
E3 -->|replace same row| E4
E5["epoch 5: {l10_target_A}<br/>residual closed"]
SITE -.-> E5
E4 -->|replace same row| E5
class E5 current;
classDef current fill:#d8f3dc,stroke:#2d6a4f,stroke-width:3px;
```
