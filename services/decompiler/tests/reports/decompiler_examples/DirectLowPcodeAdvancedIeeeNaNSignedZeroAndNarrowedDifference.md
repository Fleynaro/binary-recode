# DirectLowPcodeAdvancedIeeeNaNSignedZeroAndNarrowedDifference

## Overview

> IEEE classification preserves NaN guards, zero signs and binary32 narrowing.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000009800` |
| Function interval (end exclusive) | `[0x0000000000009800, 0x0000000000009826)` |
| Input size | 38 P-Code operations |
| Input operations / provider records | 38 / 38 |
| Native SSA operations / varnodes | 44 / 62 |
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
- **Entry:** `0x0000000000009800`
- **Function end (exclusive):** `0x0000000000009826`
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
| Full prototype | uint32 generic_lowpcode_cc (float64 x @ registers:0x0000000000000010:8, float64 y @ registers:0x0000000000000018:8) → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| x | float64 | `registers:0x0000000000000010:8` |
| y | float64 | `registers:0x0000000000000018:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| float64 | 8 bytes | floating point | true | _no additional definition_ |
| uint32 | 4 bytes | unsigned integer | false | _no additional definition_ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 38 instructions and 38 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000009800`

```text
registers_0x80:1 = FLOAT_NAN(registers_0x10:8)
```

#### Source address `0x0000000000009801`

```text
registers_0x88:1 = FLOAT_NAN(registers_0x18:8)
```

#### Source address `0x0000000000009802`

```text
registers_0x90:1 = BOOL_OR(registers_0x80:1, registers_0x88:1)
```

#### Source address `0x0000000000009803`

```text
CBRANCH(loc_0x9820, registers_0x90:1)
```

#### Source address `0x0000000000009804`

```text
registers_0x98:1 = FLOAT_EQUAL(registers_0x10:8, 0x0:8)
```

#### Source address `0x0000000000009805`

```text
registers_0xa0:1 = FLOAT_EQUAL(registers_0x18:8, 0x0:8)
```

#### Source address `0x0000000000009806`

```text
registers_0xa8:1 = BOOL_AND(registers_0x98:1, registers_0xa0:1)
```

#### Source address `0x0000000000009807`

```text
CBRANCH(loc_0x9816, registers_0xa8:1)
```

#### Source address `0x0000000000009808`

```text
registers_0xb0:8 = FLOAT_SUB(registers_0x10:8, registers_0x18:8)
```

#### Source address `0x0000000000009809`

```text
registers_0xb8:4 = FLOAT2FLOAT(registers_0xb0:8)
```

#### Source address `0x000000000000980a`

```text
registers_0xc0:8 = FLOAT2FLOAT(registers_0xb8:4)
```

#### Source address `0x000000000000980b`

```text
registers_0x90:1 = FLOAT_NAN(registers_0xc0:8)
```

#### Source address `0x000000000000980c`

```text
CBRANCH(loc_0x9824, registers_0x90:1)
```

#### Source address `0x000000000000980d`

```text
registers_0xc8:1 = FLOAT_EQUAL(registers_0xc0:8, 0x0:8)
```

#### Source address `0x000000000000980e`

```text
CBRANCH(loc_0x9822, registers_0xc8:1)
```

#### Source address `0x000000000000980f`

```text
registers_0xd0:8 = FLOAT_DIV(0x3ff0000000000000:8, registers_0xc0:8)
```

#### Source address `0x0000000000009810`

```text
registers_0xd8:1 = FLOAT_LESS(registers_0xd0:8, 0x0:8)
```

#### Source address `0x0000000000009811`

```text
CBRANCH(loc_0x9814, registers_0xd8:1)
```

#### Source address `0x0000000000009812`

```text
registers_0x0:4 = COPY(0x4:4)
```

#### Source address `0x0000000000009813`

```text
RETURN(0x0:8)
```

#### Source address `0x0000000000009814`

```text
registers_0x0:4 = COPY(0x5:4)
```

#### Source address `0x0000000000009815`

```text
RETURN(0x0:8)
```

#### Source address `0x0000000000009816`

```text
registers_0xe0:8 = COPY(registers_0x10:8)
```

#### Source address `0x0000000000009817`

```text
registers_0xe8:8 = COPY(registers_0x18:8)
```

#### Source address `0x0000000000009818`

```text
registers_0xf0:8 = INT_RIGHT(registers_0xe0:8, 0x3f:4)
```

#### Source address `0x0000000000009819`

```text
registers_0xf8:8 = INT_RIGHT(registers_0xe8:8, 0x3f:4)
```

#### Source address `0x000000000000981a`

```text
registers_0x100:8 = INT_LEFT(registers_0xf0:8, 0x1:4)
```

#### Source address `0x000000000000981b`

```text
registers_0x100:8 = INT_ADD(registers_0x100:8, registers_0xf8:8)
```

#### Source address `0x000000000000981c`

```text
registers_0x100:8 = INT_ADD(registers_0x100:8, 0xa:8)
```

#### Source address `0x000000000000981d`

```text
registers_0x108:4 = SUBPIECE(registers_0x100:8, 0x0:4)
```

#### Source address `0x000000000000981e`

```text
registers_0x0:4 = COPY(registers_0x108:4)
```

#### Source address `0x000000000000981f`

```text
RETURN(0x0:8)
```

#### Source address `0x0000000000009820`

```text
registers_0x0:4 = COPY(0x3:4)
```

#### Source address `0x0000000000009821`

```text
RETURN(0x0:8)
```

#### Source address `0x0000000000009822`

```text
registers_0x0:4 = COPY(0x6:4)
```

#### Source address `0x0000000000009823`

```text
RETURN(0x0:8)
```

#### Source address `0x0000000000009824`

```text
registers_0x0:4 = COPY(0x7:4)
```

#### Source address `0x0000000000009825`

```text
RETURN(0x0:8)
```

</details>

## Decompiled C

```c

uint32 generic_lowpcode_cc classify_difference(float64 x,float64 y)

{
  float4 fVar1;

  if (NAN((float8)x) || NAN((float8)y)) {
    return 3;
  }
  if ((float8)x == 0.0 && (float8)y == 0.0) {
    return ((int4)((int8)x >> 0x3f) * -2 - (int4)((int8)y >> 0x3f)) + 10;
  }
  fVar1 = (float4)((float8)x - (float8)y);
  if (NAN(fVar1)) {
    return 7;
  }
  if (fVar1 == 0.0) {
    return 6;
  }
  if (0.0 <= 1.0 / fVar1) {
    return 4;
  }
  return 5;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_0["v0 · registers:0x80 · 1 bytes"]
  vn_2["v2 · registers:0x88 · 1 bytes"]
  vn_4["v4 · registers:0x90 · 1 bytes"]
  vn_7["v7 · program:0x9820 · 1 bytes"]
  vn_9["v9 · registers:0x98 · 1 bytes"]
  vn_11["v11 · 0x0 · 8 bytes"]
  vn_12["v12 · registers:0xa0 · 1 bytes"]
  vn_14["v14 · 0x0 · 8 bytes"]
  vn_15["v15 · registers:0xa8 · 1 bytes"]
  vn_18["v18 · program:0x9816 · 1 bytes"]
  vn_20["v20 · registers:0xb0 · 8 bytes"]
  vn_23["v23 · registers:0xb8 · 4 bytes · fVar1"]
  vn_27["v27 · registers:0x90 · 1 bytes"]
  vn_29["v29 · program:0x9824 · 1 bytes"]
  vn_31["v31 · registers:0xc8 · 1 bytes"]
  vn_34["v34 · program:0x9822 · 1 bytes"]
  vn_39["v39 · registers:0xd8 · 1 bytes"]
  vn_42["v42 · program:0x9814 · 1 bytes"]
  vn_44["v44 · registers:0x0 · 4 bytes"]
  vn_45["v45 · 0x4 · 4 bytes"]
  vn_46["v46 · 0x0 · 8 bytes"]
  vn_47["v47 · registers:0x0 · 4 bytes"]
  vn_48["v48 · 0x5 · 4 bytes"]
  vn_49["v49 · 0x0 · 8 bytes"]
  vn_50["v50 · registers:0x0 · 4 bytes"]
  vn_51["v51 · 0x6 · 4 bytes"]
  vn_52["v52 · 0x0 · 8 bytes"]
  vn_53["v53 · registers:0x0 · 4 bytes"]
  vn_54["v54 · 0x7 · 4 bytes"]
  vn_55["v55 · 0x0 · 8 bytes"]
  vn_75["v75 · registers:0x108 · 4 bytes"]
  vn_78["v78 · registers:0x0 · 4 bytes"]
  vn_80["v80 · 0x0 · 8 bytes"]
  vn_81["v81 · registers:0x0 · 4 bytes"]
  vn_82["v82 · 0x3 · 4 bytes"]
  vn_83["v83 · 0x0 · 8 bytes"]
  vn_90["v90 · registers:0x10 · 8 bytes · x"]
  vn_91["v91 · registers:0x18 · 8 bytes · y"]
  vn_95["v95 · unique_1 · 4 bytes"]
  vn_96["v96 · 0x0 · 4 bytes"]
  vn_97["v97 · 0x3f800000 · 4 bytes"]
  vn_98["v98 · 0x0 · 4 bytes"]
  vn_102["v102 · unique_2 · 4 bytes"]
  vn_106["v106 · unique_3 · 4 bytes"]
  vn_111["v111 · 0xa · 4 bytes"]
  vn_116["v116 · unique_4 · 4 bytes"]
  vn_123["v123 · unique_5 · 4 bytes"]
  vn_132["v132 · 0xfffffffe · 4 bytes"]
  vn_133["v133 · unique_6 · 8 bytes"]
  vn_134["v134 · 0x3f · 4 bytes"]
  vn_135["v135 · 0x0 · 4 bytes"]
  vn_136["v136 · unique_7 · 8 bytes"]
  vn_137["v137 · 0x3f · 4 bytes"]
  vn_138["v138 · 0x0 · 4 bytes"]
  vn_139["v139 · unique_8 · 8 bytes"]
  vn_140["v140 · unique_9 · 8 bytes"]
  vn_141["v141 · unique_10 · 8 bytes"]
  vn_142["v142 · unique_11 · 8 bytes"]
  vn_143["v143 · unique_12 · 8 bytes"]
  vn_144["v144 · unique_13 · 8 bytes"]
  vn_145["v145 · unique_14 · 8 bytes"]
  vn_146["v146 · unique_15 · 8 bytes"]
  op_0{"op 0 · NAN · 0x0000000000009800 · block 0"}
  vn_139 -->|"in 0"| op_0
  op_0 -->|out| vn_0
  op_1{"op 1 · NAN · 0x0000000000009801 · block 0"}
  vn_140 -->|"in 0"| op_1
  op_1 -->|out| vn_2
  op_2{"op 2 · || · 0x0000000000009802 · block 0"}
  vn_0 -->|"in 0"| op_2
  vn_2 -->|"in 1"| op_2
  op_2 -->|out| vn_4
  op_3{"op 3 · goto · 0x0000000000009803 · block 0"}
  vn_7 -->|"in 0"| op_3
  vn_4 -->|"in 1"| op_3
  op_4{"op 4 · == · 0x0000000000009804 · block 2"}
  vn_141 -->|"in 0"| op_4
  vn_11 -->|"in 1"| op_4
  op_4 -->|out| vn_9
  op_5{"op 5 · == · 0x0000000000009805 · block 2"}
  vn_142 -->|"in 0"| op_5
  vn_14 -->|"in 1"| op_5
  op_5 -->|out| vn_12
  op_6{"op 6 · &amp;&amp; · 0x0000000000009806 · block 2"}
  vn_9 -->|"in 0"| op_6
  vn_12 -->|"in 1"| op_6
  op_6 -->|out| vn_15
  op_7{"op 7 · goto · 0x0000000000009807 · block 2"}
  vn_18 -->|"in 0"| op_7
  vn_15 -->|"in 1"| op_7
  op_8{"op 8 · - · 0x0000000000009808 · block 4"}
  vn_145 -->|"in 0"| op_8
  vn_146 -->|"in 1"| op_8
  op_8 -->|out| vn_20
  op_9{"op 9 · FLOAT2FLOAT · 0x0000000000009809 · block 4"}
  vn_20 -->|"in 0"| op_9
  op_9 -->|out| vn_23
  op_11{"op 11 · NAN · 0x000000000000980b · block 4"}
  vn_23 -->|"in 0"| op_11
  op_11 -->|out| vn_27
  op_12{"op 12 · goto · 0x000000000000980c · block 4"}
  vn_29 -->|"in 0"| op_12
  vn_27 -->|"in 1"| op_12
  op_13{"op 13 · == · 0x000000000000980d · block 6"}
  vn_23 -->|"in 0"| op_13
  vn_96 -->|"in 1"| op_13
  op_13 -->|out| vn_31
  op_14{"op 14 · goto · 0x000000000000980e · block 6"}
  vn_34 -->|"in 0"| op_14
  vn_31 -->|"in 1"| op_14
  op_16{"op 16 · &lt;= · 0x0000000000009810 · block 8"}
  vn_98 -->|"in 0"| op_16
  vn_95 -->|"in 1"| op_16
  op_16 -->|out| vn_39
  op_17{"op 17 · goto · 0x0000000000009811 · block 8"}
  vn_42 -->|"in 0"| op_17
  vn_39 -->|"in 1"| op_17
  op_18{"op 18 · copy · 0x0000000000009812 · block 10"}
  vn_45 -->|"in 0"| op_18
  op_18 -->|out| vn_44
  op_19{"op 19 · return · 0x0000000000009813 · block 10"}
  vn_46 -->|"in 0"| op_19
  vn_44 -->|"in 1"| op_19
  op_20{"op 20 · copy · 0x0000000000009814 · block 9"}
  vn_48 -->|"in 0"| op_20
  op_20 -->|out| vn_47
  op_21{"op 21 · return · 0x0000000000009815 · block 9"}
  vn_49 -->|"in 0"| op_21
  vn_47 -->|"in 1"| op_21
  op_22{"op 22 · copy · 0x0000000000009822 · block 7"}
  vn_51 -->|"in 0"| op_22
  op_22 -->|out| vn_50
  op_23{"op 23 · return · 0x0000000000009823 · block 7"}
  vn_52 -->|"in 0"| op_23
  vn_50 -->|"in 1"| op_23
  op_24{"op 24 · copy · 0x0000000000009824 · block 5"}
  vn_54 -->|"in 0"| op_24
  op_24 -->|out| vn_53
  op_25{"op 25 · return · 0x0000000000009825 · block 5"}
  vn_55 -->|"in 0"| op_25
  vn_53 -->|"in 1"| op_25
  op_30{"op 30 · * · 0x000000000000981a · block 3"}
  vn_123 -->|"in 0"| op_30
  vn_132 -->|"in 1"| op_30
  op_30 -->|out| vn_106
  op_31{"op 31 · - · 0x000000000000981b · block 3"}
  vn_106 -->|"in 0"| op_31
  vn_116 -->|"in 1"| op_31
  op_31 -->|out| vn_102
  op_32{"op 32 · + · 0x000000000000981c · block 3"}
  vn_102 -->|"in 0"| op_32
  vn_111 -->|"in 1"| op_32
  op_32 -->|out| vn_75
  op_34{"op 34 · copy · 0x000000000000981e · block 3"}
  vn_75 -->|"in 0"| op_34
  op_34 -->|out| vn_78
  op_35{"op 35 · return · 0x000000000000981f · block 3"}
  vn_80 -->|"in 0"| op_35
  vn_78 -->|"in 1"| op_35
  op_36{"op 36 · copy · 0x0000000000009820 · block 1"}
  vn_82 -->|"in 0"| op_36
  op_36 -->|out| vn_81
  op_37{"op 37 · return · 0x0000000000009821 · block 1"}
  vn_83 -->|"in 0"| op_37
  vn_81 -->|"in 1"| op_37
  op_39{"op 39 · / · 0x000000000000980f · block 8"}
  vn_97 -->|"in 0"| op_39
  vn_23 -->|"in 1"| op_39
  op_39 -->|out| vn_95
  op_47{"op 47 · SUB · 0x000000000000981d · block 3"}
  vn_136 -->|"in 0"| op_47
  vn_138 -->|"in 1"| op_47
  op_47 -->|out| vn_116
  op_50{"op 50 · SUB · 0x000000000000981d · block 3"}
  vn_133 -->|"in 0"| op_50
  vn_135 -->|"in 1"| op_50
  op_50 -->|out| vn_123
  op_52{"op 52 · &gt;&gt; · 0x000000000000981d · block 3"}
  vn_144 -->|"in 0"| op_52
  vn_134 -->|"in 1"| op_52
  op_52 -->|out| vn_133
  op_53{"op 53 · &gt;&gt; · 0x000000000000981d · block 3"}
  vn_143 -->|"in 0"| op_53
  vn_137 -->|"in 1"| op_53
  op_53 -->|out| vn_136
  op_54{"op 54 · (cast) · 0x0000000000009800 · block 0"}
  vn_90 -->|"in 0"| op_54
  op_54 -->|out| vn_139
  op_55{"op 55 · (cast) · 0x0000000000009801 · block 0"}
  vn_91 -->|"in 0"| op_55
  op_55 -->|out| vn_140
  op_56{"op 56 · (cast) · 0x0000000000009804 · block 2"}
  vn_90 -->|"in 0"| op_56
  op_56 -->|out| vn_141
  op_57{"op 57 · (cast) · 0x0000000000009805 · block 2"}
  vn_91 -->|"in 0"| op_57
  op_57 -->|out| vn_142
  op_58{"op 58 · (cast) · 0x000000000000981d · block 3"}
  vn_91 -->|"in 0"| op_58
  op_58 -->|out| vn_143
  op_59{"op 59 · (cast) · 0x000000000000981d · block 3"}
  vn_90 -->|"in 0"| op_59
  op_59 -->|out| vn_144
  op_60{"op 60 · (cast) · 0x0000000000009808 · block 4"}
  vn_90 -->|"in 0"| op_60
  op_60 -->|out| vn_145
  op_61{"op 61 · (cast) · 0x0000000000009808 · block 4"}
  vn_91 -->|"in 0"| op_61
  op_61 -->|out| vn_146
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_2 varnode
  class vn_4 varnode
  class vn_7 varnode
  class vn_9 varnode
  class vn_11 varnode
  class vn_12 varnode
  class vn_14 varnode
  class vn_15 varnode
  class vn_18 varnode
  class vn_20 varnode
  class vn_23 varnode
  class vn_27 varnode
  class vn_29 varnode
  class vn_31 varnode
  class vn_34 varnode
  class vn_39 varnode
  class vn_42 varnode
  class vn_44 varnode
  class vn_45 varnode
  class vn_46 varnode
  class vn_47 varnode
  class vn_48 varnode
  class vn_49 varnode
  class vn_50 varnode
  class vn_51 varnode
  class vn_52 varnode
  class vn_53 varnode
  class vn_54 varnode
  class vn_55 varnode
  class vn_75 varnode
  class vn_78 varnode
  class vn_80 varnode
  class vn_81 varnode
  class vn_82 varnode
  class vn_83 varnode
  class vn_90 varnode
  class vn_91 varnode
  class vn_95 varnode
  class vn_96 varnode
  class vn_97 varnode
  class vn_98 varnode
  class vn_102 varnode
  class vn_106 varnode
  class vn_111 varnode
  class vn_116 varnode
  class vn_123 varnode
  class vn_132 varnode
  class vn_133 varnode
  class vn_134 varnode
  class vn_135 varnode
  class vn_136 varnode
  class vn_137 varnode
  class vn_138 varnode
  class vn_139 varnode
  class vn_140 varnode
  class vn_141 varnode
  class vn_142 varnode
  class vn_143 varnode
  class vn_144 varnode
  class vn_145 varnode
  class vn_146 varnode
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
  class op_11 operation
  class op_12 operation
  class op_13 operation
  class op_14 operation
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
  class op_30 operation
  class op_31 operation
  class op_32 operation
  class op_34 operation
  class op_35 operation
  class op_36 operation
  class op_37 operation
  class op_39 operation
  class op_47 operation
  class op_50 operation
  class op_52 operation
  class op_53 operation
  class op_54 operation
  class op_55 operation
  class op_56 operation
  class op_57 operation
  class op_58 operation
  class op_59 operation
  class op_60 operation
  class op_61 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
