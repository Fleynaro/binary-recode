# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeAdvancedEscapedStackObjectPartialWriteAcrossOpaqueCall`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeAdvancedEscapedStackObjectPartialWriteAcrossOpaqueCall

> An interior stack pointer escapes through a call that invalidates overlapping bytes.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeAdvancedEscapedStackObjectPartialWriteAcrossOpaqueCall` |
| Entry | `0x0000000000009400` |
| Function interval (end exclusive) | `[0x0000000000009400, 0x0000000000009417)` |
| Input size | 23 P-Code operations |
| Provider source records | 23 |
| Direct Low P-Code operations | 23 |
| Native SSA operations / Varnodes | 22 / 40 |
| CFG blocks | 1 |
| Input context | Direct generic 64-bit P-Code provider; Sleigh was bypassed |
| C output size | 394 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000009400`
- **Function interval (end exclusive):** `[0x0000000000009400, 0x0000000000009417)`
- **Provider context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000009400`

```text
registers:0x0000000000000008:8 = INT_SUB(registers:0x0000000000000008:8, const:0x0000000000000020:8)
```

#### Source address `0x0000000000009401`

```text
registers:0x0000000000000088:8 = COPY(registers:0x0000000000000008:8)
```

#### Source address `0x0000000000009402`

```text
STORE<data>(registers:0x0000000000000088:8, registers:0x0000000000000018:8)
```

#### Source address `0x0000000000009403`

```text
registers:0x0000000000000080:8 = INT_ADD(registers:0x0000000000000088:8, const:0x0000000000000008:8)
```

#### Source address `0x0000000000009404`

```text
STORE<data>(registers:0x0000000000000080:8, registers:0x0000000000000020:8)
```

#### Source address `0x0000000000009405`

```text
registers:0x0000000000000080:8 = INT_ADD(registers:0x0000000000000088:8, const:0x0000000000000010:8)
```

#### Source address `0x0000000000009406`

```text
STORE<data>(registers:0x0000000000000080:8, registers:0x0000000000000018:8)
```

#### Source address `0x0000000000009407`

```text
registers:0x00000000000000b0:8 = INT_ADD(registers:0x0000000000000088:8, const:0x0000000000000003:8)
```

#### Source address `0x0000000000009408`

```text
registers:0x0000000000000010:8 = COPY(registers:0x00000000000000b0:8)
```

#### Source address `0x0000000000009409`

```text
registers:0x00000000000000b8:4 = COPY(registers:0x0000000000000028:4)
```

#### Source address `0x000000000000940a`

```text
registers:0x0000000000000018:4 = COPY(registers:0x00000000000000b8:4)
```

#### Source address `0x000000000000940b`

```text
CALL(program:0x000000000000a400:8)
```

#### Source address `0x000000000000940c`

```text
registers:0x0000000000000088:8 = COPY(registers:0x0000000000000008:8)
```

#### Source address `0x000000000000940d`

```text
registers:0x0000000000000090:8 = LOAD<data>(registers:0x0000000000000088:8)
```

#### Source address `0x000000000000940e`

```text
registers:0x0000000000000080:8 = INT_ADD(registers:0x0000000000000088:8, const:0x0000000000000008:8)
```

#### Source address `0x000000000000940f`

```text
registers:0x0000000000000098:8 = LOAD<data>(registers:0x0000000000000080:8)
```

#### Source address `0x0000000000009410`

```text
registers:0x0000000000000080:8 = INT_ADD(registers:0x0000000000000088:8, const:0x0000000000000010:8)
```

#### Source address `0x0000000000009411`

```text
registers:0x00000000000000a0:8 = LOAD<data>(registers:0x0000000000000080:8)
```

#### Source address `0x0000000000009412`

```text
registers:0x00000000000000a8:8 = INT_XOR(registers:0x0000000000000090:8, registers:0x00000000000000a0:8)
```

#### Source address `0x0000000000009413`

```text
registers:0x00000000000000a8:8 = INT_XOR(registers:0x00000000000000a8:8, registers:0x0000000000000098:8)
```

#### Source address `0x0000000000009414`

```text
registers:0x0000000000000008:8 = INT_ADD(registers:0x0000000000000008:8, const:0x0000000000000020:8)
```

#### Source address `0x0000000000009415`

```text
registers:0x0000000000000000:8 = COPY(registers:0x00000000000000a8:8)
```

#### Source address `0x0000000000009416`

```text
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint64_t |
| Calling convention | generic_lowpcode_cc |
| Full prototype | uint64_t generic_lowpcode_cc (uint64_t low @ registers:0x0000000000000018:8, uint64_t high @ registers:0x0000000000000020:8, uint32 mode @ registers:0x0000000000000028:4) → registers:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| low | uint64_t | `registers:0x0000000000000018:8` |
| high | uint64_t | `registers:0x0000000000000020:8` |
| mode | uint32 | `registers:0x0000000000000028:4` |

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

## Low P-Code (direct provider input)

This is the canonical provider input before native high-level analysis.

```text
0
Basic Block 0 0x00009400-0x00009416
0x00009400:0:	SP(0x00009400:0) = SP(free) - #0x20
0x00009401:1:	V136(0x00009401:1) = SP(free)
0x00009402:2:	*(data,V136(free)) = A1(free)
0x00009403:3:	V128(0x00009403:3) = V136(free) + #0x8
0x00009404:4:	*(data,V128(free)) = A2(free)
0x00009405:5:	V128(0x00009405:5) = V136(free) + #0x10
0x00009406:6:	*(data,V128(free)) = A1(free)
0x00009407:7:	V176(0x00009407:7) = V136(free) + #0x3
0x00009408:8:	A0(0x00009408:8) = V176(free)
0x00009409:9:	V184:4(0x00009409:9) = A3:4(free)
0x0000940a:a:	A1:4(0x0000940a:a) = V184:4(free)
0x0000940b:b:	call fmutate_escaped_bytes(free)
0x0000940c:c:	V136(0x0000940c:c) = SP(free)
0x0000940d:d:	V144(0x0000940d:d) = *(data,V136(free))
0x0000940e:e:	V128(0x0000940e:e) = V136(free) + #0x8
0x0000940f:f:	V152(0x0000940f:f) = *(data,V128(free))
0x00009410:10:	V128(0x00009410:10) = V136(free) + #0x10
0x00009411:11:	V160(0x00009411:11) = *(data,V128(free))
0x00009412:12:	V168(0x00009412:12) = V144(free) ^ V160(free)
0x00009413:13:	V168(0x00009413:13) = V168(free) ^ V152(free)
0x00009414:14:	SP(0x00009414:14) = SP(free) + #0x20
0x00009415:15:	RRET(0x00009415:15) = V168(free)
0x00009416:16:	return(#0x0)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000009400–0x0000000000009416 · 23 instructions&lt;br/&gt;LOW_PCODE RETURN"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000009400–0x0000000000009416` | 23 | `LOW_PCODE RETURN` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  Basic Block 0 0x00009400-0x00009416
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000009400"]
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `program` | `0x0000000000009400` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| _none_ |  |  |  |  |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_0["v0 · registers:0x0000000000000008 · 8 bytes · puVar1"]
  vn_20["v20 · registers:0x00000000000000b0 · 8 bytes"]
  vn_30["v30 · fspec:native_object_1 · 8 bytes"]
  vn_33["v33 · registers:0x0000000000000090 · 8 bytes"]
  vn_34["v34 · const:native_object_2 · 8 bytes"]
  vn_36["v36 · registers:0x0000000000000080 · 8 bytes"]
  vn_39["v39 · registers:0x0000000000000098 · 8 bytes"]
  vn_40["v40 · const:native_object_2 · 8 bytes"]
  vn_42["v42 · registers:0x0000000000000080 · 8 bytes"]
  vn_45["v45 · registers:0x00000000000000a0 · 8 bytes"]
  vn_46["v46 · const:native_object_2 · 8 bytes"]
  vn_48["v48 · registers:0x00000000000000a8 · 8 bytes"]
  vn_51["v51 · registers:0x00000000000000a8 · 8 bytes"]
  vn_57["v57 · registers:0x0000000000000000 · 8 bytes"]
  vn_59["v59 · const:0x0000000000000000 · 8 bytes"]
  vn_61["v61 · registers:0x0000000000000018 · 8 bytes · low"]
  vn_62["v62 · registers:0x0000000000000020 · 8 bytes · high"]
  vn_63["v63 · registers:0x0000000000000028 · 4 bytes · mode"]
  vn_70["v70 · registers:0x0000000000000008 · 8 bytes · puVar1"]
  vn_71["v71 · iop:native_object_3 · 8 bytes"]
  vn_121["v121 · registers:0x0000000000000008 · 8 bytes · in_SP"]
  vn_140["v140 · stack:0xffffffffffffffe0 · 8 bytes · xStack_20"]
  vn_141["v141 · iop:native_object_3 · 8 bytes"]
  vn_143["v143 · stack:0xffffffffffffffe8 · 8 bytes · uStack_18"]
  vn_144["v144 · iop:native_object_3 · 8 bytes"]
  vn_146["v146 · stack:0xfffffffffffffff0 · 8 bytes · uStack_10"]
  vn_147["v147 · iop:native_object_3 · 8 bytes"]
  vn_148["v148 · const:0xffffffffffffffe0 · 8 bytes"]
  vn_150["v150 · const:0x0000000000000003 · 8 bytes"]
  vn_151["v151 · const:0xffffffffffffffe0 · 8 bytes"]
  vn_152["v152 · unique:0x0000000010000020 · 8 bytes"]
  vn_154["v154 · const:0x0000000000000001 · 8 bytes"]
  vn_155["v155 · const:0x0000000000000008 · 8 bytes"]
  vn_157["v157 · const:0x0000000000000002 · 8 bytes"]
  vn_158["v158 · const:0x0000000000000008 · 8 bytes"]
  vn_160["v160 · unique:0x0000000010000040 · 8 bytes · xStack_20"]
  vn_161["v161 · unique:0x0000000010000048 · 8 bytes · uStack_18"]
  vn_162["v162 · unique:0x0000000010000050 · 8 bytes · uStack_10"]
  vn_163["v163 · unique:0x0000000010000058 · 8 bytes"]
  vn_164["v164 · unique:0x0000000010000060 · 8 bytes"]
  op_11{"op 11 · call · 0x000000000000940b"}
  vn_30 -->|in 0| op_11
  vn_20 -->|in 1| op_11
  vn_63 -->|in 2| op_11
  op_13{"op 13 · load · 0x000000000000940d"}
  vn_34 -->|in 0| op_13
  vn_70 -->|in 1| op_13
  op_13 -->|out| vn_33
  op_15{"op 15 · load · 0x000000000000940f"}
  vn_40 -->|in 0| op_15
  vn_36 -->|in 1| op_15
  op_15 -->|out| vn_39
  op_17{"op 17 · load · 0x0000000000009411"}
  vn_46 -->|in 0| op_17
  vn_42 -->|in 1| op_17
  op_17 -->|out| vn_45
  op_18{"op 18 · ^ · 0x0000000000009412"}
  vn_33 -->|in 0| op_18
  vn_45 -->|in 1| op_18
  op_18 -->|out| vn_48
  op_19{"op 19 · ^ · 0x0000000000009413"}
  vn_48 -->|in 0| op_19
  vn_39 -->|in 1| op_19
  op_19 -->|out| vn_51
  op_21{"op 21 · copy · 0x0000000000009415"}
  vn_51 -->|in 0| op_21
  op_21 -->|out| vn_57
  op_22{"op 22 · return · 0x0000000000009416"}
  vn_59 -->|in 0| op_22
  vn_57 -->|in 1| op_22
  op_24{"op 24 · [] · 0x000000000000940b"}
  vn_0 -->|in 0| op_24
  vn_71 -->|in 1| op_24
  op_24 -->|out| vn_70
  op_43{"op 43 · [] · 0x000000000000940b"}
  vn_160 -->|in 0| op_43
  vn_141 -->|in 1| op_43
  op_43 -->|out| vn_140
  op_44{"op 44 · [] · 0x000000000000940b"}
  vn_161 -->|in 0| op_44
  vn_144 -->|in 1| op_44
  op_44 -->|out| vn_143
  op_45{"op 45 · [] · 0x000000000000940b"}
  vn_162 -->|in 0| op_45
  vn_147 -->|in 1| op_45
  op_45 -->|out| vn_146
  op_46{"op 46 · -&gt; · 0x0000000000009400"}
  vn_121 -->|in 0| op_46
  vn_148 -->|in 1| op_46
  op_46 -->|out| vn_0
  op_47{"op 47 · -&gt; · 0x0000000000009407"}
  vn_121 -->|in 0| op_47
  vn_151 -->|in 1| op_47
  op_47 -->|out| vn_152
  op_48{"op 48 · + · 0x0000000000009407"}
  vn_163 -->|in 0| op_48
  vn_150 -->|in 1| op_48
  op_48 -->|out| vn_164
  op_49{"op 49 · + · 0x000000000000940e"}
  vn_70 -->|in 0| op_49
  vn_154 -->|in 1| op_49
  vn_155 -->|in 2| op_49
  op_49 -->|out| vn_36
  op_50{"op 50 · + · 0x0000000000009410"}
  vn_70 -->|in 0| op_50
  vn_157 -->|in 1| op_50
  vn_158 -->|in 2| op_50
  op_50 -->|out| vn_42
  op_51{"op 51 · copy · 0x000000000000940b"}
  vn_61 -->|in 0| op_51
  op_51 -->|out| vn_160
  op_52{"op 52 · copy · 0x000000000000940b"}
  vn_62 -->|in 0| op_52
  op_52 -->|out| vn_161
  op_53{"op 53 · copy · 0x000000000000940b"}
  vn_61 -->|in 0| op_53
  op_53 -->|out| vn_162
  op_54{"op 54 · (cast) · 0x0000000000009407"}
  vn_152 -->|in 0| op_54
  op_54 -->|out| vn_163
  op_55{"op 55 · (cast) · 0x0000000000009407"}
  vn_164 -->|in 0| op_55
  op_55 -->|out| vn_20
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_20 varnode
  class vn_30 varnode
  class vn_33 varnode
  class vn_34 varnode
  class vn_36 varnode
  class vn_39 varnode
  class vn_40 varnode
  class vn_42 varnode
  class vn_45 varnode
  class vn_46 varnode
  class vn_48 varnode
  class vn_51 varnode
  class vn_57 varnode
  class vn_59 varnode
  class vn_61 varnode
  class vn_62 varnode
  class vn_63 varnode
  class vn_70 varnode
  class vn_71 varnode
  class vn_121 varnode
  class vn_140 varnode
  class vn_141 varnode
  class vn_143 varnode
  class vn_144 varnode
  class vn_146 varnode
  class vn_147 varnode
  class vn_148 varnode
  class vn_150 varnode
  class vn_151 varnode
  class vn_152 varnode
  class vn_154 varnode
  class vn_155 varnode
  class vn_157 varnode
  class vn_158 varnode
  class vn_160 varnode
  class vn_161 varnode
  class vn_162 varnode
  class vn_163 varnode
  class vn_164 varnode
  class op_11 operation
  class op_13 operation
  class op_15 operation
  class op_17 operation
  class op_18 operation
  class op_19 operation
  class op_21 operation
  class op_22 operation
  class op_24 operation
  class op_43 operation
  class op_44 operation
  class op_45 operation
  class op_46 operation
  class op_47 operation
  class op_48 operation
  class op_49 operation
  class op_50 operation
  class op_51 operation
  class op_52 operation
  class op_53 operation
  class op_54 operation
  class op_55 operation
```

- **Operations:** 22
- **Varnodes:** 40

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 11 | `0x000000000000940b` | `call` | 0 | v30, v20, v63 | _none_ |
| 13 | `0x000000000000940d` | `load` | 0 | v34, v70 | v33 |
| 15 | `0x000000000000940f` | `load` | 0 | v40, v36 | v39 |
| 17 | `0x0000000000009411` | `load` | 0 | v46, v42 | v45 |
| 18 | `0x0000000000009412` | `^` | 0 | v33, v45 | v48 |
| 19 | `0x0000000000009413` | `^` | 0 | v48, v39 | v51 |
| 21 | `0x0000000000009415` | `copy` | 0 | v51 | v57 |
| 22 | `0x0000000000009416` | `return` | 0 | v59, v57 | _none_ |
| 24 | `0x000000000000940b` | `[]` | 0 | v0, v71 | v70 |
| 43 | `0x000000000000940b` | `[]` | 0 | v160, v141 | v140 |
| 44 | `0x000000000000940b` | `[]` | 0 | v161, v144 | v143 |
| 45 | `0x000000000000940b` | `[]` | 0 | v162, v147 | v146 |
| 46 | `0x0000000000009400` | `->` | 0 | v121, v148 | v0 |
| 47 | `0x0000000000009407` | `->` | 0 | v121, v151 | v152 |
| 48 | `0x0000000000009407` | `+` | 0 | v163, v150 | v164 |
| 49 | `0x000000000000940e` | `+` | 0 | v70, v154, v155 | v36 |
| 50 | `0x0000000000009410` | `+` | 0 | v70, v157, v158 | v42 |
| 51 | `0x000000000000940b` | `copy` | 0 | v61 | v160 |
| 52 | `0x000000000000940b` | `copy` | 0 | v62 | v161 |
| 53 | `0x000000000000940b` | `copy` | 0 | v61 | v162 |
| 54 | `0x0000000000009407` | `(cast)` | 0 | v152 | v163 |
| 55 | `0x0000000000009407` | `(cast)` | 0 | v164 | v20 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v0 | `registers:0x0000000000000008` | 8 bytes | puVar1 | 46 |
| v20 | `registers:0x00000000000000b0` | 8 bytes | _temporary / unnamed_ | 55 |
| v30 | `fspec:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v33 | `registers:0x0000000000000090` | 8 bytes | _temporary / unnamed_ | 13 |
| v34 | `const:native_object_2` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v36 | `registers:0x0000000000000080` | 8 bytes | _temporary / unnamed_ | 49 |
| v39 | `registers:0x0000000000000098` | 8 bytes | _temporary / unnamed_ | 15 |
| v40 | `const:native_object_2` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v42 | `registers:0x0000000000000080` | 8 bytes | _temporary / unnamed_ | 50 |
| v45 | `registers:0x00000000000000a0` | 8 bytes | _temporary / unnamed_ | 17 |
| v46 | `const:native_object_2` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v48 | `registers:0x00000000000000a8` | 8 bytes | _temporary / unnamed_ | 18 |
| v51 | `registers:0x00000000000000a8` | 8 bytes | _temporary / unnamed_ | 19 |
| v57 | `registers:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | 21 |
| v59 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v61 | `registers:0x0000000000000018` | 8 bytes | low | _input / undefined_ |
| v62 | `registers:0x0000000000000020` | 8 bytes | high | _input / undefined_ |
| v63 | `registers:0x0000000000000028` | 4 bytes | mode | _input / undefined_ |
| v70 | `registers:0x0000000000000008` | 8 bytes | puVar1 | 24 |
| v71 | `iop:native_object_3` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v121 | `registers:0x0000000000000008` | 8 bytes | in_SP | _input / undefined_ |
| v140 | `stack:0xffffffffffffffe0` | 8 bytes | xStack_20 | 43 |
| v141 | `iop:native_object_3` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v143 | `stack:0xffffffffffffffe8` | 8 bytes | uStack_18 | 44 |
| v144 | `iop:native_object_3` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v146 | `stack:0xfffffffffffffff0` | 8 bytes | uStack_10 | 45 |
| v147 | `iop:native_object_3` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v148 | `const:0xffffffffffffffe0` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v150 | `const:0x0000000000000003` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v151 | `const:0xffffffffffffffe0` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v152 | `unique:0x0000000010000020` | 8 bytes | _temporary / unnamed_ | 47 |
| v154 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v155 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v157 | `const:0x0000000000000002` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v158 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v160 | `unique:0x0000000010000040` | 8 bytes | xStack_20 | 51 |
| v161 | `unique:0x0000000010000048` | 8 bytes | uStack_18 | 52 |
| v162 | `unique:0x0000000010000050` | 8 bytes | uStack_10 | 53 |
| v163 | `unique:0x0000000010000058` | 8 bytes | _temporary / unnamed_ | 54 |
| v164 | `unique:0x0000000010000060` | 8 bytes | _temporary / unnamed_ | 48 |

#### Native High P-Code listing

```text
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9a)
int8 = #0x2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9d)
int8 = #0x3 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x96)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9b)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9e)
int8 = #0xffffffffffffffe0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x94)
int8 = #0xffffffffffffffe0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x97)
int8 = u0x10000058(0x00009407:36) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa3)
int8 = u0x10000060(0x00009407:30) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa4)
uint32 = A3:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3f)
uint64_t = A1(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3d)
uint64_t = A2(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3e)
uint64_t = s0xffffffffffffffe0(0x0000940b:2b) tied mapped addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8c)
uint64_t = s0xffffffffffffffe8(0x0000940b:2c) tied mapped addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8f)
uint64_t = s0xfffffffffffffff0(0x0000940b:2d) tied mapped addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x92)
uint64_t = u0x10000040(0x0000940b:33) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa0)
uint64_t = u0x10000048(0x0000940b:34) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa1)
uint64_t = u0x10000050(0x0000940b:35) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa2)
uint8 * = SP(0x0000940b:18) mapped base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x46)
uint8 * = V128(0x0000940e:31) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x24)
uint8 * = V128(0x00009410:32) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a)
uint8 = RRET(0x00009415:15) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x39)
uint8 = V144(0x0000940d:d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x21)
uint8 = V152(0x0000940f:f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x27)
uint8 = V160(0x00009411:11) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2d)
uint8 = V168(0x00009412:12) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x30)
uint8 = V168(0x00009413:13) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x33)
uint8_t * = V176(0x00009407:37) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x14)
unkbyte0 * = SP(i) mapped tlock base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x79)
xunknown8 * = SP(0x00009400:2e) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x0)
xunknown8 * = u0x10000020(0x00009407:2f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x98)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3b)
xunknown8 = #native_object_2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x22)
xunknown8 = #native_object_2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x28)
xunknown8 = #native_object_2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2e)
xunknown8 = fmutate_escaped_bytes(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e)
xunknown8 = i0x0000940b:b(free) (consumed=0x0) (internal=<native-object-address>) (create=0x47)
xunknown8 = i0x0000940b:b(free) (consumed=0x0) (internal=<native-object-address>) (create=0x8d)
xunknown8 = i0x0000940b:b(free) (consumed=0x0) (internal=<native-object-address>) (create=0x90)
xunknown8 = i0x0000940b:b(free) (consumed=0x0) (internal=<native-object-address>) (create=0x93)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

uint64_t generic_lowpcode_cc escaped_stack_object(uint64_t low,uint64_t high,uint32 mode)

{
  BADSPACEBASE *in_SP;
  uint8 *puVar1;
  undefined8 xStack_20;
  uint64_t uStack_18;
  uint64_t uStack_10;

  puVar1 = &xStack_20;
  xStack_20 = low;
  uStack_18 = high;
  uStack_10 = low;
  mutate_escaped_bytes((uint8_t *)((int8)&xStack_20 + 3),mode);
  return *puVar1 ^ puVar1[2] ^ puVar1[1];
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
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9a)
int8 = #0x2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9d)
int8 = #0x3 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x96)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9b)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9e)
int8 = #0xffffffffffffffe0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x94)
int8 = #0xffffffffffffffe0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x97)
int8 = u0x10000058(0x00009407:36) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa3)
int8 = u0x10000060(0x00009407:30) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa4)
uint32 = A3:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3f)
uint64_t = A1(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3d)
uint64_t = A2(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3e)
uint64_t = s0xffffffffffffffe0(0x0000940b:2b) tied mapped addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8c)
uint64_t = s0xffffffffffffffe8(0x0000940b:2c) tied mapped addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8f)
uint64_t = s0xfffffffffffffff0(0x0000940b:2d) tied mapped addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x92)
uint64_t = u0x10000040(0x0000940b:33) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa0)
uint64_t = u0x10000048(0x0000940b:34) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa1)
uint64_t = u0x10000050(0x0000940b:35) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa2)
uint8 * = SP(0x0000940b:18) mapped base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x46)
uint8 * = V128(0x0000940e:31) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x24)
uint8 * = V128(0x00009410:32) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a)
uint8 = RRET(0x00009415:15) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x39)
uint8 = V144(0x0000940d:d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x21)
uint8 = V152(0x0000940f:f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x27)
uint8 = V160(0x00009411:11) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2d)
uint8 = V168(0x00009412:12) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x30)
uint8 = V168(0x00009413:13) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x33)
uint8_t * = V176(0x00009407:37) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x14)
unkbyte0 * = SP(i) mapped tlock base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x79)
xunknown8 * = SP(0x00009400:2e) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x0)
xunknown8 * = u0x10000020(0x00009407:2f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x98)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3b)
xunknown8 = #native_object_2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x22)
xunknown8 = #native_object_2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x28)
xunknown8 = #native_object_2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2e)
xunknown8 = fmutate_escaped_bytes(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e)
xunknown8 = i0x0000940b:b(free) (consumed=0x0) (internal=<native-object-address>) (create=0x47)
xunknown8 = i0x0000940b:b(free) (consumed=0x0) (internal=<native-object-address>) (create=0x8d)
xunknown8 = i0x0000940b:b(free) (consumed=0x0) (internal=<native-object-address>) (create=0x90)
xunknown8 = i0x0000940b:b(free) (consumed=0x0) (internal=<native-object-address>) (create=0x93)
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

