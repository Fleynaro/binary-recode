# DirectLowPcodeAdvancedVolatilePollingReadReadAckReadOrdering

## Overview

> Volatile polling retains duplicate status reads and acknowledgment order.

| Fact | Value |
| --- | --- |
| Entry | `0x0000000000009600` |
| Function interval (end exclusive) | `[0x0000000000009600, 0x0000000000009616)` |
| Input size | 22 P-Code operations |
| Input operations / provider records | 22 / 22 |
| Native SSA operations / varnodes | 21 / 38 |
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
- **Entry:** `0x0000000000009600`
- **Function end (exclusive):** `0x0000000000009616`
- **Context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Input symbols

| Address | Name | Namespace | Kind | Type / size | Attributes |
| --- | --- | --- | --- | --- | --- |
| `0x0000000000002000` | status | _global_ | data | uint32 (4 bytes) | _none_ |
| `0x0000000000002010` | data_register | _global_ | data | uint32 (4 bytes) | _none_ |
| `0x0000000000002014` | ack | _global_ | data | uint32 (4 bytes) | _none_ |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint32 |
| Calling convention | generic_lowpcode_cc |
| Full prototype | uint32 generic_lowpcode_cc (uint32 budget @ registers:0x0000000000000010:4) → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| budget | uint32 | `registers:0x0000000000000010:4` |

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
<summary>Show 22 instructions and 22 Low P-Code operations</summary>

No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000009600`

```text
registers_0x80:4 = COPY(registers_0x10:4)
```

#### Source address `0x0000000000009601`

```text
registers_0xc0:1 = INT_EQUAL(registers_0x80:4, 0x0:4)
```

#### Source address `0x0000000000009602`

```text
CBRANCH(loc_0x9614, registers_0xc0:1)
```

#### Source address `0x0000000000009603`

```text
registers_0x80:4 = INT_SUB(registers_0x80:4, 0x1:4)
```

#### Source address `0x0000000000009604`

```text
registers_0x90:4 = LOAD<data>(status:8)
```

#### Source address `0x0000000000009605`

```text
registers_0x98:4 = LOAD<data>(status:8)
```

#### Source address `0x0000000000009606`

```text
registers_0xa0:4 = INT_AND(registers_0x90:4, 0x1:4)
```

#### Source address `0x0000000000009607`

```text
registers_0xa8:4 = INT_AND(registers_0x98:4, 0x2:4)
```

#### Source address `0x0000000000009608`

```text
registers_0xb0:1 = INT_NOTEQUAL(registers_0xa0:4, 0x0:4)
```

#### Source address `0x0000000000009609`

```text
registers_0xb8:1 = INT_NOTEQUAL(registers_0xa8:4, 0x0:4)
```

#### Source address `0x000000000000960a`

```text
registers_0xc0:1 = BOOL_AND(registers_0xb0:1, registers_0xb8:1)
```

#### Source address `0x000000000000960b`

```text
CBRANCH(loc_0x960d, registers_0xc0:1)
```

#### Source address `0x000000000000960c`

```text
BRANCH(loc_0x9601)
```

#### Source address `0x000000000000960d`

```text
registers_0xc8:4 = LOAD<data>(data_register:8)
```

#### Source address `0x000000000000960e`

```text
registers_0xd0:4 = INT_XOR(registers_0x90:4, registers_0x98:4)
```

#### Source address `0x000000000000960f`

```text
STORE<data>(ack:8, registers_0xd0:4)
```

#### Source address `0x0000000000009610`

```text
registers_0xd8:4 = LOAD<data>(status:8)
```

#### Source address `0x0000000000009611`

```text
registers_0xe0:4 = INT_XOR(registers_0xc8:4, registers_0xd8:4)
```

#### Source address `0x0000000000009612`

```text
registers_0x0:4 = COPY(registers_0xe0:4)
```

#### Source address `0x0000000000009613`

```text
RETURN(0x0:8)
```

#### Source address `0x0000000000009614`

```text
registers_0x0:4 = COPY(0x0:4)
```

#### Source address `0x0000000000009615`

```text
RETURN(0x0:8)
```

</details>

## Decompiled C

```c

uint32 generic_lowpcode_cc poll_device(uint32 budget)

{
  uint4 uVar1;
  uint4 uVar2;
  uint4 uVar3;

  do {
    if (budget == 0) {
      return 0;
    }
    budget = budget - 1;
    uVar1 = status;
    uVar2 = status;
  } while ((uVar1 & 1) == 0 || (uVar2 & 2) == 0);
  uVar3 = data_register;
  ack = uVar1 ^ uVar2;
  uVar1 = status;
  return uVar3 ^ uVar1;
}
```

## High P-Code SSA graph

Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.

<details>
<summary>Show Mermaid SSA graph</summary>

```mermaid
flowchart LR
  vn_2["v2 · registers:0xc0 · 1 bytes"]
  vn_4["v4 · 0x0 · 4 bytes"]
  vn_5["v5 · program:0x9614 · 1 bytes"]
  vn_7["v7 · registers:0x80 · 4 bytes · budget"]
  vn_16["v16 · registers:0xa0 · 4 bytes"]
  vn_18["v18 · 0x1 · 4 bytes"]
  vn_19["v19 · registers:0xa8 · 4 bytes"]
  vn_21["v21 · 0x2 · 4 bytes"]
  vn_22["v22 · registers:0xb0 · 1 bytes"]
  vn_24["v24 · 0x0 · 4 bytes"]
  vn_25["v25 · registers:0xb8 · 1 bytes"]
  vn_27["v27 · 0x0 · 4 bytes"]
  vn_31["v31 · program:0x960d · 1 bytes"]
  vn_37["v37 · registers:0xd0 · 4 bytes"]
  vn_46["v46 · registers:0xe0 · 4 bytes"]
  vn_49["v49 · registers:0x0 · 4 bytes"]
  vn_51["v51 · 0x0 · 8 bytes"]
  vn_52["v52 · registers:0x0 · 4 bytes"]
  vn_53["v53 · 0x0 · 4 bytes"]
  vn_54["v54 · 0x0 · 8 bytes"]
  vn_57["v57 · registers:0x10 · 4 bytes · budget"]
  vn_58["v58 · registers:0x80 · 4 bytes · budget"]
  vn_99["v99 · unique_1 · 4 bytes · uVar1"]
  vn_100["v100 · 0x10000001 · 4 bytes"]
  vn_101["v101 · data:0x2000 · 1 bytes"]
  vn_102["v102 · unique_2 · 4 bytes · uVar2"]
  vn_103["v103 · 0x10000001 · 4 bytes"]
  vn_104["v104 · data:0x2000 · 1 bytes"]
  vn_105["v105 · unique_3 · 4 bytes · uVar1"]
  vn_106["v106 · 0x10000001 · 4 bytes"]
  vn_107["v107 · data:0x2000 · 1 bytes"]
  vn_108["v108 · unique_4 · 4 bytes · uVar3"]
  vn_109["v109 · 0x10000001 · 4 bytes"]
  vn_110["v110 · data:0x2010 · 1 bytes"]
  vn_111["v111 · 0x10000002 · 4 bytes"]
  vn_112["v112 · data:0x2014 · 1 bytes"]
  vn_114["v114 · unique_5 · 1 bytes"]
  vn_117["v117 · 0x1 · 4 bytes"]
  op_1{"op 1 · == · 0x0000000000009601 · block 1"}
  vn_58 -->|"in 0"| op_1
  vn_4 -->|"in 1"| op_1
  op_1 -->|out| vn_2
  op_2{"op 2 · goto · 0x0000000000009602 · block 1"}
  vn_5 -->|"in 0"| op_2
  vn_2 -->|"in 1"| op_2
  op_3{"op 3 · - · 0x0000000000009603 · block 3"}
  vn_58 -->|"in 0"| op_3
  vn_117 -->|"in 1"| op_3
  op_3 -->|out| vn_7
  op_6{"op 6 · &amp; · 0x0000000000009606 · block 3"}
  vn_99 -->|"in 0"| op_6
  vn_18 -->|"in 1"| op_6
  op_6 -->|out| vn_16
  op_7{"op 7 · &amp; · 0x0000000000009607 · block 3"}
  vn_102 -->|"in 0"| op_7
  vn_21 -->|"in 1"| op_7
  op_7 -->|out| vn_19
  op_8{"op 8 · == · 0x0000000000009608 · block 3"}
  vn_16 -->|"in 0"| op_8
  vn_24 -->|"in 1"| op_8
  op_8 -->|out| vn_22
  op_9{"op 9 · == · 0x0000000000009609 · block 3"}
  vn_19 -->|"in 0"| op_9
  vn_27 -->|"in 1"| op_9
  op_9 -->|out| vn_25
  op_11{"op 11 · goto · 0x000000000000960b · block 3"}
  vn_31 -->|"in 0"| op_11
  vn_114 -->|"in 1"| op_11
  op_14{"op 14 · ^ · 0x000000000000960e · block 4"}
  vn_99 -->|"in 0"| op_14
  vn_102 -->|"in 1"| op_14
  op_14 -->|out| vn_37
  op_17{"op 17 · ^ · 0x0000000000009611 · block 4"}
  vn_108 -->|"in 0"| op_17
  vn_105 -->|"in 1"| op_17
  op_17 -->|out| vn_46
  op_18{"op 18 · copy · 0x0000000000009612 · block 4"}
  vn_46 -->|"in 0"| op_18
  op_18 -->|out| vn_49
  op_19{"op 19 · return · 0x0000000000009613 · block 4"}
  vn_51 -->|"in 0"| op_19
  vn_49 -->|"in 1"| op_19
  op_20{"op 20 · copy · 0x0000000000009614 · block 2"}
  vn_53 -->|"in 0"| op_20
  op_20 -->|out| vn_52
  op_21{"op 21 · return · 0x0000000000009615 · block 2"}
  vn_54 -->|"in 0"| op_21
  vn_52 -->|"in 1"| op_21
  op_22{"op 22 · MULTIEQUAL · 0x0000000000009601 · block 1"}
  vn_57 -->|"in 0 from block 0 / out 0 / in 0"| op_22
  vn_7 -->|"in 1 from block 3 / out 1 / in 1"| op_22
  op_22 -->|out| vn_58
  op_31{"op 31 · syscall · 0x0000000000009604 · block 3"}
  vn_100 -->|"in 0"| op_31
  vn_101 -->|"in 1"| op_31
  op_31 -->|out| vn_99
  op_32{"op 32 · syscall · 0x0000000000009605 · block 3"}
  vn_103 -->|"in 0"| op_32
  vn_104 -->|"in 1"| op_32
  op_32 -->|out| vn_102
  op_33{"op 33 · syscall · 0x0000000000009610 · block 4"}
  vn_106 -->|"in 0"| op_33
  vn_107 -->|"in 1"| op_33
  op_33 -->|out| vn_105
  op_34{"op 34 · syscall · 0x000000000000960d · block 4"}
  vn_109 -->|"in 0"| op_34
  vn_110 -->|"in 1"| op_34
  op_34 -->|out| vn_108
  op_35{"op 35 · syscall · 0x000000000000960f · block 4"}
  vn_111 -->|"in 0"| op_35
  vn_112 -->|"in 1"| op_35
  vn_37 -->|"in 2"| op_35
  op_36{"op 36 · || · 0x000000000000960b · block 3"}
  vn_22 -->|"in 0"| op_36
  vn_25 -->|"in 1"| op_36
  op_36 -->|out| vn_114
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_2 varnode
  class vn_4 varnode
  class vn_5 varnode
  class vn_7 varnode
  class vn_16 varnode
  class vn_18 varnode
  class vn_19 varnode
  class vn_21 varnode
  class vn_22 varnode
  class vn_24 varnode
  class vn_25 varnode
  class vn_27 varnode
  class vn_31 varnode
  class vn_37 varnode
  class vn_46 varnode
  class vn_49 varnode
  class vn_51 varnode
  class vn_52 varnode
  class vn_53 varnode
  class vn_54 varnode
  class vn_57 varnode
  class vn_58 varnode
  class vn_99 varnode
  class vn_100 varnode
  class vn_101 varnode
  class vn_102 varnode
  class vn_103 varnode
  class vn_104 varnode
  class vn_105 varnode
  class vn_106 varnode
  class vn_107 varnode
  class vn_108 varnode
  class vn_109 varnode
  class vn_110 varnode
  class vn_111 varnode
  class vn_112 varnode
  class vn_114 varnode
  class vn_117 varnode
  class op_1 operation
  class op_2 operation
  class op_3 operation
  class op_6 operation
  class op_7 operation
  class op_8 operation
  class op_9 operation
  class op_11 operation
  class op_14 operation
  class op_17 operation
  class op_18 operation
  class op_19 operation
  class op_20 operation
  class op_21 operation
  class op_22 operation
  class op_31 operation
  class op_32 operation
  class op_33 operation
  class op_34 operation
  class op_35 operation
  class op_36 operation
```

</details>

## Raw clang markup

<details>
<summary>Show original XML markup</summary>

_No raw Clang markup was returned._

</details>

---
