# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeArithmeticEndToEnd`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeArithmeticEndToEnd

> Hand-authored Low P-Code arithmetic passed directly to native analysis.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeArithmeticEndToEnd` |
| Entry | `0x0000000000004000` |
| Function interval (end exclusive) | `[0x0000000000004000, 0x0000000000004001)` |
| Input size | 15 P-Code operations |
| Provider source records | 1 |
| Direct Low P-Code operations | 15 |
| Native SSA operations / Varnodes | 11 / 19 |
| CFG blocks | 1 |
| Input context | Direct P-Code provider; Sleigh was bypassed |
| C output size | 189 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000004000`
- **Function interval (end exclusive):** `[0x0000000000004000, 0x0000000000004001)`
- **Provider context:** Direct P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000004000`

```text
unique:0x0000000000000000:8 = COPY(register:0x0000000000000008:8)
unique:0x0000000000000008:8 = INT_ADD(unique:0x0000000000000000:8, register:0x0000000000000010:8)
unique:0x0000000000000010:8 = INT_MULT(unique:0x0000000000000008:8, const:0x0000000000000003:8)
unique:0x0000000000000018:8 = INT_XOR(unique:0x0000000000000010:8, const:0x0000000000000055:8)
unique:0x0000000000000020:8 = INT_AND(unique:0x0000000000000018:8, const:0x000000000000ffff:8)
unique:0x0000000000000028:8 = INT_OR(unique:0x0000000000000020:8, const:0x0000000000010000:8)
unique:0x0000000000000030:8 = INT_LEFT(unique:0x0000000000000028:8, const:0x0000000000000001:8)
unique:0x0000000000000038:8 = INT_RIGHT(unique:0x0000000000000030:8, const:0x0000000000000001:8)
unique:0x0000000000000040:8 = INT_SUB(unique:0x0000000000000038:8, const:0x0000000000000002:8)
unique:0x0000000000000048:1 = INT_EQUAL(unique:0x0000000000000040:8, const:0x0000000000000000:8)
unique:0x0000000000000049:1 = BOOL_NEGATE(unique:0x0000000000000048:1)
unique:0x0000000000000050:8 = INT_ZEXT(unique:0x0000000000000049:1)
unique:0x0000000000000058:8 = INT_ADD(unique:0x0000000000000040:8, unique:0x0000000000000050:8)
register:0x0000000000000000:8 = COPY(unique:0x0000000000000058:8)
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint64_t |
| Calling convention | __cdecl |
| Full prototype | uint64_t __cdecl (uint64_t value @ register:0x0000000000000008:8, uint64_t bias @ register:0x0000000000000010:8) → register:0x0000000000000000:8 |

| Parameter | Injected type | Storage |
| --- | --- | --- |
| value | uint64_t | `register:0x0000000000000008:8` |
| bias | uint64_t | `register:0x0000000000000010:8` |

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
Basic Block 0 0x00004000-0x00004000
0x00004000:0:	u0x00000000(0x00004000:0) = RCX(free)
0x00004000:1:	u0x00000008(0x00004000:1) = u0x00000000(free) + RDX(free)
0x00004000:2:	u0x00000010(0x00004000:2) = u0x00000008(free) * #0x3
0x00004000:3:	u0x00000018(0x00004000:3) = u0x00000010(free) ^ #0x55
0x00004000:4:	u0x00000020(0x00004000:4) = u0x00000018(free) & #0xffff
0x00004000:5:	u0x00000028(0x00004000:5) = u0x00000020(free) | #0x10000
0x00004000:6:	u0x00000030(0x00004000:6) = u0x00000028(free) << #0x1
0x00004000:7:	u0x00000038(0x00004000:7) = u0x00000030(free) >> #0x1
0x00004000:8:	u0x00000040(0x00004000:8) = u0x00000038(free) - #0x2
0x00004000:9:	u0x00000048:1(0x00004000:9) = u0x00000040(free) == #0x0
0x00004000:a:	u0x00000049:1(0x00004000:a) = ! u0x00000048:1(free)
0x00004000:b:	u0x00000050(0x00004000:b) = ZEXT18(u0x00000049:1(free))
0x00004000:c:	u0x00000058(0x00004000:c) = u0x00000040(free) + u0x00000050(free)
0x00004000:d:	RAX(0x00004000:d) = u0x00000058(free)
0x00004000:e:	return(#0x0)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000004000–0x0000000000004000 · 1 instructions&lt;br/&gt;LOW_PCODE 15 directly supplied operations"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000004000–0x0000000000004000` | 1 | `LOW_PCODE 15 directly supplied operations` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  Basic Block 0 0x00004000-0x00004000
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000004000"]
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `ram` | `0x0000000000004000` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| _none_ |  |  |  |  |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_2["v2 · unique:0x0000000000000008 · 8 bytes"]
  vn_5["v5 · unique:0x0000000000000010 · 8 bytes"]
  vn_7["v7 · const:0x0000000000000003 · 8 bytes"]
  vn_8["v8 · unique:0x0000000000000018 · 8 bytes"]
  vn_10["v10 · const:0x0000000000000055 · 8 bytes"]
  vn_11["v11 · unique:0x0000000000000020 · 8 bytes"]
  vn_13["v13 · const:0x000000000000ffff · 8 bytes"]
  vn_14["v14 · unique:0x0000000000000028 · 8 bytes"]
  vn_16["v16 · const:0x0000000000010000 · 8 bytes"]
  vn_23["v23 · unique:0x0000000000000040 · 8 bytes · iVar1"]
  vn_26["v26 · unique:0x0000000000000048 · 1 bytes"]
  vn_28["v28 · const:0x0000000000000000 · 8 bytes"]
  vn_31["v31 · unique:0x0000000000000050 · 8 bytes"]
  vn_33["v33 · unique:0x0000000000000058 · 8 bytes"]
  vn_36["v36 · register:0x0000000000000000 · 8 bytes"]
  vn_38["v38 · const:0x0000000000000000 · 8 bytes"]
  vn_40["v40 · register:0x0000000000000008 · 8 bytes · value"]
  vn_41["v41 · register:0x0000000000000010 · 8 bytes · bias"]
  vn_49["v49 · const:0x0000000000000002 · 8 bytes"]
  op_1{"op 1 · + · 0x0000000000004000"}
  vn_40 -->|in 0| op_1
  vn_41 -->|in 1| op_1
  op_1 -->|out| vn_2
  op_2{"op 2 · * · 0x0000000000004000"}
  vn_2 -->|in 0| op_2
  vn_7 -->|in 1| op_2
  op_2 -->|out| vn_5
  op_3{"op 3 · ^ · 0x0000000000004000"}
  vn_5 -->|in 0| op_3
  vn_10 -->|in 1| op_3
  op_3 -->|out| vn_8
  op_4{"op 4 · &amp; · 0x0000000000004000"}
  vn_8 -->|in 0| op_4
  vn_13 -->|in 1| op_4
  op_4 -->|out| vn_11
  op_5{"op 5 · | · 0x0000000000004000"}
  vn_11 -->|in 0| op_5
  vn_16 -->|in 1| op_5
  op_5 -->|out| vn_14
  op_8{"op 8 · - · 0x0000000000004000"}
  vn_14 -->|in 0| op_8
  vn_49 -->|in 1| op_8
  op_8 -->|out| vn_23
  op_9{"op 9 · != · 0x0000000000004000"}
  vn_23 -->|in 0| op_9
  vn_28 -->|in 1| op_9
  op_9 -->|out| vn_26
  op_11{"op 11 · ZEXT · 0x0000000000004000"}
  vn_26 -->|in 0| op_11
  op_11 -->|out| vn_31
  op_12{"op 12 · + · 0x0000000000004000"}
  vn_23 -->|in 0| op_12
  vn_31 -->|in 1| op_12
  op_12 -->|out| vn_33
  op_13{"op 13 · copy · 0x0000000000004000"}
  vn_33 -->|in 0| op_13
  op_13 -->|out| vn_36
  op_14{"op 14 · return · 0x0000000000004000"}
  vn_38 -->|in 0| op_14
  vn_36 -->|in 1| op_14
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_2 varnode
  class vn_5 varnode
  class vn_7 varnode
  class vn_8 varnode
  class vn_10 varnode
  class vn_11 varnode
  class vn_13 varnode
  class vn_14 varnode
  class vn_16 varnode
  class vn_23 varnode
  class vn_26 varnode
  class vn_28 varnode
  class vn_31 varnode
  class vn_33 varnode
  class vn_36 varnode
  class vn_38 varnode
  class vn_40 varnode
  class vn_41 varnode
  class vn_49 varnode
  class op_1 operation
  class op_2 operation
  class op_3 operation
  class op_4 operation
  class op_5 operation
  class op_8 operation
  class op_9 operation
  class op_11 operation
  class op_12 operation
  class op_13 operation
  class op_14 operation
```

- **Operations:** 11
- **Varnodes:** 19

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 1 | `0x0000000000004000` | `+` | 0 | v40, v41 | v2 |
| 2 | `0x0000000000004000` | `*` | 0 | v2, v7 | v5 |
| 3 | `0x0000000000004000` | `^` | 0 | v5, v10 | v8 |
| 4 | `0x0000000000004000` | `&` | 0 | v8, v13 | v11 |
| 5 | `0x0000000000004000` | `\|` | 0 | v11, v16 | v14 |
| 8 | `0x0000000000004000` | `-` | 0 | v14, v49 | v23 |
| 9 | `0x0000000000004000` | `!=` | 0 | v23, v28 | v26 |
| 11 | `0x0000000000004000` | `ZEXT` | 0 | v26 | v31 |
| 12 | `0x0000000000004000` | `+` | 0 | v23, v31 | v33 |
| 13 | `0x0000000000004000` | `copy` | 0 | v33 | v36 |
| 14 | `0x0000000000004000` | `return` | 0 | v38, v36 | _none_ |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v2 | `unique:0x0000000000000008` | 8 bytes | _temporary / unnamed_ | 1 |
| v5 | `unique:0x0000000000000010` | 8 bytes | _temporary / unnamed_ | 2 |
| v7 | `const:0x0000000000000003` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v8 | `unique:0x0000000000000018` | 8 bytes | _temporary / unnamed_ | 3 |
| v10 | `const:0x0000000000000055` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v11 | `unique:0x0000000000000020` | 8 bytes | _temporary / unnamed_ | 4 |
| v13 | `const:0x000000000000ffff` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v14 | `unique:0x0000000000000028` | 8 bytes | _temporary / unnamed_ | 5 |
| v16 | `const:0x0000000000010000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v23 | `unique:0x0000000000000040` | 8 bytes | iVar1 | 8 |
| v26 | `unique:0x0000000000000048` | 1 bytes | _temporary / unnamed_ | 9 |
| v28 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v31 | `unique:0x0000000000000050` | 8 bytes | _temporary / unnamed_ | 11 |
| v33 | `unique:0x0000000000000058` | 8 bytes | _temporary / unnamed_ | 12 |
| v36 | `register:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | 13 |
| v38 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v40 | `register:0x0000000000000008` | 8 bytes | value | _input / undefined_ |
| v41 | `register:0x0000000000000010` | 8 bytes | bias | _input / undefined_ |
| v49 | `const:0x0000000000000002` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |

#### Native High P-Code listing

```text
bool = u0x00000048:1(0x00004000:9) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1a)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1c)
int8 = #0x3 (consumed=0xffff) (internal=<native-object-address>) (create=0x7)
int8 = u0x00000040(0x00004000:8) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17)
uint64_t = RCX(i) mapped tlock nlock (consumed=0xffff) (internal=<native-object-address>) (create=0x28)
uint64_t = RDX(i) mapped tlock nlock (consumed=0xffff) (internal=<native-object-address>) (create=0x29)
uint64_t = u0x00000008(0x00004000:1) implied (consumed=0xffff) (internal=<native-object-address>) (create=0x2)
uint64_t = u0x00000010(0x00004000:2) implied (consumed=0xffff) (internal=<native-object-address>) (create=0x5)
uint64_t = u0x00000018(0x00004000:3) implied (consumed=0xffff) (internal=<native-object-address>) (create=0x8)
uint64_t = u0x00000020(0x00004000:4) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb)
uint64_t = u0x00000028(0x00004000:5) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe)
uint8 = #0x10000 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x10)
uint8 = #0x2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x31)
uint8 = #0x55 (consumed=0xffff) (internal=<native-object-address>) (create=0xa)
uint8 = #0xffff (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd)
uint8 = RAX(0x00004000:d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x24)
uint8 = u0x00000050(0x00004000:b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1f)
uint8 = u0x00000058(0x00004000:c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x21)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x26)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c

uint64_t __cdecl pcode_arithmetic(uint64_t value,uint64_t bias)

{
  int8 iVar1;

  iVar1 = (((value + bias) * 3 ^ 0x55) & 0xffff | 0x10000) - 2;
  return iVar1 + (uint8)(iVar1 != 0);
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
bool = u0x00000048:1(0x00004000:9) implied (consumed=0xff) (internal=<native-object-address>) (create=0x1a)
int8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1c)
int8 = #0x3 (consumed=0xffff) (internal=<native-object-address>) (create=0x7)
int8 = u0x00000040(0x00004000:8) mapped (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x17)
uint64_t = RCX(i) mapped tlock nlock (consumed=0xffff) (internal=<native-object-address>) (create=0x28)
uint64_t = RDX(i) mapped tlock nlock (consumed=0xffff) (internal=<native-object-address>) (create=0x29)
uint64_t = u0x00000008(0x00004000:1) implied (consumed=0xffff) (internal=<native-object-address>) (create=0x2)
uint64_t = u0x00000010(0x00004000:2) implied (consumed=0xffff) (internal=<native-object-address>) (create=0x5)
uint64_t = u0x00000018(0x00004000:3) implied (consumed=0xffff) (internal=<native-object-address>) (create=0x8)
uint64_t = u0x00000020(0x00004000:4) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb)
uint64_t = u0x00000028(0x00004000:5) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xe)
uint8 = #0x10000 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x10)
uint8 = #0x2 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x31)
uint8 = #0x55 (consumed=0xffff) (internal=<native-object-address>) (create=0xa)
uint8 = #0xffff (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xd)
uint8 = RAX(0x00004000:d) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x24)
uint8 = u0x00000050(0x00004000:b) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x1f)
uint8 = u0x00000058(0x00004000:c) implied (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x21)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x26)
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

