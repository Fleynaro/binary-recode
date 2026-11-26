# DirectLowPcodeTypedStackStructureLocal

## Overview

> A provider-assigned stack structure type selects both named fields in C output.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000004050` |
| Function interval (end exclusive) | `[0x0000000000004050, 0x0000000000004057)` |
| Input size | 7 P-Code operations |
| Input operations / provider records | 7 / 7 |
| Native SSA operations / varnodes | 5 / 8 |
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
- **Entry:** `0x0000000000004050`
- **Function end (exclusive):** `0x0000000000004057`
- **Context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| _none enumerable from the attached provider_ |  |  |  |  |  |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint32 |
| Calling convention | generic_lowpcode_cc |
| Full prototype | uint32 generic_lowpcode_cc () → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| ped | Ped | `stack:0xffffffffffffffe0:8` | 0 | yes |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| Ped | 8 bytes | structure | true | struct Ped { uint32 health; uint32 ammo; };<br/>health @ +0x0; uint32<br/>ammo @ +0x4; uint32 |
| uint32 | 4 bytes | unsigned integer | false | _no additional definition_ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 7 instructions and 7 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000004050`

```text
unique_1:8 = INT_ADD(registers_0x8:8, 0xffffffffffffffe0:8)
```

#### Source address `0x0000000000004051`

```text
unique_2:8 = LOAD<data>(unique_1:8)
```

#### Source address `0x0000000000004052`

```text
unique_3:4 = SUBPIECE(unique_2:8, 0x0:8)
```

#### Source address `0x0000000000004053`

```text
unique_4:4 = SUBPIECE(unique_2:8, 0x4:8)
```

#### Source address `0x0000000000004054`

```text
unique_5:4 = INT_ADD(unique_3:4, unique_4:4)
```

#### Source address `0x0000000000004055`

```text
registers_0x0:4 = COPY(unique_5:4)
```

#### Source address `0x0000000000004056`

```text
RETURN(0x0:8)
```

</details>

## Decompiled C

```c
struct Ped { uint32 health; uint32 ammo; };

uint32 generic_lowpcode_cc typed_stack_ped(void)

{
  Ped ped;

  return ped.health + ped.ammo;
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
  vn_11["v11 · 0x4 · 8 bytes"]
  vn_12["v12 · unique_3 · 4 bytes"]
  vn_15["v15 · registers:0x0 · 4 bytes"]
  vn_17["v17 · 0x0 · 8 bytes"]
  vn_21["v21 · stack:0xffffffffffffffe0 · 8 bytes · ped"]
  op_2{"op 2 · SUB · 0x0000000000004052 · block 0"}
  vn_21 -->|"in 0"| op_2
  vn_8 -->|"in 1"| op_2
  op_2 -->|out| vn_6
  op_3{"op 3 · SUB · 0x0000000000004053 · block 0"}
  vn_21 -->|"in 0"| op_3
  vn_11 -->|"in 1"| op_3
  op_3 -->|out| vn_9
  op_4{"op 4 · + · 0x0000000000004054 · block 0"}
  vn_6 -->|"in 0"| op_4
  vn_9 -->|"in 1"| op_4
  op_4 -->|out| vn_12
  op_5{"op 5 · copy · 0x0000000000004055 · block 0"}
  vn_12 -->|"in 0"| op_5
  op_5 -->|out| vn_15
  op_6{"op 6 · return · 0x0000000000004056 · block 0"}
  vn_17 -->|"in 0"| op_6
  vn_15 -->|"in 1"| op_6
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_6 varnode
  class vn_8 varnode
  class vn_9 varnode
  class vn_11 varnode
  class vn_12 varnode
  class vn_15 varnode
  class vn_17 varnode
  class vn_21 varnode
  class op_2 operation
  class op_3 operation
  class op_4 operation
  class op_5 operation
  class op_6 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
