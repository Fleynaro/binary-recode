# DirectLowPcodeAdvancedOverlapSensitiveMoveWithOrderedChecksum

## Overview

> Overlapping byte copies preserve direction and order-sensitive hash.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000009000` |
| Function interval (end exclusive) | `[0x0000000000009000, 0x0000000000009027)` |
| Input size | 39 P-Code operations |
| Input operations / provider records | 39 / 39 |
| Native SSA operations / varnodes | 43 / 60 |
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
- **Entry:** `0x0000000000009000`
- **Function end (exclusive):** `0x0000000000009027`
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
| Full prototype | uint32 generic_lowpcode_cc (uint8_t * arena @ registers:0x0000000000000010:8, uint64_t dst @ registers:0x0000000000000018:8, uint64_t src @ registers:0x0000000000000020:8, uint64_t count @ registers:0x0000000000000028:8) → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| arena | uint8_t * | `registers:0x0000000000000010:8` |
| dst | uint64_t | `registers:0x0000000000000018:8` |
| src | uint64_t | `registers:0x0000000000000020:8` |
| count | uint64_t | `registers:0x0000000000000028:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| uint32 | 4 bytes | unsigned integer | false | _no additional definition_ |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |
| uint8_t | 1 bytes | unsigned integer | false | _no additional definition_ |
| uint8_t * | 8 bytes | pointer | false | Element type: uint8_t |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 39 instructions and 39 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000009000`

```text
registers_0x80:4 = COPY(0x0:4)
```

#### Source address `0x0000000000009001`

```text
registers_0x90:1 = INT_LESS(registers_0x20:8, registers_0x18:8)
```

#### Source address `0x0000000000009002`

```text
CBRANCH(loc_0x9004, registers_0x90:1)
```

#### Source address `0x0000000000009003`

```text
BRANCH(loc_0x9007)
```

#### Source address `0x0000000000009004`

```text
registers_0x98:8 = INT_SUB(registers_0x18:8, registers_0x20:8)
```

#### Source address `0x0000000000009005`

```text
registers_0x90:1 = INT_LESS(registers_0x98:8, registers_0x28:8)
```

#### Source address `0x0000000000009006`

```text
CBRANCH(loc_0x9017, registers_0x90:1)
```

#### Source address `0x0000000000009007`

```text
registers_0x88:8 = COPY(0x0:8)
```

#### Source address `0x0000000000009008`

```text
BRANCH(loc_0x9009)
```

#### Source address `0x0000000000009009`

```text
registers_0x90:1 = INT_LESS(registers_0x88:8, registers_0x28:8)
```

#### Source address `0x000000000000900a`

```text
CBRANCH(loc_0x900c, registers_0x90:1)
```

#### Source address `0x000000000000900b`

```text
BRANCH(loc_0x9025)
```

#### Source address `0x000000000000900c`

```text
registers_0xa0:8 = INT_ADD(registers_0x20:8, registers_0x88:8)
```

#### Source address `0x000000000000900d`

```text
registers_0xa0:8 = INT_ADD(registers_0x10:8, registers_0xa0:8)
```

#### Source address `0x000000000000900e`

```text
registers_0xa8:1 = LOAD<data>(registers_0xa0:8)
```

#### Source address `0x000000000000900f`

```text
registers_0xa0:8 = INT_ADD(registers_0x18:8, registers_0x88:8)
```

#### Source address `0x0000000000009010`

```text
registers_0xa0:8 = INT_ADD(registers_0x10:8, registers_0xa0:8)
```

#### Source address `0x0000000000009011`

```text
STORE<data>(registers_0xa0:8, registers_0xa8:1)
```

#### Source address `0x0000000000009012`

```text
registers_0xb0:8 = INT_ZEXT(registers_0xa8:1)
```

#### Source address `0x0000000000009013`

```text
registers_0x80:4 = INT_MULT(registers_0x80:4, 0x21:4)
```

#### Source address `0x0000000000009014`

```text
registers_0x80:4 = INT_ADD(registers_0x80:4, registers_0xb0:8)
```

#### Source address `0x0000000000009015`

```text
registers_0x88:8 = INT_ADD(registers_0x88:8, 0x1:8)
```

#### Source address `0x0000000000009016`

```text
BRANCH(loc_0x9009)
```

#### Source address `0x0000000000009017`

```text
registers_0x88:8 = COPY(registers_0x28:8)
```

#### Source address `0x0000000000009018`

```text
registers_0x90:1 = INT_EQUAL(registers_0x88:8, 0x0:8)
```

#### Source address `0x0000000000009019`

```text
CBRANCH(loc_0x9025, registers_0x90:1)
```

#### Source address `0x000000000000901a`

```text
registers_0x88:8 = INT_SUB(registers_0x88:8, 0x1:8)
```

#### Source address `0x000000000000901b`

```text
registers_0xa0:8 = INT_ADD(registers_0x20:8, registers_0x88:8)
```

#### Source address `0x000000000000901c`

```text
registers_0xa0:8 = INT_ADD(registers_0x10:8, registers_0xa0:8)
```

#### Source address `0x000000000000901d`

```text
registers_0xa8:1 = LOAD<data>(registers_0xa0:8)
```

#### Source address `0x000000000000901e`

```text
registers_0xa0:8 = INT_ADD(registers_0x18:8, registers_0x88:8)
```

#### Source address `0x000000000000901f`

```text
registers_0xa0:8 = INT_ADD(registers_0x10:8, registers_0xa0:8)
```

#### Source address `0x0000000000009020`

```text
STORE<data>(registers_0xa0:8, registers_0xa8:1)
```

#### Source address `0x0000000000009021`

```text
registers_0xb0:8 = INT_ZEXT(registers_0xa8:1)
```

#### Source address `0x0000000000009022`

```text
registers_0x80:4 = INT_MULT(registers_0x80:4, 0x21:4)
```

#### Source address `0x0000000000009023`

```text
registers_0x80:4 = INT_ADD(registers_0x80:4, registers_0xb0:8)
```

#### Source address `0x0000000000009024`

```text
BRANCH(loc_0x9018)
```

#### Source address `0x0000000000009025`

```text
registers_0x0:4 = COPY(registers_0x80:4)
```

#### Source address `0x0000000000009026`

```text
RETURN(0x0:8)
```

</details>

## Decompiled C

```c

uint32 generic_lowpcode_cc
overlap_move_hash(uint8_t * arena,uint64_t dst,uint64_t src,uint64_t count)

{
  int4 iVar1;
  uint8 uVar2;
  uint1 uVar3;

  iVar1 = 0;
  if ((src < dst) && (dst - src < count)) {
    while (count != 0) {
      count = count - 1;
      uVar3 = arena[src + count];
      arena[dst + count] = uVar3;
      iVar1 = (int4)(iVar1 * 0x21 + (uint8)uVar3);
    }
  }
  else {
    for (uVar2 = 0; uVar2 < count; uVar2 = uVar2 + 1) {
      uVar3 = arena[src + uVar2];
      arena[dst + uVar2] = uVar3;
      iVar1 = (int4)(iVar1 * 0x21 + (uint8)uVar3);
    }
  }
  return iVar1;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_0["v0 · registers:0x80 · 4 bytes · iVar1"]
  vn_1["v1 · 0x0 · 4 bytes"]
  vn_2["v2 · registers:0x90 · 1 bytes"]
  vn_5["v5 · program:0x9004 · 1 bytes"]
  vn_8["v8 · registers:0x88 · 8 bytes · uVar2"]
  vn_9["v9 · 0x0 · 8 bytes"]
  vn_10["v10 · program:0x9009 · 1 bytes"]
  vn_11["v11 · registers:0x90 · 1 bytes"]
  vn_14["v14 · program:0x900c · 1 bytes"]
  vn_17["v17 · registers:0x0 · 4 bytes"]
  vn_19["v19 · 0x0 · 8 bytes"]
  vn_20["v20 · registers:0xa0 · 8 bytes"]
  vn_23["v23 · registers:0xa0 · 8 bytes"]
  vn_26["v26 · registers:0xa8 · 1 bytes · uVar3"]
  vn_27["v27 · const:native_object_1 · 8 bytes"]
  vn_29["v29 · registers:0xa0 · 8 bytes"]
  vn_32["v32 · registers:0xa0 · 8 bytes"]
  vn_35["v35 · const:native_object_1 · 8 bytes"]
  vn_38["v38 · registers:0xb0 · 8 bytes"]
  vn_40["v40 · registers:0x80 · 4 bytes"]
  vn_42["v42 · 0x21 · 4 bytes"]
  vn_43["v43 · registers:0x80 · 4 bytes · iVar1"]
  vn_46["v46 · registers:0x88 · 8 bytes · uVar2"]
  vn_48["v48 · 0x1 · 8 bytes"]
  vn_49["v49 · program:0x9009 · 1 bytes"]
  vn_50["v50 · registers:0x98 · 8 bytes"]
  vn_53["v53 · registers:0x90 · 1 bytes"]
  vn_56["v56 · program:0x9017 · 1 bytes"]
  vn_60["v60 · registers:0x90 · 1 bytes"]
  vn_62["v62 · 0x0 · 8 bytes"]
  vn_63["v63 · program:0x9025 · 1 bytes"]
  vn_65["v65 · registers:0x88 · 8 bytes · count"]
  vn_68["v68 · registers:0xa0 · 8 bytes"]
  vn_71["v71 · registers:0xa0 · 8 bytes"]
  vn_74["v74 · registers:0xa8 · 1 bytes · uVar3"]
  vn_75["v75 · const:native_object_1 · 8 bytes"]
  vn_77["v77 · registers:0xa0 · 8 bytes"]
  vn_80["v80 · registers:0xa0 · 8 bytes"]
  vn_83["v83 · const:native_object_1 · 8 bytes"]
  vn_86["v86 · registers:0xb0 · 8 bytes"]
  vn_88["v88 · registers:0x80 · 4 bytes"]
  vn_90["v90 · 0x21 · 4 bytes"]
  vn_91["v91 · registers:0x80 · 4 bytes · iVar1"]
  vn_94["v94 · program:0x9018 · 1 bytes"]
  vn_96["v96 · registers:0x10 · 8 bytes · arena"]
  vn_97["v97 · registers:0x18 · 8 bytes · dst"]
  vn_98["v98 · registers:0x20 · 8 bytes · src"]
  vn_99["v99 · registers:0x28 · 8 bytes · count"]
  vn_100["v100 · registers:0x80 · 4 bytes · iVar1"]
  vn_103["v103 · registers:0x80 · 4 bytes · iVar1"]
  vn_106["v106 · registers:0x80 · 4 bytes · iVar1"]
  vn_109["v109 · registers:0x88 · 8 bytes · count"]
  vn_115["v115 · registers:0x88 · 8 bytes · uVar2"]
  vn_177["v177 · 0x1 · 8 bytes"]
  vn_178["v178 · 0x1 · 8 bytes"]
  vn_179["v179 · 0x1 · 8 bytes"]
  vn_180["v180 · 0x1 · 8 bytes"]
  vn_181["v181 · 0x1 · 8 bytes"]
  vn_182["v182 · unique_1 · 4 bytes"]
  vn_183["v183 · unique_2 · 4 bytes"]
  op_0{"op 0 · copy · 0x0000000000009000 · block 0"}
  vn_1 -->|"in 0"| op_0
  op_0 -->|out| vn_0
  op_1{"op 1 · &lt; · 0x0000000000009001 · block 0"}
  vn_98 -->|"in 0"| op_1
  vn_97 -->|"in 1"| op_1
  op_1 -->|out| vn_2
  op_2{"op 2 · goto · 0x0000000000009002 · block 0"}
  vn_5 -->|"in 0"| op_2
  vn_2 -->|"in 1"| op_2
  op_4{"op 4 · copy · 0x0000000000009007 · block 4"}
  vn_9 -->|"in 0"| op_4
  op_4 -->|out| vn_8
  op_5{"op 5 · goto · 0x0000000000009008 · block 4"}
  vn_10 -->|"in 0"| op_5
  op_6{"op 6 · &lt; · 0x0000000000009009 · block 5"}
  vn_115 -->|"in 0"| op_6
  vn_99 -->|"in 1"| op_6
  op_6 -->|out| vn_11
  op_7{"op 7 · goto · 0x000000000000900a · block 5"}
  vn_14 -->|"in 0"| op_7
  vn_11 -->|"in 1"| op_7
  op_9{"op 9 · copy · 0x0000000000009025 · block 7"}
  vn_103 -->|"in 0"| op_9
  op_9 -->|out| vn_17
  op_10{"op 10 · return · 0x0000000000009026 · block 7"}
  vn_19 -->|"in 0"| op_10
  vn_17 -->|"in 1"| op_10
  op_11{"op 11 · + · 0x000000000000900c · block 6"}
  vn_98 -->|"in 0"| op_11
  vn_115 -->|"in 1"| op_11
  op_11 -->|out| vn_20
  op_12{"op 12 · + · 0x000000000000900d · block 6"}
  vn_96 -->|"in 0"| op_12
  vn_20 -->|"in 1"| op_12
  vn_177 -->|"in 2"| op_12
  op_12 -->|out| vn_23
  op_13{"op 13 · load · 0x000000000000900e · block 6"}
  vn_27 -->|"in 0"| op_13
  vn_23 -->|"in 1"| op_13
  op_13 -->|out| vn_26
  op_14{"op 14 · + · 0x000000000000900f · block 6"}
  vn_97 -->|"in 0"| op_14
  vn_115 -->|"in 1"| op_14
  op_14 -->|out| vn_29
  op_15{"op 15 · + · 0x0000000000009010 · block 6"}
  vn_96 -->|"in 0"| op_15
  vn_29 -->|"in 1"| op_15
  vn_178 -->|"in 2"| op_15
  op_15 -->|out| vn_32
  op_16{"op 16 · store · 0x0000000000009011 · block 6"}
  vn_35 -->|"in 0"| op_16
  vn_32 -->|"in 1"| op_16
  vn_26 -->|"in 2"| op_16
  op_17{"op 17 · ZEXT · 0x0000000000009012 · block 6"}
  vn_26 -->|"in 0"| op_17
  op_17 -->|out| vn_38
  op_18{"op 18 · * · 0x0000000000009013 · block 6"}
  vn_106 -->|"in 0"| op_18
  vn_42 -->|"in 1"| op_18
  op_18 -->|out| vn_40
  op_19{"op 19 · + · 0x0000000000009014 · block 6"}
  vn_40 -->|"in 0"| op_19
  vn_38 -->|"in 1"| op_19
  op_19 -->|out| vn_183
  op_20{"op 20 · + · 0x0000000000009015 · block 6"}
  vn_115 -->|"in 0"| op_20
  vn_48 -->|"in 1"| op_20
  op_20 -->|out| vn_46
  op_21{"op 21 · goto · 0x0000000000009016 · block 6"}
  vn_49 -->|"in 0"| op_21
  op_22{"op 22 · - · 0x0000000000009004 · block 1"}
  vn_97 -->|"in 0"| op_22
  vn_98 -->|"in 1"| op_22
  op_22 -->|out| vn_50
  op_23{"op 23 · &lt; · 0x0000000000009005 · block 1"}
  vn_50 -->|"in 0"| op_23
  vn_99 -->|"in 1"| op_23
  op_23 -->|out| vn_53
  op_24{"op 24 · goto · 0x0000000000009006 · block 1"}
  vn_56 -->|"in 0"| op_24
  vn_53 -->|"in 1"| op_24
  op_26{"op 26 · != · 0x0000000000009018 · block 2"}
  vn_109 -->|"in 0"| op_26
  vn_62 -->|"in 1"| op_26
  op_26 -->|out| vn_60
  op_27{"op 27 · goto · 0x0000000000009019 · block 2"}
  vn_63 -->|"in 0"| op_27
  vn_60 -->|"in 1"| op_27
  op_28{"op 28 · - · 0x000000000000901a · block 3"}
  vn_109 -->|"in 0"| op_28
  vn_181 -->|"in 1"| op_28
  op_28 -->|out| vn_65
  op_29{"op 29 · + · 0x000000000000901b · block 3"}
  vn_98 -->|"in 0"| op_29
  vn_65 -->|"in 1"| op_29
  op_29 -->|out| vn_68
  op_30{"op 30 · + · 0x000000000000901c · block 3"}
  vn_96 -->|"in 0"| op_30
  vn_68 -->|"in 1"| op_30
  vn_179 -->|"in 2"| op_30
  op_30 -->|out| vn_71
  op_31{"op 31 · load · 0x000000000000901d · block 3"}
  vn_75 -->|"in 0"| op_31
  vn_71 -->|"in 1"| op_31
  op_31 -->|out| vn_74
  op_32{"op 32 · + · 0x000000000000901e · block 3"}
  vn_97 -->|"in 0"| op_32
  vn_65 -->|"in 1"| op_32
  op_32 -->|out| vn_77
  op_33{"op 33 · + · 0x000000000000901f · block 3"}
  vn_96 -->|"in 0"| op_33
  vn_77 -->|"in 1"| op_33
  vn_180 -->|"in 2"| op_33
  op_33 -->|out| vn_80
  op_34{"op 34 · store · 0x0000000000009020 · block 3"}
  vn_83 -->|"in 0"| op_34
  vn_80 -->|"in 1"| op_34
  vn_74 -->|"in 2"| op_34
  op_35{"op 35 · ZEXT · 0x0000000000009021 · block 3"}
  vn_74 -->|"in 0"| op_35
  op_35 -->|out| vn_86
  op_36{"op 36 · * · 0x0000000000009022 · block 3"}
  vn_100 -->|"in 0"| op_36
  vn_90 -->|"in 1"| op_36
  op_36 -->|out| vn_88
  op_37{"op 37 · + · 0x0000000000009023 · block 3"}
  vn_88 -->|"in 0"| op_37
  vn_86 -->|"in 1"| op_37
  op_37 -->|out| vn_182
  op_38{"op 38 · goto · 0x0000000000009024 · block 3"}
  vn_94 -->|"in 0"| op_38
  op_39{"op 39 · MULTIEQUAL · 0x0000000000009018 · block 2"}
  vn_91 -->|"in 0 from block 3 / out 0 / in 0"| op_39
  vn_0 -->|"in 1 from block 1 / out 1 / in 1"| op_39
  op_39 -->|out| vn_100
  op_40{"op 40 · MULTIEQUAL · 0x0000000000009025 · block 7"}
  vn_100 -->|"in 0 from block 2 / out 0 / in 0"| op_40
  vn_106 -->|"in 1 from block 5 / out 0 / in 1"| op_40
  op_40 -->|out| vn_103
  op_41{"op 41 · MULTIEQUAL · 0x0000000000009009 · block 5"}
  vn_0 -->|"in 0 from block 4 / out 0 / in 0"| op_41
  vn_43 -->|"in 1 from block 6 / out 0 / in 1"| op_41
  op_41 -->|out| vn_106
  op_42{"op 42 · MULTIEQUAL · 0x0000000000009018 · block 2"}
  vn_65 -->|"in 0 from block 3 / out 0 / in 0"| op_42
  vn_99 -->|"in 1 from block 1 / out 1 / in 1"| op_42
  op_42 -->|out| vn_109
  op_44{"op 44 · MULTIEQUAL · 0x0000000000009009 · block 5"}
  vn_8 -->|"in 0 from block 4 / out 0 / in 0"| op_44
  vn_46 -->|"in 1 from block 6 / out 0 / in 1"| op_44
  op_44 -->|out| vn_115
  op_62{"op 62 · (cast) · 0x0000000000009023 · block 3"}
  vn_182 -->|"in 0"| op_62
  op_62 -->|out| vn_91
  op_63{"op 63 · (cast) · 0x0000000000009014 · block 6"}
  vn_183 -->|"in 0"| op_63
  op_63 -->|out| vn_43
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_1 varnode
  class vn_2 varnode
  class vn_5 varnode
  class vn_8 varnode
  class vn_9 varnode
  class vn_10 varnode
  class vn_11 varnode
  class vn_14 varnode
  class vn_17 varnode
  class vn_19 varnode
  class vn_20 varnode
  class vn_23 varnode
  class vn_26 varnode
  class vn_27 varnode
  class vn_29 varnode
  class vn_32 varnode
  class vn_35 varnode
  class vn_38 varnode
  class vn_40 varnode
  class vn_42 varnode
  class vn_43 varnode
  class vn_46 varnode
  class vn_48 varnode
  class vn_49 varnode
  class vn_50 varnode
  class vn_53 varnode
  class vn_56 varnode
  class vn_60 varnode
  class vn_62 varnode
  class vn_63 varnode
  class vn_65 varnode
  class vn_68 varnode
  class vn_71 varnode
  class vn_74 varnode
  class vn_75 varnode
  class vn_77 varnode
  class vn_80 varnode
  class vn_83 varnode
  class vn_86 varnode
  class vn_88 varnode
  class vn_90 varnode
  class vn_91 varnode
  class vn_94 varnode
  class vn_96 varnode
  class vn_97 varnode
  class vn_98 varnode
  class vn_99 varnode
  class vn_100 varnode
  class vn_103 varnode
  class vn_106 varnode
  class vn_109 varnode
  class vn_115 varnode
  class vn_177 varnode
  class vn_178 varnode
  class vn_179 varnode
  class vn_180 varnode
  class vn_181 varnode
  class vn_182 varnode
  class vn_183 varnode
  class op_0 operation
  class op_1 operation
  class op_2 operation
  class op_4 operation
  class op_5 operation
  class op_6 operation
  class op_7 operation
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
  class op_38 operation
  class op_39 operation
  class op_40 operation
  class op_41 operation
  class op_42 operation
  class op_44 operation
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
