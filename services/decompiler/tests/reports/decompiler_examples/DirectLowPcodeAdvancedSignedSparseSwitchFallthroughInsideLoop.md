# DirectLowPcodeAdvancedSignedSparseSwitchFallthroughInsideLoop

## Overview

> A signed sparse indirect switch shares destinations and exits an enclosing loop.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000009a00` |
| Function interval (end exclusive) | `[0x0000000000009a00, 0x0000000000009a23)` |
| Input size | 35 P-Code operations |
| Input operations / provider records | 35 / 35 |
| Native SSA operations / varnodes | 32 / 45 |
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
- **Entry:** `0x0000000000009a00`
- **Function end (exclusive):** `0x0000000000009a23`
- **Context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| `0x0000000000002100` | switch_targets | _global_ | data | SwitchTargets (64 bytes) | read-only;  |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint32 |
| Calling convention | generic_lowpcode_cc |
| Full prototype | uint32 generic_lowpcode_cc (int8_t * codes @ registers:0x0000000000000010:8, uint64_t count @ registers:0x0000000000000018:8, uint32 seed @ registers:0x0000000000000020:4) → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| codes | int8_t * | `registers:0x0000000000000010:8` |
| count | uint64_t | `registers:0x0000000000000018:8` |
| seed | uint32 | `registers:0x0000000000000020:4` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| int8_t | 1 bytes | signed integer | true | _no additional definition_ |
| int8_t * | 8 bytes | pointer | false | Element type: int8_t |
| uint32 | 4 bytes | unsigned integer | false | _no additional definition_ |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 35 instructions and 35 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000009a00`

```text
registers_0x80:8 = COPY(0x0:8)
```

#### Source address `0x0000000000009a01`

```text
registers_0x88:4 = COPY(registers_0x20:4)
```

#### Source address `0x0000000000009a02`

```text
BRANCH(loc_0x9a03)
```

#### Source address `0x0000000000009a03`

```text
registers_0x90:1 = INT_LESS(registers_0x80:8, registers_0x18:8)
```

#### Source address `0x0000000000009a04`

```text
CBRANCH(loc_0x9a06, registers_0x90:1)
```

#### Source address `0x0000000000009a05`

```text
BRANCH(loc_0x9a21)
```

#### Source address `0x0000000000009a06`

```text
registers_0x98:8 = INT_ADD(registers_0x10:8, registers_0x80:8)
```

#### Source address `0x0000000000009a07`

```text
registers_0xa0:1 = LOAD<data>(registers_0x98:8)
```

#### Source address `0x0000000000009a08`

```text
registers_0xa8:4 = INT_SEXT(registers_0xa0:1)
```

#### Source address `0x0000000000009a09`

```text
registers_0xb0:4 = INT_ADD(registers_0xa8:4, 0x3:4)
```

#### Source address `0x0000000000009a0a`

```text
registers_0xb8:1 = INT_LESS(0x7:4, registers_0xb0:4)
```

#### Source address `0x0000000000009a0b`

```text
CBRANCH(loc_0x9a1c, registers_0xb8:1)
```

#### Source address `0x0000000000009a0c`

```text
registers_0xc0:8 = INT_ZEXT(registers_0xb0:4)
```

#### Source address `0x0000000000009a0d`

```text
registers_0xc8:8 = INT_LEFT(registers_0xc0:8, 0x3:4)
```

#### Source address `0x0000000000009a0e`

```text
registers_0x98:8 = INT_ADD(switch_targets:8, registers_0xc8:8)
```

#### Source address `0x0000000000009a0f`

```text
registers_0xd0:8 = LOAD<data>(registers_0x98:8)
```

#### Source address `0x0000000000009a10`

```text
BRANCHIND(registers_0xd0:8)
```

#### Source address `0x0000000000009a11`

```text
registers_0x88:4 = INT_ADD(registers_0x88:4, 0xa:4)
```

#### Source address `0x0000000000009a12`

```text
BRANCH(loc_0x9a13)
```

#### Source address `0x0000000000009a13`

```text
registers_0x88:4 = INT_XOR(registers_0x88:4, 0x5:4)
```

#### Source address `0x0000000000009a14`

```text
BRANCH(loc_0x9a1d)
```

#### Source address `0x0000000000009a15`

```text
BRANCH(loc_0x9a1f)
```

#### Source address `0x0000000000009a16`

```text
BRANCH(loc_0x9a21)
```

#### Source address `0x0000000000009a17`

```text
registers_0x88:4 = INT_SUB(registers_0x88:4, 0x7:4)
```

#### Source address `0x0000000000009a18`

```text
BRANCH(loc_0x9a19)
```

#### Source address `0x0000000000009a19`

```text
registers_0xd8:4 = SUBPIECE(registers_0x80:8, 0x0:4)
```

#### Source address `0x0000000000009a1a`

```text
registers_0x88:4 = INT_ADD(registers_0x88:4, registers_0xd8:4)
```

#### Source address `0x0000000000009a1b`

```text
BRANCH(loc_0x9a1d)
```

#### Source address `0x0000000000009a1c`

```text
registers_0x88:4 = INT_XOR(registers_0x88:4, 0xff:4)
```

#### Source address `0x0000000000009a1d`

```text
registers_0x88:4 = INT_MULT(registers_0x88:4, 0x3:4)
```

#### Source address `0x0000000000009a1e`

```text
registers_0x88:4 = INT_ADD(registers_0x88:4, 0x1:4)
```

#### Source address `0x0000000000009a1f`

```text
registers_0x80:8 = INT_ADD(registers_0x80:8, 0x1:8)
```

#### Source address `0x0000000000009a20`

```text
BRANCH(loc_0x9a03)
```

#### Source address `0x0000000000009a21`

```text
registers_0x0:4 = COPY(registers_0x88:4)
```

#### Source address `0x0000000000009a22`

```text
RETURN(0x0:8)
```

</details>

## Decompiled C

```c

uint32 generic_lowpcode_cc dispatch_codes(int8_t * codes,uint64_t count,uint32 seed)

{
  uint8 uVar1;
  uint4 uVar2;

  uVar1 = 0;
  do {
    if (count <= uVar1) {
      return seed;
    }
    switch(codes[uVar1]) {
    case 0:
    case 1:
      goto code_p0x00009a1f;
    case 2:
      return seed;
    case 3:
      seed = seed - 7;
    case 4:
      uVar2 = seed + (int4)uVar1;
      break;
    case -3:
    case -2:
      seed = seed + 10;
    case -1:
      uVar2 = seed ^ 5;
      break;
    default:
      uVar2 = seed ^ 0xff;
    }
    seed = uVar2 * 3 + 1;
code_p0x00009a1f:
    uVar1 = uVar1 + 1;
  } while( true );
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_0["v0 · registers:0x80 · 8 bytes · uVar1"]
  vn_1["v1 · 0x0 · 8 bytes"]
  vn_4["v4 · program:0x9a03 · 1 bytes"]
  vn_5["v5 · registers:0x90 · 1 bytes"]
  vn_8["v8 · program:0x9a06 · 1 bytes"]
  vn_11["v11 · registers:0x0 · 4 bytes"]
  vn_13["v13 · 0x0 · 8 bytes"]
  vn_14["v14 · registers:0x98 · 8 bytes"]
  vn_17["v17 · registers:0xa0 · 1 bytes"]
  vn_18["v18 · const:native_object_1 · 8 bytes"]
  vn_42["v42 · registers:0x88 · 4 bytes · uVar2"]
  vn_44["v44 · 0xff · 4 bytes"]
  vn_45["v45 · registers:0x88 · 4 bytes"]
  vn_47["v47 · 0x3 · 4 bytes"]
  vn_48["v48 · registers:0x88 · 4 bytes · seed"]
  vn_50["v50 · 0x1 · 4 bytes"]
  vn_51["v51 · registers:0x80 · 8 bytes · uVar1"]
  vn_53["v53 · 0x1 · 8 bytes"]
  vn_54["v54 · program:0x9a03 · 1 bytes"]
  vn_55["v55 · registers:0xd8 · 4 bytes"]
  vn_57["v57 · 0x0 · 4 bytes"]
  vn_58["v58 · registers:0x88 · 4 bytes · uVar2"]
  vn_61["v61 · program:0x9a1d · 1 bytes"]
  vn_62["v62 · registers:0x88 · 4 bytes · seed"]
  vn_65["v65 · program:0x9a19 · 1 bytes"]
  vn_67["v67 · program:0x9a1f · 1 bytes"]
  vn_68["v68 · registers:0x88 · 4 bytes · uVar2"]
  vn_70["v70 · 0x5 · 4 bytes"]
  vn_71["v71 · program:0x9a1d · 1 bytes"]
  vn_72["v72 · registers:0x88 · 4 bytes · seed"]
  vn_74["v74 · 0xa · 4 bytes"]
  vn_75["v75 · program:0x9a13 · 1 bytes"]
  vn_77["v77 · registers:0x10 · 8 bytes · codes"]
  vn_78["v78 · registers:0x18 · 8 bytes · count"]
  vn_79["v79 · registers:0x20 · 4 bytes · seed"]
  vn_80["v80 · registers:0x80 · 8 bytes · uVar1"]
  vn_83["v83 · registers:0x88 · 4 bytes · uVar2"]
  vn_87["v87 · registers:0x88 · 4 bytes · seed"]
  vn_90["v90 · registers:0x88 · 4 bytes · seed"]
  vn_93["v93 · registers:0x88 · 4 bytes · seed"]
  vn_96["v96 · registers:0x88 · 4 bytes · seed"]
  vn_207["v207 · 0x1 · 8 bytes"]
  vn_208["v208 · registers:0x0 · 4 bytes"]
  vn_209["v209 · 0x0 · 8 bytes"]
  vn_210["v210 · 0x7 · 4 bytes"]
  op_0{"op 0 · copy · 0x0000000000009a00 · block 0"}
  vn_1 -->|"in 0"| op_0
  op_0 -->|out| vn_0
  op_2{"op 2 · goto · 0x0000000000009a02 · block 0"}
  vn_4 -->|"in 0"| op_2
  op_3{"op 3 · &lt;= · 0x0000000000009a03 · block 1"}
  vn_78 -->|"in 0"| op_3
  vn_80 -->|"in 1"| op_3
  op_3 -->|out| vn_5
  op_4{"op 4 · goto · 0x0000000000009a04 · block 1"}
  vn_8 -->|"in 0"| op_4
  vn_5 -->|"in 1"| op_4
  op_6{"op 6 · copy · 0x0000000000009a21 · block 12"}
  vn_96 -->|"in 0"| op_6
  op_6 -->|out| vn_11
  op_7{"op 7 · return · 0x0000000000009a22 · block 12"}
  vn_13 -->|"in 0"| op_7
  vn_11 -->|"in 1"| op_7
  op_8{"op 8 · + · 0x0000000000009a06 · block 2"}
  vn_77 -->|"in 0"| op_8
  vn_80 -->|"in 1"| op_8
  vn_207 -->|"in 2"| op_8
  op_8 -->|out| vn_14
  op_9{"op 9 · load · 0x0000000000009a07 · block 2"}
  vn_18 -->|"in 0"| op_9
  vn_14 -->|"in 1"| op_9
  op_9 -->|out| vn_17
  op_18{"op 18 · switch · 0x0000000000009a10 · block 2"}
  vn_17 -->|"in 0"| op_18
  op_19{"op 19 · ^ · 0x0000000000009a1c · block 3"}
  vn_96 -->|"in 0"| op_19
  vn_44 -->|"in 1"| op_19
  op_19 -->|out| vn_42
  op_20{"op 20 · * · 0x0000000000009a1d · block 10"}
  vn_83 -->|"in 0"| op_20
  vn_47 -->|"in 1"| op_20
  op_20 -->|out| vn_45
  op_21{"op 21 · + · 0x0000000000009a1e · block 10"}
  vn_45 -->|"in 0"| op_21
  vn_50 -->|"in 1"| op_21
  op_21 -->|out| vn_48
  op_22{"op 22 · + · 0x0000000000009a1f · block 11"}
  vn_80 -->|"in 0"| op_22
  vn_53 -->|"in 1"| op_22
  op_22 -->|out| vn_51
  op_23{"op 23 · goto · 0x0000000000009a20 · block 11"}
  vn_54 -->|"in 0"| op_23
  op_24{"op 24 · SUB · 0x0000000000009a19 · block 5"}
  vn_80 -->|"in 0"| op_24
  vn_57 -->|"in 1"| op_24
  op_24 -->|out| vn_55
  op_25{"op 25 · + · 0x0000000000009a1a · block 5"}
  vn_87 -->|"in 0"| op_25
  vn_55 -->|"in 1"| op_25
  op_25 -->|out| vn_58
  op_26{"op 26 · goto · 0x0000000000009a1b · block 5"}
  vn_61 -->|"in 0"| op_26
  op_27{"op 27 · - · 0x0000000000009a17 · block 4"}
  vn_96 -->|"in 0"| op_27
  vn_210 -->|"in 1"| op_27
  op_27 -->|out| vn_62
  op_28{"op 28 · goto · 0x0000000000009a18 · block 4"}
  vn_65 -->|"in 0"| op_28
  op_30{"op 30 · goto · 0x0000000000009a15 · block 7"}
  vn_67 -->|"in 0"| op_30
  op_31{"op 31 · ^ · 0x0000000000009a13 · block 9"}
  vn_90 -->|"in 0"| op_31
  vn_70 -->|"in 1"| op_31
  op_31 -->|out| vn_68
  op_32{"op 32 · goto · 0x0000000000009a14 · block 9"}
  vn_71 -->|"in 0"| op_32
  op_33{"op 33 · + · 0x0000000000009a11 · block 8"}
  vn_96 -->|"in 0"| op_33
  vn_74 -->|"in 1"| op_33
  op_33 -->|out| vn_72
  op_34{"op 34 · goto · 0x0000000000009a12 · block 8"}
  vn_75 -->|"in 0"| op_34
  op_35{"op 35 · MULTIEQUAL · 0x0000000000009a03 · block 1"}
  vn_0 -->|"in 0 from block 0 / out 0 / in 0"| op_35
  vn_51 -->|"in 1 from block 11 / out 0 / in 1"| op_35
  op_35 -->|out| vn_80
  op_36{"op 36 · MULTIEQUAL · 0x0000000000009a1d · block 10"}
  vn_42 -->|"in 0 from block 3 / out 0 / in 0"| op_36
  vn_58 -->|"in 1 from block 5 / out 0 / in 1"| op_36
  vn_68 -->|"in 2 from block 9 / out 0 / in 2"| op_36
  op_36 -->|out| vn_83
  op_37{"op 37 · MULTIEQUAL · 0x0000000000009a19 · block 5"}
  vn_96 -->|"in 0 from block 2 / out 5 / in 0"| op_37
  vn_62 -->|"in 1 from block 4 / out 0 / in 1"| op_37
  op_37 -->|out| vn_87
  op_38{"op 38 · MULTIEQUAL · 0x0000000000009a13 · block 9"}
  vn_96 -->|"in 0 from block 2 / out 1 / in 0"| op_38
  vn_72 -->|"in 1 from block 8 / out 0 / in 1"| op_38
  op_38 -->|out| vn_90
  op_39{"op 39 · MULTIEQUAL · 0x0000000000009a1f · block 11"}
  vn_48 -->|"in 0 from block 10 / out 0 / in 0"| op_39
  vn_96 -->|"in 1 from block 7 / out 0 / in 1"| op_39
  op_39 -->|out| vn_93
  op_40{"op 40 · MULTIEQUAL · 0x0000000000009a03 · block 1"}
  vn_79 -->|"in 0 from block 0 / out 0 / in 0"| op_40
  vn_93 -->|"in 1 from block 11 / out 0 / in 1"| op_40
  op_40 -->|out| vn_96
  op_71{"op 71 · copy · 0x0000000000009a21 · block 6"}
  vn_96 -->|"in 0"| op_71
  op_71 -->|out| vn_208
  op_72{"op 72 · return · 0x0000000000009a22 · block 6"}
  vn_209 -->|"in 0"| op_72
  vn_208 -->|"in 1"| op_72
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_1 varnode
  class vn_4 varnode
  class vn_5 varnode
  class vn_8 varnode
  class vn_11 varnode
  class vn_13 varnode
  class vn_14 varnode
  class vn_17 varnode
  class vn_18 varnode
  class vn_42 varnode
  class vn_44 varnode
  class vn_45 varnode
  class vn_47 varnode
  class vn_48 varnode
  class vn_50 varnode
  class vn_51 varnode
  class vn_53 varnode
  class vn_54 varnode
  class vn_55 varnode
  class vn_57 varnode
  class vn_58 varnode
  class vn_61 varnode
  class vn_62 varnode
  class vn_65 varnode
  class vn_67 varnode
  class vn_68 varnode
  class vn_70 varnode
  class vn_71 varnode
  class vn_72 varnode
  class vn_74 varnode
  class vn_75 varnode
  class vn_77 varnode
  class vn_78 varnode
  class vn_79 varnode
  class vn_80 varnode
  class vn_83 varnode
  class vn_87 varnode
  class vn_90 varnode
  class vn_93 varnode
  class vn_96 varnode
  class vn_207 varnode
  class vn_208 varnode
  class vn_209 varnode
  class vn_210 varnode
  class op_0 operation
  class op_2 operation
  class op_3 operation
  class op_4 operation
  class op_6 operation
  class op_7 operation
  class op_8 operation
  class op_9 operation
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
  class op_30 operation
  class op_31 operation
  class op_32 operation
  class op_33 operation
  class op_34 operation
  class op_35 operation
  class op_36 operation
  class op_37 operation
  class op_38 operation
  class op_39 operation
  class op_40 operation
  class op_71 operation
  class op_72 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
