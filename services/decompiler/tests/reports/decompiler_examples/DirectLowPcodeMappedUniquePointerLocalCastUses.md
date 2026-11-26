# DirectLowPcodeMappedUniquePointerLocalCastUses

## Overview

> A locked integer type on a mapped unique-space local remains visible in assignments and pointer-valued LOADs.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000004058` |
| Function interval (end exclusive) | `[0x0000000000004058, 0x000000000000405c)` |
| Input size | 4 P-Code operations |
| Input operations / provider records | 4 / 4 |
| Native SSA operations / varnodes | 5 / 7 |
| Input mode | Direct generic 64-bit P-Code provider; Sleigh was bypassed |

## Exact function bytes

<details>
<summary>Show exact input bytes</summary>

_Not applicable: this fixture supplies Low P-Code directly and has no machine-code byte image._

</details>

## Decompiler input

<details>
<summary>Show symbols, signature, variables, types, and decoder context</summary>

- **Input mode:** hand-authored Low P-Code provider; Sleigh bypassed
- **Entry:** `0x0000000000004058`
- **Function end (exclusive):** `0x000000000000405c`
- **Context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| _none enumerable from the attached provider_ |  |  |  |  |  |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | int32 |
| Calling convention | generic_lowpcode_cc |
| Full prototype | int32 generic_lowpcode_cc (int32_t * source @ registers:0x0000000000000010:8) → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| source | int32_t * | `registers:0x0000000000000010:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| piVar1 | uint64_t | `unique:0x0000000000000500:8` | 0 | yes |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| int32 | 4 bytes | signed integer | true | _no additional definition_ |
| int32_t * | 8 bytes | pointer | false | Element type: int32 |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 4 instructions and 4 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000004058`

```text
unique_1:8 = CAST(registers_0x10:8)
```

#### Source address `0x0000000000004059`

```text
unique_2:4 = LOAD<data>(unique_1:8)
```

#### Source address `0x000000000000405a`

```text
registers_0x0:4 = COPY(unique_2:4)
```

#### Source address `0x000000000000405b`

```text
RETURN(0x0:8)
```

</details>

## Decompiled C

```c

int32 generic_lowpcode_cc unique_typed_pointer(int32_t * source)

{
  uint64_t piVar1;

  piVar1 = (uint64_t)source;
  return *(undefined4 *)piVar1;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_0["v0 · unique_1 · 8 bytes · piVar1"]
  vn_2["v2 · unique_2 · 4 bytes"]
  vn_3["v3 · const:native_object_1 · 8 bytes"]
  vn_5["v5 · registers:0x0 · 4 bytes"]
  vn_7["v7 · 0x0 · 8 bytes"]
  vn_9["v9 · registers:0x10 · 8 bytes · source"]
  vn_11["v11 · unique_3 · 8 bytes"]
  op_0{"op 0 · (cast) · 0x0000000000004058 · block 0"}
  vn_9 -->|"in 0"| op_0
  op_0 -->|out| vn_0
  op_1{"op 1 · load · 0x0000000000004059 · block 0"}
  vn_3 -->|"in 0"| op_1
  vn_11 -->|"in 1"| op_1
  op_1 -->|out| vn_2
  op_2{"op 2 · copy · 0x000000000000405a · block 0"}
  vn_2 -->|"in 0"| op_2
  op_2 -->|out| vn_5
  op_3{"op 3 · return · 0x000000000000405b · block 0"}
  vn_7 -->|"in 0"| op_3
  vn_5 -->|"in 1"| op_3
  op_4{"op 4 · (cast) · 0x0000000000004059 · block 0"}
  vn_0 -->|"in 0"| op_4
  op_4 -->|out| vn_11
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_2 varnode
  class vn_3 varnode
  class vn_5 varnode
  class vn_7 varnode
  class vn_9 varnode
  class vn_11 varnode
  class op_0 operation
  class op_1 operation
  class op_2 operation
  class op_3 operation
  class op_4 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
