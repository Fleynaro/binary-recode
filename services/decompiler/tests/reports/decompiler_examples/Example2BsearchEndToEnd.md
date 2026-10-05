# Real-Binary Decompiler Function Report

> Complete machine-code fixtures passed through the compiled x86-64 SLEIGH language and native decompiler. This report preserves the decoder input, low P-Code, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `Example2BsearchEndToEnd`
- **Input format:** bounded function bytes; mapped SLEIGH read-ahead padding is excluded
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; input bytes, decoded addresses, and low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## Example2BsearchEndToEnd

> Example 2: the complete x64 bsearch implementation.

### Overview

| Fact | Value |
| --- | --- |
| Function | `Example2BsearchEndToEnd` |
| Entry | `0x000000014170ca74` |
| Function interval (end exclusive) | `[0x000000014170ca74, 0x000000014170cb64)` |
| Input size | 240 bytes |
| Decoded instructions | 75 |
| SLEIGH P-Code operations | 315 |
| Native SSA operations / Varnodes | 95 / 142 |
| CFG blocks | 20 |
| Decoder context | addrsize=2, opsize=1, rexprefix=0, longMode=1 |
| C output size | 1605 characters |

### INPUT

#### Decoder and bounded function image

- **Processor language:** `x86-64.sla`
- **SLEIGH context:** addrsize=2, opsize=1, rexprefix=0, longMode=1
- **Code entry:** `0x000000014170ca74`
- **Mapped input bytes:** 240 (the function's bounded range)

### Exact function bytes

The bytes below are the bounded function image supplied to the decoder; read-ahead padding is excluded.

0x000000014170ca74  48 8b c4 48 89 58 08 48 89 68 10 48 89 70 18 48
0x000000014170ca84  89 78 20 41 55 41 56 41 57 48 83 ec 20 49 8d 78
0x000000014170ca94  ff 45 33 f6 4d 8b f9 49 8b f0 48 8b da 4c 8b e9
0x000000014170caa4  49 0f af f9 48 03 fa 48 85 d2 75 36 4d 85 c0 74
0x000000014170cab4  31 e8 4a 45 00 00 c7 00 16 00 00 00 e8 af 94 00
0x000000014170cac4  00 33 c0 48 8b 5c 24 40 48 8b 6c 24 48 48 8b 74
0x000000014170cad4  24 50 48 8b 7c 24 58 48 83 c4 20 41 5f 41 5e 41
0x000000014170cae4  5d c3 4d 85 c9 74 ca 4c 39 74 24 60 74 c3 48 3b
0x000000014170caf4  d7 77 ce 48 8b ee 48 d1 ed 74 41 40 f6 c6 01 48
0x000000014170cb04  8d 75 ff 49 8b cd 48 0f 45 f5 4c 8b f6 4d 0f af
0x000000014170cb14  f7 4c 03 f3 49 8b d6 ff 54 24 60 85 c0 74 18 79
0x000000014170cb24  08 49 8b fe 49 2b ff eb 07 4b 8d 1c 3e 48 8b f5
0x000000014170cb34  48 3b df 76 be eb 8a 49 8b c6 eb 87 45 33 f6 48
0x000000014170cb44  85 f6 0f 84 79 ff ff ff 48 8b d3 49 8b cd ff 54
0x000000014170cb54  24 60 85 c0 49 0f 45 de 48 8b c3 e9 63 ff ff ff

### SLEIGH assembly listing

| Address | Length | Bytes | Instruction | Low P-Code ops | Flow |
| --- | ---: | --- | --- | ---: | --- |
| `0x000000014170ca74` | 3 | `48 8b c4` | `MOV RAX,RSP` | 1 | sequential |
| `0x000000014170ca77` | 4 | `48 89 58 08` | `MOV qword ptr [RAX + 0x8],RBX` | 3 | sequential |
| `0x000000014170ca7b` | 4 | `48 89 68 10` | `MOV qword ptr [RAX + 0x10],RBP` | 3 | sequential |
| `0x000000014170ca7f` | 4 | `48 89 70 18` | `MOV qword ptr [RAX + 0x18],RSI` | 3 | sequential |
| `0x000000014170ca83` | 4 | `48 89 78 20` | `MOV qword ptr [RAX + 0x20],RDI` | 3 | sequential |
| `0x000000014170ca87` | 2 | `41 55` | `PUSH R13` | 3 | sequential |
| `0x000000014170ca89` | 2 | `41 56` | `PUSH R14` | 3 | sequential |
| `0x000000014170ca8b` | 2 | `41 57` | `PUSH R15` | 3 | sequential |
| `0x000000014170ca8d` | 4 | `48 83 ec 20` | `SUB RSP,0x20` | 9 | sequential |
| `0x000000014170ca91` | 4 | `49 8d 78 ff` | `LEA RDI,[R8 + -0x1]` | 2 | sequential |
| `0x000000014170ca95` | 3 | `45 33 f6` | `XOR R14D,R14D` | 10 | sequential |
| `0x000000014170ca98` | 3 | `4d 8b f9` | `MOV R15,R9` | 1 | sequential |
| `0x000000014170ca9b` | 3 | `49 8b f0` | `MOV RSI,R8` | 1 | sequential |
| `0x000000014170ca9e` | 3 | `48 8b da` | `MOV RBX,RDX` | 1 | sequential |
| `0x000000014170caa1` | 3 | `4c 8b e9` | `MOV R13,RCX` | 1 | sequential |
| `0x000000014170caa4` | 4 | `49 0f af f9` | `IMUL RDI,R9` | 8 | sequential |
| `0x000000014170caa8` | 3 | `48 03 fa` | `ADD RDI,RDX` | 9 | sequential |
| `0x000000014170caab` | 3 | `48 85 d2` | `TEST RDX,RDX` | 9 | sequential |
| `0x000000014170caae` | 2 | `75 36` | `JNZ 0x14170cae6` | 2 | conditional branch → 0x000000014170cae6 |
| `0x000000014170cab0` | 3 | `4d 85 c0` | `TEST R8,R8` | 9 | sequential |
| `0x000000014170cab3` | 2 | `74 31` | `JZ 0x14170cae6` | 1 | conditional branch → 0x000000014170cae6 |
| `0x000000014170cab5` | 5 | `e8 4a 45 00 00` | `CALL 0x141711004` | 3 | call → 0x0000000141711004 |
| `0x000000014170caba` | 6 | `c7 00 16 00 00 00` | `MOV dword ptr [RAX],0x16` | 2 | sequential |
| `0x000000014170cac0` | 5 | `e8 af 94 00 00` | `CALL 0x141715f74` | 3 | call → 0x0000000141715f74 |
| `0x000000014170cac5` | 2 | `33 c0` | `XOR EAX,EAX` | 10 | sequential |
| `0x000000014170cac7` | 5 | `48 8b 5c 24 40` | `MOV RBX,qword ptr [RSP + 0x40]` | 3 | sequential |
| `0x000000014170cacc` | 5 | `48 8b 6c 24 48` | `MOV RBP,qword ptr [RSP + 0x48]` | 3 | sequential |
| `0x000000014170cad1` | 5 | `48 8b 74 24 50` | `MOV RSI,qword ptr [RSP + 0x50]` | 3 | sequential |
| `0x000000014170cad6` | 5 | `48 8b 7c 24 58` | `MOV RDI,qword ptr [RSP + 0x58]` | 3 | sequential |
| `0x000000014170cadb` | 4 | `48 83 c4 20` | `ADD RSP,0x20` | 9 | sequential |
| `0x000000014170cadf` | 2 | `41 5f` | `POP R15` | 4 | sequential |
| `0x000000014170cae1` | 2 | `41 5e` | `POP R14` | 4 | sequential |
| `0x000000014170cae3` | 2 | `41 5d` | `POP R13` | 4 | sequential |
| `0x000000014170cae5` | 1 | `c3` | `RET` | 3 | return; terminal |
| `0x000000014170cae6` | 3 | `4d 85 c9` | `TEST R9,R9` | 9 | sequential |
| `0x000000014170cae9` | 2 | `74 ca` | `JZ 0x14170cab5` | 1 | conditional branch → 0x000000014170cab5 |
| `0x000000014170caeb` | 5 | `4c 39 74 24 60` | `CMP qword ptr [RSP + 0x60],R14` | 12 | sequential |
| `0x000000014170caf0` | 2 | `74 c3` | `JZ 0x14170cab5` | 1 | conditional branch → 0x000000014170cab5 |
| `0x000000014170caf2` | 3 | `48 3b d7` | `CMP RDX,RDI` | 10 | sequential |
| `0x000000014170caf5` | 2 | `77 ce` | `JA 0x14170cac5` | 3 | conditional branch → 0x000000014170cac5 |
| `0x000000014170caf7` | 3 | `48 8b ee` | `MOV RBP,RSI` | 1 | sequential |
| `0x000000014170cafa` | 3 | `48 d1 ed` | `SHR RBP,0x1` | 10 | sequential |
| `0x000000014170cafd` | 2 | `74 41` | `JZ 0x14170cb40` | 1 | conditional branch → 0x000000014170cb40 |
| `0x000000014170caff` | 4 | `40 f6 c6 01` | `TEST SIL,0x1` | 9 | sequential |
| `0x000000014170cb03` | 4 | `48 8d 75 ff` | `LEA RSI,[RBP + -0x1]` | 2 | sequential |
| `0x000000014170cb07` | 3 | `49 8b cd` | `MOV RCX,R13` | 1 | sequential |
| `0x000000014170cb0a` | 4 | `48 0f 45 f5` | `CMOVNZ RSI,RBP` | 5 | conditional branch → 0x000000014170cb0e |
| `0x000000014170cb0e` | 3 | `4c 8b f6` | `MOV R14,RSI` | 1 | sequential |
| `0x000000014170cb11` | 4 | `4d 0f af f7` | `IMUL R14,R15` | 8 | sequential |
| `0x000000014170cb15` | 3 | `4c 03 f3` | `ADD R14,RBX` | 9 | sequential |
| `0x000000014170cb18` | 3 | `49 8b d6` | `MOV RDX,R14` | 1 | sequential |
| `0x000000014170cb1b` | 4 | `ff 54 24 60` | `CALL qword ptr [RSP + 0x60]` | 6 | indirect call (target unresolved) |
| `0x000000014170cb1f` | 2 | `85 c0` | `TEST EAX,EAX` | 9 | sequential |
| `0x000000014170cb21` | 2 | `74 18` | `JZ 0x14170cb3b` | 1 | conditional branch → 0x000000014170cb3b |
| `0x000000014170cb23` | 2 | `79 08` | `JNS 0x14170cb2d` | 2 | conditional branch → 0x000000014170cb2d |
| `0x000000014170cb25` | 3 | `49 8b fe` | `MOV RDI,R14` | 1 | sequential |
| `0x000000014170cb28` | 3 | `49 2b ff` | `SUB RDI,R15` | 9 | sequential |
| `0x000000014170cb2b` | 2 | `eb 07` | `JMP 0x14170cb34` | 1 | branch → 0x000000014170cb34; terminal |
| `0x000000014170cb2d` | 4 | `4b 8d 1c 3e` | `LEA RBX,[R14 + R15*0x1]` | 3 | sequential |
| `0x000000014170cb31` | 3 | `48 8b f5` | `MOV RSI,RBP` | 1 | sequential |
| `0x000000014170cb34` | 3 | `48 3b df` | `CMP RBX,RDI` | 10 | sequential |
| `0x000000014170cb37` | 2 | `76 be` | `JBE 0x14170caf7` | 2 | conditional branch → 0x000000014170caf7 |
| `0x000000014170cb39` | 2 | `eb 8a` | `JMP 0x14170cac5` | 1 | branch → 0x000000014170cac5; terminal |
| `0x000000014170cb3b` | 3 | `49 8b c6` | `MOV RAX,R14` | 1 | sequential |
| `0x000000014170cb3e` | 2 | `eb 87` | `JMP 0x14170cac7` | 1 | branch → 0x000000014170cac7; terminal |
| `0x000000014170cb40` | 3 | `45 33 f6` | `XOR R14D,R14D` | 10 | sequential |
| `0x000000014170cb43` | 3 | `48 85 f6` | `TEST RSI,RSI` | 9 | sequential |
| `0x000000014170cb46` | 6 | `0f 84 79 ff ff ff` | `JZ 0x14170cac5` | 1 | conditional branch → 0x000000014170cac5 |
| `0x000000014170cb4c` | 3 | `48 8b d3` | `MOV RDX,RBX` | 1 | sequential |
| `0x000000014170cb4f` | 3 | `49 8b cd` | `MOV RCX,R13` | 1 | sequential |
| `0x000000014170cb52` | 4 | `ff 54 24 60` | `CALL qword ptr [RSP + 0x60]` | 6 | indirect call (target unresolved) |
| `0x000000014170cb56` | 2 | `85 c0` | `TEST EAX,EAX` | 9 | sequential |
| `0x000000014170cb58` | 4 | `49 0f 45 de` | `CMOVNZ RBX,R14` | 5 | conditional branch → 0x000000014170cb5c |
| `0x000000014170cb5c` | 3 | `48 8b c3` | `MOV RAX,RBX` | 1 | sequential |
| `0x000000014170cb5f` | 5 | `e9 63 ff ff ff` | `JMP 0x14170cac7` | 1 | branch → 0x000000014170cac7; terminal |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | void * |
| Calling convention | __cdecl |
| Full prototype | void * __cdecl (void * _Key @ register:0x0000000000000008:8, void * _Base @ register:0x0000000000000010:8, size_t _NumOfElements @ register:0x0000000000000080:8, size_t _SizeOfElements @ register:0x0000000000000088:8, _PtFuncCompare * _PtFuncCompare @ stack:0x0000000000000060:8) → register:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| _Key | void * | `register:0x0000000000000008:8` |
| _Base | void * | `register:0x0000000000000010:8` |
| _NumOfElements | size_t | `register:0x0000000000000080:8` |
| _SizeOfElements | size_t | `register:0x0000000000000088:8` |
| _PtFuncCompare | _PtFuncCompare * | `stack:0x0000000000000060:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| local_res8 | undefined8 | `stack:0x0000000000000008:8` | 0 | no |
| local_res10 | undefined8 | `stack:0x0000000000000010:8` | 0 | no |
| local_res18 | undefined8 | `stack:0x0000000000000018:8` | 0 | no |
| local_res20 | undefined8 | `stack:0x0000000000000020:8` | 0 | no |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| _PtFuncCompare * | 8 bytes | pointer | true | Element type: void |
| size_t | 8 bytes | unsigned integer | true | _no additional definition_ |
| void | 1 bytes | void | true | _no additional definition_ |
| void * | 8 bytes | pointer | true | Element type: void |
| undefined8 | _description unavailable_ | _unclassified_ |  | _Type provider returned no matching record._ |

## Low P-Code (SLEIGH output)

This is the complete low-level P-Code materialized from the supplied instruction bytes before native high-level analysis.

```text
0
Basic Block 0 0x00014170ca74-0x00014170caae
0x00014170ca74:0:	RAX(0x00014170ca74:0) = RSP(free)
0x00014170ca77:1:	u0x00008f00(0x00014170ca77:1) = RAX(free) + #0x8
0x00014170ca77:2:	u0x0000d500(0x00014170ca77:2) = RBX(free)
0x00014170ca77:3:	*(ram,u0x00008f00(free)) = u0x0000d500(free)
0x00014170ca7b:4:	u0x00008f00(0x00014170ca7b:4) = RAX(free) + #0x10
0x00014170ca7b:5:	u0x0000d500(0x00014170ca7b:5) = %0x00000028(free)
0x00014170ca7b:6:	*(ram,u0x00008f00(free)) = u0x0000d500(free)
0x00014170ca7f:7:	u0x00008f00(0x00014170ca7f:7) = RAX(free) + #0x18
0x00014170ca7f:8:	u0x0000d500(0x00014170ca7f:8) = %0x00000030(free)
0x00014170ca7f:9:	*(ram,u0x00008f00(free)) = u0x0000d500(free)
0x00014170ca83:a:	u0x00008f00(0x00014170ca83:a) = RAX(free) + #0x20
0x00014170ca83:b:	u0x0000d500(0x00014170ca83:b) = %0x00000038(free)
0x00014170ca83:c:	*(ram,u0x00008f00(free)) = u0x0000d500(free)
0x00014170ca87:d:	u0x0004f900(0x00014170ca87:d) = %0x000000a8(free)
0x00014170ca87:e:	RSP(0x00014170ca87:e) = RSP(free) - #0x8
0x00014170ca87:f:	*(ram,RSP(free)) = u0x0004f900(free)
0x00014170ca89:10:	u0x0004f900(0x00014170ca89:10) = %0x000000b0(free)
0x00014170ca89:11:	RSP(0x00014170ca89:11) = RSP(free) - #0x8
0x00014170ca89:12:	*(ram,RSP(free)) = u0x0004f900(free)
0x00014170ca8b:13:	u0x0004f900(0x00014170ca8b:13) = %0x000000b8(free)
0x00014170ca8b:14:	RSP(0x00014170ca8b:14) = RSP(free) - #0x8
0x00014170ca8b:15:	*(ram,RSP(free)) = u0x0004f900(free)
0x00014170ca8d:16:	%0x00000200:1(0x00014170ca8d:16) = RSP(free) < #0x20
0x00014170ca8d:17:	%0x0000020b:1(0x00014170ca8d:17) = SBORROW8(RSP(free),#0x20)
0x00014170ca8d:18:	RSP(0x00014170ca8d:18) = RSP(free) - #0x20
0x00014170ca8d:19:	%0x00000207:1(0x00014170ca8d:19) = RSP(free) s< #0x0
0x00014170ca8d:1a:	%0x00000206:1(0x00014170ca8d:1a) = RSP(free) == #0x0
0x00014170ca8d:1b:	u0x00058300(0x00014170ca8d:1b) = RSP(free) & #0xff
0x00014170ca8d:1c:	u0x00058400:1(0x00014170ca8d:1c) = POPCOUNT(u0x00058300(free))
0x00014170ca8d:1d:	u0x00058500:1(0x00014170ca8d:1d) = u0x00058400:1(free) & #0x1:1
0x00014170ca8d:1e:	%0x00000202:1(0x00014170ca8d:1e) = u0x00058500:1(free) == #0x0:1
0x00014170ca91:1f:	u0x00008f00(0x00014170ca91:1f) = R8(free) + #0xffffffffffffffff
0x00014170ca91:20:	%0x00000038(0x00014170ca91:20) = u0x00008f00(free)
0x00014170ca95:21:	%0x00000200:1(0x00014170ca95:21) = #0x0:1
0x00014170ca95:22:	%0x0000020b:1(0x00014170ca95:22) = #0x0:1
0x00014170ca95:23:	%0x000000b0:4(0x00014170ca95:23) = %0x000000b0:4(free) ^ %0x000000b0:4(free)
0x00014170ca95:24:	%0x000000b0(0x00014170ca95:24) = ZEXT48(%0x000000b0:4(free))
0x00014170ca95:25:	%0x00000207:1(0x00014170ca95:25) = %0x000000b0:4(free) s< #0x0:4
0x00014170ca95:26:	%0x00000206:1(0x00014170ca95:26) = %0x000000b0:4(free) == #0x0:4
0x00014170ca95:27:	u0x00058300:4(0x00014170ca95:27) = %0x000000b0:4(free) & #0xff:4
0x00014170ca95:28:	u0x00058400:1(0x00014170ca95:28) = POPCOUNT(u0x00058300:4(free))
0x00014170ca95:29:	u0x00058500:1(0x00014170ca95:29) = u0x00058400:1(free) & #0x1:1
0x00014170ca95:2a:	%0x00000202:1(0x00014170ca95:2a) = u0x00058500:1(free) == #0x0:1
0x00014170ca98:2b:	%0x000000b8(0x00014170ca98:2b) = R9(free)
0x00014170ca9b:2c:	%0x00000030(0x00014170ca9b:2c) = R8(free)
0x00014170ca9e:2d:	RBX(0x00014170ca9e:2d) = RDX(free)
0x00014170caa1:2e:	%0x000000a8(0x00014170caa1:2e) = RCX(free)
0x00014170caa4:2f:	u0x00092c00:10(0x00014170caa4:2f) = SEXT816(%0x00000038(free))
0x00014170caa4:30:	u0x00092d00:10(0x00014170caa4:30) = SEXT816(R9(free))
0x00014170caa4:31:	u0x00092f00:10(0x00014170caa4:31) = u0x00092c00:10(free) * u0x00092d00:10(free)
0x00014170caa4:32:	%0x00000038(0x00014170caa4:32) = %0x00000038(free) * R9(free)
0x00014170caa4:33:	u0x00093200(0x00014170caa4:33) = SUB168(u0x00092f00:10(free),#0x8:4)
0x00014170caa4:34:	u0x0005a200:10(0x00014170caa4:34) = SEXT816(%0x00000038(free))
0x00014170caa4:35:	%0x00000200:1(0x00014170caa4:35) = u0x0005a200:10(free) != u0x00092f00:10(free)
0x00014170caa4:36:	%0x0000020b:1(0x00014170caa4:36) = %0x00000200:1(free)
0x00014170caa8:37:	%0x00000200:1(0x00014170caa8:37) = CARRY8(%0x00000038(free),RDX(free))
0x00014170caa8:38:	%0x0000020b:1(0x00014170caa8:38) = SCARRY8(%0x00000038(free),RDX(free))
0x00014170caa8:39:	%0x00000038(0x00014170caa8:39) = %0x00000038(free) + RDX(free)
0x00014170caa8:3a:	%0x00000207:1(0x00014170caa8:3a) = %0x00000038(free) s< #0x0
0x00014170caa8:3b:	%0x00000206:1(0x00014170caa8:3b) = %0x00000038(free) == #0x0
0x00014170caa8:3c:	u0x00058300(0x00014170caa8:3c) = %0x00000038(free) & #0xff
0x00014170caa8:3d:	u0x00058400:1(0x00014170caa8:3d) = POPCOUNT(u0x00058300(free))
0x00014170caa8:3e:	u0x00058500:1(0x00014170caa8:3e) = u0x00058400:1(free) & #0x1:1
0x00014170caa8:3f:	%0x00000202:1(0x00014170caa8:3f) = u0x00058500:1(free) == #0x0:1
0x00014170caab:40:	%0x00000200:1(0x00014170caab:40) = #0x0:1
0x00014170caab:41:	%0x0000020b:1(0x00014170caab:41) = #0x0:1
0x00014170caab:42:	u0x000d3500(0x00014170caab:42) = RDX(free) & RDX(free)
0x00014170caab:43:	%0x00000207:1(0x00014170caab:43) = u0x000d3500(free) s< #0x0
0x00014170caab:44:	%0x00000206:1(0x00014170caab:44) = u0x000d3500(free) == #0x0
0x00014170caab:45:	u0x00058300(0x00014170caab:45) = u0x000d3500(free) & #0xff
0x00014170caab:46:	u0x00058400:1(0x00014170caab:46) = POPCOUNT(u0x00058300(free))
0x00014170caab:47:	u0x00058500:1(0x00014170caab:47) = u0x00058400:1(free) & #0x1:1
0x00014170caab:48:	%0x00000202:1(0x00014170caab:48) = u0x00058500:1(free) == #0x0:1
0x00014170caae:49:	u0x00024f00:1(0x00014170caae:49) = ! %0x00000206:1(free)
0x00014170caae:4a:	goto Block_0:0x00014170cae6 if (u0x00024f00:1(free) != 0) else Block_0:0x00014170cab0
Basic Block 0 0x00014170cab0-0x00014170cab3
0x00014170cab0:4b:	%0x00000200:1(0x00014170cab0:4b) = #0x0:1
0x00014170cab0:4c:	%0x0000020b:1(0x00014170cab0:4c) = #0x0:1
0x00014170cab0:4d:	u0x000d3500(0x00014170cab0:4d) = R8(free) & R8(free)
0x00014170cab0:4e:	%0x00000207:1(0x00014170cab0:4e) = u0x000d3500(free) s< #0x0
0x00014170cab0:4f:	%0x00000206:1(0x00014170cab0:4f) = u0x000d3500(free) == #0x0
0x00014170cab0:50:	u0x00058300(0x00014170cab0:50) = u0x000d3500(free) & #0xff
0x00014170cab0:51:	u0x00058400:1(0x00014170cab0:51) = POPCOUNT(u0x00058300(free))
0x00014170cab0:52:	u0x00058500:1(0x00014170cab0:52) = u0x00058400:1(free) & #0x1:1
0x00014170cab0:53:	%0x00000202:1(0x00014170cab0:53) = u0x00058500:1(free) == #0x0:1
0x00014170cab3:54:	goto Block_0:0x00014170cae6 if (%0x00000206:1(free) != 0) else Block_0:0x00014170cab5
Basic Block 0 0x00014170cab5-0x00014170cac0
0x00014170cab5:55:	RSP(0x00014170cab5:55) = RSP(free) - #0x8
0x00014170cab5:56:	call f__doserrno(free)
0x00014170caba:57:	u0x0000d400:4(0x00014170caba:57) = #0x16:4
0x00014170caba:58:	*(ram,RAX(free)) = u0x0000d400:4(free)
0x00014170cac0:59:	RSP(0x00014170cac0:59) = RSP(free) - #0x8
0x00014170cac0:5a:	call fFUN_141715f74(free)
Basic Block 0 0x00014170cac5-0x00014170cac5
0x00014170cac5:5b:	%0x00000200:1(0x00014170cac5:5b) = #0x0:1
0x00014170cac5:5c:	%0x0000020b:1(0x00014170cac5:5c) = #0x0:1
0x00014170cac5:5d:	RAX:4(0x00014170cac5:5d) = RAX:4(free) ^ RAX:4(free)
0x00014170cac5:5e:	RAX(0x00014170cac5:5e) = ZEXT48(RAX:4(free))
0x00014170cac5:5f:	%0x00000207:1(0x00014170cac5:5f) = RAX:4(free) s< #0x0:4
0x00014170cac5:60:	%0x00000206:1(0x00014170cac5:60) = RAX:4(free) == #0x0:4
0x00014170cac5:61:	u0x00058300:4(0x00014170cac5:61) = RAX:4(free) & #0xff:4
0x00014170cac5:62:	u0x00058400:1(0x00014170cac5:62) = POPCOUNT(u0x00058300:4(free))
0x00014170cac5:63:	u0x00058500:1(0x00014170cac5:63) = u0x00058400:1(free) & #0x1:1
0x00014170cac5:64:	%0x00000202:1(0x00014170cac5:64) = u0x00058500:1(free) == #0x0:1
Basic Block 0 0x00014170cac7-0x00014170cae5
0x00014170cac7:65:	u0x00009d00(0x00014170cac7:65) = #0x40 + RSP(free)
0x00014170cac7:66:	u0x00023e00(0x00014170cac7:66) = *(ram,u0x00009d00(free))
0x00014170cac7:67:	RBX(0x00014170cac7:67) = u0x00023e00(free)
0x00014170cacc:68:	u0x00009d00(0x00014170cacc:68) = #0x48 + RSP(free)
0x00014170cacc:69:	u0x00023e00(0x00014170cacc:69) = *(ram,u0x00009d00(free))
0x00014170cacc:6a:	%0x00000028(0x00014170cacc:6a) = u0x00023e00(free)
0x00014170cad1:6b:	u0x00009d00(0x00014170cad1:6b) = #0x50 + RSP(free)
0x00014170cad1:6c:	u0x00023e00(0x00014170cad1:6c) = *(ram,u0x00009d00(free))
0x00014170cad1:6d:	%0x00000030(0x00014170cad1:6d) = u0x00023e00(free)
0x00014170cad6:6e:	u0x00009d00(0x00014170cad6:6e) = #0x58 + RSP(free)
0x00014170cad6:6f:	u0x00023e00(0x00014170cad6:6f) = *(ram,u0x00009d00(free))
0x00014170cad6:70:	%0x00000038(0x00014170cad6:70) = u0x00023e00(free)
0x00014170cadb:71:	%0x00000200:1(0x00014170cadb:71) = CARRY8(RSP(free),#0x20)
0x00014170cadb:72:	%0x0000020b:1(0x00014170cadb:72) = SCARRY8(RSP(free),#0x20)
0x00014170cadb:73:	RSP(0x00014170cadb:73) = RSP(free) + #0x20
0x00014170cadb:74:	%0x00000207:1(0x00014170cadb:74) = RSP(free) s< #0x0
0x00014170cadb:75:	%0x00000206:1(0x00014170cadb:75) = RSP(free) == #0x0
0x00014170cadb:76:	u0x00058300(0x00014170cadb:76) = RSP(free) & #0xff
0x00014170cadb:77:	u0x00058400:1(0x00014170cadb:77) = POPCOUNT(u0x00058300(free))
0x00014170cadb:78:	u0x00058500:1(0x00014170cadb:78) = u0x00058400:1(free) & #0x1:1
0x00014170cadb:79:	%0x00000202:1(0x00014170cadb:79) = u0x00058500:1(free) == #0x0:1
0x00014170cadf:7a:	u0x000a7200(0x00014170cadf:7a) = #0x0
0x00014170cadf:7b:	u0x000a7200(0x00014170cadf:7b) = *(ram,RSP(free))
0x00014170cadf:7c:	RSP(0x00014170cadf:7c) = RSP(free) + #0x8
0x00014170cadf:7d:	%0x000000b8(0x00014170cadf:7d) = u0x000a7200(free)
0x00014170cae1:7e:	u0x000a7200(0x00014170cae1:7e) = #0x0
0x00014170cae1:7f:	u0x000a7200(0x00014170cae1:7f) = *(ram,RSP(free))
0x00014170cae1:80:	RSP(0x00014170cae1:80) = RSP(free) + #0x8
0x00014170cae1:81:	%0x000000b0(0x00014170cae1:81) = u0x000a7200(free)
0x00014170cae3:82:	u0x000a7200(0x00014170cae3:82) = #0x0
0x00014170cae3:83:	u0x000a7200(0x00014170cae3:83) = *(ram,RSP(free))
0x00014170cae3:84:	RSP(0x00014170cae3:84) = RSP(free) + #0x8
0x00014170cae3:85:	%0x000000a8(0x00014170cae3:85) = u0x000a7200(free)
0x00014170cae5:86:	%0x00000288(0x00014170cae5:86) = *(ram,RSP(free))
0x00014170cae5:87:	RSP(0x00014170cae5:87) = RSP(free) + #0x8
0x00014170cae5:88:	return(%0x00000288(free))
Basic Block 0 0x00014170cae6-0x00014170cae9
0x00014170cae6:89:	%0x00000200:1(0x00014170cae6:89) = #0x0:1
0x00014170cae6:8a:	%0x0000020b:1(0x00014170cae6:8a) = #0x0:1
0x00014170cae6:8b:	u0x000d3500(0x00014170cae6:8b) = R9(free) & R9(free)
0x00014170cae6:8c:	%0x00000207:1(0x00014170cae6:8c) = u0x000d3500(free) s< #0x0
0x00014170cae6:8d:	%0x00000206:1(0x00014170cae6:8d) = u0x000d3500(free) == #0x0
0x00014170cae6:8e:	u0x00058300(0x00014170cae6:8e) = u0x000d3500(free) & #0xff
0x00014170cae6:8f:	u0x00058400:1(0x00014170cae6:8f) = POPCOUNT(u0x00058300(free))
0x00014170cae6:90:	u0x00058500:1(0x00014170cae6:90) = u0x00058400:1(free) & #0x1:1
0x00014170cae6:91:	%0x00000202:1(0x00014170cae6:91) = u0x00058500:1(free) == #0x0:1
0x00014170cae9:92:	goto Block_0:0x00014170cab5 if (%0x00000206:1(free) != 0) else Block_0:0x00014170caeb
Basic Block 0 0x00014170caeb-0x00014170caf0
0x00014170caeb:93:	u0x00009d00(0x00014170caeb:93) = #0x60 + RSP(free)
0x00014170caeb:94:	u0x00023e00(0x00014170caeb:94) = *(ram,u0x00009d00(free))
0x00014170caeb:95:	u0x00079a00(0x00014170caeb:95) = u0x00023e00(free)
0x00014170caeb:96:	%0x00000200:1(0x00014170caeb:96) = u0x00079a00(free) < %0x000000b0(free)
0x00014170caeb:97:	%0x0000020b:1(0x00014170caeb:97) = SBORROW8(u0x00079a00(free),%0x000000b0(free))
0x00014170caeb:98:	u0x00079c00(0x00014170caeb:98) = u0x00079a00(free) - %0x000000b0(free)
0x00014170caeb:99:	%0x00000207:1(0x00014170caeb:99) = u0x00079c00(free) s< #0x0
0x00014170caeb:9a:	%0x00000206:1(0x00014170caeb:9a) = u0x00079c00(free) == #0x0
0x00014170caeb:9b:	u0x00058300(0x00014170caeb:9b) = u0x00079c00(free) & #0xff
0x00014170caeb:9c:	u0x00058400:1(0x00014170caeb:9c) = POPCOUNT(u0x00058300(free))
0x00014170caeb:9d:	u0x00058500:1(0x00014170caeb:9d) = u0x00058400:1(free) & #0x1:1
0x00014170caeb:9e:	%0x00000202:1(0x00014170caeb:9e) = u0x00058500:1(free) == #0x0:1
0x00014170caf0:9f:	goto Block_0:0x00014170cab5 if (%0x00000206:1(free) != 0) else Block_0:0x00014170caf2
Basic Block 0 0x00014170caf2-0x00014170caf5
0x00014170caf2:a0:	u0x0007a900(0x00014170caf2:a0) = %0x00000038(free)
0x00014170caf2:a1:	%0x00000200:1(0x00014170caf2:a1) = RDX(free) < u0x0007a900(free)
0x00014170caf2:a2:	%0x0000020b:1(0x00014170caf2:a2) = SBORROW8(RDX(free),u0x0007a900(free))
0x00014170caf2:a3:	u0x0007ab00(0x00014170caf2:a3) = RDX(free) - u0x0007a900(free)
0x00014170caf2:a4:	%0x00000207:1(0x00014170caf2:a4) = u0x0007ab00(free) s< #0x0
0x00014170caf2:a5:	%0x00000206:1(0x00014170caf2:a5) = u0x0007ab00(free) == #0x0
0x00014170caf2:a6:	u0x00058300(0x00014170caf2:a6) = u0x0007ab00(free) & #0xff
0x00014170caf2:a7:	u0x00058400:1(0x00014170caf2:a7) = POPCOUNT(u0x00058300(free))
0x00014170caf2:a8:	u0x00058500:1(0x00014170caf2:a8) = u0x00058400:1(free) & #0x1:1
0x00014170caf2:a9:	%0x00000202:1(0x00014170caf2:a9) = u0x00058500:1(free) == #0x0:1
0x00014170caf5:aa:	u0x00025200:1(0x00014170caf5:aa) = %0x00000200:1(free) || %0x00000206:1(free)
0x00014170caf5:ab:	u0x00025400:1(0x00014170caf5:ab) = ! u0x00025200:1(free)
0x00014170caf5:ac:	goto Block_0:0x00014170cac5 if (u0x00025400:1(free) != 0) else Block_0:0x00014170caf7
Basic Block 0 0x00014170caf7-0x00014170cafd
0x00014170caf7:ad:	%0x00000028(0x00014170caf7:ad) = %0x00000030(free)
0x00014170cafa:ae:	u0x000cef00(0x00014170cafa:ae) = %0x00000028(free) & #0x1
0x00014170cafa:af:	%0x00000200:1(0x00014170cafa:af) = u0x000cef00(free) != #0x0
0x00014170cafa:b0:	%0x0000020b:1(0x00014170cafa:b0) = %0x00000028(free) s< #0x0
0x00014170cafa:b1:	%0x00000028(0x00014170cafa:b1) = %0x00000028(free) >> #0x1:4
0x00014170cafa:b2:	%0x00000207:1(0x00014170cafa:b2) = %0x00000028(free) s< #0x0
0x00014170cafa:b3:	%0x00000206:1(0x00014170cafa:b3) = %0x00000028(free) == #0x0
0x00014170cafa:b4:	u0x00058300(0x00014170cafa:b4) = %0x00000028(free) & #0xff
0x00014170cafa:b5:	u0x00058400:1(0x00014170cafa:b5) = POPCOUNT(u0x00058300(free))
0x00014170cafa:b6:	u0x00058500:1(0x00014170cafa:b6) = u0x00058400:1(free) & #0x1:1
0x00014170cafa:b7:	%0x00000202:1(0x00014170cafa:b7) = u0x00058500:1(free) == #0x0:1
0x00014170cafd:b8:	goto Block_0:0x00014170cb40 if (%0x00000206:1(free) != 0) else Block_0:0x00014170caff
Basic Block 0 0x00014170caff-0x00014170cb0a
0x00014170caff:b9:	%0x00000200:1(0x00014170caff:b9) = #0x0:1
0x00014170caff:ba:	%0x0000020b:1(0x00014170caff:ba) = #0x0:1
0x00014170caff:bb:	u0x000d2700:1(0x00014170caff:bb) = %0x00000030:1(free) & #0x1:1
0x00014170caff:bc:	%0x00000207:1(0x00014170caff:bc) = u0x000d2700:1(free) s< #0x0:1
0x00014170caff:bd:	%0x00000206:1(0x00014170caff:bd) = u0x000d2700:1(free) == #0x0:1
0x00014170caff:be:	u0x00058300:1(0x00014170caff:be) = u0x000d2700:1(free) & #0xff:1
0x00014170caff:bf:	u0x00058400:1(0x00014170caff:bf) = POPCOUNT(u0x00058300:1(free))
0x00014170caff:c0:	u0x00058500:1(0x00014170caff:c0) = u0x00058400:1(free) & #0x1:1
0x00014170caff:c1:	%0x00000202:1(0x00014170caff:c1) = u0x00058500:1(free) == #0x0:1
0x00014170cb03:c2:	u0x00008f00(0x00014170cb03:c2) = %0x00000028(free) + #0xffffffffffffffff
0x00014170cb03:c3:	%0x00000030(0x00014170cb03:c3) = u0x00008f00(free)
0x00014170cb07:c4:	RCX(0x00014170cb07:c4) = %0x000000a8(free)
0x00014170cb0a:c5:	u0x00024f00:1(0x00014170cb0a:c5) = ! %0x00000206:1(free)
0x00014170cb0a:c6:	u0x00077200(0x00014170cb0a:c6) = %0x00000028(free)
0x00014170cb0a:c7:	u0x00077300:1(0x00014170cb0a:c7) = ! u0x00024f00:1(free)
0x00014170cb0a:c8:	goto Block_0:0x00014170cb0e if (u0x00077300:1(free) != 0) else Block_0:0x00014170cb0a
Basic Block 0 0x00014170cb0a-0x00014170cb0a
0x00014170cb0a:c9:	%0x00000030(0x00014170cb0a:c9) = u0x00077200(free)
Basic Block 0 0x00014170cb0e-0x00014170cb21
0x00014170cb0e:ca:	%0x000000b0(0x00014170cb0e:ca) = %0x00000030(free)
0x00014170cb11:cb:	u0x00092c00:10(0x00014170cb11:cb) = SEXT816(%0x000000b0(free))
0x00014170cb11:cc:	u0x00092d00:10(0x00014170cb11:cc) = SEXT816(%0x000000b8(free))
0x00014170cb11:cd:	u0x00092f00:10(0x00014170cb11:cd) = u0x00092c00:10(free) * u0x00092d00:10(free)
0x00014170cb11:ce:	%0x000000b0(0x00014170cb11:ce) = %0x000000b0(free) * %0x000000b8(free)
0x00014170cb11:cf:	u0x00093200(0x00014170cb11:cf) = SUB168(u0x00092f00:10(free),#0x8:4)
0x00014170cb11:d0:	u0x0005a200:10(0x00014170cb11:d0) = SEXT816(%0x000000b0(free))
0x00014170cb11:d1:	%0x00000200:1(0x00014170cb11:d1) = u0x0005a200:10(free) != u0x00092f00:10(free)
0x00014170cb11:d2:	%0x0000020b:1(0x00014170cb11:d2) = %0x00000200:1(free)
0x00014170cb15:d3:	%0x00000200:1(0x00014170cb15:d3) = CARRY8(%0x000000b0(free),RBX(free))
0x00014170cb15:d4:	%0x0000020b:1(0x00014170cb15:d4) = SCARRY8(%0x000000b0(free),RBX(free))
0x00014170cb15:d5:	%0x000000b0(0x00014170cb15:d5) = %0x000000b0(free) + RBX(free)
0x00014170cb15:d6:	%0x00000207:1(0x00014170cb15:d6) = %0x000000b0(free) s< #0x0
0x00014170cb15:d7:	%0x00000206:1(0x00014170cb15:d7) = %0x000000b0(free) == #0x0
0x00014170cb15:d8:	u0x00058300(0x00014170cb15:d8) = %0x000000b0(free) & #0xff
0x00014170cb15:d9:	u0x00058400:1(0x00014170cb15:d9) = POPCOUNT(u0x00058300(free))
0x00014170cb15:da:	u0x00058500:1(0x00014170cb15:da) = u0x00058400:1(free) & #0x1:1
0x00014170cb15:db:	%0x00000202:1(0x00014170cb15:db) = u0x00058500:1(free) == #0x0:1
0x00014170cb18:dc:	RDX(0x00014170cb18:dc) = %0x000000b0(free)
0x00014170cb1b:dd:	u0x00009d00(0x00014170cb1b:dd) = #0x60 + RSP(free)
0x00014170cb1b:de:	u0x00023e00(0x00014170cb1b:de) = *(ram,u0x00009d00(free))
0x00014170cb1b:df:	u0x00075000(0x00014170cb1b:df) = u0x00023e00(free)
0x00014170cb1b:e0:	RSP(0x00014170cb1b:e0) = RSP(free) - #0x8
0x00014170cb1b:e1:	callindu0x00075000(free)
0x00014170cb1f:e2:	%0x00000200:1(0x00014170cb1f:e2) = #0x0:1
0x00014170cb1f:e3:	%0x0000020b:1(0x00014170cb1f:e3) = #0x0:1
0x00014170cb1f:e4:	u0x000d3300:4(0x00014170cb1f:e4) = RAX:4(free) & RAX:4(free)
0x00014170cb1f:e5:	%0x00000207:1(0x00014170cb1f:e5) = u0x000d3300:4(free) s< #0x0:4
0x00014170cb1f:e6:	%0x00000206:1(0x00014170cb1f:e6) = u0x000d3300:4(free) == #0x0:4
0x00014170cb1f:e7:	u0x00058300:4(0x00014170cb1f:e7) = u0x000d3300:4(free) & #0xff:4
0x00014170cb1f:e8:	u0x00058400:1(0x00014170cb1f:e8) = POPCOUNT(u0x00058300:4(free))
0x00014170cb1f:e9:	u0x00058500:1(0x00014170cb1f:e9) = u0x00058400:1(free) & #0x1:1
0x00014170cb1f:ea:	%0x00000202:1(0x00014170cb1f:ea) = u0x00058500:1(free) == #0x0:1
0x00014170cb21:eb:	goto Block_0:0x00014170cb3b if (%0x00000206:1(free) != 0) else Block_0:0x00014170cb23
Basic Block 0 0x00014170cb23-0x00014170cb23
0x00014170cb23:ec:	u0x00025600:1(0x00014170cb23:ec) = ! %0x00000207:1(free)
0x00014170cb23:ed:	goto Block_0:0x00014170cb2d if (u0x00025600:1(free) != 0) else Block_0:0x00014170cb25
Basic Block 0 0x00014170cb25-0x00014170cb2b
0x00014170cb25:ee:	%0x00000038(0x00014170cb25:ee) = %0x000000b0(free)
0x00014170cb28:ef:	%0x00000200:1(0x00014170cb28:ef) = %0x00000038(free) < %0x000000b8(free)
0x00014170cb28:f0:	%0x0000020b:1(0x00014170cb28:f0) = SBORROW8(%0x00000038(free),%0x000000b8(free))
0x00014170cb28:f1:	%0x00000038(0x00014170cb28:f1) = %0x00000038(free) - %0x000000b8(free)
0x00014170cb28:f2:	%0x00000207:1(0x00014170cb28:f2) = %0x00000038(free) s< #0x0
0x00014170cb28:f3:	%0x00000206:1(0x00014170cb28:f3) = %0x00000038(free) == #0x0
0x00014170cb28:f4:	u0x00058300(0x00014170cb28:f4) = %0x00000038(free) & #0xff
0x00014170cb28:f5:	u0x00058400:1(0x00014170cb28:f5) = POPCOUNT(u0x00058300(free))
0x00014170cb28:f6:	u0x00058500:1(0x00014170cb28:f6) = u0x00058400:1(free) & #0x1:1
0x00014170cb28:f7:	%0x00000202:1(0x00014170cb28:f7) = u0x00058500:1(free) == #0x0:1
0x00014170cb2b:f8:	goto Block_0:0x00014170cb34
Basic Block 0 0x00014170cb34-0x00014170cb37
0x00014170cb34:f9:	u0x0007a900(0x00014170cb34:f9) = %0x00000038(free)
0x00014170cb34:fa:	%0x00000200:1(0x00014170cb34:fa) = RBX(free) < u0x0007a900(free)
0x00014170cb34:fb:	%0x0000020b:1(0x00014170cb34:fb) = SBORROW8(RBX(free),u0x0007a900(free))
0x00014170cb34:fc:	u0x0007ab00(0x00014170cb34:fc) = RBX(free) - u0x0007a900(free)
0x00014170cb34:fd:	%0x00000207:1(0x00014170cb34:fd) = u0x0007ab00(free) s< #0x0
0x00014170cb34:fe:	%0x00000206:1(0x00014170cb34:fe) = u0x0007ab00(free) == #0x0
0x00014170cb34:ff:	u0x00058300(0x00014170cb34:ff) = u0x0007ab00(free) & #0xff
0x00014170cb34:100:	u0x00058400:1(0x00014170cb34:100) = POPCOUNT(u0x00058300(free))
0x00014170cb34:101:	u0x00058500:1(0x00014170cb34:101) = u0x00058400:1(free) & #0x1:1
0x00014170cb34:102:	%0x00000202:1(0x00014170cb34:102) = u0x00058500:1(free) == #0x0:1
0x00014170cb37:103:	u0x00025100:1(0x00014170cb37:103) = %0x00000200:1(free) || %0x00000206:1(free)
0x00014170cb37:104:	goto Block_0:0x00014170caf7 if (u0x00025100:1(free) != 0) else Block_0:0x00014170cb39
Basic Block 0 0x00014170cb39-0x00014170cb39
0x00014170cb39:105:	goto Block_0:0x00014170cac5
Basic Block 0 0x00014170cb2d-0x00014170cb31
0x00014170cb2d:106:	u0x00009300(0x00014170cb2d:106) = %0x000000b8(free) * #0x1
0x00014170cb2d:107:	u0x00009500(0x00014170cb2d:107) = %0x000000b0(free) + u0x00009300(free)
0x00014170cb2d:108:	RBX(0x00014170cb2d:108) = u0x00009500(free)
0x00014170cb31:109:	%0x00000030(0x00014170cb31:109) = %0x00000028(free)
0x00014170cb31:   	[ goto Block_0:0x00014170cb34 ]
Basic Block 0 0x00014170cb3b-0x00014170cb3e
0x00014170cb3b:10a:	RAX(0x00014170cb3b:10a) = %0x000000b0(free)
0x00014170cb3e:10b:	goto Block_0:0x00014170cac7
Basic Block 0 0x00014170cb40-0x00014170cb46
0x00014170cb40:10c:	%0x00000200:1(0x00014170cb40:10c) = #0x0:1
0x00014170cb40:10d:	%0x0000020b:1(0x00014170cb40:10d) = #0x0:1
0x00014170cb40:10e:	%0x000000b0:4(0x00014170cb40:10e) = %0x000000b0:4(free) ^ %0x000000b0:4(free)
0x00014170cb40:10f:	%0x000000b0(0x00014170cb40:10f) = ZEXT48(%0x000000b0:4(free))
0x00014170cb40:110:	%0x00000207:1(0x00014170cb40:110) = %0x000000b0:4(free) s< #0x0:4
0x00014170cb40:111:	%0x00000206:1(0x00014170cb40:111) = %0x000000b0:4(free) == #0x0:4
0x00014170cb40:112:	u0x00058300:4(0x00014170cb40:112) = %0x000000b0:4(free) & #0xff:4
0x00014170cb40:113:	u0x00058400:1(0x00014170cb40:113) = POPCOUNT(u0x00058300:4(free))
0x00014170cb40:114:	u0x00058500:1(0x00014170cb40:114) = u0x00058400:1(free) & #0x1:1
0x00014170cb40:115:	%0x00000202:1(0x00014170cb40:115) = u0x00058500:1(free) == #0x0:1
0x00014170cb43:116:	%0x00000200:1(0x00014170cb43:116) = #0x0:1
0x00014170cb43:117:	%0x0000020b:1(0x00014170cb43:117) = #0x0:1
0x00014170cb43:118:	u0x000d3500(0x00014170cb43:118) = %0x00000030(free) & %0x00000030(free)
0x00014170cb43:119:	%0x00000207:1(0x00014170cb43:119) = u0x000d3500(free) s< #0x0
0x00014170cb43:11a:	%0x00000206:1(0x00014170cb43:11a) = u0x000d3500(free) == #0x0
0x00014170cb43:11b:	u0x00058300(0x00014170cb43:11b) = u0x000d3500(free) & #0xff
0x00014170cb43:11c:	u0x00058400:1(0x00014170cb43:11c) = POPCOUNT(u0x00058300(free))
0x00014170cb43:11d:	u0x00058500:1(0x00014170cb43:11d) = u0x00058400:1(free) & #0x1:1
0x00014170cb43:11e:	%0x00000202:1(0x00014170cb43:11e) = u0x00058500:1(free) == #0x0:1
0x00014170cb46:11f:	goto Block_0:0x00014170cac5 if (%0x00000206:1(free) != 0) else Block_0:0x00014170cb4c
Basic Block 0 0x00014170cb4c-0x00014170cb58
0x00014170cb4c:120:	RDX(0x00014170cb4c:120) = RBX(free)
0x00014170cb4f:121:	RCX(0x00014170cb4f:121) = %0x000000a8(free)
0x00014170cb52:122:	u0x00009d00(0x00014170cb52:122) = #0x60 + RSP(free)
0x00014170cb52:123:	u0x00023e00(0x00014170cb52:123) = *(ram,u0x00009d00(free))
0x00014170cb52:124:	u0x00075000(0x00014170cb52:124) = u0x00023e00(free)
0x00014170cb52:125:	RSP(0x00014170cb52:125) = RSP(free) - #0x8
0x00014170cb52:126:	callindu0x00075000(free)
0x00014170cb56:127:	%0x00000200:1(0x00014170cb56:127) = #0x0:1
0x00014170cb56:128:	%0x0000020b:1(0x00014170cb56:128) = #0x0:1
0x00014170cb56:129:	u0x000d3300:4(0x00014170cb56:129) = RAX:4(free) & RAX:4(free)
0x00014170cb56:12a:	%0x00000207:1(0x00014170cb56:12a) = u0x000d3300:4(free) s< #0x0:4
0x00014170cb56:12b:	%0x00000206:1(0x00014170cb56:12b) = u0x000d3300:4(free) == #0x0:4
0x00014170cb56:12c:	u0x00058300:4(0x00014170cb56:12c) = u0x000d3300:4(free) & #0xff:4
0x00014170cb56:12d:	u0x00058400:1(0x00014170cb56:12d) = POPCOUNT(u0x00058300:4(free))
0x00014170cb56:12e:	u0x00058500:1(0x00014170cb56:12e) = u0x00058400:1(free) & #0x1:1
0x00014170cb56:12f:	%0x00000202:1(0x00014170cb56:12f) = u0x00058500:1(free) == #0x0:1
0x00014170cb58:130:	u0x00024f00:1(0x00014170cb58:130) = ! %0x00000206:1(free)
0x00014170cb58:131:	u0x00077200(0x00014170cb58:131) = %0x000000b0(free)
0x00014170cb58:132:	u0x00077300:1(0x00014170cb58:132) = ! u0x00024f00:1(free)
0x00014170cb58:133:	goto Block_0:0x00014170cb5c if (u0x00077300:1(free) != 0) else Block_0:0x00014170cb58
Basic Block 0 0x00014170cb58-0x00014170cb58
0x00014170cb58:134:	RBX(0x00014170cb58:134) = u0x00077200(free)
Basic Block 0 0x00014170cb5c-0x00014170cb5f
0x00014170cb5c:135:	RAX(0x00014170cb5c:135) = RBX(free)
0x00014170cb5f:136:	goto Block_0:0x00014170cac7
```

## Control-Flow Graph

### Control-flow graph

The diagram groups the SLEIGH instruction stream into basic blocks and uses decoded direct branch targets. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x000000014170ca74–0x000000014170caaf · 19 instructions&lt;br/&gt;JNZ 0x14170cae6"]
  bb_1["B1 · 0x000000014170cab0–0x000000014170cab4 · 2 instructions&lt;br/&gt;JZ 0x14170cae6"]
  bb_2["B2 · 0x000000014170cab5–0x000000014170cac4 · 3 instructions&lt;br/&gt;CALL 0x141715f74"]
  bb_3["B3 · 0x000000014170cac5–0x000000014170cac6 · 1 instructions&lt;br/&gt;XOR EAX,EAX"]
  bb_4["B4 · 0x000000014170cac7–0x000000014170cae5 · 9 instructions&lt;br/&gt;RET"]
  bb_5["B5 · 0x000000014170cae6–0x000000014170caea · 2 instructions&lt;br/&gt;JZ 0x14170cab5"]
  bb_6["B6 · 0x000000014170caeb–0x000000014170caf1 · 2 instructions&lt;br/&gt;JZ 0x14170cab5"]
  bb_7["B7 · 0x000000014170caf2–0x000000014170caf6 · 2 instructions&lt;br/&gt;JA 0x14170cac5"]
  bb_8["B8 · 0x000000014170caf7–0x000000014170cafe · 3 instructions&lt;br/&gt;JZ 0x14170cb40"]
  bb_9["B9 · 0x000000014170caff–0x000000014170cb0d · 4 instructions&lt;br/&gt;CMOVNZ RSI,RBP"]
  bb_10["B10 · 0x000000014170cb0e–0x000000014170cb22 · 7 instructions&lt;br/&gt;JZ 0x14170cb3b"]
  bb_11["B11 · 0x000000014170cb23–0x000000014170cb24 · 1 instructions&lt;br/&gt;JNS 0x14170cb2d"]
  bb_12["B12 · 0x000000014170cb25–0x000000014170cb2c · 3 instructions&lt;br/&gt;JMP 0x14170cb34"]
  bb_13["B13 · 0x000000014170cb2d–0x000000014170cb33 · 2 instructions&lt;br/&gt;MOV RSI,RBP"]
  bb_14["B14 · 0x000000014170cb34–0x000000014170cb38 · 2 instructions&lt;br/&gt;JBE 0x14170caf7"]
  bb_15["B15 · 0x000000014170cb39–0x000000014170cb3a · 1 instructions&lt;br/&gt;JMP 0x14170cac5"]
  bb_16["B16 · 0x000000014170cb3b–0x000000014170cb3f · 2 instructions&lt;br/&gt;JMP 0x14170cac7"]
  bb_17["B17 · 0x000000014170cb40–0x000000014170cb4b · 3 instructions&lt;br/&gt;JZ 0x14170cac5"]
  bb_18["B18 · 0x000000014170cb4c–0x000000014170cb5b · 5 instructions&lt;br/&gt;CMOVNZ RBX,R14"]
  bb_19["B19 · 0x000000014170cb5c–0x000000014170cb63 · 2 instructions&lt;br/&gt;JMP 0x14170cac7"]
  bb_0 -->|taken| bb_5
  bb_0 -->|fall-through| bb_1
  bb_1 -->|taken| bb_5
  bb_1 -->|fall-through| bb_2
  bb_2 -->|next| bb_3
  bb_3 -->|next| bb_4
  bb_5 -->|taken| bb_2
  bb_5 -->|fall-through| bb_6
  bb_6 -->|taken| bb_2
  bb_6 -->|fall-through| bb_7
  bb_7 -->|taken| bb_3
  bb_7 -->|fall-through| bb_8
  bb_8 -->|taken| bb_17
  bb_8 -->|fall-through| bb_9
  bb_9 -->|taken| bb_10
  bb_9 -->|fall-through| bb_10
  bb_10 -->|taken| bb_16
  bb_10 -->|fall-through| bb_11
  bb_11 -->|taken| bb_13
  bb_11 -->|fall-through| bb_12
  bb_12 -->|taken| bb_14
  bb_13 -->|next| bb_14
  bb_14 -->|taken| bb_8
  bb_14 -->|fall-through| bb_15
  bb_15 -->|taken| bb_3
  bb_16 -->|taken| bb_4
  bb_17 -->|taken| bb_3
  bb_17 -->|fall-through| bb_18
  bb_18 -->|taken| bb_19
  bb_18 -->|fall-through| bb_19
  bb_19 -->|taken| bb_4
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
  class bb_13 basic
  class bb_14 basic
  class bb_15 basic
  class bb_16 basic
  class bb_17 basic
  class bb_18 basic
  class bb_19 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x000000014170ca74–0x000000014170caaf` | 19 | `JNZ 0x14170cae6` | B5 (taken), B1 (fall-through) |
| B1 | `0x000000014170cab0–0x000000014170cab4` | 2 | `JZ 0x14170cae6` | B5 (taken), B2 (fall-through) |
| B2 | `0x000000014170cab5–0x000000014170cac4` | 3 | `CALL 0x141715f74` | B3 (next) |
| B3 | `0x000000014170cac5–0x000000014170cac6` | 1 | `XOR EAX,EAX` | B4 (next) |
| B4 | `0x000000014170cac7–0x000000014170cae5` | 9 | `RET` | _none / function exit_ |
| B5 | `0x000000014170cae6–0x000000014170caea` | 2 | `JZ 0x14170cab5` | B2 (taken), B6 (fall-through) |
| B6 | `0x000000014170caeb–0x000000014170caf1` | 2 | `JZ 0x14170cab5` | B2 (taken), B7 (fall-through) |
| B7 | `0x000000014170caf2–0x000000014170caf6` | 2 | `JA 0x14170cac5` | B3 (taken), B8 (fall-through) |
| B8 | `0x000000014170caf7–0x000000014170cafe` | 3 | `JZ 0x14170cb40` | B17 (taken), B9 (fall-through) |
| B9 | `0x000000014170caff–0x000000014170cb0d` | 4 | `CMOVNZ RSI,RBP` | B10 (taken), B10 (fall-through) |
| B10 | `0x000000014170cb0e–0x000000014170cb22` | 7 | `JZ 0x14170cb3b` | B16 (taken), B11 (fall-through) |
| B11 | `0x000000014170cb23–0x000000014170cb24` | 1 | `JNS 0x14170cb2d` | B13 (taken), B12 (fall-through) |
| B12 | `0x000000014170cb25–0x000000014170cb2c` | 3 | `JMP 0x14170cb34` | B14 (taken) |
| B13 | `0x000000014170cb2d–0x000000014170cb33` | 2 | `MOV RSI,RBP` | B14 (next) |
| B14 | `0x000000014170cb34–0x000000014170cb38` | 2 | `JBE 0x14170caf7` | B8 (taken), B15 (fall-through) |
| B15 | `0x000000014170cb39–0x000000014170cb3a` | 1 | `JMP 0x14170cac5` | B3 (taken) |
| B16 | `0x000000014170cb3b–0x000000014170cb3f` | 2 | `JMP 0x14170cac7` | B4 (taken) |
| B17 | `0x000000014170cb40–0x000000014170cb4b` | 3 | `JZ 0x14170cac5` | B3 (taken), B18 (fall-through) |
| B18 | `0x000000014170cb4c–0x000000014170cb5b` | 5 | `CMOVNZ RBX,R14` | B19 (taken), B19 (fall-through) |
| B19 | `0x000000014170cb5c–0x000000014170cb63` | 2 | `JMP 0x14170cac7` | B4 (taken) |

#### Native structured control-flow view

```text
0
  List block 0
    If/else block 0
      Condition block(||) 0
        Condition block(||) 0
          Condition block(&&) 0
            Basic Block 0 0x00014170ca74-0x00014170caae
            Basic Block 1 0x00014170cab0-0x00014170cab3
          Basic Block 2 0x00014170cae6-0x00014170cae9
        Basic Block 3 0x00014170caeb-0x00014170caf0
      Basic Block 4 0x00014170cab5-0x00014170cac0
      If block 5
        Basic Block 5 0x00014170caf2-0x00014170caf5
        Dowhile block 6
          List block 6
            If block 6
              List block 6
                If block 6
                  Basic Block 6 0x00014170caf7-0x00014170cafd
                  If (no exit) block 7
                    Basic Block 7 0x00014170cb40-0x00014170cb46
                    Basic Block 11 0x00014170cac5-0x00014170cae5
                    List block 8
                      If block 8
                        Basic Block 8 0x00014170cb4c-0x00014170cb58
                        Basic Block 9 0x00014170cb58-0x00014170cb58
                      Basic Block 10 0x00014170cac7-0x00014170cb5f
                List block 12
                  If block 12
                    Basic Block 12 0x00014170caff-0x00014170cb0a
                    Basic Block 13 0x00014170cb0a-0x00014170cb0a
                  Basic Block 14 0x00014170cb0e-0x00014170cb21
              Basic Block 15 0x00014170cac7-0x00014170cb3e
            List block 16
              If/else block 16
                Basic Block 16 0x00014170cb23-0x00014170cb23
                Basic Block 18 0x00014170cb25-0x00014170cb2b
                Basic Block 17 0x00014170cb2d-0x00014170cb31
              Basic Block 19 0x00014170cb34-0x00014170cb37
    Basic Block 20 0x00014170cac5-0x00014170cae5
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x000000014170ca74"]
  high_block_1["High block 1 · 0x000000014170cab0"]
  high_block_2["High block 2 · 0x000000014170cae6"]
  high_block_3["High block 3 · 0x000000014170caeb"]
  high_block_4["High block 4 · 0x000000014170cab5"]
  high_block_5["High block 5 · 0x000000014170caf2"]
  high_block_6["High block 6 · 0x000000014170caf7"]
  high_block_7["High block 7 · 0x000000014170cb40"]
  high_block_8["High block 8 · 0x000000014170cb4c"]
  high_block_9["High block 9 · 0x000000014170cb58"]
  high_block_10["High block 10 · 0x000000014170cb5c"]
  high_block_11["High block 11 · 0x000000014170cac7"]
  high_block_12["High block 12 · 0x000000014170caff"]
  high_block_13["High block 13 · 0x000000014170cb0a"]
  high_block_14["High block 14 · 0x000000014170cb0e"]
  high_block_15["High block 15 · 0x000000014170cac7"]
  high_block_16["High block 16 · 0x000000014170cb23"]
  high_block_17["High block 17 · 0x000000014170cb2d"]
  high_block_18["High block 18 · 0x000000014170cb25"]
  high_block_19["High block 19 · 0x000000014170cb34"]
  high_block_20["High block 20 · 0x000000014170cac7"]
  high_block_0 -->|"out 0 / in 0"| high_block_2
  high_block_0 -->|"out 1 / in 0"| high_block_1
  high_block_1 -->|"out 0 / in 1"| high_block_2
  high_block_1 -->|"out 1 / in 0"| high_block_4
  high_block_2 -->|"out 0 / in 0"| high_block_3
  high_block_2 -->|"out 1 / in 1"| high_block_4
  high_block_3 -->|"out 0 / in 0"| high_block_5
  high_block_3 -->|"out 1 / in 2"| high_block_4
  high_block_4 -->|"out 0 / in 0"| high_block_20
  high_block_5 -->|"out 0 / in 1"| high_block_20
  high_block_5 -->|"out 1 / in 0"| high_block_6
  high_block_6 -->|"out 0 / in 0"| high_block_12
  high_block_6 -->|"out 1 / in 0"| high_block_7
  high_block_7 -->|"out 0 / in 0"| high_block_8
  high_block_7 -->|"out 1 / in 0"| high_block_11
  high_block_8 -->|"out 0 / in 0"| high_block_10
  high_block_8 -->|"out 1 / in 0"| high_block_9
  high_block_9 -->|"out 0 / in 1"| high_block_10
  high_block_12 -->|"out 0 / in 0"| high_block_14
  high_block_12 -->|"out 1 / in 0"| high_block_13
  high_block_13 -->|"out 0 / in 1"| high_block_14
  high_block_14 -->|"out 0 / in 0"| high_block_16
  high_block_14 -->|"out 1 / in 0"| high_block_15
  high_block_16 -->|"out 0 / in 0"| high_block_17
  high_block_16 -->|"out 1 / in 0"| high_block_18
  high_block_17 -->|"out 0 / in 1"| high_block_19
  high_block_18 -->|"out 0 / in 0"| high_block_19
  high_block_19 -->|"out 0 / in 2"| high_block_20
  high_block_19 -->|"out 1 / in 1 · back · loop"| high_block_6
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `ram` | `0x000000014170ca74` |
| 1 | `ram` | `0x000000014170cab0` |
| 2 | `ram` | `0x000000014170cae6` |
| 3 | `ram` | `0x000000014170caeb` |
| 4 | `ram` | `0x000000014170cab5` |
| 5 | `ram` | `0x000000014170caf2` |
| 6 | `ram` | `0x000000014170caf7` |
| 7 | `ram` | `0x000000014170cb40` |
| 8 | `ram` | `0x000000014170cb4c` |
| 9 | `ram` | `0x000000014170cb58` |
| 10 | `ram` | `0x000000014170cb5c` |
| 11 | `ram` | `0x000000014170cac7` |
| 12 | `ram` | `0x000000014170caff` |
| 13 | `ram` | `0x000000014170cb0a` |
| 14 | `ram` | `0x000000014170cb0e` |
| 15 | `ram` | `0x000000014170cac7` |
| 16 | `ram` | `0x000000014170cb23` |
| 17 | `ram` | `0x000000014170cb2d` |
| 18 | `ram` | `0x000000014170cb25` |
| 19 | `ram` | `0x000000014170cb34` |
| 20 | `ram` | `0x000000014170cac7` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 2 | 0 | 0 | _none_ |
| 0 | 1 | 1 | 0 | _none_ |
| 1 | 2 | 0 | 1 | _none_ |
| 1 | 4 | 1 | 0 | _none_ |
| 2 | 3 | 0 | 0 | _none_ |
| 2 | 4 | 1 | 1 | _none_ |
| 3 | 5 | 0 | 0 | _none_ |
| 3 | 4 | 1 | 2 | _none_ |
| 4 | 20 | 0 | 0 | _none_ |
| 5 | 20 | 0 | 1 | _none_ |
| 5 | 6 | 1 | 0 | _none_ |
| 6 | 12 | 0 | 0 | _none_ |
| 6 | 7 | 1 | 0 | _none_ |
| 7 | 8 | 0 | 0 | _none_ |
| 7 | 11 | 1 | 0 | _none_ |
| 8 | 10 | 0 | 0 | _none_ |
| 8 | 9 | 1 | 0 | _none_ |
| 9 | 10 | 0 | 1 | _none_ |
| 12 | 14 | 0 | 0 | _none_ |
| 12 | 13 | 1 | 0 | _none_ |
| 13 | 14 | 0 | 1 | _none_ |
| 14 | 16 | 0 | 0 | _none_ |
| 14 | 15 | 1 | 0 | _none_ |
| 16 | 17 | 0 | 0 | _none_ |
| 16 | 18 | 1 | 0 | _none_ |
| 17 | 19 | 0 | 1 | _none_ |
| 18 | 19 | 0 | 0 | _none_ |
| 19 | 20 | 0 | 2 | _none_ |
| 19 | 6 | 1 | 1 | back, loop |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_64["v64 · register:0x0000000000000020 · 8 bytes · pxVar4"]
  vn_84["v84 · unique:0x0000000000008f00 · 8 bytes"]
  vn_130["v130 · register:0x0000000000000038 · 8 bytes"]
  vn_149["v149 · register:0x0000000000000038 · 8 bytes · pvVar7"]
  vn_179["v179 · register:0x0000000000000206 · 1 bytes"]
  vn_181["v181 · const:0x0000000000000000 · 8 bytes"]
  vn_195["v195 · ram:0x000000014170cae6 · 1 bytes"]
  vn_207["v207 · register:0x0000000000000206 · 1 bytes"]
  vn_209["v209 · const:0x0000000000000000 · 8 bytes"]
  vn_221["v221 · ram:0x000000014170cae6 · 1 bytes"]
  vn_227["v227 · fspec:native_object_1 · 8 bytes"]
  vn_230["v230 · const:native_object_2 · 8 bytes"]
  vn_237["v237 · fspec:native_object_3 · 8 bytes"]
  vn_369["v369 · register:0x0000000000000206 · 1 bytes"]
  vn_371["v371 · const:0x0000000000000000 · 8 bytes"]
  vn_383["v383 · ram:0x000000014170cab5 · 1 bytes"]
  vn_405["v405 · register:0x0000000000000206 · 1 bytes"]
  vn_419["v419 · ram:0x000000014170cab5 · 1 bytes"]
  vn_449["v449 · unique:0x0000000000025200 · 1 bytes"]
  vn_454["v454 · ram:0x000000014170cac5 · 1 bytes"]
  vn_467["v467 · register:0x0000000000000028 · 8 bytes · uVar5"]
  vn_469["v469 · const:0x0000000000000001 · 4 bytes"]
  vn_473["v473 · register:0x0000000000000206 · 1 bytes"]
  vn_475["v475 · const:0x0000000000000000 · 8 bytes"]
  vn_487["v487 · ram:0x000000014170cb40 · 1 bytes"]
  vn_499["v499 · register:0x0000000000000206 · 1 bytes"]
  vn_513["v513 · unique:0x0000000000008f00 · 8 bytes"]
  vn_526["v526 · ram:0x000000014170cb0e · 1 bytes"]
  vn_539["v539 · register:0x00000000000000b0 · 8 bytes"]
  vn_558["v558 · register:0x00000000000000b0 · 8 bytes · pvVar8"]
  vn_580["v580 · unique:0x0000000000009d00 · 8 bytes"]
  vn_581["v581 · const:0x0000000000000060 · 8 bytes"]
  vn_583["v583 · unique:0x0000000000023e00 · 8 bytes"]
  vn_584["v584 · const:native_object_2 · 8 bytes"]
  vn_588["v588 · register:0x0000000000000020 · 8 bytes · pxVar3"]
  vn_599["v599 · register:0x0000000000000207 · 1 bytes"]
  vn_602["v602 · register:0x0000000000000206 · 1 bytes"]
  vn_604["v604 · const:0x0000000000000000 · 4 bytes"]
  vn_616["v616 · ram:0x000000014170cb3b · 1 bytes"]
  vn_620["v620 · ram:0x000000014170cb2d · 1 bytes"]
  vn_630["v630 · register:0x0000000000000038 · 8 bytes · pvVar7"]
  vn_650["v650 · ram:0x000000014170cb34 · 1 bytes"]
  vn_679["v679 · unique:0x0000000000025100 · 1 bytes"]
  vn_682["v682 · ram:0x000000014170caf7 · 1 bytes"]
  vn_688["v688 · unique:0x0000000000009500 · 8 bytes · _Base"]
  vn_734["v734 · register:0x0000000000000206 · 1 bytes"]
  vn_736["v736 · const:0x0000000000000000 · 8 bytes"]
  vn_748["v748 · ram:0x000000014170cac5 · 1 bytes"]
  vn_754["v754 · unique:0x0000000000009d00 · 8 bytes"]
  vn_755["v755 · const:0x0000000000000060 · 8 bytes"]
  vn_757["v757 · unique:0x0000000000023e00 · 8 bytes"]
  vn_758["v758 · const:native_object_2 · 8 bytes"]
  vn_776["v776 · register:0x0000000000000206 · 1 bytes"]
  vn_778["v778 · const:0x0000000000000000 · 4 bytes"]
  vn_796["v796 · ram:0x000000014170cb5c · 1 bytes"]
  vn_806["v806 · register:0x0000000000000020 · 8 bytes · pxVar4"]
  vn_808["v808 · const:0x0000000000000008 · 8 bytes"]
  vn_815["v815 · const:0x0000000000000000 · 8 bytes"]
  vn_817["v817 · register:0x0000000000000008 · 8 bytes · _Key"]
  vn_818["v818 · register:0x0000000000000010 · 8 bytes · _Base"]
  vn_819["v819 · register:0x0000000000000080 · 8 bytes · _NumOfElements"]
  vn_820["v820 · register:0x0000000000000088 · 8 bytes · _SizeOfElements"]
  vn_821["v821 · stack:0x0000000000000060 · 8 bytes · _PtFuncCompare"]
  vn_822["v822 · register:0x0000000000000000 · 8 bytes · puVar2"]
  vn_856["v856 · register:0x0000000000000000 · 8 bytes"]
  vn_921["v921 · register:0x0000000000000018 · 8 bytes · _Base"]
  vn_922["v922 · iop:native_object_4 · 8 bytes"]
  vn_924["v924 · register:0x0000000000000018 · 8 bytes · _Base"]
  vn_925["v925 · iop:native_object_5 · 8 bytes"]
  vn_932["v932 · register:0x0000000000000018 · 8 bytes · _Base"]
  vn_935["v935 · register:0x0000000000000018 · 8 bytes · _Base"]
  vn_943["v943 · register:0x0000000000000018 · 8 bytes · _Base"]
  vn_954["v954 · register:0x0000000000000020 · 8 bytes · pxVar3"]
  vn_955["v955 · iop:native_object_5 · 8 bytes"]
  vn_971["v971 · register:0x0000000000000020 · 8 bytes · pxVar4"]
  vn_978["v978 · register:0x0000000000000028 · 8 bytes · uVar5"]
  vn_979["v979 · iop:native_object_5 · 8 bytes"]
  vn_1004["v1004 · register:0x0000000000000030 · 8 bytes · uVar6"]
  vn_1005["v1005 · iop:native_object_5 · 8 bytes"]
  vn_1012["v1012 · register:0x0000000000000030 · 8 bytes · uVar5"]
  vn_1015["v1015 · register:0x0000000000000030 · 8 bytes · _NumOfElements"]
  vn_1027["v1027 · register:0x0000000000000030 · 8 bytes · uVar6"]
  vn_1034["v1034 · register:0x0000000000000038 · 8 bytes · pvVar7"]
  vn_1035["v1035 · iop:native_object_5 · 8 bytes"]
  vn_1042["v1042 · register:0x0000000000000038 · 8 bytes · pvVar7"]
  vn_1045["v1045 · register:0x0000000000000038 · 8 bytes · pvVar7"]
  vn_1113["v1113 · register:0x00000000000000a8 · 8 bytes · _Key"]
  vn_1114["v1114 · iop:native_object_5 · 8 bytes"]
  vn_1130["v1130 · register:0x00000000000000a8 · 8 bytes · _Key"]
  vn_1164["v1164 · register:0x00000000000000b0 · 8 bytes · pvVar7"]
  vn_1166["v1166 · register:0x00000000000000b0 · 8 bytes · pvVar7"]
  vn_1167["v1167 · iop:native_object_4 · 8 bytes"]
  vn_1169["v1169 · register:0x00000000000000b0 · 8 bytes · pvVar8"]
  vn_1170["v1170 · iop:native_object_5 · 8 bytes"]
  vn_1193["v1193 · register:0x00000000000000b8 · 8 bytes · _SizeOfElements"]
  vn_1194["v1194 · iop:native_object_5 · 8 bytes"]
  vn_1210["v1210 · register:0x00000000000000b8 · 8 bytes · _SizeOfElements"]
  vn_1832["v1832 · register:0x0000000000000020 · 8 bytes · in_RSP"]
  vn_1893["v1893 · const:0x0000000000000016 · 4 bytes"]
  vn_1902["v1902 · const:0x0000000000000000 · 8 bytes"]
  vn_1907["v1907 · const:0x0000000000000001 · 8 bytes"]
  vn_1908["v1908 · unique:0x0000000010000030 · 8 bytes"]
  vn_1909["v1909 · const:0x0000000000000000 · 8 bytes"]
  vn_1913["v1913 · const:0xfffffffffffffff8 · 8 bytes"]
  vn_1915["v1915 · register:0x0000000000000000 · 4 bytes · iVar1"]
  vn_1924["v1924 · const:0x0000000000000000 · 8 bytes"]
  vn_1927["v1927 · register:0x0000000000000000 · 4 bytes · iVar1"]
  vn_2194["v2194 · stack:0x0000000000000028 · 8 bytes · in_stack_00000028"]
  vn_2196["v2196 · const:0xffffffffffffffc8 · 8 bytes"]
  vn_2198["v2198 · const:0x0000000000000001 · 8 bytes"]
  vn_2199["v2199 · const:0x0000000000000001 · 8 bytes"]
  vn_2200["v2200 · const:0x0000000000000001 · 8 bytes"]
  vn_2201["v2201 · const:0x0000000000000001 · 8 bytes"]
  vn_2202["v2202 · register:0x0000000000000000 · 8 bytes"]
  vn_2203["v2203 · const:0x0000000000000000 · 8 bytes"]
  vn_2204["v2204 · register:0x0000000000000000 · 8 bytes"]
  vn_2205["v2205 · const:0x0000000000000000 · 8 bytes"]
  vn_2206["v2206 · const:0x0000000000000000 · 8 bytes"]
  vn_2207["v2207 · register:0x0000000000000000 · 8 bytes"]
  vn_2208["v2208 · const:0x0000000000000000 · 8 bytes"]
  vn_2209["v2209 · const:0x0000000000000000 · 8 bytes"]
  vn_2210["v2210 · const:0x0000000000000001 · 8 bytes"]
  vn_2211["v2211 · const:0x0000000000000001 · 8 bytes"]
  vn_2212["v2212 · const:0x0000000000000000 · 4 bytes"]
  vn_2213["v2213 · unique:0x0000000010000058 · 8 bytes · _Base"]
  vn_2214["v2214 · unique:0x0000000010000060 · 8 bytes · _Base"]
  vn_2215["v2215 · unique:0x0000000010000068 · 8 bytes · uVar5"]
  vn_2216["v2216 · unique:0x0000000010000070 · 8 bytes · _NumOfElements"]
  vn_2217["v2217 · unique:0x0000000010000078 · 8 bytes · _NumOfElements"]
  vn_2218["v2218 · unique:0x0000000010000080 · 8 bytes · uVar6"]
  vn_2219["v2219 · unique:0x0000000010000088 · 8 bytes · uVar6"]
  vn_2220["v2220 · unique:0x0000000010000090 · 8 bytes"]
  vn_2221["v2221 · unique:0x0000000010000098 · 8 bytes"]
  vn_2222["v2222 · unique:0x00000000100000a0 · 8 bytes"]
  vn_2223["v2223 · unique:0x00000000100000a8 · 8 bytes"]
  vn_2224["v2224 · unique:0x00000000100000b0 · 8 bytes"]
  vn_2225["v2225 · unique:0x00000000100000b8 · 8 bytes"]
  vn_2226["v2226 · unique:0x00000000100000c0 · 8 bytes"]
  vn_2227["v2227 · unique:0x00000000100000c8 · 8 bytes"]
  vn_2228["v2228 · unique:0x00000000100000d0 · 8 bytes"]
  vn_2229["v2229 · unique:0x00000000100000d8 · 8 bytes"]
  vn_2230["v2230 · unique:0x00000000100000e0 · 8 bytes"]
  op_31{"op 31 · - · 0x000000014170ca91"}
  vn_819 -->|in 0| op_31
  vn_2210 -->|in 1| op_31
  op_31 -->|out| vn_84
  op_50{"op 50 · * · 0x000000014170caa4"}
  vn_84 -->|in 0| op_50
  vn_820 -->|in 1| op_50
  op_50 -->|out| vn_130
  op_57{"op 57 · + · 0x000000014170caa8"}
  vn_130 -->|in 0| op_57
  vn_2220 -->|in 1| op_57
  op_57 -->|out| vn_2221
  op_68{"op 68 · == · 0x000000014170caab"}
  vn_818 -->|in 0| op_68
  vn_181 -->|in 1| op_68
  op_68 -->|out| vn_179
  op_74{"op 74 · goto · 0x000000014170caae"}
  vn_195 -->|in 0| op_74
  vn_179 -->|in 1| op_74
  op_79{"op 79 · != · 0x000000014170cab0"}
  vn_819 -->|in 0| op_79
  vn_209 -->|in 1| op_79
  op_79 -->|out| vn_207
  op_84{"op 84 · goto · 0x000000014170cab3"}
  vn_221 -->|in 0| op_84
  vn_207 -->|in 1| op_84
  op_86{"op 86 · call · 0x000000014170cab5"}
  vn_227 -->|in 0| op_86
  op_86 -->|out| vn_822
  op_88{"op 88 · store · 0x000000014170caba"}
  vn_230 -->|in 0| op_88
  vn_2222 -->|in 1| op_88
  vn_1893 -->|in 2| op_88
  op_90{"op 90 · call · 0x000000014170cac0"}
  vn_237 -->|in 0| op_90
  op_136{"op 136 · return · 0x000000014170cae5"}
  vn_815 -->|in 0| op_136
  vn_856 -->|in 1| op_136
  op_141{"op 141 · == · 0x000000014170cae6"}
  vn_820 -->|in 0| op_141
  vn_371 -->|in 1| op_141
  op_141 -->|out| vn_369
  op_146{"op 146 · goto · 0x000000014170cae9"}
  vn_383 -->|in 0| op_146
  vn_369 -->|in 1| op_146
  op_154{"op 154 · == · 0x000000014170caeb"}
  vn_2194 -->|in 0| op_154
  vn_1902 -->|in 1| op_154
  op_154 -->|out| vn_405
  op_159{"op 159 · goto · 0x000000014170caf0"}
  vn_419 -->|in 0| op_159
  vn_405 -->|in 1| op_159
  op_170{"op 170 · &lt;= · 0x000000014170caf5"}
  vn_818 -->|in 0| op_170
  vn_149 -->|in 1| op_170
  op_170 -->|out| vn_449
  op_172{"op 172 · goto · 0x000000014170caf5"}
  vn_454 -->|in 0| op_172
  vn_449 -->|in 1| op_172
  op_177{"op 177 · &gt;&gt; · 0x000000014170cafa"}
  vn_1015 -->|in 0| op_177
  vn_469 -->|in 1| op_177
  op_177 -->|out| vn_467
  op_179{"op 179 · == · 0x000000014170cafa"}
  vn_467 -->|in 0| op_179
  vn_475 -->|in 1| op_179
  op_179 -->|out| vn_473
  op_184{"op 184 · goto · 0x000000014170cafd"}
  vn_487 -->|in 0| op_184
  vn_473 -->|in 1| op_184
  op_189{"op 189 · != · 0x000000014170caff"}
  vn_1908 -->|in 0| op_189
  vn_1909 -->|in 1| op_189
  op_189 -->|out| vn_499
  op_194{"op 194 · - · 0x000000014170cb03"}
  vn_467 -->|in 0| op_194
  vn_2211 -->|in 1| op_194
  op_194 -->|out| vn_513
  op_200{"op 200 · goto · 0x000000014170cb0a"}
  vn_526 -->|in 0| op_200
  vn_499 -->|in 1| op_200
  op_206{"op 206 · * · 0x000000014170cb11"}
  vn_1027 -->|in 0| op_206
  vn_1210 -->|in 1| op_206
  op_206 -->|out| vn_539
  op_213{"op 213 · + · 0x000000014170cb15"}
  vn_539 -->|in 0| op_213
  vn_2224 -->|in 1| op_213
  op_213 -->|out| vn_2225
  op_221{"op 221 · + · 0x000000014170cb1b"}
  vn_971 -->|in 0| op_221
  vn_581 -->|in 1| op_221
  vn_2198 -->|in 2| op_221
  op_221 -->|out| vn_580
  op_222{"op 222 · load · 0x000000014170cb1b"}
  vn_584 -->|in 0| op_222
  vn_2226 -->|in 1| op_222
  op_222 -->|out| vn_583
  op_224{"op 224 · + · 0x000000014170cb1b"}
  vn_971 -->|in 0| op_224
  vn_1913 -->|in 1| op_224
  vn_2199 -->|in 2| op_224
  op_224 -->|out| vn_588
  op_225{"op 225 · callind · 0x000000014170cb1b"}
  vn_583 -->|in 0| op_225
  vn_1130 -->|in 1| op_225
  vn_558 -->|in 2| op_225
  op_225 -->|out| vn_1915
  op_229{"op 229 · &lt; · 0x000000014170cb1f"}
  vn_1915 -->|in 0| op_229
  vn_2212 -->|in 1| op_229
  op_229 -->|out| vn_599
  op_230{"op 230 · == · 0x000000014170cb1f"}
  vn_1915 -->|in 0| op_230
  vn_604 -->|in 1| op_230
  op_230 -->|out| vn_602
  op_235{"op 235 · goto · 0x000000014170cb21"}
  vn_616 -->|in 0| op_235
  vn_602 -->|in 1| op_235
  op_237{"op 237 · goto · 0x000000014170cb23"}
  vn_620 -->|in 0| op_237
  vn_599 -->|in 1| op_237
  op_241{"op 241 · - · 0x000000014170cb28"}
  vn_2229 -->|in 0| op_241
  vn_1193 -->|in 1| op_241
  op_241 -->|out| vn_2230
  op_248{"op 248 · goto · 0x000000014170cb2b"}
  vn_650 -->|in 0| op_248
  op_259{"op 259 · &lt;= · 0x000000014170cb37"}
  vn_932 -->|in 0| op_259
  vn_1042 -->|in 1| op_259
  op_259 -->|out| vn_679
  op_260{"op 260 · goto · 0x000000014170cb37"}
  vn_682 -->|in 0| op_260
  vn_679 -->|in 1| op_260
  op_263{"op 263 · + · 0x000000014170cb2d"}
  vn_2227 -->|in 0| op_263
  vn_1193 -->|in 1| op_263
  op_263 -->|out| vn_2228
  op_282{"op 282 · == · 0x000000014170cb43"}
  vn_1015 -->|in 0| op_282
  vn_736 -->|in 1| op_282
  op_282 -->|out| vn_734
  op_287{"op 287 · goto · 0x000000014170cb46"}
  vn_748 -->|in 0| op_287
  vn_734 -->|in 1| op_287
  op_290{"op 290 · + · 0x000000014170cb52"}
  vn_971 -->|in 0| op_290
  vn_755 -->|in 1| op_290
  vn_2201 -->|in 2| op_290
  op_290 -->|out| vn_754
  op_291{"op 291 · load · 0x000000014170cb52"}
  vn_758 -->|in 0| op_291
  vn_2223 -->|in 1| op_291
  op_291 -->|out| vn_757
  op_294{"op 294 · callind · 0x000000014170cb52"}
  vn_757 -->|in 0| op_294
  vn_1130 -->|in 1| op_294
  vn_935 -->|in 2| op_294
  op_294 -->|out| vn_1927
  op_299{"op 299 · != · 0x000000014170cb56"}
  vn_1927 -->|in 0| op_299
  vn_778 -->|in 1| op_299
  op_299 -->|out| vn_776
  op_307{"op 307 · goto · 0x000000014170cb58"}
  vn_796 -->|in 0| op_307
  vn_776 -->|in 1| op_307
  op_312{"op 312 · + · 0x000000014170cb1b"}
  vn_954 -->|in 0| op_312
  vn_808 -->|in 1| op_312
  vn_2200 -->|in 2| op_312
  op_312 -->|out| vn_806
  op_330{"op 330 · copy · 0x000000014170cac7"}
  vn_2206 -->|in 0| op_330
  op_330 -->|out| vn_856
  op_347{"op 347 · [] · 0x000000014170cb52"}
  vn_935 -->|in 0| op_347
  vn_922 -->|in 1| op_347
  op_347 -->|out| vn_921
  op_348{"op 348 · [] · 0x000000014170cb1b"}
  vn_935 -->|in 0| op_348
  vn_925 -->|in 1| op_348
  op_348 -->|out| vn_924
  op_351{"op 351 · MULTIEQUAL · 0x000000014170cb34"}
  vn_924 -->|in 0| op_351
  vn_688 -->|in 1| op_351
  op_351 -->|out| vn_932
  op_352{"op 352 · MULTIEQUAL · 0x000000014170caf7"}
  vn_818 -->|in 0| op_352
  vn_932 -->|in 1| op_352
  op_352 -->|out| vn_935
  op_354{"op 354 · MULTIEQUAL · 0x000000014170cb5c"}
  vn_2213 -->|in 0| op_354
  vn_2214 -->|in 1| op_354
  op_354 -->|out| vn_943
  op_357{"op 357 · [] · 0x000000014170cb1b"}
  vn_588 -->|in 0| op_357
  vn_955 -->|in 1| op_357
  op_357 -->|out| vn_954
  op_362{"op 362 · MULTIEQUAL · 0x000000014170caf7"}
  vn_64 -->|in 0| op_362
  vn_806 -->|in 1| op_362
  op_362 -->|out| vn_971
  op_364{"op 364 · [] · 0x000000014170cb1b"}
  vn_467 -->|in 0| op_364
  vn_979 -->|in 1| op_364
  op_364 -->|out| vn_978
  op_372{"op 372 · [] · 0x000000014170cb1b"}
  vn_1027 -->|in 0| op_372
  vn_1005 -->|in 1| op_372
  op_372 -->|out| vn_1004
  op_375{"op 375 · MULTIEQUAL · 0x000000014170cb34"}
  vn_2215 -->|in 0| op_375
  vn_978 -->|in 1| op_375
  op_375 -->|out| vn_1012
  op_376{"op 376 · MULTIEQUAL · 0x000000014170caf7"}
  vn_2216 -->|in 0| op_376
  vn_2217 -->|in 1| op_376
  op_376 -->|out| vn_1015
  op_379{"op 379 · MULTIEQUAL · 0x000000014170cb0e"}
  vn_2218 -->|in 0| op_379
  vn_2219 -->|in 1| op_379
  op_379 -->|out| vn_1027
  op_381{"op 381 · [] · 0x000000014170cb1b"}
  vn_1045 -->|in 0| op_381
  vn_1035 -->|in 1| op_381
  op_381 -->|out| vn_1034
  op_384{"op 384 · MULTIEQUAL · 0x000000014170cb34"}
  vn_630 -->|in 0| op_384
  vn_1034 -->|in 1| op_384
  op_384 -->|out| vn_1042
  op_385{"op 385 · MULTIEQUAL · 0x000000014170caf7"}
  vn_149 -->|in 0| op_385
  vn_1042 -->|in 1| op_385
  op_385 -->|out| vn_1045
  op_403{"op 403 · [] · 0x000000014170cb1b"}
  vn_1130 -->|in 0| op_403
  vn_1114 -->|in 1| op_403
  op_403 -->|out| vn_1113
  op_408{"op 408 · MULTIEQUAL · 0x000000014170caf7"}
  vn_817 -->|in 0| op_408
  vn_1113 -->|in 1| op_408
  op_408 -->|out| vn_1130
  op_424{"op 424 · copy · 0x000000014170cb40"}
  vn_1924 -->|in 0| op_424
  op_424 -->|out| vn_1164
  op_425{"op 425 · [] · 0x000000014170cb52"}
  vn_1164 -->|in 0| op_425
  vn_1167 -->|in 1| op_425
  op_425 -->|out| vn_1166
  op_426{"op 426 · [] · 0x000000014170cb1b"}
  vn_558 -->|in 0| op_426
  vn_1170 -->|in 1| op_426
  op_426 -->|out| vn_1169
  op_433{"op 433 · [] · 0x000000014170cb1b"}
  vn_1210 -->|in 0| op_433
  vn_1194 -->|in 1| op_433
  op_433 -->|out| vn_1193
  op_438{"op 438 · MULTIEQUAL · 0x000000014170caf7"}
  vn_820 -->|in 0| op_438
  vn_1193 -->|in 1| op_438
  op_438 -->|out| vn_1210
  op_618{"op 618 · &amp; · 0x000000014170caff"}
  vn_1015 -->|in 0| op_618
  vn_1907 -->|in 1| op_618
  op_618 -->|out| vn_1908
  op_705{"op 705 · -&gt; · 0x000000014170ca8d"}
  vn_1832 -->|in 0| op_705
  vn_2196 -->|in 1| op_705
  op_705 -->|out| vn_64
  op_706{"op 706 · copy · 0x000000014170cac7"}
  vn_943 -->|in 0| op_706
  op_706 -->|out| vn_2202
  op_707{"op 707 · return · 0x000000014170cae5"}
  vn_2203 -->|in 0| op_707
  vn_2202 -->|in 1| op_707
  op_708{"op 708 · copy · 0x000000014170cac7"}
  vn_1169 -->|in 0| op_708
  op_708 -->|out| vn_2204
  op_709{"op 709 · return · 0x000000014170cae5"}
  vn_2205 -->|in 0| op_709
  vn_2204 -->|in 1| op_709
  op_710{"op 710 · copy · 0x000000014170cac7"}
  vn_2208 -->|in 0| op_710
  op_710 -->|out| vn_2207
  op_711{"op 711 · return · 0x000000014170cae5"}
  vn_2209 -->|in 0| op_711
  vn_2207 -->|in 1| op_711
  op_712{"op 712 · copy · 0x000000014170cb58"}
  vn_921 -->|in 0| op_712
  op_712 -->|out| vn_2213
  op_713{"op 713 · copy · 0x000000014170cb58"}
  vn_1166 -->|in 0| op_713
  op_713 -->|out| vn_2214
  op_714{"op 714 · copy · 0x000000014170cb2b"}
  vn_1004 -->|in 0| op_714
  op_714 -->|out| vn_2215
  op_715{"op 715 · copy · 0x000000014170caf5"}
  vn_819 -->|in 0| op_715
  op_715 -->|out| vn_2216
  op_716{"op 716 · copy · 0x000000014170cb37"}
  vn_1012 -->|in 0| op_716
  op_716 -->|out| vn_2217
  op_717{"op 717 · copy · 0x000000014170cb0a"}
  vn_513 -->|in 0| op_717
  op_717 -->|out| vn_2218
  op_718{"op 718 · copy · 0x000000014170cb0a"}
  vn_467 -->|in 0| op_718
  op_718 -->|out| vn_2219
  op_719{"op 719 · (cast) · 0x000000014170caa8"}
  vn_818 -->|in 0| op_719
  op_719 -->|out| vn_2220
  op_720{"op 720 · (cast) · 0x000000014170caa8"}
  vn_2221 -->|in 0| op_720
  op_720 -->|out| vn_149
  op_721{"op 721 · (cast) · 0x000000014170caba"}
  vn_822 -->|in 0| op_721
  op_721 -->|out| vn_2222
  op_722{"op 722 · (cast) · 0x000000014170cb52"}
  vn_754 -->|in 0| op_722
  op_722 -->|out| vn_2223
  op_723{"op 723 · (cast) · 0x000000014170cb15"}
  vn_935 -->|in 0| op_723
  op_723 -->|out| vn_2224
  op_724{"op 724 · (cast) · 0x000000014170cb15"}
  vn_2225 -->|in 0| op_724
  op_724 -->|out| vn_558
  op_725{"op 725 · (cast) · 0x000000014170cb1b"}
  vn_580 -->|in 0| op_725
  op_725 -->|out| vn_2226
  op_726{"op 726 · (cast) · 0x000000014170cb2d"}
  vn_1169 -->|in 0| op_726
  op_726 -->|out| vn_2227
  op_727{"op 727 · (cast) · 0x000000014170cb2d"}
  vn_2228 -->|in 0| op_727
  op_727 -->|out| vn_688
  op_728{"op 728 · (cast) · 0x000000014170cb28"}
  vn_1169 -->|in 0| op_728
  op_728 -->|out| vn_2229
  op_729{"op 729 · (cast) · 0x000000014170cb28"}
  vn_2230 -->|in 0| op_729
  op_729 -->|out| vn_630
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_64 varnode
  class vn_84 varnode
  class vn_130 varnode
  class vn_149 varnode
  class vn_179 varnode
  class vn_181 varnode
  class vn_195 varnode
  class vn_207 varnode
  class vn_209 varnode
  class vn_221 varnode
  class vn_227 varnode
  class vn_230 varnode
  class vn_237 varnode
  class vn_369 varnode
  class vn_371 varnode
  class vn_383 varnode
  class vn_405 varnode
  class vn_419 varnode
  class vn_449 varnode
  class vn_454 varnode
  class vn_467 varnode
  class vn_469 varnode
  class vn_473 varnode
  class vn_475 varnode
  class vn_487 varnode
  class vn_499 varnode
  class vn_513 varnode
  class vn_526 varnode
  class vn_539 varnode
  class vn_558 varnode
  class vn_580 varnode
  class vn_581 varnode
  class vn_583 varnode
  class vn_584 varnode
  class vn_588 varnode
  class vn_599 varnode
  class vn_602 varnode
  class vn_604 varnode
  class vn_616 varnode
  class vn_620 varnode
  class vn_630 varnode
  class vn_650 varnode
  class vn_679 varnode
  class vn_682 varnode
  class vn_688 varnode
  class vn_734 varnode
  class vn_736 varnode
  class vn_748 varnode
  class vn_754 varnode
  class vn_755 varnode
  class vn_757 varnode
  class vn_758 varnode
  class vn_776 varnode
  class vn_778 varnode
  class vn_796 varnode
  class vn_806 varnode
  class vn_808 varnode
  class vn_815 varnode
  class vn_817 varnode
  class vn_818 varnode
  class vn_819 varnode
  class vn_820 varnode
  class vn_821 varnode
  class vn_822 varnode
  class vn_856 varnode
  class vn_921 varnode
  class vn_922 varnode
  class vn_924 varnode
  class vn_925 varnode
  class vn_932 varnode
  class vn_935 varnode
  class vn_943 varnode
  class vn_954 varnode
  class vn_955 varnode
  class vn_971 varnode
  class vn_978 varnode
  class vn_979 varnode
  class vn_1004 varnode
  class vn_1005 varnode
  class vn_1012 varnode
  class vn_1015 varnode
  class vn_1027 varnode
  class vn_1034 varnode
  class vn_1035 varnode
  class vn_1042 varnode
  class vn_1045 varnode
  class vn_1113 varnode
  class vn_1114 varnode
  class vn_1130 varnode
  class vn_1164 varnode
  class vn_1166 varnode
  class vn_1167 varnode
  class vn_1169 varnode
  class vn_1170 varnode
  class vn_1193 varnode
  class vn_1194 varnode
  class vn_1210 varnode
  class vn_1832 varnode
  class vn_1893 varnode
  class vn_1902 varnode
  class vn_1907 varnode
  class vn_1908 varnode
  class vn_1909 varnode
  class vn_1913 varnode
  class vn_1915 varnode
  class vn_1924 varnode
  class vn_1927 varnode
  class vn_2194 varnode
  class vn_2196 varnode
  class vn_2198 varnode
  class vn_2199 varnode
  class vn_2200 varnode
  class vn_2201 varnode
  class vn_2202 varnode
  class vn_2203 varnode
  class vn_2204 varnode
  class vn_2205 varnode
  class vn_2206 varnode
  class vn_2207 varnode
  class vn_2208 varnode
  class vn_2209 varnode
  class vn_2210 varnode
  class vn_2211 varnode
  class vn_2212 varnode
  class vn_2213 varnode
  class vn_2214 varnode
  class vn_2215 varnode
  class vn_2216 varnode
  class vn_2217 varnode
  class vn_2218 varnode
  class vn_2219 varnode
  class vn_2220 varnode
  class vn_2221 varnode
  class vn_2222 varnode
  class vn_2223 varnode
  class vn_2224 varnode
  class vn_2225 varnode
  class vn_2226 varnode
  class vn_2227 varnode
  class vn_2228 varnode
  class vn_2229 varnode
  class vn_2230 varnode
  class op_31 operation
  class op_50 operation
  class op_57 operation
  class op_68 operation
  class op_74 operation
  class op_79 operation
  class op_84 operation
  class op_86 operation
  class op_88 operation
  class op_90 operation
  class op_136 operation
  class op_141 operation
  class op_146 operation
  class op_154 operation
  class op_159 operation
  class op_170 operation
  class op_172 operation
  class op_177 operation
  class op_179 operation
  class op_184 operation
  class op_189 operation
  class op_194 operation
  class op_200 operation
  class op_206 operation
  class op_213 operation
  class op_221 operation
  class op_222 operation
  class op_224 operation
  class op_225 operation
  class op_229 operation
  class op_230 operation
  class op_235 operation
  class op_237 operation
  class op_241 operation
  class op_248 operation
  class op_259 operation
  class op_260 operation
  class op_263 operation
  class op_282 operation
  class op_287 operation
  class op_290 operation
  class op_291 operation
  class op_294 operation
  class op_299 operation
  class op_307 operation
  class op_312 operation
  class op_330 operation
  class op_347 operation
  class op_348 operation
  class op_351 operation
  class op_352 operation
  class op_354 operation
  class op_357 operation
  class op_362 operation
  class op_364 operation
  class op_372 operation
  class op_375 operation
  class op_376 operation
  class op_379 operation
  class op_381 operation
  class op_384 operation
  class op_385 operation
  class op_403 operation
  class op_408 operation
  class op_424 operation
  class op_425 operation
  class op_426 operation
  class op_433 operation
  class op_438 operation
  class op_618 operation
  class op_705 operation
  class op_706 operation
  class op_707 operation
  class op_708 operation
  class op_709 operation
  class op_710 operation
  class op_711 operation
  class op_712 operation
  class op_713 operation
  class op_714 operation
  class op_715 operation
  class op_716 operation
  class op_717 operation
  class op_718 operation
  class op_719 operation
  class op_720 operation
  class op_721 operation
  class op_722 operation
  class op_723 operation
  class op_724 operation
  class op_725 operation
  class op_726 operation
  class op_727 operation
  class op_728 operation
  class op_729 operation
```

- **Operations:** 95
- **Varnodes:** 142

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 31 | `0x000000014170ca91` | `-` | 0 | v819, v2210 | v84 |
| 50 | `0x000000014170caa4` | `*` | 0 | v84, v820 | v130 |
| 57 | `0x000000014170caa8` | `+` | 0 | v130, v2220 | v2221 |
| 68 | `0x000000014170caab` | `==` | 0 | v818, v181 | v179 |
| 74 | `0x000000014170caae` | `goto` | 0 | v195, v179 | _none_ |
| 79 | `0x000000014170cab0` | `!=` | 1 | v819, v209 | v207 |
| 84 | `0x000000014170cab3` | `goto` | 1 | v221, v207 | _none_ |
| 86 | `0x000000014170cab5` | `call` | 4 | v227 | v822 |
| 88 | `0x000000014170caba` | `store` | 4 | v230, v2222, v1893 | _none_ |
| 90 | `0x000000014170cac0` | `call` | 4 | v237 | _none_ |
| 136 | `0x000000014170cae5` | `return` | 20 | v815, v856 | _none_ |
| 141 | `0x000000014170cae6` | `==` | 2 | v820, v371 | v369 |
| 146 | `0x000000014170cae9` | `goto` | 2 | v383, v369 | _none_ |
| 154 | `0x000000014170caeb` | `==` | 3 | v2194, v1902 | v405 |
| 159 | `0x000000014170caf0` | `goto` | 3 | v419, v405 | _none_ |
| 170 | `0x000000014170caf5` | `<=` | 5 | v818, v149 | v449 |
| 172 | `0x000000014170caf5` | `goto` | 5 | v454, v449 | _none_ |
| 177 | `0x000000014170cafa` | `>>` | 6 | v1015, v469 | v467 |
| 179 | `0x000000014170cafa` | `==` | 6 | v467, v475 | v473 |
| 184 | `0x000000014170cafd` | `goto` | 6 | v487, v473 | _none_ |
| 189 | `0x000000014170caff` | `!=` | 12 | v1908, v1909 | v499 |
| 194 | `0x000000014170cb03` | `-` | 12 | v467, v2211 | v513 |
| 200 | `0x000000014170cb0a` | `goto` | 12 | v526, v499 | _none_ |
| 206 | `0x000000014170cb11` | `*` | 14 | v1027, v1210 | v539 |
| 213 | `0x000000014170cb15` | `+` | 14 | v539, v2224 | v2225 |
| 221 | `0x000000014170cb1b` | `+` | 14 | v971, v581, v2198 | v580 |
| 222 | `0x000000014170cb1b` | `load` | 14 | v584, v2226 | v583 |
| 224 | `0x000000014170cb1b` | `+` | 14 | v971, v1913, v2199 | v588 |
| 225 | `0x000000014170cb1b` | `callind` | 14 | v583, v1130, v558 | v1915 |
| 229 | `0x000000014170cb1f` | `<` | 14 | v1915, v2212 | v599 |
| 230 | `0x000000014170cb1f` | `==` | 14 | v1915, v604 | v602 |
| 235 | `0x000000014170cb21` | `goto` | 14 | v616, v602 | _none_ |
| 237 | `0x000000014170cb23` | `goto` | 16 | v620, v599 | _none_ |
| 241 | `0x000000014170cb28` | `-` | 18 | v2229, v1193 | v2230 |
| 248 | `0x000000014170cb2b` | `goto` | 18 | v650 | _none_ |
| 259 | `0x000000014170cb37` | `<=` | 19 | v932, v1042 | v679 |
| 260 | `0x000000014170cb37` | `goto` | 19 | v682, v679 | _none_ |
| 263 | `0x000000014170cb2d` | `+` | 17 | v2227, v1193 | v2228 |
| 282 | `0x000000014170cb43` | `==` | 7 | v1015, v736 | v734 |
| 287 | `0x000000014170cb46` | `goto` | 7 | v748, v734 | _none_ |
| 290 | `0x000000014170cb52` | `+` | 8 | v971, v755, v2201 | v754 |
| 291 | `0x000000014170cb52` | `load` | 8 | v758, v2223 | v757 |
| 294 | `0x000000014170cb52` | `callind` | 8 | v757, v1130, v935 | v1927 |
| 299 | `0x000000014170cb56` | `!=` | 8 | v1927, v778 | v776 |
| 307 | `0x000000014170cb58` | `goto` | 8 | v796, v776 | _none_ |
| 312 | `0x000000014170cb1b` | `+` | 14 | v954, v808, v2200 | v806 |
| 330 | `0x000000014170cac7` | `copy` | 20 | v2206 | v856 |
| 347 | `0x000000014170cb52` | `[]` | 8 | v935, v922 | v921 |
| 348 | `0x000000014170cb1b` | `[]` | 14 | v935, v925 | v924 |
| 351 | `0x000000014170cb34` | `MULTIEQUAL` | 19 | v924, v688 (0<-b18/out0/in0, 1<-b17/out0/in1) | v932 |
| 352 | `0x000000014170caf7` | `MULTIEQUAL` | 6 | v818, v932 (0<-b5/out1/in0, 1<-b19/out1/in1) | v935 |
| 354 | `0x000000014170cb5c` | `MULTIEQUAL` | 10 | v2213, v2214 (0<-b8/out0/in0, 1<-b9/out0/in1) | v943 |
| 357 | `0x000000014170cb1b` | `[]` | 14 | v588, v955 | v954 |
| 362 | `0x000000014170caf7` | `MULTIEQUAL` | 6 | v64, v806 (0<-b5/out1/in0, 1<-b19/out1/in1) | v971 |
| 364 | `0x000000014170cb1b` | `[]` | 14 | v467, v979 | v978 |
| 372 | `0x000000014170cb1b` | `[]` | 14 | v1027, v1005 | v1004 |
| 375 | `0x000000014170cb34` | `MULTIEQUAL` | 19 | v2215, v978 (0<-b18/out0/in0, 1<-b17/out0/in1) | v1012 |
| 376 | `0x000000014170caf7` | `MULTIEQUAL` | 6 | v2216, v2217 (0<-b5/out1/in0, 1<-b19/out1/in1) | v1015 |
| 379 | `0x000000014170cb0e` | `MULTIEQUAL` | 14 | v2218, v2219 (0<-b12/out0/in0, 1<-b13/out0/in1) | v1027 |
| 381 | `0x000000014170cb1b` | `[]` | 14 | v1045, v1035 | v1034 |
| 384 | `0x000000014170cb34` | `MULTIEQUAL` | 19 | v630, v1034 (0<-b18/out0/in0, 1<-b17/out0/in1) | v1042 |
| 385 | `0x000000014170caf7` | `MULTIEQUAL` | 6 | v149, v1042 (0<-b5/out1/in0, 1<-b19/out1/in1) | v1045 |
| 403 | `0x000000014170cb1b` | `[]` | 14 | v1130, v1114 | v1113 |
| 408 | `0x000000014170caf7` | `MULTIEQUAL` | 6 | v817, v1113 (0<-b5/out1/in0, 1<-b19/out1/in1) | v1130 |
| 424 | `0x000000014170cb40` | `copy` | 7 | v1924 | v1164 |
| 425 | `0x000000014170cb52` | `[]` | 8 | v1164, v1167 | v1166 |
| 426 | `0x000000014170cb1b` | `[]` | 14 | v558, v1170 | v1169 |
| 433 | `0x000000014170cb1b` | `[]` | 14 | v1210, v1194 | v1193 |
| 438 | `0x000000014170caf7` | `MULTIEQUAL` | 6 | v820, v1193 (0<-b5/out1/in0, 1<-b19/out1/in1) | v1210 |
| 618 | `0x000000014170caff` | `&` | 12 | v1015, v1907 | v1908 |
| 705 | `0x000000014170ca8d` | `->` | 0 | v1832, v2196 | v64 |
| 706 | `0x000000014170cac7` | `copy` | 10 | v943 | v2202 |
| 707 | `0x000000014170cae5` | `return` | 10 | v2203, v2202 | _none_ |
| 708 | `0x000000014170cac7` | `copy` | 15 | v1169 | v2204 |
| 709 | `0x000000014170cae5` | `return` | 15 | v2205, v2204 | _none_ |
| 710 | `0x000000014170cac7` | `copy` | 11 | v2208 | v2207 |
| 711 | `0x000000014170cae5` | `return` | 11 | v2209, v2207 | _none_ |
| 712 | `0x000000014170cb58` | `copy` | 8 | v921 | v2213 |
| 713 | `0x000000014170cb58` | `copy` | 9 | v1166 | v2214 |
| 714 | `0x000000014170cb2b` | `copy` | 18 | v1004 | v2215 |
| 715 | `0x000000014170caf5` | `copy` | 5 | v819 | v2216 |
| 716 | `0x000000014170cb37` | `copy` | 19 | v1012 | v2217 |
| 717 | `0x000000014170cb0a` | `copy` | 12 | v513 | v2218 |
| 718 | `0x000000014170cb0a` | `copy` | 13 | v467 | v2219 |
| 719 | `0x000000014170caa8` | `(cast)` | 0 | v818 | v2220 |
| 720 | `0x000000014170caa8` | `(cast)` | 0 | v2221 | v149 |
| 721 | `0x000000014170caba` | `(cast)` | 4 | v822 | v2222 |
| 722 | `0x000000014170cb52` | `(cast)` | 8 | v754 | v2223 |
| 723 | `0x000000014170cb15` | `(cast)` | 14 | v935 | v2224 |
| 724 | `0x000000014170cb15` | `(cast)` | 14 | v2225 | v558 |
| 725 | `0x000000014170cb1b` | `(cast)` | 14 | v580 | v2226 |
| 726 | `0x000000014170cb2d` | `(cast)` | 17 | v1169 | v2227 |
| 727 | `0x000000014170cb2d` | `(cast)` | 17 | v2228 | v688 |
| 728 | `0x000000014170cb28` | `(cast)` | 18 | v1169 | v2229 |
| 729 | `0x000000014170cb28` | `(cast)` | 18 | v2230 | v630 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v64 | `register:0x0000000000000020` | 8 bytes | pxVar4 | 705 |
| v84 | `unique:0x0000000000008f00` | 8 bytes | _temporary / unnamed_ | 31 |
| v130 | `register:0x0000000000000038` | 8 bytes | _temporary / unnamed_ | 50 |
| v149 | `register:0x0000000000000038` | 8 bytes | pvVar7 | 720 |
| v179 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 68 |
| v181 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v195 | `ram:0x000000014170cae6` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v207 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 79 |
| v209 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v221 | `ram:0x000000014170cae6` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v227 | `fspec:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v230 | `const:native_object_2` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v237 | `fspec:native_object_3` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v369 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 141 |
| v371 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v383 | `ram:0x000000014170cab5` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v405 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 154 |
| v419 | `ram:0x000000014170cab5` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v449 | `unique:0x0000000000025200` | 1 bytes | _temporary / unnamed_ | 170 |
| v454 | `ram:0x000000014170cac5` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v467 | `register:0x0000000000000028` | 8 bytes | uVar5 | 177 |
| v469 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v473 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 179 |
| v475 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v487 | `ram:0x000000014170cb40` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v499 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 189 |
| v513 | `unique:0x0000000000008f00` | 8 bytes | _temporary / unnamed_ | 194 |
| v526 | `ram:0x000000014170cb0e` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v539 | `register:0x00000000000000b0` | 8 bytes | _temporary / unnamed_ | 206 |
| v558 | `register:0x00000000000000b0` | 8 bytes | pvVar8 | 724 |
| v580 | `unique:0x0000000000009d00` | 8 bytes | _temporary / unnamed_ | 221 |
| v581 | `const:0x0000000000000060` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v583 | `unique:0x0000000000023e00` | 8 bytes | _temporary / unnamed_ | 222 |
| v584 | `const:native_object_2` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v588 | `register:0x0000000000000020` | 8 bytes | pxVar3 | 224 |
| v599 | `register:0x0000000000000207` | 1 bytes | _temporary / unnamed_ | 229 |
| v602 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 230 |
| v604 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v616 | `ram:0x000000014170cb3b` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v620 | `ram:0x000000014170cb2d` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v630 | `register:0x0000000000000038` | 8 bytes | pvVar7 | 729 |
| v650 | `ram:0x000000014170cb34` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v679 | `unique:0x0000000000025100` | 1 bytes | _temporary / unnamed_ | 259 |
| v682 | `ram:0x000000014170caf7` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v688 | `unique:0x0000000000009500` | 8 bytes | _Base | 727 |
| v734 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 282 |
| v736 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v748 | `ram:0x000000014170cac5` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v754 | `unique:0x0000000000009d00` | 8 bytes | _temporary / unnamed_ | 290 |
| v755 | `const:0x0000000000000060` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v757 | `unique:0x0000000000023e00` | 8 bytes | _temporary / unnamed_ | 291 |
| v758 | `const:native_object_2` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v776 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 299 |
| v778 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v796 | `ram:0x000000014170cb5c` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v806 | `register:0x0000000000000020` | 8 bytes | pxVar4 | 312 |
| v808 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v815 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v817 | `register:0x0000000000000008` | 8 bytes | _Key | _input / undefined_ |
| v818 | `register:0x0000000000000010` | 8 bytes | _Base | _input / undefined_ |
| v819 | `register:0x0000000000000080` | 8 bytes | _NumOfElements | _input / undefined_ |
| v820 | `register:0x0000000000000088` | 8 bytes | _SizeOfElements | _input / undefined_ |
| v821 | `stack:0x0000000000000060` | 8 bytes | _PtFuncCompare | _input / undefined_ |
| v822 | `register:0x0000000000000000` | 8 bytes | puVar2 | 86 |
| v856 | `register:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | 330 |
| v921 | `register:0x0000000000000018` | 8 bytes | _Base | 347 |
| v922 | `iop:native_object_4` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v924 | `register:0x0000000000000018` | 8 bytes | _Base | 348 |
| v925 | `iop:native_object_5` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v932 | `register:0x0000000000000018` | 8 bytes | _Base | 351 |
| v935 | `register:0x0000000000000018` | 8 bytes | _Base | 352 |
| v943 | `register:0x0000000000000018` | 8 bytes | _Base | 354 |
| v954 | `register:0x0000000000000020` | 8 bytes | pxVar3 | 357 |
| v955 | `iop:native_object_5` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v971 | `register:0x0000000000000020` | 8 bytes | pxVar4 | 362 |
| v978 | `register:0x0000000000000028` | 8 bytes | uVar5 | 364 |
| v979 | `iop:native_object_5` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1004 | `register:0x0000000000000030` | 8 bytes | uVar6 | 372 |
| v1005 | `iop:native_object_5` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1012 | `register:0x0000000000000030` | 8 bytes | uVar5 | 375 |
| v1015 | `register:0x0000000000000030` | 8 bytes | _NumOfElements | 376 |
| v1027 | `register:0x0000000000000030` | 8 bytes | uVar6 | 379 |
| v1034 | `register:0x0000000000000038` | 8 bytes | pvVar7 | 381 |
| v1035 | `iop:native_object_5` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1042 | `register:0x0000000000000038` | 8 bytes | pvVar7 | 384 |
| v1045 | `register:0x0000000000000038` | 8 bytes | pvVar7 | 385 |
| v1113 | `register:0x00000000000000a8` | 8 bytes | _Key | 403 |
| v1114 | `iop:native_object_5` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1130 | `register:0x00000000000000a8` | 8 bytes | _Key | 408 |
| v1164 | `register:0x00000000000000b0` | 8 bytes | pvVar7 | 424 |
| v1166 | `register:0x00000000000000b0` | 8 bytes | pvVar7 | 425 |
| v1167 | `iop:native_object_4` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1169 | `register:0x00000000000000b0` | 8 bytes | pvVar8 | 426 |
| v1170 | `iop:native_object_5` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1193 | `register:0x00000000000000b8` | 8 bytes | _SizeOfElements | 433 |
| v1194 | `iop:native_object_5` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1210 | `register:0x00000000000000b8` | 8 bytes | _SizeOfElements | 438 |
| v1832 | `register:0x0000000000000020` | 8 bytes | in_RSP | _input / undefined_ |
| v1893 | `const:0x0000000000000016` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1902 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1907 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1908 | `unique:0x0000000010000030` | 8 bytes | _temporary / unnamed_ | 618 |
| v1909 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1913 | `const:0xfffffffffffffff8` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1915 | `register:0x0000000000000000` | 4 bytes | iVar1 | 225 |
| v1924 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1927 | `register:0x0000000000000000` | 4 bytes | iVar1 | 294 |
| v2194 | `stack:0x0000000000000028` | 8 bytes | in_stack_00000028 | _input / undefined_ |
| v2196 | `const:0xffffffffffffffc8` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v2198 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v2199 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v2200 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v2201 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v2202 | `register:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | 706 |
| v2203 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v2204 | `register:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | 708 |
| v2205 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v2206 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v2207 | `register:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | 710 |
| v2208 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v2209 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v2210 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v2211 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v2212 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v2213 | `unique:0x0000000010000058` | 8 bytes | _Base | 712 |
| v2214 | `unique:0x0000000010000060` | 8 bytes | _Base | 713 |
| v2215 | `unique:0x0000000010000068` | 8 bytes | uVar5 | 714 |
| v2216 | `unique:0x0000000010000070` | 8 bytes | _NumOfElements | 715 |
| v2217 | `unique:0x0000000010000078` | 8 bytes | _NumOfElements | 716 |
| v2218 | `unique:0x0000000010000080` | 8 bytes | uVar6 | 717 |
| v2219 | `unique:0x0000000010000088` | 8 bytes | uVar6 | 718 |
| v2220 | `unique:0x0000000010000090` | 8 bytes | _temporary / unnamed_ | 719 |
| v2221 | `unique:0x0000000010000098` | 8 bytes | _temporary / unnamed_ | 57 |
| v2222 | `unique:0x00000000100000a0` | 8 bytes | _temporary / unnamed_ | 721 |
| v2223 | `unique:0x00000000100000a8` | 8 bytes | _temporary / unnamed_ | 722 |
| v2224 | `unique:0x00000000100000b0` | 8 bytes | _temporary / unnamed_ | 723 |
| v2225 | `unique:0x00000000100000b8` | 8 bytes | _temporary / unnamed_ | 213 |
| v2226 | `unique:0x00000000100000c0` | 8 bytes | _temporary / unnamed_ | 725 |
| v2227 | `unique:0x00000000100000c8` | 8 bytes | _temporary / unnamed_ | 726 |
| v2228 | `unique:0x00000000100000d0` | 8 bytes | _temporary / unnamed_ | 263 |
| v2229 | `unique:0x00000000100000d8` | 8 bytes | _temporary / unnamed_ | 728 |
| v2230 | `unique:0x00000000100000e0` | 8 bytes | _temporary / unnamed_ | 241 |

#### Native High P-Code listing

```text
bool = %0x00000206:1(0x00014170caab:44) implied (consumed=0xff) (internal=<native-object-address>) (create=0xb3)
bool = %0x00000206:1(0x00014170cab0:4f) implied (consumed=0xff) (internal=<native-object-address>) (create=0xcf)
bool = %0x00000206:1(0x00014170cae6:8d) implied (consumed=0xff) (internal=<native-object-address>) (create=0x171)
bool = %0x00000206:1(0x00014170caeb:9a) implied (consumed=0xff) (internal=<native-object-address>) (create=0x195)
bool = %0x00000206:1(0x00014170cafa:b3) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1d9)
bool = %0x00000206:1(0x00014170caff:bd) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1f3)
bool = %0x00000206:1(0x00014170cb1f:e6) implied (consumed=0xff) (internal=<native-object-address>) (create=0x25a)
bool = %0x00000206:1(0x00014170cb43:11a) implied (consumed=0xff) (internal=<native-object-address>) (create=0x2de)
bool = %0x00000206:1(0x00014170cb56:12b) implied (consumed=0xff) (internal=<native-object-address>) (create=0x308)
bool = %0x00000207:1(0x00014170cb1f:e5) implied (consumed=0xff) (internal=<native-object-address>) (create=0x257)
bool = u0x00025100:1(0x00014170cb37:103) implied (consumed=0xff) (internal=<native-object-address>) (create=0x2a7)
bool = u0x00025200:1(0x00014170caf5:aa) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1c1)
code() * * = u0x100000a8(0x00014170cb52:2d2) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8af)
code() * * = u0x100000c0(0x00014170cb1b:2d5) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8b2)
code() * = u0x00023e00(0x00014170cb1b:de) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x247)
code() * = u0x00023e00(0x00014170cb52:123) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2f5)
code() = r0x00014170cab5:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x17f)
code() = r0x00014170cab5:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x1a3)
code() = r0x00014170cac5:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x1c6)
code() = r0x00014170cac5:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x2ec)
code() = r0x00014170cae6:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xc3)
code() = r0x00014170cae6:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xdd)
code() = r0x00014170caf7:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x2aa)
code() = r0x00014170cb0e:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x20e)
code() = r0x00014170cb2d:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x26c)
code() = r0x00014170cb34:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x28a)
code() = r0x00014170cb3b:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x268)
code() = r0x00014170cb40:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x1e7)
code() = r0x00014170cb5c:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x31c)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x25c)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x30a)
int4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a4)
int4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1d5)
int4 = RAX:4(0x00014170cb1b:e1) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x77b)
int4 = RAX:4(0x00014170cb52:126) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x787)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x76e)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x896)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x897)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x898)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x899)
int8 = #0x60 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x245)
int8 = #0x60 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2f3)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x328)
int8 = #0xffffffffffffffc8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x894)
int8 = #0xfffffffffffffff8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x779)
int8 = s0x00000028(i) tied mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x892)
int8 = u0x10000090(0x00014170caa8:2cf) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8ac)
int8 = u0x100000b0(0x00014170cb15:2d3) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8b0)
int8 = u0x100000c8(0x00014170cb2d:2d6) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8b3)
int8 = u0x100000d8(0x00014170cb28:2d8) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8b5)
size_t = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x173)
size_t = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd1)
size_t = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a2)
size_t = %0x00000038(0x00014170caa4:32) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x82)
size_t = %0x000000b8(0x00014170caf7:1b6) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4ba)
size_t = %0x000000b8(0x00014170cb1b:1b1) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4a9)
size_t = R8(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x333)
size_t = R9(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x334)
size_t = u0x00008f00(0x00014170ca91:1f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x54)
size_t = u0x10000030(0x00014170caff:26a) implied (consumed=0x1) (internal=<native-object-address>) (create=0x774)
size_t = u0x10000070(0x00014170caf5:2cb) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a8)
size_t = u0x10000098(0x00014170caa8:39) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8ad)
size_t = u0x100000d0(0x00014170cb2d:107) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8b4)
size_t = u0x100000e0(0x00014170cb28:f1) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8b6)
uint8 = #0x0 (consumed=0x1) (internal=<native-object-address>) (create=0x775)
uint8 = #0x0 (consumed=0x7fffffffffffffff) (internal=<native-object-address>) (create=0x1db)
uint8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2e0)
uint8 = #0x1 (consumed=0x1) (internal=<native-object-address>) (create=0x773)
uint8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a3)
uint8 = %0x00000028(0x00014170cafa:b1) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d3)
uint8 = %0x00000028(0x00014170cb1b:16c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3d2)
uint8 = %0x00000030(0x00014170caf7:178) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3f7)
uint8 = %0x00000030(0x00014170cb0e:17b) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x403)
uint8 = %0x00000030(0x00014170cb1b:174) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3ec)
uint8 = %0x00000030(0x00014170cb34:177) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3f4)
uint8 = %0x000000b0(0x00014170cb11:ce) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x21b)
uint8 = u0x00008f00(0x00014170cb03:c2) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x201)
uint8 = u0x10000068(0x00014170cb2b:2ca) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a7)
uint8 = u0x10000078(0x00014170cb37:2cc) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a9)
uint8 = u0x10000080(0x00014170cb0a:2cd) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8aa)
uint8 = u0x10000088(0x00014170cb0a:2ce) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8ab)
uint8 = u0x100000b8(0x00014170cb15:d5) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8b1)
ulong * = RAX(0x00014170cab5:56) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x336)
unkbyte0 * = RSP(i) mapped tlock base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x728)
void * = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x784)
void * = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb5)
void * = %0x00000038(0x00014170caa8:2d0) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x95)
void * = %0x00000038(0x00014170caf7:181) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x415)
void * = %0x00000038(0x00014170cb1b:17d) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x40a)
void * = %0x00000038(0x00014170cb28:2d9) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x276)
void * = %0x00000038(0x00014170cb34:180) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x412)
void * = %0x000000a8(0x00014170caf7:198) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x46a)
void * = %0x000000a8(0x00014170cb1b:193) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x459)
void * = %0x000000b0(0x00014170cb15:2d4) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x22e)
void * = %0x000000b0(0x00014170cb1b:1aa) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x491)
void * = %0x000000b0(0x00014170cb40:1a8) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x48c)
void * = %0x000000b0(0x00014170cb52:1a9) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x48e)
void * = RAX(0x00014170cac7:2c2) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x89a)
void * = RAX(0x00014170cac7:2c4) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x89c)
void * = RBX(0x00014170caf7:160) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3a7)
void * = RBX(0x00014170cb1b:15c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x39c)
void * = RBX(0x00014170cb34:15f) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3a4)
void * = RBX(0x00014170cb52:15b) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x399)
void * = RBX(0x00014170cb5c:162) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3af)
void * = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x331)
void * = RDX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x332)
void * = s0x00000060(i) tied mapped tlock nlock (consumed=0x0) (internal=<native-object-address>) (create=0x335)
void * = u0x00009500(0x00014170cb2d:2d7) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2b0)
void * = u0x10000058(0x00014170cb58:2c8) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a5)
void * = u0x10000060(0x00014170cb58:2c9) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a6)
xunknown1 * = RSP(0x00014170ca8d:2c1) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x40)
xunknown1 * = RSP(0x00014170caf7:16a) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3cb)
xunknown1 * = RSP(0x00014170cb1b:138) mapped base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x326)
xunknown1 * = RSP(0x00014170cb1b:165) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3ba)
xunknown1 * = RSP(0x00014170cb1b:e0) mapped base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x24c)
xunknown1 * = u0x00009d00(0x00014170cb1b:dd) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x244)
xunknown1 * = u0x00009d00(0x00014170cb52:122) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2f2)
xunknown4 * = u0x100000a0(0x00014170caba:2d1) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8ae)
xunknown4 = #0x16:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x765)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x32f)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x89b)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x89d)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x89e)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a0)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a1)
xunknown8 = #native_object_2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x248)
xunknown8 = #native_object_2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2f6)
xunknown8 = #native_object_2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe6)
xunknown8 = RAX(0x00014170cac7:14a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x358)
xunknown8 = RAX(0x00014170cac7:2c6) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x89f)
xunknown8 = fFUN_141715f74(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xed)
xunknown8 = f__doserrno(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe3)
xunknown8 = i0x00014170cb1b:e1(free) (consumed=0x0) (internal=<native-object-address>) (create=0x39d)
xunknown8 = i0x00014170cb1b:e1(free) (consumed=0x0) (internal=<native-object-address>) (create=0x3bb)
xunknown8 = i0x00014170cb1b:e1(free) (consumed=0x0) (internal=<native-object-address>) (create=0x3d3)
xunknown8 = i0x00014170cb1b:e1(free) (consumed=0x0) (internal=<native-object-address>) (create=0x3ed)
xunknown8 = i0x00014170cb1b:e1(free) (consumed=0x0) (internal=<native-object-address>) (create=0x40b)
xunknown8 = i0x00014170cb1b:e1(free) (consumed=0x0) (internal=<native-object-address>) (create=0x45a)
xunknown8 = i0x00014170cb1b:e1(free) (consumed=0x0) (internal=<native-object-address>) (create=0x492)
xunknown8 = i0x00014170cb1b:e1(free) (consumed=0x0) (internal=<native-object-address>) (create=0x4aa)
xunknown8 = i0x00014170cb52:126(free) (consumed=0x0) (internal=<native-object-address>) (create=0x39a)
xunknown8 = i0x00014170cb52:126(free) (consumed=0x0) (internal=<native-object-address>) (create=0x48f)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

void * __cdecl
bsearch(void * _Key,void * _Base,size_t _NumOfElements,size_t _SizeOfElements,
       _PtFuncCompare * _PtFuncCompare)

{
  int4 iVar1;
  ulong * puVar2;
  BADSPACEBASE *in_RSP;
  undefined1 *pxVar4;
  undefined1 *pxVar3;
  uint8 uVar5;
  uint8 uVar6;
  void * pvVar7;
  void * pvVar8;
  int8 in_stack_00000028;
  undefined1 axStack_38 [56];

  pxVar4 = axStack_38;
  pvVar7 = (void *)((_NumOfElements - 1) * _SizeOfElements + (int8)_Base);
  if ((((_Base == (void *)0x0) && (_NumOfElements != 0)) || (_SizeOfElements == 0)) ||
     (in_stack_00000028 == 0)) {
    puVar2 = __doserrno();
    *(undefined4 *)puVar2 = 0x16;
    FUN_141715f74();
  }
  else if (_Base <= pvVar7) {
    do {
      uVar5 = _NumOfElements >> 1;
      if (uVar5 == 0) {
        pvVar7 = (void *)0x0;
        if (_NumOfElements == 0) {
          return 0;
        }
        iVar1 = (**(code **)(pxVar4 + 0x60))(_Key,_Base);
        if (iVar1 != 0) {
          _Base = pvVar7;
        }
        return _Base;
      }
      uVar6 = uVar5 - 1;
      if ((_NumOfElements & 1) != 0) {
        uVar6 = uVar5;
      }
      pvVar8 = (void *)(uVar6 * _SizeOfElements + (int8)_Base);
      pxVar3 = pxVar4 + -8;
      iVar1 = (**(code **)(pxVar4 + 0x60))(_Key,pvVar8);
      pxVar4 = pxVar3 + 8;
      if (iVar1 == 0) {
        return pvVar8;
      }
      if (iVar1 < 0) {
        pvVar7 = (void *)((int8)pvVar8 - _SizeOfElements);
        uVar5 = uVar6;
      }
      else {
        _Base = (void *)((int8)pvVar8 + _SizeOfElements);
      }
      _NumOfElements = uVar5;
    } while (_Base <= pvVar7);
  }
  return 0;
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
bool = %0x00000206:1(0x00014170caab:44) implied (consumed=0xff) (internal=<native-object-address>) (create=0xb3)
bool = %0x00000206:1(0x00014170cab0:4f) implied (consumed=0xff) (internal=<native-object-address>) (create=0xcf)
bool = %0x00000206:1(0x00014170cae6:8d) implied (consumed=0xff) (internal=<native-object-address>) (create=0x171)
bool = %0x00000206:1(0x00014170caeb:9a) implied (consumed=0xff) (internal=<native-object-address>) (create=0x195)
bool = %0x00000206:1(0x00014170cafa:b3) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1d9)
bool = %0x00000206:1(0x00014170caff:bd) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1f3)
bool = %0x00000206:1(0x00014170cb1f:e6) implied (consumed=0xff) (internal=<native-object-address>) (create=0x25a)
bool = %0x00000206:1(0x00014170cb43:11a) implied (consumed=0xff) (internal=<native-object-address>) (create=0x2de)
bool = %0x00000206:1(0x00014170cb56:12b) implied (consumed=0xff) (internal=<native-object-address>) (create=0x308)
bool = %0x00000207:1(0x00014170cb1f:e5) implied (consumed=0xff) (internal=<native-object-address>) (create=0x257)
bool = u0x00025100:1(0x00014170cb37:103) implied (consumed=0xff) (internal=<native-object-address>) (create=0x2a7)
bool = u0x00025200:1(0x00014170caf5:aa) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1c1)
code() * * = u0x100000a8(0x00014170cb52:2d2) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8af)
code() * * = u0x100000c0(0x00014170cb1b:2d5) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8b2)
code() * = u0x00023e00(0x00014170cb1b:de) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x247)
code() * = u0x00023e00(0x00014170cb52:123) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2f5)
code() = r0x00014170cab5:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x17f)
code() = r0x00014170cab5:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x1a3)
code() = r0x00014170cac5:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x1c6)
code() = r0x00014170cac5:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x2ec)
code() = r0x00014170cae6:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xc3)
code() = r0x00014170cae6:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xdd)
code() = r0x00014170caf7:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x2aa)
code() = r0x00014170cb0e:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x20e)
code() = r0x00014170cb2d:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x26c)
code() = r0x00014170cb34:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x28a)
code() = r0x00014170cb3b:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x268)
code() = r0x00014170cb40:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x1e7)
code() = r0x00014170cb5c:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x31c)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x25c)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x30a)
int4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a4)
int4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1d5)
int4 = RAX:4(0x00014170cb1b:e1) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x77b)
int4 = RAX:4(0x00014170cb52:126) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x787)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x76e)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x896)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x897)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x898)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x899)
int8 = #0x60 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x245)
int8 = #0x60 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2f3)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x328)
int8 = #0xffffffffffffffc8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x894)
int8 = #0xfffffffffffffff8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x779)
int8 = s0x00000028(i) tied mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x892)
int8 = u0x10000090(0x00014170caa8:2cf) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8ac)
int8 = u0x100000b0(0x00014170cb15:2d3) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8b0)
int8 = u0x100000c8(0x00014170cb2d:2d6) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8b3)
int8 = u0x100000d8(0x00014170cb28:2d8) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8b5)
size_t = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x173)
size_t = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd1)
size_t = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a2)
size_t = %0x00000038(0x00014170caa4:32) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x82)
size_t = %0x000000b8(0x00014170caf7:1b6) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4ba)
size_t = %0x000000b8(0x00014170cb1b:1b1) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4a9)
size_t = R8(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x333)
size_t = R9(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x334)
size_t = u0x00008f00(0x00014170ca91:1f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x54)
size_t = u0x10000030(0x00014170caff:26a) implied (consumed=0x1) (internal=<native-object-address>) (create=0x774)
size_t = u0x10000070(0x00014170caf5:2cb) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a8)
size_t = u0x10000098(0x00014170caa8:39) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8ad)
size_t = u0x100000d0(0x00014170cb2d:107) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8b4)
size_t = u0x100000e0(0x00014170cb28:f1) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8b6)
uint8 = #0x0 (consumed=0x1) (internal=<native-object-address>) (create=0x775)
uint8 = #0x0 (consumed=0x7fffffffffffffff) (internal=<native-object-address>) (create=0x1db)
uint8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2e0)
uint8 = #0x1 (consumed=0x1) (internal=<native-object-address>) (create=0x773)
uint8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a3)
uint8 = %0x00000028(0x00014170cafa:b1) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d3)
uint8 = %0x00000028(0x00014170cb1b:16c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3d2)
uint8 = %0x00000030(0x00014170caf7:178) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3f7)
uint8 = %0x00000030(0x00014170cb0e:17b) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x403)
uint8 = %0x00000030(0x00014170cb1b:174) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3ec)
uint8 = %0x00000030(0x00014170cb34:177) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3f4)
uint8 = %0x000000b0(0x00014170cb11:ce) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x21b)
uint8 = u0x00008f00(0x00014170cb03:c2) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x201)
uint8 = u0x10000068(0x00014170cb2b:2ca) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a7)
uint8 = u0x10000078(0x00014170cb37:2cc) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a9)
uint8 = u0x10000080(0x00014170cb0a:2cd) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8aa)
uint8 = u0x10000088(0x00014170cb0a:2ce) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8ab)
uint8 = u0x100000b8(0x00014170cb15:d5) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8b1)
ulong * = RAX(0x00014170cab5:56) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x336)
unkbyte0 * = RSP(i) mapped tlock base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x728)
void * = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x784)
void * = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb5)
void * = %0x00000038(0x00014170caa8:2d0) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x95)
void * = %0x00000038(0x00014170caf7:181) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x415)
void * = %0x00000038(0x00014170cb1b:17d) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x40a)
void * = %0x00000038(0x00014170cb28:2d9) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x276)
void * = %0x00000038(0x00014170cb34:180) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x412)
void * = %0x000000a8(0x00014170caf7:198) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x46a)
void * = %0x000000a8(0x00014170cb1b:193) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x459)
void * = %0x000000b0(0x00014170cb15:2d4) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x22e)
void * = %0x000000b0(0x00014170cb1b:1aa) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x491)
void * = %0x000000b0(0x00014170cb40:1a8) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x48c)
void * = %0x000000b0(0x00014170cb52:1a9) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x48e)
void * = RAX(0x00014170cac7:2c2) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x89a)
void * = RAX(0x00014170cac7:2c4) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x89c)
void * = RBX(0x00014170caf7:160) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3a7)
void * = RBX(0x00014170cb1b:15c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x39c)
void * = RBX(0x00014170cb34:15f) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3a4)
void * = RBX(0x00014170cb52:15b) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x399)
void * = RBX(0x00014170cb5c:162) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3af)
void * = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x331)
void * = RDX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x332)
void * = s0x00000060(i) tied mapped tlock nlock (consumed=0x0) (internal=<native-object-address>) (create=0x335)
void * = u0x00009500(0x00014170cb2d:2d7) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2b0)
void * = u0x10000058(0x00014170cb58:2c8) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a5)
void * = u0x10000060(0x00014170cb58:2c9) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a6)
xunknown1 * = RSP(0x00014170ca8d:2c1) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x40)
xunknown1 * = RSP(0x00014170caf7:16a) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3cb)
xunknown1 * = RSP(0x00014170cb1b:138) mapped base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x326)
xunknown1 * = RSP(0x00014170cb1b:165) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3ba)
xunknown1 * = RSP(0x00014170cb1b:e0) mapped base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x24c)
xunknown1 * = u0x00009d00(0x00014170cb1b:dd) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x244)
xunknown1 * = u0x00009d00(0x00014170cb52:122) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2f2)
xunknown4 * = u0x100000a0(0x00014170caba:2d1) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8ae)
xunknown4 = #0x16:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x765)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x32f)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x89b)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x89d)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x89e)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a0)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8a1)
xunknown8 = #native_object_2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x248)
xunknown8 = #native_object_2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2f6)
xunknown8 = #native_object_2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe6)
xunknown8 = RAX(0x00014170cac7:14a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x358)
xunknown8 = RAX(0x00014170cac7:2c6) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x89f)
xunknown8 = fFUN_141715f74(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xed)
xunknown8 = f__doserrno(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe3)
xunknown8 = i0x00014170cb1b:e1(free) (consumed=0x0) (internal=<native-object-address>) (create=0x39d)
xunknown8 = i0x00014170cb1b:e1(free) (consumed=0x0) (internal=<native-object-address>) (create=0x3bb)
xunknown8 = i0x00014170cb1b:e1(free) (consumed=0x0) (internal=<native-object-address>) (create=0x3d3)
xunknown8 = i0x00014170cb1b:e1(free) (consumed=0x0) (internal=<native-object-address>) (create=0x3ed)
xunknown8 = i0x00014170cb1b:e1(free) (consumed=0x0) (internal=<native-object-address>) (create=0x40b)
xunknown8 = i0x00014170cb1b:e1(free) (consumed=0x0) (internal=<native-object-address>) (create=0x45a)
xunknown8 = i0x00014170cb1b:e1(free) (consumed=0x0) (internal=<native-object-address>) (create=0x492)
xunknown8 = i0x00014170cb1b:e1(free) (consumed=0x0) (internal=<native-object-address>) (create=0x4aa)
xunknown8 = i0x00014170cb52:126(free) (consumed=0x0) (internal=<native-object-address>) (create=0x39a)
xunknown8 = i0x00014170cb52:126(free) (consumed=0x0) (internal=<native-object-address>) (create=0x48f)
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
| `0x000000014170ca8d` | 4 bytes | 705 | 150, 151, 152, 153, 154, 155 |
| `0x000000014170ca91` | 4 bytes | 31 | 159, 160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170, 171, 172, 173, 174, 175, 176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191, 192, 193, 194, 195, 196, 197, 198, 199, 200 |
| `0x000000014170caa4` | 4 bytes | 50 | 159, 160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170, 171, 172, 173, 174, 175, 176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191, 192, 193, 194, 195, 196, 197, 198, 199, 200 |
| `0x000000014170caa8` | 3 bytes | 57, 719, 720 | 159, 160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170, 171, 172, 173, 174, 175, 176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191, 192, 193, 194, 195, 196, 197, 198, 199, 200 |
| `0x000000014170caab` | 3 bytes | 68 | 214, 216, 226 |
| `0x000000014170caae` | 2 bytes | 74 | _none_ |
| `0x000000014170cab0` | 3 bytes | 79 | 234, 235, 236, 237, 238, 239 |
| `0x000000014170cab3` | 2 bytes | 84 | 234, 235, 236, 237, 238, 239 |
| `0x000000014170cab5` | 5 bytes | 86 | 278, 279, 280, 281, 282, 283, 284, 285, 286, 287 |
| `0x000000014170caba` | 6 bytes | 88, 721 | 291, 292, 293, 294, 295, 296, 297, 298, 299, 300, 301, 302, 303, 304, 305, 306, 307, 308 |
| `0x000000014170cac0` | 5 bytes | 90 | 312, 313, 314, 315, 316, 317 |
| `0x000000014170cac7` | 5 bytes | 330, 706, 708, 710 | 408, 409, 410, 411, 493, 494, 495, 496, 677, 678, 679, 680, 816, 817, 818, 819 |
| `0x000000014170cae5` | 1 bytes | 136, 707, 709, 711 | 408, 409, 410, 411, 493, 494, 495, 496, 677, 678, 679, 680, 816, 817, 818, 819 |
| `0x000000014170cae6` | 3 bytes | 141 | 249, 250, 251, 252, 253, 254 |
| `0x000000014170cae9` | 2 bytes | 146 | 249, 250, 251, 252, 253, 254 |
| `0x000000014170caeb` | 5 bytes | 154 | 264, 265, 266, 267, 268, 269 |
| `0x000000014170caf0` | 2 bytes | 159 | 204, 264, 265, 266, 267, 268, 269 |
| `0x000000014170caf5` | 2 bytes | 170, 172, 715 | 326, 330, 332, 334 |
| `0x000000014170caf7` | 3 bytes | 352, 362, 376, 385, 408, 438 | _none_ |
| `0x000000014170cafa` | 3 bytes | 177, 179 | 348, 349, 350, 351, 352, 353, 354, 355, 356, 357, 365, 367, 369 |
| `0x000000014170cafd` | 2 bytes | 184 | 361 |
| `0x000000014170caff` | 4 bytes | 189, 618 | 523, 525, 527, 531, 533 |
| `0x000000014170cb03` | 4 bytes | 194 | 504, 505, 506, 507, 508, 509, 510, 511, 512, 513 |
| `0x000000014170cb0a` | 4 bytes | 200, 717, 718 | 504, 505, 506, 507, 508, 509, 510, 511, 512, 513, 517, 540, 541, 542, 543, 544, 545 |
| `0x000000014170cb0e` | 3 bytes | 379 | _none_ |
| `0x000000014170cb11` | 4 bytes | 206 | 552, 553, 554, 555, 556, 557, 558, 559, 560, 561, 562, 563, 564, 565, 566, 567, 568, 569, 570, 571, 572, 573, 574, 575, 576, 577, 578, 579, 580, 581, 582, 583, 584, 585 |
| `0x000000014170cb15` | 3 bytes | 213, 723, 724 | 552, 553, 554, 555, 556, 557, 558, 559, 560, 561, 562, 563, 564, 565, 566, 567, 568, 569, 570, 571, 572, 573, 574, 575, 576, 577, 578, 579, 580, 581, 582, 583, 584, 585 |
| `0x000000014170cb1b` | 4 bytes | 221, 222, 224, 225, 312, 348, 357, 364, 372, 381, 403, 426, 433, 725 | 589, 590, 591, 592, 593, 594, 595, 596, 597, 598, 602, 603, 604, 605, 606, 607, 608, 609, 610, 611, 612, 613, 614, 615, 616, 617, 618, 619, 620, 621, 622, 623, 624, 625, 626, 627, 628, 629, 630, 631, 632, 633, 634, 635, 636, 637, 638, 639, 640, 641, 642, 643, 644, 645, 649, 650, 651, 652, 653, 654, 655, 656, 657, 658 |
| `0x000000014170cb1f` | 2 bytes | 229, 230 | 666, 668, 670, 692, 694, 696 |
| `0x000000014170cb21` | 2 bytes | 235 | 662 |
| `0x000000014170cb23` | 2 bytes | 237 | 688 |
| `0x000000014170cb28` | 3 bytes | 241, 728, 729 | 703, 704, 705, 706, 707, 708, 709, 710, 711, 712, 713, 714, 715, 716, 717, 718, 719, 720, 721, 722, 723, 724, 725, 726, 727, 728, 729, 730, 731, 732 |
| `0x000000014170cb2b` | 2 bytes | 248, 714 | 736, 737, 738, 739, 740, 741 |
| `0x000000014170cb2d` | 4 bytes | 263, 726, 727 | 752, 753, 754, 755, 756, 757, 758, 759, 760, 761, 762, 763, 764, 765, 766, 767, 768, 769, 770, 771, 772, 773, 774, 775, 776, 777, 778, 779, 780, 781 |
| `0x000000014170cb34` | 3 bytes | 351, 375, 384 | _none_ |
| `0x000000014170cb37` | 2 bytes | 259, 260, 716 | 788, 789, 790, 791, 792, 793, 799, 803, 805, 807 |
| `0x000000014170cb40` | 3 bytes | 424 | 376, 377, 378, 379, 380, 381, 382, 383, 384, 385, 386, 387, 388, 389 |
| `0x000000014170cb43` | 3 bytes | 282 | 397, 399, 401 |
| `0x000000014170cb46` | 6 bytes | 287 | 393 |
| `0x000000014170cb52` | 4 bytes | 290, 291, 294, 347, 425, 722 | 419, 420, 421, 422, 423, 424, 425, 426, 427, 428, 429, 430, 431, 432, 433, 434, 435, 436, 437, 438, 439, 440, 441, 442, 443, 444, 445, 446, 447, 448, 449, 450, 451, 452, 453, 454, 455, 456, 457, 458, 459, 460, 461, 462 |
| `0x000000014170cb56` | 2 bytes | 299 | 470, 472, 474 |
| `0x000000014170cb58` | 4 bytes | 307, 712, 713 | 466, 481, 482, 483, 484, 485, 486 |
| `0x000000014170cb5c` | 3 bytes | 354 | _none_ |

#### Debug instruction-to-C anchors

These debugger-oriented mappings associate each instruction with one source-line anchor; they are separate from the exact native Clang/P-Code provenance above.

| Machine address | Instruction length | C markup anchor | Mapping kind |
| --- | ---: | ---: | --- |
| `0x000000014170ca74` | 3 bytes | 150 | data flow |
| `0x000000014170ca77` | 4 bytes | 278 | data flow |
| `0x000000014170ca7b` | 4 bytes | 278 | data flow |
| `0x000000014170ca7f` | 4 bytes | 278 | data flow |
| `0x000000014170ca83` | 4 bytes | 159 | data flow |
| `0x000000014170ca87` | 2 bytes | 150 | data flow |
| `0x000000014170ca89` | 2 bytes | 150 | data flow |
| `0x000000014170ca8b` | 2 bytes | 150 | data flow |
| `0x000000014170ca8d` | 4 bytes | 150 | semantic |
| `0x000000014170ca91` | 4 bytes | 159 | semantic |
| `0x000000014170ca95` | 3 bytes | 677 | data flow |
| `0x000000014170ca98` | 3 bytes | 159 | data flow |
| `0x000000014170ca9b` | 3 bytes | 159 | data flow |
| `0x000000014170ca9e` | 3 bytes | 159 | data flow |
| `0x000000014170caa1` | 3 bytes | 602 | data flow |
| `0x000000014170caa4` | 4 bytes | 159 | semantic |
| `0x000000014170caa8` | 3 bytes | 159 | semantic |
| `0x000000014170caab` | 3 bytes | 159 | data flow |
| `0x000000014170caae` | 2 bytes | 234 | coverage |
| `0x000000014170cab0` | 3 bytes | 234 | semantic |
| `0x000000014170cab3` | 2 bytes | 234 | semantic |
| `0x000000014170cab5` | 5 bytes | 278 | semantic |
| `0x000000014170caba` | 6 bytes | 291 | semantic |
| `0x000000014170cac0` | 5 bytes | 312 | semantic |
| `0x000000014170cac5` | 2 bytes | 291 | data flow |
| `0x000000014170cac7` | 5 bytes | 408 | semantic |
| `0x000000014170cacc` | 5 bytes | 348 | data flow |
| `0x000000014170cad1` | 5 bytes | 348 | data flow |
| `0x000000014170cad6` | 5 bytes | 159 | data flow |
| `0x000000014170cadb` | 4 bytes | 589 | data flow |
| `0x000000014170cadf` | 2 bytes | 552 | data flow |
| `0x000000014170cae1` | 2 bytes | 677 | data flow |
| `0x000000014170cae3` | 2 bytes | 589 | data flow |
| `0x000000014170cae5` | 1 bytes | 408 | semantic |
| `0x000000014170cae6` | 3 bytes | 249 | semantic |
| `0x000000014170cae9` | 2 bytes | 249 | semantic |
| `0x000000014170caeb` | 5 bytes | 264 | semantic |
| `0x000000014170caf0` | 2 bytes | 264 | semantic |
| `0x000000014170caf2` | 3 bytes | 703 | data flow |
| `0x000000014170caf5` | 2 bytes | 159 | data flow |
| `0x000000014170caf7` | 3 bytes | 348 | data flow |
| `0x000000014170cafa` | 3 bytes | 348 | semantic |
| `0x000000014170cafd` | 2 bytes | 348 | data flow |
| `0x000000014170caff` | 4 bytes | 348 | data flow |
| `0x000000014170cb03` | 4 bytes | 504 | semantic |
| `0x000000014170cb07` | 3 bytes | 602 | data flow |
| `0x000000014170cb0a` | 4 bytes | 504 | semantic |
| `0x000000014170cb0e` | 3 bytes | 552 | data flow |
| `0x000000014170cb11` | 4 bytes | 552 | semantic |
| `0x000000014170cb15` | 3 bytes | 552 | semantic |
| `0x000000014170cb18` | 3 bytes | 552 | data flow |
| `0x000000014170cb1b` | 4 bytes | 589 | semantic |
| `0x000000014170cb1f` | 2 bytes | 602 | data flow |
| `0x000000014170cb21` | 2 bytes | 602 | data flow |
| `0x000000014170cb23` | 2 bytes | 602 | data flow |
| `0x000000014170cb25` | 3 bytes | 703 | data flow |
| `0x000000014170cb28` | 3 bytes | 703 | semantic |
| `0x000000014170cb2b` | 2 bytes | 736 | semantic |
| `0x000000014170cb2d` | 4 bytes | 752 | semantic |
| `0x000000014170cb31` | 3 bytes | 736 | data flow |
| `0x000000014170cb34` | 3 bytes | 703 | data flow |
| `0x000000014170cb37` | 2 bytes | 788 | semantic |
| `0x000000014170cb39` | 2 bytes | 788 | coverage |
| `0x000000014170cb3b` | 3 bytes | 376 | data flow |
| `0x000000014170cb3e` | 2 bytes | 376 | coverage |
| `0x000000014170cb40` | 3 bytes | 376 | semantic |
| `0x000000014170cb43` | 3 bytes | 788 | data flow |
| `0x000000014170cb46` | 6 bytes | 348 | data flow |
| `0x000000014170cb4c` | 3 bytes | 419 | data flow |
| `0x000000014170cb4f` | 3 bytes | 419 | data flow |
| `0x000000014170cb52` | 4 bytes | 419 | semantic |
| `0x000000014170cb56` | 2 bytes | 419 | data flow |
| `0x000000014170cb58` | 4 bytes | 481 | semantic |
| `0x000000014170cb5c` | 3 bytes | 419 | data flow |
| `0x000000014170cb5f` | 5 bytes | 419 | coverage |

#### Clang markup nodes

| Node | Parent | Statement | Element | Content | Selectable | Primary operation | Operation refs | Varnode | Field offset | Originating machine addresses |
| ---: | ---: | ---: | --- | --- | --- | ---: | --- | ---: | ---: | --- |
| 0 | _none_ | _none_ | function |  | no | _none_ |  | _none_ |  | _none_ |
| 1 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 2 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 3 | 0 | _none_ | funcproto |  | no | _none_ |  | _none_ |  | _none_ |
| 4 | 3 | _none_ | return_type |  | yes | _none_ |  | 856 |  | _none_ |
| 5 | 4 | _none_ | type | void * | yes | _none_ |  | _none_ |  | _none_ |
| 6 | 4 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 7 | 4 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 8 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 9 | 3 | _none_ | syntax | __cdecl | yes | _none_ |  | _none_ |  | _none_ |
| 10 | 3 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 11 | 3 | _none_ | funcname | bsearch | yes | _none_ |  | _none_ |  | _none_ |
| 12 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 13 | 3 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 14 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 15 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 16 | 15 | _none_ | type | void * | yes | _none_ |  | _none_ |  | _none_ |
| 17 | 15 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 18 | 15 | _none_ | variable | _Key | yes | _none_ |  | _none_ |  | _none_ |
| 19 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 20 | 3 | _none_ | syntax | , | yes | _none_ |  | _none_ |  | _none_ |
| 21 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 22 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 23 | 22 | _none_ | type | void * | yes | _none_ |  | _none_ |  | _none_ |
| 24 | 22 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 25 | 22 | _none_ | variable | _Base | yes | _none_ |  | _none_ |  | _none_ |
| 26 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 27 | 3 | _none_ | syntax | , | yes | _none_ |  | _none_ |  | _none_ |
| 28 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 29 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 30 | 29 | _none_ | type | size_t | yes | _none_ |  | _none_ |  | _none_ |
| 31 | 29 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 32 | 29 | _none_ | variable | _NumOfElements | yes | _none_ |  | _none_ |  | _none_ |
| 33 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 34 | 3 | _none_ | syntax | , | yes | _none_ |  | _none_ |  | _none_ |
| 35 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 36 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 37 | 36 | _none_ | type | size_t | yes | _none_ |  | _none_ |  | _none_ |
| 38 | 36 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 39 | 36 | _none_ | variable | _SizeOfElements | yes | _none_ |  | _none_ |  | _none_ |
| 40 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 41 | 3 | _none_ | syntax | , | yes | _none_ |  | _none_ |  | _none_ |
| 42 | 3 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 43 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 44 | 43 | _none_ | type | _PtFuncCompare * | yes | _none_ |  | _none_ |  | _none_ |
| 45 | 43 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 46 | 43 | _none_ | variable | _PtFuncCompare | yes | _none_ |  | _none_ |  | _none_ |
| 47 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 48 | 3 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 49 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 50 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 51 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 52 | 0 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 53 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 54 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 55 | 54 | _none_ | type | int4 | yes | _none_ |  | _none_ |  | _none_ |
| 56 | 54 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 57 | 54 | _none_ | variable | iVar1 | yes | _none_ |  | _none_ |  | _none_ |
| 58 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 59 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 60 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 61 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 62 | 61 | _none_ | type | ulong * | yes | _none_ |  | _none_ |  | _none_ |
| 63 | 61 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 64 | 61 | _none_ | variable | puVar2 | yes | _none_ |  | _none_ |  | _none_ |
| 65 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 66 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 67 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 68 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 69 | 68 | _none_ | type | BADSPACEBASE | yes | _none_ |  | _none_ |  | _none_ |
| 70 | 68 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 71 | 68 | _none_ | op | * | yes | _none_ |  | _none_ |  | _none_ |
| 72 | 68 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 73 | 68 | _none_ | variable | in_RSP | yes | _none_ |  | _none_ |  | _none_ |
| 74 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 75 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 76 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 77 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 78 | 77 | _none_ | type | undefined1 | yes | _none_ |  | _none_ |  | _none_ |
| 79 | 77 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 80 | 77 | _none_ | op | * | yes | _none_ |  | _none_ |  | _none_ |
| 81 | 77 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 82 | 77 | _none_ | variable | pxVar4 | yes | _none_ |  | _none_ |  | _none_ |
| 83 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 84 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 85 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 86 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 87 | 86 | _none_ | type | undefined1 | yes | _none_ |  | _none_ |  | _none_ |
| 88 | 86 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 89 | 86 | _none_ | op | * | yes | _none_ |  | _none_ |  | _none_ |
| 90 | 86 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 91 | 86 | _none_ | variable | pxVar3 | yes | _none_ |  | _none_ |  | _none_ |
| 92 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 93 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 94 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 95 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 96 | 95 | _none_ | type | uint8 | yes | _none_ |  | _none_ |  | _none_ |
| 97 | 95 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 98 | 95 | _none_ | variable | uVar5 | yes | _none_ |  | _none_ |  | _none_ |
| 99 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 100 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 101 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 102 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 103 | 102 | _none_ | type | uint8 | yes | _none_ |  | _none_ |  | _none_ |
| 104 | 102 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 105 | 102 | _none_ | variable | uVar6 | yes | _none_ |  | _none_ |  | _none_ |
| 106 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 107 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 108 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 109 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 110 | 109 | _none_ | type | void * | yes | _none_ |  | _none_ |  | _none_ |
| 111 | 109 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 112 | 109 | _none_ | variable | pvVar7 | yes | _none_ |  | _none_ |  | _none_ |
| 113 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 114 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 115 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 116 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 117 | 116 | _none_ | type | void * | yes | _none_ |  | _none_ |  | _none_ |
| 118 | 116 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 119 | 116 | _none_ | variable | pvVar8 | yes | _none_ |  | _none_ |  | _none_ |
| 120 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 121 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 122 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 123 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 124 | 123 | _none_ | type | int8 | yes | _none_ |  | _none_ |  | _none_ |
| 125 | 123 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 126 | 123 | _none_ | variable | in_stack_00000028 | yes | _none_ |  | _none_ |  | _none_ |
| 127 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 128 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 129 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 130 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 131 | 130 | _none_ | type | undefined1 | yes | _none_ |  | _none_ |  | _none_ |
| 132 | 130 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 133 | 130 | _none_ | variable | axStack_38 | yes | _none_ |  | _none_ |  | _none_ |
| 134 | 130 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 135 | 130 | _none_ | syntax | [ | yes | _none_ |  | _none_ |  | _none_ |
| 136 | 130 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 137 | 130 | _none_ | syntax | 56 | yes | _none_ |  | _none_ |  | _none_ |
| 138 | 130 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 139 | 130 | _none_ | syntax | ] | yes | _none_ |  | _none_ |  | _none_ |
| 140 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 141 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 142 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 143 | 0 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 144 | 143 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 145 | 144 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 146 | 145 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 147 | 146 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 148 | 147 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 149 | 147 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 150 | 147 | 150 | statement |  | no | 705 | 705 | _none_ |  | `0x000000014170ca8d` |
| 151 | 150 | 150 | variable | pxVar4 | yes | 705 | 705 | 64 |  | `0x000000014170ca8d` |
| 152 | 150 | 150 | syntax |  | yes | _none_ | 705 | _none_ |  | `0x000000014170ca8d` |
| 153 | 150 | 150 | op | = | yes | 705 | 705 | _none_ |  | `0x000000014170ca8d` |
| 154 | 150 | 150 | syntax |  | yes | _none_ | 705 | _none_ |  | `0x000000014170ca8d` |
| 155 | 150 | 150 | variable | axStack_38 | yes | 705 | 705 | _none_ |  | `0x000000014170ca8d` |
| 156 | 147 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 157 | 147 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 158 | 147 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 159 | 147 | 159 | statement |  | no | 720 | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 160 | 159 | 159 | variable | pvVar7 | yes | 720 | 31, 50, 57, 719, 720 | 149 |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 161 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 162 | 159 | 159 | op | = | yes | 720 | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 163 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 164 | 159 | 159 | syntax | ( | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 165 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 166 | 159 | 159 | type | void * | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 167 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 168 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 169 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 170 | 159 | 159 | syntax | ) | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 171 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 172 | 159 | 159 | syntax | ( | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 173 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 174 | 159 | 159 | syntax | ( | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 175 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 176 | 159 | 159 | variable | _NumOfElements | yes | 31 | 31, 50, 57, 719, 720 | 819 |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 177 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 178 | 159 | 159 | op | - | yes | 31 | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 179 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 180 | 159 | 159 | variable | 1 | yes | 31 | 31, 50, 57, 719, 720 | 2210 |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 181 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 182 | 159 | 159 | syntax | ) | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 183 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 184 | 159 | 159 | op | * | yes | 50 | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 185 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 186 | 159 | 159 | variable | _SizeOfElements | yes | 50 | 31, 50, 57, 719, 720 | 820 |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 187 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 188 | 159 | 159 | op | + | yes | 57 | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 189 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 190 | 159 | 159 | syntax | ( | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 191 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 192 | 159 | 159 | type | int8 | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 193 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 194 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 195 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 196 | 159 | 159 | syntax | ) | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 197 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 198 | 159 | 159 | variable | _Base | yes | 719 | 31, 50, 57, 719, 720 | 818 |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 199 | 159 | 159 | syntax |  | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 200 | 159 | 159 | syntax | ) | yes | _none_ | 31, 50, 57, 719, 720 | _none_ |  | `0x000000014170ca91`, `0x000000014170caa4`, `0x000000014170caa8` |
| 201 | 147 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 202 | 147 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 203 | 144 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 204 | 144 | _none_ | op | if | yes | 159 | 159 | _none_ |  | `0x000000014170caf0` |
| 205 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 206 | 144 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 207 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 208 | 144 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 209 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 210 | 144 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 211 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 212 | 144 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 213 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 214 | 144 | _none_ | variable | _Base | yes | 68 | 68 | 818 |  | `0x000000014170caab` |
| 215 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 216 | 144 | _none_ | op | == | yes | 68 | 68 | _none_ |  | `0x000000014170caab` |
| 217 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 218 | 144 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 219 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 220 | 144 | _none_ | type | void * | yes | _none_ |  | _none_ |  | _none_ |
| 221 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 222 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 223 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 224 | 144 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 225 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 226 | 144 | _none_ | variable | 0x0 | yes | 68 | 68 | 181 |  | `0x000000014170caab` |
| 227 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 228 | 144 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 229 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 230 | 144 | _none_ | op | && | yes | _none_ |  | _none_ |  | _none_ |
| 231 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 232 | 144 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 233 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 234 | 144 | 234 | statement |  | no | 84 | 79, 84 | _none_ |  | `0x000000014170cab0`, `0x000000014170cab3` |
| 235 | 234 | 234 | variable | _NumOfElements | yes | 79 | 79, 84 | 819 |  | `0x000000014170cab0`, `0x000000014170cab3` |
| 236 | 234 | 234 | syntax |  | yes | _none_ | 79, 84 | _none_ |  | `0x000000014170cab0`, `0x000000014170cab3` |
| 237 | 234 | 234 | op | != | yes | 79 | 79, 84 | _none_ |  | `0x000000014170cab0`, `0x000000014170cab3` |
| 238 | 234 | 234 | syntax |  | yes | _none_ | 79, 84 | _none_ |  | `0x000000014170cab0`, `0x000000014170cab3` |
| 239 | 234 | 234 | variable | 0 | yes | 79 | 79, 84 | 209 |  | `0x000000014170cab0`, `0x000000014170cab3` |
| 240 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 241 | 144 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 242 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 243 | 144 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 244 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 245 | 144 | _none_ | op | \|\| | yes | _none_ |  | _none_ |  | _none_ |
| 246 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 247 | 144 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 248 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 249 | 144 | 249 | statement |  | no | 146 | 141, 146 | _none_ |  | `0x000000014170cae6`, `0x000000014170cae9` |
| 250 | 249 | 249 | variable | _SizeOfElements | yes | 141 | 141, 146 | 820 |  | `0x000000014170cae6`, `0x000000014170cae9` |
| 251 | 249 | 249 | syntax |  | yes | _none_ | 141, 146 | _none_ |  | `0x000000014170cae6`, `0x000000014170cae9` |
| 252 | 249 | 249 | op | == | yes | 141 | 141, 146 | _none_ |  | `0x000000014170cae6`, `0x000000014170cae9` |
| 253 | 249 | 249 | syntax |  | yes | _none_ | 141, 146 | _none_ |  | `0x000000014170cae6`, `0x000000014170cae9` |
| 254 | 249 | 249 | variable | 0 | yes | 141 | 141, 146 | 371 |  | `0x000000014170cae6`, `0x000000014170cae9` |
| 255 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 256 | 144 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 257 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 258 | 144 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 259 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 260 | 144 | _none_ | op | \|\| | yes | _none_ |  | _none_ |  | _none_ |
| 261 | 144 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 262 | 144 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 263 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 264 | 144 | 264 | statement |  | no | 159 | 154, 159 | _none_ |  | `0x000000014170caeb`, `0x000000014170caf0` |
| 265 | 264 | 264 | variable | in_stack_00000028 | yes | 154 | 154, 159 | 2194 |  | `0x000000014170caeb`, `0x000000014170caf0` |
| 266 | 264 | 264 | syntax |  | yes | _none_ | 154, 159 | _none_ |  | `0x000000014170caeb`, `0x000000014170caf0` |
| 267 | 264 | 264 | op | == | yes | 154 | 154, 159 | _none_ |  | `0x000000014170caeb`, `0x000000014170caf0` |
| 268 | 264 | 264 | syntax |  | yes | _none_ | 154, 159 | _none_ |  | `0x000000014170caeb`, `0x000000014170caf0` |
| 269 | 264 | 264 | variable | 0 | yes | 154 | 154, 159 | 1902 |  | `0x000000014170caeb`, `0x000000014170caf0` |
| 270 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 271 | 144 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 272 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 273 | 144 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 274 | 144 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 275 | 144 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 276 | 144 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 277 | 276 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 278 | 276 | 278 | statement |  | no | 86 | 86 | _none_ |  | `0x000000014170cab5` |
| 279 | 278 | 278 | variable | puVar2 | yes | 86 | 86 | 822 |  | `0x000000014170cab5` |
| 280 | 278 | 278 | syntax |  | yes | _none_ | 86 | _none_ |  | `0x000000014170cab5` |
| 281 | 278 | 278 | op | = | yes | 86 | 86 | _none_ |  | `0x000000014170cab5` |
| 282 | 278 | 278 | syntax |  | yes | _none_ | 86 | _none_ |  | `0x000000014170cab5` |
| 283 | 278 | 278 | funcname | __doserrno | yes | 86 | 86 | _none_ |  | `0x000000014170cab5` |
| 284 | 278 | 278 | syntax |  | yes | _none_ | 86 | _none_ |  | `0x000000014170cab5` |
| 285 | 278 | 278 | syntax | ( | yes | _none_ | 86 | _none_ |  | `0x000000014170cab5` |
| 286 | 278 | 278 | syntax |  | yes | _none_ | 86 | _none_ |  | `0x000000014170cab5` |
| 287 | 278 | 278 | syntax | ) | yes | _none_ | 86 | _none_ |  | `0x000000014170cab5` |
| 288 | 276 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 289 | 276 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 290 | 276 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 291 | 276 | 291 | statement |  | no | 88 | 88, 721 | _none_ |  | `0x000000014170caba` |
| 292 | 291 | 291 | op | * | yes | 88 | 88, 721 | _none_ |  | `0x000000014170caba` |
| 293 | 291 | 291 | syntax |  | yes | _none_ | 88, 721 | _none_ |  | `0x000000014170caba` |
| 294 | 291 | 291 | syntax | ( | yes | _none_ | 88, 721 | _none_ |  | `0x000000014170caba` |
| 295 | 291 | 291 | syntax |  | yes | _none_ | 88, 721 | _none_ |  | `0x000000014170caba` |
| 296 | 291 | 291 | type | undefined4 | yes | _none_ | 88, 721 | _none_ |  | `0x000000014170caba` |
| 297 | 291 | 291 | syntax |  | yes | _none_ | 88, 721 | _none_ |  | `0x000000014170caba` |
| 298 | 291 | 291 | op | * | yes | _none_ | 88, 721 | _none_ |  | `0x000000014170caba` |
| 299 | 291 | 291 | syntax |  | yes | _none_ | 88, 721 | _none_ |  | `0x000000014170caba` |
| 300 | 291 | 291 | syntax |  | yes | _none_ | 88, 721 | _none_ |  | `0x000000014170caba` |
| 301 | 291 | 291 | syntax |  | yes | _none_ | 88, 721 | _none_ |  | `0x000000014170caba` |
| 302 | 291 | 291 | syntax | ) | yes | _none_ | 88, 721 | _none_ |  | `0x000000014170caba` |
| 303 | 291 | 291 | syntax |  | yes | _none_ | 88, 721 | _none_ |  | `0x000000014170caba` |
| 304 | 291 | 291 | variable | puVar2 | yes | 721 | 88, 721 | 822 |  | `0x000000014170caba` |
| 305 | 291 | 291 | syntax |  | yes | _none_ | 88, 721 | _none_ |  | `0x000000014170caba` |
| 306 | 291 | 291 | op | = | yes | 88 | 88, 721 | _none_ |  | `0x000000014170caba` |
| 307 | 291 | 291 | syntax |  | yes | _none_ | 88, 721 | _none_ |  | `0x000000014170caba` |
| 308 | 291 | 291 | variable | 0x16 | yes | 88 | 88, 721 | 1893 |  | `0x000000014170caba` |
| 309 | 276 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 310 | 276 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 311 | 276 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 312 | 276 | 312 | statement |  | no | 90 | 90 | _none_ |  | `0x000000014170cac0` |
| 313 | 312 | 312 | funcname | FUN_141715f74 | yes | 90 | 90 | _none_ |  | `0x000000014170cac0` |
| 314 | 312 | 312 | syntax |  | yes | _none_ | 90 | _none_ |  | `0x000000014170cac0` |
| 315 | 312 | 312 | syntax | ( | yes | _none_ | 90 | _none_ |  | `0x000000014170cac0` |
| 316 | 312 | 312 | syntax |  | yes | _none_ | 90 | _none_ |  | `0x000000014170cac0` |
| 317 | 312 | 312 | syntax | ) | yes | _none_ | 90 | _none_ |  | `0x000000014170cac0` |
| 318 | 276 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 319 | 276 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 320 | 144 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 321 | 144 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 322 | 144 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 323 | 144 | _none_ | syntax | else | yes | _none_ |  | _none_ |  | _none_ |
| 324 | 144 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 325 | 324 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 326 | 324 | _none_ | op | if | yes | 172 | 172 | _none_ |  | `0x000000014170caf5` |
| 327 | 324 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 328 | 324 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 329 | 324 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 330 | 324 | _none_ | variable | _Base | yes | 170 | 170 | 818 |  | `0x000000014170caf5` |
| 331 | 324 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 332 | 324 | _none_ | op | <= | yes | 170 | 170 | _none_ |  | `0x000000014170caf5` |
| 333 | 324 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 334 | 324 | _none_ | variable | pvVar7 | yes | 170 | 170 | 149 |  | `0x000000014170caf5` |
| 335 | 324 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 336 | 324 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 337 | 324 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 338 | 324 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 339 | 324 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 340 | 339 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 341 | 339 | _none_ | syntax | do | yes | _none_ |  | _none_ |  | _none_ |
| 342 | 339 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 343 | 339 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 344 | 339 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 345 | 344 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 346 | 345 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 347 | 346 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 348 | 346 | 348 | statement |  | no | 177 | 177 | _none_ |  | `0x000000014170cafa` |
| 349 | 348 | 348 | variable | uVar5 | yes | 177 | 177 | 467 |  | `0x000000014170cafa` |
| 350 | 348 | 348 | syntax |  | yes | _none_ | 177 | _none_ |  | `0x000000014170cafa` |
| 351 | 348 | 348 | op | = | yes | 177 | 177 | _none_ |  | `0x000000014170cafa` |
| 352 | 348 | 348 | syntax |  | yes | _none_ | 177 | _none_ |  | `0x000000014170cafa` |
| 353 | 348 | 348 | variable | _NumOfElements | yes | 177 | 177 | 1015 |  | `0x000000014170cafa` |
| 354 | 348 | 348 | syntax |  | yes | _none_ | 177 | _none_ |  | `0x000000014170cafa` |
| 355 | 348 | 348 | op | >> | yes | 177 | 177 | _none_ |  | `0x000000014170cafa` |
| 356 | 348 | 348 | syntax |  | yes | _none_ | 177 | _none_ |  | `0x000000014170cafa` |
| 357 | 348 | 348 | variable | 1 | yes | 177 | 177 | 469 |  | `0x000000014170cafa` |
| 358 | 346 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 359 | 346 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 360 | 346 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 361 | 346 | _none_ | op | if | yes | 184 | 184 | _none_ |  | `0x000000014170cafd` |
| 362 | 346 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 363 | 346 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 364 | 346 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 365 | 346 | _none_ | variable | uVar5 | yes | 179 | 179 | 467 |  | `0x000000014170cafa` |
| 366 | 346 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 367 | 346 | _none_ | op | == | yes | 179 | 179 | _none_ |  | `0x000000014170cafa` |
| 368 | 346 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 369 | 346 | _none_ | variable | 0 | yes | 179 | 179 | 475 |  | `0x000000014170cafa` |
| 370 | 346 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 371 | 346 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 372 | 346 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 373 | 346 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 374 | 346 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 375 | 374 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 376 | 374 | 376 | statement |  | no | 424 | 424 | _none_ |  | `0x000000014170cb40` |
| 377 | 376 | 376 | variable | pvVar7 | yes | 424 | 424 | 1164 |  | `0x000000014170cb40` |
| 378 | 376 | 376 | syntax |  | yes | _none_ | 424 | _none_ |  | `0x000000014170cb40` |
| 379 | 376 | 376 | op | = | yes | 424 | 424 | _none_ |  | `0x000000014170cb40` |
| 380 | 376 | 376 | syntax |  | yes | _none_ | 424 | _none_ |  | `0x000000014170cb40` |
| 381 | 376 | 376 | syntax | ( | yes | _none_ | 424 | _none_ |  | `0x000000014170cb40` |
| 382 | 376 | 376 | syntax |  | yes | _none_ | 424 | _none_ |  | `0x000000014170cb40` |
| 383 | 376 | 376 | type | void * | yes | _none_ | 424 | _none_ |  | `0x000000014170cb40` |
| 384 | 376 | 376 | syntax |  | yes | _none_ | 424 | _none_ |  | `0x000000014170cb40` |
| 385 | 376 | 376 | syntax |  | yes | _none_ | 424 | _none_ |  | `0x000000014170cb40` |
| 386 | 376 | 376 | syntax |  | yes | _none_ | 424 | _none_ |  | `0x000000014170cb40` |
| 387 | 376 | 376 | syntax | ) | yes | _none_ | 424 | _none_ |  | `0x000000014170cb40` |
| 388 | 376 | 376 | syntax |  | yes | _none_ | 424 | _none_ |  | `0x000000014170cb40` |
| 389 | 376 | 376 | variable | 0x0 | yes | 424 | 424 | 1924 |  | `0x000000014170cb40` |
| 390 | 374 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 391 | 374 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 392 | 374 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 393 | 374 | _none_ | op | if | yes | 287 | 287 | _none_ |  | `0x000000014170cb46` |
| 394 | 374 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 395 | 374 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 396 | 374 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 397 | 374 | _none_ | variable | _NumOfElements | yes | 282 | 282 | 1015 |  | `0x000000014170cb43` |
| 398 | 374 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 399 | 374 | _none_ | op | == | yes | 282 | 282 | _none_ |  | `0x000000014170cb43` |
| 400 | 374 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 401 | 374 | _none_ | variable | 0 | yes | 282 | 282 | 736 |  | `0x000000014170cb43` |
| 402 | 374 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 403 | 374 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 404 | 374 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 405 | 374 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 406 | 374 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 407 | 406 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 408 | 406 | 408 | statement |  | no | 711 | 710, 711 | _none_ |  | `0x000000014170cac7`, `0x000000014170cae5` |
| 409 | 408 | 408 | op | return | yes | 711 | 710, 711 | _none_ |  | `0x000000014170cac7`, `0x000000014170cae5` |
| 410 | 408 | 408 | syntax |  | yes | _none_ | 710, 711 | _none_ |  | `0x000000014170cac7`, `0x000000014170cae5` |
| 411 | 408 | 408 | variable | 0 | yes | 710 | 710, 711 | 2208 |  | `0x000000014170cac7`, `0x000000014170cae5` |
| 412 | 406 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 413 | 406 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 414 | 374 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 415 | 374 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 416 | 374 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 417 | 416 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 418 | 417 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 419 | 417 | 419 | statement |  | no | 294 | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 420 | 419 | 419 | variable | iVar1 | yes | 294 | 290, 291, 294 | 1927 |  | `0x000000014170cb52` |
| 421 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 422 | 419 | 419 | op | = | yes | 294 | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 423 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 424 | 419 | 419 | syntax | ( | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 425 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 426 | 419 | 419 | op | * | yes | 294 | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 427 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 428 | 419 | 419 | op | * | yes | 291 | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 429 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 430 | 419 | 419 | syntax | ( | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 431 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 432 | 419 | 419 | type | code | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 433 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 434 | 419 | 419 | op | * | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 435 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 436 | 419 | 419 | op | * | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 437 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 438 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 439 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 440 | 419 | 419 | syntax | ) | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 441 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 442 | 419 | 419 | syntax | ( | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 443 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 444 | 419 | 419 | variable | pxVar4 | yes | 290 | 290, 291, 294 | 971 |  | `0x000000014170cb52` |
| 445 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 446 | 419 | 419 | op | + | yes | 290 | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 447 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 448 | 419 | 419 | variable | 0x60 | yes | 290 | 290, 291, 294 | 755 |  | `0x000000014170cb52` |
| 449 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 450 | 419 | 419 | syntax | ) | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 451 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 452 | 419 | 419 | syntax | ) | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 453 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 454 | 419 | 419 | syntax | ( | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 455 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 456 | 419 | 419 | variable | _Key | yes | 294 | 290, 291, 294 | 1130 |  | `0x000000014170cb52` |
| 457 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 458 | 419 | 419 | op | , | yes | 294 | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 459 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 460 | 419 | 419 | variable | _Base | yes | 294 | 290, 291, 294 | 935 |  | `0x000000014170cb52` |
| 461 | 419 | 419 | syntax |  | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 462 | 419 | 419 | syntax | ) | yes | _none_ | 290, 291, 294 | _none_ |  | `0x000000014170cb52` |
| 463 | 417 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 464 | 417 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 465 | 417 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 466 | 417 | _none_ | op | if | yes | 307 | 307 | _none_ |  | `0x000000014170cb58` |
| 467 | 417 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 468 | 417 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 469 | 417 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 470 | 417 | _none_ | variable | iVar1 | yes | 299 | 299 | 1927 |  | `0x000000014170cb56` |
| 471 | 417 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 472 | 417 | _none_ | op | != | yes | 299 | 299 | _none_ |  | `0x000000014170cb56` |
| 473 | 417 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 474 | 417 | _none_ | variable | 0 | yes | 299 | 299 | 778 |  | `0x000000014170cb56` |
| 475 | 417 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 476 | 417 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 477 | 417 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 478 | 417 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 479 | 417 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 480 | 479 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 481 | 479 | 481 | statement |  | no | 713 | 713 | _none_ |  | `0x000000014170cb58` |
| 482 | 481 | 481 | variable | _Base | yes | 713 | 713 | 2214 |  | `0x000000014170cb58` |
| 483 | 481 | 481 | syntax |  | yes | _none_ | 713 | _none_ |  | `0x000000014170cb58` |
| 484 | 481 | 481 | op | = | yes | 713 | 713 | _none_ |  | `0x000000014170cb58` |
| 485 | 481 | 481 | syntax |  | yes | _none_ | 713 | _none_ |  | `0x000000014170cb58` |
| 486 | 481 | 481 | variable | pvVar7 | yes | 713 | 713 | 1166 |  | `0x000000014170cb58` |
| 487 | 479 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 488 | 479 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 489 | 417 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 490 | 417 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 491 | 416 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 492 | 491 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 493 | 491 | 493 | statement |  | no | 707 | 706, 707 | _none_ |  | `0x000000014170cac7`, `0x000000014170cae5` |
| 494 | 493 | 493 | op | return | yes | 707 | 706, 707 | _none_ |  | `0x000000014170cac7`, `0x000000014170cae5` |
| 495 | 493 | 493 | syntax |  | yes | _none_ | 706, 707 | _none_ |  | `0x000000014170cac7`, `0x000000014170cae5` |
| 496 | 493 | 493 | variable | _Base | yes | 706 | 706, 707 | 943 |  | `0x000000014170cac7`, `0x000000014170cae5` |
| 497 | 491 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 498 | 491 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 499 | 346 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 500 | 346 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 501 | 345 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 502 | 501 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 503 | 502 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 504 | 502 | 504 | statement |  | no | 717 | 194, 717 | _none_ |  | `0x000000014170cb03`, `0x000000014170cb0a` |
| 505 | 504 | 504 | variable | uVar6 | yes | 717 | 194, 717 | 2218 |  | `0x000000014170cb03`, `0x000000014170cb0a` |
| 506 | 504 | 504 | syntax |  | yes | _none_ | 194, 717 | _none_ |  | `0x000000014170cb03`, `0x000000014170cb0a` |
| 507 | 504 | 504 | op | = | yes | 717 | 194, 717 | _none_ |  | `0x000000014170cb03`, `0x000000014170cb0a` |
| 508 | 504 | 504 | syntax |  | yes | _none_ | 194, 717 | _none_ |  | `0x000000014170cb03`, `0x000000014170cb0a` |
| 509 | 504 | 504 | variable | uVar5 | yes | 194 | 194, 717 | 467 |  | `0x000000014170cb03`, `0x000000014170cb0a` |
| 510 | 504 | 504 | syntax |  | yes | _none_ | 194, 717 | _none_ |  | `0x000000014170cb03`, `0x000000014170cb0a` |
| 511 | 504 | 504 | op | - | yes | 194 | 194, 717 | _none_ |  | `0x000000014170cb03`, `0x000000014170cb0a` |
| 512 | 504 | 504 | syntax |  | yes | _none_ | 194, 717 | _none_ |  | `0x000000014170cb03`, `0x000000014170cb0a` |
| 513 | 504 | 504 | variable | 1 | yes | 194 | 194, 717 | 2211 |  | `0x000000014170cb03`, `0x000000014170cb0a` |
| 514 | 502 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 515 | 502 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 516 | 502 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 517 | 502 | _none_ | op | if | yes | 200 | 200 | _none_ |  | `0x000000014170cb0a` |
| 518 | 502 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 519 | 502 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 520 | 502 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 521 | 502 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 522 | 502 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 523 | 502 | _none_ | variable | _NumOfElements | yes | 618 | 618 | 1015 |  | `0x000000014170caff` |
| 524 | 502 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 525 | 502 | _none_ | op | & | yes | 618 | 618 | _none_ |  | `0x000000014170caff` |
| 526 | 502 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 527 | 502 | _none_ | variable | 1 | yes | 618 | 618 | 1907 |  | `0x000000014170caff` |
| 528 | 502 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 529 | 502 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 530 | 502 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 531 | 502 | _none_ | op | != | yes | 189 | 189 | _none_ |  | `0x000000014170caff` |
| 532 | 502 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 533 | 502 | _none_ | variable | 0 | yes | 189 | 189 | 1909 |  | `0x000000014170caff` |
| 534 | 502 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 535 | 502 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 536 | 502 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 537 | 502 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 538 | 502 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 539 | 538 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 540 | 538 | 540 | statement |  | no | 718 | 718 | _none_ |  | `0x000000014170cb0a` |
| 541 | 540 | 540 | variable | uVar6 | yes | 718 | 718 | 2219 |  | `0x000000014170cb0a` |
| 542 | 540 | 540 | syntax |  | yes | _none_ | 718 | _none_ |  | `0x000000014170cb0a` |
| 543 | 540 | 540 | op | = | yes | 718 | 718 | _none_ |  | `0x000000014170cb0a` |
| 544 | 540 | 540 | syntax |  | yes | _none_ | 718 | _none_ |  | `0x000000014170cb0a` |
| 545 | 540 | 540 | variable | uVar5 | yes | 718 | 718 | 467 |  | `0x000000014170cb0a` |
| 546 | 538 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 547 | 538 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 548 | 502 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 549 | 502 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 550 | 501 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 551 | 550 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 552 | 550 | 552 | statement |  | no | 724 | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 553 | 552 | 552 | variable | pvVar8 | yes | 724 | 206, 213, 723, 724 | 558 |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 554 | 552 | 552 | syntax |  | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 555 | 552 | 552 | op | = | yes | 724 | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 556 | 552 | 552 | syntax |  | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 557 | 552 | 552 | syntax | ( | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 558 | 552 | 552 | syntax |  | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 559 | 552 | 552 | type | void * | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 560 | 552 | 552 | syntax |  | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 561 | 552 | 552 | syntax |  | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 562 | 552 | 552 | syntax |  | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 563 | 552 | 552 | syntax | ) | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 564 | 552 | 552 | syntax |  | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 565 | 552 | 552 | syntax | ( | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 566 | 552 | 552 | syntax |  | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 567 | 552 | 552 | variable | uVar6 | yes | 206 | 206, 213, 723, 724 | 1027 |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 568 | 552 | 552 | syntax |  | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 569 | 552 | 552 | op | * | yes | 206 | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 570 | 552 | 552 | syntax |  | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 571 | 552 | 552 | variable | _SizeOfElements | yes | 206 | 206, 213, 723, 724 | 1210 |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 572 | 552 | 552 | syntax |  | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 573 | 552 | 552 | op | + | yes | 213 | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 574 | 552 | 552 | syntax |  | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 575 | 552 | 552 | syntax | ( | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 576 | 552 | 552 | syntax |  | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 577 | 552 | 552 | type | int8 | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 578 | 552 | 552 | syntax |  | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 579 | 552 | 552 | syntax |  | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 580 | 552 | 552 | syntax |  | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 581 | 552 | 552 | syntax | ) | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 582 | 552 | 552 | syntax |  | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 583 | 552 | 552 | variable | _Base | yes | 723 | 206, 213, 723, 724 | 935 |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 584 | 552 | 552 | syntax |  | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 585 | 552 | 552 | syntax | ) | yes | _none_ | 206, 213, 723, 724 | _none_ |  | `0x000000014170cb11`, `0x000000014170cb15` |
| 586 | 550 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 587 | 550 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 588 | 550 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 589 | 550 | 589 | statement |  | no | 224 | 224 | _none_ |  | `0x000000014170cb1b` |
| 590 | 589 | 589 | variable | pxVar3 | yes | 224 | 224 | 588 |  | `0x000000014170cb1b` |
| 591 | 589 | 589 | syntax |  | yes | _none_ | 224 | _none_ |  | `0x000000014170cb1b` |
| 592 | 589 | 589 | op | = | yes | 224 | 224 | _none_ |  | `0x000000014170cb1b` |
| 593 | 589 | 589 | syntax |  | yes | _none_ | 224 | _none_ |  | `0x000000014170cb1b` |
| 594 | 589 | 589 | variable | pxVar4 | yes | 224 | 224 | 971 |  | `0x000000014170cb1b` |
| 595 | 589 | 589 | syntax |  | yes | _none_ | 224 | _none_ |  | `0x000000014170cb1b` |
| 596 | 589 | 589 | op | + | yes | 224 | 224 | _none_ |  | `0x000000014170cb1b` |
| 597 | 589 | 589 | syntax |  | yes | _none_ | 224 | _none_ |  | `0x000000014170cb1b` |
| 598 | 589 | 589 | variable | -8 | yes | 224 | 224 | 1913 |  | `0x000000014170cb1b` |
| 599 | 550 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 600 | 550 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 601 | 550 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 602 | 550 | 602 | statement |  | no | 225 | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 603 | 602 | 602 | variable | iVar1 | yes | 225 | 221, 222, 225 | 1915 |  | `0x000000014170cb1b` |
| 604 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 605 | 602 | 602 | op | = | yes | 225 | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 606 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 607 | 602 | 602 | syntax | ( | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 608 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 609 | 602 | 602 | op | * | yes | 225 | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 610 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 611 | 602 | 602 | op | * | yes | 222 | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 612 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 613 | 602 | 602 | syntax | ( | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 614 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 615 | 602 | 602 | type | code | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 616 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 617 | 602 | 602 | op | * | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 618 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 619 | 602 | 602 | op | * | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 620 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 621 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 622 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 623 | 602 | 602 | syntax | ) | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 624 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 625 | 602 | 602 | syntax | ( | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 626 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 627 | 602 | 602 | variable | pxVar4 | yes | 221 | 221, 222, 225 | 971 |  | `0x000000014170cb1b` |
| 628 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 629 | 602 | 602 | op | + | yes | 221 | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 630 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 631 | 602 | 602 | variable | 0x60 | yes | 221 | 221, 222, 225 | 581 |  | `0x000000014170cb1b` |
| 632 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 633 | 602 | 602 | syntax | ) | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 634 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 635 | 602 | 602 | syntax | ) | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 636 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 637 | 602 | 602 | syntax | ( | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 638 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 639 | 602 | 602 | variable | _Key | yes | 225 | 221, 222, 225 | 1130 |  | `0x000000014170cb1b` |
| 640 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 641 | 602 | 602 | op | , | yes | 225 | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 642 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 643 | 602 | 602 | variable | pvVar8 | yes | 225 | 221, 222, 225 | 558 |  | `0x000000014170cb1b` |
| 644 | 602 | 602 | syntax |  | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 645 | 602 | 602 | syntax | ) | yes | _none_ | 221, 222, 225 | _none_ |  | `0x000000014170cb1b` |
| 646 | 550 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 647 | 550 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 648 | 550 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 649 | 550 | 649 | statement |  | no | 312 | 312 | _none_ |  | `0x000000014170cb1b` |
| 650 | 649 | 649 | variable | pxVar4 | yes | 312 | 312 | 806 |  | `0x000000014170cb1b` |
| 651 | 649 | 649 | syntax |  | yes | _none_ | 312 | _none_ |  | `0x000000014170cb1b` |
| 652 | 649 | 649 | op | = | yes | 312 | 312 | _none_ |  | `0x000000014170cb1b` |
| 653 | 649 | 649 | syntax |  | yes | _none_ | 312 | _none_ |  | `0x000000014170cb1b` |
| 654 | 649 | 649 | variable | pxVar3 | yes | 312 | 312 | 954 |  | `0x000000014170cb1b` |
| 655 | 649 | 649 | syntax |  | yes | _none_ | 312 | _none_ |  | `0x000000014170cb1b` |
| 656 | 649 | 649 | op | + | yes | 312 | 312 | _none_ |  | `0x000000014170cb1b` |
| 657 | 649 | 649 | syntax |  | yes | _none_ | 312 | _none_ |  | `0x000000014170cb1b` |
| 658 | 649 | 649 | variable | 8 | yes | 312 | 312 | 808 |  | `0x000000014170cb1b` |
| 659 | 550 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 660 | 550 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 661 | 345 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 662 | 345 | _none_ | op | if | yes | 235 | 235 | _none_ |  | `0x000000014170cb21` |
| 663 | 345 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 664 | 345 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 665 | 345 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 666 | 345 | _none_ | variable | iVar1 | yes | 230 | 230 | 1915 |  | `0x000000014170cb1f` |
| 667 | 345 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 668 | 345 | _none_ | op | == | yes | 230 | 230 | _none_ |  | `0x000000014170cb1f` |
| 669 | 345 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 670 | 345 | _none_ | variable | 0 | yes | 230 | 230 | 604 |  | `0x000000014170cb1f` |
| 671 | 345 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 672 | 345 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 673 | 345 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 674 | 345 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 675 | 345 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 676 | 675 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 677 | 675 | 677 | statement |  | no | 709 | 708, 709 | _none_ |  | `0x000000014170cac7`, `0x000000014170cae5` |
| 678 | 677 | 677 | op | return | yes | 709 | 708, 709 | _none_ |  | `0x000000014170cac7`, `0x000000014170cae5` |
| 679 | 677 | 677 | syntax |  | yes | _none_ | 708, 709 | _none_ |  | `0x000000014170cac7`, `0x000000014170cae5` |
| 680 | 677 | 677 | variable | pvVar8 | yes | 708 | 708, 709 | 1169 |  | `0x000000014170cac7`, `0x000000014170cae5` |
| 681 | 675 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 682 | 675 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 683 | 345 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 684 | 345 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 685 | 344 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 686 | 685 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 687 | 686 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 688 | 686 | _none_ | op | if | yes | 237 | 237 | _none_ |  | `0x000000014170cb23` |
| 689 | 686 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 690 | 686 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 691 | 686 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 692 | 686 | _none_ | variable | iVar1 | yes | 229 | 229 | 1915 |  | `0x000000014170cb1f` |
| 693 | 686 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 694 | 686 | _none_ | op | < | yes | 229 | 229 | _none_ |  | `0x000000014170cb1f` |
| 695 | 686 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 696 | 686 | _none_ | variable | 0 | yes | 229 | 229 | 2212 |  | `0x000000014170cb1f` |
| 697 | 686 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 698 | 686 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 699 | 686 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 700 | 686 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 701 | 686 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 702 | 701 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 703 | 701 | 703 | statement |  | no | 729 | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 704 | 703 | 703 | variable | pvVar7 | yes | 729 | 241, 728, 729 | 630 |  | `0x000000014170cb28` |
| 705 | 703 | 703 | syntax |  | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 706 | 703 | 703 | op | = | yes | 729 | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 707 | 703 | 703 | syntax |  | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 708 | 703 | 703 | syntax | ( | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 709 | 703 | 703 | syntax |  | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 710 | 703 | 703 | type | void * | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 711 | 703 | 703 | syntax |  | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 712 | 703 | 703 | syntax |  | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 713 | 703 | 703 | syntax |  | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 714 | 703 | 703 | syntax | ) | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 715 | 703 | 703 | syntax |  | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 716 | 703 | 703 | syntax | ( | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 717 | 703 | 703 | syntax |  | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 718 | 703 | 703 | syntax | ( | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 719 | 703 | 703 | syntax |  | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 720 | 703 | 703 | type | int8 | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 721 | 703 | 703 | syntax |  | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 722 | 703 | 703 | syntax |  | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 723 | 703 | 703 | syntax |  | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 724 | 703 | 703 | syntax | ) | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 725 | 703 | 703 | syntax |  | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 726 | 703 | 703 | variable | pvVar8 | yes | 728 | 241, 728, 729 | 1169 |  | `0x000000014170cb28` |
| 727 | 703 | 703 | syntax |  | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 728 | 703 | 703 | op | - | yes | 241 | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 729 | 703 | 703 | syntax |  | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 730 | 703 | 703 | variable | _SizeOfElements | yes | 241 | 241, 728, 729 | 1193 |  | `0x000000014170cb28` |
| 731 | 703 | 703 | syntax |  | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 732 | 703 | 703 | syntax | ) | yes | _none_ | 241, 728, 729 | _none_ |  | `0x000000014170cb28` |
| 733 | 701 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 734 | 701 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 735 | 701 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 736 | 701 | 736 | statement |  | no | 714 | 714 | _none_ |  | `0x000000014170cb2b` |
| 737 | 736 | 736 | variable | uVar5 | yes | 714 | 714 | 2215 |  | `0x000000014170cb2b` |
| 738 | 736 | 736 | syntax |  | yes | _none_ | 714 | _none_ |  | `0x000000014170cb2b` |
| 739 | 736 | 736 | op | = | yes | 714 | 714 | _none_ |  | `0x000000014170cb2b` |
| 740 | 736 | 736 | syntax |  | yes | _none_ | 714 | _none_ |  | `0x000000014170cb2b` |
| 741 | 736 | 736 | variable | uVar6 | yes | 714 | 714 | 1004 |  | `0x000000014170cb2b` |
| 742 | 701 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 743 | 701 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 744 | 686 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 745 | 686 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 746 | 686 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 747 | 686 | _none_ | syntax | else | yes | _none_ |  | _none_ |  | _none_ |
| 748 | 686 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 749 | 686 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 750 | 686 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 751 | 750 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 752 | 750 | 752 | statement |  | no | 727 | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 753 | 752 | 752 | variable | _Base | yes | 727 | 263, 726, 727 | 688 |  | `0x000000014170cb2d` |
| 754 | 752 | 752 | syntax |  | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 755 | 752 | 752 | op | = | yes | 727 | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 756 | 752 | 752 | syntax |  | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 757 | 752 | 752 | syntax | ( | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 758 | 752 | 752 | syntax |  | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 759 | 752 | 752 | type | void * | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 760 | 752 | 752 | syntax |  | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 761 | 752 | 752 | syntax |  | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 762 | 752 | 752 | syntax |  | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 763 | 752 | 752 | syntax | ) | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 764 | 752 | 752 | syntax |  | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 765 | 752 | 752 | syntax | ( | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 766 | 752 | 752 | syntax |  | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 767 | 752 | 752 | syntax | ( | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 768 | 752 | 752 | syntax |  | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 769 | 752 | 752 | type | int8 | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 770 | 752 | 752 | syntax |  | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 771 | 752 | 752 | syntax |  | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 772 | 752 | 752 | syntax |  | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 773 | 752 | 752 | syntax | ) | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 774 | 752 | 752 | syntax |  | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 775 | 752 | 752 | variable | pvVar8 | yes | 726 | 263, 726, 727 | 1169 |  | `0x000000014170cb2d` |
| 776 | 752 | 752 | syntax |  | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 777 | 752 | 752 | op | + | yes | 263 | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 778 | 752 | 752 | syntax |  | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 779 | 752 | 752 | variable | _SizeOfElements | yes | 263 | 263, 726, 727 | 1193 |  | `0x000000014170cb2d` |
| 780 | 752 | 752 | syntax |  | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 781 | 752 | 752 | syntax | ) | yes | _none_ | 263, 726, 727 | _none_ |  | `0x000000014170cb2d` |
| 782 | 750 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 783 | 750 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 784 | 686 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 785 | 686 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 786 | 685 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 787 | 786 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 788 | 786 | 788 | statement |  | no | 716 | 716 | _none_ |  | `0x000000014170cb37` |
| 789 | 788 | 788 | variable | _NumOfElements | yes | 716 | 716 | 2217 |  | `0x000000014170cb37` |
| 790 | 788 | 788 | syntax |  | yes | _none_ | 716 | _none_ |  | `0x000000014170cb37` |
| 791 | 788 | 788 | op | = | yes | 716 | 716 | _none_ |  | `0x000000014170cb37` |
| 792 | 788 | 788 | syntax |  | yes | _none_ | 716 | _none_ |  | `0x000000014170cb37` |
| 793 | 788 | 788 | variable | uVar5 | yes | 716 | 716 | 1012 |  | `0x000000014170cb37` |
| 794 | 786 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 795 | 786 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 796 | 339 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 797 | 339 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 798 | 339 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 799 | 339 | _none_ | op | while | yes | 260 | 260 | _none_ |  | `0x000000014170cb37` |
| 800 | 339 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 801 | 339 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 802 | 339 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 803 | 339 | _none_ | variable | _Base | yes | 259 | 259 | 932 |  | `0x000000014170cb37` |
| 804 | 339 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 805 | 339 | _none_ | op | <= | yes | 259 | 259 | _none_ |  | `0x000000014170cb37` |
| 806 | 339 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 807 | 339 | _none_ | variable | pvVar7 | yes | 259 | 259 | 1042 |  | `0x000000014170cb37` |
| 808 | 339 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 809 | 339 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 810 | 339 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 811 | 339 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 812 | 324 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 813 | 324 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 814 | 143 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 815 | 814 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 816 | 814 | 816 | statement |  | no | 136 | 136, 330 | _none_ |  | `0x000000014170cac7`, `0x000000014170cae5` |
| 817 | 816 | 816 | op | return | yes | 136 | 136, 330 | _none_ |  | `0x000000014170cac7`, `0x000000014170cae5` |
| 818 | 816 | 816 | syntax |  | yes | _none_ | 136, 330 | _none_ |  | `0x000000014170cac7`, `0x000000014170cae5` |
| 819 | 816 | 816 | variable | 0 | yes | 330 | 136, 330 | 2206 |  | `0x000000014170cac7`, `0x000000014170cae5` |
| 820 | 814 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 821 | 814 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 822 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 823 | 0 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 824 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 825 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |

#### Raw Clang markup

```xml

<function>
  <syntax></syntax>
  <break indent="0"/>
  <funcproto>
    <return_type varref="0x358">
      <type color="0x2" id="0xeb85233ac29a7283">void *</type>
      <syntax></syntax>
      <syntax></syntax>
    </return_type>
    <syntax> </syntax>
    <syntax color="0x0">__cdecl</syntax>
    <break indent="0"/>
    <funcname color="0x3">bsearch</funcname>
    <syntax></syntax>
    <syntax open="234">(</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000000">
      <type color="0x2" id="0xeb85233ac29a7283">void *</type>
      <syntax> </syntax>
      <variable color="0x6">_Key</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000001">
      <type color="0x2" id="0xeb85233ac29a7283">void *</type>
      <syntax> </syntax>
      <variable color="0x6">_Base</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000002">
      <type color="0x2" id="0xc085d8972fcea1df">size_t</type>
      <syntax> </syntax>
      <variable color="0x6">_NumOfElements</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000003">
      <type color="0x2" id="0xc085d8972fcea1df">size_t</type>
      <syntax> </syntax>
      <variable color="0x6">_SizeOfElements</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <break indent="7"/>
    <vardecl symref="0x4000000000000004">
      <type color="0x2" id="0xe41c4fa700807f37">_PtFuncCompare *</type>
      <syntax> </syntax>
      <variable color="0x6">_PtFuncCompare</variable>
    </vardecl>
    <syntax></syntax>
    <syntax close="234">)</syntax>
  </funcproto>
  <break indent="0"/>
  <syntax></syntax>
  <break indent="0"/>
  <syntax>{</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000014">
    <type color="0x2" id="0xc000fe2ec290219f">int4</type>
    <syntax> </syntax>
    <variable color="0x4">iVar1</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000015">
    <type color="0x2" id="0xd0756c6f90327283">ulong *</type>
    <syntax> </syntax>
    <variable color="0x4">puVar2</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000016">
    <type color="0x2">BADSPACEBASE</type>
    <syntax> </syntax>
    <op>*</op>
    <syntax></syntax>
    <variable color="0x4">in_RSP</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000018">
    <type color="0x2" id="0xf56e6b6d9089e9a9">undefined1</type>
    <syntax> </syntax>
    <op>*</op>
    <syntax></syntax>
    <variable color="0x4">pxVar4</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000017">
    <type color="0x2" id="0xf56e6b6d9089e9a9">undefined1</type>
    <syntax> </syntax>
    <op>*</op>
    <syntax></syntax>
    <variable color="0x4">pxVar3</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000019">
    <type color="0x2" id="0xc0008520c2902193">uint8</type>
    <syntax> </syntax>
    <variable color="0x4">uVar5</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000001a">
    <type color="0x2" id="0xc0008520c2902193">uint8</type>
    <syntax> </syntax>
    <variable color="0x4">uVar6</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000001b">
    <type color="0x2" id="0xeb85233ac29a7283">void *</type>
    <syntax> </syntax>
    <variable color="0x4">pvVar7</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000001c">
    <type color="0x2" id="0xeb85233ac29a7283">void *</type>
    <syntax> </syntax>
    <variable color="0x4">pvVar8</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000001d">
    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
    <syntax> </syntax>
    <variable color="0x4">in_stack_00000028</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000013">
    <type color="0x2" id="0xf56e6b6d9089e9a9">undefined1</type>
    <syntax> </syntax>
    <variable color="0x4">axStack_38</variable>
    <syntax> </syntax>
    <syntax open="272">[</syntax>
    <syntax></syntax>
    <syntax color="0x5">56</syntax>
    <syntax></syntax>
    <syntax close="272">]</syntax>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <block blockref="0">
    <block blockref="0">
      <block blockref="0">
        <block blockref="0">
          <block blockref="0">
            <syntax></syntax>
            <break indent="2"/>
            <statement opref="0x2c1">
              <variable color="0x4" varref="0x40" opref="0x2c1">pxVar4</variable>
              <syntax> </syntax>
              <op opref="0x2c1">=</op>
              <syntax> </syntax>
              <variable color="0x4" opref="0x2c1">axStack_38</variable>
            </statement>
            <syntax></syntax>
            <syntax>;</syntax>
            <break indent="2"/>
            <statement opref="0x2d0">
              <variable color="0x4" varref="0x95" opref="0x2d0">pvVar7</variable>
              <syntax> </syntax>
              <op opref="0x2d0">=</op>
              <syntax> </syntax>
              <syntax open="283">(</syntax>
              <syntax></syntax>
              <type color="0x2" id="0xeb85233ac29a7283">void *</type>
              <syntax></syntax>
              <syntax></syntax>
              <syntax></syntax>
              <syntax close="283">)</syntax>
              <syntax></syntax>
              <syntax open="285">(</syntax>
              <syntax></syntax>
              <syntax open="287">(</syntax>
              <syntax></syntax>
              <variable color="0x6" varref="0x333" opref="0x1f">_NumOfElements</variable>
              <syntax> </syntax>
              <op opref="0x1f">-</op>
              <syntax> </syntax>
              <variable color="0x5" varref="0x8a2" opref="0x1f">1</variable>
              <syntax></syntax>
              <syntax close="287">)</syntax>
              <syntax> </syntax>
              <op opref="0x32">*</op>
              <syntax> </syntax>
              <variable color="0x6" varref="0x334" opref="0x32">_SizeOfElements</variable>
              <syntax> </syntax>
              <op opref="0x39">+</op>
              <syntax> </syntax>
              <syntax open="289">(</syntax>
              <syntax></syntax>
              <type color="0x2" id="0xc000fe2ec2902193">int8</type>
              <syntax></syntax>
              <syntax></syntax>
              <syntax></syntax>
              <syntax close="289">)</syntax>
              <syntax></syntax>
              <variable color="0x6" varref="0x332" opref="0x2cf">_Base</variable>
              <syntax></syntax>
              <syntax close="285">)</syntax>
            </statement>
            <syntax></syntax>
            <syntax>;</syntax>
          </block>
        </block>
      </block>
      <break indent="2"/>
      <op color="0x0" opref="0x9f">if</op>
      <syntax> </syntax>
      <syntax open="291">(</syntax>
      <syntax></syntax>
      <syntax open="292">(</syntax>
      <syntax></syntax>
      <syntax open="293">(</syntax>
      <syntax></syntax>
      <syntax open="294">(</syntax>
      <syntax></syntax>
      <variable color="0x6" varref="0x332" opref="0x44">_Base</variable>
      <syntax> </syntax>
      <op opref="0x44">==</op>
      <syntax> </syntax>
      <syntax open="297">(</syntax>
      <syntax></syntax>
      <type color="0x2" id="0xeb85233ac29a7283">void *</type>
      <syntax></syntax>
      <syntax></syntax>
      <syntax></syntax>
      <syntax close="297">)</syntax>
      <syntax></syntax>
      <variable color="0x5" varref="0xb5" opref="0x44">0x0</variable>
      <syntax></syntax>
      <syntax close="294">)</syntax>
      <syntax> </syntax>
      <op>&amp;&amp;</op>
      <syntax> </syntax>
      <syntax open="299">(</syntax>
      <syntax></syntax>
      <statement opref="0x54">
        <variable color="0x6" varref="0x333" opref="0x4f">_NumOfElements</variable>
        <syntax> </syntax>
        <op opref="0x4f">!=</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0xd1" opref="0x4f">0</variable>
      </statement>
      <syntax></syntax>
      <syntax close="299">)</syntax>
      <syntax></syntax>
      <syntax close="293">)</syntax>
      <syntax> </syntax>
      <op>||</op>
      <syntax> </syntax>
      <syntax open="303">(</syntax>
      <syntax></syntax>
      <statement opref="0x92">
        <variable color="0x6" varref="0x334" opref="0x8d">_SizeOfElements</variable>
        <syntax> </syntax>
        <op opref="0x8d">==</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x173" opref="0x8d">0</variable>
      </statement>
      <syntax></syntax>
      <syntax close="303">)</syntax>
      <syntax></syntax>
      <syntax close="292">)</syntax>
      <syntax> </syntax>
      <op>||</op>
      <break indent="5"/>
      <syntax open="307">(</syntax>
      <syntax></syntax>
      <statement opref="0x9f">
        <variable color="0x4" varref="0x892" opref="0x9a">in_stack_00000028</variable>
        <syntax> </syntax>
        <op opref="0x9a">==</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x76e" opref="0x9a">0</variable>
      </statement>
      <syntax></syntax>
      <syntax close="307">)</syntax>
      <syntax></syntax>
      <syntax close="291">)</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="4">
        <break indent="4"/>
        <statement opref="0x56">
          <variable color="0x4" varref="0x336" opref="0x56">puVar2</variable>
          <syntax> </syntax>
          <op opref="0x56">=</op>
          <syntax> </syntax>
          <funcname color="0x3" opref="0x56">__doserrno</funcname>
          <syntax></syntax>
          <syntax open="316">(</syntax>
          <syntax></syntax>
          <syntax close="316">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x58">
          <op opref="0x58">*</op>
          <syntax></syntax>
          <syntax open="321">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xf56e6b6d6e221707">undefined4</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="321">)</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x336" opref="0x2d1">puVar2</variable>
          <syntax> </syntax>
          <op opref="0x58">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x765" opref="0x58">0x16</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x5a">
          <funcname color="0x3" opref="0x5a">FUN_141715f74</funcname>
          <syntax></syntax>
          <syntax open="326">(</syntax>
          <syntax></syntax>
          <syntax close="326">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
      <break indent="2"/>
      <syntax color="0x0">else</syntax>
      <block blockref="5">
        <syntax> </syntax>
        <op color="0x0" opref="0xac">if</op>
        <syntax> </syntax>
        <syntax open="328">(</syntax>
        <syntax></syntax>
        <variable color="0x6" varref="0x332" opref="0xaa">_Base</variable>
        <syntax> </syntax>
        <op opref="0xaa">&lt;=</op>
        <syntax> </syntax>
        <variable color="0x4" varref="0x95" opref="0xaa">pvVar7</variable>
        <syntax></syntax>
        <syntax close="328">)</syntax>
        <syntax> </syntax>
        <syntax>{</syntax>
        <block blockref="6">
          <break indent="4"/>
          <syntax color="0x0">do</syntax>
          <syntax> </syntax>
          <syntax>{</syntax>
          <block blockref="6">
            <block blockref="6">
              <block blockref="6">
                <break indent="6"/>
                <statement opref="0xb1">
                  <variable color="0x4" varref="0x1d3" opref="0xb1">uVar5</variable>
                  <syntax> </syntax>
                  <op opref="0xb1">=</op>
                  <syntax> </syntax>
                  <variable color="0x6" varref="0x3f7" opref="0xb1">_NumOfElements</variable>
                  <syntax> </syntax>
                  <op opref="0xb1">&gt;&gt;</op>
                  <syntax> </syntax>
                  <variable color="0x5" varref="0x1d5" opref="0xb1">1</variable>
                </statement>
                <syntax></syntax>
                <syntax>;</syntax>
                <break indent="6"/>
                <op color="0x0" opref="0xb8">if</op>
                <syntax> </syntax>
                <syntax open="339">(</syntax>
                <syntax></syntax>
                <variable color="0x4" varref="0x1d3" opref="0xb3">uVar5</variable>
                <syntax> </syntax>
                <op opref="0xb3">==</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0x1db" opref="0xb3">0</variable>
                <syntax></syntax>
                <syntax close="339">)</syntax>
                <syntax> </syntax>
                <syntax>{</syntax>
                <block blockref="7">
                  <break indent="8"/>
                  <statement opref="0x1a8">
                    <variable color="0x4" varref="0x48c" opref="0x1a8">pvVar7</variable>
                    <syntax> </syntax>
                    <op opref="0x1a8">=</op>
                    <syntax> </syntax>
                    <syntax open="346">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xeb85233ac29a7283">void *</type>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="346">)</syntax>
                    <syntax></syntax>
                    <variable color="0x5" varref="0x784" opref="0x1a8">0x0</variable>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                  <break indent="8"/>
                  <op color="0x0" opref="0x11f">if</op>
                  <syntax> </syntax>
                  <syntax open="348">(</syntax>
                  <syntax></syntax>
                  <variable color="0x6" varref="0x3f7" opref="0x11a">_NumOfElements</variable>
                  <syntax> </syntax>
                  <op opref="0x11a">==</op>
                  <syntax> </syntax>
                  <variable color="0x5" varref="0x2e0" opref="0x11a">0</variable>
                  <syntax></syntax>
                  <syntax close="348">)</syntax>
                  <syntax> </syntax>
                  <syntax>{</syntax>
                  <block blockref="11">
                    <break indent="10"/>
                    <statement opref="0x2c7">
                      <op color="0x0" opref="0x2c7">return</op>
                      <syntax> </syntax>
                      <variable color="0x5" varref="0x8a0" opref="0x2c6">0</variable>
                    </statement>
                    <syntax></syntax>
                    <syntax>;</syntax>
                  </block>
                  <break indent="8"/>
                  <syntax>}</syntax>
                  <block blockref="8">
                    <block blockref="8">
                      <break indent="8"/>
                      <statement opref="0x126">
                        <variable color="0x4" varref="0x787" opref="0x126">iVar1</variable>
                        <syntax> </syntax>
                        <op opref="0x126">=</op>
                        <syntax> </syntax>
                        <syntax open="358">(</syntax>
                        <syntax></syntax>
                        <op opref="0x126">*</op>
                        <syntax></syntax>
                        <op opref="0x123">*</op>
                        <syntax></syntax>
                        <syntax open="361">(</syntax>
                        <syntax></syntax>
                        <type color="0x2" id="0xc0000085c891cf65">code</type>
                        <syntax> </syntax>
                        <op>*</op>
                        <syntax></syntax>
                        <op>*</op>
                        <syntax></syntax>
                        <syntax></syntax>
                        <syntax></syntax>
                        <syntax close="361">)</syntax>
                        <syntax></syntax>
                        <syntax open="365">(</syntax>
                        <syntax></syntax>
                        <variable color="0x4" varref="0x3cb" opref="0x122">pxVar4</variable>
                        <syntax> </syntax>
                        <op opref="0x122">+</op>
                        <syntax> </syntax>
                        <variable color="0x5" varref="0x2f3" opref="0x122">0x60</variable>
                        <syntax></syntax>
                        <syntax close="365">)</syntax>
                        <syntax></syntax>
                        <syntax close="358">)</syntax>
                        <syntax></syntax>
                        <syntax open="366">(</syntax>
                        <syntax></syntax>
                        <variable color="0x6" varref="0x46a" opref="0x126">_Key</variable>
                        <syntax></syntax>
                        <op opref="0x126">,</op>
                        <syntax></syntax>
                        <variable color="0x6" varref="0x3a7" opref="0x126">_Base</variable>
                        <syntax></syntax>
                        <syntax close="366">)</syntax>
                      </statement>
                      <syntax></syntax>
                      <syntax>;</syntax>
                      <break indent="8"/>
                      <op color="0x0" opref="0x133">if</op>
                      <syntax> </syntax>
                      <syntax open="368">(</syntax>
                      <syntax></syntax>
                      <variable color="0x4" varref="0x787" opref="0x12b">iVar1</variable>
                      <syntax> </syntax>
                      <op opref="0x12b">!=</op>
                      <syntax> </syntax>
                      <variable color="0x5" varref="0x30a" opref="0x12b">0</variable>
                      <syntax></syntax>
                      <syntax close="368">)</syntax>
                      <syntax> </syntax>
                      <syntax>{</syntax>
                      <block blockref="9">
                        <break indent="10"/>
                        <statement opref="0x2c9">
                        <variable color="0x6" varref="0x8a6" opref="0x2c9">_Base</variable>
                        <syntax> </syntax>
                        <op opref="0x2c9">=</op>
                        <syntax> </syntax>
                        <variable color="0x4" varref="0x48e" opref="0x2c9">pvVar7</variable>
                        </statement>
                        <syntax></syntax>
                        <syntax>;</syntax>
                      </block>
                      <break indent="8"/>
                      <syntax>}</syntax>
                    </block>
                    <block blockref="10">
                      <break indent="8"/>
                      <statement opref="0x2c3">
                        <op color="0x0" opref="0x2c3">return</op>
                        <syntax> </syntax>
                        <variable color="0x6" varref="0x3af" opref="0x2c2">_Base</variable>
                      </statement>
                      <syntax></syntax>
                      <syntax>;</syntax>
                    </block>
                  </block>
                </block>
                <break indent="6"/>
                <syntax>}</syntax>
              </block>
              <block blockref="12">
                <block blockref="12">
                  <break indent="6"/>
                  <statement opref="0x2cd">
                    <variable color="0x4" varref="0x8aa" opref="0x2cd">uVar6</variable>
                    <syntax> </syntax>
                    <op opref="0x2cd">=</op>
                    <syntax> </syntax>
                    <variable color="0x4" varref="0x1d3" opref="0xc2">uVar5</variable>
                    <syntax> </syntax>
                    <op opref="0xc2">-</op>
                    <syntax> </syntax>
                    <variable color="0x5" varref="0x8a3" opref="0xc2">1</variable>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                  <break indent="6"/>
                  <op color="0x0" opref="0xc8">if</op>
                  <syntax> </syntax>
                  <syntax open="381">(</syntax>
                  <syntax></syntax>
                  <syntax open="383">(</syntax>
                  <syntax></syntax>
                  <variable color="0x6" varref="0x3f7" opref="0x26a">_NumOfElements</variable>
                  <syntax> </syntax>
                  <op opref="0x26a">&amp;</op>
                  <syntax> </syntax>
                  <variable color="0x5" varref="0x773" opref="0x26a">1</variable>
                  <syntax></syntax>
                  <syntax close="383">)</syntax>
                  <syntax> </syntax>
                  <op opref="0xbd">!=</op>
                  <syntax> </syntax>
                  <variable color="0x5" varref="0x775" opref="0xbd">0</variable>
                  <syntax></syntax>
                  <syntax close="381">)</syntax>
                  <syntax> </syntax>
                  <syntax>{</syntax>
                  <block blockref="13">
                    <break indent="8"/>
                    <statement opref="0x2ce">
                      <variable color="0x4" varref="0x8ab" opref="0x2ce">uVar6</variable>
                      <syntax> </syntax>
                      <op opref="0x2ce">=</op>
                      <syntax> </syntax>
                      <variable color="0x4" varref="0x1d3" opref="0x2ce">uVar5</variable>
                    </statement>
                    <syntax></syntax>
                    <syntax>;</syntax>
                  </block>
                  <break indent="6"/>
                  <syntax>}</syntax>
                </block>
                <block blockref="14">
                  <break indent="6"/>
                  <statement opref="0x2d4">
                    <variable color="0x4" varref="0x22e" opref="0x2d4">pvVar8</variable>
                    <syntax> </syntax>
                    <op opref="0x2d4">=</op>
                    <syntax> </syntax>
                    <syntax open="392">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xeb85233ac29a7283">void *</type>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="392">)</syntax>
                    <syntax></syntax>
                    <syntax open="394">(</syntax>
                    <syntax></syntax>
                    <variable color="0x4" varref="0x403" opref="0xce">uVar6</variable>
                    <syntax> </syntax>
                    <op opref="0xce">*</op>
                    <syntax> </syntax>
                    <variable color="0x6" varref="0x4ba" opref="0xce">_SizeOfElements</variable>
                    <syntax> </syntax>
                    <op opref="0xd5">+</op>
                    <syntax> </syntax>
                    <syntax open="397">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="397">)</syntax>
                    <syntax></syntax>
                    <variable color="0x6" varref="0x3a7" opref="0x2d3">_Base</variable>
                    <syntax></syntax>
                    <syntax close="394">)</syntax>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                  <break indent="6"/>
                  <statement opref="0xe0">
                    <variable color="0x4" varref="0x24c" opref="0xe0">pxVar3</variable>
                    <syntax> </syntax>
                    <op opref="0xe0">=</op>
                    <syntax> </syntax>
                    <variable color="0x4" varref="0x3cb" opref="0xe0">pxVar4</variable>
                    <syntax> </syntax>
                    <op opref="0xe0">+</op>
                    <syntax> </syntax>
                    <variable color="0x5" varref="0x779" opref="0xe0">-8</variable>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                  <break indent="6"/>
                  <statement opref="0xe1">
                    <variable color="0x4" varref="0x77b" opref="0xe1">iVar1</variable>
                    <syntax> </syntax>
                    <op opref="0xe1">=</op>
                    <syntax> </syntax>
                    <syntax open="405">(</syntax>
                    <syntax></syntax>
                    <op opref="0xe1">*</op>
                    <syntax></syntax>
                    <op opref="0xde">*</op>
                    <syntax></syntax>
                    <syntax open="408">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xc0000085c891cf65">code</type>
                    <syntax> </syntax>
                    <op>*</op>
                    <syntax></syntax>
                    <op>*</op>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="408">)</syntax>
                    <syntax></syntax>
                    <syntax open="412">(</syntax>
                    <syntax></syntax>
                    <variable color="0x4" varref="0x3cb" opref="0xdd">pxVar4</variable>
                    <syntax> </syntax>
                    <op opref="0xdd">+</op>
                    <syntax> </syntax>
                    <variable color="0x5" varref="0x245" opref="0xdd">0x60</variable>
                    <syntax></syntax>
                    <syntax close="412">)</syntax>
                    <syntax></syntax>
                    <syntax close="405">)</syntax>
                    <syntax></syntax>
                    <syntax open="413">(</syntax>
                    <syntax></syntax>
                    <variable color="0x6" varref="0x46a" opref="0xe1">_Key</variable>
                    <syntax></syntax>
                    <op opref="0xe1">,</op>
                    <syntax></syntax>
                    <variable color="0x4" varref="0x22e" opref="0xe1">pvVar8</variable>
                    <syntax></syntax>
                    <syntax close="413">)</syntax>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                  <break indent="6"/>
                  <statement opref="0x138">
                    <variable color="0x4" varref="0x326" opref="0x138">pxVar4</variable>
                    <syntax> </syntax>
                    <op opref="0x138">=</op>
                    <syntax> </syntax>
                    <variable color="0x4" varref="0x3ba" opref="0x138">pxVar3</variable>
                    <syntax> </syntax>
                    <op opref="0x138">+</op>
                    <syntax> </syntax>
                    <variable color="0x5" varref="0x328" opref="0x138">8</variable>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                </block>
              </block>
              <break indent="6"/>
              <op color="0x0" opref="0xeb">if</op>
              <syntax> </syntax>
              <syntax open="418">(</syntax>
              <syntax></syntax>
              <variable color="0x4" varref="0x77b" opref="0xe6">iVar1</variable>
              <syntax> </syntax>
              <op opref="0xe6">==</op>
              <syntax> </syntax>
              <variable color="0x5" varref="0x25c" opref="0xe6">0</variable>
              <syntax></syntax>
              <syntax close="418">)</syntax>
              <syntax> </syntax>
              <syntax>{</syntax>
              <block blockref="15">
                <break indent="8"/>
                <statement opref="0x2c5">
                  <op color="0x0" opref="0x2c5">return</op>
                  <syntax> </syntax>
                  <variable color="0x4" varref="0x491" opref="0x2c4">pvVar8</variable>
                </statement>
                <syntax></syntax>
                <syntax>;</syntax>
              </block>
              <break indent="6"/>
              <syntax>}</syntax>
            </block>
            <block blockref="16">
              <block blockref="16">
                <break indent="6"/>
                <op color="0x0" opref="0xed">if</op>
                <syntax> </syntax>
                <syntax open="425">(</syntax>
                <syntax></syntax>
                <variable color="0x4" varref="0x77b" opref="0xe5">iVar1</variable>
                <syntax> </syntax>
                <op opref="0xe5">&lt;</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0x8a4" opref="0xe5">0</variable>
                <syntax></syntax>
                <syntax close="425">)</syntax>
                <syntax> </syntax>
                <syntax>{</syntax>
                <block blockref="18">
                  <break indent="8"/>
                  <statement opref="0x2d9">
                    <variable color="0x4" varref="0x276" opref="0x2d9">pvVar7</variable>
                    <syntax> </syntax>
                    <op opref="0x2d9">=</op>
                    <syntax> </syntax>
                    <syntax open="432">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xeb85233ac29a7283">void *</type>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="432">)</syntax>
                    <syntax></syntax>
                    <syntax open="434">(</syntax>
                    <syntax></syntax>
                    <syntax open="436">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="436">)</syntax>
                    <syntax></syntax>
                    <variable color="0x4" varref="0x491" opref="0x2d8">pvVar8</variable>
                    <syntax> </syntax>
                    <op opref="0xf1">-</op>
                    <syntax> </syntax>
                    <variable color="0x6" varref="0x4a9" opref="0xf1">_SizeOfElements</variable>
                    <syntax></syntax>
                    <syntax close="434">)</syntax>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                  <break indent="8"/>
                  <statement opref="0x2ca">
                    <variable color="0x4" varref="0x8a7" opref="0x2ca">uVar5</variable>
                    <syntax> </syntax>
                    <op opref="0x2ca">=</op>
                    <syntax> </syntax>
                    <variable color="0x4" varref="0x3ec" opref="0x2ca">uVar6</variable>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                </block>
                <break indent="6"/>
                <syntax>}</syntax>
                <break indent="6"/>
                <syntax color="0x0">else</syntax>
                <syntax> </syntax>
                <syntax>{</syntax>
                <block blockref="17">
                  <break indent="8"/>
                  <statement opref="0x2d7">
                    <variable color="0x6" varref="0x2b0" opref="0x2d7">_Base</variable>
                    <syntax> </syntax>
                    <op opref="0x2d7">=</op>
                    <syntax> </syntax>
                    <syntax open="445">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xeb85233ac29a7283">void *</type>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="445">)</syntax>
                    <syntax></syntax>
                    <syntax open="447">(</syntax>
                    <syntax></syntax>
                    <syntax open="449">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="449">)</syntax>
                    <syntax></syntax>
                    <variable color="0x4" varref="0x491" opref="0x2d6">pvVar8</variable>
                    <syntax> </syntax>
                    <op opref="0x107">+</op>
                    <syntax> </syntax>
                    <variable color="0x6" varref="0x4a9" opref="0x107">_SizeOfElements</variable>
                    <syntax></syntax>
                    <syntax close="447">)</syntax>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                </block>
                <break indent="6"/>
                <syntax>}</syntax>
              </block>
              <block blockref="19">
                <break indent="6"/>
                <statement opref="0x2cc">
                  <variable color="0x6" varref="0x8a9" opref="0x2cc">_NumOfElements</variable>
                  <syntax> </syntax>
                  <op opref="0x2cc">=</op>
                  <syntax> </syntax>
                  <variable color="0x4" varref="0x3f4" opref="0x2cc">uVar5</variable>
                </statement>
                <syntax></syntax>
                <syntax>;</syntax>
              </block>
            </block>
          </block>
          <break indent="4"/>
          <syntax>}</syntax>
          <syntax> </syntax>
          <op color="0x0" opref="0x104">while</op>
          <syntax> </syntax>
          <syntax open="454">(</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x3a4" opref="0x103">_Base</variable>
          <syntax> </syntax>
          <op opref="0x103">&lt;=</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x412" opref="0x103">pvVar7</variable>
          <syntax></syntax>
          <syntax close="454">)</syntax>
          <syntax></syntax>
          <syntax>;</syntax>
        </block>
        <break indent="2"/>
        <syntax>}</syntax>
      </block>
    </block>
    <block blockref="20">
      <break indent="2"/>
      <statement opref="0x88">
        <op color="0x0" opref="0x88">return</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x89e" opref="0x14a">0</variable>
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

