# Real-Binary Decompiler Function Report

> Complete machine-code fixtures passed through the compiled x86-64 SLEIGH language and native decompiler. This report preserves the decoder input, low P-Code, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `Example1StringLengthWorkerWEndToEnd`
- **Input format:** bounded function bytes; mapped SLEIGH read-ahead padding is excluded
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; input bytes, decoded addresses, and low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## Example1StringLengthWorkerWEndToEnd

> Example 1: the complete StringLengthWorkerW machine-code function.

### Overview

| Fact | Value |
| --- | --- |
| Function | `Example1StringLengthWorkerWEndToEnd` |
| Entry | `0x0000000000001000` |
| Function interval (end exclusive) | `[0x0000000000001000, 0x00000000000010a0)` |
| Input size | 160 bytes |
| Decoded instructions | 38 |
| SLEIGH P-Code operations | 171 |
| Native SSA operations / Varnodes | 27 / 42 |
| CFG blocks | 11 |
| Decoder context | addrsize=2, opsize=1, rexprefix=0, longMode=1 |
| C output size | 577 characters |

### INPUT

#### Decoder and bounded function image

- **Processor language:** `x86-64.sla`
- **SLEIGH context:** addrsize=2, opsize=1, rexprefix=0, longMode=1
- **Code entry:** `0x0000000000001000`
- **Mapped input bytes:** 160 (the function's bounded range)

### Exact function bytes

The bytes below are the bounded function image supplied to the decoder; read-ahead padding is excluded.

0x0000000000001000  4c 89 44 24 18 48 89 54 24 10 48 89 4c 24 08 48
0x0000000000001010  83 ec 18 c7 44 24 08 00 00 00 00 48 8b 44 24 28
0x0000000000001020  48 89 04 24 48 83 7c 24 28 00 74 2a 48 8b 44 24
0x0000000000001030  20 0f b7 00 85 c0 74 1e 48 8b 44 24 20 48 83 c0
0x0000000000001040  02 48 89 44 24 20 48 8b 44 24 28 48 83 e8 01 48
0x0000000000001050  89 44 24 28 eb ce 48 83 7c 24 28 00 75 08 c7 44
0x0000000000001060  24 08 57 00 07 80 48 83 7c 24 30 00 74 29 83 7c
0x0000000000001070  24 08 00 7c 16 48 8b 44 24 28 48 8b 0c 24 48 2b
0x0000000000001080  c8 48 8b 44 24 30 48 89 08 eb 0c 48 8b 44 24 30
0x0000000000001090  48 c7 00 00 00 00 00 8b 44 24 08 48 83 c4 18 c3

### SLEIGH assembly listing

| Address | Length | Bytes | Instruction | Low P-Code ops | Flow |
| --- | ---: | --- | --- | ---: | --- |
| `0x0000000000001000` | 5 | `4c 89 44 24 18` | `MOV qword ptr [RSP + 0x18],R8` | 3 | sequential |
| `0x0000000000001005` | 5 | `48 89 54 24 10` | `MOV qword ptr [RSP + 0x10],RDX` | 3 | sequential |
| `0x000000000000100a` | 5 | `48 89 4c 24 08` | `MOV qword ptr [RSP + 0x8],RCX` | 3 | sequential |
| `0x000000000000100f` | 4 | `48 83 ec 18` | `SUB RSP,0x18` | 9 | sequential |
| `0x0000000000001013` | 8 | `c7 44 24 08 00 00 00 00` | `MOV dword ptr [RSP + 0x8],0x0` | 3 | sequential |
| `0x000000000000101b` | 5 | `48 8b 44 24 28` | `MOV RAX,qword ptr [RSP + 0x28]` | 3 | sequential |
| `0x0000000000001020` | 4 | `48 89 04 24` | `MOV qword ptr [RSP],RAX` | 2 | sequential |
| `0x0000000000001024` | 6 | `48 83 7c 24 28 00` | `CMP qword ptr [RSP + 0x28],0x0` | 12 | sequential |
| `0x000000000000102a` | 2 | `74 2a` | `JZ 0x1056` | 1 | conditional branch → 0x0000000000001056 |
| `0x000000000000102c` | 5 | `48 8b 44 24 20` | `MOV RAX,qword ptr [RSP + 0x20]` | 3 | sequential |
| `0x0000000000001031` | 3 | `0f b7 00` | `MOVZX EAX,word ptr [RAX]` | 3 | sequential |
| `0x0000000000001034` | 2 | `85 c0` | `TEST EAX,EAX` | 9 | sequential |
| `0x0000000000001036` | 2 | `74 1e` | `JZ 0x1056` | 1 | conditional branch → 0x0000000000001056 |
| `0x0000000000001038` | 5 | `48 8b 44 24 20` | `MOV RAX,qword ptr [RSP + 0x20]` | 3 | sequential |
| `0x000000000000103d` | 4 | `48 83 c0 02` | `ADD RAX,0x2` | 9 | sequential |
| `0x0000000000001041` | 5 | `48 89 44 24 20` | `MOV qword ptr [RSP + 0x20],RAX` | 3 | sequential |
| `0x0000000000001046` | 5 | `48 8b 44 24 28` | `MOV RAX,qword ptr [RSP + 0x28]` | 3 | sequential |
| `0x000000000000104b` | 4 | `48 83 e8 01` | `SUB RAX,0x1` | 9 | sequential |
| `0x000000000000104f` | 5 | `48 89 44 24 28` | `MOV qword ptr [RSP + 0x28],RAX` | 3 | sequential |
| `0x0000000000001054` | 2 | `eb ce` | `JMP 0x1024` | 1 | branch → 0x0000000000001024; terminal |
| `0x0000000000001056` | 6 | `48 83 7c 24 28 00` | `CMP qword ptr [RSP + 0x28],0x0` | 12 | sequential |
| `0x000000000000105c` | 2 | `75 08` | `JNZ 0x1066` | 2 | conditional branch → 0x0000000000001066 |
| `0x000000000000105e` | 8 | `c7 44 24 08 57 00 07 80` | `MOV dword ptr [RSP + 0x8],0x80070057` | 3 | sequential |
| `0x0000000000001066` | 6 | `48 83 7c 24 30 00` | `CMP qword ptr [RSP + 0x30],0x0` | 12 | sequential |
| `0x000000000000106c` | 2 | `74 29` | `JZ 0x1097` | 1 | conditional branch → 0x0000000000001097 |
| `0x000000000000106e` | 5 | `83 7c 24 08 00` | `CMP dword ptr [RSP + 0x8],0x0` | 12 | sequential |
| `0x0000000000001073` | 2 | `7c 16` | `JL 0x108b` | 2 | conditional branch → 0x000000000000108b |
| `0x0000000000001075` | 5 | `48 8b 44 24 28` | `MOV RAX,qword ptr [RSP + 0x28]` | 3 | sequential |
| `0x000000000000107a` | 4 | `48 8b 0c 24` | `MOV RCX,qword ptr [RSP]` | 2 | sequential |
| `0x000000000000107e` | 3 | `48 2b c8` | `SUB RCX,RAX` | 9 | sequential |
| `0x0000000000001081` | 5 | `48 8b 44 24 30` | `MOV RAX,qword ptr [RSP + 0x30]` | 3 | sequential |
| `0x0000000000001086` | 3 | `48 89 08` | `MOV qword ptr [RAX],RCX` | 2 | sequential |
| `0x0000000000001089` | 2 | `eb 0c` | `JMP 0x1097` | 1 | branch → 0x0000000000001097; terminal |
| `0x000000000000108b` | 5 | `48 8b 44 24 30` | `MOV RAX,qword ptr [RSP + 0x30]` | 3 | sequential |
| `0x0000000000001090` | 7 | `48 c7 00 00 00 00 00` | `MOV qword ptr [RAX],0x0` | 2 | sequential |
| `0x0000000000001097` | 4 | `8b 44 24 08` | `MOV EAX,dword ptr [RSP + 0x8]` | 4 | sequential |
| `0x000000000000109b` | 4 | `48 83 c4 18` | `ADD RSP,0x18` | 9 | sequential |
| `0x000000000000109f` | 1 | `c3` | `RET` | 3 | return; terminal |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | long |
| Calling convention | __cdecl |
| Full prototype | long __cdecl (wchar_t * param_1 @ register:0x0000000000000008:8, __uint64 param_2 @ register:0x0000000000000010:8, __uint64 * param_3 @ register:0x0000000000000080:8) → register:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| param_1 | wchar_t * | `register:0x0000000000000008:8` |
| param_2 | __uint64 | `register:0x0000000000000010:8` |
| param_3 | __uint64 * | `register:0x0000000000000080:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| local_res8 | wchar_t * | `stack:0x0000000000000008:8` | 0 | no |
| local_res10 | __uint64 | `stack:0x0000000000000010:8` | 0 | no |
| local_10 | int | `stack:0xfffffffffffffff0:4` | 0 | no |
| local_res18 | __uint64 | `stack:0xffffffffffffffe8:8` | 0 | no |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| __uint64 | 8 bytes | unsigned integer | true | _no additional definition_ |
| __uint64 * | 8 bytes | pointer | true | Element type: __uint64 |
| int | 4 bytes | signed integer | true | _no additional definition_ |
| long | 4 bytes | signed integer | true | _no additional definition_ |
| wchar_t | 2 bytes | Unicode character | true | _no additional definition_ |
| wchar_t * | 8 bytes | pointer | true | Element type: wchar_t |

## Low P-Code (SLEIGH output)

This is the complete low-level P-Code materialized from the supplied instruction bytes before native high-level analysis.

```text
0
Basic Block 0 0x00001000-0x00001020
0x00001000:0:	u0x00009d00(0x00001000:0) = #0x18 + RSP(free)
0x00001000:1:	u0x0000d500(0x00001000:1) = R8(free)
0x00001000:2:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x00001005:3:	u0x00009d00(0x00001005:3) = #0x10 + RSP(free)
0x00001005:4:	u0x0000d500(0x00001005:4) = RDX(free)
0x00001005:5:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x0000100a:6:	u0x00009d00(0x0000100a:6) = #0x8 + RSP(free)
0x0000100a:7:	u0x0000d500(0x0000100a:7) = RCX(free)
0x0000100a:8:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x0000100f:9:	%0x00000200:1(0x0000100f:9) = RSP(free) < #0x18
0x0000100f:a:	%0x0000020b:1(0x0000100f:a) = SBORROW8(RSP(free),#0x18)
0x0000100f:b:	RSP(0x0000100f:b) = RSP(free) - #0x18
0x0000100f:c:	%0x00000207:1(0x0000100f:c) = RSP(free) s< #0x0
0x0000100f:d:	%0x00000206:1(0x0000100f:d) = RSP(free) == #0x0
0x0000100f:e:	u0x00058300(0x0000100f:e) = RSP(free) & #0xff
0x0000100f:f:	u0x00058400:1(0x0000100f:f) = POPCOUNT(u0x00058300(free))
0x0000100f:10:	u0x00058500:1(0x0000100f:10) = u0x00058400:1(free) & #0x1:1
0x0000100f:11:	%0x00000202:1(0x0000100f:11) = u0x00058500:1(free) == #0x0:1
0x00001013:12:	u0x00009d00(0x00001013:12) = #0x8 + RSP(free)
0x00001013:13:	u0x0000d400:4(0x00001013:13) = #0x0:4
0x00001013:14:	*(ram,u0x00009d00(free)) = u0x0000d400:4(free)
0x0000101b:15:	u0x00009d00(0x0000101b:15) = #0x28 + RSP(free)
0x0000101b:16:	u0x00023e00(0x0000101b:16) = *(ram,u0x00009d00(free))
0x0000101b:17:	RAX(0x0000101b:17) = u0x00023e00(free)
0x00001020:18:	u0x0000d500(0x00001020:18) = RAX(free)
0x00001020:19:	*(ram,RSP(free)) = u0x0000d500(free)
Basic Block 0 0x00001024-0x0000102a
0x00001024:1a:	u0x00009d00(0x00001024:1a) = #0x28 + RSP(free)
0x00001024:1b:	u0x00023e00(0x00001024:1b) = *(ram,u0x00009d00(free))
0x00001024:1c:	u0x00078e00(0x00001024:1c) = u0x00023e00(free)
0x00001024:1d:	%0x00000200:1(0x00001024:1d) = u0x00078e00(free) < #0x0
0x00001024:1e:	%0x0000020b:1(0x00001024:1e) = SBORROW8(u0x00078e00(free),#0x0)
0x00001024:1f:	u0x00079000(0x00001024:1f) = u0x00078e00(free) - #0x0
0x00001024:20:	%0x00000207:1(0x00001024:20) = u0x00079000(free) s< #0x0
0x00001024:21:	%0x00000206:1(0x00001024:21) = u0x00079000(free) == #0x0
0x00001024:22:	u0x00058300(0x00001024:22) = u0x00079000(free) & #0xff
0x00001024:23:	u0x00058400:1(0x00001024:23) = POPCOUNT(u0x00058300(free))
0x00001024:24:	u0x00058500:1(0x00001024:24) = u0x00058400:1(free) & #0x1:1
0x00001024:25:	%0x00000202:1(0x00001024:25) = u0x00058500:1(free) == #0x0:1
0x0000102a:26:	goto Block_0:0x00001056 if (%0x00000206:1(free) != 0) else Block_0:0x0000102c
Basic Block 0 0x0000102c-0x00001036
0x0000102c:27:	u0x00009d00(0x0000102c:27) = #0x20 + RSP(free)
0x0000102c:28:	u0x00023e00(0x0000102c:28) = *(ram,u0x00009d00(free))
0x0000102c:29:	RAX(0x0000102c:29) = u0x00023e00(free)
0x00001031:2a:	u0x00023c00:2(0x00001031:2a) = *(ram,RAX(free))
0x00001031:2b:	RAX:4(0x00001031:2b) = ZEXT24(u0x00023c00:2(free))
0x00001031:2c:	RAX(0x00001031:2c) = ZEXT48(RAX:4(free))
0x00001034:2d:	%0x00000200:1(0x00001034:2d) = #0x0:1
0x00001034:2e:	%0x0000020b:1(0x00001034:2e) = #0x0:1
0x00001034:2f:	u0x000d3300:4(0x00001034:2f) = RAX:4(free) & RAX:4(free)
0x00001034:30:	%0x00000207:1(0x00001034:30) = u0x000d3300:4(free) s< #0x0:4
0x00001034:31:	%0x00000206:1(0x00001034:31) = u0x000d3300:4(free) == #0x0:4
0x00001034:32:	u0x00058300:4(0x00001034:32) = u0x000d3300:4(free) & #0xff:4
0x00001034:33:	u0x00058400:1(0x00001034:33) = POPCOUNT(u0x00058300:4(free))
0x00001034:34:	u0x00058500:1(0x00001034:34) = u0x00058400:1(free) & #0x1:1
0x00001034:35:	%0x00000202:1(0x00001034:35) = u0x00058500:1(free) == #0x0:1
0x00001036:36:	goto Block_0:0x00001056 if (%0x00000206:1(free) != 0) else Block_0:0x00001038
Basic Block 0 0x00001038-0x00001054
0x00001038:37:	u0x00009d00(0x00001038:37) = #0x20 + RSP(free)
0x00001038:38:	u0x00023e00(0x00001038:38) = *(ram,u0x00009d00(free))
0x00001038:39:	RAX(0x00001038:39) = u0x00023e00(free)
0x0000103d:3a:	%0x00000200:1(0x0000103d:3a) = CARRY8(RAX(free),#0x2)
0x0000103d:3b:	%0x0000020b:1(0x0000103d:3b) = SCARRY8(RAX(free),#0x2)
0x0000103d:3c:	RAX(0x0000103d:3c) = RAX(free) + #0x2
0x0000103d:3d:	%0x00000207:1(0x0000103d:3d) = RAX(free) s< #0x0
0x0000103d:3e:	%0x00000206:1(0x0000103d:3e) = RAX(free) == #0x0
0x0000103d:3f:	u0x00058300(0x0000103d:3f) = RAX(free) & #0xff
0x0000103d:40:	u0x00058400:1(0x0000103d:40) = POPCOUNT(u0x00058300(free))
0x0000103d:41:	u0x00058500:1(0x0000103d:41) = u0x00058400:1(free) & #0x1:1
0x0000103d:42:	%0x00000202:1(0x0000103d:42) = u0x00058500:1(free) == #0x0:1
0x00001041:43:	u0x00009d00(0x00001041:43) = #0x20 + RSP(free)
0x00001041:44:	u0x0000d500(0x00001041:44) = RAX(free)
0x00001041:45:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x00001046:46:	u0x00009d00(0x00001046:46) = #0x28 + RSP(free)
0x00001046:47:	u0x00023e00(0x00001046:47) = *(ram,u0x00009d00(free))
0x00001046:48:	RAX(0x00001046:48) = u0x00023e00(free)
0x0000104b:49:	%0x00000200:1(0x0000104b:49) = RAX(free) < #0x1
0x0000104b:4a:	%0x0000020b:1(0x0000104b:4a) = SBORROW8(RAX(free),#0x1)
0x0000104b:4b:	RAX(0x0000104b:4b) = RAX(free) - #0x1
0x0000104b:4c:	%0x00000207:1(0x0000104b:4c) = RAX(free) s< #0x0
0x0000104b:4d:	%0x00000206:1(0x0000104b:4d) = RAX(free) == #0x0
0x0000104b:4e:	u0x00058300(0x0000104b:4e) = RAX(free) & #0xff
0x0000104b:4f:	u0x00058400:1(0x0000104b:4f) = POPCOUNT(u0x00058300(free))
0x0000104b:50:	u0x00058500:1(0x0000104b:50) = u0x00058400:1(free) & #0x1:1
0x0000104b:51:	%0x00000202:1(0x0000104b:51) = u0x00058500:1(free) == #0x0:1
0x0000104f:52:	u0x00009d00(0x0000104f:52) = #0x28 + RSP(free)
0x0000104f:53:	u0x0000d500(0x0000104f:53) = RAX(free)
0x0000104f:54:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x00001054:55:	goto Block_0:0x00001024
Basic Block 0 0x00001056-0x0000105c
0x00001056:56:	u0x00009d00(0x00001056:56) = #0x28 + RSP(free)
0x00001056:57:	u0x00023e00(0x00001056:57) = *(ram,u0x00009d00(free))
0x00001056:58:	u0x00078e00(0x00001056:58) = u0x00023e00(free)
0x00001056:59:	%0x00000200:1(0x00001056:59) = u0x00078e00(free) < #0x0
0x00001056:5a:	%0x0000020b:1(0x00001056:5a) = SBORROW8(u0x00078e00(free),#0x0)
0x00001056:5b:	u0x00079000(0x00001056:5b) = u0x00078e00(free) - #0x0
0x00001056:5c:	%0x00000207:1(0x00001056:5c) = u0x00079000(free) s< #0x0
0x00001056:5d:	%0x00000206:1(0x00001056:5d) = u0x00079000(free) == #0x0
0x00001056:5e:	u0x00058300(0x00001056:5e) = u0x00079000(free) & #0xff
0x00001056:5f:	u0x00058400:1(0x00001056:5f) = POPCOUNT(u0x00058300(free))
0x00001056:60:	u0x00058500:1(0x00001056:60) = u0x00058400:1(free) & #0x1:1
0x00001056:61:	%0x00000202:1(0x00001056:61) = u0x00058500:1(free) == #0x0:1
0x0000105c:62:	u0x00024f00:1(0x0000105c:62) = ! %0x00000206:1(free)
0x0000105c:63:	goto Block_0:0x00001066 if (u0x00024f00:1(free) != 0) else Block_0:0x0000105e
Basic Block 0 0x0000105e-0x0000105e
0x0000105e:64:	u0x00009d00(0x0000105e:64) = #0x8 + RSP(free)
0x0000105e:65:	u0x0000d400:4(0x0000105e:65) = #0x80070057:4
0x0000105e:66:	*(ram,u0x00009d00(free)) = u0x0000d400:4(free)
Basic Block 0 0x00001066-0x0000106c
0x00001066:67:	u0x00009d00(0x00001066:67) = #0x30 + RSP(free)
0x00001066:68:	u0x00023e00(0x00001066:68) = *(ram,u0x00009d00(free))
0x00001066:69:	u0x00078e00(0x00001066:69) = u0x00023e00(free)
0x00001066:6a:	%0x00000200:1(0x00001066:6a) = u0x00078e00(free) < #0x0
0x00001066:6b:	%0x0000020b:1(0x00001066:6b) = SBORROW8(u0x00078e00(free),#0x0)
0x00001066:6c:	u0x00079000(0x00001066:6c) = u0x00078e00(free) - #0x0
0x00001066:6d:	%0x00000207:1(0x00001066:6d) = u0x00079000(free) s< #0x0
0x00001066:6e:	%0x00000206:1(0x00001066:6e) = u0x00079000(free) == #0x0
0x00001066:6f:	u0x00058300(0x00001066:6f) = u0x00079000(free) & #0xff
0x00001066:70:	u0x00058400:1(0x00001066:70) = POPCOUNT(u0x00058300(free))
0x00001066:71:	u0x00058500:1(0x00001066:71) = u0x00058400:1(free) & #0x1:1
0x00001066:72:	%0x00000202:1(0x00001066:72) = u0x00058500:1(free) == #0x0:1
0x0000106c:73:	goto Block_0:0x00001097 if (%0x00000206:1(free) != 0) else Block_0:0x0000106e
Basic Block 0 0x0000106e-0x00001073
0x0000106e:74:	u0x00009d00(0x0000106e:74) = #0x8 + RSP(free)
0x0000106e:75:	u0x00023d00:4(0x0000106e:75) = *(ram,u0x00009d00(free))
0x0000106e:76:	u0x00078b00:4(0x0000106e:76) = u0x00023d00:4(free)
0x0000106e:77:	%0x00000200:1(0x0000106e:77) = u0x00078b00:4(free) < #0x0:4
0x0000106e:78:	%0x0000020b:1(0x0000106e:78) = SBORROW4(u0x00078b00:4(free),#0x0:4)
0x0000106e:79:	u0x00078d00:4(0x0000106e:79) = u0x00078b00:4(free) - #0x0:4
0x0000106e:7a:	%0x00000207:1(0x0000106e:7a) = u0x00078d00:4(free) s< #0x0:4
0x0000106e:7b:	%0x00000206:1(0x0000106e:7b) = u0x00078d00:4(free) == #0x0:4
0x0000106e:7c:	u0x00058300:4(0x0000106e:7c) = u0x00078d00:4(free) & #0xff:4
0x0000106e:7d:	u0x00058400:1(0x0000106e:7d) = POPCOUNT(u0x00058300:4(free))
0x0000106e:7e:	u0x00058500:1(0x0000106e:7e) = u0x00058400:1(free) & #0x1:1
0x0000106e:7f:	%0x00000202:1(0x0000106e:7f) = u0x00058500:1(free) == #0x0:1
0x00001073:80:	u0x00025a00:1(0x00001073:80) = %0x0000020b:1(free) != %0x00000207:1(free)
0x00001073:81:	goto Block_0:0x0000108b if (u0x00025a00:1(free) != 0) else Block_0:0x00001075
Basic Block 0 0x00001075-0x00001089
0x00001075:82:	u0x00009d00(0x00001075:82) = #0x28 + RSP(free)
0x00001075:83:	u0x00023e00(0x00001075:83) = *(ram,u0x00009d00(free))
0x00001075:84:	RAX(0x00001075:84) = u0x00023e00(free)
0x0000107a:85:	u0x00023e00(0x0000107a:85) = *(ram,RSP(free))
0x0000107a:86:	RCX(0x0000107a:86) = u0x00023e00(free)
0x0000107e:87:	%0x00000200:1(0x0000107e:87) = RCX(free) < RAX(free)
0x0000107e:88:	%0x0000020b:1(0x0000107e:88) = SBORROW8(RCX(free),RAX(free))
0x0000107e:89:	RCX(0x0000107e:89) = RCX(free) - RAX(free)
0x0000107e:8a:	%0x00000207:1(0x0000107e:8a) = RCX(free) s< #0x0
0x0000107e:8b:	%0x00000206:1(0x0000107e:8b) = RCX(free) == #0x0
0x0000107e:8c:	u0x00058300(0x0000107e:8c) = RCX(free) & #0xff
0x0000107e:8d:	u0x00058400:1(0x0000107e:8d) = POPCOUNT(u0x00058300(free))
0x0000107e:8e:	u0x00058500:1(0x0000107e:8e) = u0x00058400:1(free) & #0x1:1
0x0000107e:8f:	%0x00000202:1(0x0000107e:8f) = u0x00058500:1(free) == #0x0:1
0x00001081:90:	u0x00009d00(0x00001081:90) = #0x30 + RSP(free)
0x00001081:91:	u0x00023e00(0x00001081:91) = *(ram,u0x00009d00(free))
0x00001081:92:	RAX(0x00001081:92) = u0x00023e00(free)
0x00001086:93:	u0x0000d500(0x00001086:93) = RCX(free)
0x00001086:94:	*(ram,RAX(free)) = u0x0000d500(free)
0x00001089:95:	goto Block_0:0x00001097
Basic Block 0 0x00001097-0x0000109f
0x00001097:96:	u0x00009d00(0x00001097:96) = #0x8 + RSP(free)
0x00001097:97:	u0x00023d00:4(0x00001097:97) = *(ram,u0x00009d00(free))
0x00001097:98:	RAX:4(0x00001097:98) = u0x00023d00:4(free)
0x00001097:99:	RAX(0x00001097:99) = ZEXT48(RAX:4(free))
0x0000109b:9a:	%0x00000200:1(0x0000109b:9a) = CARRY8(RSP(free),#0x18)
0x0000109b:9b:	%0x0000020b:1(0x0000109b:9b) = SCARRY8(RSP(free),#0x18)
0x0000109b:9c:	RSP(0x0000109b:9c) = RSP(free) + #0x18
0x0000109b:9d:	%0x00000207:1(0x0000109b:9d) = RSP(free) s< #0x0
0x0000109b:9e:	%0x00000206:1(0x0000109b:9e) = RSP(free) == #0x0
0x0000109b:9f:	u0x00058300(0x0000109b:9f) = RSP(free) & #0xff
0x0000109b:a0:	u0x00058400:1(0x0000109b:a0) = POPCOUNT(u0x00058300(free))
0x0000109b:a1:	u0x00058500:1(0x0000109b:a1) = u0x00058400:1(free) & #0x1:1
0x0000109b:a2:	%0x00000202:1(0x0000109b:a2) = u0x00058500:1(free) == #0x0:1
0x0000109f:a3:	%0x00000288(0x0000109f:a3) = *(ram,RSP(free))
0x0000109f:a4:	RSP(0x0000109f:a4) = RSP(free) + #0x8
0x0000109f:a5:	return(%0x00000288(free))
Basic Block 0 0x0000108b-0x00001090
0x0000108b:a6:	u0x00009d00(0x0000108b:a6) = #0x30 + RSP(free)
0x0000108b:a7:	u0x00023e00(0x0000108b:a7) = *(ram,u0x00009d00(free))
0x0000108b:a8:	RAX(0x0000108b:a8) = u0x00023e00(free)
0x00001090:a9:	u0x0000d500(0x00001090:a9) = #0x0
0x00001090:aa:	*(ram,RAX(free)) = u0x0000d500(free)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups the SLEIGH instruction stream into basic blocks and uses decoded direct branch targets. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000001000–0x0000000000001023 · 7 instructions&lt;br/&gt;MOV qword ptr [RSP],RAX"]
  bb_1["B1 · 0x0000000000001024–0x000000000000102b · 2 instructions&lt;br/&gt;JZ 0x1056"]
  bb_2["B2 · 0x000000000000102c–0x0000000000001037 · 4 instructions&lt;br/&gt;JZ 0x1056"]
  bb_3["B3 · 0x0000000000001038–0x0000000000001055 · 7 instructions&lt;br/&gt;JMP 0x1024"]
  bb_4["B4 · 0x0000000000001056–0x000000000000105d · 2 instructions&lt;br/&gt;JNZ 0x1066"]
  bb_5["B5 · 0x000000000000105e–0x0000000000001065 · 1 instructions&lt;br/&gt;MOV dword ptr [RSP + 0x8],0x80070057"]
  bb_6["B6 · 0x0000000000001066–0x000000000000106d · 2 instructions&lt;br/&gt;JZ 0x1097"]
  bb_7["B7 · 0x000000000000106e–0x0000000000001074 · 2 instructions&lt;br/&gt;JL 0x108b"]
  bb_8["B8 · 0x0000000000001075–0x000000000000108a · 6 instructions&lt;br/&gt;JMP 0x1097"]
  bb_9["B9 · 0x000000000000108b–0x0000000000001096 · 2 instructions&lt;br/&gt;MOV qword ptr [RAX],0x0"]
  bb_10["B10 · 0x0000000000001097–0x000000000000109f · 3 instructions&lt;br/&gt;RET"]
  bb_0 -->|next| bb_1
  bb_1 -->|taken| bb_4
  bb_1 -->|fall-through| bb_2
  bb_2 -->|taken| bb_4
  bb_2 -->|fall-through| bb_3
  bb_3 -->|taken| bb_1
  bb_4 -->|taken| bb_6
  bb_4 -->|fall-through| bb_5
  bb_5 -->|next| bb_6
  bb_6 -->|taken| bb_10
  bb_6 -->|fall-through| bb_7
  bb_7 -->|taken| bb_9
  bb_7 -->|fall-through| bb_8
  bb_8 -->|taken| bb_10
  bb_9 -->|next| bb_10
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
  class bb_1 basic
  class bb_2 basic
  class bb_3 basic
  class bb_4 basic
  class bb_5 basic
  class bb_6 basic
  class bb_7 basic
  class bb_8 basic
  class bb_9 basic
  class bb_10 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000001000–0x0000000000001023` | 7 | `MOV qword ptr [RSP],RAX` | B1 (next) |
| B1 | `0x0000000000001024–0x000000000000102b` | 2 | `JZ 0x1056` | B4 (taken), B2 (fall-through) |
| B2 | `0x000000000000102c–0x0000000000001037` | 4 | `JZ 0x1056` | B4 (taken), B3 (fall-through) |
| B3 | `0x0000000000001038–0x0000000000001055` | 7 | `JMP 0x1024` | B1 (taken) |
| B4 | `0x0000000000001056–0x000000000000105d` | 2 | `JNZ 0x1066` | B6 (taken), B5 (fall-through) |
| B5 | `0x000000000000105e–0x0000000000001065` | 1 | `MOV dword ptr [RSP + 0x8],0x80070057` | B6 (next) |
| B6 | `0x0000000000001066–0x000000000000106d` | 2 | `JZ 0x1097` | B10 (taken), B7 (fall-through) |
| B7 | `0x000000000000106e–0x0000000000001074` | 2 | `JL 0x108b` | B9 (taken), B8 (fall-through) |
| B8 | `0x0000000000001075–0x000000000000108a` | 6 | `JMP 0x1097` | B10 (taken) |
| B9 | `0x000000000000108b–0x0000000000001096` | 2 | `MOV qword ptr [RAX],0x0` | B10 (next) |
| B10 | `0x0000000000001097–0x000000000000109f` | 3 | `RET` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  List block 0
    If block 0
      List block 0
        Basic Block 0 0x00001000-0x00001020
        Whiledo block 1
          Condition block(&&) 1
            Basic Block 1 0x00001024-0x0000102a
            Basic Block 2 0x0000102c-0x00001036
          Basic Block 10 0x00001038-0x00001054
        If block 3
          Basic Block 3 0x00001056-0x0000105c
          Basic Block 4 0x0000105e-0x0000105e
        Basic Block 5 0x00001066-0x0000106c
      If/else block 6
        Basic Block 6 0x0000106e-0x00001073
        Basic Block 7 0x0000108b-0x00001090
        Basic Block 8 0x00001075-0x00001089
    Basic Block 9 0x00001097-0x0000109f
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000001000"]
  high_block_1["High block 1 · 0x0000000000001024"]
  high_block_2["High block 2 · 0x000000000000102c"]
  high_block_3["High block 3 · 0x0000000000001056"]
  high_block_4["High block 4 · 0x000000000000105e"]
  high_block_5["High block 5 · 0x0000000000001066"]
  high_block_6["High block 6 · 0x000000000000106e"]
  high_block_7["High block 7 · 0x000000000000108b"]
  high_block_8["High block 8 · 0x0000000000001075"]
  high_block_9["High block 9 · 0x0000000000001097"]
  high_block_10["High block 10 · 0x0000000000001038"]
  high_block_0 -->|"out 0 / in 0"| high_block_1
  high_block_1 -->|"out 0 / in 0"| high_block_3
  high_block_1 -->|"out 1 / in 0"| high_block_2
  high_block_2 -->|"out 0 / in 1"| high_block_3
  high_block_2 -->|"out 1 / in 0"| high_block_10
  high_block_3 -->|"out 0 / in 0"| high_block_5
  high_block_3 -->|"out 1 / in 0"| high_block_4
  high_block_4 -->|"out 0 / in 1"| high_block_5
  high_block_5 -->|"out 0 / in 0"| high_block_9
  high_block_5 -->|"out 1 / in 0"| high_block_6
  high_block_6 -->|"out 0 / in 0"| high_block_8
  high_block_6 -->|"out 1 / in 0"| high_block_7
  high_block_7 -->|"out 0 / in 2"| high_block_9
  high_block_8 -->|"out 0 / in 1"| high_block_9
  high_block_10 -->|"out 0 / in 1 · back · loop"| high_block_1
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `ram` | `0x0000000000001000` |
| 1 | `ram` | `0x0000000000001024` |
| 2 | `ram` | `0x000000000000102c` |
| 3 | `ram` | `0x0000000000001056` |
| 4 | `ram` | `0x000000000000105e` |
| 5 | `ram` | `0x0000000000001066` |
| 6 | `ram` | `0x000000000000106e` |
| 7 | `ram` | `0x000000000000108b` |
| 8 | `ram` | `0x0000000000001075` |
| 9 | `ram` | `0x0000000000001097` |
| 10 | `ram` | `0x0000000000001038` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 1 | 0 | 0 | _none_ |
| 1 | 3 | 0 | 0 | _none_ |
| 1 | 2 | 1 | 0 | _none_ |
| 2 | 3 | 0 | 1 | _none_ |
| 2 | 10 | 1 | 0 | _none_ |
| 3 | 5 | 0 | 0 | _none_ |
| 3 | 4 | 1 | 0 | _none_ |
| 4 | 5 | 0 | 1 | _none_ |
| 5 | 9 | 0 | 0 | _none_ |
| 5 | 6 | 1 | 0 | _none_ |
| 6 | 8 | 0 | 0 | _none_ |
| 6 | 7 | 1 | 0 | _none_ |
| 7 | 9 | 0 | 2 | _none_ |
| 8 | 9 | 0 | 1 | _none_ |
| 10 | 1 | 0 | 1 | back, loop |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_91["v91 · register:0x0000000000000206 · 1 bytes"]
  vn_105["v105 · ram:0x0000000000001056 · 1 bytes"]
  vn_115["v115 · unique:0x0000000000023c00 · 2 bytes"]
  vn_116["v116 · const:native_object_1 · 8 bytes"]
  vn_132["v132 · register:0x0000000000000206 · 1 bytes"]
  vn_146["v146 · ram:0x0000000000001056 · 1 bytes"]
  vn_162["v162 · register:0x0000000000000000 · 8 bytes · local_res8"]
  vn_204["v204 · register:0x0000000000000000 · 8 bytes · local_res10"]
  vn_232["v232 · ram:0x0000000000001024 · 1 bytes"]
  vn_253["v253 · register:0x0000000000000206 · 1 bytes"]
  vn_269["v269 · ram:0x0000000000001066 · 1 bytes"]
  vn_299["v299 · register:0x0000000000000206 · 1 bytes"]
  vn_313["v313 · ram:0x0000000000001097 · 1 bytes"]
  vn_332["v332 · register:0x0000000000000207 · 1 bytes"]
  vn_334["v334 · const:0x0000000000000000 · 4 bytes"]
  vn_352["v352 · ram:0x000000000000108b · 1 bytes"]
  vn_373["v373 · register:0x0000000000000008 · 8 bytes"]
  vn_403["v403 · const:native_object_1 · 8 bytes"]
  vn_406["v406 · ram:0x0000000000001097 · 1 bytes"]
  vn_460["v460 · const:native_object_1 · 8 bytes"]
  vn_463["v463 · const:0x0000000000000000 · 8 bytes"]
  vn_464["v464 · register:0x0000000000000000 · 4 bytes"]
  vn_465["v465 · register:0x0000000000000008 · 8 bytes · param_1"]
  vn_466["v466 · register:0x0000000000000010 · 8 bytes · param_2"]
  vn_467["v467 · register:0x0000000000000080 · 8 bytes · param_3"]
  vn_681["v681 · const:0x0000000000000000 · 4 bytes"]
  vn_686["v686 · const:0x0000000000000000 · 8 bytes"]
  vn_702["v702 · const:0x0000000000000000 · 8 bytes"]
  vn_706["v706 · const:0x0000000080070057 · 4 bytes"]
  vn_710["v710 · const:0x0000000000000000 · 8 bytes"]
  vn_725["v725 · const:0x0000000000000000 · 8 bytes"]
  vn_730["v730 · const:0x0000000000000000 · 2 bytes"]
  vn_734["v734 · stack:0xfffffffffffffff0 · 4 bytes · local_10"]
  vn_744["v744 · stack:0xfffffffffffffff0 · 4 bytes · local_10"]
  vn_752["v752 · stack:0x0000000000000008 · 8 bytes · local_res8"]
  vn_755["v755 · stack:0x0000000000000010 · 8 bytes · local_res10"]
  vn_758["v758 · stack:0xfffffffffffffff0 · 4 bytes · local_10"]
  vn_761["v761 · const:0x0000000000000001 · 8 bytes"]
  vn_762["v762 · const:0x0000000000000002 · 8 bytes"]
  vn_764["v764 · const:0x0000000000000001 · 8 bytes"]
  vn_765["v765 · unique:0x000000001000003c · 8 bytes · local_res8"]
  vn_766["v766 · unique:0x0000000010000044 · 8 bytes · local_res10"]
  op_20{"op 20 · copy · 0x0000000000001013"}
  vn_681 -->|in 0| op_20
  op_20 -->|out| vn_734
  op_33{"op 33 · != · 0x0000000000001024"}
  vn_755 -->|in 0| op_33
  vn_686 -->|in 1| op_33
  op_33 -->|out| vn_91
  op_38{"op 38 · goto · 0x000000000000102a"}
  vn_105 -->|in 0| op_38
  vn_91 -->|in 1| op_38
  op_42{"op 42 · load · 0x0000000000001031"}
  vn_116 -->|in 0| op_42
  vn_752 -->|in 1| op_42
  op_42 -->|out| vn_115
  op_49{"op 49 · != · 0x0000000000001034"}
  vn_115 -->|in 0| op_49
  vn_730 -->|in 1| op_49
  op_49 -->|out| vn_132
  op_54{"op 54 · goto · 0x0000000000001036"}
  vn_146 -->|in 0| op_54
  vn_132 -->|in 1| op_54
  op_75{"op 75 · - · 0x000000000000104b"}
  vn_755 -->|in 0| op_75
  vn_764 -->|in 1| op_75
  op_75 -->|out| vn_204
  op_85{"op 85 · goto · 0x0000000000001054"}
  vn_232 -->|in 0| op_85
  op_93{"op 93 · == · 0x0000000000001056"}
  vn_755 -->|in 0| op_93
  vn_702 -->|in 1| op_93
  op_93 -->|out| vn_253
  op_99{"op 99 · goto · 0x000000000000105c"}
  vn_269 -->|in 0| op_99
  vn_253 -->|in 1| op_99
  op_102{"op 102 · copy · 0x000000000000105e"}
  vn_706 -->|in 0| op_102
  op_102 -->|out| vn_744
  op_110{"op 110 · != · 0x0000000000001066"}
  vn_467 -->|in 0| op_110
  vn_710 -->|in 1| op_110
  op_110 -->|out| vn_299
  op_115{"op 115 · goto · 0x000000000000106c"}
  vn_313 -->|in 0| op_115
  vn_299 -->|in 1| op_115
  op_122{"op 122 · &lt; · 0x000000000000106e"}
  vn_758 -->|in 0| op_122
  vn_334 -->|in 1| op_122
  op_122 -->|out| vn_332
  op_129{"op 129 · goto · 0x0000000000001073"}
  vn_352 -->|in 0| op_129
  vn_332 -->|in 1| op_129
  op_137{"op 137 · - · 0x000000000000107e"}
  vn_466 -->|in 0| op_137
  vn_755 -->|in 1| op_137
  op_137 -->|out| vn_373
  op_148{"op 148 · store · 0x0000000000001086"}
  vn_403 -->|in 0| op_148
  vn_467 -->|in 1| op_148
  vn_373 -->|in 2| op_148
  op_149{"op 149 · goto · 0x0000000000001089"}
  vn_406 -->|in 0| op_149
  op_165{"op 165 · return · 0x000000000000109f"}
  vn_463 -->|in 0| op_165
  vn_464 -->|in 1| op_165
  op_170{"op 170 · store · 0x0000000000001090"}
  vn_460 -->|in 0| op_170
  vn_467 -->|in 1| op_170
  vn_725 -->|in 2| op_170
  op_175{"op 175 · copy · 0x000000000000109f"}
  vn_758 -->|in 0| op_175
  op_175 -->|out| vn_464
  op_243{"op 243 · MULTIEQUAL · 0x0000000000001024"}
  vn_765 -->|in 0| op_243
  vn_162 -->|in 1| op_243
  op_243 -->|out| vn_752
  op_244{"op 244 · MULTIEQUAL · 0x0000000000001024"}
  vn_766 -->|in 0| op_244
  vn_204 -->|in 1| op_244
  op_244 -->|out| vn_755
  op_245{"op 245 · MULTIEQUAL · 0x0000000000001066"}
  vn_734 -->|in 0| op_245
  vn_744 -->|in 1| op_245
  op_245 -->|out| vn_758
  op_246{"op 246 · + · 0x000000000000103d"}
  vn_752 -->|in 0| op_246
  vn_761 -->|in 1| op_246
  vn_762 -->|in 2| op_246
  op_246 -->|out| vn_162
  op_247{"op 247 · copy · 0x0000000000001020"}
  vn_465 -->|in 0| op_247
  op_247 -->|out| vn_765
  op_248{"op 248 · copy · 0x0000000000001020"}
  vn_466 -->|in 0| op_248
  op_248 -->|out| vn_766
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_91 varnode
  class vn_105 varnode
  class vn_115 varnode
  class vn_116 varnode
  class vn_132 varnode
  class vn_146 varnode
  class vn_162 varnode
  class vn_204 varnode
  class vn_232 varnode
  class vn_253 varnode
  class vn_269 varnode
  class vn_299 varnode
  class vn_313 varnode
  class vn_332 varnode
  class vn_334 varnode
  class vn_352 varnode
  class vn_373 varnode
  class vn_403 varnode
  class vn_406 varnode
  class vn_460 varnode
  class vn_463 varnode
  class vn_464 varnode
  class vn_465 varnode
  class vn_466 varnode
  class vn_467 varnode
  class vn_681 varnode
  class vn_686 varnode
  class vn_702 varnode
  class vn_706 varnode
  class vn_710 varnode
  class vn_725 varnode
  class vn_730 varnode
  class vn_734 varnode
  class vn_744 varnode
  class vn_752 varnode
  class vn_755 varnode
  class vn_758 varnode
  class vn_761 varnode
  class vn_762 varnode
  class vn_764 varnode
  class vn_765 varnode
  class vn_766 varnode
  class op_20 operation
  class op_33 operation
  class op_38 operation
  class op_42 operation
  class op_49 operation
  class op_54 operation
  class op_75 operation
  class op_85 operation
  class op_93 operation
  class op_99 operation
  class op_102 operation
  class op_110 operation
  class op_115 operation
  class op_122 operation
  class op_129 operation
  class op_137 operation
  class op_148 operation
  class op_149 operation
  class op_165 operation
  class op_170 operation
  class op_175 operation
  class op_243 operation
  class op_244 operation
  class op_245 operation
  class op_246 operation
  class op_247 operation
  class op_248 operation
```

- **Operations:** 27
- **Varnodes:** 42

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 20 | `0x0000000000001013` | `copy` | 0 | v681 | v734 |
| 33 | `0x0000000000001024` | `!=` | 1 | v755, v686 | v91 |
| 38 | `0x000000000000102a` | `goto` | 1 | v105, v91 | _none_ |
| 42 | `0x0000000000001031` | `load` | 2 | v116, v752 | v115 |
| 49 | `0x0000000000001034` | `!=` | 2 | v115, v730 | v132 |
| 54 | `0x0000000000001036` | `goto` | 2 | v146, v132 | _none_ |
| 75 | `0x000000000000104b` | `-` | 10 | v755, v764 | v204 |
| 85 | `0x0000000000001054` | `goto` | 10 | v232 | _none_ |
| 93 | `0x0000000000001056` | `==` | 3 | v755, v702 | v253 |
| 99 | `0x000000000000105c` | `goto` | 3 | v269, v253 | _none_ |
| 102 | `0x000000000000105e` | `copy` | 4 | v706 | v744 |
| 110 | `0x0000000000001066` | `!=` | 5 | v467, v710 | v299 |
| 115 | `0x000000000000106c` | `goto` | 5 | v313, v299 | _none_ |
| 122 | `0x000000000000106e` | `<` | 6 | v758, v334 | v332 |
| 129 | `0x0000000000001073` | `goto` | 6 | v352, v332 | _none_ |
| 137 | `0x000000000000107e` | `-` | 8 | v466, v755 | v373 |
| 148 | `0x0000000000001086` | `store` | 8 | v403, v467, v373 | _none_ |
| 149 | `0x0000000000001089` | `goto` | 8 | v406 | _none_ |
| 165 | `0x000000000000109f` | `return` | 9 | v463, v464 | _none_ |
| 170 | `0x0000000000001090` | `store` | 7 | v460, v467, v725 | _none_ |
| 175 | `0x000000000000109f` | `copy` | 9 | v758 | v464 |
| 243 | `0x0000000000001024` | `MULTIEQUAL` | 1 | v765, v162 (0<-b0/out0/in0, 1<-b10/out0/in1) | v752 |
| 244 | `0x0000000000001024` | `MULTIEQUAL` | 1 | v766, v204 (0<-b0/out0/in0, 1<-b10/out0/in1) | v755 |
| 245 | `0x0000000000001066` | `MULTIEQUAL` | 5 | v734, v744 (0<-b3/out0/in0, 1<-b4/out0/in1) | v758 |
| 246 | `0x000000000000103d` | `+` | 10 | v752, v761, v762 | v162 |
| 247 | `0x0000000000001020` | `copy` | 0 | v465 | v765 |
| 248 | `0x0000000000001020` | `copy` | 0 | v466 | v766 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v91 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 33 |
| v105 | `ram:0x0000000000001056` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v115 | `unique:0x0000000000023c00` | 2 bytes | _temporary / unnamed_ | 42 |
| v116 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v132 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 49 |
| v146 | `ram:0x0000000000001056` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v162 | `register:0x0000000000000000` | 8 bytes | local_res8 | 246 |
| v204 | `register:0x0000000000000000` | 8 bytes | local_res10 | 75 |
| v232 | `ram:0x0000000000001024` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v253 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 93 |
| v269 | `ram:0x0000000000001066` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v299 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 110 |
| v313 | `ram:0x0000000000001097` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v332 | `register:0x0000000000000207` | 1 bytes | _temporary / unnamed_ | 122 |
| v334 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v352 | `ram:0x000000000000108b` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v373 | `register:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | 137 |
| v403 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v406 | `ram:0x0000000000001097` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v460 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v463 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v464 | `register:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 175 |
| v465 | `register:0x0000000000000008` | 8 bytes | param_1 | _input / undefined_ |
| v466 | `register:0x0000000000000010` | 8 bytes | param_2 | _input / undefined_ |
| v467 | `register:0x0000000000000080` | 8 bytes | param_3 | _input / undefined_ |
| v681 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v686 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v702 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v706 | `const:0x0000000080070057` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v710 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v725 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v730 | `const:0x0000000000000000` | 2 bytes | _temporary / unnamed_ | _input / undefined_ |
| v734 | `stack:0xfffffffffffffff0` | 4 bytes | local_10 | 20 |
| v744 | `stack:0xfffffffffffffff0` | 4 bytes | local_10 | 102 |
| v752 | `stack:0x0000000000000008` | 8 bytes | local_res8 | 243 |
| v755 | `stack:0x0000000000000010` | 8 bytes | local_res10 | 244 |
| v758 | `stack:0xfffffffffffffff0` | 4 bytes | local_10 | 245 |
| v761 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v762 | `const:0x0000000000000002` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v764 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v765 | `unique:0x000000001000003c` | 8 bytes | local_res8 | 247 |
| v766 | `unique:0x0000000010000044` | 8 bytes | local_res10 | 248 |

#### Native High P-Code listing

```text
__uint64 * = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2c6)
__uint64 * = R8(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d3)
__uint64 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2ae)
__uint64 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2be)
__uint64 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2d5)
__uint64 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2fc)
__uint64 = RAX(0x0000104b:4b) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xcc)
__uint64 = RCX(0x0000107e:89) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x175)
__uint64 = RDX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d2)
__uint64 = s0x00000010(0x00001024:f4) tied mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2f3)
__uint64 = u0x10000044(0x00001020:f8) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2fe)
bool = %0x00000206:1(0x00001024:21) implied (consumed=0xff) (internal=<native-object-address>) (create=0x5b)
bool = %0x00000206:1(0x00001034:31) implied (consumed=0xff) (internal=<native-object-address>) (create=0x84)
bool = %0x00000206:1(0x00001056:5d) implied (consumed=0xff) (internal=<native-object-address>) (create=0xfd)
bool = %0x00000206:1(0x00001066:6e) implied (consumed=0xff) (internal=<native-object-address>) (create=0x12b)
bool = %0x00000207:1(0x0000106e:7a) implied (consumed=0xff) (internal=<native-object-address>) (create=0x14c)
code() = r0x00001024:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xe8)
code() = r0x00001056:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x69)
code() = r0x00001056:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x92)
code() = r0x00001066:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x10d)
code() = r0x0000108b:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x160)
code() = r0x00001097:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x139)
code() = r0x00001097:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x196)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x14e)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2a9)
int4 = #0x80070057:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2c2)
int4 = RAX:4(0x0000109f:af) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1d0)
int4 = s0xfffffffffffffff0:4(0x00001013:14) tied mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2de)
int4 = s0xfffffffffffffff0:4(0x0000105e:66) tied mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2e8)
int4 = s0xfffffffffffffff0:4(0x00001066:f5) tied mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2f6)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2f9)
int8 = #0x2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2fa)
wchar_t * = RAX(0x0000103d:f6) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa2)
wchar_t * = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d1)
wchar_t * = s0x00000008(0x00001024:f3) tied mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2f0)
wchar_t * = u0x1000003c(0x00001020:f7) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2fd)
wchar_t = #0x0:2 (consumed=0xffff) (internal=<native-object-address>) (create=0x2da)
wchar_t = u0x00023c00:2(0x00001031:2a) implied (consumed=0xffff) (internal=<native-object-address>) (create=0x73)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1cf)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x193)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1cc)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x74)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

long __cdecl StringLengthWorkerW(wchar_t * param_1,__uint64 param_2,__uint64 * param_3)

{
  wchar_t * local_res8;
  __uint64 local_res10;
  int local_10;

  local_10 = 0;
  local_res10 = param_2;
  for (local_res8 = param_1; (local_res10 != 0 && (*local_res8 != L'\0'));
      local_res8 = local_res8 + 1) {
    local_res10 = local_res10 - 1;
  }
  if (local_res10 == 0) {
    local_10 = -0x7ff8ffa9;
  }
  if (param_3 != (__uint64 *)0x0) {
    if (local_10 < 0) {
      *param_3 = 0;
    }
    else {
      *param_3 = param_2 - local_res10;
    }
  }
  return local_10;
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
__uint64 * = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2c6)
__uint64 * = R8(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d3)
__uint64 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2ae)
__uint64 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2be)
__uint64 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2d5)
__uint64 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2fc)
__uint64 = RAX(0x0000104b:4b) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xcc)
__uint64 = RCX(0x0000107e:89) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x175)
__uint64 = RDX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d2)
__uint64 = s0x00000010(0x00001024:f4) tied mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2f3)
__uint64 = u0x10000044(0x00001020:f8) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2fe)
bool = %0x00000206:1(0x00001024:21) implied (consumed=0xff) (internal=<native-object-address>) (create=0x5b)
bool = %0x00000206:1(0x00001034:31) implied (consumed=0xff) (internal=<native-object-address>) (create=0x84)
bool = %0x00000206:1(0x00001056:5d) implied (consumed=0xff) (internal=<native-object-address>) (create=0xfd)
bool = %0x00000206:1(0x00001066:6e) implied (consumed=0xff) (internal=<native-object-address>) (create=0x12b)
bool = %0x00000207:1(0x0000106e:7a) implied (consumed=0xff) (internal=<native-object-address>) (create=0x14c)
code() = r0x00001024:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xe8)
code() = r0x00001056:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x69)
code() = r0x00001056:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x92)
code() = r0x00001066:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x10d)
code() = r0x0000108b:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x160)
code() = r0x00001097:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x139)
code() = r0x00001097:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x196)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x14e)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2a9)
int4 = #0x80070057:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2c2)
int4 = RAX:4(0x0000109f:af) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1d0)
int4 = s0xfffffffffffffff0:4(0x00001013:14) tied mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2de)
int4 = s0xfffffffffffffff0:4(0x0000105e:66) tied mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2e8)
int4 = s0xfffffffffffffff0:4(0x00001066:f5) tied mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2f6)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2f9)
int8 = #0x2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2fa)
wchar_t * = RAX(0x0000103d:f6) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa2)
wchar_t * = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d1)
wchar_t * = s0x00000008(0x00001024:f3) tied mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2f0)
wchar_t * = u0x1000003c(0x00001020:f7) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2fd)
wchar_t = #0x0:2 (consumed=0xffff) (internal=<native-object-address>) (create=0x2da)
wchar_t = u0x00023c00:2(0x00001031:2a) implied (consumed=0xffff) (internal=<native-object-address>) (create=0x73)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1cf)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x193)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1cc)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x74)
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
| `0x0000000000001013` | 8 bytes | 20 | 66, 67, 68, 69, 70, 71 |
| `0x0000000000001020` | 4 bytes | 247, 248 | 75, 76, 77, 78, 79, 80, 89, 90, 91, 92, 93, 94 |
| `0x0000000000001024` | 6 bytes | 33, 243, 244 | 100, 101, 102, 103, 104, 105 |
| `0x000000000000102a` | 2 bytes | 38 | 100, 101, 102, 103, 104, 105 |
| `0x0000000000001031` | 3 bytes | 42 | 111, 112, 113, 114, 115, 116, 117, 118 |
| `0x0000000000001034` | 2 bytes | 49 | 111, 112, 113, 114, 115, 116, 117, 118 |
| `0x0000000000001036` | 2 bytes | 54 | 85, 111, 112, 113, 114, 115, 116, 117, 118 |
| `0x000000000000103d` | 4 bytes | 246 | 126, 127, 128, 129, 130, 131, 132, 133, 134, 135 |
| `0x000000000000104b` | 4 bytes | 75 | 142, 143, 144, 145, 146, 147, 148, 149, 150, 151 |
| `0x0000000000001054` | 2 bytes | 85 | _none_ |
| `0x0000000000001056` | 6 bytes | 93 | 162, 164, 166 |
| `0x000000000000105c` | 2 bytes | 99 | 158 |
| `0x000000000000105e` | 8 bytes | 102 | 173, 174, 175, 176, 177, 178 |
| `0x0000000000001066` | 6 bytes | 110, 245 | 189, 191, 201 |
| `0x000000000000106c` | 2 bytes | 115 | 185 |
| `0x000000000000106e` | 5 bytes | 122 | 212, 214, 216 |
| `0x0000000000001073` | 2 bytes | 129 | 208 |
| `0x000000000000107e` | 3 bytes | 137 | 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252 |
| `0x0000000000001086` | 3 bytes | 148 | 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252 |
| `0x0000000000001089` | 2 bytes | 149 | _none_ |
| `0x0000000000001090` | 7 bytes | 170 | 223, 224, 225, 226, 227, 228, 229, 230 |
| `0x000000000000109f` | 1 bytes | 165, 175 | 261, 262, 263, 264 |

#### Debug instruction-to-C anchors

These debugger-oriented mappings associate each instruction with one source-line anchor; they are separate from the exact native Clang/P-Code provenance above.

| Machine address | Instruction length | C markup anchor | Mapping kind |
| --- | ---: | ---: | --- |
| `0x0000000000001000` | 5 bytes | 241 | data flow |
| `0x0000000000001005` | 5 bytes | 75 | data flow |
| `0x000000000000100a` | 5 bytes | 89 | data flow |
| `0x000000000000100f` | 4 bytes | 66 | coverage |
| `0x0000000000001013` | 8 bytes | 66 | semantic |
| `0x000000000000101b` | 5 bytes | 126 | data flow |
| `0x0000000000001020` | 4 bytes | 75 | semantic |
| `0x0000000000001024` | 6 bytes | 100 | semantic |
| `0x000000000000102a` | 2 bytes | 100 | semantic |
| `0x000000000000102c` | 5 bytes | 126 | data flow |
| `0x0000000000001031` | 3 bytes | 111 | semantic |
| `0x0000000000001034` | 2 bytes | 111 | semantic |
| `0x0000000000001036` | 2 bytes | 111 | semantic |
| `0x0000000000001038` | 5 bytes | 126 | data flow |
| `0x000000000000103d` | 4 bytes | 126 | semantic |
| `0x0000000000001041` | 5 bytes | 126 | data flow |
| `0x0000000000001046` | 5 bytes | 142 | data flow |
| `0x000000000000104b` | 4 bytes | 142 | semantic |
| `0x000000000000104f` | 5 bytes | 142 | data flow |
| `0x0000000000001054` | 2 bytes | 75 | coverage |
| `0x0000000000001056` | 6 bytes | 75 | data flow |
| `0x000000000000105c` | 2 bytes | 75 | data flow |
| `0x000000000000105e` | 8 bytes | 173 | semantic |
| `0x0000000000001066` | 6 bytes | 66 | data flow |
| `0x000000000000106c` | 2 bytes | 66 | coverage |
| `0x000000000000106e` | 5 bytes | 66 | data flow |
| `0x0000000000001073` | 2 bytes | 66 | data flow |
| `0x0000000000001075` | 5 bytes | 142 | data flow |
| `0x000000000000107a` | 4 bytes | 89 | data flow |
| `0x000000000000107e` | 3 bytes | 241 | semantic |
| `0x0000000000001081` | 5 bytes | 142 | data flow |
| `0x0000000000001086` | 3 bytes | 241 | semantic |
| `0x0000000000001089` | 2 bytes | 142 | coverage |
| `0x000000000000108b` | 5 bytes | 142 | data flow |
| `0x0000000000001090` | 7 bytes | 223 | semantic |
| `0x0000000000001097` | 4 bytes | 142 | data flow |
| `0x000000000000109b` | 4 bytes | 142 | coverage |
| `0x000000000000109f` | 1 bytes | 261 | semantic |

#### Clang markup nodes

| Node | Parent | Statement | Element | Content | Selectable | Primary operation | Operation refs | Varnode | Field offset | Originating machine addresses |
| ---: | ---: | ---: | --- | --- | --- | ---: | --- | ---: | ---: | --- |
| 0 | _none_ | _none_ | function |  | no | _none_ |  | _none_ |  | _none_ |
| 1 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 2 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 3 | 0 | _none_ | funcproto |  | no | _none_ |  | _none_ |  | _none_ |
| 4 | 3 | _none_ | return_type |  | yes | _none_ |  | 464 |  | _none_ |
| 5 | 4 | _none_ | type | long | yes | _none_ |  | _none_ |  | _none_ |
| 6 | 4 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 7 | 4 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 8 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 9 | 3 | _none_ | syntax | __cdecl | yes | _none_ |  | _none_ |  | _none_ |
| 10 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 11 | 3 | _none_ | funcname | StringLengthWorkerW | yes | _none_ |  | _none_ |  | _none_ |
| 12 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 13 | 3 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 14 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 15 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 16 | 15 | _none_ | type | wchar_t * | yes | _none_ |  | _none_ |  | _none_ |
| 17 | 15 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 18 | 15 | _none_ | variable | param_1 | yes | _none_ |  | _none_ |  | _none_ |
| 19 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 20 | 3 | _none_ | syntax | , | yes | _none_ |  | _none_ |  | _none_ |
| 21 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 22 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 23 | 22 | _none_ | type | __uint64 | yes | _none_ |  | _none_ |  | _none_ |
| 24 | 22 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 25 | 22 | _none_ | variable | param_2 | yes | _none_ |  | _none_ |  | _none_ |
| 26 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 27 | 3 | _none_ | syntax | , | yes | _none_ |  | _none_ |  | _none_ |
| 28 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 29 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 30 | 29 | _none_ | type | __uint64 * | yes | _none_ |  | _none_ |  | _none_ |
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
| 41 | 40 | _none_ | type | wchar_t * | yes | _none_ |  | _none_ |  | _none_ |
| 42 | 40 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 43 | 40 | _none_ | variable | local_res8 | yes | _none_ |  | _none_ |  | _none_ |
| 44 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 45 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 46 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 47 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 48 | 47 | _none_ | type | __uint64 | yes | _none_ |  | _none_ |  | _none_ |
| 49 | 47 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 50 | 47 | _none_ | variable | local_res10 | yes | _none_ |  | _none_ |  | _none_ |
| 51 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 52 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 53 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 54 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 55 | 54 | _none_ | type | int | yes | _none_ |  | _none_ |  | _none_ |
| 56 | 54 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 57 | 54 | _none_ | variable | local_10 | yes | _none_ |  | _none_ |  | _none_ |
| 58 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 59 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 60 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 61 | 0 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 62 | 61 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 63 | 62 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 64 | 63 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 65 | 63 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 66 | 63 | 66 | statement |  | no | 20 | 20 | _none_ |  | `0x0000000000001013` |
| 67 | 66 | 66 | variable | local_10 | yes | 20 | 20 | 734 |  | `0x0000000000001013` |
| 68 | 66 | 66 | syntax |  | yes | _none_ | 20 | _none_ |  | `0x0000000000001013` |
| 69 | 66 | 66 | op | = | yes | 20 | 20 | _none_ |  | `0x0000000000001013` |
| 70 | 66 | 66 | syntax |  | yes | _none_ | 20 | _none_ |  | `0x0000000000001013` |
| 71 | 66 | 66 | variable | 0 | yes | 20 | 20 | 681 |  | `0x0000000000001013` |
| 72 | 63 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 73 | 63 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 74 | 63 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 75 | 63 | 75 | statement |  | no | 248 | 248 | _none_ |  | `0x0000000000001020` |
| 76 | 75 | 75 | variable | local_res10 | yes | 248 | 248 | 766 |  | `0x0000000000001020` |
| 77 | 75 | 75 | syntax |  | yes | _none_ | 248 | _none_ |  | `0x0000000000001020` |
| 78 | 75 | 75 | op | = | yes | 248 | 248 | _none_ |  | `0x0000000000001020` |
| 79 | 75 | 75 | syntax |  | yes | _none_ | 248 | _none_ |  | `0x0000000000001020` |
| 80 | 75 | 75 | variable | param_2 | yes | 248 | 248 | 466 |  | `0x0000000000001020` |
| 81 | 63 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 82 | 63 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 83 | 62 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 84 | 83 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 85 | 83 | _none_ | op | for | yes | 54 | 54 | _none_ |  | `0x0000000000001036` |
| 86 | 83 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 87 | 83 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 88 | 83 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 89 | 83 | 89 | statement |  | no | 247 | 247 | _none_ |  | `0x0000000000001020` |
| 90 | 89 | 89 | variable | local_res8 | yes | 247 | 247 | 765 |  | `0x0000000000001020` |
| 91 | 89 | 89 | syntax |  | yes | _none_ | 247 | _none_ |  | `0x0000000000001020` |
| 92 | 89 | 89 | op | = | yes | 247 | 247 | _none_ |  | `0x0000000000001020` |
| 93 | 89 | 89 | syntax |  | yes | _none_ | 247 | _none_ |  | `0x0000000000001020` |
| 94 | 89 | 89 | variable | param_1 | yes | 247 | 247 | 465 |  | `0x0000000000001020` |
| 95 | 83 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 96 | 83 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 97 | 83 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 98 | 83 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 99 | 83 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 100 | 83 | 100 | statement |  | no | 38 | 33, 38 | _none_ |  | `0x0000000000001024`, `0x000000000000102a` |
| 101 | 100 | 100 | variable | local_res10 | yes | 33 | 33, 38 | 755 |  | `0x0000000000001024`, `0x000000000000102a` |
| 102 | 100 | 100 | syntax |  | yes | _none_ | 33, 38 | _none_ |  | `0x0000000000001024`, `0x000000000000102a` |
| 103 | 100 | 100 | op | != | yes | 33 | 33, 38 | _none_ |  | `0x0000000000001024`, `0x000000000000102a` |
| 104 | 100 | 100 | syntax |  | yes | _none_ | 33, 38 | _none_ |  | `0x0000000000001024`, `0x000000000000102a` |
| 105 | 100 | 100 | variable | 0 | yes | 33 | 33, 38 | 686 |  | `0x0000000000001024`, `0x000000000000102a` |
| 106 | 83 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 107 | 83 | _none_ | op | && | yes | _none_ |  | _none_ |  | _none_ |
| 108 | 83 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 109 | 83 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 110 | 83 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 111 | 83 | 111 | statement |  | no | 54 | 42, 49, 54 | _none_ |  | `0x0000000000001031`, `0x0000000000001034`, `0x0000000000001036` |
| 112 | 111 | 111 | op | * | yes | 42 | 42, 49, 54 | _none_ |  | `0x0000000000001031`, `0x0000000000001034`, `0x0000000000001036` |
| 113 | 111 | 111 | syntax |  | yes | _none_ | 42, 49, 54 | _none_ |  | `0x0000000000001031`, `0x0000000000001034`, `0x0000000000001036` |
| 114 | 111 | 111 | variable | local_res8 | yes | 42 | 42, 49, 54 | 752 |  | `0x0000000000001031`, `0x0000000000001034`, `0x0000000000001036` |
| 115 | 111 | 111 | syntax |  | yes | _none_ | 42, 49, 54 | _none_ |  | `0x0000000000001031`, `0x0000000000001034`, `0x0000000000001036` |
| 116 | 111 | 111 | op | != | yes | 49 | 42, 49, 54 | _none_ |  | `0x0000000000001031`, `0x0000000000001034`, `0x0000000000001036` |
| 117 | 111 | 111 | syntax |  | yes | _none_ | 42, 49, 54 | _none_ |  | `0x0000000000001031`, `0x0000000000001034`, `0x0000000000001036` |
| 118 | 111 | 111 | variable | L'\0' | yes | 49 | 42, 49, 54 | 730 |  | `0x0000000000001031`, `0x0000000000001034`, `0x0000000000001036` |
| 119 | 83 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 120 | 83 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 121 | 83 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 122 | 83 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 123 | 83 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 124 | 83 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 125 | 83 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 126 | 83 | 126 | statement |  | no | 246 | 246 | _none_ |  | `0x000000000000103d` |
| 127 | 126 | 126 | variable | local_res8 | yes | 246 | 246 | 162 |  | `0x000000000000103d` |
| 128 | 126 | 126 | syntax |  | yes | _none_ | 246 | _none_ |  | `0x000000000000103d` |
| 129 | 126 | 126 | op | = | yes | 246 | 246 | _none_ |  | `0x000000000000103d` |
| 130 | 126 | 126 | syntax |  | yes | _none_ | 246 | _none_ |  | `0x000000000000103d` |
| 131 | 126 | 126 | variable | local_res8 | yes | 246 | 246 | 752 |  | `0x000000000000103d` |
| 132 | 126 | 126 | syntax |  | yes | _none_ | 246 | _none_ |  | `0x000000000000103d` |
| 133 | 126 | 126 | op | + | yes | 246 | 246 | _none_ |  | `0x000000000000103d` |
| 134 | 126 | 126 | syntax |  | yes | _none_ | 246 | _none_ |  | `0x000000000000103d` |
| 135 | 126 | 126 | variable | 1 | yes | 246 | 246 | 761 |  | `0x000000000000103d` |
| 136 | 83 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 137 | 83 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 138 | 83 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 139 | 83 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 140 | 83 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 141 | 140 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 142 | 140 | 142 | statement |  | no | 75 | 75 | _none_ |  | `0x000000000000104b` |
| 143 | 142 | 142 | variable | local_res10 | yes | 75 | 75 | 204 |  | `0x000000000000104b` |
| 144 | 142 | 142 | syntax |  | yes | _none_ | 75 | _none_ |  | `0x000000000000104b` |
| 145 | 142 | 142 | op | = | yes | 75 | 75 | _none_ |  | `0x000000000000104b` |
| 146 | 142 | 142 | syntax |  | yes | _none_ | 75 | _none_ |  | `0x000000000000104b` |
| 147 | 142 | 142 | variable | local_res10 | yes | 75 | 75 | 755 |  | `0x000000000000104b` |
| 148 | 142 | 142 | syntax |  | yes | _none_ | 75 | _none_ |  | `0x000000000000104b` |
| 149 | 142 | 142 | op | - | yes | 75 | 75 | _none_ |  | `0x000000000000104b` |
| 150 | 142 | 142 | syntax |  | yes | _none_ | 75 | _none_ |  | `0x000000000000104b` |
| 151 | 142 | 142 | variable | 1 | yes | 75 | 75 | 764 |  | `0x000000000000104b` |
| 152 | 140 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 153 | 140 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 154 | 83 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 155 | 83 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 156 | 62 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 157 | 156 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 158 | 156 | _none_ | op | if | yes | 99 | 99 | _none_ |  | `0x000000000000105c` |
| 159 | 156 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 160 | 156 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 161 | 156 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 162 | 156 | _none_ | variable | local_res10 | yes | 93 | 93 | 755 |  | `0x0000000000001056` |
| 163 | 156 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 164 | 156 | _none_ | op | == | yes | 93 | 93 | _none_ |  | `0x0000000000001056` |
| 165 | 156 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 166 | 156 | _none_ | variable | 0 | yes | 93 | 93 | 702 |  | `0x0000000000001056` |
| 167 | 156 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 168 | 156 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 169 | 156 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 170 | 156 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 171 | 156 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 172 | 171 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 173 | 171 | 173 | statement |  | no | 102 | 102 | _none_ |  | `0x000000000000105e` |
| 174 | 173 | 173 | variable | local_10 | yes | 102 | 102 | 744 |  | `0x000000000000105e` |
| 175 | 173 | 173 | syntax |  | yes | _none_ | 102 | _none_ |  | `0x000000000000105e` |
| 176 | 173 | 173 | op | = | yes | 102 | 102 | _none_ |  | `0x000000000000105e` |
| 177 | 173 | 173 | syntax |  | yes | _none_ | 102 | _none_ |  | `0x000000000000105e` |
| 178 | 173 | 173 | variable | -0x7ff8ffa9 | yes | 102 | 102 | 706 |  | `0x000000000000105e` |
| 179 | 171 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 180 | 171 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 181 | 156 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 182 | 156 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 183 | 62 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 184 | 62 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 185 | 62 | _none_ | op | if | yes | 115 | 115 | _none_ |  | `0x000000000000106c` |
| 186 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 187 | 62 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 188 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 189 | 62 | _none_ | variable | param_3 | yes | 110 | 110 | 467 |  | `0x0000000000001066` |
| 190 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 191 | 62 | _none_ | op | != | yes | 110 | 110 | _none_ |  | `0x0000000000001066` |
| 192 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 193 | 62 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 194 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 195 | 62 | _none_ | type | __uint64 * | yes | _none_ |  | _none_ |  | _none_ |
| 196 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 197 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 198 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 199 | 62 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 200 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 201 | 62 | _none_ | variable | 0x0 | yes | 110 | 110 | 710 |  | `0x0000000000001066` |
| 202 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 203 | 62 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 204 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 205 | 62 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 206 | 62 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 207 | 206 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 208 | 206 | _none_ | op | if | yes | 129 | 129 | _none_ |  | `0x0000000000001073` |
| 209 | 206 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 210 | 206 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 211 | 206 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 212 | 206 | _none_ | variable | local_10 | yes | 122 | 122 | 758 |  | `0x000000000000106e` |
| 213 | 206 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 214 | 206 | _none_ | op | < | yes | 122 | 122 | _none_ |  | `0x000000000000106e` |
| 215 | 206 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 216 | 206 | _none_ | variable | 0 | yes | 122 | 122 | 334 |  | `0x000000000000106e` |
| 217 | 206 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 218 | 206 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 219 | 206 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 220 | 206 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 221 | 206 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 222 | 221 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 223 | 221 | 223 | statement |  | no | 170 | 170 | _none_ |  | `0x0000000000001090` |
| 224 | 223 | 223 | op | * | yes | 170 | 170 | _none_ |  | `0x0000000000001090` |
| 225 | 223 | 223 | syntax |  | yes | _none_ | 170 | _none_ |  | `0x0000000000001090` |
| 226 | 223 | 223 | variable | param_3 | yes | 170 | 170 | 467 |  | `0x0000000000001090` |
| 227 | 223 | 223 | syntax |  | yes | _none_ | 170 | _none_ |  | `0x0000000000001090` |
| 228 | 223 | 223 | op | = | yes | 170 | 170 | _none_ |  | `0x0000000000001090` |
| 229 | 223 | 223 | syntax |  | yes | _none_ | 170 | _none_ |  | `0x0000000000001090` |
| 230 | 223 | 223 | variable | 0 | yes | 170 | 170 | 725 |  | `0x0000000000001090` |
| 231 | 221 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 232 | 221 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 233 | 206 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 234 | 206 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 235 | 206 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 236 | 206 | _none_ | syntax | else | yes | _none_ |  | _none_ |  | _none_ |
| 237 | 206 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 238 | 206 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 239 | 206 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 240 | 239 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 241 | 239 | 241 | statement |  | no | 148 | 137, 148 | _none_ |  | `0x000000000000107e`, `0x0000000000001086` |
| 242 | 241 | 241 | op | * | yes | 148 | 137, 148 | _none_ |  | `0x000000000000107e`, `0x0000000000001086` |
| 243 | 241 | 241 | syntax |  | yes | _none_ | 137, 148 | _none_ |  | `0x000000000000107e`, `0x0000000000001086` |
| 244 | 241 | 241 | variable | param_3 | yes | 148 | 137, 148 | 467 |  | `0x000000000000107e`, `0x0000000000001086` |
| 245 | 241 | 241 | syntax |  | yes | _none_ | 137, 148 | _none_ |  | `0x000000000000107e`, `0x0000000000001086` |
| 246 | 241 | 241 | op | = | yes | 148 | 137, 148 | _none_ |  | `0x000000000000107e`, `0x0000000000001086` |
| 247 | 241 | 241 | syntax |  | yes | _none_ | 137, 148 | _none_ |  | `0x000000000000107e`, `0x0000000000001086` |
| 248 | 241 | 241 | variable | param_2 | yes | 137 | 137, 148 | 466 |  | `0x000000000000107e`, `0x0000000000001086` |
| 249 | 241 | 241 | syntax |  | yes | _none_ | 137, 148 | _none_ |  | `0x000000000000107e`, `0x0000000000001086` |
| 250 | 241 | 241 | op | - | yes | 137 | 137, 148 | _none_ |  | `0x000000000000107e`, `0x0000000000001086` |
| 251 | 241 | 241 | syntax |  | yes | _none_ | 137, 148 | _none_ |  | `0x000000000000107e`, `0x0000000000001086` |
| 252 | 241 | 241 | variable | local_res10 | yes | 137 | 137, 148 | 755 |  | `0x000000000000107e`, `0x0000000000001086` |
| 253 | 239 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 254 | 239 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 255 | 206 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 256 | 206 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 257 | 62 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 258 | 62 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 259 | 61 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 260 | 259 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 261 | 259 | 261 | statement |  | no | 165 | 165, 175 | _none_ |  | `0x000000000000109f` |
| 262 | 261 | 261 | op | return | yes | 165 | 165, 175 | _none_ |  | `0x000000000000109f` |
| 263 | 261 | 261 | syntax |  | yes | _none_ | 165, 175 | _none_ |  | `0x000000000000109f` |
| 264 | 261 | 261 | variable | local_10 | yes | 175 | 165, 175 | 758 |  | `0x000000000000109f` |
| 265 | 259 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 266 | 259 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 267 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 268 | 0 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 269 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 270 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |

#### Raw Clang markup

```xml

<function>
  <syntax></syntax>
  <break indent="0"/>
  <funcproto>
    <return_type varref="0x1d0">
      <type color="0x2" id="0xc0feab7b6c91c567">long</type>
      <syntax></syntax>
      <syntax></syntax>
    </return_type>
    <syntax> </syntax>
    <syntax color="0x0">__cdecl</syntax>
    <syntax> </syntax>
    <funcname color="0x3">StringLengthWorkerW</funcname>
    <syntax></syntax>
    <syntax open="82">(</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000000">
      <type color="0x2" id="0xe36861725f7458ad">wchar_t *</type>
      <syntax> </syntax>
      <variable color="0x6">param_1</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000001">
      <type color="0x2" id="0xdfa120c290219daf">__uint64</type>
      <syntax> </syntax>
      <variable color="0x6">param_2</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000002">
      <type color="0x2" id="0xe0c290219daf7fcb">__uint64 *</type>
      <syntax> </syntax>
      <variable color="0x6">param_3</variable>
    </vardecl>
    <syntax></syntax>
    <syntax close="82">)</syntax>
  </funcproto>
  <break indent="0"/>
  <syntax></syntax>
  <break indent="0"/>
  <syntax>{</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000000b">
    <type color="0x2" id="0xe36861725f7458ad">wchar_t *</type>
    <syntax> </syntax>
    <variable color="0x4">local_res8</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000000c">
    <type color="0x2" id="0xdfa120c290219daf">__uint64</type>
    <syntax> </syntax>
    <variable color="0x4">local_res10</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000000a">
    <type color="0x2" id="0xc00000fe2e3c3bdf">int</type>
    <syntax> </syntax>
    <variable color="0x4">local_10</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <block blockref="0">
    <block blockref="0">
      <block blockref="0">
        <syntax></syntax>
        <break indent="2"/>
        <statement opref="0x14">
          <variable color="0x4" varref="0x2de" opref="0x14">local_10</variable>
          <syntax> </syntax>
          <op opref="0x14">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x2a9" opref="0x14">0</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="2"/>
        <statement opref="0xf8">
          <variable color="0x4" varref="0x2fe" opref="0xf8">local_res10</variable>
          <syntax> </syntax>
          <op opref="0xf8">=</op>
          <syntax> </syntax>
          <variable color="0x6" varref="0x1d2" opref="0xf8">param_2</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <block blockref="1">
        <break indent="2"/>
        <op color="0x0" opref="0x36">for</op>
        <syntax> </syntax>
        <syntax open="104">(</syntax>
        <syntax></syntax>
        <statement opref="0xf7">
          <variable color="0x4" varref="0x2fd" opref="0xf7">local_res8</variable>
          <syntax> </syntax>
          <op opref="0xf7">=</op>
          <syntax> </syntax>
          <variable color="0x6" varref="0x1d1" opref="0xf7">param_1</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <syntax> </syntax>
        <syntax open="107">(</syntax>
        <syntax></syntax>
        <statement opref="0x26">
          <variable color="0x4" varref="0x2f3" opref="0x21">local_res10</variable>
          <syntax> </syntax>
          <op opref="0x21">!=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x2ae" opref="0x21">0</variable>
        </statement>
        <syntax> </syntax>
        <op>&amp;&amp;</op>
        <syntax> </syntax>
        <syntax open="111">(</syntax>
        <syntax></syntax>
        <statement opref="0x36">
          <op opref="0x2a">*</op>
          <syntax></syntax>
          <variable color="0x4" varref="0x2f0" opref="0x2a">local_res8</variable>
          <syntax> </syntax>
          <op opref="0x31">!=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x2da" opref="0x31">L&apos;\0&apos;</variable>
        </statement>
        <syntax></syntax>
        <syntax close="111">)</syntax>
        <syntax></syntax>
        <syntax close="107">)</syntax>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="6"/>
        <statement opref="0xf6">
          <variable color="0x4" varref="0xa2" opref="0xf6">local_res8</variable>
          <syntax> </syntax>
          <op opref="0xf6">=</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x2f0" opref="0xf6">local_res8</variable>
          <syntax> </syntax>
          <op opref="0xf6">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x2f9" opref="0xf6">1</variable>
        </statement>
        <syntax></syntax>
        <syntax close="104">)</syntax>
        <syntax> </syntax>
        <syntax>{</syntax>
        <block blockref="10">
          <break indent="4"/>
          <statement opref="0x4b">
            <variable color="0x4" varref="0xcc" opref="0x4b">local_res10</variable>
            <syntax> </syntax>
            <op opref="0x4b">=</op>
            <syntax> </syntax>
            <variable color="0x4" varref="0x2f3" opref="0x4b">local_res10</variable>
            <syntax> </syntax>
            <op opref="0x4b">-</op>
            <syntax> </syntax>
            <variable color="0x5" varref="0x2fc" opref="0x4b">1</variable>
          </statement>
          <syntax></syntax>
          <syntax>;</syntax>
        </block>
        <break indent="2"/>
        <syntax>}</syntax>
      </block>
      <block blockref="3">
        <break indent="2"/>
        <op color="0x0" opref="0x63">if</op>
        <syntax> </syntax>
        <syntax open="125">(</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x2f3" opref="0x5d">local_res10</variable>
        <syntax> </syntax>
        <op opref="0x5d">==</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x2be" opref="0x5d">0</variable>
        <syntax></syntax>
        <syntax close="125">)</syntax>
        <syntax> </syntax>
        <syntax>{</syntax>
        <block blockref="4">
          <break indent="4"/>
          <statement opref="0x66">
            <variable color="0x4" varref="0x2e8" opref="0x66">local_10</variable>
            <syntax> </syntax>
            <op opref="0x66">=</op>
            <syntax> </syntax>
            <variable color="0x5" varref="0x2c2" opref="0x66">-0x7ff8ffa9</variable>
          </statement>
          <syntax></syntax>
          <syntax>;</syntax>
        </block>
        <break indent="2"/>
        <syntax>}</syntax>
      </block>
      <block blockref="5"/>
      <break indent="2"/>
      <op color="0x0" opref="0x73">if</op>
      <syntax> </syntax>
      <syntax open="132">(</syntax>
      <syntax></syntax>
      <variable color="0x6" varref="0x1d3" opref="0x6e">param_3</variable>
      <syntax> </syntax>
      <op opref="0x6e">!=</op>
      <syntax> </syntax>
      <syntax open="135">(</syntax>
      <syntax></syntax>
      <type color="0x2" id="0xe0c290219daf7fcb">__uint64 *</type>
      <syntax></syntax>
      <syntax></syntax>
      <syntax></syntax>
      <syntax close="135">)</syntax>
      <syntax></syntax>
      <variable color="0x5" varref="0x2c6" opref="0x6e">0x0</variable>
      <syntax></syntax>
      <syntax close="132">)</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="6">
        <break indent="4"/>
        <op color="0x0" opref="0x81">if</op>
        <syntax> </syntax>
        <syntax open="139">(</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x2f6" opref="0x7a">local_10</variable>
        <syntax> </syntax>
        <op opref="0x7a">&lt;</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x14e" opref="0x7a">0</variable>
        <syntax></syntax>
        <syntax close="139">)</syntax>
        <syntax> </syntax>
        <syntax>{</syntax>
        <block blockref="7">
          <break indent="6"/>
          <statement opref="0xaa">
            <op opref="0xaa">*</op>
            <syntax></syntax>
            <variable color="0x6" varref="0x1d3" opref="0xaa">param_3</variable>
            <syntax> </syntax>
            <op opref="0xaa">=</op>
            <syntax> </syntax>
            <variable color="0x5" varref="0x2d5" opref="0xaa">0</variable>
          </statement>
          <syntax></syntax>
          <syntax>;</syntax>
        </block>
        <break indent="4"/>
        <syntax>}</syntax>
        <break indent="4"/>
        <syntax color="0x0">else</syntax>
        <syntax> </syntax>
        <syntax>{</syntax>
        <block blockref="8">
          <break indent="6"/>
          <statement opref="0x94">
            <op opref="0x94">*</op>
            <syntax></syntax>
            <variable color="0x6" varref="0x1d3" opref="0x94">param_3</variable>
            <syntax> </syntax>
            <op opref="0x94">=</op>
            <syntax> </syntax>
            <variable color="0x6" varref="0x1d2" opref="0x89">param_2</variable>
            <syntax> </syntax>
            <op opref="0x89">-</op>
            <syntax> </syntax>
            <variable color="0x4" varref="0x2f3" opref="0x89">local_res10</variable>
          </statement>
          <syntax></syntax>
          <syntax>;</syntax>
        </block>
        <break indent="4"/>
        <syntax>}</syntax>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
    </block>
    <block blockref="9">
      <break indent="2"/>
      <statement opref="0xa5">
        <op color="0x0" opref="0xa5">return</op>
        <syntax> </syntax>
        <variable color="0x4" varref="0x2f6" opref="0xaf">local_10</variable>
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

