# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeBranchDiamond`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeBranchDiamond

> A direct Low P-Code conditional sequence branch preserves both return arms.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeBranchDiamond` |
| Entry | `0x0000000000004300` |
| Function interval (end exclusive) | `[0x0000000000004300, 0x0000000000004301)` |
| Input size | 6 P-Code operations |
| Provider source records | 1 |
| Direct Low P-Code operations | 6 |
| Native SSA operations / Varnodes | 6 / 10 |
| CFG blocks | 1 |
| Input context | Direct P-Code provider; Sleigh was bypassed |
| C output size | 118 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000004300`
- **Function interval (end exclusive):** `[0x0000000000004300, 0x0000000000004301)`
- **Provider context:** Direct P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000004300`

```text
unique:0x0000000000000000:1 = INT_NOTEQUAL(register:0x0000000000000008:8, const:0x0000000000000000:8)
CBRANCH(const:0x0000000000000003:8, unique:0x0000000000000000:1)
register:0x0000000000000000:8 = COPY(const:0x0000000000000005:8)
RETURN(const:0x0000000000000000:8)
register:0x0000000000000000:8 = COPY(const:0x0000000000000009:8)
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint64_t |
| Calling convention | __cdecl |
| Full prototype | uint64_t __cdecl (uint64_t condition @ register:0x0000000000000008:8) → register:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| condition | uint64_t | `register:0x0000000000000008:8` |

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
Basic Block 0 0x00004300-0x00004300
0x00004300:0:	u0x00000000:1(0x00004300:0) = RCX(free) != #0x0
0x00004300:1:	goto Block_0:0x00004300 if (u0x00000000:1(free) != 0) else Block_0:0x00004300
Basic Block 0 0x00004300-0x00004300
0x00004300:2:	RAX(0x00004300:2) = #0x5
0x00004300:3:	return(#0x0)
Basic Block 0 0x00004300-0x00004300
0x00004300:4:	RAX(0x00004300:4) = #0x9
0x00004300:5:	return(#0x0)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000004300–0x0000000000004300 · 1 instructions&lt;br/&gt;LOW_PCODE conditional branch diamond"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000004300–0x0000000000004300` | 1 | `LOW_PCODE conditional branch diamond` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  If (no exit) block 0
    Basic Block 0 0x00004300-0x00004300
    Basic Block 2 0x00004300-0x00004300
    Basic Block 1 0x00004300-0x00004300
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000004300"]
  high_block_1["High block 1 · 0x0000000000004300"]
  high_block_2["High block 2 · 0x0000000000004300"]
  high_block_0 -->|"out 0 / in 0"| high_block_1
  high_block_0 -->|"out 1 / in 0"| high_block_2
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `ram` | `0x0000000000004300` |
| 1 | `ram` | `0x0000000000004300` |
| 2 | `ram` | `0x0000000000004300` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| 0 | 1 | 0 | 0 | _none_ |
| 0 | 2 | 1 | 0 | _none_ |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_0["v0 · unique:0x0000000000000000 · 1 bytes"]
  vn_2["v2 · const:0x0000000000000000 · 8 bytes"]
  vn_3["v3 · const:0x0000000000000003 · 1 bytes"]
  vn_5["v5 · register:0x0000000000000000 · 8 bytes"]
  vn_6["v6 · const:0x0000000000000005 · 8 bytes"]
  vn_7["v7 · const:0x0000000000000000 · 8 bytes"]
  vn_8["v8 · register:0x0000000000000000 · 8 bytes"]
  vn_9["v9 · const:0x0000000000000009 · 8 bytes"]
  vn_10["v10 · const:0x0000000000000000 · 8 bytes"]
  vn_13["v13 · register:0x0000000000000008 · 8 bytes · condition"]
  op_0{"op 0 · == · 0x0000000000004300"}
  vn_13 -->|in 0| op_0
  vn_2 -->|in 1| op_0
  op_0 -->|out| vn_0
  op_1{"op 1 · goto · 0x0000000000004300"}
  vn_3 -->|in 0| op_1
  vn_0 -->|in 1| op_1
  op_2{"op 2 · copy · 0x0000000000004300"}
  vn_6 -->|in 0| op_2
  op_2 -->|out| vn_5
  op_3{"op 3 · return · 0x0000000000004300"}
  vn_7 -->|in 0| op_3
  vn_5 -->|in 1| op_3
  op_4{"op 4 · copy · 0x0000000000004300"}
  vn_9 -->|in 0| op_4
  op_4 -->|out| vn_8
  op_5{"op 5 · return · 0x0000000000004300"}
  vn_10 -->|in 0| op_5
  vn_8 -->|in 1| op_5
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_2 varnode
  class vn_3 varnode
  class vn_5 varnode
  class vn_6 varnode
  class vn_7 varnode
  class vn_8 varnode
  class vn_9 varnode
  class vn_10 varnode
  class vn_13 varnode
  class op_0 operation
  class op_1 operation
  class op_2 operation
  class op_3 operation
  class op_4 operation
  class op_5 operation
```

- **Operations:** 6
- **Varnodes:** 10

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 0 | `0x0000000000004300` | `==` | 0 | v13, v2 | v0 |
| 1 | `0x0000000000004300` | `goto` | 0 | v3, v0 | _none_ |
| 2 | `0x0000000000004300` | `copy` | 2 | v6 | v5 |
| 3 | `0x0000000000004300` | `return` | 2 | v7, v5 | _none_ |
| 4 | `0x0000000000004300` | `copy` | 1 | v9 | v8 |
| 5 | `0x0000000000004300` | `return` | 1 | v10, v8 | _none_ |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v0 | `unique:0x0000000000000000` | 1 bytes | _temporary / unnamed_ | 0 |
| v2 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v3 | `const:0x0000000000000003` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v5 | `register:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | 2 |
| v6 | `const:0x0000000000000005` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v7 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v8 | `register:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | 4 |
| v9 | `const:0x0000000000000009` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v10 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v13 | `register:0x0000000000000008` | 8 bytes | condition | _input / undefined_ |

#### Native High P-Code listing

```text
bool = u0x00000000:1(0x00004300:0) implied (consumed=0xff) (internal=<native-object-address>) (create=0x0)
code() = #0x3:1 (consumed=0xff) (internal=<native-object-address>) (create=0x3)
uint64_t = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2)
uint64_t = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa)
xunknown8 = #0x5 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6)
xunknown8 = #0x9 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9)
xunknown8 = RAX(0x00004300:2) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5)
xunknown8 = RAX(0x00004300:4) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

uint64_t __cdecl pcode_branch_diamond(uint64_t condition)

{
  if (condition == 0) {
    return 5;
  }
  return 9;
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
bool = u0x00000000:1(0x00004300:0) implied (consumed=0xff) (internal=<native-object-address>) (create=0x0)
code() = #0x3:1 (consumed=0xff) (internal=<native-object-address>) (create=0x3)
uint64_t = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2)
uint64_t = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa)
xunknown8 = #0x5 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6)
xunknown8 = #0x9 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9)
xunknown8 = RAX(0x00004300:2) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5)
xunknown8 = RAX(0x00004300:4) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8)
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

