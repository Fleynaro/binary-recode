# Real-Binary Decompiler Function Report

> Complete machine-code fixtures passed through the compiled x86-64 SLEIGH language and native decompiler. This report preserves the decoder input, low P-Code, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `Example4VectorConstructorIteratorEndToEnd`
- **Input format:** bounded function bytes; mapped SLEIGH read-ahead padding is excluded
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; input bytes, decoded addresses, and low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## Example4VectorConstructorIteratorEndToEnd

> Example 4: a vector constructor iterator function with loop control flow.

### Overview

| Fact | Value |
| --- | --- |
| Function | `Example4VectorConstructorIteratorEndToEnd` |
| Entry | `0x0000000140001500` |
| Function interval (end exclusive) | `[0x0000000140001500, 0x0000000140001543)` |
| Input size | 67 bytes |
| Decoded instructions | 21 |
| SLEIGH P-Code operations | 77 |
| Native SSA operations / Varnodes | 22 / 32 |
| CFG blocks | 4 |
| Decoder context | addrsize=2, opsize=1, rexprefix=0, longMode=1 |
| C output size | 367 characters |

### INPUT

#### Decoder and bounded function image

- **Processor language:** `x86-64.sla`
- **SLEIGH context:** addrsize=2, opsize=1, rexprefix=0, longMode=1
- **Code entry:** `0x0000000140001500`
- **Mapped input bytes:** 67 (the function's bounded range)

### Exact function bytes

The bytes below are the bounded function image supplied to the decoder; read-ahead padding is excluded.

0x0000000140001500  48 89 5c 24 08 48 89 6c 24 10 48 89 74 24 18 57
0x0000000140001510  48 83 ec 20 49 8b f1 41 8b d8 48 8b ea 48 8b f9
0x0000000140001520  eb 08 48 8b cf ff d6 48 03 fd ff cb 79 f4 48 8b
0x0000000140001530  5c 24 30 48 8b 6c 24 38 48 8b 74 24 40 48 83 c4
0x0000000140001540  20 5f c3

### SLEIGH assembly listing

| Address | Length | Bytes | Instruction | Low P-Code ops | Flow |
| --- | ---: | --- | --- | ---: | --- |
| `0x0000000140001500` | 5 | `48 89 5c 24 08` | `MOV qword ptr [RSP + 0x8],RBX` | 3 | sequential |
| `0x0000000140001505` | 5 | `48 89 6c 24 10` | `MOV qword ptr [RSP + 0x10],RBP` | 3 | sequential |
| `0x000000014000150a` | 5 | `48 89 74 24 18` | `MOV qword ptr [RSP + 0x18],RSI` | 3 | sequential |
| `0x000000014000150f` | 1 | `57` | `PUSH RDI` | 3 | sequential |
| `0x0000000140001510` | 4 | `48 83 ec 20` | `SUB RSP,0x20` | 9 | sequential |
| `0x0000000140001514` | 3 | `49 8b f1` | `MOV RSI,R9` | 1 | sequential |
| `0x0000000140001517` | 3 | `41 8b d8` | `MOV EBX,R8D` | 2 | sequential |
| `0x000000014000151a` | 3 | `48 8b ea` | `MOV RBP,RDX` | 1 | sequential |
| `0x000000014000151d` | 3 | `48 8b f9` | `MOV RDI,RCX` | 1 | sequential |
| `0x0000000140001520` | 2 | `eb 08` | `JMP 0x14000152a` | 1 | branch → 0x000000014000152a; terminal |
| `0x0000000140001522` | 3 | `48 8b cf` | `MOV RCX,RDI` | 1 | sequential |
| `0x0000000140001525` | 2 | `ff d6` | `CALL RSI` | 4 | indirect call (target unresolved) |
| `0x0000000140001527` | 3 | `48 03 fd` | `ADD RDI,RBP` | 9 | sequential |
| `0x000000014000152a` | 2 | `ff cb` | `DEC EBX` | 9 | sequential |
| `0x000000014000152c` | 2 | `79 f4` | `JNS 0x140001522` | 2 | conditional branch → 0x0000000140001522 |
| `0x000000014000152e` | 5 | `48 8b 5c 24 30` | `MOV RBX,qword ptr [RSP + 0x30]` | 3 | sequential |
| `0x0000000140001533` | 5 | `48 8b 6c 24 38` | `MOV RBP,qword ptr [RSP + 0x38]` | 3 | sequential |
| `0x0000000140001538` | 5 | `48 8b 74 24 40` | `MOV RSI,qword ptr [RSP + 0x40]` | 3 | sequential |
| `0x000000014000153d` | 4 | `48 83 c4 20` | `ADD RSP,0x20` | 9 | sequential |
| `0x0000000140001541` | 1 | `5f` | `POP RDI` | 4 | sequential |
| `0x0000000140001542` | 1 | `c3` | `RET` | 3 | return; terminal |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | void |
| Calling convention | __cdecl |
| Full prototype | void __cdecl (void * param_1 @ register:0x0000000000000008:8, __uint64 param_2 @ register:0x0000000000000010:8, int param_3 @ register:0x0000000000000080:4, _func_void_ptr_void_ptr * param_4 @ register:0x0000000000000088:8) |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| param_1 | void * | `register:0x0000000000000008:8` |
| param_2 | __uint64 | `register:0x0000000000000010:8` |
| param_3 | int | `register:0x0000000000000080:4` |
| param_4 | _func_void_ptr_void_ptr * | `register:0x0000000000000088:8` |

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
| __uint64 | 8 bytes | unsigned integer | true | _no additional definition_ |
| _func_void_ptr_void_ptr * | 8 bytes | pointer | true | Element type: void |
| int | 4 bytes | signed integer | true | _no additional definition_ |
| void | 1 bytes | void | true | _no additional definition_ |
| void * | 8 bytes | pointer | true | Element type: void |
| undefined8 | _description unavailable_ | _unclassified_ |  | _Type provider returned no matching record._ |

## Low P-Code (SLEIGH output)

This is the complete low-level P-Code materialized from the supplied instruction bytes before native high-level analysis.

```text
0
Basic Block 0 0x000140001500-0x000140001520
0x000140001500:0:	u0x00009d00(0x000140001500:0) = #0x8 + RSP(free)
0x000140001500:1:	u0x0000d500(0x000140001500:1) = RBX(free)
0x000140001500:2:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x000140001505:3:	u0x00009d00(0x000140001505:3) = #0x10 + RSP(free)
0x000140001505:4:	u0x0000d500(0x000140001505:4) = %0x00000028(free)
0x000140001505:5:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x00014000150a:6:	u0x00009d00(0x00014000150a:6) = #0x18 + RSP(free)
0x00014000150a:7:	u0x0000d500(0x00014000150a:7) = %0x00000030(free)
0x00014000150a:8:	*(ram,u0x00009d00(free)) = u0x0000d500(free)
0x00014000150f:9:	u0x0004f900(0x00014000150f:9) = %0x00000038(free)
0x00014000150f:a:	RSP(0x00014000150f:a) = RSP(free) - #0x8
0x00014000150f:b:	*(ram,RSP(free)) = u0x0004f900(free)
0x000140001510:c:	%0x00000200:1(0x000140001510:c) = RSP(free) < #0x20
0x000140001510:d:	%0x0000020b:1(0x000140001510:d) = SBORROW8(RSP(free),#0x20)
0x000140001510:e:	RSP(0x000140001510:e) = RSP(free) - #0x20
0x000140001510:f:	%0x00000207:1(0x000140001510:f) = RSP(free) s< #0x0
0x000140001510:10:	%0x00000206:1(0x000140001510:10) = RSP(free) == #0x0
0x000140001510:11:	u0x00058300(0x000140001510:11) = RSP(free) & #0xff
0x000140001510:12:	u0x00058400:1(0x000140001510:12) = POPCOUNT(u0x00058300(free))
0x000140001510:13:	u0x00058500:1(0x000140001510:13) = u0x00058400:1(free) & #0x1:1
0x000140001510:14:	%0x00000202:1(0x000140001510:14) = u0x00058500:1(free) == #0x0:1
0x000140001514:15:	%0x00000030(0x000140001514:15) = R9(free)
0x000140001517:16:	RBX:4(0x000140001517:16) = R8:4(free)
0x000140001517:17:	RBX(0x000140001517:17) = ZEXT48(RBX:4(free))
0x00014000151a:18:	%0x00000028(0x00014000151a:18) = RDX(free)
0x00014000151d:19:	%0x00000038(0x00014000151d:19) = RCX(free)
0x000140001520:1a:	goto Block_0:0x00014000152a
Basic Block 0 0x00014000152a-0x00014000152c
0x00014000152a:1b:	%0x0000020b:1(0x00014000152a:1b) = SBORROW4(RBX:4(free),#0x1:4)
0x00014000152a:1c:	RBX:4(0x00014000152a:1c) = RBX:4(free) - #0x1:4
0x00014000152a:1d:	RBX(0x00014000152a:1d) = ZEXT48(RBX:4(free))
0x00014000152a:1e:	%0x00000207:1(0x00014000152a:1e) = RBX:4(free) s< #0x0:4
0x00014000152a:1f:	%0x00000206:1(0x00014000152a:1f) = RBX:4(free) == #0x0:4
0x00014000152a:20:	u0x00058300:4(0x00014000152a:20) = RBX:4(free) & #0xff:4
0x00014000152a:21:	u0x00058400:1(0x00014000152a:21) = POPCOUNT(u0x00058300:4(free))
0x00014000152a:22:	u0x00058500:1(0x00014000152a:22) = u0x00058400:1(free) & #0x1:1
0x00014000152a:23:	%0x00000202:1(0x00014000152a:23) = u0x00058500:1(free) == #0x0:1
0x00014000152c:24:	u0x00025600:1(0x00014000152c:24) = ! %0x00000207:1(free)
0x00014000152c:25:	goto Block_0:0x000140001522 if (u0x00025600:1(free) != 0) else Block_0:0x00014000152e
Basic Block 0 0x00014000152e-0x000140001542
0x00014000152e:26:	u0x00009d00(0x00014000152e:26) = #0x30 + RSP(free)
0x00014000152e:27:	u0x00023e00(0x00014000152e:27) = *(ram,u0x00009d00(free))
0x00014000152e:28:	RBX(0x00014000152e:28) = u0x00023e00(free)
0x000140001533:29:	u0x00009d00(0x000140001533:29) = #0x38 + RSP(free)
0x000140001533:2a:	u0x00023e00(0x000140001533:2a) = *(ram,u0x00009d00(free))
0x000140001533:2b:	%0x00000028(0x000140001533:2b) = u0x00023e00(free)
0x000140001538:2c:	u0x00009d00(0x000140001538:2c) = #0x40 + RSP(free)
0x000140001538:2d:	u0x00023e00(0x000140001538:2d) = *(ram,u0x00009d00(free))
0x000140001538:2e:	%0x00000030(0x000140001538:2e) = u0x00023e00(free)
0x00014000153d:2f:	%0x00000200:1(0x00014000153d:2f) = CARRY8(RSP(free),#0x20)
0x00014000153d:30:	%0x0000020b:1(0x00014000153d:30) = SCARRY8(RSP(free),#0x20)
0x00014000153d:31:	RSP(0x00014000153d:31) = RSP(free) + #0x20
0x00014000153d:32:	%0x00000207:1(0x00014000153d:32) = RSP(free) s< #0x0
0x00014000153d:33:	%0x00000206:1(0x00014000153d:33) = RSP(free) == #0x0
0x00014000153d:34:	u0x00058300(0x00014000153d:34) = RSP(free) & #0xff
0x00014000153d:35:	u0x00058400:1(0x00014000153d:35) = POPCOUNT(u0x00058300(free))
0x00014000153d:36:	u0x00058500:1(0x00014000153d:36) = u0x00058400:1(free) & #0x1:1
0x00014000153d:37:	%0x00000202:1(0x00014000153d:37) = u0x00058500:1(free) == #0x0:1
0x000140001541:38:	u0x000a7200(0x000140001541:38) = #0x0
0x000140001541:39:	u0x000a7200(0x000140001541:39) = *(ram,RSP(free))
0x000140001541:3a:	RSP(0x000140001541:3a) = RSP(free) + #0x8
0x000140001541:3b:	%0x00000038(0x000140001541:3b) = u0x000a7200(free)
0x000140001542:3c:	%0x00000288(0x000140001542:3c) = *(ram,RSP(free))
0x000140001542:3d:	RSP(0x000140001542:3d) = RSP(free) + #0x8
0x000140001542:3e:	return(%0x00000288(free))
Basic Block 0 0x000140001522-0x000140001527
0x000140001522:3f:	RCX(0x000140001522:3f) = %0x00000038(free)
0x000140001525:40:	u0x00075000(0x000140001525:40) = %0x00000030(free)
0x000140001525:41:	RSP(0x000140001525:41) = RSP(free) - #0x8
0x000140001525:42:	callindu0x00075000(free)
0x000140001527:43:	%0x00000200:1(0x000140001527:43) = CARRY8(%0x00000038(free),%0x00000028(free))
0x000140001527:44:	%0x0000020b:1(0x000140001527:44) = SCARRY8(%0x00000038(free),%0x00000028(free))
0x000140001527:45:	%0x00000038(0x000140001527:45) = %0x00000038(free) + %0x00000028(free)
0x000140001527:46:	%0x00000207:1(0x000140001527:46) = %0x00000038(free) s< #0x0
0x000140001527:47:	%0x00000206:1(0x000140001527:47) = %0x00000038(free) == #0x0
0x000140001527:48:	u0x00058300(0x000140001527:48) = %0x00000038(free) & #0xff
0x000140001527:49:	u0x00058400:1(0x000140001527:49) = POPCOUNT(u0x00058300(free))
0x000140001527:4a:	u0x00058500:1(0x000140001527:4a) = u0x00058400:1(free) & #0x1:1
0x000140001527:4b:	%0x00000202:1(0x000140001527:4b) = u0x00058500:1(free) == #0x0:1
```

## Control-Flow Graph

### Control-flow graph

The diagram groups the SLEIGH instruction stream into basic blocks and uses decoded direct branch targets. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000140001500–0x0000000140001521 · 10 instructions&lt;br/&gt;JMP 0x14000152a"]
  bb_1["B1 · 0x0000000140001522–0x0000000140001529 · 3 instructions&lt;br/&gt;ADD RDI,RBP"]
  bb_2["B2 · 0x000000014000152a–0x000000014000152d · 2 instructions&lt;br/&gt;JNS 0x140001522"]
  bb_3["B3 · 0x000000014000152e–0x0000000140001542 · 6 instructions&lt;br/&gt;RET"]
  bb_0 -->|taken| bb_2
  bb_1 -->|next| bb_2
  bb_2 -->|taken| bb_1
  bb_2 -->|fall-through| bb_3
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
  class bb_1 basic
  class bb_2 basic
  class bb_3 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000140001500–0x0000000140001521` | 10 | `JMP 0x14000152a` | B2 (taken) |
| B1 | `0x0000000140001522–0x0000000140001529` | 3 | `ADD RDI,RBP` | B2 (next) |
| B2 | `0x000000014000152a–0x000000014000152d` | 2 | `JNS 0x140001522` | B1 (taken), B3 (fall-through) |
| B3 | `0x000000014000152e–0x0000000140001542` | 6 | `RET` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  List block 0
    Basic Block 0 0x000140001500-0x000140001520
    Whiledo block 1
      Basic Block 1 0x00014000152a-0x00014000152c
      Basic Block 2 0x000140001522-0x000140001527
    Basic Block 3 0x00014000152e-0x000140001542
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000140001500"]
  high_block_1["High block 1 · 0x000000014000152a"]
  high_block_2["High block 2 · 0x0000000140001522"]
  high_block_3["High block 3 · 0x000000014000152e"]
  high_block_0 -->|"out 0 / in 0"| high_block_1
  high_block_1 -->|"out 0 / in 0"| high_block_3
  high_block_1 -->|"out 1 / in 0"| high_block_2
  high_block_2 -->|"out 0 / in 1 · back · loop"| high_block_1
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `ram` | `0x0000000140001500` |
| 1 | `ram` | `0x000000014000152a` |
| 2 | `ram` | `0x0000000140001522` |
| 3 | `ram` | `0x000000014000152e` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 1 | 0 | 0 | _none_ |
| 1 | 3 | 0 | 0 | _none_ |
| 1 | 2 | 1 | 0 | _none_ |
| 2 | 1 | 0 | 1 | back, loop |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_68["v68 · ram:0x000000014000152a · 1 bytes"]
  vn_72["v72 · register:0x0000000000000018 · 4 bytes · uVar1"]
  vn_73["v73 · register:0x0000000000000018 · 4 bytes"]
  vn_77["v77 · register:0x0000000000000207 · 1 bytes"]
  vn_96["v96 · ram:0x0000000140001522 · 1 bytes"]
  vn_179["v179 · register:0x0000000000000038 · 8 bytes · param_1"]
  vn_202["v202 · const:0x0000000000000000 · 8 bytes"]
  vn_203["v203 · register:0x0000000000000008 · 8 bytes · param_1"]
  vn_204["v204 · register:0x0000000000000010 · 8 bytes · param_2"]
  vn_205["v205 · register:0x0000000000000080 · 4 bytes · param_3"]
  vn_206["v206 · register:0x0000000000000088 · 8 bytes · param_4"]
  vn_226["v226 · const:0x0000000000000000 · 8 bytes"]
  vn_238["v238 · register:0x0000000000000018 · 8 bytes · uVar2"]
  vn_242["v242 · register:0x0000000000000018 · 8 bytes · uVar2"]
  vn_244["v244 · register:0x0000000000000018 · 8 bytes · uVar2"]
  vn_245["v245 · iop:native_object_1 · 8 bytes"]
  vn_246["v246 · register:0x0000000000000018 · 8 bytes · uVar2"]
  vn_256["v256 · register:0x0000000000000028 · 8 bytes · param_2"]
  vn_257["v257 · iop:native_object_1 · 8 bytes"]
  vn_258["v258 · register:0x0000000000000028 · 8 bytes · param_2"]
  vn_262["v262 · register:0x0000000000000030 · 8 bytes · param_4"]
  vn_263["v263 · iop:native_object_1 · 8 bytes"]
  vn_264["v264 · register:0x0000000000000030 · 8 bytes · param_4"]
  vn_268["v268 · register:0x0000000000000038 · 8 bytes · param_1"]
  vn_269["v269 · iop:native_object_1 · 8 bytes"]
  vn_270["v270 · register:0x0000000000000038 · 8 bytes · param_1"]
  vn_371["v371 · const:0x00000000ffffffff · 4 bytes"]
  vn_400["v400 · const:0x0000000000000001 · 4 bytes"]
  vn_401["v401 · unique:0x000000001000000c · 4 bytes"]
  vn_402["v402 · unique:0x0000000010000010 · 4 bytes"]
  vn_403["v403 · unique:0x0000000010000014 · 8 bytes"]
  vn_404["v404 · unique:0x000000001000001c · 8 bytes"]
  op_26{"op 26 · goto · 0x0000000140001520"}
  vn_68 -->|in 0| op_26
  op_28{"op 28 · - · 0x000000014000152a"}
  vn_73 -->|in 0| op_28
  vn_400 -->|in 1| op_28
  op_28 -->|out| vn_72
  op_30{"op 30 · &lt; · 0x000000014000152a"}
  vn_371 -->|in 0| op_30
  vn_402 -->|in 1| op_30
  op_30 -->|out| vn_77
  op_37{"op 37 · goto · 0x000000014000152c"}
  vn_96 -->|in 0| op_37
  vn_77 -->|in 1| op_37
  op_62{"op 62 · return · 0x0000000140001542"}
  vn_202 -->|in 0| op_62
  op_66{"op 66 · callind · 0x0000000140001525"}
  vn_264 -->|in 0| op_66
  vn_270 -->|in 1| op_66
  op_69{"op 69 · + · 0x0000000140001527"}
  vn_403 -->|in 0| op_69
  vn_256 -->|in 1| op_69
  op_69 -->|out| vn_404
  op_83{"op 83 · SUB · 0x000000014000152a"}
  vn_246 -->|in 0| op_83
  vn_226 -->|in 1| op_83
  op_83 -->|out| vn_73
  op_89{"op 89 · ZEXT · 0x0000000140001517"}
  vn_401 -->|in 0| op_89
  op_89 -->|out| vn_238
  op_91{"op 91 · ZEXT · 0x000000014000152a"}
  vn_72 -->|in 0| op_91
  op_91 -->|out| vn_242
  op_92{"op 92 · [] · 0x0000000140001525"}
  vn_242 -->|in 0| op_92
  vn_245 -->|in 1| op_92
  op_92 -->|out| vn_244
  op_93{"op 93 · MULTIEQUAL · 0x000000014000152a"}
  vn_238 -->|in 0| op_93
  vn_244 -->|in 1| op_93
  op_93 -->|out| vn_246
  op_96{"op 96 · [] · 0x0000000140001525"}
  vn_258 -->|in 0| op_96
  vn_257 -->|in 1| op_96
  op_96 -->|out| vn_256
  op_97{"op 97 · MULTIEQUAL · 0x000000014000152a"}
  vn_204 -->|in 0| op_97
  vn_256 -->|in 1| op_97
  op_97 -->|out| vn_258
  op_98{"op 98 · [] · 0x0000000140001525"}
  vn_264 -->|in 0| op_98
  vn_263 -->|in 1| op_98
  op_98 -->|out| vn_262
  op_99{"op 99 · MULTIEQUAL · 0x000000014000152a"}
  vn_206 -->|in 0| op_99
  vn_262 -->|in 1| op_99
  op_99 -->|out| vn_264
  op_100{"op 100 · [] · 0x0000000140001525"}
  vn_270 -->|in 0| op_100
  vn_269 -->|in 1| op_100
  op_100 -->|out| vn_268
  op_101{"op 101 · MULTIEQUAL · 0x000000014000152a"}
  vn_203 -->|in 0| op_101
  vn_179 -->|in 1| op_101
  op_101 -->|out| vn_270
  op_136{"op 136 · (cast) · 0x0000000140001517"}
  vn_205 -->|in 0| op_136
  op_136 -->|out| vn_401
  op_137{"op 137 · (cast) · 0x000000014000152a"}
  vn_72 -->|in 0| op_137
  op_137 -->|out| vn_402
  op_138{"op 138 · (cast) · 0x0000000140001527"}
  vn_268 -->|in 0| op_138
  op_138 -->|out| vn_403
  op_139{"op 139 · (cast) · 0x0000000140001527"}
  vn_404 -->|in 0| op_139
  op_139 -->|out| vn_179
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_68 varnode
  class vn_72 varnode
  class vn_73 varnode
  class vn_77 varnode
  class vn_96 varnode
  class vn_179 varnode
  class vn_202 varnode
  class vn_203 varnode
  class vn_204 varnode
  class vn_205 varnode
  class vn_206 varnode
  class vn_226 varnode
  class vn_238 varnode
  class vn_242 varnode
  class vn_244 varnode
  class vn_245 varnode
  class vn_246 varnode
  class vn_256 varnode
  class vn_257 varnode
  class vn_258 varnode
  class vn_262 varnode
  class vn_263 varnode
  class vn_264 varnode
  class vn_268 varnode
  class vn_269 varnode
  class vn_270 varnode
  class vn_371 varnode
  class vn_400 varnode
  class vn_401 varnode
  class vn_402 varnode
  class vn_403 varnode
  class vn_404 varnode
  class op_26 operation
  class op_28 operation
  class op_30 operation
  class op_37 operation
  class op_62 operation
  class op_66 operation
  class op_69 operation
  class op_83 operation
  class op_89 operation
  class op_91 operation
  class op_92 operation
  class op_93 operation
  class op_96 operation
  class op_97 operation
  class op_98 operation
  class op_99 operation
  class op_100 operation
  class op_101 operation
  class op_136 operation
  class op_137 operation
  class op_138 operation
  class op_139 operation
```

- **Operations:** 22
- **Varnodes:** 32

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 26 | `0x0000000140001520` | `goto` | 0 | v68 | _none_ |
| 28 | `0x000000014000152a` | `-` | 1 | v73, v400 | v72 |
| 30 | `0x000000014000152a` | `<` | 1 | v371, v402 | v77 |
| 37 | `0x000000014000152c` | `goto` | 1 | v96, v77 | _none_ |
| 62 | `0x0000000140001542` | `return` | 3 | v202 | _none_ |
| 66 | `0x0000000140001525` | `callind` | 2 | v264, v270 | _none_ |
| 69 | `0x0000000140001527` | `+` | 2 | v403, v256 | v404 |
| 83 | `0x000000014000152a` | `SUB` | 1 | v246, v226 | v73 |
| 89 | `0x0000000140001517` | `ZEXT` | 0 | v401 | v238 |
| 91 | `0x000000014000152a` | `ZEXT` | 1 | v72 | v242 |
| 92 | `0x0000000140001525` | `[]` | 2 | v242, v245 | v244 |
| 93 | `0x000000014000152a` | `MULTIEQUAL` | 1 | v238, v244 (0<-b0/out0/in0, 1<-b2/out0/in1) | v246 |
| 96 | `0x0000000140001525` | `[]` | 2 | v258, v257 | v256 |
| 97 | `0x000000014000152a` | `MULTIEQUAL` | 1 | v204, v256 (0<-b0/out0/in0, 1<-b2/out0/in1) | v258 |
| 98 | `0x0000000140001525` | `[]` | 2 | v264, v263 | v262 |
| 99 | `0x000000014000152a` | `MULTIEQUAL` | 1 | v206, v262 (0<-b0/out0/in0, 1<-b2/out0/in1) | v264 |
| 100 | `0x0000000140001525` | `[]` | 2 | v270, v269 | v268 |
| 101 | `0x000000014000152a` | `MULTIEQUAL` | 1 | v203, v179 (0<-b0/out0/in0, 1<-b2/out0/in1) | v270 |
| 136 | `0x0000000140001517` | `(cast)` | 0 | v205 | v401 |
| 137 | `0x000000014000152a` | `(cast)` | 1 | v72 | v402 |
| 138 | `0x0000000140001527` | `(cast)` | 2 | v268 | v403 |
| 139 | `0x0000000140001527` | `(cast)` | 2 | v404 | v179 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v68 | `ram:0x000000014000152a` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v72 | `register:0x0000000000000018` | 4 bytes | uVar1 | 28 |
| v73 | `register:0x0000000000000018` | 4 bytes | _temporary / unnamed_ | 83 |
| v77 | `register:0x0000000000000207` | 1 bytes | _temporary / unnamed_ | 30 |
| v96 | `ram:0x0000000140001522` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v179 | `register:0x0000000000000038` | 8 bytes | param_1 | 139 |
| v202 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v203 | `register:0x0000000000000008` | 8 bytes | param_1 | _input / undefined_ |
| v204 | `register:0x0000000000000010` | 8 bytes | param_2 | _input / undefined_ |
| v205 | `register:0x0000000000000080` | 4 bytes | param_3 | _input / undefined_ |
| v206 | `register:0x0000000000000088` | 8 bytes | param_4 | _input / undefined_ |
| v226 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v238 | `register:0x0000000000000018` | 8 bytes | uVar2 | 89 |
| v242 | `register:0x0000000000000018` | 8 bytes | uVar2 | 91 |
| v244 | `register:0x0000000000000018` | 8 bytes | uVar2 | 92 |
| v245 | `iop:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v246 | `register:0x0000000000000018` | 8 bytes | uVar2 | 93 |
| v256 | `register:0x0000000000000028` | 8 bytes | param_2 | 96 |
| v257 | `iop:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v258 | `register:0x0000000000000028` | 8 bytes | param_2 | 97 |
| v262 | `register:0x0000000000000030` | 8 bytes | param_4 | 98 |
| v263 | `iop:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v264 | `register:0x0000000000000030` | 8 bytes | param_4 | 99 |
| v268 | `register:0x0000000000000038` | 8 bytes | param_1 | 100 |
| v269 | `iop:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v270 | `register:0x0000000000000038` | 8 bytes | param_1 | 101 |
| v371 | `const:0x00000000ffffffff` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v400 | `const:0x0000000000000001` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v401 | `unique:0x000000001000000c` | 4 bytes | _temporary / unnamed_ | 136 |
| v402 | `unique:0x0000000010000010` | 4 bytes | _temporary / unnamed_ | 137 |
| v403 | `unique:0x0000000010000014` | 8 bytes | _temporary / unnamed_ | 138 |
| v404 | `unique:0x000000001000001c` | 8 bytes | _temporary / unnamed_ | 69 |

#### Native High P-Code listing

```text
__uint64 = %0x00000028(0x000140001525:60) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x100)
__uint64 = %0x00000028(0x00014000152a:61) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x102)
__uint64 = RDX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xcc)
__uint64 = u0x1000001c(0x000140001527:45) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x194)
bool = %0x00000207:1(0x00014000152a:1e) implied (consumed=0xff) (internal=<native-object-address>) (create=0x4d)
code() * = %0x00000030(0x000140001525:62) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x106)
code() * = %0x00000030(0x00014000152a:63) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x108)
code() = r0x000140001522:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x60)
code() = r0x00014000152a:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x44)
int = R8:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0xcd)
int4 = #0xffffffff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x173)
int4 = RBX:4(0x00014000152a:53) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x49)
int4 = u0x10000010:4(0x00014000152a:89) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x192)
int8 = u0x10000014(0x000140001527:8a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x193)
uint4 = #0x1:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x190)
uint4 = RBX:4(0x00014000152a:1c) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x48)
uint4 = u0x1000000c:4(0x000140001517:88) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x191)
uint8 = RBX(0x000140001517:59) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0xee)
uint8 = RBX(0x000140001525:5c) (consumed=0xffffffff) (internal=<native-object-address>) (create=0xf4)
uint8 = RBX(0x00014000152a:5b) (consumed=0xffffffff) (internal=<native-object-address>) (create=0xf2)
uint8 = RBX(0x00014000152a:5d) (consumed=0xffffffff) (internal=<native-object-address>) (create=0xf6)
void * = %0x00000038(0x000140001525:64) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x10c)
void * = %0x00000038(0x000140001527:8b) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb3)
void * = %0x00000038(0x00014000152a:65) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x10e)
void * = R9(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xce)
void * = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xcb)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xca)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe2)
xunknown8 = i0x000140001525:42(free) (consumed=0x0) (internal=<native-object-address>) (create=0x101)
xunknown8 = i0x000140001525:42(free) (consumed=0x0) (internal=<native-object-address>) (create=0x107)
xunknown8 = i0x000140001525:42(free) (consumed=0x0) (internal=<native-object-address>) (create=0x10d)
xunknown8 = i0x000140001525:42(free) (consumed=0x0) (internal=<native-object-address>) (create=0xf5)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

void __cdecl
vector_constructor_iterator
          (void * param_1,__uint64 param_2,int param_3,_func_void_ptr_void_ptr * param_4)

{
  uint4 uVar1;
  uint8 uVar2;

  uVar2 = (uint8)(uint4)param_3;
  while (uVar1 = (int4)uVar2 - 1, uVar2 = (uint8)uVar1, -1 < (int4)uVar1) {
    (*param_4)(param_1);
    param_1 = (void *)((int8)param_1 + param_2);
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
__uint64 = %0x00000028(0x000140001525:60) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x100)
__uint64 = %0x00000028(0x00014000152a:61) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x102)
__uint64 = RDX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xcc)
__uint64 = u0x1000001c(0x000140001527:45) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x194)
bool = %0x00000207:1(0x00014000152a:1e) implied (consumed=0xff) (internal=<native-object-address>) (create=0x4d)
code() * = %0x00000030(0x000140001525:62) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x106)
code() * = %0x00000030(0x00014000152a:63) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x108)
code() = r0x000140001522:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x60)
code() = r0x00014000152a:1(free) (consumed=0xff) (internal=<native-object-address>) (create=0x44)
int = R8:4(i) mapped tlock nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0xcd)
int4 = #0xffffffff:4 (consumed=0xffffffff) (internal=<native-object-address>) (create=0x173)
int4 = RBX:4(0x00014000152a:53) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x49)
int4 = u0x10000010:4(0x00014000152a:89) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x192)
int8 = u0x10000014(0x000140001527:8a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x193)
uint4 = #0x1:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x190)
uint4 = RBX:4(0x00014000152a:1c) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0x48)
uint4 = u0x1000000c:4(0x000140001517:88) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x191)
uint8 = RBX(0x000140001517:59) mapped (consumed=0xffffffff) (internal=<native-object-address>) (create=0xee)
uint8 = RBX(0x000140001525:5c) (consumed=0xffffffff) (internal=<native-object-address>) (create=0xf4)
uint8 = RBX(0x00014000152a:5b) (consumed=0xffffffff) (internal=<native-object-address>) (create=0xf2)
uint8 = RBX(0x00014000152a:5d) (consumed=0xffffffff) (internal=<native-object-address>) (create=0xf6)
void * = %0x00000038(0x000140001525:64) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x10c)
void * = %0x00000038(0x000140001527:8b) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb3)
void * = %0x00000038(0x00014000152a:65) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x10e)
void * = R9(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xce)
void * = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xcb)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xca)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe2)
xunknown8 = i0x000140001525:42(free) (consumed=0x0) (internal=<native-object-address>) (create=0x101)
xunknown8 = i0x000140001525:42(free) (consumed=0x0) (internal=<native-object-address>) (create=0x107)
xunknown8 = i0x000140001525:42(free) (consumed=0x0) (internal=<native-object-address>) (create=0x10d)
xunknown8 = i0x000140001525:42(free) (consumed=0x0) (internal=<native-object-address>) (create=0xf5)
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
| `0x0000000140001517` | 3 bytes | 89, 136 | 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86 |
| `0x0000000140001520` | 2 bytes | 26 | _none_ |
| `0x0000000140001525` | 2 bytes | 66, 92, 96, 98, 100 | 153, 154, 155, 156, 157, 158, 159, 160, 161, 162, 163, 164, 165, 166 |
| `0x0000000140001527` | 3 bytes | 69, 138, 139 | 170, 171, 172, 173, 174, 175, 176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191, 192, 193, 194, 195, 196, 197, 198, 199 |
| `0x000000014000152a` | 2 bytes | 28, 30, 83, 91, 93, 97, 99, 101, 137 | 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146 |
| `0x000000014000152c` | 2 bytes | 37 | 91, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146 |
| `0x0000000140001542` | 1 bytes | 62 | 206, 207 |

#### Debug instruction-to-C anchors

These debugger-oriented mappings associate each instruction with one source-line anchor; they are separate from the exact native Clang/P-Code provenance above.

| Machine address | Instruction length | C markup anchor | Mapping kind |
| --- | ---: | ---: | --- |
| `0x0000000140001500` | 5 bytes | 65 | data flow |
| `0x0000000140001505` | 5 bytes | 170 | data flow |
| `0x000000014000150a` | 5 bytes | 153 | data flow |
| `0x000000014000150f` | 1 bytes | 153 | data flow |
| `0x0000000140001510` | 4 bytes | 153 | coverage |
| `0x0000000140001514` | 3 bytes | 153 | data flow |
| `0x0000000140001517` | 3 bytes | 65 | semantic |
| `0x000000014000151a` | 3 bytes | 170 | data flow |
| `0x000000014000151d` | 3 bytes | 153 | data flow |
| `0x0000000140001520` | 2 bytes | 153 | coverage |
| `0x0000000140001522` | 3 bytes | 153 | data flow |
| `0x0000000140001525` | 2 bytes | 153 | semantic |
| `0x0000000140001527` | 3 bytes | 170 | semantic |
| `0x000000014000152a` | 2 bytes | 95 | semantic |
| `0x000000014000152c` | 2 bytes | 133 | semantic |
| `0x000000014000152e` | 5 bytes | 133 | data flow |
| `0x0000000140001533` | 5 bytes | 170 | data flow |
| `0x0000000140001538` | 5 bytes | 153 | data flow |
| `0x000000014000153d` | 4 bytes | 170 | coverage |
| `0x0000000140001541` | 1 bytes | 170 | data flow |
| `0x0000000140001542` | 1 bytes | 206 | semantic |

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
| 10 | 3 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 11 | 3 | _none_ | funcname | vector_constructor_iterator | yes | _none_ |  | _none_ |  | _none_ |
| 12 | 3 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 13 | 3 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 14 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 15 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 16 | 15 | _none_ | type | void * | yes | _none_ |  | _none_ |  | _none_ |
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
| 30 | 29 | _none_ | type | int | yes | _none_ |  | _none_ |  | _none_ |
| 31 | 29 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 32 | 29 | _none_ | variable | param_3 | yes | _none_ |  | _none_ |  | _none_ |
| 33 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 34 | 3 | _none_ | syntax | , | yes | _none_ |  | _none_ |  | _none_ |
| 35 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 36 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 37 | 36 | _none_ | type | _func_void_ptr_void_ptr * | yes | _none_ |  | _none_ |  | _none_ |
| 38 | 36 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 39 | 36 | _none_ | variable | param_4 | yes | _none_ |  | _none_ |  | _none_ |
| 40 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 41 | 3 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 42 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 43 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 44 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 45 | 0 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 46 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 47 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 48 | 47 | _none_ | type | uint4 | yes | _none_ |  | _none_ |  | _none_ |
| 49 | 47 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 50 | 47 | _none_ | variable | uVar1 | yes | _none_ |  | _none_ |  | _none_ |
| 51 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 52 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 53 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 54 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 55 | 54 | _none_ | type | uint8 | yes | _none_ |  | _none_ |  | _none_ |
| 56 | 54 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 57 | 54 | _none_ | variable | uVar2 | yes | _none_ |  | _none_ |  | _none_ |
| 58 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 59 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 60 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 61 | 0 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 62 | 61 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 63 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 64 | 62 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 65 | 62 | 65 | statement |  | no | 89 | 89, 136 | _none_ |  | `0x0000000140001517` |
| 66 | 65 | 65 | variable | uVar2 | yes | 89 | 89, 136 | 238 |  | `0x0000000140001517` |
| 67 | 65 | 65 | syntax |  | yes | _none_ | 89, 136 | _none_ |  | `0x0000000140001517` |
| 68 | 65 | 65 | op | = | yes | 89 | 89, 136 | _none_ |  | `0x0000000140001517` |
| 69 | 65 | 65 | syntax |  | yes | _none_ | 89, 136 | _none_ |  | `0x0000000140001517` |
| 70 | 65 | 65 | syntax | ( | yes | _none_ | 89, 136 | _none_ |  | `0x0000000140001517` |
| 71 | 65 | 65 | syntax |  | yes | _none_ | 89, 136 | _none_ |  | `0x0000000140001517` |
| 72 | 65 | 65 | type | uint8 | yes | _none_ | 89, 136 | _none_ |  | `0x0000000140001517` |
| 73 | 65 | 65 | syntax |  | yes | _none_ | 89, 136 | _none_ |  | `0x0000000140001517` |
| 74 | 65 | 65 | syntax |  | yes | _none_ | 89, 136 | _none_ |  | `0x0000000140001517` |
| 75 | 65 | 65 | syntax |  | yes | _none_ | 89, 136 | _none_ |  | `0x0000000140001517` |
| 76 | 65 | 65 | syntax | ) | yes | _none_ | 89, 136 | _none_ |  | `0x0000000140001517` |
| 77 | 65 | 65 | syntax |  | yes | _none_ | 89, 136 | _none_ |  | `0x0000000140001517` |
| 78 | 65 | 65 | syntax | ( | yes | _none_ | 89, 136 | _none_ |  | `0x0000000140001517` |
| 79 | 65 | 65 | syntax |  | yes | _none_ | 89, 136 | _none_ |  | `0x0000000140001517` |
| 80 | 65 | 65 | type | uint4 | yes | _none_ | 89, 136 | _none_ |  | `0x0000000140001517` |
| 81 | 65 | 65 | syntax |  | yes | _none_ | 89, 136 | _none_ |  | `0x0000000140001517` |
| 82 | 65 | 65 | syntax |  | yes | _none_ | 89, 136 | _none_ |  | `0x0000000140001517` |
| 83 | 65 | 65 | syntax |  | yes | _none_ | 89, 136 | _none_ |  | `0x0000000140001517` |
| 84 | 65 | 65 | syntax | ) | yes | _none_ | 89, 136 | _none_ |  | `0x0000000140001517` |
| 85 | 65 | 65 | syntax |  | yes | _none_ | 89, 136 | _none_ |  | `0x0000000140001517` |
| 86 | 65 | 65 | variable | param_3 | yes | 136 | 89, 136 | 205 |  | `0x0000000140001517` |
| 87 | 62 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 88 | 62 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 89 | 61 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 90 | 89 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 91 | 89 | _none_ | op | while | yes | 37 | 37 | _none_ |  | `0x000000014000152c` |
| 92 | 89 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 93 | 89 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 94 | 89 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 95 | 89 | 95 | statement |  | no | 28 | 28, 83 | _none_ |  | `0x000000014000152a` |
| 96 | 95 | 95 | variable | uVar1 | yes | 28 | 28, 83 | 72 |  | `0x000000014000152a` |
| 97 | 95 | 95 | syntax |  | yes | _none_ | 28, 83 | _none_ |  | `0x000000014000152a` |
| 98 | 95 | 95 | op | = | yes | 28 | 28, 83 | _none_ |  | `0x000000014000152a` |
| 99 | 95 | 95 | syntax |  | yes | _none_ | 28, 83 | _none_ |  | `0x000000014000152a` |
| 100 | 95 | 95 | syntax | ( | yes | _none_ | 28, 83 | _none_ |  | `0x000000014000152a` |
| 101 | 95 | 95 | syntax |  | yes | _none_ | 28, 83 | _none_ |  | `0x000000014000152a` |
| 102 | 95 | 95 | type | int4 | yes | _none_ | 28, 83 | _none_ |  | `0x000000014000152a` |
| 103 | 95 | 95 | syntax |  | yes | _none_ | 28, 83 | _none_ |  | `0x000000014000152a` |
| 104 | 95 | 95 | syntax |  | yes | _none_ | 28, 83 | _none_ |  | `0x000000014000152a` |
| 105 | 95 | 95 | syntax |  | yes | _none_ | 28, 83 | _none_ |  | `0x000000014000152a` |
| 106 | 95 | 95 | syntax | ) | yes | _none_ | 28, 83 | _none_ |  | `0x000000014000152a` |
| 107 | 95 | 95 | syntax |  | yes | _none_ | 28, 83 | _none_ |  | `0x000000014000152a` |
| 108 | 95 | 95 | variable | uVar2 | yes | 83 | 28, 83 | 246 |  | `0x000000014000152a` |
| 109 | 95 | 95 | syntax |  | yes | _none_ | 28, 83 | _none_ |  | `0x000000014000152a` |
| 110 | 95 | 95 | op | - | yes | 28 | 28, 83 | _none_ |  | `0x000000014000152a` |
| 111 | 95 | 95 | syntax |  | yes | _none_ | 28, 83 | _none_ |  | `0x000000014000152a` |
| 112 | 95 | 95 | variable | 1 | yes | 28 | 28, 83 | 400 |  | `0x000000014000152a` |
| 113 | 89 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 114 | 89 | _none_ | syntax | , | yes | _none_ |  | _none_ |  | _none_ |
| 115 | 89 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 116 | 89 | 116 | statement |  | no | 91 | 91 | _none_ |  | `0x000000014000152a` |
| 117 | 116 | 116 | variable | uVar2 | yes | 91 | 91 | 242 |  | `0x000000014000152a` |
| 118 | 116 | 116 | syntax |  | yes | _none_ | 91 | _none_ |  | `0x000000014000152a` |
| 119 | 116 | 116 | op | = | yes | 91 | 91 | _none_ |  | `0x000000014000152a` |
| 120 | 116 | 116 | syntax |  | yes | _none_ | 91 | _none_ |  | `0x000000014000152a` |
| 121 | 116 | 116 | syntax | ( | yes | _none_ | 91 | _none_ |  | `0x000000014000152a` |
| 122 | 116 | 116 | syntax |  | yes | _none_ | 91 | _none_ |  | `0x000000014000152a` |
| 123 | 116 | 116 | type | uint8 | yes | _none_ | 91 | _none_ |  | `0x000000014000152a` |
| 124 | 116 | 116 | syntax |  | yes | _none_ | 91 | _none_ |  | `0x000000014000152a` |
| 125 | 116 | 116 | syntax |  | yes | _none_ | 91 | _none_ |  | `0x000000014000152a` |
| 126 | 116 | 116 | syntax |  | yes | _none_ | 91 | _none_ |  | `0x000000014000152a` |
| 127 | 116 | 116 | syntax | ) | yes | _none_ | 91 | _none_ |  | `0x000000014000152a` |
| 128 | 116 | 116 | syntax |  | yes | _none_ | 91 | _none_ |  | `0x000000014000152a` |
| 129 | 116 | 116 | variable | uVar1 | yes | 91 | 91 | 72 |  | `0x000000014000152a` |
| 130 | 89 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 131 | 89 | _none_ | syntax | , | yes | _none_ |  | _none_ |  | _none_ |
| 132 | 89 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 133 | 89 | 133 | statement |  | no | 37 | 30, 37, 137 | _none_ |  | `0x000000014000152a`, `0x000000014000152c` |
| 134 | 133 | 133 | variable | -1 | yes | 30 | 30, 37, 137 | 371 |  | `0x000000014000152a`, `0x000000014000152c` |
| 135 | 133 | 133 | syntax |  | yes | _none_ | 30, 37, 137 | _none_ |  | `0x000000014000152a`, `0x000000014000152c` |
| 136 | 133 | 133 | op | < | yes | 30 | 30, 37, 137 | _none_ |  | `0x000000014000152a`, `0x000000014000152c` |
| 137 | 133 | 133 | syntax |  | yes | _none_ | 30, 37, 137 | _none_ |  | `0x000000014000152a`, `0x000000014000152c` |
| 138 | 133 | 133 | syntax | ( | yes | _none_ | 30, 37, 137 | _none_ |  | `0x000000014000152a`, `0x000000014000152c` |
| 139 | 133 | 133 | syntax |  | yes | _none_ | 30, 37, 137 | _none_ |  | `0x000000014000152a`, `0x000000014000152c` |
| 140 | 133 | 133 | type | int4 | yes | _none_ | 30, 37, 137 | _none_ |  | `0x000000014000152a`, `0x000000014000152c` |
| 141 | 133 | 133 | syntax |  | yes | _none_ | 30, 37, 137 | _none_ |  | `0x000000014000152a`, `0x000000014000152c` |
| 142 | 133 | 133 | syntax |  | yes | _none_ | 30, 37, 137 | _none_ |  | `0x000000014000152a`, `0x000000014000152c` |
| 143 | 133 | 133 | syntax |  | yes | _none_ | 30, 37, 137 | _none_ |  | `0x000000014000152a`, `0x000000014000152c` |
| 144 | 133 | 133 | syntax | ) | yes | _none_ | 30, 37, 137 | _none_ |  | `0x000000014000152a`, `0x000000014000152c` |
| 145 | 133 | 133 | syntax |  | yes | _none_ | 30, 37, 137 | _none_ |  | `0x000000014000152a`, `0x000000014000152c` |
| 146 | 133 | 133 | variable | uVar1 | yes | 137 | 30, 37, 137 | 72 |  | `0x000000014000152a`, `0x000000014000152c` |
| 147 | 89 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 148 | 89 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 149 | 89 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 150 | 89 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 151 | 89 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 152 | 151 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 153 | 151 | 153 | statement |  | no | 66 | 66 | _none_ |  | `0x0000000140001525` |
| 154 | 153 | 153 | syntax | ( | yes | _none_ | 66 | _none_ |  | `0x0000000140001525` |
| 155 | 153 | 153 | syntax |  | yes | _none_ | 66 | _none_ |  | `0x0000000140001525` |
| 156 | 153 | 153 | op | * | yes | 66 | 66 | _none_ |  | `0x0000000140001525` |
| 157 | 153 | 153 | syntax |  | yes | _none_ | 66 | _none_ |  | `0x0000000140001525` |
| 158 | 153 | 153 | variable | param_4 | yes | 66 | 66 | 264 |  | `0x0000000140001525` |
| 159 | 153 | 153 | syntax |  | yes | _none_ | 66 | _none_ |  | `0x0000000140001525` |
| 160 | 153 | 153 | syntax | ) | yes | _none_ | 66 | _none_ |  | `0x0000000140001525` |
| 161 | 153 | 153 | syntax |  | yes | _none_ | 66 | _none_ |  | `0x0000000140001525` |
| 162 | 153 | 153 | syntax | ( | yes | _none_ | 66 | _none_ |  | `0x0000000140001525` |
| 163 | 153 | 153 | syntax |  | yes | _none_ | 66 | _none_ |  | `0x0000000140001525` |
| 164 | 153 | 153 | variable | param_1 | yes | 66 | 66 | 270 |  | `0x0000000140001525` |
| 165 | 153 | 153 | syntax |  | yes | _none_ | 66 | _none_ |  | `0x0000000140001525` |
| 166 | 153 | 153 | syntax | ) | yes | _none_ | 66 | _none_ |  | `0x0000000140001525` |
| 167 | 151 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 168 | 151 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 169 | 151 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 170 | 151 | 170 | statement |  | no | 139 | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 171 | 170 | 170 | variable | param_1 | yes | 139 | 69, 138, 139 | 179 |  | `0x0000000140001527` |
| 172 | 170 | 170 | syntax |  | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 173 | 170 | 170 | op | = | yes | 139 | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 174 | 170 | 170 | syntax |  | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 175 | 170 | 170 | syntax | ( | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 176 | 170 | 170 | syntax |  | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 177 | 170 | 170 | type | void * | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 178 | 170 | 170 | syntax |  | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 179 | 170 | 170 | syntax |  | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 180 | 170 | 170 | syntax |  | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 181 | 170 | 170 | syntax | ) | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 182 | 170 | 170 | syntax |  | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 183 | 170 | 170 | syntax | ( | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 184 | 170 | 170 | syntax |  | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 185 | 170 | 170 | syntax | ( | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 186 | 170 | 170 | syntax |  | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 187 | 170 | 170 | type | int8 | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 188 | 170 | 170 | syntax |  | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 189 | 170 | 170 | syntax |  | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 190 | 170 | 170 | syntax |  | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 191 | 170 | 170 | syntax | ) | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 192 | 170 | 170 | syntax |  | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 193 | 170 | 170 | variable | param_1 | yes | 138 | 69, 138, 139 | 268 |  | `0x0000000140001527` |
| 194 | 170 | 170 | syntax |  | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 195 | 170 | 170 | op | + | yes | 69 | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 196 | 170 | 170 | syntax |  | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 197 | 170 | 170 | variable | param_2 | yes | 69 | 69, 138, 139 | 256 |  | `0x0000000140001527` |
| 198 | 170 | 170 | syntax |  | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 199 | 170 | 170 | syntax | ) | yes | _none_ | 69, 138, 139 | _none_ |  | `0x0000000140001527` |
| 200 | 151 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 201 | 151 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 202 | 89 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 203 | 89 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 204 | 61 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 205 | 204 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 206 | 204 | 206 | statement |  | no | 62 | 62 | _none_ |  | `0x0000000140001542` |
| 207 | 206 | 206 | op | return | yes | 62 | 62 | _none_ |  | `0x0000000140001542` |
| 208 | 204 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 209 | 204 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 210 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 211 | 0 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 212 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 213 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |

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
    <break indent="0"/>
    <funcname color="0x3">vector_constructor_iterator</funcname>
    <break indent="10"/>
    <syntax open="70">(</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000000">
      <type color="0x2" id="0xeb85233ac29a7283">void *</type>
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
      <type color="0x2" id="0xc00000fe2e3c3bdf">int</type>
      <syntax> </syntax>
      <variable color="0x6">param_3</variable>
    </vardecl>
    <syntax></syntax>
    <syntax>,</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000003">
      <type color="0x2" id="0xca86cd520fcf4193">_func_void_ptr_void_ptr *</type>
      <syntax> </syntax>
      <variable color="0x6">param_4</variable>
    </vardecl>
    <syntax></syntax>
    <syntax close="70">)</syntax>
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
  <vardecl symref="0x4000000000000006">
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
      <statement opref="0x59">
        <variable color="0x4" varref="0xee" opref="0x59">uVar2</variable>
        <syntax> </syntax>
        <op opref="0x59">=</op>
        <syntax> </syntax>
        <syntax open="89">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc0008520c2902193">uint8</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="89">)</syntax>
        <syntax></syntax>
        <syntax open="92">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc0008520c290219f">uint4</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="92">)</syntax>
        <syntax></syntax>
        <variable color="0x6" varref="0xcd" opref="0x88">param_3</variable>
      </statement>
      <syntax></syntax>
      <syntax>;</syntax>
    </block>
    <block blockref="1">
      <break indent="2"/>
      <op color="0x0" opref="0x25">while</op>
      <syntax> </syntax>
      <syntax open="95">(</syntax>
      <syntax></syntax>
      <statement opref="0x1c">
        <variable color="0x4" varref="0x48" opref="0x1c">uVar1</variable>
        <syntax> </syntax>
        <op opref="0x1c">=</op>
        <syntax> </syntax>
        <syntax open="100">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc000fe2ec290219f">int4</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="100">)</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0xf6" opref="0x53">uVar2</variable>
        <syntax> </syntax>
        <op opref="0x1c">-</op>
        <syntax> </syntax>
        <variable color="0x5" varref="0x190" opref="0x1c">1</variable>
      </statement>
      <syntax></syntax>
      <syntax>,</syntax>
      <syntax> </syntax>
      <statement opref="0x5b">
        <variable color="0x4" varref="0xf2" opref="0x5b">uVar2</variable>
        <syntax> </syntax>
        <op opref="0x5b">=</op>
        <syntax> </syntax>
        <syntax open="105">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc0008520c2902193">uint8</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="105">)</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x48" opref="0x5b">uVar1</variable>
      </statement>
      <syntax></syntax>
      <syntax>,</syntax>
      <syntax> </syntax>
      <statement opref="0x25">
        <variable color="0x5" varref="0x173" opref="0x1e">-1</variable>
        <syntax> </syntax>
        <op opref="0x1e">&lt;</op>
        <syntax> </syntax>
        <syntax open="111">(</syntax>
        <syntax></syntax>
        <type color="0x2" id="0xc000fe2ec290219f">int4</type>
        <syntax></syntax>
        <syntax></syntax>
        <syntax></syntax>
        <syntax close="111">)</syntax>
        <syntax></syntax>
        <variable color="0x4" varref="0x48" opref="0x89">uVar1</variable>
      </statement>
      <syntax></syntax>
      <syntax close="95">)</syntax>
      <syntax> </syntax>
      <syntax>{</syntax>
      <block blockref="2">
        <break indent="4"/>
        <statement opref="0x42">
          <syntax open="117">(</syntax>
          <syntax></syntax>
          <op opref="0x42">*</op>
          <syntax></syntax>
          <variable color="0x6" varref="0x108" opref="0x42">param_4</variable>
          <syntax></syntax>
          <syntax close="117">)</syntax>
          <syntax></syntax>
          <syntax open="118">(</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x10e" opref="0x42">param_1</variable>
          <syntax></syntax>
          <syntax close="118">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
        <break indent="4"/>
        <statement opref="0x8b">
          <variable color="0x6" varref="0xb3" opref="0x8b">param_1</variable>
          <syntax> </syntax>
          <op opref="0x8b">=</op>
          <syntax> </syntax>
          <syntax open="122">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xeb85233ac29a7283">void *</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="122">)</syntax>
          <syntax></syntax>
          <syntax open="124">(</syntax>
          <syntax></syntax>
          <syntax open="126">(</syntax>
          <syntax></syntax>
          <type color="0x2" id="0xc000fe2ec2902193">int8</type>
          <syntax></syntax>
          <syntax></syntax>
          <syntax></syntax>
          <syntax close="126">)</syntax>
          <syntax></syntax>
          <variable color="0x6" varref="0x10c" opref="0x8a">param_1</variable>
          <syntax> </syntax>
          <op opref="0x45">+</op>
          <syntax> </syntax>
          <variable color="0x6" varref="0x100" opref="0x45">param_2</variable>
          <syntax></syntax>
          <syntax close="124">)</syntax>
        </statement>
        <syntax></syntax>
        <syntax>;</syntax>
      </block>
      <break indent="2"/>
      <syntax>}</syntax>
    </block>
    <block blockref="3">
      <break indent="2"/>
      <statement opref="0x3e">
        <op color="0x0" opref="0x3e">return</op>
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

