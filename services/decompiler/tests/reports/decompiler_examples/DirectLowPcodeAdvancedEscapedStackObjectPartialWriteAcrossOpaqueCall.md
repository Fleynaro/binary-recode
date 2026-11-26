# DirectLowPcodeAdvancedEscapedStackObjectPartialWriteAcrossOpaqueCall

## Overview

> An interior stack pointer escapes through a call that invalidates overlapping bytes.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000009400` |
| Function interval (end exclusive) | `[0x0000000000009400, 0x0000000000009417)` |
| Input size | 23 P-Code operations |
| Input operations / provider records | 23 / 23 |
| Native SSA operations / varnodes | 22 / 40 |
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
- **Entry:** `0x0000000000009400`
- **Function end (exclusive):** `0x0000000000009417`
- **Context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| `0x000000000000a400` | mutate_escaped_bytes | _global_ | function | _unspecified_ | _none_ |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint64_t |
| Calling convention | generic_lowpcode_cc |
| Full prototype | uint64_t generic_lowpcode_cc (uint64_t low @ registers:0x0000000000000018:8, uint64_t high @ registers:0x0000000000000020:8, uint32 mode @ registers:0x0000000000000028:4) → registers:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| low | uint64_t | `registers:0x0000000000000018:8` |
| high | uint64_t | `registers:0x0000000000000020:8` |
| mode | uint32 | `registers:0x0000000000000028:4` |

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

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 23 instructions and 23 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000009400`

```text
registers_0x8:8 = INT_SUB(registers_0x8:8, 0x20:8)
```

#### Source address `0x0000000000009401`

```text
registers_0x88:8 = COPY(registers_0x8:8)
```

#### Source address `0x0000000000009402`

```text
STORE<data>(registers_0x88:8, registers_0x18:8)
```

#### Source address `0x0000000000009403`

```text
registers_0x80:8 = INT_ADD(registers_0x88:8, 0x8:8)
```

#### Source address `0x0000000000009404`

```text
STORE<data>(registers_0x80:8, registers_0x20:8)
```

#### Source address `0x0000000000009405`

```text
registers_0x80:8 = INT_ADD(registers_0x88:8, 0x10:8)
```

#### Source address `0x0000000000009406`

```text
STORE<data>(registers_0x80:8, registers_0x18:8)
```

#### Source address `0x0000000000009407`

```text
registers_0xb0:8 = INT_ADD(registers_0x88:8, 0x3:8)
```

#### Source address `0x0000000000009408`

```text
registers_0x10:8 = COPY(registers_0xb0:8)
```

#### Source address `0x0000000000009409`

```text
registers_0xb8:4 = COPY(registers_0x28:4)
```

#### Source address `0x000000000000940a`

```text
registers_0x18:4 = COPY(registers_0xb8:4)
```

#### Source address `0x000000000000940b`

```text
CALL(program_0xa400:8)
```

#### Source address `0x000000000000940c`

```text
registers_0x88:8 = COPY(registers_0x8:8)
```

#### Source address `0x000000000000940d`

```text
registers_0x90:8 = LOAD<data>(registers_0x88:8)
```

#### Source address `0x000000000000940e`

```text
registers_0x80:8 = INT_ADD(registers_0x88:8, 0x8:8)
```

#### Source address `0x000000000000940f`

```text
registers_0x98:8 = LOAD<data>(registers_0x80:8)
```

#### Source address `0x0000000000009410`

```text
registers_0x80:8 = INT_ADD(registers_0x88:8, 0x10:8)
```

#### Source address `0x0000000000009411`

```text
registers_0xa0:8 = LOAD<data>(registers_0x80:8)
```

#### Source address `0x0000000000009412`

```text
registers_0xa8:8 = INT_XOR(registers_0x90:8, registers_0xa0:8)
```

#### Source address `0x0000000000009413`

```text
registers_0xa8:8 = INT_XOR(registers_0xa8:8, registers_0x98:8)
```

#### Source address `0x0000000000009414`

```text
registers_0x8:8 = INT_ADD(registers_0x8:8, 0x20:8)
```

#### Source address `0x0000000000009415`

```text
registers_0x0:8 = COPY(registers_0xa8:8)
```

#### Source address `0x0000000000009416`

```text
RETURN(0x0:8)
```

</details>

## Decompiled C

```c

uint64_t generic_lowpcode_cc escaped_stack_object(uint64_t low,uint64_t high,uint32 mode)

{
  BADSPACEBASE *in_SP;
  uint8 *puVar1;
  undefined8 xStack_20;
  uint64_t uStack_18;
  uint64_t uStack_10;

  puVar1 = &xStack_20;
  xStack_20 = low;
  uStack_18 = high;
  uStack_10 = low;
  mutate_escaped_bytes((uint8_t *)((int8)&xStack_20 + 3),mode);
  return *puVar1 ^ puVar1[2] ^ puVar1[1];
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_0["v0 · registers:0x8 · 8 bytes · puVar1"]
  vn_20["v20 · registers:0xb0 · 8 bytes"]
  vn_30["v30 · fspec:native_object_1 · 8 bytes"]
  vn_33["v33 · registers:0x90 · 8 bytes"]
  vn_34["v34 · const:native_object_2 · 8 bytes"]
  vn_36["v36 · registers:0x80 · 8 bytes"]
  vn_39["v39 · registers:0x98 · 8 bytes"]
  vn_40["v40 · const:native_object_2 · 8 bytes"]
  vn_42["v42 · registers:0x80 · 8 bytes"]
  vn_45["v45 · registers:0xa0 · 8 bytes"]
  vn_46["v46 · const:native_object_2 · 8 bytes"]
  vn_48["v48 · registers:0xa8 · 8 bytes"]
  vn_51["v51 · registers:0xa8 · 8 bytes"]
  vn_57["v57 · registers:0x0 · 8 bytes"]
  vn_59["v59 · 0x0 · 8 bytes"]
  vn_61["v61 · registers:0x18 · 8 bytes · low"]
  vn_62["v62 · registers:0x20 · 8 bytes · high"]
  vn_63["v63 · registers:0x28 · 4 bytes · mode"]
  vn_70["v70 · registers:0x8 · 8 bytes · puVar1"]
  vn_71["v71 · iop:native_object_3 · 8 bytes"]
  vn_121["v121 · registers:0x8 · 8 bytes · in_SP"]
  vn_140["v140 · stack:0xffffffffffffffe0 · 8 bytes · xStack_20"]
  vn_141["v141 · iop:native_object_3 · 8 bytes"]
  vn_143["v143 · stack:0xffffffffffffffe8 · 8 bytes · uStack_18"]
  vn_144["v144 · iop:native_object_3 · 8 bytes"]
  vn_146["v146 · stack:0xfffffffffffffff0 · 8 bytes · uStack_10"]
  vn_147["v147 · iop:native_object_3 · 8 bytes"]
  vn_148["v148 · 0xffffffffffffffe0 · 8 bytes"]
  vn_150["v150 · 0x3 · 8 bytes"]
  vn_151["v151 · 0xffffffffffffffe0 · 8 bytes"]
  vn_152["v152 · unique_1 · 8 bytes"]
  vn_154["v154 · 0x1 · 8 bytes"]
  vn_155["v155 · 0x8 · 8 bytes"]
  vn_157["v157 · 0x2 · 8 bytes"]
  vn_158["v158 · 0x8 · 8 bytes"]
  vn_160["v160 · unique_2 · 8 bytes · xStack_20"]
  vn_161["v161 · unique_3 · 8 bytes · uStack_18"]
  vn_162["v162 · unique_4 · 8 bytes · uStack_10"]
  vn_163["v163 · unique_5 · 8 bytes"]
  vn_164["v164 · unique_6 · 8 bytes"]
  op_11{"op 11 · call · 0x000000000000940b · calls mutate_escaped_bytes · block 0"}
  vn_30 -->|"in 0"| op_11
  vn_20 -->|"in 1"| op_11
  vn_63 -->|"in 2"| op_11
  op_13{"op 13 · load · 0x000000000000940d · block 0"}
  vn_34 -->|"in 0"| op_13
  vn_70 -->|"in 1"| op_13
  op_13 -->|out| vn_33
  op_15{"op 15 · load · 0x000000000000940f · block 0"}
  vn_40 -->|"in 0"| op_15
  vn_36 -->|"in 1"| op_15
  op_15 -->|out| vn_39
  op_17{"op 17 · load · 0x0000000000009411 · block 0"}
  vn_46 -->|"in 0"| op_17
  vn_42 -->|"in 1"| op_17
  op_17 -->|out| vn_45
  op_18{"op 18 · ^ · 0x0000000000009412 · block 0"}
  vn_33 -->|"in 0"| op_18
  vn_45 -->|"in 1"| op_18
  op_18 -->|out| vn_48
  op_19{"op 19 · ^ · 0x0000000000009413 · block 0"}
  vn_48 -->|"in 0"| op_19
  vn_39 -->|"in 1"| op_19
  op_19 -->|out| vn_51
  op_21{"op 21 · copy · 0x0000000000009415 · block 0"}
  vn_51 -->|"in 0"| op_21
  op_21 -->|out| vn_57
  op_22{"op 22 · return · 0x0000000000009416 · block 0"}
  vn_59 -->|"in 0"| op_22
  vn_57 -->|"in 1"| op_22
  op_24{"op 24 · [] · 0x000000000000940b · block 0"}
  vn_0 -->|"in 0"| op_24
  vn_71 -->|"in 1"| op_24
  op_24 -->|out| vn_70
  op_43{"op 43 · [] · 0x000000000000940b · block 0"}
  vn_160 -->|"in 0"| op_43
  vn_141 -->|"in 1"| op_43
  op_43 -->|out| vn_140
  op_44{"op 44 · [] · 0x000000000000940b · block 0"}
  vn_161 -->|"in 0"| op_44
  vn_144 -->|"in 1"| op_44
  op_44 -->|out| vn_143
  op_45{"op 45 · [] · 0x000000000000940b · block 0"}
  vn_162 -->|"in 0"| op_45
  vn_147 -->|"in 1"| op_45
  op_45 -->|out| vn_146
  op_46{"op 46 · -&gt; · 0x0000000000009400 · block 0"}
  vn_121 -->|"in 0"| op_46
  vn_148 -->|"in 1"| op_46
  op_46 -->|out| vn_0
  op_47{"op 47 · -&gt; · 0x0000000000009407 · block 0"}
  vn_121 -->|"in 0"| op_47
  vn_151 -->|"in 1"| op_47
  op_47 -->|out| vn_152
  op_48{"op 48 · + · 0x0000000000009407 · block 0"}
  vn_163 -->|"in 0"| op_48
  vn_150 -->|"in 1"| op_48
  op_48 -->|out| vn_164
  op_49{"op 49 · + · 0x000000000000940e · block 0"}
  vn_70 -->|"in 0"| op_49
  vn_154 -->|"in 1"| op_49
  vn_155 -->|"in 2"| op_49
  op_49 -->|out| vn_36
  op_50{"op 50 · + · 0x0000000000009410 · block 0"}
  vn_70 -->|"in 0"| op_50
  vn_157 -->|"in 1"| op_50
  vn_158 -->|"in 2"| op_50
  op_50 -->|out| vn_42
  op_51{"op 51 · copy · 0x000000000000940b · block 0"}
  vn_61 -->|"in 0"| op_51
  op_51 -->|out| vn_160
  op_52{"op 52 · copy · 0x000000000000940b · block 0"}
  vn_62 -->|"in 0"| op_52
  op_52 -->|out| vn_161
  op_53{"op 53 · copy · 0x000000000000940b · block 0"}
  vn_61 -->|"in 0"| op_53
  op_53 -->|out| vn_162
  op_54{"op 54 · (cast) · 0x0000000000009407 · block 0"}
  vn_152 -->|"in 0"| op_54
  op_54 -->|out| vn_163
  op_55{"op 55 · (cast) · 0x0000000000009407 · block 0"}
  vn_164 -->|"in 0"| op_55
  op_55 -->|out| vn_20
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_20 varnode
  class vn_30 varnode
  class vn_33 varnode
  class vn_34 varnode
  class vn_36 varnode
  class vn_39 varnode
  class vn_40 varnode
  class vn_42 varnode
  class vn_45 varnode
  class vn_46 varnode
  class vn_48 varnode
  class vn_51 varnode
  class vn_57 varnode
  class vn_59 varnode
  class vn_61 varnode
  class vn_62 varnode
  class vn_63 varnode
  class vn_70 varnode
  class vn_71 varnode
  class vn_121 varnode
  class vn_140 varnode
  class vn_141 varnode
  class vn_143 varnode
  class vn_144 varnode
  class vn_146 varnode
  class vn_147 varnode
  class vn_148 varnode
  class vn_150 varnode
  class vn_151 varnode
  class vn_152 varnode
  class vn_154 varnode
  class vn_155 varnode
  class vn_157 varnode
  class vn_158 varnode
  class vn_160 varnode
  class vn_161 varnode
  class vn_162 varnode
  class vn_163 varnode
  class vn_164 varnode
  class op_11 operation
  class op_13 operation
  class op_15 operation
  class op_17 operation
  class op_18 operation
  class op_19 operation
  class op_21 operation
  class op_22 operation
  class op_24 operation
  class op_43 operation
  class op_44 operation
  class op_45 operation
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
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
