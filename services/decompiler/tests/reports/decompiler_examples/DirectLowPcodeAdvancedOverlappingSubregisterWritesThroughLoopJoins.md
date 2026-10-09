# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeAdvancedOverlappingSubregisterWritesThroughLoopJoins`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeAdvancedOverlappingSubregisterWritesThroughLoopJoins

> Overlapping two-byte and four-byte register writes feed a five-byte extraction.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeAdvancedOverlappingSubregisterWritesThroughLoopJoins` |
| Entry | `0x0000000000008400` |
| Function interval (end exclusive) | `[0x0000000000008400, 0x0000000000008413)` |
| Input size | 19 P-Code operations |
| Provider source records | 19 |
| Direct Low P-Code operations | 19 |
| Native SSA operations / Varnodes | 28 / 45 |
| CFG blocks | 1 |
| Input context | Direct generic 64-bit P-Code provider; Sleigh was bypassed |
| C output size | 473 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000008400`
- **Function interval (end exclusive):** `[0x0000000000008400, 0x0000000000008413)`
- **Provider context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000008400`

```text
registers:0x0000000000000080:8 = COPY(registers:0x0000000000000010:8)
```

#### Source address `0x0000000000008401`

```text
registers:0x0000000000000088:4 = COPY(registers:0x0000000000000028:4)
```

#### Source address `0x0000000000008402`

```text
BRANCH(program:0x0000000000008403:8)
```

#### Source address `0x0000000000008403`

```text
registers:0x0000000000000090:1 = INT_EQUAL(registers:0x0000000000000088:4, const:0x0000000000000000:4)
```

#### Source address `0x0000000000008404`

```text
CBRANCH(program:0x0000000000008410:8, registers:0x0000000000000090:1)
```

#### Source address `0x0000000000008405`

```text
registers:0x0000000000000098:8 = COPY(registers:0x0000000000000080:8)
```

#### Source address `0x0000000000008406`

```text
registers:0x00000000000000a0:8 = INT_AND(registers:0x0000000000000088:4, const:0x0000000000000001:4)
```

#### Source address `0x0000000000008407`

```text
registers:0x0000000000000090:1 = INT_NOTEQUAL(registers:0x00000000000000a0:8, const:0x0000000000000000:4)
```

#### Source address `0x0000000000008408`

```text
CBRANCH(program:0x000000000000840b:8, registers:0x0000000000000090:1)
```

#### Source address `0x0000000000008409`

```text
registers:0x0000000000000082:4 = COPY(registers:0x0000000000000020:4)
```

#### Source address `0x000000000000840a`

```text
BRANCH(program:0x000000000000840c:8)
```

#### Source address `0x000000000000840b`

```text
registers:0x0000000000000081:2 = COPY(registers:0x0000000000000018:2)
```

#### Source address `0x000000000000840c`

```text
registers:0x00000000000000a0:8 = INT_RIGHT(registers:0x0000000000000080:8, const:0x0000000000000001:4)
```

#### Source address `0x000000000000840d`

```text
registers:0x0000000000000080:8 = INT_XOR(registers:0x00000000000000a0:8, registers:0x0000000000000098:8)
```

#### Source address `0x000000000000840e`

```text
registers:0x0000000000000088:4 = INT_SUB(registers:0x0000000000000088:4, const:0x0000000000000001:4)
```

#### Source address `0x000000000000840f`

```text
BRANCH(program:0x0000000000008403:8)
```

#### Source address `0x0000000000008410`

```text
unique:0x0000000000000020:5 = SUBPIECE(registers:0x0000000000000080:8, const:0x0000000000000001:4)
```

#### Source address `0x0000000000008411`

```text
registers:0x0000000000000000:8 = INT_ZEXT(unique:0x0000000000000020:5)
```

#### Source address `0x0000000000008412`

```text
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint64_t |
| Calling convention | generic_lowpcode_cc |
| Full prototype | uint64_t generic_lowpcode_cc (uint64_t initial @ registers:0x0000000000000010:8, uint16_t patch16 @ registers:0x0000000000000018:2, uint32 patch32 @ registers:0x0000000000000020:4, uint32 count @ registers:0x0000000000000028:4) → registers:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| initial | uint64_t | `registers:0x0000000000000010:8` |
| patch16 | uint16_t | `registers:0x0000000000000018:2` |
| patch32 | uint32 | `registers:0x0000000000000020:4` |
| count | uint32 | `registers:0x0000000000000028:4` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| uint16_t | 2 bytes | unsigned integer | false | _no additional definition_ |
| uint32 | 4 bytes | unsigned integer | false | _no additional definition_ |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |

## Low P-Code (direct provider input)

This is the canonical provider input before native high-level analysis.

```text
0
Basic Block 0 0x00008400-0x00008402
0x00008400:0:	V128(0x00008400:0) = A0(free)
0x00008401:1:	V136:4(0x00008401:1) = A3:4(free)
0x00008402:2:	goto Block_0:0x00008403
Basic Block 0 0x00008403-0x00008404
0x00008403:3:	V144:1(0x00008403:3) = V136:4(free) == #0x0:4
0x00008404:4:	goto Block_0:0x00008410 if (V144:1(free) != 0) else Block_0:0x00008405
Basic Block 0 0x00008405-0x00008408
0x00008405:5:	V152(0x00008405:5) = V128(free)
0x00008406:6:	V160(0x00008406:6) = V136:4(free) & #0x1:4
0x00008407:7:	V144:1(0x00008407:7) = V160(free) != #0x0:4
0x00008408:8:	goto Block_0:0x0000840b if (V144:1(free) != 0) else Block_0:0x00008409
Basic Block 0 0x00008409-0x0000840a
0x00008409:9:	V128+2:4(0x00008409:9) = A2:4(free)
0x0000840a:a:	goto Block_0:0x0000840c
Basic Block 0 0x0000840c-0x0000840f
0x0000840c:b:	V160(0x0000840c:b) = V128(free) >> #0x1:4
0x0000840d:c:	V128(0x0000840d:c) = V160(free) ^ V152(free)
0x0000840e:d:	V136:4(0x0000840e:d) = V136:4(free) - #0x1:4
0x0000840f:e:	goto Block_0:0x00008403
Basic Block 0 0x0000840b-0x0000840b
0x0000840b:f:	V128+1:2(0x0000840b:f) = A1:2(free)
0x0000840b:   	[ goto Block_0:0x0000840c ]
Basic Block 0 0x00008410-0x00008412
0x00008410:10:	u0x00000020:5(0x00008410:10) = SUB85(V128(free),#0x1:4)
0x00008411:11:	RRET(0x00008411:11) = ZEXT58(u0x00000020:5(free))
0x00008412:12:	return(#0x0)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000008400–0x0000000000008412 · 19 instructions&lt;br/&gt;LOW_PCODE RETURN"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000008400–0x0000000000008412` | 19 | `LOW_PCODE RETURN` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  List block 0
    Basic Block 0 0x00008400-0x00008402
    Whiledo block 1
      Basic Block 1 0x00008403-0x00008404
      List block 3
        If/else block 3
          Basic Block 3 0x00008405-0x00008408
          Basic Block 5 0x00008409-0x0000840a
          Basic Block 4 0x0000840b-0x0000840b
        Basic Block 6 0x0000840c-0x0000840f
    Basic Block 2 0x00008410-0x00008412
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000008400"]
  high_block_1["High block 1 · 0x0000000000008403"]
  high_block_2["High block 2 · 0x0000000000008410"]
  high_block_3["High block 3 · 0x0000000000008405"]
  high_block_4["High block 4 · 0x000000000000840b"]
  high_block_5["High block 5 · 0x0000000000008409"]
  high_block_6["High block 6 · 0x000000000000840c"]
  high_block_0 -->|"out 0 / in 0"| high_block_1
  high_block_1 -->|"out 0 / in 0"| high_block_2
  high_block_1 -->|"out 1 / in 0"| high_block_3
  high_block_3 -->|"out 0 / in 0"| high_block_4
  high_block_3 -->|"out 1 / in 0"| high_block_5
  high_block_4 -->|"out 0 / in 1"| high_block_6
  high_block_5 -->|"out 0 / in 0"| high_block_6
  high_block_6 -->|"out 0 / in 1 · back · loop"| high_block_1
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `program` | `0x0000000000008400` |
| 1 | `program` | `0x0000000000008403` |
| 2 | `program` | `0x0000000000008410` |
| 3 | `program` | `0x0000000000008405` |
| 4 | `program` | `0x000000000000840b` |
| 5 | `program` | `0x0000000000008409` |
| 6 | `program` | `0x000000000000840c` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 1 | 0 | 0 | _none_ |
| 1 | 2 | 0 | 0 | _none_ |
| 1 | 3 | 1 | 0 | _none_ |
| 3 | 4 | 0 | 0 | _none_ |
| 3 | 5 | 1 | 0 | _none_ |
| 4 | 6 | 0 | 1 | _none_ |
| 5 | 6 | 0 | 0 | _none_ |
| 6 | 1 | 0 | 1 | back, loop |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_4["v4 · program:0x0000000000008403 · 1 bytes"]
  vn_5["v5 · registers:0x0000000000000090 · 1 bytes"]
  vn_7["v7 · const:0x0000000000000000 · 4 bytes"]
  vn_8["v8 · program:0x0000000000008410 · 1 bytes"]
  vn_12["v12 · registers:0x00000000000000a0 · 8 bytes"]
  vn_14["v14 · const:0x0000000000000001 · 4 bytes"]
  vn_15["v15 · registers:0x0000000000000090 · 1 bytes"]
  vn_17["v17 · const:0x0000000000000000 · 4 bytes"]
  vn_18["v18 · program:0x000000000000840b · 1 bytes"]
  vn_22["v22 · program:0x000000000000840c · 1 bytes"]
  vn_23["v23 · registers:0x00000000000000a0 · 8 bytes"]
  vn_25["v25 · const:0x0000000000000001 · 4 bytes"]
  vn_26["v26 · registers:0x0000000000000080 · 8 bytes · initial"]
  vn_29["v29 · registers:0x0000000000000088 · 4 bytes · count"]
  vn_32["v32 · program:0x0000000000008403 · 1 bytes"]
  vn_38["v38 · registers:0x0000000000000000 · 8 bytes"]
  vn_40["v40 · const:0x0000000000000000 · 8 bytes"]
  vn_42["v42 · registers:0x0000000000000010 · 8 bytes · initial"]
  vn_43["v43 · registers:0x0000000000000018 · 2 bytes · patch16"]
  vn_44["v44 · registers:0x0000000000000020 · 4 bytes · patch32"]
  vn_45["v45 · registers:0x0000000000000028 · 4 bytes · count"]
  vn_46["v46 · registers:0x0000000000000083 · 5 bytes"]
  vn_53["v53 · registers:0x0000000000000080 · 8 bytes · uVar1"]
  vn_54["v54 · registers:0x0000000000000086 · 2 bytes"]
  vn_57["v57 · registers:0x0000000000000080 · 2 bytes"]
  vn_59["v59 · const:0x0000000000000000 · 8 bytes"]
  vn_60["v60 · registers:0x0000000000000080 · 6 bytes"]
  vn_61["v61 · registers:0x0000000000000080 · 8 bytes · uVar1"]
  vn_62["v62 · registers:0x0000000000000080 · 8 bytes · uVar1"]
  vn_65["v65 · registers:0x0000000000000080 · 8 bytes · initial"]
  vn_68["v68 · registers:0x0000000000000088 · 4 bytes · count"]
  vn_90["v90 · unique:0x0000000010000003 · 7 bytes"]
  vn_96["v96 · unique:0x000000001000000e · 8 bytes"]
  vn_97["v97 · const:0x0000000000000008 · 4 bytes"]
  vn_98["v98 · const:0x000000ffffffffff · 8 bytes"]
  vn_99["v99 · unique:0x0000000010000016 · 8 bytes"]
  vn_100["v100 · const:0x0000000000000008 · 4 bytes"]
  vn_101["v101 · unique:0x000000001000001e · 8 bytes"]
  vn_102["v102 · const:0x0000000000000030 · 4 bytes"]
  vn_103["v103 · const:0x0000000000000000 · 4 bytes"]
  vn_104["v104 · unique:0x0000000010000026 · 8 bytes"]
  vn_105["v105 · const:0x0000000000000018 · 4 bytes"]
  vn_106["v106 · const:0x0000000000000000 · 4 bytes"]
  vn_107["v107 · const:0x0000000000000001 · 4 bytes"]
  vn_108["v108 · unique:0x000000001000002e · 8 bytes"]
  op_2{"op 2 · goto · 0x0000000000008402"}
  vn_4 -->|in 0| op_2
  op_3{"op 3 · != · 0x0000000000008403"}
  vn_68 -->|in 0| op_3
  vn_7 -->|in 1| op_3
  op_3 -->|out| vn_5
  op_4{"op 4 · goto · 0x0000000000008404"}
  vn_8 -->|in 0| op_4
  vn_5 -->|in 1| op_4
  op_6{"op 6 · &amp; · 0x0000000000008406"}
  vn_68 -->|in 0| op_6
  vn_14 -->|in 1| op_6
  op_6 -->|out| vn_12
  op_7{"op 7 · == · 0x0000000000008407"}
  vn_108 -->|in 0| op_7
  vn_17 -->|in 1| op_7
  op_7 -->|out| vn_15
  op_8{"op 8 · goto · 0x0000000000008408"}
  vn_18 -->|in 0| op_8
  vn_15 -->|in 1| op_8
  op_10{"op 10 · goto · 0x000000000000840a"}
  vn_22 -->|in 0| op_10
  op_11{"op 11 · &gt;&gt; · 0x000000000000840c"}
  vn_62 -->|in 0| op_11
  vn_25 -->|in 1| op_11
  op_11 -->|out| vn_23
  op_12{"op 12 · ^ · 0x000000000000840d"}
  vn_23 -->|in 0| op_12
  vn_65 -->|in 1| op_12
  op_12 -->|out| vn_26
  op_13{"op 13 · - · 0x000000000000840e"}
  vn_68 -->|in 0| op_13
  vn_107 -->|in 1| op_13
  op_13 -->|out| vn_29
  op_14{"op 14 · goto · 0x000000000000840f"}
  vn_32 -->|in 0| op_14
  op_16{"op 16 · &gt;&gt; · 0x0000000000008410"}
  vn_65 -->|in 0| op_16
  vn_97 -->|in 1| op_16
  op_16 -->|out| vn_96
  op_17{"op 17 · &amp; · 0x0000000000008411"}
  vn_96 -->|in 0| op_17
  vn_98 -->|in 1| op_17
  op_17 -->|out| vn_38
  op_18{"op 18 · return · 0x0000000000008412"}
  vn_40 -->|in 0| op_18
  vn_38 -->|in 1| op_18
  op_19{"op 19 · SUB · 0x000000000000840b"}
  vn_104 -->|in 0| op_19
  vn_106 -->|in 1| op_19
  op_19 -->|out| vn_46
  op_22{"op 22 · &lt;&lt; · 0x000000000000840b"}
  vn_99 -->|in 0| op_22
  vn_100 -->|in 1| op_22
  op_22 -->|out| vn_53
  op_23{"op 23 · SUB · 0x0000000000008409"}
  vn_101 -->|in 0| op_23
  vn_103 -->|in 1| op_23
  op_23 -->|out| vn_54
  op_24{"op 24 · SUB · 0x0000000000008409"}
  vn_65 -->|in 0| op_24
  vn_59 -->|in 1| op_24
  op_24 -->|out| vn_57
  op_25{"op 25 · CONCAT · 0x0000000000008409"}
  vn_44 -->|in 0| op_25
  vn_57 -->|in 1| op_25
  op_25 -->|out| vn_60
  op_26{"op 26 · CONCAT · 0x0000000000008409"}
  vn_54 -->|in 0| op_26
  vn_60 -->|in 1| op_26
  op_26 -->|out| vn_61
  op_27{"op 27 · MULTIEQUAL · 0x000000000000840c"}
  vn_61 -->|in 0| op_27
  vn_53 -->|in 1| op_27
  op_27 -->|out| vn_62
  op_28{"op 28 · MULTIEQUAL · 0x0000000000008403"}
  vn_42 -->|in 0| op_28
  vn_26 -->|in 1| op_28
  op_28 -->|out| vn_65
  op_29{"op 29 · MULTIEQUAL · 0x0000000000008403"}
  vn_45 -->|in 0| op_29
  vn_29 -->|in 1| op_29
  op_29 -->|out| vn_68
  op_34{"op 34 · CONCAT · 0x000000000000840b"}
  vn_46 -->|in 0| op_34
  vn_43 -->|in 1| op_34
  op_34 -->|out| vn_90
  op_36{"op 36 · ZEXT · 0x000000000000840b"}
  vn_90 -->|in 0| op_36
  op_36 -->|out| vn_99
  op_37{"op 37 · &gt;&gt; · 0x0000000000008409"}
  vn_65 -->|in 0| op_37
  vn_102 -->|in 1| op_37
  op_37 -->|out| vn_101
  op_38{"op 38 · &gt;&gt; · 0x000000000000840b"}
  vn_65 -->|in 0| op_38
  vn_105 -->|in 1| op_38
  op_38 -->|out| vn_104
  op_39{"op 39 · (cast) · 0x0000000000008407"}
  vn_12 -->|in 0| op_39
  op_39 -->|out| vn_108
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_4 varnode
  class vn_5 varnode
  class vn_7 varnode
  class vn_8 varnode
  class vn_12 varnode
  class vn_14 varnode
  class vn_15 varnode
  class vn_17 varnode
  class vn_18 varnode
  class vn_22 varnode
  class vn_23 varnode
  class vn_25 varnode
  class vn_26 varnode
  class vn_29 varnode
  class vn_32 varnode
  class vn_38 varnode
  class vn_40 varnode
  class vn_42 varnode
  class vn_43 varnode
  class vn_44 varnode
  class vn_45 varnode
  class vn_46 varnode
  class vn_53 varnode
  class vn_54 varnode
  class vn_57 varnode
  class vn_59 varnode
  class vn_60 varnode
  class vn_61 varnode
  class vn_62 varnode
  class vn_65 varnode
  class vn_68 varnode
  class vn_90 varnode
  class vn_96 varnode
  class vn_97 varnode
  class vn_98 varnode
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
  class op_2 operation
  class op_3 operation
  class op_4 operation
  class op_6 operation
  class op_7 operation
  class op_8 operation
  class op_10 operation
  class op_11 operation
  class op_12 operation
  class op_13 operation
  class op_14 operation
  class op_16 operation
  class op_17 operation
  class op_18 operation
  class op_19 operation
  class op_22 operation
  class op_23 operation
  class op_24 operation
  class op_25 operation
  class op_26 operation
  class op_27 operation
  class op_28 operation
  class op_29 operation
  class op_34 operation
  class op_36 operation
  class op_37 operation
  class op_38 operation
  class op_39 operation
```

- **Operations:** 28
- **Varnodes:** 45

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 2 | `0x0000000000008402` | `goto` | 0 | v4 | _none_ |
| 3 | `0x0000000000008403` | `!=` | 1 | v68, v7 | v5 |
| 4 | `0x0000000000008404` | `goto` | 1 | v8, v5 | _none_ |
| 6 | `0x0000000000008406` | `&` | 3 | v68, v14 | v12 |
| 7 | `0x0000000000008407` | `==` | 3 | v108, v17 | v15 |
| 8 | `0x0000000000008408` | `goto` | 3 | v18, v15 | _none_ |
| 10 | `0x000000000000840a` | `goto` | 5 | v22 | _none_ |
| 11 | `0x000000000000840c` | `>>` | 6 | v62, v25 | v23 |
| 12 | `0x000000000000840d` | `^` | 6 | v23, v65 | v26 |
| 13 | `0x000000000000840e` | `-` | 6 | v68, v107 | v29 |
| 14 | `0x000000000000840f` | `goto` | 6 | v32 | _none_ |
| 16 | `0x0000000000008410` | `>>` | 2 | v65, v97 | v96 |
| 17 | `0x0000000000008411` | `&` | 2 | v96, v98 | v38 |
| 18 | `0x0000000000008412` | `return` | 2 | v40, v38 | _none_ |
| 19 | `0x000000000000840b` | `SUB` | 4 | v104, v106 | v46 |
| 22 | `0x000000000000840b` | `<<` | 4 | v99, v100 | v53 |
| 23 | `0x0000000000008409` | `SUB` | 5 | v101, v103 | v54 |
| 24 | `0x0000000000008409` | `SUB` | 5 | v65, v59 | v57 |
| 25 | `0x0000000000008409` | `CONCAT` | 5 | v44, v57 | v60 |
| 26 | `0x0000000000008409` | `CONCAT` | 5 | v54, v60 | v61 |
| 27 | `0x000000000000840c` | `MULTIEQUAL` | 6 | v61, v53 (0<-b5/out0/in0, 1<-b4/out0/in1) | v62 |
| 28 | `0x0000000000008403` | `MULTIEQUAL` | 1 | v42, v26 (0<-b0/out0/in0, 1<-b6/out0/in1) | v65 |
| 29 | `0x0000000000008403` | `MULTIEQUAL` | 1 | v45, v29 (0<-b0/out0/in0, 1<-b6/out0/in1) | v68 |
| 34 | `0x000000000000840b` | `CONCAT` | 4 | v46, v43 | v90 |
| 36 | `0x000000000000840b` | `ZEXT` | 4 | v90 | v99 |
| 37 | `0x0000000000008409` | `>>` | 5 | v65, v102 | v101 |
| 38 | `0x000000000000840b` | `>>` | 4 | v65, v105 | v104 |
| 39 | `0x0000000000008407` | `(cast)` | 3 | v12 | v108 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v4 | `program:0x0000000000008403` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v5 | `registers:0x0000000000000090` | 1 bytes | _temporary / unnamed_ | 3 |
| v7 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v8 | `program:0x0000000000008410` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v12 | `registers:0x00000000000000a0` | 8 bytes | _temporary / unnamed_ | 6 |
| v14 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v15 | `registers:0x0000000000000090` | 1 bytes | _temporary / unnamed_ | 7 |
| v17 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v18 | `program:0x000000000000840b` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v22 | `program:0x000000000000840c` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v23 | `registers:0x00000000000000a0` | 8 bytes | _temporary / unnamed_ | 11 |
| v25 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v26 | `registers:0x0000000000000080` | 8 bytes | initial | 12 |
| v29 | `registers:0x0000000000000088` | 4 bytes | count | 13 |
| v32 | `program:0x0000000000008403` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v38 | `registers:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | 17 |
| v40 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v42 | `registers:0x0000000000000010` | 8 bytes | initial | _input / undefined_ |
| v43 | `registers:0x0000000000000018` | 2 bytes | patch16 | _input / undefined_ |
| v44 | `registers:0x0000000000000020` | 4 bytes | patch32 | _input / undefined_ |
| v45 | `registers:0x0000000000000028` | 4 bytes | count | _input / undefined_ |
| v46 | `registers:0x0000000000000083` | 5 bytes | _temporary / unnamed_ | 19 |
| v53 | `registers:0x0000000000000080` | 8 bytes | uVar1 | 22 |
| v54 | `registers:0x0000000000000086` | 2 bytes | _temporary / unnamed_ | 23 |
| v57 | `registers:0x0000000000000080` | 2 bytes | _temporary / unnamed_ | 24 |
| v59 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v60 | `registers:0x0000000000000080` | 6 bytes | _temporary / unnamed_ | 25 |
| v61 | `registers:0x0000000000000080` | 8 bytes | uVar1 | 26 |
| v62 | `registers:0x0000000000000080` | 8 bytes | uVar1 | 27 |
| v65 | `registers:0x0000000000000080` | 8 bytes | initial | 28 |
| v68 | `registers:0x0000000000000088` | 4 bytes | count | 29 |
| v90 | `unique:0x0000000010000003` | 7 bytes | _temporary / unnamed_ | 34 |
| v96 | `unique:0x000000001000000e` | 8 bytes | _temporary / unnamed_ | 16 |
| v97 | `const:0x0000000000000008` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v98 | `const:0x000000ffffffffff` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v99 | `unique:0x0000000010000016` | 8 bytes | _temporary / unnamed_ | 36 |
| v100 | `const:0x0000000000000008` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v101 | `unique:0x000000001000001e` | 8 bytes | _temporary / unnamed_ | 37 |
| v102 | `const:0x0000000000000030` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v103 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v104 | `unique:0x0000000010000026` | 8 bytes | _temporary / unnamed_ | 38 |
| v105 | `const:0x0000000000000018` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v106 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v107 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v108 | `unique:0x000000001000002e` | 8 bytes | _temporary / unnamed_ | 39 |

#### Native High P-Code listing

```text
bool = V144:1(0x00008403:3) implied (consumed=0xff) (internal=<native-object-address>) (create=0x5)
bool = V144:1(0x00008407:7) implied (consumed=0xff) (internal=<native-object-address>) (create=0xf)
code() = p0x00008403:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x20)
code() = p0x00008403:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x4)
code() = p0x0000840b:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x12)
code() = p0x0000840c:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x16)
code() = p0x00008410:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x8)
int2 = V128+6:2(0x00008409:17) implied (consumed=0xffff) (internal=<native-object-address>) (create=0x36)
int2 = V128:2(0x00008409:18) implied (consumed=0xfe00) (internal=<native-object-address>) (create=0x39)
int4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x19)
int4 = #0x8:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x61)
int4 = #0x8:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x64)
uint16_t = A1:2(i) mapped tlock nlock (consumed=0xfffe) (internal=<native-object-address>) (create=0x2b)
uint32 = A2:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2c)
uint32 = A3:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2d)
uint32 = V160(0x00008406:6) implied (consumed=0x1) (internal=<native-object-address>) (create=0xc)
uint4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x7)
uint4 = #0x1:4 (consumed=0x1) (internal=<native-object-address>) (create=0xe)
uint4 = #0x1:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6b)
uint4 = V136:4(0x00008403:1d) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x44)
uint4 = V136:4(0x0000840e:d) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1d)
uint64_t = A0(i) mapped tlock nlock (consumed=0xffffffffffffff00) (internal=<native-object-address>) (create=0x2a)
uint64_t = RRET(0x00008411:11) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x26)
uint64_t = u0x1000000e(0x00008410:10) implied (consumed=0xffffffffff) (internal=<native-object-address>) (create=0x60)
uint64_t = u0x1000001e(0x00008409:25) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x65)
uint64_t = u0x10000026(0x0000840b:26) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x68)
uint8 = #0x0:4 (consumed=0x1) (internal=<native-object-address>) (create=0x11)
uint8 = #0xffffffffff (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x62)
uint8 = V128(0x00008403:1c) (consumed=0xffffffffffffff00) (internal=<native-object-address>) (create=0x41)
uint8 = V128(0x00008409:1a) (consumed=0xfffffffffffffe00) (internal=<native-object-address>) (create=0x3d)
uint8 = V128(0x0000840b:16) mapped (consumed=0xfffffffffffffe00) (internal=<native-object-address>) (create=0x35)
uint8 = V128(0x0000840c:1b) (consumed=0xfffffffffffffe00) (internal=<native-object-address>) (create=0x3e)
uint8 = V128(0x0000840d:c) (consumed=0xffffffffffffff00) (internal=<native-object-address>) (create=0x1a)
uint8 = V160(0x0000840c:b) implied (consumed=0xffffffffffffff00) (internal=<native-object-address>) (create=0x17)
uint8 = u0x10000016(0x0000840b:24) implied (consumed=0xfffffffffffffe) (internal=<native-object-address>) (create=0x63)
uint8 = u0x1000002e(0x00008407:27) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6c)
unkbyte5 = V128+3:5(0x0000840b:13) implied (consumed=0xffffffffff) (internal=<native-object-address>) (create=0x2e)
unkbyte6 = V128:6(0x00008409:19) implied (consumed=0xfffffffffe00) (internal=<native-object-address>) (create=0x3c)
unkbyte7 = u0x10000003:7(0x0000840b:22) implied (consumed=0xfffffffffffffe) (internal=<native-object-address>) (create=0x5a)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x67)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6a)
xunknown4 = #0x18:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x69)
xunknown4 = #0x30:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x66)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x28)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3b)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

uint64_t generic_lowpcode_cc
partial_register_feedback(uint64_t initial,uint16_t patch16,uint32 patch32,uint32 count)

{
  uint8 uVar1;

  for (; count != 0; count = count - 1) {
    if ((uint8)(count & 1) == 0) {
      uVar1 = CONCAT26((int2)(initial >> 0x30),CONCAT42(patch32,(int2)initial));
    }
    else {
      uVar1 = (uint8)CONCAT52((unkint5)(initial >> 0x18),patch16) << 8;
    }
    initial = uVar1 >> 1 ^ initial;
  }
  return initial >> 8 & 0xffffffffff;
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
bool = V144:1(0x00008403:3) implied (consumed=0xff) (internal=<native-object-address>) (create=0x5)
bool = V144:1(0x00008407:7) implied (consumed=0xff) (internal=<native-object-address>) (create=0xf)
code() = p0x00008403:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x20)
code() = p0x00008403:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x4)
code() = p0x0000840b:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x12)
code() = p0x0000840c:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x16)
code() = p0x00008410:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x8)
int2 = V128+6:2(0x00008409:17) implied (consumed=0xffff) (internal=<native-object-address>) (create=0x36)
int2 = V128:2(0x00008409:18) implied (consumed=0xfe00) (internal=<native-object-address>) (create=0x39)
int4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x19)
int4 = #0x8:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x61)
int4 = #0x8:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x64)
uint16_t = A1:2(i) mapped tlock nlock (consumed=0xfffe) (internal=<native-object-address>) (create=0x2b)
uint32 = A2:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2c)
uint32 = A3:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2d)
uint32 = V160(0x00008406:6) implied (consumed=0x1) (internal=<native-object-address>) (create=0xc)
uint4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x7)
uint4 = #0x1:4 (consumed=0x1) (internal=<native-object-address>) (create=0xe)
uint4 = #0x1:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6b)
uint4 = V136:4(0x00008403:1d) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x44)
uint4 = V136:4(0x0000840e:d) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1d)
uint64_t = A0(i) mapped tlock nlock (consumed=0xffffffffffffff00) (internal=<native-object-address>) (create=0x2a)
uint64_t = RRET(0x00008411:11) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x26)
uint64_t = u0x1000000e(0x00008410:10) implied (consumed=0xffffffffff) (internal=<native-object-address>) (create=0x60)
uint64_t = u0x1000001e(0x00008409:25) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x65)
uint64_t = u0x10000026(0x0000840b:26) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x68)
uint8 = #0x0:4 (consumed=0x1) (internal=<native-object-address>) (create=0x11)
uint8 = #0xffffffffff (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x62)
uint8 = V128(0x00008403:1c) (consumed=0xffffffffffffff00) (internal=<native-object-address>) (create=0x41)
uint8 = V128(0x00008409:1a) (consumed=0xfffffffffffffe00) (internal=<native-object-address>) (create=0x3d)
uint8 = V128(0x0000840b:16) mapped (consumed=0xfffffffffffffe00) (internal=<native-object-address>) (create=0x35)
uint8 = V128(0x0000840c:1b) (consumed=0xfffffffffffffe00) (internal=<native-object-address>) (create=0x3e)
uint8 = V128(0x0000840d:c) (consumed=0xffffffffffffff00) (internal=<native-object-address>) (create=0x1a)
uint8 = V160(0x0000840c:b) implied (consumed=0xffffffffffffff00) (internal=<native-object-address>) (create=0x17)
uint8 = u0x10000016(0x0000840b:24) implied (consumed=0xfffffffffffffe) (internal=<native-object-address>) (create=0x63)
uint8 = u0x1000002e(0x00008407:27) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6c)
unkbyte5 = V128+3:5(0x0000840b:13) implied (consumed=0xffffffffff) (internal=<native-object-address>) (create=0x2e)
unkbyte6 = V128:6(0x00008409:19) implied (consumed=0xfffffffffe00) (internal=<native-object-address>) (create=0x3c)
unkbyte7 = u0x10000003:7(0x0000840b:22) implied (consumed=0xfffffffffffffe) (internal=<native-object-address>) (create=0x5a)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x67)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6a)
xunknown4 = #0x18:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x69)
xunknown4 = #0x30:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x66)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x28)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3b)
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

