# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeAdvancedRestoringDivision128By64With65BitTrial`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeAdvancedRestoringDivision128By64With65BitTrial

> A 128-step restoring division preserves the high trial bit.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeAdvancedRestoringDivision128By64With65BitTrial` |
| Entry | `0x0000000000008800` |
| Function interval (end exclusive) | `[0x0000000000008800, 0x0000000000008831)` |
| Input size | 49 P-Code operations |
| Provider source records | 49 |
| Direct Low P-Code operations | 49 |
| Native SSA operations / Varnodes | 54 / 85 |
| CFG blocks | 1 |
| Input context | Direct generic 64-bit P-Code provider; Sleigh was bypassed |
| C output size | 1007 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000008800`
- **Function interval (end exclusive):** `[0x0000000000008800, 0x0000000000008831)`
- **Provider context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000008800`

```text
registers:0x00000000000000d8:1 = INT_EQUAL(registers:0x0000000000000020:8, const:0x0000000000000000:8)
```

#### Source address `0x0000000000008801`

```text
CBRANCH(program:0x0000000000008829:8, registers:0x00000000000000d8:1)
```

#### Source address `0x0000000000008802`

```text
registers:0x0000000000000080:8 = COPY(registers:0x0000000000000010:8)
```

#### Source address `0x0000000000008803`

```text
registers:0x0000000000000088:8 = COPY(registers:0x0000000000000018:8)
```

#### Source address `0x0000000000008804`

```text
registers:0x0000000000000090:8 = COPY(const:0x0000000000000000:8)
```

#### Source address `0x0000000000008805`

```text
registers:0x0000000000000098:8 = COPY(const:0x0000000000000000:8)
```

#### Source address `0x0000000000008806`

```text
registers:0x00000000000000a0:8 = COPY(const:0x0000000000000000:8)
```

#### Source address `0x0000000000008807`

```text
registers:0x00000000000000a8:4 = COPY(const:0x0000000000000080:4)
```

#### Source address `0x0000000000008808`

```text
BRANCH(program:0x0000000000008809:8)
```

#### Source address `0x0000000000008809`

```text
registers:0x00000000000000b0:8 = INT_RIGHT(registers:0x0000000000000080:8, const:0x000000000000003f:4)
```

#### Source address `0x000000000000880a`

```text
registers:0x00000000000000b8:8 = INT_RIGHT(registers:0x0000000000000088:8, const:0x000000000000003f:4)
```

#### Source address `0x000000000000880b`

```text
registers:0x0000000000000080:8 = INT_LEFT(registers:0x0000000000000080:8, const:0x0000000000000001:4)
```

#### Source address `0x000000000000880c`

```text
registers:0x0000000000000080:8 = INT_OR(registers:0x0000000000000080:8, registers:0x00000000000000b8:8)
```

#### Source address `0x000000000000880d`

```text
registers:0x0000000000000088:8 = INT_LEFT(registers:0x0000000000000088:8, const:0x0000000000000001:4)
```

#### Source address `0x000000000000880e`

```text
registers:0x00000000000000c0:8 = INT_RIGHT(registers:0x00000000000000a0:8, const:0x000000000000003f:4)
```

#### Source address `0x000000000000880f`

```text
registers:0x00000000000000c8:8 = INT_LEFT(registers:0x00000000000000a0:8, const:0x0000000000000001:4)
```

#### Source address `0x0000000000008810`

```text
registers:0x00000000000000c8:8 = INT_OR(registers:0x00000000000000c8:8, registers:0x00000000000000b0:8)
```

#### Source address `0x0000000000008811`

```text
registers:0x00000000000000d8:1 = INT_NOTEQUAL(registers:0x00000000000000c0:8, const:0x0000000000000000:8)
```

#### Source address `0x0000000000008812`

```text
registers:0x00000000000000d0:1 = INT_LESSEQUAL(registers:0x0000000000000020:8, registers:0x00000000000000c8:8)
```

#### Source address `0x0000000000008813`

```text
registers:0x00000000000000d0:1 = BOOL_OR(registers:0x00000000000000d8:1, registers:0x00000000000000d0:1)
```

#### Source address `0x0000000000008814`

```text
registers:0x00000000000000a0:8 = COPY(registers:0x00000000000000c8:8)
```

#### Source address `0x0000000000008815`

```text
CBRANCH(program:0x0000000000008817:8, registers:0x00000000000000d0:1)
```

#### Source address `0x0000000000008816`

```text
BRANCH(program:0x0000000000008818:8)
```

#### Source address `0x0000000000008817`

```text
registers:0x00000000000000a0:8 = INT_SUB(registers:0x00000000000000c8:8, registers:0x0000000000000020:8)
```

#### Source address `0x0000000000008818`

```text
registers:0x00000000000000b8:8 = INT_RIGHT(registers:0x0000000000000098:8, const:0x000000000000003f:4)
```

#### Source address `0x0000000000008819`

```text
registers:0x0000000000000090:8 = INT_LEFT(registers:0x0000000000000090:8, const:0x0000000000000001:4)
```

#### Source address `0x000000000000881a`

```text
registers:0x0000000000000090:8 = INT_OR(registers:0x0000000000000090:8, registers:0x00000000000000b8:8)
```

#### Source address `0x000000000000881b`

```text
registers:0x0000000000000098:8 = INT_LEFT(registers:0x0000000000000098:8, const:0x0000000000000001:4)
```

#### Source address `0x000000000000881c`

```text
registers:0x00000000000000b8:8 = INT_ZEXT(registers:0x00000000000000d0:1)
```

#### Source address `0x000000000000881d`

```text
registers:0x0000000000000098:8 = INT_OR(registers:0x0000000000000098:8, registers:0x00000000000000b8:8)
```

#### Source address `0x000000000000881e`

```text
registers:0x00000000000000a8:4 = INT_SUB(registers:0x00000000000000a8:4, const:0x0000000000000001:4)
```

#### Source address `0x000000000000881f`

```text
registers:0x00000000000000d8:1 = INT_NOTEQUAL(registers:0x00000000000000a8:4, const:0x0000000000000000:4)
```

#### Source address `0x0000000000008820`

```text
CBRANCH(program:0x0000000000008809:8, registers:0x00000000000000d8:1)
```

#### Source address `0x0000000000008821`

```text
registers:0x00000000000000e0:8 = COPY(registers:0x0000000000000028:8)
```

#### Source address `0x0000000000008822`

```text
STORE<data>(registers:0x00000000000000e0:8, registers:0x0000000000000090:8)
```

#### Source address `0x0000000000008823`

```text
registers:0x00000000000000e0:8 = INT_ADD(registers:0x00000000000000e0:8, const:0x0000000000000008:8)
```

#### Source address `0x0000000000008824`

```text
STORE<data>(registers:0x00000000000000e0:8, registers:0x0000000000000098:8)
```

#### Source address `0x0000000000008825`

```text
registers:0x00000000000000e0:8 = INT_ADD(registers:0x00000000000000e0:8, const:0x0000000000000008:8)
```

#### Source address `0x0000000000008826`

```text
STORE<data>(registers:0x00000000000000e0:8, registers:0x00000000000000a0:8)
```

#### Source address `0x0000000000008827`

```text
registers:0x0000000000000000:1 = COPY(const:0x0000000000000001:1)
```

#### Source address `0x0000000000008828`

```text
RETURN(const:0x0000000000000000:8)
```

#### Source address `0x0000000000008829`

```text
registers:0x00000000000000e0:8 = COPY(registers:0x0000000000000028:8)
```

#### Source address `0x000000000000882a`

```text
STORE<data>(registers:0x00000000000000e0:8, const:0x0000000000000000:8)
```

#### Source address `0x000000000000882b`

```text
registers:0x00000000000000e0:8 = INT_ADD(registers:0x00000000000000e0:8, const:0x0000000000000008:8)
```

#### Source address `0x000000000000882c`

```text
STORE<data>(registers:0x00000000000000e0:8, const:0x0000000000000000:8)
```

#### Source address `0x000000000000882d`

```text
registers:0x00000000000000e0:8 = INT_ADD(registers:0x00000000000000e0:8, const:0x0000000000000008:8)
```

#### Source address `0x000000000000882e`

```text
STORE<data>(registers:0x00000000000000e0:8, const:0x0000000000000000:8)
```

#### Source address `0x000000000000882f`

```text
registers:0x0000000000000000:1 = COPY(const:0x0000000000000000:1)
```

#### Source address `0x0000000000008830`

```text
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint8_t |
| Calling convention | generic_lowpcode_cc |
| Full prototype | uint8_t generic_lowpcode_cc (uint64_t numerator_hi @ registers:0x0000000000000010:8, uint64_t numerator_lo @ registers:0x0000000000000018:8, uint64_t divisor @ registers:0x0000000000000020:8, Div128 * out @ registers:0x0000000000000028:8) → registers:0x0000000000000000:1 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| numerator_hi | uint64_t | `registers:0x0000000000000010:8` |
| numerator_lo | uint64_t | `registers:0x0000000000000018:8` |
| divisor | uint64_t | `registers:0x0000000000000020:8` |
| out | Div128 * | `registers:0x0000000000000028:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| Div128 | 24 bytes | structure | false | struct Div128 { uint64_t quotient_hi; uint64_t quotient_lo; uint64_t remainder; };<br/>quotient_hi @ +0x0; uint64_t<br/>quotient_lo @ +0x8; uint64_t<br/>remainder @ +0x10; uint64_t |
| Div128 * | 8 bytes | pointer | false | Element type: Div128 |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |
| uint8_t | 1 bytes | unsigned integer | false | _no additional definition_ |

## Low P-Code (direct provider input)

This is the canonical provider input before native high-level analysis.

```text
0
Basic Block 0 0x00008800-0x00008801
0x00008800:0:	V216:1(0x00008800:0) = A2(free) == #0x0
0x00008801:1:	goto Block_0:0x00008829 if (V216:1(free) != 0) else Block_0:0x00008802
Basic Block 0 0x00008802-0x00008808
0x00008802:2:	V128(0x00008802:2) = A0(free)
0x00008803:3:	V136(0x00008803:3) = A1(free)
0x00008804:4:	V144(0x00008804:4) = #0x0
0x00008805:5:	V152(0x00008805:5) = #0x0
0x00008806:6:	V160(0x00008806:6) = #0x0
0x00008807:7:	V168:4(0x00008807:7) = #0x80:4
0x00008808:8:	goto Block_0:0x00008809
Basic Block 0 0x00008809-0x00008815
0x00008809:9:	V176(0x00008809:9) = V128(free) >> #0x3f:4
0x0000880a:a:	V184(0x0000880a:a) = V136(free) >> #0x3f:4
0x0000880b:b:	V128(0x0000880b:b) = V128(free) << #0x1:4
0x0000880c:c:	V128(0x0000880c:c) = V128(free) | V184(free)
0x0000880d:d:	V136(0x0000880d:d) = V136(free) << #0x1:4
0x0000880e:e:	V192(0x0000880e:e) = V160(free) >> #0x3f:4
0x0000880f:f:	V200(0x0000880f:f) = V160(free) << #0x1:4
0x00008810:10:	V200(0x00008810:10) = V200(free) | V176(free)
0x00008811:11:	V216:1(0x00008811:11) = V192(free) != #0x0
0x00008812:12:	V208:1(0x00008812:12) = A2(free) <= V200(free)
0x00008813:13:	V208:1(0x00008813:13) = V216:1(free) || V208:1(free)
0x00008814:14:	V160(0x00008814:14) = V200(free)
0x00008815:15:	goto Block_0:0x00008817 if (V208:1(free) != 0) else Block_0:0x00008816
Basic Block 0 0x00008816-0x00008816
0x00008816:16:	goto Block_0:0x00008818
Basic Block 0 0x00008818-0x00008820
0x00008818:17:	V184(0x00008818:17) = V152(free) >> #0x3f:4
0x00008819:18:	V144(0x00008819:18) = V144(free) << #0x1:4
0x0000881a:19:	V144(0x0000881a:19) = V144(free) | V184(free)
0x0000881b:1a:	V152(0x0000881b:1a) = V152(free) << #0x1:4
0x0000881c:1b:	V184(0x0000881c:1b) = ZEXT18(V208:1(free))
0x0000881d:1c:	V152(0x0000881d:1c) = V152(free) | V184(free)
0x0000881e:1d:	V168:4(0x0000881e:1d) = V168:4(free) - #0x1:4
0x0000881f:1e:	V216:1(0x0000881f:1e) = V168:4(free) != #0x0:4
0x00008820:1f:	goto Block_0:0x00008809 if (V216:1(free) != 0) else Block_0:0x00008821
Basic Block 0 0x00008821-0x00008828
0x00008821:20:	V224(0x00008821:20) = A3(free)
0x00008822:21:	*(data,V224(free)) = V144(free)
0x00008823:22:	V224(0x00008823:22) = V224(free) + #0x8
0x00008824:23:	*(data,V224(free)) = V152(free)
0x00008825:24:	V224(0x00008825:24) = V224(free) + #0x8
0x00008826:25:	*(data,V224(free)) = V160(free)
0x00008827:26:	RRET:1(0x00008827:26) = #0x1:1
0x00008828:27:	return(#0x0)
Basic Block 0 0x00008817-0x00008817
0x00008817:28:	V160(0x00008817:28) = V200(free) - A2(free)
0x00008817:   	[ goto Block_0:0x00008818 ]
Basic Block 0 0x00008829-0x00008830
0x00008829:29:	V224(0x00008829:29) = A3(free)
0x0000882a:2a:	*(data,V224(free)) = #0x0
0x0000882b:2b:	V224(0x0000882b:2b) = V224(free) + #0x8
0x0000882c:2c:	*(data,V224(free)) = #0x0
0x0000882d:2d:	V224(0x0000882d:2d) = V224(free) + #0x8
0x0000882e:2e:	*(data,V224(free)) = #0x0
0x0000882f:2f:	RRET:1(0x0000882f:2f) = #0x0:1
0x00008830:30:	return(#0x0)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000008800–0x0000000000008830 · 49 instructions&lt;br/&gt;LOW_PCODE RETURN"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000008800–0x0000000000008830` | 49 | `LOW_PCODE RETURN` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  If (no exit) block 0
    Basic Block 0 0x00008800-0x00008801
    Basic Block 6 0x00008829-0x00008830
    List block 1
      Basic Block 1 0x00008802-0x00008808
      Dowhile block 2
        List block 2
          If block 2
            Basic Block 2 0x00008809-0x00008815
            Basic Block 3 0x00008817-0x00008817
          Basic Block 4 0x00008818-0x00008820
      Basic Block 5 0x00008821-0x00008828
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000008800"]
  high_block_1["High block 1 · 0x0000000000008802"]
  high_block_2["High block 2 · 0x0000000000008809"]
  high_block_3["High block 3 · 0x0000000000008817"]
  high_block_4["High block 4 · 0x0000000000008818"]
  high_block_5["High block 5 · 0x0000000000008821"]
  high_block_6["High block 6 · 0x0000000000008829"]
  high_block_0 -->|"out 0 / in 0"| high_block_1
  high_block_0 -->|"out 1 / in 0"| high_block_6
  high_block_1 -->|"out 0 / in 0"| high_block_2
  high_block_2 -->|"out 0 / in 1"| high_block_4
  high_block_2 -->|"out 1 / in 0"| high_block_3
  high_block_3 -->|"out 0 / in 0"| high_block_4
  high_block_4 -->|"out 0 / in 0"| high_block_5
  high_block_4 -->|"out 1 / in 1 · back · loop"| high_block_2
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `program` | `0x0000000000008800` |
| 1 | `program` | `0x0000000000008802` |
| 2 | `program` | `0x0000000000008809` |
| 3 | `program` | `0x0000000000008817` |
| 4 | `program` | `0x0000000000008818` |
| 5 | `program` | `0x0000000000008821` |
| 6 | `program` | `0x0000000000008829` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 1 | 0 | 0 | _none_ |
| 0 | 6 | 1 | 0 | _none_ |
| 1 | 2 | 0 | 0 | _none_ |
| 2 | 4 | 0 | 1 | _none_ |
| 2 | 3 | 1 | 0 | _none_ |
| 3 | 4 | 0 | 0 | _none_ |
| 4 | 5 | 0 | 0 | _none_ |
| 4 | 2 | 1 | 1 | back, loop |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_0["v0 · registers:0x00000000000000d8 · 1 bytes"]
  vn_2["v2 · const:0x0000000000000000 · 8 bytes"]
  vn_3["v3 · program:0x0000000000008829 · 1 bytes"]
  vn_9["v9 · registers:0x0000000000000090 · 8 bytes · uVar1"]
  vn_10["v10 · const:0x0000000000000000 · 8 bytes"]
  vn_11["v11 · registers:0x0000000000000098 · 8 bytes · uVar2"]
  vn_12["v12 · const:0x0000000000000000 · 8 bytes"]
  vn_13["v13 · registers:0x00000000000000a0 · 8 bytes"]
  vn_14["v14 · const:0x0000000000000000 · 8 bytes"]
  vn_15["v15 · registers:0x00000000000000a8 · 4 bytes · iVar4"]
  vn_16["v16 · const:0x0000000000000080 · 4 bytes"]
  vn_17["v17 · program:0x0000000000008809 · 1 bytes"]
  vn_18["v18 · registers:0x00000000000000b0 · 8 bytes · uVar5"]
  vn_20["v20 · const:0x000000000000003f · 4 bytes"]
  vn_21["v21 · registers:0x00000000000000b8 · 8 bytes"]
  vn_23["v23 · const:0x000000000000003f · 4 bytes"]
  vn_24["v24 · registers:0x0000000000000080 · 8 bytes"]
  vn_26["v26 · const:0x0000000000000001 · 4 bytes"]
  vn_27["v27 · registers:0x0000000000000080 · 8 bytes · numerator_hi"]
  vn_30["v30 · registers:0x0000000000000088 · 8 bytes · numerator_lo"]
  vn_32["v32 · const:0x0000000000000001 · 4 bytes"]
  vn_36["v36 · registers:0x00000000000000c8 · 8 bytes"]
  vn_38["v38 · const:0x0000000000000001 · 4 bytes"]
  vn_39["v39 · registers:0x00000000000000c8 · 8 bytes · uVar6"]
  vn_42["v42 · registers:0x00000000000000d8 · 1 bytes"]
  vn_45["v45 · registers:0x00000000000000d0 · 1 bytes"]
  vn_48["v48 · registers:0x00000000000000d0 · 1 bytes · bVar7"]
  vn_53["v53 · program:0x0000000000008817 · 1 bytes"]
  vn_56["v56 · registers:0x00000000000000b8 · 8 bytes"]
  vn_58["v58 · const:0x000000000000003f · 4 bytes"]
  vn_59["v59 · registers:0x0000000000000090 · 8 bytes"]
  vn_61["v61 · const:0x0000000000000001 · 4 bytes"]
  vn_62["v62 · registers:0x0000000000000090 · 8 bytes · uVar1"]
  vn_65["v65 · registers:0x0000000000000098 · 8 bytes"]
  vn_67["v67 · const:0x0000000000000001 · 4 bytes"]
  vn_68["v68 · registers:0x00000000000000b8 · 8 bytes"]
  vn_70["v70 · registers:0x0000000000000098 · 8 bytes · uVar2"]
  vn_73["v73 · registers:0x00000000000000a8 · 4 bytes · iVar4"]
  vn_76["v76 · registers:0x00000000000000d8 · 1 bytes"]
  vn_78["v78 · const:0x0000000000000000 · 4 bytes"]
  vn_79["v79 · program:0x0000000000008809 · 1 bytes"]
  vn_83["v83 · const:native_object_1 · 8 bytes"]
  vn_86["v86 · registers:0x00000000000000e0 · 8 bytes"]
  vn_89["v89 · const:native_object_1 · 8 bytes"]
  vn_92["v92 · registers:0x00000000000000e0 · 8 bytes"]
  vn_95["v95 · const:native_object_1 · 8 bytes"]
  vn_98["v98 · registers:0x0000000000000000 · 1 bytes"]
  vn_99["v99 · const:0x0000000000000001 · 1 bytes"]
  vn_100["v100 · const:0x0000000000000000 · 8 bytes"]
  vn_101["v101 · registers:0x00000000000000a0 · 8 bytes · uVar6"]
  vn_106["v106 · const:native_object_1 · 8 bytes"]
  vn_108["v108 · const:0x0000000000000000 · 8 bytes"]
  vn_109["v109 · registers:0x00000000000000e0 · 8 bytes"]
  vn_112["v112 · const:native_object_1 · 8 bytes"]
  vn_114["v114 · const:0x0000000000000000 · 8 bytes"]
  vn_115["v115 · registers:0x00000000000000e0 · 8 bytes"]
  vn_118["v118 · const:native_object_1 · 8 bytes"]
  vn_120["v120 · const:0x0000000000000000 · 8 bytes"]
  vn_121["v121 · registers:0x0000000000000000 · 1 bytes"]
  vn_122["v122 · const:0x0000000000000000 · 1 bytes"]
  vn_123["v123 · const:0x0000000000000000 · 8 bytes"]
  vn_126["v126 · registers:0x0000000000000010 · 8 bytes · numerator_hi"]
  vn_127["v127 · registers:0x0000000000000018 · 8 bytes · numerator_lo"]
  vn_128["v128 · registers:0x0000000000000020 · 8 bytes · divisor"]
  vn_129["v129 · registers:0x0000000000000028 · 8 bytes · out"]
  vn_130["v130 · registers:0x0000000000000080 · 8 bytes · numerator_hi"]
  vn_133["v133 · registers:0x0000000000000088 · 8 bytes · numerator_lo"]
  vn_136["v136 · registers:0x0000000000000090 · 8 bytes · uVar1"]
  vn_139["v139 · registers:0x0000000000000098 · 8 bytes · uVar2"]
  vn_142["v142 · registers:0x00000000000000a0 · 8 bytes · uVar6"]
  vn_145["v145 · registers:0x00000000000000a0 · 8 bytes · uVar3"]
  vn_148["v148 · registers:0x00000000000000a8 · 4 bytes · iVar4"]
  vn_186["v186 · const:0x00000000ffffffff · 4 bytes"]
  vn_189["v189 · const:0x0000000000000000 · 8 bytes"]
  vn_190["v190 · const:0x0000000000000000 · 8 bytes"]
  vn_191["v191 · unique:0x0000000010000014 · 8 bytes"]
  vn_192["v192 · const:0x0000000000000008 · 8 bytes"]
  vn_194["v194 · const:0x0000000000000010 · 8 bytes"]
  vn_196["v196 · const:0x0000000000000000 · 8 bytes"]
  vn_197["v197 · unique:0x000000001000002c · 8 bytes"]
  vn_198["v198 · const:0x0000000000000008 · 8 bytes"]
  vn_200["v200 · const:0x0000000000000010 · 8 bytes"]
  vn_202["v202 · unique:0x0000000010000044 · 8 bytes · uVar3"]
  vn_203["v203 · unique:0x000000001000004c · 8 bytes · uVar3"]
  vn_204["v204 · unique:0x0000000010000054 · 8 bytes"]
  op_0{"op 0 · == · 0x0000000000008800"}
  vn_128 -->|in 0| op_0
  vn_2 -->|in 1| op_0
  op_0 -->|out| vn_0
  op_1{"op 1 · goto · 0x0000000000008801"}
  vn_3 -->|in 0| op_1
  vn_0 -->|in 1| op_1
  op_4{"op 4 · copy · 0x0000000000008804"}
  vn_10 -->|in 0| op_4
  op_4 -->|out| vn_9
  op_5{"op 5 · copy · 0x0000000000008805"}
  vn_12 -->|in 0| op_5
  op_5 -->|out| vn_11
  op_6{"op 6 · copy · 0x0000000000008806"}
  vn_14 -->|in 0| op_6
  op_6 -->|out| vn_13
  op_7{"op 7 · copy · 0x0000000000008807"}
  vn_16 -->|in 0| op_7
  op_7 -->|out| vn_15
  op_8{"op 8 · goto · 0x0000000000008808"}
  vn_17 -->|in 0| op_8
  op_9{"op 9 · &gt;&gt; · 0x0000000000008809"}
  vn_130 -->|in 0| op_9
  vn_20 -->|in 1| op_9
  op_9 -->|out| vn_18
  op_10{"op 10 · &gt;&gt; · 0x000000000000880a"}
  vn_133 -->|in 0| op_10
  vn_23 -->|in 1| op_10
  op_10 -->|out| vn_21
  op_11{"op 11 · &lt;&lt; · 0x000000000000880b"}
  vn_130 -->|in 0| op_11
  vn_26 -->|in 1| op_11
  op_11 -->|out| vn_24
  op_12{"op 12 · | · 0x000000000000880c"}
  vn_24 -->|in 0| op_12
  vn_21 -->|in 1| op_12
  op_12 -->|out| vn_27
  op_13{"op 13 · &lt;&lt; · 0x000000000000880d"}
  vn_133 -->|in 0| op_13
  vn_32 -->|in 1| op_13
  op_13 -->|out| vn_30
  op_15{"op 15 · &lt;&lt; · 0x000000000000880f"}
  vn_145 -->|in 0| op_15
  vn_38 -->|in 1| op_15
  op_15 -->|out| vn_36
  op_16{"op 16 · | · 0x0000000000008810"}
  vn_36 -->|in 0| op_16
  vn_18 -->|in 1| op_16
  op_16 -->|out| vn_39
  op_17{"op 17 · &lt; · 0x0000000000008811"}
  vn_204 -->|in 0| op_17
  vn_189 -->|in 1| op_17
  op_17 -->|out| vn_42
  op_18{"op 18 · &lt;= · 0x0000000000008812"}
  vn_128 -->|in 0| op_18
  vn_39 -->|in 1| op_18
  op_18 -->|out| vn_45
  op_19{"op 19 · || · 0x0000000000008813"}
  vn_42 -->|in 0| op_19
  vn_45 -->|in 1| op_19
  op_19 -->|out| vn_48
  op_21{"op 21 · goto · 0x0000000000008815"}
  vn_53 -->|in 0| op_21
  vn_48 -->|in 1| op_21
  op_23{"op 23 · &gt;&gt; · 0x0000000000008818"}
  vn_139 -->|in 0| op_23
  vn_58 -->|in 1| op_23
  op_23 -->|out| vn_56
  op_24{"op 24 · &lt;&lt; · 0x0000000000008819"}
  vn_136 -->|in 0| op_24
  vn_61 -->|in 1| op_24
  op_24 -->|out| vn_59
  op_25{"op 25 · | · 0x000000000000881a"}
  vn_59 -->|in 0| op_25
  vn_56 -->|in 1| op_25
  op_25 -->|out| vn_62
  op_26{"op 26 · &lt;&lt; · 0x000000000000881b"}
  vn_139 -->|in 0| op_26
  vn_67 -->|in 1| op_26
  op_26 -->|out| vn_65
  op_27{"op 27 · ZEXT · 0x000000000000881c"}
  vn_48 -->|in 0| op_27
  op_27 -->|out| vn_68
  op_28{"op 28 · | · 0x000000000000881d"}
  vn_65 -->|in 0| op_28
  vn_68 -->|in 1| op_28
  op_28 -->|out| vn_70
  op_29{"op 29 · + · 0x000000000000881e"}
  vn_148 -->|in 0| op_29
  vn_186 -->|in 1| op_29
  op_29 -->|out| vn_73
  op_30{"op 30 · != · 0x000000000000881f"}
  vn_73 -->|in 0| op_30
  vn_78 -->|in 1| op_30
  op_30 -->|out| vn_76
  op_31{"op 31 · goto · 0x0000000000008820"}
  vn_79 -->|in 0| op_31
  vn_76 -->|in 1| op_31
  op_33{"op 33 · store · 0x0000000000008822"}
  vn_83 -->|in 0| op_33
  vn_191 -->|in 1| op_33
  vn_62 -->|in 2| op_33
  op_35{"op 35 · store · 0x0000000000008824"}
  vn_89 -->|in 0| op_35
  vn_86 -->|in 1| op_35
  vn_70 -->|in 2| op_35
  op_37{"op 37 · store · 0x0000000000008826"}
  vn_95 -->|in 0| op_37
  vn_92 -->|in 1| op_37
  vn_142 -->|in 2| op_37
  op_38{"op 38 · copy · 0x0000000000008827"}
  vn_99 -->|in 0| op_38
  op_38 -->|out| vn_98
  op_39{"op 39 · return · 0x0000000000008828"}
  vn_100 -->|in 0| op_39
  vn_98 -->|in 1| op_39
  op_40{"op 40 · - · 0x0000000000008817"}
  vn_39 -->|in 0| op_40
  vn_128 -->|in 1| op_40
  op_40 -->|out| vn_101
  op_42{"op 42 · store · 0x000000000000882a"}
  vn_106 -->|in 0| op_42
  vn_197 -->|in 1| op_42
  vn_108 -->|in 2| op_42
  op_44{"op 44 · store · 0x000000000000882c"}
  vn_112 -->|in 0| op_44
  vn_109 -->|in 1| op_44
  vn_114 -->|in 2| op_44
  op_46{"op 46 · store · 0x000000000000882e"}
  vn_118 -->|in 0| op_46
  vn_115 -->|in 1| op_46
  vn_120 -->|in 2| op_46
  op_47{"op 47 · copy · 0x000000000000882f"}
  vn_122 -->|in 0| op_47
  op_47 -->|out| vn_121
  op_48{"op 48 · return · 0x0000000000008830"}
  vn_123 -->|in 0| op_48
  vn_121 -->|in 1| op_48
  op_49{"op 49 · MULTIEQUAL · 0x0000000000008809"}
  vn_126 -->|in 0| op_49
  vn_27 -->|in 1| op_49
  op_49 -->|out| vn_130
  op_50{"op 50 · MULTIEQUAL · 0x0000000000008809"}
  vn_127 -->|in 0| op_50
  vn_30 -->|in 1| op_50
  op_50 -->|out| vn_133
  op_51{"op 51 · MULTIEQUAL · 0x0000000000008809"}
  vn_9 -->|in 0| op_51
  vn_62 -->|in 1| op_51
  op_51 -->|out| vn_136
  op_52{"op 52 · MULTIEQUAL · 0x0000000000008809"}
  vn_11 -->|in 0| op_52
  vn_70 -->|in 1| op_52
  op_52 -->|out| vn_139
  op_53{"op 53 · MULTIEQUAL · 0x0000000000008818"}
  vn_101 -->|in 0| op_53
  vn_39 -->|in 1| op_53
  op_53 -->|out| vn_142
  op_54{"op 54 · MULTIEQUAL · 0x0000000000008809"}
  vn_202 -->|in 0| op_54
  vn_203 -->|in 1| op_54
  op_54 -->|out| vn_145
  op_55{"op 55 · MULTIEQUAL · 0x0000000000008809"}
  vn_15 -->|in 0| op_55
  vn_73 -->|in 1| op_55
  op_55 -->|out| vn_148
  op_65{"op 65 · -&gt; · 0x0000000000008822"}
  vn_129 -->|in 0| op_65
  vn_190 -->|in 1| op_65
  op_65 -->|out| vn_191
  op_66{"op 66 · -&gt; · 0x0000000000008823"}
  vn_129 -->|in 0| op_66
  vn_192 -->|in 1| op_66
  op_66 -->|out| vn_86
  op_67{"op 67 · -&gt; · 0x0000000000008825"}
  vn_129 -->|in 0| op_67
  vn_194 -->|in 1| op_67
  op_67 -->|out| vn_92
  op_68{"op 68 · -&gt; · 0x000000000000882a"}
  vn_129 -->|in 0| op_68
  vn_196 -->|in 1| op_68
  op_68 -->|out| vn_197
  op_69{"op 69 · -&gt; · 0x000000000000882b"}
  vn_129 -->|in 0| op_69
  vn_198 -->|in 1| op_69
  op_69 -->|out| vn_109
  op_70{"op 70 · -&gt; · 0x000000000000882d"}
  vn_129 -->|in 0| op_70
  vn_200 -->|in 1| op_70
  op_70 -->|out| vn_115
  op_71{"op 71 · copy · 0x0000000000008808"}
  vn_13 -->|in 0| op_71
  op_71 -->|out| vn_202
  op_72{"op 72 · copy · 0x0000000000008820"}
  vn_142 -->|in 0| op_72
  op_72 -->|out| vn_203
  op_73{"op 73 · (cast) · 0x0000000000008811"}
  vn_145 -->|in 0| op_73
  op_73 -->|out| vn_204
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_2 varnode
  class vn_3 varnode
  class vn_9 varnode
  class vn_10 varnode
  class vn_11 varnode
  class vn_12 varnode
  class vn_13 varnode
  class vn_14 varnode
  class vn_15 varnode
  class vn_16 varnode
  class vn_17 varnode
  class vn_18 varnode
  class vn_20 varnode
  class vn_21 varnode
  class vn_23 varnode
  class vn_24 varnode
  class vn_26 varnode
  class vn_27 varnode
  class vn_30 varnode
  class vn_32 varnode
  class vn_36 varnode
  class vn_38 varnode
  class vn_39 varnode
  class vn_42 varnode
  class vn_45 varnode
  class vn_48 varnode
  class vn_53 varnode
  class vn_56 varnode
  class vn_58 varnode
  class vn_59 varnode
  class vn_61 varnode
  class vn_62 varnode
  class vn_65 varnode
  class vn_67 varnode
  class vn_68 varnode
  class vn_70 varnode
  class vn_73 varnode
  class vn_76 varnode
  class vn_78 varnode
  class vn_79 varnode
  class vn_83 varnode
  class vn_86 varnode
  class vn_89 varnode
  class vn_92 varnode
  class vn_95 varnode
  class vn_98 varnode
  class vn_99 varnode
  class vn_100 varnode
  class vn_101 varnode
  class vn_106 varnode
  class vn_108 varnode
  class vn_109 varnode
  class vn_112 varnode
  class vn_114 varnode
  class vn_115 varnode
  class vn_118 varnode
  class vn_120 varnode
  class vn_121 varnode
  class vn_122 varnode
  class vn_123 varnode
  class vn_126 varnode
  class vn_127 varnode
  class vn_128 varnode
  class vn_129 varnode
  class vn_130 varnode
  class vn_133 varnode
  class vn_136 varnode
  class vn_139 varnode
  class vn_142 varnode
  class vn_145 varnode
  class vn_148 varnode
  class vn_186 varnode
  class vn_189 varnode
  class vn_190 varnode
  class vn_191 varnode
  class vn_192 varnode
  class vn_194 varnode
  class vn_196 varnode
  class vn_197 varnode
  class vn_198 varnode
  class vn_200 varnode
  class vn_202 varnode
  class vn_203 varnode
  class vn_204 varnode
  class op_0 operation
  class op_1 operation
  class op_4 operation
  class op_5 operation
  class op_6 operation
  class op_7 operation
  class op_8 operation
  class op_9 operation
  class op_10 operation
  class op_11 operation
  class op_12 operation
  class op_13 operation
  class op_15 operation
  class op_16 operation
  class op_17 operation
  class op_18 operation
  class op_19 operation
  class op_21 operation
  class op_23 operation
  class op_24 operation
  class op_25 operation
  class op_26 operation
  class op_27 operation
  class op_28 operation
  class op_29 operation
  class op_30 operation
  class op_31 operation
  class op_33 operation
  class op_35 operation
  class op_37 operation
  class op_38 operation
  class op_39 operation
  class op_40 operation
  class op_42 operation
  class op_44 operation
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
  class op_65 operation
  class op_66 operation
  class op_67 operation
  class op_68 operation
  class op_69 operation
  class op_70 operation
  class op_71 operation
  class op_72 operation
  class op_73 operation
```

- **Operations:** 54
- **Varnodes:** 85

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 0 | `0x0000000000008800` | `==` | 0 | v128, v2 | v0 |
| 1 | `0x0000000000008801` | `goto` | 0 | v3, v0 | _none_ |
| 4 | `0x0000000000008804` | `copy` | 1 | v10 | v9 |
| 5 | `0x0000000000008805` | `copy` | 1 | v12 | v11 |
| 6 | `0x0000000000008806` | `copy` | 1 | v14 | v13 |
| 7 | `0x0000000000008807` | `copy` | 1 | v16 | v15 |
| 8 | `0x0000000000008808` | `goto` | 1 | v17 | _none_ |
| 9 | `0x0000000000008809` | `>>` | 2 | v130, v20 | v18 |
| 10 | `0x000000000000880a` | `>>` | 2 | v133, v23 | v21 |
| 11 | `0x000000000000880b` | `<<` | 2 | v130, v26 | v24 |
| 12 | `0x000000000000880c` | `\|` | 2 | v24, v21 | v27 |
| 13 | `0x000000000000880d` | `<<` | 2 | v133, v32 | v30 |
| 15 | `0x000000000000880f` | `<<` | 2 | v145, v38 | v36 |
| 16 | `0x0000000000008810` | `\|` | 2 | v36, v18 | v39 |
| 17 | `0x0000000000008811` | `<` | 2 | v204, v189 | v42 |
| 18 | `0x0000000000008812` | `<=` | 2 | v128, v39 | v45 |
| 19 | `0x0000000000008813` | `\|\|` | 2 | v42, v45 | v48 |
| 21 | `0x0000000000008815` | `goto` | 2 | v53, v48 | _none_ |
| 23 | `0x0000000000008818` | `>>` | 4 | v139, v58 | v56 |
| 24 | `0x0000000000008819` | `<<` | 4 | v136, v61 | v59 |
| 25 | `0x000000000000881a` | `\|` | 4 | v59, v56 | v62 |
| 26 | `0x000000000000881b` | `<<` | 4 | v139, v67 | v65 |
| 27 | `0x000000000000881c` | `ZEXT` | 4 | v48 | v68 |
| 28 | `0x000000000000881d` | `\|` | 4 | v65, v68 | v70 |
| 29 | `0x000000000000881e` | `+` | 4 | v148, v186 | v73 |
| 30 | `0x000000000000881f` | `!=` | 4 | v73, v78 | v76 |
| 31 | `0x0000000000008820` | `goto` | 4 | v79, v76 | _none_ |
| 33 | `0x0000000000008822` | `store` | 5 | v83, v191, v62 | _none_ |
| 35 | `0x0000000000008824` | `store` | 5 | v89, v86, v70 | _none_ |
| 37 | `0x0000000000008826` | `store` | 5 | v95, v92, v142 | _none_ |
| 38 | `0x0000000000008827` | `copy` | 5 | v99 | v98 |
| 39 | `0x0000000000008828` | `return` | 5 | v100, v98 | _none_ |
| 40 | `0x0000000000008817` | `-` | 3 | v39, v128 | v101 |
| 42 | `0x000000000000882a` | `store` | 6 | v106, v197, v108 | _none_ |
| 44 | `0x000000000000882c` | `store` | 6 | v112, v109, v114 | _none_ |
| 46 | `0x000000000000882e` | `store` | 6 | v118, v115, v120 | _none_ |
| 47 | `0x000000000000882f` | `copy` | 6 | v122 | v121 |
| 48 | `0x0000000000008830` | `return` | 6 | v123, v121 | _none_ |
| 49 | `0x0000000000008809` | `MULTIEQUAL` | 2 | v126, v27 (0<-b1/out0/in0, 1<-b4/out1/in1) | v130 |
| 50 | `0x0000000000008809` | `MULTIEQUAL` | 2 | v127, v30 (0<-b1/out0/in0, 1<-b4/out1/in1) | v133 |
| 51 | `0x0000000000008809` | `MULTIEQUAL` | 2 | v9, v62 (0<-b1/out0/in0, 1<-b4/out1/in1) | v136 |
| 52 | `0x0000000000008809` | `MULTIEQUAL` | 2 | v11, v70 (0<-b1/out0/in0, 1<-b4/out1/in1) | v139 |
| 53 | `0x0000000000008818` | `MULTIEQUAL` | 4 | v101, v39 (0<-b3/out0/in0, 1<-b2/out0/in1) | v142 |
| 54 | `0x0000000000008809` | `MULTIEQUAL` | 2 | v202, v203 (0<-b1/out0/in0, 1<-b4/out1/in1) | v145 |
| 55 | `0x0000000000008809` | `MULTIEQUAL` | 2 | v15, v73 (0<-b1/out0/in0, 1<-b4/out1/in1) | v148 |
| 65 | `0x0000000000008822` | `->` | 5 | v129, v190 | v191 |
| 66 | `0x0000000000008823` | `->` | 5 | v129, v192 | v86 |
| 67 | `0x0000000000008825` | `->` | 5 | v129, v194 | v92 |
| 68 | `0x000000000000882a` | `->` | 6 | v129, v196 | v197 |
| 69 | `0x000000000000882b` | `->` | 6 | v129, v198 | v109 |
| 70 | `0x000000000000882d` | `->` | 6 | v129, v200 | v115 |
| 71 | `0x0000000000008808` | `copy` | 1 | v13 | v202 |
| 72 | `0x0000000000008820` | `copy` | 4 | v142 | v203 |
| 73 | `0x0000000000008811` | `(cast)` | 2 | v145 | v204 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v0 | `registers:0x00000000000000d8` | 1 bytes | _temporary / unnamed_ | 0 |
| v2 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v3 | `program:0x0000000000008829` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v9 | `registers:0x0000000000000090` | 8 bytes | uVar1 | 4 |
| v10 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v11 | `registers:0x0000000000000098` | 8 bytes | uVar2 | 5 |
| v12 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v13 | `registers:0x00000000000000a0` | 8 bytes | _temporary / unnamed_ | 6 |
| v14 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v15 | `registers:0x00000000000000a8` | 4 bytes | iVar4 | 7 |
| v16 | `const:0x0000000000000080` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v17 | `program:0x0000000000008809` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v18 | `registers:0x00000000000000b0` | 8 bytes | uVar5 | 9 |
| v20 | `const:0x000000000000003f` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v21 | `registers:0x00000000000000b8` | 8 bytes | _temporary / unnamed_ | 10 |
| v23 | `const:0x000000000000003f` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v24 | `registers:0x0000000000000080` | 8 bytes | _temporary / unnamed_ | 11 |
| v26 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v27 | `registers:0x0000000000000080` | 8 bytes | numerator_hi | 12 |
| v30 | `registers:0x0000000000000088` | 8 bytes | numerator_lo | 13 |
| v32 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v36 | `registers:0x00000000000000c8` | 8 bytes | _temporary / unnamed_ | 15 |
| v38 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v39 | `registers:0x00000000000000c8` | 8 bytes | uVar6 | 16 |
| v42 | `registers:0x00000000000000d8` | 1 bytes | _temporary / unnamed_ | 17 |
| v45 | `registers:0x00000000000000d0` | 1 bytes | _temporary / unnamed_ | 18 |
| v48 | `registers:0x00000000000000d0` | 1 bytes | bVar7 | 19 |
| v53 | `program:0x0000000000008817` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v56 | `registers:0x00000000000000b8` | 8 bytes | _temporary / unnamed_ | 23 |
| v58 | `const:0x000000000000003f` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v59 | `registers:0x0000000000000090` | 8 bytes | _temporary / unnamed_ | 24 |
| v61 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v62 | `registers:0x0000000000000090` | 8 bytes | uVar1 | 25 |
| v65 | `registers:0x0000000000000098` | 8 bytes | _temporary / unnamed_ | 26 |
| v67 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v68 | `registers:0x00000000000000b8` | 8 bytes | _temporary / unnamed_ | 27 |
| v70 | `registers:0x0000000000000098` | 8 bytes | uVar2 | 28 |
| v73 | `registers:0x00000000000000a8` | 4 bytes | iVar4 | 29 |
| v76 | `registers:0x00000000000000d8` | 1 bytes | _temporary / unnamed_ | 30 |
| v78 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v79 | `program:0x0000000000008809` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v83 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v86 | `registers:0x00000000000000e0` | 8 bytes | _temporary / unnamed_ | 66 |
| v89 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v92 | `registers:0x00000000000000e0` | 8 bytes | _temporary / unnamed_ | 67 |
| v95 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v98 | `registers:0x0000000000000000` | 1 bytes | _temporary / unnamed_ | 38 |
| v99 | `const:0x0000000000000001` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v100 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v101 | `registers:0x00000000000000a0` | 8 bytes | uVar6 | 40 |
| v106 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v108 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v109 | `registers:0x00000000000000e0` | 8 bytes | _temporary / unnamed_ | 69 |
| v112 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v114 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v115 | `registers:0x00000000000000e0` | 8 bytes | _temporary / unnamed_ | 70 |
| v118 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v120 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v121 | `registers:0x0000000000000000` | 1 bytes | _temporary / unnamed_ | 47 |
| v122 | `const:0x0000000000000000` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v123 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v126 | `registers:0x0000000000000010` | 8 bytes | numerator_hi | _input / undefined_ |
| v127 | `registers:0x0000000000000018` | 8 bytes | numerator_lo | _input / undefined_ |
| v128 | `registers:0x0000000000000020` | 8 bytes | divisor | _input / undefined_ |
| v129 | `registers:0x0000000000000028` | 8 bytes | out | _input / undefined_ |
| v130 | `registers:0x0000000000000080` | 8 bytes | numerator_hi | 49 |
| v133 | `registers:0x0000000000000088` | 8 bytes | numerator_lo | 50 |
| v136 | `registers:0x0000000000000090` | 8 bytes | uVar1 | 51 |
| v139 | `registers:0x0000000000000098` | 8 bytes | uVar2 | 52 |
| v142 | `registers:0x00000000000000a0` | 8 bytes | uVar6 | 53 |
| v145 | `registers:0x00000000000000a0` | 8 bytes | uVar3 | 54 |
| v148 | `registers:0x00000000000000a8` | 4 bytes | iVar4 | 55 |
| v186 | `const:0x00000000ffffffff` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v189 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v190 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v191 | `unique:0x0000000010000014` | 8 bytes | _temporary / unnamed_ | 65 |
| v192 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v194 | `const:0x0000000000000010` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v196 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v197 | `unique:0x000000001000002c` | 8 bytes | _temporary / unnamed_ | 68 |
| v198 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v200 | `const:0x0000000000000010` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v202 | `unique:0x0000000010000044` | 8 bytes | uVar3 | 71 |
| v203 | `unique:0x000000001000004c` | 8 bytes | uVar3 | 72 |
| v204 | `unique:0x0000000010000054` | 8 bytes | _temporary / unnamed_ | 73 |

#### Native High P-Code listing

```text
Div128 * = A3(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x81)
bool = V208:1(0x00008812:12) implied (consumed=0xff) (internal=<native-object-address>) (create=0x2d)
bool = V208:1(0x00008813:13) mapped (consumed=0xff) (internal=<native-object-address>) (create=0x30)
bool = V216:1(0x00008800:0) implied (consumed=0xff) (internal=<native-object-address>) (create=0x0)
bool = V216:1(0x00008811:11) implied (consumed=0xff) (internal=<native-object-address>) (create=0x2a)
bool = V216:1(0x0000881f:1e) implied (consumed=0xff) (internal=<native-object-address>) (create=0x4c)
code() = p0x00008809:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x11)
code() = p0x00008809:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x4f)
code() = p0x00008817:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x35)
code() = p0x00008829:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x3)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4e)
int4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1a)
int4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x20)
int4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x26)
int4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3d)
int4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x43)
int4 = #0x3f:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x14)
int4 = #0x3f:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x17)
int4 = #0x3f:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3a)
int4 = #0x80:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x10)
int4 = #0xffffffff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0xba)
int4 = V168:4(0x00008807:7) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0xf)
int4 = V168:4(0x00008809:37) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x94)
int4 = V168:4(0x0000881e:1d) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x49)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xbd)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xbe)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc4)
int8 = #0x10 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc2)
int8 = #0x10 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc8)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc0)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc6)
int8 = u0x10000054(0x00008811:49) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xcc)
uint64_t *+0[Div128] = u0x10000014(0x00008822:41) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xbf)
uint64_t *+0[Div128] = u0x1000002c(0x0000882a:44) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc5)
uint64_t *+16[Div128] = V224(0x00008825:43) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5c)
uint64_t *+16[Div128] = V224(0x0000882d:46) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x73)
uint64_t *+8[Div128] = V224(0x00008823:42) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x56)
uint64_t *+8[Div128] = V224(0x0000882b:45) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6d)
uint64_t = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2)
uint64_t = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6c)
uint64_t = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x72)
uint64_t = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x78)
uint64_t = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe)
uint64_t = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7e)
uint64_t = A1(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7f)
uint64_t = A2(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x80)
uint64_t = V128(0x0000880b:b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x18)
uint64_t = V160(0x00008806:6) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd)
uint64_t = V160(0x00008809:36) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x91)
uint64_t = V160(0x00008817:28) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x65)
uint64_t = V160(0x00008818:35) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8e)
uint64_t = V184(0x0000880a:a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x15)
uint64_t = V200(0x0000880f:f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x24)
uint64_t = u0x10000044(0x00008808:47) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xca)
uint64_t = u0x1000004c(0x00008820:48) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xcb)
uint8 = #0x0 (consumed=0x7fffffffffffffff) (internal=<native-object-address>) (create=0xa)
uint8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc)
uint8 = V128(0x00008809:31) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x82)
uint8 = V128(0x0000880c:c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1b)
uint8 = V136(0x00008809:32) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x85)
uint8 = V136(0x0000880d:d) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e)
uint8 = V144(0x00008804:4) mapped (consumed=0x7fffffffffffffff) (internal=<native-object-address>) (create=0x9)
uint8 = V144(0x00008809:33) (consumed=0x7fffffffffffffff) (internal=<native-object-address>) (create=0x88)
uint8 = V144(0x00008819:18) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3b)
uint8 = V144(0x0000881a:19) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3e)
uint8 = V152(0x00008805:5) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb)
uint8 = V152(0x00008809:34) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8b)
uint8 = V152(0x0000881b:1a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x41)
uint8 = V152(0x0000881d:1c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x46)
uint8 = V176(0x00008809:9) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x12)
uint8 = V184(0x00008818:17) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x38)
uint8 = V184(0x0000881c:1b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x44)
uint8 = V200(0x00008810:10) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x27)
xunknown1 = #0x0:1 (consumed=0xff) (internal=<native-object-address>) (create=0x7a)
xunknown1 = #0x1:1 (consumed=0xff) (internal=<native-object-address>) (create=0x63)
xunknown1 = RRET:1(0x00008827:26) implied (consumed=0xff) (internal=<native-object-address>) (create=0x62)
xunknown1 = RRET:1(0x0000882f:2f) implied (consumed=0xff) (internal=<native-object-address>) (create=0x79)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x64)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x53)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x59)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5f)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6a)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x70)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x76)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c
struct Div128 { uint64_t quotient_hi; uint64_t quotient_lo; uint64_t remainder; };

uint8_t generic_lowpcode_cc
divide_128_by_64(uint64_t numerator_hi,uint64_t numerator_lo,uint64_t divisor,Div128 * out)

{
  uint8 uVar1;
  uint8 uVar2;
  uint64_t uVar3;
  int4 iVar4;
  uint8 uVar5;
  uint64_t uVar6;
  bool bVar7;

  if (divisor == 0) {
    out->quotient_hi = 0;
    out->quotient_lo = 0;
    out->remainder = 0;
    return 0;
  }
  uVar1 = 0;
  uVar2 = 0;
  iVar4 = 0x80;
  uVar3 = 0;
  do {
    uVar5 = numerator_hi >> 0x3f;
    numerator_hi = numerator_hi << 1 | numerator_lo >> 0x3f;
    numerator_lo = numerator_lo << 1;
    uVar6 = uVar3 << 1 | uVar5;
    bVar7 = (int8)uVar3 < 0 || divisor <= uVar6;
    if (bVar7) {
      uVar6 = uVar6 - divisor;
    }
    uVar1 = uVar1 << 1 | uVar2 >> 0x3f;
    uVar2 = uVar2 << 1 | (uint8)bVar7;
    iVar4 = iVar4 + -1;
    uVar3 = uVar6;
  } while (iVar4 != 0);
  out->quotient_hi = uVar1;
  out->quotient_lo = uVar2;
  out->remainder = uVar6;
  return 1;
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
Div128 * = A3(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x81)
bool = V208:1(0x00008812:12) implied (consumed=0xff) (internal=<native-object-address>) (create=0x2d)
bool = V208:1(0x00008813:13) mapped (consumed=0xff) (internal=<native-object-address>) (create=0x30)
bool = V216:1(0x00008800:0) implied (consumed=0xff) (internal=<native-object-address>) (create=0x0)
bool = V216:1(0x00008811:11) implied (consumed=0xff) (internal=<native-object-address>) (create=0x2a)
bool = V216:1(0x0000881f:1e) implied (consumed=0xff) (internal=<native-object-address>) (create=0x4c)
code() = p0x00008809:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x11)
code() = p0x00008809:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x4f)
code() = p0x00008817:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x35)
code() = p0x00008829:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x3)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x4e)
int4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1a)
int4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x20)
int4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x26)
int4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3d)
int4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x43)
int4 = #0x3f:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x14)
int4 = #0x3f:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x17)
int4 = #0x3f:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3a)
int4 = #0x80:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x10)
int4 = #0xffffffff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0xba)
int4 = V168:4(0x00008807:7) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0xf)
int4 = V168:4(0x00008809:37) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x94)
int4 = V168:4(0x0000881e:1d) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x49)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xbd)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xbe)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc4)
int8 = #0x10 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc2)
int8 = #0x10 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc8)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc0)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc6)
int8 = u0x10000054(0x00008811:49) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xcc)
uint64_t *+0[Div128] = u0x10000014(0x00008822:41) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xbf)
uint64_t *+0[Div128] = u0x1000002c(0x0000882a:44) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc5)
uint64_t *+16[Div128] = V224(0x00008825:43) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5c)
uint64_t *+16[Div128] = V224(0x0000882d:46) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x73)
uint64_t *+8[Div128] = V224(0x00008823:42) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x56)
uint64_t *+8[Div128] = V224(0x0000882b:45) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6d)
uint64_t = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2)
uint64_t = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6c)
uint64_t = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x72)
uint64_t = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x78)
uint64_t = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe)
uint64_t = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7e)
uint64_t = A1(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7f)
uint64_t = A2(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x80)
uint64_t = V128(0x0000880b:b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x18)
uint64_t = V160(0x00008806:6) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd)
uint64_t = V160(0x00008809:36) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x91)
uint64_t = V160(0x00008817:28) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x65)
uint64_t = V160(0x00008818:35) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8e)
uint64_t = V184(0x0000880a:a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x15)
uint64_t = V200(0x0000880f:f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x24)
uint64_t = u0x10000044(0x00008808:47) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xca)
uint64_t = u0x1000004c(0x00008820:48) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xcb)
uint8 = #0x0 (consumed=0x7fffffffffffffff) (internal=<native-object-address>) (create=0xa)
uint8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc)
uint8 = V128(0x00008809:31) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x82)
uint8 = V128(0x0000880c:c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1b)
uint8 = V136(0x00008809:32) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x85)
uint8 = V136(0x0000880d:d) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e)
uint8 = V144(0x00008804:4) mapped (consumed=0x7fffffffffffffff) (internal=<native-object-address>) (create=0x9)
uint8 = V144(0x00008809:33) (consumed=0x7fffffffffffffff) (internal=<native-object-address>) (create=0x88)
uint8 = V144(0x00008819:18) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3b)
uint8 = V144(0x0000881a:19) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3e)
uint8 = V152(0x00008805:5) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb)
uint8 = V152(0x00008809:34) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8b)
uint8 = V152(0x0000881b:1a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x41)
uint8 = V152(0x0000881d:1c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x46)
uint8 = V176(0x00008809:9) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x12)
uint8 = V184(0x00008818:17) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x38)
uint8 = V184(0x0000881c:1b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x44)
uint8 = V200(0x00008810:10) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x27)
xunknown1 = #0x0:1 (consumed=0xff) (internal=<native-object-address>) (create=0x7a)
xunknown1 = #0x1:1 (consumed=0xff) (internal=<native-object-address>) (create=0x63)
xunknown1 = RRET:1(0x00008827:26) implied (consumed=0xff) (internal=<native-object-address>) (create=0x62)
xunknown1 = RRET:1(0x0000882f:2f) implied (consumed=0xff) (internal=<native-object-address>) (create=0x79)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x64)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x53)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x59)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5f)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6a)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x70)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x76)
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

