# DirectLowPcodeAdvancedRotate128WithWordBoundaryCounts

## Overview

> A masked variable rotate crosses both 64-bit limbs.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000008c00` |
| Function interval (end exclusive) | `[0x0000000000008c00, 0x0000000000008c1e)` |
| Input size | 30 P-Code operations |
| Input operations / provider records | 30 / 30 |
| Native SSA operations / varnodes | 32 / 44 |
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
- **Entry:** `0x0000000000008c00`
- **Function end (exclusive):** `0x0000000000008c1e`
- **Context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| _none enumerable from the attached provider_ |  |  |  |  |  |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint64_t |
| Calling convention | generic_lowpcode_cc |
| Full prototype | uint64_t generic_lowpcode_cc (uint64_t hi @ registers:0x0000000000000010:8, uint64_t lo @ registers:0x0000000000000018:8, uint64_t count @ registers:0x0000000000000020:8, U128 * out @ registers:0x0000000000000028:8) → registers:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| hi | uint64_t | `registers:0x0000000000000010:8` |
| lo | uint64_t | `registers:0x0000000000000018:8` |
| count | uint64_t | `registers:0x0000000000000020:8` |
| out | U128 * | `registers:0x0000000000000028:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| U128 | 16 bytes | structure | false | struct U128 { uint64_t hi; uint64_t lo; };<br/>hi @ +0x0; uint64_t<br/>lo @ +0x8; uint64_t |
| U128 * | 8 bytes | pointer | false | Element type: U128 |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 30 instructions and 30 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000008c00`

```text
registers_0x80:8 = COPY(registers_0x10:8)
```

#### Source address `0x0000000000008c01`

```text
registers_0x88:8 = COPY(registers_0x18:8)
```

#### Source address `0x0000000000008c02`

```text
registers_0x98:8 = INT_AND(registers_0x20:8, 0x7f:8)
```

#### Source address `0x0000000000008c03`

```text
registers_0xa0:1 = INT_EQUAL(registers_0x98:8, 0x0:8)
```

#### Source address `0x0000000000008c04`

```text
CBRANCH(loc_0x8c17, registers_0xa0:1)
```

#### Source address `0x0000000000008c05`

```text
registers_0xa0:1 = INT_LESSEQUAL(0x40:8, registers_0x98:8)
```

#### Source address `0x0000000000008c06`

```text
CBRANCH(loc_0x8c08, registers_0xa0:1)
```

#### Source address `0x0000000000008c07`

```text
BRANCH(loc_0x8c0e)
```

#### Source address `0x0000000000008c08`

```text
registers_0xa8:8 = COPY(registers_0x80:8)
```

#### Source address `0x0000000000008c09`

```text
registers_0x80:8 = COPY(registers_0x88:8)
```

#### Source address `0x0000000000008c0a`

```text
registers_0x88:8 = COPY(registers_0xa8:8)
```

#### Source address `0x0000000000008c0b`

```text
registers_0x98:8 = INT_SUB(registers_0x98:8, 0x40:8)
```

#### Source address `0x0000000000008c0c`

```text
registers_0xa0:1 = INT_EQUAL(registers_0x98:8, 0x0:8)
```

#### Source address `0x0000000000008c0d`

```text
CBRANCH(loc_0x8c17, registers_0xa0:1)
```

#### Source address `0x0000000000008c0e`

```text
registers_0xa8:8 = INT_SUB(0x40:8, registers_0x98:8)
```

#### Source address `0x0000000000008c0f`

```text
registers_0xb0:8 = INT_LEFT(registers_0x80:8, registers_0x98:8)
```

#### Source address `0x0000000000008c10`

```text
registers_0xc0:8 = INT_RIGHT(registers_0x88:8, registers_0xa8:8)
```

#### Source address `0x0000000000008c11`

```text
registers_0xb0:8 = INT_OR(registers_0xb0:8, registers_0xc0:8)
```

#### Source address `0x0000000000008c12`

```text
registers_0xb8:8 = INT_LEFT(registers_0x88:8, registers_0x98:8)
```

#### Source address `0x0000000000008c13`

```text
registers_0xc8:8 = INT_RIGHT(registers_0x80:8, registers_0xa8:8)
```

#### Source address `0x0000000000008c14`

```text
registers_0xb8:8 = INT_OR(registers_0xb8:8, registers_0xc8:8)
```

#### Source address `0x0000000000008c15`

```text
registers_0x80:8 = COPY(registers_0xb0:8)
```

#### Source address `0x0000000000008c16`

```text
registers_0x88:8 = COPY(registers_0xb8:8)
```

#### Source address `0x0000000000008c17`

```text
registers_0xd0:8 = COPY(registers_0x28:8)
```

#### Source address `0x0000000000008c18`

```text
STORE<data>(registers_0xd0:8, registers_0x80:8)
```

#### Source address `0x0000000000008c19`

```text
registers_0xd0:8 = INT_ADD(registers_0xd0:8, 0x8:8)
```

#### Source address `0x0000000000008c1a`

```text
STORE<data>(registers_0xd0:8, registers_0x88:8)
```

#### Source address `0x0000000000008c1b`

```text
unique_1:16 = PIECE(registers_0x80:8, registers_0x88:8)
```

#### Source address `0x0000000000008c1c`

```text
registers_0x0:8 = COPY(registers_0x80:8)
```

#### Source address `0x0000000000008c1d`

```text
RETURN(0x0:8)
```

</details>

## Decompiled C

```c
struct U128 { uint64_t hi; uint64_t lo; };

uint64_t generic_lowpcode_cc rotate_128(uint64_t hi,uint64_t lo,uint64_t count,U128 * out)

{
  uint8 uVar1;
  uint8 uVar2;
  uint64_t uVar3;

  uVar2 = count & 0x7f;
  uVar3 = hi;
  if ((uVar2 != 0) &&
     ((uVar1 = hi, uVar2 < 0x40 ||
      (uVar2 = uVar2 - 0x40, uVar3 = lo, uVar1 = lo, lo = hi, uVar2 != 0)))) {
    uVar3 = uVar1 << uVar2 | lo >> 0x40 - uVar2;
    lo = lo << uVar2 | uVar1 >> 0x40 - uVar2;
  }
  out->hi = uVar3;
  out->lo = lo;
  return uVar3;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_4["v4 · registers:0x98 · 8 bytes · uVar2"]
  vn_6["v6 · 0x7f · 8 bytes"]
  vn_7["v7 · registers:0xa0 · 1 bytes"]
  vn_9["v9 · 0x0 · 8 bytes"]
  vn_10["v10 · program:0x8c17 · 1 bytes"]
  vn_12["v12 · registers:0xa0 · 1 bytes"]
  vn_15["v15 · program:0x8c08 · 1 bytes"]
  vn_18["v18 · registers:0xa8 · 8 bytes"]
  vn_21["v21 · registers:0xb0 · 8 bytes"]
  vn_24["v24 · registers:0xc0 · 8 bytes"]
  vn_27["v27 · registers:0xb0 · 8 bytes · uVar3"]
  vn_30["v30 · registers:0xb8 · 8 bytes"]
  vn_33["v33 · registers:0xc8 · 8 bytes"]
  vn_36["v36 · registers:0xb8 · 8 bytes · lo"]
  vn_45["v45 · const:native_object_1 · 8 bytes"]
  vn_48["v48 · registers:0xd0 · 8 bytes"]
  vn_51["v51 · const:native_object_1 · 8 bytes"]
  vn_57["v57 · registers:0x0 · 8 bytes"]
  vn_59["v59 · 0x0 · 8 bytes"]
  vn_66["v66 · registers:0x98 · 8 bytes · uVar2"]
  vn_69["v69 · registers:0xa0 · 1 bytes"]
  vn_71["v71 · 0x0 · 8 bytes"]
  vn_72["v72 · program:0x8c17 · 1 bytes"]
  vn_75["v75 · registers:0x10 · 8 bytes · hi"]
  vn_76["v76 · registers:0x18 · 8 bytes · lo"]
  vn_77["v77 · registers:0x20 · 8 bytes · count"]
  vn_78["v78 · registers:0x28 · 8 bytes · out"]
  vn_79["v79 · registers:0x80 · 8 bytes · uVar3"]
  vn_83["v83 · registers:0x80 · 8 bytes · uVar1"]
  vn_86["v86 · registers:0x88 · 8 bytes · lo"]
  vn_90["v90 · registers:0x88 · 8 bytes · lo"]
  vn_97["v97 · registers:0x98 · 8 bytes · uVar2"]
  vn_146["v146 · 0x0 · 8 bytes"]
  vn_147["v147 · unique_1 · 8 bytes"]
  vn_148["v148 · 0x8 · 8 bytes"]
  vn_150["v150 · 0x40 · 8 bytes"]
  vn_151["v151 · 0x40 · 8 bytes"]
  vn_152["v152 · 0x40 · 8 bytes"]
  vn_153["v153 · unique_2 · 8 bytes · uVar3"]
  vn_154["v154 · unique_3 · 8 bytes · uVar3"]
  vn_155["v155 · unique_4 · 8 bytes · uVar1"]
  vn_156["v156 · unique_5 · 8 bytes · uVar1"]
  vn_157["v157 · unique_6 · 8 bytes · lo"]
  vn_158["v158 · unique_7 · 8 bytes · lo"]
  op_2{"op 2 · &amp; · 0x0000000000008c02 · block 0"}
  vn_77 -->|"in 0"| op_2
  vn_6 -->|"in 1"| op_2
  op_2 -->|out| vn_4
  op_3{"op 3 · != · 0x0000000000008c03 · block 0"}
  vn_4 -->|"in 0"| op_3
  vn_9 -->|"in 1"| op_3
  op_3 -->|out| vn_7
  op_4{"op 4 · goto · 0x0000000000008c04 · block 0"}
  vn_10 -->|"in 0"| op_4
  vn_7 -->|"in 1"| op_4
  op_5{"op 5 · &lt; · 0x0000000000008c05 · block 1"}
  vn_4 -->|"in 0"| op_5
  vn_150 -->|"in 1"| op_5
  op_5 -->|out| vn_12
  op_6{"op 6 · goto · 0x0000000000008c06 · block 1"}
  vn_15 -->|"in 0"| op_6
  vn_12 -->|"in 1"| op_6
  op_8{"op 8 · - · 0x0000000000008c0e · block 3"}
  vn_152 -->|"in 0"| op_8
  vn_97 -->|"in 1"| op_8
  op_8 -->|out| vn_18
  op_9{"op 9 · &lt;&lt; · 0x0000000000008c0f · block 3"}
  vn_83 -->|"in 0"| op_9
  vn_97 -->|"in 1"| op_9
  op_9 -->|out| vn_21
  op_10{"op 10 · &gt;&gt; · 0x0000000000008c10 · block 3"}
  vn_90 -->|"in 0"| op_10
  vn_18 -->|"in 1"| op_10
  op_10 -->|out| vn_24
  op_11{"op 11 · | · 0x0000000000008c11 · block 3"}
  vn_21 -->|"in 0"| op_11
  vn_24 -->|"in 1"| op_11
  op_11 -->|out| vn_27
  op_12{"op 12 · &lt;&lt; · 0x0000000000008c12 · block 3"}
  vn_90 -->|"in 0"| op_12
  vn_97 -->|"in 1"| op_12
  op_12 -->|out| vn_30
  op_13{"op 13 · &gt;&gt; · 0x0000000000008c13 · block 3"}
  vn_83 -->|"in 0"| op_13
  vn_18 -->|"in 1"| op_13
  op_13 -->|out| vn_33
  op_14{"op 14 · | · 0x0000000000008c14 · block 3"}
  vn_30 -->|"in 0"| op_14
  vn_33 -->|"in 1"| op_14
  op_14 -->|out| vn_36
  op_18{"op 18 · store · 0x0000000000008c18 · block 4"}
  vn_45 -->|"in 0"| op_18
  vn_147 -->|"in 1"| op_18
  vn_79 -->|"in 2"| op_18
  op_20{"op 20 · store · 0x0000000000008c1a · block 4"}
  vn_51 -->|"in 0"| op_20
  vn_48 -->|"in 1"| op_20
  vn_86 -->|"in 2"| op_20
  op_22{"op 22 · copy · 0x0000000000008c1c · block 4"}
  vn_79 -->|"in 0"| op_22
  op_22 -->|out| vn_57
  op_23{"op 23 · return · 0x0000000000008c1d · block 4"}
  vn_59 -->|"in 0"| op_23
  vn_57 -->|"in 1"| op_23
  op_27{"op 27 · - · 0x0000000000008c0b · block 2"}
  vn_4 -->|"in 0"| op_27
  vn_151 -->|"in 1"| op_27
  op_27 -->|out| vn_66
  op_28{"op 28 · != · 0x0000000000008c0c · block 2"}
  vn_66 -->|"in 0"| op_28
  vn_71 -->|"in 1"| op_28
  op_28 -->|out| vn_69
  op_29{"op 29 · goto · 0x0000000000008c0d · block 2"}
  vn_72 -->|"in 0"| op_29
  vn_69 -->|"in 1"| op_29
  op_30{"op 30 · MULTIEQUAL · 0x0000000000008c17 · block 4"}
  vn_154 -->|"in 0 from block 0 / out 0 / in 0"| op_30
  vn_27 -->|"in 1 from block 3 / out 0 / in 1"| op_30
  vn_153 -->|"in 2 from block 2 / out 0 / in 2"| op_30
  op_30 -->|out| vn_79
  op_31{"op 31 · MULTIEQUAL · 0x0000000000008c0e · block 3"}
  vn_156 -->|"in 0 from block 2 / out 1 / in 0"| op_31
  vn_155 -->|"in 1 from block 1 / out 1 / in 1"| op_31
  op_31 -->|out| vn_83
  op_32{"op 32 · MULTIEQUAL · 0x0000000000008c17 · block 4"}
  vn_76 -->|"in 0 from block 0 / out 0 / in 0"| op_32
  vn_36 -->|"in 1 from block 3 / out 0 / in 1"| op_32
  vn_157 -->|"in 2 from block 2 / out 0 / in 2"| op_32
  op_32 -->|out| vn_86
  op_33{"op 33 · MULTIEQUAL · 0x0000000000008c0e · block 3"}
  vn_157 -->|"in 0 from block 2 / out 1 / in 0"| op_33
  vn_158 -->|"in 1 from block 1 / out 1 / in 1"| op_33
  op_33 -->|out| vn_90
  op_35{"op 35 · MULTIEQUAL · 0x0000000000008c0e · block 3"}
  vn_66 -->|"in 0 from block 2 / out 1 / in 0"| op_35
  vn_4 -->|"in 1 from block 1 / out 1 / in 1"| op_35
  op_35 -->|out| vn_97
  op_46{"op 46 · -&gt; · 0x0000000000008c18 · block 4"}
  vn_78 -->|"in 0"| op_46
  vn_146 -->|"in 1"| op_46
  op_46 -->|out| vn_147
  op_47{"op 47 · -&gt; · 0x0000000000008c19 · block 4"}
  vn_78 -->|"in 0"| op_47
  vn_148 -->|"in 1"| op_47
  op_47 -->|out| vn_48
  op_48{"op 48 · copy · 0x0000000000008c0d · block 2"}
  vn_76 -->|"in 0"| op_48
  op_48 -->|out| vn_153
  op_49{"op 49 · copy · 0x0000000000008c04 · block 0"}
  vn_75 -->|"in 0"| op_49
  op_49 -->|out| vn_154
  op_50{"op 50 · copy · 0x0000000000008c06 · block 1"}
  vn_75 -->|"in 0"| op_50
  op_50 -->|out| vn_155
  op_51{"op 51 · copy · 0x0000000000008c0d · block 2"}
  vn_76 -->|"in 0"| op_51
  op_51 -->|out| vn_156
  op_52{"op 52 · copy · 0x0000000000008c0d · block 2"}
  vn_75 -->|"in 0"| op_52
  op_52 -->|out| vn_157
  op_53{"op 53 · copy · 0x0000000000008c06 · block 1"}
  vn_76 -->|"in 0"| op_53
  op_53 -->|out| vn_158
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_4 varnode
  class vn_6 varnode
  class vn_7 varnode
  class vn_9 varnode
  class vn_10 varnode
  class vn_12 varnode
  class vn_15 varnode
  class vn_18 varnode
  class vn_21 varnode
  class vn_24 varnode
  class vn_27 varnode
  class vn_30 varnode
  class vn_33 varnode
  class vn_36 varnode
  class vn_45 varnode
  class vn_48 varnode
  class vn_51 varnode
  class vn_57 varnode
  class vn_59 varnode
  class vn_66 varnode
  class vn_69 varnode
  class vn_71 varnode
  class vn_72 varnode
  class vn_75 varnode
  class vn_76 varnode
  class vn_77 varnode
  class vn_78 varnode
  class vn_79 varnode
  class vn_83 varnode
  class vn_86 varnode
  class vn_90 varnode
  class vn_97 varnode
  class vn_146 varnode
  class vn_147 varnode
  class vn_148 varnode
  class vn_150 varnode
  class vn_151 varnode
  class vn_152 varnode
  class vn_153 varnode
  class vn_154 varnode
  class vn_155 varnode
  class vn_156 varnode
  class vn_157 varnode
  class vn_158 varnode
  class op_2 operation
  class op_3 operation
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
  class op_18 operation
  class op_20 operation
  class op_22 operation
  class op_23 operation
  class op_27 operation
  class op_28 operation
  class op_29 operation
  class op_30 operation
  class op_31 operation
  class op_32 operation
  class op_33 operation
  class op_35 operation
  class op_46 operation
  class op_47 operation
  class op_48 operation
  class op_49 operation
  class op_50 operation
  class op_51 operation
  class op_52 operation
  class op_53 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
