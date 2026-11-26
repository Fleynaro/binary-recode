# DirectLowPcodeAdvancedEndianAwareUnalignedSignedFieldRmwLittle

## Overview

> Little-endian unaligned signed 13-bit field replacement.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000009200` |
| Function interval (end exclusive) | `[0x0000000000009200, 0x0000000000009213)` |
| Input size | 19 P-Code operations |
| Input operations / provider records | 19 / 19 |
| Native SSA operations / varnodes | 21 / 37 |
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
- **Entry:** `0x0000000000009200`
- **Function end (exclusive):** `0x0000000000009213`
- **Context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| _none enumerable from the attached provider_ |  |  |  |  |  |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | int32 |
| Calling convention | generic_lowpcode_cc |
| Full prototype | int32 generic_lowpcode_cc (uint8_t * base @ registers:0x0000000000000010:8, int32 replacement @ registers:0x0000000000000018:4) → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| base | uint8_t * | `registers:0x0000000000000010:8` |
| replacement | int32 | `registers:0x0000000000000018:4` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| int32 | 4 bytes | signed integer | true | _no additional definition_ |
| uint8_t | 1 bytes | unsigned integer | false | _no additional definition_ |
| uint8_t * | 8 bytes | pointer | false | Element type: uint8_t |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 19 instructions and 19 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000009200`

```text
registers_0x80:8 = INT_ADD(registers_0x10:8, 0x1:8)
```

#### Source address `0x0000000000009201`

```text
registers_0x88:8 = INT_ADD(registers_0x10:8, 0x3:8)
```

#### Source address `0x0000000000009202`

```text
registers_0xc0:2 = LOAD<data>(registers_0x80:8)
```

#### Source address `0x0000000000009203`

```text
registers_0xc8:2 = LOAD<data>(registers_0x88:8)
```

#### Source address `0x0000000000009204`

```text
registers_0x90:4 = PIECE(registers_0xc8:2, registers_0xc0:2)
```

#### Source address `0x0000000000009205`

```text
registers_0x98:4 = INT_RIGHT(registers_0x90:4, 0x7:4)
```

#### Source address `0x0000000000009206`

```text
registers_0x98:4 = INT_AND(registers_0x98:4, 0x1fff:4)
```

#### Source address `0x0000000000009207`

```text
registers_0xa0:4 = INT_LEFT(registers_0x98:4, 0x13:4)
```

#### Source address `0x0000000000009208`

```text
registers_0xa0:4 = INT_SRIGHT(registers_0xa0:4, 0x13:4)
```

#### Source address `0x0000000000009209`

```text
registers_0xa8:4 = INT_AND(registers_0x18:4, 0x1fff:4)
```

#### Source address `0x000000000000920a`

```text
registers_0xa8:4 = INT_LEFT(registers_0xa8:4, 0x7:4)
```

#### Source address `0x000000000000920b`

```text
registers_0xb0:4 = INT_AND(registers_0x90:4, 0xfff0007f:4)
```

#### Source address `0x000000000000920c`

```text
registers_0xb8:4 = INT_OR(registers_0xb0:4, registers_0xa8:4)
```

#### Source address `0x000000000000920d`

```text
registers_0xc0:2 = SUBPIECE(registers_0xb8:4, 0x0:4)
```

#### Source address `0x000000000000920e`

```text
registers_0xc8:2 = SUBPIECE(registers_0xb8:4, 0x2:4)
```

#### Source address `0x000000000000920f`

```text
STORE<data>(registers_0x80:8, registers_0xc0:2)
```

#### Source address `0x0000000000009210`

```text
STORE<data>(registers_0x88:8, registers_0xc8:2)
```

#### Source address `0x0000000000009211`

```text
registers_0x0:4 = COPY(registers_0xa0:4)
```

#### Source address `0x0000000000009212`

```text
RETURN(0x0:8)
```

</details>

## Decompiled C

```c

int32 generic_lowpcode_cc replace_signed13(uint8_t * base,int32 replacement)

{
  uint4 uVar1;
  uint4 uVar2;

  uVar2 = *(uint4 *)(base + 1);
  uVar1 = uVar2 & 0xfff0007f | (replacement & 0x1fffU) << 7;
  *(int2 *)(base + 1) = (int2)uVar1;
  *(int2 *)(base + 3) = (int2)(uVar1 >> 0x10);
  return (int4)((uVar2 >> 7) << 0x13) >> 0x13;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_0["v0 · registers:0x80 · 8 bytes"]
  vn_2["v2 · 0x1 · 8 bytes"]
  vn_3["v3 · registers:0x88 · 8 bytes"]
  vn_5["v5 · 0x3 · 8 bytes"]
  vn_15["v15 · registers:0x98 · 4 bytes"]
  vn_17["v17 · 0x7 · 4 bytes"]
  vn_21["v21 · registers:0xa0 · 4 bytes"]
  vn_23["v23 · 0x13 · 4 bytes"]
  vn_24["v24 · registers:0xa0 · 4 bytes"]
  vn_26["v26 · 0x13 · 4 bytes"]
  vn_27["v27 · registers:0xa8 · 4 bytes"]
  vn_29["v29 · 0x1fff · 4 bytes"]
  vn_30["v30 · registers:0xa8 · 4 bytes"]
  vn_32["v32 · 0x7 · 4 bytes"]
  vn_33["v33 · registers:0xb0 · 4 bytes"]
  vn_35["v35 · 0xfff0007f · 4 bytes"]
  vn_36["v36 · registers:0xb8 · 4 bytes · uVar1"]
  vn_39["v39 · registers:0xc0 · 2 bytes"]
  vn_41["v41 · 0x0 · 4 bytes"]
  vn_42["v42 · registers:0xc8 · 2 bytes"]
  vn_45["v45 · const:native_object_1 · 8 bytes"]
  vn_48["v48 · const:native_object_1 · 8 bytes"]
  vn_51["v51 · registers:0x0 · 4 bytes"]
  vn_53["v53 · 0x0 · 8 bytes"]
  vn_55["v55 · registers:0x10 · 8 bytes · base"]
  vn_56["v56 · registers:0x18 · 4 bytes · replacement"]
  vn_59["v59 · unique_1 · 4 bytes · uVar2"]
  vn_60["v60 · const:native_object_1 · 8 bytes"]
  vn_61["v61 · 0x1 · 8 bytes"]
  vn_62["v62 · 0x1 · 8 bytes"]
  vn_63["v63 · unique_2 · 4 bytes"]
  vn_64["v64 · 0x10 · 4 bytes"]
  vn_65["v65 · 0x0 · 4 bytes"]
  vn_66["v66 · unique_3 · 8 bytes"]
  vn_67["v67 · unique_4 · 4 bytes"]
  vn_68["v68 · unique_5 · 8 bytes"]
  vn_69["v69 · unique_6 · 8 bytes"]
  op_0{"op 0 · + · 0x0000000000009200 · block 0"}
  vn_55 -->|"in 0"| op_0
  vn_2 -->|"in 1"| op_0
  vn_61 -->|"in 2"| op_0
  op_0 -->|out| vn_0
  op_1{"op 1 · + · 0x0000000000009201 · block 0"}
  vn_55 -->|"in 0"| op_1
  vn_5 -->|"in 1"| op_1
  vn_62 -->|"in 2"| op_1
  op_1 -->|out| vn_3
  op_5{"op 5 · &gt;&gt; · 0x0000000000009205 · block 0"}
  vn_59 -->|"in 0"| op_5
  vn_17 -->|"in 1"| op_5
  op_5 -->|out| vn_15
  op_7{"op 7 · &lt;&lt; · 0x0000000000009207 · block 0"}
  vn_15 -->|"in 0"| op_7
  vn_23 -->|"in 1"| op_7
  op_7 -->|out| vn_21
  op_8{"op 8 · &gt;&gt; · 0x0000000000009208 · block 0"}
  vn_67 -->|"in 0"| op_8
  vn_26 -->|"in 1"| op_8
  op_8 -->|out| vn_24
  op_9{"op 9 · &amp; · 0x0000000000009209 · block 0"}
  vn_56 -->|"in 0"| op_9
  vn_29 -->|"in 1"| op_9
  op_9 -->|out| vn_27
  op_10{"op 10 · &lt;&lt; · 0x000000000000920a · block 0"}
  vn_27 -->|"in 0"| op_10
  vn_32 -->|"in 1"| op_10
  op_10 -->|out| vn_30
  op_11{"op 11 · &amp; · 0x000000000000920b · block 0"}
  vn_59 -->|"in 0"| op_11
  vn_35 -->|"in 1"| op_11
  op_11 -->|out| vn_33
  op_12{"op 12 · | · 0x000000000000920c · block 0"}
  vn_33 -->|"in 0"| op_12
  vn_30 -->|"in 1"| op_12
  op_12 -->|out| vn_36
  op_13{"op 13 · SUB · 0x000000000000920d · block 0"}
  vn_36 -->|"in 0"| op_13
  vn_41 -->|"in 1"| op_13
  op_13 -->|out| vn_39
  op_14{"op 14 · SUB · 0x000000000000920e · block 0"}
  vn_63 -->|"in 0"| op_14
  vn_65 -->|"in 1"| op_14
  op_14 -->|out| vn_42
  op_15{"op 15 · store · 0x000000000000920f · block 0"}
  vn_45 -->|"in 0"| op_15
  vn_68 -->|"in 1"| op_15
  vn_39 -->|"in 2"| op_15
  op_16{"op 16 · store · 0x0000000000009210 · block 0"}
  vn_48 -->|"in 0"| op_16
  vn_69 -->|"in 1"| op_16
  vn_42 -->|"in 2"| op_16
  op_17{"op 17 · copy · 0x0000000000009211 · block 0"}
  vn_24 -->|"in 0"| op_17
  op_17 -->|out| vn_51
  op_18{"op 18 · return · 0x0000000000009212 · block 0"}
  vn_53 -->|"in 0"| op_18
  vn_51 -->|"in 1"| op_18
  op_19{"op 19 · load · 0x0000000000009203 · block 0"}
  vn_60 -->|"in 0"| op_19
  vn_66 -->|"in 1"| op_19
  op_19 -->|out| vn_59
  op_20{"op 20 · &gt;&gt; · 0x000000000000920e · block 0"}
  vn_36 -->|"in 0"| op_20
  vn_64 -->|"in 1"| op_20
  op_20 -->|out| vn_63
  op_21{"op 21 · (cast) · 0x0000000000009203 · block 0"}
  vn_0 -->|"in 0"| op_21
  op_21 -->|out| vn_66
  op_22{"op 22 · (cast) · 0x0000000000009208 · block 0"}
  vn_21 -->|"in 0"| op_22
  op_22 -->|out| vn_67
  op_23{"op 23 · (cast) · 0x000000000000920f · block 0"}
  vn_0 -->|"in 0"| op_23
  op_23 -->|out| vn_68
  op_24{"op 24 · (cast) · 0x0000000000009210 · block 0"}
  vn_3 -->|"in 0"| op_24
  op_24 -->|out| vn_69
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_2 varnode
  class vn_3 varnode
  class vn_5 varnode
  class vn_15 varnode
  class vn_17 varnode
  class vn_21 varnode
  class vn_23 varnode
  class vn_24 varnode
  class vn_26 varnode
  class vn_27 varnode
  class vn_29 varnode
  class vn_30 varnode
  class vn_32 varnode
  class vn_33 varnode
  class vn_35 varnode
  class vn_36 varnode
  class vn_39 varnode
  class vn_41 varnode
  class vn_42 varnode
  class vn_45 varnode
  class vn_48 varnode
  class vn_51 varnode
  class vn_53 varnode
  class vn_55 varnode
  class vn_56 varnode
  class vn_59 varnode
  class vn_60 varnode
  class vn_61 varnode
  class vn_62 varnode
  class vn_63 varnode
  class vn_64 varnode
  class vn_65 varnode
  class vn_66 varnode
  class vn_67 varnode
  class vn_68 varnode
  class vn_69 varnode
  class op_0 operation
  class op_1 operation
  class op_5 operation
  class op_7 operation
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
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
