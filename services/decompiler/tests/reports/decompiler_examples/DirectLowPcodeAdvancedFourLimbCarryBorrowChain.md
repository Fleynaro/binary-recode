# DirectLowPcodeAdvancedFourLimbCarryBorrowChain

## Overview

> Four-limb unsigned addition or subtraction carries one boundary flag per limb.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000008600` |
| Function interval (end exclusive) | `[0x0000000000008600, 0x0000000000008623)` |
| Input size | 35 P-Code operations |
| Input operations / provider records | 35 / 35 |
| Native SSA operations / varnodes | 39 / 54 |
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
- **Entry:** `0x0000000000008600`
- **Function end (exclusive):** `0x0000000000008623`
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
| Full prototype | uint64_t generic_lowpcode_cc (uint64_t * a @ registers:0x0000000000000010:8, uint64_t * b @ registers:0x0000000000000018:8, uint64_t * out @ registers:0x0000000000000020:8, uint8_t incoming @ registers:0x0000000000000028:1, uint8_t subtract @ registers:0x0000000000000030:1) → registers:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| a | uint64_t * | `registers:0x0000000000000010:8` |
| b | uint64_t * | `registers:0x0000000000000018:8` |
| out | uint64_t * | `registers:0x0000000000000020:8` |
| incoming | uint8_t | `registers:0x0000000000000028:1` |
| subtract | uint8_t | `registers:0x0000000000000030:1` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |
| uint64_t * | 8 bytes | pointer | false | Element type: uint64_t |
| uint8_t | 1 bytes | unsigned integer | false | _no additional definition_ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 35 instructions and 35 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000008600`

```text
registers_0x88:1 = INT_AND(registers_0x28:1, 0x1:1)
```

#### Source address `0x0000000000008601`

```text
registers_0x80:4 = COPY(0x0:4)
```

#### Source address `0x0000000000008602`

```text
BRANCH(loc_0x8603)
```

#### Source address `0x0000000000008603`

```text
registers_0x90:1 = INT_LESS(registers_0x80:4, 0x4:4)
```

#### Source address `0x0000000000008604`

```text
CBRANCH(loc_0x8606, registers_0x90:1)
```

#### Source address `0x0000000000008605`

```text
BRANCH(loc_0x8620)
```

#### Source address `0x0000000000008606`

```text
registers_0xe8:8 = INT_ZEXT(registers_0x80:4)
```

#### Source address `0x0000000000008607`

```text
registers_0xe8:8 = INT_LEFT(registers_0xe8:8, 0x3:4)
```

#### Source address `0x0000000000008608`

```text
registers_0x98:8 = INT_ADD(registers_0x10:8, registers_0xe8:8)
```

#### Source address `0x0000000000008609`

```text
registers_0xa0:8 = INT_ADD(registers_0x18:8, registers_0xe8:8)
```

#### Source address `0x000000000000860a`

```text
registers_0xa8:8 = INT_ADD(registers_0x20:8, registers_0xe8:8)
```

#### Source address `0x000000000000860b`

```text
registers_0xb0:8 = LOAD<data>(registers_0x98:8)
```

#### Source address `0x000000000000860c`

```text
registers_0xb8:8 = LOAD<data>(registers_0xa0:8)
```

#### Source address `0x000000000000860d`

```text
registers_0x90:1 = INT_NOTEQUAL(registers_0x30:1, 0x0:1)
```

#### Source address `0x000000000000860e`

```text
CBRANCH(loc_0x8617, registers_0x90:1)
```

#### Source address `0x000000000000860f`

```text
registers_0xe0:8 = INT_ZEXT(registers_0x88:1)
```

#### Source address `0x0000000000008610`

```text
registers_0xc0:8 = INT_ADD(registers_0xb0:8, registers_0xb8:8)
```

#### Source address `0x0000000000008611`

```text
registers_0xd0:1 = INT_CARRY(registers_0xb0:8, registers_0xb8:8)
```

#### Source address `0x0000000000008612`

```text
registers_0xc8:8 = INT_ADD(registers_0xc0:8, registers_0xe0:8)
```

#### Source address `0x0000000000008613`

```text
registers_0xd8:1 = INT_CARRY(registers_0xc0:8, registers_0xe0:8)
```

#### Source address `0x0000000000008614`

```text
registers_0x88:1 = BOOL_OR(registers_0xd0:1, registers_0xd8:1)
```

#### Source address `0x0000000000008615`

```text
STORE<data>(registers_0xa8:8, registers_0xc8:8)
```

#### Source address `0x0000000000008616`

```text
BRANCH(loc_0x861e)
```

#### Source address `0x0000000000008617`

```text
registers_0xe0:8 = INT_ZEXT(registers_0x88:1)
```

#### Source address `0x0000000000008618`

```text
registers_0xc0:8 = INT_SUB(registers_0xb0:8, registers_0xb8:8)
```

#### Source address `0x0000000000008619`

```text
registers_0xd0:1 = INT_LESS(registers_0xb0:8, registers_0xb8:8)
```

#### Source address `0x000000000000861a`

```text
registers_0xc8:8 = INT_SUB(registers_0xc0:8, registers_0xe0:8)
```

#### Source address `0x000000000000861b`

```text
registers_0xd8:1 = INT_LESS(registers_0xc0:8, registers_0xe0:8)
```

#### Source address `0x000000000000861c`

```text
registers_0x88:1 = BOOL_OR(registers_0xd0:1, registers_0xd8:1)
```

#### Source address `0x000000000000861d`

```text
STORE<data>(registers_0xa8:8, registers_0xc8:8)
```

#### Source address `0x000000000000861e`

```text
registers_0x80:4 = INT_ADD(registers_0x80:4, 0x1:4)
```

#### Source address `0x000000000000861f`

```text
BRANCH(loc_0x8603)
```

#### Source address `0x0000000000008620`

```text
registers_0xf0:8 = INT_ZEXT(registers_0x88:1)
```

#### Source address `0x0000000000008621`

```text
registers_0x0:8 = COPY(registers_0xf0:8)
```

#### Source address `0x0000000000008622`

```text
RETURN(0x0:8)
```

</details>

## Decompiled C

```c

uint64_t generic_lowpcode_cc
arithmetic_256(uint64_t * a,uint64_t * b,uint64_t * out,uint8_t incoming,uint8_t subtract)

{
  uint4 uVar1;
  bool bVar2;
  uint8 uVar3;
  uint8 uVar4;
  uint8 uVar5;

  bVar2 = (bool)(incoming & 1);
  for (uVar1 = 0; uVar1 < 4; uVar1 = uVar1 + 1) {
    uVar3 = a[uVar1];
    uVar4 = b[uVar1];
    if (subtract == 0) {
      uVar5 = (uint8)bVar2;
      bVar2 = CARRY8(uVar3,uVar4) || CARRY8(uVar3 + uVar4,uVar5);
      out[uVar1] = uVar3 + uVar4 + uVar5;
    }
    else {
      uVar5 = (uint8)bVar2;
      bVar2 = uVar3 < uVar4 || uVar3 - uVar4 < uVar5;
      out[uVar1] = (uVar3 - uVar4) - uVar5;
    }
  }
  return (uint8)bVar2;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_0["v0 · registers:0x88 · 1 bytes · bVar2"]
  vn_2["v2 · 0x1 · 1 bytes"]
  vn_3["v3 · registers:0x80 · 4 bytes · uVar1"]
  vn_4["v4 · 0x0 · 4 bytes"]
  vn_5["v5 · program:0x8603 · 1 bytes"]
  vn_6["v6 · registers:0x90 · 1 bytes"]
  vn_8["v8 · 0x4 · 4 bytes"]
  vn_9["v9 · program:0x8606 · 1 bytes"]
  vn_12["v12 · registers:0xf0 · 8 bytes"]
  vn_14["v14 · registers:0x0 · 8 bytes"]
  vn_16["v16 · 0x0 · 8 bytes"]
  vn_22["v22 · registers:0x98 · 8 bytes"]
  vn_25["v25 · registers:0xa0 · 8 bytes"]
  vn_28["v28 · registers:0xa8 · 8 bytes"]
  vn_31["v31 · registers:0xb0 · 8 bytes · uVar3"]
  vn_32["v32 · const:native_object_1 · 8 bytes"]
  vn_34["v34 · registers:0xb8 · 8 bytes · uVar4"]
  vn_35["v35 · const:native_object_1 · 8 bytes"]
  vn_37["v37 · registers:0x90 · 1 bytes"]
  vn_39["v39 · 0x0 · 1 bytes"]
  vn_40["v40 · program:0x8617 · 1 bytes"]
  vn_42["v42 · registers:0xe0 · 8 bytes · uVar5"]
  vn_44["v44 · registers:0xc0 · 8 bytes"]
  vn_47["v47 · registers:0xd0 · 1 bytes"]
  vn_50["v50 · registers:0xc8 · 8 bytes"]
  vn_53["v53 · registers:0xd8 · 1 bytes"]
  vn_56["v56 · registers:0x88 · 1 bytes · bVar2"]
  vn_59["v59 · const:native_object_1 · 8 bytes"]
  vn_62["v62 · program:0x861e · 1 bytes"]
  vn_63["v63 · registers:0x80 · 4 bytes · uVar1"]
  vn_65["v65 · 0x1 · 4 bytes"]
  vn_66["v66 · program:0x8603 · 1 bytes"]
  vn_67["v67 · registers:0xe0 · 8 bytes · uVar5"]
  vn_69["v69 · registers:0xc0 · 8 bytes"]
  vn_72["v72 · registers:0xd0 · 1 bytes"]
  vn_75["v75 · registers:0xc8 · 8 bytes"]
  vn_78["v78 · registers:0xd8 · 1 bytes"]
  vn_81["v81 · registers:0x88 · 1 bytes · bVar2"]
  vn_84["v84 · const:native_object_1 · 8 bytes"]
  vn_88["v88 · registers:0x10 · 8 bytes · a"]
  vn_89["v89 · registers:0x18 · 8 bytes · b"]
  vn_90["v90 · registers:0x20 · 8 bytes · out"]
  vn_91["v91 · registers:0x28 · 1 bytes · incoming"]
  vn_92["v92 · registers:0x30 · 1 bytes · subtract"]
  vn_93["v93 · registers:0x80 · 4 bytes · uVar1"]
  vn_96["v96 · registers:0x88 · 1 bytes · bVar2"]
  vn_99["v99 · registers:0x88 · 1 bytes · bVar2"]
  vn_175["v175 · 0x8 · 8 bytes"]
  vn_177["v177 · 0x8 · 8 bytes"]
  vn_179["v179 · 0x8 · 8 bytes"]
  vn_181["v181 · registers:0xe8 · 8 bytes"]
  vn_182["v182 · registers:0xe8 · 8 bytes"]
  vn_183["v183 · registers:0xe8 · 8 bytes"]
  vn_184["v184 · unique_1 · 1 bytes"]
  op_0{"op 0 · &amp; · 0x0000000000008600 · block 0"}
  vn_91 -->|"in 0"| op_0
  vn_2 -->|"in 1"| op_0
  op_0 -->|out| vn_184
  op_1{"op 1 · copy · 0x0000000000008601 · block 0"}
  vn_4 -->|"in 0"| op_1
  op_1 -->|out| vn_3
  op_2{"op 2 · goto · 0x0000000000008602 · block 0"}
  vn_5 -->|"in 0"| op_2
  op_3{"op 3 · &lt; · 0x0000000000008603 · block 1"}
  vn_93 -->|"in 0"| op_3
  vn_8 -->|"in 1"| op_3
  op_3 -->|out| vn_6
  op_4{"op 4 · goto · 0x0000000000008604 · block 1"}
  vn_9 -->|"in 0"| op_4
  vn_6 -->|"in 1"| op_4
  op_6{"op 6 · ZEXT · 0x0000000000008620 · block 6"}
  vn_99 -->|"in 0"| op_6
  op_6 -->|out| vn_12
  op_7{"op 7 · copy · 0x0000000000008621 · block 6"}
  vn_12 -->|"in 0"| op_7
  op_7 -->|out| vn_14
  op_8{"op 8 · return · 0x0000000000008622 · block 6"}
  vn_16 -->|"in 0"| op_8
  vn_14 -->|"in 1"| op_8
  op_14{"op 14 · load · 0x000000000000860b · block 2"}
  vn_32 -->|"in 0"| op_14
  vn_22 -->|"in 1"| op_14
  op_14 -->|out| vn_31
  op_15{"op 15 · load · 0x000000000000860c · block 2"}
  vn_35 -->|"in 0"| op_15
  vn_25 -->|"in 1"| op_15
  op_15 -->|out| vn_34
  op_16{"op 16 · == · 0x000000000000860d · block 2"}
  vn_92 -->|"in 0"| op_16
  vn_39 -->|"in 1"| op_16
  op_16 -->|out| vn_37
  op_17{"op 17 · goto · 0x000000000000860e · block 2"}
  vn_40 -->|"in 0"| op_17
  vn_37 -->|"in 1"| op_17
  op_18{"op 18 · ZEXT · 0x000000000000860f · block 4"}
  vn_99 -->|"in 0"| op_18
  op_18 -->|out| vn_42
  op_19{"op 19 · + · 0x0000000000008610 · block 4"}
  vn_31 -->|"in 0"| op_19
  vn_34 -->|"in 1"| op_19
  op_19 -->|out| vn_44
  op_20{"op 20 · CARRY · 0x0000000000008611 · block 4"}
  vn_31 -->|"in 0"| op_20
  vn_34 -->|"in 1"| op_20
  op_20 -->|out| vn_47
  op_21{"op 21 · + · 0x0000000000008612 · block 4"}
  vn_44 -->|"in 0"| op_21
  vn_42 -->|"in 1"| op_21
  op_21 -->|out| vn_50
  op_22{"op 22 · CARRY · 0x0000000000008613 · block 4"}
  vn_44 -->|"in 0"| op_22
  vn_42 -->|"in 1"| op_22
  op_22 -->|out| vn_53
  op_23{"op 23 · || · 0x0000000000008614 · block 4"}
  vn_47 -->|"in 0"| op_23
  vn_53 -->|"in 1"| op_23
  op_23 -->|out| vn_56
  op_24{"op 24 · store · 0x0000000000008615 · block 4"}
  vn_59 -->|"in 0"| op_24
  vn_28 -->|"in 1"| op_24
  vn_50 -->|"in 2"| op_24
  op_25{"op 25 · goto · 0x0000000000008616 · block 4"}
  vn_62 -->|"in 0"| op_25
  op_26{"op 26 · + · 0x000000000000861e · block 5"}
  vn_93 -->|"in 0"| op_26
  vn_65 -->|"in 1"| op_26
  op_26 -->|out| vn_63
  op_27{"op 27 · goto · 0x000000000000861f · block 5"}
  vn_66 -->|"in 0"| op_27
  op_28{"op 28 · ZEXT · 0x0000000000008617 · block 3"}
  vn_99 -->|"in 0"| op_28
  op_28 -->|out| vn_67
  op_29{"op 29 · - · 0x0000000000008618 · block 3"}
  vn_31 -->|"in 0"| op_29
  vn_34 -->|"in 1"| op_29
  op_29 -->|out| vn_69
  op_30{"op 30 · &lt; · 0x0000000000008619 · block 3"}
  vn_31 -->|"in 0"| op_30
  vn_34 -->|"in 1"| op_30
  op_30 -->|out| vn_72
  op_31{"op 31 · - · 0x000000000000861a · block 3"}
  vn_69 -->|"in 0"| op_31
  vn_67 -->|"in 1"| op_31
  op_31 -->|out| vn_75
  op_32{"op 32 · &lt; · 0x000000000000861b · block 3"}
  vn_69 -->|"in 0"| op_32
  vn_67 -->|"in 1"| op_32
  op_32 -->|out| vn_78
  op_33{"op 33 · || · 0x000000000000861c · block 3"}
  vn_72 -->|"in 0"| op_33
  vn_78 -->|"in 1"| op_33
  op_33 -->|out| vn_81
  op_34{"op 34 · store · 0x000000000000861d · block 3"}
  vn_84 -->|"in 0"| op_34
  vn_28 -->|"in 1"| op_34
  vn_75 -->|"in 2"| op_34
  op_35{"op 35 · MULTIEQUAL · 0x0000000000008603 · block 1"}
  vn_3 -->|"in 0 from block 0 / out 0 / in 0"| op_35
  vn_63 -->|"in 1 from block 5 / out 0 / in 1"| op_35
  op_35 -->|out| vn_93
  op_36{"op 36 · MULTIEQUAL · 0x000000000000861e · block 5"}
  vn_56 -->|"in 0 from block 4 / out 0 / in 0"| op_36
  vn_81 -->|"in 1 from block 3 / out 0 / in 1"| op_36
  op_36 -->|out| vn_96
  op_37{"op 37 · MULTIEQUAL · 0x0000000000008603 · block 1"}
  vn_0 -->|"in 0 from block 0 / out 0 / in 0"| op_37
  vn_96 -->|"in 1 from block 5 / out 0 / in 1"| op_37
  op_37 -->|out| vn_99
  op_57{"op 57 · + · 0x0000000000008608 · block 2"}
  vn_88 -->|"in 0"| op_57
  vn_181 -->|"in 1"| op_57
  vn_175 -->|"in 2"| op_57
  op_57 -->|out| vn_22
  op_58{"op 58 · + · 0x0000000000008609 · block 2"}
  vn_89 -->|"in 0"| op_58
  vn_182 -->|"in 1"| op_58
  vn_177 -->|"in 2"| op_58
  op_58 -->|out| vn_25
  op_59{"op 59 · + · 0x000000000000860a · block 2"}
  vn_90 -->|"in 0"| op_59
  vn_183 -->|"in 1"| op_59
  vn_179 -->|"in 2"| op_59
  op_59 -->|out| vn_28
  op_60{"op 60 · ZEXT · 0x0000000000008606 · block 2"}
  vn_93 -->|"in 0"| op_60
  op_60 -->|out| vn_181
  op_61{"op 61 · ZEXT · 0x0000000000008606 · block 2"}
  vn_93 -->|"in 0"| op_61
  op_61 -->|out| vn_182
  op_62{"op 62 · ZEXT · 0x0000000000008606 · block 2"}
  vn_93 -->|"in 0"| op_62
  op_62 -->|out| vn_183
  op_63{"op 63 · (cast) · 0x0000000000008600 · block 0"}
  vn_184 -->|"in 0"| op_63
  op_63 -->|out| vn_0
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_2 varnode
  class vn_3 varnode
  class vn_4 varnode
  class vn_5 varnode
  class vn_6 varnode
  class vn_8 varnode
  class vn_9 varnode
  class vn_12 varnode
  class vn_14 varnode
  class vn_16 varnode
  class vn_22 varnode
  class vn_25 varnode
  class vn_28 varnode
  class vn_31 varnode
  class vn_32 varnode
  class vn_34 varnode
  class vn_35 varnode
  class vn_37 varnode
  class vn_39 varnode
  class vn_40 varnode
  class vn_42 varnode
  class vn_44 varnode
  class vn_47 varnode
  class vn_50 varnode
  class vn_53 varnode
  class vn_56 varnode
  class vn_59 varnode
  class vn_62 varnode
  class vn_63 varnode
  class vn_65 varnode
  class vn_66 varnode
  class vn_67 varnode
  class vn_69 varnode
  class vn_72 varnode
  class vn_75 varnode
  class vn_78 varnode
  class vn_81 varnode
  class vn_84 varnode
  class vn_88 varnode
  class vn_89 varnode
  class vn_90 varnode
  class vn_91 varnode
  class vn_92 varnode
  class vn_93 varnode
  class vn_96 varnode
  class vn_99 varnode
  class vn_175 varnode
  class vn_177 varnode
  class vn_179 varnode
  class vn_181 varnode
  class vn_182 varnode
  class vn_183 varnode
  class vn_184 varnode
  class op_0 operation
  class op_1 operation
  class op_2 operation
  class op_3 operation
  class op_4 operation
  class op_6 operation
  class op_7 operation
  class op_8 operation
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
  class op_32 operation
  class op_33 operation
  class op_34 operation
  class op_35 operation
  class op_36 operation
  class op_37 operation
  class op_57 operation
  class op_58 operation
  class op_59 operation
  class op_60 operation
  class op_61 operation
  class op_62 operation
  class op_63 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
