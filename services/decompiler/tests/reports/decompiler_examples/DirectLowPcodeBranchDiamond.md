# DirectLowPcodeBranchDiamond

## Overview

> A direct Low P-Code conditional sequence branch preserves both return arms.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000004300` |
| Function interval (end exclusive) | `[0x0000000000004300, 0x0000000000004301)` |
| Input size | 6 P-Code operations |
| Input operations / provider records | 1 / 6 |
| Native SSA operations / varnodes | 6 / 10 |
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
- **Entry:** `0x0000000000004300`
- **Function end (exclusive):** `0x0000000000004301`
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
| Full prototype | uint64_t __cdecl (uint64_t condition @ register:0x0000000000000008:8) → register:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| condition | uint64_t | `register:0x0000000000000008:8` |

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
<summary>Show 1 instructions and 6 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000004300`

```text
unique_1:1 = INT_NOTEQUAL(register_0x8:8, 0x0:8)
CBRANCH(0x3:8, unique_1:1)
register_0x0:8 = COPY(0x5:8)
RETURN(0x0:8)
register_0x0:8 = COPY(0x9:8)
RETURN(0x0:8)
```

</details>

## Decompiled C

```c

uint64_t __cdecl pcode_branch_diamond(uint64_t condition)

{
  if (condition == 0) {
    return 5;
  }
  return 9;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_0["v0 · unique_1 · 1 bytes"]
  vn_2["v2 · 0x0 · 8 bytes"]
  vn_3["v3 · 0x3 · 1 bytes"]
  vn_5["v5 · register:0x0 · 8 bytes"]
  vn_6["v6 · 0x5 · 8 bytes"]
  vn_7["v7 · 0x0 · 8 bytes"]
  vn_8["v8 · register:0x0 · 8 bytes"]
  vn_9["v9 · 0x9 · 8 bytes"]
  vn_10["v10 · 0x0 · 8 bytes"]
  vn_13["v13 · register:0x8 · 8 bytes · condition"]
  op_0{"op 0 · == · 0x0000000000004300 · block 0"}
  vn_13 -->|"in 0"| op_0
  vn_2 -->|"in 1"| op_0
  op_0 -->|out| vn_0
  op_1{"op 1 · goto · 0x0000000000004300 · block 0"}
  vn_3 -->|"in 0"| op_1
  vn_0 -->|"in 1"| op_1
  op_2{"op 2 · copy · 0x0000000000004300 · block 2"}
  vn_6 -->|"in 0"| op_2
  op_2 -->|out| vn_5
  op_3{"op 3 · return · 0x0000000000004300 · block 2"}
  vn_7 -->|"in 0"| op_3
  vn_5 -->|"in 1"| op_3
  op_4{"op 4 · copy · 0x0000000000004300 · block 1"}
  vn_9 -->|"in 0"| op_4
  op_4 -->|out| vn_8
  op_5{"op 5 · return · 0x0000000000004300 · block 1"}
  vn_10 -->|"in 0"| op_5
  vn_8 -->|"in 1"| op_5
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_2 varnode
  class vn_3 varnode
  class vn_5 varnode
  class vn_6 varnode
  class vn_7 varnode
  class vn_8 varnode
  class vn_9 varnode
  class vn_10 varnode
  class vn_13 varnode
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
