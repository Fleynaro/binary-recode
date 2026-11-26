# DirectLowPcodeArithmeticEndToEnd

## Overview

> Hand-authored Low P-Code arithmetic passed directly to native analysis.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000004000` |
| Function interval (end exclusive) | `[0x0000000000004000, 0x0000000000004001)` |
| Input size | 15 P-Code operations |
| Input operations / provider records | 1 / 15 |
| Native SSA operations / varnodes | 11 / 19 |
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
- **Entry:** `0x0000000000004000`
- **Function end (exclusive):** `0x0000000000004001`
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
| Full prototype | uint64_t __cdecl (uint64_t value @ register:0x0000000000000008:8, uint64_t bias @ register:0x0000000000000010:8) → register:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| value | uint64_t | `register:0x0000000000000008:8` |
| bias | uint64_t | `register:0x0000000000000010:8` |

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
<summary>Show 1 instructions and 15 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000004000`

```text
unique_1:8 = COPY(register_0x8:8)
unique_2:8 = INT_ADD(unique_1:8, register_0x10:8)
unique_3:8 = INT_MULT(unique_2:8, 0x3:8)
unique_4:8 = INT_XOR(unique_3:8, 0x55:8)
unique_5:8 = INT_AND(unique_4:8, 0xffff:8)
unique_6:8 = INT_OR(unique_5:8, 0x10000:8)
unique_7:8 = INT_LEFT(unique_6:8, 0x1:8)
unique_8:8 = INT_RIGHT(unique_7:8, 0x1:8)
unique_9:8 = INT_SUB(unique_8:8, 0x2:8)
unique_10:1 = INT_EQUAL(unique_9:8, 0x0:8)
unique_11:1 = BOOL_NEGATE(unique_10:1)
unique_12:8 = INT_ZEXT(unique_11:1)
unique_13:8 = INT_ADD(unique_9:8, unique_12:8)
register_0x0:8 = COPY(unique_13:8)
RETURN(0x0:8)
```

</details>

## Decompiled C

```c

uint64_t __cdecl pcode_arithmetic(uint64_t value,uint64_t bias)

{
  int8 iVar1;

  iVar1 = (((value + bias) * 3 ^ 0x55) & 0xffff | 0x10000) - 2;
  return iVar1 + (uint8)(iVar1 != 0);
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_2["v2 · unique_1 · 8 bytes"]
  vn_5["v5 · unique_2 · 8 bytes"]
  vn_7["v7 · 0x3 · 8 bytes"]
  vn_8["v8 · unique_3 · 8 bytes"]
  vn_10["v10 · 0x55 · 8 bytes"]
  vn_11["v11 · unique_4 · 8 bytes"]
  vn_13["v13 · 0xffff · 8 bytes"]
  vn_14["v14 · unique_5 · 8 bytes"]
  vn_16["v16 · 0x10000 · 8 bytes"]
  vn_23["v23 · unique_6 · 8 bytes · iVar1"]
  vn_26["v26 · unique_7 · 1 bytes"]
  vn_28["v28 · 0x0 · 8 bytes"]
  vn_31["v31 · unique_8 · 8 bytes"]
  vn_33["v33 · unique_9 · 8 bytes"]
  vn_36["v36 · register:0x0 · 8 bytes"]
  vn_38["v38 · 0x0 · 8 bytes"]
  vn_40["v40 · register:0x8 · 8 bytes · value"]
  vn_41["v41 · register:0x10 · 8 bytes · bias"]
  vn_49["v49 · 0x2 · 8 bytes"]
  op_1{"op 1 · + · 0x0000000000004000 · block 0"}
  vn_40 -->|"in 0"| op_1
  vn_41 -->|"in 1"| op_1
  op_1 -->|out| vn_2
  op_2{"op 2 · * · 0x0000000000004000 · block 0"}
  vn_2 -->|"in 0"| op_2
  vn_7 -->|"in 1"| op_2
  op_2 -->|out| vn_5
  op_3{"op 3 · ^ · 0x0000000000004000 · block 0"}
  vn_5 -->|"in 0"| op_3
  vn_10 -->|"in 1"| op_3
  op_3 -->|out| vn_8
  op_4{"op 4 · &amp; · 0x0000000000004000 · block 0"}
  vn_8 -->|"in 0"| op_4
  vn_13 -->|"in 1"| op_4
  op_4 -->|out| vn_11
  op_5{"op 5 · | · 0x0000000000004000 · block 0"}
  vn_11 -->|"in 0"| op_5
  vn_16 -->|"in 1"| op_5
  op_5 -->|out| vn_14
  op_8{"op 8 · - · 0x0000000000004000 · block 0"}
  vn_14 -->|"in 0"| op_8
  vn_49 -->|"in 1"| op_8
  op_8 -->|out| vn_23
  op_9{"op 9 · != · 0x0000000000004000 · block 0"}
  vn_23 -->|"in 0"| op_9
  vn_28 -->|"in 1"| op_9
  op_9 -->|out| vn_26
  op_11{"op 11 · ZEXT · 0x0000000000004000 · block 0"}
  vn_26 -->|"in 0"| op_11
  op_11 -->|out| vn_31
  op_12{"op 12 · + · 0x0000000000004000 · block 0"}
  vn_23 -->|"in 0"| op_12
  vn_31 -->|"in 1"| op_12
  op_12 -->|out| vn_33
  op_13{"op 13 · copy · 0x0000000000004000 · block 0"}
  vn_33 -->|"in 0"| op_13
  op_13 -->|out| vn_36
  op_14{"op 14 · return · 0x0000000000004000 · block 0"}
  vn_38 -->|"in 0"| op_14
  vn_36 -->|"in 1"| op_14
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_2 varnode
  class vn_5 varnode
  class vn_7 varnode
  class vn_8 varnode
  class vn_10 varnode
  class vn_11 varnode
  class vn_13 varnode
  class vn_14 varnode
  class vn_16 varnode
  class vn_23 varnode
  class vn_26 varnode
  class vn_28 varnode
  class vn_31 varnode
  class vn_33 varnode
  class vn_36 varnode
  class vn_38 varnode
  class vn_40 varnode
  class vn_41 varnode
  class vn_49 varnode
  class op_1 operation
  class op_2 operation
  class op_3 operation
  class op_4 operation
  class op_5 operation
  class op_8 operation
  class op_9 operation
  class op_11 operation
  class op_12 operation
  class op_13 operation
  class op_14 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
