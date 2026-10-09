# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeByteIncrement`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeByteIncrement

> A direct one-byte unsigned addition retains modulo-256 result width.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeByteIncrement` |
| Entry | `0x0000000000004500` |
| Function interval (end exclusive) | `[0x0000000000004500, 0x0000000000004501)` |
| Input size | 3 P-Code operations |
| Provider source records | 1 |
| Direct Low P-Code operations | 3 |
| Native SSA operations / Varnodes | 3 / 5 |
| CFG blocks | 1 |
| Input context | Direct P-Code provider; Sleigh was bypassed |
| C output size | 78 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000004500`
- **Function interval (end exclusive):** `[0x0000000000004500, 0x0000000000004501)`
- **Provider context:** Direct P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000004500`

```text
unique:0x0000000000000000:1 = INT_ADD(register:0x0000000000000008:1, const:0x0000000000000001:1)
register:0x0000000000000000:1 = COPY(unique:0x0000000000000000:1)
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint8_t |
| Calling convention | __cdecl |
| Full prototype | uint8_t __cdecl (uint8_t value @ register:0x0000000000000008:1) → register:0x0000000000000000:1 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| value | uint8_t | `register:0x0000000000000008:1` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| uint8_t | 1 bytes | unsigned integer | false | _no additional definition_ |

## Low P-Code (direct provider input)

This is the canonical provider input before native high-level analysis.

```text
0
Basic Block 0 0x00004500-0x00004500
0x00004500:0:	u0x00000000:1(0x00004500:0) = RCX:1(free) + #0x1:1
0x00004500:1:	RAX:1(0x00004500:1) = u0x00000000:1(free)
0x00004500:2:	return(#0x0)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000004500–0x0000000000004500 · 1 instructions&lt;br/&gt;LOW_PCODE one-byte unsigned increment"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000004500–0x0000000000004500` | 1 | `LOW_PCODE one-byte unsigned increment` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  Basic Block 0 0x00004500-0x00004500
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000004500"]
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `ram` | `0x0000000000004500` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| _none_ |  |  |  |  |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_0["v0 · unique:0x0000000000000000 · 1 bytes"]
  vn_2["v2 · const:0x0000000000000001 · 1 bytes"]
  vn_3["v3 · register:0x0000000000000000 · 1 bytes"]
  vn_5["v5 · const:0x0000000000000000 · 8 bytes"]
  vn_7["v7 · register:0x0000000000000008 · 1 bytes · value"]
  op_0{"op 0 · + · 0x0000000000004500"}
  vn_7 -->|in 0| op_0
  vn_2 -->|in 1| op_0
  op_0 -->|out| vn_0
  op_1{"op 1 · copy · 0x0000000000004500"}
  vn_0 -->|in 0| op_1
  op_1 -->|out| vn_3
  op_2{"op 2 · return · 0x0000000000004500"}
  vn_5 -->|in 0| op_2
  vn_3 -->|in 1| op_2
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_2 varnode
  class vn_3 varnode
  class vn_5 varnode
  class vn_7 varnode
  class op_0 operation
  class op_1 operation
  class op_2 operation
```

- **Operations:** 3
- **Varnodes:** 5

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 0 | `0x0000000000004500` | `+` | 0 | v7, v2 | v0 |
| 1 | `0x0000000000004500` | `copy` | 0 | v0 | v3 |
| 2 | `0x0000000000004500` | `return` | 0 | v5, v3 | _none_ |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v0 | `unique:0x0000000000000000` | 1 bytes | _temporary / unnamed_ | 0 |
| v2 | `const:0x0000000000000001` | 1 bytes | _temporary / unnamed_ | _input / undefined_ |
| v3 | `register:0x0000000000000000` | 1 bytes | _temporary / unnamed_ | 1 |
| v5 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v7 | `register:0x0000000000000008` | 1 bytes | value | _input / undefined_ |

#### Native High P-Code listing

```text
uint8_t = #0x1:1 (consumed=0xff) (internal=<native-object-address>) (create=0x2)
uint8_t = RAX:1(0x00004500:1) implied (consumed=0xff) (internal=<native-object-address>) (create=0x3)
uint8_t = RCX:1(i) mapped tlock nlock (consumed=0xff) (internal=<native-object-address>) (create=0x7)
uint8_t = u0x00000000:1(0x00004500:0) implied (consumed=0xff) (internal=<native-object-address>) (create=0x0)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

uint8_t __cdecl pcode_byte_increment(uint8_t value)

{
  return value + 1;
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
uint8_t = #0x1:1 (consumed=0xff) (internal=<native-object-address>) (create=0x2)
uint8_t = RAX:1(0x00004500:1) implied (consumed=0xff) (internal=<native-object-address>) (create=0x3)
uint8_t = RCX:1(i) mapped tlock nlock (consumed=0xff) (internal=<native-object-address>) (create=0x7)
uint8_t = u0x00000000:1(0x00004500:0) implied (consumed=0xff) (internal=<native-object-address>) (create=0x0)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x5)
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

