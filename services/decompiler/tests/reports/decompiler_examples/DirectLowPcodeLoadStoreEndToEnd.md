# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeLoadStoreEndToEnd`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeLoadStoreEndToEnd

> Hand-authored Low P-Code memory operations passed directly to native analysis.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeLoadStoreEndToEnd` |
| Entry | `0x0000000000004100` |
| Function interval (end exclusive) | `[0x0000000000004100, 0x0000000000004101)` |
| Input size | 6 P-Code operations |
| Provider source records | 1 |
| Direct Low P-Code operations | 6 |
| Native SSA operations / Varnodes | 6 / 10 |
| CFG blocks | 1 |
| Input context | Direct P-Code provider; Sleigh was bypassed |
| C output size | 117 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000004100`
- **Function interval (end exclusive):** `[0x0000000000004100, 0x0000000000004101)`
- **Provider context:** Direct P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000004100`

```text
unique:0x0000000000000000:8 = LOAD<ram>(register:0x0000000000000008:8)
unique:0x0000000000000008:8 = INT_ADD(unique:0x0000000000000000:8, register:0x0000000000000010:8)
STORE<ram>(register:0x0000000000000008:8, unique:0x0000000000000008:8)
unique:0x0000000000000010:8 = LOAD<ram>(register:0x0000000000000008:8)
register:0x0000000000000000:8 = COPY(unique:0x0000000000000010:8)
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint64_t |
| Calling convention | __cdecl |
| Full prototype | uint64_t __cdecl (uint64_t * output @ register:0x0000000000000008:8, uint64_t value @ register:0x0000000000000010:8) → register:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| output | uint64_t * | `register:0x0000000000000008:8` |
| value | uint64_t | `register:0x0000000000000010:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| _none_ |  |  |  |  |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |
| uint64_t * | 8 bytes | pointer | true | Element type: uint64_t |

## Low P-Code (direct provider input)

This is the canonical provider input before native high-level analysis.

```text
0
Basic Block 0 0x00004100-0x00004100
0x00004100:0:	u0x00000000(0x00004100:0) = *(ram,RCX(free))
0x00004100:1:	u0x00000008(0x00004100:1) = u0x00000000(free) + RDX(free)
0x00004100:2:	*(ram,RCX(free)) = u0x00000008(free)
0x00004100:3:	u0x00000010(0x00004100:3) = *(ram,RCX(free))
0x00004100:4:	RAX(0x00004100:4) = u0x00000010(free)
0x00004100:5:	return(#0x0)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000004100–0x0000000000004100 · 1 instructions&lt;br/&gt;LOW_PCODE LOAD / INT_ADD / STORE / LOAD / COPY / RETURN"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000004100–0x0000000000004100` | 1 | `LOW_PCODE LOAD / INT_ADD / STORE / LOAD / COPY / RETURN` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  Basic Block 0 0x00004100-0x00004100
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000004100"]
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `ram` | `0x0000000000004100` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| _none_ |  |  |  |  |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_0["v0 · unique:0x0000000000000000 · 8 bytes"]
  vn_1["v1 · const:native_object_1 · 8 bytes"]
  vn_3["v3 · unique:0x0000000000000008 · 8 bytes"]
  vn_6["v6 · const:native_object_1 · 8 bytes"]
  vn_9["v9 · unique:0x0000000000000010 · 8 bytes"]
  vn_10["v10 · const:native_object_1 · 8 bytes"]
  vn_12["v12 · register:0x0000000000000000 · 8 bytes"]
  vn_14["v14 · const:0x0000000000000000 · 8 bytes"]
  vn_16["v16 · register:0x0000000000000008 · 8 bytes · output"]
  vn_17["v17 · register:0x0000000000000010 · 8 bytes · value"]
  op_0{"op 0 · load · 0x0000000000004100"}
  vn_1 -->|in 0| op_0
  vn_16 -->|in 1| op_0
  op_0 -->|out| vn_0
  op_1{"op 1 · + · 0x0000000000004100"}
  vn_0 -->|in 0| op_1
  vn_17 -->|in 1| op_1
  op_1 -->|out| vn_3
  op_2{"op 2 · store · 0x0000000000004100"}
  vn_6 -->|in 0| op_2
  vn_16 -->|in 1| op_2
  vn_3 -->|in 2| op_2
  op_3{"op 3 · load · 0x0000000000004100"}
  vn_10 -->|in 0| op_3
  vn_16 -->|in 1| op_3
  op_3 -->|out| vn_9
  op_4{"op 4 · copy · 0x0000000000004100"}
  vn_9 -->|in 0| op_4
  op_4 -->|out| vn_12
  op_5{"op 5 · return · 0x0000000000004100"}
  vn_14 -->|in 0| op_5
  vn_12 -->|in 1| op_5
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_1 varnode
  class vn_3 varnode
  class vn_6 varnode
  class vn_9 varnode
  class vn_10 varnode
  class vn_12 varnode
  class vn_14 varnode
  class vn_16 varnode
  class vn_17 varnode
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
| 0 | `0x0000000000004100` | `load` | 0 | v1, v16 | v0 |
| 1 | `0x0000000000004100` | `+` | 0 | v0, v17 | v3 |
| 2 | `0x0000000000004100` | `store` | 0 | v6, v16, v3 | _none_ |
| 3 | `0x0000000000004100` | `load` | 0 | v10, v16 | v9 |
| 4 | `0x0000000000004100` | `copy` | 0 | v9 | v12 |
| 5 | `0x0000000000004100` | `return` | 0 | v14, v12 | _none_ |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v0 | `unique:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | 0 |
| v1 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v3 | `unique:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | 1 |
| v6 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v9 | `unique:0x0000000000000010` | 8 bytes | _temporary / unnamed_ | 3 |
| v10 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v12 | `register:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | 4 |
| v14 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v16 | `register:0x0000000000000008` | 8 bytes | output | _input / undefined_ |
| v17 | `register:0x0000000000000010` | 8 bytes | value | _input / undefined_ |

#### Native High P-Code listing

```text
uint64_t * = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x10)
uint64_t = RAX(0x00004100:4) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc)
uint64_t = RDX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x11)
uint64_t = u0x00000000(0x00004100:0) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x0)
uint64_t = u0x00000008(0x00004100:1) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3)
uint64_t = u0x00000010(0x00004100:3) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

uint64_t __cdecl pcode_memory(uint64_t * output,uint64_t value)

{
  *output = *output + value;
  return *output;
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
uint64_t * = RCX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x10)
uint64_t = RAX(0x00004100:4) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc)
uint64_t = RDX(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x11)
uint64_t = u0x00000000(0x00004100:0) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x0)
uint64_t = u0x00000008(0x00004100:1) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3)
uint64_t = u0x00000010(0x00004100:3) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xa)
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

