# DirectLowPcodeAdvancedRestoringDivision128By64With65BitTrial

## Overview

> A 128-step restoring division preserves the high trial bit.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000008800` |
| Function interval (end exclusive) | `[0x0000000000008800, 0x0000000000008831)` |
| Input size | 49 P-Code operations |
| Input operations / provider records | 49 / 49 |
| Native SSA operations / varnodes | 54 / 85 |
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
- **Entry:** `0x0000000000008800`
- **Function end (exclusive):** `0x0000000000008831`
- **Context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| _none enumerable from the attached provider_ |  |  |  |  |  |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint8_t |
| Calling convention | generic_lowpcode_cc |
| Full prototype | uint8_t generic_lowpcode_cc (uint64_t numerator_hi @ registers:0x0000000000000010:8, uint64_t numerator_lo @ registers:0x0000000000000018:8, uint64_t divisor @ registers:0x0000000000000020:8, Div128 * out @ registers:0x0000000000000028:8) → registers:0x0000000000000000:1 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| numerator_hi | uint64_t | `registers:0x0000000000000010:8` |
| numerator_lo | uint64_t | `registers:0x0000000000000018:8` |
| divisor | uint64_t | `registers:0x0000000000000020:8` |
| out | Div128 * | `registers:0x0000000000000028:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| Div128 | 24 bytes | structure | false | struct Div128 { uint64_t quotient_hi; uint64_t quotient_lo; uint64_t remainder; };<br/>quotient_hi @ +0x0; uint64_t<br/>quotient_lo @ +0x8; uint64_t<br/>remainder @ +0x10; uint64_t |
| Div128 * | 8 bytes | pointer | false | Element type: Div128 |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |
| uint8_t | 1 bytes | unsigned integer | false | _no additional definition_ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 49 instructions and 49 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000008800`

```text
registers_0xd8:1 = INT_EQUAL(registers_0x20:8, 0x0:8)
```

#### Source address `0x0000000000008801`

```text
CBRANCH(loc_0x8829, registers_0xd8:1)
```

#### Source address `0x0000000000008802`

```text
registers_0x80:8 = COPY(registers_0x10:8)
```

#### Source address `0x0000000000008803`

```text
registers_0x88:8 = COPY(registers_0x18:8)
```

#### Source address `0x0000000000008804`

```text
registers_0x90:8 = COPY(0x0:8)
```

#### Source address `0x0000000000008805`

```text
registers_0x98:8 = COPY(0x0:8)
```

#### Source address `0x0000000000008806`

```text
registers_0xa0:8 = COPY(0x0:8)
```

#### Source address `0x0000000000008807`

```text
registers_0xa8:4 = COPY(0x80:4)
```

#### Source address `0x0000000000008808`

```text
BRANCH(loc_0x8809)
```

#### Source address `0x0000000000008809`

```text
registers_0xb0:8 = INT_RIGHT(registers_0x80:8, 0x3f:4)
```

#### Source address `0x000000000000880a`

```text
registers_0xb8:8 = INT_RIGHT(registers_0x88:8, 0x3f:4)
```

#### Source address `0x000000000000880b`

```text
registers_0x80:8 = INT_LEFT(registers_0x80:8, 0x1:4)
```

#### Source address `0x000000000000880c`

```text
registers_0x80:8 = INT_OR(registers_0x80:8, registers_0xb8:8)
```

#### Source address `0x000000000000880d`

```text
registers_0x88:8 = INT_LEFT(registers_0x88:8, 0x1:4)
```

#### Source address `0x000000000000880e`

```text
registers_0xc0:8 = INT_RIGHT(registers_0xa0:8, 0x3f:4)
```

#### Source address `0x000000000000880f`

```text
registers_0xc8:8 = INT_LEFT(registers_0xa0:8, 0x1:4)
```

#### Source address `0x0000000000008810`

```text
registers_0xc8:8 = INT_OR(registers_0xc8:8, registers_0xb0:8)
```

#### Source address `0x0000000000008811`

```text
registers_0xd8:1 = INT_NOTEQUAL(registers_0xc0:8, 0x0:8)
```

#### Source address `0x0000000000008812`

```text
registers_0xd0:1 = INT_LESSEQUAL(registers_0x20:8, registers_0xc8:8)
```

#### Source address `0x0000000000008813`

```text
registers_0xd0:1 = BOOL_OR(registers_0xd8:1, registers_0xd0:1)
```

#### Source address `0x0000000000008814`

```text
registers_0xa0:8 = COPY(registers_0xc8:8)
```

#### Source address `0x0000000000008815`

```text
CBRANCH(loc_0x8817, registers_0xd0:1)
```

#### Source address `0x0000000000008816`

```text
BRANCH(loc_0x8818)
```

#### Source address `0x0000000000008817`

```text
registers_0xa0:8 = INT_SUB(registers_0xc8:8, registers_0x20:8)
```

#### Source address `0x0000000000008818`

```text
registers_0xb8:8 = INT_RIGHT(registers_0x98:8, 0x3f:4)
```

#### Source address `0x0000000000008819`

```text
registers_0x90:8 = INT_LEFT(registers_0x90:8, 0x1:4)
```

#### Source address `0x000000000000881a`

```text
registers_0x90:8 = INT_OR(registers_0x90:8, registers_0xb8:8)
```

#### Source address `0x000000000000881b`

```text
registers_0x98:8 = INT_LEFT(registers_0x98:8, 0x1:4)
```

#### Source address `0x000000000000881c`

```text
registers_0xb8:8 = INT_ZEXT(registers_0xd0:1)
```

#### Source address `0x000000000000881d`

```text
registers_0x98:8 = INT_OR(registers_0x98:8, registers_0xb8:8)
```

#### Source address `0x000000000000881e`

```text
registers_0xa8:4 = INT_SUB(registers_0xa8:4, 0x1:4)
```

#### Source address `0x000000000000881f`

```text
registers_0xd8:1 = INT_NOTEQUAL(registers_0xa8:4, 0x0:4)
```

#### Source address `0x0000000000008820`

```text
CBRANCH(loc_0x8809, registers_0xd8:1)
```

#### Source address `0x0000000000008821`

```text
registers_0xe0:8 = COPY(registers_0x28:8)
```

#### Source address `0x0000000000008822`

```text
STORE<data>(registers_0xe0:8, registers_0x90:8)
```

#### Source address `0x0000000000008823`

```text
registers_0xe0:8 = INT_ADD(registers_0xe0:8, 0x8:8)
```

#### Source address `0x0000000000008824`

```text
STORE<data>(registers_0xe0:8, registers_0x98:8)
```

#### Source address `0x0000000000008825`

```text
registers_0xe0:8 = INT_ADD(registers_0xe0:8, 0x8:8)
```

#### Source address `0x0000000000008826`

```text
STORE<data>(registers_0xe0:8, registers_0xa0:8)
```

#### Source address `0x0000000000008827`

```text
registers_0x0:1 = COPY(0x1:1)
```

#### Source address `0x0000000000008828`

```text
RETURN(0x0:8)
```

#### Source address `0x0000000000008829`

```text
registers_0xe0:8 = COPY(registers_0x28:8)
```

#### Source address `0x000000000000882a`

```text
STORE<data>(registers_0xe0:8, 0x0:8)
```

#### Source address `0x000000000000882b`

```text
registers_0xe0:8 = INT_ADD(registers_0xe0:8, 0x8:8)
```

#### Source address `0x000000000000882c`

```text
STORE<data>(registers_0xe0:8, 0x0:8)
```

#### Source address `0x000000000000882d`

```text
registers_0xe0:8 = INT_ADD(registers_0xe0:8, 0x8:8)
```

#### Source address `0x000000000000882e`

```text
STORE<data>(registers_0xe0:8, 0x0:8)
```

#### Source address `0x000000000000882f`

```text
registers_0x0:1 = COPY(0x0:1)
```

#### Source address `0x0000000000008830`

```text
RETURN(0x0:8)
```

</details>

## Decompiled C

```c
struct Div128 { uint64_t quotient_hi; uint64_t quotient_lo; uint64_t remainder; };

uint8_t generic_lowpcode_cc
divide_128_by_64(uint64_t numerator_hi,uint64_t numerator_lo,uint64_t divisor,Div128 * out)

{
  uint8 uVar1;
  uint8 uVar2;
  uint64_t uVar3;
  int4 iVar4;
  uint8 uVar5;
  uint64_t uVar6;
  bool bVar7;

  if (divisor == 0) {
    out->quotient_hi = 0;
    out->quotient_lo = 0;
    out->remainder = 0;
    return 0;
  }
  uVar1 = 0;
  uVar2 = 0;
  iVar4 = 0x80;
  uVar3 = 0;
  do {
    uVar5 = numerator_hi >> 0x3f;
    numerator_hi = numerator_hi << 1 | numerator_lo >> 0x3f;
    numerator_lo = numerator_lo << 1;
    uVar6 = uVar3 << 1 | uVar5;
    bVar7 = (int8)uVar3 < 0 || divisor <= uVar6;
    if (bVar7) {
      uVar6 = uVar6 - divisor;
    }
    uVar1 = uVar1 << 1 | uVar2 >> 0x3f;
    uVar2 = uVar2 << 1 | (uint8)bVar7;
    iVar4 = iVar4 + -1;
    uVar3 = uVar6;
  } while (iVar4 != 0);
  out->quotient_hi = uVar1;
  out->quotient_lo = uVar2;
  out->remainder = uVar6;
  return 1;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_0["v0 · registers:0xd8 · 1 bytes"]
  vn_2["v2 · 0x0 · 8 bytes"]
  vn_3["v3 · program:0x8829 · 1 bytes"]
  vn_9["v9 · registers:0x90 · 8 bytes · uVar1"]
  vn_10["v10 · 0x0 · 8 bytes"]
  vn_11["v11 · registers:0x98 · 8 bytes · uVar2"]
  vn_12["v12 · 0x0 · 8 bytes"]
  vn_13["v13 · registers:0xa0 · 8 bytes"]
  vn_14["v14 · 0x0 · 8 bytes"]
  vn_15["v15 · registers:0xa8 · 4 bytes · iVar4"]
  vn_16["v16 · 0x80 · 4 bytes"]
  vn_17["v17 · program:0x8809 · 1 bytes"]
  vn_18["v18 · registers:0xb0 · 8 bytes · uVar5"]
  vn_20["v20 · 0x3f · 4 bytes"]
  vn_21["v21 · registers:0xb8 · 8 bytes"]
  vn_23["v23 · 0x3f · 4 bytes"]
  vn_24["v24 · registers:0x80 · 8 bytes"]
  vn_26["v26 · 0x1 · 4 bytes"]
  vn_27["v27 · registers:0x80 · 8 bytes · numerator_hi"]
  vn_30["v30 · registers:0x88 · 8 bytes · numerator_lo"]
  vn_32["v32 · 0x1 · 4 bytes"]
  vn_36["v36 · registers:0xc8 · 8 bytes"]
  vn_38["v38 · 0x1 · 4 bytes"]
  vn_39["v39 · registers:0xc8 · 8 bytes · uVar6"]
  vn_42["v42 · registers:0xd8 · 1 bytes"]
  vn_45["v45 · registers:0xd0 · 1 bytes"]
  vn_48["v48 · registers:0xd0 · 1 bytes · bVar7"]
  vn_53["v53 · program:0x8817 · 1 bytes"]
  vn_56["v56 · registers:0xb8 · 8 bytes"]
  vn_58["v58 · 0x3f · 4 bytes"]
  vn_59["v59 · registers:0x90 · 8 bytes"]
  vn_61["v61 · 0x1 · 4 bytes"]
  vn_62["v62 · registers:0x90 · 8 bytes · uVar1"]
  vn_65["v65 · registers:0x98 · 8 bytes"]
  vn_67["v67 · 0x1 · 4 bytes"]
  vn_68["v68 · registers:0xb8 · 8 bytes"]
  vn_70["v70 · registers:0x98 · 8 bytes · uVar2"]
  vn_73["v73 · registers:0xa8 · 4 bytes · iVar4"]
  vn_76["v76 · registers:0xd8 · 1 bytes"]
  vn_78["v78 · 0x0 · 4 bytes"]
  vn_79["v79 · program:0x8809 · 1 bytes"]
  vn_83["v83 · const:native_object_1 · 8 bytes"]
  vn_86["v86 · registers:0xe0 · 8 bytes"]
  vn_89["v89 · const:native_object_1 · 8 bytes"]
  vn_92["v92 · registers:0xe0 · 8 bytes"]
  vn_95["v95 · const:native_object_1 · 8 bytes"]
  vn_98["v98 · registers:0x0 · 1 bytes"]
  vn_99["v99 · 0x1 · 1 bytes"]
  vn_100["v100 · 0x0 · 8 bytes"]
  vn_101["v101 · registers:0xa0 · 8 bytes · uVar6"]
  vn_106["v106 · const:native_object_1 · 8 bytes"]
  vn_108["v108 · 0x0 · 8 bytes"]
  vn_109["v109 · registers:0xe0 · 8 bytes"]
  vn_112["v112 · const:native_object_1 · 8 bytes"]
  vn_114["v114 · 0x0 · 8 bytes"]
  vn_115["v115 · registers:0xe0 · 8 bytes"]
  vn_118["v118 · const:native_object_1 · 8 bytes"]
  vn_120["v120 · 0x0 · 8 bytes"]
  vn_121["v121 · registers:0x0 · 1 bytes"]
  vn_122["v122 · 0x0 · 1 bytes"]
  vn_123["v123 · 0x0 · 8 bytes"]
  vn_126["v126 · registers:0x10 · 8 bytes · numerator_hi"]
  vn_127["v127 · registers:0x18 · 8 bytes · numerator_lo"]
  vn_128["v128 · registers:0x20 · 8 bytes · divisor"]
  vn_129["v129 · registers:0x28 · 8 bytes · out"]
  vn_130["v130 · registers:0x80 · 8 bytes · numerator_hi"]
  vn_133["v133 · registers:0x88 · 8 bytes · numerator_lo"]
  vn_136["v136 · registers:0x90 · 8 bytes · uVar1"]
  vn_139["v139 · registers:0x98 · 8 bytes · uVar2"]
  vn_142["v142 · registers:0xa0 · 8 bytes · uVar6"]
  vn_145["v145 · registers:0xa0 · 8 bytes · uVar3"]
  vn_148["v148 · registers:0xa8 · 4 bytes · iVar4"]
  vn_186["v186 · 0xffffffff · 4 bytes"]
  vn_189["v189 · 0x0 · 8 bytes"]
  vn_190["v190 · 0x0 · 8 bytes"]
  vn_191["v191 · unique_1 · 8 bytes"]
  vn_192["v192 · 0x8 · 8 bytes"]
  vn_194["v194 · 0x10 · 8 bytes"]
  vn_196["v196 · 0x0 · 8 bytes"]
  vn_197["v197 · unique_2 · 8 bytes"]
  vn_198["v198 · 0x8 · 8 bytes"]
  vn_200["v200 · 0x10 · 8 bytes"]
  vn_202["v202 · unique_3 · 8 bytes · uVar3"]
  vn_203["v203 · unique_4 · 8 bytes · uVar3"]
  vn_204["v204 · unique_5 · 8 bytes"]
  op_0{"op 0 · == · 0x0000000000008800 · block 0"}
  vn_128 -->|"in 0"| op_0
  vn_2 -->|"in 1"| op_0
  op_0 -->|out| vn_0
  op_1{"op 1 · goto · 0x0000000000008801 · block 0"}
  vn_3 -->|"in 0"| op_1
  vn_0 -->|"in 1"| op_1
  op_4{"op 4 · copy · 0x0000000000008804 · block 1"}
  vn_10 -->|"in 0"| op_4
  op_4 -->|out| vn_9
  op_5{"op 5 · copy · 0x0000000000008805 · block 1"}
  vn_12 -->|"in 0"| op_5
  op_5 -->|out| vn_11
  op_6{"op 6 · copy · 0x0000000000008806 · block 1"}
  vn_14 -->|"in 0"| op_6
  op_6 -->|out| vn_13
  op_7{"op 7 · copy · 0x0000000000008807 · block 1"}
  vn_16 -->|"in 0"| op_7
  op_7 -->|out| vn_15
  op_8{"op 8 · goto · 0x0000000000008808 · block 1"}
  vn_17 -->|"in 0"| op_8
  op_9{"op 9 · &gt;&gt; · 0x0000000000008809 · block 2"}
  vn_130 -->|"in 0"| op_9
  vn_20 -->|"in 1"| op_9
  op_9 -->|out| vn_18
  op_10{"op 10 · &gt;&gt; · 0x000000000000880a · block 2"}
  vn_133 -->|"in 0"| op_10
  vn_23 -->|"in 1"| op_10
  op_10 -->|out| vn_21
  op_11{"op 11 · &lt;&lt; · 0x000000000000880b · block 2"}
  vn_130 -->|"in 0"| op_11
  vn_26 -->|"in 1"| op_11
  op_11 -->|out| vn_24
  op_12{"op 12 · | · 0x000000000000880c · block 2"}
  vn_24 -->|"in 0"| op_12
  vn_21 -->|"in 1"| op_12
  op_12 -->|out| vn_27
  op_13{"op 13 · &lt;&lt; · 0x000000000000880d · block 2"}
  vn_133 -->|"in 0"| op_13
  vn_32 -->|"in 1"| op_13
  op_13 -->|out| vn_30
  op_15{"op 15 · &lt;&lt; · 0x000000000000880f · block 2"}
  vn_145 -->|"in 0"| op_15
  vn_38 -->|"in 1"| op_15
  op_15 -->|out| vn_36
  op_16{"op 16 · | · 0x0000000000008810 · block 2"}
  vn_36 -->|"in 0"| op_16
  vn_18 -->|"in 1"| op_16
  op_16 -->|out| vn_39
  op_17{"op 17 · &lt; · 0x0000000000008811 · block 2"}
  vn_204 -->|"in 0"| op_17
  vn_189 -->|"in 1"| op_17
  op_17 -->|out| vn_42
  op_18{"op 18 · &lt;= · 0x0000000000008812 · block 2"}
  vn_128 -->|"in 0"| op_18
  vn_39 -->|"in 1"| op_18
  op_18 -->|out| vn_45
  op_19{"op 19 · || · 0x0000000000008813 · block 2"}
  vn_42 -->|"in 0"| op_19
  vn_45 -->|"in 1"| op_19
  op_19 -->|out| vn_48
  op_21{"op 21 · goto · 0x0000000000008815 · block 2"}
  vn_53 -->|"in 0"| op_21
  vn_48 -->|"in 1"| op_21
  op_23{"op 23 · &gt;&gt; · 0x0000000000008818 · block 4"}
  vn_139 -->|"in 0"| op_23
  vn_58 -->|"in 1"| op_23
  op_23 -->|out| vn_56
  op_24{"op 24 · &lt;&lt; · 0x0000000000008819 · block 4"}
  vn_136 -->|"in 0"| op_24
  vn_61 -->|"in 1"| op_24
  op_24 -->|out| vn_59
  op_25{"op 25 · | · 0x000000000000881a · block 4"}
  vn_59 -->|"in 0"| op_25
  vn_56 -->|"in 1"| op_25
  op_25 -->|out| vn_62
  op_26{"op 26 · &lt;&lt; · 0x000000000000881b · block 4"}
  vn_139 -->|"in 0"| op_26
  vn_67 -->|"in 1"| op_26
  op_26 -->|out| vn_65
  op_27{"op 27 · ZEXT · 0x000000000000881c · block 4"}
  vn_48 -->|"in 0"| op_27
  op_27 -->|out| vn_68
  op_28{"op 28 · | · 0x000000000000881d · block 4"}
  vn_65 -->|"in 0"| op_28
  vn_68 -->|"in 1"| op_28
  op_28 -->|out| vn_70
  op_29{"op 29 · + · 0x000000000000881e · block 4"}
  vn_148 -->|"in 0"| op_29
  vn_186 -->|"in 1"| op_29
  op_29 -->|out| vn_73
  op_30{"op 30 · != · 0x000000000000881f · block 4"}
  vn_73 -->|"in 0"| op_30
  vn_78 -->|"in 1"| op_30
  op_30 -->|out| vn_76
  op_31{"op 31 · goto · 0x0000000000008820 · block 4"}
  vn_79 -->|"in 0"| op_31
  vn_76 -->|"in 1"| op_31
  op_33{"op 33 · store · 0x0000000000008822 · block 5"}
  vn_83 -->|"in 0"| op_33
  vn_191 -->|"in 1"| op_33
  vn_62 -->|"in 2"| op_33
  op_35{"op 35 · store · 0x0000000000008824 · block 5"}
  vn_89 -->|"in 0"| op_35
  vn_86 -->|"in 1"| op_35
  vn_70 -->|"in 2"| op_35
  op_37{"op 37 · store · 0x0000000000008826 · block 5"}
  vn_95 -->|"in 0"| op_37
  vn_92 -->|"in 1"| op_37
  vn_142 -->|"in 2"| op_37
  op_38{"op 38 · copy · 0x0000000000008827 · block 5"}
  vn_99 -->|"in 0"| op_38
  op_38 -->|out| vn_98
  op_39{"op 39 · return · 0x0000000000008828 · block 5"}
  vn_100 -->|"in 0"| op_39
  vn_98 -->|"in 1"| op_39
  op_40{"op 40 · - · 0x0000000000008817 · block 3"}
  vn_39 -->|"in 0"| op_40
  vn_128 -->|"in 1"| op_40
  op_40 -->|out| vn_101
  op_42{"op 42 · store · 0x000000000000882a · block 6"}
  vn_106 -->|"in 0"| op_42
  vn_197 -->|"in 1"| op_42
  vn_108 -->|"in 2"| op_42
  op_44{"op 44 · store · 0x000000000000882c · block 6"}
  vn_112 -->|"in 0"| op_44
  vn_109 -->|"in 1"| op_44
  vn_114 -->|"in 2"| op_44
  op_46{"op 46 · store · 0x000000000000882e · block 6"}
  vn_118 -->|"in 0"| op_46
  vn_115 -->|"in 1"| op_46
  vn_120 -->|"in 2"| op_46
  op_47{"op 47 · copy · 0x000000000000882f · block 6"}
  vn_122 -->|"in 0"| op_47
  op_47 -->|out| vn_121
  op_48{"op 48 · return · 0x0000000000008830 · block 6"}
  vn_123 -->|"in 0"| op_48
  vn_121 -->|"in 1"| op_48
  op_49{"op 49 · MULTIEQUAL · 0x0000000000008809 · block 2"}
  vn_126 -->|"in 0 from block 1 / out 0 / in 0"| op_49
  vn_27 -->|"in 1 from block 4 / out 1 / in 1"| op_49
  op_49 -->|out| vn_130
  op_50{"op 50 · MULTIEQUAL · 0x0000000000008809 · block 2"}
  vn_127 -->|"in 0 from block 1 / out 0 / in 0"| op_50
  vn_30 -->|"in 1 from block 4 / out 1 / in 1"| op_50
  op_50 -->|out| vn_133
  op_51{"op 51 · MULTIEQUAL · 0x0000000000008809 · block 2"}
  vn_9 -->|"in 0 from block 1 / out 0 / in 0"| op_51
  vn_62 -->|"in 1 from block 4 / out 1 / in 1"| op_51
  op_51 -->|out| vn_136
  op_52{"op 52 · MULTIEQUAL · 0x0000000000008809 · block 2"}
  vn_11 -->|"in 0 from block 1 / out 0 / in 0"| op_52
  vn_70 -->|"in 1 from block 4 / out 1 / in 1"| op_52
  op_52 -->|out| vn_139
  op_53{"op 53 · MULTIEQUAL · 0x0000000000008818 · block 4"}
  vn_101 -->|"in 0 from block 3 / out 0 / in 0"| op_53
  vn_39 -->|"in 1 from block 2 / out 0 / in 1"| op_53
  op_53 -->|out| vn_142
  op_54{"op 54 · MULTIEQUAL · 0x0000000000008809 · block 2"}
  vn_202 -->|"in 0 from block 1 / out 0 / in 0"| op_54
  vn_203 -->|"in 1 from block 4 / out 1 / in 1"| op_54
  op_54 -->|out| vn_145
  op_55{"op 55 · MULTIEQUAL · 0x0000000000008809 · block 2"}
  vn_15 -->|"in 0 from block 1 / out 0 / in 0"| op_55
  vn_73 -->|"in 1 from block 4 / out 1 / in 1"| op_55
  op_55 -->|out| vn_148
  op_65{"op 65 · -&gt; · 0x0000000000008822 · block 5"}
  vn_129 -->|"in 0"| op_65
  vn_190 -->|"in 1"| op_65
  op_65 -->|out| vn_191
  op_66{"op 66 · -&gt; · 0x0000000000008823 · block 5"}
  vn_129 -->|"in 0"| op_66
  vn_192 -->|"in 1"| op_66
  op_66 -->|out| vn_86
  op_67{"op 67 · -&gt; · 0x0000000000008825 · block 5"}
  vn_129 -->|"in 0"| op_67
  vn_194 -->|"in 1"| op_67
  op_67 -->|out| vn_92
  op_68{"op 68 · -&gt; · 0x000000000000882a · block 6"}
  vn_129 -->|"in 0"| op_68
  vn_196 -->|"in 1"| op_68
  op_68 -->|out| vn_197
  op_69{"op 69 · -&gt; · 0x000000000000882b · block 6"}
  vn_129 -->|"in 0"| op_69
  vn_198 -->|"in 1"| op_69
  op_69 -->|out| vn_109
  op_70{"op 70 · -&gt; · 0x000000000000882d · block 6"}
  vn_129 -->|"in 0"| op_70
  vn_200 -->|"in 1"| op_70
  op_70 -->|out| vn_115
  op_71{"op 71 · copy · 0x0000000000008808 · block 1"}
  vn_13 -->|"in 0"| op_71
  op_71 -->|out| vn_202
  op_72{"op 72 · copy · 0x0000000000008820 · block 4"}
  vn_142 -->|"in 0"| op_72
  op_72 -->|out| vn_203
  op_73{"op 73 · (cast) · 0x0000000000008811 · block 2"}
  vn_145 -->|"in 0"| op_73
  op_73 -->|out| vn_204
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_2 varnode
  class vn_3 varnode
  class vn_9 varnode
  class vn_10 varnode
  class vn_11 varnode
  class vn_12 varnode
  class vn_13 varnode
  class vn_14 varnode
  class vn_15 varnode
  class vn_16 varnode
  class vn_17 varnode
  class vn_18 varnode
  class vn_20 varnode
  class vn_21 varnode
  class vn_23 varnode
  class vn_24 varnode
  class vn_26 varnode
  class vn_27 varnode
  class vn_30 varnode
  class vn_32 varnode
  class vn_36 varnode
  class vn_38 varnode
  class vn_39 varnode
  class vn_42 varnode
  class vn_45 varnode
  class vn_48 varnode
  class vn_53 varnode
  class vn_56 varnode
  class vn_58 varnode
  class vn_59 varnode
  class vn_61 varnode
  class vn_62 varnode
  class vn_65 varnode
  class vn_67 varnode
  class vn_68 varnode
  class vn_70 varnode
  class vn_73 varnode
  class vn_76 varnode
  class vn_78 varnode
  class vn_79 varnode
  class vn_83 varnode
  class vn_86 varnode
  class vn_89 varnode
  class vn_92 varnode
  class vn_95 varnode
  class vn_98 varnode
  class vn_99 varnode
  class vn_100 varnode
  class vn_101 varnode
  class vn_106 varnode
  class vn_108 varnode
  class vn_109 varnode
  class vn_112 varnode
  class vn_114 varnode
  class vn_115 varnode
  class vn_118 varnode
  class vn_120 varnode
  class vn_121 varnode
  class vn_122 varnode
  class vn_123 varnode
  class vn_126 varnode
  class vn_127 varnode
  class vn_128 varnode
  class vn_129 varnode
  class vn_130 varnode
  class vn_133 varnode
  class vn_136 varnode
  class vn_139 varnode
  class vn_142 varnode
  class vn_145 varnode
  class vn_148 varnode
  class vn_186 varnode
  class vn_189 varnode
  class vn_190 varnode
  class vn_191 varnode
  class vn_192 varnode
  class vn_194 varnode
  class vn_196 varnode
  class vn_197 varnode
  class vn_198 varnode
  class vn_200 varnode
  class vn_202 varnode
  class vn_203 varnode
  class vn_204 varnode
  class op_0 operation
  class op_1 operation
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
  class op_15 operation
  class op_16 operation
  class op_17 operation
  class op_18 operation
  class op_19 operation
  class op_21 operation
  class op_23 operation
  class op_24 operation
  class op_25 operation
  class op_26 operation
  class op_27 operation
  class op_28 operation
  class op_29 operation
  class op_30 operation
  class op_31 operation
  class op_33 operation
  class op_35 operation
  class op_37 operation
  class op_38 operation
  class op_39 operation
  class op_40 operation
  class op_42 operation
  class op_44 operation
  class op_46 operation
  class op_47 operation
  class op_48 operation
  class op_49 operation
  class op_50 operation
  class op_51 operation
  class op_52 operation
  class op_53 operation
  class op_54 operation
  class op_55 operation
  class op_65 operation
  class op_66 operation
  class op_67 operation
  class op_68 operation
  class op_69 operation
  class op_70 operation
  class op_71 operation
  class op_72 operation
  class op_73 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
