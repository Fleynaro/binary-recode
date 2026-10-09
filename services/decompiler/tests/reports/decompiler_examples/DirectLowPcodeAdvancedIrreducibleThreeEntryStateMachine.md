# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeAdvancedIrreducibleThreeEntryStateMachine`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeAdvancedIrreducibleThreeEntryStateMachine

> A three-entry irreducible Low P-Code loop with a wrapping state and bounded exit.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeAdvancedIrreducibleThreeEntryStateMachine` |
| Entry | `0x0000000000008000` |
| Function interval (end exclusive) | `[0x0000000000008000, 0x0000000000008023)` |
| Input size | 35 P-Code operations |
| Provider source records | 35 |
| Direct Low P-Code operations | 35 |
| Native SSA operations / Varnodes | 39 / 61 |
| CFG blocks | 1 |
| Input context | Direct generic 64-bit P-Code provider; Sleigh was bypassed |
| C output size | 701 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000008000`
- **Function interval (end exclusive):** `[0x0000000000008000, 0x0000000000008023)`
- **Provider context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000008000`

```text
registers:0x0000000000000080:4 = COPY(registers:0x0000000000000010:4)
```

#### Source address `0x0000000000008001`

```text
registers:0x0000000000000088:4 = COPY(registers:0x0000000000000018:4)
```

#### Source address `0x0000000000008002`

```text
registers:0x0000000000000090:4 = INT_AND(registers:0x0000000000000020:4, const:0x0000000000000003:4)
```

#### Source address `0x0000000000008003`

```text
registers:0x00000000000000a0:1 = INT_EQUAL(registers:0x0000000000000090:4, const:0x0000000000000000:4)
```

#### Source address `0x0000000000008004`

```text
CBRANCH(program:0x0000000000008008:8, registers:0x00000000000000a0:1)
```

#### Source address `0x0000000000008005`

```text
registers:0x00000000000000a0:1 = INT_EQUAL(registers:0x0000000000000090:4, const:0x0000000000000001:4)
```

#### Source address `0x0000000000008006`

```text
CBRANCH(program:0x0000000000008010:8, registers:0x00000000000000a0:1)
```

#### Source address `0x0000000000008007`

```text
BRANCH(program:0x0000000000008018:8)
```

#### Source address `0x0000000000008008`

```text
registers:0x00000000000000a0:1 = INT_EQUAL(registers:0x0000000000000088:4, const:0x0000000000000000:4)
```

#### Source address `0x0000000000008009`

```text
CBRANCH(program:0x0000000000008021:8, registers:0x00000000000000a0:1)
```

#### Source address `0x000000000000800a`

```text
registers:0x0000000000000088:4 = INT_SUB(registers:0x0000000000000088:4, const:0x0000000000000001:4)
```

#### Source address `0x000000000000800b`

```text
registers:0x0000000000000080:4 = INT_XOR(registers:0x0000000000000080:4, const:0x0000000000000001:4)
```

#### Source address `0x000000000000800c`

```text
registers:0x0000000000000098:4 = INT_AND(registers:0x0000000000000080:4, const:0x0000000000000001:4)
```

#### Source address `0x000000000000800d`

```text
registers:0x00000000000000a0:1 = INT_NOTEQUAL(registers:0x0000000000000098:4, const:0x0000000000000000:4)
```

#### Source address `0x000000000000800e`

```text
CBRANCH(program:0x0000000000008010:8, registers:0x00000000000000a0:1)
```

#### Source address `0x000000000000800f`

```text
BRANCH(program:0x0000000000008018:8)
```

#### Source address `0x0000000000008010`

```text
registers:0x00000000000000a0:1 = INT_EQUAL(registers:0x0000000000000088:4, const:0x0000000000000000:4)
```

#### Source address `0x0000000000008011`

```text
CBRANCH(program:0x0000000000008021:8, registers:0x00000000000000a0:1)
```

#### Source address `0x0000000000008012`

```text
registers:0x0000000000000088:4 = INT_SUB(registers:0x0000000000000088:4, const:0x0000000000000001:4)
```

#### Source address `0x0000000000008013`

```text
registers:0x0000000000000080:4 = INT_ADD(registers:0x0000000000000080:4, const:0x0000000000000003:4)
```

#### Source address `0x0000000000008014`

```text
registers:0x0000000000000098:4 = INT_AND(registers:0x0000000000000080:4, const:0x0000000000000003:4)
```

#### Source address `0x0000000000008015`

```text
registers:0x00000000000000a0:1 = INT_EQUAL(registers:0x0000000000000098:4, const:0x0000000000000000:4)
```

#### Source address `0x0000000000008016`

```text
CBRANCH(program:0x0000000000008018:8, registers:0x00000000000000a0:1)
```

#### Source address `0x0000000000008017`

```text
BRANCH(program:0x0000000000008008:8)
```

#### Source address `0x0000000000008018`

```text
registers:0x00000000000000a0:1 = INT_EQUAL(registers:0x0000000000000088:4, const:0x0000000000000000:4)
```

#### Source address `0x0000000000008019`

```text
CBRANCH(program:0x0000000000008021:8, registers:0x00000000000000a0:1)
```

#### Source address `0x000000000000801a`

```text
registers:0x0000000000000088:4 = INT_SUB(registers:0x0000000000000088:4, const:0x0000000000000001:4)
```

#### Source address `0x000000000000801b`

```text
registers:0x0000000000000080:4 = INT_MULT(registers:0x0000000000000080:4, const:0x0000000000000005:4)
```

#### Source address `0x000000000000801c`

```text
registers:0x0000000000000080:4 = INT_ADD(registers:0x0000000000000080:4, const:0x0000000000000007:4)
```

#### Source address `0x000000000000801d`

```text
registers:0x0000000000000098:4 = INT_AND(registers:0x0000000000000080:4, const:0x0000000080000000:4)
```

#### Source address `0x000000000000801e`

```text
registers:0x00000000000000a0:1 = INT_NOTEQUAL(registers:0x0000000000000098:4, const:0x0000000000000000:4)
```

#### Source address `0x000000000000801f`

```text
CBRANCH(program:0x0000000000008008:8, registers:0x00000000000000a0:1)
```

#### Source address `0x0000000000008020`

```text
BRANCH(program:0x0000000000008010:8)
```

#### Source address `0x0000000000008021`

```text
registers:0x0000000000000000:4 = COPY(registers:0x0000000000000080:4)
```

#### Source address `0x0000000000008022`

```text
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint32 |
| Calling convention | generic_lowpcode_cc |
| Full prototype | uint32 generic_lowpcode_cc (uint32 seed @ registers:0x0000000000000010:4, uint32 budget @ registers:0x0000000000000018:4, uint32 selector @ registers:0x0000000000000020:4) → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| seed | uint32 | `registers:0x0000000000000010:4` |
| budget | uint32 | `registers:0x0000000000000018:4` |
| selector | uint32 | `registers:0x0000000000000020:4` |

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
Basic Block 0 0x00008000-0x00008004
0x00008000:0:	V128:4(0x00008000:0) = A0:4(free)
0x00008001:1:	V136:4(0x00008001:1) = A1:4(free)
0x00008002:2:	V144:4(0x00008002:2) = A2:4(free) & #0x3:4
0x00008003:3:	V160:1(0x00008003:3) = V144:4(free) == #0x0:4
0x00008004:4:	goto Block_0:0x00008008 if (V160:1(free) != 0) else Block_0:0x00008005
Basic Block 0 0x00008005-0x00008006
0x00008005:5:	V160:1(0x00008005:5) = V144:4(free) == #0x1:4
0x00008006:6:	goto Block_0:0x00008010 if (V160:1(free) != 0) else Block_0:0x00008007
Basic Block 0 0x00008007-0x00008007
0x00008007:7:	goto Block_0:0x00008018
Basic Block 0 0x00008018-0x00008019
0x00008018:8:	V160:1(0x00008018:8) = V136:4(free) == #0x0:4
0x00008019:9:	goto Block_0:0x00008021 if (V160:1(free) != 0) else Block_0:0x0000801a
Basic Block 0 0x0000801a-0x0000801f
0x0000801a:a:	V136:4(0x0000801a:a) = V136:4(free) - #0x1:4
0x0000801b:b:	V128:4(0x0000801b:b) = V128:4(free) * #0x5:4
0x0000801c:c:	V128:4(0x0000801c:c) = V128:4(free) + #0x7:4
0x0000801d:d:	V152:4(0x0000801d:d) = V128:4(free) & #0x80000000:4
0x0000801e:e:	V160:1(0x0000801e:e) = V152:4(free) != #0x0:4
0x0000801f:f:	goto Block_0:0x00008008 if (V160:1(free) != 0) else Block_0:0x00008020
Basic Block 0 0x00008020-0x00008020
0x00008020:10:	goto Block_0:0x00008010
Basic Block 0 0x00008010-0x00008011
0x00008010:11:	V160:1(0x00008010:11) = V136:4(free) == #0x0:4
0x00008011:12:	goto Block_0:0x00008021 if (V160:1(free) != 0) else Block_0:0x00008012
Basic Block 0 0x00008012-0x00008016
0x00008012:13:	V136:4(0x00008012:13) = V136:4(free) - #0x1:4
0x00008013:14:	V128:4(0x00008013:14) = V128:4(free) + #0x3:4
0x00008014:15:	V152:4(0x00008014:15) = V128:4(free) & #0x3:4
0x00008015:16:	V160:1(0x00008015:16) = V152:4(free) == #0x0:4
0x00008016:17:	goto Block_0:0x00008018 if (V160:1(free) != 0) else Block_0:0x00008017
Basic Block 0 0x00008017-0x00008017
0x00008017:18:	goto Block_0:0x00008008
Basic Block 0 0x00008008-0x00008009
0x00008008:19:	V160:1(0x00008008:19) = V136:4(free) == #0x0:4
0x00008009:1a:	goto Block_0:0x00008021 if (V160:1(free) != 0) else Block_0:0x0000800a
Basic Block 0 0x0000800a-0x0000800e
0x0000800a:1b:	V136:4(0x0000800a:1b) = V136:4(free) - #0x1:4
0x0000800b:1c:	V128:4(0x0000800b:1c) = V128:4(free) ^ #0x1:4
0x0000800c:1d:	V152:4(0x0000800c:1d) = V128:4(free) & #0x1:4
0x0000800d:1e:	V160:1(0x0000800d:1e) = V152:4(free) != #0x0:4
0x0000800e:1f:	goto Block_0:0x00008010 if (V160:1(free) != 0) else Block_0:0x0000800f
Basic Block 0 0x0000800f-0x0000800f
0x0000800f:20:	goto Block_0:0x00008018
Basic Block 0 0x00008021-0x00008022
0x00008021:21:	RRET:4(0x00008021:21) = V128:4(free)
0x00008022:22:	return(#0x0)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000008000–0x0000000000008022 · 35 instructions&lt;br/&gt;LOW_PCODE RETURN"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000008000–0x0000000000008022` | 35 | `LOW_PCODE RETURN` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  List block 0
    If goto block 0
      List block 0
        If goto block 0
          Basic Block 0 0x00008000-0x00008004
        Basic Block 1 0x00008005-0x00008006
    Infinite loop block 2
      List block 2
        List block 2
          If block 2
            Basic Block 2 0x00008018-0x00008019
            Basic Block 3 0x00008021-0x00008022
          If goto block 4
            Basic Block 4 0x0000801a-0x0000801f
        Dowhile block 5
          List block 5
            If goto block 5
              List block 5
                If block 5
                  Basic Block 5 0x00008010-0x00008011
                  Basic Block 6 0x00008021-0x00008022
                Basic Block 7 0x00008012-0x00008016
            List block 8
              If block 8
                Basic Block 8 0x00008008-0x00008009
                Basic Block 9 0x00008021-0x00008022
              Basic Block 10 0x0000800a-0x0000800e
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000008000"]
  high_block_1["High block 1 · 0x0000000000008005"]
  high_block_2["High block 2 · 0x0000000000008018"]
  high_block_3["High block 3 · 0x0000000000008021"]
  high_block_4["High block 4 · 0x000000000000801a"]
  high_block_5["High block 5 · 0x0000000000008010"]
  high_block_6["High block 6 · 0x0000000000008021"]
  high_block_7["High block 7 · 0x0000000000008012"]
  high_block_8["High block 8 · 0x0000000000008008"]
  high_block_9["High block 9 · 0x0000000000008021"]
  high_block_10["High block 10 · 0x000000000000800a"]
  high_block_0 -->|"out 0 / in 0"| high_block_1
  high_block_0 -->|"out 1 / in 0 · irreducible · goto"| high_block_8
  high_block_1 -->|"out 0 / in 1"| high_block_2
  high_block_1 -->|"out 1 / in 0 · irreducible · goto"| high_block_5
  high_block_2 -->|"out 0 / in 0"| high_block_4
  high_block_2 -->|"out 1 / in 0"| high_block_3
  high_block_4 -->|"out 0 / in 2"| high_block_5
  high_block_4 -->|"out 1 / in 1 · irreducible · goto"| high_block_8
  high_block_5 -->|"out 0 / in 0"| high_block_7
  high_block_5 -->|"out 1 / in 0"| high_block_6
  high_block_7 -->|"out 0 / in 2"| high_block_8
  high_block_7 -->|"out 1 / in 0 · back · loop"| high_block_2
  high_block_8 -->|"out 0 / in 0"| high_block_10
  high_block_8 -->|"out 1 / in 0"| high_block_9
  high_block_10 -->|"out 0 / in 2 · back · loop"| high_block_2
  high_block_10 -->|"out 1 / in 1 · back · loop"| high_block_5
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `program` | `0x0000000000008000` |
| 1 | `program` | `0x0000000000008005` |
| 2 | `program` | `0x0000000000008018` |
| 3 | `program` | `0x0000000000008021` |
| 4 | `program` | `0x000000000000801a` |
| 5 | `program` | `0x0000000000008010` |
| 6 | `program` | `0x0000000000008021` |
| 7 | `program` | `0x0000000000008012` |
| 8 | `program` | `0x0000000000008008` |
| 9 | `program` | `0x0000000000008021` |
| 10 | `program` | `0x000000000000800a` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 1 | 0 | 0 | _none_ |
| 0 | 8 | 1 | 0 | irreducible, goto |
| 1 | 2 | 0 | 1 | _none_ |
| 1 | 5 | 1 | 0 | irreducible, goto |
| 2 | 4 | 0 | 0 | _none_ |
| 2 | 3 | 1 | 0 | _none_ |
| 4 | 5 | 0 | 2 | _none_ |
| 4 | 8 | 1 | 1 | irreducible, goto |
| 5 | 7 | 0 | 0 | _none_ |
| 5 | 6 | 1 | 0 | _none_ |
| 7 | 8 | 0 | 2 | _none_ |
| 7 | 2 | 1 | 0 | back, loop |
| 8 | 10 | 0 | 0 | _none_ |
| 8 | 9 | 1 | 0 | _none_ |
| 10 | 2 | 0 | 2 | back, loop |
| 10 | 5 | 1 | 1 | back, loop |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_4["v4 · registers:0x0000000000000090 · 4 bytes"]
  vn_6["v6 · const:0x0000000000000003 · 4 bytes"]
  vn_7["v7 · registers:0x00000000000000a0 · 1 bytes"]
  vn_9["v9 · const:0x0000000000000000 · 4 bytes"]
  vn_10["v10 · program:0x0000000000008008 · 1 bytes"]
  vn_12["v12 · registers:0x00000000000000a0 · 1 bytes"]
  vn_14["v14 · const:0x0000000000000001 · 4 bytes"]
  vn_15["v15 · program:0x0000000000008010 · 1 bytes"]
  vn_18["v18 · registers:0x00000000000000a0 · 1 bytes"]
  vn_20["v20 · const:0x0000000000000000 · 4 bytes"]
  vn_21["v21 · program:0x0000000000008021 · 1 bytes"]
  vn_23["v23 · registers:0x0000000000000088 · 4 bytes · budget"]
  vn_26["v26 · registers:0x0000000000000080 · 4 bytes"]
  vn_28["v28 · const:0x0000000000000005 · 4 bytes"]
  vn_29["v29 · registers:0x0000000000000080 · 4 bytes · seed"]
  vn_31["v31 · const:0x0000000000000007 · 4 bytes"]
  vn_32["v32 · registers:0x0000000000000098 · 4 bytes"]
  vn_34["v34 · const:0x0000000080000000 · 4 bytes"]
  vn_35["v35 · registers:0x00000000000000a0 · 1 bytes"]
  vn_37["v37 · const:0x0000000000000000 · 4 bytes"]
  vn_38["v38 · program:0x0000000000008008 · 1 bytes"]
  vn_41["v41 · registers:0x00000000000000a0 · 1 bytes"]
  vn_43["v43 · const:0x0000000000000000 · 4 bytes"]
  vn_44["v44 · program:0x0000000000008021 · 1 bytes"]
  vn_46["v46 · registers:0x0000000000000088 · 4 bytes · budget"]
  vn_49["v49 · registers:0x0000000000000080 · 4 bytes · seed"]
  vn_51["v51 · const:0x0000000000000003 · 4 bytes"]
  vn_52["v52 · registers:0x0000000000000098 · 4 bytes"]
  vn_54["v54 · const:0x0000000000000003 · 4 bytes"]
  vn_55["v55 · registers:0x00000000000000a0 · 1 bytes"]
  vn_57["v57 · const:0x0000000000000000 · 4 bytes"]
  vn_58["v58 · program:0x0000000000008018 · 1 bytes"]
  vn_61["v61 · registers:0x00000000000000a0 · 1 bytes"]
  vn_63["v63 · const:0x0000000000000000 · 4 bytes"]
  vn_64["v64 · program:0x0000000000008021 · 1 bytes"]
  vn_66["v66 · registers:0x0000000000000088 · 4 bytes · budget"]
  vn_69["v69 · registers:0x0000000000000080 · 4 bytes · seed"]
  vn_71["v71 · const:0x0000000000000001 · 4 bytes"]
  vn_72["v72 · registers:0x0000000000000098 · 4 bytes"]
  vn_74["v74 · const:0x0000000000000001 · 4 bytes"]
  vn_75["v75 · registers:0x00000000000000a0 · 1 bytes"]
  vn_77["v77 · const:0x0000000000000000 · 4 bytes"]
  vn_78["v78 · program:0x0000000000008010 · 1 bytes"]
  vn_81["v81 · registers:0x0000000000000000 · 4 bytes"]
  vn_83["v83 · const:0x0000000000000000 · 8 bytes"]
  vn_85["v85 · registers:0x0000000000000010 · 4 bytes · seed"]
  vn_86["v86 · registers:0x0000000000000018 · 4 bytes · budget"]
  vn_87["v87 · registers:0x0000000000000020 · 4 bytes · selector"]
  vn_88["v88 · registers:0x0000000000000080 · 4 bytes · seed"]
  vn_92["v92 · registers:0x0000000000000080 · 4 bytes · seed"]
  vn_96["v96 · registers:0x0000000000000080 · 4 bytes · seed"]
  vn_104["v104 · registers:0x0000000000000088 · 4 bytes · budget"]
  vn_108["v108 · registers:0x0000000000000088 · 4 bytes · budget"]
  vn_112["v112 · registers:0x0000000000000088 · 4 bytes · budget"]
  vn_169["v169 · registers:0x0000000000000000 · 4 bytes"]
  vn_170["v170 · const:0x0000000000000000 · 8 bytes"]
  vn_172["v172 · registers:0x0000000000000000 · 4 bytes"]
  vn_173["v173 · const:0x0000000000000000 · 8 bytes"]
  vn_174["v174 · const:0x0000000000000001 · 4 bytes"]
  vn_175["v175 · const:0x0000000000000001 · 4 bytes"]
  vn_176["v176 · const:0x0000000000000001 · 4 bytes"]
  op_2{"op 2 · &amp; · 0x0000000000008002"}
  vn_87 -->|in 0| op_2
  vn_6 -->|in 1| op_2
  op_2 -->|out| vn_4
  op_3{"op 3 · == · 0x0000000000008003"}
  vn_4 -->|in 0| op_3
  vn_9 -->|in 1| op_3
  op_3 -->|out| vn_7
  op_4{"op 4 · goto · 0x0000000000008004"}
  vn_10 -->|in 0| op_4
  vn_7 -->|in 1| op_4
  op_5{"op 5 · == · 0x0000000000008005"}
  vn_4 -->|in 0| op_5
  vn_14 -->|in 1| op_5
  op_5 -->|out| vn_12
  op_6{"op 6 · goto · 0x0000000000008006"}
  vn_15 -->|in 0| op_6
  vn_12 -->|in 1| op_6
  op_8{"op 8 · == · 0x0000000000008018"}
  vn_112 -->|in 0| op_8
  vn_20 -->|in 1| op_8
  op_8 -->|out| vn_18
  op_9{"op 9 · goto · 0x0000000000008019"}
  vn_21 -->|in 0| op_9
  vn_18 -->|in 1| op_9
  op_10{"op 10 · - · 0x000000000000801a"}
  vn_112 -->|in 0| op_10
  vn_176 -->|in 1| op_10
  op_10 -->|out| vn_23
  op_11{"op 11 · * · 0x000000000000801b"}
  vn_96 -->|in 0| op_11
  vn_28 -->|in 1| op_11
  op_11 -->|out| vn_26
  op_12{"op 12 · + · 0x000000000000801c"}
  vn_26 -->|in 0| op_12
  vn_31 -->|in 1| op_12
  op_12 -->|out| vn_29
  op_13{"op 13 · &amp; · 0x000000000000801d"}
  vn_29 -->|in 0| op_13
  vn_34 -->|in 1| op_13
  op_13 -->|out| vn_32
  op_14{"op 14 · != · 0x000000000000801e"}
  vn_32 -->|in 0| op_14
  vn_37 -->|in 1| op_14
  op_14 -->|out| vn_35
  op_15{"op 15 · goto · 0x000000000000801f"}
  vn_38 -->|in 0| op_15
  vn_35 -->|in 1| op_15
  op_17{"op 17 · == · 0x0000000000008010"}
  vn_108 -->|in 0| op_17
  vn_43 -->|in 1| op_17
  op_17 -->|out| vn_41
  op_18{"op 18 · goto · 0x0000000000008011"}
  vn_44 -->|in 0| op_18
  vn_41 -->|in 1| op_18
  op_19{"op 19 · - · 0x0000000000008012"}
  vn_108 -->|in 0| op_19
  vn_175 -->|in 1| op_19
  op_19 -->|out| vn_46
  op_20{"op 20 · + · 0x0000000000008013"}
  vn_92 -->|in 0| op_20
  vn_51 -->|in 1| op_20
  op_20 -->|out| vn_49
  op_21{"op 21 · &amp; · 0x0000000000008014"}
  vn_49 -->|in 0| op_21
  vn_54 -->|in 1| op_21
  op_21 -->|out| vn_52
  op_22{"op 22 · == · 0x0000000000008015"}
  vn_52 -->|in 0| op_22
  vn_57 -->|in 1| op_22
  op_22 -->|out| vn_55
  op_23{"op 23 · goto · 0x0000000000008016"}
  vn_58 -->|in 0| op_23
  vn_55 -->|in 1| op_23
  op_25{"op 25 · == · 0x0000000000008008"}
  vn_104 -->|in 0| op_25
  vn_63 -->|in 1| op_25
  op_25 -->|out| vn_61
  op_26{"op 26 · goto · 0x0000000000008009"}
  vn_64 -->|in 0| op_26
  vn_61 -->|in 1| op_26
  op_27{"op 27 · - · 0x000000000000800a"}
  vn_104 -->|in 0| op_27
  vn_174 -->|in 1| op_27
  op_27 -->|out| vn_66
  op_28{"op 28 · ^ · 0x000000000000800b"}
  vn_88 -->|in 0| op_28
  vn_71 -->|in 1| op_28
  op_28 -->|out| vn_69
  op_29{"op 29 · &amp; · 0x000000000000800c"}
  vn_69 -->|in 0| op_29
  vn_74 -->|in 1| op_29
  op_29 -->|out| vn_72
  op_30{"op 30 · != · 0x000000000000800d"}
  vn_72 -->|in 0| op_30
  vn_77 -->|in 1| op_30
  op_30 -->|out| vn_75
  op_31{"op 31 · goto · 0x000000000000800e"}
  vn_78 -->|in 0| op_31
  vn_75 -->|in 1| op_31
  op_33{"op 33 · copy · 0x0000000000008021"}
  vn_96 -->|in 0| op_33
  op_33 -->|out| vn_81
  op_34{"op 34 · return · 0x0000000000008022"}
  vn_83 -->|in 0| op_34
  vn_81 -->|in 1| op_34
  op_35{"op 35 · MULTIEQUAL · 0x0000000000008008"}
  vn_85 -->|in 0| op_35
  vn_29 -->|in 1| op_35
  vn_49 -->|in 2| op_35
  op_35 -->|out| vn_88
  op_36{"op 36 · MULTIEQUAL · 0x0000000000008010"}
  vn_85 -->|in 0| op_36
  vn_69 -->|in 1| op_36
  vn_29 -->|in 2| op_36
  op_36 -->|out| vn_92
  op_37{"op 37 · MULTIEQUAL · 0x0000000000008018"}
  vn_49 -->|in 0| op_37
  vn_85 -->|in 1| op_37
  vn_69 -->|in 2| op_37
  op_37 -->|out| vn_96
  op_39{"op 39 · MULTIEQUAL · 0x0000000000008008"}
  vn_86 -->|in 0| op_39
  vn_23 -->|in 1| op_39
  vn_46 -->|in 2| op_39
  op_39 -->|out| vn_104
  op_40{"op 40 · MULTIEQUAL · 0x0000000000008010"}
  vn_86 -->|in 0| op_40
  vn_66 -->|in 1| op_40
  vn_23 -->|in 2| op_40
  op_40 -->|out| vn_108
  op_41{"op 41 · MULTIEQUAL · 0x0000000000008018"}
  vn_46 -->|in 0| op_41
  vn_86 -->|in 1| op_41
  vn_66 -->|in 2| op_41
  op_41 -->|out| vn_112
  op_55{"op 55 · copy · 0x0000000000008021"}
  vn_88 -->|in 0| op_55
  op_55 -->|out| vn_169
  op_56{"op 56 · return · 0x0000000000008022"}
  vn_170 -->|in 0| op_56
  vn_169 -->|in 1| op_56
  op_58{"op 58 · copy · 0x0000000000008021"}
  vn_92 -->|in 0| op_58
  op_58 -->|out| vn_172
  op_59{"op 59 · return · 0x0000000000008022"}
  vn_173 -->|in 0| op_59
  vn_172 -->|in 1| op_59
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_4 varnode
  class vn_6 varnode
  class vn_7 varnode
  class vn_9 varnode
  class vn_10 varnode
  class vn_12 varnode
  class vn_14 varnode
  class vn_15 varnode
  class vn_18 varnode
  class vn_20 varnode
  class vn_21 varnode
  class vn_23 varnode
  class vn_26 varnode
  class vn_28 varnode
  class vn_29 varnode
  class vn_31 varnode
  class vn_32 varnode
  class vn_34 varnode
  class vn_35 varnode
  class vn_37 varnode
  class vn_38 varnode
  class vn_41 varnode
  class vn_43 varnode
  class vn_44 varnode
  class vn_46 varnode
  class vn_49 varnode
  class vn_51 varnode
  class vn_52 varnode
  class vn_54 varnode
  class vn_55 varnode
  class vn_57 varnode
  class vn_58 varnode
  class vn_61 varnode
  class vn_63 varnode
  class vn_64 varnode
  class vn_66 varnode
  class vn_69 varnode
  class vn_71 varnode
  class vn_72 varnode
  class vn_74 varnode
  class vn_75 varnode
  class vn_77 varnode
  class vn_78 varnode
  class vn_81 varnode
  class vn_83 varnode
  class vn_85 varnode
  class vn_86 varnode
  class vn_87 varnode
  class vn_88 varnode
  class vn_92 varnode
  class vn_96 varnode
  class vn_104 varnode
  class vn_108 varnode
  class vn_112 varnode
  class vn_169 varnode
  class vn_170 varnode
  class vn_172 varnode
  class vn_173 varnode
  class vn_174 varnode
  class vn_175 varnode
  class vn_176 varnode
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
  class op_15 operation
  class op_17 operation
  class op_18 operation
  class op_19 operation
  class op_20 operation
  class op_21 operation
  class op_22 operation
  class op_23 operation
  class op_25 operation
  class op_26 operation
  class op_27 operation
  class op_28 operation
  class op_29 operation
  class op_30 operation
  class op_31 operation
  class op_33 operation
  class op_34 operation
  class op_35 operation
  class op_36 operation
  class op_37 operation
  class op_39 operation
  class op_40 operation
  class op_41 operation
  class op_55 operation
  class op_56 operation
  class op_58 operation
  class op_59 operation
```

- **Operations:** 39
- **Varnodes:** 61

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 2 | `0x0000000000008002` | `&` | 0 | v87, v6 | v4 |
| 3 | `0x0000000000008003` | `==` | 0 | v4, v9 | v7 |
| 4 | `0x0000000000008004` | `goto` | 0 | v10, v7 | _none_ |
| 5 | `0x0000000000008005` | `==` | 1 | v4, v14 | v12 |
| 6 | `0x0000000000008006` | `goto` | 1 | v15, v12 | _none_ |
| 8 | `0x0000000000008018` | `==` | 2 | v112, v20 | v18 |
| 9 | `0x0000000000008019` | `goto` | 2 | v21, v18 | _none_ |
| 10 | `0x000000000000801a` | `-` | 4 | v112, v176 | v23 |
| 11 | `0x000000000000801b` | `*` | 4 | v96, v28 | v26 |
| 12 | `0x000000000000801c` | `+` | 4 | v26, v31 | v29 |
| 13 | `0x000000000000801d` | `&` | 4 | v29, v34 | v32 |
| 14 | `0x000000000000801e` | `!=` | 4 | v32, v37 | v35 |
| 15 | `0x000000000000801f` | `goto` | 4 | v38, v35 | _none_ |
| 17 | `0x0000000000008010` | `==` | 5 | v108, v43 | v41 |
| 18 | `0x0000000000008011` | `goto` | 5 | v44, v41 | _none_ |
| 19 | `0x0000000000008012` | `-` | 7 | v108, v175 | v46 |
| 20 | `0x0000000000008013` | `+` | 7 | v92, v51 | v49 |
| 21 | `0x0000000000008014` | `&` | 7 | v49, v54 | v52 |
| 22 | `0x0000000000008015` | `==` | 7 | v52, v57 | v55 |
| 23 | `0x0000000000008016` | `goto` | 7 | v58, v55 | _none_ |
| 25 | `0x0000000000008008` | `==` | 8 | v104, v63 | v61 |
| 26 | `0x0000000000008009` | `goto` | 8 | v64, v61 | _none_ |
| 27 | `0x000000000000800a` | `-` | 10 | v104, v174 | v66 |
| 28 | `0x000000000000800b` | `^` | 10 | v88, v71 | v69 |
| 29 | `0x000000000000800c` | `&` | 10 | v69, v74 | v72 |
| 30 | `0x000000000000800d` | `!=` | 10 | v72, v77 | v75 |
| 31 | `0x000000000000800e` | `goto` | 10 | v78, v75 | _none_ |
| 33 | `0x0000000000008021` | `copy` | 3 | v96 | v81 |
| 34 | `0x0000000000008022` | `return` | 3 | v83, v81 | _none_ |
| 35 | `0x0000000000008008` | `MULTIEQUAL` | 8 | v85, v29, v49 (0<-b0/out1/in0, 1<-b4/out1/in1, 2<-b7/out0/in2) | v88 |
| 36 | `0x0000000000008010` | `MULTIEQUAL` | 5 | v85, v69, v29 (0<-b1/out1/in0, 1<-b10/out1/in1, 2<-b4/out0/in2) | v92 |
| 37 | `0x0000000000008018` | `MULTIEQUAL` | 2 | v49, v85, v69 (0<-b7/out1/in0, 1<-b1/out0/in1, 2<-b10/out0/in2) | v96 |
| 39 | `0x0000000000008008` | `MULTIEQUAL` | 8 | v86, v23, v46 (0<-b0/out1/in0, 1<-b4/out1/in1, 2<-b7/out0/in2) | v104 |
| 40 | `0x0000000000008010` | `MULTIEQUAL` | 5 | v86, v66, v23 (0<-b1/out1/in0, 1<-b10/out1/in1, 2<-b4/out0/in2) | v108 |
| 41 | `0x0000000000008018` | `MULTIEQUAL` | 2 | v46, v86, v66 (0<-b7/out1/in0, 1<-b1/out0/in1, 2<-b10/out0/in2) | v112 |
| 55 | `0x0000000000008021` | `copy` | 9 | v88 | v169 |
| 56 | `0x0000000000008022` | `return` | 9 | v170, v169 | _none_ |
| 58 | `0x0000000000008021` | `copy` | 6 | v92 | v172 |
| 59 | `0x0000000000008022` | `return` | 6 | v173, v172 | _none_ |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v4 | `registers:0x0000000000000090` | 4 bytes | _temporary / unnamed_ | 2 |
| v6 | `const:0x0000000000000003` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v7 | `registers:0x00000000000000a0` | 1 bytes | _temporary / unnamed_ | 3 |
| v9 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v10 | `program:0x0000000000008008` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v12 | `registers:0x00000000000000a0` | 1 bytes | _temporary / unnamed_ | 5 |
| v14 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v15 | `program:0x0000000000008010` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v18 | `registers:0x00000000000000a0` | 1 bytes | _temporary / unnamed_ | 8 |
| v20 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v21 | `program:0x0000000000008021` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v23 | `registers:0x0000000000000088` | 4 bytes | budget | 10 |
| v26 | `registers:0x0000000000000080` | 4 bytes | _temporary / unnamed_ | 11 |
| v28 | `const:0x0000000000000005` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v29 | `registers:0x0000000000000080` | 4 bytes | seed | 12 |
| v31 | `const:0x0000000000000007` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v32 | `registers:0x0000000000000098` | 4 bytes | _temporary / unnamed_ | 13 |
| v34 | `const:0x0000000080000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v35 | `registers:0x00000000000000a0` | 1 bytes | _temporary / unnamed_ | 14 |
| v37 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v38 | `program:0x0000000000008008` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v41 | `registers:0x00000000000000a0` | 1 bytes | _temporary / unnamed_ | 17 |
| v43 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v44 | `program:0x0000000000008021` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v46 | `registers:0x0000000000000088` | 4 bytes | budget | 19 |
| v49 | `registers:0x0000000000000080` | 4 bytes | seed | 20 |
| v51 | `const:0x0000000000000003` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v52 | `registers:0x0000000000000098` | 4 bytes | _temporary / unnamed_ | 21 |
| v54 | `const:0x0000000000000003` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v55 | `registers:0x00000000000000a0` | 1 bytes | _temporary / unnamed_ | 22 |
| v57 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v58 | `program:0x0000000000008018` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v61 | `registers:0x00000000000000a0` | 1 bytes | _temporary / unnamed_ | 25 |
| v63 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v64 | `program:0x0000000000008021` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v66 | `registers:0x0000000000000088` | 4 bytes | budget | 27 |
| v69 | `registers:0x0000000000000080` | 4 bytes | seed | 28 |
| v71 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v72 | `registers:0x0000000000000098` | 4 bytes | _temporary / unnamed_ | 29 |
| v74 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v75 | `registers:0x00000000000000a0` | 1 bytes | _temporary / unnamed_ | 30 |
| v77 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v78 | `program:0x0000000000008010` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v81 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 33 |
| v83 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v85 | `registers:0x0000000000000010` | 4 bytes | seed | _input / undefined_ |
| v86 | `registers:0x0000000000000018` | 4 bytes | budget | _input / undefined_ |
| v87 | `registers:0x0000000000000020` | 4 bytes | selector | _input / undefined_ |
| v88 | `registers:0x0000000000000080` | 4 bytes | seed | 35 |
| v92 | `registers:0x0000000000000080` | 4 bytes | seed | 36 |
| v96 | `registers:0x0000000000000080` | 4 bytes | seed | 37 |
| v104 | `registers:0x0000000000000088` | 4 bytes | budget | 39 |
| v108 | `registers:0x0000000000000088` | 4 bytes | budget | 40 |
| v112 | `registers:0x0000000000000088` | 4 bytes | budget | 41 |
| v169 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 55 |
| v170 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v172 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 58 |
| v173 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v174 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v175 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v176 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |

#### Native High P-Code listing

```text
bool = V160:1(0x00008003:3) implied (consumed=0xff) (internal=<native-object-address>) (create=0x7)
bool = V160:1(0x00008005:5) implied (consumed=0xff) (internal=<native-object-address>) (create=0xc)
bool = V160:1(0x00008008:19) implied (consumed=0xff) (internal=<native-object-address>) (create=0x3d)
bool = V160:1(0x0000800d:1e) implied (consumed=0xff) (internal=<native-object-address>) (create=0x4b)
bool = V160:1(0x00008010:11) implied (consumed=0xff) (internal=<native-object-address>) (create=0x29)
bool = V160:1(0x00008015:16) implied (consumed=0xff) (internal=<native-object-address>) (create=0x37)
bool = V160:1(0x00008018:8) implied (consumed=0xff) (internal=<native-object-address>) (create=0x12)
bool = V160:1(0x0000801e:e) implied (consumed=0xff) (internal=<native-object-address>) (create=0x23)
code() = p0x00008008:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x26)
code() = p0x00008008:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xa)
code() = p0x00008010:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x4e)
code() = p0x00008010:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xf)
code() = p0x00008018:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x3a)
code() = p0x00008021:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x15)
code() = p0x00008021:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x2c)
code() = p0x00008021:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x40)
int4 = #0x5:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1c)
uint32 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x14)
uint32 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2b)
uint32 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3f)
uint32 = #0x1:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xae)
uint32 = #0x1:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xaf)
uint32 = #0x1:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb0)
uint32 = #0x3:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x33)
uint32 = A0:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x55)
uint32 = A1:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x56)
uint32 = A2:4(i) mapped tlock nlock (consumed=0x3) (internal=<native-object-address>) (create=0x57)
uint32 = RRET:4(0x00008021:21) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x51)
uint32 = RRET:4(0x00008021:37) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xa9)
uint32 = RRET:4(0x00008021:3a) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xac)
uint32 = V128:4(0x00008010:24) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x5c)
uint32 = V128:4(0x00008018:25) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x60)
uint32 = V128:4(0x0000801b:b) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1a)
uint32 = V136:4(0x00008008:27) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x68)
uint32 = V136:4(0x0000800a:1b) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x42)
uint32 = V136:4(0x00008010:28) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6c)
uint32 = V136:4(0x00008012:13) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2e)
uint32 = V136:4(0x00008018:29) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x70)
uint32 = V136:4(0x0000801a:a) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x17)
uint32 = V144:4(0x00008002:2) implied (consumed=0x3) (internal=<native-object-address>) (create=0x4)
uint32 = V152:4(0x0000800c:1d) implied (consumed=0x1) (internal=<native-object-address>) (create=0x48)
uint32 = V152:4(0x00008014:15) implied (consumed=0x3) (internal=<native-object-address>) (create=0x34)
uint32 = V152:4(0x0000801d:d) implied (consumed=0x80000000) (internal=<native-object-address>) (create=0x20)
uint4 = #0x0:4 (consumed=0x1) (internal=<native-object-address>) (create=0x4d)
uint4 = #0x0:4 (consumed=0x3) (internal=<native-object-address>) (create=0x39)
uint4 = #0x0:4 (consumed=0x3) (internal=<native-object-address>) (create=0x9)
uint4 = #0x0:4 (consumed=0x80000000) (internal=<native-object-address>) (create=0x25)
uint4 = #0x1:4 (consumed=0x1) (internal=<native-object-address>) (create=0x4a)
uint4 = #0x1:4 (consumed=0x3) (internal=<native-object-address>) (create=0xe)
uint4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x47)
uint4 = #0x3:4 (consumed=0x3) (internal=<native-object-address>) (create=0x36)
uint4 = #0x3:4 (consumed=0x3) (internal=<native-object-address>) (create=0x6)
uint4 = #0x7:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1f)
uint4 = #0x80000000:4 (consumed=0x80000000) (internal=<native-object-address>) (create=0x22)
uint4 = V128:4(0x00008008:23) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x58)
uint4 = V128:4(0x0000800b:1c) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x45)
uint4 = V128:4(0x00008013:14) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x31)
uint4 = V128:4(0x0000801c:c) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1d)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x53)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xaa)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xad)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

uint32 generic_lowpcode_cc irreducible_state_machine(uint32 seed,uint32 budget,uint32 selector)

{
  if ((selector & 3) == 0) goto code_p0x00008008;
  if ((selector & 3) == 1) goto code_p0x00008010;
  do {
    if (budget == 0) {
      return seed;
    }
    budget = budget - 1;
    seed = seed * 5 + 7;
    if ((seed & 0x80000000) != 0) goto code_p0x00008008;
code_p0x00008010:
    do {
      if (budget == 0) {
        return seed;
      }
      budget = budget - 1;
      seed = seed + 3;
      if ((seed & 3) == 0) break;
code_p0x00008008:
      if (budget == 0) {
        return seed;
      }
      budget = budget - 1;
      seed = seed ^ 1;
    } while ((seed & 1) != 0);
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
bool = V160:1(0x00008003:3) implied (consumed=0xff) (internal=<native-object-address>) (create=0x7)
bool = V160:1(0x00008005:5) implied (consumed=0xff) (internal=<native-object-address>) (create=0xc)
bool = V160:1(0x00008008:19) implied (consumed=0xff) (internal=<native-object-address>) (create=0x3d)
bool = V160:1(0x0000800d:1e) implied (consumed=0xff) (internal=<native-object-address>) (create=0x4b)
bool = V160:1(0x00008010:11) implied (consumed=0xff) (internal=<native-object-address>) (create=0x29)
bool = V160:1(0x00008015:16) implied (consumed=0xff) (internal=<native-object-address>) (create=0x37)
bool = V160:1(0x00008018:8) implied (consumed=0xff) (internal=<native-object-address>) (create=0x12)
bool = V160:1(0x0000801e:e) implied (consumed=0xff) (internal=<native-object-address>) (create=0x23)
code() = p0x00008008:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x26)
code() = p0x00008008:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xa)
code() = p0x00008010:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x4e)
code() = p0x00008010:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xf)
code() = p0x00008018:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x3a)
code() = p0x00008021:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x15)
code() = p0x00008021:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x2c)
code() = p0x00008021:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x40)
int4 = #0x5:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1c)
uint32 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x14)
uint32 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2b)
uint32 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3f)
uint32 = #0x1:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xae)
uint32 = #0x1:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xaf)
uint32 = #0x1:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb0)
uint32 = #0x3:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x33)
uint32 = A0:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x55)
uint32 = A1:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x56)
uint32 = A2:4(i) mapped tlock nlock (consumed=0x3) (internal=<native-object-address>) (create=0x57)
uint32 = RRET:4(0x00008021:21) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x51)
uint32 = RRET:4(0x00008021:37) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xa9)
uint32 = RRET:4(0x00008021:3a) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xac)
uint32 = V128:4(0x00008010:24) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x5c)
uint32 = V128:4(0x00008018:25) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x60)
uint32 = V128:4(0x0000801b:b) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1a)
uint32 = V136:4(0x00008008:27) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x68)
uint32 = V136:4(0x0000800a:1b) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x42)
uint32 = V136:4(0x00008010:28) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6c)
uint32 = V136:4(0x00008012:13) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2e)
uint32 = V136:4(0x00008018:29) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x70)
uint32 = V136:4(0x0000801a:a) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x17)
uint32 = V144:4(0x00008002:2) implied (consumed=0x3) (internal=<native-object-address>) (create=0x4)
uint32 = V152:4(0x0000800c:1d) implied (consumed=0x1) (internal=<native-object-address>) (create=0x48)
uint32 = V152:4(0x00008014:15) implied (consumed=0x3) (internal=<native-object-address>) (create=0x34)
uint32 = V152:4(0x0000801d:d) implied (consumed=0x80000000) (internal=<native-object-address>) (create=0x20)
uint4 = #0x0:4 (consumed=0x1) (internal=<native-object-address>) (create=0x4d)
uint4 = #0x0:4 (consumed=0x3) (internal=<native-object-address>) (create=0x39)
uint4 = #0x0:4 (consumed=0x3) (internal=<native-object-address>) (create=0x9)
uint4 = #0x0:4 (consumed=0x80000000) (internal=<native-object-address>) (create=0x25)
uint4 = #0x1:4 (consumed=0x1) (internal=<native-object-address>) (create=0x4a)
uint4 = #0x1:4 (consumed=0x3) (internal=<native-object-address>) (create=0xe)
uint4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x47)
uint4 = #0x3:4 (consumed=0x3) (internal=<native-object-address>) (create=0x36)
uint4 = #0x3:4 (consumed=0x3) (internal=<native-object-address>) (create=0x6)
uint4 = #0x7:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1f)
uint4 = #0x80000000:4 (consumed=0x80000000) (internal=<native-object-address>) (create=0x22)
uint4 = V128:4(0x00008008:23) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x58)
uint4 = V128:4(0x0000800b:1c) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x45)
uint4 = V128:4(0x00008013:14) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x31)
uint4 = V128:4(0x0000801c:c) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1d)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x53)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xaa)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xad)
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

