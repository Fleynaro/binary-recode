# DirectLowPcodeTypedStackArrayIndexedStore

## Overview

> A mapped int64 array supplies its element type to indexed STORE and LOAD expressions without a whole-array input.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000004054` |
| Function interval (end exclusive) | `[0x0000000000004054, 0x000000000000405b)` |
| Input size | 7 P-Code operations |
| Input operations / provider records | 7 / 7 |
| Native SSA operations / varnodes | 7 / 13 |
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
- **Entry:** `0x0000000000004054`
- **Function end (exclusive):** `0x000000000000405b`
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
| Full prototype | uint64_t generic_lowpcode_cc (uint8_t * source @ registers:0x0000000000000010:8, uint64_t index @ registers:0x0000000000000018:8) → registers:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| source | uint8_t * | `registers:0x0000000000000010:8` |
| index | uint64_t | `registers:0x0000000000000018:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| items | SignedWordArray2 | `stack:0xffffffffffffffc0:16` | 0 | yes |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| SignedWordArray2 | 16 bytes | array | true | Element type: int64_t<br/>Element count: 2 |
| int64_t | 8 bytes | signed integer | true | _no additional definition_ |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |
| uint8_t | 1 bytes | unsigned integer | false | _no additional definition_ |
| uint8_t * | 8 bytes | pointer | false | Element type: uint8_t |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 7 instructions and 7 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000004054`

```text
unique_1:8 = INT_ADD(registers_0x8:8, 0xffffffffffffffc0:8)
```

#### Source address `0x0000000000004055`

```text
unique_2:8 = INT_MULT(registers_0x18:8, 0x8:8)
```

#### Source address `0x0000000000004056`

```text
unique_3:8 = INT_ADD(unique_1:8, unique_2:8)
```

#### Source address `0x0000000000004057`

```text
STORE<data>(unique_3:8, registers_0x10:8)
```

#### Source address `0x0000000000004058`

```text
unique_4:8 = LOAD<data>(unique_3:8)
```

#### Source address `0x0000000000004059`

```text
registers_0x0:8 = COPY(unique_4:8)
```

#### Source address `0x000000000000405a`

```text
RETURN(0x0:8)
```

</details>

## Decompiled C

```c

uint64_t generic_lowpcode_cc typed_array_store(uint8_t * source,uint64_t index)

{
  BADSPACEBASE *in_SP;
  int64_t items [2];

  items[index] = (int64_t)source;
  return items[index];
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_6["v6 · unique_1 · 8 bytes"]
  vn_9["v9 · const:native_object_1 · 8 bytes"]
  vn_12["v12 · unique_2 · 8 bytes"]
  vn_13["v13 · const:native_object_1 · 8 bytes"]
  vn_15["v15 · registers:0x0 · 8 bytes"]
  vn_17["v17 · 0x0 · 8 bytes"]
  vn_19["v19 · registers:0x10 · 8 bytes · source"]
  vn_20["v20 · registers:0x18 · 8 bytes · index"]
  vn_21["v21 · registers:0x8 · 8 bytes · in_SP"]
  vn_28["v28 · 0xffffffffffffffc0 · 8 bytes"]
  vn_29["v29 · unique_3 · 8 bytes"]
  vn_32["v32 · 0x8 · 8 bytes"]
  vn_34["v34 · unique_4 · 8 bytes"]
  op_3{"op 3 · store · 0x0000000000004057 · block 0"}
  vn_9 -->|"in 0"| op_3
  vn_6 -->|"in 1"| op_3
  vn_34 -->|"in 2"| op_3
  op_4{"op 4 · load · 0x0000000000004058 · block 0"}
  vn_13 -->|"in 0"| op_4
  vn_6 -->|"in 1"| op_4
  op_4 -->|out| vn_12
  op_5{"op 5 · copy · 0x0000000000004059 · block 0"}
  vn_12 -->|"in 0"| op_5
  op_5 -->|out| vn_15
  op_6{"op 6 · return · 0x000000000000405a · block 0"}
  vn_17 -->|"in 0"| op_6
  vn_15 -->|"in 1"| op_6
  op_9{"op 9 · -&gt; · 0x0000000000004056 · block 0"}
  vn_21 -->|"in 0"| op_9
  vn_28 -->|"in 1"| op_9
  op_9 -->|out| vn_29
  op_11{"op 11 · + · 0x0000000000004056 · block 0"}
  vn_29 -->|"in 0"| op_11
  vn_20 -->|"in 1"| op_11
  vn_32 -->|"in 2"| op_11
  op_11 -->|out| vn_6
  op_12{"op 12 · (cast) · 0x0000000000004057 · block 0"}
  vn_19 -->|"in 0"| op_12
  op_12 -->|out| vn_34
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_6 varnode
  class vn_9 varnode
  class vn_12 varnode
  class vn_13 varnode
  class vn_15 varnode
  class vn_17 varnode
  class vn_19 varnode
  class vn_20 varnode
  class vn_21 varnode
  class vn_28 varnode
  class vn_29 varnode
  class vn_32 varnode
  class vn_34 varnode
  class op_3 operation
  class op_4 operation
  class op_5 operation
  class op_6 operation
  class op_9 operation
  class op_11 operation
  class op_12 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
