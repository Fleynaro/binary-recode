# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeSubpieceBoundary`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeSubpieceBoundary

> A direct Low P-Code SUBPIECE window crosses the join between two 64-bit inputs.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeSubpieceBoundary` |
| Entry | `0x0000000000004400` |
| Function interval (end exclusive) | `[0x0000000000004400, 0x0000000000004401)` |
| Input size | 4 P-Code operations |
| Provider source records | 1 |
| Direct Low P-Code operations | 4 |
| Native SSA operations / Varnodes | 6 / 9 |
| CFG blocks | 1 |
| Input context | Direct P-Code provider; Sleigh was bypassed |
| C output size | 172 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000004400`
- **Function interval (end exclusive):** `[0x0000000000004400, 0x0000000000004401)`
- **Provider context:** Direct P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000004400`

```text
unique:0x0000000000000020:16 = PIECE(register:0x0000000000000008:8, register:0x0000000000000010:8)
unique:0x0000000000000030:8 = SUBPIECE(unique:0x0000000000000020:16, const:0x0000000000000007:8)
register:0x0000000000000000:8 = COPY(unique:0x0000000000000030:8)
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint64_t |
| Calling convention | __cdecl |
| Full prototype | uint64_t __cdecl (uint64_t high @ register:0x0000000000000008:8, uint64_t low @ register:0x0000000000000010:8) → register:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| high | uint64_t | `register:0x0000000000000008:8` |
| low | uint64_t | `register:0x0000000000000010:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |

## Low P-Code (direct provider input)

This is the canonical provider input before native high-level analysis.

```text
0
Basic Block 0 0x00004400-0x00004400
0x00004400:0:	u0x00000020:10(0x00004400:0) = CONCAT88(RCX(free),RDX(free))
0x00004400:1:	u0x00000030(0x00004400:1) = SUB168(u0x00000020:10(free),#0x7)
0x00004400:2:	RAX(0x00004400:2) = u0x00000030(free)
0x00004400:3:	return(#0x0)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000004400–0x0000000000004400 · 1 instructions&lt;br/&gt;LOW_PCODE PIECE / SUBPIECE boundary"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000004400–0x0000000000004400` | 1 | `LOW_PCODE PIECE / SUBPIECE boundary` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  Basic Block 0 0x00004400-0x00004400
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000004400"]
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `ram` | `0x0000000000004400` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| _none_ |  |  |  |  |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_0["v0 · unique:0x0000000000000020 · 16 bytes · axVar1"]
  vn_3["v3 · unique:0x0000000000000030 · 8 bytes"]
  vn_5["v5 · const:0x0000000000000007 · 8 bytes"]
  vn_6["v6 · register:0x0000000000000000 · 8 bytes"]
  vn_8["v8 · const:0x0000000000000000 · 8 bytes"]
  vn_10["v10 · register:0x0000000000000008 · 8 bytes · high"]
  vn_11["v11 · register:0x0000000000000010 · 8 bytes · low"]
  vn_14["v14 · unique:0x0000000000000028 · 8 bytes · axVar1"]
  vn_15["v15 · unique:0x0000000000000020 · 8 bytes · axVar1"]
  op_0{"op 0 · CONCAT · 0x0000000000004400"}
  vn_14 -->|in 0| op_0
  vn_15 -->|in 1| op_0
  op_0 -->|out| vn_0
  op_1{"op 1 · SUB · 0x0000000000004400"}
  vn_0 -->|in 0| op_1
  vn_5 -->|in 1| op_1
  op_1 -->|out| vn_3
  op_2{"op 2 · copy · 0x0000000000004400"}
  vn_3 -->|in 0| op_2
  op_2 -->|out| vn_6
  op_3{"op 3 · return · 0x0000000000004400"}
  vn_8 -->|in 0| op_3
  vn_6 -->|in 1| op_3
  op_4{"op 4 · copy · 0x0000000000004400"}
  vn_10 -->|in 0| op_4
  op_4 -->|out| vn_14
  op_5{"op 5 · copy · 0x0000000000004400"}
  vn_11 -->|in 0| op_5
  op_5 -->|out| vn_15
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_3 varnode
  class vn_5 varnode
  class vn_6 varnode
  class vn_8 varnode
  class vn_10 varnode
  class vn_11 varnode
  class vn_14 varnode
  class vn_15 varnode
  class op_0 operation
  class op_1 operation
  class op_2 operation
  class op_3 operation
  class op_4 operation
  class op_5 operation
```

- **Operations:** 6
- **Varnodes:** 9

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 0 | `0x0000000000004400` | `CONCAT` | 0 | v14, v15 | v0 |
| 1 | `0x0000000000004400` | `SUB` | 0 | v0, v5 | v3 |
| 2 | `0x0000000000004400` | `copy` | 0 | v3 | v6 |
| 3 | `0x0000000000004400` | `return` | 0 | v8, v6 | _none_ |
| 4 | `0x0000000000004400` | `copy` | 0 | v10 | v14 |
| 5 | `0x0000000000004400` | `copy` | 0 | v11 | v15 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v0 | `unique:0x0000000000000020` | 16 bytes | axVar1 | 0 |
| v3 | `unique:0x0000000000000030` | 8 bytes | _temporary / unnamed_ | 1 |
| v5 | `const:0x0000000000000007` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v6 | `register:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | 2 |
| v8 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v10 | `register:0x0000000000000008` | 8 bytes | high | _input / undefined_ |
| v11 | `register:0x0000000000000010` | 8 bytes | low | _input / undefined_ |
| v14 | `unique:0x0000000000000028` | 8 bytes | axVar1 | 4 |
| v15 | `unique:0x0000000000000020` | 8 bytes | axVar1 | 5 |

#### Native High P-Code listing

```text
int8 = RAX(0x00004400:2) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6)
int8 = u0x00000030(0x00004400:1) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3)
uint64_t = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa)
uint64_t = RDX(i) mapped tlock nlock (consumed=0xff00000000000000) (internal=<native-object-address>) (create=0xb)
xunknown1 [16] = u0x00000020:10(0x00004400:0) mapped (consumed=0xff00000000000000) (internal=<native-object-address>) (create=0x0)
xunknown1 [16][off=0,sz=8] = u0x00000020(0x00004400:5) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xf)
xunknown1 [16][off=8,sz=8] = u0x00000028(0x00004400:4) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8)
xunknown8 = #0x7 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

uint64_t __cdecl pcode_subpiece_boundary(uint64_t high,uint64_t low)

{
  undefined1 axVar1 [16];

  axVar1._8_8_ = high;
  axVar1._0_8_ = low;
  return axVar1._7_8_;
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
int8 = RAX(0x00004400:2) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6)
int8 = u0x00000030(0x00004400:1) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3)
uint64_t = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa)
uint64_t = RDX(i) mapped tlock nlock (consumed=0xff00000000000000) (internal=<native-object-address>) (create=0xb)
xunknown1 [16] = u0x00000020:10(0x00004400:0) mapped (consumed=0xff00000000000000) (internal=<native-object-address>) (create=0x0)
xunknown1 [16][off=0,sz=8] = u0x00000020(0x00004400:5) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xf)
xunknown1 [16][off=8,sz=8] = u0x00000028(0x00004400:4) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8)
xunknown8 = #0x7 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5)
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

