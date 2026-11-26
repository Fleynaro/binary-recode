# DirectLowPcodeByteIncrement

## Overview

> A direct one-byte unsigned addition retains modulo-256 result width.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000004500` |
| Function interval (end exclusive) | `[0x0000000000004500, 0x0000000000004501)` |
| Input size | 3 P-Code operations |
| Input operations / provider records | 1 / 3 |
| Native SSA operations / varnodes | 3 / 5 |
| Input mode | Direct P-Code provider; Sleigh was bypassed |

## Exact function bytes

<details>
<summary>Show exact input bytes</summary>

_Not applicable: this fixture supplies Low P-Code directly and has no machine-code byte image._

</details>

## Decompiler input

<details>
<summary>Show symbols, signature, variables, types, and decoder context</summary>

- **Input mode:** hand-authored Low P-Code provider; Sleigh bypassed
- **Entry:** `0x0000000000004500`
- **Function end (exclusive):** `0x0000000000004501`
- **Context:** Direct P-Code provider; Sleigh was bypassed

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| _none enumerable from the attached provider_ |  |  |  |  |  |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint8_t |
| Calling convention | __cdecl |
| Full prototype | uint8_t __cdecl (uint8_t value @ register:0x0000000000000008:1) → register:0x0000000000000000:1 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| value | uint8_t | `register:0x0000000000000008:1` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| uint8_t | 1 bytes | unsigned integer | false | _no additional definition_ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 1 instructions and 3 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000004500`

```text
unique_1:1 = INT_ADD(register_0x8:1, 0x1:1)
register_0x0:1 = COPY(unique_1:1)
RETURN(0x0:8)
```

</details>

## Decompiled C

```c

uint8_t __cdecl pcode_byte_increment(uint8_t value)

{
  return value + 1;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_0["v0 · unique_1 · 1 bytes"]
  vn_2["v2 · 0x1 · 1 bytes"]
  vn_3["v3 · register:0x0 · 1 bytes"]
  vn_5["v5 · 0x0 · 8 bytes"]
  vn_7["v7 · register:0x8 · 1 bytes · value"]
  op_0{"op 0 · + · 0x0000000000004500 · block 0"}
  vn_7 -->|"in 0"| op_0
  vn_2 -->|"in 1"| op_0
  op_0 -->|out| vn_0
  op_1{"op 1 · copy · 0x0000000000004500 · block 0"}
  vn_0 -->|"in 0"| op_1
  op_1 -->|out| vn_3
  op_2{"op 2 · return · 0x0000000000004500 · block 0"}
  vn_5 -->|"in 0"| op_2
  vn_3 -->|"in 1"| op_2
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_2 varnode
  class vn_3 varnode
  class vn_5 varnode
  class vn_7 varnode
  class op_0 operation
  class op_1 operation
  class op_2 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
