# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeAdvancedOverlapSensitiveMoveWithOrderedChecksum`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeAdvancedOverlapSensitiveMoveWithOrderedChecksum

> Overlapping byte copies preserve direction and order-sensitive hash.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeAdvancedOverlapSensitiveMoveWithOrderedChecksum` |
| Entry | `0x0000000000009000` |
| Function interval (end exclusive) | `[0x0000000000009000, 0x0000000000009027)` |
| Input size | 39 P-Code operations |
| Provider source records | 39 |
| Direct Low P-Code operations | 39 |
| Native SSA operations / Varnodes | 43 / 60 |
| CFG blocks | 1 |
| Input context | Direct generic 64-bit P-Code provider; Sleigh was bypassed |
| C output size | 602 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000009000`
- **Function interval (end exclusive):** `[0x0000000000009000, 0x0000000000009027)`
- **Provider context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000009000`

```text
registers:0x0000000000000080:4 = COPY(const:0x0000000000000000:4)
```

#### Source address `0x0000000000009001`

```text
registers:0x0000000000000090:1 = INT_LESS(registers:0x0000000000000020:8, registers:0x0000000000000018:8)
```

#### Source address `0x0000000000009002`

```text
CBRANCH(program:0x0000000000009004:8, registers:0x0000000000000090:1)
```

#### Source address `0x0000000000009003`

```text
BRANCH(program:0x0000000000009007:8)
```

#### Source address `0x0000000000009004`

```text
registers:0x0000000000000098:8 = INT_SUB(registers:0x0000000000000018:8, registers:0x0000000000000020:8)
```

#### Source address `0x0000000000009005`

```text
registers:0x0000000000000090:1 = INT_LESS(registers:0x0000000000000098:8, registers:0x0000000000000028:8)
```

#### Source address `0x0000000000009006`

```text
CBRANCH(program:0x0000000000009017:8, registers:0x0000000000000090:1)
```

#### Source address `0x0000000000009007`

```text
registers:0x0000000000000088:8 = COPY(const:0x0000000000000000:8)
```

#### Source address `0x0000000000009008`

```text
BRANCH(program:0x0000000000009009:8)
```

#### Source address `0x0000000000009009`

```text
registers:0x0000000000000090:1 = INT_LESS(registers:0x0000000000000088:8, registers:0x0000000000000028:8)
```

#### Source address `0x000000000000900a`

```text
CBRANCH(program:0x000000000000900c:8, registers:0x0000000000000090:1)
```

#### Source address `0x000000000000900b`

```text
BRANCH(program:0x0000000000009025:8)
```

#### Source address `0x000000000000900c`

```text
registers:0x00000000000000a0:8 = INT_ADD(registers:0x0000000000000020:8, registers:0x0000000000000088:8)
```

#### Source address `0x000000000000900d`

```text
registers:0x00000000000000a0:8 = INT_ADD(registers:0x0000000000000010:8, registers:0x00000000000000a0:8)
```

#### Source address `0x000000000000900e`

```text
registers:0x00000000000000a8:1 = LOAD<data>(registers:0x00000000000000a0:8)
```

#### Source address `0x000000000000900f`

```text
registers:0x00000000000000a0:8 = INT_ADD(registers:0x0000000000000018:8, registers:0x0000000000000088:8)
```

#### Source address `0x0000000000009010`

```text
registers:0x00000000000000a0:8 = INT_ADD(registers:0x0000000000000010:8, registers:0x00000000000000a0:8)
```

#### Source address `0x0000000000009011`

```text
STORE<data>(registers:0x00000000000000a0:8, registers:0x00000000000000a8:1)
```

#### Source address `0x0000000000009012`

```text
registers:0x00000000000000b0:8 = INT_ZEXT(registers:0x00000000000000a8:1)
```

#### Source address `0x0000000000009013`

```text
registers:0x0000000000000080:4 = INT_MULT(registers:0x0000000000000080:4, const:0x0000000000000021:4)
```

#### Source address `0x0000000000009014`

```text
registers:0x0000000000000080:4 = INT_ADD(registers:0x0000000000000080:4, registers:0x00000000000000b0:8)
```

#### Source address `0x0000000000009015`

```text
registers:0x0000000000000088:8 = INT_ADD(registers:0x0000000000000088:8, const:0x0000000000000001:8)
```

#### Source address `0x0000000000009016`

```text
BRANCH(program:0x0000000000009009:8)
```

#### Source address `0x0000000000009017`

```text
registers:0x0000000000000088:8 = COPY(registers:0x0000000000000028:8)
```

#### Source address `0x0000000000009018`

```text
registers:0x0000000000000090:1 = INT_EQUAL(registers:0x0000000000000088:8, const:0x0000000000000000:8)
```

#### Source address `0x0000000000009019`

```text
CBRANCH(program:0x0000000000009025:8, registers:0x0000000000000090:1)
```

#### Source address `0x000000000000901a`

```text
registers:0x0000000000000088:8 = INT_SUB(registers:0x0000000000000088:8, const:0x0000000000000001:8)
```

#### Source address `0x000000000000901b`

```text
registers:0x00000000000000a0:8 = INT_ADD(registers:0x0000000000000020:8, registers:0x0000000000000088:8)
```

#### Source address `0x000000000000901c`

```text
registers:0x00000000000000a0:8 = INT_ADD(registers:0x0000000000000010:8, registers:0x00000000000000a0:8)
```

#### Source address `0x000000000000901d`

```text
registers:0x00000000000000a8:1 = LOAD<data>(registers:0x00000000000000a0:8)
```

#### Source address `0x000000000000901e`

```text
registers:0x00000000000000a0:8 = INT_ADD(registers:0x0000000000000018:8, registers:0x0000000000000088:8)
```

#### Source address `0x000000000000901f`

```text
registers:0x00000000000000a0:8 = INT_ADD(registers:0x0000000000000010:8, registers:0x00000000000000a0:8)
```

#### Source address `0x0000000000009020`

```text
STORE<data>(registers:0x00000000000000a0:8, registers:0x00000000000000a8:1)
```

#### Source address `0x0000000000009021`

```text
registers:0x00000000000000b0:8 = INT_ZEXT(registers:0x00000000000000a8:1)
```

#### Source address `0x0000000000009022`

```text
registers:0x0000000000000080:4 = INT_MULT(registers:0x0000000000000080:4, const:0x0000000000000021:4)
```

#### Source address `0x0000000000009023`

```text
registers:0x0000000000000080:4 = INT_ADD(registers:0x0000000000000080:4, registers:0x00000000000000b0:8)
```

#### Source address `0x0000000000009024`

```text
BRANCH(program:0x0000000000009018:8)
```

#### Source address `0x0000000000009025`

```text
registers:0x0000000000000000:4 = COPY(registers:0x0000000000000080:4)
```

#### Source address `0x0000000000009026`

```text
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint32 |
| Calling convention | generic_lowpcode_cc |
| Full prototype | uint32 generic_lowpcode_cc (uint8_t * arena @ registers:0x0000000000000010:8, uint64_t dst @ registers:0x0000000000000018:8, uint64_t src @ registers:0x0000000000000020:8, uint64_t count @ registers:0x0000000000000028:8) → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| arena | uint8_t * | `registers:0x0000000000000010:8` |
| dst | uint64_t | `registers:0x0000000000000018:8` |
| src | uint64_t | `registers:0x0000000000000020:8` |
| count | uint64_t | `registers:0x0000000000000028:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| uint32 | 4 bytes | unsigned integer | false | _no additional definition_ |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |
| uint8_t | 1 bytes | unsigned integer | false | _no additional definition_ |
| uint8_t * | 8 bytes | pointer | false | Element type: uint8_t |

## Low P-Code (direct provider input)

This is the canonical provider input before native high-level analysis.

```text
0
Basic Block 0 0x00009000-0x00009002
0x00009000:0:	V128:4(0x00009000:0) = #0x0:4
0x00009001:1:	V144:1(0x00009001:1) = A2(free) < A1(free)
0x00009002:2:	goto Block_0:0x00009004 if (V144:1(free) != 0) else Block_0:0x00009003
Basic Block 0 0x00009003-0x00009003
0x00009003:3:	goto Block_0:0x00009007
Basic Block 0 0x00009007-0x00009008
0x00009007:4:	V136(0x00009007:4) = #0x0
0x00009008:5:	goto Block_0:0x00009009
Basic Block 0 0x00009009-0x0000900a
0x00009009:6:	V144:1(0x00009009:6) = V136(free) < A3(free)
0x0000900a:7:	goto Block_0:0x0000900c if (V144:1(free) != 0) else Block_0:0x0000900b
Basic Block 0 0x0000900b-0x0000900b
0x0000900b:8:	goto Block_0:0x00009025
Basic Block 0 0x00009025-0x00009026
0x00009025:9:	RRET:4(0x00009025:9) = V128:4(free)
0x00009026:a:	return(#0x0)
Basic Block 0 0x0000900c-0x00009016
0x0000900c:b:	V160(0x0000900c:b) = A2(free) + V136(free)
0x0000900d:c:	V160(0x0000900d:c) = A0(free) + V160(free)
0x0000900e:d:	V168:1(0x0000900e:d) = *(data,V160(free))
0x0000900f:e:	V160(0x0000900f:e) = A1(free) + V136(free)
0x00009010:f:	V160(0x00009010:f) = A0(free) + V160(free)
0x00009011:10:	*(data,V160(free)) = V168:1(free)
0x00009012:11:	V176(0x00009012:11) = ZEXT18(V168:1(free))
0x00009013:12:	V128:4(0x00009013:12) = V128:4(free) * #0x21:4
0x00009014:13:	V128:4(0x00009014:13) = V128:4(free) + V176(free)
0x00009015:14:	V136(0x00009015:14) = V136(free) + #0x1
0x00009016:15:	goto Block_0:0x00009009
Basic Block 0 0x00009004-0x00009006
0x00009004:16:	V152(0x00009004:16) = A1(free) - A2(free)
0x00009005:17:	V144:1(0x00009005:17) = V152(free) < A3(free)
0x00009006:18:	goto Block_0:0x00009017 if (V144:1(free) != 0) else Block_0:0x00009007
Basic Block 0 0x00009017-0x00009017
0x00009017:19:	V136(0x00009017:19) = A3(free)
Basic Block 0 0x00009018-0x00009019
0x00009018:1a:	V144:1(0x00009018:1a) = V136(free) == #0x0
0x00009019:1b:	goto Block_0:0x00009025 if (V144:1(free) != 0) else Block_0:0x0000901a
Basic Block 0 0x0000901a-0x00009024
0x0000901a:1c:	V136(0x0000901a:1c) = V136(free) - #0x1
0x0000901b:1d:	V160(0x0000901b:1d) = A2(free) + V136(free)
0x0000901c:1e:	V160(0x0000901c:1e) = A0(free) + V160(free)
0x0000901d:1f:	V168:1(0x0000901d:1f) = *(data,V160(free))
0x0000901e:20:	V160(0x0000901e:20) = A1(free) + V136(free)
0x0000901f:21:	V160(0x0000901f:21) = A0(free) + V160(free)
0x00009020:22:	*(data,V160(free)) = V168:1(free)
0x00009021:23:	V176(0x00009021:23) = ZEXT18(V168:1(free))
0x00009022:24:	V128:4(0x00009022:24) = V128:4(free) * #0x21:4
0x00009023:25:	V128:4(0x00009023:25) = V128:4(free) + V176(free)
0x00009024:26:	goto Block_0:0x00009018
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000009000–0x0000000000009026 · 39 instructions&lt;br/&gt;LOW_PCODE RETURN"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000009000–0x0000000000009026` | 39 | `LOW_PCODE RETURN` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  List block 0
    If/else block 0
      Condition block(&&) 0
        Basic Block 0 0x00009000-0x00009002
        Basic Block 1 0x00009004-0x00009006
      Whiledo block 2
        Basic Block 2 0x00009018-0x00009019
        Basic Block 3 0x0000901a-0x00009024
      List block 4
        Basic Block 4 0x00009007-0x00009008
        Whiledo block 5
          Basic Block 5 0x00009009-0x0000900a
          Basic Block 6 0x0000900c-0x00009016
    Basic Block 7 0x00009025-0x00009026
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000009000"]
  high_block_1["High block 1 · 0x0000000000009004"]
  high_block_2["High block 2 · 0x0000000000009018"]
  high_block_3["High block 3 · 0x000000000000901a"]
  high_block_4["High block 4 · 0x0000000000009007"]
  high_block_5["High block 5 · 0x0000000000009009"]
  high_block_6["High block 6 · 0x000000000000900c"]
  high_block_7["High block 7 · 0x0000000000009025"]
  high_block_0 -->|"out 0 / in 1"| high_block_4
  high_block_0 -->|"out 1 / in 0"| high_block_1
  high_block_1 -->|"out 0 / in 0"| high_block_4
  high_block_1 -->|"out 1 / in 1"| high_block_2
  high_block_2 -->|"out 0 / in 0"| high_block_7
  high_block_2 -->|"out 1 / in 0"| high_block_3
  high_block_3 -->|"out 0 / in 0 · back · loop"| high_block_2
  high_block_4 -->|"out 0 / in 0"| high_block_5
  high_block_5 -->|"out 0 / in 1"| high_block_7
  high_block_5 -->|"out 1 / in 0"| high_block_6
  high_block_6 -->|"out 0 / in 1 · back · loop"| high_block_5
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `program` | `0x0000000000009000` |
| 1 | `program` | `0x0000000000009004` |
| 2 | `program` | `0x0000000000009018` |
| 3 | `program` | `0x000000000000901a` |
| 4 | `program` | `0x0000000000009007` |
| 5 | `program` | `0x0000000000009009` |
| 6 | `program` | `0x000000000000900c` |
| 7 | `program` | `0x0000000000009025` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 4 | 0 | 1 | _none_ |
| 0 | 1 | 1 | 0 | _none_ |
| 1 | 4 | 0 | 0 | _none_ |
| 1 | 2 | 1 | 1 | _none_ |
| 2 | 7 | 0 | 0 | _none_ |
| 2 | 3 | 1 | 0 | _none_ |
| 3 | 2 | 0 | 0 | back, loop |
| 4 | 5 | 0 | 0 | _none_ |
| 5 | 7 | 0 | 1 | _none_ |
| 5 | 6 | 1 | 0 | _none_ |
| 6 | 5 | 0 | 1 | back, loop |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_0["v0 · registers:0x0000000000000080 · 4 bytes · iVar1"]
  vn_1["v1 · const:0x0000000000000000 · 4 bytes"]
  vn_2["v2 · registers:0x0000000000000090 · 1 bytes"]
  vn_5["v5 · program:0x0000000000009004 · 1 bytes"]
  vn_8["v8 · registers:0x0000000000000088 · 8 bytes · uVar2"]
  vn_9["v9 · const:0x0000000000000000 · 8 bytes"]
  vn_10["v10 · program:0x0000000000009009 · 1 bytes"]
  vn_11["v11 · registers:0x0000000000000090 · 1 bytes"]
  vn_14["v14 · program:0x000000000000900c · 1 bytes"]
  vn_17["v17 · registers:0x0000000000000000 · 4 bytes"]
  vn_19["v19 · const:0x0000000000000000 · 8 bytes"]
  vn_20["v20 · registers:0x00000000000000a0 · 8 bytes"]
  vn_23["v23 · registers:0x00000000000000a0 · 8 bytes"]
  vn_26["v26 · registers:0x00000000000000a8 · 1 bytes · uVar3"]
  vn_27["v27 · const:native_object_1 · 8 bytes"]
  vn_29["v29 · registers:0x00000000000000a0 · 8 bytes"]
  vn_32["v32 · registers:0x00000000000000a0 · 8 bytes"]
  vn_35["v35 · const:native_object_1 · 8 bytes"]
  vn_38["v38 · registers:0x00000000000000b0 · 8 bytes"]
  vn_40["v40 · registers:0x0000000000000080 · 4 bytes"]
  vn_42["v42 · const:0x0000000000000021 · 4 bytes"]
  vn_43["v43 · registers:0x0000000000000080 · 4 bytes · iVar1"]
  vn_46["v46 · registers:0x0000000000000088 · 8 bytes · uVar2"]
  vn_48["v48 · const:0x0000000000000001 · 8 bytes"]
  vn_49["v49 · program:0x0000000000009009 · 1 bytes"]
  vn_50["v50 · registers:0x0000000000000098 · 8 bytes"]
  vn_53["v53 · registers:0x0000000000000090 · 1 bytes"]
  vn_56["v56 · program:0x0000000000009017 · 1 bytes"]
  vn_60["v60 · registers:0x0000000000000090 · 1 bytes"]
  vn_62["v62 · const:0x0000000000000000 · 8 bytes"]
  vn_63["v63 · program:0x0000000000009025 · 1 bytes"]
  vn_65["v65 · registers:0x0000000000000088 · 8 bytes · count"]
  vn_68["v68 · registers:0x00000000000000a0 · 8 bytes"]
  vn_71["v71 · registers:0x00000000000000a0 · 8 bytes"]
  vn_74["v74 · registers:0x00000000000000a8 · 1 bytes · uVar3"]
  vn_75["v75 · const:native_object_1 · 8 bytes"]
  vn_77["v77 · registers:0x00000000000000a0 · 8 bytes"]
  vn_80["v80 · registers:0x00000000000000a0 · 8 bytes"]
  vn_83["v83 · const:native_object_1 · 8 bytes"]
  vn_86["v86 · registers:0x00000000000000b0 · 8 bytes"]
  vn_88["v88 · registers:0x0000000000000080 · 4 bytes"]
  vn_90["v90 · const:0x0000000000000021 · 4 bytes"]
  vn_91["v91 · registers:0x0000000000000080 · 4 bytes · iVar1"]
  vn_94["v94 · program:0x0000000000009018 · 1 bytes"]
  vn_96["v96 · registers:0x0000000000000010 · 8 bytes · arena"]
  vn_97["v97 · registers:0x0000000000000018 · 8 bytes · dst"]
  vn_98["v98 · registers:0x0000000000000020 · 8 bytes · src"]
  vn_99["v99 · registers:0x0000000000000028 · 8 bytes · count"]
  vn_100["v100 · registers:0x0000000000000080 · 4 bytes · iVar1"]
  vn_103["v103 · registers:0x0000000000000080 · 4 bytes · iVar1"]
  vn_106["v106 · registers:0x0000000000000080 · 4 bytes · iVar1"]
  vn_109["v109 · registers:0x0000000000000088 · 8 bytes · count"]
  vn_115["v115 · registers:0x0000000000000088 · 8 bytes · uVar2"]
  vn_177["v177 · const:0x0000000000000001 · 8 bytes"]
  vn_178["v178 · const:0x0000000000000001 · 8 bytes"]
  vn_179["v179 · const:0x0000000000000001 · 8 bytes"]
  vn_180["v180 · const:0x0000000000000001 · 8 bytes"]
  vn_181["v181 · const:0x0000000000000001 · 8 bytes"]
  vn_182["v182 · unique:0x0000000010000010 · 4 bytes"]
  vn_183["v183 · unique:0x0000000010000014 · 4 bytes"]
  op_0{"op 0 · copy · 0x0000000000009000"}
  vn_1 -->|in 0| op_0
  op_0 -->|out| vn_0
  op_1{"op 1 · &lt; · 0x0000000000009001"}
  vn_98 -->|in 0| op_1
  vn_97 -->|in 1| op_1
  op_1 -->|out| vn_2
  op_2{"op 2 · goto · 0x0000000000009002"}
  vn_5 -->|in 0| op_2
  vn_2 -->|in 1| op_2
  op_4{"op 4 · copy · 0x0000000000009007"}
  vn_9 -->|in 0| op_4
  op_4 -->|out| vn_8
  op_5{"op 5 · goto · 0x0000000000009008"}
  vn_10 -->|in 0| op_5
  op_6{"op 6 · &lt; · 0x0000000000009009"}
  vn_115 -->|in 0| op_6
  vn_99 -->|in 1| op_6
  op_6 -->|out| vn_11
  op_7{"op 7 · goto · 0x000000000000900a"}
  vn_14 -->|in 0| op_7
  vn_11 -->|in 1| op_7
  op_9{"op 9 · copy · 0x0000000000009025"}
  vn_103 -->|in 0| op_9
  op_9 -->|out| vn_17
  op_10{"op 10 · return · 0x0000000000009026"}
  vn_19 -->|in 0| op_10
  vn_17 -->|in 1| op_10
  op_11{"op 11 · + · 0x000000000000900c"}
  vn_98 -->|in 0| op_11
  vn_115 -->|in 1| op_11
  op_11 -->|out| vn_20
  op_12{"op 12 · + · 0x000000000000900d"}
  vn_96 -->|in 0| op_12
  vn_20 -->|in 1| op_12
  vn_177 -->|in 2| op_12
  op_12 -->|out| vn_23
  op_13{"op 13 · load · 0x000000000000900e"}
  vn_27 -->|in 0| op_13
  vn_23 -->|in 1| op_13
  op_13 -->|out| vn_26
  op_14{"op 14 · + · 0x000000000000900f"}
  vn_97 -->|in 0| op_14
  vn_115 -->|in 1| op_14
  op_14 -->|out| vn_29
  op_15{"op 15 · + · 0x0000000000009010"}
  vn_96 -->|in 0| op_15
  vn_29 -->|in 1| op_15
  vn_178 -->|in 2| op_15
  op_15 -->|out| vn_32
  op_16{"op 16 · store · 0x0000000000009011"}
  vn_35 -->|in 0| op_16
  vn_32 -->|in 1| op_16
  vn_26 -->|in 2| op_16
  op_17{"op 17 · ZEXT · 0x0000000000009012"}
  vn_26 -->|in 0| op_17
  op_17 -->|out| vn_38
  op_18{"op 18 · * · 0x0000000000009013"}
  vn_106 -->|in 0| op_18
  vn_42 -->|in 1| op_18
  op_18 -->|out| vn_40
  op_19{"op 19 · + · 0x0000000000009014"}
  vn_40 -->|in 0| op_19
  vn_38 -->|in 1| op_19
  op_19 -->|out| vn_183
  op_20{"op 20 · + · 0x0000000000009015"}
  vn_115 -->|in 0| op_20
  vn_48 -->|in 1| op_20
  op_20 -->|out| vn_46
  op_21{"op 21 · goto · 0x0000000000009016"}
  vn_49 -->|in 0| op_21
  op_22{"op 22 · - · 0x0000000000009004"}
  vn_97 -->|in 0| op_22
  vn_98 -->|in 1| op_22
  op_22 -->|out| vn_50
  op_23{"op 23 · &lt; · 0x0000000000009005"}
  vn_50 -->|in 0| op_23
  vn_99 -->|in 1| op_23
  op_23 -->|out| vn_53
  op_24{"op 24 · goto · 0x0000000000009006"}
  vn_56 -->|in 0| op_24
  vn_53 -->|in 1| op_24
  op_26{"op 26 · != · 0x0000000000009018"}
  vn_109 -->|in 0| op_26
  vn_62 -->|in 1| op_26
  op_26 -->|out| vn_60
  op_27{"op 27 · goto · 0x0000000000009019"}
  vn_63 -->|in 0| op_27
  vn_60 -->|in 1| op_27
  op_28{"op 28 · - · 0x000000000000901a"}
  vn_109 -->|in 0| op_28
  vn_181 -->|in 1| op_28
  op_28 -->|out| vn_65
  op_29{"op 29 · + · 0x000000000000901b"}
  vn_98 -->|in 0| op_29
  vn_65 -->|in 1| op_29
  op_29 -->|out| vn_68
  op_30{"op 30 · + · 0x000000000000901c"}
  vn_96 -->|in 0| op_30
  vn_68 -->|in 1| op_30
  vn_179 -->|in 2| op_30
  op_30 -->|out| vn_71
  op_31{"op 31 · load · 0x000000000000901d"}
  vn_75 -->|in 0| op_31
  vn_71 -->|in 1| op_31
  op_31 -->|out| vn_74
  op_32{"op 32 · + · 0x000000000000901e"}
  vn_97 -->|in 0| op_32
  vn_65 -->|in 1| op_32
  op_32 -->|out| vn_77
  op_33{"op 33 · + · 0x000000000000901f"}
  vn_96 -->|in 0| op_33
  vn_77 -->|in 1| op_33
  vn_180 -->|in 2| op_33
  op_33 -->|out| vn_80
  op_34{"op 34 · store · 0x0000000000009020"}
  vn_83 -->|in 0| op_34
  vn_80 -->|in 1| op_34
  vn_74 -->|in 2| op_34
  op_35{"op 35 · ZEXT · 0x0000000000009021"}
  vn_74 -->|in 0| op_35
  op_35 -->|out| vn_86
  op_36{"op 36 · * · 0x0000000000009022"}
  vn_100 -->|in 0| op_36
  vn_90 -->|in 1| op_36
  op_36 -->|out| vn_88
  op_37{"op 37 · + · 0x0000000000009023"}
  vn_88 -->|in 0| op_37
  vn_86 -->|in 1| op_37
  op_37 -->|out| vn_182
  op_38{"op 38 · goto · 0x0000000000009024"}
  vn_94 -->|in 0| op_38
  op_39{"op 39 · MULTIEQUAL · 0x0000000000009018"}
  vn_91 -->|in 0| op_39
  vn_0 -->|in 1| op_39
  op_39 -->|out| vn_100
  op_40{"op 40 · MULTIEQUAL · 0x0000000000009025"}
  vn_100 -->|in 0| op_40
  vn_106 -->|in 1| op_40
  op_40 -->|out| vn_103
  op_41{"op 41 · MULTIEQUAL · 0x0000000000009009"}
  vn_0 -->|in 0| op_41
  vn_43 -->|in 1| op_41
  op_41 -->|out| vn_106
  op_42{"op 42 · MULTIEQUAL · 0x0000000000009018"}
  vn_65 -->|in 0| op_42
  vn_99 -->|in 1| op_42
  op_42 -->|out| vn_109
  op_44{"op 44 · MULTIEQUAL · 0x0000000000009009"}
  vn_8 -->|in 0| op_44
  vn_46 -->|in 1| op_44
  op_44 -->|out| vn_115
  op_62{"op 62 · (cast) · 0x0000000000009023"}
  vn_182 -->|in 0| op_62
  op_62 -->|out| vn_91
  op_63{"op 63 · (cast) · 0x0000000000009014"}
  vn_183 -->|in 0| op_63
  op_63 -->|out| vn_43
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_1 varnode
  class vn_2 varnode
  class vn_5 varnode
  class vn_8 varnode
  class vn_9 varnode
  class vn_10 varnode
  class vn_11 varnode
  class vn_14 varnode
  class vn_17 varnode
  class vn_19 varnode
  class vn_20 varnode
  class vn_23 varnode
  class vn_26 varnode
  class vn_27 varnode
  class vn_29 varnode
  class vn_32 varnode
  class vn_35 varnode
  class vn_38 varnode
  class vn_40 varnode
  class vn_42 varnode
  class vn_43 varnode
  class vn_46 varnode
  class vn_48 varnode
  class vn_49 varnode
  class vn_50 varnode
  class vn_53 varnode
  class vn_56 varnode
  class vn_60 varnode
  class vn_62 varnode
  class vn_63 varnode
  class vn_65 varnode
  class vn_68 varnode
  class vn_71 varnode
  class vn_74 varnode
  class vn_75 varnode
  class vn_77 varnode
  class vn_80 varnode
  class vn_83 varnode
  class vn_86 varnode
  class vn_88 varnode
  class vn_90 varnode
  class vn_91 varnode
  class vn_94 varnode
  class vn_96 varnode
  class vn_97 varnode
  class vn_98 varnode
  class vn_99 varnode
  class vn_100 varnode
  class vn_103 varnode
  class vn_106 varnode
  class vn_109 varnode
  class vn_115 varnode
  class vn_177 varnode
  class vn_178 varnode
  class vn_179 varnode
  class vn_180 varnode
  class vn_181 varnode
  class vn_182 varnode
  class vn_183 varnode
  class op_0 operation
  class op_1 operation
  class op_2 operation
  class op_4 operation
  class op_5 operation
  class op_6 operation
  class op_7 operation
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
  class op_26 operation
  class op_27 operation
  class op_28 operation
  class op_29 operation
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
  class op_41 operation
  class op_42 operation
  class op_44 operation
  class op_62 operation
  class op_63 operation
```

- **Operations:** 43
- **Varnodes:** 60

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 0 | `0x0000000000009000` | `copy` | 0 | v1 | v0 |
| 1 | `0x0000000000009001` | `<` | 0 | v98, v97 | v2 |
| 2 | `0x0000000000009002` | `goto` | 0 | v5, v2 | _none_ |
| 4 | `0x0000000000009007` | `copy` | 4 | v9 | v8 |
| 5 | `0x0000000000009008` | `goto` | 4 | v10 | _none_ |
| 6 | `0x0000000000009009` | `<` | 5 | v115, v99 | v11 |
| 7 | `0x000000000000900a` | `goto` | 5 | v14, v11 | _none_ |
| 9 | `0x0000000000009025` | `copy` | 7 | v103 | v17 |
| 10 | `0x0000000000009026` | `return` | 7 | v19, v17 | _none_ |
| 11 | `0x000000000000900c` | `+` | 6 | v98, v115 | v20 |
| 12 | `0x000000000000900d` | `+` | 6 | v96, v20, v177 | v23 |
| 13 | `0x000000000000900e` | `load` | 6 | v27, v23 | v26 |
| 14 | `0x000000000000900f` | `+` | 6 | v97, v115 | v29 |
| 15 | `0x0000000000009010` | `+` | 6 | v96, v29, v178 | v32 |
| 16 | `0x0000000000009011` | `store` | 6 | v35, v32, v26 | _none_ |
| 17 | `0x0000000000009012` | `ZEXT` | 6 | v26 | v38 |
| 18 | `0x0000000000009013` | `*` | 6 | v106, v42 | v40 |
| 19 | `0x0000000000009014` | `+` | 6 | v40, v38 | v183 |
| 20 | `0x0000000000009015` | `+` | 6 | v115, v48 | v46 |
| 21 | `0x0000000000009016` | `goto` | 6 | v49 | _none_ |
| 22 | `0x0000000000009004` | `-` | 1 | v97, v98 | v50 |
| 23 | `0x0000000000009005` | `<` | 1 | v50, v99 | v53 |
| 24 | `0x0000000000009006` | `goto` | 1 | v56, v53 | _none_ |
| 26 | `0x0000000000009018` | `!=` | 2 | v109, v62 | v60 |
| 27 | `0x0000000000009019` | `goto` | 2 | v63, v60 | _none_ |
| 28 | `0x000000000000901a` | `-` | 3 | v109, v181 | v65 |
| 29 | `0x000000000000901b` | `+` | 3 | v98, v65 | v68 |
| 30 | `0x000000000000901c` | `+` | 3 | v96, v68, v179 | v71 |
| 31 | `0x000000000000901d` | `load` | 3 | v75, v71 | v74 |
| 32 | `0x000000000000901e` | `+` | 3 | v97, v65 | v77 |
| 33 | `0x000000000000901f` | `+` | 3 | v96, v77, v180 | v80 |
| 34 | `0x0000000000009020` | `store` | 3 | v83, v80, v74 | _none_ |
| 35 | `0x0000000000009021` | `ZEXT` | 3 | v74 | v86 |
| 36 | `0x0000000000009022` | `*` | 3 | v100, v90 | v88 |
| 37 | `0x0000000000009023` | `+` | 3 | v88, v86 | v182 |
| 38 | `0x0000000000009024` | `goto` | 3 | v94 | _none_ |
| 39 | `0x0000000000009018` | `MULTIEQUAL` | 2 | v91, v0 (0<-b3/out0/in0, 1<-b1/out1/in1) | v100 |
| 40 | `0x0000000000009025` | `MULTIEQUAL` | 7 | v100, v106 (0<-b2/out0/in0, 1<-b5/out0/in1) | v103 |
| 41 | `0x0000000000009009` | `MULTIEQUAL` | 5 | v0, v43 (0<-b4/out0/in0, 1<-b6/out0/in1) | v106 |
| 42 | `0x0000000000009018` | `MULTIEQUAL` | 2 | v65, v99 (0<-b3/out0/in0, 1<-b1/out1/in1) | v109 |
| 44 | `0x0000000000009009` | `MULTIEQUAL` | 5 | v8, v46 (0<-b4/out0/in0, 1<-b6/out0/in1) | v115 |
| 62 | `0x0000000000009023` | `(cast)` | 3 | v182 | v91 |
| 63 | `0x0000000000009014` | `(cast)` | 6 | v183 | v43 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v0 | `registers:0x0000000000000080` | 4 bytes | iVar1 | 0 |
| v1 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v2 | `registers:0x0000000000000090` | 1 bytes | _temporary / unnamed_ | 1 |
| v5 | `program:0x0000000000009004` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v8 | `registers:0x0000000000000088` | 8 bytes | uVar2 | 4 |
| v9 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v10 | `program:0x0000000000009009` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v11 | `registers:0x0000000000000090` | 1 bytes | _temporary / unnamed_ | 6 |
| v14 | `program:0x000000000000900c` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v17 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 9 |
| v19 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v20 | `registers:0x00000000000000a0` | 8 bytes | _temporary / unnamed_ | 11 |
| v23 | `registers:0x00000000000000a0` | 8 bytes | _temporary / unnamed_ | 12 |
| v26 | `registers:0x00000000000000a8` | 1 bytes | uVar3 | 13 |
| v27 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v29 | `registers:0x00000000000000a0` | 8 bytes | _temporary / unnamed_ | 14 |
| v32 | `registers:0x00000000000000a0` | 8 bytes | _temporary / unnamed_ | 15 |
| v35 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v38 | `registers:0x00000000000000b0` | 8 bytes | _temporary / unnamed_ | 17 |
| v40 | `registers:0x0000000000000080` | 4 bytes | _temporary / unnamed_ | 18 |
| v42 | `const:0x0000000000000021` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v43 | `registers:0x0000000000000080` | 4 bytes | iVar1 | 63 |
| v46 | `registers:0x0000000000000088` | 8 bytes | uVar2 | 20 |
| v48 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v49 | `program:0x0000000000009009` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v50 | `registers:0x0000000000000098` | 8 bytes | _temporary / unnamed_ | 22 |
| v53 | `registers:0x0000000000000090` | 1 bytes | _temporary / unnamed_ | 23 |
| v56 | `program:0x0000000000009017` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v60 | `registers:0x0000000000000090` | 1 bytes | _temporary / unnamed_ | 26 |
| v62 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v63 | `program:0x0000000000009025` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v65 | `registers:0x0000000000000088` | 8 bytes | count | 28 |
| v68 | `registers:0x00000000000000a0` | 8 bytes | _temporary / unnamed_ | 29 |
| v71 | `registers:0x00000000000000a0` | 8 bytes | _temporary / unnamed_ | 30 |
| v74 | `registers:0x00000000000000a8` | 1 bytes | uVar3 | 31 |
| v75 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v77 | `registers:0x00000000000000a0` | 8 bytes | _temporary / unnamed_ | 32 |
| v80 | `registers:0x00000000000000a0` | 8 bytes | _temporary / unnamed_ | 33 |
| v83 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v86 | `registers:0x00000000000000b0` | 8 bytes | _temporary / unnamed_ | 35 |
| v88 | `registers:0x0000000000000080` | 4 bytes | _temporary / unnamed_ | 36 |
| v90 | `const:0x0000000000000021` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v91 | `registers:0x0000000000000080` | 4 bytes | iVar1 | 62 |
| v94 | `program:0x0000000000009018` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v96 | `registers:0x0000000000000010` | 8 bytes | arena | _input / undefined_ |
| v97 | `registers:0x0000000000000018` | 8 bytes | dst | _input / undefined_ |
| v98 | `registers:0x0000000000000020` | 8 bytes | src | _input / undefined_ |
| v99 | `registers:0x0000000000000028` | 8 bytes | count | _input / undefined_ |
| v100 | `registers:0x0000000000000080` | 4 bytes | iVar1 | 39 |
| v103 | `registers:0x0000000000000080` | 4 bytes | iVar1 | 40 |
| v106 | `registers:0x0000000000000080` | 4 bytes | iVar1 | 41 |
| v109 | `registers:0x0000000000000088` | 8 bytes | count | 42 |
| v115 | `registers:0x0000000000000088` | 8 bytes | uVar2 | 44 |
| v177 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v178 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v179 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v180 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v181 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v182 | `unique:0x0000000010000010` | 4 bytes | _temporary / unnamed_ | 37 |
| v183 | `unique:0x0000000010000014` | 4 bytes | _temporary / unnamed_ | 19 |

#### Native High P-Code listing

```text
bool = V144:1(0x00009001:1) implied (consumed=0xff) (internal=<native-object-address>) (create=0x2)
bool = V144:1(0x00009005:17) implied (consumed=0xff) (internal=<native-object-address>) (create=0x35)
bool = V144:1(0x00009009:6) implied (consumed=0xff) (internal=<native-object-address>) (create=0xb)
bool = V144:1(0x00009018:1a) implied (consumed=0xff) (internal=<native-object-address>) (create=0x3c)
code() = p0x00009004:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x5)
code() = p0x00009009:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x31)
code() = p0x00009009:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xa)
code() = p0x0000900c:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xe)
code() = p0x00009017:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x38)
code() = p0x00009018:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x5e)
code() = p0x00009025:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x3f)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1)
int4 = #0x21:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2a)
int4 = #0x21:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x5a)
int4 = RRET:4(0x00009025:9) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x11)
int4 = V128:4(0x00009000:0) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x0)
int4 = V128:4(0x00009009:29) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6a)
int4 = V128:4(0x00009013:12) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x28)
int4 = V128:4(0x00009014:3f) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2b)
int4 = V128:4(0x00009018:27) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x64)
int4 = V128:4(0x00009022:24) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x58)
int4 = V128:4(0x00009023:3e) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x5b)
int4 = V128:4(0x00009025:28) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x67)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb1)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb2)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb3)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb4)
uint1 = V168:1(0x0000900e:d) mapped (consumed=0xff) (internal=<native-object-address>) (create=0x1a)
uint1 = V168:1(0x0000901d:1f) (consumed=0xff) (internal=<native-object-address>) (create=0x4a)
uint64_t = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3e)
uint64_t = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb5)
uint64_t = A1(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x61)
uint64_t = A2(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x62)
uint64_t = A3(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x63)
uint64_t = V136(0x00009018:2a) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6d)
uint64_t = V136(0x0000901a:1c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x41)
uint64_t = V152(0x00009004:16) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x32)
uint64_t = V160(0x0000900c:b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x14)
uint64_t = V160(0x0000900f:e) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d)
uint64_t = V160(0x0000901b:1d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x44)
uint64_t = V160(0x0000901e:20) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4d)
uint8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9)
uint8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x30)
uint8 = V136(0x00009007:4) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8)
uint8 = V136(0x00009009:2c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x73)
uint8 = V136(0x00009015:14) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2e)
uint8 = V176(0x00009012:11) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x26)
uint8 = V176(0x00009021:23) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x56)
uint8 = u0x10000010:4(0x00009023:25) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb6)
uint8 = u0x10000014:4(0x00009014:13) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb7)
uint8_t * = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x60)
uint8_t * = V160(0x0000900d:c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17)
uint8_t * = V160(0x00009010:f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x20)
uint8_t * = V160(0x0000901c:1e) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x47)
uint8_t * = V160(0x0000901f:21) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x50)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x13)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x23)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x53)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

uint32 generic_lowpcode_cc
overlap_move_hash(uint8_t * arena,uint64_t dst,uint64_t src,uint64_t count)

{
  int4 iVar1;
  uint8 uVar2;
  uint1 uVar3;

  iVar1 = 0;
  if ((src < dst) && (dst - src < count)) {
    while (count != 0) {
      count = count - 1;
      uVar3 = arena[src + count];
      arena[dst + count] = uVar3;
      iVar1 = (int4)(iVar1 * 0x21 + (uint8)uVar3);
    }
  }
  else {
    for (uVar2 = 0; uVar2 < count; uVar2 = uVar2 + 1) {
      uVar3 = arena[src + uVar2];
      arena[dst + uVar2] = uVar3;
      iVar1 = (int4)(iVar1 * 0x21 + (uint8)uVar3);
    }
  }
  return iVar1;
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
bool = V144:1(0x00009001:1) implied (consumed=0xff) (internal=<native-object-address>) (create=0x2)
bool = V144:1(0x00009005:17) implied (consumed=0xff) (internal=<native-object-address>) (create=0x35)
bool = V144:1(0x00009009:6) implied (consumed=0xff) (internal=<native-object-address>) (create=0xb)
bool = V144:1(0x00009018:1a) implied (consumed=0xff) (internal=<native-object-address>) (create=0x3c)
code() = p0x00009004:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x5)
code() = p0x00009009:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x31)
code() = p0x00009009:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xa)
code() = p0x0000900c:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xe)
code() = p0x00009017:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x38)
code() = p0x00009018:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x5e)
code() = p0x00009025:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x3f)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1)
int4 = #0x21:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2a)
int4 = #0x21:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x5a)
int4 = RRET:4(0x00009025:9) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x11)
int4 = V128:4(0x00009000:0) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x0)
int4 = V128:4(0x00009009:29) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6a)
int4 = V128:4(0x00009013:12) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x28)
int4 = V128:4(0x00009014:3f) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2b)
int4 = V128:4(0x00009018:27) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x64)
int4 = V128:4(0x00009022:24) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x58)
int4 = V128:4(0x00009023:3e) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x5b)
int4 = V128:4(0x00009025:28) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x67)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb1)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb2)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb3)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb4)
uint1 = V168:1(0x0000900e:d) mapped (consumed=0xff) (internal=<native-object-address>) (create=0x1a)
uint1 = V168:1(0x0000901d:1f) (consumed=0xff) (internal=<native-object-address>) (create=0x4a)
uint64_t = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3e)
uint64_t = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb5)
uint64_t = A1(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x61)
uint64_t = A2(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x62)
uint64_t = A3(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x63)
uint64_t = V136(0x00009018:2a) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6d)
uint64_t = V136(0x0000901a:1c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x41)
uint64_t = V152(0x00009004:16) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x32)
uint64_t = V160(0x0000900c:b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x14)
uint64_t = V160(0x0000900f:e) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d)
uint64_t = V160(0x0000901b:1d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x44)
uint64_t = V160(0x0000901e:20) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4d)
uint8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9)
uint8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x30)
uint8 = V136(0x00009007:4) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8)
uint8 = V136(0x00009009:2c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x73)
uint8 = V136(0x00009015:14) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2e)
uint8 = V176(0x00009012:11) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x26)
uint8 = V176(0x00009021:23) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x56)
uint8 = u0x10000010:4(0x00009023:25) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb6)
uint8 = u0x10000014:4(0x00009014:13) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb7)
uint8_t * = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x60)
uint8_t * = V160(0x0000900d:c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17)
uint8_t * = V160(0x00009010:f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x20)
uint8_t * = V160(0x0000901c:1e) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x47)
uint8_t * = V160(0x0000901f:21) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x50)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x13)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x23)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x53)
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

