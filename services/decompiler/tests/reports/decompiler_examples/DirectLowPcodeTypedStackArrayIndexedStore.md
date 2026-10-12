# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeTypedStackArrayIndexedStore`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeTypedStackArrayIndexedStore

> A mapped int64 array supplies its element type to indexed STORE and LOAD expressions without a whole-array input.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeTypedStackArrayIndexedStore` |
| Entry | `0x0000000000004054` |
| Function interval (end exclusive) | `[0x0000000000004054, 0x000000000000405b)` |
| Input size | 7 P-Code operations |
| Provider source records | 7 |
| Direct Low P-Code operations | 7 |
| Native SSA operations / Varnodes | 7 / 13 |
| CFG blocks | 1 |
| Input context | Direct generic 64-bit P-Code provider; Sleigh was bypassed |
| C output size | 190 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000004054`
- **Function interval (end exclusive):** `[0x0000000000004054, 0x000000000000405b)`
- **Provider context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000004054`

```text
unique:0x0000000000000180:8 = INT_ADD(registers:0x0000000000000008:8, const:0xffffffffffffffc0:8)
```

#### Source address `0x0000000000004055`

```text
unique:0x0000000000000188:8 = INT_MULT(registers:0x0000000000000018:8, const:0x0000000000000008:8)
```

#### Source address `0x0000000000004056`

```text
unique:0x0000000000000190:8 = INT_ADD(unique:0x0000000000000180:8, unique:0x0000000000000188:8)
```

#### Source address `0x0000000000004057`

```text
STORE<data>(unique:0x0000000000000190:8, registers:0x0000000000000010:8)
```

#### Source address `0x0000000000004058`

```text
unique:0x0000000000000198:8 = LOAD<data>(unique:0x0000000000000190:8)
```

#### Source address `0x0000000000004059`

```text
registers:0x0000000000000000:8 = COPY(unique:0x0000000000000198:8)
```

#### Source address `0x000000000000405a`

```text
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint64_t |
| Calling convention | generic_lowpcode_cc |
| Full prototype | uint64_t generic_lowpcode_cc (uint8_t * source @ registers:0x0000000000000010:8, uint64_t index @ registers:0x0000000000000018:8) → registers:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| source | uint8_t * | `registers:0x0000000000000010:8` |
| index | uint64_t | `registers:0x0000000000000018:8` |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| items | SignedWordArray2 | `stack:0xffffffffffffffc0:16` | 0 | yes |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| SignedWordArray2 | 16 bytes | array | true | Element type: int64_t<br/>Element count: 2 |
| int64_t | 8 bytes | signed integer | true | _no additional definition_ |
| uint64_t | 8 bytes | unsigned integer | false | _no additional definition_ |
| uint8_t | 1 bytes | unsigned integer | false | _no additional definition_ |
| uint8_t * | 8 bytes | pointer | false | Element type: uint8_t |

## Low P-Code (direct provider input)

This is the canonical provider input before native high-level analysis.

```text
0
Basic Block 0 0x00004054-0x0000405a
0x00004054:0:	u0x00000180(0x00004054:0) = SP(free) + #0xffffffffffffffc0
0x00004055:1:	u0x00000188(0x00004055:1) = A1(free) * #0x8
0x00004056:2:	u0x00000190(0x00004056:2) = u0x00000180(free) + u0x00000188(free)
0x00004057:3:	*(data,u0x00000190(free)) = A0(free)
0x00004058:4:	u0x00000198(0x00004058:4) = *(data,u0x00000190(free))
0x00004059:5:	RRET(0x00004059:5) = u0x00000198(free)
0x0000405a:6:	return(#0x0)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000004054–0x000000000000405a · 7 instructions&lt;br/&gt;LOW_PCODE RETURN"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000004054–0x000000000000405a` | 7 | `LOW_PCODE RETURN` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  Basic Block 0 0x00004054-0x0000405a
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000004054"]
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `program` | `0x0000000000004054` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| _none_ |  |  |  |  |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_6["v6 · unique:0x0000000000000190 · 8 bytes"]
  vn_9["v9 · const:native_object_1 · 8 bytes"]
  vn_12["v12 · unique:0x0000000000000198 · 8 bytes"]
  vn_13["v13 · const:native_object_1 · 8 bytes"]
  vn_15["v15 · registers:0x0000000000000000 · 8 bytes"]
  vn_17["v17 · const:0x0000000000000000 · 8 bytes"]
  vn_19["v19 · registers:0x0000000000000010 · 8 bytes · source"]
  vn_20["v20 · registers:0x0000000000000018 · 8 bytes · index"]
  vn_21["v21 · registers:0x0000000000000008 · 8 bytes · in_SP"]
  vn_28["v28 · const:0xffffffffffffffc0 · 8 bytes"]
  vn_29["v29 · unique:0x0000000010000010 · 8 bytes"]
  vn_32["v32 · const:0x0000000000000008 · 8 bytes"]
  vn_34["v34 · unique:0x0000000010000028 · 8 bytes"]
  op_3{"op 3 · store · 0x0000000000004057"}
  vn_9 -->|in 0| op_3
  vn_6 -->|in 1| op_3
  vn_34 -->|in 2| op_3
  op_4{"op 4 · load · 0x0000000000004058"}
  vn_13 -->|in 0| op_4
  vn_6 -->|in 1| op_4
  op_4 -->|out| vn_12
  op_5{"op 5 · copy · 0x0000000000004059"}
  vn_12 -->|in 0| op_5
  op_5 -->|out| vn_15
  op_6{"op 6 · return · 0x000000000000405a"}
  vn_17 -->|in 0| op_6
  vn_15 -->|in 1| op_6
  op_9{"op 9 · -&gt; · 0x0000000000004056"}
  vn_21 -->|in 0| op_9
  vn_28 -->|in 1| op_9
  op_9 -->|out| vn_29
  op_11{"op 11 · + · 0x0000000000004056"}
  vn_29 -->|in 0| op_11
  vn_20 -->|in 1| op_11
  vn_32 -->|in 2| op_11
  op_11 -->|out| vn_6
  op_12{"op 12 · (cast) · 0x0000000000004057"}
  vn_19 -->|in 0| op_12
  op_12 -->|out| vn_34
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_6 varnode
  class vn_9 varnode
  class vn_12 varnode
  class vn_13 varnode
  class vn_15 varnode
  class vn_17 varnode
  class vn_19 varnode
  class vn_20 varnode
  class vn_21 varnode
  class vn_28 varnode
  class vn_29 varnode
  class vn_32 varnode
  class vn_34 varnode
  class op_3 operation
  class op_4 operation
  class op_5 operation
  class op_6 operation
  class op_9 operation
  class op_11 operation
  class op_12 operation
```

- **Operations:** 7
- **Varnodes:** 13

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 3 | `0x0000000000004057` | `store` | 0 | v9, v6, v34 | _none_ |
| 4 | `0x0000000000004058` | `load` | 0 | v13, v6 | v12 |
| 5 | `0x0000000000004059` | `copy` | 0 | v12 | v15 |
| 6 | `0x000000000000405a` | `return` | 0 | v17, v15 | _none_ |
| 9 | `0x0000000000004056` | `->` | 0 | v21, v28 | v29 |
| 11 | `0x0000000000004056` | `+` | 0 | v29, v20, v32 | v6 |
| 12 | `0x0000000000004057` | `(cast)` | 0 | v19 | v34 |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v6 | `unique:0x0000000000000190` | 8 bytes | _temporary / unnamed_ | 11 |
| v9 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v12 | `unique:0x0000000000000198` | 8 bytes | _temporary / unnamed_ | 4 |
| v13 | `const:native_object_1` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v15 | `registers:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | 5 |
| v17 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v19 | `registers:0x0000000000000010` | 8 bytes | source | _input / undefined_ |
| v20 | `registers:0x0000000000000018` | 8 bytes | index | _input / undefined_ |
| v21 | `registers:0x0000000000000008` | 8 bytes | in_SP | _input / undefined_ |
| v28 | `const:0xffffffffffffffc0` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v29 | `unique:0x0000000010000010` | 8 bytes | _temporary / unnamed_ | 9 |
| v32 | `const:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v34 | `unique:0x0000000010000028` | 8 bytes | _temporary / unnamed_ | 12 |

#### Native High P-Code listing

```text
int64_t * = u0x00000190(0x00004056:b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6)
int64_t * = u0x10000010(0x00004056:9) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d)
int64_t = RRET(0x00004059:5) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xf)
int64_t = u0x00000198(0x00004058:4) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc)
int64_t = u0x10000028(0x00004057:c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x22)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x20)
int8 = #0xffffffffffffffc0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1c)
uint64_t = A1(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x14)
uint8_t * = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x13)
unkbyte0 * = SP(i) mapped tlock base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x15)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x11)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

uint64_t generic_lowpcode_cc typed_array_store(uint8_t * source,uint64_t index)

{
  BADSPACEBASE *in_SP;
  int64_t items [2];

  items[index] = (int64_t)source;
  return items[index];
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
int64_t * = u0x00000190(0x00004056:b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x6)
int64_t * = u0x10000010(0x00004056:9) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1d)
int64_t = RRET(0x00004059:5) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xf)
int64_t = u0x00000198(0x00004058:4) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xc)
int64_t = u0x10000028(0x00004057:c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x22)
int8 = #0x8 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x20)
int8 = #0xffffffffffffffc0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1c)
uint64_t = A1(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x14)
uint8_t * = A0(i) mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x13)
unkbyte0 * = SP(i) mapped tlock base (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x15)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x11)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x9)
xunknown8 = #native_object_1 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd)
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

