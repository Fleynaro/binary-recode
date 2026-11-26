# DirectLowPcodeWideTypedRegisterLocalNarrowReturn

## Overview

> A selected uint64 register local narrows explicitly at an int32 function return.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000004070` |
| Function interval (end exclusive) | `[0x0000000000004070, 0x0000000000004072)` |
| Input size | 2 P-Code operations |
| Input operations / provider records | 2 / 2 |
| Native SSA operations / varnodes | 2 / 3 |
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
- **Entry:** `0x0000000000004070`
- **Function end (exclusive):** `0x0000000000004072`
- **Context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| `0x0000000000004080` | update_entity | _global_ | function | _unspecified_ | _none_ |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | int32 |
| Calling convention | generic_lowpcode_cc |
| Full prototype | int32 generic_lowpcode_cc () → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| lol | uint64_t | `registers:0x0000000000000000:4` | 0 | no |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| int32 | 4 bytes | signed integer | true | _no additional definition_ |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |

</details>

## Low P-Code + ASM

Each instruction expands to its decoded ASM and corresponding readable Low P-Code.

<details>
<summary>Show 2 instructions and 2 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000004070`

```text
registers_0x0:4 = CALL(program_0x4080:8)
```

#### Source address `0x0000000000004071`

```text
RETURN(0x0:8)
```

</details>

## Decompiled C

```c

int32 generic_lowpcode_cc update_entity_pointer(void)

{
  uint64_t lol;

  lol = update_entity();
  return (int32)lol;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_2["v2 · fspec:native_object_1 · 8 bytes"]
  vn_3["v3 · 0x0 · 8 bytes"]
  vn_5["v5 · registers:0x0 · 4 bytes · lol"]
  op_0{"op 0 · call · 0x0000000000004070 · calls update_entity · block 0"}
  vn_2 -->|"in 0"| op_0
  op_0 -->|out| vn_5
  op_1{"op 1 · return · 0x0000000000004071 · block 0"}
  vn_3 -->|"in 0"| op_1
  vn_5 -->|"in 1"| op_1
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_2 varnode
  class vn_3 varnode
  class vn_5 varnode
  class op_0 operation
  class op_1 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
