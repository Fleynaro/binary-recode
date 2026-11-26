# DirectLowPcodeAdvancedCyclicPhiPermutationWithTwoLatches

## Overview

> A cyclic register permutation with two distinct loop-back edges.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000008200` |
| Function interval (end exclusive) | `[0x0000000000008200, 0x000000000000821b)` |
| Input size | 27 P-Code operations |
| Input operations / provider records | 27 / 27 |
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
- **Entry:** `0x0000000000008200`
- **Function end (exclusive):** `0x000000000000821b`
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
| Full prototype | uint32 generic_lowpcode_cc (uint32 a @ registers:0x0000000000000010:4, uint32 b @ registers:0x0000000000000018:4, uint32 d @ registers:0x0000000000000020:4, uint32 count @ registers:0x0000000000000028:4, Triple * out @ registers:0x0000000000000030:8) → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| a | uint32 | `registers:0x0000000000000010:4` |
| b | uint32 | `registers:0x0000000000000018:4` |
| d | uint32 | `registers:0x0000000000000020:4` |
| count | uint32 | `registers:0x0000000000000028:4` |
| out | Triple * | `registers:0x0000000000000030:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| Triple | 12 bytes | structure | false | struct Triple { uint32_t a; uint32_t b; uint32_t d; };<br/>a @ +0x0; uint32<br/>b @ +0x4; uint32<br/>d @ +0x8; uint32 |
| Triple * | 8 bytes | pointer | false | Element type: Triple |
| uint32 | 4 bytes | unsigned integer | false | _no additional definition_ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 27 instructions and 27 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000008200`

```text
registers_0x80:4 = COPY(registers_0x10:4)
```

#### Source address `0x0000000000008201`

```text
registers_0x88:4 = COPY(registers_0x18:4)
```

#### Source address `0x0000000000008202`

```text
registers_0x90:4 = COPY(registers_0x20:4)
```

#### Source address `0x0000000000008203`

```text
registers_0x98:4 = COPY(registers_0x28:4)
```

#### Source address `0x0000000000008204`

```text
BRANCH(loc_0x8205)
```

#### Source address `0x0000000000008205`

```text
registers_0xa0:1 = INT_EQUAL(registers_0x98:4, 0x0:4)
```

#### Source address `0x0000000000008206`

```text
CBRANCH(loc_0x8213, registers_0xa0:1)
```

#### Source address `0x0000000000008207`

```text
unique_1:4 = COPY(registers_0x80:4)
```

#### Source address `0x0000000000008208`

```text
registers_0x80:4 = COPY(registers_0x88:4)
```

#### Source address `0x0000000000008209`

```text
registers_0x88:4 = COPY(registers_0x90:4)
```

#### Source address `0x000000000000820a`

```text
registers_0x90:4 = COPY(unique_1:4)
```

#### Source address `0x000000000000820b`

```text
registers_0x98:4 = INT_SUB(registers_0x98:4, 0x1:4)
```

#### Source address `0x000000000000820c`

```text
registers_0xa8:4 = INT_AND(registers_0x80:4, 0x1:4)
```

#### Source address `0x000000000000820d`

```text
registers_0xa0:1 = INT_NOTEQUAL(registers_0xa8:4, 0x0:4)
```

#### Source address `0x000000000000820e`

```text
CBRANCH(loc_0x8211, registers_0xa0:1)
```

#### Source address `0x000000000000820f`

```text
registers_0x90:4 = INT_ADD(registers_0x90:4, registers_0x88:4)
```

#### Source address `0x0000000000008210`

```text
BRANCH(loc_0x8205)
```

#### Source address `0x0000000000008211`

```text
registers_0x88:4 = INT_XOR(registers_0x88:4, registers_0x80:4)
```

#### Source address `0x0000000000008212`

```text
BRANCH(loc_0x8205)
```

#### Source address `0x0000000000008213`

```text
unique_2:8 = COPY(registers_0x30:8)
```

#### Source address `0x0000000000008214`

```text
STORE<data>(unique_2:8, registers_0x80:4)
```

#### Source address `0x0000000000008215`

```text
unique_2:8 = INT_ADD(unique_2:8, 0x4:8)
```

#### Source address `0x0000000000008216`

```text
STORE<data>(unique_2:8, registers_0x88:4)
```

#### Source address `0x0000000000008217`

```text
unique_2:8 = INT_ADD(unique_2:8, 0x4:8)
```

#### Source address `0x0000000000008218`

```text
STORE<data>(unique_2:8, registers_0x90:4)
```

#### Source address `0x0000000000008219`

```text
registers_0x0:4 = COPY(registers_0x80:4)
```

#### Source address `0x000000000000821a`

```text
RETURN(0x0:8)
```

</details>

## Decompiled C

```c
struct Triple { uint32_t a; uint32_t b; uint32_t d; };

uint32 generic_lowpcode_cc cyclic_permutation(uint32 a,uint32 b,uint32 d,uint32 count,Triple * out)

{
  uint32 uVar1;

  while (uVar1 = a, count != 0) {
    count = count - 1;
    a = b;
    if ((b & 1) == 0) {
      b = d;
      d = uVar1 + d;
    }
    else {
      b = d ^ b;
      d = uVar1;
    }
  }
  out->a = uVar1;
  out->b = b;
  out->d = d;
  return uVar1;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_8["v8 · program:0x8205 · 1 bytes"]
  vn_9["v9 · registers:0xa0 · 1 bytes"]
  vn_11["v11 · 0x0 · 4 bytes"]
  vn_12["v12 · program:0x8213 · 1 bytes"]
  vn_22["v22 · registers:0x98 · 4 bytes · count"]
  vn_25["v25 · registers:0xa8 · 4 bytes"]
  vn_27["v27 · 0x1 · 4 bytes"]
  vn_28["v28 · registers:0xa0 · 1 bytes"]
  vn_30["v30 · 0x0 · 4 bytes"]
  vn_31["v31 · program:0x8211 · 1 bytes"]
  vn_33["v33 · registers:0x90 · 4 bytes"]
  vn_36["v36 · program:0x8205 · 1 bytes"]
  vn_37["v37 · registers:0x88 · 4 bytes"]
  vn_40["v40 · program:0x8205 · 1 bytes"]
  vn_43["v43 · const:native_object_1 · 8 bytes"]
  vn_46["v46 · unique_1 · 8 bytes"]
  vn_49["v49 · const:native_object_1 · 8 bytes"]
  vn_52["v52 · unique_1 · 8 bytes"]
  vn_55["v55 · const:native_object_1 · 8 bytes"]
  vn_58["v58 · registers:0x0 · 4 bytes"]
  vn_60["v60 · 0x0 · 8 bytes"]
  vn_62["v62 · registers:0x10 · 4 bytes · a"]
  vn_63["v63 · registers:0x18 · 4 bytes · b"]
  vn_64["v64 · registers:0x20 · 4 bytes · d"]
  vn_65["v65 · registers:0x28 · 4 bytes · count"]
  vn_66["v66 · registers:0x30 · 8 bytes · out"]
  vn_67["v67 · registers:0x80 · 4 bytes · uVar1"]
  vn_71["v71 · registers:0x88 · 4 bytes · b"]
  vn_75["v75 · registers:0x90 · 4 bytes · d"]
  vn_79["v79 · registers:0x98 · 4 bytes · count"]
  vn_108["v108 · 0x0 · 8 bytes"]
  vn_109["v109 · unique_2 · 8 bytes"]
  vn_110["v110 · 0x4 · 8 bytes"]
  vn_112["v112 · 0x8 · 8 bytes"]
  vn_114["v114 · 0x1 · 4 bytes"]
  vn_115["v115 · unique_3 · 4 bytes · a"]
  vn_118["v118 · unique_4 · 4 bytes · a"]
  vn_119["v119 · unique_5 · 4 bytes · b"]
  vn_120["v120 · unique_6 · 4 bytes · b"]
  vn_121["v121 · unique_7 · 4 bytes · b"]
  vn_122["v122 · unique_8 · 4 bytes · d"]
  vn_123["v123 · unique_9 · 4 bytes · d"]
  vn_124["v124 · unique_10 · 4 bytes · d"]
  vn_125["v125 · unique_11 · 4 bytes · a"]
  op_4{"op 4 · goto · 0x0000000000008204 · block 0"}
  vn_8 -->|"in 0"| op_4
  op_5{"op 5 · != · 0x0000000000008205 · block 1"}
  vn_79 -->|"in 0"| op_5
  vn_11 -->|"in 1"| op_5
  op_5 -->|out| vn_9
  op_6{"op 6 · goto · 0x0000000000008206 · block 1"}
  vn_12 -->|"in 0"| op_6
  vn_9 -->|"in 1"| op_6
  op_11{"op 11 · - · 0x000000000000820b · block 3"}
  vn_79 -->|"in 0"| op_11
  vn_114 -->|"in 1"| op_11
  op_11 -->|out| vn_22
  op_12{"op 12 · &amp; · 0x000000000000820c · block 3"}
  vn_71 -->|"in 0"| op_12
  vn_27 -->|"in 1"| op_12
  op_12 -->|out| vn_25
  op_13{"op 13 · == · 0x000000000000820d · block 3"}
  vn_25 -->|"in 0"| op_13
  vn_30 -->|"in 1"| op_13
  op_13 -->|out| vn_28
  op_14{"op 14 · goto · 0x000000000000820e · block 3"}
  vn_31 -->|"in 0"| op_14
  vn_28 -->|"in 1"| op_14
  op_15{"op 15 · + · 0x000000000000820f · block 5"}
  vn_67 -->|"in 0"| op_15
  vn_75 -->|"in 1"| op_15
  op_15 -->|out| vn_33
  op_16{"op 16 · goto · 0x0000000000008210 · block 5"}
  vn_36 -->|"in 0"| op_16
  op_17{"op 17 · ^ · 0x0000000000008211 · block 4"}
  vn_75 -->|"in 0"| op_17
  vn_71 -->|"in 1"| op_17
  op_17 -->|out| vn_37
  op_18{"op 18 · goto · 0x0000000000008212 · block 4"}
  vn_40 -->|"in 0"| op_18
  op_20{"op 20 · store · 0x0000000000008214 · block 2"}
  vn_43 -->|"in 0"| op_20
  vn_109 -->|"in 1"| op_20
  vn_67 -->|"in 2"| op_20
  op_22{"op 22 · store · 0x0000000000008216 · block 2"}
  vn_49 -->|"in 0"| op_22
  vn_46 -->|"in 1"| op_22
  vn_71 -->|"in 2"| op_22
  op_24{"op 24 · store · 0x0000000000008218 · block 2"}
  vn_55 -->|"in 0"| op_24
  vn_52 -->|"in 1"| op_24
  vn_75 -->|"in 2"| op_24
  op_25{"op 25 · copy · 0x0000000000008219 · block 2"}
  vn_67 -->|"in 0"| op_25
  op_25 -->|out| vn_58
  op_26{"op 26 · return · 0x000000000000821a · block 2"}
  vn_60 -->|"in 0"| op_26
  vn_58 -->|"in 1"| op_26
  op_27{"op 27 · MULTIEQUAL · 0x0000000000008205 · block 1"}
  vn_115 -->|"in 0 from block 0 / out 0 / in 0"| op_27
  vn_125 -->|"in 1 from block 5 / out 0 / in 1"| op_27
  vn_125 -->|"in 2 from block 4 / out 0 / in 2"| op_27
  op_27 -->|out| vn_118
  op_28{"op 28 · MULTIEQUAL · 0x0000000000008205 · block 1"}
  vn_119 -->|"in 0 from block 0 / out 0 / in 0"| op_28
  vn_120 -->|"in 1 from block 5 / out 0 / in 1"| op_28
  vn_121 -->|"in 2 from block 4 / out 0 / in 2"| op_28
  op_28 -->|out| vn_71
  op_29{"op 29 · MULTIEQUAL · 0x0000000000008205 · block 1"}
  vn_122 -->|"in 0 from block 0 / out 0 / in 0"| op_29
  vn_123 -->|"in 1 from block 5 / out 0 / in 1"| op_29
  vn_124 -->|"in 2 from block 4 / out 0 / in 2"| op_29
  op_29 -->|out| vn_75
  op_30{"op 30 · MULTIEQUAL · 0x0000000000008205 · block 1"}
  vn_65 -->|"in 0 from block 0 / out 0 / in 0"| op_30
  vn_22 -->|"in 1 from block 5 / out 0 / in 1"| op_30
  vn_22 -->|"in 2 from block 4 / out 0 / in 2"| op_30
  op_30 -->|out| vn_79
  op_35{"op 35 · -&gt; · 0x0000000000008214 · block 2"}
  vn_66 -->|"in 0"| op_35
  vn_108 -->|"in 1"| op_35
  op_35 -->|out| vn_109
  op_36{"op 36 · -&gt; · 0x0000000000008215 · block 2"}
  vn_66 -->|"in 0"| op_36
  vn_110 -->|"in 1"| op_36
  op_36 -->|out| vn_46
  op_37{"op 37 · -&gt; · 0x0000000000008217 · block 2"}
  vn_66 -->|"in 0"| op_37
  vn_112 -->|"in 1"| op_37
  op_37 -->|out| vn_52
  op_38{"op 38 · copy · 0x0000000000008204 · block 0"}
  vn_62 -->|"in 0"| op_38
  op_38 -->|out| vn_115
  op_41{"op 41 · copy · 0x0000000000008205 · block 1"}
  vn_118 -->|"in 0"| op_41
  op_41 -->|out| vn_67
  op_42{"op 42 · copy · 0x0000000000008204 · block 0"}
  vn_63 -->|"in 0"| op_42
  op_42 -->|out| vn_119
  op_43{"op 43 · copy · 0x0000000000008210 · block 5"}
  vn_75 -->|"in 0"| op_43
  op_43 -->|out| vn_120
  op_44{"op 44 · copy · 0x0000000000008212 · block 4"}
  vn_37 -->|"in 0"| op_44
  op_44 -->|out| vn_121
  op_45{"op 45 · copy · 0x0000000000008204 · block 0"}
  vn_64 -->|"in 0"| op_45
  op_45 -->|out| vn_122
  op_46{"op 46 · copy · 0x0000000000008210 · block 5"}
  vn_33 -->|"in 0"| op_46
  op_46 -->|out| vn_123
  op_47{"op 47 · copy · 0x0000000000008212 · block 4"}
  vn_67 -->|"in 0"| op_47
  op_47 -->|out| vn_124
  op_48{"op 48 · copy · 0x000000000000820e · block 3"}
  vn_71 -->|"in 0"| op_48
  op_48 -->|out| vn_125
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_8 varnode
  class vn_9 varnode
  class vn_11 varnode
  class vn_12 varnode
  class vn_22 varnode
  class vn_25 varnode
  class vn_27 varnode
  class vn_28 varnode
  class vn_30 varnode
  class vn_31 varnode
  class vn_33 varnode
  class vn_36 varnode
  class vn_37 varnode
  class vn_40 varnode
  class vn_43 varnode
  class vn_46 varnode
  class vn_49 varnode
  class vn_52 varnode
  class vn_55 varnode
  class vn_58 varnode
  class vn_60 varnode
  class vn_62 varnode
  class vn_63 varnode
  class vn_64 varnode
  class vn_65 varnode
  class vn_66 varnode
  class vn_67 varnode
  class vn_71 varnode
  class vn_75 varnode
  class vn_79 varnode
  class vn_108 varnode
  class vn_109 varnode
  class vn_110 varnode
  class vn_112 varnode
  class vn_114 varnode
  class vn_115 varnode
  class vn_118 varnode
  class vn_119 varnode
  class vn_120 varnode
  class vn_121 varnode
  class vn_122 varnode
  class vn_123 varnode
  class vn_124 varnode
  class vn_125 varnode
  class op_4 operation
  class op_5 operation
  class op_6 operation
  class op_11 operation
  class op_12 operation
  class op_13 operation
  class op_14 operation
  class op_15 operation
  class op_16 operation
  class op_17 operation
  class op_18 operation
  class op_20 operation
  class op_22 operation
  class op_24 operation
  class op_25 operation
  class op_26 operation
  class op_27 operation
  class op_28 operation
  class op_29 operation
  class op_30 operation
  class op_35 operation
  class op_36 operation
  class op_37 operation
  class op_38 operation
  class op_41 operation
  class op_42 operation
  class op_43 operation
  class op_44 operation
  class op_45 operation
  class op_46 operation
  class op_47 operation
  class op_48 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
