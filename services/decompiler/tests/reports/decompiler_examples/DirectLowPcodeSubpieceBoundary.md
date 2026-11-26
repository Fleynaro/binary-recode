# DirectLowPcodeSubpieceBoundary

## Overview

> A direct Low P-Code SUBPIECE window crosses the join between two 64-bit inputs.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000004400` |
| Function interval (end exclusive) | `[0x0000000000004400, 0x0000000000004401)` |
| Input size | 4 P-Code operations |
| Input operations / provider records | 1 / 4 |
| Native SSA operations / varnodes | 6 / 9 |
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
- **Entry:** `0x0000000000004400`
- **Function end (exclusive):** `0x0000000000004401`
- **Context:** Direct P-Code provider; Sleigh was bypassed

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| _none enumerable from the attached provider_ |  |  |  |  |  |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint64_t |
| Calling convention | __cdecl |
| Full prototype | uint64_t __cdecl (uint64_t high @ register:0x0000000000000008:8, uint64_t low @ register:0x0000000000000010:8) → register:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| high | uint64_t | `register:0x0000000000000008:8` |
| low | uint64_t | `register:0x0000000000000010:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 1 instructions and 4 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000004400`

```text
unique_1:16 = PIECE(register_0x8:8, register_0x10:8)
unique_2:8 = SUBPIECE(unique_1:16, 0x7:8)
register_0x0:8 = COPY(unique_2:8)
RETURN(0x0:8)
```

</details>

## Decompiled C

```c

uint64_t __cdecl pcode_subpiece_boundary(uint64_t high,uint64_t low)

{
  undefined1 axVar1 [16];

  axVar1._8_8_ = high;
  axVar1._0_8_ = low;
  return axVar1._7_8_;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_0["v0 · unique_1 · 16 bytes · axVar1"]
  vn_3["v3 · unique_2 · 8 bytes"]
  vn_5["v5 · 0x7 · 8 bytes"]
  vn_6["v6 · register:0x0 · 8 bytes"]
  vn_8["v8 · 0x0 · 8 bytes"]
  vn_10["v10 · register:0x8 · 8 bytes · high"]
  vn_11["v11 · register:0x10 · 8 bytes · low"]
  vn_14["v14 · unique_3 · 8 bytes · axVar1"]
  vn_15["v15 · unique_1 · 8 bytes · axVar1"]
  op_0{"op 0 · CONCAT · 0x0000000000004400 · block 0"}
  vn_14 -->|"in 0"| op_0
  vn_15 -->|"in 1"| op_0
  op_0 -->|out| vn_0
  op_1{"op 1 · SUB · 0x0000000000004400 · block 0"}
  vn_0 -->|"in 0"| op_1
  vn_5 -->|"in 1"| op_1
  op_1 -->|out| vn_3
  op_2{"op 2 · copy · 0x0000000000004400 · block 0"}
  vn_3 -->|"in 0"| op_2
  op_2 -->|out| vn_6
  op_3{"op 3 · return · 0x0000000000004400 · block 0"}
  vn_8 -->|"in 0"| op_3
  vn_6 -->|"in 1"| op_3
  op_4{"op 4 · copy · 0x0000000000004400 · block 0"}
  vn_10 -->|"in 0"| op_4
  op_4 -->|out| vn_14
  op_5{"op 5 · copy · 0x0000000000004400 · block 0"}
  vn_11 -->|"in 0"| op_5
  op_5 -->|out| vn_15
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_3 varnode
  class vn_5 varnode
  class vn_6 varnode
  class vn_8 varnode
  class vn_10 varnode
  class vn_11 varnode
  class vn_14 varnode
  class vn_15 varnode
  class op_0 operation
  class op_1 operation
  class op_2 operation
  class op_3 operation
  class op_4 operation
  class op_5 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
