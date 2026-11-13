# ScalarGuardRebasesAcrossCallOnlyRelay

A guarded reader requires both an object discriminator and a scalar ABI selector. One caller passes the guarded selector unchanged through a call-only relay, another overwrites it, and a third extracts byte one and zero-extends it back to the ABI width. Exact copy, equality-safe affine +1, 32-bit wrapping +8, and same-width selector - 1 routes may create MAY field type constraints. A reversed constant - selector expression and partial extraction remain unsupported; the model retains an aggregate frontier for unresolved guarded projection. All arithmetic values remain computed and carry operation provenance.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `scalar-guard-exact-call-rebase-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 9 / 117 / 152 |
| Symbolic implicit-entry ports | 2 |
| Memory accesses / transparent queries | 16 / 7 |
| Current memory-state facts | 0 |
| Call input / return queries | 16 / 0 |
| Relations / fields / type uses / frontiers | 313 / 32 / 306 / 8 |
| Source instructions / exact encodings / observed bytes | 76 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `scalar_guard_changed_actual_caller` | 0 / 9 | 0 B | partial | `unavailable` | 0 |
| `scalar_guard_affine_actual_caller` | 0 / 10 | 0 B | partial | `unavailable` | 0 |
| `scalar_guard_matching_caller` | 0 / 9 | 0 B | partial | `unavailable` | 0 |
| `scalar_guard_reversed_affine_actual_caller` | 0 / 10 | 0 B | partial | `unavailable` | 0 |
| `scalar_guarded_payload_reader` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `scalar_guard_computed_actual_caller` | 0 / 11 | 0 B | partial | `unavailable` | 0 |
| `scalar_guarded_payload_relay` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scalar_guard_wrapping_affine_actual_caller` | 0 / 10 | 0 B | partial | `unavailable` | 0 |
| `scalar_guard_subtractive_affine_actual_caller` | 0 / 10 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `scalar_guard_changed_actual_caller` at `ram:0x847400` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scalar_guard_affine_actual_caller` at `ram:0x847600` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scalar_guard_matching_caller` at `ram:0x847300` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scalar_guard_reversed_affine_actual_caller` at `ram:0x847900` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scalar_guarded_payload_reader` at `ram:0x847100` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scalar_guard_computed_actual_caller` at `ram:0x847500` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scalar_guarded_payload_relay` at `ram:0x847200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scalar_guard_wrapping_affine_actual_caller` at `ram:0x847700` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scalar_guard_subtractive_affine_actual_caller` at `ram:0x847800` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function scalar_guarded_payload_reader

Entry: `ram:0x847100`; graph revision: 1; operations: 11; values: 16.

### Independent source-model oracle

```c
unsigned int read_payload(Object *object, unsigned int selector) {
    if (object->tag != 1) return 0;
    if (selector != 7) return 0;
    return object->payload;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x847100 | 0 | INT_ADD | unique:0x847200:8 | register:0x8:8, const:0x8:8 |
| ram:0x847100 | 1 | LOAD | unique:0x847208:4 | const:0x1:8, unique:0x847200:8 |
| ram:0x847100 | 2 | INT_EQUAL | unique:0x847210:1 | unique:0x847208:4, const:0x1:4 |
| ram:0x847100 | 3 | CBRANCH | - | const:0x847102:8, unique:0x847210:1 |
| ram:0x847101 | 0 | RETURN | - | const:0x0:4 |
| ram:0x847102 | 0 | INT_EQUAL | unique:0x847218:1 | register:0x10:4, const:0x7:4 |
| ram:0x847102 | 1 | CBRANCH | - | const:0x847104:8, unique:0x847218:1 |
| ram:0x847103 | 0 | RETURN | - | const:0x0:4 |
| ram:0x847104 | 0 | INT_ADD | unique:0x847220:8 | register:0x8:8, const:0x10:8 |
| ram:0x847104 | 1 | LOAD | unique:0x847228:4 | const:0x1:8, unique:0x847220:8 |
| ram:0x847104 | 2 | RETURN | - | unique:0x847228:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  B_F0_5["block 5"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_3
  B_F0_1 -->|e3 / guarded| B_F0_2
  B_F0_3 -->|e4 / guarded| B_F0_5
  B_F0_3 -->|e5 / guarded| B_F0_4
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:8679944:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8679944:4] != const:1:4` | no |
| 4 | 3 | 5 | `register:16:4 == const:7:4` | no |
| 5 | 3 | 4 | `register:16:4 != const:7:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 10 | 4 bytes | read | 16 | no |

## Function scalar_guarded_payload_relay

Entry: `ram:0x847200`; graph revision: 2; operations: 2; values: 2.

### Independent source-model oracle

```c
unsigned int payload_relay(Object *object, unsigned int selector) {
    return read_payload(object, selector);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x847200 | 0 | CALL | - | const:0x847100:8 |
| ram:0x847201 | 0 | RETURN | - | const:0x0:4 |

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

## Function scalar_guard_matching_caller

Entry: `ram:0x847300`; graph revision: 3; operations: 14; values: 18.

### Independent source-model oracle

```c
void matching_caller(Object *object, unsigned int selector) {
    if (object->tag == 1 && selector == 7) {
        object->payload = selector + 1;
        /* full-width register self-copy creates a new Low P-code value */
        selector = selector;
        payload_relay(object, selector);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x847300 | 0 | INT_ADD | unique:0x847400:8 | register:0x8:8, const:0x8:8 |
| ram:0x847300 | 1 | LOAD | unique:0x847408:4 | const:0x1:8, unique:0x847400:8 |
| ram:0x847300 | 2 | INT_EQUAL | unique:0x847410:1 | unique:0x847408:4, const:0x1:4 |
| ram:0x847300 | 3 | CBRANCH | - | const:0x847302:8, unique:0x847410:1 |
| ram:0x847301 | 0 | RETURN | - | const:0x0:4 |
| ram:0x847302 | 0 | INT_EQUAL | unique:0x847418:1 | register:0x10:4, const:0x7:4 |
| ram:0x847302 | 1 | CBRANCH | - | const:0x847304:8, unique:0x847418:1 |
| ram:0x847303 | 0 | RETURN | - | const:0x0:4 |
| ram:0x847304 | 0 | INT_ADD | unique:0x847428:4 | register:0x10:4, const:0x1:4 |
| ram:0x847305 | 0 | INT_ADD | unique:0x847420:8 | register:0x8:8, const:0x10:8 |
| ram:0x847305 | 1 | STORE | - | const:0x1:8, unique:0x847420:8, unique:0x847428:4 |
| ram:0x847306 | 0 | COPY | register:0x10:4 | register:0x10:4 |
| ram:0x847307 | 0 | CALL | - | const:0x847200:8 |
| ram:0x847308 | 0 | RETURN | - | const:0x0:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  B_F2_2["block 2"]
  B_F2_3["block 3"]
  B_F2_4["block 4"]
  B_F2_5["block 5"]
  B_F2_6["block 6"]
  ENTRY_F2 -->|entry e1| B_F2_1
  B_F2_1 -->|e2 / guarded| B_F2_3
  B_F2_1 -->|e3 / guarded| B_F2_2
  B_F2_3 -->|e4 / guarded| B_F2_5
  B_F2_3 -->|e5 / guarded| B_F2_4
  B_F2_5 -->|e6 / unconditional| B_F2_6
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:8680456:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8680456:4] != const:1:4` | no |
| 4 | 3 | 5 | `register:16:4 == const:7:4` | no |
| 5 | 3 | 4 | `register:16:4 != const:7:4` | no |
| 6 | 5 | 6 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 11 | 4 bytes | write | 16 | no |

## Function scalar_guard_changed_actual_caller

Entry: `ram:0x847400`; graph revision: 4; operations: 14; values: 19.

### Independent source-model oracle

```c
void changed_actual_caller(Object *object, unsigned int selector) {
    if (object->tag == 1 && selector == 7) {
        object->payload = selector + 1;
        selector = 8;
        payload_relay(object, selector);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x847400 | 0 | INT_ADD | unique:0x847500:8 | register:0x8:8, const:0x8:8 |
| ram:0x847400 | 1 | LOAD | unique:0x847508:4 | const:0x1:8, unique:0x847500:8 |
| ram:0x847400 | 2 | INT_EQUAL | unique:0x847510:1 | unique:0x847508:4, const:0x1:4 |
| ram:0x847400 | 3 | CBRANCH | - | const:0x847402:8, unique:0x847510:1 |
| ram:0x847401 | 0 | RETURN | - | const:0x0:4 |
| ram:0x847402 | 0 | INT_EQUAL | unique:0x847518:1 | register:0x10:4, const:0x7:4 |
| ram:0x847402 | 1 | CBRANCH | - | const:0x847404:8, unique:0x847518:1 |
| ram:0x847403 | 0 | RETURN | - | const:0x0:4 |
| ram:0x847404 | 0 | INT_ADD | unique:0x847528:4 | register:0x10:4, const:0x1:4 |
| ram:0x847405 | 0 | INT_ADD | unique:0x847520:8 | register:0x8:8, const:0x10:8 |
| ram:0x847405 | 1 | STORE | - | const:0x1:8, unique:0x847520:8, unique:0x847528:4 |
| ram:0x847406 | 0 | COPY | register:0x10:4 | const:0x9:4 |
| ram:0x847407 | 0 | CALL | - | const:0x847200:8 |
| ram:0x847408 | 0 | RETURN | - | const:0x0:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F3([function entry])
  B_F3_1["block 1"]
  B_F3_2["block 2"]
  B_F3_3["block 3"]
  B_F3_4["block 4"]
  B_F3_5["block 5"]
  B_F3_6["block 6"]
  ENTRY_F3 -->|entry e1| B_F3_1
  B_F3_1 -->|e2 / guarded| B_F3_3
  B_F3_1 -->|e3 / guarded| B_F3_2
  B_F3_3 -->|e4 / guarded| B_F3_5
  B_F3_3 -->|e5 / guarded| B_F3_4
  B_F3_5 -->|e6 / unconditional| B_F3_6
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:8680712:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8680712:4] != const:1:4` | no |
| 4 | 3 | 5 | `register:16:4 == const:7:4` | no |
| 5 | 3 | 4 | `register:16:4 != const:7:4` | no |
| 6 | 5 | 6 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 11 | 4 bytes | write | 16 | no |

## Function scalar_guard_computed_actual_caller

Entry: `ram:0x847500`; graph revision: 5; operations: 16; values: 20.

### Independent source-model oracle

```c
void computed_actual_caller(Object *object, unsigned int selector) {
    if (object->tag == 1 && selector == 7) {
        object->payload = selector + 1;
        unsigned int selector_copy = selector;
        /* Low P-code extracts byte one, then zero-extends it back to the ABI width. */
        payload_relay(object, (unsigned int)(unsigned char)(selector_copy >> 8U));
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x847500 | 0 | INT_ADD | unique:0x847600:8 | register:0x8:8, const:0x8:8 |
| ram:0x847500 | 1 | LOAD | unique:0x847608:4 | const:0x1:8, unique:0x847600:8 |
| ram:0x847500 | 2 | INT_EQUAL | unique:0x847610:1 | unique:0x847608:4, const:0x1:4 |
| ram:0x847500 | 3 | CBRANCH | - | const:0x847502:8, unique:0x847610:1 |
| ram:0x847501 | 0 | RETURN | - | const:0x0:4 |
| ram:0x847502 | 0 | INT_EQUAL | unique:0x847618:1 | register:0x10:4, const:0x7:4 |
| ram:0x847502 | 1 | CBRANCH | - | const:0x847504:8, unique:0x847618:1 |
| ram:0x847503 | 0 | RETURN | - | const:0x0:4 |
| ram:0x847504 | 0 | INT_ADD | unique:0x847628:4 | register:0x10:4, const:0x1:4 |
| ram:0x847505 | 0 | INT_ADD | unique:0x847620:8 | register:0x8:8, const:0x10:8 |
| ram:0x847505 | 1 | STORE | - | const:0x1:8, unique:0x847620:8, unique:0x847628:4 |
| ram:0x847506 | 0 | COPY | unique:0x847634:4 | register:0x10:4 |
| ram:0x847507 | 0 | SUBPIECE | unique:0x847630:1 | unique:0x847634:4, const:0x1:4 |
| ram:0x847508 | 0 | INT_ZEXT | register:0x10:4 | unique:0x847630:1 |
| ram:0x847509 | 0 | CALL | - | const:0x847200:8 |
| ram:0x84750a | 0 | RETURN | - | const:0x0:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F4([function entry])
  B_F4_1["block 1"]
  B_F4_2["block 2"]
  B_F4_3["block 3"]
  B_F4_4["block 4"]
  B_F4_5["block 5"]
  B_F4_6["block 6"]
  ENTRY_F4 -->|entry e1| B_F4_1
  B_F4_1 -->|e2 / guarded| B_F4_3
  B_F4_1 -->|e3 / guarded| B_F4_2
  B_F4_3 -->|e4 / guarded| B_F4_5
  B_F4_3 -->|e5 / guarded| B_F4_4
  B_F4_5 -->|e6 / unconditional| B_F4_6
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:8680968:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8680968:4] != const:1:4` | no |
| 4 | 3 | 5 | `register:16:4 == const:7:4` | no |
| 5 | 3 | 4 | `register:16:4 != const:7:4` | no |
| 6 | 5 | 6 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 11 | 4 bytes | write | 16 | no |

## Function scalar_guard_affine_actual_caller

Entry: `ram:0x847600`; graph revision: 6; operations: 15; values: 19.

### Independent source-model oracle

```c
void affine_actual_caller(Object *object, unsigned int selector) {
    if (object->tag == 1 && selector == 6) {
        object->payload = selector + 1;
        /* The call-only relay forwards this full-width INT_ADD result to the reader. */
        payload_relay(object, selector + 1);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x847600 | 0 | INT_ADD | unique:0x847700:8 | register:0x8:8, const:0x8:8 |
| ram:0x847600 | 1 | LOAD | unique:0x847708:4 | const:0x1:8, unique:0x847700:8 |
| ram:0x847600 | 2 | INT_EQUAL | unique:0x847710:1 | unique:0x847708:4, const:0x1:4 |
| ram:0x847600 | 3 | CBRANCH | - | const:0x847602:8, unique:0x847710:1 |
| ram:0x847601 | 0 | RETURN | - | const:0x0:4 |
| ram:0x847602 | 0 | INT_EQUAL | unique:0x847718:1 | register:0x10:4, const:0x6:4 |
| ram:0x847602 | 1 | CBRANCH | - | const:0x847604:8, unique:0x847718:1 |
| ram:0x847603 | 0 | RETURN | - | const:0x0:4 |
| ram:0x847604 | 0 | INT_ADD | unique:0x847728:4 | register:0x10:4, const:0x1:4 |
| ram:0x847605 | 0 | INT_ADD | unique:0x847720:8 | register:0x8:8, const:0x10:8 |
| ram:0x847605 | 1 | STORE | - | const:0x1:8, unique:0x847720:8, unique:0x847728:4 |
| ram:0x847606 | 0 | COPY | unique:0x84773c:4 | register:0x10:4 |
| ram:0x847607 | 0 | INT_ADD | register:0x10:4 | unique:0x84773c:4, const:0x1:4 |
| ram:0x847608 | 0 | CALL | - | const:0x847200:8 |
| ram:0x847609 | 0 | RETURN | - | const:0x0:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F5([function entry])
  B_F5_1["block 1"]
  B_F5_2["block 2"]
  B_F5_3["block 3"]
  B_F5_4["block 4"]
  B_F5_5["block 5"]
  B_F5_6["block 6"]
  ENTRY_F5 -->|entry e1| B_F5_1
  B_F5_1 -->|e2 / guarded| B_F5_3
  B_F5_1 -->|e3 / guarded| B_F5_2
  B_F5_3 -->|e4 / guarded| B_F5_5
  B_F5_3 -->|e5 / guarded| B_F5_4
  B_F5_5 -->|e6 / unconditional| B_F5_6
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:8681224:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8681224:4] != const:1:4` | no |
| 4 | 3 | 5 | `register:16:4 == const:6:4` | no |
| 5 | 3 | 4 | `register:16:4 != const:6:4` | no |
| 6 | 5 | 6 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 11 | 4 bytes | write | 16 | no |

## Function scalar_guard_wrapping_affine_actual_caller

Entry: `ram:0x847700`; graph revision: 7; operations: 15; values: 20.

### Independent source-model oracle

```c
void wrapping_affine_actual_caller(Object *object, uint32_t selector) {
    if (object->tag == 1 && selector == UINT32_MAX) {
        object->payload = selector + 1;
        /* The 32-bit call actual wraps: UINT32_MAX + 8 == 7. */
        payload_relay(object, selector + 8);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x847700 | 0 | INT_ADD | unique:0x847800:8 | register:0x8:8, const:0x8:8 |
| ram:0x847700 | 1 | LOAD | unique:0x847808:4 | const:0x1:8, unique:0x847800:8 |
| ram:0x847700 | 2 | INT_EQUAL | unique:0x847810:1 | unique:0x847808:4, const:0x1:4 |
| ram:0x847700 | 3 | CBRANCH | - | const:0x847702:8, unique:0x847810:1 |
| ram:0x847701 | 0 | RETURN | - | const:0x0:4 |
| ram:0x847702 | 0 | INT_EQUAL | unique:0x847818:1 | register:0x10:4, const:0xffffffff:4 |
| ram:0x847702 | 1 | CBRANCH | - | const:0x847704:8, unique:0x847818:1 |
| ram:0x847703 | 0 | RETURN | - | const:0x0:4 |
| ram:0x847704 | 0 | INT_ADD | unique:0x847828:4 | register:0x10:4, const:0x1:4 |
| ram:0x847705 | 0 | INT_ADD | unique:0x847820:8 | register:0x8:8, const:0x10:8 |
| ram:0x847705 | 1 | STORE | - | const:0x1:8, unique:0x847820:8, unique:0x847828:4 |
| ram:0x847706 | 0 | COPY | unique:0x84783c:4 | register:0x10:4 |
| ram:0x847707 | 0 | INT_ADD | register:0x10:4 | unique:0x84783c:4, const:0x8:4 |
| ram:0x847708 | 0 | CALL | - | const:0x847200:8 |
| ram:0x847709 | 0 | RETURN | - | const:0x0:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F6([function entry])
  B_F6_1["block 1"]
  B_F6_2["block 2"]
  B_F6_3["block 3"]
  B_F6_4["block 4"]
  B_F6_5["block 5"]
  B_F6_6["block 6"]
  ENTRY_F6 -->|entry e1| B_F6_1
  B_F6_1 -->|e2 / guarded| B_F6_3
  B_F6_1 -->|e3 / guarded| B_F6_2
  B_F6_3 -->|e4 / guarded| B_F6_5
  B_F6_3 -->|e5 / guarded| B_F6_4
  B_F6_5 -->|e6 / unconditional| B_F6_6
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:8681480:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8681480:4] != const:1:4` | no |
| 4 | 3 | 5 | `register:16:4 == const:4294967295:4` | no |
| 5 | 3 | 4 | `register:16:4 != const:4294967295:4` | no |
| 6 | 5 | 6 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 11 | 4 bytes | write | 16 | no |

## Function scalar_guard_subtractive_affine_actual_caller

Entry: `ram:0x847800`; graph revision: 8; operations: 15; values: 19.

### Independent source-model oracle

```c
void subtractive_affine_actual_caller(Object *object, uint32_t selector) {
    if (object->tag == 1 && selector == 8) {
        object->payload = selector + 1;
        payload_relay(object, selector - 1);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x847800 | 0 | INT_ADD | unique:0x847900:8 | register:0x8:8, const:0x8:8 |
| ram:0x847800 | 1 | LOAD | unique:0x847908:4 | const:0x1:8, unique:0x847900:8 |
| ram:0x847800 | 2 | INT_EQUAL | unique:0x847910:1 | unique:0x847908:4, const:0x1:4 |
| ram:0x847800 | 3 | CBRANCH | - | const:0x847802:8, unique:0x847910:1 |
| ram:0x847801 | 0 | RETURN | - | const:0x0:4 |
| ram:0x847802 | 0 | INT_EQUAL | unique:0x847918:1 | register:0x10:4, const:0x8:4 |
| ram:0x847802 | 1 | CBRANCH | - | const:0x847804:8, unique:0x847918:1 |
| ram:0x847803 | 0 | RETURN | - | const:0x0:4 |
| ram:0x847804 | 0 | INT_ADD | unique:0x847928:4 | register:0x10:4, const:0x1:4 |
| ram:0x847805 | 0 | INT_ADD | unique:0x847920:8 | register:0x8:8, const:0x10:8 |
| ram:0x847805 | 1 | STORE | - | const:0x1:8, unique:0x847920:8, unique:0x847928:4 |
| ram:0x847806 | 0 | COPY | unique:0x84793c:4 | register:0x10:4 |
| ram:0x847807 | 0 | INT_SUB | register:0x10:4 | unique:0x84793c:4, const:0x1:4 |
| ram:0x847808 | 0 | CALL | - | const:0x847200:8 |
| ram:0x847809 | 0 | RETURN | - | const:0x0:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F7([function entry])
  B_F7_1["block 1"]
  B_F7_2["block 2"]
  B_F7_3["block 3"]
  B_F7_4["block 4"]
  B_F7_5["block 5"]
  B_F7_6["block 6"]
  ENTRY_F7 -->|entry e1| B_F7_1
  B_F7_1 -->|e2 / guarded| B_F7_3
  B_F7_1 -->|e3 / guarded| B_F7_2
  B_F7_3 -->|e4 / guarded| B_F7_5
  B_F7_3 -->|e5 / guarded| B_F7_4
  B_F7_5 -->|e6 / unconditional| B_F7_6
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:8681736:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8681736:4] != const:1:4` | no |
| 4 | 3 | 5 | `register:16:4 == const:8:4` | no |
| 5 | 3 | 4 | `register:16:4 != const:8:4` | no |
| 6 | 5 | 6 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 11 | 4 bytes | write | 16 | no |

## Function scalar_guard_reversed_affine_actual_caller

Entry: `ram:0x847900`; graph revision: 9; operations: 15; values: 19.

### Independent source-model oracle

```c
void reversed_affine_actual_caller(Object *object, uint32_t selector) {
    if (object->tag == 1 && selector == 0xfffffffau) {
        object->payload = selector + 1;
        /* This also evaluates to 7 modulo 2^32, but is outside x - constant support. */
        payload_relay(object, 1u - selector);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x847900 | 0 | INT_ADD | unique:0x847a00:8 | register:0x8:8, const:0x8:8 |
| ram:0x847900 | 1 | LOAD | unique:0x847a08:4 | const:0x1:8, unique:0x847a00:8 |
| ram:0x847900 | 2 | INT_EQUAL | unique:0x847a10:1 | unique:0x847a08:4, const:0x1:4 |
| ram:0x847900 | 3 | CBRANCH | - | const:0x847902:8, unique:0x847a10:1 |
| ram:0x847901 | 0 | RETURN | - | const:0x0:4 |
| ram:0x847902 | 0 | INT_EQUAL | unique:0x847a18:1 | register:0x10:4, const:0xfffffffa:4 |
| ram:0x847902 | 1 | CBRANCH | - | const:0x847904:8, unique:0x847a18:1 |
| ram:0x847903 | 0 | RETURN | - | const:0x0:4 |
| ram:0x847904 | 0 | INT_ADD | unique:0x847a28:4 | register:0x10:4, const:0x1:4 |
| ram:0x847905 | 0 | INT_ADD | unique:0x847a20:8 | register:0x8:8, const:0x10:8 |
| ram:0x847905 | 1 | STORE | - | const:0x1:8, unique:0x847a20:8, unique:0x847a28:4 |
| ram:0x847906 | 0 | COPY | unique:0x847a3c:4 | register:0x10:4 |
| ram:0x847907 | 0 | INT_SUB | register:0x10:4 | const:0x1:4, unique:0x847a3c:4 |
| ram:0x847908 | 0 | CALL | - | const:0x847200:8 |
| ram:0x847909 | 0 | RETURN | - | const:0x0:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F8([function entry])
  B_F8_1["block 1"]
  B_F8_2["block 2"]
  B_F8_3["block 3"]
  B_F8_4["block 4"]
  B_F8_5["block 5"]
  B_F8_6["block 6"]
  ENTRY_F8 -->|entry e1| B_F8_1
  B_F8_1 -->|e2 / guarded| B_F8_3
  B_F8_1 -->|e3 / guarded| B_F8_2
  B_F8_3 -->|e4 / guarded| B_F8_5
  B_F8_3 -->|e5 / guarded| B_F8_4
  B_F8_5 -->|e6 / unconditional| B_F8_6
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:8681992:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8681992:4] != const:1:4` | no |
| 4 | 3 | 5 | `register:16:4 == const:4294967290:4` | no |
| 5 | 3 | 4 | `register:16:4 != const:4294967290:4` | no |
| 6 | 5 | 6 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 11 | 4 bytes | write | 16 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O20 (F0/V7), O31 (F0/V18) |
| 1 | O54 (F1/V7), O62 (F1/V15) |
| 2 | O87 (F2/V7), O94 (F2/V14) |
| 3 | O120 (F3/V7), O128 (F3/V15) |
| 4 | O182 (F5/V7), O191 (F5/V16) |
| 5 | O221 (F7/V7), O229 (F7/V15) |
| 6 | O256 (F8/V7), O264 (F8/V15) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O18, O27 | `integer.constant.quantity_update.v1` |
| 1 | O20, O31 | `copy.same-width.bits.v1` |
| 2 | O52, O54, O55, O62 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 3 | O85, O87, O94 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 4 | O118, O120, O128 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 5 | O180, O182, O191 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 6 | O219, O221, O222, O229 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 7 | O254, O256, O257, O264 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G0 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(value:v2[unique:8680712:4] == const:1:4 && register:16:4 == const:7:4)` | may | prior row #16 / original machine field #8 / source guard context C8 `true` via call O13 / actual O8 / delta 0 |
| G0 | 16 | 4 bytes | whole access |  | read | integer (32 bits, may, C72: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4))<br/>integer (32 bits, may, C73: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))<br/>integer (32 bits, may, C77: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4))<br/>integer (32 bits, may, C78: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)) | `((value:v2[unique:8680712:4] == const:1:4 && register:16:4 == const:7:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | prior row #17 / original machine field #9 / source guard context C75 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` via call O13 / actual O8 / delta 0 |
| G0 | 16 | 4 bytes | whole access |  | write | integer (32 bits, must) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(value:v2[unique:8681224:4] == const:1:4 && register:16:4 == const:6:4)` | may | prior row #16 / original machine field #8 / source guard context C8 `true` via call O14 / actual O9 / delta 0 |
| G1 | 16 | 4 bytes | whole access |  | read | integer (32 bits, may, C72: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4))<br/>integer (32 bits, may, C73: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))<br/>integer (32 bits, may, C77: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4))<br/>integer (32 bits, may, C78: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)) | `((value:v2[unique:8681224:4] == const:1:4 && register:16:4 == const:6:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | prior row #17 / original machine field #9 / source guard context C75 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` via call O14 / actual O9 / delta 0 |
| G1 | 16 | 4 bytes | whole access |  | write | integer (32 bits, must) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | must | machine observation |
| G2 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G2 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(value:v2[unique:8680456:4] == const:1:4 && register:16:4 == const:7:4)` | may | prior row #16 / original machine field #8 / source guard context C8 `true` via call O13 / actual O8 / delta 0 |
| G2 | 16 | 4 bytes | whole access |  | read | integer (32 bits, may, C72: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4))<br/>integer (32 bits, may, C73: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))<br/>integer (32 bits, may, C77: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4))<br/>integer (32 bits, may, C78: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)) | `((value:v2[unique:8680456:4] == const:1:4 && register:16:4 == const:7:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | prior row #17 / original machine field #9 / source guard context C75 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` via call O13 / actual O8 / delta 0 |
| G2 | 16 | 4 bytes | whole access |  | write | integer (32 bits, must) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | machine observation |
| G3 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G3 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(value:v2[unique:8681992:4] == const:1:4 && register:16:4 == const:4294967290:4)` | may | prior row #16 / original machine field #8 / source guard context C8 `true` via call O14 / actual O9 / delta 0 |
| G3 | 16 | 4 bytes | whole access |  | read | integer (32 bits, may, C72: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4))<br/>integer (32 bits, may, C73: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))<br/>integer (32 bits, may, C77: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4))<br/>integer (32 bits, may, C78: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)) | `((value:v2[unique:8681992:4] == const:1:4 && register:16:4 == const:4294967290:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | prior row #17 / original machine field #9 / source guard context C75 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` via call O14 / actual O9 / delta 0 |
| G3 | 16 | 4 bytes | whole access |  | write | integer (32 bits, must) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | must | machine observation |
| G4 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G4 | 16 | 4 bytes | whole access |  | read | integer (32 bits, may, C72: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4))<br/>integer (32 bits, may, C73: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))<br/>integer (32 bits, may, C77: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4))<br/>integer (32 bits, may, C78: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | machine observation |
| G5 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(value:v2[unique:8680968:4] == const:1:4 && register:16:4 == const:7:4)` | may | prior row #16 / original machine field #8 / source guard context C8 `true` via call O15 / actual O10 / delta 0 |
| G5 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G5 | 16 | 4 bytes | whole access |  | read | integer (32 bits, may, C72: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4))<br/>integer (32 bits, may, C73: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))<br/>integer (32 bits, may, C77: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4))<br/>integer (32 bits, may, C78: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)) | `((value:v2[unique:8680968:4] == const:1:4 && register:16:4 == const:7:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | prior row #17 / original machine field #9 / source guard context C75 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` via call O15 / actual O10 / delta 0 |
| G5 | 16 | 4 bytes | whole access |  | write | integer (32 bits, must) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | machine observation |
| G6 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(value:v2[unique:8681480:4] == const:1:4 && register:16:4 == const:4294967295:4)` | may | prior row #16 / original machine field #8 / source guard context C8 `true` via call O14 / actual O9 / delta 0 |
| G6 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G6 | 16 | 4 bytes | whole access |  | read | integer (32 bits, may, C72: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4))<br/>integer (32 bits, may, C73: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))<br/>integer (32 bits, may, C77: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4))<br/>integer (32 bits, may, C78: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)) | `((value:v2[unique:8681480:4] == const:1:4 && register:16:4 == const:4294967295:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | prior row #17 / original machine field #9 / source guard context C75 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` via call O14 / actual O9 / delta 0 |
| G6 | 16 | 4 bytes | whole access |  | write | integer (32 bits, must) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | must | machine observation |
| G7 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(value:v2[unique:8681736:4] == const:1:4 && register:16:4 == const:8:4)` | may | prior row #16 / original machine field #8 / source guard context C8 `true` via call O14 / actual O9 / delta 0 |
| G7 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G7 | 16 | 4 bytes | whole access |  | read | integer (32 bits, may, C72: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4))<br/>integer (32 bits, may, C73: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))<br/>integer (32 bits, may, C77: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4))<br/>integer (32 bits, may, C78: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)) | `((value:v2[unique:8681736:4] == const:1:4 && register:16:4 == const:8:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | prior row #17 / original machine field #9 / source guard context C75 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` via call O14 / actual O9 / delta 0 |
| G7 | 16 | 4 bytes | whole access |  | write | integer (32 bits, must) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | must | machine observation |
| G24 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | may | prior row #8 / original machine field #8 / source guard context C8 `true` via call O1 / actual O9223372036854776077 / delta 0 |
| G24 | 16 | 4 bytes | whole access |  | read | integer (32 bits, may, C72: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4))<br/>integer (32 bits, may, C73: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))<br/>integer (32 bits, may, C77: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4))<br/>integer (32 bits, may, C78: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | may | prior row #9 / original machine field #9 / source guard context C75 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` via call O1 / actual O9223372036854776077 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G1, G2, G3, G5, G6, G7 | 2 | yes | +0x8/4B / R / integer<br>+0x10/4B / RW / integer | F0, F1, F2, F3, F4, F5, F6, F7, F10, F11, F12, F13, F14, F15, F18, F19, F20, F21, F22, F23, F24, F25, F26, F27, F28, F29, F30, F31 |
| S1 | G4, G24 | 2 | yes | +0x8/4B / R / integer<br>+0x10/4B / R / integer | F8, F9, F16, F17 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (scalar_guard_changed_actual_caller / op2)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (scalar_guard_changed_actual_caller / op2)` |
| `O14 (scalar_guard_changed_actual_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (scalar_guard_changed_actual_caller / op2)` |
| `O14 (scalar_guard_changed_actual_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (scalar_guard_changed_actual_caller / op2)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O10 (scalar_guard_changed_actual_caller / op11)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O10 (scalar_guard_changed_actual_caller / op11)` |
| `O19 (scalar_guard_changed_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O10 (scalar_guard_changed_actual_caller / op11)` |
| `O19 (scalar_guard_changed_actual_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O10 (scalar_guard_changed_actual_caller / op11)` |
| `O56 (scalar_guard_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O34 (scalar_guard_affine_actual_caller / op2)` |
| `O56 (scalar_guard_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O34 (scalar_guard_affine_actual_caller / op2)` |
| `O48 (scalar_guard_affine_actual_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O34 (scalar_guard_affine_actual_caller / op2)` |
| `O48 (scalar_guard_affine_actual_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O34 (scalar_guard_affine_actual_caller / op2)` |
| `O56 (scalar_guard_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | `O43 (scalar_guard_affine_actual_caller / op11)` |
| `O56 (scalar_guard_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | `O43 (scalar_guard_affine_actual_caller / op11)` |
| `O53 (scalar_guard_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | `O43 (scalar_guard_affine_actual_caller / op11)` |
| `O53 (scalar_guard_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | `O43 (scalar_guard_affine_actual_caller / op11)` |
| `O88 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O68 (scalar_guard_matching_caller / op2)` |
| `O88 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O68 (scalar_guard_matching_caller / op2)` |
| `O81 (scalar_guard_matching_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O68 (scalar_guard_matching_caller / op2)` |
| `O81 (scalar_guard_matching_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O68 (scalar_guard_matching_caller / op2)` |
| `O88 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O77 (scalar_guard_matching_caller / op11)` |
| `O88 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O77 (scalar_guard_matching_caller / op11)` |
| `O86 (scalar_guard_matching_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O77 (scalar_guard_matching_caller / op11)` |
| `O86 (scalar_guard_matching_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O77 (scalar_guard_matching_caller / op11)` |
| `O122 (scalar_guard_reversed_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C6 / `true` | `O100 (scalar_guard_reversed_affine_actual_caller / op2)` |
| `O122 (scalar_guard_reversed_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C6 / `true` | `O100 (scalar_guard_reversed_affine_actual_caller / op2)` |
| `O114 (scalar_guard_reversed_affine_actual_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C6 / `true` | `O100 (scalar_guard_reversed_affine_actual_caller / op2)` |
| `O114 (scalar_guard_reversed_affine_actual_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C6 / `true` | `O100 (scalar_guard_reversed_affine_actual_caller / op2)` |
| `O122 (scalar_guard_reversed_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | `O109 (scalar_guard_reversed_affine_actual_caller / op11)` |
| `O122 (scalar_guard_reversed_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | `O109 (scalar_guard_reversed_affine_actual_caller / op11)` |
| `O119 (scalar_guard_reversed_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | `O109 (scalar_guard_reversed_affine_actual_caller / op11)` |
| `O119 (scalar_guard_reversed_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | `O109 (scalar_guard_reversed_affine_actual_caller / op11)` |
| `O150 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C8 / `true` | `O134 (scalar_guarded_payload_reader / op2)` |
| `O150 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C8 / `true` | `O134 (scalar_guarded_payload_reader / op2)` |
| `O144 (scalar_guarded_payload_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C8 / `true` | `O134 (scalar_guarded_payload_reader / op2)` |
| `O144 (scalar_guarded_payload_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C8 / `true` | `O134 (scalar_guarded_payload_reader / op2)` |
| `O150 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C9 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O142 (scalar_guarded_payload_reader / op10)` |
| `O150 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C9 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O142 (scalar_guarded_payload_reader / op10)` |
| `O148 (scalar_guarded_payload_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C9 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O142 (scalar_guarded_payload_reader / op10)` |
| `O148 (scalar_guarded_payload_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C9 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O142 (scalar_guarded_payload_reader / op10)` |
| `O185 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C10 / `true` | `O161 (scalar_guard_computed_actual_caller / op2)` |
| `O185 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C10 / `true` | `O161 (scalar_guard_computed_actual_caller / op2)` |
| `O176 (scalar_guard_computed_actual_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C10 / `true` | `O161 (scalar_guard_computed_actual_caller / op2)` |
| `O176 (scalar_guard_computed_actual_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C10 / `true` | `O161 (scalar_guard_computed_actual_caller / op2)` |
| `O185 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C11 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O170 (scalar_guard_computed_actual_caller / op11)` |
| `O185 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C11 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O170 (scalar_guard_computed_actual_caller / op11)` |
| `O181 (scalar_guard_computed_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C11 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O170 (scalar_guard_computed_actual_caller / op11)` |
| `O181 (scalar_guard_computed_actual_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C11 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O170 (scalar_guard_computed_actual_caller / op11)` |
| `O223 (scalar_guard_wrapping_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C12 / `true` | `O201 (scalar_guard_wrapping_affine_actual_caller / op2)` |
| `O223 (scalar_guard_wrapping_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C12 / `true` | `O201 (scalar_guard_wrapping_affine_actual_caller / op2)` |
| `O215 (scalar_guard_wrapping_affine_actual_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C12 / `true` | `O201 (scalar_guard_wrapping_affine_actual_caller / op2)` |
| `O215 (scalar_guard_wrapping_affine_actual_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C12 / `true` | `O201 (scalar_guard_wrapping_affine_actual_caller / op2)` |
| `O223 (scalar_guard_wrapping_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | `O210 (scalar_guard_wrapping_affine_actual_caller / op11)` |
| `O223 (scalar_guard_wrapping_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | `O210 (scalar_guard_wrapping_affine_actual_caller / op11)` |
| `O220 (scalar_guard_wrapping_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | `O210 (scalar_guard_wrapping_affine_actual_caller / op11)` |
| `O220 (scalar_guard_wrapping_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | `O210 (scalar_guard_wrapping_affine_actual_caller / op11)` |
| `O258 (scalar_guard_subtractive_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C14 / `true` | `O236 (scalar_guard_subtractive_affine_actual_caller / op2)` |
| `O258 (scalar_guard_subtractive_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C14 / `true` | `O236 (scalar_guard_subtractive_affine_actual_caller / op2)` |
| `O250 (scalar_guard_subtractive_affine_actual_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C14 / `true` | `O236 (scalar_guard_subtractive_affine_actual_caller / op2)` |
| `O250 (scalar_guard_subtractive_affine_actual_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C14 / `true` | `O236 (scalar_guard_subtractive_affine_actual_caller / op2)` |
| `O258 (scalar_guard_subtractive_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C15 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | `O245 (scalar_guard_subtractive_affine_actual_caller / op11)` |
| `O258 (scalar_guard_subtractive_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C15 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | `O245 (scalar_guard_subtractive_affine_actual_caller / op11)` |
| `O255 (scalar_guard_subtractive_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C15 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | `O245 (scalar_guard_subtractive_affine_actual_caller / op11)` |
| `O255 (scalar_guard_subtractive_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C15 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | `O245 (scalar_guard_subtractive_affine_actual_caller / op11)` |
| `O16 (scalar_guard_changed_actual_caller / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O2 (scalar_guard_changed_actual_caller / op3)` |
| `O15 (scalar_guard_changed_actual_caller / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O2 (scalar_guard_changed_actual_caller / op3)` |
| `O16 (scalar_guard_changed_actual_caller / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O3 (scalar_guard_changed_actual_caller / op4)` |
| `O17 (scalar_guard_changed_actual_caller / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O5 (scalar_guard_changed_actual_caller / op6)` |
| `O27 (scalar_guard_changed_actual_caller / V14)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O5 (scalar_guard_changed_actual_caller / op6)` |
| `O17 (scalar_guard_changed_actual_caller / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O6 (scalar_guard_changed_actual_caller / op7)` |
| `O18 (scalar_guard_changed_actual_caller / V5)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O8 (scalar_guard_changed_actual_caller / op9)` |
| `O27 (scalar_guard_changed_actual_caller / V14)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O8 (scalar_guard_changed_actual_caller / op9)` |
| `O50 (scalar_guard_affine_actual_caller / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O35 (scalar_guard_affine_actual_caller / op3)` |
| `O49 (scalar_guard_affine_actual_caller / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O35 (scalar_guard_affine_actual_caller / op3)` |
| `O50 (scalar_guard_affine_actual_caller / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O36 (scalar_guard_affine_actual_caller / op4)` |
| `O51 (scalar_guard_affine_actual_caller / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O38 (scalar_guard_affine_actual_caller / op6)` |
| `O62 (scalar_guard_affine_actual_caller / V15)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O38 (scalar_guard_affine_actual_caller / op6)` |
| `O51 (scalar_guard_affine_actual_caller / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O39 (scalar_guard_affine_actual_caller / op7)` |
| `O52 (scalar_guard_affine_actual_caller / V5)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O41 (scalar_guard_affine_actual_caller / op9)` |
| `O62 (scalar_guard_affine_actual_caller / V15)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O41 (scalar_guard_affine_actual_caller / op9)` |
| `O55 (scalar_guard_affine_actual_caller / V8)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O45 (scalar_guard_affine_actual_caller / op13)` |
| `O54 (scalar_guard_affine_actual_caller / V7)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O45 (scalar_guard_affine_actual_caller / op13)` |
| `O83 (scalar_guard_matching_caller / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O69 (scalar_guard_matching_caller / op3)` |
| `O82 (scalar_guard_matching_caller / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O69 (scalar_guard_matching_caller / op3)` |
| `O83 (scalar_guard_matching_caller / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O70 (scalar_guard_matching_caller / op4)` |
| `O84 (scalar_guard_matching_caller / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O72 (scalar_guard_matching_caller / op6)` |
| `O94 (scalar_guard_matching_caller / V14)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O72 (scalar_guard_matching_caller / op6)` |
| `O84 (scalar_guard_matching_caller / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O73 (scalar_guard_matching_caller / op7)` |
| `O85 (scalar_guard_matching_caller / V5)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O75 (scalar_guard_matching_caller / op9)` |
| `O94 (scalar_guard_matching_caller / V14)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O75 (scalar_guard_matching_caller / op9)` |
| `O116 (scalar_guard_reversed_affine_actual_caller / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O101 (scalar_guard_reversed_affine_actual_caller / op3)` |
| `O115 (scalar_guard_reversed_affine_actual_caller / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O101 (scalar_guard_reversed_affine_actual_caller / op3)` |
| `O116 (scalar_guard_reversed_affine_actual_caller / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O102 (scalar_guard_reversed_affine_actual_caller / op4)` |
| `O117 (scalar_guard_reversed_affine_actual_caller / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O104 (scalar_guard_reversed_affine_actual_caller / op6)` |
| `O128 (scalar_guard_reversed_affine_actual_caller / V15)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O104 (scalar_guard_reversed_affine_actual_caller / op6)` |
| `O117 (scalar_guard_reversed_affine_actual_caller / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O105 (scalar_guard_reversed_affine_actual_caller / op7)` |
| `O118 (scalar_guard_reversed_affine_actual_caller / V5)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O107 (scalar_guard_reversed_affine_actual_caller / op9)` |
| `O128 (scalar_guard_reversed_affine_actual_caller / V15)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O107 (scalar_guard_reversed_affine_actual_caller / op9)` |
| `O121 (scalar_guard_reversed_affine_actual_caller / V8)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O111 (scalar_guard_reversed_affine_actual_caller / op13)` |
| `O120 (scalar_guard_reversed_affine_actual_caller / V7)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O111 (scalar_guard_reversed_affine_actual_caller / op13)` |
| `O146 (scalar_guarded_payload_reader / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O135 (scalar_guarded_payload_reader / op3)` |
| `O145 (scalar_guarded_payload_reader / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O135 (scalar_guarded_payload_reader / op3)` |
| `O146 (scalar_guarded_payload_reader / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O136 (scalar_guarded_payload_reader / op4)` |
| `O147 (scalar_guarded_payload_reader / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O138 (scalar_guarded_payload_reader / op6)` |
| `O156 (scalar_guarded_payload_reader / V13)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O138 (scalar_guarded_payload_reader / op6)` |
| `O147 (scalar_guarded_payload_reader / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O139 (scalar_guarded_payload_reader / op7)` |
| `O178 (scalar_guard_computed_actual_caller / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O162 (scalar_guard_computed_actual_caller / op3)` |
| `O177 (scalar_guard_computed_actual_caller / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O162 (scalar_guard_computed_actual_caller / op3)` |
| `O178 (scalar_guard_computed_actual_caller / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O163 (scalar_guard_computed_actual_caller / op4)` |
| `O179 (scalar_guard_computed_actual_caller / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O165 (scalar_guard_computed_actual_caller / op6)` |
| `O191 (scalar_guard_computed_actual_caller / V16)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O165 (scalar_guard_computed_actual_caller / op6)` |
| `O179 (scalar_guard_computed_actual_caller / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O166 (scalar_guard_computed_actual_caller / op7)` |
| `O180 (scalar_guard_computed_actual_caller / V5)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O168 (scalar_guard_computed_actual_caller / op9)` |
| `O191 (scalar_guard_computed_actual_caller / V16)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O168 (scalar_guard_computed_actual_caller / op9)` |
| `O184 (scalar_guard_computed_actual_caller / V9)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O173 (scalar_guard_computed_actual_caller / op14)` |
| `O183 (scalar_guard_computed_actual_caller / V8)` | integer | 8 bits | whole value | upper requirement | none | must | - | `O173 (scalar_guard_computed_actual_caller / op14)` |
| `O217 (scalar_guard_wrapping_affine_actual_caller / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O202 (scalar_guard_wrapping_affine_actual_caller / op3)` |
| `O216 (scalar_guard_wrapping_affine_actual_caller / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O202 (scalar_guard_wrapping_affine_actual_caller / op3)` |
| `O217 (scalar_guard_wrapping_affine_actual_caller / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O203 (scalar_guard_wrapping_affine_actual_caller / op4)` |
| `O218 (scalar_guard_wrapping_affine_actual_caller / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O205 (scalar_guard_wrapping_affine_actual_caller / op6)` |
| `O229 (scalar_guard_wrapping_affine_actual_caller / V15)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O205 (scalar_guard_wrapping_affine_actual_caller / op6)` |
| `O218 (scalar_guard_wrapping_affine_actual_caller / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O206 (scalar_guard_wrapping_affine_actual_caller / op7)` |
| `O219 (scalar_guard_wrapping_affine_actual_caller / V5)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O208 (scalar_guard_wrapping_affine_actual_caller / op9)` |
| `O229 (scalar_guard_wrapping_affine_actual_caller / V15)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O208 (scalar_guard_wrapping_affine_actual_caller / op9)` |
| `O222 (scalar_guard_wrapping_affine_actual_caller / V8)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O212 (scalar_guard_wrapping_affine_actual_caller / op13)` |
| `O221 (scalar_guard_wrapping_affine_actual_caller / V7)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O212 (scalar_guard_wrapping_affine_actual_caller / op13)` |
| `O252 (scalar_guard_subtractive_affine_actual_caller / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O237 (scalar_guard_subtractive_affine_actual_caller / op3)` |
| `O251 (scalar_guard_subtractive_affine_actual_caller / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O237 (scalar_guard_subtractive_affine_actual_caller / op3)` |
| `O252 (scalar_guard_subtractive_affine_actual_caller / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O238 (scalar_guard_subtractive_affine_actual_caller / op4)` |
| `O253 (scalar_guard_subtractive_affine_actual_caller / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O240 (scalar_guard_subtractive_affine_actual_caller / op6)` |
| `O264 (scalar_guard_subtractive_affine_actual_caller / V15)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O240 (scalar_guard_subtractive_affine_actual_caller / op6)` |
| `O253 (scalar_guard_subtractive_affine_actual_caller / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O241 (scalar_guard_subtractive_affine_actual_caller / op7)` |
| `O254 (scalar_guard_subtractive_affine_actual_caller / V5)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O243 (scalar_guard_subtractive_affine_actual_caller / op9)` |
| `O264 (scalar_guard_subtractive_affine_actual_caller / V15)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O243 (scalar_guard_subtractive_affine_actual_caller / op9)` |
| `O257 (scalar_guard_subtractive_affine_actual_caller / V8)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O247 (scalar_guard_subtractive_affine_actual_caller / op13)` |
| `O256 (scalar_guard_subtractive_affine_actual_caller / V7)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O247 (scalar_guard_subtractive_affine_actual_caller / op13)` |
| `O14 (scalar_guard_changed_actual_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (scalar_guard_changed_actual_caller / op2)` |
| `O19 (scalar_guard_changed_actual_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O10 (scalar_guard_changed_actual_caller / op11)` |
| `O32 (scalar_guard_changed_actual_caller / V19)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O12 (scalar_guard_changed_actual_caller / op13)` |
| `O48 (scalar_guard_affine_actual_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O34 (scalar_guard_affine_actual_caller / op2)` |
| `O53 (scalar_guard_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | `O43 (scalar_guard_affine_actual_caller / op11)` |
| `O66 (scalar_guard_affine_actual_caller / V19)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O46 (scalar_guard_affine_actual_caller / op14)` |
| `O81 (scalar_guard_matching_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O68 (scalar_guard_matching_caller / op2)` |
| `O86 (scalar_guard_matching_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O77 (scalar_guard_matching_caller / op11)` |
| `O98 (scalar_guard_matching_caller / V18)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O79 (scalar_guard_matching_caller / op13)` |
| `O114 (scalar_guard_reversed_affine_actual_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C6 / `true` | `O100 (scalar_guard_reversed_affine_actual_caller / op2)` |
| `O119 (scalar_guard_reversed_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | `O109 (scalar_guard_reversed_affine_actual_caller / op11)` |
| `O132 (scalar_guard_reversed_affine_actual_caller / V19)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O112 (scalar_guard_reversed_affine_actual_caller / op14)` |
| `O144 (scalar_guarded_payload_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C8 / `true` | `O134 (scalar_guarded_payload_reader / op2)` |
| `O148 (scalar_guarded_payload_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C9 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O142 (scalar_guarded_payload_reader / op10)` |
| `O176 (scalar_guard_computed_actual_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C10 / `true` | `O161 (scalar_guard_computed_actual_caller / op2)` |
| `O181 (scalar_guard_computed_actual_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C11 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O170 (scalar_guard_computed_actual_caller / op11)` |
| `O195 (scalar_guard_computed_actual_caller / V20)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O174 (scalar_guard_computed_actual_caller / op15)` |
| `O198 (scalar_guarded_payload_relay / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O196 (scalar_guarded_payload_relay / op1)` |
| `O215 (scalar_guard_wrapping_affine_actual_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C12 / `true` | `O201 (scalar_guard_wrapping_affine_actual_caller / op2)` |
| `O220 (scalar_guard_wrapping_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C13 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | `O210 (scalar_guard_wrapping_affine_actual_caller / op11)` |
| `O234 (scalar_guard_wrapping_affine_actual_caller / V20)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O213 (scalar_guard_wrapping_affine_actual_caller / op14)` |
| `O250 (scalar_guard_subtractive_affine_actual_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C14 / `true` | `O236 (scalar_guard_subtractive_affine_actual_caller / op2)` |
| `O255 (scalar_guard_subtractive_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C15 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | `O245 (scalar_guard_subtractive_affine_actual_caller / op11)` |
| `O268 (scalar_guard_subtractive_affine_actual_caller / V19)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O248 (scalar_guard_subtractive_affine_actual_caller / op14)` |
| `O269 (scalar_guarded_payload_relay / V9223372036854776077)` | data pointer | 64 bits | whole value | lower alternative | none | may | C16 / `callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O12 (scalar_guard_changed_actual_caller / op13)` |
| `O269 (scalar_guarded_payload_relay / V9223372036854776077)` | data pointer | 64 bits | whole value | lower alternative | none | may | C18 / `callsite(psm-function-sha256-v1-28c6f30133274d49a21e5dd97d3d08fb3420e1851bf9788f331baf65220447e6,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:6:4))` | `O46 (scalar_guard_affine_actual_caller / op14)` |
| `O269 (scalar_guarded_payload_relay / V9223372036854776077)` | data pointer | 64 bits | whole value | lower alternative | none | may | C20 / `callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O79 (scalar_guard_matching_caller / op13)` |
| `O269 (scalar_guarded_payload_relay / V9223372036854776077)` | data pointer | 64 bits | whole value | lower alternative | none | may | C22 / `callsite(psm-function-sha256-v1-716bfa341843af2343ea872def20913b80a8ca848e5e599587e08edc1c758296,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967290:4))` | `O112 (scalar_guard_reversed_affine_actual_caller / op14)` |
| `O269 (scalar_guarded_payload_relay / V9223372036854776077)` | data pointer | 64 bits | whole value | upper requirement | none | may | C26 / `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` | `O196 (scalar_guarded_payload_relay / op1)` |
| `O269 (scalar_guarded_payload_relay / V9223372036854776077)` | data pointer | 64 bits | whole value | lower alternative | none | may | C24 / `callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O174 (scalar_guard_computed_actual_caller / op15)` |
| `O269 (scalar_guarded_payload_relay / V9223372036854776077)` | data pointer | 64 bits | whole value | lower alternative | none | may | C27 / `callsite(psm-function-sha256-v1-cb711a451552a6305b82b290d4b1c0297e165ed8c31d9d336ea83ceffe23ad66,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967295:4))` | `O213 (scalar_guard_wrapping_affine_actual_caller / op14)` |
| `O269 (scalar_guarded_payload_relay / V9223372036854776077)` | data pointer | 64 bits | whole value | lower alternative | none | may | C29 / `callsite(psm-function-sha256-v1-fedf6ffcd60701cb88984a5fa6ece0cbfc09b80c9b8d476895a38b852d3e2e5b,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:8:4))` | `O248 (scalar_guard_subtractive_affine_actual_caller / op14)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (scalar_guard_changed_actual_caller / op2)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O10 (scalar_guard_changed_actual_caller / op11)` |
| `O56 (scalar_guard_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O34 (scalar_guard_affine_actual_caller / op2)` |
| `O56 (scalar_guard_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | `O43 (scalar_guard_affine_actual_caller / op11)` |
| `O88 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O68 (scalar_guard_matching_caller / op2)` |
| `O88 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O77 (scalar_guard_matching_caller / op11)` |
| `O122 (scalar_guard_reversed_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C6 / `true` | `O100 (scalar_guard_reversed_affine_actual_caller / op2)` |
| `O122 (scalar_guard_reversed_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | `O109 (scalar_guard_reversed_affine_actual_caller / op11)` |
| `O150 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C8 / `true` | `O134 (scalar_guarded_payload_reader / op2)` |
| `O150 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C9 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O142 (scalar_guarded_payload_reader / op10)` |
| `O185 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C10 / `true` | `O161 (scalar_guard_computed_actual_caller / op2)` |
| `O185 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C11 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O170 (scalar_guard_computed_actual_caller / op11)` |
| `O223 (scalar_guard_wrapping_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C12 / `true` | `O201 (scalar_guard_wrapping_affine_actual_caller / op2)` |
| `O223 (scalar_guard_wrapping_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C13 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | `O210 (scalar_guard_wrapping_affine_actual_caller / op11)` |
| `O258 (scalar_guard_subtractive_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C14 / `true` | `O236 (scalar_guard_subtractive_affine_actual_caller / op2)` |
| `O258 (scalar_guard_subtractive_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C15 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | `O245 (scalar_guard_subtractive_affine_actual_caller / op11)` |
| `O150 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C26 / `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` | `O196 (scalar_guarded_payload_relay / op1)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C16 / `callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O12 (scalar_guard_changed_actual_caller / op13)` |
| `O56 (scalar_guard_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C18 / `callsite(psm-function-sha256-v1-28c6f30133274d49a21e5dd97d3d08fb3420e1851bf9788f331baf65220447e6,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:6:4))` | `O46 (scalar_guard_affine_actual_caller / op14)` |
| `O88 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C20 / `callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O79 (scalar_guard_matching_caller / op13)` |
| `O122 (scalar_guard_reversed_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C22 / `callsite(psm-function-sha256-v1-716bfa341843af2343ea872def20913b80a8ca848e5e599587e08edc1c758296,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967290:4))` | `O112 (scalar_guard_reversed_affine_actual_caller / op14)` |
| `O185 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | none | may | C24 / `callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O174 (scalar_guard_computed_actual_caller / op15)` |
| `O223 (scalar_guard_wrapping_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C27 / `callsite(psm-function-sha256-v1-cb711a451552a6305b82b290d4b1c0297e165ed8c31d9d336ea83ceffe23ad66,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967295:4))` | `O213 (scalar_guard_wrapping_affine_actual_caller / op14)` |
| `O258 (scalar_guard_subtractive_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C29 / `callsite(psm-function-sha256-v1-fedf6ffcd60701cb88984a5fa6ece0cbfc09b80c9b8d476895a38b852d3e2e5b,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:8:4))` | `O248 (scalar_guard_subtractive_affine_actual_caller / op14)` |
| `O269 (scalar_guarded_payload_relay / V9223372036854776077)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C26 / `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` | `O196 (scalar_guarded_payload_relay / op1)` |
| `O144 (scalar_guarded_payload_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C8 / `true` | `O134 (scalar_guarded_payload_reader / op2)` |
| `O148 (scalar_guarded_payload_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C9 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O142 (scalar_guarded_payload_reader / op10)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C16 / `callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O12 (scalar_guard_changed_actual_caller / op13)` |
| `O56 (scalar_guard_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C18 / `callsite(psm-function-sha256-v1-28c6f30133274d49a21e5dd97d3d08fb3420e1851bf9788f331baf65220447e6,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:6:4))` | `O46 (scalar_guard_affine_actual_caller / op14)` |
| `O88 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C20 / `callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O79 (scalar_guard_matching_caller / op13)` |
| `O122 (scalar_guard_reversed_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C22 / `callsite(psm-function-sha256-v1-716bfa341843af2343ea872def20913b80a8ca848e5e599587e08edc1c758296,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967290:4))` | `O112 (scalar_guard_reversed_affine_actual_caller / op14)` |
| `O185 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C24 / `callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O174 (scalar_guard_computed_actual_caller / op15)` |
| `O223 (scalar_guard_wrapping_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C27 / `callsite(psm-function-sha256-v1-cb711a451552a6305b82b290d4b1c0297e165ed8c31d9d336ea83ceffe23ad66,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967295:4))` | `O213 (scalar_guard_wrapping_affine_actual_caller / op14)` |
| `O258 (scalar_guard_subtractive_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C29 / `callsite(psm-function-sha256-v1-fedf6ffcd60701cb88984a5fa6ece0cbfc09b80c9b8d476895a38b852d3e2e5b,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:8:4))` | `O248 (scalar_guard_subtractive_affine_actual_caller / op14)` |
| `O14 (scalar_guard_changed_actual_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O0 (scalar_guard_changed_actual_caller / op1)` |
| `O14 (scalar_guard_changed_actual_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C16 / `callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O0 (scalar_guard_changed_actual_caller / op1)` |
| `O19 (scalar_guard_changed_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C33 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O9 (scalar_guard_changed_actual_caller / op10)` |
| `O19 (scalar_guard_changed_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C34 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O9 (scalar_guard_changed_actual_caller / op10)` |
| `O19 (scalar_guard_changed_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C35 / `(callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | `O9 (scalar_guard_changed_actual_caller / op10)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C33 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O9 (scalar_guard_changed_actual_caller / op10)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C34 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O9 (scalar_guard_changed_actual_caller / op10)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C35 / `(callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | `O9 (scalar_guard_changed_actual_caller / op10)` |
| `O48 (scalar_guard_affine_actual_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | `O33 (scalar_guard_affine_actual_caller / op1)` |
| `O48 (scalar_guard_affine_actual_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C18 / `callsite(psm-function-sha256-v1-28c6f30133274d49a21e5dd97d3d08fb3420e1851bf9788f331baf65220447e6,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:6:4))` | `O33 (scalar_guard_affine_actual_caller / op1)` |
| `O53 (scalar_guard_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C38 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | `O42 (scalar_guard_affine_actual_caller / op10)` |
| `O53 (scalar_guard_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C39 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | `O42 (scalar_guard_affine_actual_caller / op10)` |
| `O53 (scalar_guard_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C40 / `(callsite(psm-function-sha256-v1-28c6f30133274d49a21e5dd97d3d08fb3420e1851bf9788f331baf65220447e6,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4))` | `O42 (scalar_guard_affine_actual_caller / op10)` |
| `O56 (scalar_guard_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C38 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | `O42 (scalar_guard_affine_actual_caller / op10)` |
| `O56 (scalar_guard_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C39 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | `O42 (scalar_guard_affine_actual_caller / op10)` |
| `O56 (scalar_guard_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C40 / `(callsite(psm-function-sha256-v1-28c6f30133274d49a21e5dd97d3d08fb3420e1851bf9788f331baf65220447e6,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4))` | `O42 (scalar_guard_affine_actual_caller / op10)` |
| `O81 (scalar_guard_matching_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O67 (scalar_guard_matching_caller / op1)` |
| `O81 (scalar_guard_matching_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C20 / `callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O67 (scalar_guard_matching_caller / op1)` |
| `O86 (scalar_guard_matching_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C43 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O76 (scalar_guard_matching_caller / op10)` |
| `O86 (scalar_guard_matching_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C44 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O76 (scalar_guard_matching_caller / op10)` |
| `O86 (scalar_guard_matching_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C45 / `(callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | `O76 (scalar_guard_matching_caller / op10)` |
| `O88 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C43 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O76 (scalar_guard_matching_caller / op10)` |
| `O88 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C44 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O76 (scalar_guard_matching_caller / op10)` |
| `O88 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C45 / `(callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | `O76 (scalar_guard_matching_caller / op10)` |
| `O114 (scalar_guard_reversed_affine_actual_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | `O99 (scalar_guard_reversed_affine_actual_caller / op1)` |
| `O114 (scalar_guard_reversed_affine_actual_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C22 / `callsite(psm-function-sha256-v1-716bfa341843af2343ea872def20913b80a8ca848e5e599587e08edc1c758296,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967290:4))` | `O99 (scalar_guard_reversed_affine_actual_caller / op1)` |
| `O119 (scalar_guard_reversed_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C48 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | `O108 (scalar_guard_reversed_affine_actual_caller / op10)` |
| `O119 (scalar_guard_reversed_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C49 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | `O108 (scalar_guard_reversed_affine_actual_caller / op10)` |
| `O119 (scalar_guard_reversed_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C50 / `(callsite(psm-function-sha256-v1-716bfa341843af2343ea872def20913b80a8ca848e5e599587e08edc1c758296,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967290:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4))` | `O108 (scalar_guard_reversed_affine_actual_caller / op10)` |
| `O122 (scalar_guard_reversed_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C48 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | `O108 (scalar_guard_reversed_affine_actual_caller / op10)` |
| `O122 (scalar_guard_reversed_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C49 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | `O108 (scalar_guard_reversed_affine_actual_caller / op10)` |
| `O122 (scalar_guard_reversed_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C50 / `(callsite(psm-function-sha256-v1-716bfa341843af2343ea872def20913b80a8ca848e5e599587e08edc1c758296,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967290:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4))` | `O108 (scalar_guard_reversed_affine_actual_caller / op10)` |
| `O144 (scalar_guarded_payload_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C9 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O133 (scalar_guarded_payload_reader / op1)` |
| `O144 (scalar_guarded_payload_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C26 / `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` | `O133 (scalar_guarded_payload_reader / op1)` |
| `O148 (scalar_guarded_payload_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C53 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O141 (scalar_guarded_payload_reader / op9)` |
| `O148 (scalar_guarded_payload_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C54 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O141 (scalar_guarded_payload_reader / op9)` |
| `O148 (scalar_guarded_payload_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C55 / `(callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)) && (((true && value:v2[unique:8679944:4] == const:1:4) && register:16:4 == const:7:4))` | `O141 (scalar_guarded_payload_reader / op9)` |
| `O150 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C26 / `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` | `O133 (scalar_guarded_payload_reader / op1)` |
| `O150 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C53 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O141 (scalar_guarded_payload_reader / op9)` |
| `O150 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C54 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O141 (scalar_guarded_payload_reader / op9)` |
| `O150 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C55 / `(callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)) && (((true && value:v2[unique:8679944:4] == const:1:4) && register:16:4 == const:7:4))` | `O141 (scalar_guarded_payload_reader / op9)` |
| `O176 (scalar_guard_computed_actual_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C11 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O160 (scalar_guard_computed_actual_caller / op1)` |
| `O176 (scalar_guard_computed_actual_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C24 / `callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O160 (scalar_guard_computed_actual_caller / op1)` |
| `O181 (scalar_guard_computed_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C58 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O169 (scalar_guard_computed_actual_caller / op10)` |
| `O181 (scalar_guard_computed_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C59 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O169 (scalar_guard_computed_actual_caller / op10)` |
| `O181 (scalar_guard_computed_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C60 / `(callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | `O169 (scalar_guard_computed_actual_caller / op10)` |
| `O185 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C58 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O169 (scalar_guard_computed_actual_caller / op10)` |
| `O185 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C59 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O169 (scalar_guard_computed_actual_caller / op10)` |
| `O185 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | none | may | C60 / `(callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | `O169 (scalar_guard_computed_actual_caller / op10)` |
| `O215 (scalar_guard_wrapping_affine_actual_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | `O200 (scalar_guard_wrapping_affine_actual_caller / op1)` |
| `O215 (scalar_guard_wrapping_affine_actual_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C27 / `callsite(psm-function-sha256-v1-cb711a451552a6305b82b290d4b1c0297e165ed8c31d9d336ea83ceffe23ad66,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967295:4))` | `O200 (scalar_guard_wrapping_affine_actual_caller / op1)` |
| `O220 (scalar_guard_wrapping_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C63 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | `O209 (scalar_guard_wrapping_affine_actual_caller / op10)` |
| `O220 (scalar_guard_wrapping_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C64 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | `O209 (scalar_guard_wrapping_affine_actual_caller / op10)` |
| `O220 (scalar_guard_wrapping_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C65 / `(callsite(psm-function-sha256-v1-cb711a451552a6305b82b290d4b1c0297e165ed8c31d9d336ea83ceffe23ad66,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967295:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4))` | `O209 (scalar_guard_wrapping_affine_actual_caller / op10)` |
| `O223 (scalar_guard_wrapping_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C63 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | `O209 (scalar_guard_wrapping_affine_actual_caller / op10)` |
| `O223 (scalar_guard_wrapping_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C64 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | `O209 (scalar_guard_wrapping_affine_actual_caller / op10)` |
| `O223 (scalar_guard_wrapping_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C65 / `(callsite(psm-function-sha256-v1-cb711a451552a6305b82b290d4b1c0297e165ed8c31d9d336ea83ceffe23ad66,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967295:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4))` | `O209 (scalar_guard_wrapping_affine_actual_caller / op10)` |
| `O250 (scalar_guard_subtractive_affine_actual_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C15 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | `O235 (scalar_guard_subtractive_affine_actual_caller / op1)` |
| `O250 (scalar_guard_subtractive_affine_actual_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C29 / `callsite(psm-function-sha256-v1-fedf6ffcd60701cb88984a5fa6ece0cbfc09b80c9b8d476895a38b852d3e2e5b,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:8:4))` | `O235 (scalar_guard_subtractive_affine_actual_caller / op1)` |
| `O255 (scalar_guard_subtractive_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C68 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | `O244 (scalar_guard_subtractive_affine_actual_caller / op10)` |
| `O255 (scalar_guard_subtractive_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C69 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | `O244 (scalar_guard_subtractive_affine_actual_caller / op10)` |
| `O255 (scalar_guard_subtractive_affine_actual_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C70 / `(callsite(psm-function-sha256-v1-fedf6ffcd60701cb88984a5fa6ece0cbfc09b80c9b8d476895a38b852d3e2e5b,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:8:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4))` | `O244 (scalar_guard_subtractive_affine_actual_caller / op10)` |
| `O258 (scalar_guard_subtractive_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C68 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | `O244 (scalar_guard_subtractive_affine_actual_caller / op10)` |
| `O258 (scalar_guard_subtractive_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C69 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | `O244 (scalar_guard_subtractive_affine_actual_caller / op10)` |
| `O258 (scalar_guard_subtractive_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C70 / `(callsite(psm-function-sha256-v1-fedf6ffcd60701cb88984a5fa6ece0cbfc09b80c9b8d476895a38b852d3e2e5b,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:8:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4))` | `O244 (scalar_guard_subtractive_affine_actual_caller / op10)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O0 (scalar_guard_changed_actual_caller / op1)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C33 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O9 (scalar_guard_changed_actual_caller / op10)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C34 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O9 (scalar_guard_changed_actual_caller / op10)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C35 / `(callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | `O9 (scalar_guard_changed_actual_caller / op10)` |
| `O56 (scalar_guard_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | `O33 (scalar_guard_affine_actual_caller / op1)` |
| `O56 (scalar_guard_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C38 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | `O42 (scalar_guard_affine_actual_caller / op10)` |
| `O56 (scalar_guard_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C39 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | `O42 (scalar_guard_affine_actual_caller / op10)` |
| `O56 (scalar_guard_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C40 / `(callsite(psm-function-sha256-v1-28c6f30133274d49a21e5dd97d3d08fb3420e1851bf9788f331baf65220447e6,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4))` | `O42 (scalar_guard_affine_actual_caller / op10)` |
| `O88 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O67 (scalar_guard_matching_caller / op1)` |
| `O88 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C43 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O76 (scalar_guard_matching_caller / op10)` |
| `O88 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C44 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O76 (scalar_guard_matching_caller / op10)` |
| `O88 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C45 / `(callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | `O76 (scalar_guard_matching_caller / op10)` |
| `O122 (scalar_guard_reversed_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | `O99 (scalar_guard_reversed_affine_actual_caller / op1)` |
| `O122 (scalar_guard_reversed_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C48 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | `O108 (scalar_guard_reversed_affine_actual_caller / op10)` |
| `O122 (scalar_guard_reversed_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C49 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | `O108 (scalar_guard_reversed_affine_actual_caller / op10)` |
| `O122 (scalar_guard_reversed_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C50 / `(callsite(psm-function-sha256-v1-716bfa341843af2343ea872def20913b80a8ca848e5e599587e08edc1c758296,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967290:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4))` | `O108 (scalar_guard_reversed_affine_actual_caller / op10)` |
| `O150 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C26 / `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` | `O133 (scalar_guarded_payload_reader / op1)` |
| `O150 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C53 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O141 (scalar_guarded_payload_reader / op9)` |
| `O150 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C54 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O141 (scalar_guarded_payload_reader / op9)` |
| `O150 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C55 / `(callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)) && (((true && value:v2[unique:8679944:4] == const:1:4) && register:16:4 == const:7:4))` | `O141 (scalar_guarded_payload_reader / op9)` |
| `O185 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C11 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O160 (scalar_guard_computed_actual_caller / op1)` |
| `O185 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C58 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O169 (scalar_guard_computed_actual_caller / op10)` |
| `O185 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C59 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O169 (scalar_guard_computed_actual_caller / op10)` |
| `O185 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C60 / `(callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | `O169 (scalar_guard_computed_actual_caller / op10)` |
| `O223 (scalar_guard_wrapping_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C13 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | `O200 (scalar_guard_wrapping_affine_actual_caller / op1)` |
| `O223 (scalar_guard_wrapping_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C63 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | `O209 (scalar_guard_wrapping_affine_actual_caller / op10)` |
| `O223 (scalar_guard_wrapping_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C64 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | `O209 (scalar_guard_wrapping_affine_actual_caller / op10)` |
| `O223 (scalar_guard_wrapping_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C65 / `(callsite(psm-function-sha256-v1-cb711a451552a6305b82b290d4b1c0297e165ed8c31d9d336ea83ceffe23ad66,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967295:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4))` | `O209 (scalar_guard_wrapping_affine_actual_caller / op10)` |
| `O258 (scalar_guard_subtractive_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C15 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | `O235 (scalar_guard_subtractive_affine_actual_caller / op1)` |
| `O258 (scalar_guard_subtractive_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C68 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | `O244 (scalar_guard_subtractive_affine_actual_caller / op10)` |
| `O258 (scalar_guard_subtractive_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C69 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | `O244 (scalar_guard_subtractive_affine_actual_caller / op10)` |
| `O258 (scalar_guard_subtractive_affine_actual_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C70 / `(callsite(psm-function-sha256-v1-fedf6ffcd60701cb88984a5fa6ece0cbfc09b80c9b8d476895a38b852d3e2e5b,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:8:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4))` | `O244 (scalar_guard_subtractive_affine_actual_caller / op10)` |
| `O144 (scalar_guarded_payload_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C9 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O133 (scalar_guarded_payload_reader / op1)` |
| `O148 (scalar_guarded_payload_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C53 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O141 (scalar_guarded_payload_reader / op9)` |
| `O148 (scalar_guarded_payload_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C54 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O141 (scalar_guarded_payload_reader / op9)` |
| `O149 (scalar_guarded_payload_reader / V6)` | integer | 32 bits | whole value | lower alternative | none | may | C72 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | `O43 (scalar_guard_affine_actual_caller / op11)` |
| `O149 (scalar_guarded_payload_reader / V6)` | integer | 32 bits | whole value | lower alternative | none | may | C73 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O77 (scalar_guard_matching_caller / op11)` |
| `O149 (scalar_guarded_payload_reader / V6)` | integer | 32 bits | whole value | lower alternative | none | may | C77 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | `O142 (scalar_guarded_payload_reader / op10)` |
| `O149 (scalar_guarded_payload_reader / V6)` | integer | 32 bits | whole value | lower alternative | none | may | C78 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | `O142 (scalar_guarded_payload_reader / op10)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #8 / local observation / scalar_guarded_payload_reader / G4 +0x8 / 4 bytes / operation scalar_guarded_payload_reader O2 / constant address / original guard C8 `true` | field #16 / scalar_guarded_payload_relay / G24 +0x8 / 4 bytes (delta +0x0, may; constant address; context C79: true) | scalar_guarded_payload_relay O9223372036854776077 -> scalar_guarded_payload_reader O7 | C26 / scalar_guarded_payload_relay / `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` |
| field #9 / local observation / scalar_guarded_payload_reader / G4 +0x10 / 4 bytes / operation scalar_guarded_payload_reader O10 / constant address / original guard C75 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | field #17 / scalar_guarded_payload_relay / G24 +0x10 / 4 bytes (delta +0x0, may; constant address; context C80: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)) | scalar_guarded_payload_relay O9223372036854776077 -> scalar_guarded_payload_reader O7 | C26 / scalar_guarded_payload_relay / `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` |
| field #16 / immediate parent #8 / scalar_guarded_payload_relay / G24 +0x8 / 4 bytes / operation scalar_guarded_payload_reader O2 / constant address / original guard C8 `true` | field #18 / scalar_guard_changed_actual_caller / G0 +0x8 / 4 bytes (delta +0x0, may; constant address; context C81: (value:v2[unique:8680712:4] == const:1:4 && register:16:4 == const:7:4)) | scalar_guard_changed_actual_caller O8 -> scalar_guarded_payload_relay O9223372036854776077 | C16 / scalar_guard_changed_actual_caller / `callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` |
| field #16 / immediate parent #8 / scalar_guarded_payload_relay / G24 +0x8 / 4 bytes / operation scalar_guarded_payload_reader O2 / constant address / original guard C8 `true` | field #19 / scalar_guard_affine_actual_caller / G1 +0x8 / 4 bytes (delta +0x0, may; constant address; context C82: (value:v2[unique:8681224:4] == const:1:4 && register:16:4 == const:6:4)) | scalar_guard_affine_actual_caller O9 -> scalar_guarded_payload_relay O9223372036854776077 | C18 / scalar_guard_affine_actual_caller / `callsite(psm-function-sha256-v1-28c6f30133274d49a21e5dd97d3d08fb3420e1851bf9788f331baf65220447e6,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:6:4))` |
| field #16 / immediate parent #8 / scalar_guarded_payload_relay / G24 +0x8 / 4 bytes / operation scalar_guarded_payload_reader O2 / constant address / original guard C8 `true` | field #20 / scalar_guard_matching_caller / G2 +0x8 / 4 bytes (delta +0x0, may; constant address; context C83: (value:v2[unique:8680456:4] == const:1:4 && register:16:4 == const:7:4)) | scalar_guard_matching_caller O8 -> scalar_guarded_payload_relay O9223372036854776077 | C20 / scalar_guard_matching_caller / `callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` |
| field #16 / immediate parent #8 / scalar_guarded_payload_relay / G24 +0x8 / 4 bytes / operation scalar_guarded_payload_reader O2 / constant address / original guard C8 `true` | field #21 / scalar_guard_reversed_affine_actual_caller / G3 +0x8 / 4 bytes (delta +0x0, may; constant address; context C84: (value:v2[unique:8681992:4] == const:1:4 && register:16:4 == const:4294967290:4)) | scalar_guard_reversed_affine_actual_caller O9 -> scalar_guarded_payload_relay O9223372036854776077 | C22 / scalar_guard_reversed_affine_actual_caller / `callsite(psm-function-sha256-v1-716bfa341843af2343ea872def20913b80a8ca848e5e599587e08edc1c758296,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967290:4))` |
| field #16 / immediate parent #8 / scalar_guarded_payload_relay / G24 +0x8 / 4 bytes / operation scalar_guarded_payload_reader O2 / constant address / original guard C8 `true` | field #22 / scalar_guard_computed_actual_caller / G5 +0x8 / 4 bytes (delta +0x0, may; constant address; context C85: (value:v2[unique:8680968:4] == const:1:4 && register:16:4 == const:7:4)) | scalar_guard_computed_actual_caller O10 -> scalar_guarded_payload_relay O9223372036854776077 | C24 / scalar_guard_computed_actual_caller / `callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` |
| field #16 / immediate parent #8 / scalar_guarded_payload_relay / G24 +0x8 / 4 bytes / operation scalar_guarded_payload_reader O2 / constant address / original guard C8 `true` | field #23 / scalar_guard_wrapping_affine_actual_caller / G6 +0x8 / 4 bytes (delta +0x0, may; constant address; context C86: (value:v2[unique:8681480:4] == const:1:4 && register:16:4 == const:4294967295:4)) | scalar_guard_wrapping_affine_actual_caller O9 -> scalar_guarded_payload_relay O9223372036854776077 | C27 / scalar_guard_wrapping_affine_actual_caller / `callsite(psm-function-sha256-v1-cb711a451552a6305b82b290d4b1c0297e165ed8c31d9d336ea83ceffe23ad66,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967295:4))` |
| field #16 / immediate parent #8 / scalar_guarded_payload_relay / G24 +0x8 / 4 bytes / operation scalar_guarded_payload_reader O2 / constant address / original guard C8 `true` | field #24 / scalar_guard_subtractive_affine_actual_caller / G7 +0x8 / 4 bytes (delta +0x0, may; constant address; context C87: (value:v2[unique:8681736:4] == const:1:4 && register:16:4 == const:8:4)) | scalar_guard_subtractive_affine_actual_caller O9 -> scalar_guarded_payload_relay O9223372036854776077 | C29 / scalar_guard_subtractive_affine_actual_caller / `callsite(psm-function-sha256-v1-fedf6ffcd60701cb88984a5fa6ece0cbfc09b80c9b8d476895a38b852d3e2e5b,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:8:4))` |
| field #17 / immediate parent #9 / scalar_guarded_payload_relay / G24 +0x10 / 4 bytes / operation scalar_guarded_payload_reader O10 / constant address / original guard C75 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | field #25 / scalar_guard_changed_actual_caller / G0 +0x10 / 4 bytes (delta +0x0, may; constant address; context C88: ((value:v2[unique:8680712:4] == const:1:4 && register:16:4 == const:7:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))) | scalar_guard_changed_actual_caller O8 -> scalar_guarded_payload_relay O9223372036854776077 | C16 / scalar_guard_changed_actual_caller / `callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` |
| field #17 / immediate parent #9 / scalar_guarded_payload_relay / G24 +0x10 / 4 bytes / operation scalar_guarded_payload_reader O10 / constant address / original guard C75 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | field #26 / scalar_guard_affine_actual_caller / G1 +0x10 / 4 bytes (delta +0x0, may; constant address; context C89: ((value:v2[unique:8681224:4] == const:1:4 && register:16:4 == const:6:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))) | scalar_guard_affine_actual_caller O9 -> scalar_guarded_payload_relay O9223372036854776077 | C18 / scalar_guard_affine_actual_caller / `callsite(psm-function-sha256-v1-28c6f30133274d49a21e5dd97d3d08fb3420e1851bf9788f331baf65220447e6,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:6:4))` |
| field #17 / immediate parent #9 / scalar_guarded_payload_relay / G24 +0x10 / 4 bytes / operation scalar_guarded_payload_reader O10 / constant address / original guard C75 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | field #27 / scalar_guard_matching_caller / G2 +0x10 / 4 bytes (delta +0x0, may; constant address; context C90: ((value:v2[unique:8680456:4] == const:1:4 && register:16:4 == const:7:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))) | scalar_guard_matching_caller O8 -> scalar_guarded_payload_relay O9223372036854776077 | C20 / scalar_guard_matching_caller / `callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` |
| field #17 / immediate parent #9 / scalar_guarded_payload_relay / G24 +0x10 / 4 bytes / operation scalar_guarded_payload_reader O10 / constant address / original guard C75 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | field #28 / scalar_guard_reversed_affine_actual_caller / G3 +0x10 / 4 bytes (delta +0x0, may; constant address; context C91: ((value:v2[unique:8681992:4] == const:1:4 && register:16:4 == const:4294967290:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))) | scalar_guard_reversed_affine_actual_caller O9 -> scalar_guarded_payload_relay O9223372036854776077 | C22 / scalar_guard_reversed_affine_actual_caller / `callsite(psm-function-sha256-v1-716bfa341843af2343ea872def20913b80a8ca848e5e599587e08edc1c758296,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967290:4))` |
| field #17 / immediate parent #9 / scalar_guarded_payload_relay / G24 +0x10 / 4 bytes / operation scalar_guarded_payload_reader O10 / constant address / original guard C75 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | field #29 / scalar_guard_computed_actual_caller / G5 +0x10 / 4 bytes (delta +0x0, may; constant address; context C92: ((value:v2[unique:8680968:4] == const:1:4 && register:16:4 == const:7:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))) | scalar_guard_computed_actual_caller O10 -> scalar_guarded_payload_relay O9223372036854776077 | C24 / scalar_guard_computed_actual_caller / `callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` |
| field #17 / immediate parent #9 / scalar_guarded_payload_relay / G24 +0x10 / 4 bytes / operation scalar_guarded_payload_reader O10 / constant address / original guard C75 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | field #30 / scalar_guard_wrapping_affine_actual_caller / G6 +0x10 / 4 bytes (delta +0x0, may; constant address; context C93: ((value:v2[unique:8681480:4] == const:1:4 && register:16:4 == const:4294967295:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))) | scalar_guard_wrapping_affine_actual_caller O9 -> scalar_guarded_payload_relay O9223372036854776077 | C27 / scalar_guard_wrapping_affine_actual_caller / `callsite(psm-function-sha256-v1-cb711a451552a6305b82b290d4b1c0297e165ed8c31d9d336ea83ceffe23ad66,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967295:4))` |
| field #17 / immediate parent #9 / scalar_guarded_payload_relay / G24 +0x10 / 4 bytes / operation scalar_guarded_payload_reader O10 / constant address / original guard C75 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | field #31 / scalar_guard_subtractive_affine_actual_caller / G7 +0x10 / 4 bytes (delta +0x0, may; constant address; context C94: ((value:v2[unique:8681736:4] == const:1:4 && register:16:4 == const:8:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))) | scalar_guard_subtractive_affine_actual_caller O9 -> scalar_guarded_payload_relay O9223372036854776077 | C29 / scalar_guard_subtractive_affine_actual_caller / `callsite(psm-function-sha256-v1-fedf6ffcd60701cb88984a5fa6ece0cbfc09b80c9b8d476895a38b852d3e2e5b,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:8:4))` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e2 | `==` | O15 (32) | O24 (32) | O2 | may |
| C1 | 0 | yes | F0 | - | B3 | e4 | `==` | O27 (32) | O28 (32) | O5 | may |
| C3 | 0 | yes | F1 | - | B1 | e2 | `==` | O49 (32) | O59 (32) | O35 | may |
| C3 | 0 | yes | F1 | - | B3 | e4 | `==` | O62 (32) | O63 (32) | O38 | may |
| C5 | 0 | yes | F2 | - | B1 | e2 | `==` | O82 (32) | O91 (32) | O69 | may |
| C5 | 0 | yes | F2 | - | B3 | e4 | `==` | O94 (32) | O95 (32) | O72 | may |
| C7 | 0 | yes | F3 | - | B1 | e2 | `==` | O115 (32) | O125 (32) | O101 | may |
| C7 | 0 | yes | F3 | - | B3 | e4 | `==` | O128 (32) | O129 (32) | O104 | may |
| C9 | 0 | yes | F4 | - | B1 | e2 | `==` | O145 (32) | O153 (32) | O135 | may |
| C9 | 0 | yes | F4 | - | B3 | e4 | `==` | O156 (32) | O157 (32) | O138 | may |
| C11 | 0 | yes | F5 | - | B1 | e2 | `==` | O177 (32) | O188 (32) | O162 | may |
| C11 | 0 | yes | F5 | - | B3 | e4 | `==` | O191 (32) | O192 (32) | O165 | may |
| C13 | 0 | yes | F7 | - | B1 | e2 | `==` | O216 (32) | O226 (32) | O202 | may |
| C13 | 0 | yes | F7 | - | B3 | e4 | `==` | O229 (32) | O230 (32) | O205 | may |
| C15 | 0 | yes | F8 | - | B1 | e2 | `==` | O251 (32) | O261 (32) | O237 | may |
| C15 | 0 | yes | F8 | - | B3 | e4 | `==` | O264 (32) | O265 (32) | O240 | may |
| C16 | 0 | yes | F0 | O15 | B1 | e2 | `==` | O15 (32) | O24 (32) | O2 | may |
| C16 | 0 | yes | F0 | O15 | B3 | e4 | `==` | O27 (32) | O28 (32) | O5 | may |
| C17 | 0 | yes | F0 | O15 | B1 | e2 | `==` | O15 (32) | O24 (32) | O2 | may |
| C17 | 0 | yes | F0 | O15 | B3 | e4 | `==` | O27 (32) | O28 (32) | O5 | may |
| C18 | 0 | yes | F1 | O49 | B1 | e2 | `==` | O49 (32) | O59 (32) | O35 | may |
| C18 | 0 | yes | F1 | O49 | B3 | e4 | `==` | O62 (32) | O63 (32) | O38 | may |
| C19 | 0 | yes | F1 | O49 | B1 | e2 | `==` | O49 (32) | O59 (32) | O35 | may |
| C19 | 0 | yes | F1 | O49 | B3 | e4 | `==` | O62 (32) | O63 (32) | O38 | may |
| C20 | 0 | yes | F2 | O82 | B1 | e2 | `==` | O82 (32) | O91 (32) | O69 | may |
| C20 | 0 | yes | F2 | O82 | B3 | e4 | `==` | O94 (32) | O95 (32) | O72 | may |
| C21 | 0 | yes | F2 | O82 | B1 | e2 | `==` | O82 (32) | O91 (32) | O69 | may |
| C21 | 0 | yes | F2 | O82 | B3 | e4 | `==` | O94 (32) | O95 (32) | O72 | may |
| C22 | 0 | yes | F3 | O115 | B1 | e2 | `==` | O115 (32) | O125 (32) | O101 | may |
| C22 | 0 | yes | F3 | O115 | B3 | e4 | `==` | O128 (32) | O129 (32) | O104 | may |
| C23 | 0 | yes | F3 | O115 | B1 | e2 | `==` | O115 (32) | O125 (32) | O101 | may |
| C23 | 0 | yes | F3 | O115 | B3 | e4 | `==` | O128 (32) | O129 (32) | O104 | may |
| C24 | 0 | yes | F5 | O177 | B1 | e2 | `==` | O177 (32) | O188 (32) | O162 | may |
| C24 | 0 | yes | F5 | O177 | B3 | e4 | `==` | O191 (32) | O192 (32) | O165 | may |
| C25 | 0 | yes | F5 | O177 | B1 | e2 | `==` | O177 (32) | O188 (32) | O162 | may |
| C25 | 0 | yes | F5 | O177 | B3 | e4 | `==` | O191 (32) | O192 (32) | O165 | may |
| C26 | 0 | yes | F6 | O150 | - | - | No typed atoms | - | - | - | - |
| C27 | 0 | yes | F7 | O216 | B1 | e2 | `==` | O216 (32) | O226 (32) | O202 | may |
| C27 | 0 | yes | F7 | O216 | B3 | e4 | `==` | O229 (32) | O230 (32) | O205 | may |
| C28 | 0 | yes | F7 | O216 | B1 | e2 | `==` | O216 (32) | O226 (32) | O202 | may |
| C28 | 0 | yes | F7 | O216 | B3 | e4 | `==` | O229 (32) | O230 (32) | O205 | may |
| C29 | 0 | yes | F8 | O251 | B1 | e2 | `==` | O251 (32) | O261 (32) | O237 | may |
| C29 | 0 | yes | F8 | O251 | B3 | e4 | `==` | O264 (32) | O265 (32) | O240 | may |
| C30 | 0 | yes | F8 | O251 | B1 | e2 | `==` | O251 (32) | O261 (32) | O237 | may |
| C30 | 0 | yes | F8 | O251 | B3 | e4 | `==` | O264 (32) | O265 (32) | O240 | may |
| C32 | 0 | yes | F0 | - | B1 | e2 | `==` | O15 (32) | O24 (32) | O2 | may |
| C32 | 0 | yes | F0 | - | B3 | e4 | `==` | O27 (32) | O28 (32) | O5 | may |
| C33 | 0 | yes | F0 | - | B1 | e2 | `==` | O15 (32) | O24 (32) | O2 | may |
| C33 | 0 | yes | F0 | - | B3 | e4 | `==` | O27 (32) | O28 (32) | O5 | may |
| C34 | 0 | yes | F0 | - | B1 | e2 | `==` | O15 (32) | O24 (32) | O2 | may |
| C34 | 0 | yes | F0 | - | B3 | e4 | `==` | O27 (32) | O28 (32) | O5 | may |
| C35 | 0 | yes | F0 | - | B1 | e2 | `==` | O15 (32) | O24 (32) | O2 | may |
| C35 | 0 | yes | F0 | - | B3 | e4 | `==` | O27 (32) | O28 (32) | O5 | may |
| C37 | 0 | yes | F1 | - | B1 | e2 | `==` | O49 (32) | O59 (32) | O35 | may |
| C37 | 0 | yes | F1 | - | B3 | e4 | `==` | O62 (32) | O63 (32) | O38 | may |
| C38 | 0 | yes | F1 | - | B1 | e2 | `==` | O49 (32) | O59 (32) | O35 | may |
| C38 | 0 | yes | F1 | - | B3 | e4 | `==` | O62 (32) | O63 (32) | O38 | may |
| C39 | 0 | yes | F1 | - | B1 | e2 | `==` | O49 (32) | O59 (32) | O35 | may |
| C39 | 0 | yes | F1 | - | B3 | e4 | `==` | O62 (32) | O63 (32) | O38 | may |
| C40 | 0 | yes | F1 | - | B1 | e2 | `==` | O49 (32) | O59 (32) | O35 | may |
| C40 | 0 | yes | F1 | - | B3 | e4 | `==` | O62 (32) | O63 (32) | O38 | may |
| C42 | 0 | yes | F2 | - | B1 | e2 | `==` | O82 (32) | O91 (32) | O69 | may |
| C42 | 0 | yes | F2 | - | B3 | e4 | `==` | O94 (32) | O95 (32) | O72 | may |
| C43 | 0 | yes | F2 | - | B1 | e2 | `==` | O82 (32) | O91 (32) | O69 | may |
| C43 | 0 | yes | F2 | - | B3 | e4 | `==` | O94 (32) | O95 (32) | O72 | may |
| C44 | 0 | yes | F2 | - | B1 | e2 | `==` | O82 (32) | O91 (32) | O69 | may |
| C44 | 0 | yes | F2 | - | B3 | e4 | `==` | O94 (32) | O95 (32) | O72 | may |
| C45 | 0 | yes | F2 | - | B1 | e2 | `==` | O82 (32) | O91 (32) | O69 | may |
| C45 | 0 | yes | F2 | - | B3 | e4 | `==` | O94 (32) | O95 (32) | O72 | may |
| C47 | 0 | yes | F3 | - | B1 | e2 | `==` | O115 (32) | O125 (32) | O101 | may |
| C47 | 0 | yes | F3 | - | B3 | e4 | `==` | O128 (32) | O129 (32) | O104 | may |
| C48 | 0 | yes | F3 | - | B1 | e2 | `==` | O115 (32) | O125 (32) | O101 | may |
| C48 | 0 | yes | F3 | - | B3 | e4 | `==` | O128 (32) | O129 (32) | O104 | may |
| C49 | 0 | yes | F3 | - | B1 | e2 | `==` | O115 (32) | O125 (32) | O101 | may |
| C49 | 0 | yes | F3 | - | B3 | e4 | `==` | O128 (32) | O129 (32) | O104 | may |
| C50 | 0 | yes | F3 | - | B1 | e2 | `==` | O115 (32) | O125 (32) | O101 | may |
| C50 | 0 | yes | F3 | - | B3 | e4 | `==` | O128 (32) | O129 (32) | O104 | may |
| C52 | 0 | yes | F4 | - | B1 | e2 | `==` | O145 (32) | O153 (32) | O135 | may |
| C52 | 0 | yes | F4 | - | B3 | e4 | `==` | O156 (32) | O157 (32) | O138 | may |
| C53 | 0 | yes | F4 | - | B1 | e2 | `==` | O145 (32) | O153 (32) | O135 | may |
| C53 | 0 | yes | F4 | - | B3 | e4 | `==` | O156 (32) | O157 (32) | O138 | may |
| C54 | 0 | yes | F4 | - | B1 | e2 | `==` | O145 (32) | O153 (32) | O135 | may |
| C54 | 0 | yes | F4 | - | B3 | e4 | `==` | O156 (32) | O157 (32) | O138 | may |
| C57 | 0 | yes | F5 | - | B1 | e2 | `==` | O177 (32) | O188 (32) | O162 | may |
| C57 | 0 | yes | F5 | - | B3 | e4 | `==` | O191 (32) | O192 (32) | O165 | may |
| C58 | 0 | yes | F5 | - | B1 | e2 | `==` | O177 (32) | O188 (32) | O162 | may |
| C58 | 0 | yes | F5 | - | B3 | e4 | `==` | O191 (32) | O192 (32) | O165 | may |
| C59 | 0 | yes | F5 | - | B1 | e2 | `==` | O177 (32) | O188 (32) | O162 | may |
| C59 | 0 | yes | F5 | - | B3 | e4 | `==` | O191 (32) | O192 (32) | O165 | may |
| C60 | 0 | yes | F5 | - | B1 | e2 | `==` | O177 (32) | O188 (32) | O162 | may |
| C60 | 0 | yes | F5 | - | B3 | e4 | `==` | O191 (32) | O192 (32) | O165 | may |
| C62 | 0 | yes | F7 | - | B1 | e2 | `==` | O216 (32) | O226 (32) | O202 | may |
| C62 | 0 | yes | F7 | - | B3 | e4 | `==` | O229 (32) | O230 (32) | O205 | may |
| C63 | 0 | yes | F7 | - | B1 | e2 | `==` | O216 (32) | O226 (32) | O202 | may |
| C63 | 0 | yes | F7 | - | B3 | e4 | `==` | O229 (32) | O230 (32) | O205 | may |
| C64 | 0 | yes | F7 | - | B1 | e2 | `==` | O216 (32) | O226 (32) | O202 | may |
| C64 | 0 | yes | F7 | - | B3 | e4 | `==` | O229 (32) | O230 (32) | O205 | may |
| C65 | 0 | yes | F7 | - | B1 | e2 | `==` | O216 (32) | O226 (32) | O202 | may |
| C65 | 0 | yes | F7 | - | B3 | e4 | `==` | O229 (32) | O230 (32) | O205 | may |
| C67 | 0 | yes | F8 | - | B1 | e2 | `==` | O251 (32) | O261 (32) | O237 | may |
| C67 | 0 | yes | F8 | - | B3 | e4 | `==` | O264 (32) | O265 (32) | O240 | may |
| C68 | 0 | yes | F8 | - | B1 | e2 | `==` | O251 (32) | O261 (32) | O237 | may |
| C68 | 0 | yes | F8 | - | B3 | e4 | `==` | O264 (32) | O265 (32) | O240 | may |
| C69 | 0 | yes | F8 | - | B1 | e2 | `==` | O251 (32) | O261 (32) | O237 | may |
| C69 | 0 | yes | F8 | - | B3 | e4 | `==` | O264 (32) | O265 (32) | O240 | may |
| C70 | 0 | yes | F8 | - | B1 | e2 | `==` | O251 (32) | O261 (32) | O237 | may |
| C70 | 0 | yes | F8 | - | B3 | e4 | `==` | O264 (32) | O265 (32) | O240 | may |
| C71 | 0 | yes | F0 | O21 | B1 | e2 | `==` | O15 (32) | O24 (32) | O2 | may |
| C71 | 0 | yes | F0 | O21 | B3 | e4 | `==` | O27 (32) | O28 (32) | O5 | may |
| C72 | 0 | yes | F1 | O56 | B1 | e2 | `==` | O49 (32) | O59 (32) | O35 | may |
| C72 | 0 | yes | F1 | O56 | B3 | e4 | `==` | O62 (32) | O63 (32) | O38 | may |
| C73 | 0 | yes | F2 | O88 | B1 | e2 | `==` | O82 (32) | O91 (32) | O69 | may |
| C73 | 0 | yes | F2 | O88 | B3 | e4 | `==` | O94 (32) | O95 (32) | O72 | may |
| C74 | 0 | yes | F3 | O122 | B1 | e2 | `==` | O115 (32) | O125 (32) | O101 | may |
| C74 | 0 | yes | F3 | O122 | B3 | e4 | `==` | O128 (32) | O129 (32) | O104 | may |
| C75 | 0 | yes | F4 | O150 | B1 | e2 | `==` | O145 (32) | O153 (32) | O135 | may |
| C75 | 0 | yes | F4 | O150 | B3 | e4 | `==` | O156 (32) | O157 (32) | O138 | may |
| C76 | 0 | yes | F5 | O185 | B1 | e2 | `==` | O177 (32) | O188 (32) | O162 | may |
| C76 | 0 | yes | F5 | O185 | B3 | e4 | `==` | O191 (32) | O192 (32) | O165 | may |
| C77 | 0 | yes | F7 | O223 | B1 | e2 | `==` | O216 (32) | O226 (32) | O202 | may |
| C77 | 0 | yes | F7 | O223 | B3 | e4 | `==` | O229 (32) | O230 (32) | O205 | may |
| C78 | 0 | yes | F8 | O258 | B1 | e2 | `==` | O251 (32) | O261 (32) | O237 | may |
| C78 | 0 | yes | F8 | O258 | B3 | e4 | `==` | O264 (32) | O265 (32) | O240 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C55 | C26 | scalar_guarded_payload_relay / F6 | `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` |
| C55 | C52 | scalar_guarded_payload_reader / F4 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` |
| C79 | C8 | scalar_guarded_payload_reader / F4 | `true` |
| C79 | C26 | scalar_guarded_payload_relay / F6 | `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` |
| C80 | C26 | scalar_guarded_payload_relay / F6 | `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` |
| C80 | C75 | scalar_guarded_payload_reader / F4 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` |
| C81 | C16 | scalar_guard_changed_actual_caller / F0 | `callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` |
| C81 | C79 | function-neutral | `projected F6 AND(context#26, context#8)` |
| C82 | C18 | scalar_guard_affine_actual_caller / F1 | `callsite(psm-function-sha256-v1-28c6f30133274d49a21e5dd97d3d08fb3420e1851bf9788f331baf65220447e6,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:6:4))` |
| C82 | C79 | function-neutral | `projected F6 AND(context#26, context#8)` |
| C83 | C20 | scalar_guard_matching_caller / F2 | `callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` |
| C83 | C79 | function-neutral | `projected F6 AND(context#26, context#8)` |
| C84 | C22 | scalar_guard_reversed_affine_actual_caller / F3 | `callsite(psm-function-sha256-v1-716bfa341843af2343ea872def20913b80a8ca848e5e599587e08edc1c758296,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967290:4))` |
| C84 | C79 | function-neutral | `projected F6 AND(context#26, context#8)` |
| C85 | C24 | scalar_guard_computed_actual_caller / F5 | `callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` |
| C85 | C79 | function-neutral | `projected F6 AND(context#26, context#8)` |
| C86 | C27 | scalar_guard_wrapping_affine_actual_caller / F7 | `callsite(psm-function-sha256-v1-cb711a451552a6305b82b290d4b1c0297e165ed8c31d9d336ea83ceffe23ad66,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967295:4))` |
| C86 | C79 | function-neutral | `projected F6 AND(context#26, context#8)` |
| C87 | C29 | scalar_guard_subtractive_affine_actual_caller / F8 | `callsite(psm-function-sha256-v1-fedf6ffcd60701cb88984a5fa6ece0cbfc09b80c9b8d476895a38b852d3e2e5b,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:8:4))` |
| C87 | C79 | function-neutral | `projected F6 AND(context#26, context#8)` |
| C88 | C16 | scalar_guard_changed_actual_caller / F0 | `callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` |
| C88 | C80 | function-neutral | `projected F6 AND(context#26, context#75)` |
| C89 | C18 | scalar_guard_affine_actual_caller / F1 | `callsite(psm-function-sha256-v1-28c6f30133274d49a21e5dd97d3d08fb3420e1851bf9788f331baf65220447e6,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:6:4))` |
| C89 | C80 | function-neutral | `projected F6 AND(context#26, context#75)` |
| C90 | C20 | scalar_guard_matching_caller / F2 | `callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` |
| C90 | C80 | function-neutral | `projected F6 AND(context#26, context#75)` |
| C91 | C22 | scalar_guard_reversed_affine_actual_caller / F3 | `callsite(psm-function-sha256-v1-716bfa341843af2343ea872def20913b80a8ca848e5e599587e08edc1c758296,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967290:4))` |
| C91 | C80 | function-neutral | `projected F6 AND(context#26, context#75)` |
| C92 | C24 | scalar_guard_computed_actual_caller / F5 | `callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` |
| C92 | C80 | function-neutral | `projected F6 AND(context#26, context#75)` |
| C93 | C27 | scalar_guard_wrapping_affine_actual_caller / F7 | `callsite(psm-function-sha256-v1-cb711a451552a6305b82b290d4b1c0297e165ed8c31d9d336ea83ceffe23ad66,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967295:4))` |
| C93 | C80 | function-neutral | `projected F6 AND(context#26, context#75)` |
| C94 | C29 | scalar_guard_subtractive_affine_actual_caller / F8 | `callsite(psm-function-sha256-v1-fedf6ffcd60701cb88984a5fa6ece0cbfc09b80c9b8d476895a38b852d3e2e5b,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:8:4))` |
| C94 | C80 | function-neutral | `projected F6 AND(context#26, context#75)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O269 | F6 | `register:0x8:8` |
| O270 | F6 | `register:0x10:4` |
```mermaid
flowchart LR
  O14["F0 / V1"]
  O15["F0 / V2"]
  O16["F0 / V3"]
  O17["F0 / V4"]
  O18["F0 / V5"]
  O19["F0 / V6"]
  O20["F0 / V7"]
  O21["F0 / V8"]
  O22["F0 / V9"]
  O23["F0 / V10"]
  O24["F0 / V11"]
  O27["F0 / V14"]
  O28["F0 / V15"]
  O30["F0 / V17"]
  O31["F0 / V18"]
  O48["F1 / V1"]
  O49["F1 / V2"]
  O50["F1 / V3"]
  O51["F1 / V4"]
  O52["F1 / V5"]
  O53["F1 / V6"]
  O54["F1 / V7"]
  O55["F1 / V8"]
  O56["F1 / V9"]
  O57["F1 / V10"]
  O58["F1 / V11"]
  O59["F1 / V12"]
  O62["F1 / V15"]
  O63["F1 / V16"]
  O65["F1 / V18"]
  O81["F2 / V1"]
  O82["F2 / V2"]
  O83["F2 / V3"]
  O84["F2 / V4"]
  O85["F2 / V5"]
  O86["F2 / V6"]
  O87["F2 / V7"]
  O88["F2 / V8"]
  O89["F2 / V9"]
  O90["F2 / V10"]
  O91["F2 / V11"]
  O94["F2 / V14"]
  O95["F2 / V15"]
  O97["F2 / V17"]
  O114["F3 / V1"]
  O115["F3 / V2"]
  O116["F3 / V3"]
  O117["F3 / V4"]
  O118["F3 / V5"]
  O119["F3 / V6"]
  O120["F3 / V7"]
  O121["F3 / V8"]
  O122["F3 / V9"]
  O123["F3 / V10"]
  O124["F3 / V11"]
  O125["F3 / V12"]
  O128["F3 / V15"]
  O129["F3 / V16"]
  O131["F3 / V18"]
  O144["F4 / V1"]
  O145["F4 / V2"]
  O146["F4 / V3"]
  O147["F4 / V4"]
  O148["F4 / V5"]
  O149["F4 / V6"]
  O150["F4 / V7"]
  O151["F4 / V8"]
  O152["F4 / V9"]
  O153["F4 / V10"]
  O156["F4 / V13"]
  O157["F4 / V14"]
  O159["F4 / V16"]
  O176["F5 / V1"]
  O177["F5 / V2"]
  O178["F5 / V3"]
  O179["F5 / V4"]
  O180["F5 / V5"]
  O181["F5 / V6"]
  O182["F5 / V7"]
  O183["F5 / V8"]
  O184["F5 / V9"]
  O185["F5 / V10"]
  O186["F5 / V11"]
  O187["F5 / V12"]
  O188["F5 / V13"]
  O191["F5 / V16"]
  O192["F5 / V17"]
  O194["F5 / V19"]
  O215["F7 / V1"]
  O216["F7 / V2"]
  O217["F7 / V3"]
  O218["F7 / V4"]
  O219["F7 / V5"]
  O220["F7 / V6"]
  O221["F7 / V7"]
  O222["F7 / V8"]
  O223["F7 / V9"]
  O224["F7 / V10"]
  O225["F7 / V11"]
  O226["F7 / V12"]
  O229["F7 / V15"]
  O230["F7 / V16"]
  O232["F7 / V18"]
  O233["F7 / V19"]
  O250["F8 / V1"]
  O251["F8 / V2"]
  O252["F8 / V3"]
  O253["F8 / V4"]
  O254["F8 / V5"]
  O255["F8 / V6"]
  O256["F8 / V7"]
  O257["F8 / V8"]
  O258["F8 / V9"]
  O259["F8 / V10"]
  O260["F8 / V11"]
  O261["F8 / V12"]
  O264["F8 / V15"]
  O265["F8 / V16"]
  O267["F8 / V18"]
  O269["F6 / implicit input register:0x8:8"]
  O270["F6 / implicit input register:0x10:4"]
  O21 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O14
  O21 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O19
  O56 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O34| O48
  O56 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O43| O53
  O88 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O68| O81
  O88 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O77| O86
  O122 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O100| O114
  O122 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c7 / boundary O109| O119
  O150 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O134| O144
  O150 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c9 / boundary O142| O148
  O185 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c10 / boundary O161| O176
  O185 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c11 / boundary O170| O181
  O223 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c12 / boundary O201| O215
  O223 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c13 / boundary O210| O220
  O258 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c14 / boundary O236| O250
  O258 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c15 / boundary O245| O255
  O24 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O8| O18
  O27 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O8| O18
  O59 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O41| O52
  O62 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O41| O52
  O91 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O75| O85
  O94 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O75| O85
  O125 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O107| O118
  O128 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O107| O118
  O188 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O168| O180
  O191 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O168| O180
  O226 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O208| O219
  O229 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O208| O219
  O261 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O243| O254
  O264 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O243| O254
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O14
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O14
  O23 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O15
  O14 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O15
  O15 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O16
  O24 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O16
  O27 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O17
  O28 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O17
  O27 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O8| O18
  O27 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O8| O18
  O24 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O8| O18
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O19
  O30 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O19
  O31 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O11| O20
  O56 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O33| O48
  O57 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O33| O48
  O58 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O34| O49
  O48 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O34| O49
  O49 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O35| O50
  O59 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O35| O50
  O62 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O38| O51
  O63 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O38| O51
  O62 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O41| O52
  O62 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O41| O52
  O59 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O41| O52
  O56 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O42| O53
  O65 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O42| O53
  O62 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O44| O54
  O54 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O45| O55
  O54 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O45| O55
  O59 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O45| O55
  O88 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O67| O81
  O89 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O67| O81
  O90 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O68| O82
  O81 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O68| O82
  O82 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O69| O83
  O91 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O69| O83
  O94 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O72| O84
  O95 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O72| O84
  O94 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O75| O85
  O94 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O75| O85
  O91 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O75| O85
  O88 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O76| O86
  O97 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O76| O86
  O94 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O78| O87
  O122 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O99| O114
  O123 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O99| O114
  O124 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O100| O115
  O114 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O100| O115
  O115 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O101| O116
  O125 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O101| O116
  O128 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O104| O117
  O129 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O104| O117
  O128 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O107| O118
  O128 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O107| O118
  O125 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O107| O118
  O122 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O108| O119
  O131 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O108| O119
  O128 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O110| O120
  O125 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O111| O121
  O120 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O111| O121
  O150 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O133| O144
  O151 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O133| O144
  O152 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O134| O145
  O144 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O134| O145
  O145 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O135| O146
  O153 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O135| O146
  O156 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O138| O147
  O157 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O138| O147
  O150 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O141| O148
  O159 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O141| O148
  O152 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O142| O149
  O148 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O142| O149
  O185 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O160| O176
  O186 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O160| O176
  O187 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O161| O177
  O176 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O161| O177
  O177 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O162| O178
  O188 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O162| O178
  O191 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O165| O179
  O192 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O165| O179
  O191 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O168| O180
  O191 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O168| O180
  O188 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O168| O180
  O185 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O169| O181
  O194 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O169| O181
  O191 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O171| O182
  O182 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O172| O183
  O188 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O172| O183
  O183 -.->|computed dependency / zero extension / unspecified to unspecified / c- / boundary O173| O184
  O223 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O200| O215
  O224 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O200| O215
  O225 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O201| O216
  O215 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O201| O216
  O216 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O202| O217
  O226 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O202| O217
  O229 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O205| O218
  O230 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O205| O218
  O229 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O208| O219
  O229 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O208| O219
  O226 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O208| O219
  O223 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O209| O220
  O232 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O209| O220
  O229 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O211| O221
  O221 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O212| O222
  O221 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O212| O222
  O233 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O212| O222
  O258 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O235| O250
  O259 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O235| O250
  O260 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O236| O251
  O250 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O236| O251
  O251 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O237| O252
  O261 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O237| O252
  O264 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O240| O253
  O265 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O240| O253
  O264 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O243| O254
  O264 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O243| O254
  O261 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O243| O254
  O258 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O244| O255
  O267 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O244| O255
  O264 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O246| O256
  O256 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O247| O257
  O256 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O247| O257
  O261 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O247| O257
  O21 -.->|call argument / call argument transfer / 0..64 to 0..64 / c16 / boundary O12| O269
  O21 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c16 / boundary O12| O269
  O20 -.->|call argument / call argument transfer / 0..32 to 0..32 / c17 / boundary O12| O270
  O20 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c17 / boundary O12| O270
  O56 -.->|call argument / call argument transfer / 0..64 to 0..64 / c18 / boundary O46| O269
  O56 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c18 / boundary O46| O269
  O55 -.->|call argument / call argument transfer / 0..32 to 0..32 / c19 / boundary O46| O270
  O55 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c19 / boundary O46| O270
  O54 -.->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c19 / boundary O46| O55
  O88 -.->|call argument / call argument transfer / 0..64 to 0..64 / c20 / boundary O79| O269
  O88 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c20 / boundary O79| O269
  O87 -.->|call argument / call argument transfer / 0..32 to 0..32 / c21 / boundary O79| O270
  O87 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c21 / boundary O79| O270
  O122 -.->|call argument / call argument transfer / 0..64 to 0..64 / c22 / boundary O112| O269
  O122 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c22 / boundary O112| O269
  O121 -.->|call argument / call argument transfer / 0..32 to 0..32 / c23 / boundary O112| O270
  O121 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c23 / boundary O112| O270
  O185 -.->|call argument / call argument transfer / 0..64 to 0..64 / c24 / boundary O174| O269
  O185 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c24 / boundary O174| O269
  O184 -.->|call argument / call argument transfer / 0..32 to 0..32 / c25 / boundary O174| O270
  O184 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c25 / boundary O174| O270
  O269 -.->|call argument / call argument transfer / 0..64 to 0..64 / c26 / boundary O196| O150
  O269 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c26 / boundary O196| O150
  O270 -.->|call argument / call argument transfer / 0..32 to 0..32 / c26 / boundary O196| O156
  O270 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c26 / boundary O196| O156
  O223 -.->|call argument / call argument transfer / 0..64 to 0..64 / c27 / boundary O213| O269
  O223 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c27 / boundary O213| O269
  O222 -.->|call argument / call argument transfer / 0..32 to 0..32 / c28 / boundary O213| O270
  O222 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c28 / boundary O213| O270
  O221 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c28 / boundary O213| O222
  O258 -.->|call argument / call argument transfer / 0..64 to 0..64 / c29 / boundary O248| O269
  O258 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c29 / boundary O248| O269
  O257 -.->|call argument / call argument transfer / 0..32 to 0..32 / c30 / boundary O248| O270
  O257 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c30 / boundary O248| O270
  O256 -.->|address expression / delta -1 bytes / address calculation / unspecified to unspecified / c30 / boundary O248| O257
  O21 -.->|same object / call argument transfer / 0..64 to 0..64 / c16 / boundary O12| O269
  O56 -.->|same object / call argument transfer / 0..64 to 0..64 / c18 / boundary O46| O269
  O88 -.->|same object / call argument transfer / 0..64 to 0..64 / c20 / boundary O79| O269
  O122 -.->|same object / call argument transfer / 0..64 to 0..64 / c22 / boundary O112| O269
  O185 -.->|same object / call argument transfer / 0..64 to 0..64 / c24 / boundary O174| O269
  O269 -.->|same object / call argument transfer / 0..64 to 0..64 / c26 / boundary O196| O150
  O223 -.->|same object / call argument transfer / 0..64 to 0..64 / c27 / boundary O213| O269
  O258 -.->|same object / call argument transfer / 0..64 to 0..64 / c29 / boundary O248| O269
  O21 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O14
  O21 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O19
  O56 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O34| O48
  O56 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O43| O53
  O88 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O68| O81
  O88 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O77| O86
  O122 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O100| O114
  O122 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c7 / boundary O109| O119
  O150 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O134| O144
  O150 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c9 / boundary O142| O148
  O185 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c10 / boundary O161| O176
  O185 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c11 / boundary O170| O181
  O223 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c12 / boundary O201| O215
  O223 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c13 / boundary O210| O220
  O258 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c14 / boundary O236| O250
  O258 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c15 / boundary O245| O255
  O21 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O14
  O21 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O14
  O21 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c16 / boundary O0| O14
  O21 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c33 / boundary O9| O19
  O21 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c34 / boundary O9| O19
  O21 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c35 / boundary O9| O19
  O56 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O33| O48
  O56 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O33| O48
  O56 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c18 / boundary O33| O48
  O56 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c38 / boundary O42| O53
  O56 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c39 / boundary O42| O53
  O56 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c40 / boundary O42| O53
  O88 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O67| O81
  O88 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O67| O81
  O88 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c20 / boundary O67| O81
  O88 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c43 / boundary O76| O86
  O88 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c44 / boundary O76| O86
  O88 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c45 / boundary O76| O86
  O122 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O99| O114
  O122 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c7 / boundary O99| O114
  O122 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c22 / boundary O99| O114
  O122 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c48 / boundary O108| O119
  O122 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c49 / boundary O108| O119
  O122 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c50 / boundary O108| O119
  O150 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O133| O144
  O150 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c9 / boundary O133| O144
  O150 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c26 / boundary O133| O144
  O150 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c53 / boundary O141| O148
  O150 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c54 / boundary O141| O148
  O150 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c55 / boundary O141| O148
  O185 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c10 / boundary O160| O176
  O185 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c11 / boundary O160| O176
  O185 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c24 / boundary O160| O176
  O185 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c58 / boundary O169| O181
  O185 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c59 / boundary O169| O181
  O185 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c60 / boundary O169| O181
  O223 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c12 / boundary O200| O215
  O223 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c13 / boundary O200| O215
  O223 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c27 / boundary O200| O215
  O223 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c63 / boundary O209| O220
  O223 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c64 / boundary O209| O220
  O223 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c65 / boundary O209| O220
  O258 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c14 / boundary O235| O250
  O258 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c15 / boundary O235| O250
  O258 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c29 / boundary O235| O250
  O258 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c68 / boundary O244| O255
  O258 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c69 / boundary O244| O255
  O258 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c70 / boundary O244| O255
  O21 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O14
  O21 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O14
  O21 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c16 / boundary O0| O14
  O21 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c33 / boundary O9| O19
  O21 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c34 / boundary O9| O19
  O21 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c35 / boundary O9| O19
  O56 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O33| O48
  O56 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O33| O48
  O56 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c18 / boundary O33| O48
  O56 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c38 / boundary O42| O53
  O56 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c39 / boundary O42| O53
  O56 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c40 / boundary O42| O53
  O88 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O67| O81
  O88 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O67| O81
  O88 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c20 / boundary O67| O81
  O88 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c43 / boundary O76| O86
  O88 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c44 / boundary O76| O86
  O88 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c45 / boundary O76| O86
  O122 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O99| O114
  O122 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c7 / boundary O99| O114
  O122 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c22 / boundary O99| O114
  O122 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c48 / boundary O108| O119
  O122 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c49 / boundary O108| O119
  O122 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c50 / boundary O108| O119
  O150 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O133| O144
  O150 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c9 / boundary O133| O144
  O150 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c26 / boundary O133| O144
  O150 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c53 / boundary O141| O148
  O150 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c54 / boundary O141| O148
  O150 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c55 / boundary O141| O148
  O185 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c10 / boundary O160| O176
  O185 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c11 / boundary O160| O176
  O185 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c24 / boundary O160| O176
  O185 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c58 / boundary O169| O181
  O185 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c59 / boundary O169| O181
  O185 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c60 / boundary O169| O181
  O223 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c12 / boundary O200| O215
  O223 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c13 / boundary O200| O215
  O223 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c27 / boundary O200| O215
  O223 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c63 / boundary O209| O220
  O223 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c64 / boundary O209| O220
  O223 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c65 / boundary O209| O220
  O258 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c14 / boundary O235| O250
  O258 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c15 / boundary O235| O250
  O258 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c29 / boundary O235| O250
  O258 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c68 / boundary O244| O255
  O258 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c69 / boundary O244| O255
  O258 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c70 / boundary O244| O255
  O52 -.->|type assignability / unspecified / unspecified to unspecified / c72 / boundary none| O149
  O85 -.->|type assignability / unspecified / unspecified to unspecified / c73 / boundary none| O149
  O219 -.->|type assignability / unspecified / unspecified to unspecified / c77 / boundary none| O149
  O254 -.->|type assignability / unspecified / unspecified to unspecified / c78 / boundary none| O149
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O21 | unspecified | O14 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O21 | unspecified | O19 | unspecified | 1 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 10 |
| address expression / delta +8 bytes | address calculation | O56 | unspecified | O48 | unspecified | 2 | `true` | must | 34 |
| address expression / delta +16 bytes | address calculation | O56 | unspecified | O53 | unspecified | 3 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | must | 43 |
| address expression / delta +8 bytes | address calculation | O88 | unspecified | O81 | unspecified | 4 | `true` | must | 68 |
| address expression / delta +16 bytes | address calculation | O88 | unspecified | O86 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 77 |
| address expression / delta +8 bytes | address calculation | O122 | unspecified | O114 | unspecified | 6 | `true` | must | 100 |
| address expression / delta +16 bytes | address calculation | O122 | unspecified | O119 | unspecified | 7 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | must | 109 |
| address expression / delta +8 bytes | address calculation | O150 | unspecified | O144 | unspecified | 8 | `true` | must | 134 |
| address expression / delta +16 bytes | address calculation | O150 | unspecified | O148 | unspecified | 9 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 142 |
| address expression / delta +8 bytes | address calculation | O185 | unspecified | O176 | unspecified | 10 | `true` | must | 161 |
| address expression / delta +16 bytes | address calculation | O185 | unspecified | O181 | unspecified | 11 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 170 |
| address expression / delta +8 bytes | address calculation | O223 | unspecified | O215 | unspecified | 12 | `true` | must | 201 |
| address expression / delta +16 bytes | address calculation | O223 | unspecified | O220 | unspecified | 13 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | must | 210 |
| address expression / delta +8 bytes | address calculation | O258 | unspecified | O250 | unspecified | 14 | `true` | must | 236 |
| address expression / delta +16 bytes | address calculation | O258 | unspecified | O255 | unspecified | 15 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | must | 245 |
| computed dependency | computed | O24 | [0,32) | O18 | [0,32) | - | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 8 |
| computed dependency | computed | O27 | [0,32) | O18 | [0,32) | - | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 8 |
| computed dependency | computed | O59 | [0,32) | O52 | [0,32) | - | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | must | 41 |
| computed dependency | computed | O62 | [0,32) | O52 | [0,32) | - | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | must | 41 |
| computed dependency | computed | O91 | [0,32) | O85 | [0,32) | - | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 75 |
| computed dependency | computed | O94 | [0,32) | O85 | [0,32) | - | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 75 |
| computed dependency | computed | O125 | [0,32) | O118 | [0,32) | - | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | must | 107 |
| computed dependency | computed | O128 | [0,32) | O118 | [0,32) | - | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | must | 107 |
| computed dependency | computed | O188 | [0,32) | O180 | [0,32) | - | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 168 |
| computed dependency | computed | O191 | [0,32) | O180 | [0,32) | - | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 168 |
| computed dependency | computed | O226 | [0,32) | O219 | [0,32) | - | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | must | 208 |
| computed dependency | computed | O229 | [0,32) | O219 | [0,32) | - | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | must | 208 |
| computed dependency | computed | O261 | [0,32) | O254 | [0,32) | - | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | must | 243 |
| computed dependency | computed | O264 | [0,32) | O254 | [0,32) | - | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | must | 243 |
| computed dependency | address calculation | O21 | unspecified | O14 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O22 | unspecified | O14 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O23 | unspecified | O15 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O14 | unspecified | O15 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O15 | unspecified | O16 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O24 | unspecified | O16 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O27 | unspecified | O17 | unspecified | - | `true` | may | 5 |
| computed dependency | computed | O28 | unspecified | O17 | unspecified | - | `true` | may | 5 |
| computed dependency | computed | O27 | unspecified | O18 | unspecified | - | `true` | may | 8 |
| semantic quantity | computed | O27 | unspecified | O18 | unspecified | - | `true` | hypothesis | 8 |
| computed dependency | computed | O24 | unspecified | O18 | unspecified | - | `true` | may | 8 |
| computed dependency | address calculation | O21 | unspecified | O19 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O30 | unspecified | O19 | unspecified | - | `true` | may | 9 |
| exact bits | exact identity | O31 | [0,32) | O20 | [0,32) | - | `true` | must | 11 |
| computed dependency | address calculation | O56 | unspecified | O48 | unspecified | - | `true` | may | 33 |
| computed dependency | address calculation | O57 | unspecified | O48 | unspecified | - | `true` | may | 33 |
| computed dependency | memory load | O58 | unspecified | O49 | unspecified | - | `true` | may | 34 |
| computed dependency | memory load | O48 | unspecified | O49 | unspecified | - | `true` | may | 34 |
| computed dependency | computed | O49 | unspecified | O50 | unspecified | - | `true` | may | 35 |
| computed dependency | computed | O59 | unspecified | O50 | unspecified | - | `true` | may | 35 |
| computed dependency | computed | O62 | unspecified | O51 | unspecified | - | `true` | may | 38 |
| computed dependency | computed | O63 | unspecified | O51 | unspecified | - | `true` | may | 38 |
| computed dependency | computed | O62 | unspecified | O52 | unspecified | - | `true` | may | 41 |
| semantic quantity | computed | O62 | unspecified | O52 | unspecified | - | `true` | hypothesis | 41 |
| computed dependency | computed | O59 | unspecified | O52 | unspecified | - | `true` | may | 41 |
| computed dependency | address calculation | O56 | unspecified | O53 | unspecified | - | `true` | may | 42 |
| computed dependency | address calculation | O65 | unspecified | O53 | unspecified | - | `true` | may | 42 |
| exact bits | exact identity | O62 | [0,32) | O54 | [0,32) | - | `true` | must | 44 |
| computed dependency | computed | O54 | unspecified | O55 | unspecified | - | `true` | may | 45 |
| semantic quantity | computed | O54 | unspecified | O55 | unspecified | - | `true` | hypothesis | 45 |
| computed dependency | computed | O59 | unspecified | O55 | unspecified | - | `true` | may | 45 |
| computed dependency | address calculation | O88 | unspecified | O81 | unspecified | - | `true` | may | 67 |
| computed dependency | address calculation | O89 | unspecified | O81 | unspecified | - | `true` | may | 67 |
| computed dependency | memory load | O90 | unspecified | O82 | unspecified | - | `true` | may | 68 |
| computed dependency | memory load | O81 | unspecified | O82 | unspecified | - | `true` | may | 68 |
| computed dependency | computed | O82 | unspecified | O83 | unspecified | - | `true` | may | 69 |
| computed dependency | computed | O91 | unspecified | O83 | unspecified | - | `true` | may | 69 |
| computed dependency | computed | O94 | unspecified | O84 | unspecified | - | `true` | may | 72 |
| computed dependency | computed | O95 | unspecified | O84 | unspecified | - | `true` | may | 72 |
| computed dependency | computed | O94 | unspecified | O85 | unspecified | - | `true` | may | 75 |
| semantic quantity | computed | O94 | unspecified | O85 | unspecified | - | `true` | hypothesis | 75 |
| computed dependency | computed | O91 | unspecified | O85 | unspecified | - | `true` | may | 75 |
| computed dependency | address calculation | O88 | unspecified | O86 | unspecified | - | `true` | may | 76 |
| computed dependency | address calculation | O97 | unspecified | O86 | unspecified | - | `true` | may | 76 |
| exact bits | exact identity | O94 | [0,32) | O87 | [0,32) | - | `true` | must | 78 |
| computed dependency | address calculation | O122 | unspecified | O114 | unspecified | - | `true` | may | 99 |
| computed dependency | address calculation | O123 | unspecified | O114 | unspecified | - | `true` | may | 99 |
| computed dependency | memory load | O124 | unspecified | O115 | unspecified | - | `true` | may | 100 |
| computed dependency | memory load | O114 | unspecified | O115 | unspecified | - | `true` | may | 100 |
| computed dependency | computed | O115 | unspecified | O116 | unspecified | - | `true` | may | 101 |
| computed dependency | computed | O125 | unspecified | O116 | unspecified | - | `true` | may | 101 |
| computed dependency | computed | O128 | unspecified | O117 | unspecified | - | `true` | may | 104 |
| computed dependency | computed | O129 | unspecified | O117 | unspecified | - | `true` | may | 104 |
| computed dependency | computed | O128 | unspecified | O118 | unspecified | - | `true` | may | 107 |
| semantic quantity | computed | O128 | unspecified | O118 | unspecified | - | `true` | hypothesis | 107 |
| computed dependency | computed | O125 | unspecified | O118 | unspecified | - | `true` | may | 107 |
| computed dependency | address calculation | O122 | unspecified | O119 | unspecified | - | `true` | may | 108 |
| computed dependency | address calculation | O131 | unspecified | O119 | unspecified | - | `true` | may | 108 |
| exact bits | exact identity | O128 | [0,32) | O120 | [0,32) | - | `true` | must | 110 |
| computed dependency | computed | O125 | unspecified | O121 | unspecified | - | `true` | may | 111 |
| computed dependency | computed | O120 | unspecified | O121 | unspecified | - | `true` | may | 111 |
| computed dependency | address calculation | O150 | unspecified | O144 | unspecified | - | `true` | may | 133 |
| computed dependency | address calculation | O151 | unspecified | O144 | unspecified | - | `true` | may | 133 |
| computed dependency | memory load | O152 | unspecified | O145 | unspecified | - | `true` | may | 134 |
| computed dependency | memory load | O144 | unspecified | O145 | unspecified | - | `true` | may | 134 |
| computed dependency | computed | O145 | unspecified | O146 | unspecified | - | `true` | may | 135 |
| computed dependency | computed | O153 | unspecified | O146 | unspecified | - | `true` | may | 135 |
| computed dependency | computed | O156 | unspecified | O147 | unspecified | - | `true` | may | 138 |
| computed dependency | computed | O157 | unspecified | O147 | unspecified | - | `true` | may | 138 |
| computed dependency | address calculation | O150 | unspecified | O148 | unspecified | - | `true` | may | 141 |
| computed dependency | address calculation | O159 | unspecified | O148 | unspecified | - | `true` | may | 141 |
| computed dependency | memory load | O152 | unspecified | O149 | unspecified | - | `true` | may | 142 |
| computed dependency | memory load | O148 | unspecified | O149 | unspecified | - | `true` | may | 142 |
| computed dependency | address calculation | O185 | unspecified | O176 | unspecified | - | `true` | may | 160 |
| computed dependency | address calculation | O186 | unspecified | O176 | unspecified | - | `true` | may | 160 |
| computed dependency | memory load | O187 | unspecified | O177 | unspecified | - | `true` | may | 161 |
| computed dependency | memory load | O176 | unspecified | O177 | unspecified | - | `true` | may | 161 |
| computed dependency | computed | O177 | unspecified | O178 | unspecified | - | `true` | may | 162 |
| computed dependency | computed | O188 | unspecified | O178 | unspecified | - | `true` | may | 162 |
| computed dependency | computed | O191 | unspecified | O179 | unspecified | - | `true` | may | 165 |
| computed dependency | computed | O192 | unspecified | O179 | unspecified | - | `true` | may | 165 |
| computed dependency | computed | O191 | unspecified | O180 | unspecified | - | `true` | may | 168 |
| semantic quantity | computed | O191 | unspecified | O180 | unspecified | - | `true` | hypothesis | 168 |
| computed dependency | computed | O188 | unspecified | O180 | unspecified | - | `true` | may | 168 |
| computed dependency | address calculation | O185 | unspecified | O181 | unspecified | - | `true` | may | 169 |
| computed dependency | address calculation | O194 | unspecified | O181 | unspecified | - | `true` | may | 169 |
| exact bits | exact identity | O191 | [0,32) | O182 | [0,32) | - | `true` | must | 171 |
| computed dependency | extraction | O182 | unspecified | O183 | unspecified | - | `true` | may | 172 |
| computed dependency | extraction | O188 | unspecified | O183 | unspecified | - | `true` | may | 172 |
| computed dependency | zero extension | O183 | unspecified | O184 | unspecified | - | `true` | may | 173 |
| computed dependency | address calculation | O223 | unspecified | O215 | unspecified | - | `true` | may | 200 |
| computed dependency | address calculation | O224 | unspecified | O215 | unspecified | - | `true` | may | 200 |
| computed dependency | memory load | O225 | unspecified | O216 | unspecified | - | `true` | may | 201 |
| computed dependency | memory load | O215 | unspecified | O216 | unspecified | - | `true` | may | 201 |
| computed dependency | computed | O216 | unspecified | O217 | unspecified | - | `true` | may | 202 |
| computed dependency | computed | O226 | unspecified | O217 | unspecified | - | `true` | may | 202 |
| computed dependency | computed | O229 | unspecified | O218 | unspecified | - | `true` | may | 205 |
| computed dependency | computed | O230 | unspecified | O218 | unspecified | - | `true` | may | 205 |
| computed dependency | computed | O229 | unspecified | O219 | unspecified | - | `true` | may | 208 |
| semantic quantity | computed | O229 | unspecified | O219 | unspecified | - | `true` | hypothesis | 208 |
| computed dependency | computed | O226 | unspecified | O219 | unspecified | - | `true` | may | 208 |
| computed dependency | address calculation | O223 | unspecified | O220 | unspecified | - | `true` | may | 209 |
| computed dependency | address calculation | O232 | unspecified | O220 | unspecified | - | `true` | may | 209 |
| exact bits | exact identity | O229 | [0,32) | O221 | [0,32) | - | `true` | must | 211 |
| computed dependency | computed | O221 | unspecified | O222 | unspecified | - | `true` | may | 212 |
| semantic quantity | computed | O221 | unspecified | O222 | unspecified | - | `true` | hypothesis | 212 |
| computed dependency | computed | O233 | unspecified | O222 | unspecified | - | `true` | may | 212 |
| computed dependency | address calculation | O258 | unspecified | O250 | unspecified | - | `true` | may | 235 |
| computed dependency | address calculation | O259 | unspecified | O250 | unspecified | - | `true` | may | 235 |
| computed dependency | memory load | O260 | unspecified | O251 | unspecified | - | `true` | may | 236 |
| computed dependency | memory load | O250 | unspecified | O251 | unspecified | - | `true` | may | 236 |
| computed dependency | computed | O251 | unspecified | O252 | unspecified | - | `true` | may | 237 |
| computed dependency | computed | O261 | unspecified | O252 | unspecified | - | `true` | may | 237 |
| computed dependency | computed | O264 | unspecified | O253 | unspecified | - | `true` | may | 240 |
| computed dependency | computed | O265 | unspecified | O253 | unspecified | - | `true` | may | 240 |
| computed dependency | computed | O264 | unspecified | O254 | unspecified | - | `true` | may | 243 |
| semantic quantity | computed | O264 | unspecified | O254 | unspecified | - | `true` | hypothesis | 243 |
| computed dependency | computed | O261 | unspecified | O254 | unspecified | - | `true` | may | 243 |
| computed dependency | address calculation | O258 | unspecified | O255 | unspecified | - | `true` | may | 244 |
| computed dependency | address calculation | O267 | unspecified | O255 | unspecified | - | `true` | may | 244 |
| exact bits | exact identity | O264 | [0,32) | O256 | [0,32) | - | `true` | must | 246 |
| computed dependency | computed | O256 | unspecified | O257 | unspecified | - | `true` | may | 247 |
| semantic quantity | computed | O256 | unspecified | O257 | unspecified | - | `true` | hypothesis | 247 |
| computed dependency | computed | O261 | unspecified | O257 | unspecified | - | `true` | may | 247 |
| call argument | call argument transfer | O21 | [0,64) | O269 | [0,64) | 16 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4)` | may | 12 |
| exact bits | call argument transfer | O21 | [0,64) | O269 | [0,64) | 16 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4)` | may | 12 |
| call argument | call argument transfer | O20 | [0,32) | O270 | [0,32) | 17 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | may | 12 |
| exact bits | call argument transfer | O20 | [0,32) | O270 | [0,32) | 17 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | may | 12 |
| call argument | call argument transfer | O56 | [0,64) | O269 | [0,64) | 18 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:6:4)` | may | 46 |
| exact bits | call argument transfer | O56 | [0,64) | O269 | [0,64) | 18 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:6:4)` | may | 46 |
| call argument | call argument transfer | O55 | [0,32) | O270 | [0,32) | 19 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | may | 46 |
| exact bits | call argument transfer | O55 | [0,32) | O270 | [0,32) | 19 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | may | 46 |
| address expression / delta +1 bytes | address calculation | O54 | unspecified | O55 | unspecified | 19 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | may | 46 |
| call argument | call argument transfer | O88 | [0,64) | O269 | [0,64) | 20 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4)` | may | 79 |
| exact bits | call argument transfer | O88 | [0,64) | O269 | [0,64) | 20 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4)` | may | 79 |
| call argument | call argument transfer | O87 | [0,32) | O270 | [0,32) | 21 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | may | 79 |
| exact bits | call argument transfer | O87 | [0,32) | O270 | [0,32) | 21 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | may | 79 |
| call argument | call argument transfer | O122 | [0,64) | O269 | [0,64) | 22 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967290:4)` | may | 112 |
| exact bits | call argument transfer | O122 | [0,64) | O269 | [0,64) | 22 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967290:4)` | may | 112 |
| call argument | call argument transfer | O121 | [0,32) | O270 | [0,32) | 23 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | may | 112 |
| exact bits | call argument transfer | O121 | [0,32) | O270 | [0,32) | 23 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | may | 112 |
| call argument | call argument transfer | O185 | [0,64) | O269 | [0,64) | 24 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4)` | may | 174 |
| exact bits | call argument transfer | O185 | [0,64) | O269 | [0,64) | 24 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4)` | may | 174 |
| call argument | call argument transfer | O184 | [0,32) | O270 | [0,32) | 25 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | may | 174 |
| exact bits | call argument transfer | O184 | [0,32) | O270 | [0,32) | 25 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | may | 174 |
| call argument | call argument transfer | O269 | [0,64) | O150 | [0,64) | 26 | `true` | may | 196 |
| exact bits | call argument transfer | O269 | [0,64) | O150 | [0,64) | 26 | `true` | may | 196 |
| call argument | call argument transfer | O270 | [0,32) | O156 | [0,32) | 26 | `true` | may | 196 |
| exact bits | call argument transfer | O270 | [0,32) | O156 | [0,32) | 26 | `true` | may | 196 |
| call argument | call argument transfer | O223 | [0,64) | O269 | [0,64) | 27 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967295:4)` | may | 213 |
| exact bits | call argument transfer | O223 | [0,64) | O269 | [0,64) | 27 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967295:4)` | may | 213 |
| call argument | call argument transfer | O222 | [0,32) | O270 | [0,32) | 28 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | may | 213 |
| exact bits | call argument transfer | O222 | [0,32) | O270 | [0,32) | 28 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | may | 213 |
| address expression / delta +8 bytes | address calculation | O221 | unspecified | O222 | unspecified | 28 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | may | 213 |
| call argument | call argument transfer | O258 | [0,64) | O269 | [0,64) | 29 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:8:4)` | may | 248 |
| exact bits | call argument transfer | O258 | [0,64) | O269 | [0,64) | 29 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:8:4)` | may | 248 |
| call argument | call argument transfer | O257 | [0,32) | O270 | [0,32) | 30 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | may | 248 |
| exact bits | call argument transfer | O257 | [0,32) | O270 | [0,32) | 30 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | may | 248 |
| address expression / delta -1 bytes | address calculation | O256 | unspecified | O257 | unspecified | 30 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | may | 248 |
| same object | call argument transfer | O21 | [0,64) | O269 | [0,64) | 16 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4)` | may | 12 |
| same object | call argument transfer | O56 | [0,64) | O269 | [0,64) | 18 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:6:4)` | may | 46 |
| same object | call argument transfer | O88 | [0,64) | O269 | [0,64) | 20 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4)` | may | 79 |
| same object | call argument transfer | O122 | [0,64) | O269 | [0,64) | 22 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967290:4)` | may | 112 |
| same object | call argument transfer | O185 | [0,64) | O269 | [0,64) | 24 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4)` | may | 174 |
| same object | call argument transfer | O269 | [0,64) | O150 | [0,64) | 26 | `true` | may | 196 |
| same object | call argument transfer | O223 | [0,64) | O269 | [0,64) | 27 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967295:4)` | may | 213 |
| same object | call argument transfer | O258 | [0,64) | O269 | [0,64) | 29 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:8:4)` | may | 248 |
| subobject / delta +8 bytes | address calculation | O21 | unspecified | O14 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +16 bytes | address calculation | O21 | unspecified | O19 | unspecified | 1 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 10 |
| subobject / delta +8 bytes | address calculation | O56 | unspecified | O48 | unspecified | 2 | `true` | must | 34 |
| subobject / delta +16 bytes | address calculation | O56 | unspecified | O53 | unspecified | 3 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | must | 43 |
| subobject / delta +8 bytes | address calculation | O88 | unspecified | O81 | unspecified | 4 | `true` | must | 68 |
| subobject / delta +16 bytes | address calculation | O88 | unspecified | O86 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 77 |
| subobject / delta +8 bytes | address calculation | O122 | unspecified | O114 | unspecified | 6 | `true` | must | 100 |
| subobject / delta +16 bytes | address calculation | O122 | unspecified | O119 | unspecified | 7 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | must | 109 |
| subobject / delta +8 bytes | address calculation | O150 | unspecified | O144 | unspecified | 8 | `true` | must | 134 |
| subobject / delta +16 bytes | address calculation | O150 | unspecified | O148 | unspecified | 9 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 142 |
| subobject / delta +8 bytes | address calculation | O185 | unspecified | O176 | unspecified | 10 | `true` | must | 161 |
| subobject / delta +16 bytes | address calculation | O185 | unspecified | O181 | unspecified | 11 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 170 |
| subobject / delta +8 bytes | address calculation | O223 | unspecified | O215 | unspecified | 12 | `true` | must | 201 |
| subobject / delta +16 bytes | address calculation | O223 | unspecified | O220 | unspecified | 13 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | must | 210 |
| subobject / delta +8 bytes | address calculation | O258 | unspecified | O250 | unspecified | 14 | `true` | must | 236 |
| subobject / delta +16 bytes | address calculation | O258 | unspecified | O255 | unspecified | 15 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | must | 245 |
| address expression / delta +8 bytes | address calculation | O21 | unspecified | O14 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O21 | unspecified | O14 | unspecified | 1 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 0 |
| address expression / delta +8 bytes | address calculation | O21 | unspecified | O14 | unspecified | 16 | `callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | may | 0 |
| address expression / delta +16 bytes | address calculation | O21 | unspecified | O19 | unspecified | 33 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 9 |
| address expression / delta +16 bytes | address calculation | O21 | unspecified | O19 | unspecified | 34 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 9 |
| address expression / delta +16 bytes | address calculation | O21 | unspecified | O19 | unspecified | 35 | `(callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | 9 |
| address expression / delta +8 bytes | address calculation | O56 | unspecified | O48 | unspecified | 2 | `true` | must | 33 |
| address expression / delta +8 bytes | address calculation | O56 | unspecified | O48 | unspecified | 3 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | must | 33 |
| address expression / delta +8 bytes | address calculation | O56 | unspecified | O48 | unspecified | 18 | `callsite(psm-function-sha256-v1-28c6f30133274d49a21e5dd97d3d08fb3420e1851bf9788f331baf65220447e6,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:6:4))` | may | 33 |
| address expression / delta +16 bytes | address calculation | O56 | unspecified | O53 | unspecified | 38 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | must | 42 |
| address expression / delta +16 bytes | address calculation | O56 | unspecified | O53 | unspecified | 39 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | must | 42 |
| address expression / delta +16 bytes | address calculation | O56 | unspecified | O53 | unspecified | 40 | `(callsite(psm-function-sha256-v1-28c6f30133274d49a21e5dd97d3d08fb3420e1851bf9788f331baf65220447e6,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4))` | may | 42 |
| address expression / delta +8 bytes | address calculation | O88 | unspecified | O81 | unspecified | 4 | `true` | must | 67 |
| address expression / delta +8 bytes | address calculation | O88 | unspecified | O81 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 67 |
| address expression / delta +8 bytes | address calculation | O88 | unspecified | O81 | unspecified | 20 | `callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | may | 67 |
| address expression / delta +16 bytes | address calculation | O88 | unspecified | O86 | unspecified | 43 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 76 |
| address expression / delta +16 bytes | address calculation | O88 | unspecified | O86 | unspecified | 44 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 76 |
| address expression / delta +16 bytes | address calculation | O88 | unspecified | O86 | unspecified | 45 | `(callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | 76 |
| address expression / delta +8 bytes | address calculation | O122 | unspecified | O114 | unspecified | 6 | `true` | must | 99 |
| address expression / delta +8 bytes | address calculation | O122 | unspecified | O114 | unspecified | 7 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | must | 99 |
| address expression / delta +8 bytes | address calculation | O122 | unspecified | O114 | unspecified | 22 | `callsite(psm-function-sha256-v1-716bfa341843af2343ea872def20913b80a8ca848e5e599587e08edc1c758296,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967290:4))` | may | 99 |
| address expression / delta +16 bytes | address calculation | O122 | unspecified | O119 | unspecified | 48 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | must | 108 |
| address expression / delta +16 bytes | address calculation | O122 | unspecified | O119 | unspecified | 49 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | must | 108 |
| address expression / delta +16 bytes | address calculation | O122 | unspecified | O119 | unspecified | 50 | `(callsite(psm-function-sha256-v1-716bfa341843af2343ea872def20913b80a8ca848e5e599587e08edc1c758296,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967290:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4))` | may | 108 |
| address expression / delta +8 bytes | address calculation | O150 | unspecified | O144 | unspecified | 8 | `true` | must | 133 |
| address expression / delta +8 bytes | address calculation | O150 | unspecified | O144 | unspecified | 9 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 133 |
| address expression / delta +8 bytes | address calculation | O150 | unspecified | O144 | unspecified | 26 | `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` | may | 133 |
| address expression / delta +16 bytes | address calculation | O150 | unspecified | O148 | unspecified | 53 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 141 |
| address expression / delta +16 bytes | address calculation | O150 | unspecified | O148 | unspecified | 54 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 141 |
| address expression / delta +16 bytes | address calculation | O150 | unspecified | O148 | unspecified | 55 | `(callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | 141 |
| address expression / delta +8 bytes | address calculation | O185 | unspecified | O176 | unspecified | 10 | `true` | must | 160 |
| address expression / delta +8 bytes | address calculation | O185 | unspecified | O176 | unspecified | 11 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 160 |
| address expression / delta +8 bytes | address calculation | O185 | unspecified | O176 | unspecified | 24 | `callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | may | 160 |
| address expression / delta +16 bytes | address calculation | O185 | unspecified | O181 | unspecified | 58 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 169 |
| address expression / delta +16 bytes | address calculation | O185 | unspecified | O181 | unspecified | 59 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 169 |
| address expression / delta +16 bytes | address calculation | O185 | unspecified | O181 | unspecified | 60 | `(callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | 169 |
| address expression / delta +8 bytes | address calculation | O223 | unspecified | O215 | unspecified | 12 | `true` | must | 200 |
| address expression / delta +8 bytes | address calculation | O223 | unspecified | O215 | unspecified | 13 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | must | 200 |
| address expression / delta +8 bytes | address calculation | O223 | unspecified | O215 | unspecified | 27 | `callsite(psm-function-sha256-v1-cb711a451552a6305b82b290d4b1c0297e165ed8c31d9d336ea83ceffe23ad66,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967295:4))` | may | 200 |
| address expression / delta +16 bytes | address calculation | O223 | unspecified | O220 | unspecified | 63 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | must | 209 |
| address expression / delta +16 bytes | address calculation | O223 | unspecified | O220 | unspecified | 64 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | must | 209 |
| address expression / delta +16 bytes | address calculation | O223 | unspecified | O220 | unspecified | 65 | `(callsite(psm-function-sha256-v1-cb711a451552a6305b82b290d4b1c0297e165ed8c31d9d336ea83ceffe23ad66,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967295:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4))` | may | 209 |
| address expression / delta +8 bytes | address calculation | O258 | unspecified | O250 | unspecified | 14 | `true` | must | 235 |
| address expression / delta +8 bytes | address calculation | O258 | unspecified | O250 | unspecified | 15 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | must | 235 |
| address expression / delta +8 bytes | address calculation | O258 | unspecified | O250 | unspecified | 29 | `callsite(psm-function-sha256-v1-fedf6ffcd60701cb88984a5fa6ece0cbfc09b80c9b8d476895a38b852d3e2e5b,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:8:4))` | may | 235 |
| address expression / delta +16 bytes | address calculation | O258 | unspecified | O255 | unspecified | 68 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | must | 244 |
| address expression / delta +16 bytes | address calculation | O258 | unspecified | O255 | unspecified | 69 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | must | 244 |
| address expression / delta +16 bytes | address calculation | O258 | unspecified | O255 | unspecified | 70 | `(callsite(psm-function-sha256-v1-fedf6ffcd60701cb88984a5fa6ece0cbfc09b80c9b8d476895a38b852d3e2e5b,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:8:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4))` | may | 244 |
| subobject / delta +8 bytes | address calculation | O21 | unspecified | O14 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O21 | unspecified | O14 | unspecified | 1 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 0 |
| subobject / delta +8 bytes | address calculation | O21 | unspecified | O14 | unspecified | 16 | `callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | may | 0 |
| subobject / delta +16 bytes | address calculation | O21 | unspecified | O19 | unspecified | 33 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 9 |
| subobject / delta +16 bytes | address calculation | O21 | unspecified | O19 | unspecified | 34 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 9 |
| subobject / delta +16 bytes | address calculation | O21 | unspecified | O19 | unspecified | 35 | `(callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | 9 |
| subobject / delta +8 bytes | address calculation | O56 | unspecified | O48 | unspecified | 2 | `true` | must | 33 |
| subobject / delta +8 bytes | address calculation | O56 | unspecified | O48 | unspecified | 3 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | must | 33 |
| subobject / delta +8 bytes | address calculation | O56 | unspecified | O48 | unspecified | 18 | `callsite(psm-function-sha256-v1-28c6f30133274d49a21e5dd97d3d08fb3420e1851bf9788f331baf65220447e6,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:6:4))` | may | 33 |
| subobject / delta +16 bytes | address calculation | O56 | unspecified | O53 | unspecified | 38 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | must | 42 |
| subobject / delta +16 bytes | address calculation | O56 | unspecified | O53 | unspecified | 39 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | must | 42 |
| subobject / delta +16 bytes | address calculation | O56 | unspecified | O53 | unspecified | 40 | `(callsite(psm-function-sha256-v1-28c6f30133274d49a21e5dd97d3d08fb3420e1851bf9788f331baf65220447e6,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4))` | may | 42 |
| subobject / delta +8 bytes | address calculation | O88 | unspecified | O81 | unspecified | 4 | `true` | must | 67 |
| subobject / delta +8 bytes | address calculation | O88 | unspecified | O81 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 67 |
| subobject / delta +8 bytes | address calculation | O88 | unspecified | O81 | unspecified | 20 | `callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | may | 67 |
| subobject / delta +16 bytes | address calculation | O88 | unspecified | O86 | unspecified | 43 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 76 |
| subobject / delta +16 bytes | address calculation | O88 | unspecified | O86 | unspecified | 44 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 76 |
| subobject / delta +16 bytes | address calculation | O88 | unspecified | O86 | unspecified | 45 | `(callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | 76 |
| subobject / delta +8 bytes | address calculation | O122 | unspecified | O114 | unspecified | 6 | `true` | must | 99 |
| subobject / delta +8 bytes | address calculation | O122 | unspecified | O114 | unspecified | 7 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | must | 99 |
| subobject / delta +8 bytes | address calculation | O122 | unspecified | O114 | unspecified | 22 | `callsite(psm-function-sha256-v1-716bfa341843af2343ea872def20913b80a8ca848e5e599587e08edc1c758296,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967290:4))` | may | 99 |
| subobject / delta +16 bytes | address calculation | O122 | unspecified | O119 | unspecified | 48 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | must | 108 |
| subobject / delta +16 bytes | address calculation | O122 | unspecified | O119 | unspecified | 49 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4)` | must | 108 |
| subobject / delta +16 bytes | address calculation | O122 | unspecified | O119 | unspecified | 50 | `(callsite(psm-function-sha256-v1-716bfa341843af2343ea872def20913b80a8ca848e5e599587e08edc1c758296,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967290:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967290:4))` | may | 108 |
| subobject / delta +8 bytes | address calculation | O150 | unspecified | O144 | unspecified | 8 | `true` | must | 133 |
| subobject / delta +8 bytes | address calculation | O150 | unspecified | O144 | unspecified | 9 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 133 |
| subobject / delta +8 bytes | address calculation | O150 | unspecified | O144 | unspecified | 26 | `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` | may | 133 |
| subobject / delta +16 bytes | address calculation | O150 | unspecified | O148 | unspecified | 53 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 141 |
| subobject / delta +16 bytes | address calculation | O150 | unspecified | O148 | unspecified | 54 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 141 |
| subobject / delta +16 bytes | address calculation | O150 | unspecified | O148 | unspecified | 55 | `(callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | 141 |
| subobject / delta +8 bytes | address calculation | O185 | unspecified | O176 | unspecified | 10 | `true` | must | 160 |
| subobject / delta +8 bytes | address calculation | O185 | unspecified | O176 | unspecified | 11 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 160 |
| subobject / delta +8 bytes | address calculation | O185 | unspecified | O176 | unspecified | 24 | `callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | may | 160 |
| subobject / delta +16 bytes | address calculation | O185 | unspecified | O181 | unspecified | 58 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 169 |
| subobject / delta +16 bytes | address calculation | O185 | unspecified | O181 | unspecified | 59 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 169 |
| subobject / delta +16 bytes | address calculation | O185 | unspecified | O181 | unspecified | 60 | `(callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | 169 |
| subobject / delta +8 bytes | address calculation | O223 | unspecified | O215 | unspecified | 12 | `true` | must | 200 |
| subobject / delta +8 bytes | address calculation | O223 | unspecified | O215 | unspecified | 13 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | must | 200 |
| subobject / delta +8 bytes | address calculation | O223 | unspecified | O215 | unspecified | 27 | `callsite(psm-function-sha256-v1-cb711a451552a6305b82b290d4b1c0297e165ed8c31d9d336ea83ceffe23ad66,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967295:4))` | may | 200 |
| subobject / delta +16 bytes | address calculation | O223 | unspecified | O220 | unspecified | 63 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | must | 209 |
| subobject / delta +16 bytes | address calculation | O223 | unspecified | O220 | unspecified | 64 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | must | 209 |
| subobject / delta +16 bytes | address calculation | O223 | unspecified | O220 | unspecified | 65 | `(callsite(psm-function-sha256-v1-cb711a451552a6305b82b290d4b1c0297e165ed8c31d9d336ea83ceffe23ad66,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:4294967295:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4))` | may | 209 |
| subobject / delta +8 bytes | address calculation | O258 | unspecified | O250 | unspecified | 14 | `true` | must | 235 |
| subobject / delta +8 bytes | address calculation | O258 | unspecified | O250 | unspecified | 15 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | must | 235 |
| subobject / delta +8 bytes | address calculation | O258 | unspecified | O250 | unspecified | 29 | `callsite(psm-function-sha256-v1-fedf6ffcd60701cb88984a5fa6ece0cbfc09b80c9b8d476895a38b852d3e2e5b,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:8:4))` | may | 235 |
| subobject / delta +16 bytes | address calculation | O258 | unspecified | O255 | unspecified | 68 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | must | 244 |
| subobject / delta +16 bytes | address calculation | O258 | unspecified | O255 | unspecified | 69 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | must | 244 |
| subobject / delta +16 bytes | address calculation | O258 | unspecified | O255 | unspecified | 70 | `(callsite(psm-function-sha256-v1-fedf6ffcd60701cb88984a5fa6ece0cbfc09b80c9b8d476895a38b852d3e2e5b,op=14) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:8:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4))` | may | 244 |
| type assignability | unspecified | O52 | unspecified | O149 | unspecified | 72 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:6:4)` | may | - |
| type assignability | unspecified | O85 | unspecified | O149 | unspecified | 73 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | may | - |
| type assignability | unspecified | O219 | unspecified | O149 | unspecified | 77 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:4294967295:4)` | may | - |
| type assignability | unspecified | O254 | unspecified | O149 | unspecified | 78 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:8:4)` | may | - |

## Independent machine oracle

### MUST

- The matching scalar selector is rebased through the caller-to-relay and relay-to-reader argument edges.
- The changed actual does not inherit the pre-call selector predicate even though its caller path retains the guard.
- SUBPIECE of byte one followed by INT_ZEXT remains in the canonical DFG and does not join the original selector's exact-value group.
- Affine actuals are not exact aliases; supported INT_ADD/INT_SUB operations participate only in equality rebasing and are retained as provenance.
- Width-aware modular arithmetic recognizes UINT32_MAX + 8 as selector value 7 at the reader.
- The reversed 1 - selector route is not treated as selector - constant even though this chosen input wraps to 7.
- The accepted relations remain MAY type assignability and carry both scalar call-boundary proofs.

### MAY

- The changed-selector and partial-extraction callers do not receive a projected field-slot type relation.

### MUST NOT

- The fixture does not infer a nominal class identity from the discriminator or the field-slot relation.

## Unresolved frontiers

- **no_caller_for_implicit_entry** at `scalar_guard_changed_actual_caller/O11`: Backward transparent value flow could not reach a complete source for the stored value.
- **no_caller_for_implicit_entry** at `scalar_guard_affine_actual_caller/O11`: Backward transparent value flow could not reach a complete source for the stored value.
- **no_caller_for_implicit_entry** at `scalar_guard_matching_caller/O11`: Backward transparent value flow could not reach a complete source for the stored value.
- **no_caller_for_implicit_entry** at `scalar_guard_reversed_affine_actual_caller/O11`: Backward transparent value flow could not reach a complete source for the stored value.
- **no_caller_for_implicit_entry** at `scalar_guard_computed_actual_caller/O11`: Backward transparent value flow could not reach a complete source for the stored value.
- **no_caller_for_implicit_entry** at `scalar_guard_wrapping_affine_actual_caller/O11`: Backward transparent value flow could not reach a complete source for the stored value.
- **no_caller_for_implicit_entry** at `scalar_guard_subtractive_affine_actual_caller/O11`: Backward transparent value flow could not reach a complete source for the stored value.
- **guarded_interprocedural_field_slot_type_constraint_unsupported** at `scalar_guarded_payload_reader/V6` / G24: An exact projected field crosses a function-local guard that the complete typed caller context does not prove after rebasing exact field operands and full-width scalar ABI operands across every call hop. Scalar argument mappings must be unique for the exact callsite and invocation context. Field and call-boundary provenance remain available, but field-slot type compatibility is withheld. Guard normalization detail: caller context does not imply a required source guard.
