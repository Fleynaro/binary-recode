# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeAdvancedEndianAwareUnalignedSignedFieldRmwLittle`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeAdvancedEndianAwareUnalignedSignedFieldRmwLittle

> Little-endian unaligned signed 13-bit field replacement.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeAdvancedEndianAwareUnalignedSignedFieldRmwLittle` |
| Entry | `0x0000000000009200` |
| Function interval (end exclusive) | `[0x0000000000009200, 0x0000000000009213)` |
| Input size | 19 P-Code operations |
| Provider source records | 19 |
| Direct Low P-Code operations | 19 |
| Native SSA operations / Varnodes | 21 / 37 |
| CFG blocks | 1 |
| Input context | Direct generic 64-bit P-Code provider; Sleigh was bypassed |
| C output size | 340 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000009200`
- **Function interval (end exclusive):** `[0x0000000000009200, 0x0000000000009213)`
- **Provider context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000009200`

```text
registers:0x0000000000000080:8 = INT_ADD(registers:0x0000000000000010:8, const:0x0000000000000001:8)
```

#### Source address `0x0000000000009201`

```text
registers:0x0000000000000088:8 = INT_ADD(registers:0x0000000000000010:8, const:0x0000000000000003:8)
```

#### Source address `0x0000000000009202`

```text
registers:0x00000000000000c0:2 = LOAD<data>(registers:0x0000000000000080:8)
```

#### Source address `0x0000000000009203`

```text
registers:0x00000000000000c8:2 = LOAD<data>(registers:0x0000000000000088:8)
```

#### Source address `0x0000000000009204`

```text
registers:0x0000000000000090:4 = PIECE(registers:0x00000000000000c8:2, registers:0x00000000000000c0:2)
```

#### Source address `0x0000000000009205`

```text
registers:0x0000000000000098:4 = INT_RIGHT(registers:0x0000000000000090:4, const:0x0000000000000007:4)
```

#### Source address `0x0000000000009206`

```text
registers:0x0000000000000098:4 = INT_AND(registers:0x0000000000000098:4, const:0x0000000000001fff:4)
```

#### Source address `0x0000000000009207`

```text
registers:0x00000000000000a0:4 = INT_LEFT(registers:0x0000000000000098:4, const:0x0000000000000013:4)
```

#### Source address `0x0000000000009208`

```text
registers:0x00000000000000a0:4 = INT_SRIGHT(registers:0x00000000000000a0:4, const:0x0000000000000013:4)
```

#### Source address `0x0000000000009209`

```text
registers:0x00000000000000a8:4 = INT_AND(registers:0x0000000000000018:4, const:0x0000000000001fff:4)
```

#### Source address `0x000000000000920a`

```text
registers:0x00000000000000a8:4 = INT_LEFT(registers:0x00000000000000a8:4, const:0x0000000000000007:4)
```

#### Source address `0x000000000000920b`

```text
registers:0x00000000000000b0:4 = INT_AND(registers:0x0000000000000090:4, const:0x00000000fff0007f:4)
```

#### Source address `0x000000000000920c`

```text
registers:0x00000000000000b8:4 = INT_OR(registers:0x00000000000000b0:4, registers:0x00000000000000a8:4)
```

#### Source address `0x000000000000920d`

```text
registers:0x00000000000000c0:2 = SUBPIECE(registers:0x00000000000000b8:4, const:0x0000000000000000:4)
```

#### Source address `0x000000000000920e`

```text
registers:0x00000000000000c8:2 = SUBPIECE(registers:0x00000000000000b8:4, const:0x0000000000000002:4)
```

#### Source address `0x000000000000920f`

```text
STORE<data>(registers:0x0000000000000080:8, registers:0x00000000000000c0:2)
```

#### Source address `0x0000000000009210`

```text
STORE<data>(registers:0x0000000000000088:8, registers:0x00000000000000c8:2)
```

#### Source address `0x0000000000009211`

```text
registers:0x0000000000000000:4 = COPY(registers:0x00000000000000a0:4)
```

#### Source address `0x0000000000009212`

```text
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | int32 |
| Calling convention | generic_lowpcode_cc |
| Full prototype | int32 generic_lowpcode_cc (uint8_t * base @ registers:0x0000000000000010:8, int32 replacement @ registers:0x0000000000000018:4) → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| base | uint8_t * | `registers:0x0000000000000010:8` |
| replacement | int32 | `registers:0x0000000000000018:4` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| int32 | 4 bytes | signed integer | true | _no additional definition_ |
| uint8_t | 1 bytes | unsigned integer | false | _no additional definition_ |
| uint8_t * | 8 bytes | pointer | false | Element type: uint8_t |

## Low P-Code (direct provider input)

This is the canonical provider input before native high-level analysis.

```text
0
Basic Block 0 0x00009200-0x00009212
0x00009200:0:	V128(0x00009200:0) = A0(free) + #0x1
0x00009201:1:	V136(0x00009201:1) = A0(free) + #0x3
0x00009202:2:	V192:2(0x00009202:2) = *(data,V128(free))
0x00009203:3:	V200:2(0x00009203:3) = *(data,V136(free))
0x00009204:4:	V144:4(0x00009204:4) = CONCAT22(V200:2(free),V192:2(free))
0x00009205:5:	V152:4(0x00009205:5) = V144:4(free) >> #0x7:4
0x00009206:6:	V152:4(0x00009206:6) = V152:4(free) & #0x1fff:4
0x00009207:7:	V160:4(0x00009207:7) = V152:4(free) << #0x13:4
0x00009208:8:	V160:4(0x00009208:8) = V160:4(free) s>> #0x13:4
0x00009209:9:	V168:4(0x00009209:9) = A1:4(free) & #0x1fff:4
0x0000920a:a:	V168:4(0x0000920a:a) = V168:4(free) << #0x7:4
0x0000920b:b:	V176:4(0x0000920b:b) = V144:4(free) & #0xfff0007f:4
0x0000920c:c:	V184:4(0x0000920c:c) = V176:4(free) | V168:4(free)
0x0000920d:d:	V192:2(0x0000920d:d) = SUB42(V184:4(free),#0x0:4)
0x0000920e:e:	V200:2(0x0000920e:e) = SUB42(V184:4(free),#0x2:4)
0x0000920f:f:	*(data,V128(free)) = V192:2(free)
0x00009210:10:	*(data,V136(free)) = V200:2(free)
0x00009211:11:	RRET:4(0x00009211:11) = V160:4(free)
0x00009212:12:	return(#0x0)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000009200–0x0000000000009212 · 19 instructions&lt;br/&gt;LOW_PCODE RETURN"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000009200–0x0000000000009212` | 19 | `LOW_PCODE RETURN` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  Basic Block 0 0x00009200-0x00009212
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000009200"]
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `program` | `0x0000000000009200` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| _none_ |  |  |  |  |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_0["v0 · registers:0x0000000000000080 · 8 bytes"]
  vn_2["v2 · const:0x0000000000000001 · 8 bytes"]
  vn_3["v3 · registers:0x0000000000000088 · 8 bytes"]
  vn_5["v5 · const:0x0000000000000003 · 8 bytes"]
  vn_15["v15 · registers:0x0000000000000098 · 4 bytes"]
  vn_17["v17 · const:0x0000000000000007 · 4 bytes"]
  vn_21["v21 · registers:0x00000000000000a0 · 4 bytes"]
  vn_23["v23 · const:0x0000000000000013 · 4 bytes"]
  vn_24["v24 · registers:0x00000000000000a0 · 4 bytes"]
  vn_26["v26 · const:0x0000000000000013 · 4 bytes"]
  vn_27["v27 · registers:0x00000000000000a8 · 4 bytes"]
  vn_29["v29 · const:0x0000000000001fff · 4 bytes"]
  vn_30["v30 · registers:0x00000000000000a8 · 4 bytes"]
  vn_32["v32 · const:0x0000000000000007 · 4 bytes"]
  vn_33["v33 · registers:0x00000000000000b0 · 4 bytes"]
  vn_35["v35 · const:0x00000000fff0007f · 4 bytes"]
  vn_36["v36 · registers:0x00000000000000b8 · 4 bytes · uVar1"]
  vn_39["v39 · registers:0x00000000000000c0 · 2 bytes"]
  vn_41["v41 · const:0x0000000000000000 · 4 bytes"]
  vn_42["v42 · registers:0x00000000000000c8 · 2 bytes"]
  vn_45["v45 · const:native_object_1 · 8 bytes"]
  vn_48["v48 · const:native_object_1 · 8 bytes"]
  vn_51["v51 · registers:0x0000000000000000 · 4 bytes"]
  vn_53["v53 · const:0x0000000000000000 · 8 bytes"]
  vn_55["v55 · registers:0x0000000000000010 · 8 bytes · base"]
  vn_56["v56 · registers:0x0000000000000018 · 4 bytes · replacement"]
  vn_59["v59 · unique:0x0000000010000000 · 4 bytes · uVar2"]
  vn_60["v60 · const:native_object_1 · 8 bytes"]
  vn_61["v61 · const:0x0000000000000001 · 8 bytes"]
  vn_62["v62 · const:0x0000000000000001 · 8 bytes"]
  vn_63["v63 · unique:0x0000000010000004 · 4 bytes"]
  vn_64["v64 · const:0x0000000000000010 · 4 bytes"]
  vn_65["v65 · const:0x0000000000000000 · 4 bytes"]
  vn_66["v66 · unique:0x0000000010000008 · 8 bytes"]
  vn_67["v67 · unique:0x0000000010000010 · 4 bytes"]
  vn_68["v68 · unique:0x0000000010000014 · 8 bytes"]
  vn_69["v69 · unique:0x000000001000001c · 8 bytes"]
  op_0{"op 0 · + · 0x0000000000009200"}
  vn_55 -->|in 0| op_0
  vn_2 -->|in 1| op_0
  vn_61 -->|in 2| op_0
  op_0 -->|out| vn_0
  op_1{"op 1 · + · 0x0000000000009201"}
  vn_55 -->|in 0| op_1
  vn_5 -->|in 1| op_1
  vn_62 -->|in 2| op_1
  op_1 -->|out| vn_3
  op_5{"op 5 · &gt;&gt; · 0x0000000000009205"}
  vn_59 -->|in 0| op_5
  vn_17 -->|in 1| op_5
  op_5 -->|out| vn_15
  op_7{"op 7 · &lt;&lt; · 0x0000000000009207"}
  vn_15 -->|in 0| op_7
  vn_23 -->|in 1| op_7
  op_7 -->|out| vn_21
  op_8{"op 8 · &gt;&gt; · 0x0000000000009208"}
  vn_67 -->|in 0| op_8
  vn_26 -->|in 1| op_8
  op_8 -->|out| vn_24
  op_9{"op 9 · &amp; · 0x0000000000009209"}
  vn_56 -->|in 0| op_9
  vn_29 -->|in 1| op_9
  op_9 -->|out| vn_27
  op_10{"op 10 · &lt;&lt; · 0x000000000000920a"}
  vn_27 -->|in 0| op_10
  vn_32 -->|in 1| op_10
  op_10 -->|out| vn_30
  op_11{"op 11 · &amp; · 0x000000000000920b"}
  vn_59 -->|in 0| op_11
  vn_35 -->|in 1| op_11
  op_11 -->|out| vn_33
  op_12{"op 12 · | · 0x000000000000920c"}
  vn_33 -->|in 0| op_12
  vn_30 -->|in 1| op_12
  op_12 -->|out| vn_36
  op_13{"op 13 · SUB · 0x000000000000920d"}
  vn_36 -->|in 0| op_13
  vn_41 -->|in 1| op_13
  op_13 -->|out| vn_39
  op_14{"op 14 · SUB · 0x000000000000920e"}
  vn_63 -->|in 0| op_14
  vn_65 -->|in 1| op_14
  op_14 -->|out| vn_42
  op_15{"op 15 · store · 0x000000000000920f"}
  vn_45 -->|in 0| op_15
  vn_68 -->|in 1| op_15
  vn_39 -->|in 2| op_15
  op_16{"op 16 · store · 0x0000000000009210"}
  vn_48 -->|in 0| op_16
  vn_69 -->|in 1| op_16
  vn_42 -->|in 2| op_16
  op_17{"op 17 · copy · 0x0000000000009211"}
  vn_24 -->|in 0| op_17
  op_17 -->|out| vn_51
  op_18{"op 18 · return · 0x0000000000009212"}
  vn_53 -->|in 0| op_18
  vn_51 -->|in 1| op_18
  op_19{"op 19 · load · 0x0000000000009203"}
  vn_60 -->|in 0| op_19
  vn_66 -->|in 1| op_19
  op_19 -->|out| vn_59
  op_20{"op 20 · &gt;&gt; · 0x000000000000920e"}
  vn_36 -->|in 0| op_20
  vn_64 -->|in 1| op_20
  op_20 -->|out| vn_63
  op_21{"op 21 · (cast) · 0x0000000000009203"}
  vn_0 -->|in 0| op_21
  op_21 -->|out| vn_66
  op_22{"op 22 · (cast) · 0x0000000000009208"}
  vn_21 -->|in 0| op_22
  op_22 -->|out| vn_67
  op_23{"op 23 · (cast) · 0x000000000000920f"}
  vn_0 -->|in 0| op_23
  op_23 -->|out| vn_68
  op_24{"op 24 · (cast) · 0x0000000000009210"}
  vn_3 -->|in 0| op_24
  op_24 -->|out| vn_69
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_2 varnode
  class vn_3 varnode
  class vn_5 varnode
  class vn_15 varnode
  class vn_17 varnode
  class vn_21 varnode
  class vn_23 varnode
  class vn_24 varnode
  class vn_26 varnode
  class vn_27 varnode
  class vn_29 varnode
  class vn_30 varnode
  class vn_32 varnode
  class vn_33 varnode
  class vn_35 varnode
  class vn_36 varnode
  class vn_39 varnode
  class vn_41 varnode
  class vn_42 varnode
  class vn_45 varnode
  class vn_48 varnode
  class vn_51 varnode
  class vn_53 varnode
  class vn_55 varnode
  class vn_56 varnode
  class vn_59 varnode
  class vn_60 varnode
  class vn_61 varnode
  class vn_62 varnode
  class vn_63 varnode
  class vn_64 varnode
  class vn_65 varnode
  class vn_66 varnode
  class vn_67 varnode
  class vn_68 varnode
  class vn_69 varnode
  class op_0 operation
  class op_1 operation
  class op_5 operation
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
```

- **Operations:** 21
- **Varnodes:** 37

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 0 | `0x0000000000009200` | `+` | 0 | v55, v2, v61 | v0 |
| 1 | `0x0000000000009201` | `+` | 0 | v55, v5, v62 | v3 |
| 5 | `0x0000000000009205` | `>>` | 0 | v59, v17 | v15 |
| 7 | `0x0000000000009207` | `<<` | 0 | v15, v23 | v21 |
| 8 | `0x0000000000009208` | `>>` | 0 | v67, v26 | v24 |
| 9 | `0x0000000000009209` | `&` | 0 | v56, v29 | v27 |
| 10 | `0x000000000000920a` | `<<` | 0 | v27, v32 | v30 |
| 11 | `0x000000000000920b` | `&` | 0 | v59, v35 | v33 |
| 12 | `0x000000000000920c` | `\|` | 0 | v33, v30 | v36 |
| 13 | `0x000000000000920d` | `SUB` | 0 | v36, v41 | v39 |
| 14 | `0x000000000000920e` | `SUB` | 0 | v63, v65 | v42 |
| 15 | `0x000000000000920f` | `store` | 0 | v45, v68, v39 | _none_ |
| 16 | `0x0000000000009210` | `store` | 0 | v48, v69, v42 | _none_ |
| 17 | `0x0000000000009211` | `copy` | 0 | v24 | v51 |
| 18 | `0x0000000000009212` | `return` | 0 | v53, v51 | _none_ |
| 19 | `0x0000000000009203` | `load` | 0 | v60, v66 | v59 |
| 20 | `0x000000000000920e` | `>>` | 0 | v36, v64 | v63 |
| 21 | `0x0000000000009203` | `(cast)` | 0 | v0 | v66 |
| 22 | `0x0000000000009208` | `(cast)` | 0 | v21 | v67 |
| 23 | `0x000000000000920f` | `(cast)` | 0 | v0 | v68 |
| 24 | `0x0000000000009210` | `(cast)` | 0 | v3 | v69 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v0 | `registers:0x0000000000000080` | 8 bytes | _temporary / unnamed_ | 0 |
| v2 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v3 | `registers:0x0000000000000088` | 8 bytes | _temporary / unnamed_ | 1 |
| v5 | `const:0x0000000000000003` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v15 | `registers:0x0000000000000098` | 4 bytes | _temporary / unnamed_ | 5 |
| v17 | `const:0x0000000000000007` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v21 | `registers:0x00000000000000a0` | 4 bytes | _temporary / unnamed_ | 7 |
| v23 | `const:0x0000000000000013` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v24 | `registers:0x00000000000000a0` | 4 bytes | _temporary / unnamed_ | 8 |
| v26 | `const:0x0000000000000013` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v27 | `registers:0x00000000000000a8` | 4 bytes | _temporary / unnamed_ | 9 |
| v29 | `const:0x0000000000001fff` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v30 | `registers:0x00000000000000a8` | 4 bytes | _temporary / unnamed_ | 10 |
| v32 | `const:0x0000000000000007` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v33 | `registers:0x00000000000000b0` | 4 bytes | _temporary / unnamed_ | 11 |
| v35 | `const:0x00000000fff0007f` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v36 | `registers:0x00000000000000b8` | 4 bytes | uVar1 | 12 |
| v39 | `registers:0x00000000000000c0` | 2 bytes | _temporary / unnamed_ | 13 |
| v41 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v42 | `registers:0x00000000000000c8` | 2 bytes | _temporary / unnamed_ | 14 |
| v45 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v48 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v51 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 17 |
| v53 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v55 | `registers:0x0000000000000010` | 8 bytes | base | _input / undefined_ |
| v56 | `registers:0x0000000000000018` | 4 bytes | replacement | _input / undefined_ |
| v59 | `unique:0x0000000010000000` | 4 bytes | uVar2 | 19 |
| v60 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v61 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v62 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v63 | `unique:0x0000000010000004` | 4 bytes | _temporary / unnamed_ | 20 |
| v64 | `const:0x0000000000000010` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v65 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v66 | `unique:0x0000000010000008` | 8 bytes | _temporary / unnamed_ | 21 |
| v67 | `unique:0x0000000010000010` | 4 bytes | _temporary / unnamed_ | 22 |
| v68 | `unique:0x0000000010000014` | 8 bytes | _temporary / unnamed_ | 23 |
| v69 | `unique:0x000000001000001c` | 8 bytes | _temporary / unnamed_ | 24 |

#### Native High P-Code listing

```text
int2 * = u0x10000014(0x0000920f:17) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x44)
int2 * = u0x1000001c(0x00009210:18) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x45)
int2 = V192:2(0x0000920d:d) implied (consumed=0xffff) (internal=<native-object-address>) (create=0x27)
int2 = V200:2(0x0000920e:e) implied (consumed=0xffff) (internal=<native-object-address>) (create=0x2a)
int32 = A1:4(i) mapped tlock nlock (consumed=0x1fff) (internal=<native-object-address>) (create=0x38)
int4 = #0x13:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x17)
int4 = #0x13:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1a)
int4 = #0x7:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x11)
int4 = #0x7:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x20)
int4 = RRET:4(0x00009211:11) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x33)
int4 = V160:4(0x00009208:8) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x18)
int4 = u0x10000010:4(0x00009208:16) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x43)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3d)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3e)
int8 = #0x3 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5)
uint4 * = u0x10000008(0x00009203:15) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x42)
uint4 = #0x1fff:4 (consumed=0x1ffffff) (internal=<native-object-address>) (create=0x1d)
uint4 = #0xfff0007f:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x23)
uint4 = V152:4(0x00009205:5) implied (consumed=0x1fff) (internal=<native-object-address>) (create=0xf)
uint4 = V160:4(0x00009207:7) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x15)
uint4 = V168:4(0x00009209:9) implied (consumed=0x1ffffff) (internal=<native-object-address>) (create=0x1b)
uint4 = V168:4(0x0000920a:a) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1e)
uint4 = V176:4(0x0000920b:b) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x21)
uint4 = V184:4(0x0000920c:c) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x24)
uint4 = u0x10000000:4(0x00009203:13) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3b)
uint4 = u0x10000004:4(0x0000920e:14) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3f)
uint8_t * = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x37)
uint8_t * = V128(0x00009200:0) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x0)
uint8_t * = V136(0x00009201:1) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x29)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x41)
xunknown4 = #0x10:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x40)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x35)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2d)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x30)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3c)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

int32 generic_lowpcode_cc replace_signed13(uint8_t * base,int32 replacement)

{
  uint4 uVar1;
  uint4 uVar2;

  uVar2 = *(uint4 *)(base + 1);
  uVar1 = uVar2 & 0xfff0007f | (replacement & 0x1fffU) << 7;
  *(int2 *)(base + 1) = (int2)uVar1;
  *(int2 *)(base + 3) = (int2)(uVar1 >> 0x10);
  return (int4)((uVar2 >> 7) << 0x13) >> 0x13;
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
int2 * = u0x10000014(0x0000920f:17) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x44)
int2 * = u0x1000001c(0x00009210:18) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x45)
int2 = V192:2(0x0000920d:d) implied (consumed=0xffff) (internal=<native-object-address>) (create=0x27)
int2 = V200:2(0x0000920e:e) implied (consumed=0xffff) (internal=<native-object-address>) (create=0x2a)
int32 = A1:4(i) mapped tlock nlock (consumed=0x1fff) (internal=<native-object-address>) (create=0x38)
int4 = #0x13:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x17)
int4 = #0x13:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1a)
int4 = #0x7:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x11)
int4 = #0x7:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x20)
int4 = RRET:4(0x00009211:11) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x33)
int4 = V160:4(0x00009208:8) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x18)
int4 = u0x10000010:4(0x00009208:16) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x43)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3d)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3e)
int8 = #0x3 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5)
uint4 * = u0x10000008(0x00009203:15) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x42)
uint4 = #0x1fff:4 (consumed=0x1ffffff) (internal=<native-object-address>) (create=0x1d)
uint4 = #0xfff0007f:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x23)
uint4 = V152:4(0x00009205:5) implied (consumed=0x1fff) (internal=<native-object-address>) (create=0xf)
uint4 = V160:4(0x00009207:7) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x15)
uint4 = V168:4(0x00009209:9) implied (consumed=0x1ffffff) (internal=<native-object-address>) (create=0x1b)
uint4 = V168:4(0x0000920a:a) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1e)
uint4 = V176:4(0x0000920b:b) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x21)
uint4 = V184:4(0x0000920c:c) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x24)
uint4 = u0x10000000:4(0x00009203:13) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3b)
uint4 = u0x10000004:4(0x0000920e:14) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3f)
uint8_t * = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x37)
uint8_t * = V128(0x00009200:0) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x0)
uint8_t * = V136(0x00009201:1) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x29)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x41)
xunknown4 = #0x10:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x40)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x35)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2d)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x30)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3c)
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

