# Real-Binary Decompiler Function Report

> Complete machine-code fixtures passed through the compiled x86-64 SLEIGH language and native decompiler. This report preserves the decoder input, low P-Code, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `Example6MetricSpentOnBankInterestEndToEnd`
- **Input format:** bounded function bytes; mapped SLEIGH read-ahead padding is excluded
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; input bytes, decoded addresses, and low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## Example6MetricSpentOnBankInterestEndToEnd

> Example 6: the MetricSpentOnBankInterest constructor/destructor path. The report also records the current stack-variable typing, which remains less complete than the original TEST/dec_code_examples/6.md fixture.

### Overview

| Fact | Value |
| --- | --- |
| Function | `Example6MetricSpentOnBankInterestEndToEnd` |
| Entry | `0x0000000140a6d118` |
| Function interval (end exclusive) | `[0x0000000140a6d118, 0x0000000140a6d1e3)` |
| Input size | 203 bytes |
| Decoded instructions | 42 |
| SLEIGH P-Code operations | 145 |
| Native SSA operations / Varnodes | 58 / 114 |
| CFG blocks | 3 |
| Decoder context | addrsize=2, opsize=1, rexprefix=0, longMode=1 |
| C output size | 1020 characters |

### INPUT

#### Decoder and bounded function image

- **Processor language:** `x86-64.sla`
- **SLEIGH context:** addrsize=2, opsize=1, rexprefix=0, longMode=1
- **Code entry:** `0x0000000140a6d118`
- **Mapped input bytes:** 203 (the function's bounded range)

### Exact function bytes

The bytes below are the bounded function image supplied to the decoder; read-ahead padding is excluded.

0x0000000140a6d118  85 c9 0f 88 c2 00 00 00 48 89 5c 24 10 48 89 74
0x0000000140a6d128  24 18 57 48 81 ec 00 01 00 00 48 63 d9 48 8d 4c
0x0000000140a6d138  24 60 41 8a f0 40 8a fa e8 17 a3 8b 00 48 8d 4c
0x0000000140a6d148  24 78 e8 9d 0b 6f ff 48 8d 8c 24 b0 00 00 00 e8
0x0000000140a6d158  2c 0c 6f ff 83 a4 24 10 01 00 00 00 c6 44 24 50
0x0000000140a6d168  00 c6 44 24 48 00 83 4c 24 40 ff c7 44 24 38 5b
0x0000000140a6d178  12 ba 0b 48 8d 05 36 3f e8 00 48 8b cb 45 33 c9
0x0000000140a6d188  48 89 44 24 60 48 8d 84 24 10 01 00 00 44 8a c6
0x0000000140a6d198  48 89 44 24 30 48 8d 44 24 60 40 8a d7 48 89 44
0x0000000140a6d1a8  24 28 48 89 9c 24 e0 00 00 00 40 88 bc 24 f0 00
0x0000000140a6d1b8  00 00 c6 44 24 20 00 e8 74 f6 ff ff 48 8d 4c 24
0x0000000140a6d1c8  60 e8 ea be 8b 00 4c 8d 9c 24 00 01 00 00 49 8b
0x0000000140a6d1d8  5b 18 49 8b 73 20 49 8b e3 5f c3

### SLEIGH assembly listing

| Address | Length | Bytes | Instruction | Low P-Code ops | Flow |
| --- | ---: | --- | --- | ---: | --- |
| `0x0000000140a6d118` | 2 | `85 c9` | `TEST ECX,ECX` | 9 | sequential |
| `0x0000000140a6d11a` | 6 | `0f 88 c2 00 00 00` | `JS 0x140a6d1e2` | 1 | conditional branch → 0x0000000140a6d1e2 |
| `0x0000000140a6d120` | 5 | `48 89 5c 24 10` | `MOV qword ptr [RSP + 0x10],RBX` | 3 | sequential |
| `0x0000000140a6d125` | 5 | `48 89 74 24 18` | `MOV qword ptr [RSP + 0x18],RSI` | 3 | sequential |
| `0x0000000140a6d12a` | 1 | `57` | `PUSH RDI` | 3 | sequential |
| `0x0000000140a6d12b` | 7 | `48 81 ec 00 01 00 00` | `SUB RSP,0x100` | 9 | sequential |
| `0x0000000140a6d132` | 3 | `48 63 d9` | `MOVSXD RBX,ECX` | 1 | sequential |
| `0x0000000140a6d135` | 5 | `48 8d 4c 24 60` | `LEA RCX,[RSP + 0x60]` | 2 | sequential |
| `0x0000000140a6d13a` | 3 | `41 8a f0` | `MOV SIL,R8B` | 1 | sequential |
| `0x0000000140a6d13d` | 3 | `40 8a fa` | `MOV DIL,DL` | 1 | sequential |
| `0x0000000140a6d140` | 5 | `e8 17 a3 8b 00` | `CALL 0x14132745c` | 3 | call → 0x000000014132745c |
| `0x0000000140a6d145` | 5 | `48 8d 4c 24 78` | `LEA RCX,[RSP + 0x78]` | 2 | sequential |
| `0x0000000140a6d14a` | 5 | `e8 9d 0b 6f ff` | `CALL 0x14015dcec` | 3 | call → 0x000000014015dcec |
| `0x0000000140a6d14f` | 8 | `48 8d 8c 24 b0 00 00 00` | `LEA RCX,[RSP + 0xb0]` | 2 | sequential |
| `0x0000000140a6d157` | 5 | `e8 2c 0c 6f ff` | `CALL 0x14015dd88` | 3 | call → 0x000000014015dd88 |
| `0x0000000140a6d15c` | 8 | `83 a4 24 10 01 00 00 00` | `AND dword ptr [RSP + 0x110],0x0` | 15 | sequential |
| `0x0000000140a6d164` | 5 | `c6 44 24 50 00` | `MOV byte ptr [RSP + 0x50],0x0` | 3 | sequential |
| `0x0000000140a6d169` | 5 | `c6 44 24 48 00` | `MOV byte ptr [RSP + 0x48],0x0` | 3 | sequential |
| `0x0000000140a6d16e` | 5 | `83 4c 24 40 ff` | `OR dword ptr [RSP + 0x40],0xffffffff` | 15 | sequential |
| `0x0000000140a6d173` | 8 | `c7 44 24 38 5b 12 ba 0b` | `MOV dword ptr [RSP + 0x38],0xbba125b` | 3 | sequential |
| `0x0000000140a6d17b` | 7 | `48 8d 05 36 3f e8 00` | `LEA RAX,[0x1418f10b8]` | 1 | sequential |
| `0x0000000140a6d182` | 3 | `48 8b cb` | `MOV RCX,RBX` | 1 | sequential |
| `0x0000000140a6d185` | 3 | `45 33 c9` | `XOR R9D,R9D` | 10 | sequential |
| `0x0000000140a6d188` | 5 | `48 89 44 24 60` | `MOV qword ptr [RSP + 0x60],RAX` | 3 | sequential |
| `0x0000000140a6d18d` | 8 | `48 8d 84 24 10 01 00 00` | `LEA RAX,[RSP + 0x110]` | 2 | sequential |
| `0x0000000140a6d195` | 3 | `44 8a c6` | `MOV R8B,SIL` | 1 | sequential |
| `0x0000000140a6d198` | 5 | `48 89 44 24 30` | `MOV qword ptr [RSP + 0x30],RAX` | 3 | sequential |
| `0x0000000140a6d19d` | 5 | `48 8d 44 24 60` | `LEA RAX,[RSP + 0x60]` | 2 | sequential |
| `0x0000000140a6d1a2` | 3 | `40 8a d7` | `MOV DL,DIL` | 1 | sequential |
| `0x0000000140a6d1a5` | 5 | `48 89 44 24 28` | `MOV qword ptr [RSP + 0x28],RAX` | 3 | sequential |
| `0x0000000140a6d1aa` | 8 | `48 89 9c 24 e0 00 00 00` | `MOV qword ptr [RSP + 0xe0],RBX` | 3 | sequential |
| `0x0000000140a6d1b2` | 8 | `40 88 bc 24 f0 00 00 00` | `MOV byte ptr [RSP + 0xf0],DIL` | 3 | sequential |
| `0x0000000140a6d1ba` | 5 | `c6 44 24 20 00` | `MOV byte ptr [RSP + 0x20],0x0` | 3 | sequential |
| `0x0000000140a6d1bf` | 5 | `e8 74 f6 ff ff` | `CALL 0x140a6c838` | 3 | call → 0x0000000140a6c838 |
| `0x0000000140a6d1c4` | 5 | `48 8d 4c 24 60` | `LEA RCX,[RSP + 0x60]` | 2 | sequential |
| `0x0000000140a6d1c9` | 5 | `e8 ea be 8b 00` | `CALL 0x1413290b8` | 3 | call → 0x00000001413290b8 |
| `0x0000000140a6d1ce` | 8 | `4c 8d 9c 24 00 01 00 00` | `LEA R11,[RSP + 0x100]` | 2 | sequential |
| `0x0000000140a6d1d6` | 4 | `49 8b 5b 18` | `MOV RBX,qword ptr [R11 + 0x18]` | 3 | sequential |
| `0x0000000140a6d1da` | 4 | `49 8b 73 20` | `MOV RSI,qword ptr [R11 + 0x20]` | 3 | sequential |
| `0x0000000140a6d1de` | 3 | `49 8b e3` | `MOV RSP,R11` | 1 | sequential |
| `0x0000000140a6d1e1` | 1 | `5f` | `POP RDI` | 4 | sequential |
| `0x0000000140a6d1e2` | 1 | `c3` | `RET` | 3 | return; terminal |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | void |
| Calling convention | __fastcall |
| Full prototype | void __fastcall (int param_1 @ register:0x0000000000000008:4, undefined1 param_2 @ register:0x0000000000000010:1, undefined1 param_3 @ register:0x0000000000000080:1) |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| param_1 | int | `register:0x0000000000000008:4` |
| param_2 | undefined1 | `register:0x0000000000000010:1` |
| param_3 | undefined1 | `register:0x0000000000000080:1` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| local_res8 | undefined4[2] | `stack:0x0000000000000008:8` | 0 | no |
| local_a8 | MetricSpentOnBankInterest_vftable *[3] | `stack:0xffffffffffffff58:24` | 0 | no |
| local_90 | undefined1[56] | `stack:0xffffffffffffff70:56` | 0 | no |
| local_58 | undefined1[48] | `stack:0xffffffffffffffa8:48` | 0 | no |
| local_res18 | undefined8 | `stack:0x0000000000000018:8` | 0 | no |
| local_res10 | undefined8 | `stack:0x0000000000000010:8` | 0 | no |
| local_8 | undefined | `stack:0xfffffffffffffff8:1` | 0 | no |
| local_18 | undefined1 | `stack:0xffffffffffffffe8:1` | 0 | no |
| local_28 | undefined8 | `stack:0xffffffffffffffd8:8` | 0 | no |
| local_b8 | undefined1 | `stack:0xffffffffffffff48:1` | 0 | no |
| local_c0 | undefined1 | `stack:0xffffffffffffff40:1` | 0 | no |
| local_c8 | undefined4 | `stack:0xffffffffffffff38:4` | 0 | no |
| local_d0 | undefined4 | `stack:0xffffffffffffff30:4` | 0 | no |
| local_d8 | undefined8 | `stack:0xffffffffffffff28:8` | 0 | no |
| local_e0 | undefined8 | `stack:0xffffffffffffff20:8` | 0 | no |
| local_e8 | undefined1 | `stack:0xffffffffffffff18:1` | 0 | no |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| MetricSpentOnBankInterest_vftable * | 8 bytes | pointer | true | Element type: MetricSpentOnBankInterest_vftable |
| MetricSpentOnBankInterest_vftable *[3] | 24 bytes | array | true | Element type: MetricSpentOnBankInterest_vftable *<br/>Element count: 3 |
| int | 4 bytes | signed integer | true | _no additional definition_ |
| undefined | 1 bytes | unsigned integer | true | _no additional definition_ |
| undefined1 | 1 bytes | unsigned integer | true | _no additional definition_ |
| undefined1[48] | 48 bytes | array | true | Element type: undefined1<br/>Element count: 48 |
| undefined1[56] | 56 bytes | array | true | Element type: undefined1<br/>Element count: 56 |
| undefined4 | 4 bytes | unsigned integer | true | _no additional definition_ |
| undefined4[2] | 8 bytes | array | true | Element type: undefined4<br/>Element count: 2 |
| undefined8 | 8 bytes | unsigned integer | true | _no additional definition_ |
| void | 1 bytes | void | true | _no additional definition_ |
| MetricSpentOnBankInterest_vftable | _description unavailable_ | _unclassified_ |  | _Type provider returned no matching record._ |

## Low P-Code (SLEIGH output)

This is the complete low-level P-Code materialized from the supplied instruction bytes before native high-level analysis.

```text
0
Basic Block 0 0x000140a6d118-0x000140a6d11a
0x000140a6d118:0:	%0x00000200:1(0x000140a6d118:0) = #0x0:1
0x000140a6d118:1:	%0x0000020b:1(0x000140a6d118:1) = #0x0:1
0x000140a6d118:2:	u0x000d3300:4(0x000140a6d118:2) = RCX:4(free) & RCX:4(free)
0x000140a6d118:3:	%0x00000207:1(0x000140a6d118:3) = u0x000d3300:4(free) s< #0x0:4
0x000140a6d118:4:	%0x00000206:1(0x000140a6d118:4) = u0x000d3300:4(free) == #0x0:4
0x000140a6d118:5:	u0x00058300:4(0x000140a6d118:5) = u0x000d3300:4(free) & #0xff:4
0x000140a6d118:6:	u0x00058400:1(0x000140a6d118:6) = POPCOUNT(u0x00058300:4(free))
0x000140a6d118:7:	u0x00058500:1(0x000140a6d118:7) = u0x00058400:1(free) & #0x1:1
0x000140a6d118:8:	%0x00000202:1(0x000140a6d118:8) = u0x00058500:1(free) == #0x0:1
0x000140a6d11a:9:	goto Block_0:0x000140a6d1e2 if (%0x00000207:1(free) != 0) else Block_0:0x000140a6d120
Basic Block 0 0x000140a6d120-0x000140a6d1e1
0x000140a6d120:a:	u0x00009d00(0x000140a6d120:a) = #0x10 + RSP(free)
0x000140a6d120:b:	u0x0000d500(0x000140a6d120:b) = RBX(free)
0x000140a6d120:c:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x000140a6d125:d:	u0x00009d00(0x000140a6d125:d) = #0x18 + RSP(free)
0x000140a6d125:e:	u0x0000d500(0x000140a6d125:e) = %0x00000030(free)
0x000140a6d125:f:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x000140a6d12a:10:	u0x0004f900(0x000140a6d12a:10) = %0x00000038(free)
0x000140a6d12a:11:	RSP(0x000140a6d12a:11) = RSP(free) - #0x8
0x000140a6d12a:12:	*(ram,RSP(free)) = u0x0004f900(free)
0x000140a6d12b:13:	%0x00000200:1(0x000140a6d12b:13) = RSP(free) < #0x100
0x000140a6d12b:14:	%0x0000020b:1(0x000140a6d12b:14) = SBORROW8(RSP(free),#0x100)
0x000140a6d12b:15:	RSP(0x000140a6d12b:15) = RSP(free) - #0x100
0x000140a6d12b:16:	%0x00000207:1(0x000140a6d12b:16) = RSP(free) s< #0x0
0x000140a6d12b:17:	%0x00000206:1(0x000140a6d12b:17) = RSP(free) == #0x0
0x000140a6d12b:18:	u0x00058300(0x000140a6d12b:18) = RSP(free) & #0xff
0x000140a6d12b:19:	u0x00058400:1(0x000140a6d12b:19) = POPCOUNT(u0x00058300(free))
0x000140a6d12b:1a:	u0x00058500:1(0x000140a6d12b:1a) = u0x00058400:1(free) & #0x1:1
0x000140a6d12b:1b:	%0x00000202:1(0x000140a6d12b:1b) = u0x00058500:1(free) == #0x0:1
0x000140a6d132:1c:	RBX(0x000140a6d132:1c) = SEXT48(RCX:4(free))
0x000140a6d135:1d:	u0x00009d00(0x000140a6d135:1d) = #0x60 + RSP(free)
0x000140a6d135:1e:	RCX(0x000140a6d135:1e) = u0x00009d00(free)
0x000140a6d13a:1f:	%0x00000030:1(0x000140a6d13a:1f) = R8:1(free)
0x000140a6d13d:20:	%0x00000038:1(0x000140a6d13d:20) = RDX:1(free)
0x000140a6d140:21:	RSP(0x000140a6d140:21) = RSP(free) - #0x8
0x000140a6d140:22:	call fFUN_14132745c(free)
0x000140a6d145:23:	u0x00009d00(0x000140a6d145:23) = #0x78 + RSP(free)
0x000140a6d145:24:	RCX(0x000140a6d145:24) = u0x00009d00(free)
0x000140a6d14a:25:	RSP(0x000140a6d14a:25) = RSP(free) - #0x8
0x000140a6d14a:26:	call fFUN_14015dcec(free)
0x000140a6d14f:27:	u0x0000a600(0x000140a6d14f:27) = #0xb0 + RSP(free)
0x000140a6d14f:28:	RCX(0x000140a6d14f:28) = u0x0000a600(free)
0x000140a6d157:29:	RSP(0x000140a6d157:29) = RSP(free) - #0x8
0x000140a6d157:2a:	call fFUN_14015dd88(free)
0x000140a6d15c:2b:	u0x0000a600(0x000140a6d15c:2b) = #0x110 + RSP(free)
0x000140a6d15c:2c:	%0x00000200:1(0x000140a6d15c:2c) = #0x0:1
0x000140a6d15c:2d:	%0x0000020b:1(0x000140a6d15c:2d) = #0x0:1
0x000140a6d15c:2e:	u0x0000d400:4(0x000140a6d15c:2e) = *(ram,u0x0000a600(free))
0x000140a6d15c:2f:	u0x0000d400:4(0x000140a6d15c:2f) = u0x0000d400:4(free) & #0x0:4
0x000140a6d15c:30:	*(ram,u0x0000a600(free)) = u0x0000d400:4(free)
0x000140a6d15c:31:	u0x0000d400:4(0x000140a6d15c:31) = *(ram,u0x0000a600(free))
0x000140a6d15c:32:	%0x00000207:1(0x000140a6d15c:32) = u0x0000d400:4(free) s< #0x0:4
0x000140a6d15c:33:	u0x0000d400:4(0x000140a6d15c:33) = *(ram,u0x0000a600(free))
0x000140a6d15c:34:	%0x00000206:1(0x000140a6d15c:34) = u0x0000d400:4(free) == #0x0:4
0x000140a6d15c:35:	u0x0000d400:4(0x000140a6d15c:35) = *(ram,u0x0000a600(free))
0x000140a6d15c:36:	u0x00058300:4(0x000140a6d15c:36) = u0x0000d400:4(free) & #0xff:4
0x000140a6d15c:37:	u0x00058400:1(0x000140a6d15c:37) = POPCOUNT(u0x00058300:4(free))
0x000140a6d15c:38:	u0x00058500:1(0x000140a6d15c:38) = u0x00058400:1(free) & #0x1:1
0x000140a6d15c:39:	%0x00000202:1(0x000140a6d15c:39) = u0x00058500:1(free) == #0x0:1
0x000140a6d164:3a:	u0x00009d00(0x000140a6d164:3a) = #0x50 + RSP(free)
0x000140a6d164:3b:	u0x0000d200:1(0x000140a6d164:3b) = #0x0:1
0x000140a6d164:3c:	*(ram,u0x00009d00(free)) = u0x0000d200:1(free)
0x000140a6d169:3d:	u0x00009d00(0x000140a6d169:3d) = #0x48 + RSP(free)
0x000140a6d169:3e:	u0x0000d200:1(0x000140a6d169:3e) = #0x0:1
0x000140a6d169:3f:	*(ram,u0x00009d00(free)) = u0x0000d200:1(free)
0x000140a6d16e:40:	u0x00009d00(0x000140a6d16e:40) = #0x40 + RSP(free)
0x000140a6d16e:41:	%0x00000200:1(0x000140a6d16e:41) = #0x0:1
0x000140a6d16e:42:	%0x0000020b:1(0x000140a6d16e:42) = #0x0:1
0x000140a6d16e:43:	u0x0000d400:4(0x000140a6d16e:43) = *(ram,u0x00009d00(free))
0x000140a6d16e:44:	u0x0000d400:4(0x000140a6d16e:44) = u0x0000d400:4(free) | #0xffffffff:4
0x000140a6d16e:45:	*(ram,u0x00009d00(free)) = u0x0000d400:4(free)
0x000140a6d16e:46:	u0x0000d400:4(0x000140a6d16e:46) = *(ram,u0x00009d00(free))
0x000140a6d16e:47:	%0x00000207:1(0x000140a6d16e:47) = u0x0000d400:4(free) s< #0x0:4
0x000140a6d16e:48:	u0x0000d400:4(0x000140a6d16e:48) = *(ram,u0x00009d00(free))
0x000140a6d16e:49:	%0x00000206:1(0x000140a6d16e:49) = u0x0000d400:4(free) == #0x0:4
0x000140a6d16e:4a:	u0x0000d400:4(0x000140a6d16e:4a) = *(ram,u0x00009d00(free))
0x000140a6d16e:4b:	u0x00058300:4(0x000140a6d16e:4b) = u0x0000d400:4(free) & #0xff:4
0x000140a6d16e:4c:	u0x00058400:1(0x000140a6d16e:4c) = POPCOUNT(u0x00058300:4(free))
0x000140a6d16e:4d:	u0x00058500:1(0x000140a6d16e:4d) = u0x00058400:1(free) & #0x1:1
0x000140a6d16e:4e:	%0x00000202:1(0x000140a6d16e:4e) = u0x00058500:1(free) == #0x0:1
0x000140a6d173:4f:	u0x00009d00(0x000140a6d173:4f) = #0x38 + RSP(free)
0x000140a6d173:50:	u0x0000d400:4(0x000140a6d173:50) = #0xbba125b:4
0x000140a6d173:51:	*(ram,u0x00009d00(free)) = u0x0000d400:4(free)
0x000140a6d17b:52:	RAX(0x000140a6d17b:52) = #0x1418f10b8
0x000140a6d182:53:	RCX(0x000140a6d182:53) = RBX(free)
0x000140a6d185:54:	%0x00000200:1(0x000140a6d185:54) = #0x0:1
0x000140a6d185:55:	%0x0000020b:1(0x000140a6d185:55) = #0x0:1
0x000140a6d185:56:	R9:4(0x000140a6d185:56) = R9:4(free) ^ R9:4(free)
0x000140a6d185:57:	R9(0x000140a6d185:57) = ZEXT48(R9:4(free))
0x000140a6d185:58:	%0x00000207:1(0x000140a6d185:58) = R9:4(free) s< #0x0:4
0x000140a6d185:59:	%0x00000206:1(0x000140a6d185:59) = R9:4(free) == #0x0:4
0x000140a6d185:5a:	u0x00058300:4(0x000140a6d185:5a) = R9:4(free) & #0xff:4
0x000140a6d185:5b:	u0x00058400:1(0x000140a6d185:5b) = POPCOUNT(u0x00058300:4(free))
0x000140a6d185:5c:	u0x00058500:1(0x000140a6d185:5c) = u0x00058400:1(free) & #0x1:1
0x000140a6d185:5d:	%0x00000202:1(0x000140a6d185:5d) = u0x00058500:1(free) == #0x0:1
0x000140a6d188:5e:	u0x00009d00(0x000140a6d188:5e) = #0x60 + RSP(free)
0x000140a6d188:5f:	u0x0000d500(0x000140a6d188:5f) = RAX(free)
0x000140a6d188:60:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x000140a6d18d:61:	u0x0000a600(0x000140a6d18d:61) = #0x110 + RSP(free)
0x000140a6d18d:62:	RAX(0x000140a6d18d:62) = u0x0000a600(free)
0x000140a6d195:63:	R8:1(0x000140a6d195:63) = %0x00000030:1(free)
0x000140a6d198:64:	u0x00009d00(0x000140a6d198:64) = #0x30 + RSP(free)
0x000140a6d198:65:	u0x0000d500(0x000140a6d198:65) = RAX(free)
0x000140a6d198:66:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x000140a6d19d:67:	u0x00009d00(0x000140a6d19d:67) = #0x60 + RSP(free)
0x000140a6d19d:68:	RAX(0x000140a6d19d:68) = u0x00009d00(free)
0x000140a6d1a2:69:	RDX:1(0x000140a6d1a2:69) = %0x00000038:1(free)
0x000140a6d1a5:6a:	u0x00009d00(0x000140a6d1a5:6a) = #0x28 + RSP(free)
0x000140a6d1a5:6b:	u0x0000d500(0x000140a6d1a5:6b) = RAX(free)
0x000140a6d1a5:6c:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x000140a6d1aa:6d:	u0x0000a600(0x000140a6d1aa:6d) = #0xe0 + RSP(free)
0x000140a6d1aa:6e:	u0x0000d500(0x000140a6d1aa:6e) = RBX(free)
0x000140a6d1aa:6f:	*(ram,u0x0000a600(free)) = u0x0000d500(free)
0x000140a6d1b2:70:	u0x0000a600(0x000140a6d1b2:70) = #0xf0 + RSP(free)
0x000140a6d1b2:71:	u0x0000d200:1(0x000140a6d1b2:71) = %0x00000038:1(free)
0x000140a6d1b2:72:	*(ram,u0x0000a600(free)) = u0x0000d200:1(free)
0x000140a6d1ba:73:	u0x00009d00(0x000140a6d1ba:73) = #0x20 + RSP(free)
0x000140a6d1ba:74:	u0x0000d200:1(0x000140a6d1ba:74) = #0x0:1
0x000140a6d1ba:75:	*(ram,u0x00009d00(free)) = u0x0000d200:1(free)
0x000140a6d1bf:76:	RSP(0x000140a6d1bf:76) = RSP(free) - #0x8
0x000140a6d1bf:77:	call f~fwEvent(free)
0x000140a6d1c4:78:	u0x00009d00(0x000140a6d1c4:78) = #0x60 + RSP(free)
0x000140a6d1c4:79:	RCX(0x000140a6d1c4:79) = u0x00009d00(free)
0x000140a6d1c9:7a:	RSP(0x000140a6d1c9:7a) = RSP(free) - #0x8
0x000140a6d1c9:7b:	call fFUN_1413290b8(free)
0x000140a6d1ce:7c:	u0x0000a600(0x000140a6d1ce:7c) = #0x100 + RSP(free)
0x000140a6d1ce:7d:	%0x00000098(0x000140a6d1ce:7d) = u0x0000a600(free)
0x000140a6d1d6:7e:	u0x00008f00(0x000140a6d1d6:7e) = %0x00000098(free) + #0x18
0x000140a6d1d6:7f:	u0x00023e00(0x000140a6d1d6:7f) = *(ram,u0x00008f00(free))
0x000140a6d1d6:80:	RBX(0x000140a6d1d6:80) = u0x00023e00(free)
0x000140a6d1da:81:	u0x00008f00(0x000140a6d1da:81) = %0x00000098(free) + #0x20
0x000140a6d1da:82:	u0x00023e00(0x000140a6d1da:82) = *(ram,u0x00008f00(free))
0x000140a6d1da:83:	%0x00000030(0x000140a6d1da:83) = u0x00023e00(free)
0x000140a6d1de:84:	RSP(0x000140a6d1de:84) = %0x00000098(free)
0x000140a6d1e1:85:	u0x000a7200(0x000140a6d1e1:85) = #0x0
0x000140a6d1e1:86:	u0x000a7200(0x000140a6d1e1:86) = *(ram,RSP(free))
0x000140a6d1e1:87:	RSP(0x000140a6d1e1:87) = RSP(free) + #0x8
0x000140a6d1e1:88:	%0x00000038(0x000140a6d1e1:88) = u0x000a7200(free)
Basic Block 0 0x000140a6d1e2-0x000140a6d1e2
0x000140a6d1e2:89:	%0x00000288(0x000140a6d1e2:89) = *(ram,RSP(free))
0x000140a6d1e2:8a:	RSP(0x000140a6d1e2:8a) = RSP(free) + #0x8
0x000140a6d1e2:8b:	return(%0x00000288(free))
```

## Control-Flow Graph

### Control-flow graph

The diagram groups the SLEIGH instruction stream into basic blocks and uses decoded direct branch targets. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000140a6d118–0x0000000140a6d11f · 2 instructions&lt;br/&gt;JS 0x140a6d1e2"]
  bb_1["B1 · 0x0000000140a6d120–0x0000000140a6d1e1 · 39 instructions&lt;br/&gt;POP RDI"]
  bb_2["B2 · 0x0000000140a6d1e2–0x0000000140a6d1e2 · 1 instructions&lt;br/&gt;RET"]
  bb_0 -->|taken| bb_2
  bb_0 -->|fall-through| bb_1
  bb_1 -->|next| bb_2
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
  class bb_1 basic
  class bb_2 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000140a6d118–0x0000000140a6d11f` | 2 | `JS 0x140a6d1e2` | B2 (taken), B1 (fall-through) |
| B1 | `0x0000000140a6d120–0x0000000140a6d1e1` | 39 | `POP RDI` | B2 (next) |
| B2 | `0x0000000140a6d1e2–0x0000000140a6d1e2` | 1 | `RET` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  List block 0
    If block 0
      Basic Block 0 0x000140a6d118-0x000140a6d11a
      Basic Block 1 0x000140a6d120-0x000140a6d1e1
    Basic Block 2 0x000140a6d1e2-0x000140a6d1e2
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000140a6d118"]
  high_block_1["High block 1 · 0x0000000140a6d120"]
  high_block_2["High block 2 · 0x0000000140a6d1e2"]
  high_block_0 -->|"out 0 / in 0"| high_block_2
  high_block_0 -->|"out 1 / in 0"| high_block_1
  high_block_1 -->|"out 0 / in 1"| high_block_2
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `ram` | `0x0000000140a6d118` |
| 1 | `ram` | `0x0000000140a6d120` |
| 2 | `ram` | `0x0000000140a6d1e2` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 2 | 0 | 0 | _none_ |
| 0 | 1 | 1 | 0 | _none_ |
| 1 | 2 | 0 | 1 | _none_ |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_7["v7 · register:0x0000000000000207 · 1 bytes"]
  vn_24["v24 · ram:0x0000000140a6d1e2 · 1 bytes"]
  vn_76["v76 · register:0x0000000000000018 · 8 bytes · iVar1"]
  vn_78["v78 · unique:0x0000000000009d00 · 8 bytes"]
  vn_87["v87 · register:0x0000000000000020 · 8 bytes · pxVar2"]
  vn_91["v91 · fspec:native_object_1 · 8 bytes"]
  vn_92["v92 · unique:0x0000000000009d00 · 8 bytes"]
  vn_101["v101 · fspec:native_object_2 · 8 bytes"]
  vn_102["v102 · unique:0x000000000000a600 · 8 bytes"]
  vn_111["v111 · fspec:native_object_3 · 8 bytes"]
  vn_112["v112 · unique:0x000000000000a600 · 8 bytes"]
  vn_125["v125 · const:native_object_4 · 8 bytes"]
  vn_154["v154 · unique:0x0000000000009d00 · 8 bytes"]
  vn_159["v159 · const:native_object_4 · 8 bytes"]
  vn_162["v162 · unique:0x0000000000009d00 · 8 bytes"]
  vn_167["v167 · const:native_object_4 · 8 bytes"]
  vn_170["v170 · unique:0x0000000000009d00 · 8 bytes"]
  vn_183["v183 · const:native_object_4 · 8 bytes"]
  vn_212["v212 · unique:0x0000000000009d00 · 8 bytes"]
  vn_217["v217 · const:native_object_4 · 8 bytes"]
  vn_250["v250 · unique:0x0000000000009d00 · 8 bytes"]
  vn_255["v255 · const:native_object_4 · 8 bytes"]
  vn_258["v258 · unique:0x000000000000a600 · 8 bytes"]
  vn_265["v265 · unique:0x0000000000009d00 · 8 bytes"]
  vn_270["v270 · const:native_object_4 · 8 bytes"]
  vn_273["v273 · unique:0x0000000000009d00 · 8 bytes"]
  vn_280["v280 · unique:0x0000000000009d00 · 8 bytes"]
  vn_285["v285 · const:native_object_4 · 8 bytes"]
  vn_288["v288 · unique:0x000000000000a600 · 8 bytes"]
  vn_293["v293 · const:native_object_4 · 8 bytes"]
  vn_296["v296 · unique:0x000000000000a600 · 8 bytes"]
  vn_301["v301 · const:native_object_4 · 8 bytes"]
  vn_304["v304 · unique:0x0000000000009d00 · 8 bytes"]
  vn_309["v309 · const:native_object_4 · 8 bytes"]
  vn_316["v316 · fspec:native_object_5 · 8 bytes"]
  vn_317["v317 · unique:0x0000000000009d00 · 8 bytes"]
  vn_326["v326 · fspec:native_object_6 · 8 bytes"]
  vn_382["v382 · const:0x0000000000000000 · 8 bytes"]
  vn_383["v383 · register:0x0000000000000008 · 4 bytes · param_1"]
  vn_384["v384 · register:0x0000000000000010 · 1 bytes · param_2"]
  vn_385["v385 · register:0x0000000000000080 · 1 bytes · param_3"]
  vn_458["v458 · register:0x0000000000000018 · 8 bytes · iVar1"]
  vn_459["v459 · iop:native_object_7 · 8 bytes"]
  vn_461["v461 · register:0x0000000000000018 · 8 bytes · iVar1"]
  vn_462["v462 · iop:native_object_8 · 8 bytes"]
  vn_464["v464 · register:0x0000000000000018 · 8 bytes · iVar1"]
  vn_465["v465 · iop:native_object_9 · 8 bytes"]
  vn_476["v476 · register:0x0000000000000020 · 8 bytes · pxVar2"]
  vn_477["v477 · iop:native_object_7 · 8 bytes"]
  vn_479["v479 · register:0x0000000000000020 · 8 bytes · pxVar2"]
  vn_480["v480 · iop:native_object_8 · 8 bytes"]
  vn_482["v482 · register:0x0000000000000020 · 8 bytes · pxVar2"]
  vn_483["v483 · iop:native_object_9 · 8 bytes"]
  vn_485["v485 · register:0x0000000000000020 · 8 bytes · pxVar2"]
  vn_486["v486 · iop:native_object_10 · 8 bytes"]
  vn_797["v797 · register:0x0000000000000020 · 8 bytes · in_RSP"]
  vn_816["v816 · const:0x0000000000000080 · 8 bytes"]
  vn_821["v821 · const:0x00000000000000b8 · 8 bytes"]
  vn_826["v826 · const:0x0000000000000118 · 8 bytes"]
  vn_828["v828 · const:0x0000000000000000 · 4 bytes"]
  vn_829["v829 · const:0x0000000000000058 · 8 bytes"]
  vn_830["v830 · const:0x0000000000000000 · 1 bytes"]
  vn_831["v831 · const:0x0000000000000050 · 8 bytes"]
  vn_832["v832 · const:0x0000000000000000 · 1 bytes"]
  vn_833["v833 · const:0x0000000000000048 · 8 bytes"]
  vn_835["v835 · const:0x00000000ffffffff · 4 bytes"]
  vn_836["v836 · const:0x0000000000000040 · 8 bytes"]
  vn_837["v837 · const:0x000000000bba125b · 4 bytes"]
  vn_839["v839 · const:0x0000000000000068 · 8 bytes"]
  vn_840["v840 · const:0x00000001418f10b8 · 8 bytes"]
  vn_841["v841 · const:0x0000000000000118 · 8 bytes"]
  vn_842["v842 · const:0x0000000000000038 · 8 bytes"]
  vn_843["v843 · const:0x0000000000000068 · 8 bytes"]
  vn_844["v844 · const:0x0000000000000030 · 8 bytes"]
  vn_845["v845 · const:0x00000000000000e8 · 8 bytes"]
  vn_846["v846 · const:0x00000000000000f8 · 8 bytes"]
  vn_849["v849 · register:0x0000000000000038 · 1 bytes · param_2"]
  vn_850["v850 · iop:native_object_9 · 8 bytes"]
  vn_851["v851 · const:0x0000000000000028 · 8 bytes"]
  vn_852["v852 · const:0x0000000000000000 · 1 bytes"]
  vn_859["v859 · const:0x0000000000000068 · 8 bytes"]
  vn_873["v873 · register:0x0000000000000038 · 1 bytes · param_2"]
  vn_874["v874 · iop:native_object_8 · 8 bytes"]
  vn_877["v877 · register:0x0000000000000038 · 1 bytes · param_2"]
  vn_878["v878 · iop:native_object_7 · 8 bytes"]
  vn_1038["v1038 · const:0x00000000ffffffff · 4 bytes"]
  vn_1039["v1039 · const:0xffffffffffffff58 · 8 bytes"]
  vn_1041["v1041 · const:0xfffffffffffffef0 · 8 bytes"]
  vn_1043["v1043 · const:0x0000000000000001 · 8 bytes"]
  vn_1044["v1044 · const:0x0000000000000001 · 8 bytes"]
  vn_1045["v1045 · const:0x0000000000000001 · 8 bytes"]
  vn_1046["v1046 · const:0x0000000000000001 · 8 bytes"]
  vn_1047["v1047 · const:0x0000000000000001 · 8 bytes"]
  vn_1048["v1048 · const:0x0000000000000001 · 8 bytes"]
  vn_1049["v1049 · const:0x0000000000000001 · 8 bytes"]
  vn_1050["v1050 · const:0x0000000000000001 · 8 bytes"]
  vn_1051["v1051 · const:0x0000000000000001 · 8 bytes"]
  vn_1052["v1052 · const:0x0000000000000001 · 8 bytes"]
  vn_1053["v1053 · const:0x0000000000000001 · 8 bytes"]
  vn_1054["v1054 · const:0x0000000000000001 · 8 bytes"]
  vn_1055["v1055 · const:0x0000000000000001 · 8 bytes"]
  vn_1056["v1056 · const:0x0000000000000001 · 8 bytes"]
  vn_1057["v1057 · const:0x0000000000000001 · 8 bytes"]
  vn_1058["v1058 · const:0x0000000000000001 · 8 bytes"]
  vn_1059["v1059 · unique:0x0000000010000040 · 8 bytes"]
  vn_1060["v1060 · unique:0x0000000010000048 · 8 bytes"]
  vn_1061["v1061 · unique:0x0000000010000050 · 8 bytes"]
  vn_1062["v1062 · unique:0x0000000010000058 · 8 bytes"]
  vn_1063["v1063 · unique:0x0000000010000060 · 8 bytes"]
  vn_1064["v1064 · unique:0x0000000010000068 · 8 bytes"]
  vn_1065["v1065 · unique:0x0000000010000070 · 8 bytes"]
  vn_1066["v1066 · unique:0x0000000010000078 · 8 bytes"]
  vn_1067["v1067 · unique:0x0000000010000080 · 8 bytes"]
  vn_1068["v1068 · unique:0x0000000010000088 · 8 bytes"]
  op_3{"op 3 · &lt; · 0x0000000140a6d118"}
  vn_1038 -->|in 0| op_3
  vn_383 -->|in 1| op_3
  op_3 -->|out| vn_7
  op_9{"op 9 · goto · 0x0000000140a6d11a"}
  vn_24 -->|in 0| op_9
  vn_7 -->|in 1| op_9
  op_28{"op 28 · SEXT · 0x0000000140a6d132"}
  vn_383 -->|in 0| op_28
  op_28 -->|out| vn_76
  op_34{"op 34 · call · 0x0000000140a6d140"}
  vn_91 -->|in 0| op_34
  vn_78 -->|in 1| op_34
  op_35{"op 35 · + · 0x0000000140a6d145"}
  vn_476 -->|in 0| op_35
  vn_816 -->|in 1| op_35
  vn_1043 -->|in 2| op_35
  op_35 -->|out| vn_92
  op_38{"op 38 · call · 0x0000000140a6d14a"}
  vn_101 -->|in 0| op_38
  vn_1059 -->|in 1| op_38
  op_39{"op 39 · + · 0x0000000140a6d14f"}
  vn_479 -->|in 0| op_39
  vn_821 -->|in 1| op_39
  vn_1044 -->|in 2| op_39
  op_39 -->|out| vn_102
  op_42{"op 42 · call · 0x0000000140a6d157"}
  vn_111 -->|in 0| op_42
  vn_1060 -->|in 1| op_42
  op_43{"op 43 · + · 0x0000000140a6d15c"}
  vn_482 -->|in 0| op_43
  vn_826 -->|in 1| op_43
  vn_1045 -->|in 2| op_43
  op_43 -->|out| vn_112
  op_48{"op 48 · store · 0x0000000140a6d15c"}
  vn_125 -->|in 0| op_48
  vn_1061 -->|in 1| op_48
  vn_828 -->|in 2| op_48
  op_58{"op 58 · + · 0x0000000140a6d164"}
  vn_482 -->|in 0| op_58
  vn_829 -->|in 1| op_58
  vn_1046 -->|in 2| op_58
  op_58 -->|out| vn_154
  op_60{"op 60 · store · 0x0000000140a6d164"}
  vn_159 -->|in 0| op_60
  vn_154 -->|in 1| op_60
  vn_830 -->|in 2| op_60
  op_61{"op 61 · + · 0x0000000140a6d169"}
  vn_482 -->|in 0| op_61
  vn_831 -->|in 1| op_61
  vn_1047 -->|in 2| op_61
  op_61 -->|out| vn_162
  op_63{"op 63 · store · 0x0000000140a6d169"}
  vn_167 -->|in 0| op_63
  vn_162 -->|in 1| op_63
  vn_832 -->|in 2| op_63
  op_64{"op 64 · + · 0x0000000140a6d16e"}
  vn_482 -->|in 0| op_64
  vn_833 -->|in 1| op_64
  vn_1048 -->|in 2| op_64
  op_64 -->|out| vn_170
  op_69{"op 69 · store · 0x0000000140a6d16e"}
  vn_183 -->|in 0| op_69
  vn_1062 -->|in 1| op_69
  vn_835 -->|in 2| op_69
  op_79{"op 79 · + · 0x0000000140a6d173"}
  vn_482 -->|in 0| op_79
  vn_836 -->|in 1| op_79
  vn_1049 -->|in 2| op_79
  op_79 -->|out| vn_212
  op_81{"op 81 · store · 0x0000000140a6d173"}
  vn_217 -->|in 0| op_81
  vn_1063 -->|in 1| op_81
  vn_837 -->|in 2| op_81
  op_94{"op 94 · + · 0x0000000140a6d188"}
  vn_482 -->|in 0| op_94
  vn_839 -->|in 1| op_94
  vn_1050 -->|in 2| op_94
  op_94 -->|out| vn_250
  op_96{"op 96 · store · 0x0000000140a6d188"}
  vn_255 -->|in 0| op_96
  vn_1064 -->|in 1| op_96
  vn_840 -->|in 2| op_96
  op_97{"op 97 · + · 0x0000000140a6d18d"}
  vn_482 -->|in 0| op_97
  vn_841 -->|in 1| op_97
  vn_1051 -->|in 2| op_97
  op_97 -->|out| vn_258
  op_100{"op 100 · + · 0x0000000140a6d198"}
  vn_482 -->|in 0| op_100
  vn_842 -->|in 1| op_100
  vn_1052 -->|in 2| op_100
  op_100 -->|out| vn_265
  op_102{"op 102 · store · 0x0000000140a6d198"}
  vn_270 -->|in 0| op_102
  vn_1065 -->|in 1| op_102
  vn_258 -->|in 2| op_102
  op_103{"op 103 · + · 0x0000000140a6d19d"}
  vn_482 -->|in 0| op_103
  vn_843 -->|in 1| op_103
  vn_1053 -->|in 2| op_103
  op_103 -->|out| vn_273
  op_106{"op 106 · + · 0x0000000140a6d1a5"}
  vn_482 -->|in 0| op_106
  vn_844 -->|in 1| op_106
  vn_1054 -->|in 2| op_106
  op_106 -->|out| vn_280
  op_108{"op 108 · store · 0x0000000140a6d1a5"}
  vn_285 -->|in 0| op_108
  vn_1066 -->|in 1| op_108
  vn_273 -->|in 2| op_108
  op_109{"op 109 · + · 0x0000000140a6d1aa"}
  vn_482 -->|in 0| op_109
  vn_845 -->|in 1| op_109
  vn_1055 -->|in 2| op_109
  op_109 -->|out| vn_288
  op_111{"op 111 · store · 0x0000000140a6d1aa"}
  vn_293 -->|in 0| op_111
  vn_1067 -->|in 1| op_111
  vn_464 -->|in 2| op_111
  op_112{"op 112 · + · 0x0000000140a6d1b2"}
  vn_482 -->|in 0| op_112
  vn_846 -->|in 1| op_112
  vn_1056 -->|in 2| op_112
  op_112 -->|out| vn_296
  op_114{"op 114 · store · 0x0000000140a6d1b2"}
  vn_301 -->|in 0| op_114
  vn_296 -->|in 1| op_114
  vn_849 -->|in 2| op_114
  op_115{"op 115 · + · 0x0000000140a6d1ba"}
  vn_482 -->|in 0| op_115
  vn_851 -->|in 1| op_115
  vn_1057 -->|in 2| op_115
  op_115 -->|out| vn_304
  op_117{"op 117 · store · 0x0000000140a6d1ba"}
  vn_309 -->|in 0| op_117
  vn_304 -->|in 1| op_117
  vn_852 -->|in 2| op_117
  op_119{"op 119 · call · 0x0000000140a6d1bf"}
  vn_316 -->|in 0| op_119
  op_120{"op 120 · + · 0x0000000140a6d1c4"}
  vn_485 -->|in 0| op_120
  vn_859 -->|in 1| op_120
  vn_1058 -->|in 2| op_120
  op_120 -->|out| vn_317
  op_123{"op 123 · call · 0x0000000140a6d1c9"}
  vn_326 -->|in 0| op_123
  vn_1068 -->|in 1| op_123
  op_139{"op 139 · return · 0x0000000140a6d1e2"}
  vn_382 -->|in 0| op_139
  op_169{"op 169 · [] · 0x0000000140a6d140"}
  vn_76 -->|in 0| op_169
  vn_459 -->|in 1| op_169
  op_169 -->|out| vn_458
  op_170{"op 170 · [] · 0x0000000140a6d14a"}
  vn_458 -->|in 0| op_170
  vn_462 -->|in 1| op_170
  op_170 -->|out| vn_461
  op_171{"op 171 · [] · 0x0000000140a6d157"}
  vn_461 -->|in 0| op_171
  vn_465 -->|in 1| op_171
  op_171 -->|out| vn_464
  op_175{"op 175 · [] · 0x0000000140a6d140"}
  vn_87 -->|in 0| op_175
  vn_477 -->|in 1| op_175
  op_175 -->|out| vn_476
  op_176{"op 176 · [] · 0x0000000140a6d14a"}
  vn_476 -->|in 0| op_176
  vn_480 -->|in 1| op_176
  op_176 -->|out| vn_479
  op_177{"op 177 · [] · 0x0000000140a6d157"}
  vn_479 -->|in 0| op_177
  vn_483 -->|in 1| op_177
  op_177 -->|out| vn_482
  op_178{"op 178 · [] · 0x0000000140a6d1bf"}
  vn_482 -->|in 0| op_178
  vn_486 -->|in 1| op_178
  op_178 -->|out| vn_485
  op_292{"op 292 · [] · 0x0000000140a6d157"}
  vn_873 -->|in 0| op_292
  vn_850 -->|in 1| op_292
  op_292 -->|out| vn_849
  op_295{"op 295 · [] · 0x0000000140a6d14a"}
  vn_877 -->|in 0| op_295
  vn_874 -->|in 1| op_295
  op_295 -->|out| vn_873
  op_297{"op 297 · [] · 0x0000000140a6d140"}
  vn_384 -->|in 0| op_297
  vn_878 -->|in 1| op_297
  op_297 -->|out| vn_877
  op_349{"op 349 · -&gt; · 0x0000000140a6d135"}
  vn_797 -->|in 0| op_349
  vn_1039 -->|in 1| op_349
  op_349 -->|out| vn_78
  op_350{"op 350 · -&gt; · 0x0000000140a6d140"}
  vn_797 -->|in 0| op_350
  vn_1041 -->|in 1| op_350
  op_350 -->|out| vn_87
  op_351{"op 351 · (cast) · 0x0000000140a6d14a"}
  vn_92 -->|in 0| op_351
  op_351 -->|out| vn_1059
  op_352{"op 352 · (cast) · 0x0000000140a6d157"}
  vn_102 -->|in 0| op_352
  op_352 -->|out| vn_1060
  op_353{"op 353 · (cast) · 0x0000000140a6d15c"}
  vn_112 -->|in 0| op_353
  op_353 -->|out| vn_1061
  op_354{"op 354 · (cast) · 0x0000000140a6d16e"}
  vn_170 -->|in 0| op_354
  op_354 -->|out| vn_1062
  op_355{"op 355 · (cast) · 0x0000000140a6d173"}
  vn_212 -->|in 0| op_355
  op_355 -->|out| vn_1063
  op_356{"op 356 · (cast) · 0x0000000140a6d188"}
  vn_250 -->|in 0| op_356
  op_356 -->|out| vn_1064
  op_357{"op 357 · (cast) · 0x0000000140a6d198"}
  vn_265 -->|in 0| op_357
  op_357 -->|out| vn_1065
  op_358{"op 358 · (cast) · 0x0000000140a6d1a5"}
  vn_280 -->|in 0| op_358
  op_358 -->|out| vn_1066
  op_359{"op 359 · (cast) · 0x0000000140a6d1aa"}
  vn_288 -->|in 0| op_359
  op_359 -->|out| vn_1067
  op_360{"op 360 · (cast) · 0x0000000140a6d1c9"}
  vn_317 -->|in 0| op_360
  op_360 -->|out| vn_1068
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_7 varnode
  class vn_24 varnode
  class vn_76 varnode
  class vn_78 varnode
  class vn_87 varnode
  class vn_91 varnode
  class vn_92 varnode
  class vn_101 varnode
  class vn_102 varnode
  class vn_111 varnode
  class vn_112 varnode
  class vn_125 varnode
  class vn_154 varnode
  class vn_159 varnode
  class vn_162 varnode
  class vn_167 varnode
  class vn_170 varnode
  class vn_183 varnode
  class vn_212 varnode
  class vn_217 varnode
  class vn_250 varnode
  class vn_255 varnode
  class vn_258 varnode
  class vn_265 varnode
  class vn_270 varnode
  class vn_273 varnode
  class vn_280 varnode
  class vn_285 varnode
  class vn_288 varnode
  class vn_293 varnode
  class vn_296 varnode
  class vn_301 varnode
  class vn_304 varnode
  class vn_309 varnode
  class vn_316 varnode
  class vn_317 varnode
  class vn_326 varnode
  class vn_382 varnode
  class vn_383 varnode
  class vn_384 varnode
  class vn_385 varnode
  class vn_458 varnode
  class vn_459 varnode
  class vn_461 varnode
  class vn_462 varnode
  class vn_464 varnode
  class vn_465 varnode
  class vn_476 varnode
  class vn_477 varnode
  class vn_479 varnode
  class vn_480 varnode
  class vn_482 varnode
  class vn_483 varnode
  class vn_485 varnode
  class vn_486 varnode
  class vn_797 varnode
  class vn_816 varnode
  class vn_821 varnode
  class vn_826 varnode
  class vn_828 varnode
  class vn_829 varnode
  class vn_830 varnode
  class vn_831 varnode
  class vn_832 varnode
  class vn_833 varnode
  class vn_835 varnode
  class vn_836 varnode
  class vn_837 varnode
  class vn_839 varnode
  class vn_840 varnode
  class vn_841 varnode
  class vn_842 varnode
  class vn_843 varnode
  class vn_844 varnode
  class vn_845 varnode
  class vn_846 varnode
  class vn_849 varnode
  class vn_850 varnode
  class vn_851 varnode
  class vn_852 varnode
  class vn_859 varnode
  class vn_873 varnode
  class vn_874 varnode
  class vn_877 varnode
  class vn_878 varnode
  class vn_1038 varnode
  class vn_1039 varnode
  class vn_1041 varnode
  class vn_1043 varnode
  class vn_1044 varnode
  class vn_1045 varnode
  class vn_1046 varnode
  class vn_1047 varnode
  class vn_1048 varnode
  class vn_1049 varnode
  class vn_1050 varnode
  class vn_1051 varnode
  class vn_1052 varnode
  class vn_1053 varnode
  class vn_1054 varnode
  class vn_1055 varnode
  class vn_1056 varnode
  class vn_1057 varnode
  class vn_1058 varnode
  class vn_1059 varnode
  class vn_1060 varnode
  class vn_1061 varnode
  class vn_1062 varnode
  class vn_1063 varnode
  class vn_1064 varnode
  class vn_1065 varnode
  class vn_1066 varnode
  class vn_1067 varnode
  class vn_1068 varnode
  class op_3 operation
  class op_9 operation
  class op_28 operation
  class op_34 operation
  class op_35 operation
  class op_38 operation
  class op_39 operation
  class op_42 operation
  class op_43 operation
  class op_48 operation
  class op_58 operation
  class op_60 operation
  class op_61 operation
  class op_63 operation
  class op_64 operation
  class op_69 operation
  class op_79 operation
  class op_81 operation
  class op_94 operation
  class op_96 operation
  class op_97 operation
  class op_100 operation
  class op_102 operation
  class op_103 operation
  class op_106 operation
  class op_108 operation
  class op_109 operation
  class op_111 operation
  class op_112 operation
  class op_114 operation
  class op_115 operation
  class op_117 operation
  class op_119 operation
  class op_120 operation
  class op_123 operation
  class op_139 operation
  class op_169 operation
  class op_170 operation
  class op_171 operation
  class op_175 operation
  class op_176 operation
  class op_177 operation
  class op_178 operation
  class op_292 operation
  class op_295 operation
  class op_297 operation
  class op_349 operation
  class op_350 operation
  class op_351 operation
  class op_352 operation
  class op_353 operation
  class op_354 operation
  class op_355 operation
  class op_356 operation
  class op_357 operation
  class op_358 operation
  class op_359 operation
  class op_360 operation
```

- **Operations:** 58
- **Varnodes:** 114

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 3 | `0x0000000140a6d118` | `<` | 0 | v1038, v383 | v7 |
| 9 | `0x0000000140a6d11a` | `goto` | 0 | v24, v7 | _none_ |
| 28 | `0x0000000140a6d132` | `SEXT` | 1 | v383 | v76 |
| 34 | `0x0000000140a6d140` | `call` | 1 | v91, v78 | _none_ |
| 35 | `0x0000000140a6d145` | `+` | 1 | v476, v816, v1043 | v92 |
| 38 | `0x0000000140a6d14a` | `call` | 1 | v101, v1059 | _none_ |
| 39 | `0x0000000140a6d14f` | `+` | 1 | v479, v821, v1044 | v102 |
| 42 | `0x0000000140a6d157` | `call` | 1 | v111, v1060 | _none_ |
| 43 | `0x0000000140a6d15c` | `+` | 1 | v482, v826, v1045 | v112 |
| 48 | `0x0000000140a6d15c` | `store` | 1 | v125, v1061, v828 | _none_ |
| 58 | `0x0000000140a6d164` | `+` | 1 | v482, v829, v1046 | v154 |
| 60 | `0x0000000140a6d164` | `store` | 1 | v159, v154, v830 | _none_ |
| 61 | `0x0000000140a6d169` | `+` | 1 | v482, v831, v1047 | v162 |
| 63 | `0x0000000140a6d169` | `store` | 1 | v167, v162, v832 | _none_ |
| 64 | `0x0000000140a6d16e` | `+` | 1 | v482, v833, v1048 | v170 |
| 69 | `0x0000000140a6d16e` | `store` | 1 | v183, v1062, v835 | _none_ |
| 79 | `0x0000000140a6d173` | `+` | 1 | v482, v836, v1049 | v212 |
| 81 | `0x0000000140a6d173` | `store` | 1 | v217, v1063, v837 | _none_ |
| 94 | `0x0000000140a6d188` | `+` | 1 | v482, v839, v1050 | v250 |
| 96 | `0x0000000140a6d188` | `store` | 1 | v255, v1064, v840 | _none_ |
| 97 | `0x0000000140a6d18d` | `+` | 1 | v482, v841, v1051 | v258 |
| 100 | `0x0000000140a6d198` | `+` | 1 | v482, v842, v1052 | v265 |
| 102 | `0x0000000140a6d198` | `store` | 1 | v270, v1065, v258 | _none_ |
| 103 | `0x0000000140a6d19d` | `+` | 1 | v482, v843, v1053 | v273 |
| 106 | `0x0000000140a6d1a5` | `+` | 1 | v482, v844, v1054 | v280 |
| 108 | `0x0000000140a6d1a5` | `store` | 1 | v285, v1066, v273 | _none_ |
| 109 | `0x0000000140a6d1aa` | `+` | 1 | v482, v845, v1055 | v288 |
| 111 | `0x0000000140a6d1aa` | `store` | 1 | v293, v1067, v464 | _none_ |
| 112 | `0x0000000140a6d1b2` | `+` | 1 | v482, v846, v1056 | v296 |
| 114 | `0x0000000140a6d1b2` | `store` | 1 | v301, v296, v849 | _none_ |
| 115 | `0x0000000140a6d1ba` | `+` | 1 | v482, v851, v1057 | v304 |
| 117 | `0x0000000140a6d1ba` | `store` | 1 | v309, v304, v852 | _none_ |
| 119 | `0x0000000140a6d1bf` | `call` | 1 | v316 | _none_ |
| 120 | `0x0000000140a6d1c4` | `+` | 1 | v485, v859, v1058 | v317 |
| 123 | `0x0000000140a6d1c9` | `call` | 1 | v326, v1068 | _none_ |
| 139 | `0x0000000140a6d1e2` | `return` | 2 | v382 | _none_ |
| 169 | `0x0000000140a6d140` | `[]` | 1 | v76, v459 | v458 |
| 170 | `0x0000000140a6d14a` | `[]` | 1 | v458, v462 | v461 |
| 171 | `0x0000000140a6d157` | `[]` | 1 | v461, v465 | v464 |
| 175 | `0x0000000140a6d140` | `[]` | 1 | v87, v477 | v476 |
| 176 | `0x0000000140a6d14a` | `[]` | 1 | v476, v480 | v479 |
| 177 | `0x0000000140a6d157` | `[]` | 1 | v479, v483 | v482 |
| 178 | `0x0000000140a6d1bf` | `[]` | 1 | v482, v486 | v485 |
| 292 | `0x0000000140a6d157` | `[]` | 1 | v873, v850 | v849 |
| 295 | `0x0000000140a6d14a` | `[]` | 1 | v877, v874 | v873 |
| 297 | `0x0000000140a6d140` | `[]` | 1 | v384, v878 | v877 |
| 349 | `0x0000000140a6d135` | `->` | 1 | v797, v1039 | v78 |
| 350 | `0x0000000140a6d140` | `->` | 1 | v797, v1041 | v87 |
| 351 | `0x0000000140a6d14a` | `(cast)` | 1 | v92 | v1059 |
| 352 | `0x0000000140a6d157` | `(cast)` | 1 | v102 | v1060 |
| 353 | `0x0000000140a6d15c` | `(cast)` | 1 | v112 | v1061 |
| 354 | `0x0000000140a6d16e` | `(cast)` | 1 | v170 | v1062 |
| 355 | `0x0000000140a6d173` | `(cast)` | 1 | v212 | v1063 |
| 356 | `0x0000000140a6d188` | `(cast)` | 1 | v250 | v1064 |
| 357 | `0x0000000140a6d198` | `(cast)` | 1 | v265 | v1065 |
| 358 | `0x0000000140a6d1a5` | `(cast)` | 1 | v280 | v1066 |
| 359 | `0x0000000140a6d1aa` | `(cast)` | 1 | v288 | v1067 |
| 360 | `0x0000000140a6d1c9` | `(cast)` | 1 | v317 | v1068 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v7 | `register:0x0000000000000207` | 1 bytes | _temporary / unnamed_ | 3 |
| v24 | `ram:0x0000000140a6d1e2` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v76 | `register:0x0000000000000018` | 8 bytes | iVar1 | 28 |
| v78 | `unique:0x0000000000009d00` | 8 bytes | _temporary / unnamed_ | 349 |
| v87 | `register:0x0000000000000020` | 8 bytes | pxVar2 | 350 |
| v91 | `fspec:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v92 | `unique:0x0000000000009d00` | 8 bytes | _temporary / unnamed_ | 35 |
| v101 | `fspec:native_object_2` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v102 | `unique:0x000000000000a600` | 8 bytes | _temporary / unnamed_ | 39 |
| v111 | `fspec:native_object_3` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v112 | `unique:0x000000000000a600` | 8 bytes | _temporary / unnamed_ | 43 |
| v125 | `const:native_object_4` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v154 | `unique:0x0000000000009d00` | 8 bytes | _temporary / unnamed_ | 58 |
| v159 | `const:native_object_4` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v162 | `unique:0x0000000000009d00` | 8 bytes | _temporary / unnamed_ | 61 |
| v167 | `const:native_object_4` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v170 | `unique:0x0000000000009d00` | 8 bytes | _temporary / unnamed_ | 64 |
| v183 | `const:native_object_4` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v212 | `unique:0x0000000000009d00` | 8 bytes | _temporary / unnamed_ | 79 |
| v217 | `const:native_object_4` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v250 | `unique:0x0000000000009d00` | 8 bytes | _temporary / unnamed_ | 94 |
| v255 | `const:native_object_4` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v258 | `unique:0x000000000000a600` | 8 bytes | _temporary / unnamed_ | 97 |
| v265 | `unique:0x0000000000009d00` | 8 bytes | _temporary / unnamed_ | 100 |
| v270 | `const:native_object_4` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v273 | `unique:0x0000000000009d00` | 8 bytes | _temporary / unnamed_ | 103 |
| v280 | `unique:0x0000000000009d00` | 8 bytes | _temporary / unnamed_ | 106 |
| v285 | `const:native_object_4` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v288 | `unique:0x000000000000a600` | 8 bytes | _temporary / unnamed_ | 109 |
| v293 | `const:native_object_4` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v296 | `unique:0x000000000000a600` | 8 bytes | _temporary / unnamed_ | 112 |
| v301 | `const:native_object_4` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v304 | `unique:0x0000000000009d00` | 8 bytes | _temporary / unnamed_ | 115 |
| v309 | `const:native_object_4` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v316 | `fspec:native_object_5` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v317 | `unique:0x0000000000009d00` | 8 bytes | _temporary / unnamed_ | 120 |
| v326 | `fspec:native_object_6` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v382 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v383 | `register:0x0000000000000008` | 4 bytes | param_1 | _input / undefined_ |
| v384 | `register:0x0000000000000010` | 1 bytes | param_2 | _input / undefined_ |
| v385 | `register:0x0000000000000080` | 1 bytes | param_3 | _input / undefined_ |
| v458 | `register:0x0000000000000018` | 8 bytes | iVar1 | 169 |
| v459 | `iop:native_object_7` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v461 | `register:0x0000000000000018` | 8 bytes | iVar1 | 170 |
| v462 | `iop:native_object_8` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v464 | `register:0x0000000000000018` | 8 bytes | iVar1 | 171 |
| v465 | `iop:native_object_9` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v476 | `register:0x0000000000000020` | 8 bytes | pxVar2 | 175 |
| v477 | `iop:native_object_7` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v479 | `register:0x0000000000000020` | 8 bytes | pxVar2 | 176 |
| v480 | `iop:native_object_8` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v482 | `register:0x0000000000000020` | 8 bytes | pxVar2 | 177 |
| v483 | `iop:native_object_9` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v485 | `register:0x0000000000000020` | 8 bytes | pxVar2 | 178 |
| v486 | `iop:native_object_10` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v797 | `register:0x0000000000000020` | 8 bytes | in_RSP | _input / undefined_ |
| v816 | `const:0x0000000000000080` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v821 | `const:0x00000000000000b8` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v826 | `const:0x0000000000000118` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v828 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v829 | `const:0x0000000000000058` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v830 | `const:0x0000000000000000` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v831 | `const:0x0000000000000050` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v832 | `const:0x0000000000000000` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v833 | `const:0x0000000000000048` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v835 | `const:0x00000000ffffffff` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v836 | `const:0x0000000000000040` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v837 | `const:0x000000000bba125b` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v839 | `const:0x0000000000000068` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v840 | `const:0x00000001418f10b8` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v841 | `const:0x0000000000000118` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v842 | `const:0x0000000000000038` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v843 | `const:0x0000000000000068` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v844 | `const:0x0000000000000030` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v845 | `const:0x00000000000000e8` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v846 | `const:0x00000000000000f8` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v849 | `register:0x0000000000000038` | 1 bytes | param_2 | 292 |
| v850 | `iop:native_object_9` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v851 | `const:0x0000000000000028` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v852 | `const:0x0000000000000000` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v859 | `const:0x0000000000000068` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v873 | `register:0x0000000000000038` | 1 bytes | param_2 | 295 |
| v874 | `iop:native_object_8` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v877 | `register:0x0000000000000038` | 1 bytes | param_2 | 297 |
| v878 | `iop:native_object_7` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1038 | `const:0x00000000ffffffff` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1039 | `const:0xffffffffffffff58` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1041 | `const:0xfffffffffffffef0` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1043 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1044 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1045 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1046 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1047 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1048 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1049 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1050 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1051 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1052 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1053 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1054 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1055 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1056 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1057 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1058 | `const:0x0000000000000001` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v1059 | `unique:0x0000000010000040` | 8 bytes | _temporary / unnamed_ | 351 |
| v1060 | `unique:0x0000000010000048` | 8 bytes | _temporary / unnamed_ | 352 |
| v1061 | `unique:0x0000000010000050` | 8 bytes | _temporary / unnamed_ | 353 |
| v1062 | `unique:0x0000000010000058` | 8 bytes | _temporary / unnamed_ | 354 |
| v1063 | `unique:0x0000000010000060` | 8 bytes | _temporary / unnamed_ | 355 |
| v1064 | `unique:0x0000000010000068` | 8 bytes | _temporary / unnamed_ | 356 |
| v1065 | `unique:0x0000000010000070` | 8 bytes | _temporary / unnamed_ | 357 |
| v1066 | `unique:0x0000000010000078` | 8 bytes | _temporary / unnamed_ | 358 |
| v1067 | `unique:0x0000000010000080` | 8 bytes | _temporary / unnamed_ | 359 |
| v1068 | `unique:0x0000000010000088` | 8 bytes | _temporary / unnamed_ | 360 |

#### Native High P-Code listing

```text
MetricSpentOnBankInterest_vftable * = u0x00009d00(0x000140a6d135:15d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4e)
MetricSpentOnBankInterest_vftable * = u0x10000088(0x000140a6d1c9:168) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x42c)
bool = %0x00000207:1(0x000140a6d118:3) implied (consumed=0xff) (internal=<native-object-address>) (create=0x7)
code() = r0x000140a6d1e2:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x18)
int = RCX:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x17f)
int4 = #0xffffffff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x40e)
int8 * = u0x10000080(0x000140a6d1aa:167) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x42b)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x413)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x414)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x415)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x416)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x417)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x418)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x419)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x41a)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x41b)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x41c)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x41d)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x41e)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x41f)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x420)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x421)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x422)
int8 = #0x118 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x33a)
int8 = #0x118 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x349)
int8 = #0x28 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x353)
int8 = #0x30 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34c)
int8 = #0x38 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34a)
int8 = #0x40 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x344)
int8 = #0x48 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x341)
int8 = #0x50 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x33f)
int8 = #0x58 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x33d)
int8 = #0x68 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x347)
int8 = #0x68 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34b)
int8 = #0x68 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x35b)
int8 = #0x80 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x330)
int8 = #0xb8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x335)
int8 = #0xe8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34d)
int8 = #0xf8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34e)
int8 = #0xfffffffffffffef0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x411)
int8 = #0xffffffffffffff58 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x40f)
int8 = RBX(0x000140a6d132:1c) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4c)
int8 = RBX(0x000140a6d140:a9) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1ca)
int8 = RBX(0x000140a6d14a:aa) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1cd)
int8 = RBX(0x000140a6d157:ab) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d0)
undefined1 * = u0x10000040(0x000140a6d14a:15f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x423)
undefined1 * = u0x10000048(0x000140a6d157:160) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x424)
undefined1 = %0x00000038:1(0x000140a6d140:129) (consumed=0xff) (internal=<native-object-address>) (create=0x36d)
undefined1 = %0x00000038:1(0x000140a6d14a:127) (consumed=0xff) (internal=<native-object-address>) (create=0x369)
undefined1 = %0x00000038:1(0x000140a6d157:124) (consumed=0xff) (internal=<native-object-address>) (create=0x351)
undefined1 = R8:1(i) mapped tlock nlock (consumed=0x0) (internal=<native-object-address>) (create=0x181)
undefined1 = RDX:1(i) mapped tlock nlock (consumed=0xff) (internal=<native-object-address>) (create=0x180)
unkbyte0 * = RSP(i) mapped tlock base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x31d)
xunknown1 * * = u0x10000070(0x000140a6d198:165) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x429)
xunknown1 * * = u0x10000078(0x000140a6d1a5:166) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x42a)
xunknown1 * = RSP(0x000140a6d140:15e) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x57)
xunknown1 * = RSP(0x000140a6d140:af) mapped base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1dc)
xunknown1 * = RSP(0x000140a6d14a:b0) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1df)
xunknown1 * = RSP(0x000140a6d157:b1) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e2)
xunknown1 * = RSP(0x000140a6d1bf:b2) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e5)
xunknown1 * = u0x00009d00(0x000140a6d145:23) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5c)
xunknown1 * = u0x00009d00(0x000140a6d164:3a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9a)
xunknown1 * = u0x00009d00(0x000140a6d169:3d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa2)
xunknown1 * = u0x00009d00(0x000140a6d16e:40) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xaa)
xunknown1 * = u0x00009d00(0x000140a6d173:4f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd4)
xunknown1 * = u0x00009d00(0x000140a6d188:5e) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xfa)
xunknown1 * = u0x00009d00(0x000140a6d198:64) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x109)
xunknown1 * = u0x00009d00(0x000140a6d19d:67) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x111)
xunknown1 * = u0x00009d00(0x000140a6d1a5:6a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x118)
xunknown1 * = u0x00009d00(0x000140a6d1ba:73) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x130)
xunknown1 * = u0x00009d00(0x000140a6d1c4:78) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x13d)
xunknown1 * = u0x0000a600(0x000140a6d14f:27) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x66)
xunknown1 * = u0x0000a600(0x000140a6d15c:2b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x70)
xunknown1 * = u0x0000a600(0x000140a6d18d:61) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x102)
xunknown1 * = u0x0000a600(0x000140a6d1aa:6d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x120)
xunknown1 * = u0x0000a600(0x000140a6d1b2:70) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x128)
xunknown1 = #0x0:1 (consumed=0xff) (internal=<native-object-address>) (create=0x33e)
xunknown1 = #0x0:1 (consumed=0xff) (internal=<native-object-address>) (create=0x340)
xunknown1 = #0x0:1 (consumed=0xff) (internal=<native-object-address>) (create=0x354)
xunknown4 * = u0x10000050(0x000140a6d15c:161) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x425)
xunknown4 * = u0x10000058(0x000140a6d16e:162) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x426)
xunknown4 * = u0x10000060(0x000140a6d173:163) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x427)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x33c)
xunknown4 = #0xbba125b:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x345)
xunknown4 = #0xffffffff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x343)
xunknown8 * = u0x10000068(0x000140a6d188:164) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x428)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17e)
xunknown8 = #0x1418f10b8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x348)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x10e)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x11d)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x125)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x12d)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x135)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7d)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9f)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa7)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb7)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd9)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xff)
xunknown8 = fFUN_14015dcec(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x65)
xunknown8 = fFUN_14015dd88(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6f)
xunknown8 = fFUN_14132745c(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5b)
xunknown8 = fFUN_1413290b8(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x146)
xunknown8 = f~fwEvent(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x13c)
xunknown8 = i0x000140a6d140:22(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1cb)
xunknown8 = i0x000140a6d140:22(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1dd)
xunknown8 = i0x000140a6d140:22(free) (consumed=0x0) (internal=<native-object-address>) (create=0x36e)
xunknown8 = i0x000140a6d14a:26(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1ce)
xunknown8 = i0x000140a6d14a:26(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1e0)
xunknown8 = i0x000140a6d14a:26(free) (consumed=0x0) (internal=<native-object-address>) (create=0x36a)
xunknown8 = i0x000140a6d157:2a(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1d1)
xunknown8 = i0x000140a6d157:2a(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1e3)
xunknown8 = i0x000140a6d157:2a(free) (consumed=0x0) (internal=<native-object-address>) (create=0x352)
xunknown8 = i0x000140a6d1bf:77(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1e6)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

void __fastcall
MetricSpentOnBankInterest::MetricSpentOnBankInterest_Constructor_or_Destructor
          (int param_1,undefined1 param_2,undefined1 param_3)

{
  int8 iVar1;
  BADSPACEBASE *in_RSP;
  undefined1 *pxVar2;
  undefined1 local_e8;
  undefined8 local_28;

  if (-1 < param_1) {
    iVar1 = (int8)param_1;
    pxVar2 = &local_e8;
    FUN_14132745c(&local_28);
    FUN_14015dcec((undefined1 *)(pxVar2 + 0x80));
    FUN_14015dd88((undefined1 *)(pxVar2 + 0xb8));
    *(undefined4 *)(pxVar2 + 0x118) = 0;
    pxVar2[0x58] = 0;
    pxVar2[0x50] = 0;
    *(undefined4 *)(pxVar2 + 0x48) = 0xffffffff;
    *(undefined4 *)(pxVar2 + 0x40) = 0xbba125b;
    *(undefined8 *)(pxVar2 + 0x68) = 0x1418f10b8;
    *(undefined1 **)(pxVar2 + 0x38) = pxVar2 + 0x118;
    *(undefined1 **)(pxVar2 + 0x30) = pxVar2 + 0x68;
    *(int8 *)(pxVar2 + 0xe8) = iVar1;
    pxVar2[0xf8] = param_2;
    pxVar2[0x28] = 0;
    rage::fwEvent::~fwEvent();
    FUN_1413290b8((MetricSpentOnBankInterest_vftable *)(pxVar2 + 0x68));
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
MetricSpentOnBankInterest_vftable * = u0x00009d00(0x000140a6d135:15d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4e)
MetricSpentOnBankInterest_vftable * = u0x10000088(0x000140a6d1c9:168) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x42c)
bool = %0x00000207:1(0x000140a6d118:3) implied (consumed=0xff) (internal=<native-object-address>) (create=0x7)
code() = r0x000140a6d1e2:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x18)
int = RCX:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x17f)
int4 = #0xffffffff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x40e)
int8 * = u0x10000080(0x000140a6d1aa:167) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x42b)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x413)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x414)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x415)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x416)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x417)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x418)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x419)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x41a)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x41b)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x41c)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x41d)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x41e)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x41f)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x420)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x421)
int8 = #0x1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x422)
int8 = #0x118 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x33a)
int8 = #0x118 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x349)
int8 = #0x28 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x353)
int8 = #0x30 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34c)
int8 = #0x38 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34a)
int8 = #0x40 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x344)
int8 = #0x48 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x341)
int8 = #0x50 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x33f)
int8 = #0x58 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x33d)
int8 = #0x68 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x347)
int8 = #0x68 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34b)
int8 = #0x68 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x35b)
int8 = #0x80 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x330)
int8 = #0xb8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x335)
int8 = #0xe8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34d)
int8 = #0xf8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x34e)
int8 = #0xfffffffffffffef0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x411)
int8 = #0xffffffffffffff58 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x40f)
int8 = RBX(0x000140a6d132:1c) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4c)
int8 = RBX(0x000140a6d140:a9) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1ca)
int8 = RBX(0x000140a6d14a:aa) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1cd)
int8 = RBX(0x000140a6d157:ab) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d0)
undefined1 * = u0x10000040(0x000140a6d14a:15f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x423)
undefined1 * = u0x10000048(0x000140a6d157:160) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x424)
undefined1 = %0x00000038:1(0x000140a6d140:129) (consumed=0xff) (internal=<native-object-address>) (create=0x36d)
undefined1 = %0x00000038:1(0x000140a6d14a:127) (consumed=0xff) (internal=<native-object-address>) (create=0x369)
undefined1 = %0x00000038:1(0x000140a6d157:124) (consumed=0xff) (internal=<native-object-address>) (create=0x351)
undefined1 = R8:1(i) mapped tlock nlock (consumed=0x0) (internal=<native-object-address>) (create=0x181)
undefined1 = RDX:1(i) mapped tlock nlock (consumed=0xff) (internal=<native-object-address>) (create=0x180)
unkbyte0 * = RSP(i) mapped tlock base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x31d)
xunknown1 * * = u0x10000070(0x000140a6d198:165) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x429)
xunknown1 * * = u0x10000078(0x000140a6d1a5:166) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x42a)
xunknown1 * = RSP(0x000140a6d140:15e) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x57)
xunknown1 * = RSP(0x000140a6d140:af) mapped base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1dc)
xunknown1 * = RSP(0x000140a6d14a:b0) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1df)
xunknown1 * = RSP(0x000140a6d157:b1) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e2)
xunknown1 * = RSP(0x000140a6d1bf:b2) base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1e5)
xunknown1 * = u0x00009d00(0x000140a6d145:23) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5c)
xunknown1 * = u0x00009d00(0x000140a6d164:3a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9a)
xunknown1 * = u0x00009d00(0x000140a6d169:3d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa2)
xunknown1 * = u0x00009d00(0x000140a6d16e:40) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xaa)
xunknown1 * = u0x00009d00(0x000140a6d173:4f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd4)
xunknown1 * = u0x00009d00(0x000140a6d188:5e) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xfa)
xunknown1 * = u0x00009d00(0x000140a6d198:64) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x109)
xunknown1 * = u0x00009d00(0x000140a6d19d:67) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x111)
xunknown1 * = u0x00009d00(0x000140a6d1a5:6a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x118)
xunknown1 * = u0x00009d00(0x000140a6d1ba:73) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x130)
xunknown1 * = u0x00009d00(0x000140a6d1c4:78) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x13d)
xunknown1 * = u0x0000a600(0x000140a6d14f:27) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x66)
xunknown1 * = u0x0000a600(0x000140a6d15c:2b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x70)
xunknown1 * = u0x0000a600(0x000140a6d18d:61) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x102)
xunknown1 * = u0x0000a600(0x000140a6d1aa:6d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x120)
xunknown1 * = u0x0000a600(0x000140a6d1b2:70) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x128)
xunknown1 = #0x0:1 (consumed=0xff) (internal=<native-object-address>) (create=0x33e)
xunknown1 = #0x0:1 (consumed=0xff) (internal=<native-object-address>) (create=0x340)
xunknown1 = #0x0:1 (consumed=0xff) (internal=<native-object-address>) (create=0x354)
xunknown4 * = u0x10000050(0x000140a6d15c:161) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x425)
xunknown4 * = u0x10000058(0x000140a6d16e:162) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x426)
xunknown4 * = u0x10000060(0x000140a6d173:163) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x427)
xunknown4 = #0x0:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x33c)
xunknown4 = #0xbba125b:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x345)
xunknown4 = #0xffffffff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x343)
xunknown8 * = u0x10000068(0x000140a6d188:164) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x428)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17e)
xunknown8 = #0x1418f10b8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x348)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x10e)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x11d)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x125)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x12d)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x135)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7d)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9f)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa7)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb7)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd9)
xunknown8 = #native_object_4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xff)
xunknown8 = fFUN_14015dcec(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x65)
xunknown8 = fFUN_14015dd88(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6f)
xunknown8 = fFUN_14132745c(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5b)
xunknown8 = fFUN_1413290b8(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x146)
xunknown8 = f~fwEvent(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x13c)
xunknown8 = i0x000140a6d140:22(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1cb)
xunknown8 = i0x000140a6d140:22(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1dd)
xunknown8 = i0x000140a6d140:22(free) (consumed=0x0) (internal=<native-object-address>) (create=0x36e)
xunknown8 = i0x000140a6d14a:26(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1ce)
xunknown8 = i0x000140a6d14a:26(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1e0)
xunknown8 = i0x000140a6d14a:26(free) (consumed=0x0) (internal=<native-object-address>) (create=0x36a)
xunknown8 = i0x000140a6d157:2a(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1d1)
xunknown8 = i0x000140a6d157:2a(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1e3)
xunknown8 = i0x000140a6d157:2a(free) (consumed=0x0) (internal=<native-object-address>) (create=0x352)
xunknown8 = i0x000140a6d1bf:77(free) (consumed=0x0) (internal=<native-object-address>) (create=0x1e6)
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
| `0x0000000140a6d118` | 2 bytes | 3 | 91, 93, 95 |
| `0x0000000140a6d11a` | 6 bytes | 9 | 87 |
| `0x0000000140a6d132` | 3 bytes | 28 | 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115 |
| `0x0000000140a6d135` | 5 bytes | 349 | 130, 131, 132, 133, 134, 135, 136, 137, 138, 139 |
| `0x0000000140a6d140` | 5 bytes | 34, 169, 175, 297, 350 | 119, 120, 121, 122, 123, 124, 125, 126, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139 |
| `0x0000000140a6d145` | 5 bytes | 35 | 143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159, 160, 161, 162, 163, 164, 165, 166 |
| `0x0000000140a6d14a` | 5 bytes | 38, 170, 176, 295, 351 | 143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159, 160, 161, 162, 163, 164, 165, 166 |
| `0x0000000140a6d14f` | 8 bytes | 39 | 170, 171, 172, 173, 174, 175, 176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191, 192, 193 |
| `0x0000000140a6d157` | 5 bytes | 42, 171, 177, 292, 352 | 170, 171, 172, 173, 174, 175, 176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191, 192, 193 |
| `0x0000000140a6d15c` | 8 bytes | 43, 48, 353 | 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207, 208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222 |
| `0x0000000140a6d164` | 5 bytes | 58, 60 | 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237 |
| `0x0000000140a6d169` | 5 bytes | 61, 63 | 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252 |
| `0x0000000140a6d16e` | 5 bytes | 64, 69, 354 | 256, 257, 258, 259, 260, 261, 262, 263, 264, 265, 266, 267, 268, 269, 270, 271, 272, 273, 274, 275, 276, 277, 278, 279, 280, 281 |
| `0x0000000140a6d173` | 8 bytes | 79, 81, 355 | 285, 286, 287, 288, 289, 290, 291, 292, 293, 294, 295, 296, 297, 298, 299, 300, 301, 302, 303, 304, 305, 306, 307, 308, 309, 310 |
| `0x0000000140a6d188` | 5 bytes | 94, 96, 356 | 314, 315, 316, 317, 318, 319, 320, 321, 322, 323, 324, 325, 326, 327, 328, 329, 330, 331, 332, 333, 334, 335, 336, 337, 338, 339 |
| `0x0000000140a6d18d` | 8 bytes | 97 | 343, 344, 345, 346, 347, 348, 349, 350, 351, 352, 353, 354, 355, 356, 357, 358, 359, 360, 361, 362, 363, 364, 365, 366, 367, 368, 369, 370, 371, 372, 373, 374 |
| `0x0000000140a6d198` | 5 bytes | 100, 102, 357 | 343, 344, 345, 346, 347, 348, 349, 350, 351, 352, 353, 354, 355, 356, 357, 358, 359, 360, 361, 362, 363, 364, 365, 366, 367, 368, 369, 370, 371, 372, 373, 374 |
| `0x0000000140a6d19d` | 5 bytes | 103 | 378, 379, 380, 381, 382, 383, 384, 385, 386, 387, 388, 389, 390, 391, 392, 393, 394, 395, 396, 397, 398, 399, 400, 401, 402, 403, 404, 405, 406, 407, 408, 409 |
| `0x0000000140a6d1a5` | 5 bytes | 106, 108, 358 | 378, 379, 380, 381, 382, 383, 384, 385, 386, 387, 388, 389, 390, 391, 392, 393, 394, 395, 396, 397, 398, 399, 400, 401, 402, 403, 404, 405, 406, 407, 408, 409 |
| `0x0000000140a6d1aa` | 8 bytes | 109, 111, 359 | 413, 414, 415, 416, 417, 418, 419, 420, 421, 422, 423, 424, 425, 426, 427, 428, 429, 430, 431, 432, 433, 434, 435, 436, 437, 438 |
| `0x0000000140a6d1b2` | 8 bytes | 112, 114 | 442, 443, 444, 445, 446, 447, 448, 449, 450, 451, 452, 453 |
| `0x0000000140a6d1ba` | 5 bytes | 115, 117 | 457, 458, 459, 460, 461, 462, 463, 464, 465, 466, 467, 468 |
| `0x0000000140a6d1bf` | 5 bytes | 119, 178 | 472, 473, 474, 475, 476, 477, 478, 479, 480, 481, 482, 483, 484, 485 |
| `0x0000000140a6d1c4` | 5 bytes | 120 | 489, 490, 491, 492, 493, 494, 495, 496, 497, 498, 499, 500, 501, 502, 503, 504, 505, 506, 507, 508, 509, 510, 511, 512 |
| `0x0000000140a6d1c9` | 5 bytes | 123, 360 | 489, 490, 491, 492, 493, 494, 495, 496, 497, 498, 499, 500, 501, 502, 503, 504, 505, 506, 507, 508, 509, 510, 511, 512 |
| `0x0000000140a6d1e2` | 1 bytes | 139 | 519, 520 |

#### Debug instruction-to-C anchors

These debugger-oriented mappings associate each instruction with one source-line anchor; they are separate from the exact native Clang/P-Code provenance above.

| Machine address | Instruction length | C markup anchor | Mapping kind |
| --- | ---: | ---: | --- |
| `0x0000000140a6d118` | 2 bytes | 102 | data flow |
| `0x0000000140a6d11a` | 6 bytes | 87 | semantic |
| `0x0000000140a6d120` | 5 bytes | 102 | data flow |
| `0x0000000140a6d125` | 5 bytes | 119 | data flow |
| `0x0000000140a6d12a` | 1 bytes | 119 | data flow |
| `0x0000000140a6d12b` | 7 bytes | 119 | data flow |
| `0x0000000140a6d132` | 3 bytes | 102 | semantic |
| `0x0000000140a6d135` | 5 bytes | 130 | semantic |
| `0x0000000140a6d13a` | 3 bytes | 442 | coverage |
| `0x0000000140a6d13d` | 3 bytes | 442 | data flow |
| `0x0000000140a6d140` | 5 bytes | 119 | semantic |
| `0x0000000140a6d145` | 5 bytes | 143 | semantic |
| `0x0000000140a6d14a` | 5 bytes | 143 | semantic |
| `0x0000000140a6d14f` | 8 bytes | 170 | semantic |
| `0x0000000140a6d157` | 5 bytes | 170 | semantic |
| `0x0000000140a6d15c` | 8 bytes | 197 | semantic |
| `0x0000000140a6d164` | 5 bytes | 226 | semantic |
| `0x0000000140a6d169` | 5 bytes | 241 | semantic |
| `0x0000000140a6d16e` | 5 bytes | 256 | semantic |
| `0x0000000140a6d173` | 8 bytes | 285 | semantic |
| `0x0000000140a6d17b` | 7 bytes | 413 | coverage |
| `0x0000000140a6d182` | 3 bytes | 413 | data flow |
| `0x0000000140a6d185` | 3 bytes | 413 | coverage |
| `0x0000000140a6d188` | 5 bytes | 314 | semantic |
| `0x0000000140a6d18d` | 8 bytes | 343 | semantic |
| `0x0000000140a6d195` | 3 bytes | 343 | coverage |
| `0x0000000140a6d198` | 5 bytes | 343 | semantic |
| `0x0000000140a6d19d` | 5 bytes | 378 | semantic |
| `0x0000000140a6d1a2` | 3 bytes | 442 | data flow |
| `0x0000000140a6d1a5` | 5 bytes | 378 | semantic |
| `0x0000000140a6d1aa` | 8 bytes | 413 | semantic |
| `0x0000000140a6d1b2` | 8 bytes | 442 | semantic |
| `0x0000000140a6d1ba` | 5 bytes | 457 | semantic |
| `0x0000000140a6d1bf` | 5 bytes | 472 | semantic |
| `0x0000000140a6d1c4` | 5 bytes | 489 | semantic |
| `0x0000000140a6d1c9` | 5 bytes | 489 | semantic |
| `0x0000000140a6d1ce` | 8 bytes | 489 | data flow |
| `0x0000000140a6d1d6` | 4 bytes | 413 | data flow |
| `0x0000000140a6d1da` | 4 bytes | 413 | coverage |
| `0x0000000140a6d1de` | 3 bytes | 489 | data flow |
| `0x0000000140a6d1e1` | 1 bytes | 489 | data flow |
| `0x0000000140a6d1e2` | 1 bytes | 519 | semantic |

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
| 9 | 3 | _none_ | syntax | __fastcall | yes | _none_ |  | _none_ |  | _none_ |
| 10 | 3 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 11 | 3 | _none_ | syntax | MetricSpentOnBankInterest | yes | _none_ |  | _none_ |  | _none_ |
| 12 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 13 | 3 | _none_ | syntax | :: | yes | _none_ |  | _none_ |  | _none_ |
| 14 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 15 | 3 | _none_ | funcname | MetricSpentOnBankInterest_Constructor_or_Destructor | yes | _none_ |  | _none_ |  | _none_ |
| 16 | 3 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 17 | 3 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 18 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 19 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 20 | 19 | _none_ | type | int | yes | _none_ |  | _none_ |  | _none_ |
| 21 | 19 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 22 | 19 | _none_ | variable | param_1 | yes | _none_ |  | _none_ |  | _none_ |
| 23 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 24 | 3 | _none_ | syntax | , | yes | _none_ |  | _none_ |  | _none_ |
| 25 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 26 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 27 | 26 | _none_ | type | undefined1 | yes | _none_ |  | _none_ |  | _none_ |
| 28 | 26 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 29 | 26 | _none_ | variable | param_2 | yes | _none_ |  | _none_ |  | _none_ |
| 30 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 31 | 3 | _none_ | syntax | , | yes | _none_ |  | _none_ |  | _none_ |
| 32 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 33 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 34 | 33 | _none_ | type | undefined1 | yes | _none_ |  | _none_ |  | _none_ |
| 35 | 33 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 36 | 33 | _none_ | variable | param_3 | yes | _none_ |  | _none_ |  | _none_ |
| 37 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 38 | 3 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 39 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 40 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 41 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 42 | 0 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 43 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 44 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 45 | 44 | _none_ | type | int8 | yes | _none_ |  | _none_ |  | _none_ |
| 46 | 44 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 47 | 44 | _none_ | variable | iVar1 | yes | _none_ |  | _none_ |  | _none_ |
| 48 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 49 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 50 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 51 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 52 | 51 | _none_ | type | BADSPACEBASE | yes | _none_ |  | _none_ |  | _none_ |
| 53 | 51 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 54 | 51 | _none_ | op | * | yes | _none_ |  | _none_ |  | _none_ |
| 55 | 51 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 56 | 51 | _none_ | variable | in_RSP | yes | _none_ |  | _none_ |  | _none_ |
| 57 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 58 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 59 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 60 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 61 | 60 | _none_ | type | undefined1 | yes | _none_ |  | _none_ |  | _none_ |
| 62 | 60 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 63 | 60 | _none_ | op | * | yes | _none_ |  | _none_ |  | _none_ |
| 64 | 60 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 65 | 60 | _none_ | variable | pxVar2 | yes | _none_ |  | _none_ |  | _none_ |
| 66 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 67 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 68 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 69 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 70 | 69 | _none_ | type | undefined1 | yes | _none_ |  | _none_ |  | _none_ |
| 71 | 69 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 72 | 69 | _none_ | variable | local_e8 | yes | _none_ |  | _none_ |  | _none_ |
| 73 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 74 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 75 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 76 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 77 | 76 | _none_ | type | undefined8 | yes | _none_ |  | _none_ |  | _none_ |
| 78 | 76 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 79 | 76 | _none_ | variable | local_28 | yes | _none_ |  | _none_ |  | _none_ |
| 80 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 81 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 82 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 83 | 0 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 84 | 83 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 85 | 84 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 86 | 84 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 87 | 84 | 87 | op | if | yes | 9 | 9 | _none_ |  | `0x0000000140a6d11a` |
| 88 | 84 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 89 | 84 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 90 | 84 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 91 | 84 | _none_ | variable | -1 | yes | 3 | 3 | 1038 |  | `0x0000000140a6d118` |
| 92 | 84 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 93 | 84 | _none_ | op | < | yes | 3 | 3 | _none_ |  | `0x0000000140a6d118` |
| 94 | 84 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 95 | 84 | _none_ | variable | param_1 | yes | 3 | 3 | 383 |  | `0x0000000140a6d118` |
| 96 | 84 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 97 | 84 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 98 | 84 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 99 | 84 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 100 | 84 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 101 | 100 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 102 | 100 | 102 | statement |  | no | 28 | 28 | _none_ |  | `0x0000000140a6d132` |
| 103 | 102 | 102 | variable | iVar1 | yes | 28 | 28 | 76 |  | `0x0000000140a6d132` |
| 104 | 102 | 102 | syntax |  | yes | _none_ | 28 | _none_ |  | `0x0000000140a6d132` |
| 105 | 102 | 102 | op | = | yes | 28 | 28 | _none_ |  | `0x0000000140a6d132` |
| 106 | 102 | 102 | syntax |  | yes | _none_ | 28 | _none_ |  | `0x0000000140a6d132` |
| 107 | 102 | 102 | syntax | ( | yes | _none_ | 28 | _none_ |  | `0x0000000140a6d132` |
| 108 | 102 | 102 | syntax |  | yes | _none_ | 28 | _none_ |  | `0x0000000140a6d132` |
| 109 | 102 | 102 | type | int8 | yes | _none_ | 28 | _none_ |  | `0x0000000140a6d132` |
| 110 | 102 | 102 | syntax |  | yes | _none_ | 28 | _none_ |  | `0x0000000140a6d132` |
| 111 | 102 | 102 | syntax |  | yes | _none_ | 28 | _none_ |  | `0x0000000140a6d132` |
| 112 | 102 | 102 | syntax |  | yes | _none_ | 28 | _none_ |  | `0x0000000140a6d132` |
| 113 | 102 | 102 | syntax | ) | yes | _none_ | 28 | _none_ |  | `0x0000000140a6d132` |
| 114 | 102 | 102 | syntax |  | yes | _none_ | 28 | _none_ |  | `0x0000000140a6d132` |
| 115 | 102 | 102 | variable | param_1 | yes | 28 | 28 | 383 |  | `0x0000000140a6d132` |
| 116 | 100 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 117 | 100 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 118 | 100 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 119 | 100 | 119 | statement |  | no | 350 | 350 | _none_ |  | `0x0000000140a6d140` |
| 120 | 119 | 119 | variable | pxVar2 | yes | 350 | 350 | 87 |  | `0x0000000140a6d140` |
| 121 | 119 | 119 | syntax |  | yes | _none_ | 350 | _none_ |  | `0x0000000140a6d140` |
| 122 | 119 | 119 | op | = | yes | 350 | 350 | _none_ |  | `0x0000000140a6d140` |
| 123 | 119 | 119 | syntax |  | yes | _none_ | 350 | _none_ |  | `0x0000000140a6d140` |
| 124 | 119 | 119 | op | & | yes | 350 | 350 | _none_ |  | `0x0000000140a6d140` |
| 125 | 119 | 119 | syntax |  | yes | _none_ | 350 | _none_ |  | `0x0000000140a6d140` |
| 126 | 119 | 119 | variable | local_e8 | yes | 350 | 350 | _none_ |  | `0x0000000140a6d140` |
| 127 | 100 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 128 | 100 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 129 | 100 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 130 | 100 | 130 | statement |  | no | 34 | 34, 349 | _none_ |  | `0x0000000140a6d135`, `0x0000000140a6d140` |
| 131 | 130 | 130 | funcname | FUN_14132745c | yes | 34 | 34, 349 | _none_ |  | `0x0000000140a6d135`, `0x0000000140a6d140` |
| 132 | 130 | 130 | syntax |  | yes | _none_ | 34, 349 | _none_ |  | `0x0000000140a6d135`, `0x0000000140a6d140` |
| 133 | 130 | 130 | syntax | ( | yes | _none_ | 34, 349 | _none_ |  | `0x0000000140a6d135`, `0x0000000140a6d140` |
| 134 | 130 | 130 | syntax |  | yes | _none_ | 34, 349 | _none_ |  | `0x0000000140a6d135`, `0x0000000140a6d140` |
| 135 | 130 | 130 | op | & | yes | 349 | 34, 349 | _none_ |  | `0x0000000140a6d135`, `0x0000000140a6d140` |
| 136 | 130 | 130 | syntax |  | yes | _none_ | 34, 349 | _none_ |  | `0x0000000140a6d135`, `0x0000000140a6d140` |
| 137 | 130 | 130 | variable | local_28 | yes | 349 | 34, 349 | _none_ |  | `0x0000000140a6d135`, `0x0000000140a6d140` |
| 138 | 130 | 130 | syntax |  | yes | _none_ | 34, 349 | _none_ |  | `0x0000000140a6d135`, `0x0000000140a6d140` |
| 139 | 130 | 130 | syntax | ) | yes | _none_ | 34, 349 | _none_ |  | `0x0000000140a6d135`, `0x0000000140a6d140` |
| 140 | 100 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 141 | 100 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 142 | 100 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 143 | 100 | 143 | statement |  | no | 38 | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 144 | 143 | 143 | funcname | FUN_14015dcec | yes | 38 | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 145 | 143 | 143 | syntax |  | yes | _none_ | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 146 | 143 | 143 | syntax | ( | yes | _none_ | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 147 | 143 | 143 | syntax |  | yes | _none_ | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 148 | 143 | 143 | syntax | ( | yes | _none_ | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 149 | 143 | 143 | syntax |  | yes | _none_ | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 150 | 143 | 143 | type | undefined1 * | yes | _none_ | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 151 | 143 | 143 | syntax |  | yes | _none_ | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 152 | 143 | 143 | syntax |  | yes | _none_ | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 153 | 143 | 143 | syntax |  | yes | _none_ | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 154 | 143 | 143 | syntax | ) | yes | _none_ | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 155 | 143 | 143 | syntax |  | yes | _none_ | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 156 | 143 | 143 | syntax | ( | yes | _none_ | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 157 | 143 | 143 | syntax |  | yes | _none_ | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 158 | 143 | 143 | variable | pxVar2 | yes | 35 | 35, 38 | 476 |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 159 | 143 | 143 | syntax |  | yes | _none_ | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 160 | 143 | 143 | op | + | yes | 35 | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 161 | 143 | 143 | syntax |  | yes | _none_ | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 162 | 143 | 143 | variable | 0x80 | yes | 35 | 35, 38 | 816 |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 163 | 143 | 143 | syntax |  | yes | _none_ | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 164 | 143 | 143 | syntax | ) | yes | _none_ | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 165 | 143 | 143 | syntax |  | yes | _none_ | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 166 | 143 | 143 | syntax | ) | yes | _none_ | 35, 38 | _none_ |  | `0x0000000140a6d145`, `0x0000000140a6d14a` |
| 167 | 100 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 168 | 100 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 169 | 100 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 170 | 100 | 170 | statement |  | no | 42 | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 171 | 170 | 170 | funcname | FUN_14015dd88 | yes | 42 | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 172 | 170 | 170 | syntax |  | yes | _none_ | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 173 | 170 | 170 | syntax | ( | yes | _none_ | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 174 | 170 | 170 | syntax |  | yes | _none_ | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 175 | 170 | 170 | syntax | ( | yes | _none_ | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 176 | 170 | 170 | syntax |  | yes | _none_ | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 177 | 170 | 170 | type | undefined1 * | yes | _none_ | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 178 | 170 | 170 | syntax |  | yes | _none_ | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 179 | 170 | 170 | syntax |  | yes | _none_ | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 180 | 170 | 170 | syntax |  | yes | _none_ | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 181 | 170 | 170 | syntax | ) | yes | _none_ | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 182 | 170 | 170 | syntax |  | yes | _none_ | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 183 | 170 | 170 | syntax | ( | yes | _none_ | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 184 | 170 | 170 | syntax |  | yes | _none_ | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 185 | 170 | 170 | variable | pxVar2 | yes | 39 | 39, 42 | 479 |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 186 | 170 | 170 | syntax |  | yes | _none_ | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 187 | 170 | 170 | op | + | yes | 39 | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 188 | 170 | 170 | syntax |  | yes | _none_ | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 189 | 170 | 170 | variable | 0xb8 | yes | 39 | 39, 42 | 821 |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 190 | 170 | 170 | syntax |  | yes | _none_ | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 191 | 170 | 170 | syntax | ) | yes | _none_ | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 192 | 170 | 170 | syntax |  | yes | _none_ | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 193 | 170 | 170 | syntax | ) | yes | _none_ | 39, 42 | _none_ |  | `0x0000000140a6d14f`, `0x0000000140a6d157` |
| 194 | 100 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 195 | 100 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 196 | 100 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 197 | 100 | 197 | statement |  | no | 48 | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 198 | 197 | 197 | op | * | yes | 48 | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 199 | 197 | 197 | syntax |  | yes | _none_ | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 200 | 197 | 197 | syntax | ( | yes | _none_ | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 201 | 197 | 197 | syntax |  | yes | _none_ | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 202 | 197 | 197 | type | undefined4 | yes | _none_ | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 203 | 197 | 197 | syntax |  | yes | _none_ | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 204 | 197 | 197 | op | * | yes | _none_ | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 205 | 197 | 197 | syntax |  | yes | _none_ | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 206 | 197 | 197 | syntax |  | yes | _none_ | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 207 | 197 | 197 | syntax |  | yes | _none_ | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 208 | 197 | 197 | syntax | ) | yes | _none_ | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 209 | 197 | 197 | syntax |  | yes | _none_ | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 210 | 197 | 197 | syntax | ( | yes | _none_ | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 211 | 197 | 197 | syntax |  | yes | _none_ | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 212 | 197 | 197 | variable | pxVar2 | yes | 43 | 43, 48 | 482 |  | `0x0000000140a6d15c` |
| 213 | 197 | 197 | syntax |  | yes | _none_ | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 214 | 197 | 197 | op | + | yes | 43 | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 215 | 197 | 197 | syntax |  | yes | _none_ | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 216 | 197 | 197 | variable | 0x118 | yes | 43 | 43, 48 | 826 |  | `0x0000000140a6d15c` |
| 217 | 197 | 197 | syntax |  | yes | _none_ | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 218 | 197 | 197 | syntax | ) | yes | _none_ | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 219 | 197 | 197 | syntax |  | yes | _none_ | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 220 | 197 | 197 | op | = | yes | 48 | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 221 | 197 | 197 | syntax |  | yes | _none_ | 43, 48 | _none_ |  | `0x0000000140a6d15c` |
| 222 | 197 | 197 | variable | 0 | yes | 48 | 43, 48 | 828 |  | `0x0000000140a6d15c` |
| 223 | 100 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 224 | 100 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 225 | 100 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 226 | 100 | 226 | statement |  | no | 60 | 58, 60 | _none_ |  | `0x0000000140a6d164` |
| 227 | 226 | 226 | variable | pxVar2 | yes | 58 | 58, 60 | 482 |  | `0x0000000140a6d164` |
| 228 | 226 | 226 | syntax |  | yes | _none_ | 58, 60 | _none_ |  | `0x0000000140a6d164` |
| 229 | 226 | 226 | syntax | [ | yes | _none_ | 58, 60 | _none_ |  | `0x0000000140a6d164` |
| 230 | 226 | 226 | syntax |  | yes | _none_ | 58, 60 | _none_ |  | `0x0000000140a6d164` |
| 231 | 226 | 226 | variable | 0x58 | yes | 58 | 58, 60 | 829 |  | `0x0000000140a6d164` |
| 232 | 226 | 226 | syntax |  | yes | _none_ | 58, 60 | _none_ |  | `0x0000000140a6d164` |
| 233 | 226 | 226 | syntax | ] | yes | _none_ | 58, 60 | _none_ |  | `0x0000000140a6d164` |
| 234 | 226 | 226 | syntax |  | yes | _none_ | 58, 60 | _none_ |  | `0x0000000140a6d164` |
| 235 | 226 | 226 | op | = | yes | 60 | 58, 60 | _none_ |  | `0x0000000140a6d164` |
| 236 | 226 | 226 | syntax |  | yes | _none_ | 58, 60 | _none_ |  | `0x0000000140a6d164` |
| 237 | 226 | 226 | variable | 0 | yes | 60 | 58, 60 | 830 |  | `0x0000000140a6d164` |
| 238 | 100 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 239 | 100 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 240 | 100 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 241 | 100 | 241 | statement |  | no | 63 | 61, 63 | _none_ |  | `0x0000000140a6d169` |
| 242 | 241 | 241 | variable | pxVar2 | yes | 61 | 61, 63 | 482 |  | `0x0000000140a6d169` |
| 243 | 241 | 241 | syntax |  | yes | _none_ | 61, 63 | _none_ |  | `0x0000000140a6d169` |
| 244 | 241 | 241 | syntax | [ | yes | _none_ | 61, 63 | _none_ |  | `0x0000000140a6d169` |
| 245 | 241 | 241 | syntax |  | yes | _none_ | 61, 63 | _none_ |  | `0x0000000140a6d169` |
| 246 | 241 | 241 | variable | 0x50 | yes | 61 | 61, 63 | 831 |  | `0x0000000140a6d169` |
| 247 | 241 | 241 | syntax |  | yes | _none_ | 61, 63 | _none_ |  | `0x0000000140a6d169` |
| 248 | 241 | 241 | syntax | ] | yes | _none_ | 61, 63 | _none_ |  | `0x0000000140a6d169` |
| 249 | 241 | 241 | syntax |  | yes | _none_ | 61, 63 | _none_ |  | `0x0000000140a6d169` |
| 250 | 241 | 241 | op | = | yes | 63 | 61, 63 | _none_ |  | `0x0000000140a6d169` |
| 251 | 241 | 241 | syntax |  | yes | _none_ | 61, 63 | _none_ |  | `0x0000000140a6d169` |
| 252 | 241 | 241 | variable | 0 | yes | 63 | 61, 63 | 832 |  | `0x0000000140a6d169` |
| 253 | 100 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 254 | 100 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 255 | 100 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 256 | 100 | 256 | statement |  | no | 69 | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 257 | 256 | 256 | op | * | yes | 69 | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 258 | 256 | 256 | syntax |  | yes | _none_ | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 259 | 256 | 256 | syntax | ( | yes | _none_ | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 260 | 256 | 256 | syntax |  | yes | _none_ | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 261 | 256 | 256 | type | undefined4 | yes | _none_ | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 262 | 256 | 256 | syntax |  | yes | _none_ | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 263 | 256 | 256 | op | * | yes | _none_ | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 264 | 256 | 256 | syntax |  | yes | _none_ | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 265 | 256 | 256 | syntax |  | yes | _none_ | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 266 | 256 | 256 | syntax |  | yes | _none_ | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 267 | 256 | 256 | syntax | ) | yes | _none_ | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 268 | 256 | 256 | syntax |  | yes | _none_ | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 269 | 256 | 256 | syntax | ( | yes | _none_ | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 270 | 256 | 256 | syntax |  | yes | _none_ | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 271 | 256 | 256 | variable | pxVar2 | yes | 64 | 64, 69 | 482 |  | `0x0000000140a6d16e` |
| 272 | 256 | 256 | syntax |  | yes | _none_ | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 273 | 256 | 256 | op | + | yes | 64 | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 274 | 256 | 256 | syntax |  | yes | _none_ | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 275 | 256 | 256 | variable | 0x48 | yes | 64 | 64, 69 | 833 |  | `0x0000000140a6d16e` |
| 276 | 256 | 256 | syntax |  | yes | _none_ | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 277 | 256 | 256 | syntax | ) | yes | _none_ | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 278 | 256 | 256 | syntax |  | yes | _none_ | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 279 | 256 | 256 | op | = | yes | 69 | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 280 | 256 | 256 | syntax |  | yes | _none_ | 64, 69 | _none_ |  | `0x0000000140a6d16e` |
| 281 | 256 | 256 | variable | 0xffffffff | yes | 69 | 64, 69 | 835 |  | `0x0000000140a6d16e` |
| 282 | 100 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 283 | 100 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 284 | 100 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 285 | 100 | 285 | statement |  | no | 81 | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 286 | 285 | 285 | op | * | yes | 81 | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 287 | 285 | 285 | syntax |  | yes | _none_ | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 288 | 285 | 285 | syntax | ( | yes | _none_ | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 289 | 285 | 285 | syntax |  | yes | _none_ | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 290 | 285 | 285 | type | undefined4 | yes | _none_ | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 291 | 285 | 285 | syntax |  | yes | _none_ | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 292 | 285 | 285 | op | * | yes | _none_ | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 293 | 285 | 285 | syntax |  | yes | _none_ | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 294 | 285 | 285 | syntax |  | yes | _none_ | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 295 | 285 | 285 | syntax |  | yes | _none_ | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 296 | 285 | 285 | syntax | ) | yes | _none_ | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 297 | 285 | 285 | syntax |  | yes | _none_ | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 298 | 285 | 285 | syntax | ( | yes | _none_ | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 299 | 285 | 285 | syntax |  | yes | _none_ | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 300 | 285 | 285 | variable | pxVar2 | yes | 79 | 79, 81 | 482 |  | `0x0000000140a6d173` |
| 301 | 285 | 285 | syntax |  | yes | _none_ | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 302 | 285 | 285 | op | + | yes | 79 | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 303 | 285 | 285 | syntax |  | yes | _none_ | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 304 | 285 | 285 | variable | 0x40 | yes | 79 | 79, 81 | 836 |  | `0x0000000140a6d173` |
| 305 | 285 | 285 | syntax |  | yes | _none_ | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 306 | 285 | 285 | syntax | ) | yes | _none_ | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 307 | 285 | 285 | syntax |  | yes | _none_ | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 308 | 285 | 285 | op | = | yes | 81 | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 309 | 285 | 285 | syntax |  | yes | _none_ | 79, 81 | _none_ |  | `0x0000000140a6d173` |
| 310 | 285 | 285 | variable | 0xbba125b | yes | 81 | 79, 81 | 837 |  | `0x0000000140a6d173` |
| 311 | 100 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 312 | 100 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 313 | 100 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 314 | 100 | 314 | statement |  | no | 96 | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 315 | 314 | 314 | op | * | yes | 96 | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 316 | 314 | 314 | syntax |  | yes | _none_ | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 317 | 314 | 314 | syntax | ( | yes | _none_ | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 318 | 314 | 314 | syntax |  | yes | _none_ | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 319 | 314 | 314 | type | undefined8 | yes | _none_ | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 320 | 314 | 314 | syntax |  | yes | _none_ | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 321 | 314 | 314 | op | * | yes | _none_ | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 322 | 314 | 314 | syntax |  | yes | _none_ | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 323 | 314 | 314 | syntax |  | yes | _none_ | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 324 | 314 | 314 | syntax |  | yes | _none_ | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 325 | 314 | 314 | syntax | ) | yes | _none_ | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 326 | 314 | 314 | syntax |  | yes | _none_ | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 327 | 314 | 314 | syntax | ( | yes | _none_ | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 328 | 314 | 314 | syntax |  | yes | _none_ | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 329 | 314 | 314 | variable | pxVar2 | yes | 94 | 94, 96 | 482 |  | `0x0000000140a6d188` |
| 330 | 314 | 314 | syntax |  | yes | _none_ | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 331 | 314 | 314 | op | + | yes | 94 | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 332 | 314 | 314 | syntax |  | yes | _none_ | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 333 | 314 | 314 | variable | 0x68 | yes | 94 | 94, 96 | 839 |  | `0x0000000140a6d188` |
| 334 | 314 | 314 | syntax |  | yes | _none_ | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 335 | 314 | 314 | syntax | ) | yes | _none_ | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 336 | 314 | 314 | syntax |  | yes | _none_ | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 337 | 314 | 314 | op | = | yes | 96 | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 338 | 314 | 314 | syntax |  | yes | _none_ | 94, 96 | _none_ |  | `0x0000000140a6d188` |
| 339 | 314 | 314 | variable | 0x1418f10b8 | yes | 96 | 94, 96 | 840 |  | `0x0000000140a6d188` |
| 340 | 100 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 341 | 100 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 342 | 100 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 343 | 100 | 343 | statement |  | no | 102 | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 344 | 343 | 343 | op | * | yes | 102 | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 345 | 343 | 343 | syntax |  | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 346 | 343 | 343 | syntax | ( | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 347 | 343 | 343 | syntax |  | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 348 | 343 | 343 | type | undefined1 | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 349 | 343 | 343 | syntax |  | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 350 | 343 | 343 | op | * | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 351 | 343 | 343 | syntax |  | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 352 | 343 | 343 | op | * | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 353 | 343 | 343 | syntax |  | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 354 | 343 | 343 | syntax |  | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 355 | 343 | 343 | syntax |  | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 356 | 343 | 343 | syntax | ) | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 357 | 343 | 343 | syntax |  | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 358 | 343 | 343 | syntax | ( | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 359 | 343 | 343 | syntax |  | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 360 | 343 | 343 | variable | pxVar2 | yes | 100 | 97, 100, 102 | 482 |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 361 | 343 | 343 | syntax |  | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 362 | 343 | 343 | op | + | yes | 100 | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 363 | 343 | 343 | syntax |  | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 364 | 343 | 343 | variable | 0x38 | yes | 100 | 97, 100, 102 | 842 |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 365 | 343 | 343 | syntax |  | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 366 | 343 | 343 | syntax | ) | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 367 | 343 | 343 | syntax |  | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 368 | 343 | 343 | op | = | yes | 102 | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 369 | 343 | 343 | syntax |  | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 370 | 343 | 343 | variable | pxVar2 | yes | 97 | 97, 100, 102 | 482 |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 371 | 343 | 343 | syntax |  | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 372 | 343 | 343 | op | + | yes | 97 | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 373 | 343 | 343 | syntax |  | yes | _none_ | 97, 100, 102 | _none_ |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 374 | 343 | 343 | variable | 0x118 | yes | 97 | 97, 100, 102 | 841 |  | `0x0000000140a6d18d`, `0x0000000140a6d198` |
| 375 | 100 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 376 | 100 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 377 | 100 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 378 | 100 | 378 | statement |  | no | 108 | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 379 | 378 | 378 | op | * | yes | 108 | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 380 | 378 | 378 | syntax |  | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 381 | 378 | 378 | syntax | ( | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 382 | 378 | 378 | syntax |  | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 383 | 378 | 378 | type | undefined1 | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 384 | 378 | 378 | syntax |  | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 385 | 378 | 378 | op | * | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 386 | 378 | 378 | syntax |  | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 387 | 378 | 378 | op | * | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 388 | 378 | 378 | syntax |  | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 389 | 378 | 378 | syntax |  | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 390 | 378 | 378 | syntax |  | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 391 | 378 | 378 | syntax | ) | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 392 | 378 | 378 | syntax |  | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 393 | 378 | 378 | syntax | ( | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 394 | 378 | 378 | syntax |  | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 395 | 378 | 378 | variable | pxVar2 | yes | 106 | 103, 106, 108 | 482 |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 396 | 378 | 378 | syntax |  | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 397 | 378 | 378 | op | + | yes | 106 | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 398 | 378 | 378 | syntax |  | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 399 | 378 | 378 | variable | 0x30 | yes | 106 | 103, 106, 108 | 844 |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 400 | 378 | 378 | syntax |  | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 401 | 378 | 378 | syntax | ) | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 402 | 378 | 378 | syntax |  | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 403 | 378 | 378 | op | = | yes | 108 | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 404 | 378 | 378 | syntax |  | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 405 | 378 | 378 | variable | pxVar2 | yes | 103 | 103, 106, 108 | 482 |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 406 | 378 | 378 | syntax |  | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 407 | 378 | 378 | op | + | yes | 103 | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 408 | 378 | 378 | syntax |  | yes | _none_ | 103, 106, 108 | _none_ |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 409 | 378 | 378 | variable | 0x68 | yes | 103 | 103, 106, 108 | 843 |  | `0x0000000140a6d19d`, `0x0000000140a6d1a5` |
| 410 | 100 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 411 | 100 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 412 | 100 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 413 | 100 | 413 | statement |  | no | 111 | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 414 | 413 | 413 | op | * | yes | 111 | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 415 | 413 | 413 | syntax |  | yes | _none_ | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 416 | 413 | 413 | syntax | ( | yes | _none_ | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 417 | 413 | 413 | syntax |  | yes | _none_ | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 418 | 413 | 413 | type | int8 | yes | _none_ | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 419 | 413 | 413 | syntax |  | yes | _none_ | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 420 | 413 | 413 | op | * | yes | _none_ | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 421 | 413 | 413 | syntax |  | yes | _none_ | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 422 | 413 | 413 | syntax |  | yes | _none_ | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 423 | 413 | 413 | syntax |  | yes | _none_ | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 424 | 413 | 413 | syntax | ) | yes | _none_ | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 425 | 413 | 413 | syntax |  | yes | _none_ | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 426 | 413 | 413 | syntax | ( | yes | _none_ | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 427 | 413 | 413 | syntax |  | yes | _none_ | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 428 | 413 | 413 | variable | pxVar2 | yes | 109 | 109, 111 | 482 |  | `0x0000000140a6d1aa` |
| 429 | 413 | 413 | syntax |  | yes | _none_ | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 430 | 413 | 413 | op | + | yes | 109 | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 431 | 413 | 413 | syntax |  | yes | _none_ | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 432 | 413 | 413 | variable | 0xe8 | yes | 109 | 109, 111 | 845 |  | `0x0000000140a6d1aa` |
| 433 | 413 | 413 | syntax |  | yes | _none_ | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 434 | 413 | 413 | syntax | ) | yes | _none_ | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 435 | 413 | 413 | syntax |  | yes | _none_ | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 436 | 413 | 413 | op | = | yes | 111 | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 437 | 413 | 413 | syntax |  | yes | _none_ | 109, 111 | _none_ |  | `0x0000000140a6d1aa` |
| 438 | 413 | 413 | variable | iVar1 | yes | 111 | 109, 111 | 464 |  | `0x0000000140a6d1aa` |
| 439 | 100 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 440 | 100 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 441 | 100 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 442 | 100 | 442 | statement |  | no | 114 | 112, 114 | _none_ |  | `0x0000000140a6d1b2` |
| 443 | 442 | 442 | variable | pxVar2 | yes | 112 | 112, 114 | 482 |  | `0x0000000140a6d1b2` |
| 444 | 442 | 442 | syntax |  | yes | _none_ | 112, 114 | _none_ |  | `0x0000000140a6d1b2` |
| 445 | 442 | 442 | syntax | [ | yes | _none_ | 112, 114 | _none_ |  | `0x0000000140a6d1b2` |
| 446 | 442 | 442 | syntax |  | yes | _none_ | 112, 114 | _none_ |  | `0x0000000140a6d1b2` |
| 447 | 442 | 442 | variable | 0xf8 | yes | 112 | 112, 114 | 846 |  | `0x0000000140a6d1b2` |
| 448 | 442 | 442 | syntax |  | yes | _none_ | 112, 114 | _none_ |  | `0x0000000140a6d1b2` |
| 449 | 442 | 442 | syntax | ] | yes | _none_ | 112, 114 | _none_ |  | `0x0000000140a6d1b2` |
| 450 | 442 | 442 | syntax |  | yes | _none_ | 112, 114 | _none_ |  | `0x0000000140a6d1b2` |
| 451 | 442 | 442 | op | = | yes | 114 | 112, 114 | _none_ |  | `0x0000000140a6d1b2` |
| 452 | 442 | 442 | syntax |  | yes | _none_ | 112, 114 | _none_ |  | `0x0000000140a6d1b2` |
| 453 | 442 | 442 | variable | param_2 | yes | 114 | 112, 114 | 849 |  | `0x0000000140a6d1b2` |
| 454 | 100 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 455 | 100 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 456 | 100 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 457 | 100 | 457 | statement |  | no | 117 | 115, 117 | _none_ |  | `0x0000000140a6d1ba` |
| 458 | 457 | 457 | variable | pxVar2 | yes | 115 | 115, 117 | 482 |  | `0x0000000140a6d1ba` |
| 459 | 457 | 457 | syntax |  | yes | _none_ | 115, 117 | _none_ |  | `0x0000000140a6d1ba` |
| 460 | 457 | 457 | syntax | [ | yes | _none_ | 115, 117 | _none_ |  | `0x0000000140a6d1ba` |
| 461 | 457 | 457 | syntax |  | yes | _none_ | 115, 117 | _none_ |  | `0x0000000140a6d1ba` |
| 462 | 457 | 457 | variable | 0x28 | yes | 115 | 115, 117 | 851 |  | `0x0000000140a6d1ba` |
| 463 | 457 | 457 | syntax |  | yes | _none_ | 115, 117 | _none_ |  | `0x0000000140a6d1ba` |
| 464 | 457 | 457 | syntax | ] | yes | _none_ | 115, 117 | _none_ |  | `0x0000000140a6d1ba` |
| 465 | 457 | 457 | syntax |  | yes | _none_ | 115, 117 | _none_ |  | `0x0000000140a6d1ba` |
| 466 | 457 | 457 | op | = | yes | 117 | 115, 117 | _none_ |  | `0x0000000140a6d1ba` |
| 467 | 457 | 457 | syntax |  | yes | _none_ | 115, 117 | _none_ |  | `0x0000000140a6d1ba` |
| 468 | 457 | 457 | variable | 0 | yes | 117 | 115, 117 | 852 |  | `0x0000000140a6d1ba` |
| 469 | 100 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 470 | 100 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 471 | 100 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 472 | 100 | 472 | statement |  | no | 119 | 119 | _none_ |  | `0x0000000140a6d1bf` |
| 473 | 472 | 472 | syntax | rage | yes | _none_ | 119 | _none_ |  | `0x0000000140a6d1bf` |
| 474 | 472 | 472 | syntax |  | yes | _none_ | 119 | _none_ |  | `0x0000000140a6d1bf` |
| 475 | 472 | 472 | op | :: | yes | _none_ | 119 | _none_ |  | `0x0000000140a6d1bf` |
| 476 | 472 | 472 | syntax |  | yes | _none_ | 119 | _none_ |  | `0x0000000140a6d1bf` |
| 477 | 472 | 472 | syntax | fwEvent | yes | _none_ | 119 | _none_ |  | `0x0000000140a6d1bf` |
| 478 | 472 | 472 | syntax |  | yes | _none_ | 119 | _none_ |  | `0x0000000140a6d1bf` |
| 479 | 472 | 472 | op | :: | yes | _none_ | 119 | _none_ |  | `0x0000000140a6d1bf` |
| 480 | 472 | 472 | syntax |  | yes | _none_ | 119 | _none_ |  | `0x0000000140a6d1bf` |
| 481 | 472 | 472 | funcname | ~fwEvent | yes | 119 | 119 | _none_ |  | `0x0000000140a6d1bf` |
| 482 | 472 | 472 | syntax |  | yes | _none_ | 119 | _none_ |  | `0x0000000140a6d1bf` |
| 483 | 472 | 472 | syntax | ( | yes | _none_ | 119 | _none_ |  | `0x0000000140a6d1bf` |
| 484 | 472 | 472 | syntax |  | yes | _none_ | 119 | _none_ |  | `0x0000000140a6d1bf` |
| 485 | 472 | 472 | syntax | ) | yes | _none_ | 119 | _none_ |  | `0x0000000140a6d1bf` |
| 486 | 100 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 487 | 100 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 488 | 100 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 489 | 100 | 489 | statement |  | no | 123 | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 490 | 489 | 489 | funcname | FUN_1413290b8 | yes | 123 | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 491 | 489 | 489 | syntax |  | yes | _none_ | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 492 | 489 | 489 | syntax | ( | yes | _none_ | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 493 | 489 | 489 | syntax |  | yes | _none_ | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 494 | 489 | 489 | syntax | ( | yes | _none_ | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 495 | 489 | 489 | syntax |  | yes | _none_ | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 496 | 489 | 489 | type | MetricSpentOnBankInterest_vftable * | yes | _none_ | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 497 | 489 | 489 | syntax |  | yes | _none_ | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 498 | 489 | 489 | syntax |  | yes | _none_ | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 499 | 489 | 489 | syntax |  | yes | _none_ | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 500 | 489 | 489 | syntax | ) | yes | _none_ | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 501 | 489 | 489 | syntax |  | yes | _none_ | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 502 | 489 | 489 | syntax | ( | yes | _none_ | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 503 | 489 | 489 | syntax |  | yes | _none_ | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 504 | 489 | 489 | variable | pxVar2 | yes | 120 | 120, 123 | 485 |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 505 | 489 | 489 | syntax |  | yes | _none_ | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 506 | 489 | 489 | op | + | yes | 120 | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 507 | 489 | 489 | syntax |  | yes | _none_ | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 508 | 489 | 489 | variable | 0x68 | yes | 120 | 120, 123 | 859 |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 509 | 489 | 489 | syntax |  | yes | _none_ | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 510 | 489 | 489 | syntax | ) | yes | _none_ | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 511 | 489 | 489 | syntax |  | yes | _none_ | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 512 | 489 | 489 | syntax | ) | yes | _none_ | 120, 123 | _none_ |  | `0x0000000140a6d1c4`, `0x0000000140a6d1c9` |
| 513 | 100 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 514 | 100 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 515 | 84 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 516 | 84 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 517 | 83 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 518 | 517 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 519 | 517 | 519 | statement |  | no | 139 | 139 | _none_ |  | `0x0000000140a6d1e2` |
| 520 | 519 | 519 | op | return | yes | 139 | 139 | _none_ |  | `0x0000000140a6d1e2` |
| 521 | 517 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 522 | 517 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 523 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 524 | 0 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 525 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 526 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |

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
    <syntax color="0x0">__fastcall</syntax>
    <break indent="0"/>
    <syntax color="0x7">MetricSpentOnBankInterest</syntax>
    <syntax></syntax>
    <syntax>::</syntax>
    <syntax></syntax>
    <funcname color="0x3">MetricSpentOnBankInterest_Constructor_or_Destructor</funcname>
    <break indent="10"/>
    <syntax open="152">(</syntax>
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
      <type color="0x2" id="0xe465666a92c6d15d">undefined1</type>
      <syntax> </syntax>
      <variable color="0x6">param_2</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000002">
      <type color="0x2" id="0xe465666a92c6d15d">undefined1</type>
      <syntax> </syntax>
      <variable color="0x6">param_3</variable>
    </vardecl>
    <syntax></syntax>
    <syntax close="152">)</syntax>
  </funcproto>
  <break indent="0"/>
  <syntax></syntax>
  <break indent="0"/>
  <syntax>{</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000010">
    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
    <syntax> </syntax>
    <variable color="0x4">iVar1</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000011">
    <type color="0x2">BADSPACEBASE</type>
    <syntax> </syntax>
    <op>*</op>
    <syntax></syntax>
    <variable color="0x4">in_RSP</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000012">
    <type color="0x2" id="0xf56e6b6d9089e9a9">undefined1</type>
    <syntax> </syntax>
    <op>*</op>
    <syntax></syntax>
    <variable color="0x4">pxVar2</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000000e">
    <type color="0x2" id="0xe465666a92c6d15d">undefined1</type>
    <syntax> </syntax>
    <variable color="0x4">local_e8</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x400000000000000f">
    <type color="0x2" id="0xe465666a6c6d2ffd">undefined8</type>
    <syntax> </syntax>
    <variable color="0x4">local_28</variable>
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
      <syntax open="174">(</syntax>
      <syntax></syntax>
      <variable color="0x5" varref="0x40e" opref="0x3">-1</variable>
      <syntax> </syntax>
      <op opref="0x3">&lt;</op>
      <syntax> </syntax>
      <variable color="0x6" varref="0x17f" opref="0x3">param_1</variable>
      <syntax></syntax>
      <syntax close="174">)</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="1">
        <break indent="4"/>
        <statement opref="0x1c">
          <variable color="0x4" varref="0x4c" opref="0x1c">iVar1</variable>
          <syntax> </syntax>
          <op opref="0x1c">=</op>
          <syntax> </syntax>
          <syntax open="181">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xc000fe2ec2902193">int8</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="181">)</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x17f" opref="0x1c">param_1</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x15e">
          <variable color="0x4" varref="0x57" opref="0x15e">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x15e">=</op>
          <syntax> </syntax>
          <op opref="0x15e">&amp;</op>
          <syntax></syntax>
          <variable color="0x4" opref="0x15e">local_e8</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x22">
          <funcname color="0x3" opref="0x22">FUN_14132745c</funcname>
          <syntax></syntax>
          <syntax open="188">(</syntax>
          <syntax></syntax>
          <op opref="0x15d">&amp;</op>
          <syntax></syntax>
          <variable color="0x4" opref="0x15d">local_28</variable>
          <syntax></syntax>
          <syntax close="188">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x26">
          <funcname color="0x3" opref="0x26">FUN_14015dcec</funcname>
          <syntax></syntax>
          <syntax open="192">(</syntax>
          <syntax></syntax>
          <syntax open="194">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xe66a92387aa32f8f">undefined1 *</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="194">)</syntax>
          <syntax></syntax>
          <syntax open="196">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1dc" opref="0x23">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x23">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x330" opref="0x23">0x80</variable>
          <syntax></syntax>
          <syntax close="196">)</syntax>
          <syntax></syntax>
          <syntax close="192">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x2a">
          <funcname color="0x3" opref="0x2a">FUN_14015dd88</funcname>
          <syntax></syntax>
          <syntax open="199">(</syntax>
          <syntax></syntax>
          <syntax open="201">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xe66a92387aa32f8f">undefined1 *</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="201">)</syntax>
          <syntax></syntax>
          <syntax open="203">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1df" opref="0x27">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x27">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x335" opref="0x27">0xb8</variable>
          <syntax></syntax>
          <syntax close="203">)</syntax>
          <syntax></syntax>
          <syntax close="199">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x30">
          <op opref="0x30">*</op>
          <syntax></syntax>
          <syntax open="208">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xf56e6b6d6e221707">undefined4</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="208">)</syntax>
          <syntax></syntax>
          <syntax open="211">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1e2" opref="0x2b">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x2b">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x33a" opref="0x2b">0x118</variable>
          <syntax></syntax>
          <syntax close="211">)</syntax>
          <syntax> </syntax>
          <op opref="0x30">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x33c" opref="0x30">0</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x3c">
          <variable color="0x4" varref="0x1e2" opref="0x3a">pxVar2</variable>
          <syntax></syntax>
          <syntax open="215">[</syntax>
          <syntax></syntax>
          <variable color="0x5" varref="0x33d" opref="0x3a">0x58</variable>
          <syntax></syntax>
          <syntax close="215">]</syntax>
          <syntax> </syntax>
          <op opref="0x3c">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x33e" opref="0x3c">0</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x3f">
          <variable color="0x4" varref="0x1e2" opref="0x3d">pxVar2</variable>
          <syntax></syntax>
          <syntax open="219">[</syntax>
          <syntax></syntax>
          <variable color="0x5" varref="0x33f" opref="0x3d">0x50</variable>
          <syntax></syntax>
          <syntax close="219">]</syntax>
          <syntax> </syntax>
          <op opref="0x3f">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x340" opref="0x3f">0</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x45">
          <op opref="0x45">*</op>
          <syntax></syntax>
          <syntax open="224">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xf56e6b6d6e221707">undefined4</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="224">)</syntax>
          <syntax></syntax>
          <syntax open="227">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1e2" opref="0x40">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x40">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x341" opref="0x40">0x48</variable>
          <syntax></syntax>
          <syntax close="227">)</syntax>
          <syntax> </syntax>
          <op opref="0x45">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x343" opref="0x45">0xffffffff</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x51">
          <op opref="0x51">*</op>
          <syntax></syntax>
          <syntax open="232">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xf56e6b6d6e221707">undefined4</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="232">)</syntax>
          <syntax></syntax>
          <syntax open="235">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1e2" opref="0x4f">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x4f">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x344" opref="0x4f">0x40</variable>
          <syntax></syntax>
          <syntax close="235">)</syntax>
          <syntax> </syntax>
          <op opref="0x51">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x345" opref="0x51">0xbba125b</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x60">
          <op opref="0x60">*</op>
          <syntax></syntax>
          <syntax open="240">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xf56e6b6d6e22171b">undefined8</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="240">)</syntax>
          <syntax></syntax>
          <syntax open="243">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1e2" opref="0x5e">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x5e">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x347" opref="0x5e">0x68</variable>
          <syntax></syntax>
          <syntax close="243">)</syntax>
          <syntax> </syntax>
          <op opref="0x60">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x348" opref="0x60">0x1418f10b8</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x66">
          <op opref="0x66">*</op>
          <syntax></syntax>
          <syntax open="248">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xf56e6b6d9089e9a9">undefined1</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="248">)</syntax>
          <syntax></syntax>
          <syntax open="252">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1e2" opref="0x64">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x64">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x34a" opref="0x64">0x38</variable>
          <syntax></syntax>
          <syntax close="252">)</syntax>
          <syntax> </syntax>
          <op opref="0x66">=</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x1e2" opref="0x61">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x61">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x349" opref="0x61">0x118</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x6c">
          <op opref="0x6c">*</op>
          <syntax></syntax>
          <syntax open="258">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xf56e6b6d9089e9a9">undefined1</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="258">)</syntax>
          <syntax></syntax>
          <syntax open="262">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1e2" opref="0x6a">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x6a">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x34c" opref="0x6a">0x30</variable>
          <syntax></syntax>
          <syntax close="262">)</syntax>
          <syntax> </syntax>
          <op opref="0x6c">=</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x1e2" opref="0x67">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x67">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x34b" opref="0x67">0x68</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x6f">
          <op opref="0x6f">*</op>
          <syntax></syntax>
          <syntax open="268">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xc000fe2ec2902193">int8</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="268">)</syntax>
          <syntax></syntax>
          <syntax open="271">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1e2" opref="0x6d">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x6d">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x34d" opref="0x6d">0xe8</variable>
          <syntax></syntax>
          <syntax close="271">)</syntax>
          <syntax> </syntax>
          <op opref="0x6f">=</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x1d0" opref="0x6f">iVar1</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x72">
          <variable color="0x4" varref="0x1e2" opref="0x70">pxVar2</variable>
          <syntax></syntax>
          <syntax open="275">[</syntax>
          <syntax></syntax>
          <variable color="0x5" varref="0x34e" opref="0x70">0xf8</variable>
          <syntax></syntax>
          <syntax close="275">]</syntax>
          <syntax> </syntax>
          <op opref="0x72">=</op>
          <syntax> </syntax>
          <variable color="0x6" varref="0x351" opref="0x72">param_2</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x75">
          <variable color="0x4" varref="0x1e2" opref="0x73">pxVar2</variable>
          <syntax></syntax>
          <syntax open="279">[</syntax>
          <syntax></syntax>
          <variable color="0x5" varref="0x353" opref="0x73">0x28</variable>
          <syntax></syntax>
          <syntax close="279">]</syntax>
          <syntax> </syntax>
          <op opref="0x75">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x354" opref="0x75">0</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x77">
          <syntax color="0x7">rage</syntax>
          <syntax></syntax>
          <op>::</op>
          <syntax></syntax>
          <syntax color="0x7">fwEvent</syntax>
          <syntax></syntax>
          <op>::</op>
          <syntax></syntax>
          <funcname color="0x3" opref="0x77">~fwEvent</funcname>
          <syntax></syntax>
          <syntax open="284">(</syntax>
          <syntax></syntax>
          <syntax close="284">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x7b">
          <funcname color="0x3" opref="0x7b">FUN_1413290b8</funcname>
          <syntax></syntax>
          <syntax open="287">(</syntax>
          <syntax></syntax>
          <syntax open="289">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xc2db9e60936e0d9f">MetricSpentOnBankInterest_vftable *</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="289">)</syntax>
          <syntax></syntax>
          <syntax open="291">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x1e5" opref="0x78">pxVar2</variable>
          <syntax> </syntax>
          <op opref="0x78">+</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x35b" opref="0x78">0x68</variable>
          <syntax></syntax>
          <syntax close="291">)</syntax>
          <syntax></syntax>
          <syntax close="287">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
    </block>
    <block blockref="2">
      <break indent="2"/>
      <statement opref="0x8b">
        <op color="0x0" opref="0x8b">return</op>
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

