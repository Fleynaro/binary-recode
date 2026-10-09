# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeAdvancedFourLimbCarryBorrowChain`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeAdvancedFourLimbCarryBorrowChain

> Four-limb unsigned addition or subtraction carries one boundary flag per limb.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeAdvancedFourLimbCarryBorrowChain` |
| Entry | `0x0000000000008600` |
| Function interval (end exclusive) | `[0x0000000000008600, 0x0000000000008623)` |
| Input size | 35 P-Code operations |
| Provider source records | 35 |
| Direct Low P-Code operations | 35 |
| Native SSA operations / Varnodes | 39 / 54 |
| CFG blocks | 1 |
| Input context | Direct generic 64-bit P-Code provider; Sleigh was bypassed |
| C output size | 666 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000008600`
- **Function interval (end exclusive):** `[0x0000000000008600, 0x0000000000008623)`
- **Provider context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000008600`

```text
registers:0x0000000000000088:1 = INT_AND(registers:0x0000000000000028:1, const:0x0000000000000001:1)
```

#### Source address `0x0000000000008601`

```text
registers:0x0000000000000080:4 = COPY(const:0x0000000000000000:4)
```

#### Source address `0x0000000000008602`

```text
BRANCH(program:0x0000000000008603:8)
```

#### Source address `0x0000000000008603`

```text
registers:0x0000000000000090:1 = INT_LESS(registers:0x0000000000000080:4, const:0x0000000000000004:4)
```

#### Source address `0x0000000000008604`

```text
CBRANCH(program:0x0000000000008606:8, registers:0x0000000000000090:1)
```

#### Source address `0x0000000000008605`

```text
BRANCH(program:0x0000000000008620:8)
```

#### Source address `0x0000000000008606`

```text
registers:0x00000000000000e8:8 = INT_ZEXT(registers:0x0000000000000080:4)
```

#### Source address `0x0000000000008607`

```text
registers:0x00000000000000e8:8 = INT_LEFT(registers:0x00000000000000e8:8, const:0x0000000000000003:4)
```

#### Source address `0x0000000000008608`

```text
registers:0x0000000000000098:8 = INT_ADD(registers:0x0000000000000010:8, registers:0x00000000000000e8:8)
```

#### Source address `0x0000000000008609`

```text
registers:0x00000000000000a0:8 = INT_ADD(registers:0x0000000000000018:8, registers:0x00000000000000e8:8)
```

#### Source address `0x000000000000860a`

```text
registers:0x00000000000000a8:8 = INT_ADD(registers:0x0000000000000020:8, registers:0x00000000000000e8:8)
```

#### Source address `0x000000000000860b`

```text
registers:0x00000000000000b0:8 = LOAD<data>(registers:0x0000000000000098:8)
```

#### Source address `0x000000000000860c`

```text
registers:0x00000000000000b8:8 = LOAD<data>(registers:0x00000000000000a0:8)
```

#### Source address `0x000000000000860d`

```text
registers:0x0000000000000090:1 = INT_NOTEQUAL(registers:0x0000000000000030:1, const:0x0000000000000000:1)
```

#### Source address `0x000000000000860e`

```text
CBRANCH(program:0x0000000000008617:8, registers:0x0000000000000090:1)
```

#### Source address `0x000000000000860f`

```text
registers:0x00000000000000e0:8 = INT_ZEXT(registers:0x0000000000000088:1)
```

#### Source address `0x0000000000008610`

```text
registers:0x00000000000000c0:8 = INT_ADD(registers:0x00000000000000b0:8, registers:0x00000000000000b8:8)
```

#### Source address `0x0000000000008611`

```text
registers:0x00000000000000d0:1 = INT_CARRY(registers:0x00000000000000b0:8, registers:0x00000000000000b8:8)
```

#### Source address `0x0000000000008612`

```text
registers:0x00000000000000c8:8 = INT_ADD(registers:0x00000000000000c0:8, registers:0x00000000000000e0:8)
```

#### Source address `0x0000000000008613`

```text
registers:0x00000000000000d8:1 = INT_CARRY(registers:0x00000000000000c0:8, registers:0x00000000000000e0:8)
```

#### Source address `0x0000000000008614`

```text
registers:0x0000000000000088:1 = BOOL_OR(registers:0x00000000000000d0:1, registers:0x00000000000000d8:1)
```

#### Source address `0x0000000000008615`

```text
STORE<data>(registers:0x00000000000000a8:8, registers:0x00000000000000c8:8)
```

#### Source address `0x0000000000008616`

```text
BRANCH(program:0x000000000000861e:8)
```

#### Source address `0x0000000000008617`

```text
registers:0x00000000000000e0:8 = INT_ZEXT(registers:0x0000000000000088:1)
```

#### Source address `0x0000000000008618`

```text
registers:0x00000000000000c0:8 = INT_SUB(registers:0x00000000000000b0:8, registers:0x00000000000000b8:8)
```

#### Source address `0x0000000000008619`

```text
registers:0x00000000000000d0:1 = INT_LESS(registers:0x00000000000000b0:8, registers:0x00000000000000b8:8)
```

#### Source address `0x000000000000861a`

```text
registers:0x00000000000000c8:8 = INT_SUB(registers:0x00000000000000c0:8, registers:0x00000000000000e0:8)
```

#### Source address `0x000000000000861b`

```text
registers:0x00000000000000d8:1 = INT_LESS(registers:0x00000000000000c0:8, registers:0x00000000000000e0:8)
```

#### Source address `0x000000000000861c`

```text
registers:0x0000000000000088:1 = BOOL_OR(registers:0x00000000000000d0:1, registers:0x00000000000000d8:1)
```

#### Source address `0x000000000000861d`

```text
STORE<data>(registers:0x00000000000000a8:8, registers:0x00000000000000c8:8)
```

#### Source address `0x000000000000861e`

```text
registers:0x0000000000000080:4 = INT_ADD(registers:0x0000000000000080:4, const:0x0000000000000001:4)
```

#### Source address `0x000000000000861f`

```text
BRANCH(program:0x0000000000008603:8)
```

#### Source address `0x0000000000008620`

```text
registers:0x00000000000000f0:8 = INT_ZEXT(registers:0x0000000000000088:1)
```

#### Source address `0x0000000000008621`

```text
registers:0x0000000000000000:8 = COPY(registers:0x00000000000000f0:8)
```

#### Source address `0x0000000000008622`

```text
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint64_t |
| Calling convention | generic_lowpcode_cc |
| Full prototype | uint64_t generic_lowpcode_cc (uint64_t * a @ registers:0x0000000000000010:8, uint64_t * b @ registers:0x0000000000000018:8, uint64_t * out @ registers:0x0000000000000020:8, uint8_t incoming @ registers:0x0000000000000028:1, uint8_t subtract @ registers:0x0000000000000030:1) → registers:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| a | uint64_t * | `registers:0x0000000000000010:8` |
| b | uint64_t * | `registers:0x0000000000000018:8` |
| out | uint64_t * | `registers:0x0000000000000020:8` |
| incoming | uint8_t | `registers:0x0000000000000028:1` |
| subtract | uint8_t | `registers:0x0000000000000030:1` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |
| uint64_t * | 8 bytes | pointer | false | Element type: uint64_t |
| uint8_t | 1 bytes | unsigned integer | false | _no additional definition_ |

## Low P-Code (direct provider input)

This is the canonical provider input before native high-level analysis.

```text
0
Basic Block 0 0x00008600-0x00008602
0x00008600:0:	V136:1(0x00008600:0) = A3:1(free) & #0x1:1
0x00008601:1:	V128:4(0x00008601:1) = #0x0:4
0x00008602:2:	goto Block_0:0x00008603
Basic Block 0 0x00008603-0x00008604
0x00008603:3:	V144:1(0x00008603:3) = V128:4(free) < #0x4:4
0x00008604:4:	goto Block_0:0x00008606 if (V144:1(free) != 0) else Block_0:0x00008605
Basic Block 0 0x00008605-0x00008605
0x00008605:5:	goto Block_0:0x00008620
Basic Block 0 0x00008620-0x00008622
0x00008620:6:	V240(0x00008620:6) = ZEXT18(V136:1(free))
0x00008621:7:	RRET(0x00008621:7) = V240(free)
0x00008622:8:	return(#0x0)
Basic Block 0 0x00008606-0x0000860e
0x00008606:9:	V232(0x00008606:9) = ZEXT48(V128:4(free))
0x00008607:a:	V232(0x00008607:a) = V232(free) << #0x3:4
0x00008608:b:	V152(0x00008608:b) = A0(free) + V232(free)
0x00008609:c:	V160(0x00008609:c) = A1(free) + V232(free)
0x0000860a:d:	V168(0x0000860a:d) = A2(free) + V232(free)
0x0000860b:e:	V176(0x0000860b:e) = *(data,V152(free))
0x0000860c:f:	V184(0x0000860c:f) = *(data,V160(free))
0x0000860d:10:	V144:1(0x0000860d:10) = SAVED:1(free) != #0x0:1
0x0000860e:11:	goto Block_0:0x00008617 if (V144:1(free) != 0) else Block_0:0x0000860f
Basic Block 0 0x0000860f-0x00008616
0x0000860f:12:	V224(0x0000860f:12) = ZEXT18(V136:1(free))
0x00008610:13:	V192(0x00008610:13) = V176(free) + V184(free)
0x00008611:14:	V208:1(0x00008611:14) = CARRY8(V176(free),V184(free))
0x00008612:15:	V200(0x00008612:15) = V192(free) + V224(free)
0x00008613:16:	V216:1(0x00008613:16) = CARRY8(V192(free),V224(free))
0x00008614:17:	V136:1(0x00008614:17) = V208:1(free) || V216:1(free)
0x00008615:18:	*(data,V168(free)) = V200(free)
0x00008616:19:	goto Block_0:0x0000861e
Basic Block 0 0x0000861e-0x0000861f
0x0000861e:1a:	V128:4(0x0000861e:1a) = V128:4(free) + #0x1:4
0x0000861f:1b:	goto Block_0:0x00008603
Basic Block 0 0x00008617-0x0000861d
0x00008617:1c:	V224(0x00008617:1c) = ZEXT18(V136:1(free))
0x00008618:1d:	V192(0x00008618:1d) = V176(free) - V184(free)
0x00008619:1e:	V208:1(0x00008619:1e) = V176(free) < V184(free)
0x0000861a:1f:	V200(0x0000861a:1f) = V192(free) - V224(free)
0x0000861b:20:	V216:1(0x0000861b:20) = V192(free) < V224(free)
0x0000861c:21:	V136:1(0x0000861c:21) = V208:1(free) || V216:1(free)
0x0000861d:22:	*(data,V168(free)) = V200(free)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000008600–0x0000000000008622 · 35 instructions&lt;br/&gt;LOW_PCODE RETURN"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000008600–0x0000000000008622` | 35 | `LOW_PCODE RETURN` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  List block 0
    Basic Block 0 0x00008600-0x00008602
    Whiledo block 1
      Basic Block 1 0x00008603-0x00008604
      List block 2
        If/else block 2
          Basic Block 2 0x00008606-0x0000860e
          Basic Block 4 0x0000860f-0x00008616
          Basic Block 3 0x00008617-0x0000861d
        Basic Block 5 0x0000861e-0x0000861f
    Basic Block 6 0x00008605-0x00008622
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000008600"]
  high_block_1["High block 1 · 0x0000000000008603"]
  high_block_2["High block 2 · 0x0000000000008606"]
  high_block_3["High block 3 · 0x0000000000008617"]
  high_block_4["High block 4 · 0x000000000000860f"]
  high_block_5["High block 5 · 0x000000000000861e"]
  high_block_6["High block 6 · 0x0000000000008620"]
  high_block_0 -->|"out 0 / in 0"| high_block_1
  high_block_1 -->|"out 0 / in 0"| high_block_6
  high_block_1 -->|"out 1 / in 0"| high_block_2
  high_block_2 -->|"out 0 / in 0"| high_block_3
  high_block_2 -->|"out 1 / in 0"| high_block_4
  high_block_3 -->|"out 0 / in 1"| high_block_5
  high_block_4 -->|"out 0 / in 0"| high_block_5
  high_block_5 -->|"out 0 / in 1 · back · loop"| high_block_1
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `program` | `0x0000000000008600` |
| 1 | `program` | `0x0000000000008603` |
| 2 | `program` | `0x0000000000008606` |
| 3 | `program` | `0x0000000000008617` |
| 4 | `program` | `0x000000000000860f` |
| 5 | `program` | `0x000000000000861e` |
| 6 | `program` | `0x0000000000008620` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 1 | 0 | 0 | _none_ |
| 1 | 6 | 0 | 0 | _none_ |
| 1 | 2 | 1 | 0 | _none_ |
| 2 | 3 | 0 | 0 | _none_ |
| 2 | 4 | 1 | 0 | _none_ |
| 3 | 5 | 0 | 1 | _none_ |
| 4 | 5 | 0 | 0 | _none_ |
| 5 | 1 | 0 | 1 | back, loop |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_0["v0 · registers:0x0000000000000088 · 1 bytes · bVar2"]
  vn_2["v2 · const:0x0000000000000001 · 1 bytes"]
  vn_3["v3 · registers:0x0000000000000080 · 4 bytes · uVar1"]
  vn_4["v4 · const:0x0000000000000000 · 4 bytes"]
  vn_5["v5 · program:0x0000000000008603 · 1 bytes"]
  vn_6["v6 · registers:0x0000000000000090 · 1 bytes"]
  vn_8["v8 · const:0x0000000000000004 · 4 bytes"]
  vn_9["v9 · program:0x0000000000008606 · 1 bytes"]
  vn_12["v12 · registers:0x00000000000000f0 · 8 bytes"]
  vn_14["v14 · registers:0x0000000000000000 · 8 bytes"]
  vn_16["v16 · const:0x0000000000000000 · 8 bytes"]
  vn_22["v22 · registers:0x0000000000000098 · 8 bytes"]
  vn_25["v25 · registers:0x00000000000000a0 · 8 bytes"]
  vn_28["v28 · registers:0x00000000000000a8 · 8 bytes"]
  vn_31["v31 · registers:0x00000000000000b0 · 8 bytes · uVar3"]
  vn_32["v32 · const:native_object_1 · 8 bytes"]
  vn_34["v34 · registers:0x00000000000000b8 · 8 bytes · uVar4"]
  vn_35["v35 · const:native_object_1 · 8 bytes"]
  vn_37["v37 · registers:0x0000000000000090 · 1 bytes"]
  vn_39["v39 · const:0x0000000000000000 · 1 bytes"]
  vn_40["v40 · program:0x0000000000008617 · 1 bytes"]
  vn_42["v42 · registers:0x00000000000000e0 · 8 bytes · uVar5"]
  vn_44["v44 · registers:0x00000000000000c0 · 8 bytes"]
  vn_47["v47 · registers:0x00000000000000d0 · 1 bytes"]
  vn_50["v50 · registers:0x00000000000000c8 · 8 bytes"]
  vn_53["v53 · registers:0x00000000000000d8 · 1 bytes"]
  vn_56["v56 · registers:0x0000000000000088 · 1 bytes · bVar2"]
  vn_59["v59 · const:native_object_1 · 8 bytes"]
  vn_62["v62 · program:0x000000000000861e · 1 bytes"]
  vn_63["v63 · registers:0x0000000000000080 · 4 bytes · uVar1"]
  vn_65["v65 · const:0x0000000000000001 · 4 bytes"]
  vn_66["v66 · program:0x0000000000008603 · 1 bytes"]
  vn_67["v67 · registers:0x00000000000000e0 · 8 bytes · uVar5"]
  vn_69["v69 · registers:0x00000000000000c0 · 8 bytes"]
  vn_72["v72 · registers:0x00000000000000d0 · 1 bytes"]
  vn_75["v75 · registers:0x00000000000000c8 · 8 bytes"]
  vn_78["v78 · registers:0x00000000000000d8 · 1 bytes"]
  vn_81["v81 · registers:0x0000000000000088 · 1 bytes · bVar2"]
  vn_84["v84 · const:native_object_1 · 8 bytes"]
  vn_88["v88 · registers:0x0000000000000010 · 8 bytes · a"]
  vn_89["v89 · registers:0x0000000000000018 · 8 bytes · b"]
  vn_90["v90 · registers:0x0000000000000020 · 8 bytes · out"]
  vn_91["v91 · registers:0x0000000000000028 · 1 bytes · incoming"]
  vn_92["v92 · registers:0x0000000000000030 · 1 bytes · subtract"]
  vn_93["v93 · registers:0x0000000000000080 · 4 bytes · uVar1"]
  vn_96["v96 · registers:0x0000000000000088 · 1 bytes · bVar2"]
  vn_99["v99 · registers:0x0000000000000088 · 1 bytes · bVar2"]
  vn_175["v175 · const:0x0000000000000008 · 8 bytes"]
  vn_177["v177 · const:0x0000000000000008 · 8 bytes"]
  vn_179["v179 · const:0x0000000000000008 · 8 bytes"]
  vn_181["v181 · registers:0x00000000000000e8 · 8 bytes"]
  vn_182["v182 · registers:0x00000000000000e8 · 8 bytes"]
  vn_183["v183 · registers:0x00000000000000e8 · 8 bytes"]
  vn_184["v184 · unique:0x0000000010000028 · 1 bytes"]
  op_0{"op 0 · &amp; · 0x0000000000008600"}
  vn_91 -->|in 0| op_0
  vn_2 -->|in 1| op_0
  op_0 -->|out| vn_184
  op_1{"op 1 · copy · 0x0000000000008601"}
  vn_4 -->|in 0| op_1
  op_1 -->|out| vn_3
  op_2{"op 2 · goto · 0x0000000000008602"}
  vn_5 -->|in 0| op_2
  op_3{"op 3 · &lt; · 0x0000000000008603"}
  vn_93 -->|in 0| op_3
  vn_8 -->|in 1| op_3
  op_3 -->|out| vn_6
  op_4{"op 4 · goto · 0x0000000000008604"}
  vn_9 -->|in 0| op_4
  vn_6 -->|in 1| op_4
  op_6{"op 6 · ZEXT · 0x0000000000008620"}
  vn_99 -->|in 0| op_6
  op_6 -->|out| vn_12
  op_7{"op 7 · copy · 0x0000000000008621"}
  vn_12 -->|in 0| op_7
  op_7 -->|out| vn_14
  op_8{"op 8 · return · 0x0000000000008622"}
  vn_16 -->|in 0| op_8
  vn_14 -->|in 1| op_8
  op_14{"op 14 · load · 0x000000000000860b"}
  vn_32 -->|in 0| op_14
  vn_22 -->|in 1| op_14
  op_14 -->|out| vn_31
  op_15{"op 15 · load · 0x000000000000860c"}
  vn_35 -->|in 0| op_15
  vn_25 -->|in 1| op_15
  op_15 -->|out| vn_34
  op_16{"op 16 · == · 0x000000000000860d"}
  vn_92 -->|in 0| op_16
  vn_39 -->|in 1| op_16
  op_16 -->|out| vn_37
  op_17{"op 17 · goto · 0x000000000000860e"}
  vn_40 -->|in 0| op_17
  vn_37 -->|in 1| op_17
  op_18{"op 18 · ZEXT · 0x000000000000860f"}
  vn_99 -->|in 0| op_18
  op_18 -->|out| vn_42
  op_19{"op 19 · + · 0x0000000000008610"}
  vn_31 -->|in 0| op_19
  vn_34 -->|in 1| op_19
  op_19 -->|out| vn_44
  op_20{"op 20 · CARRY · 0x0000000000008611"}
  vn_31 -->|in 0| op_20
  vn_34 -->|in 1| op_20
  op_20 -->|out| vn_47
  op_21{"op 21 · + · 0x0000000000008612"}
  vn_44 -->|in 0| op_21
  vn_42 -->|in 1| op_21
  op_21 -->|out| vn_50
  op_22{"op 22 · CARRY · 0x0000000000008613"}
  vn_44 -->|in 0| op_22
  vn_42 -->|in 1| op_22
  op_22 -->|out| vn_53
  op_23{"op 23 · || · 0x0000000000008614"}
  vn_47 -->|in 0| op_23
  vn_53 -->|in 1| op_23
  op_23 -->|out| vn_56
  op_24{"op 24 · store · 0x0000000000008615"}
  vn_59 -->|in 0| op_24
  vn_28 -->|in 1| op_24
  vn_50 -->|in 2| op_24
  op_25{"op 25 · goto · 0x0000000000008616"}
  vn_62 -->|in 0| op_25
  op_26{"op 26 · + · 0x000000000000861e"}
  vn_93 -->|in 0| op_26
  vn_65 -->|in 1| op_26
  op_26 -->|out| vn_63
  op_27{"op 27 · goto · 0x000000000000861f"}
  vn_66 -->|in 0| op_27
  op_28{"op 28 · ZEXT · 0x0000000000008617"}
  vn_99 -->|in 0| op_28
  op_28 -->|out| vn_67
  op_29{"op 29 · - · 0x0000000000008618"}
  vn_31 -->|in 0| op_29
  vn_34 -->|in 1| op_29
  op_29 -->|out| vn_69
  op_30{"op 30 · &lt; · 0x0000000000008619"}
  vn_31 -->|in 0| op_30
  vn_34 -->|in 1| op_30
  op_30 -->|out| vn_72
  op_31{"op 31 · - · 0x000000000000861a"}
  vn_69 -->|in 0| op_31
  vn_67 -->|in 1| op_31
  op_31 -->|out| vn_75
  op_32{"op 32 · &lt; · 0x000000000000861b"}
  vn_69 -->|in 0| op_32
  vn_67 -->|in 1| op_32
  op_32 -->|out| vn_78
  op_33{"op 33 · || · 0x000000000000861c"}
  vn_72 -->|in 0| op_33
  vn_78 -->|in 1| op_33
  op_33 -->|out| vn_81
  op_34{"op 34 · store · 0x000000000000861d"}
  vn_84 -->|in 0| op_34
  vn_28 -->|in 1| op_34
  vn_75 -->|in 2| op_34
  op_35{"op 35 · MULTIEQUAL · 0x0000000000008603"}
  vn_3 -->|in 0| op_35
  vn_63 -->|in 1| op_35
  op_35 -->|out| vn_93
  op_36{"op 36 · MULTIEQUAL · 0x000000000000861e"}
  vn_56 -->|in 0| op_36
  vn_81 -->|in 1| op_36
  op_36 -->|out| vn_96
  op_37{"op 37 · MULTIEQUAL · 0x0000000000008603"}
  vn_0 -->|in 0| op_37
  vn_96 -->|in 1| op_37
  op_37 -->|out| vn_99
  op_57{"op 57 · + · 0x0000000000008608"}
  vn_88 -->|in 0| op_57
  vn_181 -->|in 1| op_57
  vn_175 -->|in 2| op_57
  op_57 -->|out| vn_22
  op_58{"op 58 · + · 0x0000000000008609"}
  vn_89 -->|in 0| op_58
  vn_182 -->|in 1| op_58
  vn_177 -->|in 2| op_58
  op_58 -->|out| vn_25
  op_59{"op 59 · + · 0x000000000000860a"}
  vn_90 -->|in 0| op_59
  vn_183 -->|in 1| op_59
  vn_179 -->|in 2| op_59
  op_59 -->|out| vn_28
  op_60{"op 60 · ZEXT · 0x0000000000008606"}
  vn_93 -->|in 0| op_60
  op_60 -->|out| vn_181
  op_61{"op 61 · ZEXT · 0x0000000000008606"}
  vn_93 -->|in 0| op_61
  op_61 -->|out| vn_182
  op_62{"op 62 · ZEXT · 0x0000000000008606"}
  vn_93 -->|in 0| op_62
  op_62 -->|out| vn_183
  op_63{"op 63 · (cast) · 0x0000000000008600"}
  vn_184 -->|in 0| op_63
  op_63 -->|out| vn_0
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_2 varnode
  class vn_3 varnode
  class vn_4 varnode
  class vn_5 varnode
  class vn_6 varnode
  class vn_8 varnode
  class vn_9 varnode
  class vn_12 varnode
  class vn_14 varnode
  class vn_16 varnode
  class vn_22 varnode
  class vn_25 varnode
  class vn_28 varnode
  class vn_31 varnode
  class vn_32 varnode
  class vn_34 varnode
  class vn_35 varnode
  class vn_37 varnode
  class vn_39 varnode
  class vn_40 varnode
  class vn_42 varnode
  class vn_44 varnode
  class vn_47 varnode
  class vn_50 varnode
  class vn_53 varnode
  class vn_56 varnode
  class vn_59 varnode
  class vn_62 varnode
  class vn_63 varnode
  class vn_65 varnode
  class vn_66 varnode
  class vn_67 varnode
  class vn_69 varnode
  class vn_72 varnode
  class vn_75 varnode
  class vn_78 varnode
  class vn_81 varnode
  class vn_84 varnode
  class vn_88 varnode
  class vn_89 varnode
  class vn_90 varnode
  class vn_91 varnode
  class vn_92 varnode
  class vn_93 varnode
  class vn_96 varnode
  class vn_99 varnode
  class vn_175 varnode
  class vn_177 varnode
  class vn_179 varnode
  class vn_181 varnode
  class vn_182 varnode
  class vn_183 varnode
  class vn_184 varnode
  class op_0 operation
  class op_1 operation
  class op_2 operation
  class op_3 operation
  class op_4 operation
  class op_6 operation
  class op_7 operation
  class op_8 operation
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
  class op_25 operation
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
  class op_57 operation
  class op_58 operation
  class op_59 operation
  class op_60 operation
  class op_61 operation
  class op_62 operation
  class op_63 operation
```

- **Operations:** 39
- **Varnodes:** 54

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 0 | `0x0000000000008600` | `&` | 0 | v91, v2 | v184 |
| 1 | `0x0000000000008601` | `copy` | 0 | v4 | v3 |
| 2 | `0x0000000000008602` | `goto` | 0 | v5 | _none_ |
| 3 | `0x0000000000008603` | `<` | 1 | v93, v8 | v6 |
| 4 | `0x0000000000008604` | `goto` | 1 | v9, v6 | _none_ |
| 6 | `0x0000000000008620` | `ZEXT` | 6 | v99 | v12 |
| 7 | `0x0000000000008621` | `copy` | 6 | v12 | v14 |
| 8 | `0x0000000000008622` | `return` | 6 | v16, v14 | _none_ |
| 14 | `0x000000000000860b` | `load` | 2 | v32, v22 | v31 |
| 15 | `0x000000000000860c` | `load` | 2 | v35, v25 | v34 |
| 16 | `0x000000000000860d` | `==` | 2 | v92, v39 | v37 |
| 17 | `0x000000000000860e` | `goto` | 2 | v40, v37 | _none_ |
| 18 | `0x000000000000860f` | `ZEXT` | 4 | v99 | v42 |
| 19 | `0x0000000000008610` | `+` | 4 | v31, v34 | v44 |
| 20 | `0x0000000000008611` | `CARRY` | 4 | v31, v34 | v47 |
| 21 | `0x0000000000008612` | `+` | 4 | v44, v42 | v50 |
| 22 | `0x0000000000008613` | `CARRY` | 4 | v44, v42 | v53 |
| 23 | `0x0000000000008614` | `\|\|` | 4 | v47, v53 | v56 |
| 24 | `0x0000000000008615` | `store` | 4 | v59, v28, v50 | _none_ |
| 25 | `0x0000000000008616` | `goto` | 4 | v62 | _none_ |
| 26 | `0x000000000000861e` | `+` | 5 | v93, v65 | v63 |
| 27 | `0x000000000000861f` | `goto` | 5 | v66 | _none_ |
| 28 | `0x0000000000008617` | `ZEXT` | 3 | v99 | v67 |
| 29 | `0x0000000000008618` | `-` | 3 | v31, v34 | v69 |
| 30 | `0x0000000000008619` | `<` | 3 | v31, v34 | v72 |
| 31 | `0x000000000000861a` | `-` | 3 | v69, v67 | v75 |
| 32 | `0x000000000000861b` | `<` | 3 | v69, v67 | v78 |
| 33 | `0x000000000000861c` | `\|\|` | 3 | v72, v78 | v81 |
| 34 | `0x000000000000861d` | `store` | 3 | v84, v28, v75 | _none_ |
| 35 | `0x0000000000008603` | `MULTIEQUAL` | 1 | v3, v63 (0<-b0/out0/in0, 1<-b5/out0/in1) | v93 |
| 36 | `0x000000000000861e` | `MULTIEQUAL` | 5 | v56, v81 (0<-b4/out0/in0, 1<-b3/out0/in1) | v96 |
| 37 | `0x0000000000008603` | `MULTIEQUAL` | 1 | v0, v96 (0<-b0/out0/in0, 1<-b5/out0/in1) | v99 |
| 57 | `0x0000000000008608` | `+` | 2 | v88, v181, v175 | v22 |
| 58 | `0x0000000000008609` | `+` | 2 | v89, v182, v177 | v25 |
| 59 | `0x000000000000860a` | `+` | 2 | v90, v183, v179 | v28 |
| 60 | `0x0000000000008606` | `ZEXT` | 2 | v93 | v181 |
| 61 | `0x0000000000008606` | `ZEXT` | 2 | v93 | v182 |
| 62 | `0x0000000000008606` | `ZEXT` | 2 | v93 | v183 |
| 63 | `0x0000000000008600` | `(cast)` | 0 | v184 | v0 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v0 | `registers:0x0000000000000088` | 1 bytes | bVar2 | 63 |
| v2 | `const:0x0000000000000001` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v3 | `registers:0x0000000000000080` | 4 bytes | uVar1 | 1 |
| v4 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v5 | `program:0x0000000000008603` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v6 | `registers:0x0000000000000090` | 1 bytes | _temporary / unnamed_ | 3 |
| v8 | `const:0x0000000000000004` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v9 | `program:0x0000000000008606` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v12 | `registers:0x00000000000000f0` | 8 bytes | _temporary / unnamed_ | 6 |
| v14 | `registers:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | 7 |
| v16 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v22 | `registers:0x0000000000000098` | 8 bytes | _temporary / unnamed_ | 57 |
| v25 | `registers:0x00000000000000a0` | 8 bytes | _temporary / unnamed_ | 58 |
| v28 | `registers:0x00000000000000a8` | 8 bytes | _temporary / unnamed_ | 59 |
| v31 | `registers:0x00000000000000b0` | 8 bytes | uVar3 | 14 |
| v32 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v34 | `registers:0x00000000000000b8` | 8 bytes | uVar4 | 15 |
| v35 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v37 | `registers:0x0000000000000090` | 1 bytes | _temporary / unnamed_ | 16 |
| v39 | `const:0x0000000000000000` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v40 | `program:0x0000000000008617` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v42 | `registers:0x00000000000000e0` | 8 bytes | uVar5 | 18 |
| v44 | `registers:0x00000000000000c0` | 8 bytes | _temporary / unnamed_ | 19 |
| v47 | `registers:0x00000000000000d0` | 1 bytes | _temporary / unnamed_ | 20 |
| v50 | `registers:0x00000000000000c8` | 8 bytes | _temporary / unnamed_ | 21 |
| v53 | `registers:0x00000000000000d8` | 1 bytes | _temporary / unnamed_ | 22 |
| v56 | `registers:0x0000000000000088` | 1 bytes | bVar2 | 23 |
| v59 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v62 | `program:0x000000000000861e` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v63 | `registers:0x0000000000000080` | 4 bytes | uVar1 | 26 |
| v65 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v66 | `program:0x0000000000008603` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v67 | `registers:0x00000000000000e0` | 8 bytes | uVar5 | 28 |
| v69 | `registers:0x00000000000000c0` | 8 bytes | _temporary / unnamed_ | 29 |
| v72 | `registers:0x00000000000000d0` | 1 bytes | _temporary / unnamed_ | 30 |
| v75 | `registers:0x00000000000000c8` | 8 bytes | _temporary / unnamed_ | 31 |
| v78 | `registers:0x00000000000000d8` | 1 bytes | _temporary / unnamed_ | 32 |
| v81 | `registers:0x0000000000000088` | 1 bytes | bVar2 | 33 |
| v84 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v88 | `registers:0x0000000000000010` | 8 bytes | a | _input / undefined_ |
| v89 | `registers:0x0000000000000018` | 8 bytes | b | _input / undefined_ |
| v90 | `registers:0x0000000000000020` | 8 bytes | out | _input / undefined_ |
| v91 | `registers:0x0000000000000028` | 1 bytes | incoming | _input / undefined_ |
| v92 | `registers:0x0000000000000030` | 1 bytes | subtract | _input / undefined_ |
| v93 | `registers:0x0000000000000080` | 4 bytes | uVar1 | 35 |
| v96 | `registers:0x0000000000000088` | 1 bytes | bVar2 | 36 |
| v99 | `registers:0x0000000000000088` | 1 bytes | bVar2 | 37 |
| v175 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v177 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v179 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v181 | `registers:0x00000000000000e8` | 8 bytes | _temporary / unnamed_ | 60 |
| v182 | `registers:0x00000000000000e8` | 8 bytes | _temporary / unnamed_ | 61 |
| v183 | `registers:0x00000000000000e8` | 8 bytes | _temporary / unnamed_ | 62 |
| v184 | `unique:0x0000000010000028` | 1 bytes | _temporary / unnamed_ | 0 |

#### Native High P-Code listing

```text
bool = V136:1(0x00008600:3f) mapped (consumed=0xff) (internal=<native-object-address>) (create=0x0)
bool = V136:1(0x00008603:25) (consumed=0xff) (internal=<native-object-address>) (create=0x63)
bool = V136:1(0x00008614:17) (consumed=0xff) (internal=<native-object-address>) (create=0x38)
bool = V136:1(0x0000861c:21) (consumed=0xff) (internal=<native-object-address>) (create=0x51)
bool = V136:1(0x0000861e:24) (consumed=0xff) (internal=<native-object-address>) (create=0x60)
bool = V144:1(0x00008603:3) implied (consumed=0xff) (internal=<native-object-address>) (create=0x6)
bool = V144:1(0x0000860d:10) implied (consumed=0xff) (internal=<native-object-address>) (create=0x25)
bool = V208:1(0x00008611:14) implied (consumed=0xff) (internal=<native-object-address>) (create=0x2f)
bool = V208:1(0x00008619:1e) implied (consumed=0xff) (internal=<native-object-address>) (create=0x48)
bool = V216:1(0x00008613:16) implied (consumed=0xff) (internal=<native-object-address>) (create=0x35)
bool = V216:1(0x0000861b:20) implied (consumed=0xff) (internal=<native-object-address>) (create=0x4e)
code() = p0x00008603:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x42)
code() = p0x00008603:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x5)
code() = p0x00008606:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x9)
code() = p0x00008617:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x28)
code() = p0x0000861e:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x3e)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xaf)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb1)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb3)
uint1 = #0x1:1 (consumed=0xff) (internal=<native-object-address>) (create=0x2)
uint4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4)
uint4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x41)
uint4 = #0x4:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x8)
uint4 = V128:4(0x00008601:1) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3)
uint4 = V128:4(0x00008603:23) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x5d)
uint4 = V128:4(0x0000861e:1a) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3f)
uint64_t * = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x58)
uint64_t * = A1(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x59)
uint64_t * = A2(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5a)
uint64_t * = V152(0x00008608:39) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x16)
uint64_t * = V160(0x00008609:3a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x19)
uint64_t * = V168(0x0000860a:3b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1c)
uint8 = RRET(0x00008621:7) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe)
uint8 = V176(0x0000860b:e) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1f)
uint8 = V184(0x0000860c:f) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x22)
uint8 = V192(0x00008610:13) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2c)
uint8 = V192(0x00008618:1d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x45)
uint8 = V200(0x00008612:15) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x32)
uint8 = V200(0x0000861a:1f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4b)
uint8 = V224(0x0000860f:12) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a)
uint8 = V224(0x00008617:1c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x43)
uint8 = V232(0x00008606:3c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb5)
uint8 = V232(0x00008606:3d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb6)
uint8 = V232(0x00008606:3e) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb7)
uint8 = V240(0x00008620:6) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc)
uint8_t = #0x0:1 (consumed=0xff) (internal=<native-object-address>) (create=0x27)
uint8_t = A3:1(i) mapped tlock nlock (consumed=0x1) (internal=<native-object-address>) (create=0x5b)
uint8_t = SAVED:1(i) mapped tlock nlock (consumed=0xff) (internal=<native-object-address>) (create=0x5c)
uint8_t = u0x10000028:1(0x00008600:0) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb8)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x10)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x20)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x23)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x54)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

uint64_t generic_lowpcode_cc
arithmetic_256(uint64_t * a,uint64_t * b,uint64_t * out,uint8_t incoming,uint8_t subtract)

{
  uint4 uVar1;
  bool bVar2;
  uint8 uVar3;
  uint8 uVar4;
  uint8 uVar5;

  bVar2 = (bool)(incoming & 1);
  for (uVar1 = 0; uVar1 < 4; uVar1 = uVar1 + 1) {
    uVar3 = a[uVar1];
    uVar4 = b[uVar1];
    if (subtract == 0) {
      uVar5 = (uint8)bVar2;
      bVar2 = CARRY8(uVar3,uVar4) || CARRY8(uVar3 + uVar4,uVar5);
      out[uVar1] = uVar3 + uVar4 + uVar5;
    }
    else {
      uVar5 = (uint8)bVar2;
      bVar2 = uVar3 < uVar4 || uVar3 - uVar4 < uVar5;
      out[uVar1] = (uVar3 - uVar4) - uVar5;
    }
  }
  return (uint8)bVar2;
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
bool = V136:1(0x00008600:3f) mapped (consumed=0xff) (internal=<native-object-address>) (create=0x0)
bool = V136:1(0x00008603:25) (consumed=0xff) (internal=<native-object-address>) (create=0x63)
bool = V136:1(0x00008614:17) (consumed=0xff) (internal=<native-object-address>) (create=0x38)
bool = V136:1(0x0000861c:21) (consumed=0xff) (internal=<native-object-address>) (create=0x51)
bool = V136:1(0x0000861e:24) (consumed=0xff) (internal=<native-object-address>) (create=0x60)
bool = V144:1(0x00008603:3) implied (consumed=0xff) (internal=<native-object-address>) (create=0x6)
bool = V144:1(0x0000860d:10) implied (consumed=0xff) (internal=<native-object-address>) (create=0x25)
bool = V208:1(0x00008611:14) implied (consumed=0xff) (internal=<native-object-address>) (create=0x2f)
bool = V208:1(0x00008619:1e) implied (consumed=0xff) (internal=<native-object-address>) (create=0x48)
bool = V216:1(0x00008613:16) implied (consumed=0xff) (internal=<native-object-address>) (create=0x35)
bool = V216:1(0x0000861b:20) implied (consumed=0xff) (internal=<native-object-address>) (create=0x4e)
code() = p0x00008603:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x42)
code() = p0x00008603:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x5)
code() = p0x00008606:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x9)
code() = p0x00008617:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x28)
code() = p0x0000861e:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x3e)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xaf)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb1)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb3)
uint1 = #0x1:1 (consumed=0xff) (internal=<native-object-address>) (create=0x2)
uint4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4)
uint4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x41)
uint4 = #0x4:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x8)
uint4 = V128:4(0x00008601:1) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3)
uint4 = V128:4(0x00008603:23) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x5d)
uint4 = V128:4(0x0000861e:1a) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3f)
uint64_t * = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x58)
uint64_t * = A1(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x59)
uint64_t * = A2(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5a)
uint64_t * = V152(0x00008608:39) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x16)
uint64_t * = V160(0x00008609:3a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x19)
uint64_t * = V168(0x0000860a:3b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1c)
uint8 = RRET(0x00008621:7) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe)
uint8 = V176(0x0000860b:e) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1f)
uint8 = V184(0x0000860c:f) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x22)
uint8 = V192(0x00008610:13) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2c)
uint8 = V192(0x00008618:1d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x45)
uint8 = V200(0x00008612:15) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x32)
uint8 = V200(0x0000861a:1f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4b)
uint8 = V224(0x0000860f:12) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a)
uint8 = V224(0x00008617:1c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x43)
uint8 = V232(0x00008606:3c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb5)
uint8 = V232(0x00008606:3d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb6)
uint8 = V232(0x00008606:3e) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb7)
uint8 = V240(0x00008620:6) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc)
uint8_t = #0x0:1 (consumed=0xff) (internal=<native-object-address>) (create=0x27)
uint8_t = A3:1(i) mapped tlock nlock (consumed=0x1) (internal=<native-object-address>) (create=0x5b)
uint8_t = SAVED:1(i) mapped tlock nlock (consumed=0xff) (internal=<native-object-address>) (create=0x5c)
uint8_t = u0x10000028:1(0x00008600:0) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb8)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x10)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x20)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x23)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x54)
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

