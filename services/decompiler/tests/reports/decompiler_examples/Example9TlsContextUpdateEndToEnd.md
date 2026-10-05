# Real-Binary Decompiler Function Report

> Complete machine-code fixtures passed through the compiled x86-64 SLEIGH language and native decompiler. This report preserves the decoder input, low P-Code, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `Example9TlsContextUpdateEndToEnd`
- **Input format:** bounded function bytes; mapped SLEIGH read-ahead padding is excluded
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; input bytes, decoded addresses, and low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## Example9TlsContextUpdateEndToEnd

> Example 9: the complete TLS-backed event context update helper.

### Overview

| Fact | Value |
| --- | --- |
| Function | `Example9TlsContextUpdateEndToEnd` |
| Entry | `0x0000000141500e30` |
| Function interval (end exclusive) | `[0x0000000141500e30, 0x0000000141500e57)` |
| Input size | 39 bytes |
| Decoded instructions | 9 |
| SLEIGH P-Code operations | 26 |
| Native SSA operations / Varnodes | 20 / 33 |
| CFG blocks | 1 |
| Decoder context | addrsize=2, opsize=1, rexprefix=0, longMode=1 |
| C output size | 273 characters |

### INPUT

#### Decoder and bounded function image

- **Processor language:** `x86-64.sla`
- **SLEIGH context:** addrsize=2, opsize=1, rexprefix=0, longMode=1
- **Code entry:** `0x0000000141500e30`
- **Mapped input bytes:** 39 (the function's bounded range)

### Exact function bytes

The bytes below are the bounded function image supplied to the decoder; read-ahead padding is excluded.

0x0000000141500e30  48 8b 51 10 65 48 8b 0c 25 58 00 00 00 8b 05 29
0x0000000141500e40  73 7e 01 48 8b 04 c1 41 b8 30 08 00 00 4a 8b 0c
0x0000000141500e50  00 8b 02 89 41 68 c3

### SLEIGH assembly listing

| Address | Length | Bytes | Instruction | Low P-Code ops | Flow |
| --- | ---: | --- | --- | ---: | --- |
| `0x0000000141500e30` | 4 | `48 8b 51 10` | `MOV RDX,qword ptr [RCX + 0x10]` | 3 | sequential |
| `0x0000000141500e34` | 9 | `65 48 8b 0c 25 58 00 00 00` | `MOV RCX,qword ptr GS:[0x58]` | 3 | sequential |
| `0x0000000141500e3d` | 6 | `8b 05 29 73 7e 01` | `MOV EAX,dword ptr [0x142ce816c]` | 2 | sequential |
| `0x0000000141500e43` | 4 | `48 8b 04 c1` | `MOV RAX,qword ptr [RCX + RAX*0x8]` | 4 | sequential |
| `0x0000000141500e47` | 6 | `41 b8 30 08 00 00` | `MOV R8D,0x830` | 1 | sequential |
| `0x0000000141500e4d` | 4 | `4a 8b 0c 00` | `MOV RCX,qword ptr [RAX + R8*0x1]` | 4 | sequential |
| `0x0000000141500e51` | 2 | `8b 02` | `MOV EAX,dword ptr [RDX]` | 3 | sequential |
| `0x0000000141500e53` | 3 | `89 41 68` | `MOV dword ptr [RCX + 0x68],EAX` | 3 | sequential |
| `0x0000000141500e56` | 1 | `c3` | `RET` | 3 | return; terminal |

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | void |
| Calling convention | default |
| Full prototype | void default (longlong param_1 @ register:0x0000000000000008:8) |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| param_1 | longlong | `register:0x0000000000000008:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| longlong | 8 bytes | signed integer | true | _no additional definition_ |
| void | _description unavailable_ | _unclassified_ |  | _Type provider returned no matching record._ |

## Low P-Code (SLEIGH output)

This is the complete low-level P-Code materialized from the supplied instruction bytes before native high-level analysis.

```text
0
Basic Block 0 0x000141500e30-0x000141500e56
0x000141500e30:0:	u0x00008f00(0x000141500e30:0) = RCX(free) + #0x10
0x000141500e30:1:	u0x00023e00(0x000141500e30:1) = *(ram,u0x00008f00(free))
0x000141500e30:2:	RDX(0x000141500e30:2) = u0x00023e00(free)
0x000141500e34:3:	u0x0000c900(0x000141500e34:3) = %0x00000118(free) + #0x58
0x000141500e34:4:	u0x00023e00(0x000141500e34:4) = *(ram,u0x0000c900(free))
0x000141500e34:5:	RCX(0x000141500e34:5) = u0x00023e00(free)
0x000141500e3d:6:	RAX:4(0x000141500e3d:6) = r0x000142ce816c:4(free)
0x000141500e3d:7:	RAX(0x000141500e3d:7) = ZEXT48(RAX:4(free))
0x000141500e43:8:	u0x00009300(0x000141500e43:8) = RAX(free) * #0x8
0x000141500e43:9:	u0x00009500(0x000141500e43:9) = RCX(free) + u0x00009300(free)
0x000141500e43:a:	u0x00023e00(0x000141500e43:a) = *(ram,u0x00009500(free))
0x000141500e43:b:	RAX(0x000141500e43:b) = u0x00023e00(free)
0x000141500e47:c:	R8(0x000141500e47:c) = #0x830
0x000141500e4d:d:	u0x00009300(0x000141500e4d:d) = R8(free) * #0x1
0x000141500e4d:e:	u0x00009500(0x000141500e4d:e) = RAX(free) + u0x00009300(free)
0x000141500e4d:f:	u0x00023e00(0x000141500e4d:f) = *(ram,u0x00009500(free))
0x000141500e4d:10:	RCX(0x000141500e4d:10) = u0x00023e00(free)
0x000141500e51:11:	u0x00023d00:4(0x000141500e51:11) = *(ram,RDX(free))
0x000141500e51:12:	RAX:4(0x000141500e51:12) = u0x00023d00:4(free)
0x000141500e51:13:	RAX(0x000141500e51:13) = ZEXT48(RAX:4(free))
0x000141500e53:14:	u0x00008f00(0x000141500e53:14) = RCX(free) + #0x68
0x000141500e53:15:	u0x0000d400:4(0x000141500e53:15) = RAX:4(free)
0x000141500e53:16:	*(ram,u0x00008f00(free)) = u0x0000d400:4(free)
0x000141500e56:17:	%0x00000288(0x000141500e56:17) = *(ram,RSP(free))
0x000141500e56:18:	RSP(0x000141500e56:18) = RSP(free) + #0x8
0x000141500e56:19:	return(%0x00000288(free))
```

## Control-Flow Graph

### Control-flow graph

The diagram groups the SLEIGH instruction stream into basic blocks and uses decoded direct branch targets. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000141500e30–0x0000000141500e56 · 9 instructions&lt;br/&gt;RET"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000141500e30–0x0000000141500e56` | 9 | `RET` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  Basic Block 0 0x000141500e30-0x000141500e56
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000141500e30"]
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `ram` | `0x0000000141500e30` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| _none_ |  |  |  |  |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_0["v0 · unique:0x0000000000008f00 · 8 bytes"]
  vn_2["v2 · const:0x0000000000000010 · 8 bytes"]
  vn_3["v3 · unique:0x0000000000023e00 · 8 bytes"]
  vn_4["v4 · const:native_object_1 · 8 bytes"]
  vn_8["v8 · unique:0x000000000000c900 · 8 bytes"]
  vn_10["v10 · const:0x0000000000000058 · 8 bytes"]
  vn_11["v11 · unique:0x0000000000023e00 · 8 bytes"]
  vn_12["v12 · const:native_object_1 · 8 bytes"]
  vn_20["v20 · unique:0x0000000000009300 · 8 bytes"]
  vn_22["v22 · const:0x0000000000000008 · 8 bytes"]
  vn_23["v23 · unique:0x0000000000009500 · 8 bytes"]
  vn_26["v26 · unique:0x0000000000023e00 · 8 bytes"]
  vn_27["v27 · const:native_object_1 · 8 bytes"]
  vn_36["v36 · unique:0x0000000000009500 · 8 bytes"]
  vn_39["v39 · unique:0x0000000000023e00 · 8 bytes"]
  vn_40["v40 · const:native_object_1 · 8 bytes"]
  vn_44["v44 · unique:0x0000000000023d00 · 4 bytes"]
  vn_45["v45 · const:native_object_1 · 8 bytes"]
  vn_51["v51 · unique:0x0000000000008f00 · 8 bytes"]
  vn_53["v53 · const:0x0000000000000068 · 8 bytes"]
  vn_56["v56 · const:native_object_1 · 8 bytes"]
  vn_66["v66 · const:0x0000000000000000 · 8 bytes"]
  vn_67["v67 · register:0x0000000000000008 · 8 bytes · param_1"]
  vn_68["v68 · ram:0x0000000142ce816c · 4 bytes · DAT_142ce816c"]
  vn_79["v79 · register:0x0000000000000000 · 8 bytes"]
  vn_85["v85 · register:0x0000000000000118 · 8 bytes · in_register_00000118"]
  vn_87["v87 · ram:0x0000000142ce816c · 4 bytes · DAT_142ce816c"]
  vn_93["v93 · const:0x0000000000000830 · 8 bytes"]
  vn_97["v97 · unique:0x0000000010000000 · 8 bytes"]
  vn_98["v98 · unique:0x0000000010000008 · 8 bytes"]
  vn_99["v99 · unique:0x0000000010000010 · 8 bytes"]
  vn_100["v100 · unique:0x0000000010000018 · 8 bytes"]
  vn_101["v101 · unique:0x0000000010000020 · 8 bytes"]
  op_0{"op 0 · + · 0x0000000141500e30"}
  vn_67 -->|in 0| op_0
  vn_2 -->|in 1| op_0
  op_0 -->|out| vn_97
  op_1{"op 1 · load · 0x0000000141500e30"}
  vn_4 -->|in 0| op_1
  vn_0 -->|in 1| op_1
  op_1 -->|out| vn_3
  op_3{"op 3 · + · 0x0000000141500e34"}
  vn_85 -->|in 0| op_3
  vn_10 -->|in 1| op_3
  op_3 -->|out| vn_98
  op_4{"op 4 · load · 0x0000000141500e34"}
  vn_12 -->|in 0| op_4
  vn_8 -->|in 1| op_4
  op_4 -->|out| vn_11
  op_8{"op 8 · * · 0x0000000141500e43"}
  vn_79 -->|in 0| op_8
  vn_22 -->|in 1| op_8
  op_8 -->|out| vn_20
  op_9{"op 9 · + · 0x0000000141500e43"}
  vn_11 -->|in 0| op_9
  vn_20 -->|in 1| op_9
  op_9 -->|out| vn_99
  op_10{"op 10 · load · 0x0000000141500e43"}
  vn_27 -->|in 0| op_10
  vn_23 -->|in 1| op_10
  op_10 -->|out| vn_26
  op_14{"op 14 · + · 0x0000000141500e4d"}
  vn_26 -->|in 0| op_14
  vn_93 -->|in 1| op_14
  op_14 -->|out| vn_100
  op_15{"op 15 · load · 0x0000000141500e4d"}
  vn_40 -->|in 0| op_15
  vn_36 -->|in 1| op_15
  op_15 -->|out| vn_39
  op_17{"op 17 · load · 0x0000000141500e51"}
  vn_45 -->|in 0| op_17
  vn_3 -->|in 1| op_17
  op_17 -->|out| vn_44
  op_20{"op 20 · + · 0x0000000141500e53"}
  vn_39 -->|in 0| op_20
  vn_53 -->|in 1| op_20
  op_20 -->|out| vn_101
  op_22{"op 22 · store · 0x0000000141500e53"}
  vn_56 -->|in 0| op_22
  vn_51 -->|in 1| op_22
  vn_44 -->|in 2| op_22
  op_25{"op 25 · return · 0x0000000141500e56"}
  vn_66 -->|in 0| op_25
  op_26{"op 26 · copy · 0x0000000141500e56"}
  vn_87 -->|in 0| op_26
  op_26 -->|out| vn_68
  op_31{"op 31 · ZEXT · 0x0000000141500e3d"}
  vn_87 -->|in 0| op_31
  op_31 -->|out| vn_79
  op_36{"op 36 · (cast) · 0x0000000141500e30"}
  vn_97 -->|in 0| op_36
  op_36 -->|out| vn_0
  op_37{"op 37 · (cast) · 0x0000000141500e34"}
  vn_98 -->|in 0| op_37
  op_37 -->|out| vn_8
  op_38{"op 38 · (cast) · 0x0000000141500e43"}
  vn_99 -->|in 0| op_38
  op_38 -->|out| vn_23
  op_39{"op 39 · (cast) · 0x0000000141500e4d"}
  vn_100 -->|in 0| op_39
  op_39 -->|out| vn_36
  op_40{"op 40 · (cast) · 0x0000000141500e53"}
  vn_101 -->|in 0| op_40
  op_40 -->|out| vn_51
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_2 varnode
  class vn_3 varnode
  class vn_4 varnode
  class vn_8 varnode
  class vn_10 varnode
  class vn_11 varnode
  class vn_12 varnode
  class vn_20 varnode
  class vn_22 varnode
  class vn_23 varnode
  class vn_26 varnode
  class vn_27 varnode
  class vn_36 varnode
  class vn_39 varnode
  class vn_40 varnode
  class vn_44 varnode
  class vn_45 varnode
  class vn_51 varnode
  class vn_53 varnode
  class vn_56 varnode
  class vn_66 varnode
  class vn_67 varnode
  class vn_68 varnode
  class vn_79 varnode
  class vn_85 varnode
  class vn_87 varnode
  class vn_93 varnode
  class vn_97 varnode
  class vn_98 varnode
  class vn_99 varnode
  class vn_100 varnode
  class vn_101 varnode
  class op_0 operation
  class op_1 operation
  class op_3 operation
  class op_4 operation
  class op_8 operation
  class op_9 operation
  class op_10 operation
  class op_14 operation
  class op_15 operation
  class op_17 operation
  class op_20 operation
  class op_22 operation
  class op_25 operation
  class op_26 operation
  class op_31 operation
  class op_36 operation
  class op_37 operation
  class op_38 operation
  class op_39 operation
  class op_40 operation
```

- **Operations:** 20
- **Varnodes:** 33

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 0 | `0x0000000141500e30` | `+` | 0 | v67, v2 | v97 |
| 1 | `0x0000000141500e30` | `load` | 0 | v4, v0 | v3 |
| 3 | `0x0000000141500e34` | `+` | 0 | v85, v10 | v98 |
| 4 | `0x0000000141500e34` | `load` | 0 | v12, v8 | v11 |
| 8 | `0x0000000141500e43` | `*` | 0 | v79, v22 | v20 |
| 9 | `0x0000000141500e43` | `+` | 0 | v11, v20 | v99 |
| 10 | `0x0000000141500e43` | `load` | 0 | v27, v23 | v26 |
| 14 | `0x0000000141500e4d` | `+` | 0 | v26, v93 | v100 |
| 15 | `0x0000000141500e4d` | `load` | 0 | v40, v36 | v39 |
| 17 | `0x0000000141500e51` | `load` | 0 | v45, v3 | v44 |
| 20 | `0x0000000141500e53` | `+` | 0 | v39, v53 | v101 |
| 22 | `0x0000000141500e53` | `store` | 0 | v56, v51, v44 | _none_ |
| 25 | `0x0000000141500e56` | `return` | 0 | v66 | _none_ |
| 26 | `0x0000000141500e56` | `copy` | 0 | v87 | v68 |
| 31 | `0x0000000141500e3d` | `ZEXT` | 0 | v87 | v79 |
| 36 | `0x0000000141500e30` | `(cast)` | 0 | v97 | v0 |
| 37 | `0x0000000141500e34` | `(cast)` | 0 | v98 | v8 |
| 38 | `0x0000000141500e43` | `(cast)` | 0 | v99 | v23 |
| 39 | `0x0000000141500e4d` | `(cast)` | 0 | v100 | v36 |
| 40 | `0x0000000141500e53` | `(cast)` | 0 | v101 | v51 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v0 | `unique:0x0000000000008f00` | 8 bytes | _temporary / unnamed_ | 36 |
| v2 | `const:0x0000000000000010` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v3 | `unique:0x0000000000023e00` | 8 bytes | _temporary / unnamed_ | 1 |
| v4 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v8 | `unique:0x000000000000c900` | 8 bytes | _temporary / unnamed_ | 37 |
| v10 | `const:0x0000000000000058` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v11 | `unique:0x0000000000023e00` | 8 bytes | _temporary / unnamed_ | 4 |
| v12 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v20 | `unique:0x0000000000009300` | 8 bytes | _temporary / unnamed_ | 8 |
| v22 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v23 | `unique:0x0000000000009500` | 8 bytes | _temporary / unnamed_ | 38 |
| v26 | `unique:0x0000000000023e00` | 8 bytes | _temporary / unnamed_ | 10 |
| v27 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v36 | `unique:0x0000000000009500` | 8 bytes | _temporary / unnamed_ | 39 |
| v39 | `unique:0x0000000000023e00` | 8 bytes | _temporary / unnamed_ | 15 |
| v40 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v44 | `unique:0x0000000000023d00` | 4 bytes | _temporary / unnamed_ | 17 |
| v45 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v51 | `unique:0x0000000000008f00` | 8 bytes | _temporary / unnamed_ | 40 |
| v53 | `const:0x0000000000000068` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v56 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v66 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v67 | `register:0x0000000000000008` | 8 bytes | param_1 | _input / undefined_ |
| v68 | `ram:0x0000000142ce816c` | 4 bytes | DAT_142ce816c | 26 |
| v79 | `register:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | 31 |
| v85 | `register:0x0000000000000118` | 8 bytes | in_register_00000118 | _input / undefined_ |
| v87 | `ram:0x0000000142ce816c` | 4 bytes | DAT_142ce816c | _input / undefined_ |
| v93 | `const:0x0000000000000830` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v97 | `unique:0x0000000010000000` | 8 bytes | _temporary / unnamed_ | 0 |
| v98 | `unique:0x0000000010000008` | 8 bytes | _temporary / unnamed_ | 3 |
| v99 | `unique:0x0000000010000010` | 8 bytes | _temporary / unnamed_ | 9 |
| v100 | `unique:0x0000000010000018` | 8 bytes | _temporary / unnamed_ | 14 |
| v101 | `unique:0x0000000010000020` | 8 bytes | _temporary / unnamed_ | 20 |

#### Native High P-Code listing

```text
int8 * = u0x00009500(0x000141500e43:26) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17)
int8 * = u0x00009500(0x000141500e4d:27) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x24)
int8 * = u0x0000c900(0x000141500e34:25) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8)
int8 = #0x10 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2)
int8 = #0x58 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa)
int8 = #0x68 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x35)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x16)
int8 = #0x830 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5d)
int8 = %0x00000118(i) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x55)
int8 = u0x00023e00(0x000141500e34:4) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb)
int8 = u0x00023e00(0x000141500e43:a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1a)
int8 = u0x00023e00(0x000141500e4d:f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x27)
int8 = u0x10000008(0x000141500e34:3) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x62)
int8 = u0x10000018(0x000141500e4d:e) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x64)
int8 = u0x10000020(0x000141500e53:14) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x65)
longlong = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x43)
longlong = u0x10000000(0x000141500e30:0) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x61)
uint4 = r0x000142ce816c:4(0x000141500e56:1a) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x44)
uint4 = r0x000142ce816c:4(i) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x57)
uint8 = RAX(0x000141500e3d:1f) implied (consumed=0x1fffffffffffffff) (internal=<native-object-address>) (create=0x4f)
uint8 = u0x00009300(0x000141500e43:8) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x14)
uint8 = u0x10000010(0x000141500e43:9) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x63)
xunknown4 * * = u0x00008f00(0x000141500e30:24) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x0)
xunknown4 * = u0x00008f00(0x000141500e53:28) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x33)
xunknown4 * = u0x00023e00(0x000141500e30:1) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3)
xunknown4 = u0x00023d00:4(0x000141500e51:11) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2c)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x42)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x28)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2d)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x38)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

void __cdecl UndefinedFunction_141500e30(longlong param_1)

{
  int8 in_register_00000118;

  *(undefined4 *)
   (*(int8 *)(*(int8 *)(*(int8 *)(in_register_00000118 + 0x58) + (uint8)DAT_142ce816c * 8) + 0x830)
   + 0x68) = **(undefined4 **)(param_1 + 0x10);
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
int8 * = u0x00009500(0x000141500e43:26) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17)
int8 * = u0x00009500(0x000141500e4d:27) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x24)
int8 * = u0x0000c900(0x000141500e34:25) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8)
int8 = #0x10 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2)
int8 = #0x58 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa)
int8 = #0x68 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x35)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x16)
int8 = #0x830 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5d)
int8 = %0x00000118(i) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x55)
int8 = u0x00023e00(0x000141500e34:4) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb)
int8 = u0x00023e00(0x000141500e43:a) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1a)
int8 = u0x00023e00(0x000141500e4d:f) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x27)
int8 = u0x10000008(0x000141500e34:3) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x62)
int8 = u0x10000018(0x000141500e4d:e) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x64)
int8 = u0x10000020(0x000141500e53:14) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x65)
longlong = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x43)
longlong = u0x10000000(0x000141500e30:0) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x61)
uint4 = r0x000142ce816c:4(0x000141500e56:1a) tied mapped persistent addrforce (consumed=0xffffffff) (internal=<native-object-address>) (create=0x44)
uint4 = r0x000142ce816c:4(i) tied mapped persistent (consumed=0xffffffff) (internal=<native-object-address>) (create=0x57)
uint8 = RAX(0x000141500e3d:1f) implied (consumed=0x1fffffffffffffff) (internal=<native-object-address>) (create=0x4f)
uint8 = u0x00009300(0x000141500e43:8) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x14)
uint8 = u0x10000010(0x000141500e43:9) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x63)
xunknown4 * * = u0x00008f00(0x000141500e30:24) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x0)
xunknown4 * = u0x00008f00(0x000141500e53:28) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x33)
xunknown4 * = u0x00023e00(0x000141500e30:1) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3)
xunknown4 = u0x00023d00:4(0x000141500e51:11) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2c)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x42)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1b)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x28)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2d)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x38)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x4)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc)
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
| `0x0000000141500e30` | 4 bytes | 0, 1, 36 | 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157 |
| `0x0000000141500e34` | 9 bytes | 3, 4, 37 | 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157 |
| `0x0000000141500e3d` | 6 bytes | 31 | 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157 |
| `0x0000000141500e43` | 4 bytes | 8, 9, 10, 38 | 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157 |
| `0x0000000141500e4d` | 4 bytes | 14, 15, 39 | 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157 |
| `0x0000000141500e51` | 2 bytes | 17 | 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157 |
| `0x0000000141500e53` | 3 bytes | 20, 22, 40 | 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157 |
| `0x0000000141500e56` | 1 bytes | 25, 26 | 161, 162 |

#### Debug instruction-to-C anchors

These debugger-oriented mappings associate each instruction with one source-line anchor; they are separate from the exact native Clang/P-Code provenance above.

| Machine address | Instruction length | C markup anchor | Mapping kind |
| --- | ---: | ---: | --- |
| `0x0000000141500e30` | 4 bytes | 36 | semantic |
| `0x0000000141500e34` | 9 bytes | 36 | semantic |
| `0x0000000141500e3d` | 6 bytes | 36 | semantic |
| `0x0000000141500e43` | 4 bytes | 36 | semantic |
| `0x0000000141500e47` | 6 bytes | 36 | coverage |
| `0x0000000141500e4d` | 4 bytes | 36 | semantic |
| `0x0000000141500e51` | 2 bytes | 36 | semantic |
| `0x0000000141500e53` | 3 bytes | 36 | semantic |
| `0x0000000141500e56` | 1 bytes | 161 | semantic |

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
| 11 | 3 | _none_ | funcname | UndefinedFunction_141500e30 | yes | _none_ |  | _none_ |  | _none_ |
| 12 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 13 | 3 | _none_ | syntax | ( | yes | _none_ |  | _none_ |  | _none_ |
| 14 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 15 | 3 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 16 | 15 | _none_ | type | longlong | yes | _none_ |  | _none_ |  | _none_ |
| 17 | 15 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 18 | 15 | _none_ | variable | param_1 | yes | _none_ |  | _none_ |  | _none_ |
| 19 | 3 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 20 | 3 | _none_ | syntax | ) | yes | _none_ |  | _none_ |  | _none_ |
| 21 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 22 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 23 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 24 | 0 | _none_ | syntax | { | yes | _none_ |  | _none_ |  | _none_ |
| 25 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 26 | 0 | _none_ | vardecl |  | no | _none_ |  | _none_ |  | _none_ |
| 27 | 26 | _none_ | type | int8 | yes | _none_ |  | _none_ |  | _none_ |
| 28 | 26 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 29 | 26 | _none_ | variable | in_register_00000118 | yes | _none_ |  | _none_ |  | _none_ |
| 30 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 31 | 0 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 32 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 33 | 0 | _none_ | block |  | no | _none_ |  | _none_ |  | _none_ |
| 34 | 33 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 35 | 33 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 36 | 33 | 36 | statement |  | no | 22 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 37 | 36 | 36 | op | * | yes | 22 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 38 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 39 | 36 | 36 | syntax | ( | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 40 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 41 | 36 | 36 | type | undefined4 | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 42 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 43 | 36 | 36 | op | * | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 44 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 45 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 46 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 47 | 36 | 36 | syntax | ) | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 48 | 36 | 36 | break |  | no | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 49 | 36 | 36 | syntax | ( | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 50 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 51 | 36 | 36 | op | * | yes | 15 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 52 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 53 | 36 | 36 | syntax | ( | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 54 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 55 | 36 | 36 | type | int8 | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 56 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 57 | 36 | 36 | op | * | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 58 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 59 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 60 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 61 | 36 | 36 | syntax | ) | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 62 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 63 | 36 | 36 | syntax | ( | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 64 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 65 | 36 | 36 | op | * | yes | 10 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 66 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 67 | 36 | 36 | syntax | ( | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 68 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 69 | 36 | 36 | type | int8 | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 70 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 71 | 36 | 36 | op | * | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 72 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 73 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 74 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 75 | 36 | 36 | syntax | ) | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 76 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 77 | 36 | 36 | syntax | ( | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 78 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 79 | 36 | 36 | op | * | yes | 4 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 80 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 81 | 36 | 36 | syntax | ( | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 82 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 83 | 36 | 36 | type | int8 | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 84 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 85 | 36 | 36 | op | * | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 86 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 87 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 88 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 89 | 36 | 36 | syntax | ) | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 90 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 91 | 36 | 36 | syntax | ( | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 92 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 93 | 36 | 36 | variable | in_register_00000118 | yes | 3 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | 85 |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 94 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 95 | 36 | 36 | op | + | yes | 3 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 96 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 97 | 36 | 36 | variable | 0x58 | yes | 3 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | 10 |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 98 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 99 | 36 | 36 | syntax | ) | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 100 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 101 | 36 | 36 | op | + | yes | 9 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 102 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 103 | 36 | 36 | syntax | ( | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 104 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 105 | 36 | 36 | type | uint8 | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 106 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 107 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 108 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 109 | 36 | 36 | syntax | ) | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 110 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 111 | 36 | 36 | variable | DAT_142ce816c | yes | 31 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | 87 |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 112 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 113 | 36 | 36 | op | * | yes | 8 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 114 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 115 | 36 | 36 | variable | 8 | yes | 8 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | 22 |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 116 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 117 | 36 | 36 | syntax | ) | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 118 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 119 | 36 | 36 | op | + | yes | 14 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 120 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 121 | 36 | 36 | variable | 0x830 | yes | 14 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | 93 |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 122 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 123 | 36 | 36 | syntax | ) | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 124 | 36 | 36 | break |  | no | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 125 | 36 | 36 | op | + | yes | 20 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 126 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 127 | 36 | 36 | variable | 0x68 | yes | 20 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | 53 |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 128 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 129 | 36 | 36 | syntax | ) | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 130 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 131 | 36 | 36 | op | = | yes | 22 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 132 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 133 | 36 | 36 | op | * | yes | 17 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 134 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 135 | 36 | 36 | op | * | yes | 1 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 136 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 137 | 36 | 36 | syntax | ( | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 138 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 139 | 36 | 36 | type | undefined4 | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 140 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 141 | 36 | 36 | op | * | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 142 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 143 | 36 | 36 | op | * | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 144 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 145 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 146 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 147 | 36 | 36 | syntax | ) | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 148 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 149 | 36 | 36 | syntax | ( | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 150 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 151 | 36 | 36 | variable | param_1 | yes | 0 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | 67 |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 152 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 153 | 36 | 36 | op | + | yes | 0 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 154 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 155 | 36 | 36 | variable | 0x10 | yes | 0 | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | 2 |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 156 | 36 | 36 | syntax |  | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 157 | 36 | 36 | syntax | ) | yes | _none_ | 0, 1, 3, 4, 8, 9, 10, 14, 15, 17, 20, 22, 31 | _none_ |  | `0x0000000141500e30`, `0x0000000141500e34`, `0x0000000141500e3d`, `0x0000000141500e43`, `0x0000000141500e4d`, `0x0000000141500e51`, `0x0000000141500e53` |
| 158 | 33 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 159 | 33 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 160 | 33 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 161 | 33 | 161 | statement |  | no | 25 | 25 | _none_ |  | `0x0000000141500e56` |
| 162 | 161 | 161 | op | return | yes | 25 | 25 | _none_ |  | `0x0000000141500e56` |
| 163 | 33 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |
| 164 | 33 | _none_ | syntax | ; | yes | _none_ |  | _none_ |  | _none_ |
| 165 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 166 | 0 | _none_ | syntax | } | yes | _none_ |  | _none_ |  | _none_ |
| 167 | 0 | _none_ | break |  | no | _none_ |  | _none_ |  | _none_ |
| 168 | 0 | _none_ | syntax |  | yes | _none_ |  | _none_ |  | _none_ |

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
    <funcname color="0x3">UndefinedFunction_141500e30</funcname>
    <syntax></syntax>
    <syntax open="56">(</syntax>
    <syntax></syntax>
    <vardecl symref="0x4000000000000000">
      <type color="0x2" id="0xec6f6e9936c5e749">longlong</type>
      <syntax> </syntax>
      <variable color="0x6">param_1</variable>
    </vardecl>
    <syntax></syntax>
    <syntax close="56">)</syntax>
  </funcproto>
  <break indent="0"/>
  <syntax></syntax>
  <break indent="0"/>
  <syntax>{</syntax>
  <break indent="2"/>
  <vardecl symref="0x4000000000000001">
    <type color="0x2" id="0xc000fe2ec2902193">int8</type>
    <syntax> </syntax>
    <variable color="0x4">in_register_00000118</variable>
  </vardecl>
  <syntax></syntax>
  <syntax>;</syntax>
  <break indent="2"/>
  <block blockref="0">
    <syntax></syntax>
    <break indent="2"/>
    <statement opref="0x16">
      <op opref="0x16">*</op>
      <syntax></syntax>
      <syntax open="67">(</syntax>
      <syntax></syntax>
      <type color="0x2" id="0xf56e6b6d6e221707">undefined4</type>
      <syntax> </syntax>
      <op>*</op>
      <syntax></syntax>
      <syntax></syntax>
      <syntax></syntax>
      <syntax close="67">)</syntax>
      <break indent="3"/>
      <syntax open="70">(</syntax>
      <syntax></syntax>
      <op opref="0xf">*</op>
      <syntax></syntax>
      <syntax open="73">(</syntax>
      <syntax></syntax>
      <type color="0x2" id="0xc000fe2ec2902193">int8</type>
      <syntax> </syntax>
      <op>*</op>
      <syntax></syntax>
      <syntax></syntax>
      <syntax></syntax>
      <syntax close="73">)</syntax>
      <syntax></syntax>
      <syntax open="76">(</syntax>
      <syntax></syntax>
      <op opref="0xa">*</op>
      <syntax></syntax>
      <syntax open="79">(</syntax>
      <syntax></syntax>
      <type color="0x2" id="0xc000fe2ec2902193">int8</type>
      <syntax> </syntax>
      <op>*</op>
      <syntax></syntax>
      <syntax></syntax>
      <syntax></syntax>
      <syntax close="79">)</syntax>
      <syntax></syntax>
      <syntax open="82">(</syntax>
      <syntax></syntax>
      <op opref="0x4">*</op>
      <syntax></syntax>
      <syntax open="85">(</syntax>
      <syntax></syntax>
      <type color="0x2" id="0xc000fe2ec2902193">int8</type>
      <syntax> </syntax>
      <op>*</op>
      <syntax></syntax>
      <syntax></syntax>
      <syntax></syntax>
      <syntax close="85">)</syntax>
      <syntax></syntax>
      <syntax open="88">(</syntax>
      <syntax></syntax>
      <variable color="0x4" varref="0x55" opref="0x3">in_register_00000118</variable>
      <syntax> </syntax>
      <op opref="0x3">+</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0xa" opref="0x3">0x58</variable>
      <syntax></syntax>
      <syntax close="88">)</syntax>
      <syntax> </syntax>
      <op opref="0x9">+</op>
      <syntax> </syntax>
      <syntax open="91">(</syntax>
      <syntax></syntax>
      <type color="0x2" id="0xc0008520c2902193">uint8</type>
      <syntax></syntax>
      <syntax></syntax>
      <syntax></syntax>
      <syntax close="91">)</syntax>
      <syntax></syntax>
      <variable color="0x7" varref="0x57" opref="0x1f">DAT_142ce816c</variable>
      <syntax> </syntax>
      <op opref="0x8">*</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0x16" opref="0x8">8</variable>
      <syntax></syntax>
      <syntax close="82">)</syntax>
      <syntax> </syntax>
      <op opref="0xe">+</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0x5d" opref="0xe">0x830</variable>
      <syntax></syntax>
      <syntax close="76">)</syntax>
      <break indent="3"/>
      <op opref="0x14">+</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0x35" opref="0x14">0x68</variable>
      <syntax></syntax>
      <syntax close="70">)</syntax>
      <syntax> </syntax>
      <op opref="0x16">=</op>
      <syntax> </syntax>
      <op opref="0x11">*</op>
      <syntax></syntax>
      <op opref="0x1">*</op>
      <syntax></syntax>
      <syntax open="96">(</syntax>
      <syntax></syntax>
      <type color="0x2" id="0xf56e6b6d6e221707">undefined4</type>
      <syntax> </syntax>
      <op>*</op>
      <syntax></syntax>
      <op>*</op>
      <syntax></syntax>
      <syntax></syntax>
      <syntax></syntax>
      <syntax close="96">)</syntax>
      <syntax></syntax>
      <syntax open="100">(</syntax>
      <syntax></syntax>
      <variable color="0x6" varref="0x43" opref="0x0">param_1</variable>
      <syntax> </syntax>
      <op opref="0x0">+</op>
      <syntax> </syntax>
      <variable color="0x5" varref="0x2" opref="0x0">0x10</variable>
      <syntax></syntax>
      <syntax close="100">)</syntax>
    </statement>
    <syntax></syntax>
    <syntax>;</syntax>
    <break indent="2"/>
    <statement opref="0x19">
      <op color="0x0" opref="0x19">return</op>
    </statement>
    <syntax></syntax>
    <syntax>;</syntax>
  </block>
  <break indent="0"/>
  <syntax>}</syntax>
  <break indent="0"/>
  <syntax></syntax>
</function>
```

---

