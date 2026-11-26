# DirectLowPcodeLoadStoreEndToEnd

## Overview

> Hand-authored Low P-Code memory operations passed directly to native analysis.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000004100` |
| Function interval (end exclusive) | `[0x0000000000004100, 0x0000000000004101)` |
| Input size | 6 P-Code operations |
| Input operations / provider records | 1 / 6 |
| Native SSA operations / varnodes | 6 / 10 |
| Input mode | Direct P-Code provider; Sleigh was bypassed |

## Exact function bytes

<details>
<summary>Show exact input bytes</summary>

_Not applicable: this fixture supplies Low P-Code directly and has no machine-code byte image._

</details>

## Decompiler input

<details>
<summary>Show symbols, signature, variables, types, and decoder context</summary>

- **Input mode:** hand-authored Low P-Code provider; Sleigh bypassed
- **Entry:** `0x0000000000004100`
- **Function end (exclusive):** `0x0000000000004101`
- **Context:** Direct P-Code provider; Sleigh was bypassed

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| _none enumerable from the attached provider_ |  |  |  |  |  |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint64_t |
| Calling convention | __cdecl |
| Full prototype | uint64_t __cdecl (uint64_t * output @ register:0x0000000000000008:8, uint64_t value @ register:0x0000000000000010:8) → register:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| output | uint64_t * | `register:0x0000000000000008:8` |
| value | uint64_t | `register:0x0000000000000010:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |
| uint64_t * | 8 bytes | pointer | true | Element type: uint64_t |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 1 instructions and 6 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000004100`

```text
unique_1:8 = LOAD<ram>(register_0x8:8)
unique_2:8 = INT_ADD(unique_1:8, register_0x10:8)
STORE<ram>(register_0x8:8, unique_2:8)
unique_3:8 = LOAD<ram>(register_0x8:8)
register_0x0:8 = COPY(unique_3:8)
RETURN(0x0:8)
```

</details>

## Decompiled C

```c

uint64_t __cdecl pcode_memory(uint64_t * output,uint64_t value)

{
  *output = *output + value;
  return *output;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_0["v0 · unique_1 · 8 bytes"]
  vn_1["v1 · const:native_object_1 · 8 bytes"]
  vn_3["v3 · unique_2 · 8 bytes"]
  vn_6["v6 · const:native_object_1 · 8 bytes"]
  vn_9["v9 · unique_3 · 8 bytes"]
  vn_10["v10 · const:native_object_1 · 8 bytes"]
  vn_12["v12 · register:0x0 · 8 bytes"]
  vn_14["v14 · 0x0 · 8 bytes"]
  vn_16["v16 · register:0x8 · 8 bytes · output"]
  vn_17["v17 · register:0x10 · 8 bytes · value"]
  op_0{"op 0 · load · 0x0000000000004100 · block 0"}
  vn_1 -->|"in 0"| op_0
  vn_16 -->|"in 1"| op_0
  op_0 -->|out| vn_0
  op_1{"op 1 · + · 0x0000000000004100 · block 0"}
  vn_0 -->|"in 0"| op_1
  vn_17 -->|"in 1"| op_1
  op_1 -->|out| vn_3
  op_2{"op 2 · store · 0x0000000000004100 · block 0"}
  vn_6 -->|"in 0"| op_2
  vn_16 -->|"in 1"| op_2
  vn_3 -->|"in 2"| op_2
  op_3{"op 3 · load · 0x0000000000004100 · block 0"}
  vn_10 -->|"in 0"| op_3
  vn_16 -->|"in 1"| op_3
  op_3 -->|out| vn_9
  op_4{"op 4 · copy · 0x0000000000004100 · block 0"}
  vn_9 -->|"in 0"| op_4
  op_4 -->|out| vn_12
  op_5{"op 5 · return · 0x0000000000004100 · block 0"}
  vn_14 -->|"in 0"| op_5
  vn_12 -->|"in 1"| op_5
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_1 varnode
  class vn_3 varnode
  class vn_6 varnode
  class vn_9 varnode
  class vn_10 varnode
  class vn_12 varnode
  class vn_14 varnode
  class vn_16 varnode
  class vn_17 varnode
  class op_0 operation
  class op_1 operation
  class op_2 operation
  class op_3 operation
  class op_4 operation
  class op_5 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
