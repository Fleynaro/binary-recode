# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeAdvancedHiddenStructureReturnJoinWithNoReturnExit`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeAdvancedHiddenStructureReturnJoinWithNoReturnExit

> Conditional hidden structure returns share a join while fatal exits remain terminal.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeAdvancedHiddenStructureReturnJoinWithNoReturnExit` |
| Entry | `0x0000000000009c00` |
| Function interval (end exclusive) | `[0x0000000000009c00, 0x0000000000009c40)` |
| Input size | 64 P-Code operations |
| Provider source records | 64 |
| Direct Low P-Code operations | 64 |
| Native SSA operations / Varnodes | 68 / 113 |
| CFG blocks | 1 |
| Input context | Direct generic 64-bit P-Code provider; Sleigh was bypassed |
| C output size | 944 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000009c00`
- **Function interval (end exclusive):** `[0x0000000000009c00, 0x0000000000009c40)`
- **Provider context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000009c00`

```text
registers:0x0000000000000008:8 = INT_SUB(registers:0x0000000000000008:8, const:0x0000000000000030:8)
```

#### Source address `0x0000000000009c01`

```text
registers:0x0000000000000080:8 = COPY(registers:0x0000000000000008:8)
```

#### Source address `0x0000000000009c02`

```text
registers:0x0000000000000088:8 = INT_ADD(registers:0x0000000000000080:8, const:0x0000000000000020:8)
```

#### Source address `0x0000000000009c03`

```text
STORE<data>(registers:0x0000000000000088:8, registers:0x0000000000000010:8)
```

#### Source address `0x0000000000009c04`

```text
registers:0x0000000000000088:8 = INT_ADD(registers:0x0000000000000080:8, const:0x0000000000000018:8)
```

#### Source address `0x0000000000009c05`

```text
STORE<data>(registers:0x0000000000000088:8, registers:0x0000000000000018:1)
```

#### Source address `0x0000000000009c06`

```text
registers:0x0000000000000098:8 = LOAD<data>(registers:0x0000000000000010:8)
```

#### Source address `0x0000000000009c07`

```text
registers:0x0000000000000088:8 = INT_ADD(registers:0x0000000000000080:8, const:0x0000000000000028:8)
```

#### Source address `0x0000000000009c08`

```text
STORE<data>(registers:0x0000000000000088:8, registers:0x0000000000000098:8)
```

#### Source address `0x0000000000009c09`

```text
registers:0x00000000000000a0:1 = INT_NOTEQUAL(registers:0x0000000000000020:1, const:0x0000000000000000:1)
```

#### Source address `0x0000000000009c0a`

```text
CBRANCH(program:0x0000000000009c19:8, registers:0x00000000000000a0:1)
```

#### Source address `0x0000000000009c0b`

```text
registers:0x0000000000000080:8 = COPY(registers:0x0000000000000008:8)
```

#### Source address `0x0000000000009c0c`

```text
registers:0x0000000000000010:8 = COPY(registers:0x0000000000000080:8)
```

#### Source address `0x0000000000009c0d`

```text
registers:0x0000000000000088:8 = INT_ADD(registers:0x0000000000000080:8, const:0x0000000000000020:8)
```

#### Source address `0x0000000000009c0e`

```text
registers:0x0000000000000090:8 = LOAD<data>(registers:0x0000000000000088:8)
```

#### Source address `0x0000000000009c0f`

```text
registers:0x0000000000000018:8 = COPY(registers:0x0000000000000090:8)
```

#### Source address `0x0000000000009c10`

```text
registers:0x0000000000000088:8 = INT_ADD(registers:0x0000000000000080:8, const:0x0000000000000028:8)
```

#### Source address `0x0000000000009c11`

```text
registers:0x0000000000000098:8 = LOAD<data>(registers:0x0000000000000088:8)
```

#### Source address `0x0000000000009c12`

```text
registers:0x0000000000000020:8 = COPY(registers:0x0000000000000098:8)
```

#### Source address `0x0000000000009c13`

```text
registers:0x0000000000000088:8 = INT_ADD(registers:0x0000000000000080:8, const:0x0000000000000018:8)
```

#### Source address `0x0000000000009c14`

```text
registers:0x00000000000000e8:1 = LOAD<data>(registers:0x0000000000000088:8)
```

#### Source address `0x0000000000009c15`

```text
registers:0x00000000000000e0:8 = INT_SEXT(registers:0x00000000000000e8:1)
```

#### Source address `0x0000000000009c16`

```text
registers:0x0000000000000028:4 = COPY(registers:0x00000000000000e0:8)
```

#### Source address `0x0000000000009c17`

```text
CALL(program:0x000000000000a500:8)
```

#### Source address `0x0000000000009c18`

```text
BRANCH(program:0x0000000000009c26:8)
```

#### Source address `0x0000000000009c19`

```text
registers:0x0000000000000080:8 = COPY(registers:0x0000000000000008:8)
```

#### Source address `0x0000000000009c1a`

```text
registers:0x0000000000000010:8 = COPY(registers:0x0000000000000080:8)
```

#### Source address `0x0000000000009c1b`

```text
registers:0x0000000000000088:8 = INT_ADD(registers:0x0000000000000080:8, const:0x0000000000000020:8)
```

#### Source address `0x0000000000009c1c`

```text
registers:0x0000000000000090:8 = LOAD<data>(registers:0x0000000000000088:8)
```

#### Source address `0x0000000000009c1d`

```text
registers:0x0000000000000018:8 = COPY(registers:0x0000000000000090:8)
```

#### Source address `0x0000000000009c1e`

```text
registers:0x0000000000000088:8 = INT_ADD(registers:0x0000000000000080:8, const:0x0000000000000028:8)
```

#### Source address `0x0000000000009c1f`

```text
registers:0x0000000000000098:8 = LOAD<data>(registers:0x0000000000000088:8)
```

#### Source address `0x0000000000009c20`

```text
registers:0x0000000000000020:8 = COPY(registers:0x0000000000000098:8)
```

#### Source address `0x0000000000009c21`

```text
registers:0x0000000000000088:8 = INT_ADD(registers:0x0000000000000080:8, const:0x0000000000000018:8)
```

#### Source address `0x0000000000009c22`

```text
registers:0x00000000000000e8:1 = LOAD<data>(registers:0x0000000000000088:8)
```

#### Source address `0x0000000000009c23`

```text
registers:0x00000000000000e0:8 = INT_SEXT(registers:0x00000000000000e8:1)
```

#### Source address `0x0000000000009c24`

```text
registers:0x0000000000000028:4 = COPY(registers:0x00000000000000e0:8)
```

#### Source address `0x0000000000009c25`

```text
CALL(program:0x000000000000a600:8)
```

#### Source address `0x0000000000009c26`

```text
registers:0x0000000000000080:8 = COPY(registers:0x0000000000000008:8)
```

#### Source address `0x0000000000009c27`

```text
registers:0x0000000000000088:8 = INT_ADD(registers:0x0000000000000080:8, const:0x0000000000000020:8)
```

#### Source address `0x0000000000009c28`

```text
registers:0x0000000000000090:8 = LOAD<data>(registers:0x0000000000000088:8)
```

#### Source address `0x0000000000009c29`

```text
registers:0x0000000000000088:8 = INT_ADD(registers:0x0000000000000080:8, const:0x0000000000000028:8)
```

#### Source address `0x0000000000009c2a`

```text
registers:0x0000000000000098:8 = LOAD<data>(registers:0x0000000000000088:8)
```

#### Source address `0x0000000000009c2b`

```text
registers:0x0000000000000088:8 = INT_ADD(registers:0x0000000000000080:8, const:0x0000000000000010:8)
```

#### Source address `0x0000000000009c2c`

```text
registers:0x00000000000000a8:4 = LOAD<data>(registers:0x0000000000000088:8)
```

#### Source address `0x0000000000009c2d`

```text
registers:0x00000000000000a0:1 = INT_EQUAL(registers:0x00000000000000a8:4, const:0x00000000000000ff:4)
```

#### Source address `0x0000000000009c2e`

```text
CBRANCH(program:0x0000000000009c3d:8, registers:0x00000000000000a0:1)
```

#### Source address `0x0000000000009c2f`

```text
registers:0x00000000000000b0:8 = LOAD<data>(registers:0x0000000000000080:8)
```

#### Source address `0x0000000000009c30`

```text
registers:0x0000000000000088:8 = INT_ADD(registers:0x0000000000000080:8, const:0x0000000000000008:8)
```

#### Source address `0x0000000000009c31`

```text
registers:0x00000000000000b8:8 = LOAD<data>(registers:0x0000000000000088:8)
```

#### Source address `0x0000000000009c32`

```text
registers:0x0000000000000088:8 = INT_ADD(registers:0x0000000000000080:8, const:0x0000000000000014:8)
```

#### Source address `0x0000000000009c33`

```text
registers:0x00000000000000c0:1 = LOAD<data>(registers:0x0000000000000088:8)
```

#### Source address `0x0000000000009c34`

```text
registers:0x00000000000000c8:8 = INT_SEXT(registers:0x00000000000000c0:1)
```

#### Source address `0x0000000000009c35`

```text
registers:0x00000000000000d0:8 = LOAD<data>(registers:0x0000000000000090:8)
```

#### Source address `0x0000000000009c36`

```text
registers:0x00000000000000d8:8 = INT_XOR(registers:0x0000000000000098:8, registers:0x00000000000000d0:8)
```

#### Source address `0x0000000000009c37`

```text
registers:0x00000000000000d8:8 = INT_XOR(registers:0x00000000000000d8:8, registers:0x00000000000000b0:8)
```

#### Source address `0x0000000000009c38`

```text
registers:0x00000000000000d8:8 = INT_XOR(registers:0x00000000000000d8:8, registers:0x00000000000000b8:8)
```

#### Source address `0x0000000000009c39`

```text
registers:0x00000000000000d8:8 = INT_XOR(registers:0x00000000000000d8:8, registers:0x00000000000000c8:8)
```

#### Source address `0x0000000000009c3a`

```text
registers:0x0000000000000008:8 = INT_ADD(registers:0x0000000000000008:8, const:0x0000000000000030:8)
```

#### Source address `0x0000000000009c3b`

```text
registers:0x0000000000000000:8 = COPY(registers:0x00000000000000d8:8)
```

#### Source address `0x0000000000009c3c`

```text
RETURN(const:0x0000000000000000:8)
```

#### Source address `0x0000000000009c3d`

```text
CALL(program:0x000000000000a700:8)
```

#### Source address `0x0000000000009c3e`

```text
STORE<data>(const:0x0000000000003300:8, const:0x0000000000000001:1)
```

#### Source address `0x0000000000009c3f`

```text
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint64_t |
| Calling convention | generic_lowpcode_cc |
| Full prototype | uint64_t generic_lowpcode_cc (FactoryRecord * input @ registers:0x0000000000000010:8, int8_t tag @ registers:0x0000000000000018:1, uint8_t choose @ registers:0x0000000000000020:1) → registers:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| input | FactoryRecord * | `registers:0x0000000000000010:8` |
| tag | int8_t | `registers:0x0000000000000018:1` |
| choose | uint8_t | `registers:0x0000000000000020:1` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| FactoryRecord | 24 bytes | structure | false | struct FactoryRecord { uint64_t lo; uint64_t hi; uint32_t status; int8_t tag; };<br/>lo @ +0x0; uint64_t<br/>hi @ +0x8; uint64_t<br/>status @ +0x10; uint32<br/>tag @ +0x14; int8_t |
| FactoryRecord * | 8 bytes | pointer | false | Element type: FactoryRecord |
| int8_t | 1 bytes | signed integer | true | _no additional definition_ |
| uint32 | 4 bytes | unsigned integer | false | _no additional definition_ |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |
| uint8_t | 1 bytes | unsigned integer | false | _no additional definition_ |

## Low P-Code (direct provider input)

This is the canonical provider input before native high-level analysis.

```text
0
Basic Block 0 0x00009c00-0x00009c0a
0x00009c00:0:	SP(0x00009c00:0) = SP(free) - #0x30
0x00009c01:1:	V128(0x00009c01:1) = SP(free)
0x00009c02:2:	V136(0x00009c02:2) = V128(free) + #0x20
0x00009c03:3:	*(data,V136(free)) = A0(free)
0x00009c04:4:	V136(0x00009c04:4) = V128(free) + #0x18
0x00009c05:5:	*(data,V136(free)) = A1:1(free)
0x00009c06:6:	V152(0x00009c06:6) = *(data,A0(free))
0x00009c07:7:	V136(0x00009c07:7) = V128(free) + #0x28
0x00009c08:8:	*(data,V136(free)) = V152(free)
0x00009c09:9:	V160:1(0x00009c09:9) = A2:1(free) != #0x0:1
0x00009c0a:a:	goto Block_0:0x00009c19 if (V160:1(free) != 0) else Block_0:0x00009c0b
Basic Block 0 0x00009c0b-0x00009c18
0x00009c0b:b:	V128(0x00009c0b:b) = SP(free)
0x00009c0c:c:	A0(0x00009c0c:c) = V128(free)
0x00009c0d:d:	V136(0x00009c0d:d) = V128(free) + #0x20
0x00009c0e:e:	V144(0x00009c0e:e) = *(data,V136(free))
0x00009c0f:f:	A1(0x00009c0f:f) = V144(free)
0x00009c10:10:	V136(0x00009c10:10) = V128(free) + #0x28
0x00009c11:11:	V152(0x00009c11:11) = *(data,V136(free))
0x00009c12:12:	A2(0x00009c12:12) = V152(free)
0x00009c13:13:	V136(0x00009c13:13) = V128(free) + #0x18
0x00009c14:14:	V232:1(0x00009c14:14) = *(data,V136(free))
0x00009c15:15:	V224(0x00009c15:15) = SEXT18(V232:1(free))
0x00009c16:16:	A3:4(0x00009c16:16) = V224(free)
0x00009c17:17:	call fmake_zero(free)
0x00009c18:18:	goto Block_0:0x00009c26
Basic Block 0 0x00009c26-0x00009c2e
0x00009c26:19:	V128(0x00009c26:19) = SP(free)
0x00009c27:1a:	V136(0x00009c27:1a) = V128(free) + #0x20
0x00009c28:1b:	V144(0x00009c28:1b) = *(data,V136(free))
0x00009c29:1c:	V136(0x00009c29:1c) = V128(free) + #0x28
0x00009c2a:1d:	V152(0x00009c2a:1d) = *(data,V136(free))
0x00009c2b:1e:	V136(0x00009c2b:1e) = V128(free) + #0x10
0x00009c2c:1f:	V168:4(0x00009c2c:1f) = *(data,V136(free))
0x00009c2d:20:	V160:1(0x00009c2d:20) = V168:4(free) == #0xff:4
0x00009c2e:21:	goto Block_0:0x00009c3d if (V160:1(free) != 0) else Block_0:0x00009c2f
Basic Block 0 0x00009c2f-0x00009c3c
0x00009c2f:22:	V176(0x00009c2f:22) = *(data,V128(free))
0x00009c30:23:	V136(0x00009c30:23) = V128(free) + #0x8
0x00009c31:24:	V184(0x00009c31:24) = *(data,V136(free))
0x00009c32:25:	V136(0x00009c32:25) = V128(free) + #0x14
0x00009c33:26:	V192:1(0x00009c33:26) = *(data,V136(free))
0x00009c34:27:	V200(0x00009c34:27) = SEXT18(V192:1(free))
0x00009c35:28:	V208(0x00009c35:28) = *(data,V144(free))
0x00009c36:29:	V216(0x00009c36:29) = V152(free) ^ V208(free)
0x00009c37:2a:	V216(0x00009c37:2a) = V216(free) ^ V176(free)
0x00009c38:2b:	V216(0x00009c38:2b) = V216(free) ^ V184(free)
0x00009c39:2c:	V216(0x00009c39:2c) = V216(free) ^ V200(free)
0x00009c3a:2d:	SP(0x00009c3a:2d) = SP(free) + #0x30
0x00009c3b:2e:	RRET(0x00009c3b:2e) = V216(free)
0x00009c3c:2f:	return(#0x0)
Basic Block 0 0x00009c3d-0x00009c3d
0x00009c3d:30:	call ffatal(free)
0x00009c3d:31:	return(#0x1:4)
Basic Block 0 0x00009c19-0x00009c25
0x00009c19:32:	V128(0x00009c19:32) = SP(free)
0x00009c1a:33:	A0(0x00009c1a:33) = V128(free)
0x00009c1b:34:	V136(0x00009c1b:34) = V128(free) + #0x20
0x00009c1c:35:	V144(0x00009c1c:35) = *(data,V136(free))
0x00009c1d:36:	A1(0x00009c1d:36) = V144(free)
0x00009c1e:37:	V136(0x00009c1e:37) = V128(free) + #0x28
0x00009c1f:38:	V152(0x00009c1f:38) = *(data,V136(free))
0x00009c20:39:	A2(0x00009c20:39) = V152(free)
0x00009c21:3a:	V136(0x00009c21:3a) = V128(free) + #0x18
0x00009c22:3b:	V232:1(0x00009c22:3b) = *(data,V136(free))
0x00009c23:3c:	V224(0x00009c23:3c) = SEXT18(V232:1(free))
0x00009c24:3d:	A3:4(0x00009c24:3d) = V224(free)
0x00009c25:3e:	call fmake_one(free)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000009c00–0x0000000000009c3f · 64 instructions&lt;br/&gt;LOW_PCODE RETURN"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000009c00–0x0000000000009c3f` | 64 | `LOW_PCODE RETURN` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  If (no exit) block 0
    List block 0
      If/else block 0
        Basic Block 0 0x00009c00-0x00009c0a
        Basic Block 2 0x00009c0b-0x00009c18
        Basic Block 1 0x00009c19-0x00009c25
      Basic Block 3 0x00009c26-0x00009c2e
    Basic Block 4 0x00009c3d-0x00009c3d
    Basic Block 5 0x00009c2f-0x00009c3c
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000009c00"]
  high_block_1["High block 1 · 0x0000000000009c19"]
  high_block_2["High block 2 · 0x0000000000009c0b"]
  high_block_3["High block 3 · 0x0000000000009c26"]
  high_block_4["High block 4 · 0x0000000000009c3d"]
  high_block_5["High block 5 · 0x0000000000009c2f"]
  high_block_0 -->|"out 0 / in 0"| high_block_1
  high_block_0 -->|"out 1 / in 0"| high_block_2
  high_block_1 -->|"out 0 / in 1"| high_block_3
  high_block_2 -->|"out 0 / in 0"| high_block_3
  high_block_3 -->|"out 0 / in 0"| high_block_5
  high_block_3 -->|"out 1 / in 0"| high_block_4
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `program` | `0x0000000000009c00` |
| 1 | `program` | `0x0000000000009c19` |
| 2 | `program` | `0x0000000000009c0b` |
| 3 | `program` | `0x0000000000009c26` |
| 4 | `program` | `0x0000000000009c3d` |
| 5 | `program` | `0x0000000000009c2f` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 1 | 0 | 0 | _none_ |
| 0 | 2 | 1 | 0 | _none_ |
| 1 | 3 | 0 | 1 | _none_ |
| 2 | 3 | 0 | 0 | _none_ |
| 3 | 5 | 0 | 0 | _none_ |
| 3 | 4 | 1 | 0 | _none_ |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_17["v17 · registers:0x0000000000000098 · 8 bytes · uStack_8"]
  vn_18["v18 · const:native_object_1 · 8 bytes"]
  vn_26["v26 · registers:0x00000000000000a0 · 1 bytes"]
  vn_28["v28 · const:0x0000000000000000 · 1 bytes"]
  vn_29["v29 · program:0x0000000000009c19 · 1 bytes"]
  vn_57["v57 · registers:0x00000000000000e0 · 8 bytes"]
  vn_62["v62 · fspec:native_object_2 · 8 bytes"]
  vn_63["v63 · program:0x0000000000009c26 · 1 bytes"]
  vn_66["v66 · registers:0x0000000000000088 · 8 bytes"]
  vn_69["v69 · registers:0x0000000000000090 · 8 bytes"]
  vn_70["v70 · const:native_object_1 · 8 bytes"]
  vn_72["v72 · registers:0x0000000000000088 · 8 bytes"]
  vn_75["v75 · registers:0x0000000000000098 · 8 bytes"]
  vn_76["v76 · const:native_object_1 · 8 bytes"]
  vn_78["v78 · registers:0x0000000000000088 · 8 bytes"]
  vn_81["v81 · registers:0x00000000000000a8 · 4 bytes"]
  vn_82["v82 · const:native_object_1 · 8 bytes"]
  vn_84["v84 · registers:0x00000000000000a0 · 1 bytes"]
  vn_86["v86 · const:0x00000000000000ff · 4 bytes"]
  vn_87["v87 · program:0x0000000000009c3d · 1 bytes"]
  vn_89["v89 · registers:0x00000000000000b0 · 8 bytes"]
  vn_90["v90 · const:native_object_1 · 8 bytes"]
  vn_92["v92 · registers:0x0000000000000088 · 8 bytes"]
  vn_95["v95 · registers:0x00000000000000b8 · 8 bytes"]
  vn_96["v96 · const:native_object_1 · 8 bytes"]
  vn_98["v98 · registers:0x0000000000000088 · 8 bytes"]
  vn_100["v100 · const:0x0000000000000014 · 8 bytes"]
  vn_101["v101 · registers:0x00000000000000c0 · 1 bytes"]
  vn_102["v102 · const:native_object_1 · 8 bytes"]
  vn_104["v104 · registers:0x00000000000000c8 · 8 bytes"]
  vn_106["v106 · registers:0x00000000000000d0 · 8 bytes"]
  vn_107["v107 · const:native_object_1 · 8 bytes"]
  vn_109["v109 · registers:0x00000000000000d8 · 8 bytes"]
  vn_112["v112 · registers:0x00000000000000d8 · 8 bytes"]
  vn_115["v115 · registers:0x00000000000000d8 · 8 bytes"]
  vn_118["v118 · registers:0x00000000000000d8 · 8 bytes"]
  vn_124["v124 · registers:0x0000000000000000 · 8 bytes"]
  vn_126["v126 · const:0x0000000000000000 · 8 bytes"]
  vn_128["v128 · fspec:native_object_3 · 8 bytes"]
  vn_129["v129 · const:0x0000000000000001 · 4 bytes"]
  vn_156["v156 · registers:0x00000000000000e0 · 8 bytes"]
  vn_161["v161 · fspec:native_object_4 · 8 bytes"]
  vn_163["v163 · registers:0x0000000000000010 · 8 bytes · input"]
  vn_164["v164 · registers:0x0000000000000018 · 1 bytes · tag"]
  vn_165["v165 · registers:0x0000000000000020 · 1 bytes · choose"]
  vn_187["v187 · registers:0x0000000000000008 · 8 bytes · pFVar2"]
  vn_188["v188 · iop:native_object_5 · 8 bytes"]
  vn_190["v190 · registers:0x0000000000000008 · 8 bytes · pFVar1"]
  vn_191["v191 · iop:native_object_6 · 8 bytes"]
  vn_195["v195 · registers:0x0000000000000008 · 8 bytes · pFVar2"]
  vn_422["v422 · registers:0x0000000000000008 · 8 bytes · in_SP"]
  vn_455["v455 · stack:0xffffffffffffffe8 · 1 bytes · iStack_18"]
  vn_456["v456 · iop:native_object_5 · 8 bytes"]
  vn_458["v458 · stack:0xffffffffffffffe8 · 1 bytes · iStack_18"]
  vn_459["v459 · iop:native_object_6 · 8 bytes"]
  vn_461["v461 · stack:0xffffffffffffffe8 · 1 bytes · iStack_18"]
  vn_462["v462 · iop:native_object_7 · 8 bytes"]
  vn_475["v475 · stack:0xffffffffffffffe8 · 1 bytes · iStack_18"]
  vn_479["v479 · stack:0xfffffffffffffff0 · 8 bytes · pFStack_10"]
  vn_480["v480 · iop:native_object_5 · 8 bytes"]
  vn_482["v482 · stack:0xfffffffffffffff0 · 8 bytes · pFStack_10"]
  vn_483["v483 · iop:native_object_6 · 8 bytes"]
  vn_485["v485 · stack:0xfffffffffffffff0 · 8 bytes · pFStack_10"]
  vn_486["v486 · iop:native_object_7 · 8 bytes"]
  vn_499["v499 · stack:0xfffffffffffffff0 · 8 bytes · pFStack_10"]
  vn_503["v503 · stack:0xfffffffffffffff8 · 8 bytes · uStack_8"]
  vn_504["v504 · iop:native_object_5 · 8 bytes"]
  vn_506["v506 · stack:0xfffffffffffffff8 · 8 bytes · uStack_8"]
  vn_507["v507 · iop:native_object_6 · 8 bytes"]
  vn_509["v509 · stack:0xfffffffffffffff8 · 8 bytes · uStack_8"]
  vn_510["v510 · iop:native_object_7 · 8 bytes"]
  vn_523["v523 · stack:0xfffffffffffffff8 · 8 bytes · uStack_8"]
  vn_526["v526 · registers:0x0000000000000008 · 8 bytes · pFVar2"]
  vn_528["v528 · registers:0x0000000000000008 · 8 bytes · pFVar1"]
  vn_530["v530 · registers:0x0000000000000008 · 8 bytes"]
  vn_532["v532 · registers:0x0000000000000008 · 8 bytes"]
  vn_534["v534 · const:0xffffffffffffffd0 · 8 bytes"]
  vn_536["v536 · const:0xffffffffffffffd0 · 8 bytes"]
  vn_538["v538 · const:0xffffffffffffffd0 · 8 bytes"]
  vn_540["v540 · const:0xffffffffffffffd0 · 8 bytes"]
  vn_542["v542 · const:0x0000000000000000 · 8 bytes"]
  vn_543["v543 · unique:0x0000000010000028 · 8 bytes"]
  vn_544["v544 · const:0x0000000000000004 · 8 bytes"]
  vn_545["v545 · const:0x0000000000000008 · 8 bytes"]
  vn_547["v547 · const:0x0000000000000005 · 8 bytes"]
  vn_548["v548 · const:0x0000000000000008 · 8 bytes"]
  vn_550["v550 · const:0x0000000000000002 · 8 bytes"]
  vn_551["v551 · const:0x0000000000000008 · 8 bytes"]
  vn_553["v553 · const:0x0000000000000001 · 8 bytes"]
  vn_554["v554 · const:0x0000000000000008 · 8 bytes"]
  vn_556["v556 · unique:0x0000000010000050 · 8 bytes"]
  vn_557["v557 · const:0x0000000000000000 · 4 bytes"]
  vn_558["v558 · unique:0x0000000010000058 · 8 bytes · pFVar2"]
  vn_563["v563 · unique:0x0000000010000072 · 1 bytes · iStack_18"]
  vn_564["v564 · unique:0x0000000010000073 · 8 bytes · pFStack_10"]
  vn_565["v565 · unique:0x000000001000007b · 8 bytes"]
  vn_566["v566 · unique:0x0000000010000083 · 8 bytes"]
  vn_567["v567 · const:0x0000000000000020 · 8 bytes"]
  vn_568["v568 · unique:0x000000001000008b · 8 bytes"]
  vn_569["v569 · unique:0x0000000010000093 · 8 bytes"]
  vn_570["v570 · const:0x0000000000000028 · 8 bytes"]
  vn_571["v571 · unique:0x000000001000009b · 8 bytes"]
  vn_572["v572 · unique:0x00000000100000a3 · 8 bytes"]
  vn_573["v573 · const:0x0000000000000010 · 8 bytes"]
  vn_574["v574 · unique:0x00000000100000ab · 8 bytes"]
  vn_575["v575 · unique:0x00000000100000b3 · 8 bytes"]
  vn_576["v576 · unique:0x00000000100000bb · 8 bytes"]
  vn_577["v577 · const:0x0000000000000000 · 4 bytes"]
  vn_578["v578 · const:0x0000000000000008 · 8 bytes"]
  vn_579["v579 · unique:0x00000000100000c3 · 8 bytes"]
  vn_580["v580 · unique:0x00000000100000cb · 8 bytes"]
  vn_581["v581 · unique:0x00000000100000d3 · 8 bytes"]
  vn_582["v582 · unique:0x00000000100000db · 8 bytes"]
  op_6{"op 6 · load · 0x0000000000009c06"}
  vn_18 -->|in 0| op_6
  vn_543 -->|in 1| op_6
  op_6 -->|out| vn_17
  op_9{"op 9 · == · 0x0000000000009c09"}
  vn_165 -->|in 0| op_9
  vn_28 -->|in 1| op_9
  op_9 -->|out| vn_26
  op_10{"op 10 · goto · 0x0000000000009c0a"}
  vn_29 -->|in 0| op_10
  vn_26 -->|in 1| op_10
  op_21{"op 21 · SEXT · 0x0000000000009c15"}
  vn_164 -->|in 0| op_21
  op_21 -->|out| vn_57
  op_23{"op 23 · call · 0x0000000000009c17"}
  vn_62 -->|in 0| op_23
  vn_530 -->|in 1| op_23
  vn_163 -->|in 2| op_23
  vn_17 -->|in 3| op_23
  vn_566 -->|in 4| op_23
  op_24{"op 24 · goto · 0x0000000000009c18"}
  vn_63 -->|in 0| op_24
  op_27{"op 27 · load · 0x0000000000009c28"}
  vn_70 -->|in 0| op_27
  vn_66 -->|in 1| op_27
  op_27 -->|out| vn_69
  op_29{"op 29 · load · 0x0000000000009c2a"}
  vn_76 -->|in 0| op_29
  vn_72 -->|in 1| op_29
  op_29 -->|out| vn_75
  op_31{"op 31 · load · 0x0000000000009c2c"}
  vn_82 -->|in 0| op_31
  vn_78 -->|in 1| op_31
  op_31 -->|out| vn_556
  op_32{"op 32 · == · 0x0000000000009c2d"}
  vn_81 -->|in 0| op_32
  vn_86 -->|in 1| op_32
  op_32 -->|out| vn_84
  op_33{"op 33 · goto · 0x0000000000009c2e"}
  vn_87 -->|in 0| op_33
  vn_84 -->|in 1| op_33
  op_34{"op 34 · load · 0x0000000000009c2f"}
  vn_90 -->|in 0| op_34
  vn_576 -->|in 1| op_34
  op_34 -->|out| vn_89
  op_36{"op 36 · load · 0x0000000000009c31"}
  vn_96 -->|in 0| op_36
  vn_92 -->|in 1| op_36
  op_36 -->|out| vn_95
  op_37{"op 37 · + · 0x0000000000009c32"}
  vn_581 -->|in 0| op_37
  vn_100 -->|in 1| op_37
  op_37 -->|out| vn_582
  op_38{"op 38 · load · 0x0000000000009c33"}
  vn_102 -->|in 0| op_38
  vn_98 -->|in 1| op_38
  op_38 -->|out| vn_101
  op_39{"op 39 · SEXT · 0x0000000000009c34"}
  vn_101 -->|in 0| op_39
  op_39 -->|out| vn_104
  op_40{"op 40 · load · 0x0000000000009c35"}
  vn_107 -->|in 0| op_40
  vn_69 -->|in 1| op_40
  op_40 -->|out| vn_106
  op_41{"op 41 · ^ · 0x0000000000009c36"}
  vn_75 -->|in 0| op_41
  vn_106 -->|in 1| op_41
  op_41 -->|out| vn_109
  op_42{"op 42 · ^ · 0x0000000000009c37"}
  vn_109 -->|in 0| op_42
  vn_89 -->|in 1| op_42
  op_42 -->|out| vn_112
  op_43{"op 43 · ^ · 0x0000000000009c38"}
  vn_112 -->|in 0| op_43
  vn_95 -->|in 1| op_43
  op_43 -->|out| vn_115
  op_44{"op 44 · ^ · 0x0000000000009c39"}
  vn_115 -->|in 0| op_44
  vn_104 -->|in 1| op_44
  op_44 -->|out| vn_118
  op_46{"op 46 · copy · 0x0000000000009c3b"}
  vn_118 -->|in 0| op_46
  op_46 -->|out| vn_124
  op_47{"op 47 · return · 0x0000000000009c3c"}
  vn_126 -->|in 0| op_47
  vn_124 -->|in 1| op_47
  op_48{"op 48 · call · 0x0000000000009c3d"}
  vn_128 -->|in 0| op_48
  op_49{"op 49 · return · 0x0000000000009c3d"}
  vn_129 -->|in 0| op_49
  op_60{"op 60 · SEXT · 0x0000000000009c23"}
  vn_164 -->|in 0| op_60
  op_60 -->|out| vn_156
  op_62{"op 62 · call · 0x0000000000009c25"}
  vn_161 -->|in 0| op_62
  vn_532 -->|in 1| op_62
  vn_163 -->|in 2| op_62
  vn_17 -->|in 3| op_62
  vn_565 -->|in 4| op_62
  op_67{"op 67 · [] · 0x0000000000009c25"}
  vn_526 -->|in 0| op_67
  vn_188 -->|in 1| op_67
  op_67 -->|out| vn_187
  op_68{"op 68 · [] · 0x0000000000009c17"}
  vn_528 -->|in 0| op_68
  vn_191 -->|in 1| op_68
  op_68 -->|out| vn_190
  op_70{"op 70 · MULTIEQUAL · 0x0000000000009c26"}
  vn_558 -->|in 0| op_70
  vn_187 -->|in 1| op_70
  op_70 -->|out| vn_195
  op_148{"op 148 · [] · 0x0000000000009c25"}
  vn_563 -->|in 0| op_148
  vn_456 -->|in 1| op_148
  op_148 -->|out| vn_455
  op_149{"op 149 · [] · 0x0000000000009c17"}
  vn_563 -->|in 0| op_149
  vn_459 -->|in 1| op_149
  op_149 -->|out| vn_458
  op_150{"op 150 · [] · 0x0000000000009c3d"}
  vn_475 -->|in 0| op_150
  vn_462 -->|in 1| op_150
  op_150 -->|out| vn_461
  op_157{"op 157 · MULTIEQUAL · 0x0000000000009c26"}
  vn_458 -->|in 0| op_157
  vn_455 -->|in 1| op_157
  op_157 -->|out| vn_475
  op_158{"op 158 · [] · 0x0000000000009c25"}
  vn_564 -->|in 0| op_158
  vn_480 -->|in 1| op_158
  op_158 -->|out| vn_479
  op_159{"op 159 · [] · 0x0000000000009c17"}
  vn_564 -->|in 0| op_159
  vn_483 -->|in 1| op_159
  op_159 -->|out| vn_482
  op_160{"op 160 · [] · 0x0000000000009c3d"}
  vn_499 -->|in 0| op_160
  vn_486 -->|in 1| op_160
  op_160 -->|out| vn_485
  op_167{"op 167 · MULTIEQUAL · 0x0000000000009c26"}
  vn_482 -->|in 0| op_167
  vn_479 -->|in 1| op_167
  op_167 -->|out| vn_499
  op_168{"op 168 · [] · 0x0000000000009c25"}
  vn_17 -->|in 0| op_168
  vn_504 -->|in 1| op_168
  op_168 -->|out| vn_503
  op_169{"op 169 · [] · 0x0000000000009c17"}
  vn_17 -->|in 0| op_169
  vn_507 -->|in 1| op_169
  op_169 -->|out| vn_506
  op_170{"op 170 · [] · 0x0000000000009c3d"}
  vn_523 -->|in 0| op_170
  vn_510 -->|in 1| op_170
  op_170 -->|out| vn_509
  op_177{"op 177 · MULTIEQUAL · 0x0000000000009c26"}
  vn_506 -->|in 0| op_177
  vn_503 -->|in 1| op_177
  op_177 -->|out| vn_523
  op_182{"op 182 · -&gt; · 0x0000000000009c00"}
  vn_422 -->|in 0| op_182
  vn_534 -->|in 1| op_182
  op_182 -->|out| vn_526
  op_183{"op 183 · -&gt; · 0x0000000000009c00"}
  vn_422 -->|in 0| op_183
  vn_536 -->|in 1| op_183
  op_183 -->|out| vn_528
  op_184{"op 184 · -&gt; · 0x0000000000009c00"}
  vn_422 -->|in 0| op_184
  vn_538 -->|in 1| op_184
  op_184 -->|out| vn_530
  op_185{"op 185 · -&gt; · 0x0000000000009c00"}
  vn_422 -->|in 0| op_185
  vn_540 -->|in 1| op_185
  op_185 -->|out| vn_532
  op_186{"op 186 · -&gt; · 0x0000000000009c06"}
  vn_163 -->|in 0| op_186
  vn_542 -->|in 1| op_186
  op_186 -->|out| vn_543
  op_187{"op 187 · + · 0x0000000000009c27"}
  vn_568 -->|in 0| op_187
  vn_567 -->|in 1| op_187
  op_187 -->|out| vn_569
  op_188{"op 188 · + · 0x0000000000009c29"}
  vn_571 -->|in 0| op_188
  vn_570 -->|in 1| op_188
  op_188 -->|out| vn_572
  op_189{"op 189 · + · 0x0000000000009c2b"}
  vn_574 -->|in 0| op_189
  vn_573 -->|in 1| op_189
  op_189 -->|out| vn_575
  op_190{"op 190 · + · 0x0000000000009c30"}
  vn_579 -->|in 0| op_190
  vn_578 -->|in 1| op_190
  op_190 -->|out| vn_580
  op_191{"op 191 · SUB · 0x0000000000009c2c"}
  vn_556 -->|in 0| op_191
  vn_557 -->|in 1| op_191
  op_191 -->|out| vn_81
  op_192{"op 192 · copy · 0x0000000000009c18"}
  vn_190 -->|in 0| op_192
  op_192 -->|out| vn_558
  op_197{"op 197 · copy · 0x0000000000009c0a"}
  vn_164 -->|in 0| op_197
  op_197 -->|out| vn_563
  op_198{"op 198 · copy · 0x0000000000009c0a"}
  vn_163 -->|in 0| op_198
  op_198 -->|out| vn_564
  op_199{"op 199 · (cast) · 0x0000000000009c25"}
  vn_156 -->|in 0| op_199
  op_199 -->|out| vn_565
  op_200{"op 200 · (cast) · 0x0000000000009c17"}
  vn_57 -->|in 0| op_200
  op_200 -->|out| vn_566
  op_201{"op 201 · (cast) · 0x0000000000009c27"}
  vn_195 -->|in 0| op_201
  op_201 -->|out| vn_568
  op_202{"op 202 · (cast) · 0x0000000000009c27"}
  vn_569 -->|in 0| op_202
  op_202 -->|out| vn_66
  op_203{"op 203 · (cast) · 0x0000000000009c29"}
  vn_195 -->|in 0| op_203
  op_203 -->|out| vn_571
  op_204{"op 204 · (cast) · 0x0000000000009c29"}
  vn_572 -->|in 0| op_204
  op_204 -->|out| vn_72
  op_205{"op 205 · (cast) · 0x0000000000009c2b"}
  vn_195 -->|in 0| op_205
  op_205 -->|out| vn_574
  op_206{"op 206 · (cast) · 0x0000000000009c2b"}
  vn_575 -->|in 0| op_206
  op_206 -->|out| vn_78
  op_207{"op 207 · -&gt; · 0x0000000000009c2f"}
  vn_195 -->|in 0| op_207
  vn_577 -->|in 1| op_207
  op_207 -->|out| vn_576
  op_208{"op 208 · (cast) · 0x0000000000009c30"}
  vn_195 -->|in 0| op_208
  op_208 -->|out| vn_579
  op_209{"op 209 · (cast) · 0x0000000000009c30"}
  vn_580 -->|in 0| op_209
  op_209 -->|out| vn_92
  op_210{"op 210 · (cast) · 0x0000000000009c32"}
  vn_195 -->|in 0| op_210
  op_210 -->|out| vn_581
  op_211{"op 211 · (cast) · 0x0000000000009c32"}
  vn_582 -->|in 0| op_211
  op_211 -->|out| vn_98
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_17 varnode
  class vn_18 varnode
  class vn_26 varnode
  class vn_28 varnode
  class vn_29 varnode
  class vn_57 varnode
  class vn_62 varnode
  class vn_63 varnode
  class vn_66 varnode
  class vn_69 varnode
  class vn_70 varnode
  class vn_72 varnode
  class vn_75 varnode
  class vn_76 varnode
  class vn_78 varnode
  class vn_81 varnode
  class vn_82 varnode
  class vn_84 varnode
  class vn_86 varnode
  class vn_87 varnode
  class vn_89 varnode
  class vn_90 varnode
  class vn_92 varnode
  class vn_95 varnode
  class vn_96 varnode
  class vn_98 varnode
  class vn_100 varnode
  class vn_101 varnode
  class vn_102 varnode
  class vn_104 varnode
  class vn_106 varnode
  class vn_107 varnode
  class vn_109 varnode
  class vn_112 varnode
  class vn_115 varnode
  class vn_118 varnode
  class vn_124 varnode
  class vn_126 varnode
  class vn_128 varnode
  class vn_129 varnode
  class vn_156 varnode
  class vn_161 varnode
  class vn_163 varnode
  class vn_164 varnode
  class vn_165 varnode
  class vn_187 varnode
  class vn_188 varnode
  class vn_190 varnode
  class vn_191 varnode
  class vn_195 varnode
  class vn_422 varnode
  class vn_455 varnode
  class vn_456 varnode
  class vn_458 varnode
  class vn_459 varnode
  class vn_461 varnode
  class vn_462 varnode
  class vn_475 varnode
  class vn_479 varnode
  class vn_480 varnode
  class vn_482 varnode
  class vn_483 varnode
  class vn_485 varnode
  class vn_486 varnode
  class vn_499 varnode
  class vn_503 varnode
  class vn_504 varnode
  class vn_506 varnode
  class vn_507 varnode
  class vn_509 varnode
  class vn_510 varnode
  class vn_523 varnode
  class vn_526 varnode
  class vn_528 varnode
  class vn_530 varnode
  class vn_532 varnode
  class vn_534 varnode
  class vn_536 varnode
  class vn_538 varnode
  class vn_540 varnode
  class vn_542 varnode
  class vn_543 varnode
  class vn_544 varnode
  class vn_545 varnode
  class vn_547 varnode
  class vn_548 varnode
  class vn_550 varnode
  class vn_551 varnode
  class vn_553 varnode
  class vn_554 varnode
  class vn_556 varnode
  class vn_557 varnode
  class vn_558 varnode
  class vn_563 varnode
  class vn_564 varnode
  class vn_565 varnode
  class vn_566 varnode
  class vn_567 varnode
  class vn_568 varnode
  class vn_569 varnode
  class vn_570 varnode
  class vn_571 varnode
  class vn_572 varnode
  class vn_573 varnode
  class vn_574 varnode
  class vn_575 varnode
  class vn_576 varnode
  class vn_577 varnode
  class vn_578 varnode
  class vn_579 varnode
  class vn_580 varnode
  class vn_581 varnode
  class vn_582 varnode
  class op_6 operation
  class op_9 operation
  class op_10 operation
  class op_21 operation
  class op_23 operation
  class op_24 operation
  class op_27 operation
  class op_29 operation
  class op_31 operation
  class op_32 operation
  class op_33 operation
  class op_34 operation
  class op_36 operation
  class op_37 operation
  class op_38 operation
  class op_39 operation
  class op_40 operation
  class op_41 operation
  class op_42 operation
  class op_43 operation
  class op_44 operation
  class op_46 operation
  class op_47 operation
  class op_48 operation
  class op_49 operation
  class op_60 operation
  class op_62 operation
  class op_67 operation
  class op_68 operation
  class op_70 operation
  class op_148 operation
  class op_149 operation
  class op_150 operation
  class op_157 operation
  class op_158 operation
  class op_159 operation
  class op_160 operation
  class op_167 operation
  class op_168 operation
  class op_169 operation
  class op_170 operation
  class op_177 operation
  class op_182 operation
  class op_183 operation
  class op_184 operation
  class op_185 operation
  class op_186 operation
  class op_187 operation
  class op_188 operation
  class op_189 operation
  class op_190 operation
  class op_191 operation
  class op_192 operation
  class op_197 operation
  class op_198 operation
  class op_199 operation
  class op_200 operation
  class op_201 operation
  class op_202 operation
  class op_203 operation
  class op_204 operation
  class op_205 operation
  class op_206 operation
  class op_207 operation
  class op_208 operation
  class op_209 operation
  class op_210 operation
  class op_211 operation
```

- **Operations:** 68
- **Varnodes:** 113

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 6 | `0x0000000000009c06` | `load` | 0 | v18, v543 | v17 |
| 9 | `0x0000000000009c09` | `==` | 0 | v165, v28 | v26 |
| 10 | `0x0000000000009c0a` | `goto` | 0 | v29, v26 | _none_ |
| 21 | `0x0000000000009c15` | `SEXT` | 2 | v164 | v57 |
| 23 | `0x0000000000009c17` | `call` | 2 | v62, v530, v163, v17, v566 | _none_ |
| 24 | `0x0000000000009c18` | `goto` | 2 | v63 | _none_ |
| 27 | `0x0000000000009c28` | `load` | 3 | v70, v66 | v69 |
| 29 | `0x0000000000009c2a` | `load` | 3 | v76, v72 | v75 |
| 31 | `0x0000000000009c2c` | `load` | 3 | v82, v78 | v556 |
| 32 | `0x0000000000009c2d` | `==` | 3 | v81, v86 | v84 |
| 33 | `0x0000000000009c2e` | `goto` | 3 | v87, v84 | _none_ |
| 34 | `0x0000000000009c2f` | `load` | 5 | v90, v576 | v89 |
| 36 | `0x0000000000009c31` | `load` | 5 | v96, v92 | v95 |
| 37 | `0x0000000000009c32` | `+` | 5 | v581, v100 | v582 |
| 38 | `0x0000000000009c33` | `load` | 5 | v102, v98 | v101 |
| 39 | `0x0000000000009c34` | `SEXT` | 5 | v101 | v104 |
| 40 | `0x0000000000009c35` | `load` | 5 | v107, v69 | v106 |
| 41 | `0x0000000000009c36` | `^` | 5 | v75, v106 | v109 |
| 42 | `0x0000000000009c37` | `^` | 5 | v109, v89 | v112 |
| 43 | `0x0000000000009c38` | `^` | 5 | v112, v95 | v115 |
| 44 | `0x0000000000009c39` | `^` | 5 | v115, v104 | v118 |
| 46 | `0x0000000000009c3b` | `copy` | 5 | v118 | v124 |
| 47 | `0x0000000000009c3c` | `return` | 5 | v126, v124 | _none_ |
| 48 | `0x0000000000009c3d` | `call` | 4 | v128 | _none_ |
| 49 | `0x0000000000009c3d` | `return` | 4 | v129 | _none_ |
| 60 | `0x0000000000009c23` | `SEXT` | 1 | v164 | v156 |
| 62 | `0x0000000000009c25` | `call` | 1 | v161, v532, v163, v17, v565 | _none_ |
| 67 | `0x0000000000009c25` | `[]` | 1 | v526, v188 | v187 |
| 68 | `0x0000000000009c17` | `[]` | 2 | v528, v191 | v190 |
| 70 | `0x0000000000009c26` | `MULTIEQUAL` | 3 | v558, v187 (0<-b2/out0/in0, 1<-b1/out0/in1) | v195 |
| 148 | `0x0000000000009c25` | `[]` | 1 | v563, v456 | v455 |
| 149 | `0x0000000000009c17` | `[]` | 2 | v563, v459 | v458 |
| 150 | `0x0000000000009c3d` | `[]` | 4 | v475, v462 | v461 |
| 157 | `0x0000000000009c26` | `MULTIEQUAL` | 3 | v458, v455 (0<-b2/out0/in0, 1<-b1/out0/in1) | v475 |
| 158 | `0x0000000000009c25` | `[]` | 1 | v564, v480 | v479 |
| 159 | `0x0000000000009c17` | `[]` | 2 | v564, v483 | v482 |
| 160 | `0x0000000000009c3d` | `[]` | 4 | v499, v486 | v485 |
| 167 | `0x0000000000009c26` | `MULTIEQUAL` | 3 | v482, v479 (0<-b2/out0/in0, 1<-b1/out0/in1) | v499 |
| 168 | `0x0000000000009c25` | `[]` | 1 | v17, v504 | v503 |
| 169 | `0x0000000000009c17` | `[]` | 2 | v17, v507 | v506 |
| 170 | `0x0000000000009c3d` | `[]` | 4 | v523, v510 | v509 |
| 177 | `0x0000000000009c26` | `MULTIEQUAL` | 3 | v506, v503 (0<-b2/out0/in0, 1<-b1/out0/in1) | v523 |
| 182 | `0x0000000000009c00` | `->` | 0 | v422, v534 | v526 |
| 183 | `0x0000000000009c00` | `->` | 0 | v422, v536 | v528 |
| 184 | `0x0000000000009c00` | `->` | 0 | v422, v538 | v530 |
| 185 | `0x0000000000009c00` | `->` | 0 | v422, v540 | v532 |
| 186 | `0x0000000000009c06` | `->` | 0 | v163, v542 | v543 |
| 187 | `0x0000000000009c27` | `+` | 3 | v568, v567 | v569 |
| 188 | `0x0000000000009c29` | `+` | 3 | v571, v570 | v572 |
| 189 | `0x0000000000009c2b` | `+` | 3 | v574, v573 | v575 |
| 190 | `0x0000000000009c30` | `+` | 5 | v579, v578 | v580 |
| 191 | `0x0000000000009c2c` | `SUB` | 3 | v556, v557 | v81 |
| 192 | `0x0000000000009c18` | `copy` | 2 | v190 | v558 |
| 197 | `0x0000000000009c0a` | `copy` | 0 | v164 | v563 |
| 198 | `0x0000000000009c0a` | `copy` | 0 | v163 | v564 |
| 199 | `0x0000000000009c25` | `(cast)` | 1 | v156 | v565 |
| 200 | `0x0000000000009c17` | `(cast)` | 2 | v57 | v566 |
| 201 | `0x0000000000009c27` | `(cast)` | 3 | v195 | v568 |
| 202 | `0x0000000000009c27` | `(cast)` | 3 | v569 | v66 |
| 203 | `0x0000000000009c29` | `(cast)` | 3 | v195 | v571 |
| 204 | `0x0000000000009c29` | `(cast)` | 3 | v572 | v72 |
| 205 | `0x0000000000009c2b` | `(cast)` | 3 | v195 | v574 |
| 206 | `0x0000000000009c2b` | `(cast)` | 3 | v575 | v78 |
| 207 | `0x0000000000009c2f` | `->` | 5 | v195, v577 | v576 |
| 208 | `0x0000000000009c30` | `(cast)` | 5 | v195 | v579 |
| 209 | `0x0000000000009c30` | `(cast)` | 5 | v580 | v92 |
| 210 | `0x0000000000009c32` | `(cast)` | 5 | v195 | v581 |
| 211 | `0x0000000000009c32` | `(cast)` | 5 | v582 | v98 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v17 | `registers:0x0000000000000098` | 8 bytes | uStack_8 | 6 |
| v18 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v26 | `registers:0x00000000000000a0` | 1 bytes | _temporary / unnamed_ | 9 |
| v28 | `const:0x0000000000000000` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v29 | `program:0x0000000000009c19` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v57 | `registers:0x00000000000000e0` | 8 bytes | _temporary / unnamed_ | 21 |
| v62 | `fspec:native_object_2` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v63 | `program:0x0000000000009c26` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v66 | `registers:0x0000000000000088` | 8 bytes | _temporary / unnamed_ | 202 |
| v69 | `registers:0x0000000000000090` | 8 bytes | _temporary / unnamed_ | 27 |
| v70 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v72 | `registers:0x0000000000000088` | 8 bytes | _temporary / unnamed_ | 204 |
| v75 | `registers:0x0000000000000098` | 8 bytes | _temporary / unnamed_ | 29 |
| v76 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v78 | `registers:0x0000000000000088` | 8 bytes | _temporary / unnamed_ | 206 |
| v81 | `registers:0x00000000000000a8` | 4 bytes | _temporary / unnamed_ | 191 |
| v82 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v84 | `registers:0x00000000000000a0` | 1 bytes | _temporary / unnamed_ | 32 |
| v86 | `const:0x00000000000000ff` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v87 | `program:0x0000000000009c3d` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v89 | `registers:0x00000000000000b0` | 8 bytes | _temporary / unnamed_ | 34 |
| v90 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v92 | `registers:0x0000000000000088` | 8 bytes | _temporary / unnamed_ | 209 |
| v95 | `registers:0x00000000000000b8` | 8 bytes | _temporary / unnamed_ | 36 |
| v96 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v98 | `registers:0x0000000000000088` | 8 bytes | _temporary / unnamed_ | 211 |
| v100 | `const:0x0000000000000014` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v101 | `registers:0x00000000000000c0` | 1 bytes | _temporary / unnamed_ | 38 |
| v102 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v104 | `registers:0x00000000000000c8` | 8 bytes | _temporary / unnamed_ | 39 |
| v106 | `registers:0x00000000000000d0` | 8 bytes | _temporary / unnamed_ | 40 |
| v107 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v109 | `registers:0x00000000000000d8` | 8 bytes | _temporary / unnamed_ | 41 |
| v112 | `registers:0x00000000000000d8` | 8 bytes | _temporary / unnamed_ | 42 |
| v115 | `registers:0x00000000000000d8` | 8 bytes | _temporary / unnamed_ | 43 |
| v118 | `registers:0x00000000000000d8` | 8 bytes | _temporary / unnamed_ | 44 |
| v124 | `registers:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | 46 |
| v126 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v128 | `fspec:native_object_3` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v129 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v156 | `registers:0x00000000000000e0` | 8 bytes | _temporary / unnamed_ | 60 |
| v161 | `fspec:native_object_4` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v163 | `registers:0x0000000000000010` | 8 bytes | input | _input / undefined_ |
| v164 | `registers:0x0000000000000018` | 1 bytes | tag | _input / undefined_ |
| v165 | `registers:0x0000000000000020` | 1 bytes | choose | _input / undefined_ |
| v187 | `registers:0x0000000000000008` | 8 bytes | pFVar2 | 67 |
| v188 | `iop:native_object_5` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v190 | `registers:0x0000000000000008` | 8 bytes | pFVar1 | 68 |
| v191 | `iop:native_object_6` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v195 | `registers:0x0000000000000008` | 8 bytes | pFVar2 | 70 |
| v422 | `registers:0x0000000000000008` | 8 bytes | in_SP | _input / undefined_ |
| v455 | `stack:0xffffffffffffffe8` | 1 bytes | iStack_18 | 148 |
| v456 | `iop:native_object_5` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v458 | `stack:0xffffffffffffffe8` | 1 bytes | iStack_18 | 149 |
| v459 | `iop:native_object_6` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v461 | `stack:0xffffffffffffffe8` | 1 bytes | iStack_18 | 150 |
| v462 | `iop:native_object_7` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v475 | `stack:0xffffffffffffffe8` | 1 bytes | iStack_18 | 157 |
| v479 | `stack:0xfffffffffffffff0` | 8 bytes | pFStack_10 | 158 |
| v480 | `iop:native_object_5` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v482 | `stack:0xfffffffffffffff0` | 8 bytes | pFStack_10 | 159 |
| v483 | `iop:native_object_6` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v485 | `stack:0xfffffffffffffff0` | 8 bytes | pFStack_10 | 160 |
| v486 | `iop:native_object_7` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v499 | `stack:0xfffffffffffffff0` | 8 bytes | pFStack_10 | 167 |
| v503 | `stack:0xfffffffffffffff8` | 8 bytes | uStack_8 | 168 |
| v504 | `iop:native_object_5` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v506 | `stack:0xfffffffffffffff8` | 8 bytes | uStack_8 | 169 |
| v507 | `iop:native_object_6` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v509 | `stack:0xfffffffffffffff8` | 8 bytes | uStack_8 | 170 |
| v510 | `iop:native_object_7` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v523 | `stack:0xfffffffffffffff8` | 8 bytes | uStack_8 | 177 |
| v526 | `registers:0x0000000000000008` | 8 bytes | pFVar2 | 182 |
| v528 | `registers:0x0000000000000008` | 8 bytes | pFVar1 | 183 |
| v530 | `registers:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | 184 |
| v532 | `registers:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | 185 |
| v534 | `const:0xffffffffffffffd0` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v536 | `const:0xffffffffffffffd0` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v538 | `const:0xffffffffffffffd0` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v540 | `const:0xffffffffffffffd0` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v542 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v543 | `unique:0x0000000010000028` | 8 bytes | _temporary / unnamed_ | 186 |
| v544 | `const:0x0000000000000004` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v545 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v547 | `const:0x0000000000000005` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v548 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v550 | `const:0x0000000000000002` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v551 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v553 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v554 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v556 | `unique:0x0000000010000050` | 8 bytes | _temporary / unnamed_ | 31 |
| v557 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v558 | `unique:0x0000000010000058` | 8 bytes | pFVar2 | 192 |
| v563 | `unique:0x0000000010000072` | 1 bytes | iStack_18 | 197 |
| v564 | `unique:0x0000000010000073` | 8 bytes | pFStack_10 | 198 |
| v565 | `unique:0x000000001000007b` | 8 bytes | _temporary / unnamed_ | 199 |
| v566 | `unique:0x0000000010000083` | 8 bytes | _temporary / unnamed_ | 200 |
| v567 | `const:0x0000000000000020` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v568 | `unique:0x000000001000008b` | 8 bytes | _temporary / unnamed_ | 201 |
| v569 | `unique:0x0000000010000093` | 8 bytes | _temporary / unnamed_ | 187 |
| v570 | `const:0x0000000000000028` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v571 | `unique:0x000000001000009b` | 8 bytes | _temporary / unnamed_ | 203 |
| v572 | `unique:0x00000000100000a3` | 8 bytes | _temporary / unnamed_ | 188 |
| v573 | `const:0x0000000000000010` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v574 | `unique:0x00000000100000ab` | 8 bytes | _temporary / unnamed_ | 205 |
| v575 | `unique:0x00000000100000b3` | 8 bytes | _temporary / unnamed_ | 189 |
| v576 | `unique:0x00000000100000bb` | 8 bytes | _temporary / unnamed_ | 207 |
| v577 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v578 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v579 | `unique:0x00000000100000c3` | 8 bytes | _temporary / unnamed_ | 208 |
| v580 | `unique:0x00000000100000cb` | 8 bytes | _temporary / unnamed_ | 190 |
| v581 | `unique:0x00000000100000d3` | 8 bytes | _temporary / unnamed_ | 210 |
| v582 | `unique:0x00000000100000db` | 8 bytes | _temporary / unnamed_ | 37 |

#### Native High P-Code listing

```text
FactoryRecord * = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa3)
FactoryRecord * = SP(0x00009c00:b6) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x20e)
FactoryRecord * = SP(0x00009c00:b7) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x210)
FactoryRecord * = SP(0x00009c00:b8) base implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x212)
FactoryRecord * = SP(0x00009c00:b9) base implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x214)
FactoryRecord * = s0xfffffffffffffff0(0x00009c17:9f) tied mapped addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e2)
FactoryRecord * = s0xfffffffffffffff0(0x00009c25:9e) tied mapped addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1df)
FactoryRecord * = s0xfffffffffffffff0(0x00009c26:a7) tied mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1f3)
FactoryRecord * = s0xfffffffffffffff0(0x00009c3d:a0) tied mapped addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e5)
FactoryRecord * = u0x10000073(0x00009c0a:c6) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x234)
bool = V160:1(0x00009c09:9) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1a)
bool = V160:1(0x00009c2d:20) implied (consumed=0xff) (internal=<native-object-address>) (create=0x54)
char * = V136(0x00009c32:d3) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x62)
char = V192:1(0x00009c33:26) implied (consumed=0xff) (internal=<native-object-address>) (create=0x65)
code() = p0x00009c19:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x1d)
code() = p0x00009c26:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x3f)
code() = p0x00009c3d:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x57)
int32 = u0x1000007b(0x00009c25:c7) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x235)
int32 = u0x10000083(0x00009c17:c8) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x236)
int4 = #0xff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x56)
int4 = V168:4(0x00009c2c:bf) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x51)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x21e)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x229)
int8 = #0x10 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x23d)
int8 = #0x14 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x64)
int8 = #0x2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x226)
int8 = #0x20 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x237)
int8 = #0x28 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x23a)
int8 = #0x4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x220)
int8 = #0x5 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x223)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x221)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x224)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x227)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x22a)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x242)
int8 = #0xffffffffffffffd0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x216)
int8 = #0xffffffffffffffd0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x218)
int8 = #0xffffffffffffffd0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x21a)
int8 = #0xffffffffffffffd0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x21c)
int8 = V200(0x00009c34:27) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x68)
int8 = V224(0x00009c15:15) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x39)
int8 = V224(0x00009c23:3c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9c)
int8 = u0x1000008b(0x00009c27:c9) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x238)
int8 = u0x10000093(0x00009c27:bb) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x239)
int8 = u0x1000009b(0x00009c29:cb) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x23b)
int8 = u0x100000a3(0x00009c29:bc) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x23c)
int8 = u0x100000ab(0x00009c2b:cd) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x23e)
int8 = u0x100000b3(0x00009c2b:bd) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x23f)
int8 = u0x100000c3(0x00009c30:d0) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x243)
int8 = u0x100000cb(0x00009c30:be) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x244)
int8 = u0x100000d3(0x00009c32:d2) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x245)
int8 = u0x100000db(0x00009c32:25) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x246)
int8_t = A1:1(i) mapped tlock nlock (consumed=0xff) (internal=<native-object-address>) (create=0xa4)
int8_t = s0xffffffffffffffe8:1(0x00009c17:95) tied mapped addrforce (consumed=0xff) (internal=<native-object-address>) (create=0x1ca)
int8_t = s0xffffffffffffffe8:1(0x00009c25:94) tied mapped addrforce (consumed=0xff) (internal=<native-object-address>) (create=0x1c7)
int8_t = s0xffffffffffffffe8:1(0x00009c26:9d) tied mapped (consumed=0xff) (internal=<native-object-address>) (create=0x1db)
int8_t = s0xffffffffffffffe8:1(0x00009c3d:96) tied mapped addrforce (consumed=0xff) (internal=<native-object-address>) (create=0x1cd)
int8_t = u0x10000072:1(0x00009c0a:c5) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x233)
uint64_t *+0[FactoryRecord] = u0x10000028(0x00009c06:ba) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x21f)
uint64_t = V152(0x00009c06:6) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x11)
uint64_t = s0xfffffffffffffff8(0x00009c17:a9) tied mapped addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1fa)
uint64_t = s0xfffffffffffffff8(0x00009c25:a8) tied mapped addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1f7)
uint64_t = s0xfffffffffffffff8(0x00009c26:b1) tied mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x20b)
uint64_t = s0xfffffffffffffff8(0x00009c3d:aa) tied mapped addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1fd)
uint8 * * = V136(0x00009c27:ca) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x42)
uint8 * = SP(0x00009c26:46) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc3)
uint8 * = V136(0x00009c29:cc) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x48)
uint8 * = V136(0x00009c2b:ce) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4e)
uint8 * = V136(0x00009c30:d1) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5c)
uint8 * = V144(0x00009c28:1b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x45)
uint8 * = u0x100000bb(0x00009c2f:cf) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x240)
uint8 = RRET(0x00009c3b:2e) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7c)
uint8 = V152(0x00009c2a:1d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4b)
uint8 = V176(0x00009c2f:22) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x59)
uint8 = V184(0x00009c31:24) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5f)
uint8 = V208(0x00009c35:28) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6a)
uint8 = V216(0x00009c36:29) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6d)
uint8 = V216(0x00009c37:2a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x70)
uint8 = V216(0x00009c38:2b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x73)
uint8 = V216(0x00009c39:2c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x76)
uint8 = u0x10000050(0x00009c2c:1f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x22c)
uint8_t = #0x0:1 (consumed=0xff) (internal=<native-object-address>) (create=0x1c)
uint8_t = A2:1(i) mapped tlock nlock (consumed=0xff) (internal=<native-object-address>) (create=0xa5)
unkbyte0 * = SP(i) mapped tlock base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1a6)
xunknown1 * = SP(0x00009c17:44) mapped base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xbe)
xunknown1 * = SP(0x00009c25:43) mapped base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xbb)
xunknown1 * = u0x10000058(0x00009c18:c0) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x22e)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x22d)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x241)
xunknown4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x81)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7e)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x12)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x46)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4c)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x52)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5a)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x60)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x66)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6b)
xunknown8 = ffatal(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x80)
xunknown8 = fmake_one(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa1)
xunknown8 = fmake_zero(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3e)
xunknown8 = i0x00009c17:17(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1cb)
xunknown8 = i0x00009c17:17(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1e3)
xunknown8 = i0x00009c17:17(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1fb)
xunknown8 = i0x00009c17:17(free) (consumed=0x0) (internal=<native-object-address>) (create=0xbf)
xunknown8 = i0x00009c25:3e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1c8)
xunknown8 = i0x00009c25:3e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1e0)
xunknown8 = i0x00009c25:3e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1f8)
xunknown8 = i0x00009c25:3e(free) (consumed=0x0) (internal=<native-object-address>) (create=0xbc)
xunknown8 = i0x00009c3d:30(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1ce)
xunknown8 = i0x00009c3d:30(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1e6)
xunknown8 = i0x00009c3d:30(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1fe)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c
struct FactoryRecord { uint64_t lo; uint64_t hi; uint32_t status; int8_t tag; };

uint64_t generic_lowpcode_cc joined_return(FactoryRecord * input,int8_t tag,uint8_t choose)

{
  BADSPACEBASE *in_SP;
  FactoryRecord *pFVar1;
  FactoryRecord *pFVar2;
  FactoryRecord FStack_30;
  int8_t iStack_18;
  FactoryRecord * pFStack_10;
  uint64_t uStack_8;

  pFVar2 = &FStack_30;
  pFVar1 = &FStack_30;
  uStack_8 = input->lo;
  iStack_18 = tag;
  pFStack_10 = input;
  if (choose == 0) {
    make_zero(&FStack_30,input,uStack_8,(int32)(int8)tag);
    pFVar2 = pFVar1;
  }
  else {
    make_one(&FStack_30,input,uStack_8,(int32)(int8)tag);
  }
  if ((int4)*(uint8 *)((int8)pFVar2 + 0x10) == 0xff) {
                    /* WARNING: Subroutine does not return */
    fatal();
  }
  return *(uint8 *)((int8)pFVar2 + 0x28) ^ **(uint8 **)((int8)pFVar2 + 0x20) ^ pFVar2->lo ^
         *(uint8 *)((int8)pFVar2 + 8) ^ (int8)*(char *)((int8)pFVar2 + 0x14);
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
FactoryRecord * = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa3)
FactoryRecord * = SP(0x00009c00:b6) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x20e)
FactoryRecord * = SP(0x00009c00:b7) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x210)
FactoryRecord * = SP(0x00009c00:b8) base implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x212)
FactoryRecord * = SP(0x00009c00:b9) base implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x214)
FactoryRecord * = s0xfffffffffffffff0(0x00009c17:9f) tied mapped addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e2)
FactoryRecord * = s0xfffffffffffffff0(0x00009c25:9e) tied mapped addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1df)
FactoryRecord * = s0xfffffffffffffff0(0x00009c26:a7) tied mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1f3)
FactoryRecord * = s0xfffffffffffffff0(0x00009c3d:a0) tied mapped addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e5)
FactoryRecord * = u0x10000073(0x00009c0a:c6) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x234)
bool = V160:1(0x00009c09:9) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1a)
bool = V160:1(0x00009c2d:20) implied (consumed=0xff) (internal=<native-object-address>) (create=0x54)
char * = V136(0x00009c32:d3) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x62)
char = V192:1(0x00009c33:26) implied (consumed=0xff) (internal=<native-object-address>) (create=0x65)
code() = p0x00009c19:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x1d)
code() = p0x00009c26:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x3f)
code() = p0x00009c3d:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x57)
int32 = u0x1000007b(0x00009c25:c7) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x235)
int32 = u0x10000083(0x00009c17:c8) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x236)
int4 = #0xff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x56)
int4 = V168:4(0x00009c2c:bf) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x51)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x21e)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x229)
int8 = #0x10 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x23d)
int8 = #0x14 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x64)
int8 = #0x2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x226)
int8 = #0x20 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x237)
int8 = #0x28 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x23a)
int8 = #0x4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x220)
int8 = #0x5 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x223)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x221)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x224)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x227)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x22a)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x242)
int8 = #0xffffffffffffffd0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x216)
int8 = #0xffffffffffffffd0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x218)
int8 = #0xffffffffffffffd0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x21a)
int8 = #0xffffffffffffffd0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x21c)
int8 = V200(0x00009c34:27) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x68)
int8 = V224(0x00009c15:15) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x39)
int8 = V224(0x00009c23:3c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9c)
int8 = u0x1000008b(0x00009c27:c9) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x238)
int8 = u0x10000093(0x00009c27:bb) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x239)
int8 = u0x1000009b(0x00009c29:cb) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x23b)
int8 = u0x100000a3(0x00009c29:bc) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x23c)
int8 = u0x100000ab(0x00009c2b:cd) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x23e)
int8 = u0x100000b3(0x00009c2b:bd) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x23f)
int8 = u0x100000c3(0x00009c30:d0) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x243)
int8 = u0x100000cb(0x00009c30:be) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x244)
int8 = u0x100000d3(0x00009c32:d2) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x245)
int8 = u0x100000db(0x00009c32:25) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x246)
int8_t = A1:1(i) mapped tlock nlock (consumed=0xff) (internal=<native-object-address>) (create=0xa4)
int8_t = s0xffffffffffffffe8:1(0x00009c17:95) tied mapped addrforce (consumed=0xff) (internal=<native-object-address>) (create=0x1ca)
int8_t = s0xffffffffffffffe8:1(0x00009c25:94) tied mapped addrforce (consumed=0xff) (internal=<native-object-address>) (create=0x1c7)
int8_t = s0xffffffffffffffe8:1(0x00009c26:9d) tied mapped (consumed=0xff) (internal=<native-object-address>) (create=0x1db)
int8_t = s0xffffffffffffffe8:1(0x00009c3d:96) tied mapped addrforce (consumed=0xff) (internal=<native-object-address>) (create=0x1cd)
int8_t = u0x10000072:1(0x00009c0a:c5) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x233)
uint64_t *+0[FactoryRecord] = u0x10000028(0x00009c06:ba) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x21f)
uint64_t = V152(0x00009c06:6) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x11)
uint64_t = s0xfffffffffffffff8(0x00009c17:a9) tied mapped addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1fa)
uint64_t = s0xfffffffffffffff8(0x00009c25:a8) tied mapped addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1f7)
uint64_t = s0xfffffffffffffff8(0x00009c26:b1) tied mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x20b)
uint64_t = s0xfffffffffffffff8(0x00009c3d:aa) tied mapped addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1fd)
uint8 * * = V136(0x00009c27:ca) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x42)
uint8 * = SP(0x00009c26:46) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc3)
uint8 * = V136(0x00009c29:cc) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x48)
uint8 * = V136(0x00009c2b:ce) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4e)
uint8 * = V136(0x00009c30:d1) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5c)
uint8 * = V144(0x00009c28:1b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x45)
uint8 * = u0x100000bb(0x00009c2f:cf) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x240)
uint8 = RRET(0x00009c3b:2e) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7c)
uint8 = V152(0x00009c2a:1d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4b)
uint8 = V176(0x00009c2f:22) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x59)
uint8 = V184(0x00009c31:24) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5f)
uint8 = V208(0x00009c35:28) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6a)
uint8 = V216(0x00009c36:29) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6d)
uint8 = V216(0x00009c37:2a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x70)
uint8 = V216(0x00009c38:2b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x73)
uint8 = V216(0x00009c39:2c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x76)
uint8 = u0x10000050(0x00009c2c:1f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x22c)
uint8_t = #0x0:1 (consumed=0xff) (internal=<native-object-address>) (create=0x1c)
uint8_t = A2:1(i) mapped tlock nlock (consumed=0xff) (internal=<native-object-address>) (create=0xa5)
unkbyte0 * = SP(i) mapped tlock base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1a6)
xunknown1 * = SP(0x00009c17:44) mapped base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xbe)
xunknown1 * = SP(0x00009c25:43) mapped base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xbb)
xunknown1 * = u0x10000058(0x00009c18:c0) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x22e)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x22d)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x241)
xunknown4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x81)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7e)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x12)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x46)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4c)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x52)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5a)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x60)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x66)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6b)
xunknown8 = ffatal(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x80)
xunknown8 = fmake_one(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa1)
xunknown8 = fmake_zero(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3e)
xunknown8 = i0x00009c17:17(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1cb)
xunknown8 = i0x00009c17:17(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1e3)
xunknown8 = i0x00009c17:17(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1fb)
xunknown8 = i0x00009c17:17(free) (consumed=0x0) (internal=<native-object-address>) (create=0xbf)
xunknown8 = i0x00009c25:3e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1c8)
xunknown8 = i0x00009c25:3e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1e0)
xunknown8 = i0x00009c25:3e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1f8)
xunknown8 = i0x00009c25:3e(free) (consumed=0x0) (internal=<native-object-address>) (create=0xbc)
xunknown8 = i0x00009c3d:30(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1ce)
xunknown8 = i0x00009c3d:30(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1e6)
xunknown8 = i0x00009c3d:30(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1fe)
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

