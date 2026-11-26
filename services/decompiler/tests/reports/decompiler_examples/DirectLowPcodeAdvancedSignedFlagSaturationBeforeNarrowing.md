# DirectLowPcodeAdvancedSignedFlagSaturationBeforeNarrowing

## Overview

> Two signed overflow flags select 32-bit clamps before a signed-byte clamp.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000008a00` |
| Function interval (end exclusive) | `[0x0000000000008a00, 0x0000000000008a1e)` |
| Input size | 30 P-Code operations |
| Input operations / provider records | 30 / 30 |
| Native SSA operations / varnodes | 30 / 45 |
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
- **Entry:** `0x0000000000008a00`
- **Function end (exclusive):** `0x0000000000008a1e`
- **Context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| _none enumerable from the attached provider_ |  |  |  |  |  |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | int8_t |
| Calling convention | generic_lowpcode_cc |
| Full prototype | int8_t generic_lowpcode_cc (int32 a @ registers:0x0000000000000010:4, int32 b @ registers:0x0000000000000018:4, int32 c @ registers:0x0000000000000020:4, int32_t * wide_out @ registers:0x0000000000000028:8) → registers:0x0000000000000000:1 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| a | int32 | `registers:0x0000000000000010:4` |
| b | int32 | `registers:0x0000000000000018:4` |
| c | int32 | `registers:0x0000000000000020:4` |
| wide_out | int32_t * | `registers:0x0000000000000028:8` |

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
| int8_t | 1 bytes | signed integer | true | _no additional definition_ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 30 instructions and 30 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000008a00`

```text
registers_0x80:4 = INT_ADD(registers_0x10:4, registers_0x18:4)
```

#### Source address `0x0000000000008a01`

```text
registers_0x90:1 = INT_SCARRY(registers_0x10:4, registers_0x18:4)
```

#### Source address `0x0000000000008a02`

```text
CBRANCH(loc_0x8a04, registers_0x90:1)
```

#### Source address `0x0000000000008a03`

```text
BRANCH(loc_0x8a09)
```

#### Source address `0x0000000000008a04`

```text
registers_0x98:1 = INT_SLESS(registers_0x10:4, 0x0:4)
```

#### Source address `0x0000000000008a05`

```text
CBRANCH(loc_0x8a08, registers_0x98:1)
```

#### Source address `0x0000000000008a06`

```text
registers_0x80:4 = COPY(0x7fffffff:4)
```

#### Source address `0x0000000000008a07`

```text
BRANCH(loc_0x8a09)
```

#### Source address `0x0000000000008a08`

```text
registers_0x80:4 = COPY(0x80000000:4)
```

#### Source address `0x0000000000008a09`

```text
registers_0x88:4 = INT_SUB(registers_0x80:4, registers_0x20:4)
```

#### Source address `0x0000000000008a0a`

```text
registers_0x90:1 = INT_SBORROW(registers_0x80:4, registers_0x20:4)
```

#### Source address `0x0000000000008a0b`

```text
CBRANCH(loc_0x8a0d, registers_0x90:1)
```

#### Source address `0x0000000000008a0c`

```text
BRANCH(loc_0x8a12)
```

#### Source address `0x0000000000008a0d`

```text
registers_0x98:1 = INT_SLESS(registers_0x80:4, 0x0:4)
```

#### Source address `0x0000000000008a0e`

```text
CBRANCH(loc_0x8a11, registers_0x98:1)
```

#### Source address `0x0000000000008a0f`

```text
registers_0x88:4 = COPY(0x7fffffff:4)
```

#### Source address `0x0000000000008a10`

```text
BRANCH(loc_0x8a12)
```

#### Source address `0x0000000000008a11`

```text
registers_0x88:4 = COPY(0x80000000:4)
```

#### Source address `0x0000000000008a12`

```text
STORE<data>(registers_0x28:8, registers_0x88:4)
```

#### Source address `0x0000000000008a13`

```text
registers_0x98:1 = INT_SLESS(registers_0x88:4, 0xffffff80:4)
```

#### Source address `0x0000000000008a14`

```text
CBRANCH(loc_0x8a1a, registers_0x98:1)
```

#### Source address `0x0000000000008a15`

```text
registers_0x90:1 = INT_SLESS(0x7f:4, registers_0x88:4)
```

#### Source address `0x0000000000008a16`

```text
CBRANCH(loc_0x8a1c, registers_0x90:1)
```

#### Source address `0x0000000000008a17`

```text
registers_0xe0:1 = SUBPIECE(registers_0x88:4, 0x0:4)
```

#### Source address `0x0000000000008a18`

```text
registers_0x0:1 = COPY(registers_0xe0:1)
```

#### Source address `0x0000000000008a19`

```text
RETURN(0x0:8)
```

#### Source address `0x0000000000008a1a`

```text
registers_0x0:1 = COPY(0x80:1)
```

#### Source address `0x0000000000008a1b`

```text
RETURN(0x0:8)
```

#### Source address `0x0000000000008a1c`

```text
registers_0x0:1 = COPY(0x7f:1)
```

#### Source address `0x0000000000008a1d`

```text
RETURN(0x0:8)
```

</details>

## Decompiled C

```c

int8_t generic_lowpcode_cc saturating_chain(int32 a,int32 b,int32 c,int32_t * wide_out)

{
  int4 iVar1;
  int4 iVar2;

  iVar1 = a + b;
  if (SCARRY4(a,b)) {
    if (a < 0) {
      iVar1 = -0x80000000;
    }
    else {
      iVar1 = 0x7fffffff;
    }
  }
  iVar2 = iVar1 - c;
  if (SBORROW4(iVar1,c)) {
    if (iVar1 < 0) {
      iVar2 = -0x80000000;
    }
    else {
      iVar2 = 0x7fffffff;
    }
  }
  *wide_out = iVar2;
  if (iVar2 < -0x80) {
    return 0x80;
  }
  if (iVar2 < 0x80) {
    return (char)iVar2;
  }
  return 0x7f;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_0["v0 · registers:0x80 · 4 bytes · iVar1"]
  vn_3["v3 · registers:0x90 · 1 bytes"]
  vn_6["v6 · program:0x8a04 · 1 bytes"]
  vn_9["v9 · registers:0x88 · 4 bytes · iVar2"]
  vn_12["v12 · registers:0x90 · 1 bytes"]
  vn_15["v15 · program:0x8a0d · 1 bytes"]
  vn_18["v18 · const:native_object_1 · 8 bytes"]
  vn_21["v21 · registers:0x98 · 1 bytes"]
  vn_24["v24 · program:0x8a1a · 1 bytes"]
  vn_26["v26 · registers:0x90 · 1 bytes"]
  vn_29["v29 · program:0x8a1c · 1 bytes"]
  vn_31["v31 · registers:0xe0 · 1 bytes"]
  vn_33["v33 · 0x0 · 4 bytes"]
  vn_34["v34 · registers:0x0 · 1 bytes"]
  vn_36["v36 · 0x0 · 8 bytes"]
  vn_37["v37 · registers:0x0 · 1 bytes"]
  vn_38["v38 · 0x7f · 1 bytes"]
  vn_39["v39 · 0x0 · 8 bytes"]
  vn_40["v40 · registers:0x0 · 1 bytes"]
  vn_41["v41 · 0x80 · 1 bytes"]
  vn_42["v42 · 0x0 · 8 bytes"]
  vn_43["v43 · registers:0x98 · 1 bytes"]
  vn_45["v45 · 0x0 · 4 bytes"]
  vn_46["v46 · program:0x8a11 · 1 bytes"]
  vn_48["v48 · registers:0x88 · 4 bytes · iVar2"]
  vn_49["v49 · 0x7fffffff · 4 bytes"]
  vn_50["v50 · program:0x8a12 · 1 bytes"]
  vn_51["v51 · registers:0x88 · 4 bytes · iVar2"]
  vn_52["v52 · 0x80000000 · 4 bytes"]
  vn_53["v53 · registers:0x98 · 1 bytes"]
  vn_55["v55 · 0x0 · 4 bytes"]
  vn_56["v56 · program:0x8a08 · 1 bytes"]
  vn_58["v58 · registers:0x80 · 4 bytes · iVar1"]
  vn_59["v59 · 0x7fffffff · 4 bytes"]
  vn_60["v60 · program:0x8a09 · 1 bytes"]
  vn_61["v61 · registers:0x80 · 4 bytes · iVar1"]
  vn_62["v62 · 0x80000000 · 4 bytes"]
  vn_66["v66 · registers:0x10 · 4 bytes · a"]
  vn_67["v67 · registers:0x18 · 4 bytes · b"]
  vn_68["v68 · registers:0x20 · 4 bytes · c"]
  vn_69["v69 · registers:0x28 · 8 bytes · wide_out"]
  vn_70["v70 · registers:0x80 · 4 bytes · iVar1"]
  vn_74["v74 · registers:0x88 · 4 bytes · iVar2"]
  vn_95["v95 · 0xffffff80 · 4 bytes"]
  vn_97["v97 · 0x80 · 4 bytes"]
  op_0{"op 0 · + · 0x0000000000008a00 · block 0"}
  vn_66 -->|"in 0"| op_0
  vn_67 -->|"in 1"| op_0
  op_0 -->|out| vn_0
  op_1{"op 1 · SCARRY · 0x0000000000008a01 · block 0"}
  vn_66 -->|"in 0"| op_1
  vn_67 -->|"in 1"| op_1
  op_1 -->|out| vn_3
  op_2{"op 2 · goto · 0x0000000000008a02 · block 0"}
  vn_6 -->|"in 0"| op_2
  vn_3 -->|"in 1"| op_2
  op_4{"op 4 · - · 0x0000000000008a09 · block 4"}
  vn_70 -->|"in 0"| op_4
  vn_68 -->|"in 1"| op_4
  op_4 -->|out| vn_9
  op_5{"op 5 · SBORROW · 0x0000000000008a0a · block 4"}
  vn_70 -->|"in 0"| op_5
  vn_68 -->|"in 1"| op_5
  op_5 -->|out| vn_12
  op_6{"op 6 · goto · 0x0000000000008a0b · block 4"}
  vn_15 -->|"in 0"| op_6
  vn_12 -->|"in 1"| op_6
  op_8{"op 8 · store · 0x0000000000008a12 · block 8"}
  vn_18 -->|"in 0"| op_8
  vn_69 -->|"in 1"| op_8
  vn_74 -->|"in 2"| op_8
  op_9{"op 9 · &lt; · 0x0000000000008a13 · block 8"}
  vn_74 -->|"in 0"| op_9
  vn_95 -->|"in 1"| op_9
  op_9 -->|out| vn_21
  op_10{"op 10 · goto · 0x0000000000008a14 · block 8"}
  vn_24 -->|"in 0"| op_10
  vn_21 -->|"in 1"| op_10
  op_11{"op 11 · &lt; · 0x0000000000008a15 · block 9"}
  vn_74 -->|"in 0"| op_11
  vn_97 -->|"in 1"| op_11
  op_11 -->|out| vn_26
  op_12{"op 12 · goto · 0x0000000000008a16 · block 9"}
  vn_29 -->|"in 0"| op_12
  vn_26 -->|"in 1"| op_12
  op_13{"op 13 · SUB · 0x0000000000008a17 · block 10"}
  vn_74 -->|"in 0"| op_13
  vn_33 -->|"in 1"| op_13
  op_13 -->|out| vn_31
  op_14{"op 14 · copy · 0x0000000000008a18 · block 10"}
  vn_31 -->|"in 0"| op_14
  op_14 -->|out| vn_34
  op_15{"op 15 · return · 0x0000000000008a19 · block 10"}
  vn_36 -->|"in 0"| op_15
  vn_34 -->|"in 1"| op_15
  op_16{"op 16 · copy · 0x0000000000008a1c · block 11"}
  vn_38 -->|"in 0"| op_16
  op_16 -->|out| vn_37
  op_17{"op 17 · return · 0x0000000000008a1d · block 11"}
  vn_39 -->|"in 0"| op_17
  vn_37 -->|"in 1"| op_17
  op_18{"op 18 · copy · 0x0000000000008a1a · block 12"}
  vn_41 -->|"in 0"| op_18
  op_18 -->|out| vn_40
  op_19{"op 19 · return · 0x0000000000008a1b · block 12"}
  vn_42 -->|"in 0"| op_19
  vn_40 -->|"in 1"| op_19
  op_20{"op 20 · &lt; · 0x0000000000008a0d · block 5"}
  vn_70 -->|"in 0"| op_20
  vn_45 -->|"in 1"| op_20
  op_20 -->|out| vn_43
  op_21{"op 21 · goto · 0x0000000000008a0e · block 5"}
  vn_46 -->|"in 0"| op_21
  vn_43 -->|"in 1"| op_21
  op_22{"op 22 · copy · 0x0000000000008a0f · block 7"}
  vn_49 -->|"in 0"| op_22
  op_22 -->|out| vn_48
  op_23{"op 23 · goto · 0x0000000000008a10 · block 7"}
  vn_50 -->|"in 0"| op_23
  op_24{"op 24 · copy · 0x0000000000008a11 · block 6"}
  vn_52 -->|"in 0"| op_24
  op_24 -->|out| vn_51
  op_25{"op 25 · &lt; · 0x0000000000008a04 · block 1"}
  vn_66 -->|"in 0"| op_25
  vn_55 -->|"in 1"| op_25
  op_25 -->|out| vn_53
  op_26{"op 26 · goto · 0x0000000000008a05 · block 1"}
  vn_56 -->|"in 0"| op_26
  vn_53 -->|"in 1"| op_26
  op_27{"op 27 · copy · 0x0000000000008a06 · block 3"}
  vn_59 -->|"in 0"| op_27
  op_27 -->|out| vn_58
  op_28{"op 28 · goto · 0x0000000000008a07 · block 3"}
  vn_60 -->|"in 0"| op_28
  op_29{"op 29 · copy · 0x0000000000008a08 · block 2"}
  vn_62 -->|"in 0"| op_29
  op_29 -->|out| vn_61
  op_30{"op 30 · MULTIEQUAL · 0x0000000000008a09 · block 4"}
  vn_58 -->|"in 0 from block 3 / out 0 / in 0"| op_30
  vn_61 -->|"in 1 from block 2 / out 0 / in 1"| op_30
  vn_0 -->|"in 2 from block 0 / out 0 / in 2"| op_30
  op_30 -->|out| vn_70
  op_31{"op 31 · MULTIEQUAL · 0x0000000000008a12 · block 8"}
  vn_48 -->|"in 0 from block 7 / out 0 / in 0"| op_31
  vn_51 -->|"in 1 from block 6 / out 0 / in 1"| op_31
  vn_9 -->|"in 2 from block 4 / out 0 / in 2"| op_31
  op_31 -->|out| vn_74
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_3 varnode
  class vn_6 varnode
  class vn_9 varnode
  class vn_12 varnode
  class vn_15 varnode
  class vn_18 varnode
  class vn_21 varnode
  class vn_24 varnode
  class vn_26 varnode
  class vn_29 varnode
  class vn_31 varnode
  class vn_33 varnode
  class vn_34 varnode
  class vn_36 varnode
  class vn_37 varnode
  class vn_38 varnode
  class vn_39 varnode
  class vn_40 varnode
  class vn_41 varnode
  class vn_42 varnode
  class vn_43 varnode
  class vn_45 varnode
  class vn_46 varnode
  class vn_48 varnode
  class vn_49 varnode
  class vn_50 varnode
  class vn_51 varnode
  class vn_52 varnode
  class vn_53 varnode
  class vn_55 varnode
  class vn_56 varnode
  class vn_58 varnode
  class vn_59 varnode
  class vn_60 varnode
  class vn_61 varnode
  class vn_62 varnode
  class vn_66 varnode
  class vn_67 varnode
  class vn_68 varnode
  class vn_69 varnode
  class vn_70 varnode
  class vn_74 varnode
  class vn_95 varnode
  class vn_97 varnode
  class op_0 operation
  class op_1 operation
  class op_2 operation
  class op_4 operation
  class op_5 operation
  class op_6 operation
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
  class op_30 operation
  class op_31 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
