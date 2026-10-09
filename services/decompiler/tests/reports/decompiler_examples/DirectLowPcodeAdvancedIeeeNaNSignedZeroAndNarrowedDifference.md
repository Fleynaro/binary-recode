# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeAdvancedIeeeNaNSignedZeroAndNarrowedDifference`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeAdvancedIeeeNaNSignedZeroAndNarrowedDifference

> IEEE classification preserves NaN guards, zero signs and binary32 narrowing.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeAdvancedIeeeNaNSignedZeroAndNarrowedDifference` |
| Entry | `0x0000000000009800` |
| Function interval (end exclusive) | `[0x0000000000009800, 0x0000000000009826)` |
| Input size | 38 P-Code operations |
| Provider source records | 38 |
| Direct Low P-Code operations | 38 |
| Native SSA operations / Varnodes | 44 / 62 |
| CFG blocks | 1 |
| Input context | Direct generic 64-bit P-Code provider; Sleigh was bypassed |
| C output size | 456 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000009800`
- **Function interval (end exclusive):** `[0x0000000000009800, 0x0000000000009826)`
- **Provider context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000009800`

```text
registers:0x0000000000000080:1 = FLOAT_NAN(registers:0x0000000000000010:8)
```

#### Source address `0x0000000000009801`

```text
registers:0x0000000000000088:1 = FLOAT_NAN(registers:0x0000000000000018:8)
```

#### Source address `0x0000000000009802`

```text
registers:0x0000000000000090:1 = BOOL_OR(registers:0x0000000000000080:1, registers:0x0000000000000088:1)
```

#### Source address `0x0000000000009803`

```text
CBRANCH(program:0x0000000000009820:8, registers:0x0000000000000090:1)
```

#### Source address `0x0000000000009804`

```text
registers:0x0000000000000098:1 = FLOAT_EQUAL(registers:0x0000000000000010:8, const:0x0000000000000000:8)
```

#### Source address `0x0000000000009805`

```text
registers:0x00000000000000a0:1 = FLOAT_EQUAL(registers:0x0000000000000018:8, const:0x0000000000000000:8)
```

#### Source address `0x0000000000009806`

```text
registers:0x00000000000000a8:1 = BOOL_AND(registers:0x0000000000000098:1, registers:0x00000000000000a0:1)
```

#### Source address `0x0000000000009807`

```text
CBRANCH(program:0x0000000000009816:8, registers:0x00000000000000a8:1)
```

#### Source address `0x0000000000009808`

```text
registers:0x00000000000000b0:8 = FLOAT_SUB(registers:0x0000000000000010:8, registers:0x0000000000000018:8)
```

#### Source address `0x0000000000009809`

```text
registers:0x00000000000000b8:4 = FLOAT2FLOAT(registers:0x00000000000000b0:8)
```

#### Source address `0x000000000000980a`

```text
registers:0x00000000000000c0:8 = FLOAT2FLOAT(registers:0x00000000000000b8:4)
```

#### Source address `0x000000000000980b`

```text
registers:0x0000000000000090:1 = FLOAT_NAN(registers:0x00000000000000c0:8)
```

#### Source address `0x000000000000980c`

```text
CBRANCH(program:0x0000000000009824:8, registers:0x0000000000000090:1)
```

#### Source address `0x000000000000980d`

```text
registers:0x00000000000000c8:1 = FLOAT_EQUAL(registers:0x00000000000000c0:8, const:0x0000000000000000:8)
```

#### Source address `0x000000000000980e`

```text
CBRANCH(program:0x0000000000009822:8, registers:0x00000000000000c8:1)
```

#### Source address `0x000000000000980f`

```text
registers:0x00000000000000d0:8 = FLOAT_DIV(const:0x3ff0000000000000:8, registers:0x00000000000000c0:8)
```

#### Source address `0x0000000000009810`

```text
registers:0x00000000000000d8:1 = FLOAT_LESS(registers:0x00000000000000d0:8, const:0x0000000000000000:8)
```

#### Source address `0x0000000000009811`

```text
CBRANCH(program:0x0000000000009814:8, registers:0x00000000000000d8:1)
```

#### Source address `0x0000000000009812`

```text
registers:0x0000000000000000:4 = COPY(const:0x0000000000000004:4)
```

#### Source address `0x0000000000009813`

```text
RETURN(const:0x0000000000000000:8)
```

#### Source address `0x0000000000009814`

```text
registers:0x0000000000000000:4 = COPY(const:0x0000000000000005:4)
```

#### Source address `0x0000000000009815`

```text
RETURN(const:0x0000000000000000:8)
```

#### Source address `0x0000000000009816`

```text
registers:0x00000000000000e0:8 = COPY(registers:0x0000000000000010:8)
```

#### Source address `0x0000000000009817`

```text
registers:0x00000000000000e8:8 = COPY(registers:0x0000000000000018:8)
```

#### Source address `0x0000000000009818`

```text
registers:0x00000000000000f0:8 = INT_RIGHT(registers:0x00000000000000e0:8, const:0x000000000000003f:4)
```

#### Source address `0x0000000000009819`

```text
registers:0x00000000000000f8:8 = INT_RIGHT(registers:0x00000000000000e8:8, const:0x000000000000003f:4)
```

#### Source address `0x000000000000981a`

```text
registers:0x0000000000000100:8 = INT_LEFT(registers:0x00000000000000f0:8, const:0x0000000000000001:4)
```

#### Source address `0x000000000000981b`

```text
registers:0x0000000000000100:8 = INT_ADD(registers:0x0000000000000100:8, registers:0x00000000000000f8:8)
```

#### Source address `0x000000000000981c`

```text
registers:0x0000000000000100:8 = INT_ADD(registers:0x0000000000000100:8, const:0x000000000000000a:8)
```

#### Source address `0x000000000000981d`

```text
registers:0x0000000000000108:4 = SUBPIECE(registers:0x0000000000000100:8, const:0x0000000000000000:4)
```

#### Source address `0x000000000000981e`

```text
registers:0x0000000000000000:4 = COPY(registers:0x0000000000000108:4)
```

#### Source address `0x000000000000981f`

```text
RETURN(const:0x0000000000000000:8)
```

#### Source address `0x0000000000009820`

```text
registers:0x0000000000000000:4 = COPY(const:0x0000000000000003:4)
```

#### Source address `0x0000000000009821`

```text
RETURN(const:0x0000000000000000:8)
```

#### Source address `0x0000000000009822`

```text
registers:0x0000000000000000:4 = COPY(const:0x0000000000000006:4)
```

#### Source address `0x0000000000009823`

```text
RETURN(const:0x0000000000000000:8)
```

#### Source address `0x0000000000009824`

```text
registers:0x0000000000000000:4 = COPY(const:0x0000000000000007:4)
```

#### Source address `0x0000000000009825`

```text
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint32 |
| Calling convention | generic_lowpcode_cc |
| Full prototype | uint32 generic_lowpcode_cc (float64 x @ registers:0x0000000000000010:8, float64 y @ registers:0x0000000000000018:8) → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| x | float64 | `registers:0x0000000000000010:8` |
| y | float64 | `registers:0x0000000000000018:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| float64 | 8 bytes | floating point | true | _no additional definition_ |
| uint32 | 4 bytes | unsigned integer | false | _no additional definition_ |

## Low P-Code (direct provider input)

This is the canonical provider input before native high-level analysis.

```text
0
Basic Block 0 0x00009800-0x00009803
0x00009800:0:	V128:1(0x00009800:0) = NAN(A0(free))
0x00009801:1:	V136:1(0x00009801:1) = NAN(A1(free))
0x00009802:2:	V144:1(0x00009802:2) = V128:1(free) || V136:1(free)
0x00009803:3:	goto Block_0:0x00009820 if (V144:1(free) != 0) else Block_0:0x00009804
Basic Block 0 0x00009804-0x00009807
0x00009804:4:	V152:1(0x00009804:4) = A0(free) f== #0x0
0x00009805:5:	V160:1(0x00009805:5) = A1(free) f== #0x0
0x00009806:6:	V168:1(0x00009806:6) = V152:1(free) && V160:1(free)
0x00009807:7:	goto Block_0:0x00009816 if (V168:1(free) != 0) else Block_0:0x00009808
Basic Block 0 0x00009808-0x0000980c
0x00009808:8:	V176(0x00009808:8) = A0(free) f- A1(free)
0x00009809:9:	V184:4(0x00009809:9) = FLOAT2FLOAT(V176(free))
0x0000980a:a:	V192(0x0000980a:a) = FLOAT2FLOAT(V184:4(free))
0x0000980b:b:	V144:1(0x0000980b:b) = NAN(V192(free))
0x0000980c:c:	goto Block_0:0x00009824 if (V144:1(free) != 0) else Block_0:0x0000980d
Basic Block 0 0x0000980d-0x0000980e
0x0000980d:d:	V200:1(0x0000980d:d) = V192(free) f== #0x0
0x0000980e:e:	goto Block_0:0x00009822 if (V200:1(free) != 0) else Block_0:0x0000980f
Basic Block 0 0x0000980f-0x00009811
0x0000980f:f:	V208(0x0000980f:f) = #0x3ff0000000000000 f/ V192(free)
0x00009810:10:	V216:1(0x00009810:10) = V208(free) f< #0x0
0x00009811:11:	goto Block_0:0x00009814 if (V216:1(free) != 0) else Block_0:0x00009812
Basic Block 0 0x00009812-0x00009813
0x00009812:12:	RRET:4(0x00009812:12) = #0x4:4
0x00009813:13:	return(#0x0)
Basic Block 0 0x00009814-0x00009815
0x00009814:14:	RRET:4(0x00009814:14) = #0x5:4
0x00009815:15:	return(#0x0)
Basic Block 0 0x00009822-0x00009823
0x00009822:16:	RRET:4(0x00009822:16) = #0x6:4
0x00009823:17:	return(#0x0)
Basic Block 0 0x00009824-0x00009825
0x00009824:18:	RRET:4(0x00009824:18) = #0x7:4
0x00009825:19:	return(#0x0)
Basic Block 0 0x00009816-0x0000981f
0x00009816:1a:	V224(0x00009816:1a) = A0(free)
0x00009817:1b:	V232(0x00009817:1b) = A1(free)
0x00009818:1c:	V240(0x00009818:1c) = V224(free) >> #0x3f:4
0x00009819:1d:	V248(0x00009819:1d) = V232(free) >> #0x3f:4
0x0000981a:1e:	V256(0x0000981a:1e) = V240(free) << #0x1:4
0x0000981b:1f:	V256(0x0000981b:1f) = V256(free) + V248(free)
0x0000981c:20:	V256(0x0000981c:20) = V256(free) + #0xa
0x0000981d:21:	V264:4(0x0000981d:21) = SUB84(V256(free),#0x0:4)
0x0000981e:22:	RRET:4(0x0000981e:22) = V264:4(free)
0x0000981f:23:	return(#0x0)
Basic Block 0 0x00009820-0x00009821
0x00009820:24:	RRET:4(0x00009820:24) = #0x3:4
0x00009821:25:	return(#0x0)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000009800–0x0000000000009825 · 38 instructions&lt;br/&gt;LOW_PCODE RETURN"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000009800–0x0000000000009825` | 38 | `LOW_PCODE RETURN` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  If (no exit) block 0
    List block 0
      If block 0
        List block 0
          If block 0
            Basic Block 0 0x00009800-0x00009803
            Basic Block 1 0x00009820-0x00009821
          Basic Block 2 0x00009804-0x00009807
        Basic Block 3 0x00009816-0x0000981f
      List block 4
        If block 4
          Basic Block 4 0x00009808-0x0000980c
          Basic Block 5 0x00009824-0x00009825
        Basic Block 6 0x0000980d-0x0000980e
    Basic Block 7 0x00009822-0x00009823
    If (no exit) block 8
      Basic Block 8 0x0000980f-0x00009811
      Basic Block 10 0x00009812-0x00009813
      Basic Block 9 0x00009814-0x00009815
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000009800"]
  high_block_1["High block 1 · 0x0000000000009820"]
  high_block_2["High block 2 · 0x0000000000009804"]
  high_block_3["High block 3 · 0x0000000000009816"]
  high_block_4["High block 4 · 0x0000000000009808"]
  high_block_5["High block 5 · 0x0000000000009824"]
  high_block_6["High block 6 · 0x000000000000980d"]
  high_block_7["High block 7 · 0x0000000000009822"]
  high_block_8["High block 8 · 0x000000000000980f"]
  high_block_9["High block 9 · 0x0000000000009814"]
  high_block_10["High block 10 · 0x0000000000009812"]
  high_block_0 -->|"out 0 / in 0"| high_block_2
  high_block_0 -->|"out 1 / in 0"| high_block_1
  high_block_2 -->|"out 0 / in 0"| high_block_4
  high_block_2 -->|"out 1 / in 0"| high_block_3
  high_block_4 -->|"out 0 / in 0"| high_block_6
  high_block_4 -->|"out 1 / in 0"| high_block_5
  high_block_6 -->|"out 0 / in 0"| high_block_8
  high_block_6 -->|"out 1 / in 0"| high_block_7
  high_block_8 -->|"out 0 / in 0"| high_block_9
  high_block_8 -->|"out 1 / in 0"| high_block_10
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `program` | `0x0000000000009800` |
| 1 | `program` | `0x0000000000009820` |
| 2 | `program` | `0x0000000000009804` |
| 3 | `program` | `0x0000000000009816` |
| 4 | `program` | `0x0000000000009808` |
| 5 | `program` | `0x0000000000009824` |
| 6 | `program` | `0x000000000000980d` |
| 7 | `program` | `0x0000000000009822` |
| 8 | `program` | `0x000000000000980f` |
| 9 | `program` | `0x0000000000009814` |
| 10 | `program` | `0x0000000000009812` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 2 | 0 | 0 | _none_ |
| 0 | 1 | 1 | 0 | _none_ |
| 2 | 4 | 0 | 0 | _none_ |
| 2 | 3 | 1 | 0 | _none_ |
| 4 | 6 | 0 | 0 | _none_ |
| 4 | 5 | 1 | 0 | _none_ |
| 6 | 8 | 0 | 0 | _none_ |
| 6 | 7 | 1 | 0 | _none_ |
| 8 | 9 | 0 | 0 | _none_ |
| 8 | 10 | 1 | 0 | _none_ |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_0["v0 · registers:0x0000000000000080 · 1 bytes"]
  vn_2["v2 · registers:0x0000000000000088 · 1 bytes"]
  vn_4["v4 · registers:0x0000000000000090 · 1 bytes"]
  vn_7["v7 · program:0x0000000000009820 · 1 bytes"]
  vn_9["v9 · registers:0x0000000000000098 · 1 bytes"]
  vn_11["v11 · const:0x0000000000000000 · 8 bytes"]
  vn_12["v12 · registers:0x00000000000000a0 · 1 bytes"]
  vn_14["v14 · const:0x0000000000000000 · 8 bytes"]
  vn_15["v15 · registers:0x00000000000000a8 · 1 bytes"]
  vn_18["v18 · program:0x0000000000009816 · 1 bytes"]
  vn_20["v20 · registers:0x00000000000000b0 · 8 bytes"]
  vn_23["v23 · registers:0x00000000000000b8 · 4 bytes · fVar1"]
  vn_27["v27 · registers:0x0000000000000090 · 1 bytes"]
  vn_29["v29 · program:0x0000000000009824 · 1 bytes"]
  vn_31["v31 · registers:0x00000000000000c8 · 1 bytes"]
  vn_34["v34 · program:0x0000000000009822 · 1 bytes"]
  vn_39["v39 · registers:0x00000000000000d8 · 1 bytes"]
  vn_42["v42 · program:0x0000000000009814 · 1 bytes"]
  vn_44["v44 · registers:0x0000000000000000 · 4 bytes"]
  vn_45["v45 · const:0x0000000000000004 · 4 bytes"]
  vn_46["v46 · const:0x0000000000000000 · 8 bytes"]
  vn_47["v47 · registers:0x0000000000000000 · 4 bytes"]
  vn_48["v48 · const:0x0000000000000005 · 4 bytes"]
  vn_49["v49 · const:0x0000000000000000 · 8 bytes"]
  vn_50["v50 · registers:0x0000000000000000 · 4 bytes"]
  vn_51["v51 · const:0x0000000000000006 · 4 bytes"]
  vn_52["v52 · const:0x0000000000000000 · 8 bytes"]
  vn_53["v53 · registers:0x0000000000000000 · 4 bytes"]
  vn_54["v54 · const:0x0000000000000007 · 4 bytes"]
  vn_55["v55 · const:0x0000000000000000 · 8 bytes"]
  vn_75["v75 · registers:0x0000000000000108 · 4 bytes"]
  vn_78["v78 · registers:0x0000000000000000 · 4 bytes"]
  vn_80["v80 · const:0x0000000000000000 · 8 bytes"]
  vn_81["v81 · registers:0x0000000000000000 · 4 bytes"]
  vn_82["v82 · const:0x0000000000000003 · 4 bytes"]
  vn_83["v83 · const:0x0000000000000000 · 8 bytes"]
  vn_90["v90 · registers:0x0000000000000010 · 8 bytes · x"]
  vn_91["v91 · registers:0x0000000000000018 · 8 bytes · y"]
  vn_95["v95 · unique:0x0000000010000004 · 4 bytes"]
  vn_96["v96 · const:0x0000000000000000 · 4 bytes"]
  vn_97["v97 · const:0x000000003f800000 · 4 bytes"]
  vn_98["v98 · const:0x0000000000000000 · 4 bytes"]
  vn_102["v102 · unique:0x0000000010000010 · 4 bytes"]
  vn_106["v106 · unique:0x0000000010000018 · 4 bytes"]
  vn_111["v111 · const:0x000000000000000a · 4 bytes"]
  vn_116["v116 · unique:0x0000000010000028 · 4 bytes"]
  vn_123["v123 · unique:0x0000000010000034 · 4 bytes"]
  vn_132["v132 · const:0x00000000fffffffe · 4 bytes"]
  vn_133["v133 · unique:0x000000001000003c · 8 bytes"]
  vn_134["v134 · const:0x000000000000003f · 4 bytes"]
  vn_135["v135 · const:0x0000000000000000 · 4 bytes"]
  vn_136["v136 · unique:0x0000000010000044 · 8 bytes"]
  vn_137["v137 · const:0x000000000000003f · 4 bytes"]
  vn_138["v138 · const:0x0000000000000000 · 4 bytes"]
  vn_139["v139 · unique:0x000000001000004c · 8 bytes"]
  vn_140["v140 · unique:0x0000000010000054 · 8 bytes"]
  vn_141["v141 · unique:0x000000001000005c · 8 bytes"]
  vn_142["v142 · unique:0x0000000010000064 · 8 bytes"]
  vn_143["v143 · unique:0x000000001000006c · 8 bytes"]
  vn_144["v144 · unique:0x0000000010000074 · 8 bytes"]
  vn_145["v145 · unique:0x000000001000007c · 8 bytes"]
  vn_146["v146 · unique:0x0000000010000084 · 8 bytes"]
  op_0{"op 0 · NAN · 0x0000000000009800"}
  vn_139 -->|in 0| op_0
  op_0 -->|out| vn_0
  op_1{"op 1 · NAN · 0x0000000000009801"}
  vn_140 -->|in 0| op_1
  op_1 -->|out| vn_2
  op_2{"op 2 · || · 0x0000000000009802"}
  vn_0 -->|in 0| op_2
  vn_2 -->|in 1| op_2
  op_2 -->|out| vn_4
  op_3{"op 3 · goto · 0x0000000000009803"}
  vn_7 -->|in 0| op_3
  vn_4 -->|in 1| op_3
  op_4{"op 4 · == · 0x0000000000009804"}
  vn_141 -->|in 0| op_4
  vn_11 -->|in 1| op_4
  op_4 -->|out| vn_9
  op_5{"op 5 · == · 0x0000000000009805"}
  vn_142 -->|in 0| op_5
  vn_14 -->|in 1| op_5
  op_5 -->|out| vn_12
  op_6{"op 6 · &amp;&amp; · 0x0000000000009806"}
  vn_9 -->|in 0| op_6
  vn_12 -->|in 1| op_6
  op_6 -->|out| vn_15
  op_7{"op 7 · goto · 0x0000000000009807"}
  vn_18 -->|in 0| op_7
  vn_15 -->|in 1| op_7
  op_8{"op 8 · - · 0x0000000000009808"}
  vn_145 -->|in 0| op_8
  vn_146 -->|in 1| op_8
  op_8 -->|out| vn_20
  op_9{"op 9 · FLOAT2FLOAT · 0x0000000000009809"}
  vn_20 -->|in 0| op_9
  op_9 -->|out| vn_23
  op_11{"op 11 · NAN · 0x000000000000980b"}
  vn_23 -->|in 0| op_11
  op_11 -->|out| vn_27
  op_12{"op 12 · goto · 0x000000000000980c"}
  vn_29 -->|in 0| op_12
  vn_27 -->|in 1| op_12
  op_13{"op 13 · == · 0x000000000000980d"}
  vn_23 -->|in 0| op_13
  vn_96 -->|in 1| op_13
  op_13 -->|out| vn_31
  op_14{"op 14 · goto · 0x000000000000980e"}
  vn_34 -->|in 0| op_14
  vn_31 -->|in 1| op_14
  op_16{"op 16 · &lt;= · 0x0000000000009810"}
  vn_98 -->|in 0| op_16
  vn_95 -->|in 1| op_16
  op_16 -->|out| vn_39
  op_17{"op 17 · goto · 0x0000000000009811"}
  vn_42 -->|in 0| op_17
  vn_39 -->|in 1| op_17
  op_18{"op 18 · copy · 0x0000000000009812"}
  vn_45 -->|in 0| op_18
  op_18 -->|out| vn_44
  op_19{"op 19 · return · 0x0000000000009813"}
  vn_46 -->|in 0| op_19
  vn_44 -->|in 1| op_19
  op_20{"op 20 · copy · 0x0000000000009814"}
  vn_48 -->|in 0| op_20
  op_20 -->|out| vn_47
  op_21{"op 21 · return · 0x0000000000009815"}
  vn_49 -->|in 0| op_21
  vn_47 -->|in 1| op_21
  op_22{"op 22 · copy · 0x0000000000009822"}
  vn_51 -->|in 0| op_22
  op_22 -->|out| vn_50
  op_23{"op 23 · return · 0x0000000000009823"}
  vn_52 -->|in 0| op_23
  vn_50 -->|in 1| op_23
  op_24{"op 24 · copy · 0x0000000000009824"}
  vn_54 -->|in 0| op_24
  op_24 -->|out| vn_53
  op_25{"op 25 · return · 0x0000000000009825"}
  vn_55 -->|in 0| op_25
  vn_53 -->|in 1| op_25
  op_30{"op 30 · * · 0x000000000000981a"}
  vn_123 -->|in 0| op_30
  vn_132 -->|in 1| op_30
  op_30 -->|out| vn_106
  op_31{"op 31 · - · 0x000000000000981b"}
  vn_106 -->|in 0| op_31
  vn_116 -->|in 1| op_31
  op_31 -->|out| vn_102
  op_32{"op 32 · + · 0x000000000000981c"}
  vn_102 -->|in 0| op_32
  vn_111 -->|in 1| op_32
  op_32 -->|out| vn_75
  op_34{"op 34 · copy · 0x000000000000981e"}
  vn_75 -->|in 0| op_34
  op_34 -->|out| vn_78
  op_35{"op 35 · return · 0x000000000000981f"}
  vn_80 -->|in 0| op_35
  vn_78 -->|in 1| op_35
  op_36{"op 36 · copy · 0x0000000000009820"}
  vn_82 -->|in 0| op_36
  op_36 -->|out| vn_81
  op_37{"op 37 · return · 0x0000000000009821"}
  vn_83 -->|in 0| op_37
  vn_81 -->|in 1| op_37
  op_39{"op 39 · / · 0x000000000000980f"}
  vn_97 -->|in 0| op_39
  vn_23 -->|in 1| op_39
  op_39 -->|out| vn_95
  op_47{"op 47 · SUB · 0x000000000000981d"}
  vn_136 -->|in 0| op_47
  vn_138 -->|in 1| op_47
  op_47 -->|out| vn_116
  op_50{"op 50 · SUB · 0x000000000000981d"}
  vn_133 -->|in 0| op_50
  vn_135 -->|in 1| op_50
  op_50 -->|out| vn_123
  op_52{"op 52 · &gt;&gt; · 0x000000000000981d"}
  vn_144 -->|in 0| op_52
  vn_134 -->|in 1| op_52
  op_52 -->|out| vn_133
  op_53{"op 53 · &gt;&gt; · 0x000000000000981d"}
  vn_143 -->|in 0| op_53
  vn_137 -->|in 1| op_53
  op_53 -->|out| vn_136
  op_54{"op 54 · (cast) · 0x0000000000009800"}
  vn_90 -->|in 0| op_54
  op_54 -->|out| vn_139
  op_55{"op 55 · (cast) · 0x0000000000009801"}
  vn_91 -->|in 0| op_55
  op_55 -->|out| vn_140
  op_56{"op 56 · (cast) · 0x0000000000009804"}
  vn_90 -->|in 0| op_56
  op_56 -->|out| vn_141
  op_57{"op 57 · (cast) · 0x0000000000009805"}
  vn_91 -->|in 0| op_57
  op_57 -->|out| vn_142
  op_58{"op 58 · (cast) · 0x000000000000981d"}
  vn_91 -->|in 0| op_58
  op_58 -->|out| vn_143
  op_59{"op 59 · (cast) · 0x000000000000981d"}
  vn_90 -->|in 0| op_59
  op_59 -->|out| vn_144
  op_60{"op 60 · (cast) · 0x0000000000009808"}
  vn_90 -->|in 0| op_60
  op_60 -->|out| vn_145
  op_61{"op 61 · (cast) · 0x0000000000009808"}
  vn_91 -->|in 0| op_61
  op_61 -->|out| vn_146
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_2 varnode
  class vn_4 varnode
  class vn_7 varnode
  class vn_9 varnode
  class vn_11 varnode
  class vn_12 varnode
  class vn_14 varnode
  class vn_15 varnode
  class vn_18 varnode
  class vn_20 varnode
  class vn_23 varnode
  class vn_27 varnode
  class vn_29 varnode
  class vn_31 varnode
  class vn_34 varnode
  class vn_39 varnode
  class vn_42 varnode
  class vn_44 varnode
  class vn_45 varnode
  class vn_46 varnode
  class vn_47 varnode
  class vn_48 varnode
  class vn_49 varnode
  class vn_50 varnode
  class vn_51 varnode
  class vn_52 varnode
  class vn_53 varnode
  class vn_54 varnode
  class vn_55 varnode
  class vn_75 varnode
  class vn_78 varnode
  class vn_80 varnode
  class vn_81 varnode
  class vn_82 varnode
  class vn_83 varnode
  class vn_90 varnode
  class vn_91 varnode
  class vn_95 varnode
  class vn_96 varnode
  class vn_97 varnode
  class vn_98 varnode
  class vn_102 varnode
  class vn_106 varnode
  class vn_111 varnode
  class vn_116 varnode
  class vn_123 varnode
  class vn_132 varnode
  class vn_133 varnode
  class vn_134 varnode
  class vn_135 varnode
  class vn_136 varnode
  class vn_137 varnode
  class vn_138 varnode
  class vn_139 varnode
  class vn_140 varnode
  class vn_141 varnode
  class vn_142 varnode
  class vn_143 varnode
  class vn_144 varnode
  class vn_145 varnode
  class vn_146 varnode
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
  class op_11 operation
  class op_12 operation
  class op_13 operation
  class op_14 operation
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
  class op_30 operation
  class op_31 operation
  class op_32 operation
  class op_34 operation
  class op_35 operation
  class op_36 operation
  class op_37 operation
  class op_39 operation
  class op_47 operation
  class op_50 operation
  class op_52 operation
  class op_53 operation
  class op_54 operation
  class op_55 operation
  class op_56 operation
  class op_57 operation
  class op_58 operation
  class op_59 operation
  class op_60 operation
  class op_61 operation
```

- **Operations:** 44
- **Varnodes:** 62

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 0 | `0x0000000000009800` | `NAN` | 0 | v139 | v0 |
| 1 | `0x0000000000009801` | `NAN` | 0 | v140 | v2 |
| 2 | `0x0000000000009802` | `\|\|` | 0 | v0, v2 | v4 |
| 3 | `0x0000000000009803` | `goto` | 0 | v7, v4 | _none_ |
| 4 | `0x0000000000009804` | `==` | 2 | v141, v11 | v9 |
| 5 | `0x0000000000009805` | `==` | 2 | v142, v14 | v12 |
| 6 | `0x0000000000009806` | `&&` | 2 | v9, v12 | v15 |
| 7 | `0x0000000000009807` | `goto` | 2 | v18, v15 | _none_ |
| 8 | `0x0000000000009808` | `-` | 4 | v145, v146 | v20 |
| 9 | `0x0000000000009809` | `FLOAT2FLOAT` | 4 | v20 | v23 |
| 11 | `0x000000000000980b` | `NAN` | 4 | v23 | v27 |
| 12 | `0x000000000000980c` | `goto` | 4 | v29, v27 | _none_ |
| 13 | `0x000000000000980d` | `==` | 6 | v23, v96 | v31 |
| 14 | `0x000000000000980e` | `goto` | 6 | v34, v31 | _none_ |
| 16 | `0x0000000000009810` | `<=` | 8 | v98, v95 | v39 |
| 17 | `0x0000000000009811` | `goto` | 8 | v42, v39 | _none_ |
| 18 | `0x0000000000009812` | `copy` | 10 | v45 | v44 |
| 19 | `0x0000000000009813` | `return` | 10 | v46, v44 | _none_ |
| 20 | `0x0000000000009814` | `copy` | 9 | v48 | v47 |
| 21 | `0x0000000000009815` | `return` | 9 | v49, v47 | _none_ |
| 22 | `0x0000000000009822` | `copy` | 7 | v51 | v50 |
| 23 | `0x0000000000009823` | `return` | 7 | v52, v50 | _none_ |
| 24 | `0x0000000000009824` | `copy` | 5 | v54 | v53 |
| 25 | `0x0000000000009825` | `return` | 5 | v55, v53 | _none_ |
| 30 | `0x000000000000981a` | `*` | 3 | v123, v132 | v106 |
| 31 | `0x000000000000981b` | `-` | 3 | v106, v116 | v102 |
| 32 | `0x000000000000981c` | `+` | 3 | v102, v111 | v75 |
| 34 | `0x000000000000981e` | `copy` | 3 | v75 | v78 |
| 35 | `0x000000000000981f` | `return` | 3 | v80, v78 | _none_ |
| 36 | `0x0000000000009820` | `copy` | 1 | v82 | v81 |
| 37 | `0x0000000000009821` | `return` | 1 | v83, v81 | _none_ |
| 39 | `0x000000000000980f` | `/` | 8 | v97, v23 | v95 |
| 47 | `0x000000000000981d` | `SUB` | 3 | v136, v138 | v116 |
| 50 | `0x000000000000981d` | `SUB` | 3 | v133, v135 | v123 |
| 52 | `0x000000000000981d` | `>>` | 3 | v144, v134 | v133 |
| 53 | `0x000000000000981d` | `>>` | 3 | v143, v137 | v136 |
| 54 | `0x0000000000009800` | `(cast)` | 0 | v90 | v139 |
| 55 | `0x0000000000009801` | `(cast)` | 0 | v91 | v140 |
| 56 | `0x0000000000009804` | `(cast)` | 2 | v90 | v141 |
| 57 | `0x0000000000009805` | `(cast)` | 2 | v91 | v142 |
| 58 | `0x000000000000981d` | `(cast)` | 3 | v91 | v143 |
| 59 | `0x000000000000981d` | `(cast)` | 3 | v90 | v144 |
| 60 | `0x0000000000009808` | `(cast)` | 4 | v90 | v145 |
| 61 | `0x0000000000009808` | `(cast)` | 4 | v91 | v146 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v0 | `registers:0x0000000000000080` | 1 bytes | _temporary / unnamed_ | 0 |
| v2 | `registers:0x0000000000000088` | 1 bytes | _temporary / unnamed_ | 1 |
| v4 | `registers:0x0000000000000090` | 1 bytes | _temporary / unnamed_ | 2 |
| v7 | `program:0x0000000000009820` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v9 | `registers:0x0000000000000098` | 1 bytes | _temporary / unnamed_ | 4 |
| v11 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v12 | `registers:0x00000000000000a0` | 1 bytes | _temporary / unnamed_ | 5 |
| v14 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v15 | `registers:0x00000000000000a8` | 1 bytes | _temporary / unnamed_ | 6 |
| v18 | `program:0x0000000000009816` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v20 | `registers:0x00000000000000b0` | 8 bytes | _temporary / unnamed_ | 8 |
| v23 | `registers:0x00000000000000b8` | 4 bytes | fVar1 | 9 |
| v27 | `registers:0x0000000000000090` | 1 bytes | _temporary / unnamed_ | 11 |
| v29 | `program:0x0000000000009824` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v31 | `registers:0x00000000000000c8` | 1 bytes | _temporary / unnamed_ | 13 |
| v34 | `program:0x0000000000009822` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v39 | `registers:0x00000000000000d8` | 1 bytes | _temporary / unnamed_ | 16 |
| v42 | `program:0x0000000000009814` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v44 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 18 |
| v45 | `const:0x0000000000000004` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v46 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v47 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 20 |
| v48 | `const:0x0000000000000005` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v49 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v50 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 22 |
| v51 | `const:0x0000000000000006` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v52 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v53 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 24 |
| v54 | `const:0x0000000000000007` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v55 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v75 | `registers:0x0000000000000108` | 4 bytes | _temporary / unnamed_ | 32 |
| v78 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 34 |
| v80 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v81 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 36 |
| v82 | `const:0x0000000000000003` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v83 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v90 | `registers:0x0000000000000010` | 8 bytes | x | _input / undefined_ |
| v91 | `registers:0x0000000000000018` | 8 bytes | y | _input / undefined_ |
| v95 | `unique:0x0000000010000004` | 4 bytes | _temporary / unnamed_ | 39 |
| v96 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v97 | `const:0x000000003f800000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v98 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v102 | `unique:0x0000000010000010` | 4 bytes | _temporary / unnamed_ | 31 |
| v106 | `unique:0x0000000010000018` | 4 bytes | _temporary / unnamed_ | 30 |
| v111 | `const:0x000000000000000a` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v116 | `unique:0x0000000010000028` | 4 bytes | _temporary / unnamed_ | 47 |
| v123 | `unique:0x0000000010000034` | 4 bytes | _temporary / unnamed_ | 50 |
| v132 | `const:0x00000000fffffffe` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v133 | `unique:0x000000001000003c` | 8 bytes | _temporary / unnamed_ | 52 |
| v134 | `const:0x000000000000003f` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v135 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v136 | `unique:0x0000000010000044` | 8 bytes | _temporary / unnamed_ | 53 |
| v137 | `const:0x000000000000003f` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v138 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v139 | `unique:0x000000001000004c` | 8 bytes | _temporary / unnamed_ | 54 |
| v140 | `unique:0x0000000010000054` | 8 bytes | _temporary / unnamed_ | 55 |
| v141 | `unique:0x000000001000005c` | 8 bytes | _temporary / unnamed_ | 56 |
| v142 | `unique:0x0000000010000064` | 8 bytes | _temporary / unnamed_ | 57 |
| v143 | `unique:0x000000001000006c` | 8 bytes | _temporary / unnamed_ | 58 |
| v144 | `unique:0x0000000010000074` | 8 bytes | _temporary / unnamed_ | 59 |
| v145 | `unique:0x000000001000007c` | 8 bytes | _temporary / unnamed_ | 60 |
| v146 | `unique:0x0000000010000084` | 8 bytes | _temporary / unnamed_ | 61 |

#### Native High P-Code listing

```text
bool = V128:1(0x00009800:0) implied (consumed=0xff) (internal=<native-object-address>) (create=0x0)
bool = V136:1(0x00009801:1) implied (consumed=0xff) (internal=<native-object-address>) (create=0x2)
bool = V144:1(0x00009802:2) implied (consumed=0xff) (internal=<native-object-address>) (create=0x4)
bool = V144:1(0x0000980b:b) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1b)
bool = V152:1(0x00009804:4) implied (consumed=0xff) (internal=<native-object-address>) (create=0x9)
bool = V160:1(0x00009805:5) implied (consumed=0xff) (internal=<native-object-address>) (create=0xc)
bool = V168:1(0x00009806:6) implied (consumed=0xff) (internal=<native-object-address>) (create=0xf)
bool = V200:1(0x0000980d:d) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1f)
bool = V216:1(0x00009810:10) implied (consumed=0xff) (internal=<native-object-address>) (create=0x27)
code() = p0x00009814:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x2a)
code() = p0x00009816:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x12)
code() = p0x00009820:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x7)
code() = p0x00009822:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x22)
code() = p0x00009824:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x1d)
float4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x60)
float4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x62)
float4 = #0x3f800000:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x61)
float4 = V184:4(0x00009809:9) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x17)
float4 = u0x10000004:4(0x0000980f:27) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x5f)
float64 = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5a)
float64 = A1(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5b)
float8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb)
float8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe)
float8 = V176(0x00009808:8) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x14)
float8 = u0x1000004c(0x00009800:36) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8b)
float8 = u0x10000054(0x00009801:37) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8c)
float8 = u0x1000005c(0x00009804:38) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8d)
float8 = u0x10000064(0x00009805:39) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8e)
float8 = u0x1000007c(0x00009808:3c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x91)
float8 = u0x10000084(0x00009808:3d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x92)
int4 = #0xa:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6f)
int4 = #0xfffffffe:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x84)
int4 = RRET:4(0x0000981e:22) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4e)
int4 = V264:4(0x0000981c:20) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4b)
int4 = u0x10000010:4(0x0000981b:1f) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x66)
int4 = u0x10000018:4(0x0000981a:1e) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6a)
int4 = u0x10000028:4(0x0000981d:2f) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x74)
int4 = u0x10000034:4(0x0000981d:32) implied (consumed=0x7fffffff) (internal=<native-object-address>) (create=0x7b)
int8 = u0x1000003c(0x0000981d:34) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x85)
int8 = u0x10000044(0x0000981d:35) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x88)
int8 = u0x1000006c(0x0000981d:3a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8f)
int8 = u0x10000074(0x0000981d:3b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x90)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x87)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a)
xunknown4 = #0x3:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x52)
xunknown4 = #0x3f:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x86)
xunknown4 = #0x3f:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x89)
xunknown4 = #0x4:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2d)
xunknown4 = #0x5:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x30)
xunknown4 = #0x6:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x33)
xunknown4 = #0x7:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x36)
xunknown4 = RRET:4(0x00009812:12) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2c)
xunknown4 = RRET:4(0x00009814:14) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2f)
xunknown4 = RRET:4(0x00009820:24) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x51)
xunknown4 = RRET:4(0x00009822:16) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x32)
xunknown4 = RRET:4(0x00009824:18) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x35)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2e)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x31)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x37)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x50)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x53)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

uint32 generic_lowpcode_cc classify_difference(float64 x,float64 y)

{
  float4 fVar1;

  if (NAN((float8)x) || NAN((float8)y)) {
    return 3;
  }
  if ((float8)x == 0.0 && (float8)y == 0.0) {
    return ((int4)((int8)x >> 0x3f) * -2 - (int4)((int8)y >> 0x3f)) + 10;
  }
  fVar1 = (float4)((float8)x - (float8)y);
  if (NAN(fVar1)) {
    return 7;
  }
  if (fVar1 == 0.0) {
    return 6;
  }
  if (0.0 <= 1.0 / fVar1) {
    return 4;
  }
  return 5;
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
bool = V128:1(0x00009800:0) implied (consumed=0xff) (internal=<native-object-address>) (create=0x0)
bool = V136:1(0x00009801:1) implied (consumed=0xff) (internal=<native-object-address>) (create=0x2)
bool = V144:1(0x00009802:2) implied (consumed=0xff) (internal=<native-object-address>) (create=0x4)
bool = V144:1(0x0000980b:b) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1b)
bool = V152:1(0x00009804:4) implied (consumed=0xff) (internal=<native-object-address>) (create=0x9)
bool = V160:1(0x00009805:5) implied (consumed=0xff) (internal=<native-object-address>) (create=0xc)
bool = V168:1(0x00009806:6) implied (consumed=0xff) (internal=<native-object-address>) (create=0xf)
bool = V200:1(0x0000980d:d) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1f)
bool = V216:1(0x00009810:10) implied (consumed=0xff) (internal=<native-object-address>) (create=0x27)
code() = p0x00009814:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x2a)
code() = p0x00009816:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x12)
code() = p0x00009820:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x7)
code() = p0x00009822:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x22)
code() = p0x00009824:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x1d)
float4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x60)
float4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x62)
float4 = #0x3f800000:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x61)
float4 = V184:4(0x00009809:9) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x17)
float4 = u0x10000004:4(0x0000980f:27) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x5f)
float64 = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5a)
float64 = A1(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5b)
float8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb)
float8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe)
float8 = V176(0x00009808:8) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x14)
float8 = u0x1000004c(0x00009800:36) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8b)
float8 = u0x10000054(0x00009801:37) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8c)
float8 = u0x1000005c(0x00009804:38) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8d)
float8 = u0x10000064(0x00009805:39) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8e)
float8 = u0x1000007c(0x00009808:3c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x91)
float8 = u0x10000084(0x00009808:3d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x92)
int4 = #0xa:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6f)
int4 = #0xfffffffe:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x84)
int4 = RRET:4(0x0000981e:22) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4e)
int4 = V264:4(0x0000981c:20) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4b)
int4 = u0x10000010:4(0x0000981b:1f) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x66)
int4 = u0x10000018:4(0x0000981a:1e) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6a)
int4 = u0x10000028:4(0x0000981d:2f) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x74)
int4 = u0x10000034:4(0x0000981d:32) implied (consumed=0x7fffffff) (internal=<native-object-address>) (create=0x7b)
int8 = u0x1000003c(0x0000981d:34) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x85)
int8 = u0x10000044(0x0000981d:35) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x88)
int8 = u0x1000006c(0x0000981d:3a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8f)
int8 = u0x10000074(0x0000981d:3b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x90)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x87)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a)
xunknown4 = #0x3:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x52)
xunknown4 = #0x3f:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x86)
xunknown4 = #0x3f:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x89)
xunknown4 = #0x4:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2d)
xunknown4 = #0x5:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x30)
xunknown4 = #0x6:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x33)
xunknown4 = #0x7:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x36)
xunknown4 = RRET:4(0x00009812:12) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2c)
xunknown4 = RRET:4(0x00009814:14) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2f)
xunknown4 = RRET:4(0x00009820:24) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x51)
xunknown4 = RRET:4(0x00009822:16) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x32)
xunknown4 = RRET:4(0x00009824:18) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x35)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2e)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x31)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x37)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x50)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x53)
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

