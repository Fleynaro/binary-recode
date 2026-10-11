# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeWideTypedRegisterLocalNarrowReturn`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeWideTypedRegisterLocalNarrowReturn

> A selected uint64 register local narrows explicitly at an int32 function return.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeWideTypedRegisterLocalNarrowReturn` |
| Entry | `0x0000000000004070` |
| Function interval (end exclusive) | `[0x0000000000004070, 0x0000000000004072)` |
| Input size | 2 P-Code operations |
| Provider source records | 2 |
| Direct Low P-Code operations | 2 |
| Native SSA operations / Varnodes | 2 / 3 |
| CFG blocks | 1 |
| Input context | Direct generic 64-bit P-Code provider; Sleigh was bypassed |
| C output size | 125 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000004070`
- **Function interval (end exclusive):** `[0x0000000000004070, 0x0000000000004072)`
- **Provider context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000004070`

```text
registers:0x0000000000000000:4 = CALL(program:0x0000000000004080:8)
```

#### Source address `0x0000000000004071`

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
| lol | uint64_t | `registers:0x0000000000000000:4` | 0 | no |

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
Basic Block 0 0x00004070-0x00004071
0x00004070:0:	RRET:4(0x00004070:0) = call fupdate_entity(free)
0x00004071:1:	return(#0x0)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000004070–0x0000000000004071 · 2 instructions&lt;br/&gt;LOW_PCODE RETURN"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000004070–0x0000000000004071` | 2 | `LOW_PCODE RETURN` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  Basic Block 0 0x00004070-0x00004071
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000004070"]
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `program` | `0x0000000000004070` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| _none_ |  |  |  |  |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_2["v2 · fspec:native_object_1 · 8 bytes"]
  vn_3["v3 · const:0x0000000000000000 · 8 bytes"]
  vn_5["v5 · registers:0x0000000000000000 · 4 bytes · lol"]
  op_0{"op 0 · call · 0x0000000000004070"}
  vn_2 -->|in 0| op_0
  op_0 -->|out| vn_5
  op_1{"op 1 · return · 0x0000000000004071"}
  vn_3 -->|in 0| op_1
  vn_5 -->|in 1| op_1
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_2 varnode
  class vn_3 varnode
  class vn_5 varnode
  class op_0 operation
  class op_1 operation
```

- **Operations:** 2
- **Varnodes:** 3

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 0 | `0x0000000000004070` | `call` | 0 | v2 | v5 |
| 1 | `0x0000000000004071` | `return` | 0 | v3, v5 | _none_ |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v2 | `fspec:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v3 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v5 | `registers:0x0000000000000000` | 4 bytes | lol | 0 |

#### Native High P-Code listing

```text
int32 = RRET:4(0x00004070:0) mapped nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x5)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3)
xunknown8 = fupdate_entity(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

int32 generic_lowpcode_cc update_entity_pointer(void)

{
  uint64_t lol;

  lol = update_entity();
  return (int32)lol;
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
int32 = RRET:4(0x00004070:0) mapped nlock (consumed=0xffffffff) (internal=<native-object-address>) (create=0x5)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3)
xunknown8 = fupdate_entity(free) (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x2)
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

