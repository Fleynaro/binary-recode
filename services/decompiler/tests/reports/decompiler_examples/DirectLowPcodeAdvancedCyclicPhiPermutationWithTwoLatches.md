# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeAdvancedCyclicPhiPermutationWithTwoLatches`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeAdvancedCyclicPhiPermutationWithTwoLatches

> A cyclic register permutation with two distinct loop-back edges.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeAdvancedCyclicPhiPermutationWithTwoLatches` |
| Entry | `0x0000000000008200` |
| Function interval (end exclusive) | `[0x0000000000008200, 0x000000000000821b)` |
| Input size | 27 P-Code operations |
| Provider source records | 27 |
| Direct Low P-Code operations | 27 |
| Native SSA operations / Varnodes | 32 / 44 |
| CFG blocks | 1 |
| Input context | Direct generic 64-bit P-Code provider; Sleigh was bypassed |
| C output size | 429 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000008200`
- **Function interval (end exclusive):** `[0x0000000000008200, 0x000000000000821b)`
- **Provider context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000008200`

```text
registers:0x0000000000000080:4 = COPY(registers:0x0000000000000010:4)
```

#### Source address `0x0000000000008201`

```text
registers:0x0000000000000088:4 = COPY(registers:0x0000000000000018:4)
```

#### Source address `0x0000000000008202`

```text
registers:0x0000000000000090:4 = COPY(registers:0x0000000000000020:4)
```

#### Source address `0x0000000000008203`

```text
registers:0x0000000000000098:4 = COPY(registers:0x0000000000000028:4)
```

#### Source address `0x0000000000008204`

```text
BRANCH(program:0x0000000000008205:8)
```

#### Source address `0x0000000000008205`

```text
registers:0x00000000000000a0:1 = INT_EQUAL(registers:0x0000000000000098:4, const:0x0000000000000000:4)
```

#### Source address `0x0000000000008206`

```text
CBRANCH(program:0x0000000000008213:8, registers:0x00000000000000a0:1)
```

#### Source address `0x0000000000008207`

```text
unique:0x0000000000000000:4 = COPY(registers:0x0000000000000080:4)
```

#### Source address `0x0000000000008208`

```text
registers:0x0000000000000080:4 = COPY(registers:0x0000000000000088:4)
```

#### Source address `0x0000000000008209`

```text
registers:0x0000000000000088:4 = COPY(registers:0x0000000000000090:4)
```

#### Source address `0x000000000000820a`

```text
registers:0x0000000000000090:4 = COPY(unique:0x0000000000000000:4)
```

#### Source address `0x000000000000820b`

```text
registers:0x0000000000000098:4 = INT_SUB(registers:0x0000000000000098:4, const:0x0000000000000001:4)
```

#### Source address `0x000000000000820c`

```text
registers:0x00000000000000a8:4 = INT_AND(registers:0x0000000000000080:4, const:0x0000000000000001:4)
```

#### Source address `0x000000000000820d`

```text
registers:0x00000000000000a0:1 = INT_NOTEQUAL(registers:0x00000000000000a8:4, const:0x0000000000000000:4)
```

#### Source address `0x000000000000820e`

```text
CBRANCH(program:0x0000000000008211:8, registers:0x00000000000000a0:1)
```

#### Source address `0x000000000000820f`

```text
registers:0x0000000000000090:4 = INT_ADD(registers:0x0000000000000090:4, registers:0x0000000000000088:4)
```

#### Source address `0x0000000000008210`

```text
BRANCH(program:0x0000000000008205:8)
```

#### Source address `0x0000000000008211`

```text
registers:0x0000000000000088:4 = INT_XOR(registers:0x0000000000000088:4, registers:0x0000000000000080:4)
```

#### Source address `0x0000000000008212`

```text
BRANCH(program:0x0000000000008205:8)
```

#### Source address `0x0000000000008213`

```text
unique:0x0000000000000020:8 = COPY(registers:0x0000000000000030:8)
```

#### Source address `0x0000000000008214`

```text
STORE<data>(unique:0x0000000000000020:8, registers:0x0000000000000080:4)
```

#### Source address `0x0000000000008215`

```text
unique:0x0000000000000020:8 = INT_ADD(unique:0x0000000000000020:8, const:0x0000000000000004:8)
```

#### Source address `0x0000000000008216`

```text
STORE<data>(unique:0x0000000000000020:8, registers:0x0000000000000088:4)
```

#### Source address `0x0000000000008217`

```text
unique:0x0000000000000020:8 = INT_ADD(unique:0x0000000000000020:8, const:0x0000000000000004:8)
```

#### Source address `0x0000000000008218`

```text
STORE<data>(unique:0x0000000000000020:8, registers:0x0000000000000090:4)
```

#### Source address `0x0000000000008219`

```text
registers:0x0000000000000000:4 = COPY(registers:0x0000000000000080:4)
```

#### Source address `0x000000000000821a`

```text
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint32 |
| Calling convention | generic_lowpcode_cc |
| Full prototype | uint32 generic_lowpcode_cc (uint32 a @ registers:0x0000000000000010:4, uint32 b @ registers:0x0000000000000018:4, uint32 d @ registers:0x0000000000000020:4, uint32 count @ registers:0x0000000000000028:4, Triple * out @ registers:0x0000000000000030:8) → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| a | uint32 | `registers:0x0000000000000010:4` |
| b | uint32 | `registers:0x0000000000000018:4` |
| d | uint32 | `registers:0x0000000000000020:4` |
| count | uint32 | `registers:0x0000000000000028:4` |
| out | Triple * | `registers:0x0000000000000030:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| Triple | 12 bytes | structure | false | struct Triple { uint32_t a; uint32_t b; uint32_t d; };<br/>a @ +0x0; uint32<br/>b @ +0x4; uint32<br/>d @ +0x8; uint32 |
| Triple * | 8 bytes | pointer | false | Element type: Triple |
| uint32 | 4 bytes | unsigned integer | false | _no additional definition_ |

## Low P-Code (direct provider input)

This is the canonical provider input before native high-level analysis.

```text
0
Basic Block 0 0x00008200-0x00008204
0x00008200:0:	V128:4(0x00008200:0) = A0:4(free)
0x00008201:1:	V136:4(0x00008201:1) = A1:4(free)
0x00008202:2:	V144:4(0x00008202:2) = A2:4(free)
0x00008203:3:	V152:4(0x00008203:3) = A3:4(free)
0x00008204:4:	goto Block_0:0x00008205
Basic Block 0 0x00008205-0x00008206
0x00008205:5:	V160:1(0x00008205:5) = V152:4(free) == #0x0:4
0x00008206:6:	goto Block_0:0x00008213 if (V160:1(free) != 0) else Block_0:0x00008207
Basic Block 0 0x00008207-0x0000820e
0x00008207:7:	u0x00000000:4(0x00008207:7) = V128:4(free)
0x00008208:8:	V128:4(0x00008208:8) = V136:4(free)
0x00008209:9:	V136:4(0x00008209:9) = V144:4(free)
0x0000820a:a:	V144:4(0x0000820a:a) = u0x00000000:4(free)
0x0000820b:b:	V152:4(0x0000820b:b) = V152:4(free) - #0x1:4
0x0000820c:c:	V168:4(0x0000820c:c) = V128:4(free) & #0x1:4
0x0000820d:d:	V160:1(0x0000820d:d) = V168:4(free) != #0x0:4
0x0000820e:e:	goto Block_0:0x00008211 if (V160:1(free) != 0) else Block_0:0x0000820f
Basic Block 0 0x0000820f-0x00008210
0x0000820f:f:	V144:4(0x0000820f:f) = V144:4(free) + V136:4(free)
0x00008210:10:	goto Block_0:0x00008205
Basic Block 0 0x00008211-0x00008212
0x00008211:11:	V136:4(0x00008211:11) = V136:4(free) ^ V128:4(free)
0x00008212:12:	goto Block_0:0x00008205
Basic Block 0 0x00008213-0x0000821a
0x00008213:13:	u0x00000020(0x00008213:13) = SAVED(free)
0x00008214:14:	*(data,u0x00000020(free)) = V128:4(free)
0x00008215:15:	u0x00000020(0x00008215:15) = u0x00000020(free) + #0x4
0x00008216:16:	*(data,u0x00000020(free)) = V136:4(free)
0x00008217:17:	u0x00000020(0x00008217:17) = u0x00000020(free) + #0x4
0x00008218:18:	*(data,u0x00000020(free)) = V144:4(free)
0x00008219:19:	RRET:4(0x00008219:19) = V128:4(free)
0x0000821a:1a:	return(#0x0)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000008200–0x000000000000821a · 27 instructions&lt;br/&gt;LOW_PCODE RETURN"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000008200–0x000000000000821a` | 27 | `LOW_PCODE RETURN` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  List block 0
    Basic Block 0 0x00008200-0x00008204
    Whiledo block 1
      Basic Block 1 0x00008205-0x00008206
      If/else block 3
        Basic Block 3 0x00008207-0x0000820e
        Basic Block 5 0x0000820f-0x00008210
        Basic Block 4 0x00008211-0x00008212
    Basic Block 2 0x00008213-0x0000821a
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000008200"]
  high_block_1["High block 1 · 0x0000000000008205"]
  high_block_2["High block 2 · 0x0000000000008213"]
  high_block_3["High block 3 · 0x0000000000008207"]
  high_block_4["High block 4 · 0x0000000000008211"]
  high_block_5["High block 5 · 0x000000000000820f"]
  high_block_0 -->|"out 0 / in 0"| high_block_1
  high_block_1 -->|"out 0 / in 0"| high_block_2
  high_block_1 -->|"out 1 / in 0"| high_block_3
  high_block_3 -->|"out 0 / in 0"| high_block_4
  high_block_3 -->|"out 1 / in 0"| high_block_5
  high_block_4 -->|"out 0 / in 2 · back · loop"| high_block_1
  high_block_5 -->|"out 0 / in 1 · back · loop"| high_block_1
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `program` | `0x0000000000008200` |
| 1 | `program` | `0x0000000000008205` |
| 2 | `program` | `0x0000000000008213` |
| 3 | `program` | `0x0000000000008207` |
| 4 | `program` | `0x0000000000008211` |
| 5 | `program` | `0x000000000000820f` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 1 | 0 | 0 | _none_ |
| 1 | 2 | 0 | 0 | _none_ |
| 1 | 3 | 1 | 0 | _none_ |
| 3 | 4 | 0 | 0 | _none_ |
| 3 | 5 | 1 | 0 | _none_ |
| 4 | 1 | 0 | 2 | back, loop |
| 5 | 1 | 0 | 1 | back, loop |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_8["v8 · program:0x0000000000008205 · 1 bytes"]
  vn_9["v9 · registers:0x00000000000000a0 · 1 bytes"]
  vn_11["v11 · const:0x0000000000000000 · 4 bytes"]
  vn_12["v12 · program:0x0000000000008213 · 1 bytes"]
  vn_22["v22 · registers:0x0000000000000098 · 4 bytes · count"]
  vn_25["v25 · registers:0x00000000000000a8 · 4 bytes"]
  vn_27["v27 · const:0x0000000000000001 · 4 bytes"]
  vn_28["v28 · registers:0x00000000000000a0 · 1 bytes"]
  vn_30["v30 · const:0x0000000000000000 · 4 bytes"]
  vn_31["v31 · program:0x0000000000008211 · 1 bytes"]
  vn_33["v33 · registers:0x0000000000000090 · 4 bytes"]
  vn_36["v36 · program:0x0000000000008205 · 1 bytes"]
  vn_37["v37 · registers:0x0000000000000088 · 4 bytes"]
  vn_40["v40 · program:0x0000000000008205 · 1 bytes"]
  vn_43["v43 · const:native_object_1 · 8 bytes"]
  vn_46["v46 · unique:0x0000000000000020 · 8 bytes"]
  vn_49["v49 · const:native_object_1 · 8 bytes"]
  vn_52["v52 · unique:0x0000000000000020 · 8 bytes"]
  vn_55["v55 · const:native_object_1 · 8 bytes"]
  vn_58["v58 · registers:0x0000000000000000 · 4 bytes"]
  vn_60["v60 · const:0x0000000000000000 · 8 bytes"]
  vn_62["v62 · registers:0x0000000000000010 · 4 bytes · a"]
  vn_63["v63 · registers:0x0000000000000018 · 4 bytes · b"]
  vn_64["v64 · registers:0x0000000000000020 · 4 bytes · d"]
  vn_65["v65 · registers:0x0000000000000028 · 4 bytes · count"]
  vn_66["v66 · registers:0x0000000000000030 · 8 bytes · out"]
  vn_67["v67 · registers:0x0000000000000080 · 4 bytes · uVar1"]
  vn_71["v71 · registers:0x0000000000000088 · 4 bytes · b"]
  vn_75["v75 · registers:0x0000000000000090 · 4 bytes · d"]
  vn_79["v79 · registers:0x0000000000000098 · 4 bytes · count"]
  vn_108["v108 · const:0x0000000000000000 · 8 bytes"]
  vn_109["v109 · unique:0x0000000010000004 · 8 bytes"]
  vn_110["v110 · const:0x0000000000000004 · 8 bytes"]
  vn_112["v112 · const:0x0000000000000008 · 8 bytes"]
  vn_114["v114 · const:0x0000000000000001 · 4 bytes"]
  vn_115["v115 · unique:0x000000001000001c · 4 bytes · a"]
  vn_118["v118 · unique:0x0000000010000028 · 4 bytes · a"]
  vn_119["v119 · unique:0x000000001000002c · 4 bytes · b"]
  vn_120["v120 · unique:0x0000000010000030 · 4 bytes · b"]
  vn_121["v121 · unique:0x0000000010000034 · 4 bytes · b"]
  vn_122["v122 · unique:0x0000000010000038 · 4 bytes · d"]
  vn_123["v123 · unique:0x000000001000003c · 4 bytes · d"]
  vn_124["v124 · unique:0x0000000010000040 · 4 bytes · d"]
  vn_125["v125 · unique:0x0000000010000044 · 4 bytes · a"]
  op_4{"op 4 · goto · 0x0000000000008204"}
  vn_8 -->|in 0| op_4
  op_5{"op 5 · != · 0x0000000000008205"}
  vn_79 -->|in 0| op_5
  vn_11 -->|in 1| op_5
  op_5 -->|out| vn_9
  op_6{"op 6 · goto · 0x0000000000008206"}
  vn_12 -->|in 0| op_6
  vn_9 -->|in 1| op_6
  op_11{"op 11 · - · 0x000000000000820b"}
  vn_79 -->|in 0| op_11
  vn_114 -->|in 1| op_11
  op_11 -->|out| vn_22
  op_12{"op 12 · &amp; · 0x000000000000820c"}
  vn_71 -->|in 0| op_12
  vn_27 -->|in 1| op_12
  op_12 -->|out| vn_25
  op_13{"op 13 · == · 0x000000000000820d"}
  vn_25 -->|in 0| op_13
  vn_30 -->|in 1| op_13
  op_13 -->|out| vn_28
  op_14{"op 14 · goto · 0x000000000000820e"}
  vn_31 -->|in 0| op_14
  vn_28 -->|in 1| op_14
  op_15{"op 15 · + · 0x000000000000820f"}
  vn_67 -->|in 0| op_15
  vn_75 -->|in 1| op_15
  op_15 -->|out| vn_33
  op_16{"op 16 · goto · 0x0000000000008210"}
  vn_36 -->|in 0| op_16
  op_17{"op 17 · ^ · 0x0000000000008211"}
  vn_75 -->|in 0| op_17
  vn_71 -->|in 1| op_17
  op_17 -->|out| vn_37
  op_18{"op 18 · goto · 0x0000000000008212"}
  vn_40 -->|in 0| op_18
  op_20{"op 20 · store · 0x0000000000008214"}
  vn_43 -->|in 0| op_20
  vn_109 -->|in 1| op_20
  vn_67 -->|in 2| op_20
  op_22{"op 22 · store · 0x0000000000008216"}
  vn_49 -->|in 0| op_22
  vn_46 -->|in 1| op_22
  vn_71 -->|in 2| op_22
  op_24{"op 24 · store · 0x0000000000008218"}
  vn_55 -->|in 0| op_24
  vn_52 -->|in 1| op_24
  vn_75 -->|in 2| op_24
  op_25{"op 25 · copy · 0x0000000000008219"}
  vn_67 -->|in 0| op_25
  op_25 -->|out| vn_58
  op_26{"op 26 · return · 0x000000000000821a"}
  vn_60 -->|in 0| op_26
  vn_58 -->|in 1| op_26
  op_27{"op 27 · MULTIEQUAL · 0x0000000000008205"}
  vn_115 -->|in 0| op_27
  vn_125 -->|in 1| op_27
  vn_125 -->|in 2| op_27
  op_27 -->|out| vn_118
  op_28{"op 28 · MULTIEQUAL · 0x0000000000008205"}
  vn_119 -->|in 0| op_28
  vn_120 -->|in 1| op_28
  vn_121 -->|in 2| op_28
  op_28 -->|out| vn_71
  op_29{"op 29 · MULTIEQUAL · 0x0000000000008205"}
  vn_122 -->|in 0| op_29
  vn_123 -->|in 1| op_29
  vn_124 -->|in 2| op_29
  op_29 -->|out| vn_75
  op_30{"op 30 · MULTIEQUAL · 0x0000000000008205"}
  vn_65 -->|in 0| op_30
  vn_22 -->|in 1| op_30
  vn_22 -->|in 2| op_30
  op_30 -->|out| vn_79
  op_35{"op 35 · -&gt; · 0x0000000000008214"}
  vn_66 -->|in 0| op_35
  vn_108 -->|in 1| op_35
  op_35 -->|out| vn_109
  op_36{"op 36 · -&gt; · 0x0000000000008215"}
  vn_66 -->|in 0| op_36
  vn_110 -->|in 1| op_36
  op_36 -->|out| vn_46
  op_37{"op 37 · -&gt; · 0x0000000000008217"}
  vn_66 -->|in 0| op_37
  vn_112 -->|in 1| op_37
  op_37 -->|out| vn_52
  op_38{"op 38 · copy · 0x0000000000008204"}
  vn_62 -->|in 0| op_38
  op_38 -->|out| vn_115
  op_41{"op 41 · copy · 0x0000000000008205"}
  vn_118 -->|in 0| op_41
  op_41 -->|out| vn_67
  op_42{"op 42 · copy · 0x0000000000008204"}
  vn_63 -->|in 0| op_42
  op_42 -->|out| vn_119
  op_43{"op 43 · copy · 0x0000000000008210"}
  vn_75 -->|in 0| op_43
  op_43 -->|out| vn_120
  op_44{"op 44 · copy · 0x0000000000008212"}
  vn_37 -->|in 0| op_44
  op_44 -->|out| vn_121
  op_45{"op 45 · copy · 0x0000000000008204"}
  vn_64 -->|in 0| op_45
  op_45 -->|out| vn_122
  op_46{"op 46 · copy · 0x0000000000008210"}
  vn_33 -->|in 0| op_46
  op_46 -->|out| vn_123
  op_47{"op 47 · copy · 0x0000000000008212"}
  vn_67 -->|in 0| op_47
  op_47 -->|out| vn_124
  op_48{"op 48 · copy · 0x000000000000820e"}
  vn_71 -->|in 0| op_48
  op_48 -->|out| vn_125
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_8 varnode
  class vn_9 varnode
  class vn_11 varnode
  class vn_12 varnode
  class vn_22 varnode
  class vn_25 varnode
  class vn_27 varnode
  class vn_28 varnode
  class vn_30 varnode
  class vn_31 varnode
  class vn_33 varnode
  class vn_36 varnode
  class vn_37 varnode
  class vn_40 varnode
  class vn_43 varnode
  class vn_46 varnode
  class vn_49 varnode
  class vn_52 varnode
  class vn_55 varnode
  class vn_58 varnode
  class vn_60 varnode
  class vn_62 varnode
  class vn_63 varnode
  class vn_64 varnode
  class vn_65 varnode
  class vn_66 varnode
  class vn_67 varnode
  class vn_71 varnode
  class vn_75 varnode
  class vn_79 varnode
  class vn_108 varnode
  class vn_109 varnode
  class vn_110 varnode
  class vn_112 varnode
  class vn_114 varnode
  class vn_115 varnode
  class vn_118 varnode
  class vn_119 varnode
  class vn_120 varnode
  class vn_121 varnode
  class vn_122 varnode
  class vn_123 varnode
  class vn_124 varnode
  class vn_125 varnode
  class op_4 operation
  class op_5 operation
  class op_6 operation
  class op_11 operation
  class op_12 operation
  class op_13 operation
  class op_14 operation
  class op_15 operation
  class op_16 operation
  class op_17 operation
  class op_18 operation
  class op_20 operation
  class op_22 operation
  class op_24 operation
  class op_25 operation
  class op_26 operation
  class op_27 operation
  class op_28 operation
  class op_29 operation
  class op_30 operation
  class op_35 operation
  class op_36 operation
  class op_37 operation
  class op_38 operation
  class op_41 operation
  class op_42 operation
  class op_43 operation
  class op_44 operation
  class op_45 operation
  class op_46 operation
  class op_47 operation
  class op_48 operation
```

- **Operations:** 32
- **Varnodes:** 44

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 4 | `0x0000000000008204` | `goto` | 0 | v8 | _none_ |
| 5 | `0x0000000000008205` | `!=` | 1 | v79, v11 | v9 |
| 6 | `0x0000000000008206` | `goto` | 1 | v12, v9 | _none_ |
| 11 | `0x000000000000820b` | `-` | 3 | v79, v114 | v22 |
| 12 | `0x000000000000820c` | `&` | 3 | v71, v27 | v25 |
| 13 | `0x000000000000820d` | `==` | 3 | v25, v30 | v28 |
| 14 | `0x000000000000820e` | `goto` | 3 | v31, v28 | _none_ |
| 15 | `0x000000000000820f` | `+` | 5 | v67, v75 | v33 |
| 16 | `0x0000000000008210` | `goto` | 5 | v36 | _none_ |
| 17 | `0x0000000000008211` | `^` | 4 | v75, v71 | v37 |
| 18 | `0x0000000000008212` | `goto` | 4 | v40 | _none_ |
| 20 | `0x0000000000008214` | `store` | 2 | v43, v109, v67 | _none_ |
| 22 | `0x0000000000008216` | `store` | 2 | v49, v46, v71 | _none_ |
| 24 | `0x0000000000008218` | `store` | 2 | v55, v52, v75 | _none_ |
| 25 | `0x0000000000008219` | `copy` | 2 | v67 | v58 |
| 26 | `0x000000000000821a` | `return` | 2 | v60, v58 | _none_ |
| 27 | `0x0000000000008205` | `MULTIEQUAL` | 1 | v115, v125, v125 (0<-b0/out0/in0, 1<-b5/out0/in1, 2<-b4/out0/in2) | v118 |
| 28 | `0x0000000000008205` | `MULTIEQUAL` | 1 | v119, v120, v121 (0<-b0/out0/in0, 1<-b5/out0/in1, 2<-b4/out0/in2) | v71 |
| 29 | `0x0000000000008205` | `MULTIEQUAL` | 1 | v122, v123, v124 (0<-b0/out0/in0, 1<-b5/out0/in1, 2<-b4/out0/in2) | v75 |
| 30 | `0x0000000000008205` | `MULTIEQUAL` | 1 | v65, v22, v22 (0<-b0/out0/in0, 1<-b5/out0/in1, 2<-b4/out0/in2) | v79 |
| 35 | `0x0000000000008214` | `->` | 2 | v66, v108 | v109 |
| 36 | `0x0000000000008215` | `->` | 2 | v66, v110 | v46 |
| 37 | `0x0000000000008217` | `->` | 2 | v66, v112 | v52 |
| 38 | `0x0000000000008204` | `copy` | 0 | v62 | v115 |
| 41 | `0x0000000000008205` | `copy` | 1 | v118 | v67 |
| 42 | `0x0000000000008204` | `copy` | 0 | v63 | v119 |
| 43 | `0x0000000000008210` | `copy` | 5 | v75 | v120 |
| 44 | `0x0000000000008212` | `copy` | 4 | v37 | v121 |
| 45 | `0x0000000000008204` | `copy` | 0 | v64 | v122 |
| 46 | `0x0000000000008210` | `copy` | 5 | v33 | v123 |
| 47 | `0x0000000000008212` | `copy` | 4 | v67 | v124 |
| 48 | `0x000000000000820e` | `copy` | 3 | v71 | v125 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v8 | `program:0x0000000000008205` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v9 | `registers:0x00000000000000a0` | 1 bytes | _temporary / unnamed_ | 5 |
| v11 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v12 | `program:0x0000000000008213` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v22 | `registers:0x0000000000000098` | 4 bytes | count | 11 |
| v25 | `registers:0x00000000000000a8` | 4 bytes | _temporary / unnamed_ | 12 |
| v27 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v28 | `registers:0x00000000000000a0` | 1 bytes | _temporary / unnamed_ | 13 |
| v30 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v31 | `program:0x0000000000008211` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v33 | `registers:0x0000000000000090` | 4 bytes | _temporary / unnamed_ | 15 |
| v36 | `program:0x0000000000008205` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v37 | `registers:0x0000000000000088` | 4 bytes | _temporary / unnamed_ | 17 |
| v40 | `program:0x0000000000008205` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v43 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v46 | `unique:0x0000000000000020` | 8 bytes | _temporary / unnamed_ | 36 |
| v49 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v52 | `unique:0x0000000000000020` | 8 bytes | _temporary / unnamed_ | 37 |
| v55 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v58 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 25 |
| v60 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v62 | `registers:0x0000000000000010` | 4 bytes | a | _input / undefined_ |
| v63 | `registers:0x0000000000000018` | 4 bytes | b | _input / undefined_ |
| v64 | `registers:0x0000000000000020` | 4 bytes | d | _input / undefined_ |
| v65 | `registers:0x0000000000000028` | 4 bytes | count | _input / undefined_ |
| v66 | `registers:0x0000000000000030` | 8 bytes | out | _input / undefined_ |
| v67 | `registers:0x0000000000000080` | 4 bytes | uVar1 | 41 |
| v71 | `registers:0x0000000000000088` | 4 bytes | b | 28 |
| v75 | `registers:0x0000000000000090` | 4 bytes | d | 29 |
| v79 | `registers:0x0000000000000098` | 4 bytes | count | 30 |
| v108 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v109 | `unique:0x0000000010000004` | 8 bytes | _temporary / unnamed_ | 35 |
| v110 | `const:0x0000000000000004` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v112 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v114 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v115 | `unique:0x000000001000001c` | 4 bytes | a | 38 |
| v118 | `unique:0x0000000010000028` | 4 bytes | a | 27 |
| v119 | `unique:0x000000001000002c` | 4 bytes | b | 42 |
| v120 | `unique:0x0000000010000030` | 4 bytes | b | 43 |
| v121 | `unique:0x0000000010000034` | 4 bytes | b | 44 |
| v122 | `unique:0x0000000010000038` | 4 bytes | d | 45 |
| v123 | `unique:0x000000001000003c` | 4 bytes | d | 46 |
| v124 | `unique:0x0000000010000040` | 4 bytes | d | 47 |
| v125 | `unique:0x0000000010000044` | 4 bytes | a | 48 |

#### Native High P-Code listing

```text
Triple * = SAVED(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x42)
bool = V160:1(0x00008205:5) implied (consumed=0xff) (internal=<native-object-address>) (create=0x9)
bool = V160:1(0x0000820d:d) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1c)
code() = p0x00008205:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x24)
code() = p0x00008205:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x28)
code() = p0x00008205:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x8)
code() = p0x00008211:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x1f)
code() = p0x00008213:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xc)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6c)
int8 = #0x4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6e)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x70)
uint32 *+0[Triple] = u0x10000004(0x00008214:23) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6d)
uint32 *+4[Triple] = u0x00000020(0x00008215:24) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2e)
uint32 *+8[Triple] = u0x00000020(0x00008217:25) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34)
uint32 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0xb)
uint32 = #0x1:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x72)
uint32 = A0:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3e)
uint32 = A1:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3f)
uint32 = A2:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x40)
uint32 = A3:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x41)
uint32 = RRET:4(0x00008219:19) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3a)
uint32 = V128:4(0x00008205:29) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x43)
uint32 = V136:4(0x00008211:11) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x25)
uint32 = V144:4(0x0000820f:f) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x21)
uint32 = V152:4(0x00008205:1e) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4f)
uint32 = V152:4(0x0000820b:b) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x16)
uint32 = V168:4(0x0000820c:c) implied (consumed=0x1) (internal=<native-object-address>) (create=0x19)
uint32 = u0x1000001c:4(0x00008204:26) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x73)
uint32 = u0x10000028:4(0x00008205:1b) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x76)
uint32 = u0x1000002c:4(0x00008204:2a) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x77)
uint32 = u0x10000038:4(0x00008204:2d) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7a)
uint32 = u0x10000040:4(0x00008212:2f) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7c)
uint4 = #0x0:4 (consumed=0x1) (internal=<native-object-address>) (create=0x1e)
uint4 = #0x1:4 (consumed=0x1) (internal=<native-object-address>) (create=0x1b)
uint4 = V136:4(0x00008205:1c) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x47)
uint4 = V144:4(0x00008205:1d) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4b)
uint4 = u0x10000030:4(0x00008210:2b) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x78)
uint4 = u0x10000034:4(0x00008212:2c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x79)
uint4 = u0x1000003c:4(0x00008210:2e) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7b)
uint4 = u0x10000044:4(0x0000820e:30) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7d)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3c)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x31)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x37)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c
struct Triple { uint32_t a; uint32_t b; uint32_t d; };

uint32 generic_lowpcode_cc cyclic_permutation(uint32 a,uint32 b,uint32 d,uint32 count,Triple * out)

{
  uint32 uVar1;

  while (uVar1 = a, count != 0) {
    count = count - 1;
    a = b;
    if ((b & 1) == 0) {
      b = d;
      d = uVar1 + d;
    }
    else {
      b = d ^ b;
      d = uVar1;
    }
  }
  out->a = uVar1;
  out->b = b;
  out->d = d;
  return uVar1;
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
Triple * = SAVED(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x42)
bool = V160:1(0x00008205:5) implied (consumed=0xff) (internal=<native-object-address>) (create=0x9)
bool = V160:1(0x0000820d:d) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1c)
code() = p0x00008205:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x24)
code() = p0x00008205:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x28)
code() = p0x00008205:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x8)
code() = p0x00008211:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x1f)
code() = p0x00008213:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xc)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6c)
int8 = #0x4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6e)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x70)
uint32 *+0[Triple] = u0x10000004(0x00008214:23) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6d)
uint32 *+4[Triple] = u0x00000020(0x00008215:24) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2e)
uint32 *+8[Triple] = u0x00000020(0x00008217:25) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34)
uint32 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0xb)
uint32 = #0x1:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x72)
uint32 = A0:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3e)
uint32 = A1:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3f)
uint32 = A2:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x40)
uint32 = A3:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x41)
uint32 = RRET:4(0x00008219:19) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3a)
uint32 = V128:4(0x00008205:29) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x43)
uint32 = V136:4(0x00008211:11) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x25)
uint32 = V144:4(0x0000820f:f) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x21)
uint32 = V152:4(0x00008205:1e) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4f)
uint32 = V152:4(0x0000820b:b) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x16)
uint32 = V168:4(0x0000820c:c) implied (consumed=0x1) (internal=<native-object-address>) (create=0x19)
uint32 = u0x1000001c:4(0x00008204:26) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x73)
uint32 = u0x10000028:4(0x00008205:1b) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x76)
uint32 = u0x1000002c:4(0x00008204:2a) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x77)
uint32 = u0x10000038:4(0x00008204:2d) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7a)
uint32 = u0x10000040:4(0x00008212:2f) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7c)
uint4 = #0x0:4 (consumed=0x1) (internal=<native-object-address>) (create=0x1e)
uint4 = #0x1:4 (consumed=0x1) (internal=<native-object-address>) (create=0x1b)
uint4 = V136:4(0x00008205:1c) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x47)
uint4 = V144:4(0x00008205:1d) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4b)
uint4 = u0x10000030:4(0x00008210:2b) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x78)
uint4 = u0x10000034:4(0x00008212:2c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x79)
uint4 = u0x1000003c:4(0x00008210:2e) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7b)
uint4 = u0x10000044:4(0x0000820e:30) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7d)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3c)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x31)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x37)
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

