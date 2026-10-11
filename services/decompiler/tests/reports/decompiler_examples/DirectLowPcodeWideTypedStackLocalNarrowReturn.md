# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeWideTypedStackLocalNarrowReturn`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeWideTypedStackLocalNarrowReturn

> A uint64 stack-local type preserves explicit narrow projections in C output.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeWideTypedStackLocalNarrowReturn` |
| Entry | `0x0000000000004060` |
| Function interval (end exclusive) | `[0x0000000000004060, 0x0000000000004067)` |
| Input size | 7 P-Code operations |
| Provider source records | 7 |
| Direct Low P-Code operations | 7 |
| Native SSA operations / Varnodes | 6 / 10 |
| CFG blocks | 1 |
| Input context | Direct generic 64-bit P-Code provider; Sleigh was bypassed |
| C output size | 144 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000004060`
- **Function interval (end exclusive):** `[0x0000000000004060, 0x0000000000004067)`
- **Provider context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000004060`

```text
unique:0x0000000000000200:8 = INT_ADD(registers:0x0000000000000008:8, const:0xffffffffffffffd8:8)
```

#### Source address `0x0000000000004061`

```text
unique:0x0000000000000208:8 = LOAD<data>(unique:0x0000000000000200:8)
```

#### Source address `0x0000000000004062`

```text
unique:0x0000000000000210:4 = SUBPIECE(unique:0x0000000000000208:8, const:0x0000000000000000:8)
```

#### Source address `0x0000000000004063`

```text
unique:0x0000000000000218:4 = SUBPIECE(unique:0x0000000000000208:8, const:0x0000000000000004:8)
```

#### Source address `0x0000000000004064`

```text
unique:0x0000000000000220:4 = INT_ADD(unique:0x0000000000000210:4, unique:0x0000000000000218:4)
```

#### Source address `0x0000000000004065`

```text
registers:0x0000000000000000:4 = COPY(unique:0x0000000000000220:4)
```

#### Source address `0x0000000000004066`

```text
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | int32 |
| Calling convention | generic_lowpcode_cc |
| Full prototype | int32 generic_lowpcode_cc () → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| resultCode | uint64_t | `stack:0xffffffffffffffd8:8` | 0 | no |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| int32 | 4 bytes | signed integer | true | _no additional definition_ |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |

## Low P-Code (direct provider input)

This is the canonical provider input before native high-level analysis.

```text
0
Basic Block 0 0x00004060-0x00004066
0x00004060:0:	u0x00000200(0x00004060:0) = SP(free) + #0xffffffffffffffd8
0x00004061:1:	u0x00000208(0x00004061:1) = *(data,u0x00000200(free))
0x00004062:2:	u0x00000210:4(0x00004062:2) = SUB84(u0x00000208(free),#0x0)
0x00004063:3:	u0x00000218:4(0x00004063:3) = SUB84(u0x00000208(free),#0x4)
0x00004064:4:	u0x00000220:4(0x00004064:4) = u0x00000210:4(free) + u0x00000218:4(free)
0x00004065:5:	RRET:4(0x00004065:5) = u0x00000220:4(free)
0x00004066:6:	return(#0x0)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000004060–0x0000000000004066 · 7 instructions&lt;br/&gt;LOW_PCODE RETURN"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000004060–0x0000000000004066` | 7 | `LOW_PCODE RETURN` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  Basic Block 0 0x00004060-0x00004066
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000004060"]
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `program` | `0x0000000000004060` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| _none_ |  |  |  |  |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_6["v6 · unique:0x0000000000000210 · 4 bytes"]
  vn_8["v8 · const:0x0000000000000000 · 8 bytes"]
  vn_9["v9 · unique:0x0000000000000218 · 4 bytes"]
  vn_12["v12 · unique:0x0000000000000220 · 4 bytes"]
  vn_15["v15 · registers:0x0000000000000000 · 4 bytes"]
  vn_17["v17 · const:0x0000000000000000 · 8 bytes"]
  vn_21["v21 · stack:0xffffffffffffffd8 · 8 bytes · resultCode"]
  vn_22["v22 · unique:0x0000000010000000 · 8 bytes"]
  vn_23["v23 · const:0x0000000000000020 · 4 bytes"]
  vn_24["v24 · const:0x0000000000000000 · 4 bytes"]
  op_2{"op 2 · SUB · 0x0000000000004062"}
  vn_21 -->|in 0| op_2
  vn_8 -->|in 1| op_2
  op_2 -->|out| vn_6
  op_3{"op 3 · SUB · 0x0000000000004063"}
  vn_22 -->|in 0| op_3
  vn_24 -->|in 1| op_3
  op_3 -->|out| vn_9
  op_4{"op 4 · + · 0x0000000000004064"}
  vn_6 -->|in 0| op_4
  vn_9 -->|in 1| op_4
  op_4 -->|out| vn_12
  op_5{"op 5 · copy · 0x0000000000004065"}
  vn_12 -->|in 0| op_5
  op_5 -->|out| vn_15
  op_6{"op 6 · return · 0x0000000000004066"}
  vn_17 -->|in 0| op_6
  vn_15 -->|in 1| op_6
  op_7{"op 7 · &gt;&gt; · 0x0000000000004063"}
  vn_21 -->|in 0| op_7
  vn_23 -->|in 1| op_7
  op_7 -->|out| vn_22
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_6 varnode
  class vn_8 varnode
  class vn_9 varnode
  class vn_12 varnode
  class vn_15 varnode
  class vn_17 varnode
  class vn_21 varnode
  class vn_22 varnode
  class vn_23 varnode
  class vn_24 varnode
  class op_2 operation
  class op_3 operation
  class op_4 operation
  class op_5 operation
  class op_6 operation
  class op_7 operation
```

- **Operations:** 6
- **Varnodes:** 10

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 2 | `0x0000000000004062` | `SUB` | 0 | v21, v8 | v6 |
| 3 | `0x0000000000004063` | `SUB` | 0 | v22, v24 | v9 |
| 4 | `0x0000000000004064` | `+` | 0 | v6, v9 | v12 |
| 5 | `0x0000000000004065` | `copy` | 0 | v12 | v15 |
| 6 | `0x0000000000004066` | `return` | 0 | v17, v15 | _none_ |
| 7 | `0x0000000000004063` | `>>` | 0 | v21, v23 | v22 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v6 | `unique:0x0000000000000210` | 4 bytes | _temporary / unnamed_ | 2 |
| v8 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v9 | `unique:0x0000000000000218` | 4 bytes | _temporary / unnamed_ | 3 |
| v12 | `unique:0x0000000000000220` | 4 bytes | _temporary / unnamed_ | 4 |
| v15 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 5 |
| v17 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v21 | `stack:0xffffffffffffffd8` | 8 bytes | resultCode | _input / undefined_ |
| v22 | `unique:0x0000000010000000` | 8 bytes | _temporary / unnamed_ | 7 |
| v23 | `const:0x0000000000000020` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |
| v24 | `const:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | _input / undefined_ |

#### Native High P-Code listing

```text
int4 = RRET:4(0x00004065:5) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xf)
int4 = u0x00000210:4(0x00004062:2) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6)
int4 = u0x00000218:4(0x00004063:3) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x9)
int4 = u0x00000220:4(0x00004064:4) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xc)
uint64_t = s0xffffffffffffffd8(i) tied mapped tlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x15)
uint64_t = u0x10000000(0x00004063:7) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x16)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x18)
xunknown4 = #0x20:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x11)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

int32 generic_lowpcode_cc typed_wide_local_return(void)

{
  uint64_t resultCode;

  return (int4)resultCode + (int4)(resultCode >> 0x20);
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
int4 = RRET:4(0x00004065:5) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xf)
int4 = u0x00000210:4(0x00004062:2) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6)
int4 = u0x00000218:4(0x00004063:3) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x9)
int4 = u0x00000220:4(0x00004064:4) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xc)
uint64_t = s0xffffffffffffffd8(i) tied mapped tlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x15)
uint64_t = u0x10000000(0x00004063:7) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x16)
xunknown4 = #0x0:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x18)
xunknown4 = #0x20:4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x11)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8)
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
| _provenance capture unavailable_ |  |  |  |

#### Debug instruction-to-C anchors

These debugger-oriented mappings associate each instruction with one source-line anchor; they are separate from the exact native Clang/P-Code provenance above.

| Machine address | Instruction length | C markup anchor | Mapping kind |
| --- | ---: | ---: | --- |
| _debug mapping unavailable_ |  |  |  |

#### Clang markup nodes

| Node | Parent | Statement | Element | Content | Selectable | Primary operation | Operation refs | Varnode | Field offset | Originating machine addresses |
| ---: | ---: | ---: | --- | --- | --- | ---: | --- | ---: | ---: | --- |
| _none_ |  |  |  |  |  |  |  |  |  |  |

---

