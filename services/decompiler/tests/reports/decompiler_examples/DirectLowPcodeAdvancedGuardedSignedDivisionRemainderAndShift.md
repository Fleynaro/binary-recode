# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeAdvancedGuardedSignedDivisionRemainderAndShift`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeAdvancedGuardedSignedDivisionRemainderAndShift

> Ordered guards protect signed division, remainder and shift.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeAdvancedGuardedSignedDivisionRemainderAndShift` |
| Entry | `0x0000000000008e00` |
| Function interval (end exclusive) | `[0x0000000000008e00, 0x0000000000008e1e)` |
| Input size | 30 P-Code operations |
| Provider source records | 30 |
| Direct Low P-Code operations | 30 |
| Native SSA operations / Varnodes | 30 / 49 |
| CFG blocks | 1 |
| Input context | Direct generic 64-bit P-Code provider; Sleigh was bypassed |
| C output size | 478 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000008e00`
- **Function interval (end exclusive):** `[0x0000000000008e00, 0x0000000000008e1e)`
- **Provider context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000008e00`

```text
STORE<data>(registers:0x0000000000000028:8, const:0x0000000000000000:1)
```

#### Source address `0x0000000000008e01`

```text
registers:0x0000000000000080:1 = INT_EQUAL(registers:0x0000000000000010:8, const:0x0000000000000000:8)
```

#### Source address `0x0000000000008e02`

```text
CBRANCH(program:0x0000000000008e12:8, registers:0x0000000000000080:1)
```

#### Source address `0x0000000000008e03`

```text
registers:0x0000000000000088:4 = LOAD<data>(registers:0x0000000000000010:8)
```

#### Source address `0x0000000000008e04`

```text
registers:0x0000000000000080:1 = INT_EQUAL(registers:0x0000000000000018:4, const:0x0000000000000000:4)
```

#### Source address `0x0000000000008e05`

```text
CBRANCH(program:0x0000000000008e15:8, registers:0x0000000000000080:1)
```

#### Source address `0x0000000000008e06`

```text
registers:0x00000000000000b0:1 = INT_EQUAL(registers:0x0000000000000088:4, const:0x0000000080000000:4)
```

#### Source address `0x0000000000008e07`

```text
registers:0x00000000000000b8:1 = INT_EQUAL(registers:0x0000000000000018:4, const:0x00000000ffffffff:4)
```

#### Source address `0x0000000000008e08`

```text
registers:0x0000000000000080:1 = BOOL_AND(registers:0x00000000000000b0:1, registers:0x00000000000000b8:1)
```

#### Source address `0x0000000000008e09`

```text
CBRANCH(program:0x0000000000008e18:8, registers:0x0000000000000080:1)
```

#### Source address `0x0000000000008e0a`

```text
registers:0x0000000000000080:1 = INT_LESSEQUAL(const:0x0000000000000020:4, registers:0x0000000000000020:4)
```

#### Source address `0x0000000000008e0b`

```text
CBRANCH(program:0x0000000000008e1b:8, registers:0x0000000000000080:1)
```

#### Source address `0x0000000000008e0c`

```text
registers:0x0000000000000090:4 = INT_SDIV(registers:0x0000000000000088:4, registers:0x0000000000000018:4)
```

#### Source address `0x0000000000008e0d`

```text
registers:0x0000000000000098:4 = INT_SREM(registers:0x0000000000000088:4, registers:0x0000000000000018:4)
```

#### Source address `0x0000000000008e0e`

```text
registers:0x00000000000000a0:4 = INT_LEFT(registers:0x0000000000000090:4, registers:0x0000000000000020:4)
```

#### Source address `0x0000000000008e0f`

```text
registers:0x00000000000000a8:4 = INT_XOR(registers:0x00000000000000a0:4, registers:0x0000000000000098:4)
```

#### Source address `0x0000000000008e10`

```text
registers:0x0000000000000000:4 = COPY(registers:0x00000000000000a8:4)
```

#### Source address `0x0000000000008e11`

```text
RETURN(const:0x0000000000000000:8)
```

#### Source address `0x0000000000008e12`

```text
STORE<data>(registers:0x0000000000000028:8, const:0x0000000000000001:1)
```

#### Source address `0x0000000000008e13`

```text
registers:0x0000000000000000:4 = COPY(const:0x0000000000000000:4)
```

#### Source address `0x0000000000008e14`

```text
RETURN(const:0x0000000000000000:8)
```

#### Source address `0x0000000000008e15`

```text
STORE<data>(registers:0x0000000000000028:8, const:0x0000000000000002:1)
```

#### Source address `0x0000000000008e16`

```text
registers:0x0000000000000000:4 = COPY(const:0x0000000000000000:4)
```

#### Source address `0x0000000000008e17`

```text
RETURN(const:0x0000000000000000:8)
```

#### Source address `0x0000000000008e18`

```text
STORE<data>(registers:0x0000000000000028:8, const:0x0000000000000003:1)
```

#### Source address `0x0000000000008e19`

```text
registers:0x0000000000000000:4 = COPY(const:0x0000000000000000:4)
```

#### Source address `0x0000000000008e1a`

```text
RETURN(const:0x0000000000000000:8)
```

#### Source address `0x0000000000008e1b`

```text
STORE<data>(registers:0x0000000000000028:8, const:0x0000000000000004:1)
```

#### Source address `0x0000000000008e1c`

```text
registers:0x0000000000000000:4 = COPY(const:0x0000000000000000:4)
```

#### Source address `0x0000000000008e1d`

```text
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint32 |
| Calling convention | generic_lowpcode_cc |
| Full prototype | uint32 generic_lowpcode_cc (int32_t * input @ registers:0x0000000000000010:8, int32 divisor @ registers:0x0000000000000018:4, uint32 shift @ registers:0x0000000000000020:4, uint8_t * status @ registers:0x0000000000000028:8) → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| input | int32_t * | `registers:0x0000000000000010:8` |
| divisor | int32 | `registers:0x0000000000000018:4` |
| shift | uint32 | `registers:0x0000000000000020:4` |
| status | uint8_t * | `registers:0x0000000000000028:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| int32 | 4 bytes | signed integer | true | _no additional definition_ |
| int32_t * | 8 bytes | pointer | false | Element type: int32 |
| uint32 | 4 bytes | unsigned integer | false | _no additional definition_ |
| uint8_t | 1 bytes | unsigned integer | false | _no additional definition_ |
| uint8_t * | 8 bytes | pointer | false | Element type: uint8_t |

## Low P-Code (direct provider input)

This is the canonical provider input before native high-level analysis.

```text
0
Basic Block 0 0x00008e00-0x00008e02
0x00008e00:0:	*(data,A3(free)) = #0x0:1
0x00008e01:1:	V128:1(0x00008e01:1) = A0(free) == #0x0
0x00008e02:2:	goto Block_0:0x00008e12 if (V128:1(free) != 0) else Block_0:0x00008e03
Basic Block 0 0x00008e03-0x00008e05
0x00008e03:3:	V136:4(0x00008e03:3) = *(data,A0(free))
0x00008e04:4:	V128:1(0x00008e04:4) = A1:4(free) == #0x0:4
0x00008e05:5:	goto Block_0:0x00008e15 if (V128:1(free) != 0) else Block_0:0x00008e06
Basic Block 0 0x00008e06-0x00008e09
0x00008e06:6:	V176:1(0x00008e06:6) = V136:4(free) == #0x80000000:4
0x00008e07:7:	V184:1(0x00008e07:7) = A1:4(free) == #0xffffffff:4
0x00008e08:8:	V128:1(0x00008e08:8) = V176:1(free) && V184:1(free)
0x00008e09:9:	goto Block_0:0x00008e18 if (V128:1(free) != 0) else Block_0:0x00008e0a
Basic Block 0 0x00008e0a-0x00008e0b
0x00008e0a:a:	V128:1(0x00008e0a:a) = #0x20:4 <= A2:4(free)
0x00008e0b:b:	goto Block_0:0x00008e1b if (V128:1(free) != 0) else Block_0:0x00008e0c
Basic Block 0 0x00008e0c-0x00008e11
0x00008e0c:c:	V144:4(0x00008e0c:c) = V136:4(free) s/ A1:4(free)
0x00008e0d:d:	V152:4(0x00008e0d:d) = V136:4(free) s% A1:4(free)
0x00008e0e:e:	V160:4(0x00008e0e:e) = V144:4(free) << A2:4(free)
0x00008e0f:f:	V168:4(0x00008e0f:f) = V160:4(free) ^ V152:4(free)
0x00008e10:10:	RRET:4(0x00008e10:10) = V168:4(free)
0x00008e11:11:	return(#0x0)
Basic Block 0 0x00008e1b-0x00008e1d
0x00008e1b:12:	*(data,A3(free)) = #0x4:1
0x00008e1c:13:	RRET:4(0x00008e1c:13) = #0x0:4
0x00008e1d:14:	return(#0x0)
Basic Block 0 0x00008e18-0x00008e1a
0x00008e18:15:	*(data,A3(free)) = #0x3:1
0x00008e19:16:	RRET:4(0x00008e19:16) = #0x0:4
0x00008e1a:17:	return(#0x0)
Basic Block 0 0x00008e15-0x00008e17
0x00008e15:18:	*(data,A3(free)) = #0x2:1
0x00008e16:19:	RRET:4(0x00008e16:19) = #0x0:4
0x00008e17:1a:	return(#0x0)
Basic Block 0 0x00008e12-0x00008e14
0x00008e12:1b:	*(data,A3(free)) = #0x1:1
0x00008e13:1c:	RRET:4(0x00008e13:1c) = #0x0:4
0x00008e14:1d:	return(#0x0)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000008e00–0x0000000000008e1d · 30 instructions&lt;br/&gt;LOW_PCODE RETURN"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000008e00–0x0000000000008e1d` | 30 | `LOW_PCODE RETURN` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  If (no exit) block 0
    List block 0
      If block 0
        List block 0
          If block 0
            Basic Block 0 0x00008e00-0x00008e02
            Basic Block 1 0x00008e12-0x00008e14
          Basic Block 2 0x00008e03-0x00008e05
        Basic Block 3 0x00008e15-0x00008e17
      List block 4
        If block 4
          Basic Block 4 0x00008e06-0x00008e09
          Basic Block 5 0x00008e18-0x00008e1a
        Basic Block 6 0x00008e0a-0x00008e0b
    Basic Block 8 0x00008e0c-0x00008e11
    Basic Block 7 0x00008e1b-0x00008e1d
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000008e00"]
  high_block_1["High block 1 · 0x0000000000008e12"]
  high_block_2["High block 2 · 0x0000000000008e03"]
  high_block_3["High block 3 · 0x0000000000008e15"]
  high_block_4["High block 4 · 0x0000000000008e06"]
  high_block_5["High block 5 · 0x0000000000008e18"]
  high_block_6["High block 6 · 0x0000000000008e0a"]
  high_block_7["High block 7 · 0x0000000000008e1b"]
  high_block_8["High block 8 · 0x0000000000008e0c"]
  high_block_0 -->|"out 0 / in 0"| high_block_2
  high_block_0 -->|"out 1 / in 0"| high_block_1
  high_block_2 -->|"out 0 / in 0"| high_block_4
  high_block_2 -->|"out 1 / in 0"| high_block_3
  high_block_4 -->|"out 0 / in 0"| high_block_6
  high_block_4 -->|"out 1 / in 0"| high_block_5
  high_block_6 -->|"out 0 / in 0"| high_block_7
  high_block_6 -->|"out 1 / in 0"| high_block_8
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `program` | `0x0000000000008e00` |
| 1 | `program` | `0x0000000000008e12` |
| 2 | `program` | `0x0000000000008e03` |
| 3 | `program` | `0x0000000000008e15` |
| 4 | `program` | `0x0000000000008e06` |
| 5 | `program` | `0x0000000000008e18` |
| 6 | `program` | `0x0000000000008e0a` |
| 7 | `program` | `0x0000000000008e1b` |
| 8 | `program` | `0x0000000000008e0c` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 2 | 0 | 0 | _none_ |
| 0 | 1 | 1 | 0 | _none_ |
| 2 | 4 | 0 | 0 | _none_ |
| 2 | 3 | 1 | 0 | _none_ |
| 4 | 6 | 0 | 0 | _none_ |
| 4 | 5 | 1 | 0 | _none_ |
| 6 | 7 | 0 | 0 | _none_ |
| 6 | 8 | 1 | 0 | _none_ |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_0["v0 · const:native_object_1 · 8 bytes"]
  vn_2["v2 · const:0x0000000000000000 · 1 bytes"]
  vn_3["v3 · registers:0x0000000000000080 · 1 bytes"]
  vn_5["v5 · const:0x0000000000000000 · 8 bytes"]
  vn_6["v6 · program:0x0000000000008e12 · 1 bytes"]
  vn_8["v8 · registers:0x0000000000000088 · 4 bytes · iVar1"]
  vn_9["v9 · const:native_object_1 · 8 bytes"]
  vn_11["v11 · registers:0x0000000000000080 · 1 bytes"]
  vn_13["v13 · const:0x0000000000000000 · 4 bytes"]
  vn_14["v14 · program:0x0000000000008e15 · 1 bytes"]
  vn_16["v16 · registers:0x00000000000000b0 · 1 bytes"]
  vn_18["v18 · const:0x0000000080000000 · 4 bytes"]
  vn_19["v19 · registers:0x00000000000000b8 · 1 bytes"]
  vn_21["v21 · const:0x00000000ffffffff · 4 bytes"]
  vn_22["v22 · registers:0x0000000000000080 · 1 bytes"]
  vn_25["v25 · program:0x0000000000008e18 · 1 bytes"]
  vn_27["v27 · registers:0x0000000000000080 · 1 bytes"]
  vn_30["v30 · program:0x0000000000008e1b · 1 bytes"]
  vn_32["v32 · registers:0x0000000000000090 · 4 bytes"]
  vn_35["v35 · registers:0x0000000000000098 · 4 bytes"]
  vn_38["v38 · registers:0x00000000000000a0 · 4 bytes"]
  vn_41["v41 · registers:0x00000000000000a8 · 4 bytes"]
  vn_44["v44 · registers:0x0000000000000000 · 4 bytes"]
  vn_46["v46 · const:0x0000000000000000 · 8 bytes"]
  vn_47["v47 · const:native_object_1 · 8 bytes"]
  vn_49["v49 · const:0x0000000000000004 · 1 bytes"]
  vn_50["v50 · registers:0x0000000000000000 · 4 bytes"]
  vn_51["v51 · const:0x0000000000000000 · 4 bytes"]
  vn_52["v52 · const:0x0000000000000000 · 8 bytes"]
  vn_53["v53 · const:native_object_1 · 8 bytes"]
  vn_55["v55 · const:0x0000000000000003 · 1 bytes"]
  vn_56["v56 · registers:0x0000000000000000 · 4 bytes"]
  vn_57["v57 · const:0x0000000000000000 · 4 bytes"]
  vn_58["v58 · const:0x0000000000000000 · 8 bytes"]
  vn_59["v59 · const:native_object_1 · 8 bytes"]
  vn_61["v61 · const:0x0000000000000002 · 1 bytes"]
  vn_62["v62 · registers:0x0000000000000000 · 4 bytes"]
  vn_63["v63 · const:0x0000000000000000 · 4 bytes"]
  vn_64["v64 · const:0x0000000000000000 · 8 bytes"]
  vn_65["v65 · const:native_object_1 · 8 bytes"]
  vn_67["v67 · const:0x0000000000000001 · 1 bytes"]
  vn_68["v68 · registers:0x0000000000000000 · 4 bytes"]
  vn_69["v69 · const:0x0000000000000000 · 4 bytes"]
  vn_70["v70 · const:0x0000000000000000 · 8 bytes"]
  vn_76["v76 · registers:0x0000000000000010 · 8 bytes · input"]
  vn_77["v77 · registers:0x0000000000000018 · 4 bytes · divisor"]
  vn_78["v78 · registers:0x0000000000000020 · 4 bytes · shift"]
  vn_79["v79 · registers:0x0000000000000028 · 8 bytes · status"]
  vn_85["v85 · const:0x0000000000000020 · 4 bytes"]
  op_0{"op 0 · store · 0x0000000000008e00"}
  vn_0 -->|in 0| op_0
  vn_79 -->|in 1| op_0
  vn_2 -->|in 2| op_0
  op_1{"op 1 · == · 0x0000000000008e01"}
  vn_76 -->|in 0| op_1
  vn_5 -->|in 1| op_1
  op_1 -->|out| vn_3
  op_2{"op 2 · goto · 0x0000000000008e02"}
  vn_6 -->|in 0| op_2
  vn_3 -->|in 1| op_2
  op_3{"op 3 · load · 0x0000000000008e03"}
  vn_9 -->|in 0| op_3
  vn_76 -->|in 1| op_3
  op_3 -->|out| vn_8
  op_4{"op 4 · == · 0x0000000000008e04"}
  vn_77 -->|in 0| op_4
  vn_13 -->|in 1| op_4
  op_4 -->|out| vn_11
  op_5{"op 5 · goto · 0x0000000000008e05"}
  vn_14 -->|in 0| op_5
  vn_11 -->|in 1| op_5
  op_6{"op 6 · == · 0x0000000000008e06"}
  vn_8 -->|in 0| op_6
  vn_18 -->|in 1| op_6
  op_6 -->|out| vn_16
  op_7{"op 7 · == · 0x0000000000008e07"}
  vn_77 -->|in 0| op_7
  vn_21 -->|in 1| op_7
  op_7 -->|out| vn_19
  op_8{"op 8 · &amp;&amp; · 0x0000000000008e08"}
  vn_16 -->|in 0| op_8
  vn_19 -->|in 1| op_8
  op_8 -->|out| vn_22
  op_9{"op 9 · goto · 0x0000000000008e09"}
  vn_25 -->|in 0| op_9
  vn_22 -->|in 1| op_9
  op_10{"op 10 · &lt; · 0x0000000000008e0a"}
  vn_78 -->|in 0| op_10
  vn_85 -->|in 1| op_10
  op_10 -->|out| vn_27
  op_11{"op 11 · goto · 0x0000000000008e0b"}
  vn_30 -->|in 0| op_11
  vn_27 -->|in 1| op_11
  op_12{"op 12 · / · 0x0000000000008e0c"}
  vn_8 -->|in 0| op_12
  vn_77 -->|in 1| op_12
  op_12 -->|out| vn_32
  op_13{"op 13 · % · 0x0000000000008e0d"}
  vn_8 -->|in 0| op_13
  vn_77 -->|in 1| op_13
  op_13 -->|out| vn_35
  op_14{"op 14 · &lt;&lt; · 0x0000000000008e0e"}
  vn_32 -->|in 0| op_14
  vn_78 -->|in 1| op_14
  op_14 -->|out| vn_38
  op_15{"op 15 · ^ · 0x0000000000008e0f"}
  vn_38 -->|in 0| op_15
  vn_35 -->|in 1| op_15
  op_15 -->|out| vn_41
  op_16{"op 16 · copy · 0x0000000000008e10"}
  vn_41 -->|in 0| op_16
  op_16 -->|out| vn_44
  op_17{"op 17 · return · 0x0000000000008e11"}
  vn_46 -->|in 0| op_17
  vn_44 -->|in 1| op_17
  op_18{"op 18 · store · 0x0000000000008e1b"}
  vn_47 -->|in 0| op_18
  vn_79 -->|in 1| op_18
  vn_49 -->|in 2| op_18
  op_19{"op 19 · copy · 0x0000000000008e1c"}
  vn_51 -->|in 0| op_19
  op_19 -->|out| vn_50
  op_20{"op 20 · return · 0x0000000000008e1d"}
  vn_52 -->|in 0| op_20
  vn_50 -->|in 1| op_20
  op_21{"op 21 · store · 0x0000000000008e18"}
  vn_53 -->|in 0| op_21
  vn_79 -->|in 1| op_21
  vn_55 -->|in 2| op_21
  op_22{"op 22 · copy · 0x0000000000008e19"}
  vn_57 -->|in 0| op_22
  op_22 -->|out| vn_56
  op_23{"op 23 · return · 0x0000000000008e1a"}
  vn_58 -->|in 0| op_23
  vn_56 -->|in 1| op_23
  op_24{"op 24 · store · 0x0000000000008e15"}
  vn_59 -->|in 0| op_24
  vn_79 -->|in 1| op_24
  vn_61 -->|in 2| op_24
  op_25{"op 25 · copy · 0x0000000000008e16"}
  vn_63 -->|in 0| op_25
  op_25 -->|out| vn_62
  op_26{"op 26 · return · 0x0000000000008e17"}
  vn_64 -->|in 0| op_26
  vn_62 -->|in 1| op_26
  op_27{"op 27 · store · 0x0000000000008e12"}
  vn_65 -->|in 0| op_27
  vn_79 -->|in 1| op_27
  vn_67 -->|in 2| op_27
  op_28{"op 28 · copy · 0x0000000000008e13"}
  vn_69 -->|in 0| op_28
  op_28 -->|out| vn_68
  op_29{"op 29 · return · 0x0000000000008e14"}
  vn_70 -->|in 0| op_29
  vn_68 -->|in 1| op_29
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_2 varnode
  class vn_3 varnode
  class vn_5 varnode
  class vn_6 varnode
  class vn_8 varnode
  class vn_9 varnode
  class vn_11 varnode
  class vn_13 varnode
  class vn_14 varnode
  class vn_16 varnode
  class vn_18 varnode
  class vn_19 varnode
  class vn_21 varnode
  class vn_22 varnode
  class vn_25 varnode
  class vn_27 varnode
  class vn_30 varnode
  class vn_32 varnode
  class vn_35 varnode
  class vn_38 varnode
  class vn_41 varnode
  class vn_44 varnode
  class vn_46 varnode
  class vn_47 varnode
  class vn_49 varnode
  class vn_50 varnode
  class vn_51 varnode
  class vn_52 varnode
  class vn_53 varnode
  class vn_55 varnode
  class vn_56 varnode
  class vn_57 varnode
  class vn_58 varnode
  class vn_59 varnode
  class vn_61 varnode
  class vn_62 varnode
  class vn_63 varnode
  class vn_64 varnode
  class vn_65 varnode
  class vn_67 varnode
  class vn_68 varnode
  class vn_69 varnode
  class vn_70 varnode
  class vn_76 varnode
  class vn_77 varnode
  class vn_78 varnode
  class vn_79 varnode
  class vn_85 varnode
  class op_0 operation
  class op_1 operation
  class op_2 operation
  class op_3 operation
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
```

- **Operations:** 30
- **Varnodes:** 49

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 0 | `0x0000000000008e00` | `store` | 0 | v0, v79, v2 | _none_ |
| 1 | `0x0000000000008e01` | `==` | 0 | v76, v5 | v3 |
| 2 | `0x0000000000008e02` | `goto` | 0 | v6, v3 | _none_ |
| 3 | `0x0000000000008e03` | `load` | 2 | v9, v76 | v8 |
| 4 | `0x0000000000008e04` | `==` | 2 | v77, v13 | v11 |
| 5 | `0x0000000000008e05` | `goto` | 2 | v14, v11 | _none_ |
| 6 | `0x0000000000008e06` | `==` | 4 | v8, v18 | v16 |
| 7 | `0x0000000000008e07` | `==` | 4 | v77, v21 | v19 |
| 8 | `0x0000000000008e08` | `&&` | 4 | v16, v19 | v22 |
| 9 | `0x0000000000008e09` | `goto` | 4 | v25, v22 | _none_ |
| 10 | `0x0000000000008e0a` | `<` | 6 | v78, v85 | v27 |
| 11 | `0x0000000000008e0b` | `goto` | 6 | v30, v27 | _none_ |
| 12 | `0x0000000000008e0c` | `/` | 8 | v8, v77 | v32 |
| 13 | `0x0000000000008e0d` | `%` | 8 | v8, v77 | v35 |
| 14 | `0x0000000000008e0e` | `<<` | 8 | v32, v78 | v38 |
| 15 | `0x0000000000008e0f` | `^` | 8 | v38, v35 | v41 |
| 16 | `0x0000000000008e10` | `copy` | 8 | v41 | v44 |
| 17 | `0x0000000000008e11` | `return` | 8 | v46, v44 | _none_ |
| 18 | `0x0000000000008e1b` | `store` | 7 | v47, v79, v49 | _none_ |
| 19 | `0x0000000000008e1c` | `copy` | 7 | v51 | v50 |
| 20 | `0x0000000000008e1d` | `return` | 7 | v52, v50 | _none_ |
| 21 | `0x0000000000008e18` | `store` | 5 | v53, v79, v55 | _none_ |
| 22 | `0x0000000000008e19` | `copy` | 5 | v57 | v56 |
| 23 | `0x0000000000008e1a` | `return` | 5 | v58, v56 | _none_ |
| 24 | `0x0000000000008e15` | `store` | 3 | v59, v79, v61 | _none_ |
| 25 | `0x0000000000008e16` | `copy` | 3 | v63 | v62 |
| 26 | `0x0000000000008e17` | `return` | 3 | v64, v62 | _none_ |
| 27 | `0x0000000000008e12` | `store` | 1 | v65, v79, v67 | _none_ |
| 28 | `0x0000000000008e13` | `copy` | 1 | v69 | v68 |
| 29 | `0x0000000000008e14` | `return` | 1 | v70, v68 | _none_ |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v0 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v2 | `const:0x0000000000000000` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v3 | `registers:0x0000000000000080` | 1 bytes | _temporary / unnamed_ | 1 |
| v5 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v6 | `program:0x0000000000008e12` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v8 | `registers:0x0000000000000088` | 4 bytes | iVar1 | 3 |
| v9 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v11 | `registers:0x0000000000000080` | 1 bytes | _temporary / unnamed_ | 4 |
| v13 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v14 | `program:0x0000000000008e15` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v16 | `registers:0x00000000000000b0` | 1 bytes | _temporary / unnamed_ | 6 |
| v18 | `const:0x0000000080000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v19 | `registers:0x00000000000000b8` | 1 bytes | _temporary / unnamed_ | 7 |
| v21 | `const:0x00000000ffffffff` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v22 | `registers:0x0000000000000080` | 1 bytes | _temporary / unnamed_ | 8 |
| v25 | `program:0x0000000000008e18` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v27 | `registers:0x0000000000000080` | 1 bytes | _temporary / unnamed_ | 10 |
| v30 | `program:0x0000000000008e1b` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v32 | `registers:0x0000000000000090` | 4 bytes | _temporary / unnamed_ | 12 |
| v35 | `registers:0x0000000000000098` | 4 bytes | _temporary / unnamed_ | 13 |
| v38 | `registers:0x00000000000000a0` | 4 bytes | _temporary / unnamed_ | 14 |
| v41 | `registers:0x00000000000000a8` | 4 bytes | _temporary / unnamed_ | 15 |
| v44 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 16 |
| v46 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v47 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v49 | `const:0x0000000000000004` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v50 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 19 |
| v51 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v52 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v53 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v55 | `const:0x0000000000000003` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v56 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 22 |
| v57 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v58 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v59 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v61 | `const:0x0000000000000002` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v62 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 25 |
| v63 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v64 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v65 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v67 | `const:0x0000000000000001` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v68 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 28 |
| v69 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v70 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v76 | `registers:0x0000000000000010` | 8 bytes | input | _input / undefined_ |
| v77 | `registers:0x0000000000000018` | 4 bytes | divisor | _input / undefined_ |
| v78 | `registers:0x0000000000000020` | 4 bytes | shift | _input / undefined_ |
| v79 | `registers:0x0000000000000028` | 8 bytes | status | _input / undefined_ |
| v85 | `const:0x0000000000000020` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |

#### Native High P-Code listing

```text
bool = V128:1(0x00008e01:1) implied (consumed=0xff) (internal=<native-object-address>) (create=0x3)
bool = V128:1(0x00008e04:4) implied (consumed=0xff) (internal=<native-object-address>) (create=0xb)
bool = V128:1(0x00008e08:8) implied (consumed=0xff) (internal=<native-object-address>) (create=0x16)
bool = V128:1(0x00008e0a:a) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1b)
bool = V176:1(0x00008e06:6) implied (consumed=0xff) (internal=<native-object-address>) (create=0x10)
bool = V184:1(0x00008e07:7) implied (consumed=0xff) (internal=<native-object-address>) (create=0x13)
code() = p0x00008e12:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x6)
code() = p0x00008e15:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xe)
code() = p0x00008e18:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x19)
code() = p0x00008e1b:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x1e)
int32 * = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5)
int32 * = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4c)
int32 = A1:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4d)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0xd)
int4 = #0x80000000:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x12)
int4 = #0xffffffff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x15)
int4 = RRET:4(0x00008e10:10) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2c)
int4 = V136:4(0x00008e03:3) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x8)
int4 = V144:4(0x00008e0c:c) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x20)
int4 = V152:4(0x00008e0d:d) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x23)
int4 = V160:4(0x00008e0e:e) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x26)
int4 = V168:4(0x00008e0f:f) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x29)
uint32 = A2:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4e)
uint4 = #0x20:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x55)
uint8_t * = A3(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4f)
uint8_t = #0x0:1 (consumed=0xff) (internal=<native-object-address>) (create=0x2)
uint8_t = #0x1:1 (consumed=0xff) (internal=<native-object-address>) (create=0x43)
uint8_t = #0x2:1 (consumed=0xff) (internal=<native-object-address>) (create=0x3d)
uint8_t = #0x3:1 (consumed=0xff) (internal=<native-object-address>) (create=0x37)
uint8_t = #0x4:1 (consumed=0xff) (internal=<native-object-address>) (create=0x31)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x33)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x39)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3f)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x45)
xunknown4 = RRET:4(0x00008e13:1c) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x44)
xunknown4 = RRET:4(0x00008e16:19) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3e)
xunknown4 = RRET:4(0x00008e19:16) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x38)
xunknown4 = RRET:4(0x00008e1c:13) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x32)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2e)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3a)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x40)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x46)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x0)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2f)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x35)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x41)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

uint32 generic_lowpcode_cc
guarded_arithmetic(int32_t * input,int32 divisor,uint32 shift,uint8_t * status)

{
  int4 iVar1;

  *status = 0;
  if (input == (int32_t *)0x0) {
    *status = 1;
    return 0;
  }
  iVar1 = *input;
  if (divisor == 0) {
    *status = 2;
    return 0;
  }
  if (iVar1 == -0x80000000 && divisor == -1) {
    *status = 3;
    return 0;
  }
  if (shift < 0x20) {
    return iVar1 / divisor << shift ^ iVar1 % divisor;
  }
  *status = 4;
  return 0;
}
```

## Additional analysis artifacts

### Local range / native C-AST view

```text
stack: 0-7fffffff
stack: ffffffff80000000-ffffffffffffffff
```

### Native data-flow view

The complete native data-flow dump supplements the structured SSA graph above.

```text
bool = V128:1(0x00008e01:1) implied (consumed=0xff) (internal=<native-object-address>) (create=0x3)
bool = V128:1(0x00008e04:4) implied (consumed=0xff) (internal=<native-object-address>) (create=0xb)
bool = V128:1(0x00008e08:8) implied (consumed=0xff) (internal=<native-object-address>) (create=0x16)
bool = V128:1(0x00008e0a:a) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1b)
bool = V176:1(0x00008e06:6) implied (consumed=0xff) (internal=<native-object-address>) (create=0x10)
bool = V184:1(0x00008e07:7) implied (consumed=0xff) (internal=<native-object-address>) (create=0x13)
code() = p0x00008e12:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x6)
code() = p0x00008e15:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xe)
code() = p0x00008e18:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x19)
code() = p0x00008e1b:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x1e)
int32 * = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5)
int32 * = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4c)
int32 = A1:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4d)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0xd)
int4 = #0x80000000:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x12)
int4 = #0xffffffff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x15)
int4 = RRET:4(0x00008e10:10) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2c)
int4 = V136:4(0x00008e03:3) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x8)
int4 = V144:4(0x00008e0c:c) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x20)
int4 = V152:4(0x00008e0d:d) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x23)
int4 = V160:4(0x00008e0e:e) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x26)
int4 = V168:4(0x00008e0f:f) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x29)
uint32 = A2:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4e)
uint4 = #0x20:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x55)
uint8_t * = A3(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4f)
uint8_t = #0x0:1 (consumed=0xff) (internal=<native-object-address>) (create=0x2)
uint8_t = #0x1:1 (consumed=0xff) (internal=<native-object-address>) (create=0x43)
uint8_t = #0x2:1 (consumed=0xff) (internal=<native-object-address>) (create=0x3d)
uint8_t = #0x3:1 (consumed=0xff) (internal=<native-object-address>) (create=0x37)
uint8_t = #0x4:1 (consumed=0xff) (internal=<native-object-address>) (create=0x31)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x33)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x39)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3f)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x45)
xunknown4 = RRET:4(0x00008e13:1c) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x44)
xunknown4 = RRET:4(0x00008e16:19) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3e)
xunknown4 = RRET:4(0x00008e19:16) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x38)
xunknown4 = RRET:4(0x00008e1c:13) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x32)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2e)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3a)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x40)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x46)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x0)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2f)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x35)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x41)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9)
```

### Native signature-analysis summary

| Fact | Value |
| --- | --- |
| Feature hashes | 0 |
| Overall feature hash | `0x0000000000000000` |
| Direct call targets | _none_ |
| Contains unimplemented behavior | no |
| Contains bad data | no |

#### Individual signature feature hashes

| Index | Hash |
| ---: | --- |
| _none_ |  |

### Cross-representation provenance

| Machine address | Instruction length | P-Code operation IDs | C markup node IDs |
| --- | ---: | --- | --- |
| _provenance capture unavailable_ |  |  |  |

#### Debug instruction-to-C anchors

These debugger-oriented mappings associate each instruction with one source-line anchor; they are separate from the exact native Clang/P-Code provenance above.

| Machine address | Instruction length | C markup anchor | Mapping kind |
| --- | ---: | ---: | --- |
| _debug mapping unavailable_ |  |  |  |

#### Clang markup nodes

| Node | Parent | Statement | Element | Content | Selectable | Primary operation | Operation refs | Varnode | Field offset | Originating machine addresses |
| ---: | ---: | ---: | --- | --- | --- | ---: | --- | ---: | ---: | --- |
| _none_ |  |  |  |  |  |  |  |  |  |  |

---

