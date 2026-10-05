# Real-Binary Decompiler Function Report

> Complete machine-code fixtures passed through the compiled x86-64 SLEIGH language and native decompiler. This report preserves the decoder input, low P-Code, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `Example3TypedChildCallEndToEnd`
- **Input format:** bounded function bytes; mapped SLEIGH read-ahead padding is excluded
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; input bytes, decoded addresses, and low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## Example3TypedChildCallEndToEnd

> Example 3: a typed caller with direct helpers, floating-point branches, and rand().

### Overview

| Fact | Value |
| --- | --- |
| Function | `Example3TypedChildCallEndToEnd` |
| Entry | `0x0000000140333210` |
| Function interval (end exclusive) | `[0x0000000140333210, 0x0000000140333299)` |
| Input size | 137 bytes |
| Decoded instructions | 36 |
| SLEIGH P-Code operations | 110 |
| Native SSA operations / Varnodes | 23 / 39 |
| CFG blocks | 4 |
| Decoder context | addrsize=2, opsize=1, rexprefix=0, longMode=1 |
| C output size | 233 characters |

### INPUT

#### Decoder and bounded function image

- **Processor language:** `x86-64.sla`
- **SLEIGH context:** addrsize=2, opsize=1, rexprefix=0, longMode=1
- **Code entry:** `0x0000000140333210`
- **Mapped input bytes:** 137 (the function's bounded range)

### Exact function bytes

The bytes below are the bounded function image supplied to the decoder; read-ahead padding is excluded.

0x0000000140333210  48 89 5c 24 08 57 48 83 ec 40 0f 29 74 24 30 8b
0x0000000140333220  fa 48 8b d9 0f 29 7c 24 20 e8 c6 84 ff ff 48 8b
0x0000000140333230  cb 0f 28 f8 e8 a7 83 ff ff 0f 28 f0 85 ff 74 24
0x0000000140333240  f3 0f 5c f7 40 0f b6 c7 66 0f 6e c8 0f 5b c9 f3
0x0000000140333250  0f 59 0d 79 fd 50 01 f3 0f 59 f1 f3 0f 58 f7 0f
0x0000000140333260  28 c6 eb 20 e8 a7 27 3d 01 f3 0f 5c f7 66 0f 6e
0x0000000140333270  c0 0f 5b c0 f3 0f 59 05 fc d1 53 01 f3 0f 59 c6
0x0000000140333280  f3 0f 58 c7 48 8b 5c 24 50 0f 28 74 24 30 0f 28
0x0000000140333290  7c 24 20 48 83 c4 40 5f c3

### SLEIGH assembly listing

| Address | Length | Bytes | Instruction | Low P-Code ops | Flow |
| --- | ---: | --- | --- | ---: | --- |
| `0x0000000140333210` | 5 | `48 89 5c 24 08` | `MOV qword ptr [RSP + 0x8],RBX` | 3 | sequential |
| `0x0000000140333215` | 1 | `57` | `PUSH RDI` | 3 | sequential |
| `0x0000000140333216` | 4 | `48 83 ec 40` | `SUB RSP,0x40` | 9 | sequential |
| `0x000000014033321a` | 5 | `0f 29 74 24 30` | `MOVAPS xmmword ptr [RSP + 0x30], XMM6` | 3 | sequential |
| `0x000000014033321f` | 2 | `8b fa` | `MOV EDI,EDX` | 2 | sequential |
| `0x0000000140333221` | 3 | `48 8b d9` | `MOV RBX,RCX` | 1 | sequential |
| `0x0000000140333224` | 5 | `0f 29 7c 24 20` | `MOVAPS xmmword ptr [RSP + 0x20], XMM7` | 3 | sequential |
| `0x0000000140333229` | 5 | `e8 c6 84 ff ff` | `CALL 0x14032b6f4` | 3 | call → 0x000000014032b6f4 |
| `0x000000014033322e` | 3 | `48 8b cb` | `MOV RCX,RBX` | 1 | sequential |
| `0x0000000140333231` | 3 | `0f 28 f8` | `MOVAPS XMM7, XMM0` | 4 | sequential |
| `0x0000000140333234` | 5 | `e8 a7 83 ff ff` | `CALL 0x14032b5e0` | 3 | call → 0x000000014032b5e0 |
| `0x0000000140333239` | 3 | `0f 28 f0` | `MOVAPS XMM6, XMM0` | 4 | sequential |
| `0x000000014033323c` | 2 | `85 ff` | `TEST EDI,EDI` | 9 | sequential |
| `0x000000014033323e` | 2 | `74 24` | `JZ 0x140333264` | 1 | conditional branch → 0x0000000140333264 |
| `0x0000000140333240` | 4 | `f3 0f 5c f7` | `SUBSS XMM6, XMM7` | 1 | sequential |
| `0x0000000140333244` | 4 | `40 0f b6 c7` | `MOVZX EAX,DIL` | 2 | sequential |
| `0x0000000140333248` | 4 | `66 0f 6e c8` | `MOVD XMM1, EAX` | 1 | sequential |
| `0x000000014033324c` | 3 | `0f 5b c9` | `CVTDQ2PS XMM1, XMM1` | 4 | sequential |
| `0x000000014033324f` | 8 | `f3 0f 59 0d 79 fd 50 01` | `MULSS XMM1, dword ptr [0x141842fd0]` | 1 | sequential |
| `0x0000000140333257` | 4 | `f3 0f 59 f1` | `MULSS XMM6, XMM1` | 1 | sequential |
| `0x000000014033325b` | 4 | `f3 0f 58 f7` | `ADDSS XMM6, XMM7` | 1 | sequential |
| `0x000000014033325f` | 3 | `0f 28 c6` | `MOVAPS XMM0, XMM6` | 4 | sequential |
| `0x0000000140333262` | 2 | `eb 20` | `JMP 0x140333284` | 1 | branch → 0x0000000140333284; terminal |
| `0x0000000140333264` | 5 | `e8 a7 27 3d 01` | `CALL 0x141705a10` | 3 | call → 0x0000000141705a10 |
| `0x0000000140333269` | 4 | `f3 0f 5c f7` | `SUBSS XMM6, XMM7` | 1 | sequential |
| `0x000000014033326d` | 4 | `66 0f 6e c0` | `MOVD XMM0, EAX` | 1 | sequential |
| `0x0000000140333271` | 3 | `0f 5b c0` | `CVTDQ2PS XMM0, XMM0` | 4 | sequential |
| `0x0000000140333274` | 8 | `f3 0f 59 05 fc d1 53 01` | `MULSS XMM0, dword ptr [0x141870478]` | 1 | sequential |
| `0x000000014033327c` | 4 | `f3 0f 59 c6` | `MULSS XMM0, XMM6` | 1 | sequential |
| `0x0000000140333280` | 4 | `f3 0f 58 c7` | `ADDSS XMM0, XMM7` | 1 | sequential |
| `0x0000000140333284` | 5 | `48 8b 5c 24 50` | `MOV RBX,qword ptr [RSP + 0x50]` | 3 | sequential |
| `0x0000000140333289` | 5 | `0f 28 74 24 30` | `MOVAPS XMM6, xmmword ptr [RSP + 0x30]` | 7 | sequential |
| `0x000000014033328e` | 5 | `0f 28 7c 24 20` | `MOVAPS XMM7, xmmword ptr [RSP + 0x20]` | 7 | sequential |
| `0x0000000140333293` | 4 | `48 83 c4 40` | `ADD RSP,0x40` | 9 | sequential |
| `0x0000000140333297` | 1 | `5f` | `POP RDI` | 4 | sequential |
| `0x0000000140333298` | 1 | `c3` | `RET` | 3 | return; terminal |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | int |
| Calling convention | __fastcall |
| Full prototype | int __fastcall (undefined8 param_1 @ register:0x0000000000000008:8, int param_2 @ register:0x0000000000000010:4) → register:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| param_1 | undefined8 | `register:0x0000000000000008:8` |
| param_2 | int | `register:0x0000000000000010:4` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| local_res8 | undefined8 | `stack:0x0000000000000008:8` | 0 | no |
| local_18 | undefined1[16] | `stack:0xffffffffffffffe8:16` | 0 | no |
| local_28 | undefined1[16] | `stack:0xffffffffffffffd8:16` | 0 | no |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| int | 4 bytes | signed integer | true | _no additional definition_ |
| undefined1 | 1 bytes | unsigned integer | true | _no additional definition_ |
| undefined1[16] | 16 bytes | array | true | Element type: undefined1<br/>Element count: 16 |
| undefined8 | 8 bytes | unsigned integer | true | _no additional definition_ |

## Low P-Code (SLEIGH output)

This is the complete low-level P-Code materialized from the supplied instruction bytes before native high-level analysis.

```text
0
Basic Block 0 0x000140333210-0x00014033323e
0x000140333210:0:	u0x00009d00(0x000140333210:0) = #0x8 + RSP(free)
0x000140333210:1:	u0x0000d500(0x000140333210:1) = RBX(free)
0x000140333210:2:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x000140333215:3:	u0x0004f900(0x000140333215:3) = %0x00000038(free)
0x000140333215:4:	RSP(0x000140333215:4) = RSP(free) - #0x8
0x000140333215:5:	*(ram,RSP(free)) = u0x0004f900(free)
0x000140333216:6:	%0x00000200:1(0x000140333216:6) = RSP(free) < #0x40
0x000140333216:7:	%0x0000020b:1(0x000140333216:7) = SBORROW8(RSP(free),#0x40)
0x000140333216:8:	RSP(0x000140333216:8) = RSP(free) - #0x40
0x000140333216:9:	%0x00000207:1(0x000140333216:9) = RSP(free) s< #0x0
0x000140333216:a:	%0x00000206:1(0x000140333216:a) = RSP(free) == #0x0
0x000140333216:b:	u0x00058300(0x000140333216:b) = RSP(free) & #0xff
0x000140333216:c:	u0x00058400:1(0x000140333216:c) = POPCOUNT(u0x00058300(free))
0x000140333216:d:	u0x00058500:1(0x000140333216:d) = u0x00058400:1(free) & #0x1:1
0x000140333216:e:	%0x00000202:1(0x000140333216:e) = u0x00058500:1(free) == #0x0:1
0x00014033321a:f:	u0x00009d00(0x00014033321a:f) = #0x30 + RSP(free)
0x00014033321a:10:	u0x0000d700:10(0x00014033321a:10) = %0x00001380:10(free)
0x00014033321a:11:	*(ram,u0x00009d00(free)) = u0x0000d700:10(free)
0x00014033321f:12:	%0x00000038:4(0x00014033321f:12) = RDX:4(free)
0x00014033321f:13:	%0x00000038(0x00014033321f:13) = ZEXT48(%0x00000038:4(free))
0x000140333221:14:	RBX(0x000140333221:14) = RCX(free)
0x000140333224:15:	u0x00009d00(0x000140333224:15) = #0x20 + RSP(free)
0x000140333224:16:	u0x0000d700:10(0x000140333224:16) = %0x000013c0:10(free)
0x000140333224:17:	*(ram,u0x00009d00(free)) = u0x0000d700:10(free)
0x000140333229:18:	RSP(0x000140333229:18) = RSP(free) - #0x8
0x000140333229:19:	call fFUN_14032b6f4(free)
0x00014033322e:1a:	RCX(0x00014033322e:1a) = RBX(free)
0x000140333231:1b:	%0x000013c0:4(0x000140333231:1b) = %0x00001200:4(free)
0x000140333231:1c:	%0x000013c4:4(0x000140333231:1c) = %0x00001204:4(free)
0x000140333231:1d:	%0x000013c8:4(0x000140333231:1d) = %0x00001208:4(free)
0x000140333231:1e:	%0x000013cc:4(0x000140333231:1e) = %0x0000120c:4(free)
0x000140333234:1f:	RSP(0x000140333234:1f) = RSP(free) - #0x8
0x000140333234:20:	call fFUN_14032b5e0(free)
0x000140333239:21:	%0x00001380:4(0x000140333239:21) = %0x00001200:4(free)
0x000140333239:22:	%0x00001384:4(0x000140333239:22) = %0x00001204:4(free)
0x000140333239:23:	%0x00001388:4(0x000140333239:23) = %0x00001208:4(free)
0x000140333239:24:	%0x0000138c:4(0x000140333239:24) = %0x0000120c:4(free)
0x00014033323c:25:	%0x00000200:1(0x00014033323c:25) = #0x0:1
0x00014033323c:26:	%0x0000020b:1(0x00014033323c:26) = #0x0:1
0x00014033323c:27:	u0x000d3300:4(0x00014033323c:27) = %0x00000038:4(free) & %0x00000038:4(free)
0x00014033323c:28:	%0x00000207:1(0x00014033323c:28) = u0x000d3300:4(free) s< #0x0:4
0x00014033323c:29:	%0x00000206:1(0x00014033323c:29) = u0x000d3300:4(free) == #0x0:4
0x00014033323c:2a:	u0x00058300:4(0x00014033323c:2a) = u0x000d3300:4(free) & #0xff:4
0x00014033323c:2b:	u0x00058400:1(0x00014033323c:2b) = POPCOUNT(u0x00058300:4(free))
0x00014033323c:2c:	u0x00058500:1(0x00014033323c:2c) = u0x00058400:1(free) & #0x1:1
0x00014033323c:2d:	%0x00000202:1(0x00014033323c:2d) = u0x00058500:1(free) == #0x0:1
0x00014033323e:2e:	goto Block_0:0x000140333264 if (%0x00000206:1(free) != 0) else Block_0:0x000140333240
Basic Block 0 0x000140333240-0x000140333262
0x000140333240:2f:	%0x00001380:4(0x000140333240:2f) = %0x00001380:4(free) f- %0x000013c0:4(free)
0x000140333244:30:	RAX:4(0x000140333244:30) = ZEXT14(%0x00000038:1(free))
0x000140333244:31:	RAX(0x000140333244:31) = ZEXT48(RAX:4(free))
0x000140333248:32:	%0x00001240:10(0x000140333248:32) = ZEXT416(RAX:4(free))
0x00014033324c:33:	%0x00001240:4(0x00014033324c:33) = INT2FLOAT(%0x00001240:4(free))
0x00014033324c:34:	%0x00001244:4(0x00014033324c:34) = INT2FLOAT(%0x00001244:4(free))
0x00014033324c:35:	%0x00001248:4(0x00014033324c:35) = INT2FLOAT(%0x00001248:4(free))
0x00014033324c:36:	%0x0000124c:4(0x00014033324c:36) = INT2FLOAT(%0x0000124c:4(free))
0x00014033324f:37:	%0x00001240:4(0x00014033324f:37) = %0x00001240:4(free) f* r0x000141842fd0:4(free)
0x000140333257:38:	%0x00001380:4(0x000140333257:38) = %0x00001380:4(free) f* %0x00001240:4(free)
0x00014033325b:39:	%0x00001380:4(0x00014033325b:39) = %0x00001380:4(free) f+ %0x000013c0:4(free)
0x00014033325f:3a:	%0x00001200:4(0x00014033325f:3a) = %0x00001380:4(free)
0x00014033325f:3b:	%0x00001204:4(0x00014033325f:3b) = %0x00001384:4(free)
0x00014033325f:3c:	%0x00001208:4(0x00014033325f:3c) = %0x00001388:4(free)
0x00014033325f:3d:	%0x0000120c:4(0x00014033325f:3d) = %0x0000138c:4(free)
0x000140333262:3e:	goto Block_0:0x000140333284
Basic Block 0 0x000140333284-0x000140333298
0x000140333284:3f:	u0x00009d00(0x000140333284:3f) = #0x50 + RSP(free)
0x000140333284:40:	u0x00023e00(0x000140333284:40) = *(ram,u0x00009d00(free))
0x000140333284:41:	RBX(0x000140333284:41) = u0x00023e00(free)
0x000140333289:42:	u0x00009d00(0x000140333289:42) = #0x30 + RSP(free)
0x000140333289:43:	u0x0000d700:10(0x000140333289:43) = *(ram,u0x00009d00(free))
0x000140333289:44:	u0x0010e300:10(0x000140333289:44) = u0x0000d700:10(free)
0x000140333289:45:	%0x00001380:4(0x000140333289:45) = u0x0010e300:4(free)
0x000140333289:46:	%0x00001384:4(0x000140333289:46) = u0x0010e304:4(free)
0x000140333289:47:	%0x00001388:4(0x000140333289:47) = u0x0010e308:4(free)
0x000140333289:48:	%0x0000138c:4(0x000140333289:48) = u0x0010e30c:4(free)
0x00014033328e:49:	u0x00009d00(0x00014033328e:49) = #0x20 + RSP(free)
0x00014033328e:4a:	u0x0000d700:10(0x00014033328e:4a) = *(ram,u0x00009d00(free))
0x00014033328e:4b:	u0x0010e300:10(0x00014033328e:4b) = u0x0000d700:10(free)
0x00014033328e:4c:	%0x000013c0:4(0x00014033328e:4c) = u0x0010e300:4(free)
0x00014033328e:4d:	%0x000013c4:4(0x00014033328e:4d) = u0x0010e304:4(free)
0x00014033328e:4e:	%0x000013c8:4(0x00014033328e:4e) = u0x0010e308:4(free)
0x00014033328e:4f:	%0x000013cc:4(0x00014033328e:4f) = u0x0010e30c:4(free)
0x000140333293:50:	%0x00000200:1(0x000140333293:50) = CARRY8(RSP(free),#0x40)
0x000140333293:51:	%0x0000020b:1(0x000140333293:51) = SCARRY8(RSP(free),#0x40)
0x000140333293:52:	RSP(0x000140333293:52) = RSP(free) + #0x40
0x000140333293:53:	%0x00000207:1(0x000140333293:53) = RSP(free) s< #0x0
0x000140333293:54:	%0x00000206:1(0x000140333293:54) = RSP(free) == #0x0
0x000140333293:55:	u0x00058300(0x000140333293:55) = RSP(free) & #0xff
0x000140333293:56:	u0x00058400:1(0x000140333293:56) = POPCOUNT(u0x00058300(free))
0x000140333293:57:	u0x00058500:1(0x000140333293:57) = u0x00058400:1(free) & #0x1:1
0x000140333293:58:	%0x00000202:1(0x000140333293:58) = u0x00058500:1(free) == #0x0:1
0x000140333297:59:	u0x000a7200(0x000140333297:59) = #0x0
0x000140333297:5a:	u0x000a7200(0x000140333297:5a) = *(ram,RSP(free))
0x000140333297:5b:	RSP(0x000140333297:5b) = RSP(free) + #0x8
0x000140333297:5c:	%0x00000038(0x000140333297:5c) = u0x000a7200(free)
0x000140333298:5d:	%0x00000288(0x000140333298:5d) = *(ram,RSP(free))
0x000140333298:5e:	RSP(0x000140333298:5e) = RSP(free) + #0x8
0x000140333298:5f:	return(%0x00000288(free))
Basic Block 0 0x000140333264-0x000140333280
0x000140333264:60:	RSP(0x000140333264:60) = RSP(free) - #0x8
0x000140333264:61:	call frand(free)
0x000140333269:62:	%0x00001380:4(0x000140333269:62) = %0x00001380:4(free) f- %0x000013c0:4(free)
0x00014033326d:63:	%0x00001200:10(0x00014033326d:63) = ZEXT416(RAX:4(free))
0x000140333271:64:	%0x00001200:4(0x000140333271:64) = INT2FLOAT(%0x00001200:4(free))
0x000140333271:65:	%0x00001204:4(0x000140333271:65) = INT2FLOAT(%0x00001204:4(free))
0x000140333271:66:	%0x00001208:4(0x000140333271:66) = INT2FLOAT(%0x00001208:4(free))
0x000140333271:67:	%0x0000120c:4(0x000140333271:67) = INT2FLOAT(%0x0000120c:4(free))
0x000140333274:68:	%0x00001200:4(0x000140333274:68) = %0x00001200:4(free) f* r0x000141870478:4(free)
0x00014033327c:69:	%0x00001200:4(0x00014033327c:69) = %0x00001200:4(free) f* %0x00001380:4(free)
0x000140333280:6a:	%0x00001200:4(0x000140333280:6a) = %0x00001200:4(free) f+ %0x000013c0:4(free)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups the SLEIGH instruction stream into basic blocks and uses decoded direct branch targets. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000140333210–0x000000014033323f · 14 instructions&lt;br/&gt;JZ 0x140333264"]
  bb_1["B1 · 0x0000000140333240–0x0000000140333263 · 9 instructions&lt;br/&gt;JMP 0x140333284"]
  bb_2["B2 · 0x0000000140333264–0x0000000140333283 · 7 instructions&lt;br/&gt;ADDSS XMM0, XMM7"]
  bb_3["B3 · 0x0000000140333284–0x0000000140333298 · 6 instructions&lt;br/&gt;RET"]
  bb_0 -->|taken| bb_2
  bb_0 -->|fall-through| bb_1
  bb_1 -->|taken| bb_3
  bb_2 -->|next| bb_3
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
  class bb_1 basic
  class bb_2 basic
  class bb_3 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000140333210–0x000000014033323f` | 14 | `JZ 0x140333264` | B2 (taken), B1 (fall-through) |
| B1 | `0x0000000140333240–0x0000000140333263` | 9 | `JMP 0x140333284` | B3 (taken) |
| B2 | `0x0000000140333264–0x0000000140333283` | 7 | `ADDSS XMM0, XMM7` | B3 (next) |
| B3 | `0x0000000140333284–0x0000000140333298` | 6 | `RET` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  List block 0
    If/else block 0
      Basic Block 0 0x000140333210-0x00014033323e
      Basic Block 1 0x000140333264-0x000140333280
      Basic Block 2 0x000140333240-0x000140333262
    Basic Block 3 0x000140333284-0x000140333298
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000140333210"]
  high_block_1["High block 1 · 0x0000000140333264"]
  high_block_2["High block 2 · 0x0000000140333240"]
  high_block_3["High block 3 · 0x0000000140333284"]
  high_block_0 -->|"out 0 / in 0"| high_block_2
  high_block_0 -->|"out 1 / in 0"| high_block_1
  high_block_1 -->|"out 0 / in 1"| high_block_3
  high_block_2 -->|"out 0 / in 0"| high_block_3
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `ram` | `0x0000000140333210` |
| 1 | `ram` | `0x0000000140333264` |
| 2 | `ram` | `0x0000000140333240` |
| 3 | `ram` | `0x0000000140333284` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 2 | 0 | 0 | _none_ |
| 0 | 1 | 1 | 0 | _none_ |
| 1 | 3 | 0 | 1 | _none_ |
| 2 | 3 | 0 | 0 | _none_ |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_68["v68 · fspec:native_object_1 · 8 bytes"]
  vn_83["v83 · fspec:native_object_2 · 8 bytes"]
  vn_102["v102 · register:0x0000000000000206 · 1 bytes"]
  vn_104["v104 · const:0x0000000000000000 · 4 bytes"]
  vn_116["v116 · ram:0x0000000140333264 · 1 bytes"]
  vn_121["v121 · register:0x0000000000000000 · 4 bytes · uVar1"]
  vn_152["v152 · ram:0x0000000140333284 · 1 bytes"]
  vn_240["v240 · fspec:native_object_3 · 8 bytes"]
  vn_272["v272 · const:0x0000000000000000 · 8 bytes"]
  vn_273["v273 · register:0x0000000000000000 · 4 bytes"]
  vn_274["v274 · register:0x0000000000000008 · 8 bytes · param_1"]
  vn_275["v275 · register:0x0000000000000010 · 4 bytes · param_2"]
  vn_277["v277 · register:0x0000000000000000 · 4 bytes · uVar1"]
  vn_279["v279 · ram:0x0000000141842fd0 · 4 bytes · DAT_141842fd0"]
  vn_280["v280 · iop:native_object_4 · 8 bytes"]
  vn_282["v282 · ram:0x0000000141842fd0 · 4 bytes · DAT_141842fd0"]
  vn_283["v283 · iop:native_object_5 · 8 bytes"]
  vn_285["v285 · ram:0x0000000141842fd0 · 4 bytes · DAT_141842fd0"]
  vn_286["v286 · iop:native_object_6 · 8 bytes"]
  vn_287["v287 · ram:0x0000000141842fd0 · 4 bytes · DAT_141842fd0"]
  vn_289["v289 · ram:0x0000000141842fd0 · 4 bytes · DAT_141842fd0"]
  vn_293["v293 · ram:0x0000000141870478 · 4 bytes · DAT_141870478"]
  vn_294["v294 · iop:native_object_4 · 8 bytes"]
  vn_296["v296 · ram:0x0000000141870478 · 4 bytes · DAT_141870478"]
  vn_297["v297 · iop:native_object_5 · 8 bytes"]
  vn_299["v299 · ram:0x0000000141870478 · 4 bytes · DAT_141870478"]
  vn_300["v300 · iop:native_object_6 · 8 bytes"]
  vn_301["v301 · ram:0x0000000141870478 · 4 bytes · DAT_141870478"]
  vn_303["v303 · ram:0x0000000141870478 · 4 bytes · DAT_141870478"]
  vn_359["v359 · register:0x0000000000000018 · 8 bytes · param_1"]
  vn_360["v360 · iop:native_object_4 · 8 bytes"]
  vn_777["v777 · ram:0x0000000141842fd0 · 4 bytes · DAT_141842fd0"]
  vn_778["v778 · ram:0x0000000141870478 · 4 bytes · DAT_141870478"]
  vn_804["v804 · register:0x0000000000000038 · 4 bytes · param_2"]
  vn_805["v805 · iop:native_object_5 · 8 bytes"]
  vn_806["v806 · const:0x00000000000000ff · 4 bytes"]
  vn_810["v810 · register:0x0000000000000000 · 4 bytes · uVar1"]
  vn_816["v816 · register:0x0000000000000038 · 4 bytes · param_2"]
  vn_817["v817 · iop:native_object_4 · 8 bytes"]
  op_25{"op 25 · call · 0x0000000140333229"}
  vn_68 -->|in 0| op_25
  op_32{"op 32 · call · 0x0000000140333234"}
  vn_83 -->|in 0| op_32
  vn_359 -->|in 1| op_32
  op_41{"op 41 · == · 0x000000014033323c"}
  vn_804 -->|in 0| op_41
  vn_104 -->|in 1| op_41
  op_41 -->|out| vn_102
  op_46{"op 46 · goto · 0x000000014033323e"}
  vn_116 -->|in 0| op_46
  vn_102 -->|in 1| op_46
  op_48{"op 48 · &amp; · 0x0000000140333244"}
  vn_804 -->|in 0| op_48
  vn_806 -->|in 1| op_48
  op_48 -->|out| vn_121
  op_62{"op 62 · goto · 0x0000000140333262"}
  vn_152 -->|in 0| op_62
  op_95{"op 95 · return · 0x0000000140333298"}
  vn_272 -->|in 0| op_95
  vn_273 -->|in 1| op_95
  op_97{"op 97 · call · 0x0000000140333264"}
  vn_240 -->|in 0| op_97
  op_97 -->|out| vn_277
  op_110{"op 110 · [] · 0x0000000140333229"}
  vn_777 -->|in 0| op_110
  vn_280 -->|in 1| op_110
  op_110 -->|out| vn_279
  op_111{"op 111 · [] · 0x0000000140333234"}
  vn_279 -->|in 0| op_111
  vn_283 -->|in 1| op_111
  op_111 -->|out| vn_282
  op_112{"op 112 · [] · 0x0000000140333264"}
  vn_282 -->|in 0| op_112
  vn_286 -->|in 1| op_112
  op_112 -->|out| vn_285
  op_113{"op 113 · copy · 0x0000000140333298"}
  vn_289 -->|in 0| op_113
  op_113 -->|out| vn_287
  op_114{"op 114 · MULTIEQUAL · 0x0000000140333284"}
  vn_282 -->|in 0| op_114
  vn_285 -->|in 1| op_114
  op_114 -->|out| vn_289
  op_115{"op 115 · [] · 0x0000000140333229"}
  vn_778 -->|in 0| op_115
  vn_294 -->|in 1| op_115
  op_115 -->|out| vn_293
  op_116{"op 116 · [] · 0x0000000140333234"}
  vn_293 -->|in 0| op_116
  vn_297 -->|in 1| op_116
  op_116 -->|out| vn_296
  op_117{"op 117 · [] · 0x0000000140333264"}
  vn_296 -->|in 0| op_117
  vn_300 -->|in 1| op_117
  op_117 -->|out| vn_299
  op_118{"op 118 · copy · 0x0000000140333298"}
  vn_303 -->|in 0| op_118
  op_118 -->|out| vn_301
  op_119{"op 119 · MULTIEQUAL · 0x0000000140333284"}
  vn_296 -->|in 0| op_119
  vn_299 -->|in 1| op_119
  op_119 -->|out| vn_303
  op_123{"op 123 · copy · 0x0000000140333298"}
  vn_810 -->|in 0| op_123
  op_123 -->|out| vn_273
  op_140{"op 140 · [] · 0x0000000140333229"}
  vn_274 -->|in 0| op_140
  vn_360 -->|in 1| op_140
  op_140 -->|out| vn_359
  op_307{"op 307 · [] · 0x0000000140333234"}
  vn_816 -->|in 0| op_307
  vn_805 -->|in 1| op_307
  op_307 -->|out| vn_804
  op_310{"op 310 · MULTIEQUAL · 0x0000000140333284"}
  vn_121 -->|in 0| op_310
  vn_277 -->|in 1| op_310
  op_310 -->|out| vn_810
  op_313{"op 313 · [] · 0x0000000140333229"}
  vn_275 -->|in 0| op_313
  vn_817 -->|in 1| op_313
  op_313 -->|out| vn_816
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_68 varnode
  class vn_83 varnode
  class vn_102 varnode
  class vn_104 varnode
  class vn_116 varnode
  class vn_121 varnode
  class vn_152 varnode
  class vn_240 varnode
  class vn_272 varnode
  class vn_273 varnode
  class vn_274 varnode
  class vn_275 varnode
  class vn_277 varnode
  class vn_279 varnode
  class vn_280 varnode
  class vn_282 varnode
  class vn_283 varnode
  class vn_285 varnode
  class vn_286 varnode
  class vn_287 varnode
  class vn_289 varnode
  class vn_293 varnode
  class vn_294 varnode
  class vn_296 varnode
  class vn_297 varnode
  class vn_299 varnode
  class vn_300 varnode
  class vn_301 varnode
  class vn_303 varnode
  class vn_359 varnode
  class vn_360 varnode
  class vn_777 varnode
  class vn_778 varnode
  class vn_804 varnode
  class vn_805 varnode
  class vn_806 varnode
  class vn_810 varnode
  class vn_816 varnode
  class vn_817 varnode
  class op_25 operation
  class op_32 operation
  class op_41 operation
  class op_46 operation
  class op_48 operation
  class op_62 operation
  class op_95 operation
  class op_97 operation
  class op_110 operation
  class op_111 operation
  class op_112 operation
  class op_113 operation
  class op_114 operation
  class op_115 operation
  class op_116 operation
  class op_117 operation
  class op_118 operation
  class op_119 operation
  class op_123 operation
  class op_140 operation
  class op_307 operation
  class op_310 operation
  class op_313 operation
```

- **Operations:** 23
- **Varnodes:** 39

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 25 | `0x0000000140333229` | `call` | 0 | v68 | _none_ |
| 32 | `0x0000000140333234` | `call` | 0 | v83, v359 | _none_ |
| 41 | `0x000000014033323c` | `==` | 0 | v804, v104 | v102 |
| 46 | `0x000000014033323e` | `goto` | 0 | v116, v102 | _none_ |
| 48 | `0x0000000140333244` | `&` | 2 | v804, v806 | v121 |
| 62 | `0x0000000140333262` | `goto` | 2 | v152 | _none_ |
| 95 | `0x0000000140333298` | `return` | 3 | v272, v273 | _none_ |
| 97 | `0x0000000140333264` | `call` | 1 | v240 | v277 |
| 110 | `0x0000000140333229` | `[]` | 0 | v777, v280 | v279 |
| 111 | `0x0000000140333234` | `[]` | 0 | v279, v283 | v282 |
| 112 | `0x0000000140333264` | `[]` | 1 | v282, v286 | v285 |
| 113 | `0x0000000140333298` | `copy` | 3 | v289 | v287 |
| 114 | `0x0000000140333284` | `MULTIEQUAL` | 3 | v282, v285 (0<-b2/out0/in0, 1<-b1/out0/in1) | v289 |
| 115 | `0x0000000140333229` | `[]` | 0 | v778, v294 | v293 |
| 116 | `0x0000000140333234` | `[]` | 0 | v293, v297 | v296 |
| 117 | `0x0000000140333264` | `[]` | 1 | v296, v300 | v299 |
| 118 | `0x0000000140333298` | `copy` | 3 | v303 | v301 |
| 119 | `0x0000000140333284` | `MULTIEQUAL` | 3 | v296, v299 (0<-b2/out0/in0, 1<-b1/out0/in1) | v303 |
| 123 | `0x0000000140333298` | `copy` | 3 | v810 | v273 |
| 140 | `0x0000000140333229` | `[]` | 0 | v274, v360 | v359 |
| 307 | `0x0000000140333234` | `[]` | 0 | v816, v805 | v804 |
| 310 | `0x0000000140333284` | `MULTIEQUAL` | 3 | v121, v277 (0<-b2/out0/in0, 1<-b1/out0/in1) | v810 |
| 313 | `0x0000000140333229` | `[]` | 0 | v275, v817 | v816 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v68 | `fspec:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v83 | `fspec:native_object_2` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v102 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 41 |
| v104 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v116 | `ram:0x0000000140333264` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v121 | `register:0x0000000000000000` | 4 bytes | uVar1 | 48 |
| v152 | `ram:0x0000000140333284` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v240 | `fspec:native_object_3` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v272 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v273 | `register:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 123 |
| v274 | `register:0x0000000000000008` | 8 bytes | param_1 | _input / undefined_ |
| v275 | `register:0x0000000000000010` | 4 bytes | param_2 | _input / undefined_ |
| v277 | `register:0x0000000000000000` | 4 bytes | uVar1 | 97 |
| v279 | `ram:0x0000000141842fd0` | 4 bytes | DAT_141842fd0 | 110 |
| v280 | `iop:native_object_4` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v282 | `ram:0x0000000141842fd0` | 4 bytes | DAT_141842fd0 | 111 |
| v283 | `iop:native_object_5` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v285 | `ram:0x0000000141842fd0` | 4 bytes | DAT_141842fd0 | 112 |
| v286 | `iop:native_object_6` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v287 | `ram:0x0000000141842fd0` | 4 bytes | DAT_141842fd0 | 113 |
| v289 | `ram:0x0000000141842fd0` | 4 bytes | DAT_141842fd0 | 114 |
| v293 | `ram:0x0000000141870478` | 4 bytes | DAT_141870478 | 115 |
| v294 | `iop:native_object_4` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v296 | `ram:0x0000000141870478` | 4 bytes | DAT_141870478 | 116 |
| v297 | `iop:native_object_5` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v299 | `ram:0x0000000141870478` | 4 bytes | DAT_141870478 | 117 |
| v300 | `iop:native_object_6` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v301 | `ram:0x0000000141870478` | 4 bytes | DAT_141870478 | 118 |
| v303 | `ram:0x0000000141870478` | 4 bytes | DAT_141870478 | 119 |
| v359 | `register:0x0000000000000018` | 8 bytes | param_1 | 140 |
| v360 | `iop:native_object_4` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v777 | `ram:0x0000000141842fd0` | 4 bytes | DAT_141842fd0 | _input / undefined_ |
| v778 | `ram:0x0000000141870478` | 4 bytes | DAT_141870478 | _input / undefined_ |
| v804 | `register:0x0000000000000038` | 4 bytes | param_2 | 307 |
| v805 | `iop:native_object_5` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v806 | `const:0x00000000000000ff` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v810 | `register:0x0000000000000000` | 4 bytes | uVar1 | 310 |
| v816 | `register:0x0000000000000038` | 4 bytes | param_2 | 313 |
| v817 | `iop:native_object_4` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |

#### Native High P-Code listing

```text
bool = %0x00000206:1(0x00014033323c:29) implied (consumed=0xff) (internal=<native-object-address>) (create=0x66)
code() = r0x000140333264:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x74)
code() = r0x000140333284:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x98)
int = RDX:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x113)
uint4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x68)
uint4 = #0xff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x326)
uint4 = %0x00000038:4(0x000140333229:139) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x330)
uint4 = %0x00000038:4(0x000140333234:133) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x324)
uint4 = RAX:4(0x000140333244:30) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x79)
uint4 = RAX:4(0x000140333264:61) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x115)
uint4 = RAX:4(0x000140333284:136) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x32a)
uint4 = RAX:4(0x000140333298:7b) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x111)
undefined8 = RBX(0x000140333229:8c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x167)
undefined8 = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x112)
xunknown4 = r0x000141842fd0:4(0x000140333229:6e) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x117)
xunknown4 = r0x000141842fd0:4(0x000140333234:6f) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x11a)
xunknown4 = r0x000141842fd0:4(0x000140333264:70) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x11d)
xunknown4 = r0x000141842fd0:4(0x000140333284:72) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x121)
xunknown4 = r0x000141842fd0:4(0x000140333298:71) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x11f)
xunknown4 = r0x000141842fd0:4(i) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x309)
xunknown4 = r0x000141870478:4(0x000140333229:73) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x125)
xunknown4 = r0x000141870478:4(0x000140333234:74) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x128)
xunknown4 = r0x000141870478:4(0x000140333264:75) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x12b)
xunknown4 = r0x000141870478:4(0x000140333284:77) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x12f)
xunknown4 = r0x000141870478:4(0x000140333298:76) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x12d)
xunknown4 = r0x000141870478:4(i) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x30a)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x110)
xunknown8 = fFUN_14032b5e0(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x53)
xunknown8 = fFUN_14032b6f4(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x44)
xunknown8 = frand(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xf0)
xunknown8 = i0x000140333229:19(free) (consumed=0x0) (internal=<native-object-address>) (create=0x118)
xunknown8 = i0x000140333229:19(free) (consumed=0x0) (internal=<native-object-address>) (create=0x126)
xunknown8 = i0x000140333229:19(free) (consumed=0x0) (internal=<native-object-address>) (create=0x168)
xunknown8 = i0x000140333229:19(free) (consumed=0x0) (internal=<native-object-address>) (create=0x331)
xunknown8 = i0x000140333234:20(free) (consumed=0x0) (internal=<native-object-address>) (create=0x11b)
xunknown8 = i0x000140333234:20(free) (consumed=0x0) (internal=<native-object-address>) (create=0x129)
xunknown8 = i0x000140333234:20(free) (consumed=0x0) (internal=<native-object-address>) (create=0x325)
xunknown8 = i0x000140333264:61(free) (consumed=0x0) (internal=<native-object-address>) (create=0x11e)
xunknown8 = i0x000140333264:61(free) (consumed=0x0) (internal=<native-object-address>) (create=0x12c)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

int __fastcall FUN_140333210(undefined8 param_1,int param_2)

{
  uint4 uVar1;

  FUN_14032b6f4();
  FUN_14032b5e0(param_1);
  if (param_2 == 0) {
    uVar1 = rand();
  }
  else {
    uVar1 = param_2 & 0xff;
  }
  return uVar1;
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
bool = %0x00000206:1(0x00014033323c:29) implied (consumed=0xff) (internal=<native-object-address>) (create=0x66)
code() = r0x000140333264:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x74)
code() = r0x000140333284:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x98)
int = RDX:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x113)
uint4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x68)
uint4 = #0xff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x326)
uint4 = %0x00000038:4(0x000140333229:139) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x330)
uint4 = %0x00000038:4(0x000140333234:133) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x324)
uint4 = RAX:4(0x000140333244:30) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x79)
uint4 = RAX:4(0x000140333264:61) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x115)
uint4 = RAX:4(0x000140333284:136) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x32a)
uint4 = RAX:4(0x000140333298:7b) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x111)
undefined8 = RBX(0x000140333229:8c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x167)
undefined8 = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x112)
xunknown4 = r0x000141842fd0:4(0x000140333229:6e) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x117)
xunknown4 = r0x000141842fd0:4(0x000140333234:6f) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x11a)
xunknown4 = r0x000141842fd0:4(0x000140333264:70) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x11d)
xunknown4 = r0x000141842fd0:4(0x000140333284:72) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x121)
xunknown4 = r0x000141842fd0:4(0x000140333298:71) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x11f)
xunknown4 = r0x000141842fd0:4(i) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x309)
xunknown4 = r0x000141870478:4(0x000140333229:73) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x125)
xunknown4 = r0x000141870478:4(0x000140333234:74) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x128)
xunknown4 = r0x000141870478:4(0x000140333264:75) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x12b)
xunknown4 = r0x000141870478:4(0x000140333284:77) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x12f)
xunknown4 = r0x000141870478:4(0x000140333298:76) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x12d)
xunknown4 = r0x000141870478:4(i) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x30a)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x110)
xunknown8 = fFUN_14032b5e0(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x53)
xunknown8 = fFUN_14032b6f4(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x44)
xunknown8 = frand(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xf0)
xunknown8 = i0x000140333229:19(free) (consumed=0x0) (internal=<native-object-address>) (create=0x118)
xunknown8 = i0x000140333229:19(free) (consumed=0x0) (internal=<native-object-address>) (create=0x126)
xunknown8 = i0x000140333229:19(free) (consumed=0x0) (internal=<native-object-address>) (create=0x168)
xunknown8 = i0x000140333229:19(free) (consumed=0x0) (internal=<native-object-address>) (create=0x331)
xunknown8 = i0x000140333234:20(free) (consumed=0x0) (internal=<native-object-address>) (create=0x11b)
xunknown8 = i0x000140333234:20(free) (consumed=0x0) (internal=<native-object-address>) (create=0x129)
xunknown8 = i0x000140333234:20(free) (consumed=0x0) (internal=<native-object-address>) (create=0x325)
xunknown8 = i0x000140333264:61(free) (consumed=0x0) (internal=<native-object-address>) (create=0x11e)
xunknown8 = i0x000140333264:61(free) (consumed=0x0) (internal=<native-object-address>) (create=0x12c)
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
| `0x0000000140333229` | 5 bytes | 25, 110, 115, 140, 313 | 44, 45, 46, 47, 48, 49 |
| `0x0000000140333234` | 5 bytes | 32, 111, 116, 307 | 53, 54, 55, 56, 57, 58, 59, 60 |
| `0x000000014033323c` | 2 bytes | 41 | 68, 70, 72 |
| `0x000000014033323e` | 2 bytes | 46 | 64 |
| `0x0000000140333244` | 4 bytes | 48 | 99, 100, 101, 102, 103, 104, 105, 106, 107, 108 |
| `0x0000000140333262` | 2 bytes | 62 | _none_ |
| `0x0000000140333264` | 5 bytes | 97, 112, 117 | 79, 80, 81, 82, 83, 84, 85, 86, 87, 88 |
| `0x0000000140333284` | 5 bytes | 114, 119, 310 | _none_ |
| `0x0000000140333298` | 1 bytes | 95, 113, 118, 123 | 115, 116, 117, 118 |

#### Debug instruction-to-C anchors

These debugger-oriented mappings associate each instruction with one source-line anchor; they are separate from the exact native Clang/P-Code provenance above.

| Machine address | Instruction length | C markup anchor | Mapping kind |
| --- | ---: | ---: | --- |
| `0x0000000140333210` | 5 bytes | 53 | data flow |
| `0x0000000140333215` | 1 bytes | 99 | data flow |
| `0x0000000140333216` | 4 bytes | 99 | coverage |
| `0x000000014033321a` | 5 bytes | 99 | coverage |
| `0x000000014033321f` | 2 bytes | 99 | data flow |
| `0x0000000140333221` | 3 bytes | 53 | data flow |
| `0x0000000140333224` | 5 bytes | 53 | coverage |
| `0x0000000140333229` | 5 bytes | 44 | semantic |
| `0x000000014033322e` | 3 bytes | 53 | data flow |
| `0x0000000140333231` | 3 bytes | 53 | coverage |
| `0x0000000140333234` | 5 bytes | 53 | semantic |
| `0x0000000140333239` | 3 bytes | 99 | coverage |
| `0x000000014033323c` | 2 bytes | 99 | data flow |
| `0x000000014033323e` | 2 bytes | 99 | data flow |
| `0x0000000140333240` | 4 bytes | 99 | coverage |
| `0x0000000140333244` | 4 bytes | 99 | semantic |
| `0x0000000140333248` | 4 bytes | 99 | data flow |
| `0x000000014033324c` | 3 bytes | 99 | coverage |
| `0x000000014033324f` | 8 bytes | 99 | coverage |
| `0x0000000140333257` | 4 bytes | 79 | coverage |
| `0x000000014033325b` | 4 bytes | 79 | coverage |
| `0x000000014033325f` | 3 bytes | 79 | coverage |
| `0x0000000140333262` | 2 bytes | 79 | coverage |
| `0x0000000140333264` | 5 bytes | 79 | semantic |
| `0x0000000140333269` | 4 bytes | 79 | coverage |
| `0x000000014033326d` | 4 bytes | 79 | data flow |
| `0x0000000140333271` | 3 bytes | 79 | coverage |
| `0x0000000140333274` | 8 bytes | 79 | coverage |
| `0x000000014033327c` | 4 bytes | 53 | coverage |
| `0x0000000140333280` | 4 bytes | 53 | coverage |
| `0x0000000140333284` | 5 bytes | 53 | data flow |
| `0x0000000140333289` | 5 bytes | 53 | coverage |
| `0x000000014033328e` | 5 bytes | 99 | coverage |
| `0x0000000140333293` | 4 bytes | 99 | coverage |
| `0x0000000140333297` | 1 bytes | 99 | data flow |
| `0x0000000140333298` | 1 bytes | 115 | semantic |

#### Clang markup nodes

| Node | Parent | Statement | Element | Content | Selectable | Primary operation | Operation refs | Varnode | Field offset | Originating machine addresses |
| ---: | ---: | ---: | --- | --- | --- | ---: | --- | ---: | ---: | --- |
| 0 | _none_ | _none_ | function |  | no | _none_ |  | _none_ |  | _none_ |
| 1 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 2 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 3 | 0 | _none_ | funcproto |  | no | _none_ |  | _none_ |  | _none_ |
| 4 | 3 | _none_ | return_type |  | yes | _none_ |  | 273 |  | _none_ |
| 5 | 4 | _none_ | type | int | yes | _none_ |  | _none_ |  | _none_ |
| 6 | 4 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 7 | 4 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 8 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 9 | 3 | _none_ | syntax | __fastcall | yes | _none_ |  | _none_ |  | _none_ |
| 10 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 11 | 3 | _none_ | funcname | FUN_140333210 | yes | _none_ |  | _none_ |  | _none_ |
| 12 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 13 | 3 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 14 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 15 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 16 | 15 | _none_ | type | undefined8 | yes | _none_ |  | _none_ |  | _none_ |
| 17 | 15 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 18 | 15 | _none_ | variable | param_1 | yes | _none_ |  | _none_ |  | _none_ |
| 19 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 20 | 3 | _none_ | syntax | , | yes | _none_ |  | _none_ |  | _none_ |
| 21 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 22 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 23 | 22 | _none_ | type | int | yes | _none_ |  | _none_ |  | _none_ |
| 24 | 22 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 25 | 22 | _none_ | variable | param_2 | yes | _none_ |  | _none_ |  | _none_ |
| 26 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 27 | 3 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 28 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 29 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 30 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 31 | 0 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 32 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 33 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 34 | 33 | _none_ | type | uint4 | yes | _none_ |  | _none_ |  | _none_ |
| 35 | 33 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 36 | 33 | _none_ | variable | uVar1 | yes | _none_ |  | _none_ |  | _none_ |
| 37 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 38 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 39 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 40 | 0 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 41 | 40 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 42 | 41 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 43 | 41 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 44 | 41 | 44 | statement |  | no | 25 | 25 | _none_ |  | `0x0000000140333229` |
| 45 | 44 | 44 | funcname | FUN_14032b6f4 | yes | 25 | 25 | _none_ |  | `0x0000000140333229` |
| 46 | 44 | 44 | syntax |  | yes | _none_ | 25 | _none_ |  | `0x0000000140333229` |
| 47 | 44 | 44 | syntax | ( | yes | _none_ | 25 | _none_ |  | `0x0000000140333229` |
| 48 | 44 | 44 | syntax |  | yes | _none_ | 25 | _none_ |  | `0x0000000140333229` |
| 49 | 44 | 44 | syntax | ) | yes | _none_ | 25 | _none_ |  | `0x0000000140333229` |
| 50 | 41 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 51 | 41 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 52 | 41 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 53 | 41 | 53 | statement |  | no | 32 | 32 | _none_ |  | `0x0000000140333234` |
| 54 | 53 | 53 | funcname | FUN_14032b5e0 | yes | 32 | 32 | _none_ |  | `0x0000000140333234` |
| 55 | 53 | 53 | syntax |  | yes | _none_ | 32 | _none_ |  | `0x0000000140333234` |
| 56 | 53 | 53 | syntax | ( | yes | _none_ | 32 | _none_ |  | `0x0000000140333234` |
| 57 | 53 | 53 | syntax |  | yes | _none_ | 32 | _none_ |  | `0x0000000140333234` |
| 58 | 53 | 53 | variable | param_1 | yes | 32 | 32 | 359 |  | `0x0000000140333234` |
| 59 | 53 | 53 | syntax |  | yes | _none_ | 32 | _none_ |  | `0x0000000140333234` |
| 60 | 53 | 53 | syntax | ) | yes | _none_ | 32 | _none_ |  | `0x0000000140333234` |
| 61 | 41 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 62 | 41 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 63 | 41 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 64 | 41 | _none_ | op | if | yes | 46 | 46 | _none_ |  | `0x000000014033323e` |
| 65 | 41 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 66 | 41 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 67 | 41 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 68 | 41 | _none_ | variable | param_2 | yes | 41 | 41 | 804 |  | `0x000000014033323c` |
| 69 | 41 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 70 | 41 | _none_ | op | == | yes | 41 | 41 | _none_ |  | `0x000000014033323c` |
| 71 | 41 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 72 | 41 | _none_ | variable | 0 | yes | 41 | 41 | 104 |  | `0x000000014033323c` |
| 73 | 41 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 74 | 41 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 75 | 41 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 76 | 41 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 77 | 41 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 78 | 77 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 79 | 77 | 79 | statement |  | no | 97 | 97 | _none_ |  | `0x0000000140333264` |
| 80 | 79 | 79 | variable | uVar1 | yes | 97 | 97 | 277 |  | `0x0000000140333264` |
| 81 | 79 | 79 | syntax |  | yes | _none_ | 97 | _none_ |  | `0x0000000140333264` |
| 82 | 79 | 79 | op | = | yes | 97 | 97 | _none_ |  | `0x0000000140333264` |
| 83 | 79 | 79 | syntax |  | yes | _none_ | 97 | _none_ |  | `0x0000000140333264` |
| 84 | 79 | 79 | funcname | rand | yes | 97 | 97 | _none_ |  | `0x0000000140333264` |
| 85 | 79 | 79 | syntax |  | yes | _none_ | 97 | _none_ |  | `0x0000000140333264` |
| 86 | 79 | 79 | syntax | ( | yes | _none_ | 97 | _none_ |  | `0x0000000140333264` |
| 87 | 79 | 79 | syntax |  | yes | _none_ | 97 | _none_ |  | `0x0000000140333264` |
| 88 | 79 | 79 | syntax | ) | yes | _none_ | 97 | _none_ |  | `0x0000000140333264` |
| 89 | 77 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 90 | 77 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 91 | 41 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 92 | 41 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 93 | 41 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 94 | 41 | _none_ | syntax | else | yes | _none_ |  | _none_ |  | _none_ |
| 95 | 41 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 96 | 41 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 97 | 41 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 98 | 97 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 99 | 97 | 99 | statement |  | no | 48 | 48 | _none_ |  | `0x0000000140333244` |
| 100 | 99 | 99 | variable | uVar1 | yes | 48 | 48 | 121 |  | `0x0000000140333244` |
| 101 | 99 | 99 | syntax |  | yes | _none_ | 48 | _none_ |  | `0x0000000140333244` |
| 102 | 99 | 99 | op | = | yes | 48 | 48 | _none_ |  | `0x0000000140333244` |
| 103 | 99 | 99 | syntax |  | yes | _none_ | 48 | _none_ |  | `0x0000000140333244` |
| 104 | 99 | 99 | variable | param_2 | yes | 48 | 48 | 804 |  | `0x0000000140333244` |
| 105 | 99 | 99 | syntax |  | yes | _none_ | 48 | _none_ |  | `0x0000000140333244` |
| 106 | 99 | 99 | op | & | yes | 48 | 48 | _none_ |  | `0x0000000140333244` |
| 107 | 99 | 99 | syntax |  | yes | _none_ | 48 | _none_ |  | `0x0000000140333244` |
| 108 | 99 | 99 | variable | 0xff | yes | 48 | 48 | 806 |  | `0x0000000140333244` |
| 109 | 97 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 110 | 97 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 111 | 41 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 112 | 41 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 113 | 40 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 114 | 113 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 115 | 113 | 115 | statement |  | no | 95 | 95, 123 | _none_ |  | `0x0000000140333298` |
| 116 | 115 | 115 | op | return | yes | 95 | 95, 123 | _none_ |  | `0x0000000140333298` |
| 117 | 115 | 115 | syntax |  | yes | _none_ | 95, 123 | _none_ |  | `0x0000000140333298` |
| 118 | 115 | 115 | variable | uVar1 | yes | 123 | 95, 123 | 810 |  | `0x0000000140333298` |
| 119 | 113 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 120 | 113 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 121 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 122 | 0 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 123 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 124 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |

#### Raw Clang markup

```xml

<function>
  <syntax></syntax>
  <break indent="0"/>
  <funcproto>
    <return_type varref="0x111">
      <type color="0x2" id="0xc00000fe2e3c3bdf">int</type>
      <syntax></syntax>
      <syntax></syntax>
    </return_type>
    <syntax> </syntax>
    <syntax color="0x0">__fastcall</syntax>
    <syntax> </syntax>
    <funcname color="0x3">FUN_140333210</funcname>
    <syntax></syntax>
    <syntax open="41">(</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000000">
      <type color="0x2" id="0xe465666a6c6d2ffd">undefined8</type>
      <syntax> </syntax>
      <variable color="0x6">param_1</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000001">
      <type color="0x2" id="0xc00000fe2e3c3bdf">int</type>
      <syntax> </syntax>
      <variable color="0x6">param_2</variable>
    </vardecl>
    <syntax></syntax>
    <syntax close="41">)</syntax>
  </funcproto>
  <break indent="0"/>
  <syntax></syntax>
  <break indent="0"/>
  <syntax>{</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000005">
    <type color="0x2" id="0xc0008520c290219f">uint4</type>
    <syntax> </syntax>
    <variable color="0x4">uVar1</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <block blockref="0">
    <block blockref="0">
      <syntax></syntax>
      <break indent="2"/>
      <statement opref="0x19">
        <funcname color="0x3" opref="0x19">FUN_14032b6f4</funcname>
        <syntax></syntax>
        <syntax open="53">(</syntax>
        <syntax></syntax>
        <syntax close="53">)</syntax>
      </statement>
      <syntax></syntax>
      <syntax>;</syntax>
      <break indent="2"/>
      <statement opref="0x20">
        <funcname color="0x3" opref="0x20">FUN_14032b5e0</funcname>
        <syntax></syntax>
        <syntax open="56">(</syntax>
        <syntax></syntax>
        <variable color="0x6" varref="0x167" opref="0x20">param_1</variable>
        <syntax></syntax>
        <syntax close="56">)</syntax>
      </statement>
      <syntax></syntax>
      <syntax>;</syntax>
      <break indent="2"/>
      <op color="0x0" opref="0x2e">if</op>
      <syntax> </syntax>
      <syntax open="57">(</syntax>
      <syntax></syntax>
      <variable color="0x6" varref="0x324" opref="0x29">param_2</variable>
      <syntax> </syntax>
      <op opref="0x29">==</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0x68" opref="0x29">0</variable>
      <syntax></syntax>
      <syntax close="57">)</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="1">
        <break indent="4"/>
        <statement opref="0x61">
          <variable color="0x4" varref="0x115" opref="0x61">uVar1</variable>
          <syntax> </syntax>
          <op opref="0x61">=</op>
          <syntax> </syntax>
          <funcname color="0x3" opref="0x61">rand</funcname>
          <syntax></syntax>
          <syntax open="64">(</syntax>
          <syntax></syntax>
          <syntax close="64">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
      <break indent="2"/>
      <syntax color="0x0">else</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="2">
        <break indent="4"/>
        <statement opref="0x30">
          <variable color="0x4" varref="0x79" opref="0x30">uVar1</variable>
          <syntax> </syntax>
          <op opref="0x30">=</op>
          <syntax> </syntax>
          <variable color="0x6" varref="0x324" opref="0x30">param_2</variable>
          <syntax> </syntax>
          <op opref="0x30">&amp;</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x326" opref="0x30">0xff</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
    </block>
    <block blockref="3">
      <break indent="2"/>
      <statement opref="0x5f">
        <op color="0x0" opref="0x5f">return</op>
        <syntax> </syntax>
        <variable color="0x4" varref="0x32a" opref="0x7b">uVar1</variable>
      </statement>
      <syntax></syntax>
      <syntax>;</syntax>
    </block>
  </block>
  <break indent="0"/>
  <syntax>}</syntax>
  <break indent="0"/>
  <syntax></syntax>
</function>
```

---

