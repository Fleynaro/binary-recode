# DirectLowPcodeAdvancedOverlappingSubregisterWritesThroughLoopJoins

## Overview

> Overlapping two-byte and four-byte register writes feed a five-byte extraction.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000008400` |
| Function interval (end exclusive) | `[0x0000000000008400, 0x0000000000008413)` |
| Input size | 19 P-Code operations |
| Input operations / provider records | 19 / 19 |
| Native SSA operations / varnodes | 28 / 45 |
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
- **Entry:** `0x0000000000008400`
- **Function end (exclusive):** `0x0000000000008413`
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
| Full prototype | uint64_t generic_lowpcode_cc (uint64_t initial @ registers:0x0000000000000010:8, uint16_t patch16 @ registers:0x0000000000000018:2, uint32 patch32 @ registers:0x0000000000000020:4, uint32 count @ registers:0x0000000000000028:4) → registers:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| initial | uint64_t | `registers:0x0000000000000010:8` |
| patch16 | uint16_t | `registers:0x0000000000000018:2` |
| patch32 | uint32 | `registers:0x0000000000000020:4` |
| count | uint32 | `registers:0x0000000000000028:4` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| uint16_t | 2 bytes | unsigned integer | false | _no additional definition_ |
| uint32 | 4 bytes | unsigned integer | false | _no additional definition_ |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 19 instructions and 19 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000008400`

```text
registers_0x80:8 = COPY(registers_0x10:8)
```

#### Source address `0x0000000000008401`

```text
registers_0x88:4 = COPY(registers_0x28:4)
```

#### Source address `0x0000000000008402`

```text
BRANCH(loc_0x8403)
```

#### Source address `0x0000000000008403`

```text
registers_0x90:1 = INT_EQUAL(registers_0x88:4, 0x0:4)
```

#### Source address `0x0000000000008404`

```text
CBRANCH(loc_0x8410, registers_0x90:1)
```

#### Source address `0x0000000000008405`

```text
registers_0x98:8 = COPY(registers_0x80:8)
```

#### Source address `0x0000000000008406`

```text
registers_0xa0:8 = INT_AND(registers_0x88:4, 0x1:4)
```

#### Source address `0x0000000000008407`

```text
registers_0x90:1 = INT_NOTEQUAL(registers_0xa0:8, 0x0:4)
```

#### Source address `0x0000000000008408`

```text
CBRANCH(loc_0x840b, registers_0x90:1)
```

#### Source address `0x0000000000008409`

```text
registers_0x82:4 = COPY(registers_0x20:4)
```

#### Source address `0x000000000000840a`

```text
BRANCH(loc_0x840c)
```

#### Source address `0x000000000000840b`

```text
registers_0x81:2 = COPY(registers_0x18:2)
```

#### Source address `0x000000000000840c`

```text
registers_0xa0:8 = INT_RIGHT(registers_0x80:8, 0x1:4)
```

#### Source address `0x000000000000840d`

```text
registers_0x80:8 = INT_XOR(registers_0xa0:8, registers_0x98:8)
```

#### Source address `0x000000000000840e`

```text
registers_0x88:4 = INT_SUB(registers_0x88:4, 0x1:4)
```

#### Source address `0x000000000000840f`

```text
BRANCH(loc_0x8403)
```

#### Source address `0x0000000000008410`

```text
unique_1:5 = SUBPIECE(registers_0x80:8, 0x1:4)
```

#### Source address `0x0000000000008411`

```text
registers_0x0:8 = INT_ZEXT(unique_1:5)
```

#### Source address `0x0000000000008412`

```text
RETURN(0x0:8)
```

</details>

## Decompiled C

```c

uint64_t generic_lowpcode_cc
partial_register_feedback(uint64_t initial,uint16_t patch16,uint32 patch32,uint32 count)

{
  uint8 uVar1;

  for (; count != 0; count = count - 1) {
    if ((uint8)(count & 1) == 0) {
      uVar1 = CONCAT26((int2)(initial >> 0x30),CONCAT42(patch32,(int2)initial));
    }
    else {
      uVar1 = (uint8)CONCAT52((unkint5)(initial >> 0x18),patch16) << 8;
    }
    initial = uVar1 >> 1 ^ initial;
  }
  return initial >> 8 & 0xffffffffff;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_4["v4 · program:0x8403 · 1 bytes"]
  vn_5["v5 · registers:0x90 · 1 bytes"]
  vn_7["v7 · 0x0 · 4 bytes"]
  vn_8["v8 · program:0x8410 · 1 bytes"]
  vn_12["v12 · registers:0xa0 · 8 bytes"]
  vn_14["v14 · 0x1 · 4 bytes"]
  vn_15["v15 · registers:0x90 · 1 bytes"]
  vn_17["v17 · 0x0 · 4 bytes"]
  vn_18["v18 · program:0x840b · 1 bytes"]
  vn_22["v22 · program:0x840c · 1 bytes"]
  vn_23["v23 · registers:0xa0 · 8 bytes"]
  vn_25["v25 · 0x1 · 4 bytes"]
  vn_26["v26 · registers:0x80 · 8 bytes · initial"]
  vn_29["v29 · registers:0x88 · 4 bytes · count"]
  vn_32["v32 · program:0x8403 · 1 bytes"]
  vn_38["v38 · registers:0x0 · 8 bytes"]
  vn_40["v40 · 0x0 · 8 bytes"]
  vn_42["v42 · registers:0x10 · 8 bytes · initial"]
  vn_43["v43 · registers:0x18 · 2 bytes · patch16"]
  vn_44["v44 · registers:0x20 · 4 bytes · patch32"]
  vn_45["v45 · registers:0x28 · 4 bytes · count"]
  vn_46["v46 · registers:0x83 · 5 bytes"]
  vn_53["v53 · registers:0x80 · 8 bytes · uVar1"]
  vn_54["v54 · registers:0x86 · 2 bytes"]
  vn_57["v57 · registers:0x80 · 2 bytes"]
  vn_59["v59 · 0x0 · 8 bytes"]
  vn_60["v60 · registers:0x80 · 6 bytes"]
  vn_61["v61 · registers:0x80 · 8 bytes · uVar1"]
  vn_62["v62 · registers:0x80 · 8 bytes · uVar1"]
  vn_65["v65 · registers:0x80 · 8 bytes · initial"]
  vn_68["v68 · registers:0x88 · 4 bytes · count"]
  vn_90["v90 · unique_1 · 7 bytes"]
  vn_96["v96 · unique_2 · 8 bytes"]
  vn_97["v97 · 0x8 · 4 bytes"]
  vn_98["v98 · 0xffffffffff · 8 bytes"]
  vn_99["v99 · unique_3 · 8 bytes"]
  vn_100["v100 · 0x8 · 4 bytes"]
  vn_101["v101 · unique_4 · 8 bytes"]
  vn_102["v102 · 0x30 · 4 bytes"]
  vn_103["v103 · 0x0 · 4 bytes"]
  vn_104["v104 · unique_5 · 8 bytes"]
  vn_105["v105 · 0x18 · 4 bytes"]
  vn_106["v106 · 0x0 · 4 bytes"]
  vn_107["v107 · 0x1 · 4 bytes"]
  vn_108["v108 · unique_6 · 8 bytes"]
  op_2{"op 2 · goto · 0x0000000000008402 · block 0"}
  vn_4 -->|"in 0"| op_2
  op_3{"op 3 · != · 0x0000000000008403 · block 1"}
  vn_68 -->|"in 0"| op_3
  vn_7 -->|"in 1"| op_3
  op_3 -->|out| vn_5
  op_4{"op 4 · goto · 0x0000000000008404 · block 1"}
  vn_8 -->|"in 0"| op_4
  vn_5 -->|"in 1"| op_4
  op_6{"op 6 · &amp; · 0x0000000000008406 · block 3"}
  vn_68 -->|"in 0"| op_6
  vn_14 -->|"in 1"| op_6
  op_6 -->|out| vn_12
  op_7{"op 7 · == · 0x0000000000008407 · block 3"}
  vn_108 -->|"in 0"| op_7
  vn_17 -->|"in 1"| op_7
  op_7 -->|out| vn_15
  op_8{"op 8 · goto · 0x0000000000008408 · block 3"}
  vn_18 -->|"in 0"| op_8
  vn_15 -->|"in 1"| op_8
  op_10{"op 10 · goto · 0x000000000000840a · block 5"}
  vn_22 -->|"in 0"| op_10
  op_11{"op 11 · &gt;&gt; · 0x000000000000840c · block 6"}
  vn_62 -->|"in 0"| op_11
  vn_25 -->|"in 1"| op_11
  op_11 -->|out| vn_23
  op_12{"op 12 · ^ · 0x000000000000840d · block 6"}
  vn_23 -->|"in 0"| op_12
  vn_65 -->|"in 1"| op_12
  op_12 -->|out| vn_26
  op_13{"op 13 · - · 0x000000000000840e · block 6"}
  vn_68 -->|"in 0"| op_13
  vn_107 -->|"in 1"| op_13
  op_13 -->|out| vn_29
  op_14{"op 14 · goto · 0x000000000000840f · block 6"}
  vn_32 -->|"in 0"| op_14
  op_16{"op 16 · &gt;&gt; · 0x0000000000008410 · block 2"}
  vn_65 -->|"in 0"| op_16
  vn_97 -->|"in 1"| op_16
  op_16 -->|out| vn_96
  op_17{"op 17 · &amp; · 0x0000000000008411 · block 2"}
  vn_96 -->|"in 0"| op_17
  vn_98 -->|"in 1"| op_17
  op_17 -->|out| vn_38
  op_18{"op 18 · return · 0x0000000000008412 · block 2"}
  vn_40 -->|"in 0"| op_18
  vn_38 -->|"in 1"| op_18
  op_19{"op 19 · SUB · 0x000000000000840b · block 4"}
  vn_104 -->|"in 0"| op_19
  vn_106 -->|"in 1"| op_19
  op_19 -->|out| vn_46
  op_22{"op 22 · &lt;&lt; · 0x000000000000840b · block 4"}
  vn_99 -->|"in 0"| op_22
  vn_100 -->|"in 1"| op_22
  op_22 -->|out| vn_53
  op_23{"op 23 · SUB · 0x0000000000008409 · block 5"}
  vn_101 -->|"in 0"| op_23
  vn_103 -->|"in 1"| op_23
  op_23 -->|out| vn_54
  op_24{"op 24 · SUB · 0x0000000000008409 · block 5"}
  vn_65 -->|"in 0"| op_24
  vn_59 -->|"in 1"| op_24
  op_24 -->|out| vn_57
  op_25{"op 25 · CONCAT · 0x0000000000008409 · block 5"}
  vn_44 -->|"in 0"| op_25
  vn_57 -->|"in 1"| op_25
  op_25 -->|out| vn_60
  op_26{"op 26 · CONCAT · 0x0000000000008409 · block 5"}
  vn_54 -->|"in 0"| op_26
  vn_60 -->|"in 1"| op_26
  op_26 -->|out| vn_61
  op_27{"op 27 · MULTIEQUAL · 0x000000000000840c · block 6"}
  vn_61 -->|"in 0 from block 5 / out 0 / in 0"| op_27
  vn_53 -->|"in 1 from block 4 / out 0 / in 1"| op_27
  op_27 -->|out| vn_62
  op_28{"op 28 · MULTIEQUAL · 0x0000000000008403 · block 1"}
  vn_42 -->|"in 0 from block 0 / out 0 / in 0"| op_28
  vn_26 -->|"in 1 from block 6 / out 0 / in 1"| op_28
  op_28 -->|out| vn_65
  op_29{"op 29 · MULTIEQUAL · 0x0000000000008403 · block 1"}
  vn_45 -->|"in 0 from block 0 / out 0 / in 0"| op_29
  vn_29 -->|"in 1 from block 6 / out 0 / in 1"| op_29
  op_29 -->|out| vn_68
  op_34{"op 34 · CONCAT · 0x000000000000840b · block 4"}
  vn_46 -->|"in 0"| op_34
  vn_43 -->|"in 1"| op_34
  op_34 -->|out| vn_90
  op_36{"op 36 · ZEXT · 0x000000000000840b · block 4"}
  vn_90 -->|"in 0"| op_36
  op_36 -->|out| vn_99
  op_37{"op 37 · &gt;&gt; · 0x0000000000008409 · block 5"}
  vn_65 -->|"in 0"| op_37
  vn_102 -->|"in 1"| op_37
  op_37 -->|out| vn_101
  op_38{"op 38 · &gt;&gt; · 0x000000000000840b · block 4"}
  vn_65 -->|"in 0"| op_38
  vn_105 -->|"in 1"| op_38
  op_38 -->|out| vn_104
  op_39{"op 39 · (cast) · 0x0000000000008407 · block 3"}
  vn_12 -->|"in 0"| op_39
  op_39 -->|out| vn_108
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_4 varnode
  class vn_5 varnode
  class vn_7 varnode
  class vn_8 varnode
  class vn_12 varnode
  class vn_14 varnode
  class vn_15 varnode
  class vn_17 varnode
  class vn_18 varnode
  class vn_22 varnode
  class vn_23 varnode
  class vn_25 varnode
  class vn_26 varnode
  class vn_29 varnode
  class vn_32 varnode
  class vn_38 varnode
  class vn_40 varnode
  class vn_42 varnode
  class vn_43 varnode
  class vn_44 varnode
  class vn_45 varnode
  class vn_46 varnode
  class vn_53 varnode
  class vn_54 varnode
  class vn_57 varnode
  class vn_59 varnode
  class vn_60 varnode
  class vn_61 varnode
  class vn_62 varnode
  class vn_65 varnode
  class vn_68 varnode
  class vn_90 varnode
  class vn_96 varnode
  class vn_97 varnode
  class vn_98 varnode
  class vn_99 varnode
  class vn_100 varnode
  class vn_101 varnode
  class vn_102 varnode
  class vn_103 varnode
  class vn_104 varnode
  class vn_105 varnode
  class vn_106 varnode
  class vn_107 varnode
  class vn_108 varnode
  class op_2 operation
  class op_3 operation
  class op_4 operation
  class op_6 operation
  class op_7 operation
  class op_8 operation
  class op_10 operation
  class op_11 operation
  class op_12 operation
  class op_13 operation
  class op_14 operation
  class op_16 operation
  class op_17 operation
  class op_18 operation
  class op_19 operation
  class op_22 operation
  class op_23 operation
  class op_24 operation
  class op_25 operation
  class op_26 operation
  class op_27 operation
  class op_28 operation
  class op_29 operation
  class op_34 operation
  class op_36 operation
  class op_37 operation
  class op_38 operation
  class op_39 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
