# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeAdvancedSignedSparseSwitchFallthroughInsideLoop`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeAdvancedSignedSparseSwitchFallthroughInsideLoop

> A signed sparse indirect switch shares destinations and exits an enclosing loop.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeAdvancedSignedSparseSwitchFallthroughInsideLoop` |
| Entry | `0x0000000000009a00` |
| Function interval (end exclusive) | `[0x0000000000009a00, 0x0000000000009a23)` |
| Input size | 35 P-Code operations |
| Provider source records | 35 |
| Direct Low P-Code operations | 35 |
| Native SSA operations / Varnodes | 32 / 45 |
| CFG blocks | 1 |
| Input context | Direct generic 64-bit P-Code provider; Sleigh was bypassed |
| C output size | 632 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000009a00`
- **Function interval (end exclusive):** `[0x0000000000009a00, 0x0000000000009a23)`
- **Provider context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000009a00`

```text
registers:0x0000000000000080:8 = COPY(const:0x0000000000000000:8)
```

#### Source address `0x0000000000009a01`

```text
registers:0x0000000000000088:4 = COPY(registers:0x0000000000000020:4)
```

#### Source address `0x0000000000009a02`

```text
BRANCH(program:0x0000000000009a03:8)
```

#### Source address `0x0000000000009a03`

```text
registers:0x0000000000000090:1 = INT_LESS(registers:0x0000000000000080:8, registers:0x0000000000000018:8)
```

#### Source address `0x0000000000009a04`

```text
CBRANCH(program:0x0000000000009a06:8, registers:0x0000000000000090:1)
```

#### Source address `0x0000000000009a05`

```text
BRANCH(program:0x0000000000009a21:8)
```

#### Source address `0x0000000000009a06`

```text
registers:0x0000000000000098:8 = INT_ADD(registers:0x0000000000000010:8, registers:0x0000000000000080:8)
```

#### Source address `0x0000000000009a07`

```text
registers:0x00000000000000a0:1 = LOAD<data>(registers:0x0000000000000098:8)
```

#### Source address `0x0000000000009a08`

```text
registers:0x00000000000000a8:4 = INT_SEXT(registers:0x00000000000000a0:1)
```

#### Source address `0x0000000000009a09`

```text
registers:0x00000000000000b0:4 = INT_ADD(registers:0x00000000000000a8:4, const:0x0000000000000003:4)
```

#### Source address `0x0000000000009a0a`

```text
registers:0x00000000000000b8:1 = INT_LESS(const:0x0000000000000007:4, registers:0x00000000000000b0:4)
```

#### Source address `0x0000000000009a0b`

```text
CBRANCH(program:0x0000000000009a1c:8, registers:0x00000000000000b8:1)
```

#### Source address `0x0000000000009a0c`

```text
registers:0x00000000000000c0:8 = INT_ZEXT(registers:0x00000000000000b0:4)
```

#### Source address `0x0000000000009a0d`

```text
registers:0x00000000000000c8:8 = INT_LEFT(registers:0x00000000000000c0:8, const:0x0000000000000003:4)
```

#### Source address `0x0000000000009a0e`

```text
registers:0x0000000000000098:8 = INT_ADD(const:0x0000000000002100:8, registers:0x00000000000000c8:8)
```

#### Source address `0x0000000000009a0f`

```text
registers:0x00000000000000d0:8 = LOAD<data>(registers:0x0000000000000098:8)
```

#### Source address `0x0000000000009a10`

```text
BRANCHIND(registers:0x00000000000000d0:8)
```

#### Source address `0x0000000000009a11`

```text
registers:0x0000000000000088:4 = INT_ADD(registers:0x0000000000000088:4, const:0x000000000000000a:4)
```

#### Source address `0x0000000000009a12`

```text
BRANCH(program:0x0000000000009a13:8)
```

#### Source address `0x0000000000009a13`

```text
registers:0x0000000000000088:4 = INT_XOR(registers:0x0000000000000088:4, const:0x0000000000000005:4)
```

#### Source address `0x0000000000009a14`

```text
BRANCH(program:0x0000000000009a1d:8)
```

#### Source address `0x0000000000009a15`

```text
BRANCH(program:0x0000000000009a1f:8)
```

#### Source address `0x0000000000009a16`

```text
BRANCH(program:0x0000000000009a21:8)
```

#### Source address `0x0000000000009a17`

```text
registers:0x0000000000000088:4 = INT_SUB(registers:0x0000000000000088:4, const:0x0000000000000007:4)
```

#### Source address `0x0000000000009a18`

```text
BRANCH(program:0x0000000000009a19:8)
```

#### Source address `0x0000000000009a19`

```text
registers:0x00000000000000d8:4 = SUBPIECE(registers:0x0000000000000080:8, const:0x0000000000000000:4)
```

#### Source address `0x0000000000009a1a`

```text
registers:0x0000000000000088:4 = INT_ADD(registers:0x0000000000000088:4, registers:0x00000000000000d8:4)
```

#### Source address `0x0000000000009a1b`

```text
BRANCH(program:0x0000000000009a1d:8)
```

#### Source address `0x0000000000009a1c`

```text
registers:0x0000000000000088:4 = INT_XOR(registers:0x0000000000000088:4, const:0x00000000000000ff:4)
```

#### Source address `0x0000000000009a1d`

```text
registers:0x0000000000000088:4 = INT_MULT(registers:0x0000000000000088:4, const:0x0000000000000003:4)
```

#### Source address `0x0000000000009a1e`

```text
registers:0x0000000000000088:4 = INT_ADD(registers:0x0000000000000088:4, const:0x0000000000000001:4)
```

#### Source address `0x0000000000009a1f`

```text
registers:0x0000000000000080:8 = INT_ADD(registers:0x0000000000000080:8, const:0x0000000000000001:8)
```

#### Source address `0x0000000000009a20`

```text
BRANCH(program:0x0000000000009a03:8)
```

#### Source address `0x0000000000009a21`

```text
registers:0x0000000000000000:4 = COPY(registers:0x0000000000000088:4)
```

#### Source address `0x0000000000009a22`

```text
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint32 |
| Calling convention | generic_lowpcode_cc |
| Full prototype | uint32 generic_lowpcode_cc (int8_t * codes @ registers:0x0000000000000010:8, uint64_t count @ registers:0x0000000000000018:8, uint32 seed @ registers:0x0000000000000020:4) → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| codes | int8_t * | `registers:0x0000000000000010:8` |
| count | uint64_t | `registers:0x0000000000000018:8` |
| seed | uint32 | `registers:0x0000000000000020:4` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| int8_t | 1 bytes | signed integer | true | _no additional definition_ |
| int8_t * | 8 bytes | pointer | false | Element type: int8_t |
| uint32 | 4 bytes | unsigned integer | false | _no additional definition_ |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |

## Low P-Code (direct provider input)

This is the canonical provider input before native high-level analysis.

```text
0
Basic Block 0 0x00009a00-0x00009a02
0x00009a00:0:	V128(0x00009a00:0) = #0x0
0x00009a01:1:	V136:4(0x00009a01:1) = A2:4(free)
0x00009a02:2:	goto Block_0:0x00009a03
Basic Block 0 0x00009a03-0x00009a04
0x00009a03:3:	V144:1(0x00009a03:3) = V128(free) < A1(free)
0x00009a04:4:	goto Block_0:0x00009a06 if (V144:1(free) != 0) else Block_0:0x00009a05
Basic Block 0 0x00009a05-0x00009a05
0x00009a05:5:	goto Block_0:0x00009a21
Basic Block 0 0x00009a21-0x00009a22
0x00009a21:6:	RRET:4(0x00009a21:6) = V136:4(free)
0x00009a22:7:	return(#0x0)
Basic Block 0 0x00009a06-0x00009a0b
0x00009a06:8:	V152(0x00009a06:8) = A0(free) + V128(free)
0x00009a07:9:	V160:1(0x00009a07:9) = *(data,V152(free))
0x00009a08:a:	V168:4(0x00009a08:a) = SEXT14(V160:1(free))
0x00009a09:b:	V176:4(0x00009a09:b) = V168:4(free) + #0x3:4
0x00009a0a:c:	V184:1(0x00009a0a:c) = #0x7:4 < V176:4(free)
0x00009a0b:d:	goto Block_0:0x00009a1c if (V184:1(free) != 0) else Block_0:0x00009a0c
Basic Block 0 0x00009a0c-0x00009a10
0x00009a0c:e:	V192(0x00009a0c:e) = ZEXT48(V176:4(free))
0x00009a0d:f:	V200(0x00009a0d:f) = V192(free) << #0x3:4
0x00009a0e:10:	V152(0x00009a0e:10) = #0x2100 + V200(free)
0x00009a0f:11:	V208(0x00009a0f:11) = *(data,V152(free))
0x00009a10:12:	switch V208(free)
Basic Block 0 0x00009a1c-0x00009a1c
0x00009a1c:13:	V136:4(0x00009a1c:13) = V136:4(free) ^ #0xff:4
Basic Block 0 0x00009a1d-0x00009a1e
0x00009a1d:14:	V136:4(0x00009a1d:14) = V136:4(free) * #0x3:4
0x00009a1e:15:	V136:4(0x00009a1e:15) = V136:4(free) + #0x1:4
Basic Block 0 0x00009a1f-0x00009a20
0x00009a1f:16:	V128(0x00009a1f:16) = V128(free) + #0x1
0x00009a20:17:	goto Block_0:0x00009a03
Basic Block 0 0x00009a19-0x00009a1b
0x00009a19:18:	V216:4(0x00009a19:18) = SUB84(V128(free),#0x0:4)
0x00009a1a:19:	V136:4(0x00009a1a:19) = V136:4(free) + V216:4(free)
0x00009a1b:1a:	goto Block_0:0x00009a1d
Basic Block 0 0x00009a17-0x00009a18
0x00009a17:1b:	V136:4(0x00009a17:1b) = V136:4(free) - #0x7:4
0x00009a18:1c:	goto Block_0:0x00009a19
Basic Block 0 0x00009a16-0x00009a16
0x00009a16:1d:	goto Block_0:0x00009a21
Basic Block 0 0x00009a15-0x00009a15
0x00009a15:1e:	goto Block_0:0x00009a1f
Basic Block 0 0x00009a13-0x00009a14
0x00009a13:1f:	V136:4(0x00009a13:1f) = V136:4(free) ^ #0x5:4
0x00009a14:20:	goto Block_0:0x00009a1d
Basic Block 0 0x00009a11-0x00009a12
0x00009a11:21:	V136:4(0x00009a11:21) = V136:4(free) + #0xa:4
0x00009a12:22:	goto Block_0:0x00009a13
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000009a00–0x0000000000009a22 · 35 instructions&lt;br/&gt;LOW_PCODE RETURN"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000009a00–0x0000000000009a22` | 35 | `LOW_PCODE RETURN` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  List block 0
    Basic Block 0 0x00009a00-0x00009a02
    Infinite loop block 1
      List block 1
        If block 1
          Basic Block 1 0x00009a03-0x00009a04
          Basic Block 12 0x00009a21-0x00009a22
        Switch block 2
          Basic Block 2 0x00009a06-0x00009a10
          Plain goto block 8
            Basic Block 8 0x00009a11-0x00009a12
          Basic Block 9 0x00009a13-0x00009a14
          Plain goto block 7
            Basic Block 7 0x00009a15-0x00009a15
          Basic Block 6 0x00009a16-0x00009a22
          Plain goto block 4
            Basic Block 4 0x00009a17-0x00009a18
          Basic Block 5 0x00009a19-0x00009a1b
          Basic Block 3 0x00009a1c-0x00009a1c
        Basic Block 10 0x00009a1d-0x00009a1e
        Basic Block 11 0x00009a1f-0x00009a20
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000009a00"]
  high_block_1["High block 1 · 0x0000000000009a03"]
  high_block_2["High block 2 · 0x0000000000009a06"]
  high_block_3["High block 3 · 0x0000000000009a1c"]
  high_block_4["High block 4 · 0x0000000000009a17"]
  high_block_5["High block 5 · 0x0000000000009a19"]
  high_block_6["High block 6 · 0x0000000000009a21"]
  high_block_7["High block 7 · 0x0000000000009a15"]
  high_block_8["High block 8 · 0x0000000000009a11"]
  high_block_9["High block 9 · 0x0000000000009a13"]
  high_block_10["High block 10 · 0x0000000000009a1d"]
  high_block_11["High block 11 · 0x0000000000009a1f"]
  high_block_12["High block 12 · 0x0000000000009a21"]
  high_block_0 -->|"out 0 / in 0"| high_block_1
  high_block_1 -->|"out 0 / in 0"| high_block_2
  high_block_1 -->|"out 1 / in 0"| high_block_12
  high_block_2 -->|"out 0 / in 0"| high_block_8
  high_block_2 -->|"out 1 / in 0"| high_block_9
  high_block_2 -->|"out 2 / in 0"| high_block_7
  high_block_2 -->|"out 3 / in 0"| high_block_6
  high_block_2 -->|"out 4 / in 0"| high_block_4
  high_block_2 -->|"out 5 / in 0"| high_block_5
  high_block_2 -->|"out 6 / in 0 · switch default"| high_block_3
  high_block_3 -->|"out 0 / in 0"| high_block_10
  high_block_4 -->|"out 0 / in 1"| high_block_5
  high_block_5 -->|"out 0 / in 1"| high_block_10
  high_block_7 -->|"out 0 / in 1"| high_block_11
  high_block_8 -->|"out 0 / in 1"| high_block_9
  high_block_9 -->|"out 0 / in 2"| high_block_10
  high_block_10 -->|"out 0 / in 0"| high_block_11
  high_block_11 -->|"out 0 / in 1 · back · loop"| high_block_1
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `program` | `0x0000000000009a00` |
| 1 | `program` | `0x0000000000009a03` |
| 2 | `program` | `0x0000000000009a06` |
| 3 | `program` | `0x0000000000009a1c` |
| 4 | `program` | `0x0000000000009a17` |
| 5 | `program` | `0x0000000000009a19` |
| 6 | `program` | `0x0000000000009a21` |
| 7 | `program` | `0x0000000000009a15` |
| 8 | `program` | `0x0000000000009a11` |
| 9 | `program` | `0x0000000000009a13` |
| 10 | `program` | `0x0000000000009a1d` |
| 11 | `program` | `0x0000000000009a1f` |
| 12 | `program` | `0x0000000000009a21` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 1 | 0 | 0 | _none_ |
| 1 | 2 | 0 | 0 | _none_ |
| 1 | 12 | 1 | 0 | _none_ |
| 2 | 8 | 0 | 0 | _none_ |
| 2 | 9 | 1 | 0 | _none_ |
| 2 | 7 | 2 | 0 | _none_ |
| 2 | 6 | 3 | 0 | _none_ |
| 2 | 4 | 4 | 0 | _none_ |
| 2 | 5 | 5 | 0 | _none_ |
| 2 | 3 | 6 | 0 | switch-default |
| 3 | 10 | 0 | 0 | _none_ |
| 4 | 5 | 0 | 1 | _none_ |
| 5 | 10 | 0 | 1 | _none_ |
| 7 | 11 | 0 | 1 | _none_ |
| 8 | 9 | 0 | 1 | _none_ |
| 9 | 10 | 0 | 2 | _none_ |
| 10 | 11 | 0 | 0 | _none_ |
| 11 | 1 | 0 | 1 | back, loop |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_0["v0 · registers:0x0000000000000080 · 8 bytes · uVar1"]
  vn_1["v1 · const:0x0000000000000000 · 8 bytes"]
  vn_4["v4 · program:0x0000000000009a03 · 1 bytes"]
  vn_5["v5 · registers:0x0000000000000090 · 1 bytes"]
  vn_8["v8 · program:0x0000000000009a06 · 1 bytes"]
  vn_11["v11 · registers:0x0000000000000000 · 4 bytes"]
  vn_13["v13 · const:0x0000000000000000 · 8 bytes"]
  vn_14["v14 · registers:0x0000000000000098 · 8 bytes"]
  vn_17["v17 · registers:0x00000000000000a0 · 1 bytes"]
  vn_18["v18 · const:native_object_1 · 8 bytes"]
  vn_42["v42 · registers:0x0000000000000088 · 4 bytes · uVar2"]
  vn_44["v44 · const:0x00000000000000ff · 4 bytes"]
  vn_45["v45 · registers:0x0000000000000088 · 4 bytes"]
  vn_47["v47 · const:0x0000000000000003 · 4 bytes"]
  vn_48["v48 · registers:0x0000000000000088 · 4 bytes · seed"]
  vn_50["v50 · const:0x0000000000000001 · 4 bytes"]
  vn_51["v51 · registers:0x0000000000000080 · 8 bytes · uVar1"]
  vn_53["v53 · const:0x0000000000000001 · 8 bytes"]
  vn_54["v54 · program:0x0000000000009a03 · 1 bytes"]
  vn_55["v55 · registers:0x00000000000000d8 · 4 bytes"]
  vn_57["v57 · const:0x0000000000000000 · 4 bytes"]
  vn_58["v58 · registers:0x0000000000000088 · 4 bytes · uVar2"]
  vn_61["v61 · program:0x0000000000009a1d · 1 bytes"]
  vn_62["v62 · registers:0x0000000000000088 · 4 bytes · seed"]
  vn_65["v65 · program:0x0000000000009a19 · 1 bytes"]
  vn_67["v67 · program:0x0000000000009a1f · 1 bytes"]
  vn_68["v68 · registers:0x0000000000000088 · 4 bytes · uVar2"]
  vn_70["v70 · const:0x0000000000000005 · 4 bytes"]
  vn_71["v71 · program:0x0000000000009a1d · 1 bytes"]
  vn_72["v72 · registers:0x0000000000000088 · 4 bytes · seed"]
  vn_74["v74 · const:0x000000000000000a · 4 bytes"]
  vn_75["v75 · program:0x0000000000009a13 · 1 bytes"]
  vn_77["v77 · registers:0x0000000000000010 · 8 bytes · codes"]
  vn_78["v78 · registers:0x0000000000000018 · 8 bytes · count"]
  vn_79["v79 · registers:0x0000000000000020 · 4 bytes · seed"]
  vn_80["v80 · registers:0x0000000000000080 · 8 bytes · uVar1"]
  vn_83["v83 · registers:0x0000000000000088 · 4 bytes · uVar2"]
  vn_87["v87 · registers:0x0000000000000088 · 4 bytes · seed"]
  vn_90["v90 · registers:0x0000000000000088 · 4 bytes · seed"]
  vn_93["v93 · registers:0x0000000000000088 · 4 bytes · seed"]
  vn_96["v96 · registers:0x0000000000000088 · 4 bytes · seed"]
  vn_207["v207 · const:0x0000000000000001 · 8 bytes"]
  vn_208["v208 · registers:0x0000000000000000 · 4 bytes"]
  vn_209["v209 · const:0x0000000000000000 · 8 bytes"]
  vn_210["v210 · const:0x0000000000000007 · 4 bytes"]
  op_0{"op 0 · copy · 0x0000000000009a00"}
  vn_1 -->|in 0| op_0
  op_0 -->|out| vn_0
  op_2{"op 2 · goto · 0x0000000000009a02"}
  vn_4 -->|in 0| op_2
  op_3{"op 3 · &lt;= · 0x0000000000009a03"}
  vn_78 -->|in 0| op_3
  vn_80 -->|in 1| op_3
  op_3 -->|out| vn_5
  op_4{"op 4 · goto · 0x0000000000009a04"}
  vn_8 -->|in 0| op_4
  vn_5 -->|in 1| op_4
  op_6{"op 6 · copy · 0x0000000000009a21"}
  vn_96 -->|in 0| op_6
  op_6 -->|out| vn_11
  op_7{"op 7 · return · 0x0000000000009a22"}
  vn_13 -->|in 0| op_7
  vn_11 -->|in 1| op_7
  op_8{"op 8 · + · 0x0000000000009a06"}
  vn_77 -->|in 0| op_8
  vn_80 -->|in 1| op_8
  vn_207 -->|in 2| op_8
  op_8 -->|out| vn_14
  op_9{"op 9 · load · 0x0000000000009a07"}
  vn_18 -->|in 0| op_9
  vn_14 -->|in 1| op_9
  op_9 -->|out| vn_17
  op_18{"op 18 · switch · 0x0000000000009a10"}
  vn_17 -->|in 0| op_18
  op_19{"op 19 · ^ · 0x0000000000009a1c"}
  vn_96 -->|in 0| op_19
  vn_44 -->|in 1| op_19
  op_19 -->|out| vn_42
  op_20{"op 20 · * · 0x0000000000009a1d"}
  vn_83 -->|in 0| op_20
  vn_47 -->|in 1| op_20
  op_20 -->|out| vn_45
  op_21{"op 21 · + · 0x0000000000009a1e"}
  vn_45 -->|in 0| op_21
  vn_50 -->|in 1| op_21
  op_21 -->|out| vn_48
  op_22{"op 22 · + · 0x0000000000009a1f"}
  vn_80 -->|in 0| op_22
  vn_53 -->|in 1| op_22
  op_22 -->|out| vn_51
  op_23{"op 23 · goto · 0x0000000000009a20"}
  vn_54 -->|in 0| op_23
  op_24{"op 24 · SUB · 0x0000000000009a19"}
  vn_80 -->|in 0| op_24
  vn_57 -->|in 1| op_24
  op_24 -->|out| vn_55
  op_25{"op 25 · + · 0x0000000000009a1a"}
  vn_87 -->|in 0| op_25
  vn_55 -->|in 1| op_25
  op_25 -->|out| vn_58
  op_26{"op 26 · goto · 0x0000000000009a1b"}
  vn_61 -->|in 0| op_26
  op_27{"op 27 · - · 0x0000000000009a17"}
  vn_96 -->|in 0| op_27
  vn_210 -->|in 1| op_27
  op_27 -->|out| vn_62
  op_28{"op 28 · goto · 0x0000000000009a18"}
  vn_65 -->|in 0| op_28
  op_30{"op 30 · goto · 0x0000000000009a15"}
  vn_67 -->|in 0| op_30
  op_31{"op 31 · ^ · 0x0000000000009a13"}
  vn_90 -->|in 0| op_31
  vn_70 -->|in 1| op_31
  op_31 -->|out| vn_68
  op_32{"op 32 · goto · 0x0000000000009a14"}
  vn_71 -->|in 0| op_32
  op_33{"op 33 · + · 0x0000000000009a11"}
  vn_96 -->|in 0| op_33
  vn_74 -->|in 1| op_33
  op_33 -->|out| vn_72
  op_34{"op 34 · goto · 0x0000000000009a12"}
  vn_75 -->|in 0| op_34
  op_35{"op 35 · MULTIEQUAL · 0x0000000000009a03"}
  vn_0 -->|in 0| op_35
  vn_51 -->|in 1| op_35
  op_35 -->|out| vn_80
  op_36{"op 36 · MULTIEQUAL · 0x0000000000009a1d"}
  vn_42 -->|in 0| op_36
  vn_58 -->|in 1| op_36
  vn_68 -->|in 2| op_36
  op_36 -->|out| vn_83
  op_37{"op 37 · MULTIEQUAL · 0x0000000000009a19"}
  vn_96 -->|in 0| op_37
  vn_62 -->|in 1| op_37
  op_37 -->|out| vn_87
  op_38{"op 38 · MULTIEQUAL · 0x0000000000009a13"}
  vn_96 -->|in 0| op_38
  vn_72 -->|in 1| op_38
  op_38 -->|out| vn_90
  op_39{"op 39 · MULTIEQUAL · 0x0000000000009a1f"}
  vn_48 -->|in 0| op_39
  vn_96 -->|in 1| op_39
  op_39 -->|out| vn_93
  op_40{"op 40 · MULTIEQUAL · 0x0000000000009a03"}
  vn_79 -->|in 0| op_40
  vn_93 -->|in 1| op_40
  op_40 -->|out| vn_96
  op_71{"op 71 · copy · 0x0000000000009a21"}
  vn_96 -->|in 0| op_71
  op_71 -->|out| vn_208
  op_72{"op 72 · return · 0x0000000000009a22"}
  vn_209 -->|in 0| op_72
  vn_208 -->|in 1| op_72
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_1 varnode
  class vn_4 varnode
  class vn_5 varnode
  class vn_8 varnode
  class vn_11 varnode
  class vn_13 varnode
  class vn_14 varnode
  class vn_17 varnode
  class vn_18 varnode
  class vn_42 varnode
  class vn_44 varnode
  class vn_45 varnode
  class vn_47 varnode
  class vn_48 varnode
  class vn_50 varnode
  class vn_51 varnode
  class vn_53 varnode
  class vn_54 varnode
  class vn_55 varnode
  class vn_57 varnode
  class vn_58 varnode
  class vn_61 varnode
  class vn_62 varnode
  class vn_65 varnode
  class vn_67 varnode
  class vn_68 varnode
  class vn_70 varnode
  class vn_71 varnode
  class vn_72 varnode
  class vn_74 varnode
  class vn_75 varnode
  class vn_77 varnode
  class vn_78 varnode
  class vn_79 varnode
  class vn_80 varnode
  class vn_83 varnode
  class vn_87 varnode
  class vn_90 varnode
  class vn_93 varnode
  class vn_96 varnode
  class vn_207 varnode
  class vn_208 varnode
  class vn_209 varnode
  class vn_210 varnode
  class op_0 operation
  class op_2 operation
  class op_3 operation
  class op_4 operation
  class op_6 operation
  class op_7 operation
  class op_8 operation
  class op_9 operation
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
  class op_30 operation
  class op_31 operation
  class op_32 operation
  class op_33 operation
  class op_34 operation
  class op_35 operation
  class op_36 operation
  class op_37 operation
  class op_38 operation
  class op_39 operation
  class op_40 operation
  class op_71 operation
  class op_72 operation
```

- **Operations:** 32
- **Varnodes:** 45

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 0 | `0x0000000000009a00` | `copy` | 0 | v1 | v0 |
| 2 | `0x0000000000009a02` | `goto` | 0 | v4 | _none_ |
| 3 | `0x0000000000009a03` | `<=` | 1 | v78, v80 | v5 |
| 4 | `0x0000000000009a04` | `goto` | 1 | v8, v5 | _none_ |
| 6 | `0x0000000000009a21` | `copy` | 12 | v96 | v11 |
| 7 | `0x0000000000009a22` | `return` | 12 | v13, v11 | _none_ |
| 8 | `0x0000000000009a06` | `+` | 2 | v77, v80, v207 | v14 |
| 9 | `0x0000000000009a07` | `load` | 2 | v18, v14 | v17 |
| 18 | `0x0000000000009a10` | `switch` | 2 | v17 | _none_ |
| 19 | `0x0000000000009a1c` | `^` | 3 | v96, v44 | v42 |
| 20 | `0x0000000000009a1d` | `*` | 10 | v83, v47 | v45 |
| 21 | `0x0000000000009a1e` | `+` | 10 | v45, v50 | v48 |
| 22 | `0x0000000000009a1f` | `+` | 11 | v80, v53 | v51 |
| 23 | `0x0000000000009a20` | `goto` | 11 | v54 | _none_ |
| 24 | `0x0000000000009a19` | `SUB` | 5 | v80, v57 | v55 |
| 25 | `0x0000000000009a1a` | `+` | 5 | v87, v55 | v58 |
| 26 | `0x0000000000009a1b` | `goto` | 5 | v61 | _none_ |
| 27 | `0x0000000000009a17` | `-` | 4 | v96, v210 | v62 |
| 28 | `0x0000000000009a18` | `goto` | 4 | v65 | _none_ |
| 30 | `0x0000000000009a15` | `goto` | 7 | v67 | _none_ |
| 31 | `0x0000000000009a13` | `^` | 9 | v90, v70 | v68 |
| 32 | `0x0000000000009a14` | `goto` | 9 | v71 | _none_ |
| 33 | `0x0000000000009a11` | `+` | 8 | v96, v74 | v72 |
| 34 | `0x0000000000009a12` | `goto` | 8 | v75 | _none_ |
| 35 | `0x0000000000009a03` | `MULTIEQUAL` | 1 | v0, v51 (0<-b0/out0/in0, 1<-b11/out0/in1) | v80 |
| 36 | `0x0000000000009a1d` | `MULTIEQUAL` | 10 | v42, v58, v68 (0<-b3/out0/in0, 1<-b5/out0/in1, 2<-b9/out0/in2) | v83 |
| 37 | `0x0000000000009a19` | `MULTIEQUAL` | 5 | v96, v62 (0<-b2/out5/in0, 1<-b4/out0/in1) | v87 |
| 38 | `0x0000000000009a13` | `MULTIEQUAL` | 9 | v96, v72 (0<-b2/out1/in0, 1<-b8/out0/in1) | v90 |
| 39 | `0x0000000000009a1f` | `MULTIEQUAL` | 11 | v48, v96 (0<-b10/out0/in0, 1<-b7/out0/in1) | v93 |
| 40 | `0x0000000000009a03` | `MULTIEQUAL` | 1 | v79, v93 (0<-b0/out0/in0, 1<-b11/out0/in1) | v96 |
| 71 | `0x0000000000009a21` | `copy` | 6 | v96 | v208 |
| 72 | `0x0000000000009a22` | `return` | 6 | v209, v208 | _none_ |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v0 | `registers:0x0000000000000080` | 8 bytes | uVar1 | 0 |
| v1 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v4 | `program:0x0000000000009a03` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v5 | `registers:0x0000000000000090` | 1 bytes | _temporary / unnamed_ | 3 |
| v8 | `program:0x0000000000009a06` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v11 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 6 |
| v13 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v14 | `registers:0x0000000000000098` | 8 bytes | _temporary / unnamed_ | 8 |
| v17 | `registers:0x00000000000000a0` | 1 bytes | _temporary / unnamed_ | 9 |
| v18 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v42 | `registers:0x0000000000000088` | 4 bytes | uVar2 | 19 |
| v44 | `const:0x00000000000000ff` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v45 | `registers:0x0000000000000088` | 4 bytes | _temporary / unnamed_ | 20 |
| v47 | `const:0x0000000000000003` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v48 | `registers:0x0000000000000088` | 4 bytes | seed | 21 |
| v50 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v51 | `registers:0x0000000000000080` | 8 bytes | uVar1 | 22 |
| v53 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v54 | `program:0x0000000000009a03` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v55 | `registers:0x00000000000000d8` | 4 bytes | _temporary / unnamed_ | 24 |
| v57 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v58 | `registers:0x0000000000000088` | 4 bytes | uVar2 | 25 |
| v61 | `program:0x0000000000009a1d` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v62 | `registers:0x0000000000000088` | 4 bytes | seed | 27 |
| v65 | `program:0x0000000000009a19` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v67 | `program:0x0000000000009a1f` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v68 | `registers:0x0000000000000088` | 4 bytes | uVar2 | 31 |
| v70 | `const:0x0000000000000005` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v71 | `program:0x0000000000009a1d` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v72 | `registers:0x0000000000000088` | 4 bytes | seed | 33 |
| v74 | `const:0x000000000000000a` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v75 | `program:0x0000000000009a13` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v77 | `registers:0x0000000000000010` | 8 bytes | codes | _input / undefined_ |
| v78 | `registers:0x0000000000000018` | 8 bytes | count | _input / undefined_ |
| v79 | `registers:0x0000000000000020` | 4 bytes | seed | _input / undefined_ |
| v80 | `registers:0x0000000000000080` | 8 bytes | uVar1 | 35 |
| v83 | `registers:0x0000000000000088` | 4 bytes | uVar2 | 36 |
| v87 | `registers:0x0000000000000088` | 4 bytes | seed | 37 |
| v90 | `registers:0x0000000000000088` | 4 bytes | seed | 38 |
| v93 | `registers:0x0000000000000088` | 4 bytes | seed | 39 |
| v96 | `registers:0x0000000000000088` | 4 bytes | seed | 40 |
| v207 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v208 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 71 |
| v209 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v210 | `const:0x0000000000000007` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |

#### Native High P-Code listing

```text
bool = V144:1(0x00009a03:3) implied (consumed=0xff) (internal=<native-object-address>) (create=0x5)
code() = p0x00009a03:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x36)
code() = p0x00009a03:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x4)
code() = p0x00009a06:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x8)
code() = p0x00009a13:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x4b)
code() = p0x00009a19:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x41)
code() = p0x00009a1d:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x3d)
code() = p0x00009a1d:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x47)
code() = p0x00009a1f:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x43)
int4 = #0x3:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2f)
int4 = V216:4(0x00009a19:18) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x37)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xcf)
int8_t * = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4d)
int8_t * = V152(0x00009a06:8) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe)
int8_t = V160:1(0x00009a07:9) implied (consumed=0xff) (internal=<native-object-address>) (create=0x11)
uint32 = A2:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4f)
uint32 = RRET:4(0x00009a21:47) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xd0)
uint32 = RRET:4(0x00009a21:6) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xb)
uint4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x32)
uint4 = #0x5:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x46)
uint4 = #0x7:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd2)
uint4 = #0xa:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4a)
uint4 = #0xff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2c)
uint4 = V136:4(0x00009a03:28) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x60)
uint4 = V136:4(0x00009a11:21) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x48)
uint4 = V136:4(0x00009a13:1f) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x44)
uint4 = V136:4(0x00009a13:26) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x5a)
uint4 = V136:4(0x00009a17:1b) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3e)
uint4 = V136:4(0x00009a19:25) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x57)
uint4 = V136:4(0x00009a1a:19) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3a)
uint4 = V136:4(0x00009a1c:13) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2a)
uint4 = V136:4(0x00009a1d:14) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2d)
uint4 = V136:4(0x00009a1d:24) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x53)
uint4 = V136:4(0x00009a1e:15) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x30)
uint4 = V136:4(0x00009a1f:27) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x5d)
uint64_t = A1(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4e)
uint8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1)
uint8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x35)
uint8 = V128(0x00009a00:0) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x0)
uint8 = V128(0x00009a03:23) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x50)
uint8 = V128(0x00009a1f:16) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x33)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x39)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd1)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x12)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

uint32 generic_lowpcode_cc dispatch_codes(int8_t * codes,uint64_t count,uint32 seed)

{
  uint8 uVar1;
  uint4 uVar2;

  uVar1 = 0;
  do {
    if (count <= uVar1) {
      return seed;
    }
    switch(codes[uVar1]) {
    case 0:
    case 1:
      goto code_p0x00009a1f;
    case 2:
      return seed;
    case 3:
      seed = seed - 7;
    case 4:
      uVar2 = seed + (int4)uVar1;
      break;
    case -3:
    case -2:
      seed = seed + 10;
    case -1:
      uVar2 = seed ^ 5;
      break;
    default:
      uVar2 = seed ^ 0xff;
    }
    seed = uVar2 * 3 + 1;
code_p0x00009a1f:
    uVar1 = uVar1 + 1;
  } while( true );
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
bool = V144:1(0x00009a03:3) implied (consumed=0xff) (internal=<native-object-address>) (create=0x5)
code() = p0x00009a03:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x36)
code() = p0x00009a03:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x4)
code() = p0x00009a06:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x8)
code() = p0x00009a13:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x4b)
code() = p0x00009a19:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x41)
code() = p0x00009a1d:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x3d)
code() = p0x00009a1d:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x47)
code() = p0x00009a1f:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x43)
int4 = #0x3:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2f)
int4 = V216:4(0x00009a19:18) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x37)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xcf)
int8_t * = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4d)
int8_t * = V152(0x00009a06:8) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe)
int8_t = V160:1(0x00009a07:9) implied (consumed=0xff) (internal=<native-object-address>) (create=0x11)
uint32 = A2:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4f)
uint32 = RRET:4(0x00009a21:47) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xd0)
uint32 = RRET:4(0x00009a21:6) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xb)
uint4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x32)
uint4 = #0x5:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x46)
uint4 = #0x7:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd2)
uint4 = #0xa:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4a)
uint4 = #0xff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2c)
uint4 = V136:4(0x00009a03:28) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x60)
uint4 = V136:4(0x00009a11:21) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x48)
uint4 = V136:4(0x00009a13:1f) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x44)
uint4 = V136:4(0x00009a13:26) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x5a)
uint4 = V136:4(0x00009a17:1b) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3e)
uint4 = V136:4(0x00009a19:25) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x57)
uint4 = V136:4(0x00009a1a:19) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3a)
uint4 = V136:4(0x00009a1c:13) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2a)
uint4 = V136:4(0x00009a1d:14) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2d)
uint4 = V136:4(0x00009a1d:24) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x53)
uint4 = V136:4(0x00009a1e:15) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x30)
uint4 = V136:4(0x00009a1f:27) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x5d)
uint64_t = A1(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4e)
uint8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1)
uint8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x35)
uint8 = V128(0x00009a00:0) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x0)
uint8 = V128(0x00009a03:23) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x50)
uint8 = V128(0x00009a1f:16) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x33)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x39)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd1)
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

