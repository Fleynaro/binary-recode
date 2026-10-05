# Real-Binary Decompiler Function Report

> Complete machine-code fixtures passed through the compiled x86-64 SLEIGH language and native decompiler. This report preserves the decoder input, low P-Code, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `Example5SlotAppendEndToEnd`
- **Input format:** bounded function bytes; mapped SLEIGH read-ahead padding is excluded
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; input bytes, decoded addresses, and low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## Example5SlotAppendEndToEnd

> Example 5: the complete slot-append helper function.

### Overview

| Fact | Value |
| --- | --- |
| Function | `Example5SlotAppendEndToEnd` |
| Entry | `0x0000000141501684` |
| Function interval (end exclusive) | `[0x0000000141501684, 0x00000001415016f5)` |
| Input size | 113 bytes |
| Decoded instructions | 31 |
| SLEIGH P-Code operations | 140 |
| Native SSA operations / Varnodes | 51 / 90 |
| CFG blocks | 4 |
| Decoder context | addrsize=2, opsize=1, rexprefix=0, longMode=1 |
| C output size | 603 characters |

### INPUT

#### Decoder and bounded function image

- **Processor language:** `x86-64.sla`
- **SLEIGH context:** addrsize=2, opsize=1, rexprefix=0, longMode=1
- **Code entry:** `0x0000000141501684`
- **Mapped input bytes:** 113 (the function's bounded range)

### Exact function bytes

The bytes below are the bounded function image supplied to the decoder; read-ahead padding is excluded.

0x0000000141501684  48 89 5c 24 08 48 89 6c 24 10 48 89 74 24 18 57
0x0000000141501694  48 83 ec 20 0f b6 fa 49 8b e8 48 8b f2 48 8b 04
0x00000001415016a4  f9 48 8b d9 48 85 c0 74 06 83 78 40 07 75 19 b9
0x00000001415016b4  80 00 00 00 e8 87 f9 af fe 48 8b 0c fb 83 60 40
0x00000001415016c4  00 48 89 08 48 89 04 fb 8b 48 40 48 8b 5c 24 30
0x00000001415016d4  48 89 74 c8 48 48 8b 48 40 48 8b 74 24 40 48 89
0x00000001415016e4  6c c8 08 ff 40 40 48 8b 6c 24 38 48 83 c4 20 5f
0x00000001415016f4  c3

### SLEIGH assembly listing

| Address | Length | Bytes | Instruction | Low P-Code ops | Flow |
| --- | ---: | --- | --- | ---: | --- |
| `0x0000000141501684` | 5 | `48 89 5c 24 08` | `MOV qword ptr [RSP + 0x8],RBX` | 3 | sequential |
| `0x0000000141501689` | 5 | `48 89 6c 24 10` | `MOV qword ptr [RSP + 0x10],RBP` | 3 | sequential |
| `0x000000014150168e` | 5 | `48 89 74 24 18` | `MOV qword ptr [RSP + 0x18],RSI` | 3 | sequential |
| `0x0000000141501693` | 1 | `57` | `PUSH RDI` | 3 | sequential |
| `0x0000000141501694` | 4 | `48 83 ec 20` | `SUB RSP,0x20` | 9 | sequential |
| `0x0000000141501698` | 3 | `0f b6 fa` | `MOVZX EDI,DL` | 2 | sequential |
| `0x000000014150169b` | 3 | `49 8b e8` | `MOV RBP,R8` | 1 | sequential |
| `0x000000014150169e` | 3 | `48 8b f2` | `MOV RSI,RDX` | 1 | sequential |
| `0x00000001415016a1` | 4 | `48 8b 04 f9` | `MOV RAX,qword ptr [RCX + RDI*0x8]` | 4 | sequential |
| `0x00000001415016a5` | 3 | `48 8b d9` | `MOV RBX,RCX` | 1 | sequential |
| `0x00000001415016a8` | 3 | `48 85 c0` | `TEST RAX,RAX` | 9 | sequential |
| `0x00000001415016ab` | 2 | `74 06` | `JZ 0x1415016b3` | 1 | conditional branch → 0x00000001415016b3 |
| `0x00000001415016ad` | 4 | `83 78 40 07` | `CMP dword ptr [RAX + 0x40],0x7` | 12 | sequential |
| `0x00000001415016b1` | 2 | `75 19` | `JNZ 0x1415016cc` | 2 | conditional branch → 0x00000001415016cc |
| `0x00000001415016b3` | 5 | `b9 80 00 00 00` | `MOV ECX,0x80` | 1 | sequential |
| `0x00000001415016b8` | 5 | `e8 87 f9 af fe` | `CALL 0x140001044` | 3 | call → 0x0000000140001044 |
| `0x00000001415016bd` | 4 | `48 8b 0c fb` | `MOV RCX,qword ptr [RBX + RDI*0x8]` | 4 | sequential |
| `0x00000001415016c1` | 4 | `83 60 40 00` | `AND dword ptr [RAX + 0x40],0x0` | 15 | sequential |
| `0x00000001415016c5` | 3 | `48 89 08` | `MOV qword ptr [RAX],RCX` | 2 | sequential |
| `0x00000001415016c8` | 4 | `48 89 04 fb` | `MOV qword ptr [RBX + RDI*0x8],RAX` | 4 | sequential |
| `0x00000001415016cc` | 3 | `8b 48 40` | `MOV ECX,dword ptr [RAX + 0x40]` | 4 | sequential |
| `0x00000001415016cf` | 5 | `48 8b 5c 24 30` | `MOV RBX,qword ptr [RSP + 0x30]` | 3 | sequential |
| `0x00000001415016d4` | 5 | `48 89 74 c8 48` | `MOV qword ptr [RAX + RCX*0x8 + 0x48],RSI` | 5 | sequential |
| `0x00000001415016d9` | 4 | `48 8b 48 40` | `MOV RCX,qword ptr [RAX + 0x40]` | 3 | sequential |
| `0x00000001415016dd` | 5 | `48 8b 74 24 40` | `MOV RSI,qword ptr [RSP + 0x40]` | 3 | sequential |
| `0x00000001415016e2` | 5 | `48 89 6c c8 08` | `MOV qword ptr [RAX + RCX*0x8 + 0x8],RBP` | 5 | sequential |
| `0x00000001415016e7` | 3 | `ff 40 40` | `INC dword ptr [RAX + 0x40]` | 15 | sequential |
| `0x00000001415016ea` | 5 | `48 8b 6c 24 38` | `MOV RBP,qword ptr [RSP + 0x38]` | 3 | sequential |
| `0x00000001415016ef` | 4 | `48 83 c4 20` | `ADD RSP,0x20` | 9 | sequential |
| `0x00000001415016f3` | 1 | `5f` | `POP RDI` | 4 | sequential |
| `0x00000001415016f4` | 1 | `c3` | `RET` | 3 | return; terminal |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | void |
| Calling convention | default |
| Full prototype | void default (longlong param_1 @ register:0x0000000000000008:8, ulonglong param_2 @ register:0x0000000000000010:8, undefined8 param_3 @ register:0x0000000000000080:8) |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| param_1 | longlong | `register:0x0000000000000008:8` |
| param_2 | ulonglong | `register:0x0000000000000010:8` |
| param_3 | undefined8 | `register:0x0000000000000080:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| local_res8 | undefined8 | `stack:0x0000000000000008:8` | 0 | no |
| local_res10 | undefined8 | `stack:0x0000000000000010:8` | 0 | no |
| local_res18 | undefined8 | `stack:0x0000000000000018:8` | 0 | no |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| longlong | 8 bytes | unsigned integer | true | _no additional definition_ |
| ulonglong | 8 bytes | unsigned integer | true | _no additional definition_ |
| undefined8 | 8 bytes | unsigned integer | true | _no additional definition_ |
| void | 1 bytes | void | true | _no additional definition_ |

## Low P-Code (SLEIGH output)

This is the complete low-level P-Code materialized from the supplied instruction bytes before native high-level analysis.

```text
0
Basic Block 0 0x000141501684-0x0001415016ab
0x000141501684:0:	u0x00009d00(0x000141501684:0) = #0x8 + RSP(free)
0x000141501684:1:	u0x0000d500(0x000141501684:1) = RBX(free)
0x000141501684:2:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x000141501689:3:	u0x00009d00(0x000141501689:3) = #0x10 + RSP(free)
0x000141501689:4:	u0x0000d500(0x000141501689:4) = %0x00000028(free)
0x000141501689:5:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x00014150168e:6:	u0x00009d00(0x00014150168e:6) = #0x18 + RSP(free)
0x00014150168e:7:	u0x0000d500(0x00014150168e:7) = %0x00000030(free)
0x00014150168e:8:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x000141501693:9:	u0x0004f900(0x000141501693:9) = %0x00000038(free)
0x000141501693:a:	RSP(0x000141501693:a) = RSP(free) - #0x8
0x000141501693:b:	*(ram,RSP(free)) = u0x0004f900(free)
0x000141501694:c:	%0x00000200:1(0x000141501694:c) = RSP(free) < #0x20
0x000141501694:d:	%0x0000020b:1(0x000141501694:d) = SBORROW8(RSP(free),#0x20)
0x000141501694:e:	RSP(0x000141501694:e) = RSP(free) - #0x20
0x000141501694:f:	%0x00000207:1(0x000141501694:f) = RSP(free) s< #0x0
0x000141501694:10:	%0x00000206:1(0x000141501694:10) = RSP(free) == #0x0
0x000141501694:11:	u0x00058300(0x000141501694:11) = RSP(free) & #0xff
0x000141501694:12:	u0x00058400:1(0x000141501694:12) = POPCOUNT(u0x00058300(free))
0x000141501694:13:	u0x00058500:1(0x000141501694:13) = u0x00058400:1(free) & #0x1:1
0x000141501694:14:	%0x00000202:1(0x000141501694:14) = u0x00058500:1(free) == #0x0:1
0x000141501698:15:	%0x00000038:4(0x000141501698:15) = ZEXT14(RDX:1(free))
0x000141501698:16:	%0x00000038(0x000141501698:16) = ZEXT48(%0x00000038:4(free))
0x00014150169b:17:	%0x00000028(0x00014150169b:17) = R8(free)
0x00014150169e:18:	%0x00000030(0x00014150169e:18) = RDX(free)
0x0001415016a1:19:	u0x00009300(0x0001415016a1:19) = %0x00000038(free) * #0x8
0x0001415016a1:1a:	u0x00009500(0x0001415016a1:1a) = RCX(free) + u0x00009300(free)
0x0001415016a1:1b:	u0x00023e00(0x0001415016a1:1b) = *(ram,u0x00009500(free))
0x0001415016a1:1c:	RAX(0x0001415016a1:1c) = u0x00023e00(free)
0x0001415016a5:1d:	RBX(0x0001415016a5:1d) = RCX(free)
0x0001415016a8:1e:	%0x00000200:1(0x0001415016a8:1e) = #0x0:1
0x0001415016a8:1f:	%0x0000020b:1(0x0001415016a8:1f) = #0x0:1
0x0001415016a8:20:	u0x000d3500(0x0001415016a8:20) = RAX(free) & RAX(free)
0x0001415016a8:21:	%0x00000207:1(0x0001415016a8:21) = u0x000d3500(free) s< #0x0
0x0001415016a8:22:	%0x00000206:1(0x0001415016a8:22) = u0x000d3500(free) == #0x0
0x0001415016a8:23:	u0x00058300(0x0001415016a8:23) = u0x000d3500(free) & #0xff
0x0001415016a8:24:	u0x00058400:1(0x0001415016a8:24) = POPCOUNT(u0x00058300(free))
0x0001415016a8:25:	u0x00058500:1(0x0001415016a8:25) = u0x00058400:1(free) & #0x1:1
0x0001415016a8:26:	%0x00000202:1(0x0001415016a8:26) = u0x00058500:1(free) == #0x0:1
0x0001415016ab:27:	goto Block_0:0x0001415016b3 if (%0x00000206:1(free) != 0) else Block_0:0x0001415016ad
Basic Block 0 0x0001415016ad-0x0001415016b1
0x0001415016ad:28:	u0x00008f00(0x0001415016ad:28) = RAX(free) + #0x40
0x0001415016ad:29:	u0x00023d00:4(0x0001415016ad:29) = *(ram,u0x00008f00(free))
0x0001415016ad:2a:	u0x00078b00:4(0x0001415016ad:2a) = u0x00023d00:4(free)
0x0001415016ad:2b:	%0x00000200:1(0x0001415016ad:2b) = u0x00078b00:4(free) < #0x7:4
0x0001415016ad:2c:	%0x0000020b:1(0x0001415016ad:2c) = SBORROW4(u0x00078b00:4(free),#0x7:4)
0x0001415016ad:2d:	u0x00078d00:4(0x0001415016ad:2d) = u0x00078b00:4(free) - #0x7:4
0x0001415016ad:2e:	%0x00000207:1(0x0001415016ad:2e) = u0x00078d00:4(free) s< #0x0:4
0x0001415016ad:2f:	%0x00000206:1(0x0001415016ad:2f) = u0x00078d00:4(free) == #0x0:4
0x0001415016ad:30:	u0x00058300:4(0x0001415016ad:30) = u0x00078d00:4(free) & #0xff:4
0x0001415016ad:31:	u0x00058400:1(0x0001415016ad:31) = POPCOUNT(u0x00058300:4(free))
0x0001415016ad:32:	u0x00058500:1(0x0001415016ad:32) = u0x00058400:1(free) & #0x1:1
0x0001415016ad:33:	%0x00000202:1(0x0001415016ad:33) = u0x00058500:1(free) == #0x0:1
0x0001415016b1:34:	u0x00024f00:1(0x0001415016b1:34) = ! %0x00000206:1(free)
0x0001415016b1:35:	goto Block_0:0x0001415016cc if (u0x00024f00:1(free) != 0) else Block_0:0x0001415016b3
Basic Block 0 0x0001415016b3-0x0001415016c8
0x0001415016b3:36:	RCX(0x0001415016b3:36) = #0x80
0x0001415016b8:37:	RSP(0x0001415016b8:37) = RSP(free) - #0x8
0x0001415016b8:38:	call fFUN_140001044(free)
0x0001415016bd:39:	u0x00009300(0x0001415016bd:39) = %0x00000038(free) * #0x8
0x0001415016bd:3a:	u0x00009500(0x0001415016bd:3a) = RBX(free) + u0x00009300(free)
0x0001415016bd:3b:	u0x00023e00(0x0001415016bd:3b) = *(ram,u0x00009500(free))
0x0001415016bd:3c:	RCX(0x0001415016bd:3c) = u0x00023e00(free)
0x0001415016c1:3d:	u0x00008f00(0x0001415016c1:3d) = RAX(free) + #0x40
0x0001415016c1:3e:	%0x00000200:1(0x0001415016c1:3e) = #0x0:1
0x0001415016c1:3f:	%0x0000020b:1(0x0001415016c1:3f) = #0x0:1
0x0001415016c1:40:	u0x0000d400:4(0x0001415016c1:40) = *(ram,u0x00008f00(free))
0x0001415016c1:41:	u0x0000d400:4(0x0001415016c1:41) = u0x0000d400:4(free) & #0x0:4
0x0001415016c1:42:	*(ram,u0x00008f00(free)) = u0x0000d400:4(free)
0x0001415016c1:43:	u0x0000d400:4(0x0001415016c1:43) = *(ram,u0x00008f00(free))
0x0001415016c1:44:	%0x00000207:1(0x0001415016c1:44) = u0x0000d400:4(free) s< #0x0:4
0x0001415016c1:45:	u0x0000d400:4(0x0001415016c1:45) = *(ram,u0x00008f00(free))
0x0001415016c1:46:	%0x00000206:1(0x0001415016c1:46) = u0x0000d400:4(free) == #0x0:4
0x0001415016c1:47:	u0x0000d400:4(0x0001415016c1:47) = *(ram,u0x00008f00(free))
0x0001415016c1:48:	u0x00058300:4(0x0001415016c1:48) = u0x0000d400:4(free) & #0xff:4
0x0001415016c1:49:	u0x00058400:1(0x0001415016c1:49) = POPCOUNT(u0x00058300:4(free))
0x0001415016c1:4a:	u0x00058500:1(0x0001415016c1:4a) = u0x00058400:1(free) & #0x1:1
0x0001415016c1:4b:	%0x00000202:1(0x0001415016c1:4b) = u0x00058500:1(free) == #0x0:1
0x0001415016c5:4c:	u0x0000d500(0x0001415016c5:4c) = RCX(free)
0x0001415016c5:4d:	*(ram,RAX(free)) = u0x0000d500(free)
0x0001415016c8:4e:	u0x00009300(0x0001415016c8:4e) = %0x00000038(free) * #0x8
0x0001415016c8:4f:	u0x00009500(0x0001415016c8:4f) = RBX(free) + u0x00009300(free)
0x0001415016c8:50:	u0x0000d500(0x0001415016c8:50) = RAX(free)
0x0001415016c8:51:	*(ram,u0x00009500(free)) = u0x0000d500(free)
Basic Block 0 0x0001415016cc-0x0001415016f4
0x0001415016cc:52:	u0x00008f00(0x0001415016cc:52) = RAX(free) + #0x40
0x0001415016cc:53:	u0x00023d00:4(0x0001415016cc:53) = *(ram,u0x00008f00(free))
0x0001415016cc:54:	RCX:4(0x0001415016cc:54) = u0x00023d00:4(free)
0x0001415016cc:55:	RCX(0x0001415016cc:55) = ZEXT48(RCX:4(free))
0x0001415016cf:56:	u0x00009d00(0x0001415016cf:56) = #0x30 + RSP(free)
0x0001415016cf:57:	u0x00023e00(0x0001415016cf:57) = *(ram,u0x00009d00(free))
0x0001415016cf:58:	RBX(0x0001415016cf:58) = u0x00023e00(free)
0x0001415016d4:59:	u0x00009e00(0x0001415016d4:59) = #0x48 + RAX(free)
0x0001415016d4:5a:	u0x00009f00(0x0001415016d4:5a) = RCX(free) * #0x8
0x0001415016d4:5b:	u0x0000a100(0x0001415016d4:5b) = u0x00009e00(free) + u0x00009f00(free)
0x0001415016d4:5c:	u0x0000d500(0x0001415016d4:5c) = %0x00000030(free)
0x0001415016d4:5d:	*(ram,u0x0000a100(free)) = u0x0000d500(free)
0x0001415016d9:5e:	u0x00008f00(0x0001415016d9:5e) = RAX(free) + #0x40
0x0001415016d9:5f:	u0x00023e00(0x0001415016d9:5f) = *(ram,u0x00008f00(free))
0x0001415016d9:60:	RCX(0x0001415016d9:60) = u0x00023e00(free)
0x0001415016dd:61:	u0x00009d00(0x0001415016dd:61) = #0x40 + RSP(free)
0x0001415016dd:62:	u0x00023e00(0x0001415016dd:62) = *(ram,u0x00009d00(free))
0x0001415016dd:63:	%0x00000030(0x0001415016dd:63) = u0x00023e00(free)
0x0001415016e2:64:	u0x00009e00(0x0001415016e2:64) = #0x8 + RAX(free)
0x0001415016e2:65:	u0x00009f00(0x0001415016e2:65) = RCX(free) * #0x8
0x0001415016e2:66:	u0x0000a100(0x0001415016e2:66) = u0x00009e00(free) + u0x00009f00(free)
0x0001415016e2:67:	u0x0000d500(0x0001415016e2:67) = %0x00000028(free)
0x0001415016e2:68:	*(ram,u0x0000a100(free)) = u0x0000d500(free)
0x0001415016e7:69:	u0x00008f00(0x0001415016e7:69) = RAX(free) + #0x40
0x0001415016e7:6a:	u0x0000d400:4(0x0001415016e7:6a) = *(ram,u0x00008f00(free))
0x0001415016e7:6b:	%0x0000020b:1(0x0001415016e7:6b) = SCARRY4(u0x0000d400:4(free),#0x1:4)
0x0001415016e7:6c:	u0x0000d400:4(0x0001415016e7:6c) = *(ram,u0x00008f00(free))
0x0001415016e7:6d:	u0x0000d400:4(0x0001415016e7:6d) = u0x0000d400:4(free) + #0x1:4
0x0001415016e7:6e:	*(ram,u0x00008f00(free)) = u0x0000d400:4(free)
0x0001415016e7:6f:	u0x0000d400:4(0x0001415016e7:6f) = *(ram,u0x00008f00(free))
0x0001415016e7:70:	%0x00000207:1(0x0001415016e7:70) = u0x0000d400:4(free) s< #0x0:4
0x0001415016e7:71:	u0x0000d400:4(0x0001415016e7:71) = *(ram,u0x00008f00(free))
0x0001415016e7:72:	%0x00000206:1(0x0001415016e7:72) = u0x0000d400:4(free) == #0x0:4
0x0001415016e7:73:	u0x0000d400:4(0x0001415016e7:73) = *(ram,u0x00008f00(free))
0x0001415016e7:74:	u0x00058300:4(0x0001415016e7:74) = u0x0000d400:4(free) & #0xff:4
0x0001415016e7:75:	u0x00058400:1(0x0001415016e7:75) = POPCOUNT(u0x00058300:4(free))
0x0001415016e7:76:	u0x00058500:1(0x0001415016e7:76) = u0x00058400:1(free) & #0x1:1
0x0001415016e7:77:	%0x00000202:1(0x0001415016e7:77) = u0x00058500:1(free) == #0x0:1
0x0001415016ea:78:	u0x00009d00(0x0001415016ea:78) = #0x38 + RSP(free)
0x0001415016ea:79:	u0x00023e00(0x0001415016ea:79) = *(ram,u0x00009d00(free))
0x0001415016ea:7a:	%0x00000028(0x0001415016ea:7a) = u0x00023e00(free)
0x0001415016ef:7b:	%0x00000200:1(0x0001415016ef:7b) = CARRY8(RSP(free),#0x20)
0x0001415016ef:7c:	%0x0000020b:1(0x0001415016ef:7c) = SCARRY8(RSP(free),#0x20)
0x0001415016ef:7d:	RSP(0x0001415016ef:7d) = RSP(free) + #0x20
0x0001415016ef:7e:	%0x00000207:1(0x0001415016ef:7e) = RSP(free) s< #0x0
0x0001415016ef:7f:	%0x00000206:1(0x0001415016ef:7f) = RSP(free) == #0x0
0x0001415016ef:80:	u0x00058300(0x0001415016ef:80) = RSP(free) & #0xff
0x0001415016ef:81:	u0x00058400:1(0x0001415016ef:81) = POPCOUNT(u0x00058300(free))
0x0001415016ef:82:	u0x00058500:1(0x0001415016ef:82) = u0x00058400:1(free) & #0x1:1
0x0001415016ef:83:	%0x00000202:1(0x0001415016ef:83) = u0x00058500:1(free) == #0x0:1
0x0001415016f3:84:	u0x000a7200(0x0001415016f3:84) = #0x0
0x0001415016f3:85:	u0x000a7200(0x0001415016f3:85) = *(ram,RSP(free))
0x0001415016f3:86:	RSP(0x0001415016f3:86) = RSP(free) + #0x8
0x0001415016f3:87:	%0x00000038(0x0001415016f3:87) = u0x000a7200(free)
0x0001415016f4:88:	%0x00000288(0x0001415016f4:88) = *(ram,RSP(free))
0x0001415016f4:89:	RSP(0x0001415016f4:89) = RSP(free) + #0x8
0x0001415016f4:8a:	return(%0x00000288(free))
```

## Control-Flow Graph

### Control-flow graph

The diagram groups the SLEIGH instruction stream into basic blocks and uses decoded direct branch targets. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000141501684–0x00000001415016ac · 12 instructions&lt;br/&gt;JZ 0x1415016b3"]
  bb_1["B1 · 0x00000001415016ad–0x00000001415016b2 · 2 instructions&lt;br/&gt;JNZ 0x1415016cc"]
  bb_2["B2 · 0x00000001415016b3–0x00000001415016cb · 6 instructions&lt;br/&gt;MOV qword ptr [RBX + RDI*0x8],RAX"]
  bb_3["B3 · 0x00000001415016cc–0x00000001415016f4 · 11 instructions&lt;br/&gt;RET"]
  bb_0 -->|taken| bb_2
  bb_0 -->|fall-through| bb_1
  bb_1 -->|taken| bb_3
  bb_1 -->|fall-through| bb_2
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
| B0 | `0x0000000141501684–0x00000001415016ac` | 12 | `JZ 0x1415016b3` | B2 (taken), B1 (fall-through) |
| B1 | `0x00000001415016ad–0x00000001415016b2` | 2 | `JNZ 0x1415016cc` | B3 (taken), B2 (fall-through) |
| B2 | `0x00000001415016b3–0x00000001415016cb` | 6 | `MOV qword ptr [RBX + RDI*0x8],RAX` | B3 (next) |
| B3 | `0x00000001415016cc–0x00000001415016f4` | 11 | `RET` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  List block 0
    If block 0
      Condition block(||) 0
        Basic Block 0 0x000141501684-0x0001415016ab
        Basic Block 1 0x0001415016ad-0x0001415016b1
      Basic Block 2 0x0001415016b3-0x0001415016c8
    Basic Block 3 0x0001415016cc-0x0001415016f4
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000141501684"]
  high_block_1["High block 1 · 0x00000001415016ad"]
  high_block_2["High block 2 · 0x00000001415016b3"]
  high_block_3["High block 3 · 0x00000001415016cc"]
  high_block_0 -->|"out 0 / in 0"| high_block_1
  high_block_0 -->|"out 1 / in 0"| high_block_2
  high_block_1 -->|"out 0 / in 0"| high_block_3
  high_block_1 -->|"out 1 / in 1"| high_block_2
  high_block_2 -->|"out 0 / in 1"| high_block_3
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `ram` | `0x0000000141501684` |
| 1 | `ram` | `0x00000001415016ad` |
| 2 | `ram` | `0x00000001415016b3` |
| 3 | `ram` | `0x00000001415016cc` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 1 | 0 | 0 | _none_ |
| 0 | 2 | 1 | 0 | _none_ |
| 1 | 3 | 0 | 0 | _none_ |
| 1 | 2 | 1 | 1 | _none_ |
| 2 | 3 | 0 | 1 | _none_ |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_66["v66 · unique:0x0000000000009300 · 8 bytes"]
  vn_68["v68 · const:0x0000000000000008 · 8 bytes"]
  vn_69["v69 · unique:0x0000000000009500 · 8 bytes"]
  vn_72["v72 · unique:0x0000000000023e00 · 8 bytes · puVar1"]
  vn_73["v73 · const:native_object_1 · 8 bytes"]
  vn_89["v89 · register:0x0000000000000206 · 1 bytes"]
  vn_91["v91 · const:0x0000000000000000 · 8 bytes"]
  vn_103["v103 · ram:0x00000001415016b3 · 1 bytes"]
  vn_105["v105 · unique:0x0000000000008f00 · 8 bytes"]
  vn_108["v108 · unique:0x0000000000023d00 · 4 bytes"]
  vn_109["v109 · const:native_object_1 · 8 bytes"]
  vn_125["v125 · register:0x0000000000000206 · 1 bytes"]
  vn_141["v141 · ram:0x00000001415016cc · 1 bytes"]
  vn_149["v149 · fspec:native_object_2 · 8 bytes"]
  vn_150["v150 · unique:0x0000000000009300 · 8 bytes"]
  vn_152["v152 · const:0x0000000000000008 · 8 bytes"]
  vn_153["v153 · unique:0x0000000000009500 · 8 bytes"]
  vn_156["v156 · unique:0x0000000000023e00 · 8 bytes · uVar3"]
  vn_157["v157 · const:native_object_1 · 8 bytes"]
  vn_161["v161 · unique:0x0000000000008f00 · 8 bytes"]
  vn_174["v174 · const:native_object_1 · 8 bytes"]
  vn_205["v205 · const:native_object_1 · 8 bytes"]
  vn_208["v208 · unique:0x0000000000009300 · 8 bytes"]
  vn_210["v210 · const:0x0000000000000008 · 8 bytes"]
  vn_211["v211 · unique:0x0000000000009500 · 8 bytes"]
  vn_216["v216 · const:native_object_1 · 8 bytes"]
  vn_219["v219 · unique:0x0000000000008f00 · 8 bytes"]
  vn_222["v222 · unique:0x0000000000023d00 · 4 bytes"]
  vn_223["v223 · const:native_object_1 · 8 bytes"]
  vn_243["v243 · unique:0x000000000000a100 · 8 bytes"]
  vn_248["v248 · const:native_object_1 · 8 bytes"]
  vn_251["v251 · unique:0x0000000000008f00 · 8 bytes"]
  vn_254["v254 · unique:0x0000000000023e00 · 8 bytes"]
  vn_255["v255 · const:native_object_1 · 8 bytes"]
  vn_273["v273 · unique:0x000000000000a100 · 8 bytes"]
  vn_278["v278 · const:native_object_1 · 8 bytes"]
  vn_281["v281 · unique:0x0000000000008f00 · 8 bytes"]
  vn_290["v290 · unique:0x000000000000d400 · 4 bytes"]
  vn_291["v291 · const:native_object_1 · 8 bytes"]
  vn_293["v293 · unique:0x000000000000d400 · 4 bytes"]
  vn_295["v295 · const:0x0000000000000001 · 4 bytes"]
  vn_296["v296 · const:native_object_1 · 8 bytes"]
  vn_379["v379 · const:0x0000000000000000 · 8 bytes"]
  vn_380["v380 · register:0x0000000000000008 · 8 bytes · param_1"]
  vn_381["v381 · register:0x0000000000000010 · 8 bytes · param_2"]
  vn_382["v382 · register:0x0000000000000080 · 8 bytes · param_3"]
  vn_383["v383 · register:0x0000000000000000 · 8 bytes · puVar1"]
  vn_384["v384 · register:0x0000000000000000 · 8 bytes · puVar1"]
  vn_392["v392 · register:0x0000000000000008 · 8 bytes"]
  vn_419["v419 · register:0x0000000000000018 · 8 bytes · param_1"]
  vn_420["v420 · iop:native_object_3 · 8 bytes"]
  vn_431["v431 · register:0x0000000000000028 · 8 bytes · param_3"]
  vn_432["v432 · iop:native_object_3 · 8 bytes"]
  vn_433["v433 · register:0x0000000000000028 · 8 bytes · param_3"]
  vn_437["v437 · register:0x0000000000000030 · 8 bytes · param_2"]
  vn_438["v438 · iop:native_object_3 · 8 bytes"]
  vn_439["v439 · register:0x0000000000000030 · 8 bytes · param_2"]
  vn_447["v447 · register:0x0000000000000038 · 8 bytes · uVar2"]
  vn_449["v449 · register:0x0000000000000038 · 8 bytes · uVar2"]
  vn_450["v450 · iop:native_object_3 · 8 bytes"]
  vn_615["v615 · const:0x00000000000000ff · 8 bytes"]
  vn_618["v618 · const:0x0000000000000007 · 4 bytes"]
  vn_622["v622 · const:0x0000000000000000 · 4 bytes"]
  vn_652["v652 · const:0x0000000000000008 · 8 bytes"]
  vn_653["v653 · const:0x0000000000000008 · 8 bytes"]
  vn_655["v655 · const:0x0000000000000008 · 8 bytes"]
  vn_656["v656 · const:0x0000000000000008 · 8 bytes"]
  vn_658["v658 · const:0x0000000000000008 · 8 bytes"]
  vn_659["v659 · const:0x0000000000000008 · 8 bytes"]
  vn_663["v663 · const:0x0000000000000009 · 8 bytes"]
  vn_664["v664 · unique:0x0000000010000034 · 8 bytes"]
  vn_665["v665 · const:0x0000000000000008 · 8 bytes"]
  vn_667["v667 · const:0x0000000000000008 · 8 bytes"]
  vn_668["v668 · const:0x0000000000000008 · 8 bytes"]
  vn_672["v672 · const:0x0000000000000001 · 8 bytes"]
  vn_673["v673 · unique:0x0000000010000054 · 8 bytes"]
  vn_674["v674 · const:0x0000000000000008 · 8 bytes"]
  vn_676["v676 · const:0x0000000000000008 · 8 bytes"]
  vn_677["v677 · const:0x0000000000000008 · 8 bytes"]
  vn_679["v679 · unique:0x000000001000006c · 8 bytes"]
  vn_680["v680 · const:0x0000000000000000 · 4 bytes"]
  vn_681["v681 · unique:0x0000000010000074 · 8 bytes"]
  vn_682["v682 · const:0x0000000000000000 · 4 bytes"]
  vn_683["v683 · unique:0x000000001000007c · 8 bytes"]
  vn_684["v684 · const:0x0000000000000000 · 4 bytes"]
  vn_685["v685 · unique:0x0000000010000084 · 8 bytes"]
  vn_686["v686 · unique:0x000000001000008c · 8 bytes"]
  vn_687["v687 · unique:0x0000000010000094 · 8 bytes"]
  vn_688["v688 · unique:0x000000001000009c · 8 bytes"]
  vn_689["v689 · unique:0x00000000100000a4 · 8 bytes"]
  op_25{"op 25 · * · 0x00000001415016a1"}
  vn_447 -->|in 0| op_25
  vn_68 -->|in 1| op_25
  op_25 -->|out| vn_66
  op_26{"op 26 · + · 0x00000001415016a1"}
  vn_380 -->|in 0| op_26
  vn_66 -->|in 1| op_26
  op_26 -->|out| vn_685
  op_27{"op 27 · load · 0x00000001415016a1"}
  vn_73 -->|in 0| op_27
  vn_69 -->|in 1| op_27
  op_27 -->|out| vn_72
  op_34{"op 34 · == · 0x00000001415016a8"}
  vn_72 -->|in 0| op_34
  vn_91 -->|in 1| op_34
  op_34 -->|out| vn_89
  op_39{"op 39 · goto · 0x00000001415016ab"}
  vn_103 -->|in 0| op_39
  vn_89 -->|in 1| op_39
  op_41{"op 41 · load · 0x00000001415016ad"}
  vn_109 -->|in 0| op_41
  vn_105 -->|in 1| op_41
  op_41 -->|out| vn_679
  op_47{"op 47 · == · 0x00000001415016ad"}
  vn_108 -->|in 0| op_47
  vn_618 -->|in 1| op_47
  op_47 -->|out| vn_125
  op_53{"op 53 · goto · 0x00000001415016b1"}
  vn_141 -->|in 0| op_53
  vn_125 -->|in 1| op_53
  op_56{"op 56 · call · 0x00000001415016b8"}
  vn_149 -->|in 0| op_56
  op_56 -->|out| vn_383
  op_57{"op 57 · * · 0x00000001415016bd"}
  vn_449 -->|in 0| op_57
  vn_152 -->|in 1| op_57
  op_57 -->|out| vn_150
  op_58{"op 58 · + · 0x00000001415016bd"}
  vn_419 -->|in 0| op_58
  vn_150 -->|in 1| op_58
  op_58 -->|out| vn_686
  op_59{"op 59 · load · 0x00000001415016bd"}
  vn_157 -->|in 0| op_59
  vn_153 -->|in 1| op_59
  op_59 -->|out| vn_156
  op_66{"op 66 · store · 0x00000001415016c1"}
  vn_174 -->|in 0| op_66
  vn_687 -->|in 1| op_66
  vn_622 -->|in 2| op_66
  op_77{"op 77 · store · 0x00000001415016c5"}
  vn_205 -->|in 0| op_77
  vn_383 -->|in 1| op_77
  vn_156 -->|in 2| op_77
  op_78{"op 78 · * · 0x00000001415016c8"}
  vn_449 -->|in 0| op_78
  vn_210 -->|in 1| op_78
  op_78 -->|out| vn_208
  op_79{"op 79 · + · 0x00000001415016c8"}
  vn_419 -->|in 0| op_79
  vn_208 -->|in 1| op_79
  op_79 -->|out| vn_688
  op_81{"op 81 · store · 0x00000001415016c8"}
  vn_216 -->|in 0| op_81
  vn_211 -->|in 1| op_81
  vn_383 -->|in 2| op_81
  op_83{"op 83 · load · 0x00000001415016cc"}
  vn_223 -->|in 0| op_83
  vn_219 -->|in 1| op_83
  op_83 -->|out| vn_681
  op_93{"op 93 · store · 0x00000001415016d4"}
  vn_248 -->|in 0| op_93
  vn_243 -->|in 1| op_93
  vn_439 -->|in 2| op_93
  op_95{"op 95 · load · 0x00000001415016d9"}
  vn_255 -->|in 0| op_95
  vn_251 -->|in 1| op_95
  op_95 -->|out| vn_254
  op_104{"op 104 · store · 0x00000001415016e2"}
  vn_278 -->|in 0| op_104
  vn_273 -->|in 1| op_104
  vn_433 -->|in 2| op_104
  op_108{"op 108 · load · 0x00000001415016e7"}
  vn_291 -->|in 0| op_108
  vn_281 -->|in 1| op_108
  op_108 -->|out| vn_683
  op_109{"op 109 · + · 0x00000001415016e7"}
  vn_290 -->|in 0| op_109
  vn_295 -->|in 1| op_109
  op_109 -->|out| vn_293
  op_110{"op 110 · store · 0x00000001415016e7"}
  vn_296 -->|in 0| op_110
  vn_689 -->|in 1| op_110
  vn_293 -->|in 2| op_110
  op_138{"op 138 · return · 0x00000001415016f4"}
  vn_379 -->|in 0| op_138
  op_140{"op 140 · MULTIEQUAL · 0x00000001415016cc"}
  vn_72 -->|in 0| op_140
  vn_383 -->|in 1| op_140
  op_140 -->|out| vn_384
  op_143{"op 143 · ZEXT · 0x00000001415016cc"}
  vn_222 -->|in 0| op_143
  op_143 -->|out| vn_392
  op_153{"op 153 · [] · 0x00000001415016b8"}
  vn_380 -->|in 0| op_153
  vn_420 -->|in 1| op_153
  op_153 -->|out| vn_419
  op_157{"op 157 · [] · 0x00000001415016b8"}
  vn_382 -->|in 0| op_157
  vn_432 -->|in 1| op_157
  op_157 -->|out| vn_431
  op_158{"op 158 · MULTIEQUAL · 0x00000001415016cc"}
  vn_382 -->|in 0| op_158
  vn_431 -->|in 1| op_158
  op_158 -->|out| vn_433
  op_159{"op 159 · [] · 0x00000001415016b8"}
  vn_381 -->|in 0| op_159
  vn_438 -->|in 1| op_159
  op_159 -->|out| vn_437
  op_160{"op 160 · MULTIEQUAL · 0x00000001415016cc"}
  vn_381 -->|in 0| op_160
  vn_437 -->|in 1| op_160
  op_160 -->|out| vn_439
  op_163{"op 163 · &amp; · 0x0000000141501698"}
  vn_381 -->|in 0| op_163
  vn_615 -->|in 1| op_163
  op_163 -->|out| vn_447
  op_164{"op 164 · [] · 0x00000001415016b8"}
  vn_447 -->|in 0| op_164
  vn_450 -->|in 1| op_164
  op_164 -->|out| vn_449
  op_225{"op 225 · + · 0x00000001415016ad"}
  vn_72 -->|in 0| op_225
  vn_652 -->|in 1| op_225
  vn_653 -->|in 2| op_225
  op_225 -->|out| vn_105
  op_226{"op 226 · + · 0x00000001415016c1"}
  vn_383 -->|in 0| op_226
  vn_655 -->|in 1| op_226
  vn_656 -->|in 2| op_226
  op_226 -->|out| vn_161
  op_227{"op 227 · + · 0x00000001415016cc"}
  vn_384 -->|in 0| op_227
  vn_658 -->|in 1| op_227
  vn_659 -->|in 2| op_227
  op_227 -->|out| vn_219
  op_229{"op 229 · + · 0x00000001415016d4"}
  vn_392 -->|in 0| op_229
  vn_663 -->|in 1| op_229
  op_229 -->|out| vn_664
  op_230{"op 230 · + · 0x00000001415016d4"}
  vn_384 -->|in 0| op_230
  vn_664 -->|in 1| op_230
  vn_665 -->|in 2| op_230
  op_230 -->|out| vn_243
  op_231{"op 231 · + · 0x00000001415016d9"}
  vn_384 -->|in 0| op_231
  vn_667 -->|in 1| op_231
  vn_668 -->|in 2| op_231
  op_231 -->|out| vn_251
  op_233{"op 233 · + · 0x00000001415016e2"}
  vn_254 -->|in 0| op_233
  vn_672 -->|in 1| op_233
  op_233 -->|out| vn_673
  op_234{"op 234 · + · 0x00000001415016e2"}
  vn_384 -->|in 0| op_234
  vn_673 -->|in 1| op_234
  vn_674 -->|in 2| op_234
  op_234 -->|out| vn_273
  op_235{"op 235 · + · 0x00000001415016e7"}
  vn_384 -->|in 0| op_235
  vn_676 -->|in 1| op_235
  vn_677 -->|in 2| op_235
  op_235 -->|out| vn_281
  op_236{"op 236 · SUB · 0x00000001415016ad"}
  vn_679 -->|in 0| op_236
  vn_680 -->|in 1| op_236
  op_236 -->|out| vn_108
  op_237{"op 237 · SUB · 0x00000001415016cc"}
  vn_681 -->|in 0| op_237
  vn_682 -->|in 1| op_237
  op_237 -->|out| vn_222
  op_238{"op 238 · SUB · 0x00000001415016e7"}
  vn_683 -->|in 0| op_238
  vn_684 -->|in 1| op_238
  op_238 -->|out| vn_290
  op_239{"op 239 · (cast) · 0x00000001415016a1"}
  vn_685 -->|in 0| op_239
  op_239 -->|out| vn_69
  op_240{"op 240 · (cast) · 0x00000001415016bd"}
  vn_686 -->|in 0| op_240
  op_240 -->|out| vn_153
  op_241{"op 241 · (cast) · 0x00000001415016c1"}
  vn_161 -->|in 0| op_241
  op_241 -->|out| vn_687
  op_242{"op 242 · (cast) · 0x00000001415016c8"}
  vn_688 -->|in 0| op_242
  op_242 -->|out| vn_211
  op_243{"op 243 · (cast) · 0x00000001415016e7"}
  vn_281 -->|in 0| op_243
  op_243 -->|out| vn_689
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_66 varnode
  class vn_68 varnode
  class vn_69 varnode
  class vn_72 varnode
  class vn_73 varnode
  class vn_89 varnode
  class vn_91 varnode
  class vn_103 varnode
  class vn_105 varnode
  class vn_108 varnode
  class vn_109 varnode
  class vn_125 varnode
  class vn_141 varnode
  class vn_149 varnode
  class vn_150 varnode
  class vn_152 varnode
  class vn_153 varnode
  class vn_156 varnode
  class vn_157 varnode
  class vn_161 varnode
  class vn_174 varnode
  class vn_205 varnode
  class vn_208 varnode
  class vn_210 varnode
  class vn_211 varnode
  class vn_216 varnode
  class vn_219 varnode
  class vn_222 varnode
  class vn_223 varnode
  class vn_243 varnode
  class vn_248 varnode
  class vn_251 varnode
  class vn_254 varnode
  class vn_255 varnode
  class vn_273 varnode
  class vn_278 varnode
  class vn_281 varnode
  class vn_290 varnode
  class vn_291 varnode
  class vn_293 varnode
  class vn_295 varnode
  class vn_296 varnode
  class vn_379 varnode
  class vn_380 varnode
  class vn_381 varnode
  class vn_382 varnode
  class vn_383 varnode
  class vn_384 varnode
  class vn_392 varnode
  class vn_419 varnode
  class vn_420 varnode
  class vn_431 varnode
  class vn_432 varnode
  class vn_433 varnode
  class vn_437 varnode
  class vn_438 varnode
  class vn_439 varnode
  class vn_447 varnode
  class vn_449 varnode
  class vn_450 varnode
  class vn_615 varnode
  class vn_618 varnode
  class vn_622 varnode
  class vn_652 varnode
  class vn_653 varnode
  class vn_655 varnode
  class vn_656 varnode
  class vn_658 varnode
  class vn_659 varnode
  class vn_663 varnode
  class vn_664 varnode
  class vn_665 varnode
  class vn_667 varnode
  class vn_668 varnode
  class vn_672 varnode
  class vn_673 varnode
  class vn_674 varnode
  class vn_676 varnode
  class vn_677 varnode
  class vn_679 varnode
  class vn_680 varnode
  class vn_681 varnode
  class vn_682 varnode
  class vn_683 varnode
  class vn_684 varnode
  class vn_685 varnode
  class vn_686 varnode
  class vn_687 varnode
  class vn_688 varnode
  class vn_689 varnode
  class op_25 operation
  class op_26 operation
  class op_27 operation
  class op_34 operation
  class op_39 operation
  class op_41 operation
  class op_47 operation
  class op_53 operation
  class op_56 operation
  class op_57 operation
  class op_58 operation
  class op_59 operation
  class op_66 operation
  class op_77 operation
  class op_78 operation
  class op_79 operation
  class op_81 operation
  class op_83 operation
  class op_93 operation
  class op_95 operation
  class op_104 operation
  class op_108 operation
  class op_109 operation
  class op_110 operation
  class op_138 operation
  class op_140 operation
  class op_143 operation
  class op_153 operation
  class op_157 operation
  class op_158 operation
  class op_159 operation
  class op_160 operation
  class op_163 operation
  class op_164 operation
  class op_225 operation
  class op_226 operation
  class op_227 operation
  class op_229 operation
  class op_230 operation
  class op_231 operation
  class op_233 operation
  class op_234 operation
  class op_235 operation
  class op_236 operation
  class op_237 operation
  class op_238 operation
  class op_239 operation
  class op_240 operation
  class op_241 operation
  class op_242 operation
  class op_243 operation
```

- **Operations:** 51
- **Varnodes:** 90

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 25 | `0x00000001415016a1` | `*` | 0 | v447, v68 | v66 |
| 26 | `0x00000001415016a1` | `+` | 0 | v380, v66 | v685 |
| 27 | `0x00000001415016a1` | `load` | 0 | v73, v69 | v72 |
| 34 | `0x00000001415016a8` | `==` | 0 | v72, v91 | v89 |
| 39 | `0x00000001415016ab` | `goto` | 0 | v103, v89 | _none_ |
| 41 | `0x00000001415016ad` | `load` | 1 | v109, v105 | v679 |
| 47 | `0x00000001415016ad` | `==` | 1 | v108, v618 | v125 |
| 53 | `0x00000001415016b1` | `goto` | 1 | v141, v125 | _none_ |
| 56 | `0x00000001415016b8` | `call` | 2 | v149 | v383 |
| 57 | `0x00000001415016bd` | `*` | 2 | v449, v152 | v150 |
| 58 | `0x00000001415016bd` | `+` | 2 | v419, v150 | v686 |
| 59 | `0x00000001415016bd` | `load` | 2 | v157, v153 | v156 |
| 66 | `0x00000001415016c1` | `store` | 2 | v174, v687, v622 | _none_ |
| 77 | `0x00000001415016c5` | `store` | 2 | v205, v383, v156 | _none_ |
| 78 | `0x00000001415016c8` | `*` | 2 | v449, v210 | v208 |
| 79 | `0x00000001415016c8` | `+` | 2 | v419, v208 | v688 |
| 81 | `0x00000001415016c8` | `store` | 2 | v216, v211, v383 | _none_ |
| 83 | `0x00000001415016cc` | `load` | 3 | v223, v219 | v681 |
| 93 | `0x00000001415016d4` | `store` | 3 | v248, v243, v439 | _none_ |
| 95 | `0x00000001415016d9` | `load` | 3 | v255, v251 | v254 |
| 104 | `0x00000001415016e2` | `store` | 3 | v278, v273, v433 | _none_ |
| 108 | `0x00000001415016e7` | `load` | 3 | v291, v281 | v683 |
| 109 | `0x00000001415016e7` | `+` | 3 | v290, v295 | v293 |
| 110 | `0x00000001415016e7` | `store` | 3 | v296, v689, v293 | _none_ |
| 138 | `0x00000001415016f4` | `return` | 3 | v379 | _none_ |
| 140 | `0x00000001415016cc` | `MULTIEQUAL` | 3 | v72, v383 (0<-b1/out0/in0, 1<-b2/out0/in1) | v384 |
| 143 | `0x00000001415016cc` | `ZEXT` | 3 | v222 | v392 |
| 153 | `0x00000001415016b8` | `[]` | 2 | v380, v420 | v419 |
| 157 | `0x00000001415016b8` | `[]` | 2 | v382, v432 | v431 |
| 158 | `0x00000001415016cc` | `MULTIEQUAL` | 3 | v382, v431 (0<-b1/out0/in0, 1<-b2/out0/in1) | v433 |
| 159 | `0x00000001415016b8` | `[]` | 2 | v381, v438 | v437 |
| 160 | `0x00000001415016cc` | `MULTIEQUAL` | 3 | v381, v437 (0<-b1/out0/in0, 1<-b2/out0/in1) | v439 |
| 163 | `0x0000000141501698` | `&` | 0 | v381, v615 | v447 |
| 164 | `0x00000001415016b8` | `[]` | 2 | v447, v450 | v449 |
| 225 | `0x00000001415016ad` | `+` | 1 | v72, v652, v653 | v105 |
| 226 | `0x00000001415016c1` | `+` | 2 | v383, v655, v656 | v161 |
| 227 | `0x00000001415016cc` | `+` | 3 | v384, v658, v659 | v219 |
| 229 | `0x00000001415016d4` | `+` | 3 | v392, v663 | v664 |
| 230 | `0x00000001415016d4` | `+` | 3 | v384, v664, v665 | v243 |
| 231 | `0x00000001415016d9` | `+` | 3 | v384, v667, v668 | v251 |
| 233 | `0x00000001415016e2` | `+` | 3 | v254, v672 | v673 |
| 234 | `0x00000001415016e2` | `+` | 3 | v384, v673, v674 | v273 |
| 235 | `0x00000001415016e7` | `+` | 3 | v384, v676, v677 | v281 |
| 236 | `0x00000001415016ad` | `SUB` | 1 | v679, v680 | v108 |
| 237 | `0x00000001415016cc` | `SUB` | 3 | v681, v682 | v222 |
| 238 | `0x00000001415016e7` | `SUB` | 3 | v683, v684 | v290 |
| 239 | `0x00000001415016a1` | `(cast)` | 0 | v685 | v69 |
| 240 | `0x00000001415016bd` | `(cast)` | 2 | v686 | v153 |
| 241 | `0x00000001415016c1` | `(cast)` | 2 | v161 | v687 |
| 242 | `0x00000001415016c8` | `(cast)` | 2 | v688 | v211 |
| 243 | `0x00000001415016e7` | `(cast)` | 3 | v281 | v689 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v66 | `unique:0x0000000000009300` | 8 bytes | _temporary / unnamed_ | 25 |
| v68 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v69 | `unique:0x0000000000009500` | 8 bytes | _temporary / unnamed_ | 239 |
| v72 | `unique:0x0000000000023e00` | 8 bytes | puVar1 | 27 |
| v73 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v89 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 34 |
| v91 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v103 | `ram:0x00000001415016b3` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v105 | `unique:0x0000000000008f00` | 8 bytes | _temporary / unnamed_ | 225 |
| v108 | `unique:0x0000000000023d00` | 4 bytes | _temporary / unnamed_ | 236 |
| v109 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v125 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 47 |
| v141 | `ram:0x00000001415016cc` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v149 | `fspec:native_object_2` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v150 | `unique:0x0000000000009300` | 8 bytes | _temporary / unnamed_ | 57 |
| v152 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v153 | `unique:0x0000000000009500` | 8 bytes | _temporary / unnamed_ | 240 |
| v156 | `unique:0x0000000000023e00` | 8 bytes | uVar3 | 59 |
| v157 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v161 | `unique:0x0000000000008f00` | 8 bytes | _temporary / unnamed_ | 226 |
| v174 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v205 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v208 | `unique:0x0000000000009300` | 8 bytes | _temporary / unnamed_ | 78 |
| v210 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v211 | `unique:0x0000000000009500` | 8 bytes | _temporary / unnamed_ | 242 |
| v216 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v219 | `unique:0x0000000000008f00` | 8 bytes | _temporary / unnamed_ | 227 |
| v222 | `unique:0x0000000000023d00` | 4 bytes | _temporary / unnamed_ | 237 |
| v223 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v243 | `unique:0x000000000000a100` | 8 bytes | _temporary / unnamed_ | 230 |
| v248 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v251 | `unique:0x0000000000008f00` | 8 bytes | _temporary / unnamed_ | 231 |
| v254 | `unique:0x0000000000023e00` | 8 bytes | _temporary / unnamed_ | 95 |
| v255 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v273 | `unique:0x000000000000a100` | 8 bytes | _temporary / unnamed_ | 234 |
| v278 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v281 | `unique:0x0000000000008f00` | 8 bytes | _temporary / unnamed_ | 235 |
| v290 | `unique:0x000000000000d400` | 4 bytes | _temporary / unnamed_ | 238 |
| v291 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v293 | `unique:0x000000000000d400` | 4 bytes | _temporary / unnamed_ | 109 |
| v295 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v296 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v379 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v380 | `register:0x0000000000000008` | 8 bytes | param_1 | _input / undefined_ |
| v381 | `register:0x0000000000000010` | 8 bytes | param_2 | _input / undefined_ |
| v382 | `register:0x0000000000000080` | 8 bytes | param_3 | _input / undefined_ |
| v383 | `register:0x0000000000000000` | 8 bytes | puVar1 | 56 |
| v384 | `register:0x0000000000000000` | 8 bytes | puVar1 | 140 |
| v392 | `register:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | 143 |
| v419 | `register:0x0000000000000018` | 8 bytes | param_1 | 153 |
| v420 | `iop:native_object_3` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v431 | `register:0x0000000000000028` | 8 bytes | param_3 | 157 |
| v432 | `iop:native_object_3` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v433 | `register:0x0000000000000028` | 8 bytes | param_3 | 158 |
| v437 | `register:0x0000000000000030` | 8 bytes | param_2 | 159 |
| v438 | `iop:native_object_3` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v439 | `register:0x0000000000000030` | 8 bytes | param_2 | 160 |
| v447 | `register:0x0000000000000038` | 8 bytes | uVar2 | 163 |
| v449 | `register:0x0000000000000038` | 8 bytes | uVar2 | 164 |
| v450 | `iop:native_object_3` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v615 | `const:0x00000000000000ff` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v618 | `const:0x0000000000000007` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v622 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v652 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v653 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v655 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v656 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v658 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v659 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v663 | `const:0x0000000000000009` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v664 | `unique:0x0000000010000034` | 8 bytes | _temporary / unnamed_ | 229 |
| v665 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v667 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v668 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v672 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v673 | `unique:0x0000000010000054` | 8 bytes | _temporary / unnamed_ | 233 |
| v674 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v676 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v677 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v679 | `unique:0x000000001000006c` | 8 bytes | _temporary / unnamed_ | 41 |
| v680 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v681 | `unique:0x0000000010000074` | 8 bytes | _temporary / unnamed_ | 83 |
| v682 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v683 | `unique:0x000000001000007c` | 8 bytes | _temporary / unnamed_ | 108 |
| v684 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v685 | `unique:0x0000000010000084` | 8 bytes | _temporary / unnamed_ | 26 |
| v686 | `unique:0x000000001000008c` | 8 bytes | _temporary / unnamed_ | 58 |
| v687 | `unique:0x0000000010000094` | 8 bytes | _temporary / unnamed_ | 241 |
| v688 | `unique:0x000000001000009c` | 8 bytes | _temporary / unnamed_ | 79 |
| v689 | `unique:0x00000000100000a4` | 8 bytes | _temporary / unnamed_ | 243 |

#### Native High P-Code listing

```text
bool = %0x00000206:1(0x0001415016a8:22) implied (consumed=0xff) (internal=<native-object-address>) (create=0x59)
bool = %0x00000206:1(0x0001415016ad:2f) implied (consumed=0xff) (internal=<native-object-address>) (create=0x7d)
code() = r0x0001415016b3:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x67)
code() = r0x0001415016cc:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x8d)
int4 * = u0x100000a4(0x0001415016e7:f3) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2b1)
int4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x127)
int4 = #0x7:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x26a)
int4 = u0x0000d400:4(0x0001415016e7:6d) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x125)
int4 = u0x0000d400:4(0x0001415016e7:ee) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x122)
int4 = u0x00023d00:4(0x0001415016ad:ec) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6c)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x28c)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x28d)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x28f)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x290)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x292)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x293)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x299)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x29b)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x29c)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a2)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a4)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a5)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x44)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x98)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd2)
longlong = RBX(0x0001415016b8:99) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1a3)
longlong = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17c)
longlong = u0x10000084(0x0001415016a1:1a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2ad)
longlong = u0x1000008c(0x0001415016bd:3a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2ae)
longlong = u0x1000009c(0x0001415016c8:4f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2b0)
uint4 = u0x00023d00:4(0x0001415016cc:ed) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xde)
uint8 = #0x9 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x297)
uint8 = #0xff (consumed=0x1fffffffffffffff) (internal=<native-object-address>) (create=0x267)
uint8 = %0x00000038(0x000141501698:a3) mapped (consumed=0x1fffffffffffffff) (internal=<native-object-address>) (create=0x1bf)
uint8 = %0x00000038(0x0001415016b8:a4) (consumed=0x1fffffffffffffff) (internal=<native-object-address>) (create=0x1c1)
uint8 = RCX(0x0001415016cc:8f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x188)
uint8 = u0x00009300(0x0001415016a1:19) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x42)
uint8 = u0x00009300(0x0001415016bd:39) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x96)
uint8 = u0x00009300(0x0001415016c8:4e) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd0)
uint8 = u0x10000034(0x0001415016d4:e5) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x298)
ulonglong = RDX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17d)
undefined8 * * = u0x00009500(0x0001415016a1:ef) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x45)
undefined8 * * = u0x00009500(0x0001415016c8:f2) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd3)
undefined8 * = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5b)
undefined8 * = RAX(0x0001415016b8:38) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17f)
undefined8 * = RAX(0x0001415016cc:8c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x180)
undefined8 * = u0x00008f00(0x0001415016ad:e1) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x69)
undefined8 * = u0x00008f00(0x0001415016c1:e2) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa1)
undefined8 * = u0x00008f00(0x0001415016cc:e3) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xdb)
undefined8 * = u0x00008f00(0x0001415016d9:e7) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xfb)
undefined8 * = u0x00008f00(0x0001415016e7:eb) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x119)
undefined8 * = u0x00009500(0x0001415016bd:f0) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x99)
undefined8 * = u0x0000a100(0x0001415016d4:e6) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xf3)
undefined8 * = u0x0000a100(0x0001415016e2:ea) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x111)
undefined8 * = u0x00023e00(0x0001415016a1:1b) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x48)
undefined8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a0)
undefined8 = %0x00000028(0x0001415016b8:9d) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1af)
undefined8 = %0x00000028(0x0001415016cc:9e) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1b1)
undefined8 = %0x00000030(0x0001415016b8:9f) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1b5)
undefined8 = %0x00000030(0x0001415016cc:a0) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1b7)
undefined8 = R8(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17e)
undefined8 = u0x00023e00(0x0001415016bd:3b) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9c)
undefined8 = u0x00023e00(0x0001415016d9:5f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xfe)
undefined8 = u0x10000054(0x0001415016e2:e9) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a1)
undefined8 = u0x1000006c(0x0001415016ad:29) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a7)
undefined8 = u0x10000074(0x0001415016cc:53) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a9)
undefined8 = u0x1000007c(0x0001415016e7:6c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2ab)
xunknown4 * = u0x10000094(0x0001415016c1:f1) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2af)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x26e)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a8)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2aa)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2ac)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x116)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x123)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x128)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x49)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6d)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9d)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xae)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xcd)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd8)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xdf)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xf8)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xff)
xunknown8 = fFUN_140001044(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x95)
xunknown8 = i0x0001415016b8:38(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1a4)
xunknown8 = i0x0001415016b8:38(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1b0)
xunknown8 = i0x0001415016b8:38(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1b6)
xunknown8 = i0x0001415016b8:38(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1c2)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

void __cdecl FUN_141501684(longlong param_1,ulonglong param_2,undefined8 param_3)

{
  void * puVar1;
  uint8 uVar2;
  undefined8 uVar3;

  uVar2 = param_2 & 0xff;
  puVar1 = *(void * *)(param_1 + uVar2 * 8);
  if ((puVar1 == (void *)0x0) || ((int4)puVar1[8] == 7)) {
    puVar1 = FUN_140001044();
    uVar3 = *(undefined8 *)(param_1 + uVar2 * 8);
    *(undefined4 *)(puVar1 + 8) = 0;
    *puVar1 = uVar3;
    *(void * *)(param_1 + uVar2 * 8) = puVar1;
  }
  puVar1[(uint8)(uint4)puVar1[8] + 9] = param_2;
  puVar1[puVar1[8] + 1] = param_3;
  *(int4 *)(puVar1 + 8) = (int4)puVar1[8] + 1;
  return;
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
bool = %0x00000206:1(0x0001415016a8:22) implied (consumed=0xff) (internal=<native-object-address>) (create=0x59)
bool = %0x00000206:1(0x0001415016ad:2f) implied (consumed=0xff) (internal=<native-object-address>) (create=0x7d)
code() = r0x0001415016b3:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x67)
code() = r0x0001415016cc:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x8d)
int4 * = u0x100000a4(0x0001415016e7:f3) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2b1)
int4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x127)
int4 = #0x7:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x26a)
int4 = u0x0000d400:4(0x0001415016e7:6d) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x125)
int4 = u0x0000d400:4(0x0001415016e7:ee) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x122)
int4 = u0x00023d00:4(0x0001415016ad:ec) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6c)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x28c)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x28d)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x28f)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x290)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x292)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x293)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x299)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x29b)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x29c)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a2)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a4)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a5)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x44)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x98)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd2)
longlong = RBX(0x0001415016b8:99) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1a3)
longlong = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17c)
longlong = u0x10000084(0x0001415016a1:1a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2ad)
longlong = u0x1000008c(0x0001415016bd:3a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2ae)
longlong = u0x1000009c(0x0001415016c8:4f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2b0)
uint4 = u0x00023d00:4(0x0001415016cc:ed) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xde)
uint8 = #0x9 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x297)
uint8 = #0xff (consumed=0x1fffffffffffffff) (internal=<native-object-address>) (create=0x267)
uint8 = %0x00000038(0x000141501698:a3) mapped (consumed=0x1fffffffffffffff) (internal=<native-object-address>) (create=0x1bf)
uint8 = %0x00000038(0x0001415016b8:a4) (consumed=0x1fffffffffffffff) (internal=<native-object-address>) (create=0x1c1)
uint8 = RCX(0x0001415016cc:8f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x188)
uint8 = u0x00009300(0x0001415016a1:19) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x42)
uint8 = u0x00009300(0x0001415016bd:39) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x96)
uint8 = u0x00009300(0x0001415016c8:4e) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd0)
uint8 = u0x10000034(0x0001415016d4:e5) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x298)
ulonglong = RDX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17d)
undefined8 * * = u0x00009500(0x0001415016a1:ef) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x45)
undefined8 * * = u0x00009500(0x0001415016c8:f2) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd3)
undefined8 * = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5b)
undefined8 * = RAX(0x0001415016b8:38) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17f)
undefined8 * = RAX(0x0001415016cc:8c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x180)
undefined8 * = u0x00008f00(0x0001415016ad:e1) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x69)
undefined8 * = u0x00008f00(0x0001415016c1:e2) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa1)
undefined8 * = u0x00008f00(0x0001415016cc:e3) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xdb)
undefined8 * = u0x00008f00(0x0001415016d9:e7) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xfb)
undefined8 * = u0x00008f00(0x0001415016e7:eb) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x119)
undefined8 * = u0x00009500(0x0001415016bd:f0) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x99)
undefined8 * = u0x0000a100(0x0001415016d4:e6) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xf3)
undefined8 * = u0x0000a100(0x0001415016e2:ea) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x111)
undefined8 * = u0x00023e00(0x0001415016a1:1b) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x48)
undefined8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a0)
undefined8 = %0x00000028(0x0001415016b8:9d) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1af)
undefined8 = %0x00000028(0x0001415016cc:9e) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1b1)
undefined8 = %0x00000030(0x0001415016b8:9f) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1b5)
undefined8 = %0x00000030(0x0001415016cc:a0) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1b7)
undefined8 = R8(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17e)
undefined8 = u0x00023e00(0x0001415016bd:3b) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9c)
undefined8 = u0x00023e00(0x0001415016d9:5f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xfe)
undefined8 = u0x10000054(0x0001415016e2:e9) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a1)
undefined8 = u0x1000006c(0x0001415016ad:29) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a7)
undefined8 = u0x10000074(0x0001415016cc:53) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a9)
undefined8 = u0x1000007c(0x0001415016e7:6c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2ab)
xunknown4 * = u0x10000094(0x0001415016c1:f1) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2af)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x26e)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2a8)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2aa)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2ac)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x116)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x123)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x128)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x49)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6d)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9d)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xae)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xcd)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd8)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xdf)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xf8)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xff)
xunknown8 = fFUN_140001044(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x95)
xunknown8 = i0x0001415016b8:38(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1a4)
xunknown8 = i0x0001415016b8:38(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1b0)
xunknown8 = i0x0001415016b8:38(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1b6)
xunknown8 = i0x0001415016b8:38(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1c2)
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
| `0x0000000141501698` | 3 bytes | 163 | 66, 67, 68, 69, 70, 71, 72, 73, 74, 75 |
| `0x00000001415016a1` | 4 bytes | 25, 26, 27, 239 | 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108 |
| `0x00000001415016a8` | 3 bytes | 34 | 118, 120, 130 |
| `0x00000001415016ab` | 2 bytes | 39 | _none_ |
| `0x00000001415016ad` | 4 bytes | 41, 47, 225, 236 | 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157 |
| `0x00000001415016b1` | 2 bytes | 53 | 112, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157 |
| `0x00000001415016b8` | 5 bytes | 56, 153, 157, 159, 164 | 166, 167, 168, 169, 170, 171, 172, 173, 174, 175 |
| `0x00000001415016bd` | 4 bytes | 57, 58, 59, 240 | 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191, 192, 193, 194, 195, 196, 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207, 208 |
| `0x00000001415016c1` | 4 bytes | 66, 226, 241 | 212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223, 224, 225, 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237 |
| `0x00000001415016c5` | 3 bytes | 77 | 241, 242, 243, 244, 245, 246, 247, 248 |
| `0x00000001415016c8` | 4 bytes | 78, 79, 81, 242 | 252, 253, 254, 255, 256, 257, 258, 259, 260, 261, 262, 263, 264, 265, 266, 267, 268, 269, 270, 271, 272, 273, 274, 275, 276, 277, 278, 279, 280, 281 |
| `0x00000001415016cc` | 3 bytes | 83, 140, 143, 158, 160, 227, 237 | 288, 289, 290, 291, 292, 293, 294, 295, 296, 297, 298, 299, 300, 301, 302, 303, 304, 305, 306, 307, 308, 309, 310, 311, 312, 313, 314, 315, 316, 317, 318, 319, 320, 321, 322, 323, 324, 325 |
| `0x00000001415016d4` | 5 bytes | 93, 229, 230 | 288, 289, 290, 291, 292, 293, 294, 295, 296, 297, 298, 299, 300, 301, 302, 303, 304, 305, 306, 307, 308, 309, 310, 311, 312, 313, 314, 315, 316, 317, 318, 319, 320, 321, 322, 323, 324, 325 |
| `0x00000001415016d9` | 4 bytes | 95, 231 | 329, 330, 331, 332, 333, 334, 335, 336, 337, 338, 339, 340, 341, 342, 343, 344, 345, 346, 347, 348, 349, 350 |
| `0x00000001415016e2` | 5 bytes | 104, 233, 234 | 329, 330, 331, 332, 333, 334, 335, 336, 337, 338, 339, 340, 341, 342, 343, 344, 345, 346, 347, 348, 349, 350 |
| `0x00000001415016e7` | 3 bytes | 108, 109, 110, 235, 238, 243 | 354, 355, 356, 357, 358, 359, 360, 361, 362, 363, 364, 365, 366, 367, 368, 369, 370, 371, 372, 373, 374, 375, 376, 377, 378, 379, 380, 381, 382, 383, 384, 385, 386, 387, 388, 389, 390, 391, 392, 393, 394, 395, 396, 397 |
| `0x00000001415016f4` | 1 bytes | 138 | 401, 402 |

#### Debug instruction-to-C anchors

These debugger-oriented mappings associate each instruction with one source-line anchor; they are separate from the exact native Clang/P-Code provenance above.

| Machine address | Instruction length | C markup anchor | Mapping kind |
| --- | ---: | ---: | --- |
| `0x0000000141501684` | 5 bytes | 179 | data flow |
| `0x0000000141501689` | 5 bytes | 329 | data flow |
| `0x000000014150168e` | 5 bytes | 288 | data flow |
| `0x0000000141501693` | 1 bytes | 66 | data flow |
| `0x0000000141501694` | 4 bytes | 66 | coverage |
| `0x0000000141501698` | 3 bytes | 66 | semantic |
| `0x000000014150169b` | 3 bytes | 329 | data flow |
| `0x000000014150169e` | 3 bytes | 66 | data flow |
| `0x00000001415016a1` | 4 bytes | 79 | semantic |
| `0x00000001415016a5` | 3 bytes | 79 | data flow |
| `0x00000001415016a8` | 3 bytes | 166 | data flow |
| `0x00000001415016ab` | 2 bytes | 79 | data flow |
| `0x00000001415016ad` | 4 bytes | 138 | semantic |
| `0x00000001415016b1` | 2 bytes | 138 | semantic |
| `0x00000001415016b3` | 5 bytes | 79 | data flow |
| `0x00000001415016b8` | 5 bytes | 166 | semantic |
| `0x00000001415016bd` | 4 bytes | 179 | semantic |
| `0x00000001415016c1` | 4 bytes | 212 | semantic |
| `0x00000001415016c5` | 3 bytes | 241 | semantic |
| `0x00000001415016c8` | 4 bytes | 252 | semantic |
| `0x00000001415016cc` | 3 bytes | 288 | semantic |
| `0x00000001415016cf` | 5 bytes | 252 | data flow |
| `0x00000001415016d4` | 5 bytes | 288 | semantic |
| `0x00000001415016d9` | 4 bytes | 329 | semantic |
| `0x00000001415016dd` | 5 bytes | 288 | data flow |
| `0x00000001415016e2` | 5 bytes | 329 | semantic |
| `0x00000001415016e7` | 3 bytes | 354 | semantic |
| `0x00000001415016ea` | 5 bytes | 329 | data flow |
| `0x00000001415016ef` | 4 bytes | 252 | coverage |
| `0x00000001415016f3` | 1 bytes | 252 | data flow |
| `0x00000001415016f4` | 1 bytes | 401 | semantic |

#### Clang markup nodes

| Node | Parent | Statement | Element | Content | Selectable | Primary operation | Operation refs | Varnode | Field offset | Originating machine addresses |
| ---: | ---: | ---: | --- | --- | --- | ---: | --- | ---: | ---: | --- |
| 0 | _none_ | _none_ | function |  | no | _none_ |  | _none_ |  | _none_ |
| 1 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 2 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 3 | 0 | _none_ | funcproto |  | no | _none_ |  | _none_ |  | _none_ |
| 4 | 3 | _none_ | return_type |  | yes | _none_ |  | _none_ |  | _none_ |
| 5 | 4 | _none_ | type | void | yes | _none_ |  | _none_ |  | _none_ |
| 6 | 4 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 7 | 4 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 8 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 9 | 3 | _none_ | syntax | __cdecl | yes | _none_ |  | _none_ |  | _none_ |
| 10 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 11 | 3 | _none_ | funcname | FUN_141501684 | yes | _none_ |  | _none_ |  | _none_ |
| 12 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 13 | 3 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 14 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 15 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 16 | 15 | _none_ | type | longlong | yes | _none_ |  | _none_ |  | _none_ |
| 17 | 15 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 18 | 15 | _none_ | variable | param_1 | yes | _none_ |  | _none_ |  | _none_ |
| 19 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 20 | 3 | _none_ | syntax | , | yes | _none_ |  | _none_ |  | _none_ |
| 21 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 22 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 23 | 22 | _none_ | type | ulonglong | yes | _none_ |  | _none_ |  | _none_ |
| 24 | 22 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 25 | 22 | _none_ | variable | param_2 | yes | _none_ |  | _none_ |  | _none_ |
| 26 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 27 | 3 | _none_ | syntax | , | yes | _none_ |  | _none_ |  | _none_ |
| 28 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 29 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 30 | 29 | _none_ | type | undefined8 | yes | _none_ |  | _none_ |  | _none_ |
| 31 | 29 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 32 | 29 | _none_ | variable | param_3 | yes | _none_ |  | _none_ |  | _none_ |
| 33 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 34 | 3 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 35 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 36 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 37 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 38 | 0 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 39 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 40 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 41 | 40 | _none_ | type | void * | yes | _none_ |  | _none_ |  | _none_ |
| 42 | 40 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 43 | 40 | _none_ | variable | puVar1 | yes | _none_ |  | _none_ |  | _none_ |
| 44 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 45 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 46 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 47 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 48 | 47 | _none_ | type | uint8 | yes | _none_ |  | _none_ |  | _none_ |
| 49 | 47 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 50 | 47 | _none_ | variable | uVar2 | yes | _none_ |  | _none_ |  | _none_ |
| 51 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 52 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 53 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 54 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 55 | 54 | _none_ | type | undefined8 | yes | _none_ |  | _none_ |  | _none_ |
| 56 | 54 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 57 | 54 | _none_ | variable | uVar3 | yes | _none_ |  | _none_ |  | _none_ |
| 58 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 59 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 60 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 61 | 0 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 62 | 61 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 63 | 62 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 64 | 63 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 65 | 63 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 66 | 63 | 66 | statement |  | no | 163 | 163 | _none_ |  | `0x0000000141501698` |
| 67 | 66 | 66 | variable | uVar2 | yes | 163 | 163 | 447 |  | `0x0000000141501698` |
| 68 | 66 | 66 | syntax |  | yes | _none_ | 163 | _none_ |  | `0x0000000141501698` |
| 69 | 66 | 66 | op | = | yes | 163 | 163 | _none_ |  | `0x0000000141501698` |
| 70 | 66 | 66 | syntax |  | yes | _none_ | 163 | _none_ |  | `0x0000000141501698` |
| 71 | 66 | 66 | variable | param_2 | yes | 163 | 163 | 381 |  | `0x0000000141501698` |
| 72 | 66 | 66 | syntax |  | yes | _none_ | 163 | _none_ |  | `0x0000000141501698` |
| 73 | 66 | 66 | op | & | yes | 163 | 163 | _none_ |  | `0x0000000141501698` |
| 74 | 66 | 66 | syntax |  | yes | _none_ | 163 | _none_ |  | `0x0000000141501698` |
| 75 | 66 | 66 | variable | 0xff | yes | 163 | 163 | 615 |  | `0x0000000141501698` |
| 76 | 63 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 77 | 63 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 78 | 63 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 79 | 63 | 79 | statement |  | no | 27 | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 80 | 79 | 79 | variable | puVar1 | yes | 27 | 25, 26, 27 | 72 |  | `0x00000001415016a1` |
| 81 | 79 | 79 | syntax |  | yes | _none_ | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 82 | 79 | 79 | op | = | yes | 27 | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 83 | 79 | 79 | syntax |  | yes | _none_ | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 84 | 79 | 79 | op | * | yes | 27 | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 85 | 79 | 79 | syntax |  | yes | _none_ | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 86 | 79 | 79 | syntax | ( | yes | _none_ | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 87 | 79 | 79 | syntax |  | yes | _none_ | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 88 | 79 | 79 | type | void * | yes | _none_ | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 89 | 79 | 79 | syntax |  | yes | _none_ | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 90 | 79 | 79 | op | * | yes | _none_ | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 91 | 79 | 79 | syntax |  | yes | _none_ | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 92 | 79 | 79 | syntax |  | yes | _none_ | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 93 | 79 | 79 | syntax |  | yes | _none_ | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 94 | 79 | 79 | syntax | ) | yes | _none_ | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 95 | 79 | 79 | syntax |  | yes | _none_ | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 96 | 79 | 79 | syntax | ( | yes | _none_ | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 97 | 79 | 79 | syntax |  | yes | _none_ | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 98 | 79 | 79 | variable | param_1 | yes | 26 | 25, 26, 27 | 380 |  | `0x00000001415016a1` |
| 99 | 79 | 79 | syntax |  | yes | _none_ | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 100 | 79 | 79 | op | + | yes | 26 | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 101 | 79 | 79 | syntax |  | yes | _none_ | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 102 | 79 | 79 | variable | uVar2 | yes | 25 | 25, 26, 27 | 447 |  | `0x00000001415016a1` |
| 103 | 79 | 79 | syntax |  | yes | _none_ | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 104 | 79 | 79 | op | * | yes | 25 | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 105 | 79 | 79 | syntax |  | yes | _none_ | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 106 | 79 | 79 | variable | 8 | yes | 25 | 25, 26, 27 | 68 |  | `0x00000001415016a1` |
| 107 | 79 | 79 | syntax |  | yes | _none_ | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 108 | 79 | 79 | syntax | ) | yes | _none_ | 25, 26, 27 | _none_ |  | `0x00000001415016a1` |
| 109 | 63 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 110 | 63 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 111 | 62 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 112 | 62 | _none_ | op | if | yes | 53 | 53 | _none_ |  | `0x00000001415016b1` |
| 113 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 114 | 62 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 115 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 116 | 62 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 117 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 118 | 62 | _none_ | variable | puVar1 | yes | 34 | 34 | 72 |  | `0x00000001415016a8` |
| 119 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 120 | 62 | _none_ | op | == | yes | 34 | 34 | _none_ |  | `0x00000001415016a8` |
| 121 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 122 | 62 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 123 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 124 | 62 | _none_ | type | void * | yes | _none_ |  | _none_ |  | _none_ |
| 125 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 126 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 127 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 128 | 62 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 129 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 130 | 62 | _none_ | variable | 0x0 | yes | 34 | 34 | 91 |  | `0x00000001415016a8` |
| 131 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 132 | 62 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 133 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 134 | 62 | _none_ | op | \|\| | yes | _none_ |  | _none_ |  | _none_ |
| 135 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 136 | 62 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 137 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 138 | 62 | 138 | statement |  | no | 53 | 47, 53, 225 | _none_ |  | `0x00000001415016ad`, `0x00000001415016b1` |
| 139 | 138 | 138 | syntax | ( | yes | _none_ | 47, 53, 225 | _none_ |  | `0x00000001415016ad`, `0x00000001415016b1` |
| 140 | 138 | 138 | syntax |  | yes | _none_ | 47, 53, 225 | _none_ |  | `0x00000001415016ad`, `0x00000001415016b1` |
| 141 | 138 | 138 | type | int4 | yes | _none_ | 47, 53, 225 | _none_ |  | `0x00000001415016ad`, `0x00000001415016b1` |
| 142 | 138 | 138 | syntax |  | yes | _none_ | 47, 53, 225 | _none_ |  | `0x00000001415016ad`, `0x00000001415016b1` |
| 143 | 138 | 138 | syntax |  | yes | _none_ | 47, 53, 225 | _none_ |  | `0x00000001415016ad`, `0x00000001415016b1` |
| 144 | 138 | 138 | syntax |  | yes | _none_ | 47, 53, 225 | _none_ |  | `0x00000001415016ad`, `0x00000001415016b1` |
| 145 | 138 | 138 | syntax | ) | yes | _none_ | 47, 53, 225 | _none_ |  | `0x00000001415016ad`, `0x00000001415016b1` |
| 146 | 138 | 138 | syntax |  | yes | _none_ | 47, 53, 225 | _none_ |  | `0x00000001415016ad`, `0x00000001415016b1` |
| 147 | 138 | 138 | variable | puVar1 | yes | 225 | 47, 53, 225 | 72 |  | `0x00000001415016ad`, `0x00000001415016b1` |
| 148 | 138 | 138 | syntax |  | yes | _none_ | 47, 53, 225 | _none_ |  | `0x00000001415016ad`, `0x00000001415016b1` |
| 149 | 138 | 138 | syntax | [ | yes | _none_ | 47, 53, 225 | _none_ |  | `0x00000001415016ad`, `0x00000001415016b1` |
| 150 | 138 | 138 | syntax |  | yes | _none_ | 47, 53, 225 | _none_ |  | `0x00000001415016ad`, `0x00000001415016b1` |
| 151 | 138 | 138 | variable | 8 | yes | 225 | 47, 53, 225 | 652 |  | `0x00000001415016ad`, `0x00000001415016b1` |
| 152 | 138 | 138 | syntax |  | yes | _none_ | 47, 53, 225 | _none_ |  | `0x00000001415016ad`, `0x00000001415016b1` |
| 153 | 138 | 138 | syntax | ] | yes | _none_ | 47, 53, 225 | _none_ |  | `0x00000001415016ad`, `0x00000001415016b1` |
| 154 | 138 | 138 | syntax |  | yes | _none_ | 47, 53, 225 | _none_ |  | `0x00000001415016ad`, `0x00000001415016b1` |
| 155 | 138 | 138 | op | == | yes | 47 | 47, 53, 225 | _none_ |  | `0x00000001415016ad`, `0x00000001415016b1` |
| 156 | 138 | 138 | syntax |  | yes | _none_ | 47, 53, 225 | _none_ |  | `0x00000001415016ad`, `0x00000001415016b1` |
| 157 | 138 | 138 | variable | 7 | yes | 47 | 47, 53, 225 | 618 |  | `0x00000001415016ad`, `0x00000001415016b1` |
| 158 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 159 | 62 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 160 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 161 | 62 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 162 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 163 | 62 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 164 | 62 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 165 | 164 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 166 | 164 | 166 | statement |  | no | 56 | 56 | _none_ |  | `0x00000001415016b8` |
| 167 | 166 | 166 | variable | puVar1 | yes | 56 | 56 | 383 |  | `0x00000001415016b8` |
| 168 | 166 | 166 | syntax |  | yes | _none_ | 56 | _none_ |  | `0x00000001415016b8` |
| 169 | 166 | 166 | op | = | yes | 56 | 56 | _none_ |  | `0x00000001415016b8` |
| 170 | 166 | 166 | syntax |  | yes | _none_ | 56 | _none_ |  | `0x00000001415016b8` |
| 171 | 166 | 166 | funcname | FUN_140001044 | yes | 56 | 56 | _none_ |  | `0x00000001415016b8` |
| 172 | 166 | 166 | syntax |  | yes | _none_ | 56 | _none_ |  | `0x00000001415016b8` |
| 173 | 166 | 166 | syntax | ( | yes | _none_ | 56 | _none_ |  | `0x00000001415016b8` |
| 174 | 166 | 166 | syntax |  | yes | _none_ | 56 | _none_ |  | `0x00000001415016b8` |
| 175 | 166 | 166 | syntax | ) | yes | _none_ | 56 | _none_ |  | `0x00000001415016b8` |
| 176 | 164 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 177 | 164 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 178 | 164 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 179 | 164 | 179 | statement |  | no | 59 | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 180 | 179 | 179 | variable | uVar3 | yes | 59 | 57, 58, 59 | 156 |  | `0x00000001415016bd` |
| 181 | 179 | 179 | syntax |  | yes | _none_ | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 182 | 179 | 179 | op | = | yes | 59 | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 183 | 179 | 179 | syntax |  | yes | _none_ | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 184 | 179 | 179 | op | * | yes | 59 | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 185 | 179 | 179 | syntax |  | yes | _none_ | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 186 | 179 | 179 | syntax | ( | yes | _none_ | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 187 | 179 | 179 | syntax |  | yes | _none_ | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 188 | 179 | 179 | type | undefined8 | yes | _none_ | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 189 | 179 | 179 | syntax |  | yes | _none_ | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 190 | 179 | 179 | op | * | yes | _none_ | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 191 | 179 | 179 | syntax |  | yes | _none_ | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 192 | 179 | 179 | syntax |  | yes | _none_ | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 193 | 179 | 179 | syntax |  | yes | _none_ | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 194 | 179 | 179 | syntax | ) | yes | _none_ | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 195 | 179 | 179 | syntax |  | yes | _none_ | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 196 | 179 | 179 | syntax | ( | yes | _none_ | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 197 | 179 | 179 | syntax |  | yes | _none_ | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 198 | 179 | 179 | variable | param_1 | yes | 58 | 57, 58, 59 | 419 |  | `0x00000001415016bd` |
| 199 | 179 | 179 | syntax |  | yes | _none_ | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 200 | 179 | 179 | op | + | yes | 58 | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 201 | 179 | 179 | syntax |  | yes | _none_ | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 202 | 179 | 179 | variable | uVar2 | yes | 57 | 57, 58, 59 | 449 |  | `0x00000001415016bd` |
| 203 | 179 | 179 | syntax |  | yes | _none_ | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 204 | 179 | 179 | op | * | yes | 57 | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 205 | 179 | 179 | syntax |  | yes | _none_ | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 206 | 179 | 179 | variable | 8 | yes | 57 | 57, 58, 59 | 152 |  | `0x00000001415016bd` |
| 207 | 179 | 179 | syntax |  | yes | _none_ | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 208 | 179 | 179 | syntax | ) | yes | _none_ | 57, 58, 59 | _none_ |  | `0x00000001415016bd` |
| 209 | 164 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 210 | 164 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 211 | 164 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 212 | 164 | 212 | statement |  | no | 66 | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 213 | 212 | 212 | op | * | yes | 66 | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 214 | 212 | 212 | syntax |  | yes | _none_ | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 215 | 212 | 212 | syntax | ( | yes | _none_ | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 216 | 212 | 212 | syntax |  | yes | _none_ | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 217 | 212 | 212 | type | undefined4 | yes | _none_ | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 218 | 212 | 212 | syntax |  | yes | _none_ | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 219 | 212 | 212 | op | * | yes | _none_ | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 220 | 212 | 212 | syntax |  | yes | _none_ | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 221 | 212 | 212 | syntax |  | yes | _none_ | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 222 | 212 | 212 | syntax |  | yes | _none_ | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 223 | 212 | 212 | syntax | ) | yes | _none_ | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 224 | 212 | 212 | syntax |  | yes | _none_ | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 225 | 212 | 212 | syntax | ( | yes | _none_ | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 226 | 212 | 212 | syntax |  | yes | _none_ | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 227 | 212 | 212 | variable | puVar1 | yes | 226 | 66, 226 | 383 |  | `0x00000001415016c1` |
| 228 | 212 | 212 | syntax |  | yes | _none_ | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 229 | 212 | 212 | op | + | yes | 226 | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 230 | 212 | 212 | syntax |  | yes | _none_ | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 231 | 212 | 212 | variable | 8 | yes | 226 | 66, 226 | 655 |  | `0x00000001415016c1` |
| 232 | 212 | 212 | syntax |  | yes | _none_ | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 233 | 212 | 212 | syntax | ) | yes | _none_ | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 234 | 212 | 212 | syntax |  | yes | _none_ | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 235 | 212 | 212 | op | = | yes | 66 | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 236 | 212 | 212 | syntax |  | yes | _none_ | 66, 226 | _none_ |  | `0x00000001415016c1` |
| 237 | 212 | 212 | variable | 0 | yes | 66 | 66, 226 | 622 |  | `0x00000001415016c1` |
| 238 | 164 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 239 | 164 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 240 | 164 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 241 | 164 | 241 | statement |  | no | 77 | 77 | _none_ |  | `0x00000001415016c5` |
| 242 | 241 | 241 | op | * | yes | 77 | 77 | _none_ |  | `0x00000001415016c5` |
| 243 | 241 | 241 | syntax |  | yes | _none_ | 77 | _none_ |  | `0x00000001415016c5` |
| 244 | 241 | 241 | variable | puVar1 | yes | 77 | 77 | 383 |  | `0x00000001415016c5` |
| 245 | 241 | 241 | syntax |  | yes | _none_ | 77 | _none_ |  | `0x00000001415016c5` |
| 246 | 241 | 241 | op | = | yes | 77 | 77 | _none_ |  | `0x00000001415016c5` |
| 247 | 241 | 241 | syntax |  | yes | _none_ | 77 | _none_ |  | `0x00000001415016c5` |
| 248 | 241 | 241 | variable | uVar3 | yes | 77 | 77 | 156 |  | `0x00000001415016c5` |
| 249 | 164 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 250 | 164 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 251 | 164 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 252 | 164 | 252 | statement |  | no | 81 | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 253 | 252 | 252 | op | * | yes | 81 | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 254 | 252 | 252 | syntax |  | yes | _none_ | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 255 | 252 | 252 | syntax | ( | yes | _none_ | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 256 | 252 | 252 | syntax |  | yes | _none_ | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 257 | 252 | 252 | type | void * | yes | _none_ | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 258 | 252 | 252 | syntax |  | yes | _none_ | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 259 | 252 | 252 | op | * | yes | _none_ | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 260 | 252 | 252 | syntax |  | yes | _none_ | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 261 | 252 | 252 | syntax |  | yes | _none_ | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 262 | 252 | 252 | syntax |  | yes | _none_ | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 263 | 252 | 252 | syntax | ) | yes | _none_ | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 264 | 252 | 252 | syntax |  | yes | _none_ | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 265 | 252 | 252 | syntax | ( | yes | _none_ | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 266 | 252 | 252 | syntax |  | yes | _none_ | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 267 | 252 | 252 | variable | param_1 | yes | 79 | 78, 79, 81 | 419 |  | `0x00000001415016c8` |
| 268 | 252 | 252 | syntax |  | yes | _none_ | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 269 | 252 | 252 | op | + | yes | 79 | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 270 | 252 | 252 | syntax |  | yes | _none_ | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 271 | 252 | 252 | variable | uVar2 | yes | 78 | 78, 79, 81 | 449 |  | `0x00000001415016c8` |
| 272 | 252 | 252 | syntax |  | yes | _none_ | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 273 | 252 | 252 | op | * | yes | 78 | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 274 | 252 | 252 | syntax |  | yes | _none_ | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 275 | 252 | 252 | variable | 8 | yes | 78 | 78, 79, 81 | 210 |  | `0x00000001415016c8` |
| 276 | 252 | 252 | syntax |  | yes | _none_ | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 277 | 252 | 252 | syntax | ) | yes | _none_ | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 278 | 252 | 252 | syntax |  | yes | _none_ | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 279 | 252 | 252 | op | = | yes | 81 | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 280 | 252 | 252 | syntax |  | yes | _none_ | 78, 79, 81 | _none_ |  | `0x00000001415016c8` |
| 281 | 252 | 252 | variable | puVar1 | yes | 81 | 78, 79, 81 | 383 |  | `0x00000001415016c8` |
| 282 | 164 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 283 | 164 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 284 | 62 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 285 | 62 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 286 | 61 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 287 | 286 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 288 | 286 | 288 | statement |  | no | 93 | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 289 | 288 | 288 | variable | puVar1 | yes | 230 | 93, 227, 229, 230 | 384 |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 290 | 288 | 288 | syntax |  | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 291 | 288 | 288 | syntax | [ | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 292 | 288 | 288 | syntax |  | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 293 | 288 | 288 | syntax | ( | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 294 | 288 | 288 | syntax |  | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 295 | 288 | 288 | type | uint8 | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 296 | 288 | 288 | syntax |  | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 297 | 288 | 288 | syntax |  | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 298 | 288 | 288 | syntax |  | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 299 | 288 | 288 | syntax | ) | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 300 | 288 | 288 | syntax |  | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 301 | 288 | 288 | syntax | ( | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 302 | 288 | 288 | syntax |  | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 303 | 288 | 288 | type | uint4 | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 304 | 288 | 288 | syntax |  | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 305 | 288 | 288 | syntax |  | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 306 | 288 | 288 | syntax |  | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 307 | 288 | 288 | syntax | ) | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 308 | 288 | 288 | syntax |  | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 309 | 288 | 288 | variable | puVar1 | yes | 227 | 93, 227, 229, 230 | 384 |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 310 | 288 | 288 | syntax |  | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 311 | 288 | 288 | syntax | [ | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 312 | 288 | 288 | syntax |  | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 313 | 288 | 288 | variable | 8 | yes | 227 | 93, 227, 229, 230 | 658 |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 314 | 288 | 288 | syntax |  | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 315 | 288 | 288 | syntax | ] | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 316 | 288 | 288 | syntax |  | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 317 | 288 | 288 | op | + | yes | 229 | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 318 | 288 | 288 | syntax |  | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 319 | 288 | 288 | variable | 9 | yes | 229 | 93, 227, 229, 230 | 663 |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 320 | 288 | 288 | syntax |  | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 321 | 288 | 288 | syntax | ] | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 322 | 288 | 288 | syntax |  | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 323 | 288 | 288 | op | = | yes | 93 | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 324 | 288 | 288 | syntax |  | yes | _none_ | 93, 227, 229, 230 | _none_ |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 325 | 288 | 288 | variable | param_2 | yes | 93 | 93, 227, 229, 230 | 439 |  | `0x00000001415016cc`, `0x00000001415016d4` |
| 326 | 286 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 327 | 286 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 328 | 286 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 329 | 286 | 329 | statement |  | no | 104 | 104, 231, 233, 234 | _none_ |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 330 | 329 | 329 | variable | puVar1 | yes | 234 | 104, 231, 233, 234 | 384 |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 331 | 329 | 329 | syntax |  | yes | _none_ | 104, 231, 233, 234 | _none_ |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 332 | 329 | 329 | syntax | [ | yes | _none_ | 104, 231, 233, 234 | _none_ |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 333 | 329 | 329 | syntax |  | yes | _none_ | 104, 231, 233, 234 | _none_ |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 334 | 329 | 329 | variable | puVar1 | yes | 231 | 104, 231, 233, 234 | 384 |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 335 | 329 | 329 | syntax |  | yes | _none_ | 104, 231, 233, 234 | _none_ |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 336 | 329 | 329 | syntax | [ | yes | _none_ | 104, 231, 233, 234 | _none_ |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 337 | 329 | 329 | syntax |  | yes | _none_ | 104, 231, 233, 234 | _none_ |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 338 | 329 | 329 | variable | 8 | yes | 231 | 104, 231, 233, 234 | 667 |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 339 | 329 | 329 | syntax |  | yes | _none_ | 104, 231, 233, 234 | _none_ |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 340 | 329 | 329 | syntax | ] | yes | _none_ | 104, 231, 233, 234 | _none_ |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 341 | 329 | 329 | syntax |  | yes | _none_ | 104, 231, 233, 234 | _none_ |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 342 | 329 | 329 | op | + | yes | 233 | 104, 231, 233, 234 | _none_ |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 343 | 329 | 329 | syntax |  | yes | _none_ | 104, 231, 233, 234 | _none_ |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 344 | 329 | 329 | variable | 1 | yes | 233 | 104, 231, 233, 234 | 672 |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 345 | 329 | 329 | syntax |  | yes | _none_ | 104, 231, 233, 234 | _none_ |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 346 | 329 | 329 | syntax | ] | yes | _none_ | 104, 231, 233, 234 | _none_ |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 347 | 329 | 329 | syntax |  | yes | _none_ | 104, 231, 233, 234 | _none_ |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 348 | 329 | 329 | op | = | yes | 104 | 104, 231, 233, 234 | _none_ |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 349 | 329 | 329 | syntax |  | yes | _none_ | 104, 231, 233, 234 | _none_ |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 350 | 329 | 329 | variable | param_3 | yes | 104 | 104, 231, 233, 234 | 433 |  | `0x00000001415016d9`, `0x00000001415016e2` |
| 351 | 286 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 352 | 286 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 353 | 286 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 354 | 286 | 354 | statement |  | no | 110 | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 355 | 354 | 354 | op | * | yes | 110 | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 356 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 357 | 354 | 354 | syntax | ( | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 358 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 359 | 354 | 354 | type | int4 | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 360 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 361 | 354 | 354 | op | * | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 362 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 363 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 364 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 365 | 354 | 354 | syntax | ) | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 366 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 367 | 354 | 354 | syntax | ( | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 368 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 369 | 354 | 354 | variable | puVar1 | yes | 235 | 109, 110, 235 | 384 |  | `0x00000001415016e7` |
| 370 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 371 | 354 | 354 | op | + | yes | 235 | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 372 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 373 | 354 | 354 | variable | 8 | yes | 235 | 109, 110, 235 | 676 |  | `0x00000001415016e7` |
| 374 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 375 | 354 | 354 | syntax | ) | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 376 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 377 | 354 | 354 | op | = | yes | 110 | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 378 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 379 | 354 | 354 | syntax | ( | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 380 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 381 | 354 | 354 | type | int4 | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 382 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 383 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 384 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 385 | 354 | 354 | syntax | ) | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 386 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 387 | 354 | 354 | variable | puVar1 | yes | 235 | 109, 110, 235 | 384 |  | `0x00000001415016e7` |
| 388 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 389 | 354 | 354 | syntax | [ | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 390 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 391 | 354 | 354 | variable | 8 | yes | 235 | 109, 110, 235 | 676 |  | `0x00000001415016e7` |
| 392 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 393 | 354 | 354 | syntax | ] | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 394 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 395 | 354 | 354 | op | + | yes | 109 | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 396 | 354 | 354 | syntax |  | yes | _none_ | 109, 110, 235 | _none_ |  | `0x00000001415016e7` |
| 397 | 354 | 354 | variable | 1 | yes | 109 | 109, 110, 235 | 295 |  | `0x00000001415016e7` |
| 398 | 286 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 399 | 286 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 400 | 286 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 401 | 286 | 401 | statement |  | no | 138 | 138 | _none_ |  | `0x00000001415016f4` |
| 402 | 401 | 401 | op | return | yes | 138 | 138 | _none_ |  | `0x00000001415016f4` |
| 403 | 286 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 404 | 286 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 405 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 406 | 0 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 407 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 408 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |

#### Raw Clang markup

```xml

<function>
  <syntax></syntax>
  <break indent="0"/>
  <funcproto>
    <return_type>
      <type color="0x2" id="0xc0feab8523c497cf">void</type>
      <syntax></syntax>
      <syntax></syntax>
    </return_type>
    <syntax> </syntax>
    <syntax color="0x0">__cdecl</syntax>
    <syntax> </syntax>
    <funcname color="0x3">FUN_141501684</funcname>
    <syntax></syntax>
    <syntax open="125">(</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000000">
      <type color="0x2" id="0xec6f6e9936c5e749">longlong</type>
      <syntax> </syntax>
      <variable color="0x6">param_1</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000001">
      <type color="0x2" id="0xec6f6e679d3b6b77">ulonglong</type>
      <syntax> </syntax>
      <variable color="0x6">param_2</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000002">
      <type color="0x2" id="0xe465666a6c6d2ffd">undefined8</type>
      <syntax> </syntax>
      <variable color="0x6">param_3</variable>
    </vardecl>
    <syntax></syntax>
    <syntax close="125">)</syntax>
  </funcproto>
  <break indent="0"/>
  <syntax></syntax>
  <break indent="0"/>
  <syntax>{</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000004">
    <type color="0x2" id="0xeb85233ac29a7283">void *</type>
    <syntax> </syntax>
    <variable color="0x4">puVar1</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000005">
    <type color="0x2" id="0xc0008520c2902193">uint8</type>
    <syntax> </syntax>
    <variable color="0x4">uVar2</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000006">
    <type color="0x2" id="0xe465666a6c6d2ffd">undefined8</type>
    <syntax> </syntax>
    <variable color="0x4">uVar3</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <block blockref="0">
    <block blockref="0">
      <block blockref="0">
        <syntax></syntax>
        <break indent="2"/>
        <statement opref="0xa3">
          <variable color="0x4" varref="0x1bf" opref="0xa3">uVar2</variable>
          <syntax> </syntax>
          <op opref="0xa3">=</op>
          <syntax> </syntax>
          <variable color="0x6" varref="0x17d" opref="0xa3">param_2</variable>
          <syntax> </syntax>
          <op opref="0xa3">&amp;</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x267" opref="0xa3">0xff</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="2"/>
        <statement opref="0x1b">
          <variable color="0x4" varref="0x48" opref="0x1b">puVar1</variable>
          <syntax> </syntax>
          <op opref="0x1b">=</op>
          <syntax> </syntax>
          <op opref="0x1b">*</op>
          <syntax></syntax>
          <syntax open="149">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xeb85233ac29a7283">void *</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="149">)</syntax>
          <syntax></syntax>
          <syntax open="152">(</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x17c" opref="0x1a">param_1</variable>
          <syntax> </syntax>
          <op opref="0x1a">+</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x1bf" opref="0x19">uVar2</variable>
          <syntax> </syntax>
          <op opref="0x19">*</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x44" opref="0x19">8</variable>
          <syntax></syntax>
          <syntax close="152">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <break indent="2"/>
      <op color="0x0" opref="0x35">if</op>
      <syntax> </syntax>
      <syntax open="154">(</syntax>
      <syntax></syntax>
      <syntax open="155">(</syntax>
      <syntax></syntax>
      <variable color="0x4" varref="0x48" opref="0x22">puVar1</variable>
      <syntax> </syntax>
      <op opref="0x22">==</op>
      <syntax> </syntax>
      <syntax open="158">(</syntax>
      <syntax></syntax>
      <type color="0x2" id="0xeb85233ac29a7283">void *</type>
      <syntax></syntax>
      <syntax></syntax>
      <syntax></syntax>
      <syntax close="158">)</syntax>
      <syntax></syntax>
      <variable color="0x5" varref="0x5b" opref="0x22">0x0</variable>
      <syntax></syntax>
      <syntax close="155">)</syntax>
      <syntax> </syntax>
      <op>||</op>
      <syntax> </syntax>
      <syntax open="160">(</syntax>
      <syntax></syntax>
      <statement opref="0x35">
        <syntax open="165">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc000fe2ec290219f">int4</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="165">)</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x48" opref="0xe1">puVar1</variable>
        <syntax></syntax>
        <syntax open="168">[</syntax>
        <syntax></syntax>
        <variable color="0x5" varref="0x28c" opref="0xe1">8</variable>
        <syntax></syntax>
        <syntax close="168">]</syntax>
        <syntax> </syntax>
        <op opref="0x2f">==</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x26a" opref="0x2f">7</variable>
      </statement>
      <syntax></syntax>
      <syntax close="160">)</syntax>
      <syntax></syntax>
      <syntax close="154">)</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="2">
        <break indent="4"/>
        <statement opref="0x38">
          <variable color="0x4" varref="0x17f" opref="0x38">puVar1</variable>
          <syntax> </syntax>
          <op opref="0x38">=</op>
          <syntax> </syntax>
          <funcname color="0x3" opref="0x38">FUN_140001044</funcname>
          <syntax></syntax>
          <syntax open="174">(</syntax>
          <syntax></syntax>
          <syntax close="174">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x3b">
          <variable color="0x4" varref="0x9c" opref="0x3b">uVar3</variable>
          <syntax> </syntax>
          <op opref="0x3b">=</op>
          <syntax> </syntax>
          <op opref="0x3b">*</op>
          <syntax></syntax>
          <syntax open="179">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xe465666a6c6d2ffd">undefined8</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="179">)</syntax>
          <syntax></syntax>
          <syntax open="182">(</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x1a3" opref="0x3a">param_1</variable>
          <syntax> </syntax>
          <op opref="0x3a">+</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x1c1" opref="0x39">uVar2</variable>
          <syntax> </syntax>
          <op opref="0x39">*</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x98" opref="0x39">8</variable>
          <syntax></syntax>
          <syntax close="182">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x42">
          <op opref="0x42">*</op>
          <syntax></syntax>
          <syntax open="188">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xf56e6b6d6e221707">undefined4</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="188">)</syntax>
          <syntax></syntax>
          <syntax open="191">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x17f" opref="0xe2">puVar1</variable>
          <syntax> </syntax>
          <op opref="0xe2">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x28f" opref="0xe2">8</variable>
          <syntax></syntax>
          <syntax close="191">)</syntax>
          <syntax> </syntax>
          <op opref="0x42">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x26e" opref="0x42">0</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x4d">
          <op opref="0x4d">*</op>
          <syntax></syntax>
          <variable color="0x4" varref="0x17f" opref="0x4d">puVar1</variable>
          <syntax> </syntax>
          <op opref="0x4d">=</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x9c" opref="0x4d">uVar3</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x51">
          <op opref="0x51">*</op>
          <syntax></syntax>
          <syntax open="199">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xeb85233ac29a7283">void *</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="199">)</syntax>
          <syntax></syntax>
          <syntax open="202">(</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x1a3" opref="0x4f">param_1</variable>
          <syntax> </syntax>
          <op opref="0x4f">+</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x1c1" opref="0x4e">uVar2</variable>
          <syntax> </syntax>
          <op opref="0x4e">*</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0xd2" opref="0x4e">8</variable>
          <syntax></syntax>
          <syntax close="202">)</syntax>
          <syntax> </syntax>
          <op opref="0x51">=</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x17f" opref="0x51">puVar1</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
    </block>
    <block blockref="3">
      <break indent="2"/>
      <statement opref="0x5d">
        <variable color="0x4" varref="0x180" opref="0xe6">puVar1</variable>
        <syntax></syntax>
        <syntax open="208">[</syntax>
        <syntax></syntax>
        <syntax open="211">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc0008520c2902193">uint8</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="211">)</syntax>
        <syntax></syntax>
        <syntax open="214">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc0008520c290219f">uint4</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="214">)</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x180" opref="0xe3">puVar1</variable>
        <syntax></syntax>
        <syntax open="217">[</syntax>
        <syntax></syntax>
        <variable color="0x5" varref="0x292" opref="0xe3">8</variable>
        <syntax></syntax>
        <syntax close="217">]</syntax>
        <syntax> </syntax>
        <op opref="0xe5">+</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x297" opref="0xe5">9</variable>
        <syntax></syntax>
        <syntax close="208">]</syntax>
        <syntax> </syntax>
        <op opref="0x5d">=</op>
        <syntax> </syntax>
        <variable color="0x6" varref="0x1b7" opref="0x5d">param_2</variable>
      </statement>
      <syntax></syntax>
      <syntax>;</syntax>
      <break indent="2"/>
      <statement opref="0x68">
        <variable color="0x4" varref="0x180" opref="0xea">puVar1</variable>
        <syntax></syntax>
        <syntax open="221">[</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x180" opref="0xe7">puVar1</variable>
        <syntax></syntax>
        <syntax open="224">[</syntax>
        <syntax></syntax>
        <variable color="0x5" varref="0x29b" opref="0xe7">8</variable>
        <syntax></syntax>
        <syntax close="224">]</syntax>
        <syntax> </syntax>
        <op opref="0xe9">+</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x2a0" opref="0xe9">1</variable>
        <syntax></syntax>
        <syntax close="221">]</syntax>
        <syntax> </syntax>
        <op opref="0x68">=</op>
        <syntax> </syntax>
        <variable color="0x6" varref="0x1b1" opref="0x68">param_3</variable>
      </statement>
      <syntax></syntax>
      <syntax>;</syntax>
      <break indent="2"/>
      <statement opref="0x6e">
        <op opref="0x6e">*</op>
        <syntax></syntax>
        <syntax open="229">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc000fe2ec290219f">int4</type>
        <syntax> </syntax>
        <op>*</op>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="229">)</syntax>
        <syntax></syntax>
        <syntax open="232">(</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x180" opref="0xeb">puVar1</variable>
        <syntax> </syntax>
        <op opref="0xeb">+</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x2a4" opref="0xeb">8</variable>
        <syntax></syntax>
        <syntax close="232">)</syntax>
        <syntax> </syntax>
        <op opref="0x6e">=</op>
        <syntax> </syntax>
        <syntax open="235">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc000fe2ec290219f">int4</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="235">)</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x180" opref="0xeb">puVar1</variable>
        <syntax></syntax>
        <syntax open="238">[</syntax>
        <syntax></syntax>
        <variable color="0x5" varref="0x2a4" opref="0xeb">8</variable>
        <syntax></syntax>
        <syntax close="238">]</syntax>
        <syntax> </syntax>
        <op opref="0x6d">+</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x127" opref="0x6d">1</variable>
      </statement>
      <syntax></syntax>
      <syntax>;</syntax>
      <break indent="2"/>
      <statement opref="0x8a">
        <op color="0x0" opref="0x8a">return</op>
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

