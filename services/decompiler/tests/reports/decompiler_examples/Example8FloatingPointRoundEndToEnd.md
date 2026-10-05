# Real-Binary Decompiler Function Report

> Complete machine-code fixtures passed through the compiled x86-64 SLEIGH language and native decompiler. This report preserves the decoder input, low P-Code, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `Example8FloatingPointRoundEndToEnd`
- **Input format:** bounded function bytes; mapped SLEIGH read-ahead padding is excluded
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; input bytes, decoded addresses, and low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## Example8FloatingPointRoundEndToEnd

> Example 8: the floating-point rounding helper and global constant access.

### Overview

| Fact | Value |
| --- | --- |
| Function | `Example8FloatingPointRoundEndToEnd` |
| Entry | `0x0000000141500d88` |
| Function interval (end exclusive) | `[0x0000000141500d88, 0x0000000141500dcf)` |
| Input size | 71 bytes |
| Decoded instructions | 21 |
| SLEIGH P-Code operations | 77 |
| Native SSA operations / Varnodes | 28 / 40 |
| CFG blocks | 4 |
| Decoder context | addrsize=2, opsize=1, rexprefix=0, longMode=1 |
| C output size | 505 characters |

### INPUT

#### Decoder and bounded function image

- **Processor language:** `x86-64.sla`
- **SLEIGH context:** addrsize=2, opsize=1, rexprefix=0, longMode=1
- **Code entry:** `0x0000000141500d88`
- **Mapped input bytes:** 71 (the function's bounded range)

### Exact function bytes

The bytes below are the bounded function image supplied to the decoder; read-ahead padding is excluded.

0x0000000141500d88  48 8b 41 10 4c 8b c1 f3 0f 10 08 f3 0f 58 0d 41
0x0000000141500d98  c8 33 00 f3 0f 2c d1 81 fa 00 00 00 80 74 1e 66
0x0000000141500da8  0f 6e c2 0f 5b c0 0f 2e c1 74 12 0f 14 c9 0f 50
0x0000000141500db8  c1 83 e0 01 2b d0 66 0f 6e ca 0f 5b c9 49 8b 00
0x0000000141500dc8  f3 0f 2c c9 89 08 c3

### SLEIGH assembly listing

| Address | Length | Bytes | Instruction | Low P-Code ops | Flow |
| --- | ---: | --- | --- | ---: | --- |
| `0x0000000141500d88` | 4 | `48 8b 41 10` | `MOV RAX,qword ptr [RCX + 0x10]` | 3 | sequential |
| `0x0000000141500d8c` | 3 | `4c 8b c1` | `MOV R8,RCX` | 1 | sequential |
| `0x0000000141500d8f` | 4 | `f3 0f 10 08` | `MOVSS XMM1, dword ptr [RAX]` | 5 | sequential |
| `0x0000000141500d93` | 8 | `f3 0f 58 0d 41 c8 33 00` | `ADDSS XMM1, dword ptr [0x14183d5dc]` | 1 | sequential |
| `0x0000000141500d9b` | 4 | `f3 0f 2c d1` | `CVTTSS2SI EDX, XMM1` | 2 | sequential |
| `0x0000000141500d9f` | 6 | `81 fa 00 00 00 80` | `CMP EDX,0x80000000` | 10 | sequential |
| `0x0000000141500da5` | 2 | `74 1e` | `JZ 0x141500dc5` | 1 | conditional branch → 0x0000000141500dc5 |
| `0x0000000141500da7` | 4 | `66 0f 6e c2` | `MOVD XMM0, EDX` | 1 | sequential |
| `0x0000000141500dab` | 3 | `0f 5b c0` | `CVTDQ2PS XMM0, XMM0` | 4 | sequential |
| `0x0000000141500dae` | 3 | `0f 2e c1` | `UCOMISS XMM0, XMM1` | 10 | sequential |
| `0x0000000141500db1` | 2 | `74 12` | `JZ 0x141500dc5` | 1 | conditional branch → 0x0000000141500dc5 |
| `0x0000000141500db3` | 3 | `0f 14 c9` | `UNPCKLPS XMM1, XMM1` | 3 | sequential |
| `0x0000000141500db6` | 3 | `0f 50 c1` | `MOVMSKPS EAX, XMM1` | 1 | sequential |
| `0x0000000141500db9` | 3 | `83 e0 01` | `AND EAX,0x1` | 10 | sequential |
| `0x0000000141500dbc` | 2 | `2b d0` | `SUB EDX,EAX` | 10 | sequential |
| `0x0000000141500dbe` | 4 | `66 0f 6e ca` | `MOVD XMM1, EDX` | 1 | sequential |
| `0x0000000141500dc2` | 3 | `0f 5b c9` | `CVTDQ2PS XMM1, XMM1` | 4 | sequential |
| `0x0000000141500dc5` | 3 | `49 8b 00` | `MOV RAX,qword ptr [R8]` | 2 | sequential |
| `0x0000000141500dc8` | 4 | `f3 0f 2c c9` | `CVTTSS2SI ECX, XMM1` | 2 | sequential |
| `0x0000000141500dcc` | 2 | `89 08` | `MOV dword ptr [RAX],ECX` | 2 | sequential |
| `0x0000000141500dce` | 1 | `c3` | `RET` | 3 | return; terminal |

### Function prototype

_No prototype provider was attached._

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| _none_ |  |  |  |  |

## Low P-Code (SLEIGH output)

This is the complete low-level P-Code materialized from the supplied instruction bytes before native high-level analysis.

```text
0
Basic Block 0 0x000141500d88-0x000141500da5
0x000141500d88:0:	u0x00008f00(0x000141500d88:0) = RCX(free) + #0x10
0x000141500d88:1:	u0x00023e00(0x000141500d88:1) = *(ram,u0x00008f00(free))
0x000141500d88:2:	RAX(0x000141500d88:2) = u0x00023e00(free)
0x000141500d8c:3:	R8(0x000141500d8c:3) = RCX(free)
0x000141500d8f:4:	u0x0000d400:4(0x000141500d8f:4) = *(ram,RAX(free))
0x000141500d8f:5:	%0x00001240:4(0x000141500d8f:5) = u0x0000d400:4(free)
0x000141500d8f:6:	%0x00001244:4(0x000141500d8f:6) = #0x0:4
0x000141500d8f:7:	%0x00001248:4(0x000141500d8f:7) = #0x0:4
0x000141500d8f:8:	%0x0000124c:4(0x000141500d8f:8) = #0x0:4
0x000141500d93:9:	%0x00001240:4(0x000141500d93:9) = %0x00001240:4(free) f+ r0x00014183d5dc:4(free)
0x000141500d9b:a:	RDX:4(0x000141500d9b:a) = TRUNC(%0x00001240:4(free))
0x000141500d9b:b:	RDX(0x000141500d9b:b) = ZEXT48(RDX:4(free))
0x000141500d9f:c:	u0x00078200:4(0x000141500d9f:c) = RDX:4(free)
0x000141500d9f:d:	%0x00000200:1(0x000141500d9f:d) = u0x00078200:4(free) < #0x80000000:4
0x000141500d9f:e:	%0x0000020b:1(0x000141500d9f:e) = SBORROW4(u0x00078200:4(free),#0x80000000:4)
0x000141500d9f:f:	u0x00078400:4(0x000141500d9f:f) = u0x00078200:4(free) - #0x80000000:4
0x000141500d9f:10:	%0x00000207:1(0x000141500d9f:10) = u0x00078400:4(free) s< #0x0:4
0x000141500d9f:11:	%0x00000206:1(0x000141500d9f:11) = u0x00078400:4(free) == #0x0:4
0x000141500d9f:12:	u0x00058300:4(0x000141500d9f:12) = u0x00078400:4(free) & #0xff:4
0x000141500d9f:13:	u0x00058400:1(0x000141500d9f:13) = POPCOUNT(u0x00058300:4(free))
0x000141500d9f:14:	u0x00058500:1(0x000141500d9f:14) = u0x00058400:1(free) & #0x1:1
0x000141500d9f:15:	%0x00000202:1(0x000141500d9f:15) = u0x00058500:1(free) == #0x0:1
0x000141500da5:16:	goto Block_0:0x000141500dc5 if (%0x00000206:1(free) != 0) else Block_0:0x000141500da7
Basic Block 0 0x000141500da7-0x000141500db1
0x000141500da7:17:	%0x00001200:10(0x000141500da7:17) = ZEXT416(RDX:4(free))
0x000141500dab:18:	%0x00001200:4(0x000141500dab:18) = INT2FLOAT(%0x00001200:4(free))
0x000141500dab:19:	%0x00001204:4(0x000141500dab:19) = INT2FLOAT(%0x00001204:4(free))
0x000141500dab:1a:	%0x00001208:4(0x000141500dab:1a) = INT2FLOAT(%0x00001208:4(free))
0x000141500dab:1b:	%0x0000120c:4(0x000141500dab:1b) = INT2FLOAT(%0x0000120c:4(free))
0x000141500dae:1c:	u0x0005ea00:1(0x000141500dae:1c) = NAN(%0x00001200:4(free))
0x000141500dae:1d:	u0x0005eb00:1(0x000141500dae:1d) = NAN(%0x00001240:4(free))
0x000141500dae:1e:	%0x00000202:1(0x000141500dae:1e) = u0x0005ea00:1(free) || u0x0005eb00:1(free)
0x000141500dae:1f:	u0x0005ed00:1(0x000141500dae:1f) = %0x00001200:4(free) f== %0x00001240:4(free)
0x000141500dae:20:	%0x00000206:1(0x000141500dae:20) = %0x00000202:1(free) | u0x0005ed00:1(free)
0x000141500dae:21:	u0x0005ef00:1(0x000141500dae:21) = %0x00001200:4(free) f< %0x00001240:4(free)
0x000141500dae:22:	%0x00000200:1(0x000141500dae:22) = %0x00000202:1(free) | u0x0005ef00:1(free)
0x000141500dae:23:	%0x0000020b:1(0x000141500dae:23) = #0x0:1
0x000141500dae:24:	%0x00000204:1(0x000141500dae:24) = #0x0:1
0x000141500dae:25:	%0x00000207:1(0x000141500dae:25) = #0x0:1
0x000141500db1:26:	goto Block_0:0x000141500dc5 if (%0x00000206:1(free) != 0) else Block_0:0x000141500db3
Basic Block 0 0x000141500db3-0x000141500dc2
0x000141500db3:27:	%0x00001248:4(0x000141500db3:27) = %0x00001244:4(free)
0x000141500db3:28:	%0x0000124c:4(0x000141500db3:28) = %0x00001244:4(free)
0x000141500db3:29:	%0x00001244:4(0x000141500db3:29) = %0x00001240:4(free)
0x000141500db6:2a:	RAX:4(0x000141500db6:2a) = userop_162(RAX:4(free),%0x00001240:10(free))
0x000141500db9:2b:	%0x00000200:1(0x000141500db9:2b) = #0x0:1
0x000141500db9:2c:	%0x0000020b:1(0x000141500db9:2c) = #0x0:1
0x000141500db9:2d:	RAX:4(0x000141500db9:2d) = RAX:4(free) & #0x1:4
0x000141500db9:2e:	RAX(0x000141500db9:2e) = ZEXT48(RAX:4(free))
0x000141500db9:2f:	%0x00000207:1(0x000141500db9:2f) = RAX:4(free) s< #0x0:4
0x000141500db9:30:	%0x00000206:1(0x000141500db9:30) = RAX:4(free) == #0x0:4
0x000141500db9:31:	u0x00058300:4(0x000141500db9:31) = RAX:4(free) & #0xff:4
0x000141500db9:32:	u0x00058400:1(0x000141500db9:32) = POPCOUNT(u0x00058300:4(free))
0x000141500db9:33:	u0x00058500:1(0x000141500db9:33) = u0x00058400:1(free) & #0x1:1
0x000141500db9:34:	%0x00000202:1(0x000141500db9:34) = u0x00058500:1(free) == #0x0:1
0x000141500dbc:35:	%0x00000200:1(0x000141500dbc:35) = RDX:4(free) < RAX:4(free)
0x000141500dbc:36:	%0x0000020b:1(0x000141500dbc:36) = SBORROW4(RDX:4(free),RAX:4(free))
0x000141500dbc:37:	RDX:4(0x000141500dbc:37) = RDX:4(free) - RAX:4(free)
0x000141500dbc:38:	RDX(0x000141500dbc:38) = ZEXT48(RDX:4(free))
0x000141500dbc:39:	%0x00000207:1(0x000141500dbc:39) = RDX:4(free) s< #0x0:4
0x000141500dbc:3a:	%0x00000206:1(0x000141500dbc:3a) = RDX:4(free) == #0x0:4
0x000141500dbc:3b:	u0x00058300:4(0x000141500dbc:3b) = RDX:4(free) & #0xff:4
0x000141500dbc:3c:	u0x00058400:1(0x000141500dbc:3c) = POPCOUNT(u0x00058300:4(free))
0x000141500dbc:3d:	u0x00058500:1(0x000141500dbc:3d) = u0x00058400:1(free) & #0x1:1
0x000141500dbc:3e:	%0x00000202:1(0x000141500dbc:3e) = u0x00058500:1(free) == #0x0:1
0x000141500dbe:3f:	%0x00001240:10(0x000141500dbe:3f) = ZEXT416(RDX:4(free))
0x000141500dc2:40:	%0x00001240:4(0x000141500dc2:40) = INT2FLOAT(%0x00001240:4(free))
0x000141500dc2:41:	%0x00001244:4(0x000141500dc2:41) = INT2FLOAT(%0x00001244:4(free))
0x000141500dc2:42:	%0x00001248:4(0x000141500dc2:42) = INT2FLOAT(%0x00001248:4(free))
0x000141500dc2:43:	%0x0000124c:4(0x000141500dc2:43) = INT2FLOAT(%0x0000124c:4(free))
Basic Block 0 0x000141500dc5-0x000141500dce
0x000141500dc5:44:	u0x00023e00(0x000141500dc5:44) = *(ram,R8(free))
0x000141500dc5:45:	RAX(0x000141500dc5:45) = u0x00023e00(free)
0x000141500dc8:46:	RCX:4(0x000141500dc8:46) = TRUNC(%0x00001240:4(free))
0x000141500dc8:47:	RCX(0x000141500dc8:47) = ZEXT48(RCX:4(free))
0x000141500dcc:48:	u0x0000d400:4(0x000141500dcc:48) = RCX:4(free)
0x000141500dcc:49:	*(ram,RAX(free)) = u0x0000d400:4(free)
0x000141500dce:4a:	%0x00000288(0x000141500dce:4a) = *(ram,RSP(free))
0x000141500dce:4b:	RSP(0x000141500dce:4b) = RSP(free) + #0x8
0x000141500dce:4c:	return(%0x00000288(free))
```

## Control-Flow Graph

### Control-flow graph

The diagram groups the SLEIGH instruction stream into basic blocks and uses decoded direct branch targets. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000141500d88–0x0000000141500da6 · 7 instructions&lt;br/&gt;JZ 0x141500dc5"]
  bb_1["B1 · 0x0000000141500da7–0x0000000141500db2 · 4 instructions&lt;br/&gt;JZ 0x141500dc5"]
  bb_2["B2 · 0x0000000141500db3–0x0000000141500dc4 · 6 instructions&lt;br/&gt;CVTDQ2PS XMM1, XMM1"]
  bb_3["B3 · 0x0000000141500dc5–0x0000000141500dce · 4 instructions&lt;br/&gt;RET"]
  bb_0 -->|taken| bb_3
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
| B0 | `0x0000000141500d88–0x0000000141500da6` | 7 | `JZ 0x141500dc5` | B3 (taken), B1 (fall-through) |
| B1 | `0x0000000141500da7–0x0000000141500db2` | 4 | `JZ 0x141500dc5` | B3 (taken), B2 (fall-through) |
| B2 | `0x0000000141500db3–0x0000000141500dc4` | 6 | `CVTDQ2PS XMM1, XMM1` | B3 (next) |
| B3 | `0x0000000141500dc5–0x0000000141500dce` | 4 | `RET` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  List block 0
    If block 0
      Condition block(&&) 0
        Basic Block 0 0x000141500d88-0x000141500da5
        Basic Block 1 0x000141500da7-0x000141500db1
      Basic Block 2 0x000141500db3-0x000141500dc2
    Basic Block 3 0x000141500dc5-0x000141500dce
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000141500d88"]
  high_block_1["High block 1 · 0x0000000141500da7"]
  high_block_2["High block 2 · 0x0000000141500db3"]
  high_block_3["High block 3 · 0x0000000141500dc5"]
  high_block_0 -->|"out 0 / in 0"| high_block_3
  high_block_0 -->|"out 1 / in 0"| high_block_1
  high_block_1 -->|"out 0 / in 1"| high_block_3
  high_block_1 -->|"out 1 / in 0"| high_block_2
  high_block_2 -->|"out 0 / in 2"| high_block_3
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `ram` | `0x0000000141500d88` |
| 1 | `ram` | `0x0000000141500da7` |
| 2 | `ram` | `0x0000000141500db3` |
| 3 | `ram` | `0x0000000141500dc5` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 3 | 0 | 0 | _none_ |
| 0 | 1 | 1 | 0 | _none_ |
| 1 | 3 | 0 | 1 | _none_ |
| 1 | 2 | 1 | 0 | _none_ |
| 2 | 3 | 0 | 2 | _none_ |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_0["v0 · unique:0x0000000000008f00 · 8 bytes"]
  vn_3["v3 · unique:0x0000000000023e00 · 8 bytes"]
  vn_4["v4 · const:native_object_1 · 8 bytes"]
  vn_10["v10 · unique:0x000000000000d400 · 4 bytes"]
  vn_11["v11 · const:native_object_1 · 8 bytes"]
  vn_21["v21 · register:0x0000000000001240 · 4 bytes · axVar3"]
  vn_24["v24 · register:0x0000000000000010 · 4 bytes · iVar2"]
  vn_42["v42 · register:0x0000000000000206 · 1 bytes"]
  vn_56["v56 · ram:0x0000000141500dc5 · 1 bytes"]
  vn_60["v60 · register:0x0000000000001200 · 4 bytes"]
  vn_75["v75 · unique:0x000000000005ed00 · 1 bytes"]
  vn_93["v93 · ram:0x0000000141500dc5 · 1 bytes"]
  vn_101["v101 · register:0x0000000000000000 · 4 bytes · uVar1"]
  vn_102["v102 · const:0x00000000000000a2 · 4 bytes"]
  vn_103["v103 · register:0x0000000000000000 · 4 bytes"]
  vn_109["v109 · register:0x0000000000000000 · 4 bytes"]
  vn_111["v111 · const:0x0000000000000001 · 4 bytes"]
  vn_137["v137 · register:0x0000000000000010 · 4 bytes"]
  vn_161["v161 · register:0x0000000000001240 · 4 bytes · axVar3"]
  vn_169["v169 · unique:0x0000000000023e00 · 8 bytes"]
  vn_170["v170 · const:native_object_1 · 8 bytes"]
  vn_174["v174 · register:0x0000000000000008 · 4 bytes"]
  vn_180["v180 · const:native_object_1 · 8 bytes"]
  vn_190["v190 · const:0x0000000000000000 · 8 bytes"]
  vn_191["v191 · ram:0x000000014183d5dc · 4 bytes · DAT_14183d5dc"]
  vn_194["v194 · const:0x0000000000000000 · 8 bytes"]
  vn_384["v384 · register:0x0000000000001240 · 8 bytes · axVar3"]
  vn_385["v385 · register:0x0000000000001240 · 16 bytes · axVar3"]
  vn_462["v462 · register:0x0000000000000008 · 8 bytes · param_1"]
  vn_464["v464 · ram:0x000000014183d5dc · 4 bytes · DAT_14183d5dc"]
  vn_499["v499 · const:0x0000000080000000 · 4 bytes"]
  vn_586["v586 · register:0x0000000000001240 · 4 bytes · axVar3"]
  vn_587["v587 · const:0x0000000000000002 · 8 bytes"]
  vn_588["v588 · const:0x0000000000000008 · 8 bytes"]
  vn_591["v591 · register:0x0000000000001248 · 8 bytes · axVar3"]
  vn_592["v592 · const:0x0000000000000000 · 8 bytes"]
  vn_593["v593 · register:0x0000000000001244 · 4 bytes · axVar3"]
  vn_594["v594 · unique:0x0000000010000034 · 8 bytes"]
  vn_595["v595 · unique:0x000000001000003c · 4 bytes"]
  vn_596["v596 · unique:0x0000000010000040 · 8 bytes"]
  op_1{"op 1 · load · 0x0000000141500d88"}
  vn_4 -->|in 0| op_1
  vn_0 -->|in 1| op_1
  op_1 -->|out| vn_594
  op_4{"op 4 · load · 0x0000000141500d8f"}
  vn_11 -->|in 0| op_4
  vn_3 -->|in 1| op_4
  op_4 -->|out| vn_10
  op_9{"op 9 · + · 0x0000000141500d93"}
  vn_10 -->|in 0| op_9
  vn_464 -->|in 1| op_9
  op_9 -->|out| vn_21
  op_10{"op 10 · TRUNC · 0x0000000141500d9b"}
  vn_21 -->|in 0| op_10
  op_10 -->|out| vn_24
  op_17{"op 17 · != · 0x0000000141500d9f"}
  vn_24 -->|in 0| op_17
  vn_499 -->|in 1| op_17
  op_17 -->|out| vn_42
  op_22{"op 22 · goto · 0x0000000141500da5"}
  vn_56 -->|in 0| op_22
  vn_42 -->|in 1| op_22
  op_24{"op 24 · INT2FLOAT · 0x0000000141500dab"}
  vn_24 -->|in 0| op_24
  op_24 -->|out| vn_60
  op_31{"op 31 · != · 0x0000000141500dae"}
  vn_60 -->|in 0| op_31
  vn_21 -->|in 1| op_31
  op_31 -->|out| vn_75
  op_38{"op 38 · goto · 0x0000000141500db1"}
  vn_93 -->|in 0| op_38
  vn_75 -->|in 1| op_38
  op_42{"op 42 · syscall · 0x0000000141500db6"}
  vn_102 -->|in 0| op_42
  vn_103 -->|in 1| op_42
  vn_385 -->|in 2| op_42
  op_42 -->|out| vn_101
  op_45{"op 45 · &amp; · 0x0000000141500db9"}
  vn_101 -->|in 0| op_45
  vn_111 -->|in 1| op_45
  op_45 -->|out| vn_109
  op_55{"op 55 · - · 0x0000000141500dbc"}
  vn_24 -->|in 0| op_55
  vn_109 -->|in 1| op_55
  op_55 -->|out| vn_137
  op_64{"op 64 · INT2FLOAT · 0x0000000141500dc2"}
  vn_595 -->|in 0| op_64
  op_64 -->|out| vn_161
  op_68{"op 68 · load · 0x0000000141500dc5"}
  vn_170 -->|in 0| op_68
  vn_462 -->|in 1| op_68
  op_68 -->|out| vn_596
  op_70{"op 70 · TRUNC · 0x0000000141500dc8"}
  vn_586 -->|in 0| op_70
  op_70 -->|out| vn_174
  op_73{"op 73 · store · 0x0000000141500dcc"}
  vn_180 -->|in 0| op_73
  vn_169 -->|in 1| op_73
  vn_174 -->|in 2| op_73
  op_76{"op 76 · return · 0x0000000141500dce"}
  vn_190 -->|in 0| op_76
  op_77{"op 77 · copy · 0x0000000141500dce"}
  vn_464 -->|in 0| op_77
  op_77 -->|out| vn_191
  op_78{"op 78 · SUB · 0x0000000141500db6"}
  vn_3 -->|in 0| op_78
  vn_194 -->|in 1| op_78
  op_78 -->|out| vn_103
  op_163{"op 163 · CONCAT · 0x0000000141500db3"}
  vn_593 -->|in 0| op_163
  vn_21 -->|in 1| op_163
  op_163 -->|out| vn_384
  op_164{"op 164 · CONCAT · 0x0000000141500db3"}
  vn_591 -->|in 0| op_164
  vn_384 -->|in 1| op_164
  op_164 -->|out| vn_385
  op_212{"op 212 · MULTIEQUAL · 0x0000000141500dc5"}
  vn_21 -->|in 0| op_212
  vn_21 -->|in 1| op_212
  vn_161 -->|in 2| op_212
  op_212 -->|out| vn_586
  op_213{"op 213 · + · 0x0000000141500d88"}
  vn_462 -->|in 0| op_213
  vn_587 -->|in 1| op_213
  vn_588 -->|in 2| op_213
  op_213 -->|out| vn_0
  op_214{"op 214 · copy · 0x0000000141500db3"}
  vn_592 -->|in 0| op_214
  op_214 -->|out| vn_591
  op_215{"op 215 · copy · 0x0000000141500db3"}
  vn_21 -->|in 0| op_215
  op_215 -->|out| vn_593
  op_216{"op 216 · (cast) · 0x0000000141500d88"}
  vn_594 -->|in 0| op_216
  op_216 -->|out| vn_3
  op_217{"op 217 · (cast) · 0x0000000141500dc2"}
  vn_137 -->|in 0| op_217
  op_217 -->|out| vn_595
  op_218{"op 218 · (cast) · 0x0000000141500dc5"}
  vn_596 -->|in 0| op_218
  op_218 -->|out| vn_169
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_3 varnode
  class vn_4 varnode
  class vn_10 varnode
  class vn_11 varnode
  class vn_21 varnode
  class vn_24 varnode
  class vn_42 varnode
  class vn_56 varnode
  class vn_60 varnode
  class vn_75 varnode
  class vn_93 varnode
  class vn_101 varnode
  class vn_102 varnode
  class vn_103 varnode
  class vn_109 varnode
  class vn_111 varnode
  class vn_137 varnode
  class vn_161 varnode
  class vn_169 varnode
  class vn_170 varnode
  class vn_174 varnode
  class vn_180 varnode
  class vn_190 varnode
  class vn_191 varnode
  class vn_194 varnode
  class vn_384 varnode
  class vn_385 varnode
  class vn_462 varnode
  class vn_464 varnode
  class vn_499 varnode
  class vn_586 varnode
  class vn_587 varnode
  class vn_588 varnode
  class vn_591 varnode
  class vn_592 varnode
  class vn_593 varnode
  class vn_594 varnode
  class vn_595 varnode
  class vn_596 varnode
  class op_1 operation
  class op_4 operation
  class op_9 operation
  class op_10 operation
  class op_17 operation
  class op_22 operation
  class op_24 operation
  class op_31 operation
  class op_38 operation
  class op_42 operation
  class op_45 operation
  class op_55 operation
  class op_64 operation
  class op_68 operation
  class op_70 operation
  class op_73 operation
  class op_76 operation
  class op_77 operation
  class op_78 operation
  class op_163 operation
  class op_164 operation
  class op_212 operation
  class op_213 operation
  class op_214 operation
  class op_215 operation
  class op_216 operation
  class op_217 operation
  class op_218 operation
```

- **Operations:** 28
- **Varnodes:** 40

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 1 | `0x0000000141500d88` | `load` | 0 | v4, v0 | v594 |
| 4 | `0x0000000141500d8f` | `load` | 0 | v11, v3 | v10 |
| 9 | `0x0000000141500d93` | `+` | 0 | v10, v464 | v21 |
| 10 | `0x0000000141500d9b` | `TRUNC` | 0 | v21 | v24 |
| 17 | `0x0000000141500d9f` | `!=` | 0 | v24, v499 | v42 |
| 22 | `0x0000000141500da5` | `goto` | 0 | v56, v42 | _none_ |
| 24 | `0x0000000141500dab` | `INT2FLOAT` | 1 | v24 | v60 |
| 31 | `0x0000000141500dae` | `!=` | 1 | v60, v21 | v75 |
| 38 | `0x0000000141500db1` | `goto` | 1 | v93, v75 | _none_ |
| 42 | `0x0000000141500db6` | `syscall` | 2 | v102, v103, v385 | v101 |
| 45 | `0x0000000141500db9` | `&` | 2 | v101, v111 | v109 |
| 55 | `0x0000000141500dbc` | `-` | 2 | v24, v109 | v137 |
| 64 | `0x0000000141500dc2` | `INT2FLOAT` | 2 | v595 | v161 |
| 68 | `0x0000000141500dc5` | `load` | 3 | v170, v462 | v596 |
| 70 | `0x0000000141500dc8` | `TRUNC` | 3 | v586 | v174 |
| 73 | `0x0000000141500dcc` | `store` | 3 | v180, v169, v174 | _none_ |
| 76 | `0x0000000141500dce` | `return` | 3 | v190 | _none_ |
| 77 | `0x0000000141500dce` | `copy` | 3 | v464 | v191 |
| 78 | `0x0000000141500db6` | `SUB` | 2 | v3, v194 | v103 |
| 163 | `0x0000000141500db3` | `CONCAT` | 2 | v593, v21 | v384 |
| 164 | `0x0000000141500db3` | `CONCAT` | 2 | v591, v384 | v385 |
| 212 | `0x0000000141500dc5` | `MULTIEQUAL` | 3 | v21, v21, v161 (0<-b0/out0/in0, 1<-b1/out0/in1, 2<-b2/out0/in2) | v586 |
| 213 | `0x0000000141500d88` | `+` | 0 | v462, v587, v588 | v0 |
| 214 | `0x0000000141500db3` | `copy` | 2 | v592 | v591 |
| 215 | `0x0000000141500db3` | `copy` | 2 | v21 | v593 |
| 216 | `0x0000000141500d88` | `(cast)` | 0 | v594 | v3 |
| 217 | `0x0000000141500dc2` | `(cast)` | 2 | v137 | v595 |
| 218 | `0x0000000141500dc5` | `(cast)` | 3 | v596 | v169 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v0 | `unique:0x0000000000008f00` | 8 bytes | _temporary / unnamed_ | 213 |
| v3 | `unique:0x0000000000023e00` | 8 bytes | _temporary / unnamed_ | 216 |
| v4 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v10 | `unique:0x000000000000d400` | 4 bytes | _temporary / unnamed_ | 4 |
| v11 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v21 | `register:0x0000000000001240` | 4 bytes | axVar3 | 9 |
| v24 | `register:0x0000000000000010` | 4 bytes | iVar2 | 10 |
| v42 | `register:0x0000000000000206` | 1 bytes | _temporary / unnamed_ | 17 |
| v56 | `ram:0x0000000141500dc5` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v60 | `register:0x0000000000001200` | 4 bytes | _temporary / unnamed_ | 24 |
| v75 | `unique:0x000000000005ed00` | 1 bytes | _temporary / unnamed_ | 31 |
| v93 | `ram:0x0000000141500dc5` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v101 | `register:0x0000000000000000` | 4 bytes | uVar1 | 42 |
| v102 | `const:0x00000000000000a2` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v103 | `register:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 78 |
| v109 | `register:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 45 |
| v111 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v137 | `register:0x0000000000000010` | 4 bytes | _temporary / unnamed_ | 55 |
| v161 | `register:0x0000000000001240` | 4 bytes | axVar3 | 64 |
| v169 | `unique:0x0000000000023e00` | 8 bytes | _temporary / unnamed_ | 218 |
| v170 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v174 | `register:0x0000000000000008` | 4 bytes | _temporary / unnamed_ | 70 |
| v180 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v190 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v191 | `ram:0x000000014183d5dc` | 4 bytes | DAT_14183d5dc | 77 |
| v194 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v384 | `register:0x0000000000001240` | 8 bytes | axVar3 | 163 |
| v385 | `register:0x0000000000001240` | 16 bytes | axVar3 | 164 |
| v462 | `register:0x0000000000000008` | 8 bytes | param_1 | _input / undefined_ |
| v464 | `ram:0x000000014183d5dc` | 4 bytes | DAT_14183d5dc | _input / undefined_ |
| v499 | `const:0x0000000080000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v586 | `register:0x0000000000001240` | 4 bytes | axVar3 | 212 |
| v587 | `const:0x0000000000000002` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v588 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v591 | `register:0x0000000000001248` | 8 bytes | axVar3 | 214 |
| v592 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v593 | `register:0x0000000000001244` | 4 bytes | axVar3 | 215 |
| v594 | `unique:0x0000000010000034` | 8 bytes | _temporary / unnamed_ | 1 |
| v595 | `unique:0x000000001000003c` | 4 bytes | _temporary / unnamed_ | 217 |
| v596 | `unique:0x0000000010000040` | 8 bytes | _temporary / unnamed_ | 68 |

#### Native High P-Code listing

```text
bool = %0x00000206:1(0x000141500d9f:11) implied (consumed=0xff) (internal=<native-object-address>) (create=0x2a)
bool = u0x0005ed00:1(0x000141500dae:1f) implied (consumed=0xff) (internal=<native-object-address>) (create=0x4b)
code() = r0x000141500dc5:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x38)
code() = r0x000141500dc5:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x5d)
float4 * = u0x00023e00(0x000141500d88:d8) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3)
float4 = %0x00001200:4(0x000141500dab:18) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3c)
float4 = %0x00001240:4(0x000141500d93:9) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x15)
float4 = %0x00001240:4(0x000141500dc2:40) (consumed=0xffffffff) (internal=<native-object-address>) (create=0xa1)
float4 = %0x00001240:4(0x000141500dc5:d4) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x24a)
float4 = r0x00014183d5dc:4(0x000141500dce:4d) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0xbf)
float4 = r0x00014183d5dc:4(i) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1d0)
float4 = u0x0000d400:4(0x000141500d8f:4) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xa)
int4 * = u0x00023e00(0x000141500dc5:da) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa9)
int4 = #0x80000000:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1f3)
int4 = RAX:4(0x000141500db6:4e) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x67)
int4 = RCX:4(0x000141500dc8:46) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xae)
int4 = RDX:4(0x000141500d9b:a) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x18)
int4 = u0x1000003c:4(0x000141500dc2:d9) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x253)
int8 = #0x2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x24b)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x24c)
uint4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6f)
uint4 = RAX:4(0x000141500db6:2a) mapped (consumed=0x1) (internal=<native-object-address>) (create=0x65)
uint4 = RAX:4(0x000141500db9:2d) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6d)
uint4 = RDX:4(0x000141500dbc:37) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x89)
uint8 = %0x00001240(0x000141500db3:a3) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x180)
xunknown1 [16] = %0x00001240:10(0x000141500db3:a4) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x181)
xunknown1 [16][off=4,sz=4] = %0x00001244:4(0x000141500db3:d7) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x251)
xunknown1 [16][off=8,sz=8] = %0x00001248(0x000141500db3:d6) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x24f)
xunknown4 = #0xa2:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x66)
xunknown8 * = RCX(i) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1ce)
xunknown8 * = u0x00008f00(0x000141500d88:d5) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x0)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x250)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xbe)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc2)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xaa)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb4)
xunknown8 = u0x10000034(0x000141500d88:1) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x252)
xunknown8 = u0x10000040(0x000141500dc5:44) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x254)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

void __cdecl UndefinedFunction_141500d88(undefined8 *param_1)

{
  uint4 uVar1;
  int4 iVar2;
  undefined1 axVar3 [16];

  axVar3._0_4_ = *(float4 *)param_1[2] + DAT_14183d5dc;
  iVar2 = (int4)axVar3._0_4_;
  if ((iVar2 != -0x80000000) && ((float4)iVar2 != axVar3._0_4_)) {
    axVar3._4_4_ = axVar3._0_4_;
    axVar3._8_8_ = 0;
    uVar1 = userop_162((int4)(float4 *)param_1[2],axVar3);
    axVar3._0_4_ = (float4)(int4)(iVar2 - (uVar1 & 1));
  }
  *(int4 *)*param_1 = (int4)axVar3._0_4_;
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
bool = %0x00000206:1(0x000141500d9f:11) implied (consumed=0xff) (internal=<native-object-address>) (create=0x2a)
bool = u0x0005ed00:1(0x000141500dae:1f) implied (consumed=0xff) (internal=<native-object-address>) (create=0x4b)
code() = r0x000141500dc5:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x38)
code() = r0x000141500dc5:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x5d)
float4 * = u0x00023e00(0x000141500d88:d8) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3)
float4 = %0x00001200:4(0x000141500dab:18) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x3c)
float4 = %0x00001240:4(0x000141500d93:9) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x15)
float4 = %0x00001240:4(0x000141500dc2:40) (consumed=0xffffffff) (internal=<native-object-address>) (create=0xa1)
float4 = %0x00001240:4(0x000141500dc5:d4) (consumed=0xffffffff) (internal=<native-object-address>) (create=0x24a)
float4 = r0x00014183d5dc:4(0x000141500dce:4d) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0xbf)
float4 = r0x00014183d5dc:4(i) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1d0)
float4 = u0x0000d400:4(0x000141500d8f:4) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xa)
int4 * = u0x00023e00(0x000141500dc5:da) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa9)
int4 = #0x80000000:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x1f3)
int4 = RAX:4(0x000141500db6:4e) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x67)
int4 = RCX:4(0x000141500dc8:46) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xae)
int4 = RDX:4(0x000141500d9b:a) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x18)
int4 = u0x1000003c:4(0x000141500dc2:d9) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x253)
int8 = #0x2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x24b)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x24c)
uint4 = #0x1:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6f)
uint4 = RAX:4(0x000141500db6:2a) mapped (consumed=0x1) (internal=<native-object-address>) (create=0x65)
uint4 = RAX:4(0x000141500db9:2d) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6d)
uint4 = RDX:4(0x000141500dbc:37) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x89)
uint8 = %0x00001240(0x000141500db3:a3) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x180)
xunknown1 [16] = %0x00001240:10(0x000141500db3:a4) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x181)
xunknown1 [16][off=4,sz=4] = %0x00001244:4(0x000141500db3:d7) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x251)
xunknown1 [16][off=8,sz=8] = %0x00001248(0x000141500db3:d6) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x24f)
xunknown4 = #0xa2:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x66)
xunknown8 * = RCX(i) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1ce)
xunknown8 * = u0x00008f00(0x000141500d88:d5) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x0)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x250)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xbe)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc2)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xaa)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb4)
xunknown8 = u0x10000034(0x000141500d88:1) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x252)
xunknown8 = u0x10000040(0x000141500dc5:44) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x254)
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
| `0x0000000141500d88` | 4 bytes | 1, 213, 216 | 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 190, 191, 192, 193, 194, 195, 196, 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207, 208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223, 224, 225, 226, 227, 228, 229 |
| `0x0000000141500d8f` | 4 bytes | 4 | 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91 |
| `0x0000000141500d93` | 8 bytes | 9 | 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91 |
| `0x0000000141500d9b` | 4 bytes | 10 | 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112 |
| `0x0000000141500d9f` | 6 bytes | 17 | 122, 124, 126 |
| `0x0000000141500da5` | 2 bytes | 22 | _none_ |
| `0x0000000141500dab` | 3 bytes | 24 | 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151 |
| `0x0000000141500dae` | 3 bytes | 31 | 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151 |
| `0x0000000141500db1` | 2 bytes | 38 | 116, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151 |
| `0x0000000141500db3` | 3 bytes | 163, 164, 214, 215 | 160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170, 171, 172, 173, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186 |
| `0x0000000141500db6` | 3 bytes | 42, 78 | 190, 191, 192, 193, 194, 195, 196, 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207, 208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223, 224, 225, 226, 227, 228, 229 |
| `0x0000000141500db9` | 3 bytes | 45 | 233, 234, 235, 236, 237, 238, 239, 240, 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255, 256, 257, 258, 259, 260, 261, 262, 263, 264, 265, 266, 267, 268, 269, 270, 271, 272, 273, 274 |
| `0x0000000141500dbc` | 2 bytes | 55 | 233, 234, 235, 236, 237, 238, 239, 240, 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255, 256, 257, 258, 259, 260, 261, 262, 263, 264, 265, 266, 267, 268, 269, 270, 271, 272, 273, 274 |
| `0x0000000141500dc2` | 3 bytes | 64, 217 | 233, 234, 235, 236, 237, 238, 239, 240, 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255, 256, 257, 258, 259, 260, 261, 262, 263, 264, 265, 266, 267, 268, 269, 270, 271, 272, 273, 274 |
| `0x0000000141500dc5` | 3 bytes | 68, 212, 218 | 281, 282, 283, 284, 285, 286, 287, 288, 289, 290, 291, 292, 293, 294, 295, 296, 297, 298, 299, 300, 301, 302, 303, 304, 305, 306, 307, 308, 309, 310, 311, 312 |
| `0x0000000141500dc8` | 4 bytes | 70 | 281, 282, 283, 284, 285, 286, 287, 288, 289, 290, 291, 292, 293, 294, 295, 296, 297, 298, 299, 300, 301, 302, 303, 304, 305, 306, 307, 308, 309, 310, 311, 312 |
| `0x0000000141500dcc` | 2 bytes | 73 | 281, 282, 283, 284, 285, 286, 287, 288, 289, 290, 291, 292, 293, 294, 295, 296, 297, 298, 299, 300, 301, 302, 303, 304, 305, 306, 307, 308, 309, 310, 311, 312 |
| `0x0000000141500dce` | 1 bytes | 76, 77 | 316, 317 |

#### Debug instruction-to-C anchors

These debugger-oriented mappings associate each instruction with one source-line anchor; they are separate from the exact native Clang/P-Code provenance above.

| Machine address | Instruction length | C markup anchor | Mapping kind |
| --- | ---: | ---: | --- |
| `0x0000000141500d88` | 4 bytes | 60 | semantic |
| `0x0000000141500d8c` | 3 bytes | 60 | data flow |
| `0x0000000141500d8f` | 4 bytes | 60 | semantic |
| `0x0000000141500d93` | 8 bytes | 60 | semantic |
| `0x0000000141500d9b` | 4 bytes | 95 | semantic |
| `0x0000000141500d9f` | 6 bytes | 95 | data flow |
| `0x0000000141500da5` | 2 bytes | 95 | data flow |
| `0x0000000141500da7` | 4 bytes | 134 | data flow |
| `0x0000000141500dab` | 3 bytes | 134 | semantic |
| `0x0000000141500dae` | 3 bytes | 134 | semantic |
| `0x0000000141500db1` | 2 bytes | 134 | semantic |
| `0x0000000141500db3` | 3 bytes | 160 | semantic |
| `0x0000000141500db6` | 3 bytes | 190 | semantic |
| `0x0000000141500db9` | 3 bytes | 233 | semantic |
| `0x0000000141500dbc` | 2 bytes | 233 | semantic |
| `0x0000000141500dbe` | 4 bytes | 233 | data flow |
| `0x0000000141500dc2` | 3 bytes | 233 | semantic |
| `0x0000000141500dc5` | 3 bytes | 281 | semantic |
| `0x0000000141500dc8` | 4 bytes | 281 | semantic |
| `0x0000000141500dcc` | 2 bytes | 281 | semantic |
| `0x0000000141500dce` | 1 bytes | 316 | semantic |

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
| 11 | 3 | _none_ | funcname | UndefinedFunction_141500d88 | yes | _none_ |  | _none_ |  | _none_ |
| 12 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 13 | 3 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 14 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 15 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 16 | 15 | _none_ | type | undefined8 | yes | _none_ |  | _none_ |  | _none_ |
| 17 | 15 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 18 | 15 | _none_ | op | * | yes | _none_ |  | _none_ |  | _none_ |
| 19 | 15 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 20 | 15 | _none_ | variable | param_1 | yes | _none_ |  | _none_ |  | _none_ |
| 21 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 22 | 3 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 23 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 24 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 25 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 26 | 0 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 27 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 28 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 29 | 28 | _none_ | type | uint4 | yes | _none_ |  | _none_ |  | _none_ |
| 30 | 28 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 31 | 28 | _none_ | variable | uVar1 | yes | _none_ |  | _none_ |  | _none_ |
| 32 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 33 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 34 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 35 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 36 | 35 | _none_ | type | int4 | yes | _none_ |  | _none_ |  | _none_ |
| 37 | 35 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 38 | 35 | _none_ | variable | iVar2 | yes | _none_ |  | _none_ |  | _none_ |
| 39 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 40 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 41 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 42 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 43 | 42 | _none_ | type | undefined1 | yes | _none_ |  | _none_ |  | _none_ |
| 44 | 42 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 45 | 42 | _none_ | variable | axVar3 | yes | _none_ |  | _none_ |  | _none_ |
| 46 | 42 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 47 | 42 | _none_ | syntax | [ | yes | _none_ |  | _none_ |  | _none_ |
| 48 | 42 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 49 | 42 | _none_ | syntax | 16 | yes | _none_ |  | _none_ |  | _none_ |
| 50 | 42 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 51 | 42 | _none_ | syntax | ] | yes | _none_ |  | _none_ |  | _none_ |
| 52 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 53 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 54 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 55 | 0 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 56 | 55 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 57 | 56 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 58 | 57 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 59 | 57 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 60 | 57 | 60 | statement |  | no | 9 | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 61 | 60 | 60 | variable | axVar3 | yes | 9 | 4, 9, 213 | 21 |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 62 | 60 | 60 | syntax |  | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 63 | 60 | 60 | op | . | yes | 9 | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 64 | 60 | 60 | syntax |  | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 65 | 60 | 60 | syntax | _0_4_ | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 66 | 60 | 60 | syntax |  | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 67 | 60 | 60 | op | = | yes | 9 | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 68 | 60 | 60 | syntax |  | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 69 | 60 | 60 | op | * | yes | 4 | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 70 | 60 | 60 | syntax |  | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 71 | 60 | 60 | syntax | ( | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 72 | 60 | 60 | syntax |  | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 73 | 60 | 60 | type | float4 | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 74 | 60 | 60 | syntax |  | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 75 | 60 | 60 | op | * | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 76 | 60 | 60 | syntax |  | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 77 | 60 | 60 | syntax |  | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 78 | 60 | 60 | syntax |  | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 79 | 60 | 60 | syntax | ) | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 80 | 60 | 60 | syntax |  | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 81 | 60 | 60 | variable | param_1 | yes | 213 | 4, 9, 213 | 462 |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 82 | 60 | 60 | syntax |  | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 83 | 60 | 60 | syntax | [ | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 84 | 60 | 60 | syntax |  | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 85 | 60 | 60 | variable | 2 | yes | 213 | 4, 9, 213 | 587 |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 86 | 60 | 60 | syntax |  | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 87 | 60 | 60 | syntax | ] | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 88 | 60 | 60 | syntax |  | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 89 | 60 | 60 | op | + | yes | 9 | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 90 | 60 | 60 | syntax |  | yes | _none_ | 4, 9, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 91 | 60 | 60 | variable | DAT_14183d5dc | yes | 9 | 4, 9, 213 | 464 |  | `0x0000000141500d88`, `0x0000000141500d8f`, `0x0000000141500d93` |
| 92 | 57 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 93 | 57 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 94 | 57 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 95 | 57 | 95 | statement |  | no | 10 | 10 | _none_ |  | `0x0000000141500d9b` |
| 96 | 95 | 95 | variable | iVar2 | yes | 10 | 10 | 24 |  | `0x0000000141500d9b` |
| 97 | 95 | 95 | syntax |  | yes | _none_ | 10 | _none_ |  | `0x0000000141500d9b` |
| 98 | 95 | 95 | op | = | yes | 10 | 10 | _none_ |  | `0x0000000141500d9b` |
| 99 | 95 | 95 | syntax |  | yes | _none_ | 10 | _none_ |  | `0x0000000141500d9b` |
| 100 | 95 | 95 | syntax | ( | yes | _none_ | 10 | _none_ |  | `0x0000000141500d9b` |
| 101 | 95 | 95 | syntax |  | yes | _none_ | 10 | _none_ |  | `0x0000000141500d9b` |
| 102 | 95 | 95 | type | int4 | yes | _none_ | 10 | _none_ |  | `0x0000000141500d9b` |
| 103 | 95 | 95 | syntax |  | yes | _none_ | 10 | _none_ |  | `0x0000000141500d9b` |
| 104 | 95 | 95 | syntax |  | yes | _none_ | 10 | _none_ |  | `0x0000000141500d9b` |
| 105 | 95 | 95 | syntax |  | yes | _none_ | 10 | _none_ |  | `0x0000000141500d9b` |
| 106 | 95 | 95 | syntax | ) | yes | _none_ | 10 | _none_ |  | `0x0000000141500d9b` |
| 107 | 95 | 95 | syntax |  | yes | _none_ | 10 | _none_ |  | `0x0000000141500d9b` |
| 108 | 95 | 95 | variable | axVar3 | yes | 10 | 10 | 21 |  | `0x0000000141500d9b` |
| 109 | 95 | 95 | syntax |  | yes | _none_ | 10 | _none_ |  | `0x0000000141500d9b` |
| 110 | 95 | 95 | op | . | yes | 10 | 10 | _none_ |  | `0x0000000141500d9b` |
| 111 | 95 | 95 | syntax |  | yes | _none_ | 10 | _none_ |  | `0x0000000141500d9b` |
| 112 | 95 | 95 | syntax | _0_4_ | yes | _none_ | 10 | _none_ |  | `0x0000000141500d9b` |
| 113 | 57 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 114 | 57 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 115 | 56 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 116 | 56 | _none_ | op | if | yes | 38 | 38 | _none_ |  | `0x0000000141500db1` |
| 117 | 56 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 118 | 56 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 119 | 56 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 120 | 56 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 121 | 56 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 122 | 56 | _none_ | variable | iVar2 | yes | 17 | 17 | 24 |  | `0x0000000141500d9f` |
| 123 | 56 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 124 | 56 | _none_ | op | != | yes | 17 | 17 | _none_ |  | `0x0000000141500d9f` |
| 125 | 56 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 126 | 56 | _none_ | variable | -0x80000000 | yes | 17 | 17 | 499 |  | `0x0000000141500d9f` |
| 127 | 56 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 128 | 56 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 129 | 56 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 130 | 56 | _none_ | op | && | yes | _none_ |  | _none_ |  | _none_ |
| 131 | 56 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 132 | 56 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 133 | 56 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 134 | 56 | 134 | statement |  | no | 38 | 24, 31, 38 | _none_ |  | `0x0000000141500dab`, `0x0000000141500dae`, `0x0000000141500db1` |
| 135 | 134 | 134 | syntax | ( | yes | _none_ | 24, 31, 38 | _none_ |  | `0x0000000141500dab`, `0x0000000141500dae`, `0x0000000141500db1` |
| 136 | 134 | 134 | syntax |  | yes | _none_ | 24, 31, 38 | _none_ |  | `0x0000000141500dab`, `0x0000000141500dae`, `0x0000000141500db1` |
| 137 | 134 | 134 | type | float4 | yes | _none_ | 24, 31, 38 | _none_ |  | `0x0000000141500dab`, `0x0000000141500dae`, `0x0000000141500db1` |
| 138 | 134 | 134 | syntax |  | yes | _none_ | 24, 31, 38 | _none_ |  | `0x0000000141500dab`, `0x0000000141500dae`, `0x0000000141500db1` |
| 139 | 134 | 134 | syntax |  | yes | _none_ | 24, 31, 38 | _none_ |  | `0x0000000141500dab`, `0x0000000141500dae`, `0x0000000141500db1` |
| 140 | 134 | 134 | syntax |  | yes | _none_ | 24, 31, 38 | _none_ |  | `0x0000000141500dab`, `0x0000000141500dae`, `0x0000000141500db1` |
| 141 | 134 | 134 | syntax | ) | yes | _none_ | 24, 31, 38 | _none_ |  | `0x0000000141500dab`, `0x0000000141500dae`, `0x0000000141500db1` |
| 142 | 134 | 134 | syntax |  | yes | _none_ | 24, 31, 38 | _none_ |  | `0x0000000141500dab`, `0x0000000141500dae`, `0x0000000141500db1` |
| 143 | 134 | 134 | variable | iVar2 | yes | 24 | 24, 31, 38 | 24 |  | `0x0000000141500dab`, `0x0000000141500dae`, `0x0000000141500db1` |
| 144 | 134 | 134 | syntax |  | yes | _none_ | 24, 31, 38 | _none_ |  | `0x0000000141500dab`, `0x0000000141500dae`, `0x0000000141500db1` |
| 145 | 134 | 134 | op | != | yes | 31 | 24, 31, 38 | _none_ |  | `0x0000000141500dab`, `0x0000000141500dae`, `0x0000000141500db1` |
| 146 | 134 | 134 | syntax |  | yes | _none_ | 24, 31, 38 | _none_ |  | `0x0000000141500dab`, `0x0000000141500dae`, `0x0000000141500db1` |
| 147 | 134 | 134 | variable | axVar3 | yes | 31 | 24, 31, 38 | 21 |  | `0x0000000141500dab`, `0x0000000141500dae`, `0x0000000141500db1` |
| 148 | 134 | 134 | syntax |  | yes | _none_ | 24, 31, 38 | _none_ |  | `0x0000000141500dab`, `0x0000000141500dae`, `0x0000000141500db1` |
| 149 | 134 | 134 | op | . | yes | 31 | 24, 31, 38 | _none_ |  | `0x0000000141500dab`, `0x0000000141500dae`, `0x0000000141500db1` |
| 150 | 134 | 134 | syntax |  | yes | _none_ | 24, 31, 38 | _none_ |  | `0x0000000141500dab`, `0x0000000141500dae`, `0x0000000141500db1` |
| 151 | 134 | 134 | syntax | _0_4_ | yes | _none_ | 24, 31, 38 | _none_ |  | `0x0000000141500dab`, `0x0000000141500dae`, `0x0000000141500db1` |
| 152 | 56 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 153 | 56 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 154 | 56 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 155 | 56 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 156 | 56 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 157 | 56 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 158 | 56 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 159 | 158 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 160 | 158 | 160 | statement |  | no | 215 | 215 | _none_ |  | `0x0000000141500db3` |
| 161 | 160 | 160 | variable | axVar3 | yes | 215 | 215 | 593 |  | `0x0000000141500db3` |
| 162 | 160 | 160 | syntax |  | yes | _none_ | 215 | _none_ |  | `0x0000000141500db3` |
| 163 | 160 | 160 | op | . | yes | 215 | 215 | _none_ |  | `0x0000000141500db3` |
| 164 | 160 | 160 | syntax |  | yes | _none_ | 215 | _none_ |  | `0x0000000141500db3` |
| 165 | 160 | 160 | syntax | _4_4_ | yes | _none_ | 215 | _none_ |  | `0x0000000141500db3` |
| 166 | 160 | 160 | syntax |  | yes | _none_ | 215 | _none_ |  | `0x0000000141500db3` |
| 167 | 160 | 160 | op | = | yes | 215 | 215 | _none_ |  | `0x0000000141500db3` |
| 168 | 160 | 160 | syntax |  | yes | _none_ | 215 | _none_ |  | `0x0000000141500db3` |
| 169 | 160 | 160 | variable | axVar3 | yes | 215 | 215 | 21 |  | `0x0000000141500db3` |
| 170 | 160 | 160 | syntax |  | yes | _none_ | 215 | _none_ |  | `0x0000000141500db3` |
| 171 | 160 | 160 | op | . | yes | 215 | 215 | _none_ |  | `0x0000000141500db3` |
| 172 | 160 | 160 | syntax |  | yes | _none_ | 215 | _none_ |  | `0x0000000141500db3` |
| 173 | 160 | 160 | syntax | _0_4_ | yes | _none_ | 215 | _none_ |  | `0x0000000141500db3` |
| 174 | 158 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 175 | 158 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 176 | 158 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 177 | 158 | 177 | statement |  | no | 214 | 214 | _none_ |  | `0x0000000141500db3` |
| 178 | 177 | 177 | variable | axVar3 | yes | 214 | 214 | 591 |  | `0x0000000141500db3` |
| 179 | 177 | 177 | syntax |  | yes | _none_ | 214 | _none_ |  | `0x0000000141500db3` |
| 180 | 177 | 177 | op | . | yes | 214 | 214 | _none_ |  | `0x0000000141500db3` |
| 181 | 177 | 177 | syntax |  | yes | _none_ | 214 | _none_ |  | `0x0000000141500db3` |
| 182 | 177 | 177 | syntax | _8_8_ | yes | _none_ | 214 | _none_ |  | `0x0000000141500db3` |
| 183 | 177 | 177 | syntax |  | yes | _none_ | 214 | _none_ |  | `0x0000000141500db3` |
| 184 | 177 | 177 | op | = | yes | 214 | 214 | _none_ |  | `0x0000000141500db3` |
| 185 | 177 | 177 | syntax |  | yes | _none_ | 214 | _none_ |  | `0x0000000141500db3` |
| 186 | 177 | 177 | variable | 0 | yes | 214 | 214 | 592 |  | `0x0000000141500db3` |
| 187 | 158 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 188 | 158 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 189 | 158 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 190 | 158 | 190 | statement |  | no | 42 | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 191 | 190 | 190 | variable | uVar1 | yes | 42 | 42, 213 | 101 |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 192 | 190 | 190 | syntax |  | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 193 | 190 | 190 | op | = | yes | 42 | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 194 | 190 | 190 | syntax |  | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 195 | 190 | 190 | op | userop_162 | yes | 42 | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 196 | 190 | 190 | syntax |  | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 197 | 190 | 190 | syntax | ( | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 198 | 190 | 190 | syntax |  | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 199 | 190 | 190 | syntax | ( | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 200 | 190 | 190 | syntax |  | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 201 | 190 | 190 | type | int4 | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 202 | 190 | 190 | syntax |  | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 203 | 190 | 190 | syntax |  | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 204 | 190 | 190 | syntax |  | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 205 | 190 | 190 | syntax | ) | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 206 | 190 | 190 | syntax |  | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 207 | 190 | 190 | syntax | ( | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 208 | 190 | 190 | syntax |  | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 209 | 190 | 190 | type | float4 | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 210 | 190 | 190 | syntax |  | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 211 | 190 | 190 | op | * | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 212 | 190 | 190 | syntax |  | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 213 | 190 | 190 | syntax |  | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 214 | 190 | 190 | syntax |  | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 215 | 190 | 190 | syntax | ) | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 216 | 190 | 190 | syntax |  | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 217 | 190 | 190 | variable | param_1 | yes | 213 | 42, 213 | 462 |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 218 | 190 | 190 | syntax |  | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 219 | 190 | 190 | syntax | [ | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 220 | 190 | 190 | syntax |  | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 221 | 190 | 190 | variable | 2 | yes | 213 | 42, 213 | 587 |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 222 | 190 | 190 | syntax |  | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 223 | 190 | 190 | syntax | ] | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 224 | 190 | 190 | syntax |  | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 225 | 190 | 190 | op | , | yes | 42 | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 226 | 190 | 190 | syntax |  | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 227 | 190 | 190 | variable | axVar3 | yes | 42 | 42, 213 | 385 |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 228 | 190 | 190 | syntax |  | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 229 | 190 | 190 | syntax | ) | yes | _none_ | 42, 213 | _none_ |  | `0x0000000141500d88`, `0x0000000141500db6` |
| 230 | 158 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 231 | 158 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 232 | 158 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 233 | 158 | 233 | statement |  | no | 64 | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 234 | 233 | 233 | variable | axVar3 | yes | 64 | 45, 55, 64 | 161 |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 235 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 236 | 233 | 233 | op | . | yes | 64 | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 237 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 238 | 233 | 233 | syntax | _0_4_ | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 239 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 240 | 233 | 233 | op | = | yes | 64 | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 241 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 242 | 233 | 233 | syntax | ( | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 243 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 244 | 233 | 233 | type | float4 | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 245 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 246 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 247 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 248 | 233 | 233 | syntax | ) | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 249 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 250 | 233 | 233 | syntax | ( | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 251 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 252 | 233 | 233 | type | int4 | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 253 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 254 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 255 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 256 | 233 | 233 | syntax | ) | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 257 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 258 | 233 | 233 | syntax | ( | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 259 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 260 | 233 | 233 | variable | iVar2 | yes | 55 | 45, 55, 64 | 24 |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 261 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 262 | 233 | 233 | op | - | yes | 55 | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 263 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 264 | 233 | 233 | syntax | ( | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 265 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 266 | 233 | 233 | variable | uVar1 | yes | 45 | 45, 55, 64 | 101 |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 267 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 268 | 233 | 233 | op | & | yes | 45 | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 269 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 270 | 233 | 233 | variable | 1 | yes | 45 | 45, 55, 64 | 111 |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 271 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 272 | 233 | 233 | syntax | ) | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 273 | 233 | 233 | syntax |  | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 274 | 233 | 233 | syntax | ) | yes | _none_ | 45, 55, 64 | _none_ |  | `0x0000000141500db9`, `0x0000000141500dbc`, `0x0000000141500dc2` |
| 275 | 158 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 276 | 158 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 277 | 56 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 278 | 56 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 279 | 55 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 280 | 279 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 281 | 279 | 281 | statement |  | no | 73 | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 282 | 281 | 281 | op | * | yes | 73 | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 283 | 281 | 281 | syntax |  | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 284 | 281 | 281 | syntax | ( | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 285 | 281 | 281 | syntax |  | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 286 | 281 | 281 | type | int4 | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 287 | 281 | 281 | syntax |  | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 288 | 281 | 281 | op | * | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 289 | 281 | 281 | syntax |  | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 290 | 281 | 281 | syntax |  | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 291 | 281 | 281 | syntax |  | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 292 | 281 | 281 | syntax | ) | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 293 | 281 | 281 | syntax |  | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 294 | 281 | 281 | op | * | yes | 68 | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 295 | 281 | 281 | syntax |  | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 296 | 281 | 281 | variable | param_1 | yes | 68 | 68, 70, 73 | 462 |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 297 | 281 | 281 | syntax |  | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 298 | 281 | 281 | op | = | yes | 73 | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 299 | 281 | 281 | syntax |  | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 300 | 281 | 281 | syntax | ( | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 301 | 281 | 281 | syntax |  | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 302 | 281 | 281 | type | int4 | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 303 | 281 | 281 | syntax |  | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 304 | 281 | 281 | syntax |  | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 305 | 281 | 281 | syntax |  | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 306 | 281 | 281 | syntax | ) | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 307 | 281 | 281 | syntax |  | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 308 | 281 | 281 | variable | axVar3 | yes | 70 | 68, 70, 73 | 586 |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 309 | 281 | 281 | syntax |  | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 310 | 281 | 281 | op | . | yes | 70 | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 311 | 281 | 281 | syntax |  | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 312 | 281 | 281 | syntax | _0_4_ | yes | _none_ | 68, 70, 73 | _none_ |  | `0x0000000141500dc5`, `0x0000000141500dc8`, `0x0000000141500dcc` |
| 313 | 279 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 314 | 279 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 315 | 279 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 316 | 279 | 316 | statement |  | no | 76 | 76 | _none_ |  | `0x0000000141500dce` |
| 317 | 316 | 316 | op | return | yes | 76 | 76 | _none_ |  | `0x0000000141500dce` |
| 318 | 279 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 319 | 279 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 320 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 321 | 0 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 322 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 323 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |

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
    <funcname color="0x3">UndefinedFunction_141500d88</funcname>
    <syntax></syntax>
    <syntax open="102">(</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000000">
      <type color="0x2" id="0xf56e6b6d6e22171b">undefined8</type>
      <syntax> </syntax>
      <op>*</op>
      <syntax></syntax>
      <variable color="0x6">param_1</variable>
    </vardecl>
    <syntax></syntax>
    <syntax close="102">)</syntax>
  </funcproto>
  <break indent="0"/>
  <syntax></syntax>
  <break indent="0"/>
  <syntax>{</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000001">
    <type color="0x2" id="0xc0008520c290219f">uint4</type>
    <syntax> </syntax>
    <variable color="0x4">uVar1</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000002">
    <type color="0x2" id="0xc000fe2ec290219f">int4</type>
    <syntax> </syntax>
    <variable color="0x4">iVar2</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000003">
    <type color="0x2" id="0xf56e6b6d9089e9a9">undefined1</type>
    <syntax> </syntax>
    <variable color="0x4">axVar3</variable>
    <syntax> </syntax>
    <syntax open="114">[</syntax>
    <syntax></syntax>
    <syntax color="0x5">16</syntax>
    <syntax></syntax>
    <syntax close="114">]</syntax>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <block blockref="0">
    <block blockref="0">
      <block blockref="0">
        <syntax></syntax>
        <break indent="2"/>
        <statement opref="0x9">
          <variable color="0x4" varref="0x15" opref="0x9">axVar3</variable>
          <syntax></syntax>
          <op opref="0x9">.</op>
          <syntax></syntax>
          <syntax>_0_4_</syntax>
          <syntax> </syntax>
          <op opref="0x9">=</op>
          <syntax> </syntax>
          <op opref="0x4">*</op>
          <syntax></syntax>
          <syntax open="124">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xd52e33393a341e99">float4</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="124">)</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x1ce" opref="0xd5">param_1</variable>
          <syntax></syntax>
          <syntax open="128">[</syntax>
          <syntax></syntax>
          <variable color="0x5" varref="0x24b" opref="0xd5">2</variable>
          <syntax></syntax>
          <syntax close="128">]</syntax>
          <syntax> </syntax>
          <op opref="0x9">+</op>
          <syntax> </syntax>
          <variable color="0x7" varref="0x1d0" opref="0x9">DAT_14183d5dc</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="2"/>
        <statement opref="0xa">
          <variable color="0x4" varref="0x18" opref="0xa">iVar2</variable>
          <syntax> </syntax>
          <op opref="0xa">=</op>
          <syntax> </syntax>
          <syntax open="132">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xc000fe2ec290219f">int4</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="132">)</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x15" opref="0xa">axVar3</variable>
          <syntax></syntax>
          <op opref="0xa">.</op>
          <syntax></syntax>
          <syntax>_0_4_</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <break indent="2"/>
      <op color="0x0" opref="0x26">if</op>
      <syntax> </syntax>
      <syntax open="135">(</syntax>
      <syntax></syntax>
      <syntax open="136">(</syntax>
      <syntax></syntax>
      <variable color="0x4" varref="0x18" opref="0x11">iVar2</variable>
      <syntax> </syntax>
      <op opref="0x11">!=</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0x1f3" opref="0x11">-0x80000000</variable>
      <syntax></syntax>
      <syntax close="136">)</syntax>
      <syntax> </syntax>
      <op>&amp;&amp;</op>
      <syntax> </syntax>
      <syntax open="138">(</syntax>
      <syntax></syntax>
      <statement opref="0x26">
        <syntax open="143">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xd52e33393a341e99">float4</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="143">)</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x18" opref="0x18">iVar2</variable>
        <syntax> </syntax>
        <op opref="0x1f">!=</op>
        <syntax> </syntax>
        <variable color="0x4" varref="0x15" opref="0x1f">axVar3</variable>
        <syntax></syntax>
        <op opref="0x1f">.</op>
        <syntax></syntax>
        <syntax>_0_4_</syntax>
      </statement>
      <syntax></syntax>
      <syntax close="138">)</syntax>
      <syntax></syntax>
      <syntax close="135">)</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="2">
        <break indent="4"/>
        <statement opref="0xd7">
          <variable color="0x4" varref="0x251" opref="0xd7">axVar3</variable>
          <syntax></syntax>
          <op opref="0xd7">.</op>
          <syntax></syntax>
          <syntax>_4_4_</syntax>
          <syntax> </syntax>
          <op opref="0xd7">=</op>
          <syntax> </syntax>
          <variable color="0x4" varref="0x15" opref="0xd7">axVar3</variable>
          <syntax></syntax>
          <op opref="0xd7">.</op>
          <syntax></syntax>
          <syntax>_0_4_</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0xd6">
          <variable color="0x4" varref="0x24f" opref="0xd6">axVar3</variable>
          <syntax></syntax>
          <op opref="0xd6">.</op>
          <syntax></syntax>
          <syntax>_8_8_</syntax>
          <syntax> </syntax>
          <op opref="0xd6">=</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x250" opref="0xd6">0</variable>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x2a">
          <variable color="0x4" varref="0x65" opref="0x2a">uVar1</variable>
          <syntax> </syntax>
          <op opref="0x2a">=</op>
          <syntax> </syntax>
          <op color="0x3" opref="0x2a">userop_162</op>
          <syntax></syntax>
          <syntax open="158">(</syntax>
          <syntax></syntax>
          <syntax open="161">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xc000fe2ec290219f">int4</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="161">)</syntax>
          <syntax></syntax>
          <syntax open="164">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xd52e33393a341e99">float4</type>
          <syntax> </syntax>
          <op>*</op>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="164">)</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x1ce" opref="0xd5">param_1</variable>
          <syntax></syntax>
          <syntax open="168">[</syntax>
          <syntax></syntax>
          <variable color="0x5" varref="0x24b" opref="0xd5">2</variable>
          <syntax></syntax>
          <syntax close="168">]</syntax>
          <syntax></syntax>
          <op opref="0x2a">,</op>
          <syntax></syntax>
          <variable color="0x4" varref="0x181" opref="0x2a">axVar3</variable>
          <syntax></syntax>
          <syntax close="158">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x40">
          <variable color="0x4" varref="0xa1" opref="0x40">axVar3</variable>
          <syntax></syntax>
          <op opref="0x40">.</op>
          <syntax></syntax>
          <syntax>_0_4_</syntax>
          <syntax> </syntax>
          <op opref="0x40">=</op>
          <syntax> </syntax>
          <syntax open="173">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xd52e33393a341e99">float4</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="173">)</syntax>
          <syntax></syntax>
          <syntax open="176">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xc000fe2ec290219f">int4</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="176">)</syntax>
          <syntax></syntax>
          <syntax open="178">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x18" opref="0x37">iVar2</variable>
          <syntax> </syntax>
          <op opref="0x37">-</op>
          <syntax> </syntax>
          <syntax open="179">(</syntax>
          <syntax></syntax>
          <variable color="0x4" varref="0x65" opref="0x2d">uVar1</variable>
          <syntax> </syntax>
          <op opref="0x2d">&amp;</op>
          <syntax> </syntax>
          <variable color="0x5" varref="0x6f" opref="0x2d">1</variable>
          <syntax></syntax>
          <syntax close="179">)</syntax>
          <syntax></syntax>
          <syntax close="178">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
    </block>
    <block blockref="3">
      <break indent="2"/>
      <statement opref="0x49">
        <op opref="0x49">*</op>
        <syntax></syntax>
        <syntax open="185">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc000fe2ec290219f">int4</type>
        <syntax> </syntax>
        <op>*</op>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="185">)</syntax>
        <syntax></syntax>
        <op opref="0x44">*</op>
        <syntax></syntax>
        <variable color="0x6" varref="0x1ce" opref="0x44">param_1</variable>
        <syntax> </syntax>
        <op opref="0x49">=</op>
        <syntax> </syntax>
        <syntax open="190">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc000fe2ec290219f">int4</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="190">)</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x24a" opref="0x46">axVar3</variable>
        <syntax></syntax>
        <op opref="0x46">.</op>
        <syntax></syntax>
        <syntax>_0_4_</syntax>
      </statement>
      <syntax></syntax>
      <syntax>;</syntax>
      <break indent="2"/>
      <statement opref="0x4c">
        <op color="0x0" opref="0x4c">return</op>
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

