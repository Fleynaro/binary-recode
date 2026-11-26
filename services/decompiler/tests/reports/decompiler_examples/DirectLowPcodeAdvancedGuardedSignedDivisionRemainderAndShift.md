# DirectLowPcodeAdvancedGuardedSignedDivisionRemainderAndShift

## Overview

> Ordered guards protect signed division, remainder and shift.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000008e00` |
| Function interval (end exclusive) | `[0x0000000000008e00, 0x0000000000008e1e)` |
| Input size | 30 P-Code operations |
| Input operations / provider records | 30 / 30 |
| Native SSA operations / varnodes | 30 / 49 |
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
- **Entry:** `0x0000000000008e00`
- **Function end (exclusive):** `0x0000000000008e1e`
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
| Full prototype | uint32 generic_lowpcode_cc (int32_t * input @ registers:0x0000000000000010:8, int32 divisor @ registers:0x0000000000000018:4, uint32 shift @ registers:0x0000000000000020:4, uint8_t * status @ registers:0x0000000000000028:8) → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| input | int32_t * | `registers:0x0000000000000010:8` |
| divisor | int32 | `registers:0x0000000000000018:4` |
| shift | uint32 | `registers:0x0000000000000020:4` |
| status | uint8_t * | `registers:0x0000000000000028:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| int32 | 4 bytes | signed integer | true | _no additional definition_ |
| int32_t * | 8 bytes | pointer | false | Element type: int32 |
| uint32 | 4 bytes | unsigned integer | false | _no additional definition_ |
| uint8_t | 1 bytes | unsigned integer | false | _no additional definition_ |
| uint8_t * | 8 bytes | pointer | false | Element type: uint8_t |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 30 instructions and 30 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000008e00`

```text
STORE<data>(registers_0x28:8, 0x0:1)
```

#### Source address `0x0000000000008e01`

```text
registers_0x80:1 = INT_EQUAL(registers_0x10:8, 0x0:8)
```

#### Source address `0x0000000000008e02`

```text
CBRANCH(loc_0x8e12, registers_0x80:1)
```

#### Source address `0x0000000000008e03`

```text
registers_0x88:4 = LOAD<data>(registers_0x10:8)
```

#### Source address `0x0000000000008e04`

```text
registers_0x80:1 = INT_EQUAL(registers_0x18:4, 0x0:4)
```

#### Source address `0x0000000000008e05`

```text
CBRANCH(loc_0x8e15, registers_0x80:1)
```

#### Source address `0x0000000000008e06`

```text
registers_0xb0:1 = INT_EQUAL(registers_0x88:4, 0x80000000:4)
```

#### Source address `0x0000000000008e07`

```text
registers_0xb8:1 = INT_EQUAL(registers_0x18:4, 0xffffffff:4)
```

#### Source address `0x0000000000008e08`

```text
registers_0x80:1 = BOOL_AND(registers_0xb0:1, registers_0xb8:1)
```

#### Source address `0x0000000000008e09`

```text
CBRANCH(loc_0x8e18, registers_0x80:1)
```

#### Source address `0x0000000000008e0a`

```text
registers_0x80:1 = INT_LESSEQUAL(0x20:4, registers_0x20:4)
```

#### Source address `0x0000000000008e0b`

```text
CBRANCH(loc_0x8e1b, registers_0x80:1)
```

#### Source address `0x0000000000008e0c`

```text
registers_0x90:4 = INT_SDIV(registers_0x88:4, registers_0x18:4)
```

#### Source address `0x0000000000008e0d`

```text
registers_0x98:4 = INT_SREM(registers_0x88:4, registers_0x18:4)
```

#### Source address `0x0000000000008e0e`

```text
registers_0xa0:4 = INT_LEFT(registers_0x90:4, registers_0x20:4)
```

#### Source address `0x0000000000008e0f`

```text
registers_0xa8:4 = INT_XOR(registers_0xa0:4, registers_0x98:4)
```

#### Source address `0x0000000000008e10`

```text
registers_0x0:4 = COPY(registers_0xa8:4)
```

#### Source address `0x0000000000008e11`

```text
RETURN(0x0:8)
```

#### Source address `0x0000000000008e12`

```text
STORE<data>(registers_0x28:8, 0x1:1)
```

#### Source address `0x0000000000008e13`

```text
registers_0x0:4 = COPY(0x0:4)
```

#### Source address `0x0000000000008e14`

```text
RETURN(0x0:8)
```

#### Source address `0x0000000000008e15`

```text
STORE<data>(registers_0x28:8, 0x2:1)
```

#### Source address `0x0000000000008e16`

```text
registers_0x0:4 = COPY(0x0:4)
```

#### Source address `0x0000000000008e17`

```text
RETURN(0x0:8)
```

#### Source address `0x0000000000008e18`

```text
STORE<data>(registers_0x28:8, 0x3:1)
```

#### Source address `0x0000000000008e19`

```text
registers_0x0:4 = COPY(0x0:4)
```

#### Source address `0x0000000000008e1a`

```text
RETURN(0x0:8)
```

#### Source address `0x0000000000008e1b`

```text
STORE<data>(registers_0x28:8, 0x4:1)
```

#### Source address `0x0000000000008e1c`

```text
registers_0x0:4 = COPY(0x0:4)
```

#### Source address `0x0000000000008e1d`

```text
RETURN(0x0:8)
```

</details>

## Decompiled C

```c

uint32 generic_lowpcode_cc
guarded_arithmetic(int32_t * input,int32 divisor,uint32 shift,uint8_t * status)

{
  int4 iVar1;

  *status = 0;
  if (input == (int32_t *)0x0) {
    *status = 1;
    return 0;
  }
  iVar1 = *input;
  if (divisor == 0) {
    *status = 2;
    return 0;
  }
  if (iVar1 == -0x80000000 && divisor == -1) {
    *status = 3;
    return 0;
  }
  if (shift < 0x20) {
    return iVar1 / divisor << shift ^ iVar1 % divisor;
  }
  *status = 4;
  return 0;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_0["v0 · const:native_object_1 · 8 bytes"]
  vn_2["v2 · 0x0 · 1 bytes"]
  vn_3["v3 · registers:0x80 · 1 bytes"]
  vn_5["v5 · 0x0 · 8 bytes"]
  vn_6["v6 · program:0x8e12 · 1 bytes"]
  vn_8["v8 · registers:0x88 · 4 bytes · iVar1"]
  vn_9["v9 · const:native_object_1 · 8 bytes"]
  vn_11["v11 · registers:0x80 · 1 bytes"]
  vn_13["v13 · 0x0 · 4 bytes"]
  vn_14["v14 · program:0x8e15 · 1 bytes"]
  vn_16["v16 · registers:0xb0 · 1 bytes"]
  vn_18["v18 · 0x80000000 · 4 bytes"]
  vn_19["v19 · registers:0xb8 · 1 bytes"]
  vn_21["v21 · 0xffffffff · 4 bytes"]
  vn_22["v22 · registers:0x80 · 1 bytes"]
  vn_25["v25 · program:0x8e18 · 1 bytes"]
  vn_27["v27 · registers:0x80 · 1 bytes"]
  vn_30["v30 · program:0x8e1b · 1 bytes"]
  vn_32["v32 · registers:0x90 · 4 bytes"]
  vn_35["v35 · registers:0x98 · 4 bytes"]
  vn_38["v38 · registers:0xa0 · 4 bytes"]
  vn_41["v41 · registers:0xa8 · 4 bytes"]
  vn_44["v44 · registers:0x0 · 4 bytes"]
  vn_46["v46 · 0x0 · 8 bytes"]
  vn_47["v47 · const:native_object_1 · 8 bytes"]
  vn_49["v49 · 0x4 · 1 bytes"]
  vn_50["v50 · registers:0x0 · 4 bytes"]
  vn_51["v51 · 0x0 · 4 bytes"]
  vn_52["v52 · 0x0 · 8 bytes"]
  vn_53["v53 · const:native_object_1 · 8 bytes"]
  vn_55["v55 · 0x3 · 1 bytes"]
  vn_56["v56 · registers:0x0 · 4 bytes"]
  vn_57["v57 · 0x0 · 4 bytes"]
  vn_58["v58 · 0x0 · 8 bytes"]
  vn_59["v59 · const:native_object_1 · 8 bytes"]
  vn_61["v61 · 0x2 · 1 bytes"]
  vn_62["v62 · registers:0x0 · 4 bytes"]
  vn_63["v63 · 0x0 · 4 bytes"]
  vn_64["v64 · 0x0 · 8 bytes"]
  vn_65["v65 · const:native_object_1 · 8 bytes"]
  vn_67["v67 · 0x1 · 1 bytes"]
  vn_68["v68 · registers:0x0 · 4 bytes"]
  vn_69["v69 · 0x0 · 4 bytes"]
  vn_70["v70 · 0x0 · 8 bytes"]
  vn_76["v76 · registers:0x10 · 8 bytes · input"]
  vn_77["v77 · registers:0x18 · 4 bytes · divisor"]
  vn_78["v78 · registers:0x20 · 4 bytes · shift"]
  vn_79["v79 · registers:0x28 · 8 bytes · status"]
  vn_85["v85 · 0x20 · 4 bytes"]
  op_0{"op 0 · store · 0x0000000000008e00 · block 0"}
  vn_0 -->|"in 0"| op_0
  vn_79 -->|"in 1"| op_0
  vn_2 -->|"in 2"| op_0
  op_1{"op 1 · == · 0x0000000000008e01 · block 0"}
  vn_76 -->|"in 0"| op_1
  vn_5 -->|"in 1"| op_1
  op_1 -->|out| vn_3
  op_2{"op 2 · goto · 0x0000000000008e02 · block 0"}
  vn_6 -->|"in 0"| op_2
  vn_3 -->|"in 1"| op_2
  op_3{"op 3 · load · 0x0000000000008e03 · block 2"}
  vn_9 -->|"in 0"| op_3
  vn_76 -->|"in 1"| op_3
  op_3 -->|out| vn_8
  op_4{"op 4 · == · 0x0000000000008e04 · block 2"}
  vn_77 -->|"in 0"| op_4
  vn_13 -->|"in 1"| op_4
  op_4 -->|out| vn_11
  op_5{"op 5 · goto · 0x0000000000008e05 · block 2"}
  vn_14 -->|"in 0"| op_5
  vn_11 -->|"in 1"| op_5
  op_6{"op 6 · == · 0x0000000000008e06 · block 4"}
  vn_8 -->|"in 0"| op_6
  vn_18 -->|"in 1"| op_6
  op_6 -->|out| vn_16
  op_7{"op 7 · == · 0x0000000000008e07 · block 4"}
  vn_77 -->|"in 0"| op_7
  vn_21 -->|"in 1"| op_7
  op_7 -->|out| vn_19
  op_8{"op 8 · &amp;&amp; · 0x0000000000008e08 · block 4"}
  vn_16 -->|"in 0"| op_8
  vn_19 -->|"in 1"| op_8
  op_8 -->|out| vn_22
  op_9{"op 9 · goto · 0x0000000000008e09 · block 4"}
  vn_25 -->|"in 0"| op_9
  vn_22 -->|"in 1"| op_9
  op_10{"op 10 · &lt; · 0x0000000000008e0a · block 6"}
  vn_78 -->|"in 0"| op_10
  vn_85 -->|"in 1"| op_10
  op_10 -->|out| vn_27
  op_11{"op 11 · goto · 0x0000000000008e0b · block 6"}
  vn_30 -->|"in 0"| op_11
  vn_27 -->|"in 1"| op_11
  op_12{"op 12 · / · 0x0000000000008e0c · block 8"}
  vn_8 -->|"in 0"| op_12
  vn_77 -->|"in 1"| op_12
  op_12 -->|out| vn_32
  op_13{"op 13 · % · 0x0000000000008e0d · block 8"}
  vn_8 -->|"in 0"| op_13
  vn_77 -->|"in 1"| op_13
  op_13 -->|out| vn_35
  op_14{"op 14 · &lt;&lt; · 0x0000000000008e0e · block 8"}
  vn_32 -->|"in 0"| op_14
  vn_78 -->|"in 1"| op_14
  op_14 -->|out| vn_38
  op_15{"op 15 · ^ · 0x0000000000008e0f · block 8"}
  vn_38 -->|"in 0"| op_15
  vn_35 -->|"in 1"| op_15
  op_15 -->|out| vn_41
  op_16{"op 16 · copy · 0x0000000000008e10 · block 8"}
  vn_41 -->|"in 0"| op_16
  op_16 -->|out| vn_44
  op_17{"op 17 · return · 0x0000000000008e11 · block 8"}
  vn_46 -->|"in 0"| op_17
  vn_44 -->|"in 1"| op_17
  op_18{"op 18 · store · 0x0000000000008e1b · block 7"}
  vn_47 -->|"in 0"| op_18
  vn_79 -->|"in 1"| op_18
  vn_49 -->|"in 2"| op_18
  op_19{"op 19 · copy · 0x0000000000008e1c · block 7"}
  vn_51 -->|"in 0"| op_19
  op_19 -->|out| vn_50
  op_20{"op 20 · return · 0x0000000000008e1d · block 7"}
  vn_52 -->|"in 0"| op_20
  vn_50 -->|"in 1"| op_20
  op_21{"op 21 · store · 0x0000000000008e18 · block 5"}
  vn_53 -->|"in 0"| op_21
  vn_79 -->|"in 1"| op_21
  vn_55 -->|"in 2"| op_21
  op_22{"op 22 · copy · 0x0000000000008e19 · block 5"}
  vn_57 -->|"in 0"| op_22
  op_22 -->|out| vn_56
  op_23{"op 23 · return · 0x0000000000008e1a · block 5"}
  vn_58 -->|"in 0"| op_23
  vn_56 -->|"in 1"| op_23
  op_24{"op 24 · store · 0x0000000000008e15 · block 3"}
  vn_59 -->|"in 0"| op_24
  vn_79 -->|"in 1"| op_24
  vn_61 -->|"in 2"| op_24
  op_25{"op 25 · copy · 0x0000000000008e16 · block 3"}
  vn_63 -->|"in 0"| op_25
  op_25 -->|out| vn_62
  op_26{"op 26 · return · 0x0000000000008e17 · block 3"}
  vn_64 -->|"in 0"| op_26
  vn_62 -->|"in 1"| op_26
  op_27{"op 27 · store · 0x0000000000008e12 · block 1"}
  vn_65 -->|"in 0"| op_27
  vn_79 -->|"in 1"| op_27
  vn_67 -->|"in 2"| op_27
  op_28{"op 28 · copy · 0x0000000000008e13 · block 1"}
  vn_69 -->|"in 0"| op_28
  op_28 -->|out| vn_68
  op_29{"op 29 · return · 0x0000000000008e14 · block 1"}
  vn_70 -->|"in 0"| op_29
  vn_68 -->|"in 1"| op_29
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_2 varnode
  class vn_3 varnode
  class vn_5 varnode
  class vn_6 varnode
  class vn_8 varnode
  class vn_9 varnode
  class vn_11 varnode
  class vn_13 varnode
  class vn_14 varnode
  class vn_16 varnode
  class vn_18 varnode
  class vn_19 varnode
  class vn_21 varnode
  class vn_22 varnode
  class vn_25 varnode
  class vn_27 varnode
  class vn_30 varnode
  class vn_32 varnode
  class vn_35 varnode
  class vn_38 varnode
  class vn_41 varnode
  class vn_44 varnode
  class vn_46 varnode
  class vn_47 varnode
  class vn_49 varnode
  class vn_50 varnode
  class vn_51 varnode
  class vn_52 varnode
  class vn_53 varnode
  class vn_55 varnode
  class vn_56 varnode
  class vn_57 varnode
  class vn_58 varnode
  class vn_59 varnode
  class vn_61 varnode
  class vn_62 varnode
  class vn_63 varnode
  class vn_64 varnode
  class vn_65 varnode
  class vn_67 varnode
  class vn_68 varnode
  class vn_69 varnode
  class vn_70 varnode
  class vn_76 varnode
  class vn_77 varnode
  class vn_78 varnode
  class vn_79 varnode
  class vn_85 varnode
  class op_0 operation
  class op_1 operation
  class op_2 operation
  class op_3 operation
  class op_4 operation
  class op_5 operation
  class op_6 operation
  class op_7 operation
  class op_8 operation
  class op_9 operation
  class op_10 operation
  class op_11 operation
  class op_12 operation
  class op_13 operation
  class op_14 operation
  class op_15 operation
  class op_16 operation
  class op_17 operation
  class op_18 operation
  class op_19 operation
  class op_20 operation
  class op_21 operation
  class op_22 operation
  class op_23 operation
  class op_24 operation
  class op_25 operation
  class op_26 operation
  class op_27 operation
  class op_28 operation
  class op_29 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
