# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeAdvancedSignedFlagSaturationBeforeNarrowing`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeAdvancedSignedFlagSaturationBeforeNarrowing

> Two signed overflow flags select 32-bit clamps before a signed-byte clamp.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeAdvancedSignedFlagSaturationBeforeNarrowing` |
| Entry | `0x0000000000008a00` |
| Function interval (end exclusive) | `[0x0000000000008a00, 0x0000000000008a1e)` |
| Input size | 30 P-Code operations |
| Provider source records | 30 |
| Direct Low P-Code operations | 30 |
| Native SSA operations / Varnodes | 30 / 45 |
| CFG blocks | 1 |
| Input context | Direct generic 64-bit P-Code provider; Sleigh was bypassed |
| C output size | 540 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000008a00`
- **Function interval (end exclusive):** `[0x0000000000008a00, 0x0000000000008a1e)`
- **Provider context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000008a00`

```text
registers:0x0000000000000080:4 = INT_ADD(registers:0x0000000000000010:4, registers:0x0000000000000018:4)
```

#### Source address `0x0000000000008a01`

```text
registers:0x0000000000000090:1 = INT_SCARRY(registers:0x0000000000000010:4, registers:0x0000000000000018:4)
```

#### Source address `0x0000000000008a02`

```text
CBRANCH(program:0x0000000000008a04:8, registers:0x0000000000000090:1)
```

#### Source address `0x0000000000008a03`

```text
BRANCH(program:0x0000000000008a09:8)
```

#### Source address `0x0000000000008a04`

```text
registers:0x0000000000000098:1 = INT_SLESS(registers:0x0000000000000010:4, const:0x0000000000000000:4)
```

#### Source address `0x0000000000008a05`

```text
CBRANCH(program:0x0000000000008a08:8, registers:0x0000000000000098:1)
```

#### Source address `0x0000000000008a06`

```text
registers:0x0000000000000080:4 = COPY(const:0x000000007fffffff:4)
```

#### Source address `0x0000000000008a07`

```text
BRANCH(program:0x0000000000008a09:8)
```

#### Source address `0x0000000000008a08`

```text
registers:0x0000000000000080:4 = COPY(const:0x0000000080000000:4)
```

#### Source address `0x0000000000008a09`

```text
registers:0x0000000000000088:4 = INT_SUB(registers:0x0000000000000080:4, registers:0x0000000000000020:4)
```

#### Source address `0x0000000000008a0a`

```text
registers:0x0000000000000090:1 = INT_SBORROW(registers:0x0000000000000080:4, registers:0x0000000000000020:4)
```

#### Source address `0x0000000000008a0b`

```text
CBRANCH(program:0x0000000000008a0d:8, registers:0x0000000000000090:1)
```

#### Source address `0x0000000000008a0c`

```text
BRANCH(program:0x0000000000008a12:8)
```

#### Source address `0x0000000000008a0d`

```text
registers:0x0000000000000098:1 = INT_SLESS(registers:0x0000000000000080:4, const:0x0000000000000000:4)
```

#### Source address `0x0000000000008a0e`

```text
CBRANCH(program:0x0000000000008a11:8, registers:0x0000000000000098:1)
```

#### Source address `0x0000000000008a0f`

```text
registers:0x0000000000000088:4 = COPY(const:0x000000007fffffff:4)
```

#### Source address `0x0000000000008a10`

```text
BRANCH(program:0x0000000000008a12:8)
```

#### Source address `0x0000000000008a11`

```text
registers:0x0000000000000088:4 = COPY(const:0x0000000080000000:4)
```

#### Source address `0x0000000000008a12`

```text
STORE<data>(registers:0x0000000000000028:8, registers:0x0000000000000088:4)
```

#### Source address `0x0000000000008a13`

```text
registers:0x0000000000000098:1 = INT_SLESS(registers:0x0000000000000088:4, const:0x00000000ffffff80:4)
```

#### Source address `0x0000000000008a14`

```text
CBRANCH(program:0x0000000000008a1a:8, registers:0x0000000000000098:1)
```

#### Source address `0x0000000000008a15`

```text
registers:0x0000000000000090:1 = INT_SLESS(const:0x000000000000007f:4, registers:0x0000000000000088:4)
```

#### Source address `0x0000000000008a16`

```text
CBRANCH(program:0x0000000000008a1c:8, registers:0x0000000000000090:1)
```

#### Source address `0x0000000000008a17`

```text
registers:0x00000000000000e0:1 = SUBPIECE(registers:0x0000000000000088:4, const:0x0000000000000000:4)
```

#### Source address `0x0000000000008a18`

```text
registers:0x0000000000000000:1 = COPY(registers:0x00000000000000e0:1)
```

#### Source address `0x0000000000008a19`

```text
RETURN(const:0x0000000000000000:8)
```

#### Source address `0x0000000000008a1a`

```text
registers:0x0000000000000000:1 = COPY(const:0x0000000000000080:1)
```

#### Source address `0x0000000000008a1b`

```text
RETURN(const:0x0000000000000000:8)
```

#### Source address `0x0000000000008a1c`

```text
registers:0x0000000000000000:1 = COPY(const:0x000000000000007f:1)
```

#### Source address `0x0000000000008a1d`

```text
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | int8_t |
| Calling convention | generic_lowpcode_cc |
| Full prototype | int8_t generic_lowpcode_cc (int32 a @ registers:0x0000000000000010:4, int32 b @ registers:0x0000000000000018:4, int32 c @ registers:0x0000000000000020:4, int32_t * wide_out @ registers:0x0000000000000028:8) → registers:0x0000000000000000:1 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| a | int32 | `registers:0x0000000000000010:4` |
| b | int32 | `registers:0x0000000000000018:4` |
| c | int32 | `registers:0x0000000000000020:4` |
| wide_out | int32_t * | `registers:0x0000000000000028:8` |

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
| int8_t | 1 bytes | signed integer | true | _no additional definition_ |

## Low P-Code (direct provider input)

This is the canonical provider input before native high-level analysis.

```text
0
Basic Block 0 0x00008a00-0x00008a02
0x00008a00:0:	V128:4(0x00008a00:0) = A0:4(free) + A1:4(free)
0x00008a01:1:	V144:1(0x00008a01:1) = SCARRY4(A0:4(free),A1:4(free))
0x00008a02:2:	goto Block_0:0x00008a04 if (V144:1(free) != 0) else Block_0:0x00008a03
Basic Block 0 0x00008a03-0x00008a03
0x00008a03:3:	goto Block_0:0x00008a09
Basic Block 0 0x00008a09-0x00008a0b
0x00008a09:4:	V136:4(0x00008a09:4) = V128:4(free) - A2:4(free)
0x00008a0a:5:	V144:1(0x00008a0a:5) = SBORROW4(V128:4(free),A2:4(free))
0x00008a0b:6:	goto Block_0:0x00008a0d if (V144:1(free) != 0) else Block_0:0x00008a0c
Basic Block 0 0x00008a0c-0x00008a0c
0x00008a0c:7:	goto Block_0:0x00008a12
Basic Block 0 0x00008a12-0x00008a14
0x00008a12:8:	*(data,A3(free)) = V136:4(free)
0x00008a13:9:	V152:1(0x00008a13:9) = V136:4(free) s< #0xffffff80:4
0x00008a14:a:	goto Block_0:0x00008a1a if (V152:1(free) != 0) else Block_0:0x00008a15
Basic Block 0 0x00008a15-0x00008a16
0x00008a15:b:	V144:1(0x00008a15:b) = #0x7f:4 s< V136:4(free)
0x00008a16:c:	goto Block_0:0x00008a1c if (V144:1(free) != 0) else Block_0:0x00008a17
Basic Block 0 0x00008a17-0x00008a19
0x00008a17:d:	V224:1(0x00008a17:d) = SUB41(V136:4(free),#0x0:4)
0x00008a18:e:	RRET:1(0x00008a18:e) = V224:1(free)
0x00008a19:f:	return(#0x0)
Basic Block 0 0x00008a1c-0x00008a1d
0x00008a1c:10:	RRET:1(0x00008a1c:10) = #0x7f:1
0x00008a1d:11:	return(#0x0)
Basic Block 0 0x00008a1a-0x00008a1b
0x00008a1a:12:	RRET:1(0x00008a1a:12) = #0x80:1
0x00008a1b:13:	return(#0x0)
Basic Block 0 0x00008a0d-0x00008a0e
0x00008a0d:14:	V152:1(0x00008a0d:14) = V128:4(free) s< #0x0:4
0x00008a0e:15:	goto Block_0:0x00008a11 if (V152:1(free) != 0) else Block_0:0x00008a0f
Basic Block 0 0x00008a0f-0x00008a10
0x00008a0f:16:	V136:4(0x00008a0f:16) = #0x7fffffff:4
0x00008a10:17:	goto Block_0:0x00008a12
Basic Block 0 0x00008a11-0x00008a11
0x00008a11:18:	V136:4(0x00008a11:18) = #0x80000000:4
0x00008a11:   	[ goto Block_0:0x00008a12 ]
Basic Block 0 0x00008a04-0x00008a05
0x00008a04:19:	V152:1(0x00008a04:19) = A0:4(free) s< #0x0:4
0x00008a05:1a:	goto Block_0:0x00008a08 if (V152:1(free) != 0) else Block_0:0x00008a06
Basic Block 0 0x00008a06-0x00008a07
0x00008a06:1b:	V128:4(0x00008a06:1b) = #0x7fffffff:4
0x00008a07:1c:	goto Block_0:0x00008a09
Basic Block 0 0x00008a08-0x00008a08
0x00008a08:1d:	V128:4(0x00008a08:1d) = #0x80000000:4
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000008a00–0x0000000000008a1d · 30 instructions&lt;br/&gt;LOW_PCODE RETURN"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000008a00–0x0000000000008a1d` | 30 | `LOW_PCODE RETURN` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  If (no exit) block 0
    List block 0
      If block 0
        List block 0
          If block 0
            Basic Block 0 0x00008a00-0x00008a02
            If/else block 1
              Basic Block 1 0x00008a04-0x00008a05
              Basic Block 2 0x00008a08-0x00008a08
              Basic Block 3 0x00008a06-0x00008a07
          Basic Block 4 0x00008a09-0x00008a0b
        If/else block 5
          Basic Block 5 0x00008a0d-0x00008a0e
          Basic Block 6 0x00008a11-0x00008a11
          Basic Block 7 0x00008a0f-0x00008a10
      Basic Block 8 0x00008a12-0x00008a14
    Basic Block 12 0x00008a1a-0x00008a1b
    If (no exit) block 9
      Basic Block 9 0x00008a15-0x00008a16
      Basic Block 10 0x00008a17-0x00008a19
      Basic Block 11 0x00008a1c-0x00008a1d
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000008a00"]
  high_block_1["High block 1 · 0x0000000000008a04"]
  high_block_2["High block 2 · 0x0000000000008a08"]
  high_block_3["High block 3 · 0x0000000000008a06"]
  high_block_4["High block 4 · 0x0000000000008a09"]
  high_block_5["High block 5 · 0x0000000000008a0d"]
  high_block_6["High block 6 · 0x0000000000008a11"]
  high_block_7["High block 7 · 0x0000000000008a0f"]
  high_block_8["High block 8 · 0x0000000000008a12"]
  high_block_9["High block 9 · 0x0000000000008a15"]
  high_block_10["High block 10 · 0x0000000000008a17"]
  high_block_11["High block 11 · 0x0000000000008a1c"]
  high_block_12["High block 12 · 0x0000000000008a1a"]
  high_block_0 -->|"out 0 / in 2"| high_block_4
  high_block_0 -->|"out 1 / in 0"| high_block_1
  high_block_1 -->|"out 0 / in 0"| high_block_3
  high_block_1 -->|"out 1 / in 0"| high_block_2
  high_block_2 -->|"out 0 / in 1"| high_block_4
  high_block_3 -->|"out 0 / in 0"| high_block_4
  high_block_4 -->|"out 0 / in 2"| high_block_8
  high_block_4 -->|"out 1 / in 0"| high_block_5
  high_block_5 -->|"out 0 / in 0"| high_block_7
  high_block_5 -->|"out 1 / in 0"| high_block_6
  high_block_6 -->|"out 0 / in 1"| high_block_8
  high_block_7 -->|"out 0 / in 0"| high_block_8
  high_block_8 -->|"out 0 / in 0"| high_block_9
  high_block_8 -->|"out 1 / in 0"| high_block_12
  high_block_9 -->|"out 0 / in 0"| high_block_11
  high_block_9 -->|"out 1 / in 0"| high_block_10
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `program` | `0x0000000000008a00` |
| 1 | `program` | `0x0000000000008a04` |
| 2 | `program` | `0x0000000000008a08` |
| 3 | `program` | `0x0000000000008a06` |
| 4 | `program` | `0x0000000000008a09` |
| 5 | `program` | `0x0000000000008a0d` |
| 6 | `program` | `0x0000000000008a11` |
| 7 | `program` | `0x0000000000008a0f` |
| 8 | `program` | `0x0000000000008a12` |
| 9 | `program` | `0x0000000000008a15` |
| 10 | `program` | `0x0000000000008a17` |
| 11 | `program` | `0x0000000000008a1c` |
| 12 | `program` | `0x0000000000008a1a` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 4 | 0 | 2 | _none_ |
| 0 | 1 | 1 | 0 | _none_ |
| 1 | 3 | 0 | 0 | _none_ |
| 1 | 2 | 1 | 0 | _none_ |
| 2 | 4 | 0 | 1 | _none_ |
| 3 | 4 | 0 | 0 | _none_ |
| 4 | 8 | 0 | 2 | _none_ |
| 4 | 5 | 1 | 0 | _none_ |
| 5 | 7 | 0 | 0 | _none_ |
| 5 | 6 | 1 | 0 | _none_ |
| 6 | 8 | 0 | 1 | _none_ |
| 7 | 8 | 0 | 0 | _none_ |
| 8 | 9 | 0 | 0 | _none_ |
| 8 | 12 | 1 | 0 | _none_ |
| 9 | 11 | 0 | 0 | _none_ |
| 9 | 10 | 1 | 0 | _none_ |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_0["v0 · registers:0x0000000000000080 · 4 bytes · iVar1"]
  vn_3["v3 · registers:0x0000000000000090 · 1 bytes"]
  vn_6["v6 · program:0x0000000000008a04 · 1 bytes"]
  vn_9["v9 · registers:0x0000000000000088 · 4 bytes · iVar2"]
  vn_12["v12 · registers:0x0000000000000090 · 1 bytes"]
  vn_15["v15 · program:0x0000000000008a0d · 1 bytes"]
  vn_18["v18 · const:native_object_1 · 8 bytes"]
  vn_21["v21 · registers:0x0000000000000098 · 1 bytes"]
  vn_24["v24 · program:0x0000000000008a1a · 1 bytes"]
  vn_26["v26 · registers:0x0000000000000090 · 1 bytes"]
  vn_29["v29 · program:0x0000000000008a1c · 1 bytes"]
  vn_31["v31 · registers:0x00000000000000e0 · 1 bytes"]
  vn_33["v33 · const:0x0000000000000000 · 4 bytes"]
  vn_34["v34 · registers:0x0000000000000000 · 1 bytes"]
  vn_36["v36 · const:0x0000000000000000 · 8 bytes"]
  vn_37["v37 · registers:0x0000000000000000 · 1 bytes"]
  vn_38["v38 · const:0x000000000000007f · 1 bytes"]
  vn_39["v39 · const:0x0000000000000000 · 8 bytes"]
  vn_40["v40 · registers:0x0000000000000000 · 1 bytes"]
  vn_41["v41 · const:0x0000000000000080 · 1 bytes"]
  vn_42["v42 · const:0x0000000000000000 · 8 bytes"]
  vn_43["v43 · registers:0x0000000000000098 · 1 bytes"]
  vn_45["v45 · const:0x0000000000000000 · 4 bytes"]
  vn_46["v46 · program:0x0000000000008a11 · 1 bytes"]
  vn_48["v48 · registers:0x0000000000000088 · 4 bytes · iVar2"]
  vn_49["v49 · const:0x000000007fffffff · 4 bytes"]
  vn_50["v50 · program:0x0000000000008a12 · 1 bytes"]
  vn_51["v51 · registers:0x0000000000000088 · 4 bytes · iVar2"]
  vn_52["v52 · const:0x0000000080000000 · 4 bytes"]
  vn_53["v53 · registers:0x0000000000000098 · 1 bytes"]
  vn_55["v55 · const:0x0000000000000000 · 4 bytes"]
  vn_56["v56 · program:0x0000000000008a08 · 1 bytes"]
  vn_58["v58 · registers:0x0000000000000080 · 4 bytes · iVar1"]
  vn_59["v59 · const:0x000000007fffffff · 4 bytes"]
  vn_60["v60 · program:0x0000000000008a09 · 1 bytes"]
  vn_61["v61 · registers:0x0000000000000080 · 4 bytes · iVar1"]
  vn_62["v62 · const:0x0000000080000000 · 4 bytes"]
  vn_66["v66 · registers:0x0000000000000010 · 4 bytes · a"]
  vn_67["v67 · registers:0x0000000000000018 · 4 bytes · b"]
  vn_68["v68 · registers:0x0000000000000020 · 4 bytes · c"]
  vn_69["v69 · registers:0x0000000000000028 · 8 bytes · wide_out"]
  vn_70["v70 · registers:0x0000000000000080 · 4 bytes · iVar1"]
  vn_74["v74 · registers:0x0000000000000088 · 4 bytes · iVar2"]
  vn_95["v95 · const:0x00000000ffffff80 · 4 bytes"]
  vn_97["v97 · const:0x0000000000000080 · 4 bytes"]
  op_0{"op 0 · + · 0x0000000000008a00"}
  vn_66 -->|in 0| op_0
  vn_67 -->|in 1| op_0
  op_0 -->|out| vn_0
  op_1{"op 1 · SCARRY · 0x0000000000008a01"}
  vn_66 -->|in 0| op_1
  vn_67 -->|in 1| op_1
  op_1 -->|out| vn_3
  op_2{"op 2 · goto · 0x0000000000008a02"}
  vn_6 -->|in 0| op_2
  vn_3 -->|in 1| op_2
  op_4{"op 4 · - · 0x0000000000008a09"}
  vn_70 -->|in 0| op_4
  vn_68 -->|in 1| op_4
  op_4 -->|out| vn_9
  op_5{"op 5 · SBORROW · 0x0000000000008a0a"}
  vn_70 -->|in 0| op_5
  vn_68 -->|in 1| op_5
  op_5 -->|out| vn_12
  op_6{"op 6 · goto · 0x0000000000008a0b"}
  vn_15 -->|in 0| op_6
  vn_12 -->|in 1| op_6
  op_8{"op 8 · store · 0x0000000000008a12"}
  vn_18 -->|in 0| op_8
  vn_69 -->|in 1| op_8
  vn_74 -->|in 2| op_8
  op_9{"op 9 · &lt; · 0x0000000000008a13"}
  vn_74 -->|in 0| op_9
  vn_95 -->|in 1| op_9
  op_9 -->|out| vn_21
  op_10{"op 10 · goto · 0x0000000000008a14"}
  vn_24 -->|in 0| op_10
  vn_21 -->|in 1| op_10
  op_11{"op 11 · &lt; · 0x0000000000008a15"}
  vn_74 -->|in 0| op_11
  vn_97 -->|in 1| op_11
  op_11 -->|out| vn_26
  op_12{"op 12 · goto · 0x0000000000008a16"}
  vn_29 -->|in 0| op_12
  vn_26 -->|in 1| op_12
  op_13{"op 13 · SUB · 0x0000000000008a17"}
  vn_74 -->|in 0| op_13
  vn_33 -->|in 1| op_13
  op_13 -->|out| vn_31
  op_14{"op 14 · copy · 0x0000000000008a18"}
  vn_31 -->|in 0| op_14
  op_14 -->|out| vn_34
  op_15{"op 15 · return · 0x0000000000008a19"}
  vn_36 -->|in 0| op_15
  vn_34 -->|in 1| op_15
  op_16{"op 16 · copy · 0x0000000000008a1c"}
  vn_38 -->|in 0| op_16
  op_16 -->|out| vn_37
  op_17{"op 17 · return · 0x0000000000008a1d"}
  vn_39 -->|in 0| op_17
  vn_37 -->|in 1| op_17
  op_18{"op 18 · copy · 0x0000000000008a1a"}
  vn_41 -->|in 0| op_18
  op_18 -->|out| vn_40
  op_19{"op 19 · return · 0x0000000000008a1b"}
  vn_42 -->|in 0| op_19
  vn_40 -->|in 1| op_19
  op_20{"op 20 · &lt; · 0x0000000000008a0d"}
  vn_70 -->|in 0| op_20
  vn_45 -->|in 1| op_20
  op_20 -->|out| vn_43
  op_21{"op 21 · goto · 0x0000000000008a0e"}
  vn_46 -->|in 0| op_21
  vn_43 -->|in 1| op_21
  op_22{"op 22 · copy · 0x0000000000008a0f"}
  vn_49 -->|in 0| op_22
  op_22 -->|out| vn_48
  op_23{"op 23 · goto · 0x0000000000008a10"}
  vn_50 -->|in 0| op_23
  op_24{"op 24 · copy · 0x0000000000008a11"}
  vn_52 -->|in 0| op_24
  op_24 -->|out| vn_51
  op_25{"op 25 · &lt; · 0x0000000000008a04"}
  vn_66 -->|in 0| op_25
  vn_55 -->|in 1| op_25
  op_25 -->|out| vn_53
  op_26{"op 26 · goto · 0x0000000000008a05"}
  vn_56 -->|in 0| op_26
  vn_53 -->|in 1| op_26
  op_27{"op 27 · copy · 0x0000000000008a06"}
  vn_59 -->|in 0| op_27
  op_27 -->|out| vn_58
  op_28{"op 28 · goto · 0x0000000000008a07"}
  vn_60 -->|in 0| op_28
  op_29{"op 29 · copy · 0x0000000000008a08"}
  vn_62 -->|in 0| op_29
  op_29 -->|out| vn_61
  op_30{"op 30 · MULTIEQUAL · 0x0000000000008a09"}
  vn_58 -->|in 0| op_30
  vn_61 -->|in 1| op_30
  vn_0 -->|in 2| op_30
  op_30 -->|out| vn_70
  op_31{"op 31 · MULTIEQUAL · 0x0000000000008a12"}
  vn_48 -->|in 0| op_31
  vn_51 -->|in 1| op_31
  vn_9 -->|in 2| op_31
  op_31 -->|out| vn_74
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_3 varnode
  class vn_6 varnode
  class vn_9 varnode
  class vn_12 varnode
  class vn_15 varnode
  class vn_18 varnode
  class vn_21 varnode
  class vn_24 varnode
  class vn_26 varnode
  class vn_29 varnode
  class vn_31 varnode
  class vn_33 varnode
  class vn_34 varnode
  class vn_36 varnode
  class vn_37 varnode
  class vn_38 varnode
  class vn_39 varnode
  class vn_40 varnode
  class vn_41 varnode
  class vn_42 varnode
  class vn_43 varnode
  class vn_45 varnode
  class vn_46 varnode
  class vn_48 varnode
  class vn_49 varnode
  class vn_50 varnode
  class vn_51 varnode
  class vn_52 varnode
  class vn_53 varnode
  class vn_55 varnode
  class vn_56 varnode
  class vn_58 varnode
  class vn_59 varnode
  class vn_60 varnode
  class vn_61 varnode
  class vn_62 varnode
  class vn_66 varnode
  class vn_67 varnode
  class vn_68 varnode
  class vn_69 varnode
  class vn_70 varnode
  class vn_74 varnode
  class vn_95 varnode
  class vn_97 varnode
  class op_0 operation
  class op_1 operation
  class op_2 operation
  class op_4 operation
  class op_5 operation
  class op_6 operation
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
  class op_30 operation
  class op_31 operation
```

- **Operations:** 30
- **Varnodes:** 45

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 0 | `0x0000000000008a00` | `+` | 0 | v66, v67 | v0 |
| 1 | `0x0000000000008a01` | `SCARRY` | 0 | v66, v67 | v3 |
| 2 | `0x0000000000008a02` | `goto` | 0 | v6, v3 | _none_ |
| 4 | `0x0000000000008a09` | `-` | 4 | v70, v68 | v9 |
| 5 | `0x0000000000008a0a` | `SBORROW` | 4 | v70, v68 | v12 |
| 6 | `0x0000000000008a0b` | `goto` | 4 | v15, v12 | _none_ |
| 8 | `0x0000000000008a12` | `store` | 8 | v18, v69, v74 | _none_ |
| 9 | `0x0000000000008a13` | `<` | 8 | v74, v95 | v21 |
| 10 | `0x0000000000008a14` | `goto` | 8 | v24, v21 | _none_ |
| 11 | `0x0000000000008a15` | `<` | 9 | v74, v97 | v26 |
| 12 | `0x0000000000008a16` | `goto` | 9 | v29, v26 | _none_ |
| 13 | `0x0000000000008a17` | `SUB` | 10 | v74, v33 | v31 |
| 14 | `0x0000000000008a18` | `copy` | 10 | v31 | v34 |
| 15 | `0x0000000000008a19` | `return` | 10 | v36, v34 | _none_ |
| 16 | `0x0000000000008a1c` | `copy` | 11 | v38 | v37 |
| 17 | `0x0000000000008a1d` | `return` | 11 | v39, v37 | _none_ |
| 18 | `0x0000000000008a1a` | `copy` | 12 | v41 | v40 |
| 19 | `0x0000000000008a1b` | `return` | 12 | v42, v40 | _none_ |
| 20 | `0x0000000000008a0d` | `<` | 5 | v70, v45 | v43 |
| 21 | `0x0000000000008a0e` | `goto` | 5 | v46, v43 | _none_ |
| 22 | `0x0000000000008a0f` | `copy` | 7 | v49 | v48 |
| 23 | `0x0000000000008a10` | `goto` | 7 | v50 | _none_ |
| 24 | `0x0000000000008a11` | `copy` | 6 | v52 | v51 |
| 25 | `0x0000000000008a04` | `<` | 1 | v66, v55 | v53 |
| 26 | `0x0000000000008a05` | `goto` | 1 | v56, v53 | _none_ |
| 27 | `0x0000000000008a06` | `copy` | 3 | v59 | v58 |
| 28 | `0x0000000000008a07` | `goto` | 3 | v60 | _none_ |
| 29 | `0x0000000000008a08` | `copy` | 2 | v62 | v61 |
| 30 | `0x0000000000008a09` | `MULTIEQUAL` | 4 | v58, v61, v0 (0<-b3/out0/in0, 1<-b2/out0/in1, 2<-b0/out0/in2) | v70 |
| 31 | `0x0000000000008a12` | `MULTIEQUAL` | 8 | v48, v51, v9 (0<-b7/out0/in0, 1<-b6/out0/in1, 2<-b4/out0/in2) | v74 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v0 | `registers:0x0000000000000080` | 4 bytes | iVar1 | 0 |
| v3 | `registers:0x0000000000000090` | 1 bytes | _temporary / unnamed_ | 1 |
| v6 | `program:0x0000000000008a04` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v9 | `registers:0x0000000000000088` | 4 bytes | iVar2 | 4 |
| v12 | `registers:0x0000000000000090` | 1 bytes | _temporary / unnamed_ | 5 |
| v15 | `program:0x0000000000008a0d` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v18 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v21 | `registers:0x0000000000000098` | 1 bytes | _temporary / unnamed_ | 9 |
| v24 | `program:0x0000000000008a1a` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v26 | `registers:0x0000000000000090` | 1 bytes | _temporary / unnamed_ | 11 |
| v29 | `program:0x0000000000008a1c` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v31 | `registers:0x00000000000000e0` | 1 bytes | _temporary / unnamed_ | 13 |
| v33 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v34 | `registers:0x0000000000000000` | 1 bytes | _temporary / unnamed_ | 14 |
| v36 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v37 | `registers:0x0000000000000000` | 1 bytes | _temporary / unnamed_ | 16 |
| v38 | `const:0x000000000000007f` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v39 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v40 | `registers:0x0000000000000000` | 1 bytes | _temporary / unnamed_ | 18 |
| v41 | `const:0x0000000000000080` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v42 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v43 | `registers:0x0000000000000098` | 1 bytes | _temporary / unnamed_ | 20 |
| v45 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v46 | `program:0x0000000000008a11` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v48 | `registers:0x0000000000000088` | 4 bytes | iVar2 | 22 |
| v49 | `const:0x000000007fffffff` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v50 | `program:0x0000000000008a12` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v51 | `registers:0x0000000000000088` | 4 bytes | iVar2 | 24 |
| v52 | `const:0x0000000080000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v53 | `registers:0x0000000000000098` | 1 bytes | _temporary / unnamed_ | 25 |
| v55 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v56 | `program:0x0000000000008a08` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v58 | `registers:0x0000000000000080` | 4 bytes | iVar1 | 27 |
| v59 | `const:0x000000007fffffff` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v60 | `program:0x0000000000008a09` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v61 | `registers:0x0000000000000080` | 4 bytes | iVar1 | 29 |
| v62 | `const:0x0000000080000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v66 | `registers:0x0000000000000010` | 4 bytes | a | _input / undefined_ |
| v67 | `registers:0x0000000000000018` | 4 bytes | b | _input / undefined_ |
| v68 | `registers:0x0000000000000020` | 4 bytes | c | _input / undefined_ |
| v69 | `registers:0x0000000000000028` | 8 bytes | wide_out | _input / undefined_ |
| v70 | `registers:0x0000000000000080` | 4 bytes | iVar1 | 30 |
| v74 | `registers:0x0000000000000088` | 4 bytes | iVar2 | 31 |
| v95 | `const:0x00000000ffffff80` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v97 | `const:0x0000000000000080` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |

#### Native High P-Code listing

```text
bool = V144:1(0x00008a01:1) implied (consumed=0xff) (internal=<native-object-address>) (create=0x3)
bool = V144:1(0x00008a0a:5) implied (consumed=0xff) (internal=<native-object-address>) (create=0xc)
bool = V144:1(0x00008a15:b) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1a)
bool = V152:1(0x00008a04:19) implied (consumed=0xff) (internal=<native-object-address>) (create=0x35)
bool = V152:1(0x00008a0d:14) implied (consumed=0xff) (internal=<native-object-address>) (create=0x2b)
bool = V152:1(0x00008a13:9) implied (consumed=0xff) (internal=<native-object-address>) (create=0x15)
char = RRET:1(0x00008a18:e) implied (consumed=0xff) (internal=<native-object-address>) (create=0x22)
char = V224:1(0x00008a17:d) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1f)
code() = p0x00008a04:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x6)
code() = p0x00008a08:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x38)
code() = p0x00008a09:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x3c)
code() = p0x00008a0d:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xf)
code() = p0x00008a11:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x2e)
code() = p0x00008a12:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x32)
code() = p0x00008a1a:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x18)
code() = p0x00008a1c:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x1d)
int32 * = A3(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x45)
int32 = A0:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x42)
int32 = A1:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x43)
int32 = A2:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x44)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2d)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x37)
int4 = #0x7fffffff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x31)
int4 = #0x7fffffff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3b)
int4 = #0x80000000:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x34)
int4 = #0x80000000:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3e)
int4 = #0x80:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x61)
int4 = #0xffffff80:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x5f)
int4 = V128:4(0x00008a00:0) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x0)
int4 = V128:4(0x00008a06:1b) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3a)
int4 = V128:4(0x00008a08:1d) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3d)
int4 = V128:4(0x00008a09:1e) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x46)
int4 = V136:4(0x00008a09:4) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x9)
int4 = V136:4(0x00008a0f:16) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x30)
int4 = V136:4(0x00008a11:18) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x33)
int4 = V136:4(0x00008a12:1f) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4a)
xunknown1 = #0x7f:1 (consumed=0xff) (internal=<native-object-address>) (create=0x26)
xunknown1 = #0x80:1 (consumed=0xff) (internal=<native-object-address>) (create=0x29)
xunknown1 = RRET:1(0x00008a1a:12) implied (consumed=0xff) (internal=<native-object-address>) (create=0x28)
xunknown1 = RRET:1(0x00008a1c:10) implied (consumed=0xff) (internal=<native-object-address>) (create=0x25)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x21)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x24)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x27)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x12)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

int8_t generic_lowpcode_cc saturating_chain(int32 a,int32 b,int32 c,int32_t * wide_out)

{
  int4 iVar1;
  int4 iVar2;

  iVar1 = a + b;
  if (SCARRY4(a,b)) {
    if (a < 0) {
      iVar1 = -0x80000000;
    }
    else {
      iVar1 = 0x7fffffff;
    }
  }
  iVar2 = iVar1 - c;
  if (SBORROW4(iVar1,c)) {
    if (iVar1 < 0) {
      iVar2 = -0x80000000;
    }
    else {
      iVar2 = 0x7fffffff;
    }
  }
  *wide_out = iVar2;
  if (iVar2 < -0x80) {
    return 0x80;
  }
  if (iVar2 < 0x80) {
    return (char)iVar2;
  }
  return 0x7f;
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
bool = V144:1(0x00008a01:1) implied (consumed=0xff) (internal=<native-object-address>) (create=0x3)
bool = V144:1(0x00008a0a:5) implied (consumed=0xff) (internal=<native-object-address>) (create=0xc)
bool = V144:1(0x00008a15:b) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1a)
bool = V152:1(0x00008a04:19) implied (consumed=0xff) (internal=<native-object-address>) (create=0x35)
bool = V152:1(0x00008a0d:14) implied (consumed=0xff) (internal=<native-object-address>) (create=0x2b)
bool = V152:1(0x00008a13:9) implied (consumed=0xff) (internal=<native-object-address>) (create=0x15)
char = RRET:1(0x00008a18:e) implied (consumed=0xff) (internal=<native-object-address>) (create=0x22)
char = V224:1(0x00008a17:d) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1f)
code() = p0x00008a04:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x6)
code() = p0x00008a08:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x38)
code() = p0x00008a09:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x3c)
code() = p0x00008a0d:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xf)
code() = p0x00008a11:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x2e)
code() = p0x00008a12:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x32)
code() = p0x00008a1a:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x18)
code() = p0x00008a1c:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x1d)
int32 * = A3(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x45)
int32 = A0:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x42)
int32 = A1:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x43)
int32 = A2:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x44)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2d)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x37)
int4 = #0x7fffffff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x31)
int4 = #0x7fffffff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3b)
int4 = #0x80000000:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x34)
int4 = #0x80000000:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3e)
int4 = #0x80:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x61)
int4 = #0xffffff80:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x5f)
int4 = V128:4(0x00008a00:0) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x0)
int4 = V128:4(0x00008a06:1b) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3a)
int4 = V128:4(0x00008a08:1d) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3d)
int4 = V128:4(0x00008a09:1e) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x46)
int4 = V136:4(0x00008a09:4) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x9)
int4 = V136:4(0x00008a0f:16) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x30)
int4 = V136:4(0x00008a11:18) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x33)
int4 = V136:4(0x00008a12:1f) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4a)
xunknown1 = #0x7f:1 (consumed=0xff) (internal=<native-object-address>) (create=0x26)
xunknown1 = #0x80:1 (consumed=0xff) (internal=<native-object-address>) (create=0x29)
xunknown1 = RRET:1(0x00008a1a:12) implied (consumed=0xff) (internal=<native-object-address>) (create=0x28)
xunknown1 = RRET:1(0x00008a1c:10) implied (consumed=0xff) (internal=<native-object-address>) (create=0x25)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x21)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x24)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x27)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x12)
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

