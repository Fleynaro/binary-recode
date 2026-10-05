# Real-Binary Decompiler Function Report

> Complete machine-code fixtures passed through the compiled x86-64 SLEIGH language and native decompiler. This report preserves the decoder input, low P-Code, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `Example10GlobalTableInitializationEndToEnd`
- **Input format:** bounded function bytes; mapped SLEIGH read-ahead padding is excluded
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; input bytes, decoded addresses, and low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## Example10GlobalTableInitializationEndToEnd

> Example 10: the complete global table-entry initialization loop.

### Overview

| Fact | Value |
| --- | --- |
| Function | `Example10GlobalTableInitializationEndToEnd` |
| Entry | `0x0000000141500bb0` |
| Function interval (end exclusive) | `[0x0000000141500bb0, 0x0000000141500c44)` |
| Input size | 148 bytes |
| Decoded instructions | 37 |
| SLEIGH P-Code operations | 146 |
| Native SSA operations / Varnodes | 60 / 92 |
| CFG blocks | 6 |
| Decoder context | addrsize=2, opsize=1, rexprefix=0, longMode=1 |
| C output size | 919 characters |

### INPUT

#### Decoder and bounded function image

- **Processor language:** `x86-64.sla`
- **SLEIGH context:** addrsize=2, opsize=1, rexprefix=0, longMode=1
- **Code entry:** `0x0000000141500bb0`
- **Mapped input bytes:** 148 (the function's bounded range)

### Exact function bytes

The bytes below are the bounded function image supplied to the decoder; read-ahead padding is excluded.

0x0000000141500bb0  85 c9 0f 84 8b 00 00 00 48 89 5c 24 08 48 89 6c
0x0000000141500bc0  24 10 48 89 74 24 18 57 41 56 41 57 48 83 ec 20
0x0000000141500bd0  48 63 ea 8b f1 41 bf 01 00 00 00 4c 8b f5 44 0f
0x0000000141500be0  b7 05 72 b6 6e 01 48 8b 1d 63 b6 6e 01 48 c7 c1
0x0000000141500bf0  ff ff ff ff 4b 8d 3c 40 66 45 03 c7 b8 08 00 00
0x0000000141500c00  00 66 44 89 05 4f b6 6e 01 48 83 24 fb 00 89 6c
0x0000000141500c10  fb 08 49 f7 e6 48 0f 40 c1 48 8b c8 e8 23 04 b0
0x0000000141500c20  fe 48 89 44 fb 10 41 2b f7 75 b3 48 8b 5c 24 40
0x0000000141500c30  48 8b 6c 24 48 48 8b 74 24 50 48 83 c4 20 41 5f
0x0000000141500c40  41 5e 5f c3

### SLEIGH assembly listing

| Address | Length | Bytes | Instruction | Low P-Code ops | Flow |
| --- | ---: | --- | --- | ---: | --- |
| `0x0000000141500bb0` | 2 | `85 c9` | `TEST ECX,ECX` | 9 | sequential |
| `0x0000000141500bb2` | 6 | `0f 84 8b 00 00 00` | `JZ 0x141500c43` | 1 | conditional branch → 0x0000000141500c43 |
| `0x0000000141500bb8` | 5 | `48 89 5c 24 08` | `MOV qword ptr [RSP + 0x8],RBX` | 3 | sequential |
| `0x0000000141500bbd` | 5 | `48 89 6c 24 10` | `MOV qword ptr [RSP + 0x10],RBP` | 3 | sequential |
| `0x0000000141500bc2` | 5 | `48 89 74 24 18` | `MOV qword ptr [RSP + 0x18],RSI` | 3 | sequential |
| `0x0000000141500bc7` | 1 | `57` | `PUSH RDI` | 3 | sequential |
| `0x0000000141500bc8` | 2 | `41 56` | `PUSH R14` | 3 | sequential |
| `0x0000000141500bca` | 2 | `41 57` | `PUSH R15` | 3 | sequential |
| `0x0000000141500bcc` | 4 | `48 83 ec 20` | `SUB RSP,0x20` | 9 | sequential |
| `0x0000000141500bd0` | 3 | `48 63 ea` | `MOVSXD RBP,EDX` | 1 | sequential |
| `0x0000000141500bd3` | 2 | `8b f1` | `MOV ESI,ECX` | 2 | sequential |
| `0x0000000141500bd5` | 6 | `41 bf 01 00 00 00` | `MOV R15D,0x1` | 1 | sequential |
| `0x0000000141500bdb` | 3 | `4c 8b f5` | `MOV R14,RBP` | 1 | sequential |
| `0x0000000141500bde` | 8 | `44 0f b7 05 72 b6 6e 01` | `MOVZX R8D,word ptr [0x142bec258]` | 2 | sequential |
| `0x0000000141500be6` | 7 | `48 8b 1d 63 b6 6e 01` | `MOV RBX,qword ptr [0x142bec250]` | 1 | sequential |
| `0x0000000141500bed` | 7 | `48 c7 c1 ff ff ff ff` | `MOV RCX,-0x1` | 1 | sequential |
| `0x0000000141500bf4` | 4 | `4b 8d 3c 40` | `LEA RDI,[R8 + R8*0x2]` | 3 | sequential |
| `0x0000000141500bf8` | 4 | `66 45 03 c7` | `ADD R8W,R15W` | 9 | sequential |
| `0x0000000141500bfc` | 5 | `b8 08 00 00 00` | `MOV EAX,0x8` | 1 | sequential |
| `0x0000000141500c01` | 8 | `66 44 89 05 4f b6 6e 01` | `MOV word ptr [0x142bec258],R8W` | 1 | sequential |
| `0x0000000141500c09` | 5 | `48 83 24 fb 00` | `AND qword ptr [RBX + RDI*0x8],0x0` | 16 | sequential |
| `0x0000000141500c0e` | 4 | `89 6c fb 08` | `MOV dword ptr [RBX + RDI*0x8 + 0x8],EBP` | 5 | sequential |
| `0x0000000141500c12` | 3 | `49 f7 e6` | `MUL R14` | 7 | sequential |
| `0x0000000141500c15` | 4 | `48 0f 40 c1` | `CMOVO RAX,RCX` | 4 | conditional branch → 0x0000000141500c19 |
| `0x0000000141500c19` | 3 | `48 8b c8` | `MOV RCX,RAX` | 1 | sequential |
| `0x0000000141500c1c` | 5 | `e8 23 04 b0 fe` | `CALL 0x140001044` | 3 | call → 0x0000000140001044 |
| `0x0000000141500c21` | 5 | `48 89 44 fb 10` | `MOV qword ptr [RBX + RDI*0x8 + 0x10],RAX` | 5 | sequential |
| `0x0000000141500c26` | 3 | `41 2b f7` | `SUB ESI,R15D` | 10 | sequential |
| `0x0000000141500c29` | 2 | `75 b3` | `JNZ 0x141500bde` | 2 | conditional branch → 0x0000000141500bde |
| `0x0000000141500c2b` | 5 | `48 8b 5c 24 40` | `MOV RBX,qword ptr [RSP + 0x40]` | 3 | sequential |
| `0x0000000141500c30` | 5 | `48 8b 6c 24 48` | `MOV RBP,qword ptr [RSP + 0x48]` | 3 | sequential |
| `0x0000000141500c35` | 5 | `48 8b 74 24 50` | `MOV RSI,qword ptr [RSP + 0x50]` | 3 | sequential |
| `0x0000000141500c3a` | 4 | `48 83 c4 20` | `ADD RSP,0x20` | 9 | sequential |
| `0x0000000141500c3e` | 2 | `41 5f` | `POP R15` | 4 | sequential |
| `0x0000000141500c40` | 2 | `41 5e` | `POP R14` | 4 | sequential |
| `0x0000000141500c42` | 1 | `5f` | `POP RDI` | 4 | sequential |
| `0x0000000141500c43` | 1 | `c3` | `RET` | 3 | return; terminal |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | void |
| Calling convention | default |
| Full prototype | void default (int param_1 @ register:0x0000000000000008:4, int param_2 @ register:0x0000000000000010:4) |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| param_1 | int | `register:0x0000000000000008:4` |
| param_2 | int | `register:0x0000000000000010:4` |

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
| int | 4 bytes | signed integer | true | _no additional definition_ |
| undefined8 | 8 bytes | unsigned integer | true | _no additional definition_ |
| void | 1 bytes | void | true | _no additional definition_ |

## Low P-Code (SLEIGH output)

This is the complete low-level P-Code materialized from the supplied instruction bytes before native high-level analysis.

```text
0
Basic Block 0 0x000141500bb0-0x000141500bb2
0x000141500bb0:0:	%0x00000200:1(0x000141500bb0:0) = #0x0:1
0x000141500bb0:1:	%0x0000020b:1(0x000141500bb0:1) = #0x0:1
0x000141500bb0:2:	u0x000d3300:4(0x000141500bb0:2) = RCX:4(free) & RCX:4(free)
0x000141500bb0:3:	%0x00000207:1(0x000141500bb0:3) = u0x000d3300:4(free) s< #0x0:4
0x000141500bb0:4:	%0x00000206:1(0x000141500bb0:4) = u0x000d3300:4(free) == #0x0:4
0x000141500bb0:5:	u0x00058300:4(0x000141500bb0:5) = u0x000d3300:4(free) & #0xff:4
0x000141500bb0:6:	u0x00058400:1(0x000141500bb0:6) = POPCOUNT(u0x00058300:4(free))
0x000141500bb0:7:	u0x00058500:1(0x000141500bb0:7) = u0x00058400:1(free) & #0x1:1
0x000141500bb0:8:	%0x00000202:1(0x000141500bb0:8) = u0x00058500:1(free) == #0x0:1
0x000141500bb2:9:	goto Block_0:0x000141500c43 if (%0x00000206:1(free) != 0) else Block_0:0x000141500bb8
Basic Block 0 0x000141500bb8-0x000141500bdb
0x000141500bb8:a:	u0x00009d00(0x000141500bb8:a) = #0x8 + RSP(free)
0x000141500bb8:b:	u0x0000d500(0x000141500bb8:b) = RBX(free)
0x000141500bb8:c:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x000141500bbd:d:	u0x00009d00(0x000141500bbd:d) = #0x10 + RSP(free)
0x000141500bbd:e:	u0x0000d500(0x000141500bbd:e) = %0x00000028(free)
0x000141500bbd:f:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x000141500bc2:10:	u0x00009d00(0x000141500bc2:10) = #0x18 + RSP(free)
0x000141500bc2:11:	u0x0000d500(0x000141500bc2:11) = %0x00000030(free)
0x000141500bc2:12:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x000141500bc7:13:	u0x0004f900(0x000141500bc7:13) = %0x00000038(free)
0x000141500bc7:14:	RSP(0x000141500bc7:14) = RSP(free) - #0x8
0x000141500bc7:15:	*(ram,RSP(free)) = u0x0004f900(free)
0x000141500bc8:16:	u0x0004f900(0x000141500bc8:16) = %0x000000b0(free)
0x000141500bc8:17:	RSP(0x000141500bc8:17) = RSP(free) - #0x8
0x000141500bc8:18:	*(ram,RSP(free)) = u0x0004f900(free)
0x000141500bca:19:	u0x0004f900(0x000141500bca:19) = %0x000000b8(free)
0x000141500bca:1a:	RSP(0x000141500bca:1a) = RSP(free) - #0x8
0x000141500bca:1b:	*(ram,RSP(free)) = u0x0004f900(free)
0x000141500bcc:1c:	%0x00000200:1(0x000141500bcc:1c) = RSP(free) < #0x20
0x000141500bcc:1d:	%0x0000020b:1(0x000141500bcc:1d) = SBORROW8(RSP(free),#0x20)
0x000141500bcc:1e:	RSP(0x000141500bcc:1e) = RSP(free) - #0x20
0x000141500bcc:1f:	%0x00000207:1(0x000141500bcc:1f) = RSP(free) s< #0x0
0x000141500bcc:20:	%0x00000206:1(0x000141500bcc:20) = RSP(free) == #0x0
0x000141500bcc:21:	u0x00058300(0x000141500bcc:21) = RSP(free) & #0xff
0x000141500bcc:22:	u0x00058400:1(0x000141500bcc:22) = POPCOUNT(u0x00058300(free))
0x000141500bcc:23:	u0x00058500:1(0x000141500bcc:23) = u0x00058400:1(free) & #0x1:1
0x000141500bcc:24:	%0x00000202:1(0x000141500bcc:24) = u0x00058500:1(free) == #0x0:1
0x000141500bd0:25:	%0x00000028(0x000141500bd0:25) = SEXT48(RDX:4(free))
0x000141500bd3:26:	%0x00000030:4(0x000141500bd3:26) = RCX:4(free)
0x000141500bd3:27:	%0x00000030(0x000141500bd3:27) = ZEXT48(%0x00000030:4(free))
0x000141500bd5:28:	%0x000000b8(0x000141500bd5:28) = #0x1
0x000141500bdb:29:	%0x000000b0(0x000141500bdb:29) = %0x00000028(free)
Basic Block 0 0x000141500bde-0x000141500c15
0x000141500bde:2a:	R8:4(0x000141500bde:2a) = ZEXT24(r0x000142bec258:2(free))
0x000141500bde:2b:	R8(0x000141500bde:2b) = ZEXT48(R8:4(free))
0x000141500be6:2c:	RBX(0x000141500be6:2c) = r0x000142bec250(free)
0x000141500bed:2d:	RCX(0x000141500bed:2d) = #0xffffffffffffffff
0x000141500bf4:2e:	u0x00009300(0x000141500bf4:2e) = R8(free) * #0x2
0x000141500bf4:2f:	u0x00009500(0x000141500bf4:2f) = R8(free) + u0x00009300(free)
0x000141500bf4:30:	%0x00000038(0x000141500bf4:30) = u0x00009500(free)
0x000141500bf8:31:	%0x00000200:1(0x000141500bf8:31) = CARRY2(R8:2(free),%0x000000b8:2(free))
0x000141500bf8:32:	%0x0000020b:1(0x000141500bf8:32) = SCARRY2(R8:2(free),%0x000000b8:2(free))
0x000141500bf8:33:	R8:2(0x000141500bf8:33) = R8:2(free) + %0x000000b8:2(free)
0x000141500bf8:34:	%0x00000207:1(0x000141500bf8:34) = R8:2(free) s< #0x0:2
0x000141500bf8:35:	%0x00000206:1(0x000141500bf8:35) = R8:2(free) == #0x0:2
0x000141500bf8:36:	u0x00058300:2(0x000141500bf8:36) = R8:2(free) & #0xff:2
0x000141500bf8:37:	u0x00058400:1(0x000141500bf8:37) = POPCOUNT(u0x00058300:2(free))
0x000141500bf8:38:	u0x00058500:1(0x000141500bf8:38) = u0x00058400:1(free) & #0x1:1
0x000141500bf8:39:	%0x00000202:1(0x000141500bf8:39) = u0x00058500:1(free) == #0x0:1
0x000141500bfc:3a:	RAX(0x000141500bfc:3a) = #0x8
0x000141500c01:3b:	r0x000142bec258:2(0x000141500c01:3b) = R8:2(free)
0x000141500c09:3c:	u0x00009300(0x000141500c09:3c) = %0x00000038(free) * #0x8
0x000141500c09:3d:	u0x00009500(0x000141500c09:3d) = RBX(free) + u0x00009300(free)
0x000141500c09:3e:	%0x00000200:1(0x000141500c09:3e) = #0x0:1
0x000141500c09:3f:	%0x0000020b:1(0x000141500c09:3f) = #0x0:1
0x000141500c09:40:	u0x0000d500(0x000141500c09:40) = *(ram,u0x00009500(free))
0x000141500c09:41:	u0x0000d500(0x000141500c09:41) = u0x0000d500(free) & #0x0
0x000141500c09:42:	*(ram,u0x00009500(free)) = u0x0000d500(free)
0x000141500c09:43:	u0x0000d500(0x000141500c09:43) = *(ram,u0x00009500(free))
0x000141500c09:44:	%0x00000207:1(0x000141500c09:44) = u0x0000d500(free) s< #0x0
0x000141500c09:45:	u0x0000d500(0x000141500c09:45) = *(ram,u0x00009500(free))
0x000141500c09:46:	%0x00000206:1(0x000141500c09:46) = u0x0000d500(free) == #0x0
0x000141500c09:47:	u0x0000d500(0x000141500c09:47) = *(ram,u0x00009500(free))
0x000141500c09:48:	u0x00058300(0x000141500c09:48) = u0x0000d500(free) & #0xff
0x000141500c09:49:	u0x00058400:1(0x000141500c09:49) = POPCOUNT(u0x00058300(free))
0x000141500c09:4a:	u0x00058500:1(0x000141500c09:4a) = u0x00058400:1(free) & #0x1:1
0x000141500c09:4b:	%0x00000202:1(0x000141500c09:4b) = u0x00058500:1(free) == #0x0:1
0x000141500c0e:4c:	u0x00009e00(0x000141500c0e:4c) = #0x8 + RBX(free)
0x000141500c0e:4d:	u0x00009f00(0x000141500c0e:4d) = %0x00000038(free) * #0x8
0x000141500c0e:4e:	u0x0000a100(0x000141500c0e:4e) = u0x00009e00(free) + u0x00009f00(free)
0x000141500c0e:4f:	u0x0000d400:4(0x000141500c0e:4f) = %0x00000028:4(free)
0x000141500c0e:50:	*(ram,u0x0000a100(free)) = u0x0000d400:4(free)
0x000141500c12:51:	u0x000a3c00:10(0x000141500c12:51) = ZEXT816(RAX(free))
0x000141500c12:52:	u0x000a3d00:10(0x000141500c12:52) = ZEXT816(%0x000000b0(free))
0x000141500c12:53:	u0x000a3f00:10(0x000141500c12:53) = u0x000a3c00:10(free) * u0x000a3d00:10(free)
0x000141500c12:54:	RDX(0x000141500c12:54) = SUB168(u0x000a3f00:10(free),#0x8:4)
0x000141500c12:55:	RAX(0x000141500c12:55) = SUB168(u0x000a3f00:10(free),#0x0:4)
0x000141500c12:56:	%0x00000200:1(0x000141500c12:56) = RDX(free) != #0x0
0x000141500c12:57:	%0x0000020b:1(0x000141500c12:57) = %0x00000200:1(free)
0x000141500c15:58:	u0x00077200(0x000141500c15:58) = RCX(free)
0x000141500c15:59:	u0x00077300:1(0x000141500c15:59) = ! %0x0000020b:1(free)
0x000141500c15:5a:	goto Block_0:0x000141500c19 if (u0x00077300:1(free) != 0) else Block_0:0x000141500c15
Basic Block 0 0x000141500c15-0x000141500c15
0x000141500c15:5b:	RAX(0x000141500c15:5b) = u0x00077200(free)
Basic Block 0 0x000141500c19-0x000141500c29
0x000141500c19:5c:	RCX(0x000141500c19:5c) = RAX(free)
0x000141500c1c:5d:	RSP(0x000141500c1c:5d) = RSP(free) - #0x8
0x000141500c1c:5e:	call fFUN_140001044(free)
0x000141500c21:5f:	u0x00009e00(0x000141500c21:5f) = #0x10 + RBX(free)
0x000141500c21:60:	u0x00009f00(0x000141500c21:60) = %0x00000038(free) * #0x8
0x000141500c21:61:	u0x0000a100(0x000141500c21:61) = u0x00009e00(free) + u0x00009f00(free)
0x000141500c21:62:	u0x0000d500(0x000141500c21:62) = RAX(free)
0x000141500c21:63:	*(ram,u0x0000a100(free)) = u0x0000d500(free)
0x000141500c26:64:	%0x00000200:1(0x000141500c26:64) = %0x00000030:4(free) < %0x000000b8:4(free)
0x000141500c26:65:	%0x0000020b:1(0x000141500c26:65) = SBORROW4(%0x00000030:4(free),%0x000000b8:4(free))
0x000141500c26:66:	%0x00000030:4(0x000141500c26:66) = %0x00000030:4(free) - %0x000000b8:4(free)
0x000141500c26:67:	%0x00000030(0x000141500c26:67) = ZEXT48(%0x00000030:4(free))
0x000141500c26:68:	%0x00000207:1(0x000141500c26:68) = %0x00000030:4(free) s< #0x0:4
0x000141500c26:69:	%0x00000206:1(0x000141500c26:69) = %0x00000030:4(free) == #0x0:4
0x000141500c26:6a:	u0x00058300:4(0x000141500c26:6a) = %0x00000030:4(free) & #0xff:4
0x000141500c26:6b:	u0x00058400:1(0x000141500c26:6b) = POPCOUNT(u0x00058300:4(free))
0x000141500c26:6c:	u0x00058500:1(0x000141500c26:6c) = u0x00058400:1(free) & #0x1:1
0x000141500c26:6d:	%0x00000202:1(0x000141500c26:6d) = u0x00058500:1(free) == #0x0:1
0x000141500c29:6e:	u0x00024f00:1(0x000141500c29:6e) = ! %0x00000206:1(free)
0x000141500c29:6f:	goto Block_0:0x000141500bde if (u0x00024f00:1(free) != 0) else Block_0:0x000141500c2b
Basic Block 0 0x000141500c2b-0x000141500c42
0x000141500c2b:70:	u0x00009d00(0x000141500c2b:70) = #0x40 + RSP(free)
0x000141500c2b:71:	u0x00023e00(0x000141500c2b:71) = *(ram,u0x00009d00(free))
0x000141500c2b:72:	RBX(0x000141500c2b:72) = u0x00023e00(free)
0x000141500c30:73:	u0x00009d00(0x000141500c30:73) = #0x48 + RSP(free)
0x000141500c30:74:	u0x00023e00(0x000141500c30:74) = *(ram,u0x00009d00(free))
0x000141500c30:75:	%0x00000028(0x000141500c30:75) = u0x00023e00(free)
0x000141500c35:76:	u0x00009d00(0x000141500c35:76) = #0x50 + RSP(free)
0x000141500c35:77:	u0x00023e00(0x000141500c35:77) = *(ram,u0x00009d00(free))
0x000141500c35:78:	%0x00000030(0x000141500c35:78) = u0x00023e00(free)
0x000141500c3a:79:	%0x00000200:1(0x000141500c3a:79) = CARRY8(RSP(free),#0x20)
0x000141500c3a:7a:	%0x0000020b:1(0x000141500c3a:7a) = SCARRY8(RSP(free),#0x20)
0x000141500c3a:7b:	RSP(0x000141500c3a:7b) = RSP(free) + #0x20
0x000141500c3a:7c:	%0x00000207:1(0x000141500c3a:7c) = RSP(free) s< #0x0
0x000141500c3a:7d:	%0x00000206:1(0x000141500c3a:7d) = RSP(free) == #0x0
0x000141500c3a:7e:	u0x00058300(0x000141500c3a:7e) = RSP(free) & #0xff
0x000141500c3a:7f:	u0x00058400:1(0x000141500c3a:7f) = POPCOUNT(u0x00058300(free))
0x000141500c3a:80:	u0x00058500:1(0x000141500c3a:80) = u0x00058400:1(free) & #0x1:1
0x000141500c3a:81:	%0x00000202:1(0x000141500c3a:81) = u0x00058500:1(free) == #0x0:1
0x000141500c3e:82:	u0x000a7200(0x000141500c3e:82) = #0x0
0x000141500c3e:83:	u0x000a7200(0x000141500c3e:83) = *(ram,RSP(free))
0x000141500c3e:84:	RSP(0x000141500c3e:84) = RSP(free) + #0x8
0x000141500c3e:85:	%0x000000b8(0x000141500c3e:85) = u0x000a7200(free)
0x000141500c40:86:	u0x000a7200(0x000141500c40:86) = #0x0
0x000141500c40:87:	u0x000a7200(0x000141500c40:87) = *(ram,RSP(free))
0x000141500c40:88:	RSP(0x000141500c40:88) = RSP(free) + #0x8
0x000141500c40:89:	%0x000000b0(0x000141500c40:89) = u0x000a7200(free)
0x000141500c42:8a:	u0x000a7200(0x000141500c42:8a) = #0x0
0x000141500c42:8b:	u0x000a7200(0x000141500c42:8b) = *(ram,RSP(free))
0x000141500c42:8c:	RSP(0x000141500c42:8c) = RSP(free) + #0x8
0x000141500c42:8d:	%0x00000038(0x000141500c42:8d) = u0x000a7200(free)
Basic Block 0 0x000141500c43-0x000141500c43
0x000141500c43:8e:	%0x00000288(0x000141500c43:8e) = *(ram,RSP(free))
0x000141500c43:8f:	RSP(0x000141500c43:8f) = RSP(free) + #0x8
0x000141500c43:90:	return(%0x00000288(free))
```

## Control-Flow Graph

### Control-flow graph

The diagram groups the SLEIGH instruction stream into basic blocks and uses decoded direct branch targets. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000141500bb0–0x0000000141500bb7 · 2 instructions&lt;br/&gt;JZ 0x141500c43"]
  bb_1["B1 · 0x0000000141500bb8–0x0000000141500bdd · 11 instructions&lt;br/&gt;MOV R14,RBP"]
  bb_2["B2 · 0x0000000141500bde–0x0000000141500c18 · 11 instructions&lt;br/&gt;CMOVO RAX,RCX"]
  bb_3["B3 · 0x0000000141500c19–0x0000000141500c2a · 5 instructions&lt;br/&gt;JNZ 0x141500bde"]
  bb_4["B4 · 0x0000000141500c2b–0x0000000141500c42 · 7 instructions&lt;br/&gt;POP RDI"]
  bb_5["B5 · 0x0000000141500c43–0x0000000141500c43 · 1 instructions&lt;br/&gt;RET"]
  bb_0 -->|taken| bb_5
  bb_0 -->|fall-through| bb_1
  bb_1 -->|next| bb_2
  bb_2 -->|taken| bb_3
  bb_2 -->|fall-through| bb_3
  bb_3 -->|taken| bb_2
  bb_3 -->|fall-through| bb_4
  bb_4 -->|next| bb_5
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
  class bb_1 basic
  class bb_2 basic
  class bb_3 basic
  class bb_4 basic
  class bb_5 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000141500bb0–0x0000000141500bb7` | 2 | `JZ 0x141500c43` | B5 (taken), B1 (fall-through) |
| B1 | `0x0000000141500bb8–0x0000000141500bdd` | 11 | `MOV R14,RBP` | B2 (next) |
| B2 | `0x0000000141500bde–0x0000000141500c18` | 11 | `CMOVO RAX,RCX` | B3 (taken), B3 (fall-through) |
| B3 | `0x0000000141500c19–0x0000000141500c2a` | 5 | `JNZ 0x141500bde` | B2 (taken), B4 (fall-through) |
| B4 | `0x0000000141500c2b–0x0000000141500c42` | 7 | `POP RDI` | B5 (next) |
| B5 | `0x0000000141500c43–0x0000000141500c43` | 1 | `RET` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  List block 0
    If block 0
      Basic Block 0 0x000141500bb0-0x000141500bb2
      List block 1
        Basic Block 1 0x000141500bb8-0x000141500bdb
        Dowhile block 2
          List block 2
            If block 2
              Basic Block 2 0x000141500bde-0x000141500c15
              Basic Block 3 0x000141500c15-0x000141500c15
            Basic Block 4 0x000141500c19-0x000141500c29
    Basic Block 5 0x000141500c43-0x000141500c43
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000141500bb0"]
  high_block_1["High block 1 · 0x0000000141500bb8"]
  high_block_2["High block 2 · 0x0000000141500bde"]
  high_block_3["High block 3 · 0x0000000141500c15"]
  high_block_4["High block 4 · 0x0000000141500c19"]
  high_block_5["High block 5 · 0x0000000141500c43"]
  high_block_0 -->|"out 0 / in 0"| high_block_5
  high_block_0 -->|"out 1 / in 0"| high_block_1
  high_block_1 -->|"out 0 / in 0"| high_block_2
  high_block_2 -->|"out 0 / in 0"| high_block_4
  high_block_2 -->|"out 1 / in 0"| high_block_3
  high_block_3 -->|"out 0 / in 1"| high_block_4
  high_block_4 -->|"out 0 / in 1"| high_block_5
  high_block_4 -->|"out 1 / in 1 · back · loop"| high_block_2
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `ram` | `0x0000000141500bb0` |
| 1 | `ram` | `0x0000000141500bb8` |
| 2 | `ram` | `0x0000000141500bde` |
| 3 | `ram` | `0x0000000141500c15` |
| 4 | `ram` | `0x0000000141500c19` |
| 5 | `ram` | `0x0000000141500c43` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 5 | 0 | 0 | _none_ |
| 0 | 1 | 1 | 0 | _none_ |
| 1 | 2 | 0 | 0 | _none_ |
| 2 | 4 | 0 | 0 | _none_ |
| 2 | 3 | 1 | 0 | _none_ |
| 3 | 4 | 0 | 1 | _none_ |
| 4 | 5 | 0 | 1 | _none_ |
| 4 | 2 | 1 | 1 | back, loop |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_10["v10 · register:0x0000000000000206 · 1 bytes"]
  vn_12["v12 · const:0x0000000000000000 · 4 bytes"]
  vn_24["v24 · ram:0x0000000141500c43 · 1 bytes"]
  vn_100["v100 · register:0x0000000000000028 · 8 bytes · uVar3"]
  vn_106["v106 · register:0x00000000000000b8 · 8 bytes · xVar7"]
  vn_107["v107 · const:0x0000000000000001 · 8 bytes"]
  vn_132["v132 · register:0x0000000000000080 · 2 bytes · DAT_142bec258"]
  vn_134["v134 · register:0x00000000000000b8 · 2 bytes"]
  vn_156["v156 · unique:0x0000000000009300 · 8 bytes"]
  vn_159["v159 · unique:0x0000000000009500 · 8 bytes"]
  vn_172["v172 · const:native_object_1 · 8 bytes"]
  vn_201["v201 · unique:0x0000000000009e00 · 8 bytes"]
  vn_202["v202 · const:0x0000000000000008 · 8 bytes"]
  vn_204["v204 · unique:0x0000000000009f00 · 8 bytes"]
  vn_207["v207 · unique:0x000000000000a100 · 8 bytes"]
  vn_211["v211 · register:0x0000000000000028 · 4 bytes"]
  vn_212["v212 · const:native_object_1 · 8 bytes"]
  vn_215["v215 · unique:0x00000000000a3c00 · 16 bytes"]
  vn_217["v217 · unique:0x00000000000a3d00 · 16 bytes · axVar8"]
  vn_219["v219 · unique:0x00000000000a3f00 · 16 bytes"]
  vn_222["v222 · register:0x0000000000000010 · 8 bytes"]
  vn_224["v224 · const:0x0000000000000008 · 4 bytes"]
  vn_225["v225 · register:0x0000000000000000 · 8 bytes · uVar1"]
  vn_227["v227 · const:0x0000000000000000 · 4 bytes"]
  vn_228["v228 · register:0x0000000000000200 · 1 bytes"]
  vn_230["v230 · const:0x0000000000000000 · 8 bytes"]
  vn_237["v237 · ram:0x0000000141500c19 · 1 bytes"]
  vn_239["v239 · register:0x0000000000000000 · 8 bytes · uVar1"]
  vn_247["v247 · fspec:native_object_2 · 8 bytes"]
  vn_248["v248 · unique:0x0000000000009e00 · 8 bytes"]
  vn_249["v249 · const:0x0000000000000010 · 8 bytes"]
  vn_251["v251 · unique:0x0000000000009f00 · 8 bytes"]
  vn_253["v253 · const:0x0000000000000008 · 8 bytes"]
  vn_254["v254 · unique:0x000000000000a100 · 8 bytes"]
  vn_259["v259 · const:native_object_1 · 8 bytes"]
  vn_268["v268 · register:0x0000000000000030 · 4 bytes · param_1"]
  vn_270["v270 · register:0x00000000000000b8 · 4 bytes"]
  vn_276["v276 · register:0x0000000000000206 · 1 bytes"]
  vn_278["v278 · const:0x0000000000000000 · 4 bytes"]
  vn_292["v292 · ram:0x0000000141500bde · 1 bytes"]
  vn_384["v384 · const:0x0000000000000000 · 8 bytes"]
  vn_385["v385 · register:0x0000000000000008 · 4 bytes · param_1"]
  vn_386["v386 · register:0x0000000000000010 · 4 bytes · param_2"]
  vn_388["v388 · register:0x0000000000000000 · 8 bytes · uVar1"]
  vn_390["v390 · ram:0x0000000142bec250 · 8 bytes · DAT_142bec250"]
  vn_391["v391 · iop:native_object_3 · 8 bytes"]
  vn_392["v392 · ram:0x0000000142bec250 · 8 bytes · DAT_142bec250"]
  vn_394["v394 · ram:0x0000000142bec250 · 8 bytes · DAT_142bec250"]
  vn_397["v397 · ram:0x0000000142bec250 · 8 bytes · DAT_142bec250"]
  vn_401["v401 · ram:0x0000000142bec258 · 2 bytes · DAT_142bec258"]
  vn_402["v402 · iop:native_object_3 · 8 bytes"]
  vn_403["v403 · ram:0x0000000142bec258 · 2 bytes · DAT_142bec258"]
  vn_405["v405 · ram:0x0000000142bec258 · 2 bytes · DAT_142bec258"]
  vn_408["v408 · ram:0x0000000142bec258 · 2 bytes · DAT_142bec258"]
  vn_417["v417 · register:0x0000000000000000 · 8 bytes · uVar1"]
  vn_451["v451 · register:0x0000000000000018 · 8 bytes · iVar2"]
  vn_452["v452 · iop:native_object_3 · 8 bytes"]
  vn_469["v469 · const:0x0000000000000000 · 8 bytes"]
  vn_471["v471 · register:0x0000000000000028 · 8 bytes · uVar3"]
  vn_472["v472 · iop:native_object_3 · 8 bytes"]
  vn_476["v476 · register:0x0000000000000028 · 8 bytes · uVar3"]
  vn_513["v513 · register:0x0000000000000038 · 8 bytes · iVar4"]
  vn_514["v514 · iop:native_object_3 · 8 bytes"]
  vn_544["v544 · register:0x0000000000000080 · 8 bytes · uVar5"]
  vn_555["v555 · register:0x00000000000000b0 · 8 bytes · uVar6"]
  vn_556["v556 · iop:native_object_3 · 8 bytes"]
  vn_560["v560 · register:0x00000000000000b0 · 8 bytes · uVar6"]
  vn_568["v568 · const:0x0000000000000000 · 8 bytes"]
  vn_574["v574 · const:0x0000000000000000 · 8 bytes"]
  vn_576["v576 · register:0x00000000000000b8 · 8 bytes · xVar7"]
  vn_577["v577 · iop:native_object_3 · 8 bytes"]
  vn_581["v581 · register:0x00000000000000b8 · 8 bytes · xVar7"]
  vn_792["v792 · ram:0x0000000142bec258 · 2 bytes · DAT_142bec258"]
  vn_793["v793 · ram:0x0000000142bec250 · 8 bytes · DAT_142bec250"]
  vn_816["v816 · const:0x0000000000000003 · 8 bytes"]
  vn_818["v818 · unique:0x0000000010000018 · 8 bytes · iVar4"]
  vn_820["v820 · const:0x0000000000000008 · 8 bytes"]
  vn_821["v821 · const:0x0000000000000018 · 8 bytes"]
  vn_823["v823 · const:0x0000000000000000 · 8 bytes"]
  vn_824["v824 · const:0x0000000000000018 · 8 bytes"]
  vn_825["v825 · const:0xffffffffffffffff · 8 bytes"]
  vn_831["v831 · register:0x0000000000000030 · 4 bytes · param_1"]
  vn_832["v832 · iop:native_object_3 · 8 bytes"]
  vn_836["v836 · register:0x0000000000000030 · 4 bytes · param_1"]
  vn_905["v905 · unique:0x00000000000a3d08 · 8 bytes · axVar8"]
  vn_906["v906 · const:0x0000000000000000 · 8 bytes"]
  vn_907["v907 · unique:0x00000000000a3d00 · 8 bytes · axVar8"]
  vn_908["v908 · unique:0x0000000010000024 · 8 bytes · iVar2"]
  vn_909["v909 · unique:0x000000001000002c · 8 bytes · uVar6"]
  vn_910["v910 · unique:0x0000000010000034 · 8 bytes"]
  vn_911["v911 · unique:0x000000001000003c · 8 bytes"]
  vn_912["v912 · unique:0x0000000010000044 · 8 bytes"]
  op_4{"op 4 · != · 0x0000000141500bb0"}
  vn_385 -->|in 0| op_4
  vn_12 -->|in 1| op_4
  op_4 -->|out| vn_10
  op_9{"op 9 · goto · 0x0000000141500bb2"}
  vn_24 -->|in 0| op_9
  vn_10 -->|in 1| op_9
  op_37{"op 37 · SEXT · 0x0000000141500bd0"}
  vn_386 -->|in 0| op_37
  op_37 -->|out| vn_100
  op_40{"op 40 · copy · 0x0000000141500bd5"}
  vn_107 -->|in 0| op_40
  op_40 -->|out| vn_106
  op_51{"op 51 · + · 0x0000000141500bf8"}
  vn_405 -->|in 0| op_51
  vn_134 -->|in 1| op_51
  op_51 -->|out| vn_132
  op_60{"op 60 · * · 0x0000000141500c09"}
  vn_544 -->|in 0| op_60
  vn_821 -->|in 1| op_60
  op_60 -->|out| vn_156
  op_61{"op 61 · + · 0x0000000141500c09"}
  vn_394 -->|in 0| op_61
  vn_156 -->|in 1| op_61
  op_61 -->|out| vn_910
  op_66{"op 66 · store · 0x0000000141500c09"}
  vn_172 -->|in 0| op_66
  vn_159 -->|in 1| op_66
  vn_823 -->|in 2| op_66
  op_76{"op 76 · + · 0x0000000141500c0e"}
  vn_394 -->|in 0| op_76
  vn_202 -->|in 1| op_76
  op_76 -->|out| vn_201
  op_77{"op 77 · * · 0x0000000141500c0e"}
  vn_544 -->|in 0| op_77
  vn_824 -->|in 1| op_77
  op_77 -->|out| vn_204
  op_78{"op 78 · + · 0x0000000141500c0e"}
  vn_201 -->|in 0| op_78
  vn_204 -->|in 1| op_78
  op_78 -->|out| vn_911
  op_80{"op 80 · store · 0x0000000141500c0e"}
  vn_212 -->|in 0| op_80
  vn_207 -->|in 1| op_80
  vn_211 -->|in 2| op_80
  op_81{"op 81 · ZEXT · 0x0000000141500c12"}
  vn_820 -->|in 0| op_81
  op_81 -->|out| vn_215
  op_82{"op 82 · CONCAT · 0x0000000141500c12"}
  vn_905 -->|in 0| op_82
  vn_907 -->|in 1| op_82
  op_82 -->|out| vn_217
  op_83{"op 83 · * · 0x0000000141500c12"}
  vn_215 -->|in 0| op_83
  vn_217 -->|in 1| op_83
  op_83 -->|out| vn_219
  op_84{"op 84 · SUB · 0x0000000141500c12"}
  vn_219 -->|in 0| op_84
  vn_224 -->|in 1| op_84
  op_84 -->|out| vn_222
  op_85{"op 85 · SUB · 0x0000000141500c12"}
  vn_219 -->|in 0| op_85
  vn_227 -->|in 1| op_85
  op_85 -->|out| vn_225
  op_86{"op 86 · != · 0x0000000141500c12"}
  vn_222 -->|in 0| op_86
  vn_230 -->|in 1| op_86
  op_86 -->|out| vn_228
  op_90{"op 90 · goto · 0x0000000141500c15"}
  vn_237 -->|in 0| op_90
  vn_228 -->|in 1| op_90
  op_91{"op 91 · copy · 0x0000000141500c15"}
  vn_825 -->|in 0| op_91
  op_91 -->|out| vn_239
  op_94{"op 94 · call · 0x0000000141500c1c"}
  vn_247 -->|in 0| op_94
  vn_417 -->|in 1| op_94
  op_94 -->|out| vn_388
  op_95{"op 95 · + · 0x0000000141500c21"}
  vn_451 -->|in 0| op_95
  vn_249 -->|in 1| op_95
  op_95 -->|out| vn_248
  op_96{"op 96 · * · 0x0000000141500c21"}
  vn_513 -->|in 0| op_96
  vn_253 -->|in 1| op_96
  op_96 -->|out| vn_251
  op_97{"op 97 · + · 0x0000000141500c21"}
  vn_248 -->|in 0| op_97
  vn_251 -->|in 1| op_97
  op_97 -->|out| vn_912
  op_99{"op 99 · store · 0x0000000141500c21"}
  vn_259 -->|in 0| op_99
  vn_254 -->|in 1| op_99
  vn_388 -->|in 2| op_99
  op_102{"op 102 · - · 0x0000000141500c26"}
  vn_831 -->|in 0| op_102
  vn_270 -->|in 1| op_102
  op_102 -->|out| vn_268
  op_105{"op 105 · != · 0x0000000141500c26"}
  vn_268 -->|in 0| op_105
  vn_278 -->|in 1| op_105
  op_105 -->|out| vn_276
  op_111{"op 111 · goto · 0x0000000141500c29"}
  vn_292 -->|in 0| op_111
  vn_276 -->|in 1| op_111
  op_144{"op 144 · return · 0x0000000141500c43"}
  vn_384 -->|in 0| op_144
  op_146{"op 146 · [] · 0x0000000141500c1c"}
  vn_394 -->|in 0| op_146
  vn_391 -->|in 1| op_146
  op_146 -->|out| vn_390
  op_147{"op 147 · copy · 0x0000000141500c43"}
  vn_397 -->|in 0| op_147
  op_147 -->|out| vn_392
  op_148{"op 148 · MULTIEQUAL · 0x0000000141500bde"}
  vn_793 -->|in 0| op_148
  vn_390 -->|in 1| op_148
  op_148 -->|out| vn_394
  op_149{"op 149 · MULTIEQUAL · 0x0000000141500c43"}
  vn_793 -->|in 0| op_149
  vn_390 -->|in 1| op_149
  op_149 -->|out| vn_397
  op_150{"op 150 · [] · 0x0000000141500c1c"}
  vn_132 -->|in 0| op_150
  vn_402 -->|in 1| op_150
  op_150 -->|out| vn_401
  op_151{"op 151 · copy · 0x0000000141500c43"}
  vn_408 -->|in 0| op_151
  op_151 -->|out| vn_403
  op_152{"op 152 · MULTIEQUAL · 0x0000000141500bde"}
  vn_792 -->|in 0| op_152
  vn_401 -->|in 1| op_152
  op_152 -->|out| vn_405
  op_153{"op 153 · MULTIEQUAL · 0x0000000141500c43"}
  vn_792 -->|in 0| op_153
  vn_401 -->|in 1| op_153
  op_153 -->|out| vn_408
  op_156{"op 156 · MULTIEQUAL · 0x0000000141500c19"}
  vn_225 -->|in 0| op_156
  vn_239 -->|in 1| op_156
  op_156 -->|out| vn_417
  op_169{"op 169 · [] · 0x0000000141500c1c"}
  vn_908 -->|in 0| op_169
  vn_452 -->|in 1| op_169
  op_169 -->|out| vn_451
  op_175{"op 175 · SUB · 0x0000000141500c0e"}
  vn_476 -->|in 0| op_175
  vn_469 -->|in 1| op_175
  op_175 -->|out| vn_211
  op_176{"op 176 · [] · 0x0000000141500c1c"}
  vn_476 -->|in 0| op_176
  vn_472 -->|in 1| op_176
  op_176 -->|out| vn_471
  op_178{"op 178 · MULTIEQUAL · 0x0000000141500bde"}
  vn_100 -->|in 0| op_178
  vn_471 -->|in 1| op_178
  op_178 -->|out| vn_476
  op_194{"op 194 · [] · 0x0000000141500c1c"}
  vn_818 -->|in 0| op_194
  vn_514 -->|in 1| op_194
  op_194 -->|out| vn_513
  op_208{"op 208 · ZEXT · 0x0000000141500bde"}
  vn_405 -->|in 0| op_208
  op_208 -->|out| vn_544
  op_212{"op 212 · [] · 0x0000000141500c1c"}
  vn_560 -->|in 0| op_212
  vn_556 -->|in 1| op_212
  op_212 -->|out| vn_555
  op_214{"op 214 · MULTIEQUAL · 0x0000000141500bde"}
  vn_909 -->|in 0| op_214
  vn_555 -->|in 1| op_214
  op_214 -->|out| vn_560
  op_217{"op 217 · SUB · 0x0000000141500bf8"}
  vn_581 -->|in 0| op_217
  vn_568 -->|in 1| op_217
  op_217 -->|out| vn_134
  op_220{"op 220 · SUB · 0x0000000141500c26"}
  vn_576 -->|in 0| op_220
  vn_574 -->|in 1| op_220
  op_220 -->|out| vn_270
  op_221{"op 221 · [] · 0x0000000141500c1c"}
  vn_581 -->|in 0| op_221
  vn_577 -->|in 1| op_221
  op_221 -->|out| vn_576
  op_223{"op 223 · MULTIEQUAL · 0x0000000141500bde"}
  vn_106 -->|in 0| op_223
  vn_576 -->|in 1| op_223
  op_223 -->|out| vn_581
  op_290{"op 290 · * · 0x0000000141500bf4"}
  vn_544 -->|in 0| op_290
  vn_816 -->|in 1| op_290
  op_290 -->|out| vn_818
  op_294{"op 294 · [] · 0x0000000141500c1c"}
  vn_836 -->|in 0| op_294
  vn_832 -->|in 1| op_294
  op_294 -->|out| vn_831
  op_296{"op 296 · MULTIEQUAL · 0x0000000141500bde"}
  vn_385 -->|in 0| op_296
  vn_268 -->|in 1| op_296
  op_296 -->|out| vn_836
  op_316{"op 316 · copy · 0x0000000141500c12"}
  vn_906 -->|in 0| op_316
  op_316 -->|out| vn_905
  op_317{"op 317 · copy · 0x0000000141500c12"}
  vn_560 -->|in 0| op_317
  op_317 -->|out| vn_907
  op_318{"op 318 · copy · 0x0000000141500c1c"}
  vn_394 -->|in 0| op_318
  op_318 -->|out| vn_908
  op_319{"op 319 · copy · 0x0000000141500bdb"}
  vn_100 -->|in 0| op_319
  op_319 -->|out| vn_909
  op_320{"op 320 · (cast) · 0x0000000141500c09"}
  vn_910 -->|in 0| op_320
  op_320 -->|out| vn_159
  op_321{"op 321 · (cast) · 0x0000000141500c0e"}
  vn_911 -->|in 0| op_321
  op_321 -->|out| vn_207
  op_322{"op 322 · (cast) · 0x0000000141500c21"}
  vn_912 -->|in 0| op_322
  op_322 -->|out| vn_254
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_10 varnode
  class vn_12 varnode
  class vn_24 varnode
  class vn_100 varnode
  class vn_106 varnode
  class vn_107 varnode
  class vn_132 varnode
  class vn_134 varnode
  class vn_156 varnode
  class vn_159 varnode
  class vn_172 varnode
  class vn_201 varnode
  class vn_202 varnode
  class vn_204 varnode
  class vn_207 varnode
  class vn_211 varnode
  class vn_212 varnode
  class vn_215 varnode
  class vn_217 varnode
  class vn_219 varnode
  class vn_222 varnode
  class vn_224 varnode
  class vn_225 varnode
  class vn_227 varnode
  class vn_228 varnode
  class vn_230 varnode
  class vn_237 varnode
  class vn_239 varnode
  class vn_247 varnode
  class vn_248 varnode
  class vn_249 varnode
  class vn_251 varnode
  class vn_253 varnode
  class vn_254 varnode
  class vn_259 varnode
  class vn_268 varnode
  class vn_270 varnode
  class vn_276 varnode
  class vn_278 varnode
  class vn_292 varnode
  class vn_384 varnode
  class vn_385 varnode
  class vn_386 varnode
  class vn_388 varnode
  class vn_390 varnode
  class vn_391 varnode
  class vn_392 varnode
  class vn_394 varnode
  class vn_397 varnode
  class vn_401 varnode
  class vn_402 varnode
  class vn_403 varnode
  class vn_405 varnode
  class vn_408 varnode
  class vn_417 varnode
  class vn_451 varnode
  class vn_452 varnode
  class vn_469 varnode
  class vn_471 varnode
  class vn_472 varnode
  class vn_476 varnode
  class vn_513 varnode
  class vn_514 varnode
  class vn_544 varnode
  class vn_555 varnode
  class vn_556 varnode
  class vn_560 varnode
  class vn_568 varnode
  class vn_574 varnode
  class vn_576 varnode
  class vn_577 varnode
  class vn_581 varnode
  class vn_792 varnode
  class vn_793 varnode
  class vn_816 varnode
  class vn_818 varnode
  class vn_820 varnode
  class vn_821 varnode
  class vn_823 varnode
  class vn_824 varnode
  class vn_825 varnode
  class vn_831 varnode
  class vn_832 varnode
  class vn_836 varnode
  class vn_905 varnode
  class vn_906 varnode
  class vn_907 varnode
  class vn_908 varnode
  class vn_909 varnode
  class vn_910 varnode
  class vn_911 varnode
  class vn_912 varnode
  class op_4 operation
  class op_9 operation
  class op_37 operation
  class op_40 operation
  class op_51 operation
  class op_60 operation
  class op_61 operation
  class op_66 operation
  class op_76 operation
  class op_77 operation
  class op_78 operation
  class op_80 operation
  class op_81 operation
  class op_82 operation
  class op_83 operation
  class op_84 operation
  class op_85 operation
  class op_86 operation
  class op_90 operation
  class op_91 operation
  class op_94 operation
  class op_95 operation
  class op_96 operation
  class op_97 operation
  class op_99 operation
  class op_102 operation
  class op_105 operation
  class op_111 operation
  class op_144 operation
  class op_146 operation
  class op_147 operation
  class op_148 operation
  class op_149 operation
  class op_150 operation
  class op_151 operation
  class op_152 operation
  class op_153 operation
  class op_156 operation
  class op_169 operation
  class op_175 operation
  class op_176 operation
  class op_178 operation
  class op_194 operation
  class op_208 operation
  class op_212 operation
  class op_214 operation
  class op_217 operation
  class op_220 operation
  class op_221 operation
  class op_223 operation
  class op_290 operation
  class op_294 operation
  class op_296 operation
  class op_316 operation
  class op_317 operation
  class op_318 operation
  class op_319 operation
  class op_320 operation
  class op_321 operation
  class op_322 operation
```

- **Operations:** 60
- **Varnodes:** 92

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 4 | `0x0000000141500bb0` | `!=` | 0 | v385, v12 | v10 |
| 9 | `0x0000000141500bb2` | `goto` | 0 | v24, v10 | _none_ |
| 37 | `0x0000000141500bd0` | `SEXT` | 1 | v386 | v100 |
| 40 | `0x0000000141500bd5` | `copy` | 1 | v107 | v106 |
| 51 | `0x0000000141500bf8` | `+` | 2 | v405, v134 | v132 |
| 60 | `0x0000000141500c09` | `*` | 2 | v544, v821 | v156 |
| 61 | `0x0000000141500c09` | `+` | 2 | v394, v156 | v910 |
| 66 | `0x0000000141500c09` | `store` | 2 | v172, v159, v823 | _none_ |
| 76 | `0x0000000141500c0e` | `+` | 2 | v394, v202 | v201 |
| 77 | `0x0000000141500c0e` | `*` | 2 | v544, v824 | v204 |
| 78 | `0x0000000141500c0e` | `+` | 2 | v201, v204 | v911 |
| 80 | `0x0000000141500c0e` | `store` | 2 | v212, v207, v211 | _none_ |
| 81 | `0x0000000141500c12` | `ZEXT` | 2 | v820 | v215 |
| 82 | `0x0000000141500c12` | `CONCAT` | 2 | v905, v907 | v217 |
| 83 | `0x0000000141500c12` | `*` | 2 | v215, v217 | v219 |
| 84 | `0x0000000141500c12` | `SUB` | 2 | v219, v224 | v222 |
| 85 | `0x0000000141500c12` | `SUB` | 2 | v219, v227 | v225 |
| 86 | `0x0000000141500c12` | `!=` | 2 | v222, v230 | v228 |
| 90 | `0x0000000141500c15` | `goto` | 2 | v237, v228 | _none_ |
| 91 | `0x0000000141500c15` | `copy` | 3 | v825 | v239 |
| 94 | `0x0000000141500c1c` | `call` | 4 | v247, v417 | v388 |
| 95 | `0x0000000141500c21` | `+` | 4 | v451, v249 | v248 |
| 96 | `0x0000000141500c21` | `*` | 4 | v513, v253 | v251 |
| 97 | `0x0000000141500c21` | `+` | 4 | v248, v251 | v912 |
| 99 | `0x0000000141500c21` | `store` | 4 | v259, v254, v388 | _none_ |
| 102 | `0x0000000141500c26` | `-` | 4 | v831, v270 | v268 |
| 105 | `0x0000000141500c26` | `!=` | 4 | v268, v278 | v276 |
| 111 | `0x0000000141500c29` | `goto` | 4 | v292, v276 | _none_ |
| 144 | `0x0000000141500c43` | `return` | 5 | v384 | _none_ |
| 146 | `0x0000000141500c1c` | `[]` | 4 | v394, v391 | v390 |
| 147 | `0x0000000141500c43` | `copy` | 5 | v397 | v392 |
| 148 | `0x0000000141500bde` | `MULTIEQUAL` | 2 | v793, v390 (0<-b1/out0/in0, 1<-b4/out1/in1) | v394 |
| 149 | `0x0000000141500c43` | `MULTIEQUAL` | 5 | v793, v390 (0<-b0/out0/in0, 1<-b4/out0/in1) | v397 |
| 150 | `0x0000000141500c1c` | `[]` | 4 | v132, v402 | v401 |
| 151 | `0x0000000141500c43` | `copy` | 5 | v408 | v403 |
| 152 | `0x0000000141500bde` | `MULTIEQUAL` | 2 | v792, v401 (0<-b1/out0/in0, 1<-b4/out1/in1) | v405 |
| 153 | `0x0000000141500c43` | `MULTIEQUAL` | 5 | v792, v401 (0<-b0/out0/in0, 1<-b4/out0/in1) | v408 |
| 156 | `0x0000000141500c19` | `MULTIEQUAL` | 4 | v225, v239 (0<-b2/out0/in0, 1<-b3/out0/in1) | v417 |
| 169 | `0x0000000141500c1c` | `[]` | 4 | v908, v452 | v451 |
| 175 | `0x0000000141500c0e` | `SUB` | 2 | v476, v469 | v211 |
| 176 | `0x0000000141500c1c` | `[]` | 4 | v476, v472 | v471 |
| 178 | `0x0000000141500bde` | `MULTIEQUAL` | 2 | v100, v471 (0<-b1/out0/in0, 1<-b4/out1/in1) | v476 |
| 194 | `0x0000000141500c1c` | `[]` | 4 | v818, v514 | v513 |
| 208 | `0x0000000141500bde` | `ZEXT` | 2 | v405 | v544 |
| 212 | `0x0000000141500c1c` | `[]` | 4 | v560, v556 | v555 |
| 214 | `0x0000000141500bde` | `MULTIEQUAL` | 2 | v909, v555 (0<-b1/out0/in0, 1<-b4/out1/in1) | v560 |
| 217 | `0x0000000141500bf8` | `SUB` | 2 | v581, v568 | v134 |
| 220 | `0x0000000141500c26` | `SUB` | 4 | v576, v574 | v270 |
| 221 | `0x0000000141500c1c` | `[]` | 4 | v581, v577 | v576 |
| 223 | `0x0000000141500bde` | `MULTIEQUAL` | 2 | v106, v576 (0<-b1/out0/in0, 1<-b4/out1/in1) | v581 |
| 290 | `0x0000000141500bf4` | `*` | 2 | v544, v816 | v818 |
| 294 | `0x0000000141500c1c` | `[]` | 4 | v836, v832 | v831 |
| 296 | `0x0000000141500bde` | `MULTIEQUAL` | 2 | v385, v268 (0<-b1/out0/in0, 1<-b4/out1/in1) | v836 |
| 316 | `0x0000000141500c12` | `copy` | 2 | v906 | v905 |
| 317 | `0x0000000141500c12` | `copy` | 2 | v560 | v907 |
| 318 | `0x0000000141500c1c` | `copy` | 4 | v394 | v908 |
| 319 | `0x0000000141500bdb` | `copy` | 1 | v100 | v909 |
| 320 | `0x0000000141500c09` | `(cast)` | 2 | v910 | v159 |
| 321 | `0x0000000141500c0e` | `(cast)` | 2 | v911 | v207 |
| 322 | `0x0000000141500c21` | `(cast)` | 4 | v912 | v254 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v10 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 4 |
| v12 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v24 | `ram:0x0000000141500c43` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v100 | `register:0x0000000000000028` | 8 bytes | uVar3 | 37 |
| v106 | `register:0x00000000000000b8` | 8 bytes | xVar7 | 40 |
| v107 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v132 | `register:0x0000000000000080` | 2 bytes | DAT_142bec258 | 51 |
| v134 | `register:0x00000000000000b8` | 2 bytes | _temporary / unnamed_ | 217 |
| v156 | `unique:0x0000000000009300` | 8 bytes | _temporary / unnamed_ | 60 |
| v159 | `unique:0x0000000000009500` | 8 bytes | _temporary / unnamed_ | 320 |
| v172 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v201 | `unique:0x0000000000009e00` | 8 bytes | _temporary / unnamed_ | 76 |
| v202 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v204 | `unique:0x0000000000009f00` | 8 bytes | _temporary / unnamed_ | 77 |
| v207 | `unique:0x000000000000a100` | 8 bytes | _temporary / unnamed_ | 321 |
| v211 | `register:0x0000000000000028` | 4 bytes | _temporary / unnamed_ | 175 |
| v212 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v215 | `unique:0x00000000000a3c00` | 16 bytes | _temporary / unnamed_ | 81 |
| v217 | `unique:0x00000000000a3d00` | 16 bytes | axVar8 | 82 |
| v219 | `unique:0x00000000000a3f00` | 16 bytes | _temporary / unnamed_ | 83 |
| v222 | `register:0x0000000000000010` | 8 bytes | _temporary / unnamed_ | 84 |
| v224 | `const:0x0000000000000008` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v225 | `register:0x0000000000000000` | 8 bytes | uVar1 | 85 |
| v227 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v228 | `register:0x0000000000000200` | 1 bytes | _temporary / unnamed_ | 86 |
| v230 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v237 | `ram:0x0000000141500c19` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v239 | `register:0x0000000000000000` | 8 bytes | uVar1 | 91 |
| v247 | `fspec:native_object_2` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v248 | `unique:0x0000000000009e00` | 8 bytes | _temporary / unnamed_ | 95 |
| v249 | `const:0x0000000000000010` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v251 | `unique:0x0000000000009f00` | 8 bytes | _temporary / unnamed_ | 96 |
| v253 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v254 | `unique:0x000000000000a100` | 8 bytes | _temporary / unnamed_ | 322 |
| v259 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v268 | `register:0x0000000000000030` | 4 bytes | param_1 | 102 |
| v270 | `register:0x00000000000000b8` | 4 bytes | _temporary / unnamed_ | 220 |
| v276 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 105 |
| v278 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v292 | `ram:0x0000000141500bde` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v384 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v385 | `register:0x0000000000000008` | 4 bytes | param_1 | _input / undefined_ |
| v386 | `register:0x0000000000000010` | 4 bytes | param_2 | _input / undefined_ |
| v388 | `register:0x0000000000000000` | 8 bytes | uVar1 | 94 |
| v390 | `ram:0x0000000142bec250` | 8 bytes | DAT_142bec250 | 146 |
| v391 | `iop:native_object_3` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v392 | `ram:0x0000000142bec250` | 8 bytes | DAT_142bec250 | 147 |
| v394 | `ram:0x0000000142bec250` | 8 bytes | DAT_142bec250 | 148 |
| v397 | `ram:0x0000000142bec250` | 8 bytes | DAT_142bec250 | 149 |
| v401 | `ram:0x0000000142bec258` | 2 bytes | DAT_142bec258 | 150 |
| v402 | `iop:native_object_3` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v403 | `ram:0x0000000142bec258` | 2 bytes | DAT_142bec258 | 151 |
| v405 | `ram:0x0000000142bec258` | 2 bytes | DAT_142bec258 | 152 |
| v408 | `ram:0x0000000142bec258` | 2 bytes | DAT_142bec258 | 153 |
| v417 | `register:0x0000000000000000` | 8 bytes | uVar1 | 156 |
| v451 | `register:0x0000000000000018` | 8 bytes | iVar2 | 169 |
| v452 | `iop:native_object_3` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v469 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v471 | `register:0x0000000000000028` | 8 bytes | uVar3 | 176 |
| v472 | `iop:native_object_3` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v476 | `register:0x0000000000000028` | 8 bytes | uVar3 | 178 |
| v513 | `register:0x0000000000000038` | 8 bytes | iVar4 | 194 |
| v514 | `iop:native_object_3` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v544 | `register:0x0000000000000080` | 8 bytes | uVar5 | 208 |
| v555 | `register:0x00000000000000b0` | 8 bytes | uVar6 | 212 |
| v556 | `iop:native_object_3` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v560 | `register:0x00000000000000b0` | 8 bytes | uVar6 | 214 |
| v568 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v574 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v576 | `register:0x00000000000000b8` | 8 bytes | xVar7 | 221 |
| v577 | `iop:native_object_3` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v581 | `register:0x00000000000000b8` | 8 bytes | xVar7 | 223 |
| v792 | `ram:0x0000000142bec258` | 2 bytes | DAT_142bec258 | _input / undefined_ |
| v793 | `ram:0x0000000142bec250` | 8 bytes | DAT_142bec250 | _input / undefined_ |
| v816 | `const:0x0000000000000003` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v818 | `unique:0x0000000010000018` | 8 bytes | iVar4 | 290 |
| v820 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v821 | `const:0x0000000000000018` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v823 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v824 | `const:0x0000000000000018` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v825 | `const:0xffffffffffffffff` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v831 | `register:0x0000000000000030` | 4 bytes | param_1 | 294 |
| v832 | `iop:native_object_3` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v836 | `register:0x0000000000000030` | 4 bytes | param_1 | 296 |
| v905 | `unique:0x00000000000a3d08` | 8 bytes | axVar8 | 316 |
| v906 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v907 | `unique:0x00000000000a3d00` | 8 bytes | axVar8 | 317 |
| v908 | `unique:0x0000000010000024` | 8 bytes | iVar2 | 318 |
| v909 | `unique:0x000000001000002c` | 8 bytes | uVar6 | 319 |
| v910 | `unique:0x0000000010000034` | 8 bytes | _temporary / unnamed_ | 61 |
| v911 | `unique:0x000000001000003c` | 8 bytes | _temporary / unnamed_ | 78 |
| v912 | `unique:0x0000000010000044` | 8 bytes | _temporary / unnamed_ | 97 |

#### Native High P-Code listing

```text
bool = %0x00000200:1(0x000141500c12:56) implied (consumed=0xff) (internal=<native-object-address>) (create=0xe4)
bool = %0x00000206:1(0x000141500bb0:4) implied (consumed=0xff) (internal=<native-object-address>) (create=0xa)
bool = %0x00000206:1(0x000141500c26:69) implied (consumed=0xff) (internal=<native-object-address>) (create=0x114)
code() = r0x000141500bde:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x124)
code() = r0x000141500c19:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xed)
code() = r0x000141500c43:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x18)
int = %0x00000030:4(0x000141500bde:128) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x344)
int = RCX:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x181)
int = RDX:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x182)
int2 = %0x000000b8:2(0x000141500bf8:d9) implied (consumed=0xffff) (internal=<native-object-address>) (create=0x86)
int4 * = u0x0000a100(0x000141500c0e:141) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xcf)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x116)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0xc)
int4 = %0x00000028:4(0x000141500c0e:af) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xd3)
int4 = %0x00000030:4(0x000141500c1c:126) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x33f)
int4 = %0x00000030:4(0x000141500c26:66) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x10c)
int4 = %0x000000b8:4(0x000141500c26:dc) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x10e)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe6)
int8 = #0x10 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xf9)
int8 = #0x18 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x335)
int8 = #0x18 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x338)
int8 = #0x3 (consumed=0x1fffffffffffffff) (internal=<native-object-address>) (create=0x330)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xca)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xfd)
int8 = %0x00000038(0x000141500c1c:c2) mapped (consumed=0x1fffffffffffffff) (internal=<native-object-address>) (create=0x201)
int8 = RBX(0x000141500c1c:a9) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1c3)
int8 = RDX(0x000141500c12:54) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xde)
int8 = r0x000142bec250(0x000141500bde:94) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x18a)
int8 = r0x000142bec250(0x000141500c1c:92) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x186)
int8 = r0x000142bec250(0x000141500c43:93) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x188)
int8 = r0x000142bec250(0x000141500c43:95) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x18d)
int8 = r0x000142bec250(i) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x319)
int8 = u0x00009e00(0x000141500c0e:4c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc9)
int8 = u0x00009e00(0x000141500c21:5f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xf8)
int8 = u0x00009f00(0x000141500c21:60) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xfb)
int8 = u0x10000018(0x000141500bf4:122) (consumed=0x1fffffffffffffff) (internal=<native-object-address>) (create=0x332)
int8 = u0x10000024(0x000141500c1c:13e) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x38c)
int8 = u0x10000044(0x000141500c21:61) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x390)
uint2 = R8:2(0x000141500bf8:33) (consumed=0xffff) (internal=<native-object-address>) (create=0x84)
uint2 = r0x000142bec258:2(0x000141500bde:98) tied mapped persistent (consumed=0xffff) (internal=<native-object-address>) (create=0x195)
uint2 = r0x000142bec258:2(0x000141500c1c:96) tied mapped persistent addrforce (consumed=0xffff) (internal=<native-object-address>) (create=0x191)
uint2 = r0x000142bec258:2(0x000141500c43:97) tied mapped persistent addrforce (consumed=0xffff) (internal=<native-object-address>) (create=0x193)
uint2 = r0x000142bec258:2(0x000141500c43:99) tied mapped persistent (consumed=0xffff) (internal=<native-object-address>) (create=0x198)
uint2 = r0x000142bec258:2(i) tied mapped persistent (consumed=0xffff) (internal=<native-object-address>) (create=0x318)
uint8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x334)
uint8 = %0x00000028(0x000141500bd0:25) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x64)
uint8 = %0x00000028(0x000141500bde:b2) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1dc)
uint8 = %0x00000028(0x000141500c1c:b0) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1d7)
uint8 = %0x000000b0(0x000141500bde:d6) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x230)
uint8 = %0x000000b0(0x000141500c1c:d4) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x22b)
uint8 = R8(0x000141500bde:d0) mapped (consumed=0x1fffffffffffffff) (internal=<native-object-address>) (create=0x220)
uint8 = u0x00009300(0x000141500c09:3c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9c)
uint8 = u0x00009f00(0x000141500c0e:4d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xcc)
uint8 = u0x1000002c(0x000141500bdb:13f) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x38d)
uint8 = u0x10000034(0x000141500c09:3d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x38e)
uint8 = u0x1000003c(0x000141500c0e:4e) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x38f)
undefined8 * = u0x0000a100(0x000141500c21:142) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xfe)
undefined8 = #0xffffffffffffffff (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x339)
undefined8 = RAX(0x000141500c12:55) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe1)
undefined8 = RAX(0x000141500c15:5b) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xef)
undefined8 = RAX(0x000141500c19:9c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1a1)
undefined8 = RAX(0x000141500c1c:5e) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x184)
xunknown1 [16] = u0x000a3c00:10(0x000141500c12:51) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd7)
xunknown1 [16] = u0x000a3d00:10(0x000141500c12:52) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd9)
xunknown1 [16] = u0x000a3f00:10(0x000141500c12:53) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xdb)
xunknown1 [16][off=0,sz=8] = u0x000a3d00(0x000141500c12:13d) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x38b)
xunknown1 [16][off=8,sz=8] = u0x000a3d08(0x000141500c12:13c) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x389)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0xe3)
xunknown4 = #0x8:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0xe0)
xunknown8 * = u0x00009500(0x000141500c09:140) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9f)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x180)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d5)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x238)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x23e)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x337)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x38a)
xunknown8 = #0x1 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x103)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xac)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd4)
xunknown8 = %0x000000b8(0x000141500bd5:28) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6a)
xunknown8 = %0x000000b8(0x000141500bde:df) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x245)
xunknown8 = %0x000000b8(0x000141500c1c:dd) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x240)
xunknown8 = fFUN_140001044(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xf7)
xunknown8 = i0x000141500c1c:5e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x187)
xunknown8 = i0x000141500c1c:5e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x192)
xunknown8 = i0x000141500c1c:5e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1c4)
xunknown8 = i0x000141500c1c:5e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1d8)
xunknown8 = i0x000141500c1c:5e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x202)
xunknown8 = i0x000141500c1c:5e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x22c)
xunknown8 = i0x000141500c1c:5e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x241)
xunknown8 = i0x000141500c1c:5e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x340)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

void __cdecl FUN_141500bb0(int param_1,int param_2)

{
  undefined8 uVar1;
  int8 iVar2;
  uint8 uVar3;
  int8 iVar4;
  uint8 uVar5;
  uint8 uVar6;
  undefined8 xVar7;
  undefined1 axVar8 [16];

  if (param_1 != 0) {
    uVar3 = (uint8)param_2;
    xVar7 = 1;
    uVar6 = uVar3;
    do {
      uVar5 = (uint8)DAT_142bec258;
      iVar4 = uVar5 * 3;
      DAT_142bec258 = DAT_142bec258 + (int2)xVar7;
      *(undefined8 *)(DAT_142bec250 + uVar5 * 0x18) = 0;
      *(int4 *)(DAT_142bec250 + 8 + uVar5 * 0x18) = (int4)uVar3;
      axVar8._8_8_ = 0;
      axVar8._0_8_ = uVar6;
      uVar1 = SUB168(ZEXT816(8) * axVar8,0);
      if (SUB168(ZEXT816(8) * axVar8,8) != 0) {
        uVar1 = 0xffffffffffffffff;
      }
      iVar2 = DAT_142bec250;
      uVar1 = FUN_140001044(uVar1);
      *(undefined8 *)(iVar2 + 0x10 + iVar4 * 8) = uVar1;
      param_1 = param_1 - (int4)xVar7;
    } while (param_1 != 0);
  }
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
bool = %0x00000200:1(0x000141500c12:56) implied (consumed=0xff) (internal=<native-object-address>) (create=0xe4)
bool = %0x00000206:1(0x000141500bb0:4) implied (consumed=0xff) (internal=<native-object-address>) (create=0xa)
bool = %0x00000206:1(0x000141500c26:69) implied (consumed=0xff) (internal=<native-object-address>) (create=0x114)
code() = r0x000141500bde:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x124)
code() = r0x000141500c19:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xed)
code() = r0x000141500c43:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x18)
int = %0x00000030:4(0x000141500bde:128) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x344)
int = RCX:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x181)
int = RDX:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x182)
int2 = %0x000000b8:2(0x000141500bf8:d9) implied (consumed=0xffff) (internal=<native-object-address>) (create=0x86)
int4 * = u0x0000a100(0x000141500c0e:141) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xcf)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x116)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0xc)
int4 = %0x00000028:4(0x000141500c0e:af) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xd3)
int4 = %0x00000030:4(0x000141500c1c:126) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x33f)
int4 = %0x00000030:4(0x000141500c26:66) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x10c)
int4 = %0x000000b8:4(0x000141500c26:dc) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x10e)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe6)
int8 = #0x10 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xf9)
int8 = #0x18 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x335)
int8 = #0x18 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x338)
int8 = #0x3 (consumed=0x1fffffffffffffff) (internal=<native-object-address>) (create=0x330)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xca)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xfd)
int8 = %0x00000038(0x000141500c1c:c2) mapped (consumed=0x1fffffffffffffff) (internal=<native-object-address>) (create=0x201)
int8 = RBX(0x000141500c1c:a9) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1c3)
int8 = RDX(0x000141500c12:54) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xde)
int8 = r0x000142bec250(0x000141500bde:94) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x18a)
int8 = r0x000142bec250(0x000141500c1c:92) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x186)
int8 = r0x000142bec250(0x000141500c43:93) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x188)
int8 = r0x000142bec250(0x000141500c43:95) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x18d)
int8 = r0x000142bec250(i) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x319)
int8 = u0x00009e00(0x000141500c0e:4c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc9)
int8 = u0x00009e00(0x000141500c21:5f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xf8)
int8 = u0x00009f00(0x000141500c21:60) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xfb)
int8 = u0x10000018(0x000141500bf4:122) (consumed=0x1fffffffffffffff) (internal=<native-object-address>) (create=0x332)
int8 = u0x10000024(0x000141500c1c:13e) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x38c)
int8 = u0x10000044(0x000141500c21:61) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x390)
uint2 = R8:2(0x000141500bf8:33) (consumed=0xffff) (internal=<native-object-address>) (create=0x84)
uint2 = r0x000142bec258:2(0x000141500bde:98) tied mapped persistent (consumed=0xffff) (internal=<native-object-address>) (create=0x195)
uint2 = r0x000142bec258:2(0x000141500c1c:96) tied mapped persistent addrforce (consumed=0xffff) (internal=<native-object-address>) (create=0x191)
uint2 = r0x000142bec258:2(0x000141500c43:97) tied mapped persistent addrforce (consumed=0xffff) (internal=<native-object-address>) (create=0x193)
uint2 = r0x000142bec258:2(0x000141500c43:99) tied mapped persistent (consumed=0xffff) (internal=<native-object-address>) (create=0x198)
uint2 = r0x000142bec258:2(i) tied mapped persistent (consumed=0xffff) (internal=<native-object-address>) (create=0x318)
uint8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x334)
uint8 = %0x00000028(0x000141500bd0:25) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x64)
uint8 = %0x00000028(0x000141500bde:b2) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1dc)
uint8 = %0x00000028(0x000141500c1c:b0) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1d7)
uint8 = %0x000000b0(0x000141500bde:d6) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x230)
uint8 = %0x000000b0(0x000141500c1c:d4) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x22b)
uint8 = R8(0x000141500bde:d0) mapped (consumed=0x1fffffffffffffff) (internal=<native-object-address>) (create=0x220)
uint8 = u0x00009300(0x000141500c09:3c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9c)
uint8 = u0x00009f00(0x000141500c0e:4d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xcc)
uint8 = u0x1000002c(0x000141500bdb:13f) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x38d)
uint8 = u0x10000034(0x000141500c09:3d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x38e)
uint8 = u0x1000003c(0x000141500c0e:4e) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x38f)
undefined8 * = u0x0000a100(0x000141500c21:142) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xfe)
undefined8 = #0xffffffffffffffff (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x339)
undefined8 = RAX(0x000141500c12:55) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe1)
undefined8 = RAX(0x000141500c15:5b) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xef)
undefined8 = RAX(0x000141500c19:9c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1a1)
undefined8 = RAX(0x000141500c1c:5e) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x184)
xunknown1 [16] = u0x000a3c00:10(0x000141500c12:51) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd7)
xunknown1 [16] = u0x000a3d00:10(0x000141500c12:52) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd9)
xunknown1 [16] = u0x000a3f00:10(0x000141500c12:53) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xdb)
xunknown1 [16][off=0,sz=8] = u0x000a3d00(0x000141500c12:13d) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x38b)
xunknown1 [16][off=8,sz=8] = u0x000a3d08(0x000141500c12:13c) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x389)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0xe3)
xunknown4 = #0x8:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0xe0)
xunknown8 * = u0x00009500(0x000141500c09:140) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9f)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x180)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d5)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x238)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x23e)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x337)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x38a)
xunknown8 = #0x1 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x103)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xac)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd4)
xunknown8 = %0x000000b8(0x000141500bd5:28) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6a)
xunknown8 = %0x000000b8(0x000141500bde:df) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x245)
xunknown8 = %0x000000b8(0x000141500c1c:dd) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x240)
xunknown8 = fFUN_140001044(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xf7)
xunknown8 = i0x000141500c1c:5e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x187)
xunknown8 = i0x000141500c1c:5e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x192)
xunknown8 = i0x000141500c1c:5e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1c4)
xunknown8 = i0x000141500c1c:5e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1d8)
xunknown8 = i0x000141500c1c:5e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x202)
xunknown8 = i0x000141500c1c:5e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x22c)
xunknown8 = i0x000141500c1c:5e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x241)
xunknown8 = i0x000141500c1c:5e(free) (consumed=0x0) (internal=<native-object-address>) (create=0x340)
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
| `0x0000000141500bb0` | 2 bytes | 4 | 103, 105, 107 |
| `0x0000000141500bb2` | 6 bytes | 9 | 99 |
| `0x0000000141500bd0` | 3 bytes | 37 | 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128 |
| `0x0000000141500bd5` | 6 bytes | 40 | 132, 133, 134, 135, 136, 137 |
| `0x0000000141500bdb` | 3 bytes | 319 | 141, 142, 143, 144, 145, 146 |
| `0x0000000141500bde` | 8 bytes | 148, 152, 178, 208, 214, 223, 296 | 157, 158, 159, 160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170 |
| `0x0000000141500bf4` | 4 bytes | 290 | 174, 175, 176, 177, 178, 179, 180, 181, 182, 183 |
| `0x0000000141500bf8` | 4 bytes | 51, 217 | 187, 188, 189, 190, 191, 192, 193, 194, 195, 196, 197, 198, 199, 200, 201, 202, 203, 204 |
| `0x0000000141500c09` | 5 bytes | 60, 61, 66, 320 | 208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223, 224, 225, 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237 |
| `0x0000000141500c0e` | 4 bytes | 76, 77, 78, 80, 175, 321 | 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255, 256, 257, 258, 259, 260, 261, 262, 263, 264, 265, 266, 267, 268, 269, 270, 271, 272, 273, 274, 275, 276, 277, 278, 279, 280, 281, 282 |
| `0x0000000141500c12` | 3 bytes | 81, 82, 83, 84, 85, 86, 316, 317 | 286, 287, 288, 289, 290, 291, 292, 293, 294, 295, 299, 300, 301, 302, 303, 304, 305, 306, 307, 308, 312, 313, 314, 315, 316, 317, 318, 319, 320, 321, 322, 323, 324, 325, 326, 327, 328, 329, 330, 331, 332, 333, 334, 335, 336, 337, 345, 349, 353, 357, 359, 361, 363, 367, 369 |
| `0x0000000141500c15` | 4 bytes | 90, 91 | 341, 376, 377, 378, 379, 380, 381 |
| `0x0000000141500c19` | 3 bytes | 156 | _none_ |
| `0x0000000141500c1c` | 5 bytes | 94, 146, 150, 169, 176, 194, 212, 221, 294, 318 | 388, 389, 390, 391, 392, 393, 397, 398, 399, 400, 401, 402, 403, 404, 405, 406, 407, 408 |
| `0x0000000141500c21` | 5 bytes | 95, 96, 97, 99, 322 | 412, 413, 414, 415, 416, 417, 418, 419, 420, 421, 422, 423, 424, 425, 426, 427, 428, 429, 430, 431, 432, 433, 434, 435, 436, 437, 438, 439, 440, 441, 442, 443, 444, 445 |
| `0x0000000141500c26` | 3 bytes | 102, 105, 220 | 449, 450, 451, 452, 453, 454, 455, 456, 457, 458, 459, 460, 461, 462, 463, 464, 465, 466, 476, 478, 480 |
| `0x0000000141500c29` | 2 bytes | 111 | 472 |
| `0x0000000141500c43` | 1 bytes | 144, 147, 149, 151, 153 | 489, 490 |

#### Debug instruction-to-C anchors

These debugger-oriented mappings associate each instruction with one source-line anchor; they are separate from the exact native Clang/P-Code provenance above.

| Machine address | Instruction length | C markup anchor | Mapping kind |
| --- | ---: | ---: | --- |
| `0x0000000141500bb0` | 2 bytes | 412 | coverage |
| `0x0000000141500bb2` | 6 bytes | 412 | coverage |
| `0x0000000141500bb8` | 5 bytes | 412 | data flow |
| `0x0000000141500bbd` | 5 bytes | 115 | data flow |
| `0x0000000141500bc2` | 5 bytes | 449 | data flow |
| `0x0000000141500bc7` | 1 bytes | 412 | data flow |
| `0x0000000141500bc8` | 2 bytes | 299 | data flow |
| `0x0000000141500bca` | 2 bytes | 132 | data flow |
| `0x0000000141500bcc` | 4 bytes | 132 | coverage |
| `0x0000000141500bd0` | 3 bytes | 115 | semantic |
| `0x0000000141500bd3` | 2 bytes | 449 | data flow |
| `0x0000000141500bd5` | 6 bytes | 132 | semantic |
| `0x0000000141500bdb` | 3 bytes | 141 | semantic |
| `0x0000000141500bde` | 8 bytes | 157 | semantic |
| `0x0000000141500be6` | 7 bytes | 208 | data flow |
| `0x0000000141500bed` | 7 bytes | 208 | coverage |
| `0x0000000141500bf4` | 4 bytes | 174 | semantic |
| `0x0000000141500bf8` | 4 bytes | 187 | semantic |
| `0x0000000141500bfc` | 5 bytes | 312 | data flow |
| `0x0000000141500c01` | 8 bytes | 208 | data flow |
| `0x0000000141500c09` | 5 bytes | 208 | semantic |
| `0x0000000141500c0e` | 4 bytes | 241 | semantic |
| `0x0000000141500c12` | 3 bytes | 286 | semantic |
| `0x0000000141500c15` | 4 bytes | 376 | semantic |
| `0x0000000141500c19` | 3 bytes | 397 | data flow |
| `0x0000000141500c1c` | 5 bytes | 388 | semantic |
| `0x0000000141500c21` | 5 bytes | 412 | semantic |
| `0x0000000141500c26` | 3 bytes | 449 | semantic |
| `0x0000000141500c29` | 2 bytes | 449 | data flow |
| `0x0000000141500c2b` | 5 bytes | 412 | data flow |
| `0x0000000141500c30` | 5 bytes | 241 | data flow |
| `0x0000000141500c35` | 5 bytes | 449 | data flow |
| `0x0000000141500c3a` | 4 bytes | 449 | coverage |
| `0x0000000141500c3e` | 2 bytes | 449 | data flow |
| `0x0000000141500c40` | 2 bytes | 299 | data flow |
| `0x0000000141500c42` | 1 bytes | 412 | data flow |
| `0x0000000141500c43` | 1 bytes | 489 | semantic |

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
| 11 | 3 | _none_ | funcname | FUN_141500bb0 | yes | _none_ |  | _none_ |  | _none_ |
| 12 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 13 | 3 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 14 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 15 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 16 | 15 | _none_ | type | int | yes | _none_ |  | _none_ |  | _none_ |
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
| 34 | 33 | _none_ | type | undefined8 | yes | _none_ |  | _none_ |  | _none_ |
| 35 | 33 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 36 | 33 | _none_ | variable | uVar1 | yes | _none_ |  | _none_ |  | _none_ |
| 37 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 38 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 39 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 40 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 41 | 40 | _none_ | type | int8 | yes | _none_ |  | _none_ |  | _none_ |
| 42 | 40 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 43 | 40 | _none_ | variable | iVar2 | yes | _none_ |  | _none_ |  | _none_ |
| 44 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 45 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 46 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 47 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 48 | 47 | _none_ | type | uint8 | yes | _none_ |  | _none_ |  | _none_ |
| 49 | 47 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 50 | 47 | _none_ | variable | uVar3 | yes | _none_ |  | _none_ |  | _none_ |
| 51 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 52 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 53 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 54 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 55 | 54 | _none_ | type | int8 | yes | _none_ |  | _none_ |  | _none_ |
| 56 | 54 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 57 | 54 | _none_ | variable | iVar4 | yes | _none_ |  | _none_ |  | _none_ |
| 58 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 59 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 60 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 61 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 62 | 61 | _none_ | type | uint8 | yes | _none_ |  | _none_ |  | _none_ |
| 63 | 61 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 64 | 61 | _none_ | variable | uVar5 | yes | _none_ |  | _none_ |  | _none_ |
| 65 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 66 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 67 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 68 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 69 | 68 | _none_ | type | uint8 | yes | _none_ |  | _none_ |  | _none_ |
| 70 | 68 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 71 | 68 | _none_ | variable | uVar6 | yes | _none_ |  | _none_ |  | _none_ |
| 72 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 73 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 74 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 75 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 76 | 75 | _none_ | type | undefined8 | yes | _none_ |  | _none_ |  | _none_ |
| 77 | 75 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 78 | 75 | _none_ | variable | xVar7 | yes | _none_ |  | _none_ |  | _none_ |
| 79 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 80 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 81 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 82 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 83 | 82 | _none_ | type | undefined1 | yes | _none_ |  | _none_ |  | _none_ |
| 84 | 82 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 85 | 82 | _none_ | variable | axVar8 | yes | _none_ |  | _none_ |  | _none_ |
| 86 | 82 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 87 | 82 | _none_ | syntax | [ | yes | _none_ |  | _none_ |  | _none_ |
| 88 | 82 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 89 | 82 | _none_ | syntax | 16 | yes | _none_ |  | _none_ |  | _none_ |
| 90 | 82 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 91 | 82 | _none_ | syntax | ] | yes | _none_ |  | _none_ |  | _none_ |
| 92 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 93 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 94 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 95 | 0 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 96 | 95 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 97 | 96 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 98 | 96 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 99 | 96 | _none_ | op | if | yes | 9 | 9 | _none_ |  | `0x0000000141500bb2` |
| 100 | 96 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 101 | 96 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 102 | 96 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 103 | 96 | _none_ | variable | param_1 | yes | 4 | 4 | 385 |  | `0x0000000141500bb0` |
| 104 | 96 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 105 | 96 | _none_ | op | != | yes | 4 | 4 | _none_ |  | `0x0000000141500bb0` |
| 106 | 96 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 107 | 96 | _none_ | variable | 0 | yes | 4 | 4 | 12 |  | `0x0000000141500bb0` |
| 108 | 96 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 109 | 96 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 110 | 96 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 111 | 96 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 112 | 96 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 113 | 112 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 114 | 113 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 115 | 113 | 115 | statement |  | no | 37 | 37 | _none_ |  | `0x0000000141500bd0` |
| 116 | 115 | 115 | variable | uVar3 | yes | 37 | 37 | 100 |  | `0x0000000141500bd0` |
| 117 | 115 | 115 | syntax |  | yes | _none_ | 37 | _none_ |  | `0x0000000141500bd0` |
| 118 | 115 | 115 | op | = | yes | 37 | 37 | _none_ |  | `0x0000000141500bd0` |
| 119 | 115 | 115 | syntax |  | yes | _none_ | 37 | _none_ |  | `0x0000000141500bd0` |
| 120 | 115 | 115 | syntax | ( | yes | _none_ | 37 | _none_ |  | `0x0000000141500bd0` |
| 121 | 115 | 115 | syntax |  | yes | _none_ | 37 | _none_ |  | `0x0000000141500bd0` |
| 122 | 115 | 115 | type | uint8 | yes | _none_ | 37 | _none_ |  | `0x0000000141500bd0` |
| 123 | 115 | 115 | syntax |  | yes | _none_ | 37 | _none_ |  | `0x0000000141500bd0` |
| 124 | 115 | 115 | syntax |  | yes | _none_ | 37 | _none_ |  | `0x0000000141500bd0` |
| 125 | 115 | 115 | syntax |  | yes | _none_ | 37 | _none_ |  | `0x0000000141500bd0` |
| 126 | 115 | 115 | syntax | ) | yes | _none_ | 37 | _none_ |  | `0x0000000141500bd0` |
| 127 | 115 | 115 | syntax |  | yes | _none_ | 37 | _none_ |  | `0x0000000141500bd0` |
| 128 | 115 | 115 | variable | param_2 | yes | 37 | 37 | 386 |  | `0x0000000141500bd0` |
| 129 | 113 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 130 | 113 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 131 | 113 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 132 | 113 | 132 | statement |  | no | 40 | 40 | _none_ |  | `0x0000000141500bd5` |
| 133 | 132 | 132 | variable | xVar7 | yes | 40 | 40 | 106 |  | `0x0000000141500bd5` |
| 134 | 132 | 132 | syntax |  | yes | _none_ | 40 | _none_ |  | `0x0000000141500bd5` |
| 135 | 132 | 132 | op | = | yes | 40 | 40 | _none_ |  | `0x0000000141500bd5` |
| 136 | 132 | 132 | syntax |  | yes | _none_ | 40 | _none_ |  | `0x0000000141500bd5` |
| 137 | 132 | 132 | variable | 1 | yes | 40 | 40 | 107 |  | `0x0000000141500bd5` |
| 138 | 113 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 139 | 113 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 140 | 113 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 141 | 113 | 141 | statement |  | no | 319 | 319 | _none_ |  | `0x0000000141500bdb` |
| 142 | 141 | 141 | variable | uVar6 | yes | 319 | 319 | 909 |  | `0x0000000141500bdb` |
| 143 | 141 | 141 | syntax |  | yes | _none_ | 319 | _none_ |  | `0x0000000141500bdb` |
| 144 | 141 | 141 | op | = | yes | 319 | 319 | _none_ |  | `0x0000000141500bdb` |
| 145 | 141 | 141 | syntax |  | yes | _none_ | 319 | _none_ |  | `0x0000000141500bdb` |
| 146 | 141 | 141 | variable | uVar3 | yes | 319 | 319 | 100 |  | `0x0000000141500bdb` |
| 147 | 113 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 148 | 113 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 149 | 112 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 150 | 149 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 151 | 149 | _none_ | syntax | do | yes | _none_ |  | _none_ |  | _none_ |
| 152 | 149 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 153 | 149 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 154 | 149 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 155 | 154 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 156 | 155 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 157 | 155 | 157 | statement |  | no | 208 | 208 | _none_ |  | `0x0000000141500bde` |
| 158 | 157 | 157 | variable | uVar5 | yes | 208 | 208 | 544 |  | `0x0000000141500bde` |
| 159 | 157 | 157 | syntax |  | yes | _none_ | 208 | _none_ |  | `0x0000000141500bde` |
| 160 | 157 | 157 | op | = | yes | 208 | 208 | _none_ |  | `0x0000000141500bde` |
| 161 | 157 | 157 | syntax |  | yes | _none_ | 208 | _none_ |  | `0x0000000141500bde` |
| 162 | 157 | 157 | syntax | ( | yes | _none_ | 208 | _none_ |  | `0x0000000141500bde` |
| 163 | 157 | 157 | syntax |  | yes | _none_ | 208 | _none_ |  | `0x0000000141500bde` |
| 164 | 157 | 157 | type | uint8 | yes | _none_ | 208 | _none_ |  | `0x0000000141500bde` |
| 165 | 157 | 157 | syntax |  | yes | _none_ | 208 | _none_ |  | `0x0000000141500bde` |
| 166 | 157 | 157 | syntax |  | yes | _none_ | 208 | _none_ |  | `0x0000000141500bde` |
| 167 | 157 | 157 | syntax |  | yes | _none_ | 208 | _none_ |  | `0x0000000141500bde` |
| 168 | 157 | 157 | syntax | ) | yes | _none_ | 208 | _none_ |  | `0x0000000141500bde` |
| 169 | 157 | 157 | syntax |  | yes | _none_ | 208 | _none_ |  | `0x0000000141500bde` |
| 170 | 157 | 157 | variable | DAT_142bec258 | yes | 208 | 208 | 405 |  | `0x0000000141500bde` |
| 171 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 172 | 155 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 173 | 155 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 174 | 155 | 174 | statement |  | no | 290 | 290 | _none_ |  | `0x0000000141500bf4` |
| 175 | 174 | 174 | variable | iVar4 | yes | 290 | 290 | 818 |  | `0x0000000141500bf4` |
| 176 | 174 | 174 | syntax |  | yes | _none_ | 290 | _none_ |  | `0x0000000141500bf4` |
| 177 | 174 | 174 | op | = | yes | 290 | 290 | _none_ |  | `0x0000000141500bf4` |
| 178 | 174 | 174 | syntax |  | yes | _none_ | 290 | _none_ |  | `0x0000000141500bf4` |
| 179 | 174 | 174 | variable | uVar5 | yes | 290 | 290 | 544 |  | `0x0000000141500bf4` |
| 180 | 174 | 174 | syntax |  | yes | _none_ | 290 | _none_ |  | `0x0000000141500bf4` |
| 181 | 174 | 174 | op | * | yes | 290 | 290 | _none_ |  | `0x0000000141500bf4` |
| 182 | 174 | 174 | syntax |  | yes | _none_ | 290 | _none_ |  | `0x0000000141500bf4` |
| 183 | 174 | 174 | variable | 3 | yes | 290 | 290 | 816 |  | `0x0000000141500bf4` |
| 184 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 185 | 155 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 186 | 155 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 187 | 155 | 187 | statement |  | no | 51 | 51, 217 | _none_ |  | `0x0000000141500bf8` |
| 188 | 187 | 187 | variable | DAT_142bec258 | yes | 51 | 51, 217 | 132 |  | `0x0000000141500bf8` |
| 189 | 187 | 187 | syntax |  | yes | _none_ | 51, 217 | _none_ |  | `0x0000000141500bf8` |
| 190 | 187 | 187 | op | = | yes | 51 | 51, 217 | _none_ |  | `0x0000000141500bf8` |
| 191 | 187 | 187 | syntax |  | yes | _none_ | 51, 217 | _none_ |  | `0x0000000141500bf8` |
| 192 | 187 | 187 | variable | DAT_142bec258 | yes | 51 | 51, 217 | 405 |  | `0x0000000141500bf8` |
| 193 | 187 | 187 | syntax |  | yes | _none_ | 51, 217 | _none_ |  | `0x0000000141500bf8` |
| 194 | 187 | 187 | op | + | yes | 51 | 51, 217 | _none_ |  | `0x0000000141500bf8` |
| 195 | 187 | 187 | syntax |  | yes | _none_ | 51, 217 | _none_ |  | `0x0000000141500bf8` |
| 196 | 187 | 187 | syntax | ( | yes | _none_ | 51, 217 | _none_ |  | `0x0000000141500bf8` |
| 197 | 187 | 187 | syntax |  | yes | _none_ | 51, 217 | _none_ |  | `0x0000000141500bf8` |
| 198 | 187 | 187 | type | int2 | yes | _none_ | 51, 217 | _none_ |  | `0x0000000141500bf8` |
| 199 | 187 | 187 | syntax |  | yes | _none_ | 51, 217 | _none_ |  | `0x0000000141500bf8` |
| 200 | 187 | 187 | syntax |  | yes | _none_ | 51, 217 | _none_ |  | `0x0000000141500bf8` |
| 201 | 187 | 187 | syntax |  | yes | _none_ | 51, 217 | _none_ |  | `0x0000000141500bf8` |
| 202 | 187 | 187 | syntax | ) | yes | _none_ | 51, 217 | _none_ |  | `0x0000000141500bf8` |
| 203 | 187 | 187 | syntax |  | yes | _none_ | 51, 217 | _none_ |  | `0x0000000141500bf8` |
| 204 | 187 | 187 | variable | xVar7 | yes | 217 | 51, 217 | 581 |  | `0x0000000141500bf8` |
| 205 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 206 | 155 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 207 | 155 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 208 | 155 | 208 | statement |  | no | 66 | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 209 | 208 | 208 | op | * | yes | 66 | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 210 | 208 | 208 | syntax |  | yes | _none_ | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 211 | 208 | 208 | syntax | ( | yes | _none_ | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 212 | 208 | 208 | syntax |  | yes | _none_ | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 213 | 208 | 208 | type | undefined8 | yes | _none_ | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 214 | 208 | 208 | syntax |  | yes | _none_ | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 215 | 208 | 208 | op | * | yes | _none_ | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 216 | 208 | 208 | syntax |  | yes | _none_ | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 217 | 208 | 208 | syntax |  | yes | _none_ | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 218 | 208 | 208 | syntax |  | yes | _none_ | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 219 | 208 | 208 | syntax | ) | yes | _none_ | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 220 | 208 | 208 | syntax |  | yes | _none_ | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 221 | 208 | 208 | syntax | ( | yes | _none_ | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 222 | 208 | 208 | syntax |  | yes | _none_ | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 223 | 208 | 208 | variable | DAT_142bec250 | yes | 61 | 60, 61, 66 | 394 |  | `0x0000000141500c09` |
| 224 | 208 | 208 | syntax |  | yes | _none_ | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 225 | 208 | 208 | op | + | yes | 61 | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 226 | 208 | 208 | syntax |  | yes | _none_ | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 227 | 208 | 208 | variable | uVar5 | yes | 60 | 60, 61, 66 | 544 |  | `0x0000000141500c09` |
| 228 | 208 | 208 | syntax |  | yes | _none_ | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 229 | 208 | 208 | op | * | yes | 60 | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 230 | 208 | 208 | syntax |  | yes | _none_ | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 231 | 208 | 208 | variable | 0x18 | yes | 60 | 60, 61, 66 | 821 |  | `0x0000000141500c09` |
| 232 | 208 | 208 | syntax |  | yes | _none_ | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 233 | 208 | 208 | syntax | ) | yes | _none_ | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 234 | 208 | 208 | syntax |  | yes | _none_ | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 235 | 208 | 208 | op | = | yes | 66 | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 236 | 208 | 208 | syntax |  | yes | _none_ | 60, 61, 66 | _none_ |  | `0x0000000141500c09` |
| 237 | 208 | 208 | variable | 0 | yes | 66 | 60, 61, 66 | 823 |  | `0x0000000141500c09` |
| 238 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 239 | 155 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 240 | 155 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 241 | 155 | 241 | statement |  | no | 80 | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 242 | 241 | 241 | op | * | yes | 80 | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 243 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 244 | 241 | 241 | syntax | ( | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 245 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 246 | 241 | 241 | type | int4 | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 247 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 248 | 241 | 241 | op | * | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 249 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 250 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 251 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 252 | 241 | 241 | syntax | ) | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 253 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 254 | 241 | 241 | syntax | ( | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 255 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 256 | 241 | 241 | variable | DAT_142bec250 | yes | 76 | 76, 77, 78, 80, 175 | 394 |  | `0x0000000141500c0e` |
| 257 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 258 | 241 | 241 | op | + | yes | 76 | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 259 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 260 | 241 | 241 | variable | 8 | yes | 76 | 76, 77, 78, 80, 175 | 202 |  | `0x0000000141500c0e` |
| 261 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 262 | 241 | 241 | op | + | yes | 78 | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 263 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 264 | 241 | 241 | variable | uVar5 | yes | 77 | 76, 77, 78, 80, 175 | 544 |  | `0x0000000141500c0e` |
| 265 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 266 | 241 | 241 | op | * | yes | 77 | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 267 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 268 | 241 | 241 | variable | 0x18 | yes | 77 | 76, 77, 78, 80, 175 | 824 |  | `0x0000000141500c0e` |
| 269 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 270 | 241 | 241 | syntax | ) | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 271 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 272 | 241 | 241 | op | = | yes | 80 | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 273 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 274 | 241 | 241 | syntax | ( | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 275 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 276 | 241 | 241 | type | int4 | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 277 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 278 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 279 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 280 | 241 | 241 | syntax | ) | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 281 | 241 | 241 | syntax |  | yes | _none_ | 76, 77, 78, 80, 175 | _none_ |  | `0x0000000141500c0e` |
| 282 | 241 | 241 | variable | uVar3 | yes | 175 | 76, 77, 78, 80, 175 | 476 |  | `0x0000000141500c0e` |
| 283 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 284 | 155 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 285 | 155 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 286 | 155 | 286 | statement |  | no | 316 | 316 | _none_ |  | `0x0000000141500c12` |
| 287 | 286 | 286 | variable | axVar8 | yes | 316 | 316 | 905 |  | `0x0000000141500c12` |
| 288 | 286 | 286 | syntax |  | yes | _none_ | 316 | _none_ |  | `0x0000000141500c12` |
| 289 | 286 | 286 | op | . | yes | 316 | 316 | _none_ |  | `0x0000000141500c12` |
| 290 | 286 | 286 | syntax |  | yes | _none_ | 316 | _none_ |  | `0x0000000141500c12` |
| 291 | 286 | 286 | syntax | _8_8_ | yes | _none_ | 316 | _none_ |  | `0x0000000141500c12` |
| 292 | 286 | 286 | syntax |  | yes | _none_ | 316 | _none_ |  | `0x0000000141500c12` |
| 293 | 286 | 286 | op | = | yes | 316 | 316 | _none_ |  | `0x0000000141500c12` |
| 294 | 286 | 286 | syntax |  | yes | _none_ | 316 | _none_ |  | `0x0000000141500c12` |
| 295 | 286 | 286 | variable | 0 | yes | 316 | 316 | 906 |  | `0x0000000141500c12` |
| 296 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 297 | 155 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 298 | 155 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 299 | 155 | 299 | statement |  | no | 317 | 317 | _none_ |  | `0x0000000141500c12` |
| 300 | 299 | 299 | variable | axVar8 | yes | 317 | 317 | 907 |  | `0x0000000141500c12` |
| 301 | 299 | 299 | syntax |  | yes | _none_ | 317 | _none_ |  | `0x0000000141500c12` |
| 302 | 299 | 299 | op | . | yes | 317 | 317 | _none_ |  | `0x0000000141500c12` |
| 303 | 299 | 299 | syntax |  | yes | _none_ | 317 | _none_ |  | `0x0000000141500c12` |
| 304 | 299 | 299 | syntax | _0_8_ | yes | _none_ | 317 | _none_ |  | `0x0000000141500c12` |
| 305 | 299 | 299 | syntax |  | yes | _none_ | 317 | _none_ |  | `0x0000000141500c12` |
| 306 | 299 | 299 | op | = | yes | 317 | 317 | _none_ |  | `0x0000000141500c12` |
| 307 | 299 | 299 | syntax |  | yes | _none_ | 317 | _none_ |  | `0x0000000141500c12` |
| 308 | 299 | 299 | variable | uVar6 | yes | 317 | 317 | 560 |  | `0x0000000141500c12` |
| 309 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 310 | 155 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 311 | 155 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 312 | 155 | 312 | statement |  | no | 85 | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 313 | 312 | 312 | variable | uVar1 | yes | 85 | 81, 83, 85 | 225 |  | `0x0000000141500c12` |
| 314 | 312 | 312 | syntax |  | yes | _none_ | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 315 | 312 | 312 | op | = | yes | 85 | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 316 | 312 | 312 | syntax |  | yes | _none_ | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 317 | 312 | 312 | op | SUB168 | yes | 85 | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 318 | 312 | 312 | syntax |  | yes | _none_ | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 319 | 312 | 312 | syntax | ( | yes | _none_ | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 320 | 312 | 312 | syntax |  | yes | _none_ | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 321 | 312 | 312 | op | ZEXT816 | yes | 81 | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 322 | 312 | 312 | syntax |  | yes | _none_ | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 323 | 312 | 312 | syntax | ( | yes | _none_ | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 324 | 312 | 312 | syntax |  | yes | _none_ | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 325 | 312 | 312 | variable | 8 | yes | 81 | 81, 83, 85 | 820 |  | `0x0000000141500c12` |
| 326 | 312 | 312 | syntax |  | yes | _none_ | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 327 | 312 | 312 | syntax | ) | yes | _none_ | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 328 | 312 | 312 | syntax |  | yes | _none_ | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 329 | 312 | 312 | op | * | yes | 83 | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 330 | 312 | 312 | syntax |  | yes | _none_ | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 331 | 312 | 312 | variable | axVar8 | yes | 83 | 81, 83, 85 | 217 |  | `0x0000000141500c12` |
| 332 | 312 | 312 | syntax |  | yes | _none_ | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 333 | 312 | 312 | op | , | yes | 85 | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 334 | 312 | 312 | syntax |  | yes | _none_ | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 335 | 312 | 312 | variable | 0 | yes | 85 | 81, 83, 85 | 227 |  | `0x0000000141500c12` |
| 336 | 312 | 312 | syntax |  | yes | _none_ | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 337 | 312 | 312 | syntax | ) | yes | _none_ | 81, 83, 85 | _none_ |  | `0x0000000141500c12` |
| 338 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 339 | 155 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 340 | 155 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 341 | 155 | _none_ | op | if | yes | 90 | 90 | _none_ |  | `0x0000000141500c15` |
| 342 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 343 | 155 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 344 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 345 | 155 | _none_ | op | SUB168 | yes | 84 | 84 | _none_ |  | `0x0000000141500c12` |
| 346 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 347 | 155 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 348 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 349 | 155 | _none_ | op | ZEXT816 | yes | 81 | 81 | _none_ |  | `0x0000000141500c12` |
| 350 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 351 | 155 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 352 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 353 | 155 | _none_ | variable | 8 | yes | 81 | 81 | 820 |  | `0x0000000141500c12` |
| 354 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 355 | 155 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 356 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 357 | 155 | _none_ | op | * | yes | 83 | 83 | _none_ |  | `0x0000000141500c12` |
| 358 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 359 | 155 | _none_ | variable | axVar8 | yes | 83 | 83 | 217 |  | `0x0000000141500c12` |
| 360 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 361 | 155 | _none_ | op | , | yes | 84 | 84 | _none_ |  | `0x0000000141500c12` |
| 362 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 363 | 155 | _none_ | variable | 8 | yes | 84 | 84 | 224 |  | `0x0000000141500c12` |
| 364 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 365 | 155 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 366 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 367 | 155 | _none_ | op | != | yes | 86 | 86 | _none_ |  | `0x0000000141500c12` |
| 368 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 369 | 155 | _none_ | variable | 0 | yes | 86 | 86 | 230 |  | `0x0000000141500c12` |
| 370 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 371 | 155 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 372 | 155 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 373 | 155 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 374 | 155 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 375 | 374 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 376 | 374 | 376 | statement |  | no | 91 | 91 | _none_ |  | `0x0000000141500c15` |
| 377 | 376 | 376 | variable | uVar1 | yes | 91 | 91 | 239 |  | `0x0000000141500c15` |
| 378 | 376 | 376 | syntax |  | yes | _none_ | 91 | _none_ |  | `0x0000000141500c15` |
| 379 | 376 | 376 | op | = | yes | 91 | 91 | _none_ |  | `0x0000000141500c15` |
| 380 | 376 | 376 | syntax |  | yes | _none_ | 91 | _none_ |  | `0x0000000141500c15` |
| 381 | 376 | 376 | variable | 0xffffffffffffffff | yes | 91 | 91 | 825 |  | `0x0000000141500c15` |
| 382 | 374 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 383 | 374 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 384 | 155 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 385 | 155 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 386 | 154 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 387 | 386 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 388 | 386 | 388 | statement |  | no | 318 | 318 | _none_ |  | `0x0000000141500c1c` |
| 389 | 388 | 388 | variable | iVar2 | yes | 318 | 318 | 908 |  | `0x0000000141500c1c` |
| 390 | 388 | 388 | syntax |  | yes | _none_ | 318 | _none_ |  | `0x0000000141500c1c` |
| 391 | 388 | 388 | op | = | yes | 318 | 318 | _none_ |  | `0x0000000141500c1c` |
| 392 | 388 | 388 | syntax |  | yes | _none_ | 318 | _none_ |  | `0x0000000141500c1c` |
| 393 | 388 | 388 | variable | DAT_142bec250 | yes | 318 | 318 | 394 |  | `0x0000000141500c1c` |
| 394 | 386 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 395 | 386 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 396 | 386 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 397 | 386 | 397 | statement |  | no | 94 | 94 | _none_ |  | `0x0000000141500c1c` |
| 398 | 397 | 397 | variable | uVar1 | yes | 94 | 94 | 388 |  | `0x0000000141500c1c` |
| 399 | 397 | 397 | syntax |  | yes | _none_ | 94 | _none_ |  | `0x0000000141500c1c` |
| 400 | 397 | 397 | op | = | yes | 94 | 94 | _none_ |  | `0x0000000141500c1c` |
| 401 | 397 | 397 | syntax |  | yes | _none_ | 94 | _none_ |  | `0x0000000141500c1c` |
| 402 | 397 | 397 | funcname | FUN_140001044 | yes | 94 | 94 | _none_ |  | `0x0000000141500c1c` |
| 403 | 397 | 397 | syntax |  | yes | _none_ | 94 | _none_ |  | `0x0000000141500c1c` |
| 404 | 397 | 397 | syntax | ( | yes | _none_ | 94 | _none_ |  | `0x0000000141500c1c` |
| 405 | 397 | 397 | syntax |  | yes | _none_ | 94 | _none_ |  | `0x0000000141500c1c` |
| 406 | 397 | 397 | variable | uVar1 | yes | 94 | 94 | 417 |  | `0x0000000141500c1c` |
| 407 | 397 | 397 | syntax |  | yes | _none_ | 94 | _none_ |  | `0x0000000141500c1c` |
| 408 | 397 | 397 | syntax | ) | yes | _none_ | 94 | _none_ |  | `0x0000000141500c1c` |
| 409 | 386 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 410 | 386 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 411 | 386 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 412 | 386 | 412 | statement |  | no | 99 | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 413 | 412 | 412 | op | * | yes | 99 | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 414 | 412 | 412 | syntax |  | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 415 | 412 | 412 | syntax | ( | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 416 | 412 | 412 | syntax |  | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 417 | 412 | 412 | type | undefined8 | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 418 | 412 | 412 | syntax |  | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 419 | 412 | 412 | op | * | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 420 | 412 | 412 | syntax |  | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 421 | 412 | 412 | syntax |  | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 422 | 412 | 412 | syntax |  | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 423 | 412 | 412 | syntax | ) | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 424 | 412 | 412 | syntax |  | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 425 | 412 | 412 | syntax | ( | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 426 | 412 | 412 | syntax |  | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 427 | 412 | 412 | variable | iVar2 | yes | 95 | 95, 96, 97, 99 | 451 |  | `0x0000000141500c21` |
| 428 | 412 | 412 | syntax |  | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 429 | 412 | 412 | op | + | yes | 95 | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 430 | 412 | 412 | syntax |  | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 431 | 412 | 412 | variable | 0x10 | yes | 95 | 95, 96, 97, 99 | 249 |  | `0x0000000141500c21` |
| 432 | 412 | 412 | syntax |  | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 433 | 412 | 412 | op | + | yes | 97 | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 434 | 412 | 412 | syntax |  | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 435 | 412 | 412 | variable | iVar4 | yes | 96 | 95, 96, 97, 99 | 513 |  | `0x0000000141500c21` |
| 436 | 412 | 412 | syntax |  | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 437 | 412 | 412 | op | * | yes | 96 | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 438 | 412 | 412 | syntax |  | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 439 | 412 | 412 | variable | 8 | yes | 96 | 95, 96, 97, 99 | 253 |  | `0x0000000141500c21` |
| 440 | 412 | 412 | syntax |  | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 441 | 412 | 412 | syntax | ) | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 442 | 412 | 412 | syntax |  | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 443 | 412 | 412 | op | = | yes | 99 | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 444 | 412 | 412 | syntax |  | yes | _none_ | 95, 96, 97, 99 | _none_ |  | `0x0000000141500c21` |
| 445 | 412 | 412 | variable | uVar1 | yes | 99 | 95, 96, 97, 99 | 388 |  | `0x0000000141500c21` |
| 446 | 386 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 447 | 386 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 448 | 386 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 449 | 386 | 449 | statement |  | no | 102 | 102, 220 | _none_ |  | `0x0000000141500c26` |
| 450 | 449 | 449 | variable | param_1 | yes | 102 | 102, 220 | 268 |  | `0x0000000141500c26` |
| 451 | 449 | 449 | syntax |  | yes | _none_ | 102, 220 | _none_ |  | `0x0000000141500c26` |
| 452 | 449 | 449 | op | = | yes | 102 | 102, 220 | _none_ |  | `0x0000000141500c26` |
| 453 | 449 | 449 | syntax |  | yes | _none_ | 102, 220 | _none_ |  | `0x0000000141500c26` |
| 454 | 449 | 449 | variable | param_1 | yes | 102 | 102, 220 | 831 |  | `0x0000000141500c26` |
| 455 | 449 | 449 | syntax |  | yes | _none_ | 102, 220 | _none_ |  | `0x0000000141500c26` |
| 456 | 449 | 449 | op | - | yes | 102 | 102, 220 | _none_ |  | `0x0000000141500c26` |
| 457 | 449 | 449 | syntax |  | yes | _none_ | 102, 220 | _none_ |  | `0x0000000141500c26` |
| 458 | 449 | 449 | syntax | ( | yes | _none_ | 102, 220 | _none_ |  | `0x0000000141500c26` |
| 459 | 449 | 449 | syntax |  | yes | _none_ | 102, 220 | _none_ |  | `0x0000000141500c26` |
| 460 | 449 | 449 | type | int4 | yes | _none_ | 102, 220 | _none_ |  | `0x0000000141500c26` |
| 461 | 449 | 449 | syntax |  | yes | _none_ | 102, 220 | _none_ |  | `0x0000000141500c26` |
| 462 | 449 | 449 | syntax |  | yes | _none_ | 102, 220 | _none_ |  | `0x0000000141500c26` |
| 463 | 449 | 449 | syntax |  | yes | _none_ | 102, 220 | _none_ |  | `0x0000000141500c26` |
| 464 | 449 | 449 | syntax | ) | yes | _none_ | 102, 220 | _none_ |  | `0x0000000141500c26` |
| 465 | 449 | 449 | syntax |  | yes | _none_ | 102, 220 | _none_ |  | `0x0000000141500c26` |
| 466 | 449 | 449 | variable | xVar7 | yes | 220 | 102, 220 | 576 |  | `0x0000000141500c26` |
| 467 | 386 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 468 | 386 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 469 | 149 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 470 | 149 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 471 | 149 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 472 | 149 | _none_ | op | while | yes | 111 | 111 | _none_ |  | `0x0000000141500c29` |
| 473 | 149 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 474 | 149 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 475 | 149 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 476 | 149 | _none_ | variable | param_1 | yes | 105 | 105 | 268 |  | `0x0000000141500c26` |
| 477 | 149 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 478 | 149 | _none_ | op | != | yes | 105 | 105 | _none_ |  | `0x0000000141500c26` |
| 479 | 149 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 480 | 149 | _none_ | variable | 0 | yes | 105 | 105 | 278 |  | `0x0000000141500c26` |
| 481 | 149 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 482 | 149 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 483 | 149 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 484 | 149 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 485 | 96 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 486 | 96 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 487 | 95 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 488 | 487 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 489 | 487 | 489 | statement |  | no | 144 | 144 | _none_ |  | `0x0000000141500c43` |
| 490 | 489 | 489 | op | return | yes | 144 | 144 | _none_ |  | `0x0000000141500c43` |
| 491 | 487 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 492 | 487 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 493 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 494 | 0 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 495 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 496 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |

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
    <funcname color="0x3">FUN_141500bb0</funcname>
    <syntax></syntax>
    <syntax open="143">(</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000000">
      <type color="0x2" id="0xc00000fe2e3c3bdf">int</type>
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
    <syntax close="143">)</syntax>
  </funcproto>
  <break indent="0"/>
  <syntax></syntax>
  <break indent="0"/>
  <syntax>{</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000005">
    <type color="0x2" id="0xe465666a6c6d2ffd">undefined8</type>
    <syntax> </syntax>
    <variable color="0x4">uVar1</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000006">
    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
    <syntax> </syntax>
    <variable color="0x4">iVar2</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000007">
    <type color="0x2" id="0xc0008520c2902193">uint8</type>
    <syntax> </syntax>
    <variable color="0x4">uVar3</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000008">
    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
    <syntax> </syntax>
    <variable color="0x4">iVar4</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000009">
    <type color="0x2" id="0xc0008520c2902193">uint8</type>
    <syntax> </syntax>
    <variable color="0x4">uVar5</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000000a">
    <type color="0x2" id="0xc0008520c2902193">uint8</type>
    <syntax> </syntax>
    <variable color="0x4">uVar6</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000000b">
    <type color="0x2" id="0xf56e6b6d6e22171b">undefined8</type>
    <syntax> </syntax>
    <variable color="0x4">xVar7</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000000c">
    <type color="0x2" id="0xf56e6b6d9089e9a9">undefined1</type>
    <syntax> </syntax>
    <variable color="0x4">axVar8</variable>
    <syntax> </syntax>
    <syntax open="166">[</syntax>
    <syntax></syntax>
    <syntax color="0x5">16</syntax>
    <syntax></syntax>
    <syntax close="166">]</syntax>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <block blockref="0">
    <block blockref="0">
      <syntax></syntax>
      <break indent="2"/>
      <op color="0x0" opref="0x9">if</op>
      <syntax> </syntax>
      <syntax open="169">(</syntax>
      <syntax></syntax>
      <variable color="0x6" varref="0x181" opref="0x4">param_1</variable>
      <syntax> </syntax>
      <op opref="0x4">!=</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0xc" opref="0x4">0</variable>
      <syntax></syntax>
      <syntax close="169">)</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="1">
        <block blockref="1">
          <break indent="4"/>
          <statement opref="0x25">
            <variable color="0x4" varref="0x64" opref="0x25">uVar3</variable>
            <syntax> </syntax>
            <op opref="0x25">=</op>
            <syntax> </syntax>
            <syntax open="177">(</syntax>
            <syntax></syntax>
            <type color="0x2" id="0xc0008520c2902193">uint8</type>
            <syntax></syntax>
            <syntax></syntax>
            <syntax></syntax>
            <syntax close="177">)</syntax>
            <syntax></syntax>
            <variable color="0x6" varref="0x182" opref="0x25">param_2</variable>
          </statement>
          <syntax></syntax>
          <syntax>;</syntax>
          <break indent="4"/>
          <statement opref="0x28">
            <variable color="0x4" varref="0x6a" opref="0x28">xVar7</variable>
            <syntax> </syntax>
            <op opref="0x28">=</op>
            <syntax> </syntax>
            <variable color="0x5" varref="0x6b" opref="0x28">1</variable>
          </statement>
          <syntax></syntax>
          <syntax>;</syntax>
          <break indent="4"/>
          <statement opref="0x13f">
            <variable color="0x4" varref="0x38d" opref="0x13f">uVar6</variable>
            <syntax> </syntax>
            <op opref="0x13f">=</op>
            <syntax> </syntax>
            <variable color="0x4" varref="0x64" opref="0x13f">uVar3</variable>
          </statement>
          <syntax></syntax>
          <syntax>;</syntax>
        </block>
        <block blockref="2">
          <break indent="4"/>
          <syntax color="0x0">do</syntax>
          <syntax> </syntax>
          <syntax>{</syntax>
          <block blockref="2">
            <block blockref="2">
              <break indent="6"/>
              <statement opref="0xd0">
                <variable color="0x4" varref="0x220" opref="0xd0">uVar5</variable>
                <syntax> </syntax>
                <op opref="0xd0">=</op>
                <syntax> </syntax>
                <syntax open="190">(</syntax>
                <syntax></syntax>
                <type color="0x2" id="0xc0008520c2902193">uint8</type>
                <syntax></syntax>
                <syntax></syntax>
                <syntax></syntax>
                <syntax close="190">)</syntax>
                <syntax></syntax>
                <variable color="0x7" varref="0x195" opref="0xd0">DAT_142bec258</variable>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <statement opref="0x122">
                <variable color="0x4" varref="0x332" opref="0x122">iVar4</variable>
                <syntax> </syntax>
                <op opref="0x122">=</op>
                <syntax> </syntax>
                <variable color="0x4" varref="0x220" opref="0x122">uVar5</variable>
                <syntax> </syntax>
                <op opref="0x122">*</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0x330" opref="0x122">3</variable>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <statement opref="0x33">
                <variable color="0x7" varref="0x84" opref="0x33">DAT_142bec258</variable>
                <syntax> </syntax>
                <op opref="0x33">=</op>
                <syntax> </syntax>
                <variable color="0x7" varref="0x195" opref="0x33">DAT_142bec258</variable>
                <syntax> </syntax>
                <op opref="0x33">+</op>
                <syntax> </syntax>
                <syntax open="199">(</syntax>
                <syntax></syntax>
                <type color="0x2" id="0xc000fe2ec2902199">int2</type>
                <syntax></syntax>
                <syntax></syntax>
                <syntax></syntax>
                <syntax close="199">)</syntax>
                <syntax></syntax>
                <variable color="0x4" varref="0x245" opref="0xd9">xVar7</variable>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <statement opref="0x42">
                <op opref="0x42">*</op>
                <syntax></syntax>
                <syntax open="205">(</syntax>
                <syntax></syntax>
                <type color="0x2" id="0xf56e6b6d6e22171b">undefined8</type>
                <syntax> </syntax>
                <op>*</op>
                <syntax></syntax>
                <syntax></syntax>
                <syntax></syntax>
                <syntax close="205">)</syntax>
                <syntax></syntax>
                <syntax open="208">(</syntax>
                <syntax></syntax>
                <variable color="0x7" varref="0x18a" opref="0x3d">DAT_142bec250</variable>
                <syntax> </syntax>
                <op opref="0x3d">+</op>
                <syntax> </syntax>
                <variable color="0x4" varref="0x220" opref="0x3c">uVar5</variable>
                <syntax> </syntax>
                <op opref="0x3c">*</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0x335" opref="0x3c">0x18</variable>
                <syntax></syntax>
                <syntax close="208">)</syntax>
                <syntax> </syntax>
                <op opref="0x42">=</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0x337" opref="0x42">0</variable>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <statement opref="0x50">
                <op opref="0x50">*</op>
                <syntax></syntax>
                <syntax open="214">(</syntax>
                <syntax></syntax>
                <type color="0x2" id="0xc000fe2ec290219f">int4</type>
                <syntax> </syntax>
                <op>*</op>
                <syntax></syntax>
                <syntax></syntax>
                <syntax></syntax>
                <syntax close="214">)</syntax>
                <syntax></syntax>
                <syntax open="217">(</syntax>
                <syntax></syntax>
                <variable color="0x7" varref="0x18a" opref="0x4c">DAT_142bec250</variable>
                <syntax> </syntax>
                <op opref="0x4c">+</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0xca" opref="0x4c">8</variable>
                <syntax> </syntax>
                <op opref="0x4e">+</op>
                <syntax> </syntax>
                <variable color="0x4" varref="0x220" opref="0x4d">uVar5</variable>
                <syntax> </syntax>
                <op opref="0x4d">*</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0x338" opref="0x4d">0x18</variable>
                <syntax></syntax>
                <syntax close="217">)</syntax>
                <syntax> </syntax>
                <op opref="0x50">=</op>
                <syntax> </syntax>
                <syntax open="221">(</syntax>
                <syntax></syntax>
                <type color="0x2" id="0xc000fe2ec290219f">int4</type>
                <syntax></syntax>
                <syntax></syntax>
                <syntax></syntax>
                <syntax close="221">)</syntax>
                <syntax></syntax>
                <variable color="0x4" varref="0x1dc" opref="0xaf">uVar3</variable>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <statement opref="0x13c">
                <variable color="0x4" varref="0x389" opref="0x13c">axVar8</variable>
                <syntax></syntax>
                <op opref="0x13c">.</op>
                <syntax></syntax>
                <syntax>_8_8_</syntax>
                <syntax> </syntax>
                <op opref="0x13c">=</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0x38a" opref="0x13c">0</variable>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <statement opref="0x13d">
                <variable color="0x4" varref="0x38b" opref="0x13d">axVar8</variable>
                <syntax></syntax>
                <op opref="0x13d">.</op>
                <syntax></syntax>
                <syntax>_0_8_</syntax>
                <syntax> </syntax>
                <op opref="0x13d">=</op>
                <syntax> </syntax>
                <variable color="0x4" varref="0x230" opref="0x13d">uVar6</variable>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <statement opref="0x55">
                <variable color="0x4" varref="0xe1" opref="0x55">uVar1</variable>
                <syntax> </syntax>
                <op opref="0x55">=</op>
                <syntax> </syntax>
                <op opref="0x55">SUB168</op>
                <syntax></syntax>
                <syntax open="232">(</syntax>
                <syntax></syntax>
                <op opref="0x51">ZEXT816</op>
                <syntax></syntax>
                <syntax open="236">(</syntax>
                <syntax></syntax>
                <variable color="0x5" varref="0x334" opref="0x51">8</variable>
                <syntax></syntax>
                <syntax close="236">)</syntax>
                <syntax> </syntax>
                <op opref="0x53">*</op>
                <syntax> </syntax>
                <variable color="0x4" varref="0xd9" opref="0x53">axVar8</variable>
                <syntax></syntax>
                <op opref="0x55">,</op>
                <syntax></syntax>
                <variable color="0x5" varref="0xe3" opref="0x55">0</variable>
                <syntax></syntax>
                <syntax close="232">)</syntax>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <op color="0x0" opref="0x5a">if</op>
              <syntax> </syntax>
              <syntax open="237">(</syntax>
              <syntax></syntax>
              <op opref="0x54">SUB168</op>
              <syntax></syntax>
              <syntax open="240">(</syntax>
              <syntax></syntax>
              <op opref="0x51">ZEXT816</op>
              <syntax></syntax>
              <syntax open="244">(</syntax>
              <syntax></syntax>
              <variable color="0x5" varref="0x334" opref="0x51">8</variable>
              <syntax></syntax>
              <syntax close="244">)</syntax>
              <syntax> </syntax>
              <op opref="0x53">*</op>
              <syntax> </syntax>
              <variable color="0x4" varref="0xd9" opref="0x53">axVar8</variable>
              <syntax></syntax>
              <op opref="0x54">,</op>
              <syntax></syntax>
              <variable color="0x5" varref="0xe0" opref="0x54">8</variable>
              <syntax></syntax>
              <syntax close="240">)</syntax>
              <syntax> </syntax>
              <op opref="0x56">!=</op>
              <syntax> </syntax>
              <variable color="0x5" varref="0xe6" opref="0x56">0</variable>
              <syntax></syntax>
              <syntax close="237">)</syntax>
              <syntax> </syntax>
              <syntax>{</syntax>
              <block blockref="3">
                <break indent="8"/>
                <statement opref="0x5b">
                  <variable color="0x4" varref="0xef" opref="0x5b">uVar1</variable>
                  <syntax> </syntax>
                  <op opref="0x5b">=</op>
                  <syntax> </syntax>
                  <variable color="0x5" varref="0x339" opref="0x5b">0xffffffffffffffff</variable>
                </statement>
                <syntax></syntax>
                <syntax>;</syntax>
              </block>
              <break indent="6"/>
              <syntax>}</syntax>
            </block>
            <block blockref="4">
              <break indent="6"/>
              <statement opref="0x13e">
                <variable color="0x4" varref="0x38c" opref="0x13e">iVar2</variable>
                <syntax> </syntax>
                <op opref="0x13e">=</op>
                <syntax> </syntax>
                <variable color="0x7" varref="0x18a" opref="0x13e">DAT_142bec250</variable>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <statement opref="0x5e">
                <variable color="0x4" varref="0x184" opref="0x5e">uVar1</variable>
                <syntax> </syntax>
                <op opref="0x5e">=</op>
                <syntax> </syntax>
                <funcname color="0x3" opref="0x5e">FUN_140001044</funcname>
                <syntax></syntax>
                <syntax open="255">(</syntax>
                <syntax></syntax>
                <variable color="0x4" varref="0x1a1" opref="0x5e">uVar1</variable>
                <syntax></syntax>
                <syntax close="255">)</syntax>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <statement opref="0x63">
                <op opref="0x63">*</op>
                <syntax></syntax>
                <syntax open="260">(</syntax>
                <syntax></syntax>
                <type color="0x2" id="0xe465666a6c6d2ffd">undefined8</type>
                <syntax> </syntax>
                <op>*</op>
                <syntax></syntax>
                <syntax></syntax>
                <syntax></syntax>
                <syntax close="260">)</syntax>
                <syntax></syntax>
                <syntax open="263">(</syntax>
                <syntax></syntax>
                <variable color="0x4" varref="0x1c3" opref="0x5f">iVar2</variable>
                <syntax> </syntax>
                <op opref="0x5f">+</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0xf9" opref="0x5f">0x10</variable>
                <syntax> </syntax>
                <op opref="0x61">+</op>
                <syntax> </syntax>
                <variable color="0x4" varref="0x201" opref="0x60">iVar4</variable>
                <syntax> </syntax>
                <op opref="0x60">*</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0xfd" opref="0x60">8</variable>
                <syntax></syntax>
                <syntax close="263">)</syntax>
                <syntax> </syntax>
                <op opref="0x63">=</op>
                <syntax> </syntax>
                <variable color="0x4" varref="0x184" opref="0x63">uVar1</variable>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
              <break indent="6"/>
              <statement opref="0x66">
                <variable color="0x6" varref="0x10c" opref="0x66">param_1</variable>
                <syntax> </syntax>
                <op opref="0x66">=</op>
                <syntax> </syntax>
                <variable color="0x6" varref="0x33f" opref="0x66">param_1</variable>
                <syntax> </syntax>
                <op opref="0x66">-</op>
                <syntax> </syntax>
                <syntax open="270">(</syntax>
                <syntax></syntax>
                <type color="0x2" id="0xc000fe2ec290219f">int4</type>
                <syntax></syntax>
                <syntax></syntax>
                <syntax></syntax>
                <syntax close="270">)</syntax>
                <syntax></syntax>
                <variable color="0x4" varref="0x240" opref="0xdc">xVar7</variable>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
            </block>
          </block>
          <break indent="4"/>
          <syntax>}</syntax>
          <syntax> </syntax>
          <op color="0x0" opref="0x6f">while</op>
          <syntax> </syntax>
          <syntax open="272">(</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x10c" opref="0x69">param_1</variable>
          <syntax> </syntax>
          <op opref="0x69">!=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x116" opref="0x69">0</variable>
          <syntax></syntax>
          <syntax close="272">)</syntax>
          <syntax></syntax>
          <syntax>;</syntax>
        </block>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
    </block>
    <block blockref="5">
      <break indent="2"/>
      <statement opref="0x90">
        <op color="0x0" opref="0x90">return</op>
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

