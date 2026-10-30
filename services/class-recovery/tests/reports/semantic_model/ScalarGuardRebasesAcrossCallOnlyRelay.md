# ScalarGuardRebasesAcrossCallOnlyRelay

A guarded reader requires both an object discriminator and a scalar ABI selector. One caller passes the guarded selector unchanged through a call-only relay, another overwrites it, and a third extracts byte one and zero-extends it back to the ABI width. Only the exact full-width call-argument route may create a MAY field type constraint; the computed route must remain distinct and retain an explicit frontier.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `scalar-guard-exact-call-rebase-v1` |
| Model identity | `psm-model-sha256-v24-faa42ad06b03d3d9063ceda99e76e7137cfcad30844dc53e737a64c0b6ca9d65` |
| Rule set | `program-semantic-model.rules.v45` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 5 / 57 / 75 |
| Symbolic implicit-entry ports | 2 |
| Memory accesses / transparent queries | 8 / 3 |
| Current memory-state facts | 0 |
| Call input / return queries | 8 / 0 |
| Relations / fields / type uses / frontiers | 148 / 16 / 151 / 4 |
| Source instructions / exact encodings / observed bytes | 36 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `scalar_guard_changed_actual_caller` | 0 / 9 | 0 B | partial | `unavailable` | 0 |
| `scalar_guard_matching_caller` | 0 / 9 | 0 B | partial | `unavailable` | 0 |
| `scalar_guarded_payload_reader` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `scalar_guard_computed_actual_caller` | 0 / 11 | 0 B | partial | `unavailable` | 0 |
| `scalar_guarded_payload_relay` | 0 / 2 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `scalar_guard_changed_actual_caller` at `ram:0x847400` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scalar_guard_matching_caller` at `ram:0x847300` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scalar_guarded_payload_reader` at `ram:0x847100` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scalar_guard_computed_actual_caller` at `ram:0x847500` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scalar_guarded_payload_relay` at `ram:0x847200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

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
| ram:0x847406 | 0 | COPY | register:0x10:4 | const:0x8:4 |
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

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O20 (F0/V7), O31 (F0/V18) |
| 1 | O53 (F1/V7), O60 (F1/V14) |
| 2 | O114 (F3/V7), O123 (F3/V16) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O18, O27 | `integer.constant.quantity_update.v1` |
| 1 | O20, O31 | `copy.same-width.bits.v1` |
| 2 | O51, O53, O60 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 3 | O112, O114, O123 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G0 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(value:v2[unique:8680712:4] == const:1:4 && register:16:4 == const:7:4)` | may | prior row #8 / original machine field #4 / source guard context C4 `true` via call O13 / actual O8 / delta 0 |
| G0 | 16 | 4 bytes | whole access |  | read | integer (32 bits, may, C36: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)) | `(value:v2[unique:8680712:4] == const:1:4 && register:16:4 == const:7:4)` | may | prior row #9 / original machine field #5 / source guard context C37 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` via call O13 / actual O8 / delta 0 |
| G0 | 16 | 4 bytes | whole access |  | write | integer (32 bits, must) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(value:v2[unique:8680456:4] == const:1:4 && register:16:4 == const:7:4)` | may | prior row #8 / original machine field #4 / source guard context C4 `true` via call O13 / actual O8 / delta 0 |
| G1 | 16 | 4 bytes | whole access |  | read | integer (32 bits, may, C36: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)) | `(value:v2[unique:8680456:4] == const:1:4 && register:16:4 == const:7:4)` | may | prior row #9 / original machine field #5 / source guard context C37 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` via call O13 / actual O8 / delta 0 |
| G1 | 16 | 4 bytes | whole access |  | write | integer (32 bits, must) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | machine observation |
| G2 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G2 | 16 | 4 bytes | whole access |  | read | integer (32 bits, may, C36: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | machine observation |
| G3 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(value:v2[unique:8680968:4] == const:1:4 && register:16:4 == const:7:4)` | may | prior row #8 / original machine field #4 / source guard context C4 `true` via call O15 / actual O10 / delta 0 |
| G3 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G3 | 16 | 4 bytes | whole access |  | read | integer (32 bits, may, C36: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)) | `(value:v2[unique:8680968:4] == const:1:4 && register:16:4 == const:7:4)` | may | prior row #9 / original machine field #5 / source guard context C37 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` via call O15 / actual O10 / delta 0 |
| G3 | 16 | 4 bytes | whole access |  | write | integer (32 bits, must) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | machine observation |
| G12 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | may | prior row #4 / original machine field #4 / source guard context C4 `true` via call O1 / actual O9223372036854775940 / delta 0 |
| G12 | 16 | 4 bytes | whole access |  | read | integer (32 bits, may, C36: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)) | `true` | may | prior row #5 / original machine field #5 / source guard context C37 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` via call O1 / actual O9223372036854775940 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G1, G3 | 2 | yes | +0x8/4B / R / integer<br>+0x10/4B / RW / integer | F0, F1, F2, F3, F6, F7, F10, F11, F12, F13, F14, F15 |
| S1 | G2, G12 | 2 | yes | +0x8/4B / R / integer<br>+0x10/4B / R / integer | F4, F5, F8, F9 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | lower alternative | none | must | C0 / `true` | `O1 (scalar_guard_changed_actual_caller / op2)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | upper requirement | none | must | C0 / `true` | `O1 (scalar_guard_changed_actual_caller / op2)` |
| `O14 (scalar_guard_changed_actual_caller / V1)` | data pointer | 64 bits | lower alternative | none | must | C0 / `true` | `O1 (scalar_guard_changed_actual_caller / op2)` |
| `O14 (scalar_guard_changed_actual_caller / V1)` | data pointer | 64 bits | upper requirement | none | must | C0 / `true` | `O1 (scalar_guard_changed_actual_caller / op2)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | lower alternative | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O10 (scalar_guard_changed_actual_caller / op11)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | upper requirement | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O10 (scalar_guard_changed_actual_caller / op11)` |
| `O19 (scalar_guard_changed_actual_caller / V6)` | data pointer | 64 bits | lower alternative | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O10 (scalar_guard_changed_actual_caller / op11)` |
| `O19 (scalar_guard_changed_actual_caller / V6)` | data pointer | 64 bits | upper requirement | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O10 (scalar_guard_changed_actual_caller / op11)` |
| `O54 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | lower alternative | none | must | C2 / `true` | `O34 (scalar_guard_matching_caller / op2)` |
| `O54 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | upper requirement | none | must | C2 / `true` | `O34 (scalar_guard_matching_caller / op2)` |
| `O47 (scalar_guard_matching_caller / V1)` | data pointer | 64 bits | lower alternative | none | must | C2 / `true` | `O34 (scalar_guard_matching_caller / op2)` |
| `O47 (scalar_guard_matching_caller / V1)` | data pointer | 64 bits | upper requirement | none | must | C2 / `true` | `O34 (scalar_guard_matching_caller / op2)` |
| `O54 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | lower alternative | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O43 (scalar_guard_matching_caller / op11)` |
| `O54 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | upper requirement | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O43 (scalar_guard_matching_caller / op11)` |
| `O52 (scalar_guard_matching_caller / V6)` | data pointer | 64 bits | lower alternative | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O43 (scalar_guard_matching_caller / op11)` |
| `O52 (scalar_guard_matching_caller / V6)` | data pointer | 64 bits | upper requirement | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O43 (scalar_guard_matching_caller / op11)` |
| `O82 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | lower alternative | none | must | C4 / `true` | `O66 (scalar_guarded_payload_reader / op2)` |
| `O82 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | upper requirement | none | must | C4 / `true` | `O66 (scalar_guarded_payload_reader / op2)` |
| `O76 (scalar_guarded_payload_reader / V1)` | data pointer | 64 bits | lower alternative | none | must | C4 / `true` | `O66 (scalar_guarded_payload_reader / op2)` |
| `O76 (scalar_guarded_payload_reader / V1)` | data pointer | 64 bits | upper requirement | none | must | C4 / `true` | `O66 (scalar_guarded_payload_reader / op2)` |
| `O82 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | lower alternative | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O74 (scalar_guarded_payload_reader / op10)` |
| `O82 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | upper requirement | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O74 (scalar_guarded_payload_reader / op10)` |
| `O80 (scalar_guarded_payload_reader / V5)` | data pointer | 64 bits | lower alternative | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O74 (scalar_guarded_payload_reader / op10)` |
| `O80 (scalar_guarded_payload_reader / V5)` | data pointer | 64 bits | upper requirement | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O74 (scalar_guarded_payload_reader / op10)` |
| `O117 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | lower alternative | none | must | C6 / `true` | `O93 (scalar_guard_computed_actual_caller / op2)` |
| `O117 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | upper requirement | none | must | C6 / `true` | `O93 (scalar_guard_computed_actual_caller / op2)` |
| `O108 (scalar_guard_computed_actual_caller / V1)` | data pointer | 64 bits | lower alternative | none | must | C6 / `true` | `O93 (scalar_guard_computed_actual_caller / op2)` |
| `O108 (scalar_guard_computed_actual_caller / V1)` | data pointer | 64 bits | upper requirement | none | must | C6 / `true` | `O93 (scalar_guard_computed_actual_caller / op2)` |
| `O117 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | lower alternative | none | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O102 (scalar_guard_computed_actual_caller / op11)` |
| `O117 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | upper requirement | none | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O102 (scalar_guard_computed_actual_caller / op11)` |
| `O113 (scalar_guard_computed_actual_caller / V6)` | data pointer | 64 bits | lower alternative | none | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O102 (scalar_guard_computed_actual_caller / op11)` |
| `O113 (scalar_guard_computed_actual_caller / V6)` | data pointer | 64 bits | upper requirement | none | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O102 (scalar_guard_computed_actual_caller / op11)` |
| `O16 (scalar_guard_changed_actual_caller / V3)` | boolean | 8 bits | lower alternative | none | must | - | `O2 (scalar_guard_changed_actual_caller / op3)` |
| `O15 (scalar_guard_changed_actual_caller / V2)` | integer | 32 bits | upper requirement | none | must | - | `O2 (scalar_guard_changed_actual_caller / op3)` |
| `O16 (scalar_guard_changed_actual_caller / V3)` | boolean | 8 bits | upper requirement | none | must | - | `O3 (scalar_guard_changed_actual_caller / op4)` |
| `O17 (scalar_guard_changed_actual_caller / V4)` | boolean | 8 bits | lower alternative | none | must | - | `O5 (scalar_guard_changed_actual_caller / op6)` |
| `O27 (scalar_guard_changed_actual_caller / V14)` | integer | 32 bits | upper requirement | none | must | - | `O5 (scalar_guard_changed_actual_caller / op6)` |
| `O17 (scalar_guard_changed_actual_caller / V4)` | boolean | 8 bits | upper requirement | none | must | - | `O6 (scalar_guard_changed_actual_caller / op7)` |
| `O18 (scalar_guard_changed_actual_caller / V5)` | integer | 32 bits | lower alternative | none | must | - | `O8 (scalar_guard_changed_actual_caller / op9)` |
| `O27 (scalar_guard_changed_actual_caller / V14)` | integer | 32 bits | upper requirement | none | must | - | `O8 (scalar_guard_changed_actual_caller / op9)` |
| `O14 (scalar_guard_changed_actual_caller / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C0 / `true` | `O1 (scalar_guard_changed_actual_caller / op2)` |
| `O19 (scalar_guard_changed_actual_caller / V6)` | data pointer | 64 bits | upper requirement | write pointee | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O10 (scalar_guard_changed_actual_caller / op11)` |
| `O32 (scalar_guard_changed_actual_caller / V19)` | code pointer | unspecified | upper requirement | none | must | - | `O12 (scalar_guard_changed_actual_caller / op13)` |
| `O49 (scalar_guard_matching_caller / V3)` | boolean | 8 bits | lower alternative | none | must | - | `O35 (scalar_guard_matching_caller / op3)` |
| `O48 (scalar_guard_matching_caller / V2)` | integer | 32 bits | upper requirement | none | must | - | `O35 (scalar_guard_matching_caller / op3)` |
| `O49 (scalar_guard_matching_caller / V3)` | boolean | 8 bits | upper requirement | none | must | - | `O36 (scalar_guard_matching_caller / op4)` |
| `O50 (scalar_guard_matching_caller / V4)` | boolean | 8 bits | lower alternative | none | must | - | `O38 (scalar_guard_matching_caller / op6)` |
| `O60 (scalar_guard_matching_caller / V14)` | integer | 32 bits | upper requirement | none | must | - | `O38 (scalar_guard_matching_caller / op6)` |
| `O50 (scalar_guard_matching_caller / V4)` | boolean | 8 bits | upper requirement | none | must | - | `O39 (scalar_guard_matching_caller / op7)` |
| `O51 (scalar_guard_matching_caller / V5)` | integer | 32 bits | lower alternative | none | must | - | `O41 (scalar_guard_matching_caller / op9)` |
| `O60 (scalar_guard_matching_caller / V14)` | integer | 32 bits | upper requirement | none | must | - | `O41 (scalar_guard_matching_caller / op9)` |
| `O47 (scalar_guard_matching_caller / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C2 / `true` | `O34 (scalar_guard_matching_caller / op2)` |
| `O52 (scalar_guard_matching_caller / V6)` | data pointer | 64 bits | upper requirement | write pointee | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O43 (scalar_guard_matching_caller / op11)` |
| `O64 (scalar_guard_matching_caller / V18)` | code pointer | unspecified | upper requirement | none | must | - | `O45 (scalar_guard_matching_caller / op13)` |
| `O78 (scalar_guarded_payload_reader / V3)` | boolean | 8 bits | lower alternative | none | must | - | `O67 (scalar_guarded_payload_reader / op3)` |
| `O77 (scalar_guarded_payload_reader / V2)` | integer | 32 bits | upper requirement | none | must | - | `O67 (scalar_guarded_payload_reader / op3)` |
| `O78 (scalar_guarded_payload_reader / V3)` | boolean | 8 bits | upper requirement | none | must | - | `O68 (scalar_guarded_payload_reader / op4)` |
| `O79 (scalar_guarded_payload_reader / V4)` | boolean | 8 bits | lower alternative | none | must | - | `O70 (scalar_guarded_payload_reader / op6)` |
| `O88 (scalar_guarded_payload_reader / V13)` | integer | 32 bits | upper requirement | none | must | - | `O70 (scalar_guarded_payload_reader / op6)` |
| `O79 (scalar_guarded_payload_reader / V4)` | boolean | 8 bits | upper requirement | none | must | - | `O71 (scalar_guarded_payload_reader / op7)` |
| `O76 (scalar_guarded_payload_reader / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C4 / `true` | `O66 (scalar_guarded_payload_reader / op2)` |
| `O80 (scalar_guarded_payload_reader / V5)` | data pointer | 64 bits | upper requirement | read pointee | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O74 (scalar_guarded_payload_reader / op10)` |
| `O110 (scalar_guard_computed_actual_caller / V3)` | boolean | 8 bits | lower alternative | none | must | - | `O94 (scalar_guard_computed_actual_caller / op3)` |
| `O109 (scalar_guard_computed_actual_caller / V2)` | integer | 32 bits | upper requirement | none | must | - | `O94 (scalar_guard_computed_actual_caller / op3)` |
| `O110 (scalar_guard_computed_actual_caller / V3)` | boolean | 8 bits | upper requirement | none | must | - | `O95 (scalar_guard_computed_actual_caller / op4)` |
| `O111 (scalar_guard_computed_actual_caller / V4)` | boolean | 8 bits | lower alternative | none | must | - | `O97 (scalar_guard_computed_actual_caller / op6)` |
| `O123 (scalar_guard_computed_actual_caller / V16)` | integer | 32 bits | upper requirement | none | must | - | `O97 (scalar_guard_computed_actual_caller / op6)` |
| `O111 (scalar_guard_computed_actual_caller / V4)` | boolean | 8 bits | upper requirement | none | must | - | `O98 (scalar_guard_computed_actual_caller / op7)` |
| `O112 (scalar_guard_computed_actual_caller / V5)` | integer | 32 bits | lower alternative | none | must | - | `O100 (scalar_guard_computed_actual_caller / op9)` |
| `O123 (scalar_guard_computed_actual_caller / V16)` | integer | 32 bits | upper requirement | none | must | - | `O100 (scalar_guard_computed_actual_caller / op9)` |
| `O116 (scalar_guard_computed_actual_caller / V9)` | integer | 32 bits | lower alternative | none | must | - | `O105 (scalar_guard_computed_actual_caller / op14)` |
| `O115 (scalar_guard_computed_actual_caller / V8)` | integer | 8 bits | upper requirement | none | must | - | `O105 (scalar_guard_computed_actual_caller / op14)` |
| `O108 (scalar_guard_computed_actual_caller / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C6 / `true` | `O93 (scalar_guard_computed_actual_caller / op2)` |
| `O113 (scalar_guard_computed_actual_caller / V6)` | data pointer | 64 bits | upper requirement | write pointee | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O102 (scalar_guard_computed_actual_caller / op11)` |
| `O127 (scalar_guard_computed_actual_caller / V20)` | code pointer | unspecified | upper requirement | none | must | - | `O106 (scalar_guard_computed_actual_caller / op15)` |
| `O130 (scalar_guarded_payload_relay / V1)` | code pointer | unspecified | upper requirement | none | must | - | `O128 (scalar_guarded_payload_relay / op1)` |
| `O132 (scalar_guarded_payload_relay / V9223372036854775940)` | data pointer | 64 bits | lower alternative | none | may | C8 / `callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O12 (scalar_guard_changed_actual_caller / op13)` |
| `O132 (scalar_guarded_payload_relay / V9223372036854775940)` | data pointer | 64 bits | lower alternative | none | may | C10 / `callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O45 (scalar_guard_matching_caller / op13)` |
| `O132 (scalar_guarded_payload_relay / V9223372036854775940)` | data pointer | 64 bits | upper requirement | none | may | C14 / `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` | `O128 (scalar_guarded_payload_relay / op1)` |
| `O132 (scalar_guarded_payload_relay / V9223372036854775940)` | data pointer | 64 bits | lower alternative | none | may | C12 / `callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O106 (scalar_guard_computed_actual_caller / op15)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | upper requirement | read pointee | must | C0 / `true` | `O1 (scalar_guard_changed_actual_caller / op2)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | upper requirement | write pointee | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O10 (scalar_guard_changed_actual_caller / op11)` |
| `O54 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | upper requirement | read pointee | must | C2 / `true` | `O34 (scalar_guard_matching_caller / op2)` |
| `O54 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | upper requirement | write pointee | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O43 (scalar_guard_matching_caller / op11)` |
| `O82 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C4 / `true` | `O66 (scalar_guarded_payload_reader / op2)` |
| `O82 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O74 (scalar_guarded_payload_reader / op10)` |
| `O117 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | upper requirement | read pointee | must | C6 / `true` | `O93 (scalar_guard_computed_actual_caller / op2)` |
| `O117 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | upper requirement | write pointee | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O102 (scalar_guard_computed_actual_caller / op11)` |
| `O82 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | lower alternative | none | may | C14 / `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` | `O128 (scalar_guarded_payload_relay / op1)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | upper requirement | none | may | C8 / `callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O12 (scalar_guard_changed_actual_caller / op13)` |
| `O54 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | upper requirement | none | may | C10 / `callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O45 (scalar_guard_matching_caller / op13)` |
| `O117 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | upper requirement | none | may | C12 / `callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O106 (scalar_guard_computed_actual_caller / op15)` |
| `O132 (scalar_guarded_payload_relay / V9223372036854775940)` | data pointer | 64 bits | upper requirement | read pointee | may | C14 / `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` | `O128 (scalar_guarded_payload_relay / op1)` |
| `O76 (scalar_guarded_payload_reader / V1)` | data pointer | 64 bits | lower alternative | none | may | C4 / `true` | `O66 (scalar_guarded_payload_reader / op2)` |
| `O80 (scalar_guarded_payload_reader / V5)` | data pointer | 64 bits | lower alternative | none | may | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O74 (scalar_guarded_payload_reader / op10)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | upper requirement | read pointee | may | C8 / `callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O12 (scalar_guard_changed_actual_caller / op13)` |
| `O54 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | upper requirement | read pointee | may | C10 / `callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O45 (scalar_guard_matching_caller / op13)` |
| `O117 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | upper requirement | read pointee | may | C12 / `callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O106 (scalar_guard_computed_actual_caller / op15)` |
| `O14 (scalar_guard_changed_actual_caller / V1)` | data pointer | 64 bits | lower alternative | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O0 (scalar_guard_changed_actual_caller / op1)` |
| `O14 (scalar_guard_changed_actual_caller / V1)` | data pointer | 64 bits | lower alternative | none | may | C8 / `callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O0 (scalar_guard_changed_actual_caller / op1)` |
| `O19 (scalar_guard_changed_actual_caller / V6)` | data pointer | 64 bits | lower alternative | none | must | C17 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O9 (scalar_guard_changed_actual_caller / op10)` |
| `O19 (scalar_guard_changed_actual_caller / V6)` | data pointer | 64 bits | lower alternative | none | must | C18 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O9 (scalar_guard_changed_actual_caller / op10)` |
| `O19 (scalar_guard_changed_actual_caller / V6)` | data pointer | 64 bits | lower alternative | none | may | C19 / `(callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | `O9 (scalar_guard_changed_actual_caller / op10)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | upper requirement | none | must | C17 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O9 (scalar_guard_changed_actual_caller / op10)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | upper requirement | none | must | C18 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O9 (scalar_guard_changed_actual_caller / op10)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | upper requirement | none | may | C19 / `(callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | `O9 (scalar_guard_changed_actual_caller / op10)` |
| `O47 (scalar_guard_matching_caller / V1)` | data pointer | 64 bits | lower alternative | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O33 (scalar_guard_matching_caller / op1)` |
| `O47 (scalar_guard_matching_caller / V1)` | data pointer | 64 bits | lower alternative | none | may | C10 / `callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O33 (scalar_guard_matching_caller / op1)` |
| `O52 (scalar_guard_matching_caller / V6)` | data pointer | 64 bits | lower alternative | none | must | C22 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O42 (scalar_guard_matching_caller / op10)` |
| `O52 (scalar_guard_matching_caller / V6)` | data pointer | 64 bits | lower alternative | none | must | C23 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O42 (scalar_guard_matching_caller / op10)` |
| `O52 (scalar_guard_matching_caller / V6)` | data pointer | 64 bits | lower alternative | none | may | C24 / `(callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | `O42 (scalar_guard_matching_caller / op10)` |
| `O54 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | upper requirement | none | must | C22 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O42 (scalar_guard_matching_caller / op10)` |
| `O54 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | upper requirement | none | must | C23 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O42 (scalar_guard_matching_caller / op10)` |
| `O54 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | upper requirement | none | may | C24 / `(callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | `O42 (scalar_guard_matching_caller / op10)` |
| `O76 (scalar_guarded_payload_reader / V1)` | data pointer | 64 bits | lower alternative | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O65 (scalar_guarded_payload_reader / op1)` |
| `O76 (scalar_guarded_payload_reader / V1)` | data pointer | 64 bits | lower alternative | none | may | C14 / `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` | `O65 (scalar_guarded_payload_reader / op1)` |
| `O80 (scalar_guarded_payload_reader / V5)` | data pointer | 64 bits | lower alternative | none | must | C27 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O73 (scalar_guarded_payload_reader / op9)` |
| `O80 (scalar_guarded_payload_reader / V5)` | data pointer | 64 bits | lower alternative | none | must | C28 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O73 (scalar_guarded_payload_reader / op9)` |
| `O80 (scalar_guarded_payload_reader / V5)` | data pointer | 64 bits | lower alternative | none | may | C29 / `(callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | `O73 (scalar_guarded_payload_reader / op9)` |
| `O82 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | upper requirement | none | may | C14 / `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` | `O65 (scalar_guarded_payload_reader / op1)` |
| `O82 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | upper requirement | none | must | C27 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O73 (scalar_guarded_payload_reader / op9)` |
| `O82 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | upper requirement | none | must | C28 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O73 (scalar_guarded_payload_reader / op9)` |
| `O82 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | upper requirement | none | may | C29 / `(callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | `O73 (scalar_guarded_payload_reader / op9)` |
| `O108 (scalar_guard_computed_actual_caller / V1)` | data pointer | 64 bits | lower alternative | none | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O92 (scalar_guard_computed_actual_caller / op1)` |
| `O108 (scalar_guard_computed_actual_caller / V1)` | data pointer | 64 bits | lower alternative | none | may | C12 / `callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | `O92 (scalar_guard_computed_actual_caller / op1)` |
| `O113 (scalar_guard_computed_actual_caller / V6)` | data pointer | 64 bits | lower alternative | none | must | C32 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O101 (scalar_guard_computed_actual_caller / op10)` |
| `O113 (scalar_guard_computed_actual_caller / V6)` | data pointer | 64 bits | lower alternative | none | must | C33 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O101 (scalar_guard_computed_actual_caller / op10)` |
| `O113 (scalar_guard_computed_actual_caller / V6)` | data pointer | 64 bits | lower alternative | none | may | C34 / `(callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | `O101 (scalar_guard_computed_actual_caller / op10)` |
| `O117 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | upper requirement | none | must | C32 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O101 (scalar_guard_computed_actual_caller / op10)` |
| `O117 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | upper requirement | none | must | C33 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O101 (scalar_guard_computed_actual_caller / op10)` |
| `O117 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | upper requirement | none | may | C34 / `(callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | `O101 (scalar_guard_computed_actual_caller / op10)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | upper requirement | read pointee | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O0 (scalar_guard_changed_actual_caller / op1)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | upper requirement | write pointee | must | C17 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O9 (scalar_guard_changed_actual_caller / op10)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | upper requirement | write pointee | must | C18 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O9 (scalar_guard_changed_actual_caller / op10)` |
| `O21 (scalar_guard_changed_actual_caller / V8)` | data pointer | 64 bits | upper requirement | write pointee | may | C19 / `(callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | `O9 (scalar_guard_changed_actual_caller / op10)` |
| `O54 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | upper requirement | read pointee | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O33 (scalar_guard_matching_caller / op1)` |
| `O54 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | upper requirement | write pointee | must | C22 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O42 (scalar_guard_matching_caller / op10)` |
| `O54 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | upper requirement | write pointee | must | C23 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O42 (scalar_guard_matching_caller / op10)` |
| `O54 (scalar_guard_matching_caller / V8)` | data pointer | 64 bits | upper requirement | write pointee | may | C24 / `(callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | `O42 (scalar_guard_matching_caller / op10)` |
| `O82 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | upper requirement | read pointee | may | C14 / `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` | `O65 (scalar_guarded_payload_reader / op1)` |
| `O82 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C27 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O73 (scalar_guarded_payload_reader / op9)` |
| `O82 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C28 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O73 (scalar_guarded_payload_reader / op9)` |
| `O82 (scalar_guarded_payload_reader / V7)` | data pointer | 64 bits | upper requirement | read pointee | may | C29 / `(callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | `O73 (scalar_guarded_payload_reader / op9)` |
| `O117 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | upper requirement | read pointee | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O92 (scalar_guard_computed_actual_caller / op1)` |
| `O117 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | upper requirement | write pointee | must | C32 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O101 (scalar_guard_computed_actual_caller / op10)` |
| `O117 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | upper requirement | write pointee | must | C33 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O101 (scalar_guard_computed_actual_caller / op10)` |
| `O117 (scalar_guard_computed_actual_caller / V10)` | data pointer | 64 bits | upper requirement | write pointee | may | C34 / `(callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | `O101 (scalar_guard_computed_actual_caller / op10)` |
| `O76 (scalar_guarded_payload_reader / V1)` | data pointer | 64 bits | lower alternative | none | may | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O65 (scalar_guarded_payload_reader / op1)` |
| `O80 (scalar_guarded_payload_reader / V5)` | data pointer | 64 bits | lower alternative | none | may | C27 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O73 (scalar_guarded_payload_reader / op9)` |
| `O80 (scalar_guarded_payload_reader / V5)` | data pointer | 64 bits | lower alternative | none | may | C28 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O73 (scalar_guarded_payload_reader / op9)` |
| `O81 (scalar_guarded_payload_reader / V6)` | integer | 32 bits | lower alternative | none | may | C36 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | `O43 (scalar_guard_matching_caller / op11)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #4 / local observation / scalar_guarded_payload_reader / G2 +0x8 / 4 bytes / operation scalar_guarded_payload_reader O2 / constant address / original guard C4 `true` | field #8 / scalar_guarded_payload_relay / G12 +0x8 / 4 bytes (delta +0x0, may; constant address) | scalar_guarded_payload_relay O9223372036854775940 -> scalar_guarded_payload_reader O7 | C14 / scalar_guarded_payload_relay / `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` |
| field #5 / local observation / scalar_guarded_payload_reader / G2 +0x10 / 4 bytes / operation scalar_guarded_payload_reader O10 / constant address / original guard C37 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | field #9 / scalar_guarded_payload_relay / G12 +0x10 / 4 bytes (delta +0x0, may; constant address) | scalar_guarded_payload_relay O9223372036854775940 -> scalar_guarded_payload_reader O7 | C14 / scalar_guarded_payload_relay / `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` |
| field #8 / immediate parent #4 / scalar_guarded_payload_relay / G12 +0x8 / 4 bytes / operation scalar_guarded_payload_reader O2 / constant address / original guard C4 `true` | field #10 / scalar_guard_changed_actual_caller / G0 +0x8 / 4 bytes (delta +0x0, may; constant address) | scalar_guard_changed_actual_caller O8 -> scalar_guarded_payload_relay O9223372036854775940 | C8 / scalar_guard_changed_actual_caller / `callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` |
| field #8 / immediate parent #4 / scalar_guarded_payload_relay / G12 +0x8 / 4 bytes / operation scalar_guarded_payload_reader O2 / constant address / original guard C4 `true` | field #11 / scalar_guard_matching_caller / G1 +0x8 / 4 bytes (delta +0x0, may; constant address) | scalar_guard_matching_caller O8 -> scalar_guarded_payload_relay O9223372036854775940 | C10 / scalar_guard_matching_caller / `callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` |
| field #8 / immediate parent #4 / scalar_guarded_payload_relay / G12 +0x8 / 4 bytes / operation scalar_guarded_payload_reader O2 / constant address / original guard C4 `true` | field #12 / scalar_guard_computed_actual_caller / G3 +0x8 / 4 bytes (delta +0x0, may; constant address) | scalar_guard_computed_actual_caller O10 -> scalar_guarded_payload_relay O9223372036854775940 | C12 / scalar_guard_computed_actual_caller / `callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` |
| field #9 / immediate parent #5 / scalar_guarded_payload_relay / G12 +0x10 / 4 bytes / operation scalar_guarded_payload_reader O10 / constant address / original guard C37 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | field #13 / scalar_guard_changed_actual_caller / G0 +0x10 / 4 bytes (delta +0x0, may; constant address) | scalar_guard_changed_actual_caller O8 -> scalar_guarded_payload_relay O9223372036854775940 | C8 / scalar_guard_changed_actual_caller / `callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` |
| field #9 / immediate parent #5 / scalar_guarded_payload_relay / G12 +0x10 / 4 bytes / operation scalar_guarded_payload_reader O10 / constant address / original guard C37 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | field #14 / scalar_guard_matching_caller / G1 +0x10 / 4 bytes (delta +0x0, may; constant address) | scalar_guard_matching_caller O8 -> scalar_guarded_payload_relay O9223372036854775940 | C10 / scalar_guard_matching_caller / `callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` |
| field #9 / immediate parent #5 / scalar_guarded_payload_relay / G12 +0x10 / 4 bytes / operation scalar_guarded_payload_reader O10 / constant address / original guard C37 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | field #15 / scalar_guard_computed_actual_caller / G3 +0x10 / 4 bytes (delta +0x0, may; constant address) | scalar_guard_computed_actual_caller O10 -> scalar_guarded_payload_relay O9223372036854775940 | C12 / scalar_guard_computed_actual_caller / `callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e2 | `==` | O15 (32) | O24 (32) | O2 | may |
| C1 | 0 | yes | F0 | - | B3 | e4 | `==` | O27 (32) | O28 (32) | O5 | may |
| C3 | 0 | yes | F1 | - | B1 | e2 | `==` | O48 (32) | O57 (32) | O35 | may |
| C3 | 0 | yes | F1 | - | B3 | e4 | `==` | O60 (32) | O61 (32) | O38 | may |
| C5 | 0 | yes | F2 | - | B1 | e2 | `==` | O77 (32) | O85 (32) | O67 | may |
| C5 | 0 | yes | F2 | - | B3 | e4 | `==` | O88 (32) | O89 (32) | O70 | may |
| C7 | 0 | yes | F3 | - | B1 | e2 | `==` | O109 (32) | O120 (32) | O94 | may |
| C7 | 0 | yes | F3 | - | B3 | e4 | `==` | O123 (32) | O124 (32) | O97 | may |
| C8 | 0 | yes | F0 | O15 | B1 | e2 | `==` | O15 (32) | O24 (32) | O2 | may |
| C8 | 0 | yes | F0 | O15 | B3 | e4 | `==` | O27 (32) | O28 (32) | O5 | may |
| C9 | 0 | yes | F0 | O15 | B1 | e2 | `==` | O15 (32) | O24 (32) | O2 | may |
| C9 | 0 | yes | F0 | O15 | B3 | e4 | `==` | O27 (32) | O28 (32) | O5 | may |
| C10 | 0 | yes | F1 | O48 | B1 | e2 | `==` | O48 (32) | O57 (32) | O35 | may |
| C10 | 0 | yes | F1 | O48 | B3 | e4 | `==` | O60 (32) | O61 (32) | O38 | may |
| C11 | 0 | yes | F1 | O48 | B1 | e2 | `==` | O48 (32) | O57 (32) | O35 | may |
| C11 | 0 | yes | F1 | O48 | B3 | e4 | `==` | O60 (32) | O61 (32) | O38 | may |
| C12 | 0 | yes | F3 | O109 | B1 | e2 | `==` | O109 (32) | O120 (32) | O94 | may |
| C12 | 0 | yes | F3 | O109 | B3 | e4 | `==` | O123 (32) | O124 (32) | O97 | may |
| C13 | 0 | yes | F3 | O109 | B1 | e2 | `==` | O109 (32) | O120 (32) | O94 | may |
| C13 | 0 | yes | F3 | O109 | B3 | e4 | `==` | O123 (32) | O124 (32) | O97 | may |
| C14 | 0 | yes | F4 | O82 | - | - | No typed atoms | - | - | - | - |
| C16 | 0 | yes | F0 | - | B1 | e2 | `==` | O15 (32) | O24 (32) | O2 | may |
| C16 | 0 | yes | F0 | - | B3 | e4 | `==` | O27 (32) | O28 (32) | O5 | may |
| C17 | 0 | yes | F0 | - | B1 | e2 | `==` | O15 (32) | O24 (32) | O2 | may |
| C17 | 0 | yes | F0 | - | B3 | e4 | `==` | O27 (32) | O28 (32) | O5 | may |
| C18 | 0 | yes | F0 | - | B1 | e2 | `==` | O15 (32) | O24 (32) | O2 | may |
| C18 | 0 | yes | F0 | - | B3 | e4 | `==` | O27 (32) | O28 (32) | O5 | may |
| C19 | 0 | yes | F0 | - | B1 | e2 | `==` | O15 (32) | O24 (32) | O2 | may |
| C19 | 0 | yes | F0 | - | B3 | e4 | `==` | O27 (32) | O28 (32) | O5 | may |
| C21 | 0 | yes | F1 | - | B1 | e2 | `==` | O48 (32) | O57 (32) | O35 | may |
| C21 | 0 | yes | F1 | - | B3 | e4 | `==` | O60 (32) | O61 (32) | O38 | may |
| C22 | 0 | yes | F1 | - | B1 | e2 | `==` | O48 (32) | O57 (32) | O35 | may |
| C22 | 0 | yes | F1 | - | B3 | e4 | `==` | O60 (32) | O61 (32) | O38 | may |
| C23 | 0 | yes | F1 | - | B1 | e2 | `==` | O48 (32) | O57 (32) | O35 | may |
| C23 | 0 | yes | F1 | - | B3 | e4 | `==` | O60 (32) | O61 (32) | O38 | may |
| C24 | 0 | yes | F1 | - | B1 | e2 | `==` | O48 (32) | O57 (32) | O35 | may |
| C24 | 0 | yes | F1 | - | B3 | e4 | `==` | O60 (32) | O61 (32) | O38 | may |
| C26 | 0 | yes | F2 | - | B1 | e2 | `==` | O77 (32) | O85 (32) | O67 | may |
| C26 | 0 | yes | F2 | - | B3 | e4 | `==` | O88 (32) | O89 (32) | O70 | may |
| C27 | 0 | yes | F2 | - | B1 | e2 | `==` | O77 (32) | O85 (32) | O67 | may |
| C27 | 0 | yes | F2 | - | B3 | e4 | `==` | O88 (32) | O89 (32) | O70 | may |
| C28 | 0 | yes | F2 | - | B1 | e2 | `==` | O77 (32) | O85 (32) | O67 | may |
| C28 | 0 | yes | F2 | - | B3 | e4 | `==` | O88 (32) | O89 (32) | O70 | may |
| C29 | 0 | yes | F2 | - | B1 | e2 | `==` | O77 (32) | O85 (32) | O67 | may |
| C29 | 0 | yes | F2 | - | B3 | e4 | `==` | O88 (32) | O89 (32) | O70 | may |
| C31 | 0 | yes | F3 | - | B1 | e2 | `==` | O109 (32) | O120 (32) | O94 | may |
| C31 | 0 | yes | F3 | - | B3 | e4 | `==` | O123 (32) | O124 (32) | O97 | may |
| C32 | 0 | yes | F3 | - | B1 | e2 | `==` | O109 (32) | O120 (32) | O94 | may |
| C32 | 0 | yes | F3 | - | B3 | e4 | `==` | O123 (32) | O124 (32) | O97 | may |
| C33 | 0 | yes | F3 | - | B1 | e2 | `==` | O109 (32) | O120 (32) | O94 | may |
| C33 | 0 | yes | F3 | - | B3 | e4 | `==` | O123 (32) | O124 (32) | O97 | may |
| C34 | 0 | yes | F3 | - | B1 | e2 | `==` | O109 (32) | O120 (32) | O94 | may |
| C34 | 0 | yes | F3 | - | B3 | e4 | `==` | O123 (32) | O124 (32) | O97 | may |
| C35 | 0 | yes | F0 | O21 | B1 | e2 | `==` | O15 (32) | O24 (32) | O2 | may |
| C35 | 0 | yes | F0 | O21 | B3 | e4 | `==` | O27 (32) | O28 (32) | O5 | may |
| C36 | 0 | yes | F1 | O54 | B1 | e2 | `==` | O48 (32) | O57 (32) | O35 | may |
| C36 | 0 | yes | F1 | O54 | B3 | e4 | `==` | O60 (32) | O61 (32) | O38 | may |
| C37 | 0 | yes | F2 | O82 | B1 | e2 | `==` | O77 (32) | O85 (32) | O67 | may |
| C37 | 0 | yes | F2 | O82 | B3 | e4 | `==` | O88 (32) | O89 (32) | O70 | may |
| C38 | 0 | yes | F3 | O117 | B1 | e2 | `==` | O109 (32) | O120 (32) | O94 | may |
| C38 | 0 | yes | F3 | O117 | B3 | e4 | `==` | O123 (32) | O124 (32) | O97 | may |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O132 | F4 | `register:0x8:8` |
| O133 | F4 | `register:0x10:4` |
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
  O47["F1 / V1"]
  O48["F1 / V2"]
  O49["F1 / V3"]
  O50["F1 / V4"]
  O51["F1 / V5"]
  O52["F1 / V6"]
  O53["F1 / V7"]
  O54["F1 / V8"]
  O55["F1 / V9"]
  O56["F1 / V10"]
  O57["F1 / V11"]
  O60["F1 / V14"]
  O61["F1 / V15"]
  O63["F1 / V17"]
  O76["F2 / V1"]
  O77["F2 / V2"]
  O78["F2 / V3"]
  O79["F2 / V4"]
  O80["F2 / V5"]
  O81["F2 / V6"]
  O82["F2 / V7"]
  O83["F2 / V8"]
  O84["F2 / V9"]
  O85["F2 / V10"]
  O88["F2 / V13"]
  O89["F2 / V14"]
  O91["F2 / V16"]
  O108["F3 / V1"]
  O109["F3 / V2"]
  O110["F3 / V3"]
  O111["F3 / V4"]
  O112["F3 / V5"]
  O113["F3 / V6"]
  O114["F3 / V7"]
  O115["F3 / V8"]
  O116["F3 / V9"]
  O117["F3 / V10"]
  O118["F3 / V11"]
  O119["F3 / V12"]
  O120["F3 / V13"]
  O123["F3 / V16"]
  O124["F3 / V17"]
  O126["F3 / V19"]
  O132["F4 / implicit input register:0x8:8"]
  O133["F4 / implicit input register:0x10:4"]
  O21 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O14
  O21 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O19
  O54 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O34| O47
  O54 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O43| O52
  O82 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O66| O76
  O82 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O74| O80
  O117 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O93| O108
  O117 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c7 / boundary O102| O113
  O24 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O8| O18
  O27 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O8| O18
  O57 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O41| O51
  O60 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O41| O51
  O120 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O100| O112
  O123 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O100| O112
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
  O54 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O33| O47
  O55 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O33| O47
  O56 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O34| O48
  O47 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O34| O48
  O48 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O35| O49
  O57 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O35| O49
  O60 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O38| O50
  O61 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O38| O50
  O60 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O41| O51
  O60 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O41| O51
  O57 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O41| O51
  O54 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O42| O52
  O63 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O42| O52
  O60 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O44| O53
  O82 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O65| O76
  O83 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O65| O76
  O84 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O66| O77
  O76 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O66| O77
  O77 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O67| O78
  O85 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O67| O78
  O88 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O70| O79
  O89 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O70| O79
  O82 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O73| O80
  O91 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O73| O80
  O84 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O74| O81
  O80 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O74| O81
  O117 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O92| O108
  O118 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O92| O108
  O119 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O93| O109
  O108 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O93| O109
  O109 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O94| O110
  O120 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O94| O110
  O123 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O97| O111
  O124 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O97| O111
  O123 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O100| O112
  O123 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O100| O112
  O120 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O100| O112
  O117 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O101| O113
  O126 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O101| O113
  O123 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O103| O114
  O114 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O104| O115
  O120 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O104| O115
  O115 -.->|computed dependency / zero extension / unspecified to unspecified / c- / boundary O105| O116
  O21 -.->|call argument / call argument transfer / 0..64 to 0..64 / c8 / boundary O12| O132
  O21 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c8 / boundary O12| O132
  O20 -.->|call argument / call argument transfer / 0..32 to 0..32 / c9 / boundary O12| O133
  O20 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c9 / boundary O12| O133
  O54 -.->|call argument / call argument transfer / 0..64 to 0..64 / c10 / boundary O45| O132
  O54 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c10 / boundary O45| O132
  O53 -.->|call argument / call argument transfer / 0..32 to 0..32 / c11 / boundary O45| O133
  O53 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c11 / boundary O45| O133
  O117 -.->|call argument / call argument transfer / 0..64 to 0..64 / c12 / boundary O106| O132
  O117 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c12 / boundary O106| O132
  O116 -.->|call argument / call argument transfer / 0..32 to 0..32 / c13 / boundary O106| O133
  O116 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c13 / boundary O106| O133
  O132 -.->|call argument / call argument transfer / 0..64 to 0..64 / c14 / boundary O128| O82
  O132 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c14 / boundary O128| O82
  O133 -.->|call argument / call argument transfer / 0..32 to 0..32 / c14 / boundary O128| O88
  O133 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c14 / boundary O128| O88
  O21 -.->|same object / call argument transfer / 0..64 to 0..64 / c8 / boundary O12| O132
  O54 -.->|same object / call argument transfer / 0..64 to 0..64 / c10 / boundary O45| O132
  O117 -.->|same object / call argument transfer / 0..64 to 0..64 / c12 / boundary O106| O132
  O132 -.->|same object / call argument transfer / 0..64 to 0..64 / c14 / boundary O128| O82
  O21 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O14
  O21 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O19
  O54 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O34| O47
  O54 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O43| O52
  O82 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O66| O76
  O82 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O74| O80
  O117 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O93| O108
  O117 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c7 / boundary O102| O113
  O21 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O14
  O21 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O14
  O21 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O0| O14
  O21 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c17 / boundary O9| O19
  O21 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c18 / boundary O9| O19
  O21 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c19 / boundary O9| O19
  O54 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O33| O47
  O54 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O33| O47
  O54 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c10 / boundary O33| O47
  O54 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c22 / boundary O42| O52
  O54 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c23 / boundary O42| O52
  O54 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c24 / boundary O42| O52
  O82 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O65| O76
  O82 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O65| O76
  O82 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c14 / boundary O65| O76
  O82 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c27 / boundary O73| O80
  O82 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c28 / boundary O73| O80
  O82 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c29 / boundary O73| O80
  O117 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O92| O108
  O117 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c7 / boundary O92| O108
  O117 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c12 / boundary O92| O108
  O117 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c32 / boundary O101| O113
  O117 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c33 / boundary O101| O113
  O117 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c34 / boundary O101| O113
  O21 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O14
  O21 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O14
  O21 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O0| O14
  O21 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c17 / boundary O9| O19
  O21 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c18 / boundary O9| O19
  O21 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c19 / boundary O9| O19
  O54 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O33| O47
  O54 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O33| O47
  O54 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c10 / boundary O33| O47
  O54 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c22 / boundary O42| O52
  O54 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c23 / boundary O42| O52
  O54 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c24 / boundary O42| O52
  O82 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O65| O76
  O82 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O65| O76
  O82 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c14 / boundary O65| O76
  O82 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c27 / boundary O73| O80
  O82 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c28 / boundary O73| O80
  O82 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c29 / boundary O73| O80
  O117 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O92| O108
  O117 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c7 / boundary O92| O108
  O117 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c12 / boundary O92| O108
  O117 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c32 / boundary O101| O113
  O117 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c33 / boundary O101| O113
  O117 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c34 / boundary O101| O113
  O51 -.->|type assignability / unspecified / unspecified to unspecified / c36 / boundary none| O81
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O21 | unspecified | O14 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O21 | unspecified | O19 | unspecified | 1 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 10 |
| address expression / delta +8 bytes | address calculation | O54 | unspecified | O47 | unspecified | 2 | `true` | must | 34 |
| address expression / delta +16 bytes | address calculation | O54 | unspecified | O52 | unspecified | 3 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 43 |
| address expression / delta +8 bytes | address calculation | O82 | unspecified | O76 | unspecified | 4 | `true` | must | 66 |
| address expression / delta +16 bytes | address calculation | O82 | unspecified | O80 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 74 |
| address expression / delta +8 bytes | address calculation | O117 | unspecified | O108 | unspecified | 6 | `true` | must | 93 |
| address expression / delta +16 bytes | address calculation | O117 | unspecified | O113 | unspecified | 7 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 102 |
| computed dependency | computed | O24 | [0,32) | O18 | [0,32) | - | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 8 |
| computed dependency | computed | O27 | [0,32) | O18 | [0,32) | - | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 8 |
| computed dependency | computed | O57 | [0,32) | O51 | [0,32) | - | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 41 |
| computed dependency | computed | O60 | [0,32) | O51 | [0,32) | - | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 41 |
| computed dependency | computed | O120 | [0,32) | O112 | [0,32) | - | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 100 |
| computed dependency | computed | O123 | [0,32) | O112 | [0,32) | - | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 100 |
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
| computed dependency | address calculation | O54 | unspecified | O47 | unspecified | - | `true` | may | 33 |
| computed dependency | address calculation | O55 | unspecified | O47 | unspecified | - | `true` | may | 33 |
| computed dependency | memory load | O56 | unspecified | O48 | unspecified | - | `true` | may | 34 |
| computed dependency | memory load | O47 | unspecified | O48 | unspecified | - | `true` | may | 34 |
| computed dependency | computed | O48 | unspecified | O49 | unspecified | - | `true` | may | 35 |
| computed dependency | computed | O57 | unspecified | O49 | unspecified | - | `true` | may | 35 |
| computed dependency | computed | O60 | unspecified | O50 | unspecified | - | `true` | may | 38 |
| computed dependency | computed | O61 | unspecified | O50 | unspecified | - | `true` | may | 38 |
| computed dependency | computed | O60 | unspecified | O51 | unspecified | - | `true` | may | 41 |
| semantic quantity | computed | O60 | unspecified | O51 | unspecified | - | `true` | hypothesis | 41 |
| computed dependency | computed | O57 | unspecified | O51 | unspecified | - | `true` | may | 41 |
| computed dependency | address calculation | O54 | unspecified | O52 | unspecified | - | `true` | may | 42 |
| computed dependency | address calculation | O63 | unspecified | O52 | unspecified | - | `true` | may | 42 |
| exact bits | exact identity | O60 | [0,32) | O53 | [0,32) | - | `true` | must | 44 |
| computed dependency | address calculation | O82 | unspecified | O76 | unspecified | - | `true` | may | 65 |
| computed dependency | address calculation | O83 | unspecified | O76 | unspecified | - | `true` | may | 65 |
| computed dependency | memory load | O84 | unspecified | O77 | unspecified | - | `true` | may | 66 |
| computed dependency | memory load | O76 | unspecified | O77 | unspecified | - | `true` | may | 66 |
| computed dependency | computed | O77 | unspecified | O78 | unspecified | - | `true` | may | 67 |
| computed dependency | computed | O85 | unspecified | O78 | unspecified | - | `true` | may | 67 |
| computed dependency | computed | O88 | unspecified | O79 | unspecified | - | `true` | may | 70 |
| computed dependency | computed | O89 | unspecified | O79 | unspecified | - | `true` | may | 70 |
| computed dependency | address calculation | O82 | unspecified | O80 | unspecified | - | `true` | may | 73 |
| computed dependency | address calculation | O91 | unspecified | O80 | unspecified | - | `true` | may | 73 |
| computed dependency | memory load | O84 | unspecified | O81 | unspecified | - | `true` | may | 74 |
| computed dependency | memory load | O80 | unspecified | O81 | unspecified | - | `true` | may | 74 |
| computed dependency | address calculation | O117 | unspecified | O108 | unspecified | - | `true` | may | 92 |
| computed dependency | address calculation | O118 | unspecified | O108 | unspecified | - | `true` | may | 92 |
| computed dependency | memory load | O119 | unspecified | O109 | unspecified | - | `true` | may | 93 |
| computed dependency | memory load | O108 | unspecified | O109 | unspecified | - | `true` | may | 93 |
| computed dependency | computed | O109 | unspecified | O110 | unspecified | - | `true` | may | 94 |
| computed dependency | computed | O120 | unspecified | O110 | unspecified | - | `true` | may | 94 |
| computed dependency | computed | O123 | unspecified | O111 | unspecified | - | `true` | may | 97 |
| computed dependency | computed | O124 | unspecified | O111 | unspecified | - | `true` | may | 97 |
| computed dependency | computed | O123 | unspecified | O112 | unspecified | - | `true` | may | 100 |
| semantic quantity | computed | O123 | unspecified | O112 | unspecified | - | `true` | hypothesis | 100 |
| computed dependency | computed | O120 | unspecified | O112 | unspecified | - | `true` | may | 100 |
| computed dependency | address calculation | O117 | unspecified | O113 | unspecified | - | `true` | may | 101 |
| computed dependency | address calculation | O126 | unspecified | O113 | unspecified | - | `true` | may | 101 |
| exact bits | exact identity | O123 | [0,32) | O114 | [0,32) | - | `true` | must | 103 |
| computed dependency | extraction | O114 | unspecified | O115 | unspecified | - | `true` | may | 104 |
| computed dependency | extraction | O120 | unspecified | O115 | unspecified | - | `true` | may | 104 |
| computed dependency | zero extension | O115 | unspecified | O116 | unspecified | - | `true` | may | 105 |
| call argument | call argument transfer | O21 | [0,64) | O132 | [0,64) | 8 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4)` | may | 12 |
| exact bits | call argument transfer | O21 | [0,64) | O132 | [0,64) | 8 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4)` | may | 12 |
| call argument | call argument transfer | O20 | [0,32) | O133 | [0,32) | 9 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | may | 12 |
| exact bits | call argument transfer | O20 | [0,32) | O133 | [0,32) | 9 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | may | 12 |
| call argument | call argument transfer | O54 | [0,64) | O132 | [0,64) | 10 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4)` | may | 45 |
| exact bits | call argument transfer | O54 | [0,64) | O132 | [0,64) | 10 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4)` | may | 45 |
| call argument | call argument transfer | O53 | [0,32) | O133 | [0,32) | 11 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | may | 45 |
| exact bits | call argument transfer | O53 | [0,32) | O133 | [0,32) | 11 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | may | 45 |
| call argument | call argument transfer | O117 | [0,64) | O132 | [0,64) | 12 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4)` | may | 106 |
| exact bits | call argument transfer | O117 | [0,64) | O132 | [0,64) | 12 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4)` | may | 106 |
| call argument | call argument transfer | O116 | [0,32) | O133 | [0,32) | 13 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | may | 106 |
| exact bits | call argument transfer | O116 | [0,32) | O133 | [0,32) | 13 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | may | 106 |
| call argument | call argument transfer | O132 | [0,64) | O82 | [0,64) | 14 | `true` | may | 128 |
| exact bits | call argument transfer | O132 | [0,64) | O82 | [0,64) | 14 | `true` | may | 128 |
| call argument | call argument transfer | O133 | [0,32) | O88 | [0,32) | 14 | `true` | may | 128 |
| exact bits | call argument transfer | O133 | [0,32) | O88 | [0,32) | 14 | `true` | may | 128 |
| same object | call argument transfer | O21 | [0,64) | O132 | [0,64) | 8 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4)` | may | 12 |
| same object | call argument transfer | O54 | [0,64) | O132 | [0,64) | 10 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4)` | may | 45 |
| same object | call argument transfer | O117 | [0,64) | O132 | [0,64) | 12 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4)` | may | 106 |
| same object | call argument transfer | O132 | [0,64) | O82 | [0,64) | 14 | `true` | may | 128 |
| subobject / delta +8 bytes | address calculation | O21 | unspecified | O14 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +16 bytes | address calculation | O21 | unspecified | O19 | unspecified | 1 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 10 |
| subobject / delta +8 bytes | address calculation | O54 | unspecified | O47 | unspecified | 2 | `true` | must | 34 |
| subobject / delta +16 bytes | address calculation | O54 | unspecified | O52 | unspecified | 3 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 43 |
| subobject / delta +8 bytes | address calculation | O82 | unspecified | O76 | unspecified | 4 | `true` | must | 66 |
| subobject / delta +16 bytes | address calculation | O82 | unspecified | O80 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 74 |
| subobject / delta +8 bytes | address calculation | O117 | unspecified | O108 | unspecified | 6 | `true` | must | 93 |
| subobject / delta +16 bytes | address calculation | O117 | unspecified | O113 | unspecified | 7 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 102 |
| address expression / delta +8 bytes | address calculation | O21 | unspecified | O14 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O21 | unspecified | O14 | unspecified | 1 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 0 |
| address expression / delta +8 bytes | address calculation | O21 | unspecified | O14 | unspecified | 8 | `callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | may | 0 |
| address expression / delta +16 bytes | address calculation | O21 | unspecified | O19 | unspecified | 17 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 9 |
| address expression / delta +16 bytes | address calculation | O21 | unspecified | O19 | unspecified | 18 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 9 |
| address expression / delta +16 bytes | address calculation | O21 | unspecified | O19 | unspecified | 19 | `(callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | 9 |
| address expression / delta +8 bytes | address calculation | O54 | unspecified | O47 | unspecified | 2 | `true` | must | 33 |
| address expression / delta +8 bytes | address calculation | O54 | unspecified | O47 | unspecified | 3 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 33 |
| address expression / delta +8 bytes | address calculation | O54 | unspecified | O47 | unspecified | 10 | `callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | may | 33 |
| address expression / delta +16 bytes | address calculation | O54 | unspecified | O52 | unspecified | 22 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 42 |
| address expression / delta +16 bytes | address calculation | O54 | unspecified | O52 | unspecified | 23 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 42 |
| address expression / delta +16 bytes | address calculation | O54 | unspecified | O52 | unspecified | 24 | `(callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | 42 |
| address expression / delta +8 bytes | address calculation | O82 | unspecified | O76 | unspecified | 4 | `true` | must | 65 |
| address expression / delta +8 bytes | address calculation | O82 | unspecified | O76 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 65 |
| address expression / delta +8 bytes | address calculation | O82 | unspecified | O76 | unspecified | 14 | `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` | may | 65 |
| address expression / delta +16 bytes | address calculation | O82 | unspecified | O80 | unspecified | 27 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 73 |
| address expression / delta +16 bytes | address calculation | O82 | unspecified | O80 | unspecified | 28 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 73 |
| address expression / delta +16 bytes | address calculation | O82 | unspecified | O80 | unspecified | 29 | `(callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | 73 |
| address expression / delta +8 bytes | address calculation | O117 | unspecified | O108 | unspecified | 6 | `true` | must | 92 |
| address expression / delta +8 bytes | address calculation | O117 | unspecified | O108 | unspecified | 7 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 92 |
| address expression / delta +8 bytes | address calculation | O117 | unspecified | O108 | unspecified | 12 | `callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | may | 92 |
| address expression / delta +16 bytes | address calculation | O117 | unspecified | O113 | unspecified | 32 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 101 |
| address expression / delta +16 bytes | address calculation | O117 | unspecified | O113 | unspecified | 33 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 101 |
| address expression / delta +16 bytes | address calculation | O117 | unspecified | O113 | unspecified | 34 | `(callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | 101 |
| subobject / delta +8 bytes | address calculation | O21 | unspecified | O14 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O21 | unspecified | O14 | unspecified | 1 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 0 |
| subobject / delta +8 bytes | address calculation | O21 | unspecified | O14 | unspecified | 8 | `callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | may | 0 |
| subobject / delta +16 bytes | address calculation | O21 | unspecified | O19 | unspecified | 17 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 9 |
| subobject / delta +16 bytes | address calculation | O21 | unspecified | O19 | unspecified | 18 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 9 |
| subobject / delta +16 bytes | address calculation | O21 | unspecified | O19 | unspecified | 19 | `(callsite(psm-function-sha256-v1-08a9ec72bc5d2e5519b222b95ba4e29a2b6e8d5a7b1c9a861c2de3da81146c71,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | 9 |
| subobject / delta +8 bytes | address calculation | O54 | unspecified | O47 | unspecified | 2 | `true` | must | 33 |
| subobject / delta +8 bytes | address calculation | O54 | unspecified | O47 | unspecified | 3 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 33 |
| subobject / delta +8 bytes | address calculation | O54 | unspecified | O47 | unspecified | 10 | `callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | may | 33 |
| subobject / delta +16 bytes | address calculation | O54 | unspecified | O52 | unspecified | 22 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 42 |
| subobject / delta +16 bytes | address calculation | O54 | unspecified | O52 | unspecified | 23 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 42 |
| subobject / delta +16 bytes | address calculation | O54 | unspecified | O52 | unspecified | 24 | `(callsite(psm-function-sha256-v1-524d25e2959e81cd651831cb43b921b19ae1dd3245b75ef0774b9874d29f75c0,op=13) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | 42 |
| subobject / delta +8 bytes | address calculation | O82 | unspecified | O76 | unspecified | 4 | `true` | must | 65 |
| subobject / delta +8 bytes | address calculation | O82 | unspecified | O76 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 65 |
| subobject / delta +8 bytes | address calculation | O82 | unspecified | O76 | unspecified | 14 | `callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)` | may | 65 |
| subobject / delta +16 bytes | address calculation | O82 | unspecified | O80 | unspecified | 27 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 73 |
| subobject / delta +16 bytes | address calculation | O82 | unspecified | O80 | unspecified | 28 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 73 |
| subobject / delta +16 bytes | address calculation | O82 | unspecified | O80 | unspecified | 29 | `(callsite(psm-function-sha256-v1-c90e2cbcff85ee62bbeb959d5da0bf195ae56c36b679510615da7b0e1aaf6e9b,op=1) && (true)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | 73 |
| subobject / delta +8 bytes | address calculation | O117 | unspecified | O108 | unspecified | 6 | `true` | must | 92 |
| subobject / delta +8 bytes | address calculation | O117 | unspecified | O108 | unspecified | 7 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 92 |
| subobject / delta +8 bytes | address calculation | O117 | unspecified | O108 | unspecified | 12 | `callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))` | may | 92 |
| subobject / delta +16 bytes | address calculation | O117 | unspecified | O113 | unspecified | 32 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 101 |
| subobject / delta +16 bytes | address calculation | O117 | unspecified | O113 | unspecified | 33 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | must | 101 |
| subobject / delta +16 bytes | address calculation | O117 | unspecified | O113 | unspecified | 34 | `(callsite(psm-function-sha256-v1-c736c85a2d865fd9cb27dbd2cc1b3b3bdd83263f60e623df6a0bacf321ac4052,op=15) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 == const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4))` | may | 101 |
| type assignability | unspecified | O51 | unspecified | O81 | unspecified | 36 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 == const:7:4)` | may | - |

## Independent machine oracle

### MUST

- The matching scalar selector is rebased through the caller-to-relay and relay-to-reader argument edges.
- The changed actual does not inherit the pre-call selector predicate even though its caller path retains the guard.
- SUBPIECE of byte one followed by INT_ZEXT remains in the canonical DFG and does not join the original selector's exact-value group.
- The accepted relation remains MAY type assignability and carries both scalar call-boundary proofs.

### MAY

- The changed-selector and computed-selector callers do not receive a projected field-slot type relation.

### MUST NOT

- The fixture does not infer a nominal class identity from the discriminator or the field-slot relation.

## Unresolved frontiers

- **no_caller_for_implicit_entry** at `scalar_guard_changed_actual_caller/O11`: Backward transparent value flow could not reach a complete source for the stored value.
- **no_caller_for_implicit_entry** at `scalar_guard_matching_caller/O11`: Backward transparent value flow could not reach a complete source for the stored value.
- **no_caller_for_implicit_entry** at `scalar_guard_computed_actual_caller/O11`: Backward transparent value flow could not reach a complete source for the stored value.
- **guarded_interprocedural_field_slot_type_constraint_unsupported** at `scalar_guarded_payload_reader/V6` / G12: An exact projected field crosses a function-local guard that the complete typed caller context does not prove after rebasing exact field operands and full-width scalar ABI operands across every call hop. Scalar argument mappings must be unique for the exact callsite and invocation context. Field and call-boundary provenance remain available, but field-slot type compatibility is withheld.
