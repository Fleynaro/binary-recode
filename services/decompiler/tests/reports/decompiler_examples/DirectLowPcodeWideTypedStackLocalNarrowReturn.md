# DirectLowPcodeWideTypedStackLocalNarrowReturn

## Overview

> A uint64 stack-local type preserves explicit narrow projections in C output.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000004060` |
| Function interval (end exclusive) | `[0x0000000000004060, 0x0000000000004067)` |
| Input size | 7 P-Code operations |
| Input operations / provider records | 7 / 7 |
| Native SSA operations / varnodes | 6 / 10 |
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
- **Entry:** `0x0000000000004060`
- **Function end (exclusive):** `0x0000000000004067`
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
| Full prototype | int32 generic_lowpcode_cc () → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| resultCode | uint64_t | `stack:0xffffffffffffffd8:8` | 0 | no |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| int32 | 4 bytes | signed integer | true | _no additional definition_ |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 7 instructions and 7 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000004060`

```text
unique_1:8 = INT_ADD(registers_0x8:8, 0xffffffffffffffd8:8)
```

#### Source address `0x0000000000004061`

```text
unique_2:8 = LOAD<data>(unique_1:8)
```

#### Source address `0x0000000000004062`

```text
unique_3:4 = SUBPIECE(unique_2:8, 0x0:8)
```

#### Source address `0x0000000000004063`

```text
unique_4:4 = SUBPIECE(unique_2:8, 0x4:8)
```

#### Source address `0x0000000000004064`

```text
unique_5:4 = INT_ADD(unique_3:4, unique_4:4)
```

#### Source address `0x0000000000004065`

```text
registers_0x0:4 = COPY(unique_5:4)
```

#### Source address `0x0000000000004066`

```text
RETURN(0x0:8)
```

</details>

## Decompiled C

```c

int32 generic_lowpcode_cc typed_wide_local_return(void)

{
  uint64_t resultCode;

  return (int4)resultCode + (int4)(resultCode >> 0x20);
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_6["v6 · unique_1 · 4 bytes"]
  vn_8["v8 · 0x0 · 8 bytes"]
  vn_9["v9 · unique_2 · 4 bytes"]
  vn_12["v12 · unique_3 · 4 bytes"]
  vn_15["v15 · registers:0x0 · 4 bytes"]
  vn_17["v17 · 0x0 · 8 bytes"]
  vn_21["v21 · stack:0xffffffffffffffd8 · 8 bytes · resultCode"]
  vn_22["v22 · unique_4 · 8 bytes"]
  vn_23["v23 · 0x20 · 4 bytes"]
  vn_24["v24 · 0x0 · 4 bytes"]
  op_2{"op 2 · SUB · 0x0000000000004062 · block 0"}
  vn_21 -->|"in 0"| op_2
  vn_8 -->|"in 1"| op_2
  op_2 -->|out| vn_6
  op_3{"op 3 · SUB · 0x0000000000004063 · block 0"}
  vn_22 -->|"in 0"| op_3
  vn_24 -->|"in 1"| op_3
  op_3 -->|out| vn_9
  op_4{"op 4 · + · 0x0000000000004064 · block 0"}
  vn_6 -->|"in 0"| op_4
  vn_9 -->|"in 1"| op_4
  op_4 -->|out| vn_12
  op_5{"op 5 · copy · 0x0000000000004065 · block 0"}
  vn_12 -->|"in 0"| op_5
  op_5 -->|out| vn_15
  op_6{"op 6 · return · 0x0000000000004066 · block 0"}
  vn_17 -->|"in 0"| op_6
  vn_15 -->|"in 1"| op_6
  op_7{"op 7 · &gt;&gt; · 0x0000000000004063 · block 0"}
  vn_21 -->|"in 0"| op_7
  vn_23 -->|"in 1"| op_7
  op_7 -->|out| vn_22
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_6 varnode
  class vn_8 varnode
  class vn_9 varnode
  class vn_12 varnode
  class vn_15 varnode
  class vn_17 varnode
  class vn_21 varnode
  class vn_22 varnode
  class vn_23 varnode
  class vn_24 varnode
  class op_2 operation
  class op_3 operation
  class op_4 operation
  class op_5 operation
  class op_6 operation
  class op_7 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
