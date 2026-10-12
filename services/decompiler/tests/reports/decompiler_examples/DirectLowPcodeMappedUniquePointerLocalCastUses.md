# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeMappedUniquePointerLocalCastUses`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeMappedUniquePointerLocalCastUses

> A locked integer type on a mapped unique-space local remains visible in assignments and pointer-valued LOADs.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeMappedUniquePointerLocalCastUses` |
| Entry | `0x0000000000004058` |
| Function interval (end exclusive) | `[0x0000000000004058, 0x000000000000405c)` |
| Input size | 4 P-Code operations |
| Provider source records | 4 |
| Direct Low P-Code operations | 4 |
| Native SSA operations / Varnodes | 5 / 7 |
| CFG blocks | 1 |
| Input context | Direct generic 64-bit P-Code provider; Sleigh was bypassed |
| C output size | 154 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000004058`
- **Function interval (end exclusive):** `[0x0000000000004058, 0x000000000000405c)`
- **Provider context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000004058`

```text
unique:0x0000000000000500:8 = CAST(registers:0x0000000000000010:8)
```

#### Source address `0x0000000000004059`

```text
unique:0x0000000000000508:4 = LOAD<data>(unique:0x0000000000000500:8)
```

#### Source address `0x000000000000405a`

```text
registers:0x0000000000000000:4 = COPY(unique:0x0000000000000508:4)
```

#### Source address `0x000000000000405b`

```text
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | int32 |
| Calling convention | generic_lowpcode_cc |
| Full prototype | int32 generic_lowpcode_cc (int32_t * source @ registers:0x0000000000000010:8) → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| source | int32_t * | `registers:0x0000000000000010:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| piVar1 | uint64_t | `unique:0x0000000000000500:8` | 0 | yes |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| int32 | 4 bytes | signed integer | true | _no additional definition_ |
| int32_t * | 8 bytes | pointer | false | Element type: int32 |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |

## Low P-Code (direct provider input)

This is the canonical provider input before native high-level analysis.

```text
0
Basic Block 0 0x00004058-0x0000405b
0x00004058:0:	u0x00000500(0x00004058:0) = (cast) A0(free)
0x00004059:1:	u0x00000508:4(0x00004059:1) = *(data,u0x00000500(free))
0x0000405a:2:	RRET:4(0x0000405a:2) = u0x00000508:4(free)
0x0000405b:3:	return(#0x0)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000004058–0x000000000000405b · 4 instructions&lt;br/&gt;LOW_PCODE RETURN"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000004058–0x000000000000405b` | 4 | `LOW_PCODE RETURN` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  Basic Block 0 0x00004058-0x0000405b
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000004058"]
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `program` | `0x0000000000004058` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| _none_ |  |  |  |  |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_0["v0 · unique:0x0000000000000500 · 8 bytes · piVar1"]
  vn_2["v2 · unique:0x0000000000000508 · 4 bytes"]
  vn_3["v3 · const:native_object_1 · 8 bytes"]
  vn_5["v5 · registers:0x0000000000000000 · 4 bytes"]
  vn_7["v7 · const:0x0000000000000000 · 8 bytes"]
  vn_9["v9 · registers:0x0000000000000010 · 8 bytes · source"]
  vn_11["v11 · unique:0x0000000010000000 · 8 bytes"]
  op_0{"op 0 · (cast) · 0x0000000000004058"}
  vn_9 -->|in 0| op_0
  op_0 -->|out| vn_0
  op_1{"op 1 · load · 0x0000000000004059"}
  vn_3 -->|in 0| op_1
  vn_11 -->|in 1| op_1
  op_1 -->|out| vn_2
  op_2{"op 2 · copy · 0x000000000000405a"}
  vn_2 -->|in 0| op_2
  op_2 -->|out| vn_5
  op_3{"op 3 · return · 0x000000000000405b"}
  vn_7 -->|in 0| op_3
  vn_5 -->|in 1| op_3
  op_4{"op 4 · (cast) · 0x0000000000004059"}
  vn_0 -->|in 0| op_4
  op_4 -->|out| vn_11
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_0 varnode
  class vn_2 varnode
  class vn_3 varnode
  class vn_5 varnode
  class vn_7 varnode
  class vn_9 varnode
  class vn_11 varnode
  class op_0 operation
  class op_1 operation
  class op_2 operation
  class op_3 operation
  class op_4 operation
```

- **Operations:** 5
- **Varnodes:** 7

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 0 | `0x0000000000004058` | `(cast)` | 0 | v9 | v0 |
| 1 | `0x0000000000004059` | `load` | 0 | v3, v11 | v2 |
| 2 | `0x000000000000405a` | `copy` | 0 | v2 | v5 |
| 3 | `0x000000000000405b` | `return` | 0 | v7, v5 | _none_ |
| 4 | `0x0000000000004059` | `(cast)` | 0 | v0 | v11 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v0 | `unique:0x0000000000000500` | 8 bytes | piVar1 | 0 |
| v2 | `unique:0x0000000000000508` | 4 bytes | _temporary / unnamed_ | 1 |
| v3 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v5 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 2 |
| v7 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v9 | `registers:0x0000000000000010` | 8 bytes | source | _input / undefined_ |
| v11 | `unique:0x0000000010000000` | 8 bytes | _temporary / unnamed_ | 4 |

#### Native High P-Code listing

```text
int32 * = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9)
uint64_t = u0x00000500(0x00004058:0) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x0)
xunknown4 * = u0x10000000(0x00004059:4) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb)
xunknown4 = RRET:4(0x0000405a:2) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x5)
xunknown4 = u0x00000508:4(0x00004059:1) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

int32 generic_lowpcode_cc unique_typed_pointer(int32_t * source)

{
  uint64_t piVar1;

  piVar1 = (uint64_t)source;
  return *(undefined4 *)piVar1;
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
int32 * = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9)
uint64_t = u0x00000500(0x00004058:0) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x0)
xunknown4 * = u0x10000000(0x00004059:4) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb)
xunknown4 = RRET:4(0x0000405a:2) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x5)
xunknown4 = u0x00000508:4(0x00004059:1) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x2)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x7)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x3)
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

