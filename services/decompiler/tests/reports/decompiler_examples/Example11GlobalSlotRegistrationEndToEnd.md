# Real-Binary Decompiler Function Report

> Complete machine-code fixtures passed through the compiled x86-64 SLEIGH language and native decompiler. This report preserves the decoder input, low P-Code, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `Example11GlobalSlotRegistrationEndToEnd`
- **Input format:** bounded function bytes; mapped SLEIGH read-ahead padding is excluded
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; input bytes, decoded addresses, and low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## Example11GlobalSlotRegistrationEndToEnd

> Example 11: the global slot-search and registration helper.

### Overview

| Fact | Value |
| --- | --- |
| Function | `Example11GlobalSlotRegistrationEndToEnd` |
| Entry | `0x0000000141500c44` |
| Function interval (end exclusive) | `[0x0000000141500c44, 0x0000000141500cad)` |
| Input size | 105 bytes |
| Decoded instructions | 30 |
| SLEIGH P-Code operations | 152 |
| Native SSA operations / Varnodes | 60 / 94 |
| CFG blocks | 8 |
| Decoder context | addrsize=2, opsize=1, rexprefix=0, longMode=1 |
| C output size | 811 characters |

### INPUT

#### Decoder and bounded function image

- **Processor language:** `x86-64.sla`
- **SLEIGH context:** addrsize=2, opsize=1, rexprefix=0, longMode=1
- **Code entry:** `0x0000000141500c44`
- **Mapped input bytes:** 105 (the function's bounded range)

### Exact function bytes

The bytes below are the bounded function image supplied to the decoder; read-ahead padding is excluded.

0x0000000141500c44  83 79 58 00 4c 8b c9 75 34 0f b7 05 04 b6 6e 01
0x0000000141500c54  45 33 c0 33 c9 44 8b d0 85 c0 7e 21 48 8b 05 e9
0x0000000141500c64  b5 6e 01 48 83 38 00 75 05 39 50 08 74 12 48 ff
0x0000000141500c74  c1 41 ff c0 48 83 c0 18 49 3b ca 7c e6 32 c0 c3
0x0000000141500c84  41 89 51 58 48 8b 0d c1 b5 6e 01 4f 8d 04 40 4a
0x0000000141500c94  8b 54 c1 10 b0 01 49 89 91 b0 00 00 00 48 8b 0d
0x0000000141500ca4  a8 b5 6e 01 4e 89 0c c1 c3

### SLEIGH assembly listing

| Address | Length | Bytes | Instruction | Low P-Code ops | Flow |
| --- | ---: | --- | --- | ---: | --- |
| `0x0000000141500c44` | 4 | `83 79 58 00` | `CMP dword ptr [RCX + 0x58],0x0` | 12 | sequential |
| `0x0000000141500c48` | 3 | `4c 8b c9` | `MOV R9,RCX` | 1 | sequential |
| `0x0000000141500c4b` | 2 | `75 34` | `JNZ 0x141500c81` | 2 | conditional branch → 0x0000000141500c81 |
| `0x0000000141500c4d` | 7 | `0f b7 05 04 b6 6e 01` | `MOVZX EAX,word ptr [0x142bec258]` | 2 | sequential |
| `0x0000000141500c54` | 3 | `45 33 c0` | `XOR R8D,R8D` | 10 | sequential |
| `0x0000000141500c57` | 2 | `33 c9` | `XOR ECX,ECX` | 10 | sequential |
| `0x0000000141500c59` | 3 | `44 8b d0` | `MOV R10D,EAX` | 2 | sequential |
| `0x0000000141500c5c` | 2 | `85 c0` | `TEST EAX,EAX` | 9 | sequential |
| `0x0000000141500c5e` | 2 | `7e 21` | `JLE 0x141500c81` | 3 | conditional branch → 0x0000000141500c81 |
| `0x0000000141500c60` | 7 | `48 8b 05 e9 b5 6e 01` | `MOV RAX,qword ptr [0x142bec250]` | 1 | sequential |
| `0x0000000141500c67` | 4 | `48 83 38 00` | `CMP qword ptr [RAX],0x0` | 11 | sequential |
| `0x0000000141500c6b` | 2 | `75 05` | `JNZ 0x141500c72` | 2 | conditional branch → 0x0000000141500c72 |
| `0x0000000141500c6d` | 3 | `39 50 08` | `CMP dword ptr [RAX + 0x8],EDX` | 12 | sequential |
| `0x0000000141500c70` | 2 | `74 12` | `JZ 0x141500c84` | 1 | conditional branch → 0x0000000141500c84 |
| `0x0000000141500c72` | 3 | `48 ff c1` | `INC RCX` | 8 | sequential |
| `0x0000000141500c75` | 3 | `41 ff c0` | `INC R8D` | 9 | sequential |
| `0x0000000141500c78` | 4 | `48 83 c0 18` | `ADD RAX,0x18` | 9 | sequential |
| `0x0000000141500c7c` | 3 | `49 3b ca` | `CMP RCX,R10` | 10 | sequential |
| `0x0000000141500c7f` | 2 | `7c e6` | `JL 0x141500c67` | 2 | conditional branch → 0x0000000141500c67 |
| `0x0000000141500c81` | 2 | `32 c0` | `XOR AL,AL` | 9 | sequential |
| `0x0000000141500c83` | 1 | `c3` | `RET` | 3 | return; terminal |
| `0x0000000141500c84` | 4 | `41 89 51 58` | `MOV dword ptr [R9 + 0x58],EDX` | 3 | sequential |
| `0x0000000141500c88` | 7 | `48 8b 0d c1 b5 6e 01` | `MOV RCX,qword ptr [0x142bec250]` | 1 | sequential |
| `0x0000000141500c8f` | 4 | `4f 8d 04 40` | `LEA R8,[R8 + R8*0x2]` | 3 | sequential |
| `0x0000000141500c93` | 5 | `4a 8b 54 c1 10` | `MOV RDX,qword ptr [RCX + R8*0x8 + 0x10]` | 5 | sequential |
| `0x0000000141500c98` | 2 | `b0 01` | `MOV AL,0x1` | 1 | sequential |
| `0x0000000141500c9a` | 7 | `49 89 91 b0 00 00 00` | `MOV qword ptr [R9 + 0xb0],RDX` | 3 | sequential |
| `0x0000000141500ca1` | 7 | `48 8b 0d a8 b5 6e 01` | `MOV RCX,qword ptr [0x142bec250]` | 1 | sequential |
| `0x0000000141500ca8` | 4 | `4e 89 0c c1` | `MOV qword ptr [RCX + R8*0x8],R9` | 4 | sequential |
| `0x0000000141500cac` | 1 | `c3` | `RET` | 3 | return; terminal |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | ulonglong |
| Calling convention | default |
| Full prototype | ulonglong default (longlong param_1 @ register:0x0000000000000008:8, int param_2 @ register:0x0000000000000010:4) → register:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| param_1 | longlong | `register:0x0000000000000008:8` |
| param_2 | int | `register:0x0000000000000010:4` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| int | 4 bytes | signed integer | true | _no additional definition_ |
| longlong | 8 bytes | signed integer | true | _no additional definition_ |
| ulonglong | 8 bytes | unsigned integer | true | _no additional definition_ |

## Low P-Code (SLEIGH output)

This is the complete low-level P-Code materialized from the supplied instruction bytes before native high-level analysis.

```text
0
Basic Block 0 0x000141500c44-0x000141500c4b
0x000141500c44:0:	u0x00008f00(0x000141500c44:0) = RCX(free) + #0x58
0x000141500c44:1:	u0x00023d00:4(0x000141500c44:1) = *(ram,u0x00008f00(free))
0x000141500c44:2:	u0x00078b00:4(0x000141500c44:2) = u0x00023d00:4(free)
0x000141500c44:3:	%0x00000200:1(0x000141500c44:3) = u0x00078b00:4(free) < #0x0:4
0x000141500c44:4:	%0x0000020b:1(0x000141500c44:4) = SBORROW4(u0x00078b00:4(free),#0x0:4)
0x000141500c44:5:	u0x00078d00:4(0x000141500c44:5) = u0x00078b00:4(free) - #0x0:4
0x000141500c44:6:	%0x00000207:1(0x000141500c44:6) = u0x00078d00:4(free) s< #0x0:4
0x000141500c44:7:	%0x00000206:1(0x000141500c44:7) = u0x00078d00:4(free) == #0x0:4
0x000141500c44:8:	u0x00058300:4(0x000141500c44:8) = u0x00078d00:4(free) & #0xff:4
0x000141500c44:9:	u0x00058400:1(0x000141500c44:9) = POPCOUNT(u0x00058300:4(free))
0x000141500c44:a:	u0x00058500:1(0x000141500c44:a) = u0x00058400:1(free) & #0x1:1
0x000141500c44:b:	%0x00000202:1(0x000141500c44:b) = u0x00058500:1(free) == #0x0:1
0x000141500c48:c:	R9(0x000141500c48:c) = RCX(free)
0x000141500c4b:d:	u0x00024f00:1(0x000141500c4b:d) = ! %0x00000206:1(free)
0x000141500c4b:e:	goto Block_0:0x000141500c81 if (u0x00024f00:1(free) != 0) else Block_0:0x000141500c4d
Basic Block 0 0x000141500c4d-0x000141500c5e
0x000141500c4d:f:	RAX:4(0x000141500c4d:f) = ZEXT24(r0x000142bec258:2(free))
0x000141500c4d:10:	RAX(0x000141500c4d:10) = ZEXT48(RAX:4(free))
0x000141500c54:11:	%0x00000200:1(0x000141500c54:11) = #0x0:1
0x000141500c54:12:	%0x0000020b:1(0x000141500c54:12) = #0x0:1
0x000141500c54:13:	R8:4(0x000141500c54:13) = R8:4(free) ^ R8:4(free)
0x000141500c54:14:	R8(0x000141500c54:14) = ZEXT48(R8:4(free))
0x000141500c54:15:	%0x00000207:1(0x000141500c54:15) = R8:4(free) s< #0x0:4
0x000141500c54:16:	%0x00000206:1(0x000141500c54:16) = R8:4(free) == #0x0:4
0x000141500c54:17:	u0x00058300:4(0x000141500c54:17) = R8:4(free) & #0xff:4
0x000141500c54:18:	u0x00058400:1(0x000141500c54:18) = POPCOUNT(u0x00058300:4(free))
0x000141500c54:19:	u0x00058500:1(0x000141500c54:19) = u0x00058400:1(free) & #0x1:1
0x000141500c54:1a:	%0x00000202:1(0x000141500c54:1a) = u0x00058500:1(free) == #0x0:1
0x000141500c57:1b:	%0x00000200:1(0x000141500c57:1b) = #0x0:1
0x000141500c57:1c:	%0x0000020b:1(0x000141500c57:1c) = #0x0:1
0x000141500c57:1d:	RCX:4(0x000141500c57:1d) = RCX:4(free) ^ RCX:4(free)
0x000141500c57:1e:	RCX(0x000141500c57:1e) = ZEXT48(RCX:4(free))
0x000141500c57:1f:	%0x00000207:1(0x000141500c57:1f) = RCX:4(free) s< #0x0:4
0x000141500c57:20:	%0x00000206:1(0x000141500c57:20) = RCX:4(free) == #0x0:4
0x000141500c57:21:	u0x00058300:4(0x000141500c57:21) = RCX:4(free) & #0xff:4
0x000141500c57:22:	u0x00058400:1(0x000141500c57:22) = POPCOUNT(u0x00058300:4(free))
0x000141500c57:23:	u0x00058500:1(0x000141500c57:23) = u0x00058400:1(free) & #0x1:1
0x000141500c57:24:	%0x00000202:1(0x000141500c57:24) = u0x00058500:1(free) == #0x0:1
0x000141500c59:25:	%0x00000090:4(0x000141500c59:25) = RAX:4(free)
0x000141500c59:26:	%0x00000090(0x000141500c59:26) = ZEXT48(%0x00000090:4(free))
0x000141500c5c:27:	%0x00000200:1(0x000141500c5c:27) = #0x0:1
0x000141500c5c:28:	%0x0000020b:1(0x000141500c5c:28) = #0x0:1
0x000141500c5c:29:	u0x000d3300:4(0x000141500c5c:29) = RAX:4(free) & RAX:4(free)
0x000141500c5c:2a:	%0x00000207:1(0x000141500c5c:2a) = u0x000d3300:4(free) s< #0x0:4
0x000141500c5c:2b:	%0x00000206:1(0x000141500c5c:2b) = u0x000d3300:4(free) == #0x0:4
0x000141500c5c:2c:	u0x00058300:4(0x000141500c5c:2c) = u0x000d3300:4(free) & #0xff:4
0x000141500c5c:2d:	u0x00058400:1(0x000141500c5c:2d) = POPCOUNT(u0x00058300:4(free))
0x000141500c5c:2e:	u0x00058500:1(0x000141500c5c:2e) = u0x00058400:1(free) & #0x1:1
0x000141500c5c:2f:	%0x00000202:1(0x000141500c5c:2f) = u0x00058500:1(free) == #0x0:1
0x000141500c5e:30:	u0x00025d00:1(0x000141500c5e:30) = %0x0000020b:1(free) != %0x00000207:1(free)
0x000141500c5e:31:	u0x00025f00:1(0x000141500c5e:31) = %0x00000206:1(free) || u0x00025d00:1(free)
0x000141500c5e:32:	goto Block_0:0x000141500c81 if (u0x00025f00:1(free) != 0) else Block_0:0x000141500c60
Basic Block 0 0x000141500c60-0x000141500c60
0x000141500c60:33:	RAX(0x000141500c60:33) = r0x000142bec250(free)
Basic Block 0 0x000141500c67-0x000141500c6b
0x000141500c67:34:	u0x00023e00(0x000141500c67:34) = *(ram,RAX(free))
0x000141500c67:35:	u0x00078e00(0x000141500c67:35) = u0x00023e00(free)
0x000141500c67:36:	%0x00000200:1(0x000141500c67:36) = u0x00078e00(free) < #0x0
0x000141500c67:37:	%0x0000020b:1(0x000141500c67:37) = SBORROW8(u0x00078e00(free),#0x0)
0x000141500c67:38:	u0x00079000(0x000141500c67:38) = u0x00078e00(free) - #0x0
0x000141500c67:39:	%0x00000207:1(0x000141500c67:39) = u0x00079000(free) s< #0x0
0x000141500c67:3a:	%0x00000206:1(0x000141500c67:3a) = u0x00079000(free) == #0x0
0x000141500c67:3b:	u0x00058300(0x000141500c67:3b) = u0x00079000(free) & #0xff
0x000141500c67:3c:	u0x00058400:1(0x000141500c67:3c) = POPCOUNT(u0x00058300(free))
0x000141500c67:3d:	u0x00058500:1(0x000141500c67:3d) = u0x00058400:1(free) & #0x1:1
0x000141500c67:3e:	%0x00000202:1(0x000141500c67:3e) = u0x00058500:1(free) == #0x0:1
0x000141500c6b:3f:	u0x00024f00:1(0x000141500c6b:3f) = ! %0x00000206:1(free)
0x000141500c6b:40:	goto Block_0:0x000141500c72 if (u0x00024f00:1(free) != 0) else Block_0:0x000141500c6d
Basic Block 0 0x000141500c6d-0x000141500c70
0x000141500c6d:41:	u0x00008f00(0x000141500c6d:41) = RAX(free) + #0x8
0x000141500c6d:42:	u0x00023d00:4(0x000141500c6d:42) = *(ram,u0x00008f00(free))
0x000141500c6d:43:	u0x00079700:4(0x000141500c6d:43) = u0x00023d00:4(free)
0x000141500c6d:44:	%0x00000200:1(0x000141500c6d:44) = u0x00079700:4(free) < RDX:4(free)
0x000141500c6d:45:	%0x0000020b:1(0x000141500c6d:45) = SBORROW4(u0x00079700:4(free),RDX:4(free))
0x000141500c6d:46:	u0x00079900:4(0x000141500c6d:46) = u0x00079700:4(free) - RDX:4(free)
0x000141500c6d:47:	%0x00000207:1(0x000141500c6d:47) = u0x00079900:4(free) s< #0x0:4
0x000141500c6d:48:	%0x00000206:1(0x000141500c6d:48) = u0x00079900:4(free) == #0x0:4
0x000141500c6d:49:	u0x00058300:4(0x000141500c6d:49) = u0x00079900:4(free) & #0xff:4
0x000141500c6d:4a:	u0x00058400:1(0x000141500c6d:4a) = POPCOUNT(u0x00058300:4(free))
0x000141500c6d:4b:	u0x00058500:1(0x000141500c6d:4b) = u0x00058400:1(free) & #0x1:1
0x000141500c6d:4c:	%0x00000202:1(0x000141500c6d:4c) = u0x00058500:1(free) == #0x0:1
0x000141500c70:4d:	goto Block_0:0x000141500c84 if (%0x00000206:1(free) != 0) else Block_0:0x000141500c72
Basic Block 0 0x000141500c72-0x000141500c7f
0x000141500c72:4e:	%0x0000020b:1(0x000141500c72:4e) = SCARRY8(RCX(free),#0x1)
0x000141500c72:4f:	RCX(0x000141500c72:4f) = RCX(free) + #0x1
0x000141500c72:50:	%0x00000207:1(0x000141500c72:50) = RCX(free) s< #0x0
0x000141500c72:51:	%0x00000206:1(0x000141500c72:51) = RCX(free) == #0x0
0x000141500c72:52:	u0x00058300(0x000141500c72:52) = RCX(free) & #0xff
0x000141500c72:53:	u0x00058400:1(0x000141500c72:53) = POPCOUNT(u0x00058300(free))
0x000141500c72:54:	u0x00058500:1(0x000141500c72:54) = u0x00058400:1(free) & #0x1:1
0x000141500c72:55:	%0x00000202:1(0x000141500c72:55) = u0x00058500:1(free) == #0x0:1
0x000141500c75:56:	%0x0000020b:1(0x000141500c75:56) = SCARRY4(R8:4(free),#0x1:4)
0x000141500c75:57:	R8:4(0x000141500c75:57) = R8:4(free) + #0x1:4
0x000141500c75:58:	R8(0x000141500c75:58) = ZEXT48(R8:4(free))
0x000141500c75:59:	%0x00000207:1(0x000141500c75:59) = R8:4(free) s< #0x0:4
0x000141500c75:5a:	%0x00000206:1(0x000141500c75:5a) = R8:4(free) == #0x0:4
0x000141500c75:5b:	u0x00058300:4(0x000141500c75:5b) = R8:4(free) & #0xff:4
0x000141500c75:5c:	u0x00058400:1(0x000141500c75:5c) = POPCOUNT(u0x00058300:4(free))
0x000141500c75:5d:	u0x00058500:1(0x000141500c75:5d) = u0x00058400:1(free) & #0x1:1
0x000141500c75:5e:	%0x00000202:1(0x000141500c75:5e) = u0x00058500:1(free) == #0x0:1
0x000141500c78:5f:	%0x00000200:1(0x000141500c78:5f) = CARRY8(RAX(free),#0x18)
0x000141500c78:60:	%0x0000020b:1(0x000141500c78:60) = SCARRY8(RAX(free),#0x18)
0x000141500c78:61:	RAX(0x000141500c78:61) = RAX(free) + #0x18
0x000141500c78:62:	%0x00000207:1(0x000141500c78:62) = RAX(free) s< #0x0
0x000141500c78:63:	%0x00000206:1(0x000141500c78:63) = RAX(free) == #0x0
0x000141500c78:64:	u0x00058300(0x000141500c78:64) = RAX(free) & #0xff
0x000141500c78:65:	u0x00058400:1(0x000141500c78:65) = POPCOUNT(u0x00058300(free))
0x000141500c78:66:	u0x00058500:1(0x000141500c78:66) = u0x00058400:1(free) & #0x1:1
0x000141500c78:67:	%0x00000202:1(0x000141500c78:67) = u0x00058500:1(free) == #0x0:1
0x000141500c7c:68:	u0x0007a900(0x000141500c7c:68) = %0x00000090(free)
0x000141500c7c:69:	%0x00000200:1(0x000141500c7c:69) = RCX(free) < u0x0007a900(free)
0x000141500c7c:6a:	%0x0000020b:1(0x000141500c7c:6a) = SBORROW8(RCX(free),u0x0007a900(free))
0x000141500c7c:6b:	u0x0007ab00(0x000141500c7c:6b) = RCX(free) - u0x0007a900(free)
0x000141500c7c:6c:	%0x00000207:1(0x000141500c7c:6c) = u0x0007ab00(free) s< #0x0
0x000141500c7c:6d:	%0x00000206:1(0x000141500c7c:6d) = u0x0007ab00(free) == #0x0
0x000141500c7c:6e:	u0x00058300(0x000141500c7c:6e) = u0x0007ab00(free) & #0xff
0x000141500c7c:6f:	u0x00058400:1(0x000141500c7c:6f) = POPCOUNT(u0x00058300(free))
0x000141500c7c:70:	u0x00058500:1(0x000141500c7c:70) = u0x00058400:1(free) & #0x1:1
0x000141500c7c:71:	%0x00000202:1(0x000141500c7c:71) = u0x00058500:1(free) == #0x0:1
0x000141500c7f:72:	u0x00025a00:1(0x000141500c7f:72) = %0x0000020b:1(free) != %0x00000207:1(free)
0x000141500c7f:73:	goto Block_0:0x000141500c67 if (u0x00025a00:1(free) != 0) else Block_0:0x000141500c81
Basic Block 0 0x000141500c81-0x000141500c83
0x000141500c81:74:	%0x00000200:1(0x000141500c81:74) = #0x0:1
0x000141500c81:75:	%0x0000020b:1(0x000141500c81:75) = #0x0:1
0x000141500c81:76:	RAX:1(0x000141500c81:76) = RAX:1(free) ^ RAX:1(free)
0x000141500c81:77:	%0x00000207:1(0x000141500c81:77) = RAX:1(free) s< #0x0:1
0x000141500c81:78:	%0x00000206:1(0x000141500c81:78) = RAX:1(free) == #0x0:1
0x000141500c81:79:	u0x00058300:1(0x000141500c81:79) = RAX:1(free) & #0xff:1
0x000141500c81:7a:	u0x00058400:1(0x000141500c81:7a) = POPCOUNT(u0x00058300:1(free))
0x000141500c81:7b:	u0x00058500:1(0x000141500c81:7b) = u0x00058400:1(free) & #0x1:1
0x000141500c81:7c:	%0x00000202:1(0x000141500c81:7c) = u0x00058500:1(free) == #0x0:1
0x000141500c83:7d:	%0x00000288(0x000141500c83:7d) = *(ram,RSP(free))
0x000141500c83:7e:	RSP(0x000141500c83:7e) = RSP(free) + #0x8
0x000141500c83:7f:	return(%0x00000288(free))
Basic Block 0 0x000141500c84-0x000141500cac
0x000141500c84:80:	u0x00008f00(0x000141500c84:80) = R9(free) + #0x58
0x000141500c84:81:	u0x0000d400:4(0x000141500c84:81) = RDX:4(free)
0x000141500c84:82:	*(ram,u0x00008f00(free)) = u0x0000d400:4(free)
0x000141500c88:83:	RCX(0x000141500c88:83) = r0x000142bec250(free)
0x000141500c8f:84:	u0x00009300(0x000141500c8f:84) = R8(free) * #0x2
0x000141500c8f:85:	u0x00009500(0x000141500c8f:85) = R8(free) + u0x00009300(free)
0x000141500c8f:86:	R8(0x000141500c8f:86) = u0x00009500(free)
0x000141500c93:87:	u0x00009e00(0x000141500c93:87) = #0x10 + RCX(free)
0x000141500c93:88:	u0x00009f00(0x000141500c93:88) = R8(free) * #0x8
0x000141500c93:89:	u0x0000a100(0x000141500c93:89) = u0x00009e00(free) + u0x00009f00(free)
0x000141500c93:8a:	u0x00023e00(0x000141500c93:8a) = *(ram,u0x0000a100(free))
0x000141500c93:8b:	RDX(0x000141500c93:8b) = u0x00023e00(free)
0x000141500c98:8c:	RAX:1(0x000141500c98:8c) = #0x1:1
0x000141500c9a:8d:	u0x00009100(0x000141500c9a:8d) = R9(free) + #0xb0
0x000141500c9a:8e:	u0x0000d500(0x000141500c9a:8e) = RDX(free)
0x000141500c9a:8f:	*(ram,u0x00009100(free)) = u0x0000d500(free)
0x000141500ca1:90:	RCX(0x000141500ca1:90) = r0x000142bec250(free)
0x000141500ca8:91:	u0x00009300(0x000141500ca8:91) = R8(free) * #0x8
0x000141500ca8:92:	u0x00009500(0x000141500ca8:92) = RCX(free) + u0x00009300(free)
0x000141500ca8:93:	u0x0000d500(0x000141500ca8:93) = R9(free)
0x000141500ca8:94:	*(ram,u0x00009500(free)) = u0x0000d500(free)
0x000141500cac:95:	%0x00000288(0x000141500cac:95) = *(ram,RSP(free))
0x000141500cac:96:	RSP(0x000141500cac:96) = RSP(free) + #0x8
0x000141500cac:97:	return(%0x00000288(free))
```

## Control-Flow Graph

### Control-flow graph

The diagram groups the SLEIGH instruction stream into basic blocks and uses decoded direct branch targets. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000141500c44–0x0000000141500c4c · 3 instructions&lt;br/&gt;JNZ 0x141500c81"]
  bb_1["B1 · 0x0000000141500c4d–0x0000000141500c5f · 6 instructions&lt;br/&gt;JLE 0x141500c81"]
  bb_2["B2 · 0x0000000141500c60–0x0000000141500c66 · 1 instructions&lt;br/&gt;MOV RAX,qword ptr [0x142bec250]"]
  bb_3["B3 · 0x0000000141500c67–0x0000000141500c6c · 2 instructions&lt;br/&gt;JNZ 0x141500c72"]
  bb_4["B4 · 0x0000000141500c6d–0x0000000141500c71 · 2 instructions&lt;br/&gt;JZ 0x141500c84"]
  bb_5["B5 · 0x0000000141500c72–0x0000000141500c80 · 5 instructions&lt;br/&gt;JL 0x141500c67"]
  bb_6["B6 · 0x0000000141500c81–0x0000000141500c83 · 2 instructions&lt;br/&gt;RET"]
  bb_7["B7 · 0x0000000141500c84–0x0000000141500cac · 9 instructions&lt;br/&gt;RET"]
  bb_0 -->|taken| bb_6
  bb_0 -->|fall-through| bb_1
  bb_1 -->|taken| bb_6
  bb_1 -->|fall-through| bb_2
  bb_2 -->|next| bb_3
  bb_3 -->|taken| bb_5
  bb_3 -->|fall-through| bb_4
  bb_4 -->|taken| bb_7
  bb_4 -->|fall-through| bb_5
  bb_5 -->|taken| bb_3
  bb_5 -->|fall-through| bb_6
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
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000141500c44–0x0000000141500c4c` | 3 | `JNZ 0x141500c81` | B6 (taken), B1 (fall-through) |
| B1 | `0x0000000141500c4d–0x0000000141500c5f` | 6 | `JLE 0x141500c81` | B6 (taken), B2 (fall-through) |
| B2 | `0x0000000141500c60–0x0000000141500c66` | 1 | `MOV RAX,qword ptr [0x142bec250]` | B3 (next) |
| B3 | `0x0000000141500c67–0x0000000141500c6c` | 2 | `JNZ 0x141500c72` | B5 (taken), B4 (fall-through) |
| B4 | `0x0000000141500c6d–0x0000000141500c71` | 2 | `JZ 0x141500c84` | B7 (taken), B5 (fall-through) |
| B5 | `0x0000000141500c72–0x0000000141500c80` | 5 | `JL 0x141500c67` | B3 (taken), B6 (fall-through) |
| B6 | `0x0000000141500c81–0x0000000141500c83` | 2 | `RET` | _none / function exit_ |
| B7 | `0x0000000141500c84–0x0000000141500cac` | 9 | `RET` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  List block 0
    If block 0
      Basic Block 0 0x000141500c44-0x000141500c4b
      If block 1
        Basic Block 1 0x000141500c4d-0x000141500c5e
        List block 2
          Basic Block 2 0x000141500c60-0x000141500c60
          Dowhile block 3
            List block 3
              If block 3
                Condition block(&&) 3
                  Basic Block 3 0x000141500c67-0x000141500c6b
                  Basic Block 4 0x000141500c6d-0x000141500c70
                Basic Block 5 0x000141500c84-0x000141500cac
              Basic Block 6 0x000141500c72-0x000141500c7f
    Basic Block 7 0x000141500c81-0x000141500c83
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000141500c44"]
  high_block_1["High block 1 · 0x0000000141500c4d"]
  high_block_2["High block 2 · 0x0000000141500c60"]
  high_block_3["High block 3 · 0x0000000141500c67"]
  high_block_4["High block 4 · 0x0000000141500c6d"]
  high_block_5["High block 5 · 0x0000000141500c84"]
  high_block_6["High block 6 · 0x0000000141500c72"]
  high_block_7["High block 7 · 0x0000000141500c81"]
  high_block_0 -->|"out 0 / in 0"| high_block_7
  high_block_0 -->|"out 1 / in 0"| high_block_1
  high_block_1 -->|"out 0 / in 1"| high_block_7
  high_block_1 -->|"out 1 / in 0"| high_block_2
  high_block_2 -->|"out 0 / in 0"| high_block_3
  high_block_3 -->|"out 0 / in 0"| high_block_6
  high_block_3 -->|"out 1 / in 0"| high_block_4
  high_block_4 -->|"out 0 / in 1"| high_block_6
  high_block_4 -->|"out 1 / in 0"| high_block_5
  high_block_6 -->|"out 0 / in 2"| high_block_7
  high_block_6 -->|"out 1 / in 1 · back · loop"| high_block_3
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `ram` | `0x0000000141500c44` |
| 1 | `ram` | `0x0000000141500c4d` |
| 2 | `ram` | `0x0000000141500c60` |
| 3 | `ram` | `0x0000000141500c67` |
| 4 | `ram` | `0x0000000141500c6d` |
| 5 | `ram` | `0x0000000141500c84` |
| 6 | `ram` | `0x0000000141500c72` |
| 7 | `ram` | `0x0000000141500c81` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 7 | 0 | 0 | _none_ |
| 0 | 1 | 1 | 0 | _none_ |
| 1 | 7 | 0 | 1 | _none_ |
| 1 | 2 | 1 | 0 | _none_ |
| 2 | 3 | 0 | 0 | _none_ |
| 3 | 6 | 0 | 0 | _none_ |
| 3 | 4 | 1 | 0 | _none_ |
| 4 | 6 | 0 | 1 | _none_ |
| 4 | 5 | 1 | 0 | _none_ |
| 6 | 7 | 0 | 2 | _none_ |
| 6 | 3 | 1 | 1 | back, loop |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_0["v0 · unique:0x0000000000008f00 · 8 bytes"]
  vn_2["v2 · const:0x0000000000000058 · 8 bytes"]
  vn_3["v3 · unique:0x0000000000023d00 · 4 bytes"]
  vn_4["v4 · const:native_object_1 · 8 bytes"]
  vn_20["v20 · register:0x0000000000000206 · 1 bytes"]
  vn_38["v38 · ram:0x0000000141500c81 · 1 bytes"]
  vn_97["v97 · register:0x0000000000000000 · 4 bytes"]
  vn_110["v110 · register:0x0000000000000206 · 1 bytes"]
  vn_112["v112 · const:0x0000000000000000 · 4 bytes"]
  vn_130["v130 · ram:0x0000000141500c81 · 1 bytes"]
  vn_134["v134 · unique:0x0000000000023e00 · 8 bytes"]
  vn_135["v135 · const:native_object_1 · 8 bytes"]
  vn_151["v151 · register:0x0000000000000206 · 1 bytes"]
  vn_167["v167 · ram:0x0000000141500c72 · 1 bytes"]
  vn_169["v169 · unique:0x0000000000008f00 · 8 bytes"]
  vn_172["v172 · unique:0x0000000000023d00 · 4 bytes"]
  vn_173["v173 · const:native_object_1 · 8 bytes"]
  vn_189["v189 · register:0x0000000000000206 · 1 bytes"]
  vn_203["v203 · ram:0x0000000141500c84 · 1 bytes"]
  vn_208["v208 · register:0x0000000000000008 · 8 bytes · iVar1"]
  vn_210["v210 · const:0x0000000000000001 · 8 bytes"]
  vn_231["v231 · register:0x0000000000000080 · 4 bytes"]
  vn_232["v232 · register:0x0000000000000080 · 4 bytes"]
  vn_233["v233 · const:0x0000000000000001 · 4 bytes"]
  vn_259["v259 · register:0x0000000000000000 · 8 bytes · in_RAX"]
  vn_307["v307 · unique:0x0000000000025a00 · 1 bytes"]
  vn_310["v310 · ram:0x0000000141500c67 · 1 bytes"]
  vn_343["v343 · unique:0x0000000000008f00 · 8 bytes"]
  vn_345["v345 · const:0x0000000000000058 · 8 bytes"]
  vn_348["v348 · const:native_object_1 · 8 bytes"]
  vn_367["v367 · unique:0x000000000000a100 · 8 bytes"]
  vn_370["v370 · unique:0x0000000000023e00 · 8 bytes"]
  vn_371["v371 · const:native_object_1 · 8 bytes"]
  vn_377["v377 · unique:0x0000000000009100 · 8 bytes"]
  vn_379["v379 · const:0x00000000000000b0 · 8 bytes"]
  vn_382["v382 · const:native_object_1 · 8 bytes"]
  vn_390["v390 · unique:0x0000000000009500 · 8 bytes"]
  vn_395["v395 · const:native_object_1 · 8 bytes"]
  vn_405["v405 · const:0x0000000000000000 · 8 bytes"]
  vn_406["v406 · const:0x0000000000000000 · 8 bytes"]
  vn_409["v409 · register:0x0000000000000008 · 8 bytes · param_1"]
  vn_410["v410 · register:0x0000000000000010 · 4 bytes · param_2"]
  vn_411["v411 · ram:0x0000000142bec250 · 8 bytes · DAT_142bec250"]
  vn_413["v413 · ram:0x0000000142bec250 · 8 bytes · DAT_142bec250"]
  vn_415["v415 · ram:0x0000000142bec258 · 2 bytes · DAT_142bec258"]
  vn_417["v417 · ram:0x0000000142bec258 · 2 bytes · DAT_142bec258"]
  vn_440["v440 · register:0x0000000000000000 · 8 bytes"]
  vn_441["v441 · register:0x0000000000000001 · 7 bytes"]
  vn_444["v444 · register:0x0000000000000000 · 8 bytes"]
  vn_448["v448 · register:0x0000000000000000 · 8 bytes · in_RAX"]
  vn_449["v449 · register:0x0000000000000000 · 8 bytes · in_RAX"]
  vn_453["v453 · register:0x0000000000000000 · 8 bytes · in_RAX"]
  vn_471["v471 · register:0x0000000000000008 · 8 bytes · iVar1"]
  vn_476["v476 · register:0x0000000000000008 · 8 bytes · iVar1"]
  vn_504["v504 · const:0x0000000000000000 · 8 bytes"]
  vn_516["v516 · register:0x0000000000000080 · 8 bytes · uVar2"]
  vn_520["v520 · register:0x0000000000000080 · 8 bytes · uVar2"]
  vn_525["v525 · register:0x0000000000000080 · 8 bytes · uVar2"]
  vn_533["v533 · register:0x0000000000000090 · 8 bytes"]
  vn_776["v776 · register:0x0000000000000000 · 8 bytes · in_RAX"]
  vn_777["v777 · ram:0x0000000142bec258 · 2 bytes · DAT_142bec258"]
  vn_778["v778 · ram:0x0000000142bec250 · 8 bytes · DAT_142bec250"]
  vn_787["v787 · const:0x0000000000000000 · 4 bytes"]
  vn_794["v794 · const:0x0000000000000000 · 8 bytes"]
  vn_799["v799 · const:0x0000000000000000 · 8 bytes"]
  vn_809["v809 · const:0x0000000000000000 · 8 bytes"]
  vn_828["v828 · const:0x0000000000000001 · 1 bytes"]
  vn_830["v830 · const:0xffffffffffffff00 · 8 bytes"]
  vn_831["v831 · const:0x0000000000000001 · 8 bytes"]
  vn_832["v832 · const:0x0000000000000008 · 8 bytes"]
  vn_834["v834 · const:0x0000000000000003 · 8 bytes"]
  vn_835["v835 · const:0x0000000000000008 · 8 bytes"]
  vn_839["v839 · const:0x0000000000000002 · 8 bytes"]
  vn_840["v840 · const:0x0000000000000003 · 8 bytes"]
  vn_841["v841 · unique:0x0000000010000048 · 8 bytes"]
  vn_842["v842 · unique:0x0000000010000050 · 8 bytes"]
  vn_843["v843 · const:0x0000000000000008 · 8 bytes"]
  vn_845["v845 · const:0x0000000000000003 · 8 bytes"]
  vn_846["v846 · unique:0x0000000010000060 · 8 bytes"]
  vn_847["v847 · const:0x0000000000000008 · 8 bytes"]
  vn_849["v849 · unique:0x0000000010000070 · 8 bytes"]
  vn_850["v850 · const:0x0000000000000000 · 4 bytes"]
  vn_851["v851 · unique:0x0000000010000078 · 8 bytes"]
  vn_852["v852 · const:0x0000000000000008 · 4 bytes"]
  vn_853["v853 · const:0x0000000000000000 · 4 bytes"]
  vn_854["v854 · unique:0x0000000010000080 · 8 bytes · in_RAX"]
  vn_855["v855 · unique:0x0000000010000088 · 8 bytes · in_RAX"]
  vn_856["v856 · unique:0x0000000010000090 · 8 bytes"]
  vn_857["v857 · unique:0x0000000010000098 · 8 bytes"]
  vn_858["v858 · unique:0x00000000100000a0 · 8 bytes"]
  vn_859["v859 · unique:0x00000000100000a8 · 8 bytes"]
  vn_860["v860 · unique:0x00000000100000b0 · 8 bytes"]
  vn_861["v861 · unique:0x00000000100000b8 · 8 bytes"]
  vn_862["v862 · unique:0x00000000100000c0 · 8 bytes"]
  op_0{"op 0 · + · 0x0000000141500c44"}
  vn_409 -->|in 0| op_0
  vn_2 -->|in 1| op_0
  op_0 -->|out| vn_856
  op_1{"op 1 · load · 0x0000000141500c44"}
  vn_4 -->|in 0| op_1
  vn_0 -->|in 1| op_1
  op_1 -->|out| vn_3
  op_7{"op 7 · == · 0x0000000141500c44"}
  vn_3 -->|in 0| op_7
  vn_787 -->|in 1| op_7
  op_7 -->|out| vn_20
  op_14{"op 14 · goto · 0x0000000141500c4b"}
  vn_38 -->|in 0| op_14
  vn_20 -->|in 1| op_14
  op_43{"op 43 · != · 0x0000000141500c5c"}
  vn_97 -->|in 0| op_43
  vn_112 -->|in 1| op_43
  op_43 -->|out| vn_110
  op_50{"op 50 · goto · 0x0000000141500c5e"}
  vn_130 -->|in 0| op_50
  vn_110 -->|in 1| op_50
  op_52{"op 52 · load · 0x0000000141500c67"}
  vn_135 -->|in 0| op_52
  vn_453 -->|in 1| op_52
  op_52 -->|out| vn_134
  op_58{"op 58 · == · 0x0000000141500c67"}
  vn_134 -->|in 0| op_58
  vn_809 -->|in 1| op_58
  op_58 -->|out| vn_151
  op_64{"op 64 · goto · 0x0000000141500c6b"}
  vn_167 -->|in 0| op_64
  vn_151 -->|in 1| op_64
  op_66{"op 66 · load · 0x0000000141500c6d"}
  vn_173 -->|in 0| op_66
  vn_169 -->|in 1| op_66
  op_66 -->|out| vn_849
  op_72{"op 72 · == · 0x0000000141500c6d"}
  vn_172 -->|in 0| op_72
  vn_410 -->|in 1| op_72
  op_72 -->|out| vn_189
  op_77{"op 77 · goto · 0x0000000141500c70"}
  vn_203 -->|in 0| op_77
  vn_189 -->|in 1| op_77
  op_79{"op 79 · + · 0x0000000141500c72"}
  vn_476 -->|in 0| op_79
  vn_210 -->|in 1| op_79
  op_79 -->|out| vn_208
  op_87{"op 87 · + · 0x0000000141500c75"}
  vn_232 -->|in 0| op_87
  vn_233 -->|in 1| op_87
  op_87 -->|out| vn_231
  op_114{"op 114 · &lt; · 0x0000000141500c7f"}
  vn_208 -->|in 0| op_114
  vn_861 -->|in 1| op_114
  op_114 -->|out| vn_307
  op_115{"op 115 · goto · 0x0000000141500c7f"}
  vn_310 -->|in 0| op_115
  vn_307 -->|in 1| op_115
  op_127{"op 127 · return · 0x0000000141500c83"}
  vn_405 -->|in 0| op_127
  vn_440 -->|in 1| op_127
  op_128{"op 128 · + · 0x0000000141500c84"}
  vn_409 -->|in 0| op_128
  vn_345 -->|in 1| op_128
  op_128 -->|out| vn_858
  op_130{"op 130 · store · 0x0000000141500c84"}
  vn_348 -->|in 0| op_130
  vn_343 -->|in 1| op_130
  vn_410 -->|in 2| op_130
  op_138{"op 138 · load · 0x0000000141500c93"}
  vn_371 -->|in 0| op_138
  vn_367 -->|in 1| op_138
  op_138 -->|out| vn_370
  op_141{"op 141 · + · 0x0000000141500c9a"}
  vn_409 -->|in 0| op_141
  vn_379 -->|in 1| op_141
  op_141 -->|out| vn_860
  op_143{"op 143 · store · 0x0000000141500c9a"}
  vn_382 -->|in 0| op_143
  vn_377 -->|in 1| op_143
  vn_370 -->|in 2| op_143
  op_148{"op 148 · store · 0x0000000141500ca8"}
  vn_395 -->|in 0| op_148
  vn_390 -->|in 1| op_148
  vn_409 -->|in 2| op_148
  op_151{"op 151 · return · 0x0000000141500cac"}
  vn_406 -->|in 0| op_151
  vn_444 -->|in 1| op_151
  op_152{"op 152 · copy · 0x0000000141500c83"}
  vn_778 -->|in 0| op_152
  op_152 -->|out| vn_411
  op_153{"op 153 · copy · 0x0000000141500cac"}
  vn_778 -->|in 0| op_153
  op_153 -->|out| vn_413
  op_154{"op 154 · copy · 0x0000000141500c83"}
  vn_777 -->|in 0| op_154
  op_154 -->|out| vn_415
  op_155{"op 155 · copy · 0x0000000141500cac"}
  vn_777 -->|in 0| op_155
  op_155 -->|out| vn_417
  op_162{"op 162 · ZEXT · 0x0000000141500c59"}
  vn_777 -->|in 0| op_162
  op_162 -->|out| vn_97
  op_166{"op 166 · &amp; · 0x0000000141500c81"}
  vn_862 -->|in 0| op_166
  vn_830 -->|in 1| op_166
  op_166 -->|out| vn_440
  op_167{"op 167 · SUB · 0x0000000141500c98"}
  vn_851 -->|in 0| op_167
  vn_853 -->|in 1| op_167
  op_167 -->|out| vn_441
  op_168{"op 168 · CONCAT · 0x0000000141500c98"}
  vn_441 -->|in 0| op_168
  vn_828 -->|in 1| op_168
  op_168 -->|out| vn_444
  op_170{"op 170 · ZEXT · 0x0000000141500c4d"}
  vn_777 -->|in 0| op_170
  op_170 -->|out| vn_857
  op_171{"op 171 · MULTIEQUAL · 0x0000000141500c81"}
  vn_776 -->|in 0| op_171
  vn_448 -->|in 1| op_171
  vn_259 -->|in 2| op_171
  op_171 -->|out| vn_449
  op_172{"op 172 · MULTIEQUAL · 0x0000000141500c67"}
  vn_855 -->|in 0| op_172
  vn_854 -->|in 1| op_172
  op_172 -->|out| vn_453
  op_180{"op 180 · copy · 0x0000000141500c57"}
  vn_799 -->|in 0| op_180
  op_180 -->|out| vn_471
  op_182{"op 182 · MULTIEQUAL · 0x0000000141500c67"}
  vn_471 -->|in 0| op_182
  vn_208 -->|in 1| op_182
  op_182 -->|out| vn_476
  op_195{"op 195 · SUB · 0x0000000141500c75"}
  vn_525 -->|in 0| op_195
  vn_504 -->|in 1| op_195
  op_195 -->|out| vn_232
  op_201{"op 201 · copy · 0x0000000141500c54"}
  vn_794 -->|in 0| op_201
  op_201 -->|out| vn_516
  op_203{"op 203 · ZEXT · 0x0000000141500c75"}
  vn_231 -->|in 0| op_203
  op_203 -->|out| vn_520
  op_205{"op 205 · MULTIEQUAL · 0x0000000141500c67"}
  vn_516 -->|in 0| op_205
  vn_520 -->|in 1| op_205
  op_205 -->|out| vn_525
  op_208{"op 208 · ZEXT · 0x0000000141500c59"}
  vn_97 -->|in 0| op_208
  op_208 -->|out| vn_533
  op_290{"op 290 · + · 0x0000000141500c6d"}
  vn_453 -->|in 0| op_290
  vn_831 -->|in 1| op_290
  vn_832 -->|in 2| op_290
  op_290 -->|out| vn_169
  op_291{"op 291 · + · 0x0000000141500c78"}
  vn_453 -->|in 0| op_291
  vn_834 -->|in 1| op_291
  vn_835 -->|in 2| op_291
  op_291 -->|out| vn_259
  op_293{"op 293 · * · 0x0000000141500c93"}
  vn_525 -->|in 0| op_293
  vn_840 -->|in 1| op_293
  op_293 -->|out| vn_841
  op_294{"op 294 · + · 0x0000000141500c93"}
  vn_841 -->|in 0| op_294
  vn_839 -->|in 1| op_294
  op_294 -->|out| vn_842
  op_295{"op 295 · + · 0x0000000141500c93"}
  vn_778 -->|in 0| op_295
  vn_842 -->|in 1| op_295
  vn_843 -->|in 2| op_295
  op_295 -->|out| vn_367
  op_296{"op 296 · * · 0x0000000141500ca8"}
  vn_525 -->|in 0| op_296
  vn_845 -->|in 1| op_296
  op_296 -->|out| vn_846
  op_297{"op 297 · + · 0x0000000141500ca8"}
  vn_778 -->|in 0| op_297
  vn_846 -->|in 1| op_297
  vn_847 -->|in 2| op_297
  op_297 -->|out| vn_390
  op_298{"op 298 · SUB · 0x0000000141500c6d"}
  vn_849 -->|in 0| op_298
  vn_850 -->|in 1| op_298
  op_298 -->|out| vn_172
  op_299{"op 299 · &gt;&gt; · 0x0000000141500c98"}
  vn_859 -->|in 0| op_299
  vn_852 -->|in 1| op_299
  op_299 -->|out| vn_851
  op_300{"op 300 · copy · 0x0000000141500c7f"}
  vn_259 -->|in 0| op_300
  op_300 -->|out| vn_854
  op_301{"op 301 · copy · 0x0000000141500c60"}
  vn_778 -->|in 0| op_301
  op_301 -->|out| vn_855
  op_302{"op 302 · (cast) · 0x0000000141500c44"}
  vn_856 -->|in 0| op_302
  op_302 -->|out| vn_0
  op_303{"op 303 · (cast) · 0x0000000141500c4d"}
  vn_857 -->|in 0| op_303
  op_303 -->|out| vn_448
  op_304{"op 304 · (cast) · 0x0000000141500c84"}
  vn_858 -->|in 0| op_304
  op_304 -->|out| vn_343
  op_305{"op 305 · (cast) · 0x0000000141500c98"}
  vn_453 -->|in 0| op_305
  op_305 -->|out| vn_859
  op_306{"op 306 · (cast) · 0x0000000141500c9a"}
  vn_860 -->|in 0| op_306
  op_306 -->|out| vn_377
  op_307{"op 307 · (cast) · 0x0000000141500c7f"}
  vn_533 -->|in 0| op_307
  op_307 -->|out| vn_861
  op_308{"op 308 · (cast) · 0x0000000141500c81"}
  vn_449 -->|in 0| op_308
  op_308 -->|out| vn_862
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_2 varnode
  class vn_3 varnode
  class vn_4 varnode
  class vn_20 varnode
  class vn_38 varnode
  class vn_97 varnode
  class vn_110 varnode
  class vn_112 varnode
  class vn_130 varnode
  class vn_134 varnode
  class vn_135 varnode
  class vn_151 varnode
  class vn_167 varnode
  class vn_169 varnode
  class vn_172 varnode
  class vn_173 varnode
  class vn_189 varnode
  class vn_203 varnode
  class vn_208 varnode
  class vn_210 varnode
  class vn_231 varnode
  class vn_232 varnode
  class vn_233 varnode
  class vn_259 varnode
  class vn_307 varnode
  class vn_310 varnode
  class vn_343 varnode
  class vn_345 varnode
  class vn_348 varnode
  class vn_367 varnode
  class vn_370 varnode
  class vn_371 varnode
  class vn_377 varnode
  class vn_379 varnode
  class vn_382 varnode
  class vn_390 varnode
  class vn_395 varnode
  class vn_405 varnode
  class vn_406 varnode
  class vn_409 varnode
  class vn_410 varnode
  class vn_411 varnode
  class vn_413 varnode
  class vn_415 varnode
  class vn_417 varnode
  class vn_440 varnode
  class vn_441 varnode
  class vn_444 varnode
  class vn_448 varnode
  class vn_449 varnode
  class vn_453 varnode
  class vn_471 varnode
  class vn_476 varnode
  class vn_504 varnode
  class vn_516 varnode
  class vn_520 varnode
  class vn_525 varnode
  class vn_533 varnode
  class vn_776 varnode
  class vn_777 varnode
  class vn_778 varnode
  class vn_787 varnode
  class vn_794 varnode
  class vn_799 varnode
  class vn_809 varnode
  class vn_828 varnode
  class vn_830 varnode
  class vn_831 varnode
  class vn_832 varnode
  class vn_834 varnode
  class vn_835 varnode
  class vn_839 varnode
  class vn_840 varnode
  class vn_841 varnode
  class vn_842 varnode
  class vn_843 varnode
  class vn_845 varnode
  class vn_846 varnode
  class vn_847 varnode
  class vn_849 varnode
  class vn_850 varnode
  class vn_851 varnode
  class vn_852 varnode
  class vn_853 varnode
  class vn_854 varnode
  class vn_855 varnode
  class vn_856 varnode
  class vn_857 varnode
  class vn_858 varnode
  class vn_859 varnode
  class vn_860 varnode
  class vn_861 varnode
  class vn_862 varnode
  class op_0 operation
  class op_1 operation
  class op_7 operation
  class op_14 operation
  class op_43 operation
  class op_50 operation
  class op_52 operation
  class op_58 operation
  class op_64 operation
  class op_66 operation
  class op_72 operation
  class op_77 operation
  class op_79 operation
  class op_87 operation
  class op_114 operation
  class op_115 operation
  class op_127 operation
  class op_128 operation
  class op_130 operation
  class op_138 operation
  class op_141 operation
  class op_143 operation
  class op_148 operation
  class op_151 operation
  class op_152 operation
  class op_153 operation
  class op_154 operation
  class op_155 operation
  class op_162 operation
  class op_166 operation
  class op_167 operation
  class op_168 operation
  class op_170 operation
  class op_171 operation
  class op_172 operation
  class op_180 operation
  class op_182 operation
  class op_195 operation
  class op_201 operation
  class op_203 operation
  class op_205 operation
  class op_208 operation
  class op_290 operation
  class op_291 operation
  class op_293 operation
  class op_294 operation
  class op_295 operation
  class op_296 operation
  class op_297 operation
  class op_298 operation
  class op_299 operation
  class op_300 operation
  class op_301 operation
  class op_302 operation
  class op_303 operation
  class op_304 operation
  class op_305 operation
  class op_306 operation
  class op_307 operation
  class op_308 operation
```

- **Operations:** 60
- **Varnodes:** 94

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 0 | `0x0000000141500c44` | `+` | 0 | v409, v2 | v856 |
| 1 | `0x0000000141500c44` | `load` | 0 | v4, v0 | v3 |
| 7 | `0x0000000141500c44` | `==` | 0 | v3, v787 | v20 |
| 14 | `0x0000000141500c4b` | `goto` | 0 | v38, v20 | _none_ |
| 43 | `0x0000000141500c5c` | `!=` | 1 | v97, v112 | v110 |
| 50 | `0x0000000141500c5e` | `goto` | 1 | v130, v110 | _none_ |
| 52 | `0x0000000141500c67` | `load` | 3 | v135, v453 | v134 |
| 58 | `0x0000000141500c67` | `==` | 3 | v134, v809 | v151 |
| 64 | `0x0000000141500c6b` | `goto` | 3 | v167, v151 | _none_ |
| 66 | `0x0000000141500c6d` | `load` | 4 | v173, v169 | v849 |
| 72 | `0x0000000141500c6d` | `==` | 4 | v172, v410 | v189 |
| 77 | `0x0000000141500c70` | `goto` | 4 | v203, v189 | _none_ |
| 79 | `0x0000000141500c72` | `+` | 6 | v476, v210 | v208 |
| 87 | `0x0000000141500c75` | `+` | 6 | v232, v233 | v231 |
| 114 | `0x0000000141500c7f` | `<` | 6 | v208, v861 | v307 |
| 115 | `0x0000000141500c7f` | `goto` | 6 | v310, v307 | _none_ |
| 127 | `0x0000000141500c83` | `return` | 7 | v405, v440 | _none_ |
| 128 | `0x0000000141500c84` | `+` | 5 | v409, v345 | v858 |
| 130 | `0x0000000141500c84` | `store` | 5 | v348, v343, v410 | _none_ |
| 138 | `0x0000000141500c93` | `load` | 5 | v371, v367 | v370 |
| 141 | `0x0000000141500c9a` | `+` | 5 | v409, v379 | v860 |
| 143 | `0x0000000141500c9a` | `store` | 5 | v382, v377, v370 | _none_ |
| 148 | `0x0000000141500ca8` | `store` | 5 | v395, v390, v409 | _none_ |
| 151 | `0x0000000141500cac` | `return` | 5 | v406, v444 | _none_ |
| 152 | `0x0000000141500c83` | `copy` | 7 | v778 | v411 |
| 153 | `0x0000000141500cac` | `copy` | 5 | v778 | v413 |
| 154 | `0x0000000141500c83` | `copy` | 7 | v777 | v415 |
| 155 | `0x0000000141500cac` | `copy` | 5 | v777 | v417 |
| 162 | `0x0000000141500c59` | `ZEXT` | 1 | v777 | v97 |
| 166 | `0x0000000141500c81` | `&` | 7 | v862, v830 | v440 |
| 167 | `0x0000000141500c98` | `SUB` | 5 | v851, v853 | v441 |
| 168 | `0x0000000141500c98` | `CONCAT` | 5 | v441, v828 | v444 |
| 170 | `0x0000000141500c4d` | `ZEXT` | 1 | v777 | v857 |
| 171 | `0x0000000141500c81` | `MULTIEQUAL` | 7 | v776, v448, v259 (0<-b0/out0/in0, 1<-b1/out0/in1, 2<-b6/out0/in2) | v449 |
| 172 | `0x0000000141500c67` | `MULTIEQUAL` | 3 | v855, v854 (0<-b2/out0/in0, 1<-b6/out1/in1) | v453 |
| 180 | `0x0000000141500c57` | `copy` | 1 | v799 | v471 |
| 182 | `0x0000000141500c67` | `MULTIEQUAL` | 3 | v471, v208 (0<-b2/out0/in0, 1<-b6/out1/in1) | v476 |
| 195 | `0x0000000141500c75` | `SUB` | 6 | v525, v504 | v232 |
| 201 | `0x0000000141500c54` | `copy` | 1 | v794 | v516 |
| 203 | `0x0000000141500c75` | `ZEXT` | 6 | v231 | v520 |
| 205 | `0x0000000141500c67` | `MULTIEQUAL` | 3 | v516, v520 (0<-b2/out0/in0, 1<-b6/out1/in1) | v525 |
| 208 | `0x0000000141500c59` | `ZEXT` | 1 | v97 | v533 |
| 290 | `0x0000000141500c6d` | `+` | 4 | v453, v831, v832 | v169 |
| 291 | `0x0000000141500c78` | `+` | 6 | v453, v834, v835 | v259 |
| 293 | `0x0000000141500c93` | `*` | 5 | v525, v840 | v841 |
| 294 | `0x0000000141500c93` | `+` | 5 | v841, v839 | v842 |
| 295 | `0x0000000141500c93` | `+` | 5 | v778, v842, v843 | v367 |
| 296 | `0x0000000141500ca8` | `*` | 5 | v525, v845 | v846 |
| 297 | `0x0000000141500ca8` | `+` | 5 | v778, v846, v847 | v390 |
| 298 | `0x0000000141500c6d` | `SUB` | 4 | v849, v850 | v172 |
| 299 | `0x0000000141500c98` | `>>` | 5 | v859, v852 | v851 |
| 300 | `0x0000000141500c7f` | `copy` | 6 | v259 | v854 |
| 301 | `0x0000000141500c60` | `copy` | 2 | v778 | v855 |
| 302 | `0x0000000141500c44` | `(cast)` | 0 | v856 | v0 |
| 303 | `0x0000000141500c4d` | `(cast)` | 1 | v857 | v448 |
| 304 | `0x0000000141500c84` | `(cast)` | 5 | v858 | v343 |
| 305 | `0x0000000141500c98` | `(cast)` | 5 | v453 | v859 |
| 306 | `0x0000000141500c9a` | `(cast)` | 5 | v860 | v377 |
| 307 | `0x0000000141500c7f` | `(cast)` | 6 | v533 | v861 |
| 308 | `0x0000000141500c81` | `(cast)` | 7 | v449 | v862 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v0 | `unique:0x0000000000008f00` | 8 bytes | _temporary / unnamed_ | 302 |
| v2 | `const:0x0000000000000058` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v3 | `unique:0x0000000000023d00` | 4 bytes | _temporary / unnamed_ | 1 |
| v4 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v20 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 7 |
| v38 | `ram:0x0000000141500c81` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v97 | `register:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 162 |
| v110 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 43 |
| v112 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v130 | `ram:0x0000000141500c81` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v134 | `unique:0x0000000000023e00` | 8 bytes | _temporary / unnamed_ | 52 |
| v135 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v151 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 58 |
| v167 | `ram:0x0000000141500c72` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v169 | `unique:0x0000000000008f00` | 8 bytes | _temporary / unnamed_ | 290 |
| v172 | `unique:0x0000000000023d00` | 4 bytes | _temporary / unnamed_ | 298 |
| v173 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v189 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 72 |
| v203 | `ram:0x0000000141500c84` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v208 | `register:0x0000000000000008` | 8 bytes | iVar1 | 79 |
| v210 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v231 | `register:0x0000000000000080` | 4 bytes | _temporary / unnamed_ | 87 |
| v232 | `register:0x0000000000000080` | 4 bytes | _temporary / unnamed_ | 195 |
| v233 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v259 | `register:0x0000000000000000` | 8 bytes | in_RAX | 291 |
| v307 | `unique:0x0000000000025a00` | 1 bytes | _temporary / unnamed_ | 114 |
| v310 | `ram:0x0000000141500c67` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v343 | `unique:0x0000000000008f00` | 8 bytes | _temporary / unnamed_ | 304 |
| v345 | `const:0x0000000000000058` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v348 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v367 | `unique:0x000000000000a100` | 8 bytes | _temporary / unnamed_ | 295 |
| v370 | `unique:0x0000000000023e00` | 8 bytes | _temporary / unnamed_ | 138 |
| v371 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v377 | `unique:0x0000000000009100` | 8 bytes | _temporary / unnamed_ | 306 |
| v379 | `const:0x00000000000000b0` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v382 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v390 | `unique:0x0000000000009500` | 8 bytes | _temporary / unnamed_ | 297 |
| v395 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v405 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v406 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v409 | `register:0x0000000000000008` | 8 bytes | param_1 | _input / undefined_ |
| v410 | `register:0x0000000000000010` | 4 bytes | param_2 | _input / undefined_ |
| v411 | `ram:0x0000000142bec250` | 8 bytes | DAT_142bec250 | 152 |
| v413 | `ram:0x0000000142bec250` | 8 bytes | DAT_142bec250 | 153 |
| v415 | `ram:0x0000000142bec258` | 2 bytes | DAT_142bec258 | 154 |
| v417 | `ram:0x0000000142bec258` | 2 bytes | DAT_142bec258 | 155 |
| v440 | `register:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | 166 |
| v441 | `register:0x0000000000000001` | 7 bytes | _temporary / unnamed_ | 167 |
| v444 | `register:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | 168 |
| v448 | `register:0x0000000000000000` | 8 bytes | in_RAX | 303 |
| v449 | `register:0x0000000000000000` | 8 bytes | in_RAX | 171 |
| v453 | `register:0x0000000000000000` | 8 bytes | in_RAX | 172 |
| v471 | `register:0x0000000000000008` | 8 bytes | iVar1 | 180 |
| v476 | `register:0x0000000000000008` | 8 bytes | iVar1 | 182 |
| v504 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v516 | `register:0x0000000000000080` | 8 bytes | uVar2 | 201 |
| v520 | `register:0x0000000000000080` | 8 bytes | uVar2 | 203 |
| v525 | `register:0x0000000000000080` | 8 bytes | uVar2 | 205 |
| v533 | `register:0x0000000000000090` | 8 bytes | _temporary / unnamed_ | 208 |
| v776 | `register:0x0000000000000000` | 8 bytes | in_RAX | _input / undefined_ |
| v777 | `ram:0x0000000142bec258` | 2 bytes | DAT_142bec258 | _input / undefined_ |
| v778 | `ram:0x0000000142bec250` | 8 bytes | DAT_142bec250 | _input / undefined_ |
| v787 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v794 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v799 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v809 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v828 | `const:0x0000000000000001` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v830 | `const:0xffffffffffffff00` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v831 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v832 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v834 | `const:0x0000000000000003` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v835 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v839 | `const:0x0000000000000002` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v840 | `const:0x0000000000000003` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v841 | `unique:0x0000000010000048` | 8 bytes | _temporary / unnamed_ | 293 |
| v842 | `unique:0x0000000010000050` | 8 bytes | _temporary / unnamed_ | 294 |
| v843 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v845 | `const:0x0000000000000003` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v846 | `unique:0x0000000010000060` | 8 bytes | _temporary / unnamed_ | 296 |
| v847 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v849 | `unique:0x0000000010000070` | 8 bytes | _temporary / unnamed_ | 66 |
| v850 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v851 | `unique:0x0000000010000078` | 8 bytes | _temporary / unnamed_ | 299 |
| v852 | `const:0x0000000000000008` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v853 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v854 | `unique:0x0000000010000080` | 8 bytes | in_RAX | 300 |
| v855 | `unique:0x0000000010000088` | 8 bytes | in_RAX | 301 |
| v856 | `unique:0x0000000010000090` | 8 bytes | _temporary / unnamed_ | 0 |
| v857 | `unique:0x0000000010000098` | 8 bytes | _temporary / unnamed_ | 170 |
| v858 | `unique:0x00000000100000a0` | 8 bytes | _temporary / unnamed_ | 128 |
| v859 | `unique:0x00000000100000a8` | 8 bytes | _temporary / unnamed_ | 305 |
| v860 | `unique:0x00000000100000b0` | 8 bytes | _temporary / unnamed_ | 141 |
| v861 | `unique:0x00000000100000b8` | 8 bytes | _temporary / unnamed_ | 307 |
| v862 | `unique:0x00000000100000c0` | 8 bytes | _temporary / unnamed_ | 308 |

#### Native High P-Code listing

```text
bool = %0x00000206:1(0x000141500c44:7) implied (consumed=0xff) (internal=<native-object-address>) (create=0x14)
bool = %0x00000206:1(0x000141500c5c:2b) implied (consumed=0xff) (internal=<native-object-address>) (create=0x6e)
bool = %0x00000206:1(0x000141500c67:3a) implied (consumed=0xff) (internal=<native-object-address>) (create=0x97)
bool = %0x00000206:1(0x000141500c6d:48) implied (consumed=0xff) (internal=<native-object-address>) (create=0xbd)
bool = u0x00025a00:1(0x000141500c7f:72) implied (consumed=0xff) (internal=<native-object-address>) (create=0x133)
code() = r0x000141500c67:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x136)
code() = r0x000141500c72:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xa7)
code() = r0x000141500c81:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x26)
code() = r0x000141500c81:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x82)
code() = r0x000141500c84:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xcb)
int * = u0x00008f00(0x000141500c84:130) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x157)
int = RDX:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x19a)
int4 * = u0x00008f00(0x000141500c44:12e) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x0)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x313)
int4 = R8:4(0x000141500c75:c3) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xe8)
int4 = u0x00023d00:4(0x000141500c44:1) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3)
int4 = u0x00023d00:4(0x000141500c6d:12a) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xac)
int8 * = RAX(0x000141500c4d:12f) (consumed=0xffffffffffffff00) (internal=<native-object-address>) (create=0x1c0)
int8 * = RAX(0x000141500c67:ac) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1c5)
int8 * = RAX(0x000141500c78:123) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x103)
int8 * = RAX(0x000141500c81:ab) (consumed=0xffffffffffffff00) (internal=<native-object-address>) (create=0x1c1)
int8 * = RAX(i) mapped (consumed=0xffffffffffffff00) (internal=<native-object-address>) (create=0x308)
int8 * = r0x000142bec250(0x000141500c83:98) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x19b)
int8 * = r0x000142bec250(0x000141500cac:99) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x19d)
int8 * = r0x000142bec250(i) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x30a)
int8 * = u0x00008f00(0x000141500c6d:122) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa9)
int8 * = u0x00009100(0x000141500c9a:132) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x179)
int8 * = u0x00009500(0x000141500ca8:129) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x186)
int8 * = u0x0000a100(0x000141500c93:127) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x16f)
int8 * = u0x10000080(0x000141500c7f:12c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x356)
int8 * = u0x10000088(0x000141500c60:12d) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x357)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x31f)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x329)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x33f)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd2)
int8 = #0x2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x347)
int8 = #0x3 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x342)
int8 = #0x3 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x348)
int8 = #0x3 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34d)
int8 = #0x58 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x159)
int8 = #0x58 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x340)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x343)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34b)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34f)
int8 = #0xb0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17b)
int8 = RCX(0x000141500c57:b4) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d7)
int8 = RCX(0x000141500c67:b6) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1dc)
int8 = RCX(0x000141500c72:4f) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd0)
int8 = u0x00023e00(0x000141500c67:34) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x86)
int8 = u0x00023e00(0x000141500c93:8a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x172)
int8 = u0x10000070(0x000141500c6d:42) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x351)
int8 = u0x100000b8(0x000141500c7f:133) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x35d)
longlong = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x199)
longlong = u0x10000090(0x000141500c44:0) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x358)
longlong = u0x100000a0(0x000141500c84:80) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x35a)
longlong = u0x100000b0(0x000141500c9a:8d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x35c)
uint2 = r0x000142bec258:2(0x000141500c83:9a) tied mapped persistent addrforce (consumed=0xffff) (internal=<native-object-address>) (create=0x19f)
uint2 = r0x000142bec258:2(0x000141500cac:9b) tied mapped persistent addrforce (consumed=0xffff) (internal=<native-object-address>) (create=0x1a1)
uint2 = r0x000142bec258:2(i) tied mapped persistent (consumed=0xffff) (internal=<native-object-address>) (create=0x309)
uint4 = #0x0:4 (consumed=0xffff) (internal=<native-object-address>) (create=0x70)
uint4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0xe9)
uint4 = R8:4(0x000141500c75:57) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xe7)
uint4 = RAX:4(0x000141500c59:a2) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x61)
uint8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x31a)
uint8 = #0xffffffffffffff00 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x33e)
uint8 = %0x00000090(0x000141500c59:d0) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x215)
uint8 = R8(0x000141500c54:c9) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x204)
uint8 = R8(0x000141500c67:cd) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x20d)
uint8 = R8(0x000141500c75:cb) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x208)
uint8 = RAX(0x000141500c81:a6) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1b8)
uint8 = RAX(0x000141500c98:a8) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1bc)
uint8 = u0x10000048(0x000141500c93:125) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x349)
uint8 = u0x10000050(0x000141500c93:126) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34a)
uint8 = u0x10000060(0x000141500ca8:128) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34e)
uint8 = u0x10000078(0x000141500c98:12b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x353)
uint8 = u0x10000098(0x000141500c4d:aa) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x359)
uint8 = u0x100000a8(0x000141500c98:131) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x35b)
uint8 = u0x100000c0(0x000141500c81:134) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x35e)
unkbyte7 = RAX+1:7(0x000141500c98:a7) implied (consumed=0xffffffffffffff) (internal=<native-object-address>) (create=0x1b9)
xunknown1 = #0x1:1 (consumed=0xff) (internal=<native-object-address>) (create=0x33c)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x352)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x355)
xunknown4 = #0x8:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x354)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x195)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x196)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1f8)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x15c)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x173)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17e)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x18b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x87)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xad)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

ulonglong __cdecl FUN_141500c44(longlong param_1,int param_2)

{
  int8 *in_RAX;
  int8 iVar1;
  uint8 uVar2;

  if (*(int4 *)(param_1 + 0x58) == 0) {
    in_RAX = (int8 *)(uint8)DAT_142bec258;
    uVar2 = 0;
    iVar1 = 0;
    if ((uint4)DAT_142bec258 != 0) {
      in_RAX = DAT_142bec250;
      do {
        if ((*in_RAX == 0) && ((int4)in_RAX[1] == param_2)) {
          *(int *)(param_1 + 0x58) = param_2;
          *(int8 *)(param_1 + 0xb0) = DAT_142bec250[uVar2 * 3 + 2];
          DAT_142bec250[uVar2 * 3] = param_1;
          return CONCAT71((unkint7)((uint8)in_RAX >> 8),1);
        }
        iVar1 = iVar1 + 1;
        uVar2 = (uint8)((int4)uVar2 + 1);
        in_RAX = in_RAX + 3;
      } while (iVar1 < (int8)(uint8)(uint4)DAT_142bec258);
    }
  }
  return (uint8)in_RAX & 0xffffffffffffff00;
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
bool = %0x00000206:1(0x000141500c44:7) implied (consumed=0xff) (internal=<native-object-address>) (create=0x14)
bool = %0x00000206:1(0x000141500c5c:2b) implied (consumed=0xff) (internal=<native-object-address>) (create=0x6e)
bool = %0x00000206:1(0x000141500c67:3a) implied (consumed=0xff) (internal=<native-object-address>) (create=0x97)
bool = %0x00000206:1(0x000141500c6d:48) implied (consumed=0xff) (internal=<native-object-address>) (create=0xbd)
bool = u0x00025a00:1(0x000141500c7f:72) implied (consumed=0xff) (internal=<native-object-address>) (create=0x133)
code() = r0x000141500c67:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x136)
code() = r0x000141500c72:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xa7)
code() = r0x000141500c81:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x26)
code() = r0x000141500c81:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x82)
code() = r0x000141500c84:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0xcb)
int * = u0x00008f00(0x000141500c84:130) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x157)
int = RDX:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x19a)
int4 * = u0x00008f00(0x000141500c44:12e) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x0)
int4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x313)
int4 = R8:4(0x000141500c75:c3) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xe8)
int4 = u0x00023d00:4(0x000141500c44:1) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3)
int4 = u0x00023d00:4(0x000141500c6d:12a) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xac)
int8 * = RAX(0x000141500c4d:12f) (consumed=0xffffffffffffff00) (internal=<native-object-address>) (create=0x1c0)
int8 * = RAX(0x000141500c67:ac) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1c5)
int8 * = RAX(0x000141500c78:123) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x103)
int8 * = RAX(0x000141500c81:ab) (consumed=0xffffffffffffff00) (internal=<native-object-address>) (create=0x1c1)
int8 * = RAX(i) mapped (consumed=0xffffffffffffff00) (internal=<native-object-address>) (create=0x308)
int8 * = r0x000142bec250(0x000141500c83:98) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x19b)
int8 * = r0x000142bec250(0x000141500cac:99) tied mapped persistent addrforce (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x19d)
int8 * = r0x000142bec250(i) tied mapped persistent (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x30a)
int8 * = u0x00008f00(0x000141500c6d:122) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa9)
int8 * = u0x00009100(0x000141500c9a:132) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x179)
int8 * = u0x00009500(0x000141500ca8:129) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x186)
int8 * = u0x0000a100(0x000141500c93:127) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x16f)
int8 * = u0x10000080(0x000141500c7f:12c) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x356)
int8 * = u0x10000088(0x000141500c60:12d) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x357)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x31f)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x329)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x33f)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd2)
int8 = #0x2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x347)
int8 = #0x3 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x342)
int8 = #0x3 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x348)
int8 = #0x3 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34d)
int8 = #0x58 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x159)
int8 = #0x58 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x340)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x343)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34b)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34f)
int8 = #0xb0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17b)
int8 = RCX(0x000141500c57:b4) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d7)
int8 = RCX(0x000141500c67:b6) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1dc)
int8 = RCX(0x000141500c72:4f) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd0)
int8 = u0x00023e00(0x000141500c67:34) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x86)
int8 = u0x00023e00(0x000141500c93:8a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x172)
int8 = u0x10000070(0x000141500c6d:42) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x351)
int8 = u0x100000b8(0x000141500c7f:133) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x35d)
longlong = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x199)
longlong = u0x10000090(0x000141500c44:0) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x358)
longlong = u0x100000a0(0x000141500c84:80) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x35a)
longlong = u0x100000b0(0x000141500c9a:8d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x35c)
uint2 = r0x000142bec258:2(0x000141500c83:9a) tied mapped persistent addrforce (consumed=0xffff) (internal=<native-object-address>) (create=0x19f)
uint2 = r0x000142bec258:2(0x000141500cac:9b) tied mapped persistent addrforce (consumed=0xffff) (internal=<native-object-address>) (create=0x1a1)
uint2 = r0x000142bec258:2(i) tied mapped persistent (consumed=0xffff) (internal=<native-object-address>) (create=0x309)
uint4 = #0x0:4 (consumed=0xffff) (internal=<native-object-address>) (create=0x70)
uint4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0xe9)
uint4 = R8:4(0x000141500c75:57) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xe7)
uint4 = RAX:4(0x000141500c59:a2) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x61)
uint8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x31a)
uint8 = #0xffffffffffffff00 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x33e)
uint8 = %0x00000090(0x000141500c59:d0) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x215)
uint8 = R8(0x000141500c54:c9) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x204)
uint8 = R8(0x000141500c67:cd) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x20d)
uint8 = R8(0x000141500c75:cb) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x208)
uint8 = RAX(0x000141500c81:a6) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1b8)
uint8 = RAX(0x000141500c98:a8) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1bc)
uint8 = u0x10000048(0x000141500c93:125) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x349)
uint8 = u0x10000050(0x000141500c93:126) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34a)
uint8 = u0x10000060(0x000141500ca8:128) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34e)
uint8 = u0x10000078(0x000141500c98:12b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x353)
uint8 = u0x10000098(0x000141500c4d:aa) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x359)
uint8 = u0x100000a8(0x000141500c98:131) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x35b)
uint8 = u0x100000c0(0x000141500c81:134) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x35e)
unkbyte7 = RAX+1:7(0x000141500c98:a7) implied (consumed=0xffffffffffffff) (internal=<native-object-address>) (create=0x1b9)
xunknown1 = #0x1:1 (consumed=0xff) (internal=<native-object-address>) (create=0x33c)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x352)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x355)
xunknown4 = #0x8:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x354)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x195)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x196)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1f8)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x15c)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x173)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17e)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x18b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x87)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xad)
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
| `0x0000000141500c44` | 4 bytes | 0, 1, 7, 302 | 64, 78, 80, 82, 86, 88 |
| `0x0000000141500c4b` | 2 bytes | 14 | 60 |
| `0x0000000141500c4d` | 7 bytes | 170, 303 | 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118 |
| `0x0000000141500c54` | 3 bytes | 201 | 122, 123, 124, 125, 126, 127 |
| `0x0000000141500c57` | 2 bytes | 180 | 131, 132, 133, 134, 135, 136 |
| `0x0000000141500c59` | 3 bytes | 162, 208 | 152, 457 |
| `0x0000000141500c5c` | 2 bytes | 43 | 154, 156 |
| `0x0000000141500c5e` | 2 bytes | 50 | 140 |
| `0x0000000141500c60` | 7 bytes | 301 | 164, 165, 166, 167, 168, 169 |
| `0x0000000141500c67` | 4 bytes | 52, 58, 172, 182, 205 | 187, 189, 191, 193 |
| `0x0000000141500c6b` | 2 bytes | 64 | _none_ |
| `0x0000000141500c6d` | 3 bytes | 66, 72, 290, 298 | 201, 202, 203, 204, 205, 206, 207, 208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219, 220 |
| `0x0000000141500c70` | 2 bytes | 77 | 181, 201, 202, 203, 204, 205, 206, 207, 208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219, 220 |
| `0x0000000141500c72` | 3 bytes | 79 | 364, 365, 366, 367, 368, 369, 370, 371, 372, 373 |
| `0x0000000141500c75` | 3 bytes | 87, 195, 203 | 377, 378, 379, 380, 381, 382, 383, 384, 385, 386, 387, 388, 389, 390, 391, 392, 393, 394, 395, 396, 397, 398, 399, 400, 401, 402, 403, 404, 405, 406 |
| `0x0000000141500c78` | 4 bytes | 291 | 410, 411, 412, 413, 414, 415, 416, 417, 418, 419 |
| `0x0000000141500c7f` | 2 bytes | 114, 115, 300, 307 | 425, 429, 431 |
| `0x0000000141500c81` | 2 bytes | 166, 171, 308 | 468, 469, 470, 471, 472, 473, 474, 475, 476, 477, 478, 479, 480, 481, 482, 483 |
| `0x0000000141500c83` | 1 bytes | 127, 152, 154 | 468, 469, 470, 471, 472, 473, 474, 475, 476, 477, 478, 479, 480, 481, 482, 483 |
| `0x0000000141500c84` | 4 bytes | 128, 130, 304 | 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239, 240, 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254 |
| `0x0000000141500c93` | 5 bytes | 138, 293, 294, 295 | 258, 259, 260, 261, 262, 263, 264, 265, 266, 267, 268, 269, 270, 271, 272, 273, 274, 275, 276, 277, 278, 279, 280, 281, 282, 283, 284, 285, 286, 287, 288, 289, 290, 291, 292, 293, 294, 295, 296, 297 |
| `0x0000000141500c98` | 2 bytes | 167, 168, 299, 305 | 320, 321, 322, 323, 324, 325, 326, 327, 328, 329, 330, 331, 332, 333, 334, 335, 336, 337, 338, 339, 340, 341, 342, 343, 344, 345, 346, 347, 348, 349, 350, 351, 352, 353, 354, 355, 356, 357 |
| `0x0000000141500c9a` | 7 bytes | 141, 143, 306 | 258, 259, 260, 261, 262, 263, 264, 265, 266, 267, 268, 269, 270, 271, 272, 273, 274, 275, 276, 277, 278, 279, 280, 281, 282, 283, 284, 285, 286, 287, 288, 289, 290, 291, 292, 293, 294, 295, 296, 297 |
| `0x0000000141500ca8` | 4 bytes | 148, 296, 297 | 301, 302, 303, 304, 305, 306, 307, 308, 309, 310, 311, 312, 313, 314, 315, 316 |
| `0x0000000141500cac` | 1 bytes | 151, 153, 155 | 320, 321, 322, 323, 324, 325, 326, 327, 328, 329, 330, 331, 332, 333, 334, 335, 336, 337, 338, 339, 340, 341, 342, 343, 344, 345, 346, 347, 348, 349, 350, 351, 352, 353, 354, 355, 356, 357 |

#### Debug instruction-to-C anchors

These debugger-oriented mappings associate each instruction with one source-line anchor; they are separate from the exact native Clang/P-Code provenance above.

| Machine address | Instruction length | C markup anchor | Mapping kind |
| --- | ---: | ---: | --- |
| `0x0000000141500c44` | 4 bytes | 131 | data flow |
| `0x0000000141500c48` | 3 bytes | 131 | data flow |
| `0x0000000141500c4b` | 2 bytes | 95 | coverage |
| `0x0000000141500c4d` | 7 bytes | 95 | semantic |
| `0x0000000141500c54` | 3 bytes | 122 | semantic |
| `0x0000000141500c57` | 2 bytes | 131 | semantic |
| `0x0000000141500c59` | 3 bytes | 95 | data flow |
| `0x0000000141500c5c` | 2 bytes | 95 | data flow |
| `0x0000000141500c5e` | 2 bytes | 364 | data flow |
| `0x0000000141500c60` | 7 bytes | 164 | semantic |
| `0x0000000141500c67` | 4 bytes | 201 | data flow |
| `0x0000000141500c6b` | 2 bytes | 164 | data flow |
| `0x0000000141500c6d` | 3 bytes | 201 | semantic |
| `0x0000000141500c70` | 2 bytes | 201 | semantic |
| `0x0000000141500c72` | 3 bytes | 364 | semantic |
| `0x0000000141500c75` | 3 bytes | 377 | semantic |
| `0x0000000141500c78` | 4 bytes | 410 | semantic |
| `0x0000000141500c7c` | 3 bytes | 229 | data flow |
| `0x0000000141500c7f` | 2 bytes | 364 | data flow |
| `0x0000000141500c81` | 2 bytes | 468 | semantic |
| `0x0000000141500c83` | 1 bytes | 468 | semantic |
| `0x0000000141500c84` | 4 bytes | 229 | semantic |
| `0x0000000141500c88` | 7 bytes | 229 | data flow |
| `0x0000000141500c8f` | 4 bytes | 258 | data flow |
| `0x0000000141500c93` | 5 bytes | 258 | semantic |
| `0x0000000141500c98` | 2 bytes | 320 | semantic |
| `0x0000000141500c9a` | 7 bytes | 258 | semantic |
| `0x0000000141500ca1` | 7 bytes | 258 | data flow |
| `0x0000000141500ca8` | 4 bytes | 301 | semantic |
| `0x0000000141500cac` | 1 bytes | 320 | semantic |

#### Clang markup nodes

| Node | Parent | Statement | Element | Content | Selectable | Primary operation | Operation refs | Varnode | Field offset | Originating machine addresses |
| ---: | ---: | ---: | --- | --- | --- | ---: | --- | ---: | ---: | --- |
| 0 | _none_ | _none_ | function |  | no | _none_ |  | _none_ |  | _none_ |
| 1 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 2 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 3 | 0 | _none_ | funcproto |  | no | _none_ |  | _none_ |  | _none_ |
| 4 | 3 | _none_ | return_type |  | yes | _none_ |  | 440 |  | _none_ |
| 5 | 4 | _none_ | type | ulonglong | yes | _none_ |  | _none_ |  | _none_ |
| 6 | 4 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 7 | 4 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 8 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 9 | 3 | _none_ | syntax | __cdecl | yes | _none_ |  | _none_ |  | _none_ |
| 10 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 11 | 3 | _none_ | funcname | FUN_141500c44 | yes | _none_ |  | _none_ |  | _none_ |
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
| 34 | 33 | _none_ | type | int8 | yes | _none_ |  | _none_ |  | _none_ |
| 35 | 33 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 36 | 33 | _none_ | op | * | yes | _none_ |  | _none_ |  | _none_ |
| 37 | 33 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 38 | 33 | _none_ | variable | in_RAX | yes | _none_ |  | _none_ |  | _none_ |
| 39 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 40 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 41 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 42 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 43 | 42 | _none_ | type | int8 | yes | _none_ |  | _none_ |  | _none_ |
| 44 | 42 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 45 | 42 | _none_ | variable | iVar1 | yes | _none_ |  | _none_ |  | _none_ |
| 46 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 47 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 48 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 49 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 50 | 49 | _none_ | type | uint8 | yes | _none_ |  | _none_ |  | _none_ |
| 51 | 49 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 52 | 49 | _none_ | variable | uVar2 | yes | _none_ |  | _none_ |  | _none_ |
| 53 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 54 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 55 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 56 | 0 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 57 | 56 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 58 | 57 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 59 | 57 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 60 | 57 | _none_ | op | if | yes | 14 | 14 | _none_ |  | `0x0000000141500c4b` |
| 61 | 57 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 62 | 57 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 63 | 57 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 64 | 57 | _none_ | op | * | yes | 1 | 1 | _none_ |  | `0x0000000141500c44` |
| 65 | 57 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 66 | 57 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 67 | 57 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 68 | 57 | _none_ | type | int4 | yes | _none_ |  | _none_ |  | _none_ |
| 69 | 57 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 70 | 57 | _none_ | op | * | yes | _none_ |  | _none_ |  | _none_ |
| 71 | 57 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 72 | 57 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 73 | 57 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 74 | 57 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 75 | 57 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 76 | 57 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 77 | 57 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 78 | 57 | _none_ | variable | param_1 | yes | 0 | 0 | 409 |  | `0x0000000141500c44` |
| 79 | 57 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 80 | 57 | _none_ | op | + | yes | 0 | 0 | _none_ |  | `0x0000000141500c44` |
| 81 | 57 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 82 | 57 | _none_ | variable | 0x58 | yes | 0 | 0 | 2 |  | `0x0000000141500c44` |
| 83 | 57 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 84 | 57 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 85 | 57 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 86 | 57 | _none_ | op | == | yes | 7 | 7 | _none_ |  | `0x0000000141500c44` |
| 87 | 57 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 88 | 57 | _none_ | variable | 0 | yes | 7 | 7 | 787 |  | `0x0000000141500c44` |
| 89 | 57 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 90 | 57 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 91 | 57 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 92 | 57 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 93 | 57 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 94 | 93 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 95 | 93 | 95 | statement |  | no | 303 | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 96 | 95 | 95 | variable | in_RAX | yes | 303 | 170, 303 | 448 |  | `0x0000000141500c4d` |
| 97 | 95 | 95 | syntax |  | yes | _none_ | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 98 | 95 | 95 | op | = | yes | 303 | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 99 | 95 | 95 | syntax |  | yes | _none_ | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 100 | 95 | 95 | syntax | ( | yes | _none_ | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 101 | 95 | 95 | syntax |  | yes | _none_ | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 102 | 95 | 95 | type | int8 | yes | _none_ | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 103 | 95 | 95 | syntax |  | yes | _none_ | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 104 | 95 | 95 | op | * | yes | _none_ | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 105 | 95 | 95 | syntax |  | yes | _none_ | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 106 | 95 | 95 | syntax |  | yes | _none_ | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 107 | 95 | 95 | syntax |  | yes | _none_ | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 108 | 95 | 95 | syntax | ) | yes | _none_ | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 109 | 95 | 95 | syntax |  | yes | _none_ | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 110 | 95 | 95 | syntax | ( | yes | _none_ | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 111 | 95 | 95 | syntax |  | yes | _none_ | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 112 | 95 | 95 | type | uint8 | yes | _none_ | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 113 | 95 | 95 | syntax |  | yes | _none_ | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 114 | 95 | 95 | syntax |  | yes | _none_ | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 115 | 95 | 95 | syntax |  | yes | _none_ | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 116 | 95 | 95 | syntax | ) | yes | _none_ | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 117 | 95 | 95 | syntax |  | yes | _none_ | 170, 303 | _none_ |  | `0x0000000141500c4d` |
| 118 | 95 | 95 | variable | DAT_142bec258 | yes | 170 | 170, 303 | 777 |  | `0x0000000141500c4d` |
| 119 | 93 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 120 | 93 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 121 | 93 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 122 | 93 | 122 | statement |  | no | 201 | 201 | _none_ |  | `0x0000000141500c54` |
| 123 | 122 | 122 | variable | uVar2 | yes | 201 | 201 | 516 |  | `0x0000000141500c54` |
| 124 | 122 | 122 | syntax |  | yes | _none_ | 201 | _none_ |  | `0x0000000141500c54` |
| 125 | 122 | 122 | op | = | yes | 201 | 201 | _none_ |  | `0x0000000141500c54` |
| 126 | 122 | 122 | syntax |  | yes | _none_ | 201 | _none_ |  | `0x0000000141500c54` |
| 127 | 122 | 122 | variable | 0 | yes | 201 | 201 | 794 |  | `0x0000000141500c54` |
| 128 | 93 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 129 | 93 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 130 | 93 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 131 | 93 | 131 | statement |  | no | 180 | 180 | _none_ |  | `0x0000000141500c57` |
| 132 | 131 | 131 | variable | iVar1 | yes | 180 | 180 | 471 |  | `0x0000000141500c57` |
| 133 | 131 | 131 | syntax |  | yes | _none_ | 180 | _none_ |  | `0x0000000141500c57` |
| 134 | 131 | 131 | op | = | yes | 180 | 180 | _none_ |  | `0x0000000141500c57` |
| 135 | 131 | 131 | syntax |  | yes | _none_ | 180 | _none_ |  | `0x0000000141500c57` |
| 136 | 131 | 131 | variable | 0 | yes | 180 | 180 | 799 |  | `0x0000000141500c57` |
| 137 | 93 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 138 | 93 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 139 | 93 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 140 | 93 | _none_ | op | if | yes | 50 | 50 | _none_ |  | `0x0000000141500c5e` |
| 141 | 93 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 142 | 93 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 143 | 93 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 144 | 93 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 145 | 93 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 146 | 93 | _none_ | type | uint4 | yes | _none_ |  | _none_ |  | _none_ |
| 147 | 93 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 148 | 93 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 149 | 93 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 150 | 93 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 151 | 93 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 152 | 93 | _none_ | variable | DAT_142bec258 | yes | 162 | 162 | 777 |  | `0x0000000141500c59` |
| 153 | 93 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 154 | 93 | _none_ | op | != | yes | 43 | 43 | _none_ |  | `0x0000000141500c5c` |
| 155 | 93 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 156 | 93 | _none_ | variable | 0 | yes | 43 | 43 | 112 |  | `0x0000000141500c5c` |
| 157 | 93 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 158 | 93 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 159 | 93 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 160 | 93 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 161 | 93 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 162 | 161 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 163 | 162 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 164 | 162 | 164 | statement |  | no | 301 | 301 | _none_ |  | `0x0000000141500c60` |
| 165 | 164 | 164 | variable | in_RAX | yes | 301 | 301 | 855 |  | `0x0000000141500c60` |
| 166 | 164 | 164 | syntax |  | yes | _none_ | 301 | _none_ |  | `0x0000000141500c60` |
| 167 | 164 | 164 | op | = | yes | 301 | 301 | _none_ |  | `0x0000000141500c60` |
| 168 | 164 | 164 | syntax |  | yes | _none_ | 301 | _none_ |  | `0x0000000141500c60` |
| 169 | 164 | 164 | variable | DAT_142bec250 | yes | 301 | 301 | 778 |  | `0x0000000141500c60` |
| 170 | 162 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 171 | 162 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 172 | 161 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 173 | 172 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 174 | 172 | _none_ | syntax | do | yes | _none_ |  | _none_ |  | _none_ |
| 175 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 176 | 172 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 177 | 172 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 178 | 177 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 179 | 178 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 180 | 178 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 181 | 178 | _none_ | op | if | yes | 77 | 77 | _none_ |  | `0x0000000141500c70` |
| 182 | 178 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 183 | 178 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 184 | 178 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 185 | 178 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 186 | 178 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 187 | 178 | _none_ | op | * | yes | 52 | 52 | _none_ |  | `0x0000000141500c67` |
| 188 | 178 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 189 | 178 | _none_ | variable | in_RAX | yes | 52 | 52 | 453 |  | `0x0000000141500c67` |
| 190 | 178 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 191 | 178 | _none_ | op | == | yes | 58 | 58 | _none_ |  | `0x0000000141500c67` |
| 192 | 178 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 193 | 178 | _none_ | variable | 0 | yes | 58 | 58 | 809 |  | `0x0000000141500c67` |
| 194 | 178 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 195 | 178 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 196 | 178 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 197 | 178 | _none_ | op | && | yes | _none_ |  | _none_ |  | _none_ |
| 198 | 178 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 199 | 178 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 200 | 178 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 201 | 178 | 201 | statement |  | no | 77 | 72, 77, 290 | _none_ |  | `0x0000000141500c6d`, `0x0000000141500c70` |
| 202 | 201 | 201 | syntax | ( | yes | _none_ | 72, 77, 290 | _none_ |  | `0x0000000141500c6d`, `0x0000000141500c70` |
| 203 | 201 | 201 | syntax |  | yes | _none_ | 72, 77, 290 | _none_ |  | `0x0000000141500c6d`, `0x0000000141500c70` |
| 204 | 201 | 201 | type | int4 | yes | _none_ | 72, 77, 290 | _none_ |  | `0x0000000141500c6d`, `0x0000000141500c70` |
| 205 | 201 | 201 | syntax |  | yes | _none_ | 72, 77, 290 | _none_ |  | `0x0000000141500c6d`, `0x0000000141500c70` |
| 206 | 201 | 201 | syntax |  | yes | _none_ | 72, 77, 290 | _none_ |  | `0x0000000141500c6d`, `0x0000000141500c70` |
| 207 | 201 | 201 | syntax |  | yes | _none_ | 72, 77, 290 | _none_ |  | `0x0000000141500c6d`, `0x0000000141500c70` |
| 208 | 201 | 201 | syntax | ) | yes | _none_ | 72, 77, 290 | _none_ |  | `0x0000000141500c6d`, `0x0000000141500c70` |
| 209 | 201 | 201 | syntax |  | yes | _none_ | 72, 77, 290 | _none_ |  | `0x0000000141500c6d`, `0x0000000141500c70` |
| 210 | 201 | 201 | variable | in_RAX | yes | 290 | 72, 77, 290 | 453 |  | `0x0000000141500c6d`, `0x0000000141500c70` |
| 211 | 201 | 201 | syntax |  | yes | _none_ | 72, 77, 290 | _none_ |  | `0x0000000141500c6d`, `0x0000000141500c70` |
| 212 | 201 | 201 | syntax | [ | yes | _none_ | 72, 77, 290 | _none_ |  | `0x0000000141500c6d`, `0x0000000141500c70` |
| 213 | 201 | 201 | syntax |  | yes | _none_ | 72, 77, 290 | _none_ |  | `0x0000000141500c6d`, `0x0000000141500c70` |
| 214 | 201 | 201 | variable | 1 | yes | 290 | 72, 77, 290 | 831 |  | `0x0000000141500c6d`, `0x0000000141500c70` |
| 215 | 201 | 201 | syntax |  | yes | _none_ | 72, 77, 290 | _none_ |  | `0x0000000141500c6d`, `0x0000000141500c70` |
| 216 | 201 | 201 | syntax | ] | yes | _none_ | 72, 77, 290 | _none_ |  | `0x0000000141500c6d`, `0x0000000141500c70` |
| 217 | 201 | 201 | syntax |  | yes | _none_ | 72, 77, 290 | _none_ |  | `0x0000000141500c6d`, `0x0000000141500c70` |
| 218 | 201 | 201 | op | == | yes | 72 | 72, 77, 290 | _none_ |  | `0x0000000141500c6d`, `0x0000000141500c70` |
| 219 | 201 | 201 | syntax |  | yes | _none_ | 72, 77, 290 | _none_ |  | `0x0000000141500c6d`, `0x0000000141500c70` |
| 220 | 201 | 201 | variable | param_2 | yes | 72 | 72, 77, 290 | 410 |  | `0x0000000141500c6d`, `0x0000000141500c70` |
| 221 | 178 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 222 | 178 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 223 | 178 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 224 | 178 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 225 | 178 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 226 | 178 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 227 | 178 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 228 | 227 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 229 | 227 | 229 | statement |  | no | 130 | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 230 | 229 | 229 | op | * | yes | 130 | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 231 | 229 | 229 | syntax |  | yes | _none_ | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 232 | 229 | 229 | syntax | ( | yes | _none_ | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 233 | 229 | 229 | syntax |  | yes | _none_ | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 234 | 229 | 229 | type | int | yes | _none_ | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 235 | 229 | 229 | syntax |  | yes | _none_ | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 236 | 229 | 229 | op | * | yes | _none_ | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 237 | 229 | 229 | syntax |  | yes | _none_ | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 238 | 229 | 229 | syntax |  | yes | _none_ | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 239 | 229 | 229 | syntax |  | yes | _none_ | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 240 | 229 | 229 | syntax | ) | yes | _none_ | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 241 | 229 | 229 | syntax |  | yes | _none_ | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 242 | 229 | 229 | syntax | ( | yes | _none_ | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 243 | 229 | 229 | syntax |  | yes | _none_ | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 244 | 229 | 229 | variable | param_1 | yes | 128 | 128, 130 | 409 |  | `0x0000000141500c84` |
| 245 | 229 | 229 | syntax |  | yes | _none_ | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 246 | 229 | 229 | op | + | yes | 128 | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 247 | 229 | 229 | syntax |  | yes | _none_ | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 248 | 229 | 229 | variable | 0x58 | yes | 128 | 128, 130 | 345 |  | `0x0000000141500c84` |
| 249 | 229 | 229 | syntax |  | yes | _none_ | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 250 | 229 | 229 | syntax | ) | yes | _none_ | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 251 | 229 | 229 | syntax |  | yes | _none_ | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 252 | 229 | 229 | op | = | yes | 130 | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 253 | 229 | 229 | syntax |  | yes | _none_ | 128, 130 | _none_ |  | `0x0000000141500c84` |
| 254 | 229 | 229 | variable | param_2 | yes | 130 | 128, 130 | 410 |  | `0x0000000141500c84` |
| 255 | 227 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 256 | 227 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 257 | 227 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 258 | 227 | 258 | statement |  | no | 143 | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 259 | 258 | 258 | op | * | yes | 143 | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 260 | 258 | 258 | syntax |  | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 261 | 258 | 258 | syntax | ( | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 262 | 258 | 258 | syntax |  | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 263 | 258 | 258 | type | int8 | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 264 | 258 | 258 | syntax |  | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 265 | 258 | 258 | op | * | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 266 | 258 | 258 | syntax |  | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 267 | 258 | 258 | syntax |  | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 268 | 258 | 258 | syntax |  | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 269 | 258 | 258 | syntax | ) | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 270 | 258 | 258 | syntax |  | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 271 | 258 | 258 | syntax | ( | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 272 | 258 | 258 | syntax |  | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 273 | 258 | 258 | variable | param_1 | yes | 141 | 141, 143, 293, 294, 295 | 409 |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 274 | 258 | 258 | syntax |  | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 275 | 258 | 258 | op | + | yes | 141 | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 276 | 258 | 258 | syntax |  | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 277 | 258 | 258 | variable | 0xb0 | yes | 141 | 141, 143, 293, 294, 295 | 379 |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 278 | 258 | 258 | syntax |  | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 279 | 258 | 258 | syntax | ) | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 280 | 258 | 258 | syntax |  | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 281 | 258 | 258 | op | = | yes | 143 | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 282 | 258 | 258 | syntax |  | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 283 | 258 | 258 | variable | DAT_142bec250 | yes | 295 | 141, 143, 293, 294, 295 | 778 |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 284 | 258 | 258 | syntax |  | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 285 | 258 | 258 | syntax | [ | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 286 | 258 | 258 | syntax |  | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 287 | 258 | 258 | variable | uVar2 | yes | 293 | 141, 143, 293, 294, 295 | 525 |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 288 | 258 | 258 | syntax |  | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 289 | 258 | 258 | op | * | yes | 293 | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 290 | 258 | 258 | syntax |  | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 291 | 258 | 258 | variable | 3 | yes | 293 | 141, 143, 293, 294, 295 | 840 |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 292 | 258 | 258 | syntax |  | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 293 | 258 | 258 | op | + | yes | 294 | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 294 | 258 | 258 | syntax |  | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 295 | 258 | 258 | variable | 2 | yes | 294 | 141, 143, 293, 294, 295 | 839 |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 296 | 258 | 258 | syntax |  | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 297 | 258 | 258 | syntax | ] | yes | _none_ | 141, 143, 293, 294, 295 | _none_ |  | `0x0000000141500c93`, `0x0000000141500c9a` |
| 298 | 227 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 299 | 227 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 300 | 227 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 301 | 227 | 301 | statement |  | no | 148 | 148, 296, 297 | _none_ |  | `0x0000000141500ca8` |
| 302 | 301 | 301 | variable | DAT_142bec250 | yes | 297 | 148, 296, 297 | 778 |  | `0x0000000141500ca8` |
| 303 | 301 | 301 | syntax |  | yes | _none_ | 148, 296, 297 | _none_ |  | `0x0000000141500ca8` |
| 304 | 301 | 301 | syntax | [ | yes | _none_ | 148, 296, 297 | _none_ |  | `0x0000000141500ca8` |
| 305 | 301 | 301 | syntax |  | yes | _none_ | 148, 296, 297 | _none_ |  | `0x0000000141500ca8` |
| 306 | 301 | 301 | variable | uVar2 | yes | 296 | 148, 296, 297 | 525 |  | `0x0000000141500ca8` |
| 307 | 301 | 301 | syntax |  | yes | _none_ | 148, 296, 297 | _none_ |  | `0x0000000141500ca8` |
| 308 | 301 | 301 | op | * | yes | 296 | 148, 296, 297 | _none_ |  | `0x0000000141500ca8` |
| 309 | 301 | 301 | syntax |  | yes | _none_ | 148, 296, 297 | _none_ |  | `0x0000000141500ca8` |
| 310 | 301 | 301 | variable | 3 | yes | 296 | 148, 296, 297 | 845 |  | `0x0000000141500ca8` |
| 311 | 301 | 301 | syntax |  | yes | _none_ | 148, 296, 297 | _none_ |  | `0x0000000141500ca8` |
| 312 | 301 | 301 | syntax | ] | yes | _none_ | 148, 296, 297 | _none_ |  | `0x0000000141500ca8` |
| 313 | 301 | 301 | syntax |  | yes | _none_ | 148, 296, 297 | _none_ |  | `0x0000000141500ca8` |
| 314 | 301 | 301 | op | = | yes | 148 | 148, 296, 297 | _none_ |  | `0x0000000141500ca8` |
| 315 | 301 | 301 | syntax |  | yes | _none_ | 148, 296, 297 | _none_ |  | `0x0000000141500ca8` |
| 316 | 301 | 301 | variable | param_1 | yes | 148 | 148, 296, 297 | 409 |  | `0x0000000141500ca8` |
| 317 | 227 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 318 | 227 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 319 | 227 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 320 | 227 | 320 | statement |  | no | 151 | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 321 | 320 | 320 | op | return | yes | 151 | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 322 | 320 | 320 | syntax |  | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 323 | 320 | 320 | op | CONCAT71 | yes | 168 | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 324 | 320 | 320 | syntax |  | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 325 | 320 | 320 | syntax | ( | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 326 | 320 | 320 | syntax |  | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 327 | 320 | 320 | syntax | ( | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 328 | 320 | 320 | syntax |  | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 329 | 320 | 320 | type | unkint7 | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 330 | 320 | 320 | syntax |  | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 331 | 320 | 320 | syntax |  | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 332 | 320 | 320 | syntax |  | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 333 | 320 | 320 | syntax | ) | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 334 | 320 | 320 | syntax |  | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 335 | 320 | 320 | syntax | ( | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 336 | 320 | 320 | syntax |  | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 337 | 320 | 320 | syntax | ( | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 338 | 320 | 320 | syntax |  | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 339 | 320 | 320 | type | uint8 | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 340 | 320 | 320 | syntax |  | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 341 | 320 | 320 | syntax |  | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 342 | 320 | 320 | syntax |  | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 343 | 320 | 320 | syntax | ) | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 344 | 320 | 320 | syntax |  | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 345 | 320 | 320 | variable | in_RAX | yes | 305 | 151, 168, 299, 305 | 453 |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 346 | 320 | 320 | syntax |  | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 347 | 320 | 320 | op | >> | yes | 299 | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 348 | 320 | 320 | syntax |  | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 349 | 320 | 320 | variable | 8 | yes | 299 | 151, 168, 299, 305 | 852 |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 350 | 320 | 320 | syntax |  | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 351 | 320 | 320 | syntax | ) | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 352 | 320 | 320 | syntax |  | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 353 | 320 | 320 | op | , | yes | 168 | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 354 | 320 | 320 | syntax |  | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 355 | 320 | 320 | variable | 1 | yes | 168 | 151, 168, 299, 305 | 828 |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 356 | 320 | 320 | syntax |  | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 357 | 320 | 320 | syntax | ) | yes | _none_ | 151, 168, 299, 305 | _none_ |  | `0x0000000141500c98`, `0x0000000141500cac` |
| 358 | 227 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 359 | 227 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 360 | 178 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 361 | 178 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 362 | 177 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 363 | 362 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 364 | 362 | 364 | statement |  | no | 79 | 79 | _none_ |  | `0x0000000141500c72` |
| 365 | 364 | 364 | variable | iVar1 | yes | 79 | 79 | 208 |  | `0x0000000141500c72` |
| 366 | 364 | 364 | syntax |  | yes | _none_ | 79 | _none_ |  | `0x0000000141500c72` |
| 367 | 364 | 364 | op | = | yes | 79 | 79 | _none_ |  | `0x0000000141500c72` |
| 368 | 364 | 364 | syntax |  | yes | _none_ | 79 | _none_ |  | `0x0000000141500c72` |
| 369 | 364 | 364 | variable | iVar1 | yes | 79 | 79 | 476 |  | `0x0000000141500c72` |
| 370 | 364 | 364 | syntax |  | yes | _none_ | 79 | _none_ |  | `0x0000000141500c72` |
| 371 | 364 | 364 | op | + | yes | 79 | 79 | _none_ |  | `0x0000000141500c72` |
| 372 | 364 | 364 | syntax |  | yes | _none_ | 79 | _none_ |  | `0x0000000141500c72` |
| 373 | 364 | 364 | variable | 1 | yes | 79 | 79 | 210 |  | `0x0000000141500c72` |
| 374 | 362 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 375 | 362 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 376 | 362 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 377 | 362 | 377 | statement |  | no | 203 | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 378 | 377 | 377 | variable | uVar2 | yes | 203 | 87, 195, 203 | 520 |  | `0x0000000141500c75` |
| 379 | 377 | 377 | syntax |  | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 380 | 377 | 377 | op | = | yes | 203 | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 381 | 377 | 377 | syntax |  | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 382 | 377 | 377 | syntax | ( | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 383 | 377 | 377 | syntax |  | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 384 | 377 | 377 | type | uint8 | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 385 | 377 | 377 | syntax |  | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 386 | 377 | 377 | syntax |  | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 387 | 377 | 377 | syntax |  | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 388 | 377 | 377 | syntax | ) | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 389 | 377 | 377 | syntax |  | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 390 | 377 | 377 | syntax | ( | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 391 | 377 | 377 | syntax |  | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 392 | 377 | 377 | syntax | ( | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 393 | 377 | 377 | syntax |  | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 394 | 377 | 377 | type | int4 | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 395 | 377 | 377 | syntax |  | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 396 | 377 | 377 | syntax |  | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 397 | 377 | 377 | syntax |  | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 398 | 377 | 377 | syntax | ) | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 399 | 377 | 377 | syntax |  | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 400 | 377 | 377 | variable | uVar2 | yes | 195 | 87, 195, 203 | 525 |  | `0x0000000141500c75` |
| 401 | 377 | 377 | syntax |  | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 402 | 377 | 377 | op | + | yes | 87 | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 403 | 377 | 377 | syntax |  | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 404 | 377 | 377 | variable | 1 | yes | 87 | 87, 195, 203 | 233 |  | `0x0000000141500c75` |
| 405 | 377 | 377 | syntax |  | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 406 | 377 | 377 | syntax | ) | yes | _none_ | 87, 195, 203 | _none_ |  | `0x0000000141500c75` |
| 407 | 362 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 408 | 362 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 409 | 362 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 410 | 362 | 410 | statement |  | no | 291 | 291 | _none_ |  | `0x0000000141500c78` |
| 411 | 410 | 410 | variable | in_RAX | yes | 291 | 291 | 259 |  | `0x0000000141500c78` |
| 412 | 410 | 410 | syntax |  | yes | _none_ | 291 | _none_ |  | `0x0000000141500c78` |
| 413 | 410 | 410 | op | = | yes | 291 | 291 | _none_ |  | `0x0000000141500c78` |
| 414 | 410 | 410 | syntax |  | yes | _none_ | 291 | _none_ |  | `0x0000000141500c78` |
| 415 | 410 | 410 | variable | in_RAX | yes | 291 | 291 | 453 |  | `0x0000000141500c78` |
| 416 | 410 | 410 | syntax |  | yes | _none_ | 291 | _none_ |  | `0x0000000141500c78` |
| 417 | 410 | 410 | op | + | yes | 291 | 291 | _none_ |  | `0x0000000141500c78` |
| 418 | 410 | 410 | syntax |  | yes | _none_ | 291 | _none_ |  | `0x0000000141500c78` |
| 419 | 410 | 410 | variable | 3 | yes | 291 | 291 | 834 |  | `0x0000000141500c78` |
| 420 | 362 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 421 | 362 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 422 | 172 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 423 | 172 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 424 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 425 | 172 | _none_ | op | while | yes | 115 | 115 | _none_ |  | `0x0000000141500c7f` |
| 426 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 427 | 172 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 428 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 429 | 172 | _none_ | variable | iVar1 | yes | 114 | 114 | 208 |  | `0x0000000141500c7f` |
| 430 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 431 | 172 | _none_ | op | < | yes | 114 | 114 | _none_ |  | `0x0000000141500c7f` |
| 432 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 433 | 172 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 434 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 435 | 172 | _none_ | type | int8 | yes | _none_ |  | _none_ |  | _none_ |
| 436 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 437 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 438 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 439 | 172 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 440 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 441 | 172 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 442 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 443 | 172 | _none_ | type | uint8 | yes | _none_ |  | _none_ |  | _none_ |
| 444 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 445 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 446 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 447 | 172 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 448 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 449 | 172 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 450 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 451 | 172 | _none_ | type | uint4 | yes | _none_ |  | _none_ |  | _none_ |
| 452 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 453 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 454 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 455 | 172 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 456 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 457 | 172 | _none_ | variable | DAT_142bec258 | yes | 162 | 162 | 777 |  | `0x0000000141500c59` |
| 458 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 459 | 172 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 460 | 172 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 461 | 172 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 462 | 93 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 463 | 93 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 464 | 57 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 465 | 57 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 466 | 56 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 467 | 466 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 468 | 466 | 468 | statement |  | no | 127 | 127, 166, 308 | _none_ |  | `0x0000000141500c81`, `0x0000000141500c83` |
| 469 | 468 | 468 | op | return | yes | 127 | 127, 166, 308 | _none_ |  | `0x0000000141500c81`, `0x0000000141500c83` |
| 470 | 468 | 468 | syntax |  | yes | _none_ | 127, 166, 308 | _none_ |  | `0x0000000141500c81`, `0x0000000141500c83` |
| 471 | 468 | 468 | syntax | ( | yes | _none_ | 127, 166, 308 | _none_ |  | `0x0000000141500c81`, `0x0000000141500c83` |
| 472 | 468 | 468 | syntax |  | yes | _none_ | 127, 166, 308 | _none_ |  | `0x0000000141500c81`, `0x0000000141500c83` |
| 473 | 468 | 468 | type | uint8 | yes | _none_ | 127, 166, 308 | _none_ |  | `0x0000000141500c81`, `0x0000000141500c83` |
| 474 | 468 | 468 | syntax |  | yes | _none_ | 127, 166, 308 | _none_ |  | `0x0000000141500c81`, `0x0000000141500c83` |
| 475 | 468 | 468 | syntax |  | yes | _none_ | 127, 166, 308 | _none_ |  | `0x0000000141500c81`, `0x0000000141500c83` |
| 476 | 468 | 468 | syntax |  | yes | _none_ | 127, 166, 308 | _none_ |  | `0x0000000141500c81`, `0x0000000141500c83` |
| 477 | 468 | 468 | syntax | ) | yes | _none_ | 127, 166, 308 | _none_ |  | `0x0000000141500c81`, `0x0000000141500c83` |
| 478 | 468 | 468 | syntax |  | yes | _none_ | 127, 166, 308 | _none_ |  | `0x0000000141500c81`, `0x0000000141500c83` |
| 479 | 468 | 468 | variable | in_RAX | yes | 308 | 127, 166, 308 | 449 |  | `0x0000000141500c81`, `0x0000000141500c83` |
| 480 | 468 | 468 | syntax |  | yes | _none_ | 127, 166, 308 | _none_ |  | `0x0000000141500c81`, `0x0000000141500c83` |
| 481 | 468 | 468 | op | & | yes | 166 | 127, 166, 308 | _none_ |  | `0x0000000141500c81`, `0x0000000141500c83` |
| 482 | 468 | 468 | syntax |  | yes | _none_ | 127, 166, 308 | _none_ |  | `0x0000000141500c81`, `0x0000000141500c83` |
| 483 | 468 | 468 | variable | 0xffffffffffffff00 | yes | 166 | 127, 166, 308 | 830 |  | `0x0000000141500c81`, `0x0000000141500c83` |
| 484 | 466 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 485 | 466 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 486 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 487 | 0 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 488 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 489 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |

#### Raw Clang markup

```xml

<function>
  <syntax></syntax>
  <break indent="0"/>
  <funcproto>
    <return_type varref="0x1b8">
      <type color="0x2" id="0xec6f6e679d3b6b77">ulonglong</type>
      <syntax></syntax>
      <syntax></syntax>
    </return_type>
    <syntax> </syntax>
    <syntax color="0x0">__cdecl</syntax>
    <syntax> </syntax>
    <funcname color="0x3">FUN_141500c44</funcname>
    <syntax></syntax>
    <syntax open="147">(</syntax>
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
      <type color="0x2" id="0xc00000fe2e3c3bdf">int</type>
      <syntax> </syntax>
      <variable color="0x6">param_2</variable>
    </vardecl>
    <syntax></syntax>
    <syntax close="147">)</syntax>
  </funcproto>
  <break indent="0"/>
  <syntax></syntax>
  <break indent="0"/>
  <syntax>{</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000002">
    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
    <syntax> </syntax>
    <op>*</op>
    <syntax></syntax>
    <variable color="0x4">in_RAX</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000003">
    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
    <syntax> </syntax>
    <variable color="0x4">iVar1</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000004">
    <type color="0x2" id="0xc0008520c2902193">uint8</type>
    <syntax> </syntax>
    <variable color="0x4">uVar2</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <block blockref="0">
    <block blockref="0">
      <syntax></syntax>
      <break indent="2"/>
      <op color="0x0" opref="0xe">if</op>
      <syntax> </syntax>
      <syntax open="162">(</syntax>
      <syntax></syntax>
      <op opref="0x1">*</op>
      <syntax></syntax>
      <syntax open="166">(</syntax>
      <syntax></syntax>
      <type color="0x2" id="0xc000fe2ec290219f">int4</type>
      <syntax> </syntax>
      <op>*</op>
      <syntax></syntax>
      <syntax></syntax>
      <syntax></syntax>
      <syntax close="166">)</syntax>
      <syntax></syntax>
      <syntax open="169">(</syntax>
      <syntax></syntax>
      <variable color="0x6" varref="0x199" opref="0x0">param_1</variable>
      <syntax> </syntax>
      <op opref="0x0">+</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0x2" opref="0x0">0x58</variable>
      <syntax></syntax>
      <syntax close="169">)</syntax>
      <syntax> </syntax>
      <op opref="0x7">==</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0x313" opref="0x7">0</variable>
      <syntax></syntax>
      <syntax close="162">)</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="1">
        <break indent="4"/>
        <statement opref="0x12f">
          <variable color="0x4" varref="0x1c0" opref="0x12f">in_RAX</variable>
          <syntax> </syntax>
          <op opref="0x12f">=</op>
          <syntax> </syntax>
          <syntax open="175">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xc000fe2ec2902193">int8</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="175">)</syntax>
          <syntax></syntax>
          <syntax open="179">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xc0008520c2902193">uint8</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="179">)</syntax>
          <syntax></syntax>
          <variable color="0x7" varref="0x309" opref="0xaa">DAT_142bec258</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0xc9">
          <variable color="0x4" varref="0x204" opref="0xc9">uVar2</variable>
          <syntax> </syntax>
          <op opref="0xc9">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x31a" opref="0xc9">0</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0xb4">
          <variable color="0x4" varref="0x1d7" opref="0xb4">iVar1</variable>
          <syntax> </syntax>
          <op opref="0xb4">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x31f" opref="0xb4">0</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <op color="0x0" opref="0x32">if</op>
        <syntax> </syntax>
        <syntax open="185">(</syntax>
        <syntax></syntax>
        <syntax open="188">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc0008520c290219f">uint4</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="188">)</syntax>
        <syntax></syntax>
        <variable color="0x7" varref="0x309" opref="0xa2">DAT_142bec258</variable>
        <syntax> </syntax>
        <op opref="0x2b">!=</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x70" opref="0x2b">0</variable>
        <syntax></syntax>
        <syntax close="185">)</syntax>
        <syntax> </syntax>
        <syntax>{</syntax>
        <block blockref="2">
          <block blockref="2">
            <break indent="6"/>
            <statement opref="0x12d">
              <variable color="0x4" varref="0x357" opref="0x12d">in_RAX</variable>
              <syntax> </syntax>
              <op opref="0x12d">=</op>
              <syntax> </syntax>
              <variable color="0x7" varref="0x30a" opref="0x12d">DAT_142bec250</variable>
            </statement>
            <syntax></syntax>
            <syntax>;</syntax>
          </block>
          <block blockref="3">
            <break indent="6"/>
            <syntax color="0x0">do</syntax>
            <syntax> </syntax>
            <syntax>{</syntax>
            <block blockref="3">
              <block blockref="3">
                <block blockref="3"/>
                <break indent="8"/>
                <op color="0x0" opref="0x4d">if</op>
                <syntax> </syntax>
                <syntax open="200">(</syntax>
                <syntax></syntax>
                <syntax open="201">(</syntax>
                <syntax></syntax>
                <op opref="0x34">*</op>
                <syntax></syntax>
                <variable color="0x4" varref="0x1c5" opref="0x34">in_RAX</variable>
                <syntax> </syntax>
                <op opref="0x3a">==</op>
                <syntax> </syntax>
                <variable color="0x5" varref="0x329" opref="0x3a">0</variable>
                <syntax></syntax>
                <syntax close="201">)</syntax>
                <syntax> </syntax>
                <op>&amp;&amp;</op>
                <syntax> </syntax>
                <syntax open="204">(</syntax>
                <syntax></syntax>
                <statement opref="0x4d">
                  <syntax open="209">(</syntax>
                  <syntax></syntax>
                  <type color="0x2" id="0xc000fe2ec290219f">int4</type>
                  <syntax></syntax>
                  <syntax></syntax>
                  <syntax></syntax>
                  <syntax close="209">)</syntax>
                  <syntax></syntax>
                  <variable color="0x4" varref="0x1c5" opref="0x122">in_RAX</variable>
                  <syntax></syntax>
                  <syntax open="212">[</syntax>
                  <syntax></syntax>
                  <variable color="0x5" varref="0x33f" opref="0x122">1</variable>
                  <syntax></syntax>
                  <syntax close="212">]</syntax>
                  <syntax> </syntax>
                  <op opref="0x48">==</op>
                  <syntax> </syntax>
                  <variable color="0x6" varref="0x19a" opref="0x48">param_2</variable>
                </statement>
                <syntax></syntax>
                <syntax close="204">)</syntax>
                <syntax></syntax>
                <syntax close="200">)</syntax>
                <syntax> </syntax>
                <syntax>{</syntax>
                <block blockref="5">
                  <break indent="10"/>
                  <statement opref="0x82">
                    <op opref="0x82">*</op>
                    <syntax></syntax>
                    <syntax open="219">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xc00000fe2e3c3bdf">int</type>
                    <syntax> </syntax>
                    <op>*</op>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="219">)</syntax>
                    <syntax></syntax>
                    <syntax open="222">(</syntax>
                    <syntax></syntax>
                    <variable color="0x6" varref="0x199" opref="0x80">param_1</variable>
                    <syntax> </syntax>
                    <op opref="0x80">+</op>
                    <syntax> </syntax>
                    <variable color="0x5" varref="0x159" opref="0x80">0x58</variable>
                    <syntax></syntax>
                    <syntax close="222">)</syntax>
                    <syntax> </syntax>
                    <op opref="0x82">=</op>
                    <syntax> </syntax>
                    <variable color="0x6" varref="0x19a" opref="0x82">param_2</variable>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                  <break indent="10"/>
                  <statement opref="0x8f">
                    <op opref="0x8f">*</op>
                    <syntax></syntax>
                    <syntax open="227">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
                    <syntax> </syntax>
                    <op>*</op>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="227">)</syntax>
                    <syntax></syntax>
                    <syntax open="230">(</syntax>
                    <syntax></syntax>
                    <variable color="0x6" varref="0x199" opref="0x8d">param_1</variable>
                    <syntax> </syntax>
                    <op opref="0x8d">+</op>
                    <syntax> </syntax>
                    <variable color="0x5" varref="0x17b" opref="0x8d">0xb0</variable>
                    <syntax></syntax>
                    <syntax close="230">)</syntax>
                    <syntax> </syntax>
                    <op opref="0x8f">=</op>
                    <syntax> </syntax>
                    <variable color="0x7" varref="0x30a" opref="0x127">DAT_142bec250</variable>
                    <syntax></syntax>
                    <syntax open="232">[</syntax>
                    <syntax></syntax>
                    <variable color="0x4" varref="0x20d" opref="0x125">uVar2</variable>
                    <syntax> </syntax>
                    <op opref="0x125">*</op>
                    <syntax> </syntax>
                    <variable color="0x5" varref="0x348" opref="0x125">3</variable>
                    <syntax> </syntax>
                    <op opref="0x126">+</op>
                    <syntax> </syntax>
                    <variable color="0x5" varref="0x347" opref="0x126">2</variable>
                    <syntax></syntax>
                    <syntax close="232">]</syntax>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                  <break indent="10"/>
                  <statement opref="0x94">
                    <variable color="0x7" varref="0x30a" opref="0x129">DAT_142bec250</variable>
                    <syntax></syntax>
                    <syntax open="238">[</syntax>
                    <syntax></syntax>
                    <variable color="0x4" varref="0x20d" opref="0x128">uVar2</variable>
                    <syntax> </syntax>
                    <op opref="0x128">*</op>
                    <syntax> </syntax>
                    <variable color="0x5" varref="0x34d" opref="0x128">3</variable>
                    <syntax></syntax>
                    <syntax close="238">]</syntax>
                    <syntax> </syntax>
                    <op opref="0x94">=</op>
                    <syntax> </syntax>
                    <variable color="0x6" varref="0x199" opref="0x94">param_1</variable>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                  <break indent="10"/>
                  <statement opref="0x97">
                    <op color="0x0" opref="0x97">return</op>
                    <syntax> </syntax>
                    <op opref="0xa8">CONCAT71</op>
                    <syntax></syntax>
                    <syntax open="242">(</syntax>
                    <syntax></syntax>
                    <syntax open="245">(</syntax>
                    <syntax></syntax>
                    <type color="0x2">unkint7</type>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="245">)</syntax>
                    <syntax></syntax>
                    <syntax open="247">(</syntax>
                    <syntax></syntax>
                    <syntax open="249">(</syntax>
                    <syntax></syntax>
                    <type color="0x2" id="0xc0008520c2902193">uint8</type>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax></syntax>
                    <syntax close="249">)</syntax>
                    <syntax></syntax>
                    <variable color="0x4" varref="0x1c5" opref="0x131">in_RAX</variable>
                    <syntax> </syntax>
                    <op opref="0x12b">&gt;&gt;</op>
                    <syntax> </syntax>
                    <variable color="0x5" varref="0x354" opref="0x12b">8</variable>
                    <syntax></syntax>
                    <syntax close="247">)</syntax>
                    <syntax></syntax>
                    <op opref="0xa8">,</op>
                    <syntax></syntax>
                    <variable color="0x5" varref="0x33c" opref="0xa8">1</variable>
                    <syntax></syntax>
                    <syntax close="242">)</syntax>
                  </statement>
                  <syntax></syntax>
                  <syntax>;</syntax>
                </block>
                <break indent="8"/>
                <syntax>}</syntax>
              </block>
              <block blockref="6">
                <break indent="8"/>
                <statement opref="0x4f">
                  <variable color="0x4" varref="0xd0" opref="0x4f">iVar1</variable>
                  <syntax> </syntax>
                  <op opref="0x4f">=</op>
                  <syntax> </syntax>
                  <variable color="0x4" varref="0x1dc" opref="0x4f">iVar1</variable>
                  <syntax> </syntax>
                  <op opref="0x4f">+</op>
                  <syntax> </syntax>
                  <variable color="0x5" varref="0xd2" opref="0x4f">1</variable>
                </statement>
                <syntax></syntax>
                <syntax>;</syntax>
                <break indent="8"/>
                <statement opref="0xcb">
                  <variable color="0x4" varref="0x208" opref="0xcb">uVar2</variable>
                  <syntax> </syntax>
                  <op opref="0xcb">=</op>
                  <syntax> </syntax>
                  <syntax open="258">(</syntax>
                  <syntax></syntax>
                  <type color="0x2" id="0xc0008520c2902193">uint8</type>
                  <syntax></syntax>
                  <syntax></syntax>
                  <syntax></syntax>
                  <syntax close="258">)</syntax>
                  <syntax></syntax>
                  <syntax open="260">(</syntax>
                  <syntax></syntax>
                  <syntax open="262">(</syntax>
                  <syntax></syntax>
                  <type color="0x2" id="0xc000fe2ec290219f">int4</type>
                  <syntax></syntax>
                  <syntax></syntax>
                  <syntax></syntax>
                  <syntax close="262">)</syntax>
                  <syntax></syntax>
                  <variable color="0x4" varref="0x20d" opref="0xc3">uVar2</variable>
                  <syntax> </syntax>
                  <op opref="0x57">+</op>
                  <syntax> </syntax>
                  <variable color="0x5" varref="0xe9" opref="0x57">1</variable>
                  <syntax></syntax>
                  <syntax close="260">)</syntax>
                </statement>
                <syntax></syntax>
                <syntax>;</syntax>
                <break indent="8"/>
                <statement opref="0x123">
                  <variable color="0x4" varref="0x103" opref="0x123">in_RAX</variable>
                  <syntax> </syntax>
                  <op opref="0x123">=</op>
                  <syntax> </syntax>
                  <variable color="0x4" varref="0x1c5" opref="0x123">in_RAX</variable>
                  <syntax> </syntax>
                  <op opref="0x123">+</op>
                  <syntax> </syntax>
                  <variable color="0x5" varref="0x342" opref="0x123">3</variable>
                </statement>
                <syntax></syntax>
                <syntax>;</syntax>
              </block>
            </block>
            <break indent="6"/>
            <syntax>}</syntax>
            <syntax> </syntax>
            <op color="0x0" opref="0x73">while</op>
            <syntax> </syntax>
            <syntax open="267">(</syntax>
            <syntax></syntax>
            <variable color="0x4" varref="0xd0" opref="0x72">iVar1</variable>
            <syntax> </syntax>
            <op opref="0x72">&lt;</op>
            <syntax> </syntax>
            <syntax open="270">(</syntax>
            <syntax></syntax>
            <type color="0x2" id="0xc000fe2ec2902193">int8</type>
            <syntax></syntax>
            <syntax></syntax>
            <syntax></syntax>
            <syntax close="270">)</syntax>
            <syntax></syntax>
            <syntax open="273">(</syntax>
            <syntax></syntax>
            <type color="0x2" id="0xc0008520c2902193">uint8</type>
            <syntax></syntax>
            <syntax></syntax>
            <syntax></syntax>
            <syntax close="273">)</syntax>
            <syntax></syntax>
            <syntax open="276">(</syntax>
            <syntax></syntax>
            <type color="0x2" id="0xc0008520c290219f">uint4</type>
            <syntax></syntax>
            <syntax></syntax>
            <syntax></syntax>
            <syntax close="276">)</syntax>
            <syntax></syntax>
            <variable color="0x7" varref="0x309" opref="0xa2">DAT_142bec258</variable>
            <syntax></syntax>
            <syntax close="267">)</syntax>
            <syntax></syntax>
            <syntax>;</syntax>
          </block>
        </block>
        <break indent="4"/>
        <syntax>}</syntax>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
    </block>
    <block blockref="7">
      <break indent="2"/>
      <statement opref="0x7f">
        <op color="0x0" opref="0x7f">return</op>
        <syntax> </syntax>
        <syntax open="282">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc0008520c2902193">uint8</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="282">)</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x1c1" opref="0x134">in_RAX</variable>
        <syntax> </syntax>
        <op opref="0xa6">&amp;</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x33e" opref="0xa6">0xffffffffffffff00</variable>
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

