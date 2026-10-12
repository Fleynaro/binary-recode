# Direct Low P-Code Decompiler Report

> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. This report preserves the operation input, control-flow structure, analyzed SSA graph, injected ABI/type inputs, and emitted C for human inspection.

- **Function case:** `DirectLowPcodeTypedStackStructureLocal`
- **Input format:** direct Low P-Code provider records; Sleigh is bypassed
- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed
- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses and Low P-Code values remain exact
- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured graph and operation inventory retain their native sequence IDs
- **Graphs:** Mermaid flowcharts are embedded in this Markdown document

## DirectLowPcodeTypedStackStructureLocal

> A provider-assigned stack structure type selects both named fields in C output.

### Overview

| Fact | Value |
| --- | --- |
| Function | `DirectLowPcodeTypedStackStructureLocal` |
| Entry | `0x0000000000004050` |
| Function interval (end exclusive) | `[0x0000000000004050, 0x0000000000004057)` |
| Input size | 7 P-Code operations |
| Provider source records | 7 |
| Direct Low P-Code operations | 7 |
| Native SSA operations / Varnodes | 5 / 8 |
| CFG blocks | 1 |
| Input context | Direct generic 64-bit P-Code provider; Sleigh was bypassed |
| C output size | 145 characters |

### INPUT

#### Provider-supplied operation program

- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved
- **Function entry:** `0x0000000000004050`
- **Function interval (end exclusive):** `[0x0000000000004050, 0x0000000000004057)`
- **Provider context:** Direct generic 64-bit P-Code provider; Sleigh was bypassed

### Direct Low P-Code listing

Each record below is submitted as canonical domain P-Code; no processor decoder translates it.

#### Source address `0x0000000000004050`

```text
unique:0x0000000000000100:8 = INT_ADD(registers:0x0000000000000008:8, const:0xffffffffffffffe0:8)
```

#### Source address `0x0000000000004051`

```text
unique:0x0000000000000108:8 = LOAD<data>(unique:0x0000000000000100:8)
```

#### Source address `0x0000000000004052`

```text
unique:0x0000000000000110:4 = SUBPIECE(unique:0x0000000000000108:8, const:0x0000000000000000:8)
```

#### Source address `0x0000000000004053`

```text
unique:0x0000000000000118:4 = SUBPIECE(unique:0x0000000000000108:8, const:0x0000000000000004:8)
```

#### Source address `0x0000000000004054`

```text
unique:0x0000000000000120:4 = INT_ADD(unique:0x0000000000000110:4, unique:0x0000000000000118:4)
```

#### Source address `0x0000000000004055`

```text
registers:0x0000000000000000:4 = COPY(unique:0x0000000000000120:4)
```

#### Source address `0x0000000000004056`

```text
RETURN(const:0x0000000000000000:8)
```

### Function prototype

| Role | Type and ABI details |
| --- | --- |
| Return | uint32 |
| Calling convention | generic_lowpcode_cc |
| Full prototype | uint32 generic_lowpcode_cc () → registers:0x0000000000000000:4 |

| Parameter | Injected type | Storage |
| --- | --- | --- |

### Explicit local-variable inputs

| Variable | Injected type | Storage | Identity | Isolated |
| --- | --- | --- | --- | --- |
| ped | Ped | `stack:0xffffffffffffffe0:8` | 0 | yes |

### Reachable injected type definitions

The table expands types referenced by the injected prototype and local-variable records.

| Type | Size | Category | signed_value (provider) | Definition / members |
| --- | ---: | --- | --- | --- |
| Ped | 8 bytes | structure | true | struct Ped { uint32 health; uint32 ammo; };<br/>health @ +0x0; uint32<br/>ammo @ +0x4; uint32 |
| uint32 | 4 bytes | unsigned integer | false | _no additional definition_ |

## Low P-Code (direct provider input)

This is the canonical provider input before native high-level analysis.

```text
0
Basic Block 0 0x00004050-0x00004056
0x00004050:0:	u0x00000100(0x00004050:0) = SP(free) + #0xffffffffffffffe0
0x00004051:1:	u0x00000108(0x00004051:1) = *(data,u0x00000100(free))
0x00004052:2:	u0x00000110:4(0x00004052:2) = SUB84(u0x00000108(free),#0x0)
0x00004053:3:	u0x00000118:4(0x00004053:3) = SUB84(u0x00000108(free),#0x4)
0x00004054:4:	u0x00000120:4(0x00004054:4) = u0x00000110:4(free) + u0x00000118:4(free)
0x00004055:5:	RRET:4(0x00004055:5) = u0x00000120:4(free)
0x00004056:6:	return(#0x0)
```

## Control-Flow Graph

### Control-flow graph

The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. Calls remain instruction-level facts; unresolved indirect branches are called out in the block table.

```mermaid
flowchart TD
  bb_0["B0 · 0x0000000000004050–0x0000000000004056 · 7 instructions&lt;br/&gt;LOW_PCODE RETURN"]
  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d
  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b
  class bb_0 basic
```

| Block | Address range | Instructions | Terminator | Successors |
| ---: | --- | ---: | --- | --- |
| B0 | `0x0000000000004050–0x0000000000004056` | 7 | `LOW_PCODE RETURN` | _none / function exit_ |

#### Native structured control-flow view

```text
0
  Basic Block 0 0x00004050-0x00004056
```

## High P-Code (native SSA analysis)

The SSA graph below uses the structured operation and Varnode provenance captured from the native analysis. The full native Varnode inventory follows as text.

#### Native High Control-Flow Graph

This is the transformed native graph that owns SSA operations. It is reported separately from the decoded machine CFG above because block boundaries and edge order can differ.

```mermaid
flowchart TD
  high_block_0["High block 0 · 0x0000000000004050"]
```

#### High CFG block inventory

| Block | Address space | Entry address |
| ---: | --- | --- |
| 0 | `program` | `0x0000000000004050` |

#### High CFG edge inventory

| Source | Target | Outgoing slot | Incoming slot | Native flags |
| ---: | ---: | ---: | ---: | --- |
| _none_ |  |  |  |  |

### High P-Code SSA graph

Each operation is connected to its input and output Varnode. Node IDs are the native per-result creation/sequence IDs; addresses identify the source instruction.

```mermaid
flowchart LR
  vn_6["v6 · unique:0x0000000000000110 · 4 bytes"]
  vn_8["v8 · const:0x0000000000000000 · 8 bytes"]
  vn_9["v9 · unique:0x0000000000000118 · 4 bytes"]
  vn_11["v11 · const:0x0000000000000004 · 8 bytes"]
  vn_12["v12 · unique:0x0000000000000120 · 4 bytes"]
  vn_15["v15 · registers:0x0000000000000000 · 4 bytes"]
  vn_17["v17 · const:0x0000000000000000 · 8 bytes"]
  vn_21["v21 · stack:0xffffffffffffffe0 · 8 bytes · ped"]
  op_2{"op 2 · SUB · 0x0000000000004052"}
  vn_21 -->|in 0| op_2
  vn_8 -->|in 1| op_2
  op_2 -->|out| vn_6
  op_3{"op 3 · SUB · 0x0000000000004053"}
  vn_21 -->|in 0| op_3
  vn_11 -->|in 1| op_3
  op_3 -->|out| vn_9
  op_4{"op 4 · + · 0x0000000000004054"}
  vn_6 -->|in 0| op_4
  vn_9 -->|in 1| op_4
  op_4 -->|out| vn_12
  op_5{"op 5 · copy · 0x0000000000004055"}
  vn_12 -->|in 0| op_5
  op_5 -->|out| vn_15
  op_6{"op 6 · return · 0x0000000000004056"}
  vn_17 -->|in 0| op_6
  vn_15 -->|in 1| op_6
  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08
  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e
  class vn_6 varnode
  class vn_8 varnode
  class vn_9 varnode
  class vn_11 varnode
  class vn_12 varnode
  class vn_15 varnode
  class vn_17 varnode
  class vn_21 varnode
  class op_2 operation
  class op_3 operation
  class op_4 operation
  class op_5 operation
  class op_6 operation
```

- **Operations:** 5
- **Varnodes:** 8

#### Operation inventory

| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |
| ---: | --- | --- | ---: | --- | --- |
| 2 | `0x0000000000004052` | `SUB` | 0 | v21, v8 | v6 |
| 3 | `0x0000000000004053` | `SUB` | 0 | v21, v11 | v9 |
| 4 | `0x0000000000004054` | `+` | 0 | v6, v9 | v12 |
| 5 | `0x0000000000004055` | `copy` | 0 | v12 | v15 |
| 6 | `0x0000000000004056` | `return` | 0 | v17, v15 | _none_ |

#### Varnode inventory

| Varnode | Storage | Width | High variable | Defining operation |
| ---: | --- | ---: | --- | ---: |
| v6 | `unique:0x0000000000000110` | 4 bytes | _temporary / unnamed_ | 2 |
| v8 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v9 | `unique:0x0000000000000118` | 4 bytes | _temporary / unnamed_ | 3 |
| v11 | `const:0x0000000000000004` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v12 | `unique:0x0000000000000120` | 4 bytes | _temporary / unnamed_ | 4 |
| v15 | `registers:0x0000000000000000` | 4 bytes | _temporary / unnamed_ | 5 |
| v17 | `const:0x0000000000000000` | 8 bytes | _temporary / unnamed_ | _input / undefined_ |
| v21 | `stack:0xffffffffffffffe0` | 8 bytes | ped | _input / undefined_ |

#### Native High P-Code listing

```text
Ped = s0xffffffffffffffe0(i) tied mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x15)
uint32 = RRET:4(0x00004055:5) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xf)
uint32 = u0x00000110:4(0x00004052:2) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6)
uint32 = u0x00000118:4(0x00004053:3) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x9)
uint32 = u0x00000120:4(0x00004054:4) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xc)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x11)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8)
xunknown8 = #0x4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb)
```

## Decompiled C

The following C text is the complete output of the native C printer for this fixture.

```c
struct Ped { uint32 health; uint32 ammo; };

uint32 generic_lowpcode_cc typed_stack_ped(void)

{
  Ped ped;

  return ped.health + ped.ammo;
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
Ped = s0xffffffffffffffe0(i) tied mapped tlock nlock (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x15)
uint32 = RRET:4(0x00004055:5) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xf)
uint32 = u0x00000110:4(0x00004052:2) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x6)
uint32 = u0x00000118:4(0x00004053:3) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0x9)
uint32 = u0x00000120:4(0x00004054:4) implied (consumed=0xffffffff) (internal=<native-object-address>) (create=0xc)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x11)
xunknown8 = #0x0 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0x8)
xunknown8 = #0x4 (consumed=0xffffffffffffffff) (internal=<native-object-address>) (create=0xb)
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

