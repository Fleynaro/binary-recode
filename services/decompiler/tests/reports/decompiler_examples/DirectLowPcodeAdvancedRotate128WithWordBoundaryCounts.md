# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeAdvancedRotate128WithWordBoundaryCounts`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeAdvancedRotate128WithWordBoundaryCounts

> A masked variable rotate crosses both 64-bit limbs.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeAdvancedRotate128WithWordBoundaryCounts` |
| Entry | `0x0000000000008c00` |
| Function interval (end exclusive) | `[0x0000000000008c00, 0x0000000000008c1e)` |
| Input size | 30 P-Code operations |
| Provider source records | 30 |
| Direct Low P-Code operations | 30 |
| Native SSA operations / Varnodes | 32 / 44 |
| CFG blocks | 1 |
| Input context | Direct generic 64-bit P-Code provider; Sleigh was bypassed |
| C output size | 515 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000008c00`
- **Function interval (end exclusive):** `[0x0000000000008c00, 0x0000000000008c1e)`
- **Provider context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000008c00`

```text
registers:0x0000000000000080:8 = COPY(registers:0x0000000000000010:8)
```

#### Source address `0x0000000000008c01`

```text
registers:0x0000000000000088:8 = COPY(registers:0x0000000000000018:8)
```

#### Source address `0x0000000000008c02`

```text
registers:0x0000000000000098:8 = INT_AND(registers:0x0000000000000020:8, const:0x000000000000007f:8)
```

#### Source address `0x0000000000008c03`

```text
registers:0x00000000000000a0:1 = INT_EQUAL(registers:0x0000000000000098:8, const:0x0000000000000000:8)
```

#### Source address `0x0000000000008c04`

```text
CBRANCH(program:0x0000000000008c17:8, registers:0x00000000000000a0:1)
```

#### Source address `0x0000000000008c05`

```text
registers:0x00000000000000a0:1 = INT_LESSEQUAL(const:0x0000000000000040:8, registers:0x0000000000000098:8)
```

#### Source address `0x0000000000008c06`

```text
CBRANCH(program:0x0000000000008c08:8, registers:0x00000000000000a0:1)
```

#### Source address `0x0000000000008c07`

```text
BRANCH(program:0x0000000000008c0e:8)
```

#### Source address `0x0000000000008c08`

```text
registers:0x00000000000000a8:8 = COPY(registers:0x0000000000000080:8)
```

#### Source address `0x0000000000008c09`

```text
registers:0x0000000000000080:8 = COPY(registers:0x0000000000000088:8)
```

#### Source address `0x0000000000008c0a`

```text
registers:0x0000000000000088:8 = COPY(registers:0x00000000000000a8:8)
```

#### Source address `0x0000000000008c0b`

```text
registers:0x0000000000000098:8 = INT_SUB(registers:0x0000000000000098:8, const:0x0000000000000040:8)
```

#### Source address `0x0000000000008c0c`

```text
registers:0x00000000000000a0:1 = INT_EQUAL(registers:0x0000000000000098:8, const:0x0000000000000000:8)
```

#### Source address `0x0000000000008c0d`

```text
CBRANCH(program:0x0000000000008c17:8, registers:0x00000000000000a0:1)
```

#### Source address `0x0000000000008c0e`

```text
registers:0x00000000000000a8:8 = INT_SUB(const:0x0000000000000040:8, registers:0x0000000000000098:8)
```

#### Source address `0x0000000000008c0f`

```text
registers:0x00000000000000b0:8 = INT_LEFT(registers:0x0000000000000080:8, registers:0x0000000000000098:8)
```

#### Source address `0x0000000000008c10`

```text
registers:0x00000000000000c0:8 = INT_RIGHT(registers:0x0000000000000088:8, registers:0x00000000000000a8:8)
```

#### Source address `0x0000000000008c11`

```text
registers:0x00000000000000b0:8 = INT_OR(registers:0x00000000000000b0:8, registers:0x00000000000000c0:8)
```

#### Source address `0x0000000000008c12`

```text
registers:0x00000000000000b8:8 = INT_LEFT(registers:0x0000000000000088:8, registers:0x0000000000000098:8)
```

#### Source address `0x0000000000008c13`

```text
registers:0x00000000000000c8:8 = INT_RIGHT(registers:0x0000000000000080:8, registers:0x00000000000000a8:8)
```

#### Source address `0x0000000000008c14`

```text
registers:0x00000000000000b8:8 = INT_OR(registers:0x00000000000000b8:8, registers:0x00000000000000c8:8)
```

#### Source address `0x0000000000008c15`

```text
registers:0x0000000000000080:8 = COPY(registers:0x00000000000000b0:8)
```

#### Source address `0x0000000000008c16`

```text
registers:0x0000000000000088:8 = COPY(registers:0x00000000000000b8:8)
```

#### Source address `0x0000000000008c17`

```text
registers:0x00000000000000d0:8 = COPY(registers:0x0000000000000028:8)
```

#### Source address `0x0000000000008c18`

```text
STORE<data>(registers:0x00000000000000d0:8, registers:0x0000000000000080:8)
```

#### Source address `0x0000000000008c19`

```text
registers:0x00000000000000d0:8 = INT_ADD(registers:0x00000000000000d0:8, const:0x0000000000000008:8)
```

#### Source address `0x0000000000008c1a`

```text
STORE<data>(registers:0x00000000000000d0:8, registers:0x0000000000000088:8)
```

#### Source address `0x0000000000008c1b`

```text
unique:0x0000000000000010:16 = PIECE(registers:0x0000000000000080:8, registers:0x0000000000000088:8)
```

#### Source address `0x0000000000008c1c`

```text
registers:0x0000000000000000:8 = COPY(registers:0x0000000000000080:8)
```

#### Source address `0x0000000000008c1d`

```text
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint64_t |
| Calling convention | generic_lowpcode_cc |
| Full prototype | uint64_t generic_lowpcode_cc (uint64_t hi @ registers:0x0000000000000010:8, uint64_t lo @ registers:0x0000000000000018:8, uint64_t count @ registers:0x0000000000000020:8, U128 * out @ registers:0x0000000000000028:8) → registers:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| hi | uint64_t | `registers:0x0000000000000010:8` |
| lo | uint64_t | `registers:0x0000000000000018:8` |
| count | uint64_t | `registers:0x0000000000000020:8` |
| out | U128 * | `registers:0x0000000000000028:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| U128 | 16 bytes | structure | false | struct U128 { uint64_t hi; uint64_t lo; };<br/>hi @ +0x0; uint64_t<br/>lo @ +0x8; uint64_t |
| U128 * | 8 bytes | pointer | false | Element type: U128 |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |

## Low P-Code (direct provider input)

This is the canonical provider input before native high-level analysis.

```text
0
Basic Block 0 0x00008c00-0x00008c04
0x00008c00:0:	V128(0x00008c00:0) = A0(free)
0x00008c01:1:	V136(0x00008c01:1) = A1(free)
0x00008c02:2:	V152(0x00008c02:2) = A2(free) & #0x7f
0x00008c03:3:	V160:1(0x00008c03:3) = V152(free) == #0x0
0x00008c04:4:	goto Block_0:0x00008c17 if (V160:1(free) != 0) else Block_0:0x00008c05
Basic Block 0 0x00008c05-0x00008c06
0x00008c05:5:	V160:1(0x00008c05:5) = #0x40 <= V152(free)
0x00008c06:6:	goto Block_0:0x00008c08 if (V160:1(free) != 0) else Block_0:0x00008c07
Basic Block 0 0x00008c07-0x00008c07
0x00008c07:7:	goto Block_0:0x00008c0e
Basic Block 0 0x00008c0e-0x00008c16
0x00008c0e:8:	V168(0x00008c0e:8) = #0x40 - V152(free)
0x00008c0f:9:	V176(0x00008c0f:9) = V128(free) << V152(free)
0x00008c10:a:	V192(0x00008c10:a) = V136(free) >> V168(free)
0x00008c11:b:	V176(0x00008c11:b) = V176(free) | V192(free)
0x00008c12:c:	V184(0x00008c12:c) = V136(free) << V152(free)
0x00008c13:d:	V200(0x00008c13:d) = V128(free) >> V168(free)
0x00008c14:e:	V184(0x00008c14:e) = V184(free) | V200(free)
0x00008c15:f:	V128(0x00008c15:f) = V176(free)
0x00008c16:10:	V136(0x00008c16:10) = V184(free)
Basic Block 0 0x00008c17-0x00008c1d
0x00008c17:11:	V208(0x00008c17:11) = A3(free)
0x00008c18:12:	*(data,V208(free)) = V128(free)
0x00008c19:13:	V208(0x00008c19:13) = V208(free) + #0x8
0x00008c1a:14:	*(data,V208(free)) = V136(free)
0x00008c1b:15:	u0x00000010:10(0x00008c1b:15) = CONCAT88(V128(free),V136(free))
0x00008c1c:16:	RRET(0x00008c1c:16) = V128(free)
0x00008c1d:17:	return(#0x0)
Basic Block 0 0x00008c08-0x00008c0d
0x00008c08:18:	V168(0x00008c08:18) = V128(free)
0x00008c09:19:	V128(0x00008c09:19) = V136(free)
0x00008c0a:1a:	V136(0x00008c0a:1a) = V168(free)
0x00008c0b:1b:	V152(0x00008c0b:1b) = V152(free) - #0x40
0x00008c0c:1c:	V160:1(0x00008c0c:1c) = V152(free) == #0x0
0x00008c0d:1d:	goto Block_0:0x00008c17 if (V160:1(free) != 0) else Block_0:0x00008c0e
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000008c00–0x0000000000008c1d · 30 instructions&lt;br/&gt;LOW_PCODE RETURN"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000008c00–0x0000000000008c1d` | 30 | `LOW_PCODE RETURN` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  List block 0
    If block 0
      Condition block(&&) 0
        Basic Block 0 0x00008c00-0x00008c04
        Condition block(||) 1
          Basic Block 1 0x00008c05-0x00008c06
          Basic Block 2 0x00008c08-0x00008c0d
      Basic Block 3 0x00008c0e-0x00008c16
    Basic Block 4 0x00008c17-0x00008c1d
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000008c00"]
  high_block_1["High block 1 · 0x0000000000008c05"]
  high_block_2["High block 2 · 0x0000000000008c08"]
  high_block_3["High block 3 · 0x0000000000008c0e"]
  high_block_4["High block 4 · 0x0000000000008c17"]
  high_block_0 -->|"out 0 / in 0"| high_block_4
  high_block_0 -->|"out 1 / in 0"| high_block_1
  high_block_1 -->|"out 0 / in 0"| high_block_2
  high_block_1 -->|"out 1 / in 1"| high_block_3
  high_block_2 -->|"out 0 / in 2"| high_block_4
  high_block_2 -->|"out 1 / in 0"| high_block_3
  high_block_3 -->|"out 0 / in 1"| high_block_4
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `program` | `0x0000000000008c00` |
| 1 | `program` | `0x0000000000008c05` |
| 2 | `program` | `0x0000000000008c08` |
| 3 | `program` | `0x0000000000008c0e` |
| 4 | `program` | `0x0000000000008c17` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 4 | 0 | 0 | _none_ |
| 0 | 1 | 1 | 0 | _none_ |
| 1 | 2 | 0 | 0 | _none_ |
| 1 | 3 | 1 | 1 | _none_ |
| 2 | 4 | 0 | 2 | _none_ |
| 2 | 3 | 1 | 0 | _none_ |
| 3 | 4 | 0 | 1 | _none_ |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_4["v4 · registers:0x0000000000000098 · 8 bytes · uVar2"]
  vn_6["v6 · const:0x000000000000007f · 8 bytes"]
  vn_7["v7 · registers:0x00000000000000a0 · 1 bytes"]
  vn_9["v9 · const:0x0000000000000000 · 8 bytes"]
  vn_10["v10 · program:0x0000000000008c17 · 1 bytes"]
  vn_12["v12 · registers:0x00000000000000a0 · 1 bytes"]
  vn_15["v15 · program:0x0000000000008c08 · 1 bytes"]
  vn_18["v18 · registers:0x00000000000000a8 · 8 bytes"]
  vn_21["v21 · registers:0x00000000000000b0 · 8 bytes"]
  vn_24["v24 · registers:0x00000000000000c0 · 8 bytes"]
  vn_27["v27 · registers:0x00000000000000b0 · 8 bytes · uVar3"]
  vn_30["v30 · registers:0x00000000000000b8 · 8 bytes"]
  vn_33["v33 · registers:0x00000000000000c8 · 8 bytes"]
  vn_36["v36 · registers:0x00000000000000b8 · 8 bytes · lo"]
  vn_45["v45 · const:native_object_1 · 8 bytes"]
  vn_48["v48 · registers:0x00000000000000d0 · 8 bytes"]
  vn_51["v51 · const:native_object_1 · 8 bytes"]
  vn_57["v57 · registers:0x0000000000000000 · 8 bytes"]
  vn_59["v59 · const:0x0000000000000000 · 8 bytes"]
  vn_66["v66 · registers:0x0000000000000098 · 8 bytes · uVar2"]
  vn_69["v69 · registers:0x00000000000000a0 · 1 bytes"]
  vn_71["v71 · const:0x0000000000000000 · 8 bytes"]
  vn_72["v72 · program:0x0000000000008c17 · 1 bytes"]
  vn_75["v75 · registers:0x0000000000000010 · 8 bytes · hi"]
  vn_76["v76 · registers:0x0000000000000018 · 8 bytes · lo"]
  vn_77["v77 · registers:0x0000000000000020 · 8 bytes · count"]
  vn_78["v78 · registers:0x0000000000000028 · 8 bytes · out"]
  vn_79["v79 · registers:0x0000000000000080 · 8 bytes · uVar3"]
  vn_83["v83 · registers:0x0000000000000080 · 8 bytes · uVar1"]
  vn_86["v86 · registers:0x0000000000000088 · 8 bytes · lo"]
  vn_90["v90 · registers:0x0000000000000088 · 8 bytes · lo"]
  vn_97["v97 · registers:0x0000000000000098 · 8 bytes · uVar2"]
  vn_146["v146 · const:0x0000000000000000 · 8 bytes"]
  vn_147["v147 · unique:0x0000000010000010 · 8 bytes"]
  vn_148["v148 · const:0x0000000000000008 · 8 bytes"]
  vn_150["v150 · const:0x0000000000000040 · 8 bytes"]
  vn_151["v151 · const:0x0000000000000040 · 8 bytes"]
  vn_152["v152 · const:0x0000000000000040 · 8 bytes"]
  vn_153["v153 · unique:0x0000000010000020 · 8 bytes · uVar3"]
  vn_154["v154 · unique:0x0000000010000028 · 8 bytes · uVar3"]
  vn_155["v155 · unique:0x0000000010000030 · 8 bytes · uVar1"]
  vn_156["v156 · unique:0x0000000010000038 · 8 bytes · uVar1"]
  vn_157["v157 · unique:0x0000000010000040 · 8 bytes · lo"]
  vn_158["v158 · unique:0x0000000010000048 · 8 bytes · lo"]
  op_2{"op 2 · &amp; · 0x0000000000008c02"}
  vn_77 -->|in 0| op_2
  vn_6 -->|in 1| op_2
  op_2 -->|out| vn_4
  op_3{"op 3 · != · 0x0000000000008c03"}
  vn_4 -->|in 0| op_3
  vn_9 -->|in 1| op_3
  op_3 -->|out| vn_7
  op_4{"op 4 · goto · 0x0000000000008c04"}
  vn_10 -->|in 0| op_4
  vn_7 -->|in 1| op_4
  op_5{"op 5 · &lt; · 0x0000000000008c05"}
  vn_4 -->|in 0| op_5
  vn_150 -->|in 1| op_5
  op_5 -->|out| vn_12
  op_6{"op 6 · goto · 0x0000000000008c06"}
  vn_15 -->|in 0| op_6
  vn_12 -->|in 1| op_6
  op_8{"op 8 · - · 0x0000000000008c0e"}
  vn_152 -->|in 0| op_8
  vn_97 -->|in 1| op_8
  op_8 -->|out| vn_18
  op_9{"op 9 · &lt;&lt; · 0x0000000000008c0f"}
  vn_83 -->|in 0| op_9
  vn_97 -->|in 1| op_9
  op_9 -->|out| vn_21
  op_10{"op 10 · &gt;&gt; · 0x0000000000008c10"}
  vn_90 -->|in 0| op_10
  vn_18 -->|in 1| op_10
  op_10 -->|out| vn_24
  op_11{"op 11 · | · 0x0000000000008c11"}
  vn_21 -->|in 0| op_11
  vn_24 -->|in 1| op_11
  op_11 -->|out| vn_27
  op_12{"op 12 · &lt;&lt; · 0x0000000000008c12"}
  vn_90 -->|in 0| op_12
  vn_97 -->|in 1| op_12
  op_12 -->|out| vn_30
  op_13{"op 13 · &gt;&gt; · 0x0000000000008c13"}
  vn_83 -->|in 0| op_13
  vn_18 -->|in 1| op_13
  op_13 -->|out| vn_33
  op_14{"op 14 · | · 0x0000000000008c14"}
  vn_30 -->|in 0| op_14
  vn_33 -->|in 1| op_14
  op_14 -->|out| vn_36
  op_18{"op 18 · store · 0x0000000000008c18"}
  vn_45 -->|in 0| op_18
  vn_147 -->|in 1| op_18
  vn_79 -->|in 2| op_18
  op_20{"op 20 · store · 0x0000000000008c1a"}
  vn_51 -->|in 0| op_20
  vn_48 -->|in 1| op_20
  vn_86 -->|in 2| op_20
  op_22{"op 22 · copy · 0x0000000000008c1c"}
  vn_79 -->|in 0| op_22
  op_22 -->|out| vn_57
  op_23{"op 23 · return · 0x0000000000008c1d"}
  vn_59 -->|in 0| op_23
  vn_57 -->|in 1| op_23
  op_27{"op 27 · - · 0x0000000000008c0b"}
  vn_4 -->|in 0| op_27
  vn_151 -->|in 1| op_27
  op_27 -->|out| vn_66
  op_28{"op 28 · != · 0x0000000000008c0c"}
  vn_66 -->|in 0| op_28
  vn_71 -->|in 1| op_28
  op_28 -->|out| vn_69
  op_29{"op 29 · goto · 0x0000000000008c0d"}
  vn_72 -->|in 0| op_29
  vn_69 -->|in 1| op_29
  op_30{"op 30 · MULTIEQUAL · 0x0000000000008c17"}
  vn_154 -->|in 0| op_30
  vn_27 -->|in 1| op_30
  vn_153 -->|in 2| op_30
  op_30 -->|out| vn_79
  op_31{"op 31 · MULTIEQUAL · 0x0000000000008c0e"}
  vn_156 -->|in 0| op_31
  vn_155 -->|in 1| op_31
  op_31 -->|out| vn_83
  op_32{"op 32 · MULTIEQUAL · 0x0000000000008c17"}
  vn_76 -->|in 0| op_32
  vn_36 -->|in 1| op_32
  vn_157 -->|in 2| op_32
  op_32 -->|out| vn_86
  op_33{"op 33 · MULTIEQUAL · 0x0000000000008c0e"}
  vn_157 -->|in 0| op_33
  vn_158 -->|in 1| op_33
  op_33 -->|out| vn_90
  op_35{"op 35 · MULTIEQUAL · 0x0000000000008c0e"}
  vn_66 -->|in 0| op_35
  vn_4 -->|in 1| op_35
  op_35 -->|out| vn_97
  op_46{"op 46 · -&gt; · 0x0000000000008c18"}
  vn_78 -->|in 0| op_46
  vn_146 -->|in 1| op_46
  op_46 -->|out| vn_147
  op_47{"op 47 · -&gt; · 0x0000000000008c19"}
  vn_78 -->|in 0| op_47
  vn_148 -->|in 1| op_47
  op_47 -->|out| vn_48
  op_48{"op 48 · copy · 0x0000000000008c0d"}
  vn_76 -->|in 0| op_48
  op_48 -->|out| vn_153
  op_49{"op 49 · copy · 0x0000000000008c04"}
  vn_75 -->|in 0| op_49
  op_49 -->|out| vn_154
  op_50{"op 50 · copy · 0x0000000000008c06"}
  vn_75 -->|in 0| op_50
  op_50 -->|out| vn_155
  op_51{"op 51 · copy · 0x0000000000008c0d"}
  vn_76 -->|in 0| op_51
  op_51 -->|out| vn_156
  op_52{"op 52 · copy · 0x0000000000008c0d"}
  vn_75 -->|in 0| op_52
  op_52 -->|out| vn_157
  op_53{"op 53 · copy · 0x0000000000008c06"}
  vn_76 -->|in 0| op_53
  op_53 -->|out| vn_158
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_4 varnode
  class vn_6 varnode
  class vn_7 varnode
  class vn_9 varnode
  class vn_10 varnode
  class vn_12 varnode
  class vn_15 varnode
  class vn_18 varnode
  class vn_21 varnode
  class vn_24 varnode
  class vn_27 varnode
  class vn_30 varnode
  class vn_33 varnode
  class vn_36 varnode
  class vn_45 varnode
  class vn_48 varnode
  class vn_51 varnode
  class vn_57 varnode
  class vn_59 varnode
  class vn_66 varnode
  class vn_69 varnode
  class vn_71 varnode
  class vn_72 varnode
  class vn_75 varnode
  class vn_76 varnode
  class vn_77 varnode
  class vn_78 varnode
  class vn_79 varnode
  class vn_83 varnode
  class vn_86 varnode
  class vn_90 varnode
  class vn_97 varnode
  class vn_146 varnode
  class vn_147 varnode
  class vn_148 varnode
  class vn_150 varnode
  class vn_151 varnode
  class vn_152 varnode
  class vn_153 varnode
  class vn_154 varnode
  class vn_155 varnode
  class vn_156 varnode
  class vn_157 varnode
  class vn_158 varnode
  class op_2 operation
  class op_3 operation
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
  class op_18 operation
  class op_20 operation
  class op_22 operation
  class op_23 operation
  class op_27 operation
  class op_28 operation
  class op_29 operation
  class op_30 operation
  class op_31 operation
  class op_32 operation
  class op_33 operation
  class op_35 operation
  class op_46 operation
  class op_47 operation
  class op_48 operation
  class op_49 operation
  class op_50 operation
  class op_51 operation
  class op_52 operation
  class op_53 operation
```

- **Operations:** 32
- **Varnodes:** 44

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 2 | `0x0000000000008c02` | `&` | 0 | v77, v6 | v4 |
| 3 | `0x0000000000008c03` | `!=` | 0 | v4, v9 | v7 |
| 4 | `0x0000000000008c04` | `goto` | 0 | v10, v7 | _none_ |
| 5 | `0x0000000000008c05` | `<` | 1 | v4, v150 | v12 |
| 6 | `0x0000000000008c06` | `goto` | 1 | v15, v12 | _none_ |
| 8 | `0x0000000000008c0e` | `-` | 3 | v152, v97 | v18 |
| 9 | `0x0000000000008c0f` | `<<` | 3 | v83, v97 | v21 |
| 10 | `0x0000000000008c10` | `>>` | 3 | v90, v18 | v24 |
| 11 | `0x0000000000008c11` | `\|` | 3 | v21, v24 | v27 |
| 12 | `0x0000000000008c12` | `<<` | 3 | v90, v97 | v30 |
| 13 | `0x0000000000008c13` | `>>` | 3 | v83, v18 | v33 |
| 14 | `0x0000000000008c14` | `\|` | 3 | v30, v33 | v36 |
| 18 | `0x0000000000008c18` | `store` | 4 | v45, v147, v79 | _none_ |
| 20 | `0x0000000000008c1a` | `store` | 4 | v51, v48, v86 | _none_ |
| 22 | `0x0000000000008c1c` | `copy` | 4 | v79 | v57 |
| 23 | `0x0000000000008c1d` | `return` | 4 | v59, v57 | _none_ |
| 27 | `0x0000000000008c0b` | `-` | 2 | v4, v151 | v66 |
| 28 | `0x0000000000008c0c` | `!=` | 2 | v66, v71 | v69 |
| 29 | `0x0000000000008c0d` | `goto` | 2 | v72, v69 | _none_ |
| 30 | `0x0000000000008c17` | `MULTIEQUAL` | 4 | v154, v27, v153 (0<-b0/out0/in0, 1<-b3/out0/in1, 2<-b2/out0/in2) | v79 |
| 31 | `0x0000000000008c0e` | `MULTIEQUAL` | 3 | v156, v155 (0<-b2/out1/in0, 1<-b1/out1/in1) | v83 |
| 32 | `0x0000000000008c17` | `MULTIEQUAL` | 4 | v76, v36, v157 (0<-b0/out0/in0, 1<-b3/out0/in1, 2<-b2/out0/in2) | v86 |
| 33 | `0x0000000000008c0e` | `MULTIEQUAL` | 3 | v157, v158 (0<-b2/out1/in0, 1<-b1/out1/in1) | v90 |
| 35 | `0x0000000000008c0e` | `MULTIEQUAL` | 3 | v66, v4 (0<-b2/out1/in0, 1<-b1/out1/in1) | v97 |
| 46 | `0x0000000000008c18` | `->` | 4 | v78, v146 | v147 |
| 47 | `0x0000000000008c19` | `->` | 4 | v78, v148 | v48 |
| 48 | `0x0000000000008c0d` | `copy` | 2 | v76 | v153 |
| 49 | `0x0000000000008c04` | `copy` | 0 | v75 | v154 |
| 50 | `0x0000000000008c06` | `copy` | 1 | v75 | v155 |
| 51 | `0x0000000000008c0d` | `copy` | 2 | v76 | v156 |
| 52 | `0x0000000000008c0d` | `copy` | 2 | v75 | v157 |
| 53 | `0x0000000000008c06` | `copy` | 1 | v76 | v158 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v4 | `registers:0x0000000000000098` | 8 bytes | uVar2 | 2 |
| v6 | `const:0x000000000000007f` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v7 | `registers:0x00000000000000a0` | 1 bytes | _temporary / unnamed_ | 3 |
| v9 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v10 | `program:0x0000000000008c17` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v12 | `registers:0x00000000000000a0` | 1 bytes | _temporary / unnamed_ | 5 |
| v15 | `program:0x0000000000008c08` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v18 | `registers:0x00000000000000a8` | 8 bytes | _temporary / unnamed_ | 8 |
| v21 | `registers:0x00000000000000b0` | 8 bytes | _temporary / unnamed_ | 9 |
| v24 | `registers:0x00000000000000c0` | 8 bytes | _temporary / unnamed_ | 10 |
| v27 | `registers:0x00000000000000b0` | 8 bytes | uVar3 | 11 |
| v30 | `registers:0x00000000000000b8` | 8 bytes | _temporary / unnamed_ | 12 |
| v33 | `registers:0x00000000000000c8` | 8 bytes | _temporary / unnamed_ | 13 |
| v36 | `registers:0x00000000000000b8` | 8 bytes | lo | 14 |
| v45 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v48 | `registers:0x00000000000000d0` | 8 bytes | _temporary / unnamed_ | 47 |
| v51 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v57 | `registers:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | 22 |
| v59 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v66 | `registers:0x0000000000000098` | 8 bytes | uVar2 | 27 |
| v69 | `registers:0x00000000000000a0` | 1 bytes | _temporary / unnamed_ | 28 |
| v71 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v72 | `program:0x0000000000008c17` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v75 | `registers:0x0000000000000010` | 8 bytes | hi | _input / undefined_ |
| v76 | `registers:0x0000000000000018` | 8 bytes | lo | _input / undefined_ |
| v77 | `registers:0x0000000000000020` | 8 bytes | count | _input / undefined_ |
| v78 | `registers:0x0000000000000028` | 8 bytes | out | _input / undefined_ |
| v79 | `registers:0x0000000000000080` | 8 bytes | uVar3 | 30 |
| v83 | `registers:0x0000000000000080` | 8 bytes | uVar1 | 31 |
| v86 | `registers:0x0000000000000088` | 8 bytes | lo | 32 |
| v90 | `registers:0x0000000000000088` | 8 bytes | lo | 33 |
| v97 | `registers:0x0000000000000098` | 8 bytes | uVar2 | 35 |
| v146 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v147 | `unique:0x0000000010000010` | 8 bytes | _temporary / unnamed_ | 46 |
| v148 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v150 | `const:0x0000000000000040` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v151 | `const:0x0000000000000040` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v152 | `const:0x0000000000000040` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v153 | `unique:0x0000000010000020` | 8 bytes | uVar3 | 48 |
| v154 | `unique:0x0000000010000028` | 8 bytes | uVar3 | 49 |
| v155 | `unique:0x0000000010000030` | 8 bytes | uVar1 | 50 |
| v156 | `unique:0x0000000010000038` | 8 bytes | uVar1 | 51 |
| v157 | `unique:0x0000000010000040` | 8 bytes | lo | 52 |
| v158 | `unique:0x0000000010000048` | 8 bytes | lo | 53 |

#### Native High P-Code listing

```text
U128 * = A3(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4e)
bool = V160:1(0x00008c03:3) implied (consumed=0xff) (internal=<native-object-address>) (create=0x7)
bool = V160:1(0x00008c05:5) implied (consumed=0xff) (internal=<native-object-address>) (create=0xc)
bool = V160:1(0x00008c0c:1c) implied (consumed=0xff) (internal=<native-object-address>) (create=0x45)
code() = p0x00008c08:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xf)
code() = p0x00008c17:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x48)
code() = p0x00008c17:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xa)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x92)
int8 = #0x40 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x98)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x94)
uint64_t *+0[U128] = u0x10000010(0x00008c18:2e) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x93)
uint64_t *+8[U128] = V208(0x00008c19:2f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x30)
uint64_t = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4b)
uint64_t = A1(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4c)
uint64_t = A2(i) mapped tlock nlock (consumed=0x7f) (internal=<native-object-address>) (create=0x4d)
uint64_t = RRET(0x00008c1c:16) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x39)
uint64_t = V128(0x00008c17:1e) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4f)
uint64_t = V136(0x00008c17:20) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x56)
uint64_t = V184(0x00008c12:c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e)
uint64_t = V192(0x00008c10:a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x18)
uint64_t = u0x10000020(0x00008c0d:30) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x99)
uint64_t = u0x10000028(0x00008c04:31) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9a)
uint64_t = u0x10000030(0x00008c06:32) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9b)
uint64_t = u0x10000038(0x00008c0d:33) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9c)
uint64_t = u0x10000040(0x00008c0d:34) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9d)
uint64_t = u0x10000048(0x00008c06:35) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9e)
uint8 = #0x0 (consumed=0x7f) (internal=<native-object-address>) (create=0x9)
uint8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x47)
uint8 = #0x40 (consumed=0x7f) (internal=<native-object-address>) (create=0x96)
uint8 = #0x40 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x97)
uint8 = #0x7f (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6)
uint8 = V128(0x00008c0e:1f) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x53)
uint8 = V136(0x00008c0e:21) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5a)
uint8 = V152(0x00008c02:2) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4)
uint8 = V152(0x00008c0b:1b) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x42)
uint8 = V152(0x00008c0e:23) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x61)
uint8 = V168(0x00008c0e:8) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x12)
uint8 = V176(0x00008c0f:9) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x15)
uint8 = V176(0x00008c11:b) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1b)
uint8 = V184(0x00008c14:e) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x24)
uint8 = V200(0x00008c13:d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x21)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2d)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x33)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c
struct U128 { uint64_t hi; uint64_t lo; };

uint64_t generic_lowpcode_cc rotate_128(uint64_t hi,uint64_t lo,uint64_t count,U128 * out)

{
  uint8 uVar1;
  uint8 uVar2;
  uint64_t uVar3;

  uVar2 = count & 0x7f;
  uVar3 = hi;
  if ((uVar2 != 0) &&
     ((uVar1 = hi, uVar2 < 0x40 ||
      (uVar2 = uVar2 - 0x40, uVar3 = lo, uVar1 = lo, lo = hi, uVar2 != 0)))) {
    uVar3 = uVar1 << uVar2 | lo >> 0x40 - uVar2;
    lo = lo << uVar2 | uVar1 >> 0x40 - uVar2;
  }
  out->hi = uVar3;
  out->lo = lo;
  return uVar3;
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
U128 * = A3(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4e)
bool = V160:1(0x00008c03:3) implied (consumed=0xff) (internal=<native-object-address>) (create=0x7)
bool = V160:1(0x00008c05:5) implied (consumed=0xff) (internal=<native-object-address>) (create=0xc)
bool = V160:1(0x00008c0c:1c) implied (consumed=0xff) (internal=<native-object-address>) (create=0x45)
code() = p0x00008c08:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xf)
code() = p0x00008c17:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x48)
code() = p0x00008c17:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xa)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x92)
int8 = #0x40 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x98)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x94)
uint64_t *+0[U128] = u0x10000010(0x00008c18:2e) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x93)
uint64_t *+8[U128] = V208(0x00008c19:2f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x30)
uint64_t = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4b)
uint64_t = A1(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4c)
uint64_t = A2(i) mapped tlock nlock (consumed=0x7f) (internal=<native-object-address>) (create=0x4d)
uint64_t = RRET(0x00008c1c:16) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x39)
uint64_t = V128(0x00008c17:1e) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4f)
uint64_t = V136(0x00008c17:20) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x56)
uint64_t = V184(0x00008c12:c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e)
uint64_t = V192(0x00008c10:a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x18)
uint64_t = u0x10000020(0x00008c0d:30) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x99)
uint64_t = u0x10000028(0x00008c04:31) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9a)
uint64_t = u0x10000030(0x00008c06:32) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9b)
uint64_t = u0x10000038(0x00008c0d:33) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9c)
uint64_t = u0x10000040(0x00008c0d:34) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9d)
uint64_t = u0x10000048(0x00008c06:35) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9e)
uint8 = #0x0 (consumed=0x7f) (internal=<native-object-address>) (create=0x9)
uint8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x47)
uint8 = #0x40 (consumed=0x7f) (internal=<native-object-address>) (create=0x96)
uint8 = #0x40 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x97)
uint8 = #0x7f (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6)
uint8 = V128(0x00008c0e:1f) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x53)
uint8 = V136(0x00008c0e:21) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5a)
uint8 = V152(0x00008c02:2) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4)
uint8 = V152(0x00008c0b:1b) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x42)
uint8 = V152(0x00008c0e:23) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x61)
uint8 = V168(0x00008c0e:8) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x12)
uint8 = V176(0x00008c0f:9) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x15)
uint8 = V176(0x00008c11:b) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1b)
uint8 = V184(0x00008c14:e) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x24)
uint8 = V200(0x00008c13:d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x21)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2d)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x33)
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

