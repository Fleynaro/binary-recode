# DirectLowPcodeAdvancedIrreducibleThreeEntryStateMachine

## Overview

> A three-entry irreducible Low P-Code loop with a wrapping state and bounded exit.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000008000` |
| Function interval (end exclusive) | `[0x0000000000008000, 0x0000000000008023)` |
| Input size | 35 P-Code operations |
| Input operations / provider records | 35 / 35 |
| Native SSA operations / varnodes | 39 / 61 |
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
- **Entry:** `0x0000000000008000`
- **Function end (exclusive):** `0x0000000000008023`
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
| Full prototype | uint32 generic_lowpcode_cc (uint32 seed @ registers:0x0000000000000010:4, uint32 budget @ registers:0x0000000000000018:4, uint32 selector @ registers:0x0000000000000020:4) → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| seed | uint32 | `registers:0x0000000000000010:4` |
| budget | uint32 | `registers:0x0000000000000018:4` |
| selector | uint32 | `registers:0x0000000000000020:4` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| uint32 | 4 bytes | unsigned integer | false | _no additional definition_ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 35 instructions and 35 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000008000`

```text
registers_0x80:4 = COPY(registers_0x10:4)
```

#### Source address `0x0000000000008001`

```text
registers_0x88:4 = COPY(registers_0x18:4)
```

#### Source address `0x0000000000008002`

```text
registers_0x90:4 = INT_AND(registers_0x20:4, 0x3:4)
```

#### Source address `0x0000000000008003`

```text
registers_0xa0:1 = INT_EQUAL(registers_0x90:4, 0x0:4)
```

#### Source address `0x0000000000008004`

```text
CBRANCH(loc_0x8008, registers_0xa0:1)
```

#### Source address `0x0000000000008005`

```text
registers_0xa0:1 = INT_EQUAL(registers_0x90:4, 0x1:4)
```

#### Source address `0x0000000000008006`

```text
CBRANCH(loc_0x8010, registers_0xa0:1)
```

#### Source address `0x0000000000008007`

```text
BRANCH(loc_0x8018)
```

#### Source address `0x0000000000008008`

```text
registers_0xa0:1 = INT_EQUAL(registers_0x88:4, 0x0:4)
```

#### Source address `0x0000000000008009`

```text
CBRANCH(loc_0x8021, registers_0xa0:1)
```

#### Source address `0x000000000000800a`

```text
registers_0x88:4 = INT_SUB(registers_0x88:4, 0x1:4)
```

#### Source address `0x000000000000800b`

```text
registers_0x80:4 = INT_XOR(registers_0x80:4, 0x1:4)
```

#### Source address `0x000000000000800c`

```text
registers_0x98:4 = INT_AND(registers_0x80:4, 0x1:4)
```

#### Source address `0x000000000000800d`

```text
registers_0xa0:1 = INT_NOTEQUAL(registers_0x98:4, 0x0:4)
```

#### Source address `0x000000000000800e`

```text
CBRANCH(loc_0x8010, registers_0xa0:1)
```

#### Source address `0x000000000000800f`

```text
BRANCH(loc_0x8018)
```

#### Source address `0x0000000000008010`

```text
registers_0xa0:1 = INT_EQUAL(registers_0x88:4, 0x0:4)
```

#### Source address `0x0000000000008011`

```text
CBRANCH(loc_0x8021, registers_0xa0:1)
```

#### Source address `0x0000000000008012`

```text
registers_0x88:4 = INT_SUB(registers_0x88:4, 0x1:4)
```

#### Source address `0x0000000000008013`

```text
registers_0x80:4 = INT_ADD(registers_0x80:4, 0x3:4)
```

#### Source address `0x0000000000008014`

```text
registers_0x98:4 = INT_AND(registers_0x80:4, 0x3:4)
```

#### Source address `0x0000000000008015`

```text
registers_0xa0:1 = INT_EQUAL(registers_0x98:4, 0x0:4)
```

#### Source address `0x0000000000008016`

```text
CBRANCH(loc_0x8018, registers_0xa0:1)
```

#### Source address `0x0000000000008017`

```text
BRANCH(loc_0x8008)
```

#### Source address `0x0000000000008018`

```text
registers_0xa0:1 = INT_EQUAL(registers_0x88:4, 0x0:4)
```

#### Source address `0x0000000000008019`

```text
CBRANCH(loc_0x8021, registers_0xa0:1)
```

#### Source address `0x000000000000801a`

```text
registers_0x88:4 = INT_SUB(registers_0x88:4, 0x1:4)
```

#### Source address `0x000000000000801b`

```text
registers_0x80:4 = INT_MULT(registers_0x80:4, 0x5:4)
```

#### Source address `0x000000000000801c`

```text
registers_0x80:4 = INT_ADD(registers_0x80:4, 0x7:4)
```

#### Source address `0x000000000000801d`

```text
registers_0x98:4 = INT_AND(registers_0x80:4, 0x80000000:4)
```

#### Source address `0x000000000000801e`

```text
registers_0xa0:1 = INT_NOTEQUAL(registers_0x98:4, 0x0:4)
```

#### Source address `0x000000000000801f`

```text
CBRANCH(loc_0x8008, registers_0xa0:1)
```

#### Source address `0x0000000000008020`

```text
BRANCH(loc_0x8010)
```

#### Source address `0x0000000000008021`

```text
registers_0x0:4 = COPY(registers_0x80:4)
```

#### Source address `0x0000000000008022`

```text
RETURN(0x0:8)
```

</details>

## Decompiled C

```c

uint32 generic_lowpcode_cc irreducible_state_machine(uint32 seed,uint32 budget,uint32 selector)

{
  if ((selector & 3) == 0) goto code_p0x00008008;
  if ((selector & 3) == 1) goto code_p0x00008010;
  do {
    if (budget == 0) {
      return seed;
    }
    budget = budget - 1;
    seed = seed * 5 + 7;
    if ((seed & 0x80000000) != 0) goto code_p0x00008008;
code_p0x00008010:
    do {
      if (budget == 0) {
        return seed;
      }
      budget = budget - 1;
      seed = seed + 3;
      if ((seed & 3) == 0) break;
code_p0x00008008:
      if (budget == 0) {
        return seed;
      }
      budget = budget - 1;
      seed = seed ^ 1;
    } while ((seed & 1) != 0);
  } while( true );
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_4["v4 · registers:0x90 · 4 bytes"]
  vn_6["v6 · 0x3 · 4 bytes"]
  vn_7["v7 · registers:0xa0 · 1 bytes"]
  vn_9["v9 · 0x0 · 4 bytes"]
  vn_10["v10 · program:0x8008 · 1 bytes"]
  vn_12["v12 · registers:0xa0 · 1 bytes"]
  vn_14["v14 · 0x1 · 4 bytes"]
  vn_15["v15 · program:0x8010 · 1 bytes"]
  vn_18["v18 · registers:0xa0 · 1 bytes"]
  vn_20["v20 · 0x0 · 4 bytes"]
  vn_21["v21 · program:0x8021 · 1 bytes"]
  vn_23["v23 · registers:0x88 · 4 bytes · budget"]
  vn_26["v26 · registers:0x80 · 4 bytes"]
  vn_28["v28 · 0x5 · 4 bytes"]
  vn_29["v29 · registers:0x80 · 4 bytes · seed"]
  vn_31["v31 · 0x7 · 4 bytes"]
  vn_32["v32 · registers:0x98 · 4 bytes"]
  vn_34["v34 · 0x80000000 · 4 bytes"]
  vn_35["v35 · registers:0xa0 · 1 bytes"]
  vn_37["v37 · 0x0 · 4 bytes"]
  vn_38["v38 · program:0x8008 · 1 bytes"]
  vn_41["v41 · registers:0xa0 · 1 bytes"]
  vn_43["v43 · 0x0 · 4 bytes"]
  vn_44["v44 · program:0x8021 · 1 bytes"]
  vn_46["v46 · registers:0x88 · 4 bytes · budget"]
  vn_49["v49 · registers:0x80 · 4 bytes · seed"]
  vn_51["v51 · 0x3 · 4 bytes"]
  vn_52["v52 · registers:0x98 · 4 bytes"]
  vn_54["v54 · 0x3 · 4 bytes"]
  vn_55["v55 · registers:0xa0 · 1 bytes"]
  vn_57["v57 · 0x0 · 4 bytes"]
  vn_58["v58 · program:0x8018 · 1 bytes"]
  vn_61["v61 · registers:0xa0 · 1 bytes"]
  vn_63["v63 · 0x0 · 4 bytes"]
  vn_64["v64 · program:0x8021 · 1 bytes"]
  vn_66["v66 · registers:0x88 · 4 bytes · budget"]
  vn_69["v69 · registers:0x80 · 4 bytes · seed"]
  vn_71["v71 · 0x1 · 4 bytes"]
  vn_72["v72 · registers:0x98 · 4 bytes"]
  vn_74["v74 · 0x1 · 4 bytes"]
  vn_75["v75 · registers:0xa0 · 1 bytes"]
  vn_77["v77 · 0x0 · 4 bytes"]
  vn_78["v78 · program:0x8010 · 1 bytes"]
  vn_81["v81 · registers:0x0 · 4 bytes"]
  vn_83["v83 · 0x0 · 8 bytes"]
  vn_85["v85 · registers:0x10 · 4 bytes · seed"]
  vn_86["v86 · registers:0x18 · 4 bytes · budget"]
  vn_87["v87 · registers:0x20 · 4 bytes · selector"]
  vn_88["v88 · registers:0x80 · 4 bytes · seed"]
  vn_92["v92 · registers:0x80 · 4 bytes · seed"]
  vn_96["v96 · registers:0x80 · 4 bytes · seed"]
  vn_104["v104 · registers:0x88 · 4 bytes · budget"]
  vn_108["v108 · registers:0x88 · 4 bytes · budget"]
  vn_112["v112 · registers:0x88 · 4 bytes · budget"]
  vn_169["v169 · registers:0x0 · 4 bytes"]
  vn_170["v170 · 0x0 · 8 bytes"]
  vn_172["v172 · registers:0x0 · 4 bytes"]
  vn_173["v173 · 0x0 · 8 bytes"]
  vn_174["v174 · 0x1 · 4 bytes"]
  vn_175["v175 · 0x1 · 4 bytes"]
  vn_176["v176 · 0x1 · 4 bytes"]
  op_2{"op 2 · &amp; · 0x0000000000008002 · block 0"}
  vn_87 -->|"in 0"| op_2
  vn_6 -->|"in 1"| op_2
  op_2 -->|out| vn_4
  op_3{"op 3 · == · 0x0000000000008003 · block 0"}
  vn_4 -->|"in 0"| op_3
  vn_9 -->|"in 1"| op_3
  op_3 -->|out| vn_7
  op_4{"op 4 · goto · 0x0000000000008004 · block 0"}
  vn_10 -->|"in 0"| op_4
  vn_7 -->|"in 1"| op_4
  op_5{"op 5 · == · 0x0000000000008005 · block 1"}
  vn_4 -->|"in 0"| op_5
  vn_14 -->|"in 1"| op_5
  op_5 -->|out| vn_12
  op_6{"op 6 · goto · 0x0000000000008006 · block 1"}
  vn_15 -->|"in 0"| op_6
  vn_12 -->|"in 1"| op_6
  op_8{"op 8 · == · 0x0000000000008018 · block 2"}
  vn_112 -->|"in 0"| op_8
  vn_20 -->|"in 1"| op_8
  op_8 -->|out| vn_18
  op_9{"op 9 · goto · 0x0000000000008019 · block 2"}
  vn_21 -->|"in 0"| op_9
  vn_18 -->|"in 1"| op_9
  op_10{"op 10 · - · 0x000000000000801a · block 4"}
  vn_112 -->|"in 0"| op_10
  vn_176 -->|"in 1"| op_10
  op_10 -->|out| vn_23
  op_11{"op 11 · * · 0x000000000000801b · block 4"}
  vn_96 -->|"in 0"| op_11
  vn_28 -->|"in 1"| op_11
  op_11 -->|out| vn_26
  op_12{"op 12 · + · 0x000000000000801c · block 4"}
  vn_26 -->|"in 0"| op_12
  vn_31 -->|"in 1"| op_12
  op_12 -->|out| vn_29
  op_13{"op 13 · &amp; · 0x000000000000801d · block 4"}
  vn_29 -->|"in 0"| op_13
  vn_34 -->|"in 1"| op_13
  op_13 -->|out| vn_32
  op_14{"op 14 · != · 0x000000000000801e · block 4"}
  vn_32 -->|"in 0"| op_14
  vn_37 -->|"in 1"| op_14
  op_14 -->|out| vn_35
  op_15{"op 15 · goto · 0x000000000000801f · block 4"}
  vn_38 -->|"in 0"| op_15
  vn_35 -->|"in 1"| op_15
  op_17{"op 17 · == · 0x0000000000008010 · block 5"}
  vn_108 -->|"in 0"| op_17
  vn_43 -->|"in 1"| op_17
  op_17 -->|out| vn_41
  op_18{"op 18 · goto · 0x0000000000008011 · block 5"}
  vn_44 -->|"in 0"| op_18
  vn_41 -->|"in 1"| op_18
  op_19{"op 19 · - · 0x0000000000008012 · block 7"}
  vn_108 -->|"in 0"| op_19
  vn_175 -->|"in 1"| op_19
  op_19 -->|out| vn_46
  op_20{"op 20 · + · 0x0000000000008013 · block 7"}
  vn_92 -->|"in 0"| op_20
  vn_51 -->|"in 1"| op_20
  op_20 -->|out| vn_49
  op_21{"op 21 · &amp; · 0x0000000000008014 · block 7"}
  vn_49 -->|"in 0"| op_21
  vn_54 -->|"in 1"| op_21
  op_21 -->|out| vn_52
  op_22{"op 22 · == · 0x0000000000008015 · block 7"}
  vn_52 -->|"in 0"| op_22
  vn_57 -->|"in 1"| op_22
  op_22 -->|out| vn_55
  op_23{"op 23 · goto · 0x0000000000008016 · block 7"}
  vn_58 -->|"in 0"| op_23
  vn_55 -->|"in 1"| op_23
  op_25{"op 25 · == · 0x0000000000008008 · block 8"}
  vn_104 -->|"in 0"| op_25
  vn_63 -->|"in 1"| op_25
  op_25 -->|out| vn_61
  op_26{"op 26 · goto · 0x0000000000008009 · block 8"}
  vn_64 -->|"in 0"| op_26
  vn_61 -->|"in 1"| op_26
  op_27{"op 27 · - · 0x000000000000800a · block 10"}
  vn_104 -->|"in 0"| op_27
  vn_174 -->|"in 1"| op_27
  op_27 -->|out| vn_66
  op_28{"op 28 · ^ · 0x000000000000800b · block 10"}
  vn_88 -->|"in 0"| op_28
  vn_71 -->|"in 1"| op_28
  op_28 -->|out| vn_69
  op_29{"op 29 · &amp; · 0x000000000000800c · block 10"}
  vn_69 -->|"in 0"| op_29
  vn_74 -->|"in 1"| op_29
  op_29 -->|out| vn_72
  op_30{"op 30 · != · 0x000000000000800d · block 10"}
  vn_72 -->|"in 0"| op_30
  vn_77 -->|"in 1"| op_30
  op_30 -->|out| vn_75
  op_31{"op 31 · goto · 0x000000000000800e · block 10"}
  vn_78 -->|"in 0"| op_31
  vn_75 -->|"in 1"| op_31
  op_33{"op 33 · copy · 0x0000000000008021 · block 3"}
  vn_96 -->|"in 0"| op_33
  op_33 -->|out| vn_81
  op_34{"op 34 · return · 0x0000000000008022 · block 3"}
  vn_83 -->|"in 0"| op_34
  vn_81 -->|"in 1"| op_34
  op_35{"op 35 · MULTIEQUAL · 0x0000000000008008 · block 8"}
  vn_85 -->|"in 0 from block 0 / out 1 / in 0"| op_35
  vn_29 -->|"in 1 from block 4 / out 1 / in 1"| op_35
  vn_49 -->|"in 2 from block 7 / out 0 / in 2"| op_35
  op_35 -->|out| vn_88
  op_36{"op 36 · MULTIEQUAL · 0x0000000000008010 · block 5"}
  vn_85 -->|"in 0 from block 1 / out 1 / in 0"| op_36
  vn_69 -->|"in 1 from block 10 / out 1 / in 1"| op_36
  vn_29 -->|"in 2 from block 4 / out 0 / in 2"| op_36
  op_36 -->|out| vn_92
  op_37{"op 37 · MULTIEQUAL · 0x0000000000008018 · block 2"}
  vn_49 -->|"in 0 from block 7 / out 1 / in 0"| op_37
  vn_85 -->|"in 1 from block 1 / out 0 / in 1"| op_37
  vn_69 -->|"in 2 from block 10 / out 0 / in 2"| op_37
  op_37 -->|out| vn_96
  op_39{"op 39 · MULTIEQUAL · 0x0000000000008008 · block 8"}
  vn_86 -->|"in 0 from block 0 / out 1 / in 0"| op_39
  vn_23 -->|"in 1 from block 4 / out 1 / in 1"| op_39
  vn_46 -->|"in 2 from block 7 / out 0 / in 2"| op_39
  op_39 -->|out| vn_104
  op_40{"op 40 · MULTIEQUAL · 0x0000000000008010 · block 5"}
  vn_86 -->|"in 0 from block 1 / out 1 / in 0"| op_40
  vn_66 -->|"in 1 from block 10 / out 1 / in 1"| op_40
  vn_23 -->|"in 2 from block 4 / out 0 / in 2"| op_40
  op_40 -->|out| vn_108
  op_41{"op 41 · MULTIEQUAL · 0x0000000000008018 · block 2"}
  vn_46 -->|"in 0 from block 7 / out 1 / in 0"| op_41
  vn_86 -->|"in 1 from block 1 / out 0 / in 1"| op_41
  vn_66 -->|"in 2 from block 10 / out 0 / in 2"| op_41
  op_41 -->|out| vn_112
  op_55{"op 55 · copy · 0x0000000000008021 · block 9"}
  vn_88 -->|"in 0"| op_55
  op_55 -->|out| vn_169
  op_56{"op 56 · return · 0x0000000000008022 · block 9"}
  vn_170 -->|"in 0"| op_56
  vn_169 -->|"in 1"| op_56
  op_58{"op 58 · copy · 0x0000000000008021 · block 6"}
  vn_92 -->|"in 0"| op_58
  op_58 -->|out| vn_172
  op_59{"op 59 · return · 0x0000000000008022 · block 6"}
  vn_173 -->|"in 0"| op_59
  vn_172 -->|"in 1"| op_59
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_4 varnode
  class vn_6 varnode
  class vn_7 varnode
  class vn_9 varnode
  class vn_10 varnode
  class vn_12 varnode
  class vn_14 varnode
  class vn_15 varnode
  class vn_18 varnode
  class vn_20 varnode
  class vn_21 varnode
  class vn_23 varnode
  class vn_26 varnode
  class vn_28 varnode
  class vn_29 varnode
  class vn_31 varnode
  class vn_32 varnode
  class vn_34 varnode
  class vn_35 varnode
  class vn_37 varnode
  class vn_38 varnode
  class vn_41 varnode
  class vn_43 varnode
  class vn_44 varnode
  class vn_46 varnode
  class vn_49 varnode
  class vn_51 varnode
  class vn_52 varnode
  class vn_54 varnode
  class vn_55 varnode
  class vn_57 varnode
  class vn_58 varnode
  class vn_61 varnode
  class vn_63 varnode
  class vn_64 varnode
  class vn_66 varnode
  class vn_69 varnode
  class vn_71 varnode
  class vn_72 varnode
  class vn_74 varnode
  class vn_75 varnode
  class vn_77 varnode
  class vn_78 varnode
  class vn_81 varnode
  class vn_83 varnode
  class vn_85 varnode
  class vn_86 varnode
  class vn_87 varnode
  class vn_88 varnode
  class vn_92 varnode
  class vn_96 varnode
  class vn_104 varnode
  class vn_108 varnode
  class vn_112 varnode
  class vn_169 varnode
  class vn_170 varnode
  class vn_172 varnode
  class vn_173 varnode
  class vn_174 varnode
  class vn_175 varnode
  class vn_176 varnode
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
  class op_15 operation
  class op_17 operation
  class op_18 operation
  class op_19 operation
  class op_20 operation
  class op_21 operation
  class op_22 operation
  class op_23 operation
  class op_25 operation
  class op_26 operation
  class op_27 operation
  class op_28 operation
  class op_29 operation
  class op_30 operation
  class op_31 operation
  class op_33 operation
  class op_34 operation
  class op_35 operation
  class op_36 operation
  class op_37 operation
  class op_39 operation
  class op_40 operation
  class op_41 operation
  class op_55 operation
  class op_56 operation
  class op_58 operation
  class op_59 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
