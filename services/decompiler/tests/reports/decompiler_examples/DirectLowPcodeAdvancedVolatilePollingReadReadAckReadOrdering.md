# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeAdvancedVolatilePollingReadReadAckReadOrdering`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeAdvancedVolatilePollingReadReadAckReadOrdering

> Volatile polling retains duplicate status reads and acknowledgment order.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeAdvancedVolatilePollingReadReadAckReadOrdering` |
| Entry | `0x0000000000009600` |
| Function interval (end exclusive) | `[0x0000000000009600, 0x0000000000009616)` |
| Input size | 22 P-Code operations |
| Provider source records | 22 |
| Direct Low P-Code operations | 22 |
| Native SSA operations / Varnodes | 21 / 38 |
| CFG blocks | 1 |
| Input context | Direct generic 64-bit P-Code provider; Sleigh was bypassed |
| C output size | 365 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000009600`
- **Function interval (end exclusive):** `[0x0000000000009600, 0x0000000000009616)`
- **Provider context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000009600`

```text
registers:0x0000000000000080:4 = COPY(registers:0x0000000000000010:4)
```

#### Source address `0x0000000000009601`

```text
registers:0x00000000000000c0:1 = INT_EQUAL(registers:0x0000000000000080:4, const:0x0000000000000000:4)
```

#### Source address `0x0000000000009602`

```text
CBRANCH(program:0x0000000000009614:8, registers:0x00000000000000c0:1)
```

#### Source address `0x0000000000009603`

```text
registers:0x0000000000000080:4 = INT_SUB(registers:0x0000000000000080:4, const:0x0000000000000001:4)
```

#### Source address `0x0000000000009604`

```text
registers:0x0000000000000090:4 = LOAD<data>(const:0x0000000000002000:8)
```

#### Source address `0x0000000000009605`

```text
registers:0x0000000000000098:4 = LOAD<data>(const:0x0000000000002000:8)
```

#### Source address `0x0000000000009606`

```text
registers:0x00000000000000a0:4 = INT_AND(registers:0x0000000000000090:4, const:0x0000000000000001:4)
```

#### Source address `0x0000000000009607`

```text
registers:0x00000000000000a8:4 = INT_AND(registers:0x0000000000000098:4, const:0x0000000000000002:4)
```

#### Source address `0x0000000000009608`

```text
registers:0x00000000000000b0:1 = INT_NOTEQUAL(registers:0x00000000000000a0:4, const:0x0000000000000000:4)
```

#### Source address `0x0000000000009609`

```text
registers:0x00000000000000b8:1 = INT_NOTEQUAL(registers:0x00000000000000a8:4, const:0x0000000000000000:4)
```

#### Source address `0x000000000000960a`

```text
registers:0x00000000000000c0:1 = BOOL_AND(registers:0x00000000000000b0:1, registers:0x00000000000000b8:1)
```

#### Source address `0x000000000000960b`

```text
CBRANCH(program:0x000000000000960d:8, registers:0x00000000000000c0:1)
```

#### Source address `0x000000000000960c`

```text
BRANCH(program:0x0000000000009601:8)
```

#### Source address `0x000000000000960d`

```text
registers:0x00000000000000c8:4 = LOAD<data>(const:0x0000000000002010:8)
```

#### Source address `0x000000000000960e`

```text
registers:0x00000000000000d0:4 = INT_XOR(registers:0x0000000000000090:4, registers:0x0000000000000098:4)
```

#### Source address `0x000000000000960f`

```text
STORE<data>(const:0x0000000000002014:8, registers:0x00000000000000d0:4)
```

#### Source address `0x0000000000009610`

```text
registers:0x00000000000000d8:4 = LOAD<data>(const:0x0000000000002000:8)
```

#### Source address `0x0000000000009611`

```text
registers:0x00000000000000e0:4 = INT_XOR(registers:0x00000000000000c8:4, registers:0x00000000000000d8:4)
```

#### Source address `0x0000000000009612`

```text
registers:0x0000000000000000:4 = COPY(registers:0x00000000000000e0:4)
```

#### Source address `0x0000000000009613`

```text
RETURN(const:0x0000000000000000:8)
```

#### Source address `0x0000000000009614`

```text
registers:0x0000000000000000:4 = COPY(const:0x0000000000000000:4)
```

#### Source address `0x0000000000009615`

```text
RETURN(const:0x0000000000000000:8)
```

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

## Low P-Code (direct provider input)

This is the canonical provider input before native high-level analysis.

```text
0
Basic Block 0 0x00009600-0x00009600
0x00009600:0:	V128:4(0x00009600:0) = A0:4(free)
Basic Block 0 0x00009601-0x00009602
0x00009601:1:	V192:1(0x00009601:1) = V128:4(free) == #0x0:4
0x00009602:2:	goto Block_0:0x00009614 if (V192:1(free) != 0) else Block_0:0x00009603
Basic Block 0 0x00009603-0x0000960b
0x00009603:3:	V128:4(0x00009603:3) = V128:4(free) - #0x1:4
0x00009604:4:	V144:4(0x00009604:4) = *(data,#0x2000)
0x00009605:5:	V152:4(0x00009605:5) = *(data,#0x2000)
0x00009606:6:	V160:4(0x00009606:6) = V144:4(free) & #0x1:4
0x00009607:7:	V168:4(0x00009607:7) = V152:4(free) & #0x2:4
0x00009608:8:	V176:1(0x00009608:8) = V160:4(free) != #0x0:4
0x00009609:9:	V184:1(0x00009609:9) = V168:4(free) != #0x0:4
0x0000960a:a:	V192:1(0x0000960a:a) = V176:1(free) && V184:1(free)
0x0000960b:b:	goto Block_0:0x0000960d if (V192:1(free) != 0) else Block_0:0x0000960c
Basic Block 0 0x0000960c-0x0000960c
0x0000960c:c:	goto Block_0:0x00009601
Basic Block 0 0x0000960d-0x00009613
0x0000960d:d:	V200:4(0x0000960d:d) = *(data,#0x2010)
0x0000960e:e:	V208:4(0x0000960e:e) = V144:4(free) ^ V152:4(free)
0x0000960f:f:	*(data,#0x2014) = V208:4(free)
0x00009610:10:	V216:4(0x00009610:10) = *(data,#0x2000)
0x00009611:11:	V224:4(0x00009611:11) = V200:4(free) ^ V216:4(free)
0x00009612:12:	RRET:4(0x00009612:12) = V224:4(free)
0x00009613:13:	return(#0x0)
Basic Block 0 0x00009614-0x00009615
0x00009614:14:	RRET:4(0x00009614:14) = #0x0:4
0x00009615:15:	return(#0x0)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000009600–0x0000000000009615 · 22 instructions&lt;br/&gt;LOW_PCODE RETURN"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000009600–0x0000000000009615` | 22 | `LOW_PCODE RETURN` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  List block 0
    Basic Block 0 0x00009600-0x00009600
    Dowhile block 1
      List block 1
        If block 1
          Basic Block 1 0x00009601-0x00009602
          Basic Block 2 0x00009614-0x00009615
        Basic Block 3 0x00009603-0x0000960b
    Basic Block 4 0x0000960d-0x00009613
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000009600"]
  high_block_1["High block 1 · 0x0000000000009601"]
  high_block_2["High block 2 · 0x0000000000009614"]
  high_block_3["High block 3 · 0x0000000000009603"]
  high_block_4["High block 4 · 0x000000000000960d"]
  high_block_0 -->|"out 0 / in 0"| high_block_1
  high_block_1 -->|"out 0 / in 0"| high_block_3
  high_block_1 -->|"out 1 / in 0"| high_block_2
  high_block_3 -->|"out 0 / in 0"| high_block_4
  high_block_3 -->|"out 1 / in 1 · back · loop"| high_block_1
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `program` | `0x0000000000009600` |
| 1 | `program` | `0x0000000000009601` |
| 2 | `program` | `0x0000000000009614` |
| 3 | `program` | `0x0000000000009603` |
| 4 | `program` | `0x000000000000960d` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 1 | 0 | 0 | _none_ |
| 1 | 3 | 0 | 0 | _none_ |
| 1 | 2 | 1 | 0 | _none_ |
| 3 | 4 | 0 | 0 | _none_ |
| 3 | 1 | 1 | 1 | back, loop |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_2["v2 · registers:0x00000000000000c0 · 1 bytes"]
  vn_4["v4 · const:0x0000000000000000 · 4 bytes"]
  vn_5["v5 · program:0x0000000000009614 · 1 bytes"]
  vn_7["v7 · registers:0x0000000000000080 · 4 bytes · budget"]
  vn_16["v16 · registers:0x00000000000000a0 · 4 bytes"]
  vn_18["v18 · const:0x0000000000000001 · 4 bytes"]
  vn_19["v19 · registers:0x00000000000000a8 · 4 bytes"]
  vn_21["v21 · const:0x0000000000000002 · 4 bytes"]
  vn_22["v22 · registers:0x00000000000000b0 · 1 bytes"]
  vn_24["v24 · const:0x0000000000000000 · 4 bytes"]
  vn_25["v25 · registers:0x00000000000000b8 · 1 bytes"]
  vn_27["v27 · const:0x0000000000000000 · 4 bytes"]
  vn_31["v31 · program:0x000000000000960d · 1 bytes"]
  vn_37["v37 · registers:0x00000000000000d0 · 4 bytes"]
  vn_46["v46 · registers:0x00000000000000e0 · 4 bytes"]
  vn_49["v49 · registers:0x0000000000000000 · 4 bytes"]
  vn_51["v51 · const:0x0000000000000000 · 8 bytes"]
  vn_52["v52 · registers:0x0000000000000000 · 4 bytes"]
  vn_53["v53 · const:0x0000000000000000 · 4 bytes"]
  vn_54["v54 · const:0x0000000000000000 · 8 bytes"]
  vn_57["v57 · registers:0x0000000000000010 · 4 bytes · budget"]
  vn_58["v58 · registers:0x0000000000000080 · 4 bytes · budget"]
  vn_99["v99 · unique:0x0000000010000004 · 4 bytes · uVar1"]
  vn_100["v100 · const:0x0000000010000001 · 4 bytes"]
  vn_101["v101 · data:0x0000000000002000 · 1 bytes"]
  vn_102["v102 · unique:0x0000000010000008 · 4 bytes · uVar2"]
  vn_103["v103 · const:0x0000000010000001 · 4 bytes"]
  vn_104["v104 · data:0x0000000000002000 · 1 bytes"]
  vn_105["v105 · unique:0x000000001000000c · 4 bytes · uVar1"]
  vn_106["v106 · const:0x0000000010000001 · 4 bytes"]
  vn_107["v107 · data:0x0000000000002000 · 1 bytes"]
  vn_108["v108 · unique:0x0000000010000010 · 4 bytes · uVar3"]
  vn_109["v109 · const:0x0000000010000001 · 4 bytes"]
  vn_110["v110 · data:0x0000000000002010 · 1 bytes"]
  vn_111["v111 · const:0x0000000010000002 · 4 bytes"]
  vn_112["v112 · data:0x0000000000002014 · 1 bytes"]
  vn_114["v114 · unique:0x0000000010000018 · 1 bytes"]
  vn_117["v117 · const:0x0000000000000001 · 4 bytes"]
  op_1{"op 1 · == · 0x0000000000009601"}
  vn_58 -->|in 0| op_1
  vn_4 -->|in 1| op_1
  op_1 -->|out| vn_2
  op_2{"op 2 · goto · 0x0000000000009602"}
  vn_5 -->|in 0| op_2
  vn_2 -->|in 1| op_2
  op_3{"op 3 · - · 0x0000000000009603"}
  vn_58 -->|in 0| op_3
  vn_117 -->|in 1| op_3
  op_3 -->|out| vn_7
  op_6{"op 6 · &amp; · 0x0000000000009606"}
  vn_99 -->|in 0| op_6
  vn_18 -->|in 1| op_6
  op_6 -->|out| vn_16
  op_7{"op 7 · &amp; · 0x0000000000009607"}
  vn_102 -->|in 0| op_7
  vn_21 -->|in 1| op_7
  op_7 -->|out| vn_19
  op_8{"op 8 · == · 0x0000000000009608"}
  vn_16 -->|in 0| op_8
  vn_24 -->|in 1| op_8
  op_8 -->|out| vn_22
  op_9{"op 9 · == · 0x0000000000009609"}
  vn_19 -->|in 0| op_9
  vn_27 -->|in 1| op_9
  op_9 -->|out| vn_25
  op_11{"op 11 · goto · 0x000000000000960b"}
  vn_31 -->|in 0| op_11
  vn_114 -->|in 1| op_11
  op_14{"op 14 · ^ · 0x000000000000960e"}
  vn_99 -->|in 0| op_14
  vn_102 -->|in 1| op_14
  op_14 -->|out| vn_37
  op_17{"op 17 · ^ · 0x0000000000009611"}
  vn_108 -->|in 0| op_17
  vn_105 -->|in 1| op_17
  op_17 -->|out| vn_46
  op_18{"op 18 · copy · 0x0000000000009612"}
  vn_46 -->|in 0| op_18
  op_18 -->|out| vn_49
  op_19{"op 19 · return · 0x0000000000009613"}
  vn_51 -->|in 0| op_19
  vn_49 -->|in 1| op_19
  op_20{"op 20 · copy · 0x0000000000009614"}
  vn_53 -->|in 0| op_20
  op_20 -->|out| vn_52
  op_21{"op 21 · return · 0x0000000000009615"}
  vn_54 -->|in 0| op_21
  vn_52 -->|in 1| op_21
  op_22{"op 22 · MULTIEQUAL · 0x0000000000009601"}
  vn_57 -->|in 0| op_22
  vn_7 -->|in 1| op_22
  op_22 -->|out| vn_58
  op_31{"op 31 · syscall · 0x0000000000009604"}
  vn_100 -->|in 0| op_31
  vn_101 -->|in 1| op_31
  op_31 -->|out| vn_99
  op_32{"op 32 · syscall · 0x0000000000009605"}
  vn_103 -->|in 0| op_32
  vn_104 -->|in 1| op_32
  op_32 -->|out| vn_102
  op_33{"op 33 · syscall · 0x0000000000009610"}
  vn_106 -->|in 0| op_33
  vn_107 -->|in 1| op_33
  op_33 -->|out| vn_105
  op_34{"op 34 · syscall · 0x000000000000960d"}
  vn_109 -->|in 0| op_34
  vn_110 -->|in 1| op_34
  op_34 -->|out| vn_108
  op_35{"op 35 · syscall · 0x000000000000960f"}
  vn_111 -->|in 0| op_35
  vn_112 -->|in 1| op_35
  vn_37 -->|in 2| op_35
  op_36{"op 36 · || · 0x000000000000960b"}
  vn_22 -->|in 0| op_36
  vn_25 -->|in 1| op_36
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

- **Operations:** 21
- **Varnodes:** 38

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 1 | `0x0000000000009601` | `==` | 1 | v58, v4 | v2 |
| 2 | `0x0000000000009602` | `goto` | 1 | v5, v2 | _none_ |
| 3 | `0x0000000000009603` | `-` | 3 | v58, v117 | v7 |
| 6 | `0x0000000000009606` | `&` | 3 | v99, v18 | v16 |
| 7 | `0x0000000000009607` | `&` | 3 | v102, v21 | v19 |
| 8 | `0x0000000000009608` | `==` | 3 | v16, v24 | v22 |
| 9 | `0x0000000000009609` | `==` | 3 | v19, v27 | v25 |
| 11 | `0x000000000000960b` | `goto` | 3 | v31, v114 | _none_ |
| 14 | `0x000000000000960e` | `^` | 4 | v99, v102 | v37 |
| 17 | `0x0000000000009611` | `^` | 4 | v108, v105 | v46 |
| 18 | `0x0000000000009612` | `copy` | 4 | v46 | v49 |
| 19 | `0x0000000000009613` | `return` | 4 | v51, v49 | _none_ |
| 20 | `0x0000000000009614` | `copy` | 2 | v53 | v52 |
| 21 | `0x0000000000009615` | `return` | 2 | v54, v52 | _none_ |
| 22 | `0x0000000000009601` | `MULTIEQUAL` | 1 | v57, v7 (0<-b0/out0/in0, 1<-b3/out1/in1) | v58 |
| 31 | `0x0000000000009604` | `syscall` | 3 | v100, v101 | v99 |
| 32 | `0x0000000000009605` | `syscall` | 3 | v103, v104 | v102 |
| 33 | `0x0000000000009610` | `syscall` | 4 | v106, v107 | v105 |
| 34 | `0x000000000000960d` | `syscall` | 4 | v109, v110 | v108 |
| 35 | `0x000000000000960f` | `syscall` | 4 | v111, v112, v37 | _none_ |
| 36 | `0x000000000000960b` | `\|\|` | 3 | v22, v25 | v114 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v2 | `registers:0x00000000000000c0` | 1 bytes | _temporary / unnamed_ | 1 |
| v4 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v5 | `program:0x0000000000009614` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v7 | `registers:0x0000000000000080` | 4 bytes | budget | 3 |
| v16 | `registers:0x00000000000000a0` | 4 bytes | _temporary / unnamed_ | 6 |
| v18 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v19 | `registers:0x00000000000000a8` | 4 bytes | _temporary / unnamed_ | 7 |
| v21 | `const:0x0000000000000002` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v22 | `registers:0x00000000000000b0` | 1 bytes | _temporary / unnamed_ | 8 |
| v24 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v25 | `registers:0x00000000000000b8` | 1 bytes | _temporary / unnamed_ | 9 |
| v27 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v31 | `program:0x000000000000960d` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v37 | `registers:0x00000000000000d0` | 4 bytes | _temporary / unnamed_ | 14 |
| v46 | `registers:0x00000000000000e0` | 4 bytes | _temporary / unnamed_ | 17 |
| v49 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 18 |
| v51 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v52 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 20 |
| v53 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v54 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v57 | `registers:0x0000000000000010` | 4 bytes | budget | _input / undefined_ |
| v58 | `registers:0x0000000000000080` | 4 bytes | budget | 22 |
| v99 | `unique:0x0000000010000004` | 4 bytes | uVar1 | 31 |
| v100 | `const:0x0000000010000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v101 | `data:0x0000000000002000` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v102 | `unique:0x0000000010000008` | 4 bytes | uVar2 | 32 |
| v103 | `const:0x0000000010000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v104 | `data:0x0000000000002000` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v105 | `unique:0x000000001000000c` | 4 bytes | uVar1 | 33 |
| v106 | `const:0x0000000010000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v107 | `data:0x0000000000002000` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v108 | `unique:0x0000000010000010` | 4 bytes | uVar3 | 34 |
| v109 | `const:0x0000000010000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v110 | `data:0x0000000000002010` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v111 | `const:0x0000000010000002` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v112 | `data:0x0000000000002014` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v114 | `unique:0x0000000010000018` | 1 bytes | _temporary / unnamed_ | 36 |
| v117 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |

#### Native High P-Code listing

```text
bool = V176:1(0x00009608:8) implied (consumed=0xff) (internal=<native-object-address>) (create=0x16)
bool = V184:1(0x00009609:9) implied (consumed=0xff) (internal=<native-object-address>) (create=0x19)
bool = V192:1(0x00009601:1) implied (consumed=0xff) (internal=<native-object-address>) (create=0x2)
bool = u0x10000018:1(0x0000960b:24) implied (consumed=0xff) (internal=<native-object-address>) (create=0x72)
code() = d0x00002000:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x65)
code() = d0x00002000:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x68)
code() = d0x00002000:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x6b)
code() = d0x00002010:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x6e)
code() = d0x00002014:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x70)
code() = p0x0000960d:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x1f)
code() = p0x00009614:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x5)
uint32 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4)
uint32 = #0x1:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x75)
uint32 = A0:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x39)
uint32 = V128:4(0x00009601:16) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3a)
uint32 = V128:4(0x00009603:3) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x7)
uint4 = #0x0:4 (consumed=0x1) (internal=<native-object-address>) (create=0x18)
uint4 = #0x0:4 (consumed=0x2) (internal=<native-object-address>) (create=0x1b)
uint4 = #0x1:4 (consumed=0x1) (internal=<native-object-address>) (create=0x12)
uint4 = #0x2:4 (consumed=0x2) (internal=<native-object-address>) (create=0x15)
uint4 = RRET:4(0x00009612:12) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x31)
uint4 = V160:4(0x00009606:6) implied (consumed=0x1) (internal=<native-object-address>) (create=0x10)
uint4 = V168:4(0x00009607:7) implied (consumed=0x2) (internal=<native-object-address>) (create=0x13)
uint4 = V208:4(0x0000960e:e) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x25)
uint4 = V224:4(0x00009611:11) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2e)
uint4 = u0x10000004:4(0x00009604:1f) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x63)
uint4 = u0x10000008:4(0x00009605:20) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x66)
uint4 = u0x1000000c:4(0x00009610:21) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x69)
uint4 = u0x10000010:4(0x0000960d:22) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6c)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x35)
xunknown4 = #0x10000001:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x64)
xunknown4 = #0x10000001:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x67)
xunknown4 = #0x10000001:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6a)
xunknown4 = #0x10000001:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6d)
xunknown4 = #0x10000002:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6f)
xunknown4 = RRET:4(0x00009614:14) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x34)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x33)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x36)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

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

## Additional analysis artifacts

### Local range / native C-AST view

```text
stack: 0-7fffffff
stack: ffffffff80000000-ffffffffffffffff
```

### Native data-flow view

The complete native data-flow dump supplements the structured SSA graph above.

```text
bool = V176:1(0x00009608:8) implied (consumed=0xff) (internal=<native-object-address>) (create=0x16)
bool = V184:1(0x00009609:9) implied (consumed=0xff) (internal=<native-object-address>) (create=0x19)
bool = V192:1(0x00009601:1) implied (consumed=0xff) (internal=<native-object-address>) (create=0x2)
bool = u0x10000018:1(0x0000960b:24) implied (consumed=0xff) (internal=<native-object-address>) (create=0x72)
code() = d0x00002000:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x65)
code() = d0x00002000:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x68)
code() = d0x00002000:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x6b)
code() = d0x00002010:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x6e)
code() = d0x00002014:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x70)
code() = p0x0000960d:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x1f)
code() = p0x00009614:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x5)
uint32 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4)
uint32 = #0x1:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x75)
uint32 = A0:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x39)
uint32 = V128:4(0x00009601:16) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3a)
uint32 = V128:4(0x00009603:3) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x7)
uint4 = #0x0:4 (consumed=0x1) (internal=<native-object-address>) (create=0x18)
uint4 = #0x0:4 (consumed=0x2) (internal=<native-object-address>) (create=0x1b)
uint4 = #0x1:4 (consumed=0x1) (internal=<native-object-address>) (create=0x12)
uint4 = #0x2:4 (consumed=0x2) (internal=<native-object-address>) (create=0x15)
uint4 = RRET:4(0x00009612:12) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x31)
uint4 = V160:4(0x00009606:6) implied (consumed=0x1) (internal=<native-object-address>) (create=0x10)
uint4 = V168:4(0x00009607:7) implied (consumed=0x2) (internal=<native-object-address>) (create=0x13)
uint4 = V208:4(0x0000960e:e) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x25)
uint4 = V224:4(0x00009611:11) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2e)
uint4 = u0x10000004:4(0x00009604:1f) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x63)
uint4 = u0x10000008:4(0x00009605:20) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x66)
uint4 = u0x1000000c:4(0x00009610:21) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x69)
uint4 = u0x10000010:4(0x0000960d:22) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6c)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x35)
xunknown4 = #0x10000001:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x64)
xunknown4 = #0x10000001:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x67)
xunknown4 = #0x10000001:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6a)
xunknown4 = #0x10000001:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6d)
xunknown4 = #0x10000002:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6f)
xunknown4 = RRET:4(0x00009614:14) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x34)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x33)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x36)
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

