# Real-Binary Decompiler Function Report

> Complete machine-code fixtures passed through the compiled x86-64 SLEIGH language and native decompiler. This report preserves the decoder input, low P-Code, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `Example7MallocEndToEnd`
- **Input format:** bounded function bytes; mapped SLEIGH read-ahead padding is excluded
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; input bytes, decoded addresses, and low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## Example7MallocEndToEnd

> Example 7: the complete Visual Studio malloc function. The current native model represents HeapAlloc as an indirect call and recovers an int8 result rather than the LPVOID shown in TEST/dec_code_examples/7.md.

### Overview

| Fact | Value |
| --- | --- |
| Function | `Example7MallocEndToEnd` |
| Entry | `0x000000014170f4e8` |
| Function interval (end exclusive) | `[0x000000014170f4e8, 0x000000014170f59e)` |
| Input size | 182 bytes |
| Decoded instructions | 47 |
| SLEIGH P-Code operations | 176 |
| Native SSA operations / Varnodes | 93 / 155 |
| CFG blocks | 13 |
| Decoder context | addrsize=2, opsize=1, rexprefix=0, longMode=1 |
| C output size | 838 characters |

### INPUT

#### Decoder and bounded function image

- **Processor language:** `x86-64.sla`
- **SLEIGH context:** addrsize=2, opsize=1, rexprefix=0, longMode=1
- **Code entry:** `0x000000014170f4e8`
- **Mapped input bytes:** 182 (the function's bounded range)

### Exact function bytes

The bytes below are the bounded function image supplied to the decoder; read-ahead padding is excluded.

0x000000014170f4e8  48 89 5c 24 08 48 89 74 24 10 57 48 83 ec 20 48
0x000000014170f4f8  8b d9 48 83 f9 e0 77 7c bf 01 00 00 00 48 85 c9
0x000000014170f508  48 0f 45 f9 48 8b 0d f5 93 5d 01 48 85 c9 75 20
0x000000014170f518  e8 e3 54 00 00 b9 1e 00 00 00 e8 4d 55 00 00 b9
0x000000014170f528  ff 00 00 00 e8 b3 1d 00 00 48 8b 0d d0 93 5d 01
0x000000014170f538  4c 8b c7 33 d2 ff 15 e5 6d 07 00 48 8b f0 48 85
0x000000014170f548  c0 75 2c 39 05 ef 9e 5d 01 74 0e 48 8b cb e8 a5
0x000000014170f558  f5 00 00 85 c0 74 0d eb ab e8 9e 1a 00 00 c7 00
0x000000014170f568  0c 00 00 00 e8 93 1a 00 00 c7 00 0c 00 00 00 48
0x000000014170f578  8b c6 eb 12 e8 7f f5 00 00 e8 7e 1a 00 00 c7 00
0x000000014170f588  0c 00 00 00 33 c0 48 8b 5c 24 30 48 8b 74 24 38
0x000000014170f598  48 83 c4 20 5f c3

### SLEIGH assembly listing

| Address | Length | Bytes | Instruction | Low P-Code ops | Flow |
| --- | ---: | --- | --- | ---: | --- |
| `0x000000014170f4e8` | 5 | `48 89 5c 24 08` | `MOV qword ptr [RSP + 0x8],RBX` | 3 | sequential |
| `0x000000014170f4ed` | 5 | `48 89 74 24 10` | `MOV qword ptr [RSP + 0x10],RSI` | 3 | sequential |
| `0x000000014170f4f2` | 1 | `57` | `PUSH RDI` | 3 | sequential |
| `0x000000014170f4f3` | 4 | `48 83 ec 20` | `SUB RSP,0x20` | 9 | sequential |
| `0x000000014170f4f7` | 3 | `48 8b d9` | `MOV RBX,RCX` | 1 | sequential |
| `0x000000014170f4fa` | 4 | `48 83 f9 e0` | `CMP RCX,-0x20` | 10 | sequential |
| `0x000000014170f4fe` | 2 | `77 7c` | `JA 0x14170f57c` | 3 | conditional branch → 0x000000014170f57c |
| `0x000000014170f500` | 5 | `bf 01 00 00 00` | `MOV EDI,0x1` | 1 | sequential |
| `0x000000014170f505` | 3 | `48 85 c9` | `TEST RCX,RCX` | 9 | sequential |
| `0x000000014170f508` | 4 | `48 0f 45 f9` | `CMOVNZ RDI,RCX` | 5 | conditional branch → 0x000000014170f50c |
| `0x000000014170f50c` | 7 | `48 8b 0d f5 93 5d 01` | `MOV RCX,qword ptr [0x142ce8908]` | 1 | sequential |
| `0x000000014170f513` | 3 | `48 85 c9` | `TEST RCX,RCX` | 9 | sequential |
| `0x000000014170f516` | 2 | `75 20` | `JNZ 0x14170f538` | 2 | conditional branch → 0x000000014170f538 |
| `0x000000014170f518` | 5 | `e8 e3 54 00 00` | `CALL 0x141714a00` | 3 | call → 0x0000000141714a00 |
| `0x000000014170f51d` | 5 | `b9 1e 00 00 00` | `MOV ECX,0x1e` | 1 | sequential |
| `0x000000014170f522` | 5 | `e8 4d 55 00 00` | `CALL 0x141714a74` | 3 | call → 0x0000000141714a74 |
| `0x000000014170f527` | 5 | `b9 ff 00 00 00` | `MOV ECX,0xff` | 1 | sequential |
| `0x000000014170f52c` | 5 | `e8 b3 1d 00 00` | `CALL 0x1417112e4` | 3 | call → 0x00000001417112e4 |
| `0x000000014170f531` | 7 | `48 8b 0d d0 93 5d 01` | `MOV RCX,qword ptr [0x142ce8908]` | 1 | sequential |
| `0x000000014170f538` | 3 | `4c 8b c7` | `MOV R8,RDI` | 1 | sequential |
| `0x000000014170f53b` | 2 | `33 d2` | `XOR EDX,EDX` | 10 | sequential |
| `0x000000014170f53d` | 6 | `ff 15 e5 6d 07 00` | `CALL qword ptr [0x141786328]` | 4 | indirect call (target unresolved) |
| `0x000000014170f543` | 3 | `48 8b f0` | `MOV RSI,RAX` | 1 | sequential |
| `0x000000014170f546` | 3 | `48 85 c0` | `TEST RAX,RAX` | 9 | sequential |
| `0x000000014170f549` | 2 | `75 2c` | `JNZ 0x14170f577` | 2 | conditional branch → 0x000000014170f577 |
| `0x000000014170f54b` | 6 | `39 05 ef 9e 5d 01` | `CMP dword ptr [0x142ce9440],EAX` | 10 | sequential |
| `0x000000014170f551` | 2 | `74 0e` | `JZ 0x14170f561` | 1 | conditional branch → 0x000000014170f561 |
| `0x000000014170f553` | 3 | `48 8b cb` | `MOV RCX,RBX` | 1 | sequential |
| `0x000000014170f556` | 5 | `e8 a5 f5 00 00` | `CALL 0x14171eb00` | 3 | call → 0x000000014171eb00 |
| `0x000000014170f55b` | 2 | `85 c0` | `TEST EAX,EAX` | 9 | sequential |
| `0x000000014170f55d` | 2 | `74 0d` | `JZ 0x14170f56c` | 1 | conditional branch → 0x000000014170f56c |
| `0x000000014170f55f` | 2 | `eb ab` | `JMP 0x14170f50c` | 1 | branch → 0x000000014170f50c; terminal |
| `0x000000014170f561` | 5 | `e8 9e 1a 00 00` | `CALL 0x141711004` | 3 | call → 0x0000000141711004 |
| `0x000000014170f566` | 6 | `c7 00 0c 00 00 00` | `MOV dword ptr [RAX],0xc` | 2 | sequential |
| `0x000000014170f56c` | 5 | `e8 93 1a 00 00` | `CALL 0x141711004` | 3 | call → 0x0000000141711004 |
| `0x000000014170f571` | 6 | `c7 00 0c 00 00 00` | `MOV dword ptr [RAX],0xc` | 2 | sequential |
| `0x000000014170f577` | 3 | `48 8b c6` | `MOV RAX,RSI` | 1 | sequential |
| `0x000000014170f57a` | 2 | `eb 12` | `JMP 0x14170f58e` | 1 | branch → 0x000000014170f58e; terminal |
| `0x000000014170f57c` | 5 | `e8 7f f5 00 00` | `CALL 0x14171eb00` | 3 | call → 0x000000014171eb00 |
| `0x000000014170f581` | 5 | `e8 7e 1a 00 00` | `CALL 0x141711004` | 3 | call → 0x0000000141711004 |
| `0x000000014170f586` | 6 | `c7 00 0c 00 00 00` | `MOV dword ptr [RAX],0xc` | 2 | sequential |
| `0x000000014170f58c` | 2 | `33 c0` | `XOR EAX,EAX` | 10 | sequential |
| `0x000000014170f58e` | 5 | `48 8b 5c 24 30` | `MOV RBX,qword ptr [RSP + 0x30]` | 3 | sequential |
| `0x000000014170f593` | 5 | `48 8b 74 24 38` | `MOV RSI,qword ptr [RSP + 0x38]` | 3 | sequential |
| `0x000000014170f598` | 4 | `48 83 c4 20` | `ADD RSP,0x20` | 9 | sequential |
| `0x000000014170f59c` | 1 | `5f` | `POP RDI` | 4 | sequential |
| `0x000000014170f59d` | 1 | `c3` | `RET` | 3 | return; terminal |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | void * |
| Calling convention | __cdecl |
| Full prototype | void * __cdecl (size_t _Size @ register:0x0000000000000008:8) → register:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| _Size | size_t | `register:0x0000000000000008:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| local_res8 | undefined8 | `stack:0x0000000000000008:8` | 0 | no |
| local_res10 | undefined8 | `stack:0x0000000000000010:8` | 0 | no |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| size_t | 8 bytes | unsigned integer | true | _no additional definition_ |
| void | 1 bytes | void | true | _no additional definition_ |
| void * | 8 bytes | pointer | true | Element type: void |
| undefined8 | _description unavailable_ | _unclassified_ |  | _Type provider returned no matching record._ |

## Low P-Code (SLEIGH output)

This is the complete low-level P-Code materialized from the supplied instruction bytes before native high-level analysis.

```text
0
Basic Block 0 0x00014170f4e8-0x00014170f4fe
0x00014170f4e8:0:	u0x00009d00(0x00014170f4e8:0) = #0x8 + RSP(free)
0x00014170f4e8:1:	u0x0000d500(0x00014170f4e8:1) = RBX(free)
0x00014170f4e8:2:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x00014170f4ed:3:	u0x00009d00(0x00014170f4ed:3) = #0x10 + RSP(free)
0x00014170f4ed:4:	u0x0000d500(0x00014170f4ed:4) = %0x00000030(free)
0x00014170f4ed:5:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x00014170f4f2:6:	u0x0004f900(0x00014170f4f2:6) = %0x00000038(free)
0x00014170f4f2:7:	RSP(0x00014170f4f2:7) = RSP(free) - #0x8
0x00014170f4f2:8:	*(ram,RSP(free)) = u0x0004f900(free)
0x00014170f4f3:9:	%0x00000200:1(0x00014170f4f3:9) = RSP(free) < #0x20
0x00014170f4f3:a:	%0x0000020b:1(0x00014170f4f3:a) = SBORROW8(RSP(free),#0x20)
0x00014170f4f3:b:	RSP(0x00014170f4f3:b) = RSP(free) - #0x20
0x00014170f4f3:c:	%0x00000207:1(0x00014170f4f3:c) = RSP(free) s< #0x0
0x00014170f4f3:d:	%0x00000206:1(0x00014170f4f3:d) = RSP(free) == #0x0
0x00014170f4f3:e:	u0x00058300(0x00014170f4f3:e) = RSP(free) & #0xff
0x00014170f4f3:f:	u0x00058400:1(0x00014170f4f3:f) = POPCOUNT(u0x00058300(free))
0x00014170f4f3:10:	u0x00058500:1(0x00014170f4f3:10) = u0x00058400:1(free) & #0x1:1
0x00014170f4f3:11:	%0x00000202:1(0x00014170f4f3:11) = u0x00058500:1(free) == #0x0:1
0x00014170f4f7:12:	RBX(0x00014170f4f7:12) = RCX(free)
0x00014170f4fa:13:	u0x00078e00(0x00014170f4fa:13) = RCX(free)
0x00014170f4fa:14:	%0x00000200:1(0x00014170f4fa:14) = u0x00078e00(free) < #0xffffffffffffffe0
0x00014170f4fa:15:	%0x0000020b:1(0x00014170f4fa:15) = SBORROW8(u0x00078e00(free),#0xffffffffffffffe0)
0x00014170f4fa:16:	u0x00079000(0x00014170f4fa:16) = u0x00078e00(free) - #0xffffffffffffffe0
0x00014170f4fa:17:	%0x00000207:1(0x00014170f4fa:17) = u0x00079000(free) s< #0x0
0x00014170f4fa:18:	%0x00000206:1(0x00014170f4fa:18) = u0x00079000(free) == #0x0
0x00014170f4fa:19:	u0x00058300(0x00014170f4fa:19) = u0x00079000(free) & #0xff
0x00014170f4fa:1a:	u0x00058400:1(0x00014170f4fa:1a) = POPCOUNT(u0x00058300(free))
0x00014170f4fa:1b:	u0x00058500:1(0x00014170f4fa:1b) = u0x00058400:1(free) & #0x1:1
0x00014170f4fa:1c:	%0x00000202:1(0x00014170f4fa:1c) = u0x00058500:1(free) == #0x0:1
0x00014170f4fe:1d:	u0x00025200:1(0x00014170f4fe:1d) = %0x00000200:1(free) || %0x00000206:1(free)
0x00014170f4fe:1e:	u0x00025400:1(0x00014170f4fe:1e) = ! u0x00025200:1(free)
0x00014170f4fe:1f:	goto Block_0:0x00014170f57c if (u0x00025400:1(free) != 0) else Block_0:0x00014170f500
Basic Block 0 0x00014170f500-0x00014170f508
0x00014170f500:20:	%0x00000038(0x00014170f500:20) = #0x1
0x00014170f505:21:	%0x00000200:1(0x00014170f505:21) = #0x0:1
0x00014170f505:22:	%0x0000020b:1(0x00014170f505:22) = #0x0:1
0x00014170f505:23:	u0x000d3500(0x00014170f505:23) = RCX(free) & RCX(free)
0x00014170f505:24:	%0x00000207:1(0x00014170f505:24) = u0x000d3500(free) s< #0x0
0x00014170f505:25:	%0x00000206:1(0x00014170f505:25) = u0x000d3500(free) == #0x0
0x00014170f505:26:	u0x00058300(0x00014170f505:26) = u0x000d3500(free) & #0xff
0x00014170f505:27:	u0x00058400:1(0x00014170f505:27) = POPCOUNT(u0x00058300(free))
0x00014170f505:28:	u0x00058500:1(0x00014170f505:28) = u0x00058400:1(free) & #0x1:1
0x00014170f505:29:	%0x00000202:1(0x00014170f505:29) = u0x00058500:1(free) == #0x0:1
0x00014170f508:2a:	u0x00024f00:1(0x00014170f508:2a) = ! %0x00000206:1(free)
0x00014170f508:2b:	u0x00077200(0x00014170f508:2b) = RCX(free)
0x00014170f508:2c:	u0x00077300:1(0x00014170f508:2c) = ! u0x00024f00:1(free)
0x00014170f508:2d:	goto Block_0:0x00014170f50c if (u0x00077300:1(free) != 0) else Block_0:0x00014170f508
Basic Block 0 0x00014170f508-0x00014170f508
0x00014170f508:2e:	%0x00000038(0x00014170f508:2e) = u0x00077200(free)
Basic Block 0 0x00014170f50c-0x00014170f516
0x00014170f50c:2f:	RCX(0x00014170f50c:2f) = r0x000142ce8908(free)
0x00014170f513:30:	%0x00000200:1(0x00014170f513:30) = #0x0:1
0x00014170f513:31:	%0x0000020b:1(0x00014170f513:31) = #0x0:1
0x00014170f513:32:	u0x000d3500(0x00014170f513:32) = RCX(free) & RCX(free)
0x00014170f513:33:	%0x00000207:1(0x00014170f513:33) = u0x000d3500(free) s< #0x0
0x00014170f513:34:	%0x00000206:1(0x00014170f513:34) = u0x000d3500(free) == #0x0
0x00014170f513:35:	u0x00058300(0x00014170f513:35) = u0x000d3500(free) & #0xff
0x00014170f513:36:	u0x00058400:1(0x00014170f513:36) = POPCOUNT(u0x00058300(free))
0x00014170f513:37:	u0x00058500:1(0x00014170f513:37) = u0x00058400:1(free) & #0x1:1
0x00014170f513:38:	%0x00000202:1(0x00014170f513:38) = u0x00058500:1(free) == #0x0:1
0x00014170f516:39:	u0x00024f00:1(0x00014170f516:39) = ! %0x00000206:1(free)
0x00014170f516:3a:	goto Block_0:0x00014170f538 if (u0x00024f00:1(free) != 0) else Block_0:0x00014170f518
Basic Block 0 0x00014170f518-0x00014170f531
0x00014170f518:3b:	RSP(0x00014170f518:3b) = RSP(free) - #0x8
0x00014170f518:3c:	call f_FF_MSGBANNER(free)
0x00014170f51d:3d:	RCX(0x00014170f51d:3d) = #0x1e
0x00014170f522:3e:	RSP(0x00014170f522:3e) = RSP(free) - #0x8
0x00014170f522:3f:	call fFUN_141714a74(free)
0x00014170f527:40:	RCX(0x00014170f527:40) = #0xff
0x00014170f52c:41:	RSP(0x00014170f52c:41) = RSP(free) - #0x8
0x00014170f52c:42:	call f__crtExitProcess(free)
0x00014170f531:43:	RCX(0x00014170f531:43) = r0x000142ce8908(free)
Basic Block 0 0x00014170f538-0x00014170f549
0x00014170f538:44:	R8(0x00014170f538:44) = %0x00000038(free)
0x00014170f53b:45:	%0x00000200:1(0x00014170f53b:45) = #0x0:1
0x00014170f53b:46:	%0x0000020b:1(0x00014170f53b:46) = #0x0:1
0x00014170f53b:47:	RDX:4(0x00014170f53b:47) = RDX:4(free) ^ RDX:4(free)
0x00014170f53b:48:	RDX(0x00014170f53b:48) = ZEXT48(RDX:4(free))
0x00014170f53b:49:	%0x00000207:1(0x00014170f53b:49) = RDX:4(free) s< #0x0:4
0x00014170f53b:4a:	%0x00000206:1(0x00014170f53b:4a) = RDX:4(free) == #0x0:4
0x00014170f53b:4b:	u0x00058300:4(0x00014170f53b:4b) = RDX:4(free) & #0xff:4
0x00014170f53b:4c:	u0x00058400:1(0x00014170f53b:4c) = POPCOUNT(u0x00058300:4(free))
0x00014170f53b:4d:	u0x00058500:1(0x00014170f53b:4d) = u0x00058400:1(free) & #0x1:1
0x00014170f53b:4e:	%0x00000202:1(0x00014170f53b:4e) = u0x00058500:1(free) == #0x0:1
0x00014170f53d:4f:	u0x00075000(0x00014170f53d:4f) = r0x000141786328(free)
0x00014170f53d:50:	RSP(0x00014170f53d:50) = RSP(free) - #0x8
0x00014170f53d:51:	callindu0x00075000(free)
0x00014170f543:52:	%0x00000030(0x00014170f543:52) = RAX(free)
0x00014170f546:53:	%0x00000200:1(0x00014170f546:53) = #0x0:1
0x00014170f546:54:	%0x0000020b:1(0x00014170f546:54) = #0x0:1
0x00014170f546:55:	u0x000d3500(0x00014170f546:55) = RAX(free) & RAX(free)
0x00014170f546:56:	%0x00000207:1(0x00014170f546:56) = u0x000d3500(free) s< #0x0
0x00014170f546:57:	%0x00000206:1(0x00014170f546:57) = u0x000d3500(free) == #0x0
0x00014170f546:58:	u0x00058300(0x00014170f546:58) = u0x000d3500(free) & #0xff
0x00014170f546:59:	u0x00058400:1(0x00014170f546:59) = POPCOUNT(u0x00058300(free))
0x00014170f546:5a:	u0x00058500:1(0x00014170f546:5a) = u0x00058400:1(free) & #0x1:1
0x00014170f546:5b:	%0x00000202:1(0x00014170f546:5b) = u0x00058500:1(free) == #0x0:1
0x00014170f549:5c:	u0x00024f00:1(0x00014170f549:5c) = ! %0x00000206:1(free)
0x00014170f549:5d:	goto Block_0:0x00014170f577 if (u0x00024f00:1(free) != 0) else Block_0:0x00014170f54b
Basic Block 0 0x00014170f54b-0x00014170f551
0x00014170f54b:5e:	u0x00079700:4(0x00014170f54b:5e) = r0x000142ce9440:4(free)
0x00014170f54b:5f:	%0x00000200:1(0x00014170f54b:5f) = u0x00079700:4(free) < RAX:4(free)
0x00014170f54b:60:	%0x0000020b:1(0x00014170f54b:60) = SBORROW4(u0x00079700:4(free),RAX:4(free))
0x00014170f54b:61:	u0x00079900:4(0x00014170f54b:61) = u0x00079700:4(free) - RAX:4(free)
0x00014170f54b:62:	%0x00000207:1(0x00014170f54b:62) = u0x00079900:4(free) s< #0x0:4
0x00014170f54b:63:	%0x00000206:1(0x00014170f54b:63) = u0x00079900:4(free) == #0x0:4
0x00014170f54b:64:	u0x00058300:4(0x00014170f54b:64) = u0x00079900:4(free) & #0xff:4
0x00014170f54b:65:	u0x00058400:1(0x00014170f54b:65) = POPCOUNT(u0x00058300:4(free))
0x00014170f54b:66:	u0x00058500:1(0x00014170f54b:66) = u0x00058400:1(free) & #0x1:1
0x00014170f54b:67:	%0x00000202:1(0x00014170f54b:67) = u0x00058500:1(free) == #0x0:1
0x00014170f551:68:	goto Block_0:0x00014170f561 if (%0x00000206:1(free) != 0) else Block_0:0x00014170f553
Basic Block 0 0x00014170f553-0x00014170f55d
0x00014170f553:69:	RCX(0x00014170f553:69) = RBX(free)
0x00014170f556:6a:	RSP(0x00014170f556:6a) = RSP(free) - #0x8
0x00014170f556:6b:	call f_callnewh(free)
0x00014170f55b:6c:	%0x00000200:1(0x00014170f55b:6c) = #0x0:1
0x00014170f55b:6d:	%0x0000020b:1(0x00014170f55b:6d) = #0x0:1
0x00014170f55b:6e:	u0x000d3300:4(0x00014170f55b:6e) = RAX:4(free) & RAX:4(free)
0x00014170f55b:6f:	%0x00000207:1(0x00014170f55b:6f) = u0x000d3300:4(free) s< #0x0:4
0x00014170f55b:70:	%0x00000206:1(0x00014170f55b:70) = u0x000d3300:4(free) == #0x0:4
0x00014170f55b:71:	u0x00058300:4(0x00014170f55b:71) = u0x000d3300:4(free) & #0xff:4
0x00014170f55b:72:	u0x00058400:1(0x00014170f55b:72) = POPCOUNT(u0x00058300:4(free))
0x00014170f55b:73:	u0x00058500:1(0x00014170f55b:73) = u0x00058400:1(free) & #0x1:1
0x00014170f55b:74:	%0x00000202:1(0x00014170f55b:74) = u0x00058500:1(free) == #0x0:1
0x00014170f55d:75:	goto Block_0:0x00014170f56c if (%0x00000206:1(free) != 0) else Block_0:0x00014170f55f
Basic Block 0 0x00014170f55f-0x00014170f55f
0x00014170f55f:76:	goto Block_0:0x00014170f50c
Basic Block 0 0x00014170f56c-0x00014170f571
0x00014170f56c:77:	RSP(0x00014170f56c:77) = RSP(free) - #0x8
0x00014170f56c:78:	call f__doserrno(free)
0x00014170f571:79:	u0x0000d400:4(0x00014170f571:79) = #0xc:4
0x00014170f571:7a:	*(ram,RAX(free)) = u0x0000d400:4(free)
Basic Block 0 0x00014170f577-0x00014170f57a
0x00014170f577:7b:	RAX(0x00014170f577:7b) = %0x00000030(free)
0x00014170f57a:7c:	goto Block_0:0x00014170f58e
Basic Block 0 0x00014170f58e-0x00014170f59d
0x00014170f58e:7d:	u0x00009d00(0x00014170f58e:7d) = #0x30 + RSP(free)
0x00014170f58e:7e:	u0x00023e00(0x00014170f58e:7e) = *(ram,u0x00009d00(free))
0x00014170f58e:7f:	RBX(0x00014170f58e:7f) = u0x00023e00(free)
0x00014170f593:80:	u0x00009d00(0x00014170f593:80) = #0x38 + RSP(free)
0x00014170f593:81:	u0x00023e00(0x00014170f593:81) = *(ram,u0x00009d00(free))
0x00014170f593:82:	%0x00000030(0x00014170f593:82) = u0x00023e00(free)
0x00014170f598:83:	%0x00000200:1(0x00014170f598:83) = CARRY8(RSP(free),#0x20)
0x00014170f598:84:	%0x0000020b:1(0x00014170f598:84) = SCARRY8(RSP(free),#0x20)
0x00014170f598:85:	RSP(0x00014170f598:85) = RSP(free) + #0x20
0x00014170f598:86:	%0x00000207:1(0x00014170f598:86) = RSP(free) s< #0x0
0x00014170f598:87:	%0x00000206:1(0x00014170f598:87) = RSP(free) == #0x0
0x00014170f598:88:	u0x00058300(0x00014170f598:88) = RSP(free) & #0xff
0x00014170f598:89:	u0x00058400:1(0x00014170f598:89) = POPCOUNT(u0x00058300(free))
0x00014170f598:8a:	u0x00058500:1(0x00014170f598:8a) = u0x00058400:1(free) & #0x1:1
0x00014170f598:8b:	%0x00000202:1(0x00014170f598:8b) = u0x00058500:1(free) == #0x0:1
0x00014170f59c:8c:	u0x000a7200(0x00014170f59c:8c) = #0x0
0x00014170f59c:8d:	u0x000a7200(0x00014170f59c:8d) = *(ram,RSP(free))
0x00014170f59c:8e:	RSP(0x00014170f59c:8e) = RSP(free) + #0x8
0x00014170f59c:8f:	%0x00000038(0x00014170f59c:8f) = u0x000a7200(free)
0x00014170f59d:90:	%0x00000288(0x00014170f59d:90) = *(ram,RSP(free))
0x00014170f59d:91:	RSP(0x00014170f59d:91) = RSP(free) + #0x8
0x00014170f59d:92:	return(%0x00000288(free))
Basic Block 0 0x00014170f561-0x00014170f566
0x00014170f561:93:	RSP(0x00014170f561:93) = RSP(free) - #0x8
0x00014170f561:94:	call f__doserrno(free)
0x00014170f566:95:	u0x0000d400:4(0x00014170f566:95) = #0xc:4
0x00014170f566:96:	*(ram,RAX(free)) = u0x0000d400:4(free)
0x00014170f566:   	[ goto Block_0:0x00014170f56c ]
Basic Block 0 0x00014170f57c-0x00014170f58c
0x00014170f57c:97:	RSP(0x00014170f57c:97) = RSP(free) - #0x8
0x00014170f57c:98:	call f_callnewh(free)
0x00014170f581:99:	RSP(0x00014170f581:99) = RSP(free) - #0x8
0x00014170f581:9a:	call f__doserrno(free)
0x00014170f586:9b:	u0x0000d400:4(0x00014170f586:9b) = #0xc:4
0x00014170f586:9c:	*(ram,RAX(free)) = u0x0000d400:4(free)
0x00014170f58c:9d:	%0x00000200:1(0x00014170f58c:9d) = #0x0:1
0x00014170f58c:9e:	%0x0000020b:1(0x00014170f58c:9e) = #0x0:1
0x00014170f58c:9f:	RAX:4(0x00014170f58c:9f) = RAX:4(free) ^ RAX:4(free)
0x00014170f58c:a0:	RAX(0x00014170f58c:a0) = ZEXT48(RAX:4(free))
0x00014170f58c:a1:	%0x00000207:1(0x00014170f58c:a1) = RAX:4(free) s< #0x0:4
0x00014170f58c:a2:	%0x00000206:1(0x00014170f58c:a2) = RAX:4(free) == #0x0:4
0x00014170f58c:a3:	u0x00058300:4(0x00014170f58c:a3) = RAX:4(free) & #0xff:4
0x00014170f58c:a4:	u0x00058400:1(0x00014170f58c:a4) = POPCOUNT(u0x00058300:4(free))
0x00014170f58c:a5:	u0x00058500:1(0x00014170f58c:a5) = u0x00058400:1(free) & #0x1:1
0x00014170f58c:a6:	%0x00000202:1(0x00014170f58c:a6) = u0x00058500:1(free) == #0x0:1
```

## Control-Flow Graph

### Control-flow graph

The diagram groups the SLEIGH instruction stream into basic blocks and uses decoded direct branch targets. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x000000014170f4e8–0x000000014170f4ff · 7 instructions&lt;br/&gt;JA 0x14170f57c"]
  bb_1["B1 · 0x000000014170f500–0x000000014170f50b · 3 instructions&lt;br/&gt;CMOVNZ RDI,RCX"]
  bb_2["B2 · 0x000000014170f50c–0x000000014170f517 · 3 instructions&lt;br/&gt;JNZ 0x14170f538"]
  bb_3["B3 · 0x000000014170f518–0x000000014170f537 · 6 instructions&lt;br/&gt;MOV RCX,qword ptr [0x142ce8908]"]
  bb_4["B4 · 0x000000014170f538–0x000000014170f54a · 6 instructions&lt;br/&gt;JNZ 0x14170f577"]
  bb_5["B5 · 0x000000014170f54b–0x000000014170f552 · 2 instructions&lt;br/&gt;JZ 0x14170f561"]
  bb_6["B6 · 0x000000014170f553–0x000000014170f55e · 4 instructions&lt;br/&gt;JZ 0x14170f56c"]
  bb_7["B7 · 0x000000014170f55f–0x000000014170f560 · 1 instructions&lt;br/&gt;JMP 0x14170f50c"]
  bb_8["B8 · 0x000000014170f561–0x000000014170f56b · 2 instructions&lt;br/&gt;MOV dword ptr [RAX],0xc"]
  bb_9["B9 · 0x000000014170f56c–0x000000014170f576 · 2 instructions&lt;br/&gt;MOV dword ptr [RAX],0xc"]
  bb_10["B10 · 0x000000014170f577–0x000000014170f57b · 2 instructions&lt;br/&gt;JMP 0x14170f58e"]
  bb_11["B11 · 0x000000014170f57c–0x000000014170f58d · 4 instructions&lt;br/&gt;XOR EAX,EAX"]
  bb_12["B12 · 0x000000014170f58e–0x000000014170f59d · 5 instructions&lt;br/&gt;RET"]
  bb_0 -->|taken| bb_11
  bb_0 -->|fall-through| bb_1
  bb_1 -->|taken| bb_2
  bb_1 -->|fall-through| bb_2
  bb_2 -->|taken| bb_4
  bb_2 -->|fall-through| bb_3
  bb_3 -->|next| bb_4
  bb_4 -->|taken| bb_10
  bb_4 -->|fall-through| bb_5
  bb_5 -->|taken| bb_8
  bb_5 -->|fall-through| bb_6
  bb_6 -->|taken| bb_9
  bb_6 -->|fall-through| bb_7
  bb_7 -->|taken| bb_2
  bb_8 -->|next| bb_9
  bb_9 -->|next| bb_10
  bb_10 -->|taken| bb_12
  bb_11 -->|next| bb_12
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
  class bb_11 basic
  class bb_12 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x000000014170f4e8–0x000000014170f4ff` | 7 | `JA 0x14170f57c` | B11 (taken), B1 (fall-through) |
| B1 | `0x000000014170f500–0x000000014170f50b` | 3 | `CMOVNZ RDI,RCX` | B2 (taken), B2 (fall-through) |
| B2 | `0x000000014170f50c–0x000000014170f517` | 3 | `JNZ 0x14170f538` | B4 (taken), B3 (fall-through) |
| B3 | `0x000000014170f518–0x000000014170f537` | 6 | `MOV RCX,qword ptr [0x142ce8908]` | B4 (next) |
| B4 | `0x000000014170f538–0x000000014170f54a` | 6 | `JNZ 0x14170f577` | B10 (taken), B5 (fall-through) |
| B5 | `0x000000014170f54b–0x000000014170f552` | 2 | `JZ 0x14170f561` | B8 (taken), B6 (fall-through) |
| B6 | `0x000000014170f553–0x000000014170f55e` | 4 | `JZ 0x14170f56c` | B9 (taken), B7 (fall-through) |
| B7 | `0x000000014170f55f–0x000000014170f560` | 1 | `JMP 0x14170f50c` | B2 (taken) |
| B8 | `0x000000014170f561–0x000000014170f56b` | 2 | `MOV dword ptr [RAX],0xc` | B9 (next) |
| B9 | `0x000000014170f56c–0x000000014170f576` | 2 | `MOV dword ptr [RAX],0xc` | B10 (next) |
| B10 | `0x000000014170f577–0x000000014170f57b` | 2 | `JMP 0x14170f58e` | B12 (taken) |
| B11 | `0x000000014170f57c–0x000000014170f58d` | 4 | `XOR EAX,EAX` | B12 (next) |
| B12 | `0x000000014170f58e–0x000000014170f59d` | 5 | `RET` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  List block 0
    If/else block 0
      Basic Block 0 0x00014170f4e8-0x00014170f4fe
      List block 1
        If block 1
          Basic Block 1 0x00014170f500-0x00014170f508
          Basic Block 2 0x00014170f508-0x00014170f508
        Dowhile block 3
          List block 3
            If block 3
              List block 3
                If goto block 3
                  List block 3
                    If block 3
                      Basic Block 3 0x00014170f50c-0x00014170f516
                      Basic Block 4 0x00014170f518-0x00014170f531
                    Basic Block 5 0x00014170f538-0x00014170f549
                Basic Block 6 0x00014170f54b-0x00014170f551
              Plain goto block 7
                Basic Block 7 0x00014170f561-0x00014170f566
            Basic Block 8 0x00014170f553-0x00014170f55d
        Basic Block 9 0x00014170f56c-0x00014170f571
      Basic Block 10 0x00014170f57c-0x00014170f58c
    Basic Block 11 0x00014170f58e-0x00014170f59d
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x000000014170f4e8"]
  high_block_1["High block 1 · 0x000000014170f500"]
  high_block_2["High block 2 · 0x000000014170f508"]
  high_block_3["High block 3 · 0x000000014170f50c"]
  high_block_4["High block 4 · 0x000000014170f518"]
  high_block_5["High block 5 · 0x000000014170f538"]
  high_block_6["High block 6 · 0x000000014170f54b"]
  high_block_7["High block 7 · 0x000000014170f561"]
  high_block_8["High block 8 · 0x000000014170f553"]
  high_block_9["High block 9 · 0x000000014170f56c"]
  high_block_10["High block 10 · 0x000000014170f57c"]
  high_block_11["High block 11 · 0x000000014170f58e"]
  high_block_0 -->|"out 0 / in 0"| high_block_10
  high_block_0 -->|"out 1 / in 0"| high_block_1
  high_block_1 -->|"out 0 / in 0"| high_block_3
  high_block_1 -->|"out 1 / in 0"| high_block_2
  high_block_2 -->|"out 0 / in 1"| high_block_3
  high_block_3 -->|"out 0 / in 0"| high_block_5
  high_block_3 -->|"out 1 / in 0"| high_block_4
  high_block_4 -->|"out 0 / in 1"| high_block_5
  high_block_5 -->|"out 0 / in 0"| high_block_6
  high_block_5 -->|"out 1 / in 1"| high_block_11
  high_block_6 -->|"out 0 / in 0"| high_block_8
  high_block_6 -->|"out 1 / in 0"| high_block_7
  high_block_7 -->|"out 0 / in 1"| high_block_9
  high_block_8 -->|"out 0 / in 0"| high_block_9
  high_block_8 -->|"out 1 / in 2 · back · loop"| high_block_3
  high_block_9 -->|"out 0 / in 2"| high_block_11
  high_block_10 -->|"out 0 / in 0"| high_block_11
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `ram` | `0x000000014170f4e8` |
| 1 | `ram` | `0x000000014170f500` |
| 2 | `ram` | `0x000000014170f508` |
| 3 | `ram` | `0x000000014170f50c` |
| 4 | `ram` | `0x000000014170f518` |
| 5 | `ram` | `0x000000014170f538` |
| 6 | `ram` | `0x000000014170f54b` |
| 7 | `ram` | `0x000000014170f561` |
| 8 | `ram` | `0x000000014170f553` |
| 9 | `ram` | `0x000000014170f56c` |
| 10 | `ram` | `0x000000014170f57c` |
| 11 | `ram` | `0x000000014170f58e` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 10 | 0 | 0 | _none_ |
| 0 | 1 | 1 | 0 | _none_ |
| 1 | 3 | 0 | 0 | _none_ |
| 1 | 2 | 1 | 0 | _none_ |
| 2 | 3 | 0 | 1 | _none_ |
| 3 | 5 | 0 | 0 | _none_ |
| 3 | 4 | 1 | 0 | _none_ |
| 4 | 5 | 0 | 1 | _none_ |
| 5 | 6 | 0 | 0 | _none_ |
| 5 | 11 | 1 | 1 | _none_ |
| 6 | 8 | 0 | 0 | _none_ |
| 6 | 7 | 1 | 0 | _none_ |
| 7 | 9 | 0 | 1 | _none_ |
| 8 | 9 | 0 | 0 | _none_ |
| 8 | 3 | 1 | 2 | back, loop |
| 9 | 11 | 0 | 2 | _none_ |
| 10 | 11 | 0 | 0 | _none_ |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_80["v80 · unique:0x0000000000025200 · 1 bytes"]
  vn_85["v85 · ram:0x000000014170f57c · 1 bytes"]
  vn_87["v87 · register:0x0000000000000038 · 8 bytes"]
  vn_88["v88 · const:0x0000000000000001 · 8 bytes"]
  vn_99["v99 · register:0x0000000000000206 · 1 bytes"]
  vn_101["v101 · const:0x0000000000000000 · 8 bytes"]
  vn_119["v119 · ram:0x000000014170f50c · 1 bytes"]
  vn_135["v135 · register:0x0000000000000206 · 1 bytes"]
  vn_137["v137 · const:0x0000000000000000 · 8 bytes"]
  vn_151["v151 · ram:0x000000014170f538 · 1 bytes"]
  vn_157["v157 · fspec:native_object_1 · 8 bytes"]
  vn_164["v164 · fspec:native_object_2 · 8 bytes"]
  vn_171["v171 · fspec:native_object_3 · 8 bytes"]
  vn_220["v220 · register:0x0000000000000206 · 1 bytes"]
  vn_222["v222 · const:0x0000000000000000 · 8 bytes"]
  vn_236["v236 · ram:0x000000014170f577 · 1 bytes"]
  vn_252["v252 · register:0x0000000000000206 · 1 bytes"]
  vn_266["v266 · ram:0x000000014170f561 · 1 bytes"]
  vn_274["v274 · fspec:native_object_4 · 8 bytes"]
  vn_285["v285 · register:0x0000000000000206 · 1 bytes"]
  vn_287["v287 · const:0x0000000000000000 · 4 bytes"]
  vn_299["v299 · ram:0x000000014170f56c · 1 bytes"]
  vn_306["v306 · fspec:native_object_5 · 8 bytes"]
  vn_309["v309 · const:native_object_6 · 8 bytes"]
  vn_378["v378 · fspec:native_object_7 · 8 bytes"]
  vn_381["v381 · const:native_object_6 · 8 bytes"]
  vn_388["v388 · fspec:native_object_8 · 8 bytes"]
  vn_393["v393 · fspec:native_object_9 · 8 bytes"]
  vn_396["v396 · const:native_object_6 · 8 bytes"]
  vn_452["v452 · const:0x0000000000000000 · 8 bytes"]
  vn_454["v454 · register:0x0000000000000008 · 8 bytes · _Size"]
  vn_457["v457 · register:0x0000000000000000 · 8 bytes · puVar3"]
  vn_460["v460 · register:0x0000000000000000 · 8 bytes · puVar3"]
  vn_462["v462 · register:0x0000000000000000 · 4 bytes · iVar1"]
  vn_463["v463 · register:0x0000000000000000 · 8 bytes · puVar3"]
  vn_465["v465 · ram:0x0000000141786328 · 8 bytes · DAT_141786328"]
  vn_466["v466 · iop:native_object_10 · 8 bytes"]
  vn_468["v468 · ram:0x0000000141786328 · 8 bytes · DAT_141786328"]
  vn_469["v469 · iop:native_object_11 · 8 bytes"]
  vn_471["v471 · ram:0x0000000141786328 · 8 bytes · DAT_141786328"]
  vn_472["v472 · iop:native_object_12 · 8 bytes"]
  vn_474["v474 · ram:0x0000000141786328 · 8 bytes · DAT_141786328"]
  vn_475["v475 · iop:native_object_13 · 8 bytes"]
  vn_477["v477 · ram:0x0000000141786328 · 8 bytes · DAT_141786328"]
  vn_478["v478 · iop:native_object_14 · 8 bytes"]
  vn_480["v480 · ram:0x0000000141786328 · 8 bytes · DAT_141786328"]
  vn_481["v481 · iop:native_object_15 · 8 bytes"]
  vn_483["v483 · ram:0x0000000141786328 · 8 bytes · DAT_141786328"]
  vn_484["v484 · iop:native_object_16 · 8 bytes"]
  vn_486["v486 · ram:0x0000000141786328 · 8 bytes · DAT_141786328"]
  vn_487["v487 · iop:native_object_17 · 8 bytes"]
  vn_489["v489 · ram:0x0000000141786328 · 8 bytes · DAT_141786328"]
  vn_490["v490 · iop:native_object_18 · 8 bytes"]
  vn_491["v491 · ram:0x0000000141786328 · 8 bytes · DAT_141786328"]
  vn_496["v496 · ram:0x0000000141786328 · 8 bytes · DAT_141786328"]
  vn_499["v499 · ram:0x0000000141786328 · 8 bytes · DAT_141786328"]
  vn_503["v503 · ram:0x0000000141786328 · 8 bytes · DAT_141786328"]
  vn_506["v506 · ram:0x0000000141786328 · 8 bytes · DAT_141786328"]
  vn_510["v510 · ram:0x0000000142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_511["v511 · iop:native_object_10 · 8 bytes"]
  vn_513["v513 · ram:0x0000000142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_514["v514 · iop:native_object_11 · 8 bytes"]
  vn_516["v516 · ram:0x0000000142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_517["v517 · iop:native_object_12 · 8 bytes"]
  vn_519["v519 · ram:0x0000000142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_520["v520 · iop:native_object_13 · 8 bytes"]
  vn_522["v522 · ram:0x0000000142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_523["v523 · iop:native_object_14 · 8 bytes"]
  vn_525["v525 · ram:0x0000000142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_526["v526 · iop:native_object_15 · 8 bytes"]
  vn_528["v528 · ram:0x0000000142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_529["v529 · iop:native_object_16 · 8 bytes"]
  vn_531["v531 · ram:0x0000000142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_532["v532 · iop:native_object_17 · 8 bytes"]
  vn_534["v534 · ram:0x0000000142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_535["v535 · iop:native_object_18 · 8 bytes"]
  vn_536["v536 · ram:0x0000000142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_541["v541 · ram:0x0000000142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_544["v544 · ram:0x0000000142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_548["v548 · ram:0x0000000142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_551["v551 · ram:0x0000000142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_555["v555 · ram:0x0000000142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_556["v556 · iop:native_object_10 · 8 bytes"]
  vn_558["v558 · ram:0x0000000142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_559["v559 · iop:native_object_11 · 8 bytes"]
  vn_561["v561 · ram:0x0000000142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_562["v562 · iop:native_object_12 · 8 bytes"]
  vn_564["v564 · ram:0x0000000142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_565["v565 · iop:native_object_13 · 8 bytes"]
  vn_567["v567 · ram:0x0000000142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_568["v568 · iop:native_object_14 · 8 bytes"]
  vn_570["v570 · ram:0x0000000142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_571["v571 · iop:native_object_15 · 8 bytes"]
  vn_573["v573 · ram:0x0000000142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_574["v574 · iop:native_object_16 · 8 bytes"]
  vn_576["v576 · ram:0x0000000142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_577["v577 · iop:native_object_17 · 8 bytes"]
  vn_579["v579 · ram:0x0000000142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_580["v580 · iop:native_object_18 · 8 bytes"]
  vn_581["v581 · ram:0x0000000142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_586["v586 · ram:0x0000000142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_589["v589 · ram:0x0000000142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_593["v593 · ram:0x0000000142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_596["v596 · ram:0x0000000142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_632["v632 · register:0x0000000000000000 · 8 bytes · iVar2"]
  vn_646["v646 · register:0x0000000000000000 · 8 bytes · iVar2"]
  vn_661["v661 · register:0x0000000000000000 · 8 bytes · iVar2"]
  vn_782["v782 · register:0x0000000000000018 · 8 bytes · _Size"]
  vn_783["v783 · iop:native_object_12 · 8 bytes"]
  vn_785["v785 · register:0x0000000000000018 · 8 bytes · _Size"]
  vn_786["v786 · iop:native_object_13 · 8 bytes"]
  vn_788["v788 · register:0x0000000000000018 · 8 bytes · _Size"]
  vn_789["v789 · iop:native_object_14 · 8 bytes"]
  vn_791["v791 · register:0x0000000000000018 · 8 bytes · _Size"]
  vn_792["v792 · iop:native_object_15 · 8 bytes"]
  vn_797["v797 · register:0x0000000000000018 · 8 bytes · _Size"]
  vn_798["v798 · iop:native_object_17 · 8 bytes"]
  vn_808["v808 · register:0x0000000000000018 · 8 bytes · _Size"]
  vn_815["v815 · register:0x0000000000000018 · 8 bytes · _Size"]
  vn_880["v880 · register:0x0000000000000030 · 8 bytes · iVar2"]
  vn_881["v881 · iop:native_object_16 · 8 bytes"]
  vn_883["v883 · register:0x0000000000000030 · 8 bytes · iVar2"]
  vn_884["v884 · iop:native_object_17 · 8 bytes"]
  vn_886["v886 · register:0x0000000000000030 · 8 bytes · iVar2"]
  vn_887["v887 · iop:native_object_18 · 8 bytes"]
  vn_891["v891 · register:0x0000000000000030 · 8 bytes · iVar2"]
  vn_911["v911 · register:0x0000000000000038 · 8 bytes · sVar4"]
  vn_912["v912 · iop:native_object_12 · 8 bytes"]
  vn_914["v914 · register:0x0000000000000038 · 8 bytes · sVar4"]
  vn_915["v915 · iop:native_object_13 · 8 bytes"]
  vn_917["v917 · register:0x0000000000000038 · 8 bytes · sVar4"]
  vn_918["v918 · iop:native_object_14 · 8 bytes"]
  vn_920["v920 · register:0x0000000000000038 · 8 bytes · sVar4"]
  vn_921["v921 · iop:native_object_15 · 8 bytes"]
  vn_926["v926 · register:0x0000000000000038 · 8 bytes · sVar4"]
  vn_927["v927 · iop:native_object_17 · 8 bytes"]
  vn_937["v937 · register:0x0000000000000038 · 8 bytes · sVar4"]
  vn_944["v944 · register:0x0000000000000038 · 8 bytes · sVar4"]
  vn_1386["v1386 · ram:0x0000000141786328 · 8 bytes · DAT_141786328"]
  vn_1387["v1387 · ram:0x0000000142ce8908 · 8 bytes · DAT_142ce8908"]
  vn_1388["v1388 · ram:0x0000000142ce9440 · 4 bytes · DAT_142ce9440"]
  vn_1418["v1418 · const:0x000000000000001e · 4 bytes"]
  vn_1421["v1421 · const:0x00000000000000ff · 4 bytes"]
  vn_1427["v1427 · const:0x0000000000000000 · 8 bytes"]
  vn_1431["v1431 · const:0x000000000000000c · 4 bytes"]
  vn_1432["v1432 · const:0x000000000000000c · 4 bytes"]
  vn_1433["v1433 · const:0x000000000000000c · 4 bytes"]
  vn_1437["v1437 · const:0x0000000000000000 · 8 bytes"]
  vn_1574["v1574 · const:0x0000000000000000 · 4 bytes"]
  vn_1575["v1575 · const:0xffffffffffffffe1 · 8 bytes"]
  vn_1576["v1576 · unique:0x0000000010000014 · 8 bytes · sVar4"]
  vn_1577["v1577 · unique:0x000000001000001c · 8 bytes · sVar4"]
  vn_1578["v1578 · unique:0x0000000010000024 · 8 bytes"]
  vn_1579["v1579 · unique:0x000000001000002c · 8 bytes"]
  vn_1580["v1580 · unique:0x0000000010000034 · 8 bytes"]
  op_29{"op 29 · &lt; · 0x000000014170f4fe"}
  vn_454 -->|in 0| op_29
  vn_1575 -->|in 1| op_29
  op_29 -->|out| vn_80
  op_31{"op 31 · goto · 0x000000014170f4fe"}
  vn_85 -->|in 0| op_31
  vn_80 -->|in 1| op_31
  op_32{"op 32 · copy · 0x000000014170f500"}
  vn_88 -->|in 0| op_32
  op_32 -->|out| vn_87
  op_37{"op 37 · != · 0x000000014170f505"}
  vn_454 -->|in 0| op_37
  vn_101 -->|in 1| op_37
  op_37 -->|out| vn_99
  op_45{"op 45 · goto · 0x000000014170f508"}
  vn_119 -->|in 0| op_45
  vn_99 -->|in 1| op_45
  op_52{"op 52 · == · 0x000000014170f513"}
  vn_544 -->|in 0| op_52
  vn_137 -->|in 1| op_52
  op_52 -->|out| vn_135
  op_58{"op 58 · goto · 0x000000014170f516"}
  vn_151 -->|in 0| op_58
  vn_135 -->|in 1| op_58
  op_60{"op 60 · call · 0x000000014170f518"}
  vn_157 -->|in 0| op_60
  op_63{"op 63 · call · 0x000000014170f522"}
  vn_164 -->|in 0| op_63
  vn_1418 -->|in 1| op_63
  op_66{"op 66 · call · 0x000000014170f52c"}
  vn_171 -->|in 0| op_66
  vn_1421 -->|in 1| op_66
  op_81{"op 81 · callind · 0x000000014170f53d"}
  vn_506 -->|in 0| op_81
  vn_551 -->|in 1| op_81
  vn_1427 -->|in 2| op_81
  vn_944 -->|in 3| op_81
  op_81 -->|out| vn_646
  op_87{"op 87 · != · 0x000000014170f546"}
  vn_646 -->|in 0| op_87
  vn_222 -->|in 1| op_87
  op_87 -->|out| vn_220
  op_93{"op 93 · goto · 0x000000014170f549"}
  vn_236 -->|in 0| op_93
  vn_220 -->|in 1| op_93
  op_99{"op 99 · == · 0x000000014170f54b"}
  vn_570 -->|in 0| op_99
  vn_1574 -->|in 1| op_99
  op_99 -->|out| vn_252
  op_104{"op 104 · goto · 0x000000014170f551"}
  vn_266 -->|in 0| op_104
  vn_252 -->|in 1| op_104
  op_107{"op 107 · call · 0x000000014170f556"}
  vn_274 -->|in 0| op_107
  vn_791 -->|in 1| op_107
  op_107 -->|out| vn_462
  op_112{"op 112 · != · 0x000000014170f55b"}
  vn_462 -->|in 0| op_112
  vn_287 -->|in 1| op_112
  op_112 -->|out| vn_285
  op_117{"op 117 · goto · 0x000000014170f55d"}
  vn_299 -->|in 0| op_117
  vn_285 -->|in 1| op_117
  op_120{"op 120 · call · 0x000000014170f56c"}
  vn_306 -->|in 0| op_120
  op_120 -->|out| vn_463
  op_122{"op 122 · store · 0x000000014170f571"}
  vn_309 -->|in 0| op_122
  vn_1579 -->|in 1| op_122
  vn_1432 -->|in 2| op_122
  op_146{"op 146 · return · 0x000000014170f59d"}
  vn_452 -->|in 0| op_146
  vn_661 -->|in 1| op_146
  op_148{"op 148 · call · 0x000000014170f561"}
  vn_378 -->|in 0| op_148
  op_148 -->|out| vn_460
  op_150{"op 150 · store · 0x000000014170f566"}
  vn_381 -->|in 0| op_150
  vn_1578 -->|in 1| op_150
  vn_1431 -->|in 2| op_150
  op_152{"op 152 · call · 0x000000014170f57c"}
  vn_388 -->|in 0| op_152
  vn_454 -->|in 1| op_152
  op_154{"op 154 · call · 0x000000014170f581"}
  vn_393 -->|in 0| op_154
  op_154 -->|out| vn_457
  op_156{"op 156 · store · 0x000000014170f586"}
  vn_396 -->|in 0| op_156
  vn_1580 -->|in 1| op_156
  vn_1433 -->|in 2| op_156
  op_176{"op 176 · [] · 0x000000014170f57c"}
  vn_1386 -->|in 0| op_176
  vn_466 -->|in 1| op_176
  op_176 -->|out| vn_465
  op_177{"op 177 · [] · 0x000000014170f581"}
  vn_465 -->|in 0| op_177
  vn_469 -->|in 1| op_177
  op_177 -->|out| vn_468
  op_178{"op 178 · [] · 0x000000014170f518"}
  vn_499 -->|in 0| op_178
  vn_472 -->|in 1| op_178
  op_178 -->|out| vn_471
  op_179{"op 179 · [] · 0x000000014170f522"}
  vn_471 -->|in 0| op_179
  vn_475 -->|in 1| op_179
  op_179 -->|out| vn_474
  op_180{"op 180 · [] · 0x000000014170f52c"}
  vn_474 -->|in 0| op_180
  vn_478 -->|in 1| op_180
  op_180 -->|out| vn_477
  op_181{"op 181 · [] · 0x000000014170f53d"}
  vn_506 -->|in 0| op_181
  vn_481 -->|in 1| op_181
  op_181 -->|out| vn_480
  op_182{"op 182 · [] · 0x000000014170f561"}
  vn_480 -->|in 0| op_182
  vn_484 -->|in 1| op_182
  op_182 -->|out| vn_483
  op_183{"op 183 · [] · 0x000000014170f556"}
  vn_480 -->|in 0| op_183
  vn_487 -->|in 1| op_183
  op_183 -->|out| vn_486
  op_184{"op 184 · [] · 0x000000014170f56c"}
  vn_496 -->|in 0| op_184
  vn_490 -->|in 1| op_184
  op_184 -->|out| vn_489
  op_185{"op 185 · copy · 0x000000014170f59d"}
  vn_503 -->|in 0| op_185
  op_185 -->|out| vn_491
  op_187{"op 187 · MULTIEQUAL · 0x000000014170f56c"}
  vn_486 -->|in 0| op_187
  vn_483 -->|in 1| op_187
  op_187 -->|out| vn_496
  op_188{"op 188 · MULTIEQUAL · 0x000000014170f50c"}
  vn_1386 -->|in 0| op_188
  vn_1386 -->|in 1| op_188
  vn_486 -->|in 2| op_188
  op_188 -->|out| vn_499
  op_189{"op 189 · MULTIEQUAL · 0x000000014170f58e"}
  vn_468 -->|in 0| op_189
  vn_480 -->|in 1| op_189
  vn_489 -->|in 2| op_189
  op_189 -->|out| vn_503
  op_190{"op 190 · MULTIEQUAL · 0x000000014170f538"}
  vn_499 -->|in 0| op_190
  vn_477 -->|in 1| op_190
  op_190 -->|out| vn_506
  op_191{"op 191 · [] · 0x000000014170f57c"}
  vn_1387 -->|in 0| op_191
  vn_511 -->|in 1| op_191
  op_191 -->|out| vn_510
  op_192{"op 192 · [] · 0x000000014170f581"}
  vn_510 -->|in 0| op_192
  vn_514 -->|in 1| op_192
  op_192 -->|out| vn_513
  op_193{"op 193 · [] · 0x000000014170f518"}
  vn_544 -->|in 0| op_193
  vn_517 -->|in 1| op_193
  op_193 -->|out| vn_516
  op_194{"op 194 · [] · 0x000000014170f522"}
  vn_516 -->|in 0| op_194
  vn_520 -->|in 1| op_194
  op_194 -->|out| vn_519
  op_195{"op 195 · [] · 0x000000014170f52c"}
  vn_519 -->|in 0| op_195
  vn_523 -->|in 1| op_195
  op_195 -->|out| vn_522
  op_196{"op 196 · [] · 0x000000014170f53d"}
  vn_551 -->|in 0| op_196
  vn_526 -->|in 1| op_196
  op_196 -->|out| vn_525
  op_197{"op 197 · [] · 0x000000014170f561"}
  vn_525 -->|in 0| op_197
  vn_529 -->|in 1| op_197
  op_197 -->|out| vn_528
  op_198{"op 198 · [] · 0x000000014170f556"}
  vn_525 -->|in 0| op_198
  vn_532 -->|in 1| op_198
  op_198 -->|out| vn_531
  op_199{"op 199 · [] · 0x000000014170f56c"}
  vn_541 -->|in 0| op_199
  vn_535 -->|in 1| op_199
  op_199 -->|out| vn_534
  op_200{"op 200 · copy · 0x000000014170f59d"}
  vn_548 -->|in 0| op_200
  op_200 -->|out| vn_536
  op_202{"op 202 · MULTIEQUAL · 0x000000014170f56c"}
  vn_531 -->|in 0| op_202
  vn_528 -->|in 1| op_202
  op_202 -->|out| vn_541
  op_203{"op 203 · MULTIEQUAL · 0x000000014170f50c"}
  vn_1387 -->|in 0| op_203
  vn_1387 -->|in 1| op_203
  vn_531 -->|in 2| op_203
  op_203 -->|out| vn_544
  op_204{"op 204 · MULTIEQUAL · 0x000000014170f58e"}
  vn_513 -->|in 0| op_204
  vn_525 -->|in 1| op_204
  vn_534 -->|in 2| op_204
  op_204 -->|out| vn_548
  op_205{"op 205 · MULTIEQUAL · 0x000000014170f538"}
  vn_544 -->|in 0| op_205
  vn_522 -->|in 1| op_205
  op_205 -->|out| vn_551
  op_206{"op 206 · [] · 0x000000014170f57c"}
  vn_1388 -->|in 0| op_206
  vn_556 -->|in 1| op_206
  op_206 -->|out| vn_555
  op_207{"op 207 · [] · 0x000000014170f581"}
  vn_555 -->|in 0| op_207
  vn_559 -->|in 1| op_207
  op_207 -->|out| vn_558
  op_208{"op 208 · [] · 0x000000014170f518"}
  vn_589 -->|in 0| op_208
  vn_562 -->|in 1| op_208
  op_208 -->|out| vn_561
  op_209{"op 209 · [] · 0x000000014170f522"}
  vn_561 -->|in 0| op_209
  vn_565 -->|in 1| op_209
  op_209 -->|out| vn_564
  op_210{"op 210 · [] · 0x000000014170f52c"}
  vn_564 -->|in 0| op_210
  vn_568 -->|in 1| op_210
  op_210 -->|out| vn_567
  op_211{"op 211 · [] · 0x000000014170f53d"}
  vn_596 -->|in 0| op_211
  vn_571 -->|in 1| op_211
  op_211 -->|out| vn_570
  op_212{"op 212 · [] · 0x000000014170f561"}
  vn_570 -->|in 0| op_212
  vn_574 -->|in 1| op_212
  op_212 -->|out| vn_573
  op_213{"op 213 · [] · 0x000000014170f556"}
  vn_570 -->|in 0| op_213
  vn_577 -->|in 1| op_213
  op_213 -->|out| vn_576
  op_214{"op 214 · [] · 0x000000014170f56c"}
  vn_586 -->|in 0| op_214
  vn_580 -->|in 1| op_214
  op_214 -->|out| vn_579
  op_215{"op 215 · copy · 0x000000014170f59d"}
  vn_593 -->|in 0| op_215
  op_215 -->|out| vn_581
  op_217{"op 217 · MULTIEQUAL · 0x000000014170f56c"}
  vn_576 -->|in 0| op_217
  vn_573 -->|in 1| op_217
  op_217 -->|out| vn_586
  op_218{"op 218 · MULTIEQUAL · 0x000000014170f50c"}
  vn_1388 -->|in 0| op_218
  vn_1388 -->|in 1| op_218
  vn_576 -->|in 2| op_218
  op_218 -->|out| vn_589
  op_219{"op 219 · MULTIEQUAL · 0x000000014170f58e"}
  vn_558 -->|in 0| op_219
  vn_570 -->|in 1| op_219
  vn_579 -->|in 2| op_219
  op_219 -->|out| vn_593
  op_220{"op 220 · MULTIEQUAL · 0x000000014170f538"}
  vn_589 -->|in 0| op_220
  vn_567 -->|in 1| op_220
  op_220 -->|out| vn_596
  op_237{"op 237 · copy · 0x000000014170f58c"}
  vn_1437 -->|in 0| op_237
  op_237 -->|out| vn_632
  op_247{"op 247 · MULTIEQUAL · 0x000000014170f58e"}
  vn_632 -->|in 0| op_247
  vn_646 -->|in 1| op_247
  vn_886 -->|in 2| op_247
  op_247 -->|out| vn_661
  op_289{"op 289 · [] · 0x000000014170f518"}
  vn_808 -->|in 0| op_289
  vn_783 -->|in 1| op_289
  op_289 -->|out| vn_782
  op_290{"op 290 · [] · 0x000000014170f522"}
  vn_782 -->|in 0| op_290
  vn_786 -->|in 1| op_290
  op_290 -->|out| vn_785
  op_291{"op 291 · [] · 0x000000014170f52c"}
  vn_785 -->|in 0| op_291
  vn_789 -->|in 1| op_291
  op_291 -->|out| vn_788
  op_292{"op 292 · [] · 0x000000014170f53d"}
  vn_815 -->|in 0| op_292
  vn_792 -->|in 1| op_292
  op_292 -->|out| vn_791
  op_294{"op 294 · [] · 0x000000014170f556"}
  vn_791 -->|in 0| op_294
  vn_798 -->|in 1| op_294
  op_294 -->|out| vn_797
  op_298{"op 298 · MULTIEQUAL · 0x000000014170f50c"}
  vn_454 -->|in 0| op_298
  vn_454 -->|in 1| op_298
  vn_797 -->|in 2| op_298
  op_298 -->|out| vn_808
  op_300{"op 300 · MULTIEQUAL · 0x000000014170f538"}
  vn_808 -->|in 0| op_300
  vn_788 -->|in 1| op_300
  op_300 -->|out| vn_815
  op_321{"op 321 · [] · 0x000000014170f561"}
  vn_646 -->|in 0| op_321
  vn_881 -->|in 1| op_321
  op_321 -->|out| vn_880
  op_322{"op 322 · [] · 0x000000014170f556"}
  vn_646 -->|in 0| op_322
  vn_884 -->|in 1| op_322
  op_322 -->|out| vn_883
  op_323{"op 323 · [] · 0x000000014170f56c"}
  vn_891 -->|in 0| op_323
  vn_887 -->|in 1| op_323
  op_323 -->|out| vn_886
  op_325{"op 325 · MULTIEQUAL · 0x000000014170f56c"}
  vn_883 -->|in 0| op_325
  vn_880 -->|in 1| op_325
  op_325 -->|out| vn_891
  op_331{"op 331 · [] · 0x000000014170f518"}
  vn_937 -->|in 0| op_331
  vn_912 -->|in 1| op_331
  op_331 -->|out| vn_911
  op_332{"op 332 · [] · 0x000000014170f522"}
  vn_911 -->|in 0| op_332
  vn_915 -->|in 1| op_332
  op_332 -->|out| vn_914
  op_333{"op 333 · [] · 0x000000014170f52c"}
  vn_914 -->|in 0| op_333
  vn_918 -->|in 1| op_333
  op_333 -->|out| vn_917
  op_334{"op 334 · [] · 0x000000014170f53d"}
  vn_944 -->|in 0| op_334
  vn_921 -->|in 1| op_334
  op_334 -->|out| vn_920
  op_336{"op 336 · [] · 0x000000014170f556"}
  vn_920 -->|in 0| op_336
  vn_927 -->|in 1| op_336
  op_336 -->|out| vn_926
  op_340{"op 340 · MULTIEQUAL · 0x000000014170f50c"}
  vn_1576 -->|in 0| op_340
  vn_1577 -->|in 1| op_340
  vn_926 -->|in 2| op_340
  op_340 -->|out| vn_937
  op_342{"op 342 · MULTIEQUAL · 0x000000014170f538"}
  vn_937 -->|in 0| op_342
  vn_917 -->|in 1| op_342
  op_342 -->|out| vn_944
  op_532{"op 532 · copy · 0x000000014170f508"}
  vn_87 -->|in 0| op_532
  op_532 -->|out| vn_1576
  op_533{"op 533 · copy · 0x000000014170f508"}
  vn_454 -->|in 0| op_533
  op_533 -->|out| vn_1577
  op_534{"op 534 · (cast) · 0x000000014170f566"}
  vn_460 -->|in 0| op_534
  op_534 -->|out| vn_1578
  op_535{"op 535 · (cast) · 0x000000014170f571"}
  vn_463 -->|in 0| op_535
  op_535 -->|out| vn_1579
  op_536{"op 536 · (cast) · 0x000000014170f586"}
  vn_457 -->|in 0| op_536
  op_536 -->|out| vn_1580
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_80 varnode
  class vn_85 varnode
  class vn_87 varnode
  class vn_88 varnode
  class vn_99 varnode
  class vn_101 varnode
  class vn_119 varnode
  class vn_135 varnode
  class vn_137 varnode
  class vn_151 varnode
  class vn_157 varnode
  class vn_164 varnode
  class vn_171 varnode
  class vn_220 varnode
  class vn_222 varnode
  class vn_236 varnode
  class vn_252 varnode
  class vn_266 varnode
  class vn_274 varnode
  class vn_285 varnode
  class vn_287 varnode
  class vn_299 varnode
  class vn_306 varnode
  class vn_309 varnode
  class vn_378 varnode
  class vn_381 varnode
  class vn_388 varnode
  class vn_393 varnode
  class vn_396 varnode
  class vn_452 varnode
  class vn_454 varnode
  class vn_457 varnode
  class vn_460 varnode
  class vn_462 varnode
  class vn_463 varnode
  class vn_465 varnode
  class vn_466 varnode
  class vn_468 varnode
  class vn_469 varnode
  class vn_471 varnode
  class vn_472 varnode
  class vn_474 varnode
  class vn_475 varnode
  class vn_477 varnode
  class vn_478 varnode
  class vn_480 varnode
  class vn_481 varnode
  class vn_483 varnode
  class vn_484 varnode
  class vn_486 varnode
  class vn_487 varnode
  class vn_489 varnode
  class vn_490 varnode
  class vn_491 varnode
  class vn_496 varnode
  class vn_499 varnode
  class vn_503 varnode
  class vn_506 varnode
  class vn_510 varnode
  class vn_511 varnode
  class vn_513 varnode
  class vn_514 varnode
  class vn_516 varnode
  class vn_517 varnode
  class vn_519 varnode
  class vn_520 varnode
  class vn_522 varnode
  class vn_523 varnode
  class vn_525 varnode
  class vn_526 varnode
  class vn_528 varnode
  class vn_529 varnode
  class vn_531 varnode
  class vn_532 varnode
  class vn_534 varnode
  class vn_535 varnode
  class vn_536 varnode
  class vn_541 varnode
  class vn_544 varnode
  class vn_548 varnode
  class vn_551 varnode
  class vn_555 varnode
  class vn_556 varnode
  class vn_558 varnode
  class vn_559 varnode
  class vn_561 varnode
  class vn_562 varnode
  class vn_564 varnode
  class vn_565 varnode
  class vn_567 varnode
  class vn_568 varnode
  class vn_570 varnode
  class vn_571 varnode
  class vn_573 varnode
  class vn_574 varnode
  class vn_576 varnode
  class vn_577 varnode
  class vn_579 varnode
  class vn_580 varnode
  class vn_581 varnode
  class vn_586 varnode
  class vn_589 varnode
  class vn_593 varnode
  class vn_596 varnode
  class vn_632 varnode
  class vn_646 varnode
  class vn_661 varnode
  class vn_782 varnode
  class vn_783 varnode
  class vn_785 varnode
  class vn_786 varnode
  class vn_788 varnode
  class vn_789 varnode
  class vn_791 varnode
  class vn_792 varnode
  class vn_797 varnode
  class vn_798 varnode
  class vn_808 varnode
  class vn_815 varnode
  class vn_880 varnode
  class vn_881 varnode
  class vn_883 varnode
  class vn_884 varnode
  class vn_886 varnode
  class vn_887 varnode
  class vn_891 varnode
  class vn_911 varnode
  class vn_912 varnode
  class vn_914 varnode
  class vn_915 varnode
  class vn_917 varnode
  class vn_918 varnode
  class vn_920 varnode
  class vn_921 varnode
  class vn_926 varnode
  class vn_927 varnode
  class vn_937 varnode
  class vn_944 varnode
  class vn_1386 varnode
  class vn_1387 varnode
  class vn_1388 varnode
  class vn_1418 varnode
  class vn_1421 varnode
  class vn_1427 varnode
  class vn_1431 varnode
  class vn_1432 varnode
  class vn_1433 varnode
  class vn_1437 varnode
  class vn_1574 varnode
  class vn_1575 varnode
  class vn_1576 varnode
  class vn_1577 varnode
  class vn_1578 varnode
  class vn_1579 varnode
  class vn_1580 varnode
  class op_29 operation
  class op_31 operation
  class op_32 operation
  class op_37 operation
  class op_45 operation
  class op_52 operation
  class op_58 operation
  class op_60 operation
  class op_63 operation
  class op_66 operation
  class op_81 operation
  class op_87 operation
  class op_93 operation
  class op_99 operation
  class op_104 operation
  class op_107 operation
  class op_112 operation
  class op_117 operation
  class op_120 operation
  class op_122 operation
  class op_146 operation
  class op_148 operation
  class op_150 operation
  class op_152 operation
  class op_154 operation
  class op_156 operation
  class op_176 operation
  class op_177 operation
  class op_178 operation
  class op_179 operation
  class op_180 operation
  class op_181 operation
  class op_182 operation
  class op_183 operation
  class op_184 operation
  class op_185 operation
  class op_187 operation
  class op_188 operation
  class op_189 operation
  class op_190 operation
  class op_191 operation
  class op_192 operation
  class op_193 operation
  class op_194 operation
  class op_195 operation
  class op_196 operation
  class op_197 operation
  class op_198 operation
  class op_199 operation
  class op_200 operation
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
  class op_212 operation
  class op_213 operation
  class op_214 operation
  class op_215 operation
  class op_217 operation
  class op_218 operation
  class op_219 operation
  class op_220 operation
  class op_237 operation
  class op_247 operation
  class op_289 operation
  class op_290 operation
  class op_291 operation
  class op_292 operation
  class op_294 operation
  class op_298 operation
  class op_300 operation
  class op_321 operation
  class op_322 operation
  class op_323 operation
  class op_325 operation
  class op_331 operation
  class op_332 operation
  class op_333 operation
  class op_334 operation
  class op_336 operation
  class op_340 operation
  class op_342 operation
  class op_532 operation
  class op_533 operation
  class op_534 operation
  class op_535 operation
  class op_536 operation
```

- **Operations:** 93
- **Varnodes:** 155

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 29 | `0x000000014170f4fe` | `<` | 0 | v454, v1575 | v80 |
| 31 | `0x000000014170f4fe` | `goto` | 0 | v85, v80 | _none_ |
| 32 | `0x000000014170f500` | `copy` | 1 | v88 | v87 |
| 37 | `0x000000014170f505` | `!=` | 1 | v454, v101 | v99 |
| 45 | `0x000000014170f508` | `goto` | 1 | v119, v99 | _none_ |
| 52 | `0x000000014170f513` | `==` | 3 | v544, v137 | v135 |
| 58 | `0x000000014170f516` | `goto` | 3 | v151, v135 | _none_ |
| 60 | `0x000000014170f518` | `call` | 4 | v157 | _none_ |
| 63 | `0x000000014170f522` | `call` | 4 | v164, v1418 | _none_ |
| 66 | `0x000000014170f52c` | `call` | 4 | v171, v1421 | _none_ |
| 81 | `0x000000014170f53d` | `callind` | 5 | v506, v551, v1427, v944 | v646 |
| 87 | `0x000000014170f546` | `!=` | 5 | v646, v222 | v220 |
| 93 | `0x000000014170f549` | `goto` | 5 | v236, v220 | _none_ |
| 99 | `0x000000014170f54b` | `==` | 6 | v570, v1574 | v252 |
| 104 | `0x000000014170f551` | `goto` | 6 | v266, v252 | _none_ |
| 107 | `0x000000014170f556` | `call` | 8 | v274, v791 | v462 |
| 112 | `0x000000014170f55b` | `!=` | 8 | v462, v287 | v285 |
| 117 | `0x000000014170f55d` | `goto` | 8 | v299, v285 | _none_ |
| 120 | `0x000000014170f56c` | `call` | 9 | v306 | v463 |
| 122 | `0x000000014170f571` | `store` | 9 | v309, v1579, v1432 | _none_ |
| 146 | `0x000000014170f59d` | `return` | 11 | v452, v661 | _none_ |
| 148 | `0x000000014170f561` | `call` | 7 | v378 | v460 |
| 150 | `0x000000014170f566` | `store` | 7 | v381, v1578, v1431 | _none_ |
| 152 | `0x000000014170f57c` | `call` | 10 | v388, v454 | _none_ |
| 154 | `0x000000014170f581` | `call` | 10 | v393 | v457 |
| 156 | `0x000000014170f586` | `store` | 10 | v396, v1580, v1433 | _none_ |
| 176 | `0x000000014170f57c` | `[]` | 10 | v1386, v466 | v465 |
| 177 | `0x000000014170f581` | `[]` | 10 | v465, v469 | v468 |
| 178 | `0x000000014170f518` | `[]` | 4 | v499, v472 | v471 |
| 179 | `0x000000014170f522` | `[]` | 4 | v471, v475 | v474 |
| 180 | `0x000000014170f52c` | `[]` | 4 | v474, v478 | v477 |
| 181 | `0x000000014170f53d` | `[]` | 5 | v506, v481 | v480 |
| 182 | `0x000000014170f561` | `[]` | 7 | v480, v484 | v483 |
| 183 | `0x000000014170f556` | `[]` | 8 | v480, v487 | v486 |
| 184 | `0x000000014170f56c` | `[]` | 9 | v496, v490 | v489 |
| 185 | `0x000000014170f59d` | `copy` | 11 | v503 | v491 |
| 187 | `0x000000014170f56c` | `MULTIEQUAL` | 9 | v486, v483 (0<-b8/out0/in0, 1<-b7/out0/in1) | v496 |
| 188 | `0x000000014170f50c` | `MULTIEQUAL` | 3 | v1386, v1386, v486 (0<-b1/out0/in0, 1<-b2/out0/in1, 2<-b8/out1/in2) | v499 |
| 189 | `0x000000014170f58e` | `MULTIEQUAL` | 11 | v468, v480, v489 (0<-b10/out0/in0, 1<-b5/out1/in1, 2<-b9/out0/in2) | v503 |
| 190 | `0x000000014170f538` | `MULTIEQUAL` | 5 | v499, v477 (0<-b3/out0/in0, 1<-b4/out0/in1) | v506 |
| 191 | `0x000000014170f57c` | `[]` | 10 | v1387, v511 | v510 |
| 192 | `0x000000014170f581` | `[]` | 10 | v510, v514 | v513 |
| 193 | `0x000000014170f518` | `[]` | 4 | v544, v517 | v516 |
| 194 | `0x000000014170f522` | `[]` | 4 | v516, v520 | v519 |
| 195 | `0x000000014170f52c` | `[]` | 4 | v519, v523 | v522 |
| 196 | `0x000000014170f53d` | `[]` | 5 | v551, v526 | v525 |
| 197 | `0x000000014170f561` | `[]` | 7 | v525, v529 | v528 |
| 198 | `0x000000014170f556` | `[]` | 8 | v525, v532 | v531 |
| 199 | `0x000000014170f56c` | `[]` | 9 | v541, v535 | v534 |
| 200 | `0x000000014170f59d` | `copy` | 11 | v548 | v536 |
| 202 | `0x000000014170f56c` | `MULTIEQUAL` | 9 | v531, v528 (0<-b8/out0/in0, 1<-b7/out0/in1) | v541 |
| 203 | `0x000000014170f50c` | `MULTIEQUAL` | 3 | v1387, v1387, v531 (0<-b1/out0/in0, 1<-b2/out0/in1, 2<-b8/out1/in2) | v544 |
| 204 | `0x000000014170f58e` | `MULTIEQUAL` | 11 | v513, v525, v534 (0<-b10/out0/in0, 1<-b5/out1/in1, 2<-b9/out0/in2) | v548 |
| 205 | `0x000000014170f538` | `MULTIEQUAL` | 5 | v544, v522 (0<-b3/out0/in0, 1<-b4/out0/in1) | v551 |
| 206 | `0x000000014170f57c` | `[]` | 10 | v1388, v556 | v555 |
| 207 | `0x000000014170f581` | `[]` | 10 | v555, v559 | v558 |
| 208 | `0x000000014170f518` | `[]` | 4 | v589, v562 | v561 |
| 209 | `0x000000014170f522` | `[]` | 4 | v561, v565 | v564 |
| 210 | `0x000000014170f52c` | `[]` | 4 | v564, v568 | v567 |
| 211 | `0x000000014170f53d` | `[]` | 5 | v596, v571 | v570 |
| 212 | `0x000000014170f561` | `[]` | 7 | v570, v574 | v573 |
| 213 | `0x000000014170f556` | `[]` | 8 | v570, v577 | v576 |
| 214 | `0x000000014170f56c` | `[]` | 9 | v586, v580 | v579 |
| 215 | `0x000000014170f59d` | `copy` | 11 | v593 | v581 |
| 217 | `0x000000014170f56c` | `MULTIEQUAL` | 9 | v576, v573 (0<-b8/out0/in0, 1<-b7/out0/in1) | v586 |
| 218 | `0x000000014170f50c` | `MULTIEQUAL` | 3 | v1388, v1388, v576 (0<-b1/out0/in0, 1<-b2/out0/in1, 2<-b8/out1/in2) | v589 |
| 219 | `0x000000014170f58e` | `MULTIEQUAL` | 11 | v558, v570, v579 (0<-b10/out0/in0, 1<-b5/out1/in1, 2<-b9/out0/in2) | v593 |
| 220 | `0x000000014170f538` | `MULTIEQUAL` | 5 | v589, v567 (0<-b3/out0/in0, 1<-b4/out0/in1) | v596 |
| 237 | `0x000000014170f58c` | `copy` | 10 | v1437 | v632 |
| 247 | `0x000000014170f58e` | `MULTIEQUAL` | 11 | v632, v646, v886 (0<-b10/out0/in0, 1<-b5/out1/in1, 2<-b9/out0/in2) | v661 |
| 289 | `0x000000014170f518` | `[]` | 4 | v808, v783 | v782 |
| 290 | `0x000000014170f522` | `[]` | 4 | v782, v786 | v785 |
| 291 | `0x000000014170f52c` | `[]` | 4 | v785, v789 | v788 |
| 292 | `0x000000014170f53d` | `[]` | 5 | v815, v792 | v791 |
| 294 | `0x000000014170f556` | `[]` | 8 | v791, v798 | v797 |
| 298 | `0x000000014170f50c` | `MULTIEQUAL` | 3 | v454, v454, v797 (0<-b1/out0/in0, 1<-b2/out0/in1, 2<-b8/out1/in2) | v808 |
| 300 | `0x000000014170f538` | `MULTIEQUAL` | 5 | v808, v788 (0<-b3/out0/in0, 1<-b4/out0/in1) | v815 |
| 321 | `0x000000014170f561` | `[]` | 7 | v646, v881 | v880 |
| 322 | `0x000000014170f556` | `[]` | 8 | v646, v884 | v883 |
| 323 | `0x000000014170f56c` | `[]` | 9 | v891, v887 | v886 |
| 325 | `0x000000014170f56c` | `MULTIEQUAL` | 9 | v883, v880 (0<-b8/out0/in0, 1<-b7/out0/in1) | v891 |
| 331 | `0x000000014170f518` | `[]` | 4 | v937, v912 | v911 |
| 332 | `0x000000014170f522` | `[]` | 4 | v911, v915 | v914 |
| 333 | `0x000000014170f52c` | `[]` | 4 | v914, v918 | v917 |
| 334 | `0x000000014170f53d` | `[]` | 5 | v944, v921 | v920 |
| 336 | `0x000000014170f556` | `[]` | 8 | v920, v927 | v926 |
| 340 | `0x000000014170f50c` | `MULTIEQUAL` | 3 | v1576, v1577, v926 (0<-b1/out0/in0, 1<-b2/out0/in1, 2<-b8/out1/in2) | v937 |
| 342 | `0x000000014170f538` | `MULTIEQUAL` | 5 | v937, v917 (0<-b3/out0/in0, 1<-b4/out0/in1) | v944 |
| 532 | `0x000000014170f508` | `copy` | 1 | v87 | v1576 |
| 533 | `0x000000014170f508` | `copy` | 2 | v454 | v1577 |
| 534 | `0x000000014170f566` | `(cast)` | 7 | v460 | v1578 |
| 535 | `0x000000014170f571` | `(cast)` | 9 | v463 | v1579 |
| 536 | `0x000000014170f586` | `(cast)` | 10 | v457 | v1580 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v80 | `unique:0x0000000000025200` | 1 bytes | _temporary / unnamed_ | 29 |
| v85 | `ram:0x000000014170f57c` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v87 | `register:0x0000000000000038` | 8 bytes | _temporary / unnamed_ | 32 |
| v88 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v99 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 37 |
| v101 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v119 | `ram:0x000000014170f50c` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v135 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 52 |
| v137 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v151 | `ram:0x000000014170f538` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v157 | `fspec:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v164 | `fspec:native_object_2` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v171 | `fspec:native_object_3` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v220 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 87 |
| v222 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v236 | `ram:0x000000014170f577` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v252 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 99 |
| v266 | `ram:0x000000014170f561` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v274 | `fspec:native_object_4` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v285 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 112 |
| v287 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v299 | `ram:0x000000014170f56c` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v306 | `fspec:native_object_5` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v309 | `const:native_object_6` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v378 | `fspec:native_object_7` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v381 | `const:native_object_6` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v388 | `fspec:native_object_8` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v393 | `fspec:native_object_9` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v396 | `const:native_object_6` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v452 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v454 | `register:0x0000000000000008` | 8 bytes | _Size | _input / undefined_ |
| v457 | `register:0x0000000000000000` | 8 bytes | puVar3 | 154 |
| v460 | `register:0x0000000000000000` | 8 bytes | puVar3 | 148 |
| v462 | `register:0x0000000000000000` | 4 bytes | iVar1 | 107 |
| v463 | `register:0x0000000000000000` | 8 bytes | puVar3 | 120 |
| v465 | `ram:0x0000000141786328` | 8 bytes | DAT_141786328 | 176 |
| v466 | `iop:native_object_10` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v468 | `ram:0x0000000141786328` | 8 bytes | DAT_141786328 | 177 |
| v469 | `iop:native_object_11` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v471 | `ram:0x0000000141786328` | 8 bytes | DAT_141786328 | 178 |
| v472 | `iop:native_object_12` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v474 | `ram:0x0000000141786328` | 8 bytes | DAT_141786328 | 179 |
| v475 | `iop:native_object_13` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v477 | `ram:0x0000000141786328` | 8 bytes | DAT_141786328 | 180 |
| v478 | `iop:native_object_14` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v480 | `ram:0x0000000141786328` | 8 bytes | DAT_141786328 | 181 |
| v481 | `iop:native_object_15` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v483 | `ram:0x0000000141786328` | 8 bytes | DAT_141786328 | 182 |
| v484 | `iop:native_object_16` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v486 | `ram:0x0000000141786328` | 8 bytes | DAT_141786328 | 183 |
| v487 | `iop:native_object_17` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v489 | `ram:0x0000000141786328` | 8 bytes | DAT_141786328 | 184 |
| v490 | `iop:native_object_18` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v491 | `ram:0x0000000141786328` | 8 bytes | DAT_141786328 | 185 |
| v496 | `ram:0x0000000141786328` | 8 bytes | DAT_141786328 | 187 |
| v499 | `ram:0x0000000141786328` | 8 bytes | DAT_141786328 | 188 |
| v503 | `ram:0x0000000141786328` | 8 bytes | DAT_141786328 | 189 |
| v506 | `ram:0x0000000141786328` | 8 bytes | DAT_141786328 | 190 |
| v510 | `ram:0x0000000142ce8908` | 8 bytes | DAT_142ce8908 | 191 |
| v511 | `iop:native_object_10` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v513 | `ram:0x0000000142ce8908` | 8 bytes | DAT_142ce8908 | 192 |
| v514 | `iop:native_object_11` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v516 | `ram:0x0000000142ce8908` | 8 bytes | DAT_142ce8908 | 193 |
| v517 | `iop:native_object_12` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v519 | `ram:0x0000000142ce8908` | 8 bytes | DAT_142ce8908 | 194 |
| v520 | `iop:native_object_13` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v522 | `ram:0x0000000142ce8908` | 8 bytes | DAT_142ce8908 | 195 |
| v523 | `iop:native_object_14` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v525 | `ram:0x0000000142ce8908` | 8 bytes | DAT_142ce8908 | 196 |
| v526 | `iop:native_object_15` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v528 | `ram:0x0000000142ce8908` | 8 bytes | DAT_142ce8908 | 197 |
| v529 | `iop:native_object_16` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v531 | `ram:0x0000000142ce8908` | 8 bytes | DAT_142ce8908 | 198 |
| v532 | `iop:native_object_17` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v534 | `ram:0x0000000142ce8908` | 8 bytes | DAT_142ce8908 | 199 |
| v535 | `iop:native_object_18` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v536 | `ram:0x0000000142ce8908` | 8 bytes | DAT_142ce8908 | 200 |
| v541 | `ram:0x0000000142ce8908` | 8 bytes | DAT_142ce8908 | 202 |
| v544 | `ram:0x0000000142ce8908` | 8 bytes | DAT_142ce8908 | 203 |
| v548 | `ram:0x0000000142ce8908` | 8 bytes | DAT_142ce8908 | 204 |
| v551 | `ram:0x0000000142ce8908` | 8 bytes | DAT_142ce8908 | 205 |
| v555 | `ram:0x0000000142ce9440` | 4 bytes | DAT_142ce9440 | 206 |
| v556 | `iop:native_object_10` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v558 | `ram:0x0000000142ce9440` | 4 bytes | DAT_142ce9440 | 207 |
| v559 | `iop:native_object_11` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v561 | `ram:0x0000000142ce9440` | 4 bytes | DAT_142ce9440 | 208 |
| v562 | `iop:native_object_12` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v564 | `ram:0x0000000142ce9440` | 4 bytes | DAT_142ce9440 | 209 |
| v565 | `iop:native_object_13` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v567 | `ram:0x0000000142ce9440` | 4 bytes | DAT_142ce9440 | 210 |
| v568 | `iop:native_object_14` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v570 | `ram:0x0000000142ce9440` | 4 bytes | DAT_142ce9440 | 211 |
| v571 | `iop:native_object_15` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v573 | `ram:0x0000000142ce9440` | 4 bytes | DAT_142ce9440 | 212 |
| v574 | `iop:native_object_16` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v576 | `ram:0x0000000142ce9440` | 4 bytes | DAT_142ce9440 | 213 |
| v577 | `iop:native_object_17` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v579 | `ram:0x0000000142ce9440` | 4 bytes | DAT_142ce9440 | 214 |
| v580 | `iop:native_object_18` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v581 | `ram:0x0000000142ce9440` | 4 bytes | DAT_142ce9440 | 215 |
| v586 | `ram:0x0000000142ce9440` | 4 bytes | DAT_142ce9440 | 217 |
| v589 | `ram:0x0000000142ce9440` | 4 bytes | DAT_142ce9440 | 218 |
| v593 | `ram:0x0000000142ce9440` | 4 bytes | DAT_142ce9440 | 219 |
| v596 | `ram:0x0000000142ce9440` | 4 bytes | DAT_142ce9440 | 220 |
| v632 | `register:0x0000000000000000` | 8 bytes | iVar2 | 237 |
| v646 | `register:0x0000000000000000` | 8 bytes | iVar2 | 81 |
| v661 | `register:0x0000000000000000` | 8 bytes | iVar2 | 247 |
| v782 | `register:0x0000000000000018` | 8 bytes | _Size | 289 |
| v783 | `iop:native_object_12` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v785 | `register:0x0000000000000018` | 8 bytes | _Size | 290 |
| v786 | `iop:native_object_13` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v788 | `register:0x0000000000000018` | 8 bytes | _Size | 291 |
| v789 | `iop:native_object_14` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v791 | `register:0x0000000000000018` | 8 bytes | _Size | 292 |
| v792 | `iop:native_object_15` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v797 | `register:0x0000000000000018` | 8 bytes | _Size | 294 |
| v798 | `iop:native_object_17` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v808 | `register:0x0000000000000018` | 8 bytes | _Size | 298 |
| v815 | `register:0x0000000000000018` | 8 bytes | _Size | 300 |
| v880 | `register:0x0000000000000030` | 8 bytes | iVar2 | 321 |
| v881 | `iop:native_object_16` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v883 | `register:0x0000000000000030` | 8 bytes | iVar2 | 322 |
| v884 | `iop:native_object_17` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v886 | `register:0x0000000000000030` | 8 bytes | iVar2 | 323 |
| v887 | `iop:native_object_18` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v891 | `register:0x0000000000000030` | 8 bytes | iVar2 | 325 |
| v911 | `register:0x0000000000000038` | 8 bytes | sVar4 | 331 |
| v912 | `iop:native_object_12` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v914 | `register:0x0000000000000038` | 8 bytes | sVar4 | 332 |
| v915 | `iop:native_object_13` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v917 | `register:0x0000000000000038` | 8 bytes | sVar4 | 333 |
| v918 | `iop:native_object_14` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v920 | `register:0x0000000000000038` | 8 bytes | sVar4 | 334 |
| v921 | `iop:native_object_15` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v926 | `register:0x0000000000000038` | 8 bytes | sVar4 | 336 |
| v927 | `iop:native_object_17` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v937 | `register:0x0000000000000038` | 8 bytes | sVar4 | 340 |
| v944 | `register:0x0000000000000038` | 8 bytes | sVar4 | 342 |
| v1386 | `ram:0x0000000141786328` | 8 bytes | DAT_141786328 | _input / undefined_ |
| v1387 | `ram:0x0000000142ce8908` | 8 bytes | DAT_142ce8908 | _input / undefined_ |
| v1388 | `ram:0x0000000142ce9440` | 4 bytes | DAT_142ce9440 | _input / undefined_ |
| v1418 | `const:0x000000000000001e` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1421 | `const:0x00000000000000ff` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1427 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1431 | `const:0x000000000000000c` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1432 | `const:0x000000000000000c` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1433 | `const:0x000000000000000c` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1437 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1574 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1575 | `const:0xffffffffffffffe1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1576 | `unique:0x0000000010000014` | 8 bytes | sVar4 | 532 |
| v1577 | `unique:0x000000001000001c` | 8 bytes | sVar4 | 533 |
| v1578 | `unique:0x0000000010000024` | 8 bytes | _temporary / unnamed_ | 534 |
| v1579 | `unique:0x000000001000002c` | 8 bytes | _temporary / unnamed_ | 535 |
| v1580 | `unique:0x0000000010000034` | 8 bytes | _temporary / unnamed_ | 536 |

#### Native High P-Code listing

```text
bool = %0x00000206:1(0x00014170f505:25) implied (consumed=0xff) (internal=<native-object-address>) (create=0x63)
bool = %0x00000206:1(0x00014170f513:34) implied (consumed=0xff) (internal=<native-object-address>) (create=0x87)
bool = %0x00000206:1(0x00014170f546:57) implied (consumed=0xff) (internal=<native-object-address>) (create=0xdc)
bool = %0x00000206:1(0x00014170f54b:63) implied (consumed=0xff) (internal=<native-object-address>) (create=0xfc)
bool = %0x00000206:1(0x00014170f55b:70) implied (consumed=0xff) (internal=<native-object-address>) (create=0x11d)
bool = u0x00025200:1(0x00014170f4fe:1d) implied (consumed=0xff) (internal=<native-object-address>) (create=0x50)
code() * = r0x000141786328(0x00014170f50c:bc) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1f3)
code() * = r0x000141786328(0x00014170f518:b2) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d7)
code() * = r0x000141786328(0x00014170f522:b3) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1da)
code() * = r0x000141786328(0x00014170f52c:b4) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1dd)
code() * = r0x000141786328(0x00014170f538:be) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1fa)
code() * = r0x000141786328(0x00014170f53d:b5) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e0)
code() * = r0x000141786328(0x00014170f556:b7) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e6)
code() * = r0x000141786328(0x00014170f561:b6) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e3)
code() * = r0x000141786328(0x00014170f56c:b8) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e9)
code() * = r0x000141786328(0x00014170f56c:bb) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1f0)
code() * = r0x000141786328(0x00014170f57c:b0) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d1)
code() * = r0x000141786328(0x00014170f581:b1) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d4)
code() * = r0x000141786328(0x00014170f58e:bd) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1f7)
code() * = r0x000141786328(0x00014170f59d:b9) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1eb)
code() * = r0x000141786328(i) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x56a)
code() = r0x00014170f50c:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x77)
code() = r0x00014170f538:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x97)
code() = r0x00014170f561:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x10a)
code() = r0x00014170f56c:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x12b)
code() = r0x00014170f577:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xec)
code() = r0x00014170f57c:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x55)
int = #0x1e:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x58a)
int = #0xff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x58d)
int = RAX:4(0x00014170f556:6b) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1ce)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x11f)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x626)
int4 = r0x000142ce9440:4(0x00014170f50c:da) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x24d)
int4 = r0x000142ce9440:4(0x00014170f518:d0) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x231)
int4 = r0x000142ce9440:4(0x00014170f522:d1) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x234)
int4 = r0x000142ce9440:4(0x00014170f52c:d2) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x237)
int4 = r0x000142ce9440:4(0x00014170f538:dc) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x254)
int4 = r0x000142ce9440:4(0x00014170f53d:d3) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x23a)
int4 = r0x000142ce9440:4(0x00014170f556:d5) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x240)
int4 = r0x000142ce9440:4(0x00014170f561:d4) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x23d)
int4 = r0x000142ce9440:4(0x00014170f56c:d6) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x243)
int4 = r0x000142ce9440:4(0x00014170f56c:d9) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x24a)
int4 = r0x000142ce9440:4(0x00014170f57c:ce) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x22b)
int4 = r0x000142ce9440:4(0x00014170f581:cf) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x22e)
int4 = r0x000142ce9440:4(0x00014170f58e:db) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x251)
int4 = r0x000142ce9440:4(0x00014170f59d:d7) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x245)
int4 = r0x000142ce9440:4(i) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x56c)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x59d)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x89)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xde)
int8 = %0x00000030(0x00014170f556:142) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x373)
int8 = %0x00000030(0x00014170f561:141) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x370)
int8 = %0x00000030(0x00014170f56c:143) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x376)
int8 = %0x00000030(0x00014170f56c:145) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x37b)
int8 = RAX(0x00014170f53d:51) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x286)
int8 = RAX(0x00014170f58c:ed) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x278)
int8 = RAX(0x00014170f58e:f7) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x295)
int8 = r0x000142ce8908(0x00014170f50c:cb) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x220)
int8 = r0x000142ce8908(0x00014170f518:c1) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x204)
int8 = r0x000142ce8908(0x00014170f522:c2) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x207)
int8 = r0x000142ce8908(0x00014170f52c:c3) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x20a)
int8 = r0x000142ce8908(0x00014170f538:cd) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x227)
int8 = r0x000142ce8908(0x00014170f53d:c4) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x20d)
int8 = r0x000142ce8908(0x00014170f556:c6) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x213)
int8 = r0x000142ce8908(0x00014170f561:c5) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x210)
int8 = r0x000142ce8908(0x00014170f56c:c7) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x216)
int8 = r0x000142ce8908(0x00014170f56c:ca) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x21d)
int8 = r0x000142ce8908(0x00014170f57c:bf) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1fe)
int8 = r0x000142ce8908(0x00014170f581:c0) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x201)
int8 = r0x000142ce8908(0x00014170f58e:cc) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x224)
int8 = r0x000142ce8908(0x00014170f59d:c8) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x218)
int8 = r0x000142ce8908(i) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x56b)
size_t = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x65)
size_t = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x58)
size_t = %0x00000038(0x00014170f500:20) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x57)
size_t = %0x00000038(0x00014170f50c:154) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3a9)
size_t = %0x00000038(0x00014170f518:14b) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x38f)
size_t = %0x00000038(0x00014170f522:14c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x392)
size_t = %0x00000038(0x00014170f52c:14d) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x395)
size_t = %0x00000038(0x00014170f538:156) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3b0)
size_t = %0x00000038(0x00014170f53d:14e) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x398)
size_t = %0x00000038(0x00014170f556:150) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x39e)
size_t = RBX(0x00014170f50c:12a) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x328)
size_t = RBX(0x00014170f518:121) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x30e)
size_t = RBX(0x00014170f522:122) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x311)
size_t = RBX(0x00014170f52c:123) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x314)
size_t = RBX(0x00014170f538:12c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x32f)
size_t = RBX(0x00014170f53d:124) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x317)
size_t = RBX(0x00014170f556:126) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x31d)
size_t = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1c6)
size_t = u0x10000014(0x00014170f508:214) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x628)
size_t = u0x1000001c(0x00014170f508:215) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x629)
uint8 = #0xffffffffffffffe1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x627)
ulong * = RAX(0x00014170f561:94) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1cc)
ulong * = RAX(0x00014170f56c:78) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1cf)
ulong * = RAX(0x00014170f581:9a) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1c9)
xunknown4 * = u0x10000024(0x00014170f566:216) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x62a)
xunknown4 * = u0x1000002c(0x00014170f571:217) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x62b)
xunknown4 * = u0x10000034(0x00014170f586:218) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x62c)
xunknown4 = #0xc:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x597)
xunknown4 = #0xc:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x598)
xunknown4 = #0xc:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x599)
xunknown8 = #0x0 (consumed=0xff) (internal=<native-object-address>) (create=0x593)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1c4)
xunknown8 = #native_object_6 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x135)
xunknown8 = #native_object_6 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17d)
xunknown8 = #native_object_6 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x18c)
xunknown8 = fFUN_141714a74(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa4)
xunknown8 = f_FF_MSGBANNER(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9d)
xunknown8 = f__crtExitProcess(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xab)
xunknown8 = f__doserrno(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x132)
xunknown8 = f__doserrno(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17a)
xunknown8 = f__doserrno(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x189)
xunknown8 = f_callnewh(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x112)
xunknown8 = f_callnewh(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x184)
xunknown8 = i0x00014170f518:3c(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1d8)
xunknown8 = i0x00014170f518:3c(free) (consumed=0x0) (internal=<native-object-address>) (create=0x205)
xunknown8 = i0x00014170f518:3c(free) (consumed=0x0) (internal=<native-object-address>) (create=0x232)
xunknown8 = i0x00014170f518:3c(free) (consumed=0x0) (internal=<native-object-address>) (create=0x30f)
xunknown8 = i0x00014170f518:3c(free) (consumed=0x0) (internal=<native-object-address>) (create=0x390)
xunknown8 = i0x00014170f522:3f(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1db)
xunknown8 = i0x00014170f522:3f(free) (consumed=0x0) (internal=<native-object-address>) (create=0x208)
xunknown8 = i0x00014170f522:3f(free) (consumed=0x0) (internal=<native-object-address>) (create=0x235)
xunknown8 = i0x00014170f522:3f(free) (consumed=0x0) (internal=<native-object-address>) (create=0x312)
xunknown8 = i0x00014170f522:3f(free) (consumed=0x0) (internal=<native-object-address>) (create=0x393)
xunknown8 = i0x00014170f52c:42(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1de)
xunknown8 = i0x00014170f52c:42(free) (consumed=0x0) (internal=<native-object-address>) (create=0x20b)
xunknown8 = i0x00014170f52c:42(free) (consumed=0x0) (internal=<native-object-address>) (create=0x238)
xunknown8 = i0x00014170f52c:42(free) (consumed=0x0) (internal=<native-object-address>) (create=0x315)
xunknown8 = i0x00014170f52c:42(free) (consumed=0x0) (internal=<native-object-address>) (create=0x396)
xunknown8 = i0x00014170f53d:51(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1e1)
xunknown8 = i0x00014170f53d:51(free) (consumed=0x0) (internal=<native-object-address>) (create=0x20e)
xunknown8 = i0x00014170f53d:51(free) (consumed=0x0) (internal=<native-object-address>) (create=0x23b)
xunknown8 = i0x00014170f53d:51(free) (consumed=0x0) (internal=<native-object-address>) (create=0x318)
xunknown8 = i0x00014170f53d:51(free) (consumed=0x0) (internal=<native-object-address>) (create=0x399)
xunknown8 = i0x00014170f556:6b(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1e7)
xunknown8 = i0x00014170f556:6b(free) (consumed=0x0) (internal=<native-object-address>) (create=0x214)
xunknown8 = i0x00014170f556:6b(free) (consumed=0x0) (internal=<native-object-address>) (create=0x241)
xunknown8 = i0x00014170f556:6b(free) (consumed=0x0) (internal=<native-object-address>) (create=0x31e)
xunknown8 = i0x00014170f556:6b(free) (consumed=0x0) (internal=<native-object-address>) (create=0x374)
xunknown8 = i0x00014170f556:6b(free) (consumed=0x0) (internal=<native-object-address>) (create=0x39f)
xunknown8 = i0x00014170f561:94(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1e4)
xunknown8 = i0x00014170f561:94(free) (consumed=0x0) (internal=<native-object-address>) (create=0x211)
xunknown8 = i0x00014170f561:94(free) (consumed=0x0) (internal=<native-object-address>) (create=0x23e)
xunknown8 = i0x00014170f561:94(free) (consumed=0x0) (internal=<native-object-address>) (create=0x371)
xunknown8 = i0x00014170f56c:78(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1ea)
xunknown8 = i0x00014170f56c:78(free) (consumed=0x0) (internal=<native-object-address>) (create=0x217)
xunknown8 = i0x00014170f56c:78(free) (consumed=0x0) (internal=<native-object-address>) (create=0x244)
xunknown8 = i0x00014170f56c:78(free) (consumed=0x0) (internal=<native-object-address>) (create=0x377)
xunknown8 = i0x00014170f57c:98(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1d2)
xunknown8 = i0x00014170f57c:98(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1ff)
xunknown8 = i0x00014170f57c:98(free) (consumed=0x0) (internal=<native-object-address>) (create=0x22c)
xunknown8 = i0x00014170f581:9a(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1d5)
xunknown8 = i0x00014170f581:9a(free) (consumed=0x0) (internal=<native-object-address>) (create=0x202)
xunknown8 = i0x00014170f581:9a(free) (consumed=0x0) (internal=<native-object-address>) (create=0x22f)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

void * __cdecl malloc(size_t _Size)

{
  int iVar1;
  int8 iVar2;
  ulong * puVar3;
  size_t sVar4;

  if (_Size < 0xffffffffffffffe1) {
    sVar4 = 1;
    if (_Size != 0) {
      sVar4 = _Size;
    }
    do {
      if (DAT_142ce8908 == 0) {
        _FF_MSGBANNER();
        FUN_141714a74(0x1e);
        __crtExitProcess(0xff);
      }
      iVar2 = (*DAT_141786328)(DAT_142ce8908,0,sVar4);
      if (iVar2 != 0) goto code_r0x00014170f58e;
      if (DAT_142ce9440 == 0) {
        puVar3 = __doserrno();
        *(undefined4 *)puVar3 = 0xc;
        break;
      }
      iVar1 = _callnewh(_Size);
    } while (iVar1 != 0);
    puVar3 = __doserrno();
    *(undefined4 *)puVar3 = 0xc;
  }
  else {
    _callnewh(_Size);
    puVar3 = __doserrno();
    *(undefined4 *)puVar3 = 0xc;
    iVar2 = 0;
  }
code_r0x00014170f58e:
  return iVar2;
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
bool = %0x00000206:1(0x00014170f505:25) implied (consumed=0xff) (internal=<native-object-address>) (create=0x63)
bool = %0x00000206:1(0x00014170f513:34) implied (consumed=0xff) (internal=<native-object-address>) (create=0x87)
bool = %0x00000206:1(0x00014170f546:57) implied (consumed=0xff) (internal=<native-object-address>) (create=0xdc)
bool = %0x00000206:1(0x00014170f54b:63) implied (consumed=0xff) (internal=<native-object-address>) (create=0xfc)
bool = %0x00000206:1(0x00014170f55b:70) implied (consumed=0xff) (internal=<native-object-address>) (create=0x11d)
bool = u0x00025200:1(0x00014170f4fe:1d) implied (consumed=0xff) (internal=<native-object-address>) (create=0x50)
code() * = r0x000141786328(0x00014170f50c:bc) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1f3)
code() * = r0x000141786328(0x00014170f518:b2) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d7)
code() * = r0x000141786328(0x00014170f522:b3) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1da)
code() * = r0x000141786328(0x00014170f52c:b4) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1dd)
code() * = r0x000141786328(0x00014170f538:be) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1fa)
code() * = r0x000141786328(0x00014170f53d:b5) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e0)
code() * = r0x000141786328(0x00014170f556:b7) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e6)
code() * = r0x000141786328(0x00014170f561:b6) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e3)
code() * = r0x000141786328(0x00014170f56c:b8) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e9)
code() * = r0x000141786328(0x00014170f56c:bb) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1f0)
code() * = r0x000141786328(0x00014170f57c:b0) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d1)
code() * = r0x000141786328(0x00014170f581:b1) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d4)
code() * = r0x000141786328(0x00014170f58e:bd) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1f7)
code() * = r0x000141786328(0x00014170f59d:b9) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1eb)
code() * = r0x000141786328(i) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x56a)
code() = r0x00014170f50c:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x77)
code() = r0x00014170f538:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x97)
code() = r0x00014170f561:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x10a)
code() = r0x00014170f56c:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x12b)
code() = r0x00014170f577:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xec)
code() = r0x00014170f57c:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x55)
int = #0x1e:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x58a)
int = #0xff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x58d)
int = RAX:4(0x00014170f556:6b) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1ce)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x11f)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x626)
int4 = r0x000142ce9440:4(0x00014170f50c:da) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x24d)
int4 = r0x000142ce9440:4(0x00014170f518:d0) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x231)
int4 = r0x000142ce9440:4(0x00014170f522:d1) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x234)
int4 = r0x000142ce9440:4(0x00014170f52c:d2) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x237)
int4 = r0x000142ce9440:4(0x00014170f538:dc) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x254)
int4 = r0x000142ce9440:4(0x00014170f53d:d3) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x23a)
int4 = r0x000142ce9440:4(0x00014170f556:d5) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x240)
int4 = r0x000142ce9440:4(0x00014170f561:d4) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x23d)
int4 = r0x000142ce9440:4(0x00014170f56c:d6) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x243)
int4 = r0x000142ce9440:4(0x00014170f56c:d9) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x24a)
int4 = r0x000142ce9440:4(0x00014170f57c:ce) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x22b)
int4 = r0x000142ce9440:4(0x00014170f581:cf) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x22e)
int4 = r0x000142ce9440:4(0x00014170f58e:db) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x251)
int4 = r0x000142ce9440:4(0x00014170f59d:d7) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x245)
int4 = r0x000142ce9440:4(i) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x56c)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x59d)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x89)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xde)
int8 = %0x00000030(0x00014170f556:142) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x373)
int8 = %0x00000030(0x00014170f561:141) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x370)
int8 = %0x00000030(0x00014170f56c:143) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x376)
int8 = %0x00000030(0x00014170f56c:145) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x37b)
int8 = RAX(0x00014170f53d:51) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x286)
int8 = RAX(0x00014170f58c:ed) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x278)
int8 = RAX(0x00014170f58e:f7) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x295)
int8 = r0x000142ce8908(0x00014170f50c:cb) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x220)
int8 = r0x000142ce8908(0x00014170f518:c1) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x204)
int8 = r0x000142ce8908(0x00014170f522:c2) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x207)
int8 = r0x000142ce8908(0x00014170f52c:c3) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x20a)
int8 = r0x000142ce8908(0x00014170f538:cd) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x227)
int8 = r0x000142ce8908(0x00014170f53d:c4) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x20d)
int8 = r0x000142ce8908(0x00014170f556:c6) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x213)
int8 = r0x000142ce8908(0x00014170f561:c5) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x210)
int8 = r0x000142ce8908(0x00014170f56c:c7) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x216)
int8 = r0x000142ce8908(0x00014170f56c:ca) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x21d)
int8 = r0x000142ce8908(0x00014170f57c:bf) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1fe)
int8 = r0x000142ce8908(0x00014170f581:c0) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x201)
int8 = r0x000142ce8908(0x00014170f58e:cc) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x224)
int8 = r0x000142ce8908(0x00014170f59d:c8) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x218)
int8 = r0x000142ce8908(i) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x56b)
size_t = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x65)
size_t = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x58)
size_t = %0x00000038(0x00014170f500:20) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x57)
size_t = %0x00000038(0x00014170f50c:154) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3a9)
size_t = %0x00000038(0x00014170f518:14b) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x38f)
size_t = %0x00000038(0x00014170f522:14c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x392)
size_t = %0x00000038(0x00014170f52c:14d) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x395)
size_t = %0x00000038(0x00014170f538:156) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3b0)
size_t = %0x00000038(0x00014170f53d:14e) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x398)
size_t = %0x00000038(0x00014170f556:150) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x39e)
size_t = RBX(0x00014170f50c:12a) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x328)
size_t = RBX(0x00014170f518:121) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x30e)
size_t = RBX(0x00014170f522:122) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x311)
size_t = RBX(0x00014170f52c:123) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x314)
size_t = RBX(0x00014170f538:12c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x32f)
size_t = RBX(0x00014170f53d:124) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x317)
size_t = RBX(0x00014170f556:126) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x31d)
size_t = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1c6)
size_t = u0x10000014(0x00014170f508:214) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x628)
size_t = u0x1000001c(0x00014170f508:215) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x629)
uint8 = #0xffffffffffffffe1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x627)
ulong * = RAX(0x00014170f561:94) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1cc)
ulong * = RAX(0x00014170f56c:78) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1cf)
ulong * = RAX(0x00014170f581:9a) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1c9)
xunknown4 * = u0x10000024(0x00014170f566:216) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x62a)
xunknown4 * = u0x1000002c(0x00014170f571:217) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x62b)
xunknown4 * = u0x10000034(0x00014170f586:218) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x62c)
xunknown4 = #0xc:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x597)
xunknown4 = #0xc:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x598)
xunknown4 = #0xc:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x599)
xunknown8 = #0x0 (consumed=0xff) (internal=<native-object-address>) (create=0x593)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1c4)
xunknown8 = #native_object_6 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x135)
xunknown8 = #native_object_6 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17d)
xunknown8 = #native_object_6 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x18c)
xunknown8 = fFUN_141714a74(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa4)
xunknown8 = f_FF_MSGBANNER(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9d)
xunknown8 = f__crtExitProcess(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xab)
xunknown8 = f__doserrno(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x132)
xunknown8 = f__doserrno(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17a)
xunknown8 = f__doserrno(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x189)
xunknown8 = f_callnewh(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x112)
xunknown8 = f_callnewh(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x184)
xunknown8 = i0x00014170f518:3c(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1d8)
xunknown8 = i0x00014170f518:3c(free) (consumed=0x0) (internal=<native-object-address>) (create=0x205)
xunknown8 = i0x00014170f518:3c(free) (consumed=0x0) (internal=<native-object-address>) (create=0x232)
xunknown8 = i0x00014170f518:3c(free) (consumed=0x0) (internal=<native-object-address>) (create=0x30f)
xunknown8 = i0x00014170f518:3c(free) (consumed=0x0) (internal=<native-object-address>) (create=0x390)
xunknown8 = i0x00014170f522:3f(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1db)
xunknown8 = i0x00014170f522:3f(free) (consumed=0x0) (internal=<native-object-address>) (create=0x208)
xunknown8 = i0x00014170f522:3f(free) (consumed=0x0) (internal=<native-object-address>) (create=0x235)
xunknown8 = i0x00014170f522:3f(free) (consumed=0x0) (internal=<native-object-address>) (create=0x312)
xunknown8 = i0x00014170f522:3f(free) (consumed=0x0) (internal=<native-object-address>) (create=0x393)
xunknown8 = i0x00014170f52c:42(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1de)
xunknown8 = i0x00014170f52c:42(free) (consumed=0x0) (internal=<native-object-address>) (create=0x20b)
xunknown8 = i0x00014170f52c:42(free) (consumed=0x0) (internal=<native-object-address>) (create=0x238)
xunknown8 = i0x00014170f52c:42(free) (consumed=0x0) (internal=<native-object-address>) (create=0x315)
xunknown8 = i0x00014170f52c:42(free) (consumed=0x0) (internal=<native-object-address>) (create=0x396)
xunknown8 = i0x00014170f53d:51(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1e1)
xunknown8 = i0x00014170f53d:51(free) (consumed=0x0) (internal=<native-object-address>) (create=0x20e)
xunknown8 = i0x00014170f53d:51(free) (consumed=0x0) (internal=<native-object-address>) (create=0x23b)
xunknown8 = i0x00014170f53d:51(free) (consumed=0x0) (internal=<native-object-address>) (create=0x318)
xunknown8 = i0x00014170f53d:51(free) (consumed=0x0) (internal=<native-object-address>) (create=0x399)
xunknown8 = i0x00014170f556:6b(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1e7)
xunknown8 = i0x00014170f556:6b(free) (consumed=0x0) (internal=<native-object-address>) (create=0x214)
xunknown8 = i0x00014170f556:6b(free) (consumed=0x0) (internal=<native-object-address>) (create=0x241)
xunknown8 = i0x00014170f556:6b(free) (consumed=0x0) (internal=<native-object-address>) (create=0x31e)
xunknown8 = i0x00014170f556:6b(free) (consumed=0x0) (internal=<native-object-address>) (create=0x374)
xunknown8 = i0x00014170f556:6b(free) (consumed=0x0) (internal=<native-object-address>) (create=0x39f)
xunknown8 = i0x00014170f561:94(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1e4)
xunknown8 = i0x00014170f561:94(free) (consumed=0x0) (internal=<native-object-address>) (create=0x211)
xunknown8 = i0x00014170f561:94(free) (consumed=0x0) (internal=<native-object-address>) (create=0x23e)
xunknown8 = i0x00014170f561:94(free) (consumed=0x0) (internal=<native-object-address>) (create=0x371)
xunknown8 = i0x00014170f56c:78(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1ea)
xunknown8 = i0x00014170f56c:78(free) (consumed=0x0) (internal=<native-object-address>) (create=0x217)
xunknown8 = i0x00014170f56c:78(free) (consumed=0x0) (internal=<native-object-address>) (create=0x244)
xunknown8 = i0x00014170f56c:78(free) (consumed=0x0) (internal=<native-object-address>) (create=0x377)
xunknown8 = i0x00014170f57c:98(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1d2)
xunknown8 = i0x00014170f57c:98(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1ff)
xunknown8 = i0x00014170f57c:98(free) (consumed=0x0) (internal=<native-object-address>) (create=0x22c)
xunknown8 = i0x00014170f581:9a(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1d5)
xunknown8 = i0x00014170f581:9a(free) (consumed=0x0) (internal=<native-object-address>) (create=0x202)
xunknown8 = i0x00014170f581:9a(free) (consumed=0x0) (internal=<native-object-address>) (create=0x22f)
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
| `0x000000014170f4fe` | 2 bytes | 29, 31 | 58, 62, 64, 66 |
| `0x000000014170f500` | 5 bytes | 32 | 74, 75, 76, 77, 78, 79 |
| `0x000000014170f505` | 3 bytes | 37 | 87, 89, 91 |
| `0x000000014170f508` | 4 bytes | 45, 532, 533 | 74, 75, 76, 77, 78, 79, 83, 98, 99, 100, 101, 102, 103 |
| `0x000000014170f50c` | 7 bytes | 188, 203, 218, 298, 340 | _none_ |
| `0x000000014170f513` | 3 bytes | 52 | 122, 124, 126 |
| `0x000000014170f516` | 2 bytes | 58 | 118 |
| `0x000000014170f518` | 5 bytes | 60, 178, 193, 208, 289, 331 | 133, 134, 135, 136, 137, 138 |
| `0x000000014170f522` | 5 bytes | 63, 179, 194, 209, 290, 332 | 142, 143, 144, 145, 146, 147, 148, 149 |
| `0x000000014170f52c` | 5 bytes | 66, 180, 195, 210, 291, 333 | 153, 154, 155, 156, 157, 158, 159, 160 |
| `0x000000014170f538` | 3 bytes | 190, 205, 220, 300, 342 | _none_ |
| `0x000000014170f53d` | 6 bytes | 81, 181, 196, 211, 292, 334 | 167, 168, 169, 170, 171, 172, 173, 174, 175, 176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191, 192 |
| `0x000000014170f546` | 3 bytes | 87 | 200, 202, 204 |
| `0x000000014170f549` | 2 bytes | 93 | 196, 208, 209, 210, 211, 212, 213 |
| `0x000000014170f54b` | 6 bytes | 99 | 220, 222, 224 |
| `0x000000014170f551` | 2 bytes | 104 | 216 |
| `0x000000014170f556` | 5 bytes | 107, 183, 198, 213, 294, 322, 336 | 273, 274, 275, 276, 277, 278, 279, 280, 281, 282, 283, 284 |
| `0x000000014170f55b` | 2 bytes | 112 | 294, 296, 298 |
| `0x000000014170f55d` | 2 bytes | 117 | 290 |
| `0x000000014170f561` | 5 bytes | 148, 182, 197, 212, 321 | 231, 232, 233, 234, 235, 236, 237, 238, 239, 240 |
| `0x000000014170f566` | 6 bytes | 150, 534 | 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255, 256, 257, 258, 259, 260, 261, 265, 266, 267, 268 |
| `0x000000014170f56c` | 5 bytes | 120, 184, 187, 199, 202, 214, 217, 323, 325 | 305, 306, 307, 308, 309, 310, 311, 312, 313, 314 |
| `0x000000014170f571` | 6 bytes | 122, 535 | 318, 319, 320, 321, 322, 323, 324, 325, 326, 327, 328, 329, 330, 331, 332, 333, 334, 335 |
| `0x000000014170f57c` | 5 bytes | 152, 176, 191, 206 | 346, 347, 348, 349, 350, 351, 352, 353 |
| `0x000000014170f581` | 5 bytes | 154, 177, 192, 207 | 357, 358, 359, 360, 361, 362, 363, 364, 365, 366 |
| `0x000000014170f586` | 6 bytes | 156, 536 | 370, 371, 372, 373, 374, 375, 376, 377, 378, 379, 380, 381, 382, 383, 384, 385, 386, 387 |
| `0x000000014170f58c` | 2 bytes | 237 | 391, 392, 393, 394, 395, 396 |
| `0x000000014170f58e` | 5 bytes | 189, 204, 219, 247 | _none_ |
| `0x000000014170f59d` | 1 bytes | 146, 185, 200, 215 | 407, 408, 409, 410 |

#### Debug instruction-to-C anchors

These debugger-oriented mappings associate each instruction with one source-line anchor; they are separate from the exact native Clang/P-Code provenance above.

| Machine address | Instruction length | C markup anchor | Mapping kind |
| --- | ---: | ---: | --- |
| `0x000000014170f4e8` | 5 bytes | 273 | data flow |
| `0x000000014170f4ed` | 5 bytes | 273 | coverage |
| `0x000000014170f4f2` | 1 bytes | 167 | data flow |
| `0x000000014170f4f3` | 4 bytes | 167 | coverage |
| `0x000000014170f4f7` | 3 bytes | 98 | data flow |
| `0x000000014170f4fa` | 4 bytes | 98 | data flow |
| `0x000000014170f4fe` | 2 bytes | 74 | coverage |
| `0x000000014170f500` | 5 bytes | 74 | semantic |
| `0x000000014170f505` | 3 bytes | 98 | data flow |
| `0x000000014170f508` | 4 bytes | 74 | semantic |
| `0x000000014170f50c` | 7 bytes | 98 | data flow |
| `0x000000014170f513` | 3 bytes | 98 | data flow |
| `0x000000014170f516` | 2 bytes | 167 | data flow |
| `0x000000014170f518` | 5 bytes | 133 | semantic |
| `0x000000014170f51d` | 5 bytes | 98 | data flow |
| `0x000000014170f522` | 5 bytes | 142 | semantic |
| `0x000000014170f527` | 5 bytes | 98 | data flow |
| `0x000000014170f52c` | 5 bytes | 153 | semantic |
| `0x000000014170f531` | 7 bytes | 167 | data flow |
| `0x000000014170f538` | 3 bytes | 167 | data flow |
| `0x000000014170f53b` | 2 bytes | 167 | coverage |
| `0x000000014170f53d` | 6 bytes | 167 | semantic |
| `0x000000014170f543` | 3 bytes | 167 | data flow |
| `0x000000014170f546` | 3 bytes | 167 | data flow |
| `0x000000014170f549` | 2 bytes | 208 | semantic |
| `0x000000014170f54b` | 6 bytes | 273 | data flow |
| `0x000000014170f551` | 2 bytes | 273 | coverage |
| `0x000000014170f553` | 3 bytes | 273 | data flow |
| `0x000000014170f556` | 5 bytes | 273 | semantic |
| `0x000000014170f55b` | 2 bytes | 273 | data flow |
| `0x000000014170f55d` | 2 bytes | 273 | data flow |
| `0x000000014170f55f` | 2 bytes | 273 | coverage |
| `0x000000014170f561` | 5 bytes | 231 | semantic |
| `0x000000014170f566` | 6 bytes | 244 | semantic |
| `0x000000014170f56c` | 5 bytes | 305 | semantic |
| `0x000000014170f571` | 6 bytes | 318 | semantic |
| `0x000000014170f577` | 3 bytes | 318 | data flow |
| `0x000000014170f57a` | 2 bytes | 346 | coverage |
| `0x000000014170f57c` | 5 bytes | 346 | semantic |
| `0x000000014170f581` | 5 bytes | 357 | semantic |
| `0x000000014170f586` | 6 bytes | 370 | semantic |
| `0x000000014170f58c` | 2 bytes | 391 | semantic |
| `0x000000014170f58e` | 5 bytes | 273 | data flow |
| `0x000000014170f593` | 5 bytes | 273 | coverage |
| `0x000000014170f598` | 4 bytes | 167 | coverage |
| `0x000000014170f59c` | 1 bytes | 167 | data flow |
| `0x000000014170f59d` | 1 bytes | 407 | semantic |

#### Clang markup nodes

| Node | Parent | Statement | Element | Content | Selectable | Primary operation | Operation refs | Varnode | Field offset | Originating machine addresses |
| ---: | ---: | ---: | --- | --- | --- | ---: | --- | ---: | ---: | --- |
| 0 | _none_ | _none_ | function |  | no | _none_ |  | _none_ |  | _none_ |
| 1 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 2 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 3 | 0 | _none_ | funcproto |  | no | _none_ |  | _none_ |  | _none_ |
| 4 | 3 | _none_ | return_type |  | yes | _none_ |  | 661 |  | _none_ |
| 5 | 4 | _none_ | type | void * | yes | _none_ |  | _none_ |  | _none_ |
| 6 | 4 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 7 | 4 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 8 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 9 | 3 | _none_ | syntax | __cdecl | yes | _none_ |  | _none_ |  | _none_ |
| 10 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 11 | 3 | _none_ | funcname | malloc | yes | _none_ |  | _none_ |  | _none_ |
| 12 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 13 | 3 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 14 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 15 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 16 | 15 | _none_ | type | size_t | yes | _none_ |  | _none_ |  | _none_ |
| 17 | 15 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 18 | 15 | _none_ | variable | _Size | yes | _none_ |  | _none_ |  | _none_ |
| 19 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 20 | 3 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 21 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 22 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 23 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 24 | 0 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 25 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 26 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 27 | 26 | _none_ | type | int | yes | _none_ |  | _none_ |  | _none_ |
| 28 | 26 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 29 | 26 | _none_ | variable | iVar1 | yes | _none_ |  | _none_ |  | _none_ |
| 30 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 31 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 32 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 33 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 34 | 33 | _none_ | type | int8 | yes | _none_ |  | _none_ |  | _none_ |
| 35 | 33 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 36 | 33 | _none_ | variable | iVar2 | yes | _none_ |  | _none_ |  | _none_ |
| 37 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 38 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 39 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 40 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 41 | 40 | _none_ | type | ulong * | yes | _none_ |  | _none_ |  | _none_ |
| 42 | 40 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 43 | 40 | _none_ | variable | puVar3 | yes | _none_ |  | _none_ |  | _none_ |
| 44 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 45 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 46 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 47 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 48 | 47 | _none_ | type | size_t | yes | _none_ |  | _none_ |  | _none_ |
| 49 | 47 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 50 | 47 | _none_ | variable | sVar4 | yes | _none_ |  | _none_ |  | _none_ |
| 51 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 52 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 53 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 54 | 0 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 55 | 54 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 56 | 55 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 57 | 55 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 58 | 55 | _none_ | op | if | yes | 31 | 31 | _none_ |  | `0x000000014170f4fe` |
| 59 | 55 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 60 | 55 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 61 | 55 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 62 | 55 | _none_ | variable | _Size | yes | 29 | 29 | 454 |  | `0x000000014170f4fe` |
| 63 | 55 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 64 | 55 | _none_ | op | < | yes | 29 | 29 | _none_ |  | `0x000000014170f4fe` |
| 65 | 55 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 66 | 55 | _none_ | variable | 0xffffffffffffffe1 | yes | 29 | 29 | 1575 |  | `0x000000014170f4fe` |
| 67 | 55 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 68 | 55 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 69 | 55 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 70 | 55 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 71 | 55 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 72 | 71 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 73 | 72 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 74 | 72 | 74 | statement |  | no | 532 | 32, 532 | _none_ |  | `0x000000014170f500`, `0x000000014170f508` |
| 75 | 74 | 74 | variable | sVar4 | yes | 532 | 32, 532 | 1576 |  | `0x000000014170f500`, `0x000000014170f508` |
| 76 | 74 | 74 | syntax |  | yes | _none_ | 32, 532 | _none_ |  | `0x000000014170f500`, `0x000000014170f508` |
| 77 | 74 | 74 | op | = | yes | 532 | 32, 532 | _none_ |  | `0x000000014170f500`, `0x000000014170f508` |
| 78 | 74 | 74 | syntax |  | yes | _none_ | 32, 532 | _none_ |  | `0x000000014170f500`, `0x000000014170f508` |
| 79 | 74 | 74 | variable | 1 | yes | 32 | 32, 532 | 88 |  | `0x000000014170f500`, `0x000000014170f508` |
| 80 | 72 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 81 | 72 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 82 | 72 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 83 | 72 | _none_ | op | if | yes | 45 | 45 | _none_ |  | `0x000000014170f508` |
| 84 | 72 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 85 | 72 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 86 | 72 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 87 | 72 | _none_ | variable | _Size | yes | 37 | 37 | 454 |  | `0x000000014170f505` |
| 88 | 72 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 89 | 72 | _none_ | op | != | yes | 37 | 37 | _none_ |  | `0x000000014170f505` |
| 90 | 72 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 91 | 72 | _none_ | variable | 0 | yes | 37 | 37 | 101 |  | `0x000000014170f505` |
| 92 | 72 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 93 | 72 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 94 | 72 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 95 | 72 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 96 | 72 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 97 | 96 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 98 | 96 | 98 | statement |  | no | 533 | 533 | _none_ |  | `0x000000014170f508` |
| 99 | 98 | 98 | variable | sVar4 | yes | 533 | 533 | 1577 |  | `0x000000014170f508` |
| 100 | 98 | 98 | syntax |  | yes | _none_ | 533 | _none_ |  | `0x000000014170f508` |
| 101 | 98 | 98 | op | = | yes | 533 | 533 | _none_ |  | `0x000000014170f508` |
| 102 | 98 | 98 | syntax |  | yes | _none_ | 533 | _none_ |  | `0x000000014170f508` |
| 103 | 98 | 98 | variable | _Size | yes | 533 | 533 | 454 |  | `0x000000014170f508` |
| 104 | 96 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 105 | 96 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 106 | 72 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 107 | 72 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 108 | 71 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 109 | 108 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 110 | 108 | _none_ | syntax | do | yes | _none_ |  | _none_ |  | _none_ |
| 111 | 108 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 112 | 108 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 113 | 108 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 114 | 113 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 115 | 114 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 116 | 115 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 117 | 116 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 118 | 116 | _none_ | op | if | yes | 58 | 58 | _none_ |  | `0x000000014170f516` |
| 119 | 116 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 120 | 116 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 121 | 116 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 122 | 116 | _none_ | variable | DAT_142ce8908 | yes | 52 | 52 | 544 |  | `0x000000014170f513` |
| 123 | 116 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 124 | 116 | _none_ | op | == | yes | 52 | 52 | _none_ |  | `0x000000014170f513` |
| 125 | 116 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 126 | 116 | _none_ | variable | 0 | yes | 52 | 52 | 137 |  | `0x000000014170f513` |
| 127 | 116 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 128 | 116 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 129 | 116 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 130 | 116 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 131 | 116 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 132 | 131 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 133 | 131 | 133 | statement |  | no | 60 | 60 | _none_ |  | `0x000000014170f518` |
| 134 | 133 | 133 | funcname | _FF_MSGBANNER | yes | 60 | 60 | _none_ |  | `0x000000014170f518` |
| 135 | 133 | 133 | syntax |  | yes | _none_ | 60 | _none_ |  | `0x000000014170f518` |
| 136 | 133 | 133 | syntax | ( | yes | _none_ | 60 | _none_ |  | `0x000000014170f518` |
| 137 | 133 | 133 | syntax |  | yes | _none_ | 60 | _none_ |  | `0x000000014170f518` |
| 138 | 133 | 133 | syntax | ) | yes | _none_ | 60 | _none_ |  | `0x000000014170f518` |
| 139 | 131 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 140 | 131 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 141 | 131 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 142 | 131 | 142 | statement |  | no | 63 | 63 | _none_ |  | `0x000000014170f522` |
| 143 | 142 | 142 | funcname | FUN_141714a74 | yes | 63 | 63 | _none_ |  | `0x000000014170f522` |
| 144 | 142 | 142 | syntax |  | yes | _none_ | 63 | _none_ |  | `0x000000014170f522` |
| 145 | 142 | 142 | syntax | ( | yes | _none_ | 63 | _none_ |  | `0x000000014170f522` |
| 146 | 142 | 142 | syntax |  | yes | _none_ | 63 | _none_ |  | `0x000000014170f522` |
| 147 | 142 | 142 | variable | 0x1e | yes | 63 | 63 | 1418 |  | `0x000000014170f522` |
| 148 | 142 | 142 | syntax |  | yes | _none_ | 63 | _none_ |  | `0x000000014170f522` |
| 149 | 142 | 142 | syntax | ) | yes | _none_ | 63 | _none_ |  | `0x000000014170f522` |
| 150 | 131 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 151 | 131 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 152 | 131 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 153 | 131 | 153 | statement |  | no | 66 | 66 | _none_ |  | `0x000000014170f52c` |
| 154 | 153 | 153 | funcname | __crtExitProcess | yes | 66 | 66 | _none_ |  | `0x000000014170f52c` |
| 155 | 153 | 153 | syntax |  | yes | _none_ | 66 | _none_ |  | `0x000000014170f52c` |
| 156 | 153 | 153 | syntax | ( | yes | _none_ | 66 | _none_ |  | `0x000000014170f52c` |
| 157 | 153 | 153 | syntax |  | yes | _none_ | 66 | _none_ |  | `0x000000014170f52c` |
| 158 | 153 | 153 | variable | 0xff | yes | 66 | 66 | 1421 |  | `0x000000014170f52c` |
| 159 | 153 | 153 | syntax |  | yes | _none_ | 66 | _none_ |  | `0x000000014170f52c` |
| 160 | 153 | 153 | syntax | ) | yes | _none_ | 66 | _none_ |  | `0x000000014170f52c` |
| 161 | 131 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 162 | 131 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 163 | 116 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 164 | 116 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 165 | 115 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 166 | 165 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 167 | 165 | 167 | statement |  | no | 81 | 81 | _none_ |  | `0x000000014170f53d` |
| 168 | 167 | 167 | variable | iVar2 | yes | 81 | 81 | 646 |  | `0x000000014170f53d` |
| 169 | 167 | 167 | syntax |  | yes | _none_ | 81 | _none_ |  | `0x000000014170f53d` |
| 170 | 167 | 167 | op | = | yes | 81 | 81 | _none_ |  | `0x000000014170f53d` |
| 171 | 167 | 167 | syntax |  | yes | _none_ | 81 | _none_ |  | `0x000000014170f53d` |
| 172 | 167 | 167 | syntax | ( | yes | _none_ | 81 | _none_ |  | `0x000000014170f53d` |
| 173 | 167 | 167 | syntax |  | yes | _none_ | 81 | _none_ |  | `0x000000014170f53d` |
| 174 | 167 | 167 | op | * | yes | 81 | 81 | _none_ |  | `0x000000014170f53d` |
| 175 | 167 | 167 | syntax |  | yes | _none_ | 81 | _none_ |  | `0x000000014170f53d` |
| 176 | 167 | 167 | variable | DAT_141786328 | yes | 81 | 81 | 506 |  | `0x000000014170f53d` |
| 177 | 167 | 167 | syntax |  | yes | _none_ | 81 | _none_ |  | `0x000000014170f53d` |
| 178 | 167 | 167 | syntax | ) | yes | _none_ | 81 | _none_ |  | `0x000000014170f53d` |
| 179 | 167 | 167 | syntax |  | yes | _none_ | 81 | _none_ |  | `0x000000014170f53d` |
| 180 | 167 | 167 | syntax | ( | yes | _none_ | 81 | _none_ |  | `0x000000014170f53d` |
| 181 | 167 | 167 | syntax |  | yes | _none_ | 81 | _none_ |  | `0x000000014170f53d` |
| 182 | 167 | 167 | variable | DAT_142ce8908 | yes | 81 | 81 | 551 |  | `0x000000014170f53d` |
| 183 | 167 | 167 | syntax |  | yes | _none_ | 81 | _none_ |  | `0x000000014170f53d` |
| 184 | 167 | 167 | op | , | yes | 81 | 81 | _none_ |  | `0x000000014170f53d` |
| 185 | 167 | 167 | syntax |  | yes | _none_ | 81 | _none_ |  | `0x000000014170f53d` |
| 186 | 167 | 167 | variable | 0 | yes | 81 | 81 | 1427 |  | `0x000000014170f53d` |
| 187 | 167 | 167 | syntax |  | yes | _none_ | 81 | _none_ |  | `0x000000014170f53d` |
| 188 | 167 | 167 | op | , | yes | 81 | 81 | _none_ |  | `0x000000014170f53d` |
| 189 | 167 | 167 | syntax |  | yes | _none_ | 81 | _none_ |  | `0x000000014170f53d` |
| 190 | 167 | 167 | variable | sVar4 | yes | 81 | 81 | 944 |  | `0x000000014170f53d` |
| 191 | 167 | 167 | syntax |  | yes | _none_ | 81 | _none_ |  | `0x000000014170f53d` |
| 192 | 167 | 167 | syntax | ) | yes | _none_ | 81 | _none_ |  | `0x000000014170f53d` |
| 193 | 165 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 194 | 165 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 195 | 115 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 196 | 115 | _none_ | op | if | yes | 93 | 93 | _none_ |  | `0x000000014170f549` |
| 197 | 115 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 198 | 115 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 199 | 115 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 200 | 115 | _none_ | variable | iVar2 | yes | 87 | 87 | 646 |  | `0x000000014170f546` |
| 201 | 115 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 202 | 115 | _none_ | op | != | yes | 87 | 87 | _none_ |  | `0x000000014170f546` |
| 203 | 115 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 204 | 115 | _none_ | variable | 0 | yes | 87 | 87 | 222 |  | `0x000000014170f546` |
| 205 | 115 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 206 | 115 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 207 | 115 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 208 | 115 | 208 | statement |  | no | 93 | 93 | _none_ |  | `0x000000014170f549` |
| 209 | 208 | 208 | syntax | goto | yes | _none_ | 93 | _none_ |  | `0x000000014170f549` |
| 210 | 208 | 208 | syntax |  | yes | _none_ | 93 | _none_ |  | `0x000000014170f549` |
| 211 | 208 | 208 | label | code_r0x00014170f58e | yes | _none_ | 93 | _none_ | 5392889230 bytes | `0x000000014170f549` |
| 212 | 208 | 208 | syntax |  | yes | _none_ | 93 | _none_ |  | `0x000000014170f549` |
| 213 | 208 | 208 | syntax | ; | yes | _none_ | 93 | _none_ |  | `0x000000014170f549` |
| 214 | 114 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 215 | 114 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 216 | 114 | _none_ | op | if | yes | 104 | 104 | _none_ |  | `0x000000014170f551` |
| 217 | 114 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 218 | 114 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 219 | 114 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 220 | 114 | _none_ | variable | DAT_142ce9440 | yes | 99 | 99 | 570 |  | `0x000000014170f54b` |
| 221 | 114 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 222 | 114 | _none_ | op | == | yes | 99 | 99 | _none_ |  | `0x000000014170f54b` |
| 223 | 114 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 224 | 114 | _none_ | variable | 0 | yes | 99 | 99 | 1574 |  | `0x000000014170f54b` |
| 225 | 114 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 226 | 114 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 227 | 114 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 228 | 114 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 229 | 114 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 230 | 229 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 231 | 229 | 231 | statement |  | no | 148 | 148 | _none_ |  | `0x000000014170f561` |
| 232 | 231 | 231 | variable | puVar3 | yes | 148 | 148 | 460 |  | `0x000000014170f561` |
| 233 | 231 | 231 | syntax |  | yes | _none_ | 148 | _none_ |  | `0x000000014170f561` |
| 234 | 231 | 231 | op | = | yes | 148 | 148 | _none_ |  | `0x000000014170f561` |
| 235 | 231 | 231 | syntax |  | yes | _none_ | 148 | _none_ |  | `0x000000014170f561` |
| 236 | 231 | 231 | funcname | __doserrno | yes | 148 | 148 | _none_ |  | `0x000000014170f561` |
| 237 | 231 | 231 | syntax |  | yes | _none_ | 148 | _none_ |  | `0x000000014170f561` |
| 238 | 231 | 231 | syntax | ( | yes | _none_ | 148 | _none_ |  | `0x000000014170f561` |
| 239 | 231 | 231 | syntax |  | yes | _none_ | 148 | _none_ |  | `0x000000014170f561` |
| 240 | 231 | 231 | syntax | ) | yes | _none_ | 148 | _none_ |  | `0x000000014170f561` |
| 241 | 229 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 242 | 229 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 243 | 229 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 244 | 229 | 244 | statement |  | no | 150 | 150, 534 | _none_ |  | `0x000000014170f566` |
| 245 | 244 | 244 | op | * | yes | 150 | 150, 534 | _none_ |  | `0x000000014170f566` |
| 246 | 244 | 244 | syntax |  | yes | _none_ | 150, 534 | _none_ |  | `0x000000014170f566` |
| 247 | 244 | 244 | syntax | ( | yes | _none_ | 150, 534 | _none_ |  | `0x000000014170f566` |
| 248 | 244 | 244 | syntax |  | yes | _none_ | 150, 534 | _none_ |  | `0x000000014170f566` |
| 249 | 244 | 244 | type | undefined4 | yes | _none_ | 150, 534 | _none_ |  | `0x000000014170f566` |
| 250 | 244 | 244 | syntax |  | yes | _none_ | 150, 534 | _none_ |  | `0x000000014170f566` |
| 251 | 244 | 244 | op | * | yes | _none_ | 150, 534 | _none_ |  | `0x000000014170f566` |
| 252 | 244 | 244 | syntax |  | yes | _none_ | 150, 534 | _none_ |  | `0x000000014170f566` |
| 253 | 244 | 244 | syntax |  | yes | _none_ | 150, 534 | _none_ |  | `0x000000014170f566` |
| 254 | 244 | 244 | syntax |  | yes | _none_ | 150, 534 | _none_ |  | `0x000000014170f566` |
| 255 | 244 | 244 | syntax | ) | yes | _none_ | 150, 534 | _none_ |  | `0x000000014170f566` |
| 256 | 244 | 244 | syntax |  | yes | _none_ | 150, 534 | _none_ |  | `0x000000014170f566` |
| 257 | 244 | 244 | variable | puVar3 | yes | 534 | 150, 534 | 460 |  | `0x000000014170f566` |
| 258 | 244 | 244 | syntax |  | yes | _none_ | 150, 534 | _none_ |  | `0x000000014170f566` |
| 259 | 244 | 244 | op | = | yes | 150 | 150, 534 | _none_ |  | `0x000000014170f566` |
| 260 | 244 | 244 | syntax |  | yes | _none_ | 150, 534 | _none_ |  | `0x000000014170f566` |
| 261 | 244 | 244 | variable | 0xc | yes | 150 | 150, 534 | 1431 |  | `0x000000014170f566` |
| 262 | 229 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 263 | 229 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 264 | 229 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 265 | 229 | 265 | statement |  | no | 150 | 150 | _none_ |  | `0x000000014170f566` |
| 266 | 265 | 265 | syntax | break | yes | _none_ | 150 | _none_ |  | `0x000000014170f566` |
| 267 | 265 | 265 | syntax |  | yes | _none_ | 150 | _none_ |  | `0x000000014170f566` |
| 268 | 265 | 265 | syntax | ; | yes | _none_ | 150 | _none_ |  | `0x000000014170f566` |
| 269 | 114 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 270 | 114 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 271 | 113 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 272 | 271 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 273 | 271 | 273 | statement |  | no | 107 | 107 | _none_ |  | `0x000000014170f556` |
| 274 | 273 | 273 | variable | iVar1 | yes | 107 | 107 | 462 |  | `0x000000014170f556` |
| 275 | 273 | 273 | syntax |  | yes | _none_ | 107 | _none_ |  | `0x000000014170f556` |
| 276 | 273 | 273 | op | = | yes | 107 | 107 | _none_ |  | `0x000000014170f556` |
| 277 | 273 | 273 | syntax |  | yes | _none_ | 107 | _none_ |  | `0x000000014170f556` |
| 278 | 273 | 273 | funcname | _callnewh | yes | 107 | 107 | _none_ |  | `0x000000014170f556` |
| 279 | 273 | 273 | syntax |  | yes | _none_ | 107 | _none_ |  | `0x000000014170f556` |
| 280 | 273 | 273 | syntax | ( | yes | _none_ | 107 | _none_ |  | `0x000000014170f556` |
| 281 | 273 | 273 | syntax |  | yes | _none_ | 107 | _none_ |  | `0x000000014170f556` |
| 282 | 273 | 273 | variable | _Size | yes | 107 | 107 | 791 |  | `0x000000014170f556` |
| 283 | 273 | 273 | syntax |  | yes | _none_ | 107 | _none_ |  | `0x000000014170f556` |
| 284 | 273 | 273 | syntax | ) | yes | _none_ | 107 | _none_ |  | `0x000000014170f556` |
| 285 | 271 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 286 | 271 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 287 | 108 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 288 | 108 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 289 | 108 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 290 | 108 | _none_ | op | while | yes | 117 | 117 | _none_ |  | `0x000000014170f55d` |
| 291 | 108 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 292 | 108 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 293 | 108 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 294 | 108 | _none_ | variable | iVar1 | yes | 112 | 112 | 462 |  | `0x000000014170f55b` |
| 295 | 108 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 296 | 108 | _none_ | op | != | yes | 112 | 112 | _none_ |  | `0x000000014170f55b` |
| 297 | 108 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 298 | 108 | _none_ | variable | 0 | yes | 112 | 112 | 287 |  | `0x000000014170f55b` |
| 299 | 108 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 300 | 108 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 301 | 108 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 302 | 108 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 303 | 71 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 304 | 303 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 305 | 303 | 305 | statement |  | no | 120 | 120 | _none_ |  | `0x000000014170f56c` |
| 306 | 305 | 305 | variable | puVar3 | yes | 120 | 120 | 463 |  | `0x000000014170f56c` |
| 307 | 305 | 305 | syntax |  | yes | _none_ | 120 | _none_ |  | `0x000000014170f56c` |
| 308 | 305 | 305 | op | = | yes | 120 | 120 | _none_ |  | `0x000000014170f56c` |
| 309 | 305 | 305 | syntax |  | yes | _none_ | 120 | _none_ |  | `0x000000014170f56c` |
| 310 | 305 | 305 | funcname | __doserrno | yes | 120 | 120 | _none_ |  | `0x000000014170f56c` |
| 311 | 305 | 305 | syntax |  | yes | _none_ | 120 | _none_ |  | `0x000000014170f56c` |
| 312 | 305 | 305 | syntax | ( | yes | _none_ | 120 | _none_ |  | `0x000000014170f56c` |
| 313 | 305 | 305 | syntax |  | yes | _none_ | 120 | _none_ |  | `0x000000014170f56c` |
| 314 | 305 | 305 | syntax | ) | yes | _none_ | 120 | _none_ |  | `0x000000014170f56c` |
| 315 | 303 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 316 | 303 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 317 | 303 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 318 | 303 | 318 | statement |  | no | 122 | 122, 535 | _none_ |  | `0x000000014170f571` |
| 319 | 318 | 318 | op | * | yes | 122 | 122, 535 | _none_ |  | `0x000000014170f571` |
| 320 | 318 | 318 | syntax |  | yes | _none_ | 122, 535 | _none_ |  | `0x000000014170f571` |
| 321 | 318 | 318 | syntax | ( | yes | _none_ | 122, 535 | _none_ |  | `0x000000014170f571` |
| 322 | 318 | 318 | syntax |  | yes | _none_ | 122, 535 | _none_ |  | `0x000000014170f571` |
| 323 | 318 | 318 | type | undefined4 | yes | _none_ | 122, 535 | _none_ |  | `0x000000014170f571` |
| 324 | 318 | 318 | syntax |  | yes | _none_ | 122, 535 | _none_ |  | `0x000000014170f571` |
| 325 | 318 | 318 | op | * | yes | _none_ | 122, 535 | _none_ |  | `0x000000014170f571` |
| 326 | 318 | 318 | syntax |  | yes | _none_ | 122, 535 | _none_ |  | `0x000000014170f571` |
| 327 | 318 | 318 | syntax |  | yes | _none_ | 122, 535 | _none_ |  | `0x000000014170f571` |
| 328 | 318 | 318 | syntax |  | yes | _none_ | 122, 535 | _none_ |  | `0x000000014170f571` |
| 329 | 318 | 318 | syntax | ) | yes | _none_ | 122, 535 | _none_ |  | `0x000000014170f571` |
| 330 | 318 | 318 | syntax |  | yes | _none_ | 122, 535 | _none_ |  | `0x000000014170f571` |
| 331 | 318 | 318 | variable | puVar3 | yes | 535 | 122, 535 | 463 |  | `0x000000014170f571` |
| 332 | 318 | 318 | syntax |  | yes | _none_ | 122, 535 | _none_ |  | `0x000000014170f571` |
| 333 | 318 | 318 | op | = | yes | 122 | 122, 535 | _none_ |  | `0x000000014170f571` |
| 334 | 318 | 318 | syntax |  | yes | _none_ | 122, 535 | _none_ |  | `0x000000014170f571` |
| 335 | 318 | 318 | variable | 0xc | yes | 122 | 122, 535 | 1432 |  | `0x000000014170f571` |
| 336 | 303 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 337 | 303 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 338 | 55 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 339 | 55 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 340 | 55 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 341 | 55 | _none_ | syntax | else | yes | _none_ |  | _none_ |  | _none_ |
| 342 | 55 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 343 | 55 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 344 | 55 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 345 | 344 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 346 | 344 | 346 | statement |  | no | 152 | 152 | _none_ |  | `0x000000014170f57c` |
| 347 | 346 | 346 | funcname | _callnewh | yes | 152 | 152 | _none_ |  | `0x000000014170f57c` |
| 348 | 346 | 346 | syntax |  | yes | _none_ | 152 | _none_ |  | `0x000000014170f57c` |
| 349 | 346 | 346 | syntax | ( | yes | _none_ | 152 | _none_ |  | `0x000000014170f57c` |
| 350 | 346 | 346 | syntax |  | yes | _none_ | 152 | _none_ |  | `0x000000014170f57c` |
| 351 | 346 | 346 | variable | _Size | yes | 152 | 152 | 454 |  | `0x000000014170f57c` |
| 352 | 346 | 346 | syntax |  | yes | _none_ | 152 | _none_ |  | `0x000000014170f57c` |
| 353 | 346 | 346 | syntax | ) | yes | _none_ | 152 | _none_ |  | `0x000000014170f57c` |
| 354 | 344 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 355 | 344 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 356 | 344 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 357 | 344 | 357 | statement |  | no | 154 | 154 | _none_ |  | `0x000000014170f581` |
| 358 | 357 | 357 | variable | puVar3 | yes | 154 | 154 | 457 |  | `0x000000014170f581` |
| 359 | 357 | 357 | syntax |  | yes | _none_ | 154 | _none_ |  | `0x000000014170f581` |
| 360 | 357 | 357 | op | = | yes | 154 | 154 | _none_ |  | `0x000000014170f581` |
| 361 | 357 | 357 | syntax |  | yes | _none_ | 154 | _none_ |  | `0x000000014170f581` |
| 362 | 357 | 357 | funcname | __doserrno | yes | 154 | 154 | _none_ |  | `0x000000014170f581` |
| 363 | 357 | 357 | syntax |  | yes | _none_ | 154 | _none_ |  | `0x000000014170f581` |
| 364 | 357 | 357 | syntax | ( | yes | _none_ | 154 | _none_ |  | `0x000000014170f581` |
| 365 | 357 | 357 | syntax |  | yes | _none_ | 154 | _none_ |  | `0x000000014170f581` |
| 366 | 357 | 357 | syntax | ) | yes | _none_ | 154 | _none_ |  | `0x000000014170f581` |
| 367 | 344 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 368 | 344 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 369 | 344 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 370 | 344 | 370 | statement |  | no | 156 | 156, 536 | _none_ |  | `0x000000014170f586` |
| 371 | 370 | 370 | op | * | yes | 156 | 156, 536 | _none_ |  | `0x000000014170f586` |
| 372 | 370 | 370 | syntax |  | yes | _none_ | 156, 536 | _none_ |  | `0x000000014170f586` |
| 373 | 370 | 370 | syntax | ( | yes | _none_ | 156, 536 | _none_ |  | `0x000000014170f586` |
| 374 | 370 | 370 | syntax |  | yes | _none_ | 156, 536 | _none_ |  | `0x000000014170f586` |
| 375 | 370 | 370 | type | undefined4 | yes | _none_ | 156, 536 | _none_ |  | `0x000000014170f586` |
| 376 | 370 | 370 | syntax |  | yes | _none_ | 156, 536 | _none_ |  | `0x000000014170f586` |
| 377 | 370 | 370 | op | * | yes | _none_ | 156, 536 | _none_ |  | `0x000000014170f586` |
| 378 | 370 | 370 | syntax |  | yes | _none_ | 156, 536 | _none_ |  | `0x000000014170f586` |
| 379 | 370 | 370 | syntax |  | yes | _none_ | 156, 536 | _none_ |  | `0x000000014170f586` |
| 380 | 370 | 370 | syntax |  | yes | _none_ | 156, 536 | _none_ |  | `0x000000014170f586` |
| 381 | 370 | 370 | syntax | ) | yes | _none_ | 156, 536 | _none_ |  | `0x000000014170f586` |
| 382 | 370 | 370 | syntax |  | yes | _none_ | 156, 536 | _none_ |  | `0x000000014170f586` |
| 383 | 370 | 370 | variable | puVar3 | yes | 536 | 156, 536 | 457 |  | `0x000000014170f586` |
| 384 | 370 | 370 | syntax |  | yes | _none_ | 156, 536 | _none_ |  | `0x000000014170f586` |
| 385 | 370 | 370 | op | = | yes | 156 | 156, 536 | _none_ |  | `0x000000014170f586` |
| 386 | 370 | 370 | syntax |  | yes | _none_ | 156, 536 | _none_ |  | `0x000000014170f586` |
| 387 | 370 | 370 | variable | 0xc | yes | 156 | 156, 536 | 1433 |  | `0x000000014170f586` |
| 388 | 344 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 389 | 344 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 390 | 344 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 391 | 344 | 391 | statement |  | no | 237 | 237 | _none_ |  | `0x000000014170f58c` |
| 392 | 391 | 391 | variable | iVar2 | yes | 237 | 237 | 632 |  | `0x000000014170f58c` |
| 393 | 391 | 391 | syntax |  | yes | _none_ | 237 | _none_ |  | `0x000000014170f58c` |
| 394 | 391 | 391 | op | = | yes | 237 | 237 | _none_ |  | `0x000000014170f58c` |
| 395 | 391 | 391 | syntax |  | yes | _none_ | 237 | _none_ |  | `0x000000014170f58c` |
| 396 | 391 | 391 | variable | 0 | yes | 237 | 237 | 1437 |  | `0x000000014170f58c` |
| 397 | 344 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 398 | 344 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 399 | 55 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 400 | 55 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 401 | 54 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 402 | 401 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 403 | 401 | _none_ | label | code_r0x00014170f58e | yes | _none_ |  | _none_ | 5392889230 bytes | _none_ |
| 404 | 401 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 405 | 401 | _none_ | syntax | : | yes | _none_ |  | _none_ |  | _none_ |
| 406 | 401 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 407 | 401 | 407 | statement |  | no | 146 | 146 | _none_ |  | `0x000000014170f59d` |
| 408 | 407 | 407 | op | return | yes | 146 | 146 | _none_ |  | `0x000000014170f59d` |
| 409 | 407 | 407 | syntax |  | yes | _none_ | 146 | _none_ |  | `0x000000014170f59d` |
| 410 | 407 | 407 | variable | iVar2 | yes | 146 | 146 | 661 |  | `0x000000014170f59d` |
| 411 | 401 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 412 | 401 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 413 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 414 | 0 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 415 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 416 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |

#### Raw Clang markup

```xml

<function>
  <syntax></syntax>
  <break indent="0"/>
  <funcproto>
    <return_type varref="0x295">
      <type color="0x2" id="0xeb85233ac29a7283">void *</type>
      <syntax></syntax>
      <syntax></syntax>
    </return_type>
    <syntax> </syntax>
    <syntax color="0x0">__cdecl</syntax>
    <syntax> </syntax>
    <funcname color="0x3">malloc</funcname>
    <syntax></syntax>
    <syntax open="123">(</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000000">
      <type color="0x2" id="0xc085d8972fcea1df">size_t</type>
      <syntax> </syntax>
      <variable color="0x6">_Size</variable>
    </vardecl>
    <syntax></syntax>
    <syntax close="123">)</syntax>
  </funcproto>
  <break indent="0"/>
  <syntax></syntax>
  <break indent="0"/>
  <syntax>{</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000002">
    <type color="0x2" id="0xc00000fe2e3c3bdf">int</type>
    <syntax> </syntax>
    <variable color="0x4">iVar1</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000003">
    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
    <syntax> </syntax>
    <variable color="0x4">iVar2</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000004">
    <type color="0x2" id="0xd0756c6f90327283">ulong *</type>
    <syntax> </syntax>
    <variable color="0x4">puVar3</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000005">
    <type color="0x2" id="0xc085d8972fcea1df">size_t</type>
    <syntax> </syntax>
    <variable color="0x4">sVar4</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <block blockref="0">
    <block blockref="0">
      <syntax></syntax>
      <break indent="2"/>
      <op color="0x0" opref="0x1f">if</op>
      <syntax> </syntax>
      <syntax open="137">(</syntax>
      <syntax></syntax>
      <variable color="0x6" varref="0x1c6" opref="0x1d">_Size</variable>
      <syntax> </syntax>
      <op opref="0x1d">&lt;</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0x627" opref="0x1d">0xffffffffffffffe1</variable>
      <syntax></syntax>
      <syntax close="137">)</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="1">
        <block blockref="1">
          <break indent="4"/>
          <statement opref="0x214">
            <variable color="0x4" varref="0x628" opref="0x214">sVar4</variable>
            <syntax> </syntax>
            <op opref="0x214">=</op>
            <syntax> </syntax>
            <variable color="0x5" varref="0x58" opref="0x20">1</variable>
          </statement>
          <syntax></syntax>
          <syntax>;</syntax>
          <break indent="4"/>
          <op color="0x0" opref="0x2d">if</op>
          <syntax> </syntax>
          <syntax open="144">(</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x1c6" opref="0x25">_Size</variable>
          <syntax> </syntax>
          <op opref="0x25">!=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x65" opref="0x25">0</variable>
          <syntax></syntax>
          <syntax close="144">)</syntax>
          <syntax> </syntax>
          <syntax>{</syntax>
          <block blockref="2">
            <break indent="6"/>
            <statement opref="0x215">
              <variable color="0x4" varref="0x629" opref="0x215">sVar4</variable>
              <syntax> </syntax>
              <op opref="0x215">=</op>
              <syntax> </syntax>
              <variable color="0x6" varref="0x1c6" opref="0x215">_Size</variable>
            </statement>
            <syntax></syntax>
            <syntax>;</syntax>
          </block>
          <break indent="4"/>
          <syntax>}</syntax>
        </block>
        <block blockref="3">
          <break indent="4"/>
          <syntax color="0x0">do</syntax>
          <syntax> </syntax>
          <syntax>{</syntax>
          <block blockref="3">
            <block blockref="3">
              <block blockref="3">
                <block blockref="3">
                  <break indent="6"/>
                  <op color="0x0" opref="0x3a">if</op>
                  <syntax> </syntax>
                  <syntax open="156">(</syntax>
                  <syntax></syntax>
                  <variable color="0x7" varref="0x220" opref="0x34">DAT_142ce8908</variable>
                  <syntax> </syntax>
                  <op opref="0x34">==</op>
                  <syntax> </syntax>
                  <variable color="0x5" varref="0x89" opref="0x34">0</variable>
                  <syntax></syntax>
                  <syntax close="156">)</syntax>
                  <syntax> </syntax>
                  <syntax>{</syntax>
                  <block blockref="4">
                    <break indent="8"/>
                    <statement opref="0x3c">
                      <funcname color="0x3" opref="0x3c">_FF_MSGBANNER</funcname>
                      <syntax></syntax>
                      <syntax open="162">(</syntax>
                      <syntax></syntax>
                      <syntax close="162">)</syntax>
                    </statement>
                    <syntax></syntax>
                    <syntax>;</syntax>
                    <break indent="8"/>
                    <statement opref="0x3f">
                      <funcname color="0x3" opref="0x3f">FUN_141714a74</funcname>
                      <syntax></syntax>
                      <syntax open="165">(</syntax>
                      <syntax></syntax>
                      <variable color="0x5" varref="0x58a" opref="0x3f">0x1e</variable>
                      <syntax></syntax>
                      <syntax close="165">)</syntax>
                    </statement>
                    <syntax></syntax>
                    <syntax>;</syntax>
                    <break indent="8"/>
                    <statement opref="0x42">
                      <funcname color="0x3" opref="0x42">__crtExitProcess</funcname>
                      <syntax></syntax>
                      <syntax open="168">(</syntax>
                      <syntax></syntax>
                      <variable color="0x5" varref="0x58d" opref="0x42">0xff</variable>
                      <syntax></syntax>
                      <syntax close="168">)</syntax>
                    </statement>
                    <syntax></syntax>
                    <syntax>;</syntax>
                  </block>
                  <break indent="6"/>
                  <syntax>}</syntax>
                </block>
                <block blockref="5">
                  <break indent="6"/>
                  <statement opref="0x51">
                    <variable color="0x4" varref="0x286" opref="0x51">iVar2</variable>
                    <syntax> </syntax>
                    <op opref="0x51">=</op>
                    <syntax> </syntax>
                    <syntax open="173">(</syntax>
                    <syntax></syntax>
                    <op opref="0x51">*</op>
                    <syntax></syntax>
                    <variable color="0x7" varref="0x1fa" opref="0x51">DAT_141786328</variable>
                    <syntax></syntax>
                    <syntax close="173">)</syntax>
                    <syntax></syntax>
                    <syntax open="174">(</syntax>
                    <syntax></syntax>
                    <variable color="0x7" varref="0x227" opref="0x51">DAT_142ce8908</variable>
                    <syntax></syntax>
                    <op opref="0x51">,</op>
                    <syntax></syntax>
                    <variable color="0x5" varref="0x593" opref="0x51">0</variable>
                    <syntax></syntax>
                    <op opref="0x51">,</op>
                    <syntax></syntax>
                    <variable color="0x4" varref="0x3b0" opref="0x51">sVar4</variable>
                    <syntax></syntax>
                    <syntax close="174">)</syntax>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                </block>
                <break indent="6"/>
                <op color="0x0" opref="0x5d">if</op>
                <syntax> </syntax>
                <syntax open="177">(</syntax>
                <syntax></syntax>
                <variable color="0x4" varref="0x286" opref="0x57">iVar2</variable>
                <syntax> </syntax>
                <op opref="0x57">!=</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0xde" opref="0x57">0</variable>
                <syntax></syntax>
                <syntax close="177">)</syntax>
                <syntax> </syntax>
                <statement opref="0x5d">
                  <syntax color="0x0">goto</syntax>
                  <syntax> </syntax>
                  <label space="ram" off="0x14170f58e">code_r0x00014170f58e</label>
                  <syntax></syntax>
                  <syntax>;</syntax>
                </statement>
              </block>
              <block blockref="6"/>
              <break indent="6"/>
              <op color="0x0" opref="0x68">if</op>
              <syntax> </syntax>
              <syntax open="181">(</syntax>
              <syntax></syntax>
              <variable color="0x7" varref="0x23a" opref="0x63">DAT_142ce9440</variable>
              <syntax> </syntax>
              <op opref="0x63">==</op>
              <syntax> </syntax>
              <variable color="0x5" varref="0x626" opref="0x63">0</variable>
              <syntax></syntax>
              <syntax close="181">)</syntax>
              <syntax> </syntax>
              <syntax>{</syntax>
              <block blockref="7">
                <break indent="8"/>
                <statement opref="0x94">
                  <variable color="0x4" varref="0x1cc" opref="0x94">puVar3</variable>
                  <syntax> </syntax>
                  <op opref="0x94">=</op>
                  <syntax> </syntax>
                  <funcname color="0x3" opref="0x94">__doserrno</funcname>
                  <syntax></syntax>
                  <syntax open="188">(</syntax>
                  <syntax></syntax>
                  <syntax close="188">)</syntax>
                </statement>
                <syntax></syntax>
                <syntax>;</syntax>
                <break indent="8"/>
                <statement opref="0x96">
                  <op opref="0x96">*</op>
                  <syntax></syntax>
                  <syntax open="193">(</syntax>
                  <syntax></syntax>
                  <type color="0x2" id="0xf56e6b6d6e221707">undefined4</type>
                  <syntax> </syntax>
                  <op>*</op>
                  <syntax></syntax>
                  <syntax></syntax>
                  <syntax></syntax>
                  <syntax close="193">)</syntax>
                  <syntax></syntax>
                  <variable color="0x4" varref="0x1cc" opref="0x216">puVar3</variable>
                  <syntax> </syntax>
                  <op opref="0x96">=</op>
                  <syntax> </syntax>
                  <variable color="0x5" varref="0x597" opref="0x96">0xc</variable>
                </statement>
                <syntax></syntax>
                <syntax>;</syntax>
                <break indent="8"/>
                <statement opref="0x96">
                  <syntax color="0x0">break</syntax>
                  <syntax></syntax>
                  <syntax>;</syntax>
                </statement>
              </block>
              <break indent="6"/>
              <syntax>}</syntax>
            </block>
            <block blockref="8">
              <break indent="6"/>
              <statement opref="0x6b">
                <variable color="0x4" varref="0x1ce" opref="0x6b">iVar1</variable>
                <syntax> </syntax>
                <op opref="0x6b">=</op>
                <syntax> </syntax>
                <funcname color="0x3" opref="0x6b">_callnewh</funcname>
                <syntax></syntax>
                <syntax open="201">(</syntax>
                <syntax></syntax>
                <variable color="0x6" varref="0x317" opref="0x6b">_Size</variable>
                <syntax></syntax>
                <syntax close="201">)</syntax>
              </statement>
              <syntax></syntax>
              <syntax>;</syntax>
            </block>
          </block>
          <break indent="4"/>
          <syntax>}</syntax>
          <syntax> </syntax>
          <op color="0x0" opref="0x75">while</op>
          <syntax> </syntax>
          <syntax open="202">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1ce" opref="0x70">iVar1</variable>
          <syntax> </syntax>
          <op opref="0x70">!=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x11f" opref="0x70">0</variable>
          <syntax></syntax>
          <syntax close="202">)</syntax>
          <syntax></syntax>
          <syntax>;</syntax>
        </block>
        <block blockref="9">
          <break indent="4"/>
          <statement opref="0x78">
            <variable color="0x4" varref="0x1cf" opref="0x78">puVar3</variable>
            <syntax> </syntax>
            <op opref="0x78">=</op>
            <syntax> </syntax>
            <funcname color="0x3" opref="0x78">__doserrno</funcname>
            <syntax></syntax>
            <syntax open="208">(</syntax>
            <syntax></syntax>
            <syntax close="208">)</syntax>
          </statement>
          <syntax></syntax>
          <syntax>;</syntax>
          <break indent="4"/>
          <statement opref="0x7a">
            <op opref="0x7a">*</op>
            <syntax></syntax>
            <syntax open="213">(</syntax>
            <syntax></syntax>
            <type color="0x2" id="0xf56e6b6d6e221707">undefined4</type>
            <syntax> </syntax>
            <op>*</op>
            <syntax></syntax>
            <syntax></syntax>
            <syntax></syntax>
            <syntax close="213">)</syntax>
            <syntax></syntax>
            <variable color="0x4" varref="0x1cf" opref="0x217">puVar3</variable>
            <syntax> </syntax>
            <op opref="0x7a">=</op>
            <syntax> </syntax>
            <variable color="0x5" varref="0x598" opref="0x7a">0xc</variable>
          </statement>
          <syntax></syntax>
          <syntax>;</syntax>
        </block>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
      <break indent="2"/>
      <syntax color="0x0">else</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="10">
        <break indent="4"/>
        <statement opref="0x98">
          <funcname color="0x3" opref="0x98">_callnewh</funcname>
          <syntax></syntax>
          <syntax open="220">(</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x1c6" opref="0x98">_Size</variable>
          <syntax></syntax>
          <syntax close="220">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x9a">
          <variable color="0x4" varref="0x1c9" opref="0x9a">puVar3</variable>
          <syntax> </syntax>
          <op opref="0x9a">=</op>
          <syntax> </syntax>
          <funcname color="0x3" opref="0x9a">__doserrno</funcname>
          <syntax></syntax>
          <syntax open="224">(</syntax>
          <syntax></syntax>
          <syntax close="224">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x9c">
          <op opref="0x9c">*</op>
          <syntax></syntax>
          <syntax open="229">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xf56e6b6d6e221707">undefined4</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="229">)</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1c9" opref="0x218">puVar3</variable>
          <syntax> </syntax>
          <op opref="0x9c">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x599" opref="0x9c">0xc</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0xed">
          <variable color="0x4" varref="0x278" opref="0xed">iVar2</variable>
          <syntax> </syntax>
          <op opref="0xed">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x59d" opref="0xed">0</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
    </block>
    <block blockref="11">
      <break indent="0"/>
      <label space="ram" off="0x14170f58e">code_r0x00014170f58e</label>
      <syntax></syntax>
      <syntax>:</syntax>
      <break indent="2"/>
      <statement opref="0x92">
        <op color="0x0" opref="0x92">return</op>
        <syntax> </syntax>
        <variable color="0x4" varref="0x295" opref="0x92">iVar2</variable>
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

