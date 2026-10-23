# Global DFG Integration Report: S1_8PacketOverlayLayouts

This parser reads a 16-bit opcode at +0x02, then reads the same payload start at +0x04 as four bytes under opcode 5 or eight bytes under opcode 6. The aggregate observed shape is only an evidence envelope over those branch-qualified views; it does not say both payload widths coexist in one runtime layout. The observations can describe packet variants, a tagged union, or a network-buffer parser equally well; machine evidence alone does not select a C++ class hierarchy or prove that the bytes were allocated as an object.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["s1_8_packet_overlay<br/>ram:0x825000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v21-e02b40e02f5e51e39903242345e965004926ba0fe7ea8868b083bc48cad93063` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| s1_8_packet_overlay | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| s1_8_packet_overlay | ram:0x825000 | 5 | 15 | 19 | 0 | 3 | yes |

## Query observations

No interprocedural query was required for this report.


## Function s1_8_packet_overlay

Entry: ram:0x825000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t parse_packet(const unsigned char *bytes) {
    uint16_t opcode = read_u16(bytes + 0x02);
    if (opcode == 5) return read_u32(bytes + 0x04);
    if (opcode == 6) return read_u64(bytes + 0x04);
    return 0;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x825000 | 0 | INT_ADD | u_825100:8 | RCX, 0x2:8 |
| ram:0x825000 | 1 | LOAD | u_825108:2 | 0x1:8, u_825100:8 |
| ram:0x825000 | 2 | INT_EQUAL | u_82510a:1 | u_825108:2, 0x5:2 |
| ram:0x825000 | 3 | CBRANCH | — | 0x825010:8, u_82510a:1 |
| ram:0x825001 | 0 | INT_EQUAL | u_82510b:1 | u_825108:2, 0x6:2 |
| ram:0x825001 | 1 | CBRANCH | — | 0x825020:8, u_82510b:1 |
| ram:0x825002 | 0 | RETURN | — | 0x0:8 |
| ram:0x825010 | 0 | INT_ADD | u_825110:8 | RCX, 0x4:8 |
| ram:0x825010 | 1 | LOAD | u_825118:4 | 0x1:8, u_825110:8 |
| ram:0x825010 | 2 | COPY | register:0x0:4 | u_825118:4 |
| ram:0x825010 | 3 | RETURN | — | 0x0:8 |
| ram:0x825020 | 0 | INT_ADD | u_825120:8 | RCX, 0x4:8 |
| ram:0x825020 | 1 | LOAD | u_825128:8 | 0x1:8, u_825120:8 |
| ram:0x825020 | 2 | COPY | RAX | u_825128:8 |
| ram:0x825020 | 3 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x825000 … ram:0x825000\nops=4"]
F0_B2["B2\nram:0x825001 … ram:0x825001\nops=2"]
F0_B3["B3\nram:0x825002 … ram:0x825002\nops=1"]
F0_B4["B4\nram:0x825010 … ram:0x825010\nops=4"]
F0_B5["B5\nram:0x825020 … ram:0x825020\nops=4"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B4
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 taken / in-slot 0| F0_B5
F0_B2 -->|e5 fallthrough / in-slot 0| F0_B3
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | value:v2[u_825108:2] == 0x5:2 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_825108:2] != 0x5:2 | no |
| e4 | B2 | 0 | B5 | 0 | taken | value:v2[u_825108:2] == 0x6:2 | no |
| e5 | B2 | 1 | B3 | 0 | fallthrough | value:v2[u_825108:2] != 0x6:2 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V7["V7 SSA output\nregister:0x0:4"]
F0_V10["V10 SSA output\nRAX"]
F0_V11["V11 local entry\nRCX"]
class F0_V11 entryPoint;
F0_V12["V12 constant\n0x2:8\n0x2"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x1:8\n0x1"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x5:2\n0x5"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x825010:8\n0x825010"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x6:2\n0x6"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0x825020:8\n0x825020"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0x0:8\n0x0"]
class F0_V18 constantValue;
F0_V19["V19 constant\n0x4:8\n0x4"]
class F0_V19 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_EQUAL\nB1"]
F0_O4["O4 CBRANCH\nB1"]
F0_O5["O5 INT_EQUAL\nB2"]
F0_O6["O6 CBRANCH\nB2"]
F0_O7["O7 RETURN\nB3"]
F0_O8["O8 INT_ADD\nB4"]
F0_O9["O9 LOAD\nB4"]
class F0_O9 loadStoreOperation;
F0_O10["O10 COPY\nB4"]
F0_O11["O11 RETURN\nB4"]
F0_O12["O12 INT_ADD\nB5"]
F0_O13["O13 LOAD\nB5"]
class F0_O13 loadStoreOperation;
F0_O14["O14 COPY\nB5"]
F0_O15["O15 RETURN\nB5"]
F0_V11 -->|input 0| F0_O1
F0_V12 -->|input 1| F0_O1
F0_V13 -->|input 0| F0_O2
F0_O1 -->|writes u_825100:8 / input 1| F0_O2
F0_O2 -->|writes u_825108:2 / input 0| F0_O3
F0_V14 -->|input 1| F0_O3
F0_V15 -->|input 0| F0_O4
F0_O3 -->|writes u_82510a:1 / input 1| F0_O4
F0_O2 -->|writes u_825108:2 / input 0| F0_O5
F0_V16 -->|input 1| F0_O5
F0_V17 -->|input 0| F0_O6
F0_O5 -->|writes u_82510b:1 / input 1| F0_O6
F0_V18 -->|input 0| F0_O7
F0_V11 -->|input 0| F0_O8
F0_V19 -->|input 1| F0_O8
F0_V13 -->|input 0| F0_O9
F0_O8 -->|writes u_825110:8 / input 1| F0_O9
F0_O9 -->|writes u_825118:4 / input 0| F0_O10
F0_O10 -->|writes register:0x0:4| F0_V7
F0_V18 -->|input 0| F0_O11
F0_V11 -->|input 0| F0_O12
F0_V19 -->|input 1| F0_O12
F0_V13 -->|input 0| F0_O13
F0_O12 -->|writes u_825120:8 / input 1| F0_O13
F0_O13 -->|writes u_825128:8 / input 0| F0_O14
F0_O14 -->|writes RAX| F0_V10
F0_V18 -->|input 0| F0_O15
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x825000 + 0 | INT_ADD | V11, V12 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x825000 + 1 | LOAD | V13, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x825000 + 2 | INT_EQUAL | V2, V14 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x825000 + 3 | CBRANCH | V15, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x825001 + 0 | INT_EQUAL | V2, V16 | V4 | (true && value:v2[u_825108:2] != 0x5:2) | exact under CFG |
| O6 | B2 | ram:0x825001 + 1 | CBRANCH | V17, V4 | — | (true && value:v2[u_825108:2] != 0x5:2) | exact under CFG |
| O7 | B3 | ram:0x825002 + 0 | RETURN | V18 | — | ((true && value:v2[u_825108:2] != 0x5:2) && value:v2[u_825108:2] != 0x6:2) | exact under CFG |
| O8 | B4 | ram:0x825010 + 0 | INT_ADD | V11, V19 | V5 | (true && value:v2[u_825108:2] == 0x5:2) | exact under CFG |
| O9 | B4 | ram:0x825010 + 1 | LOAD | V13, V5 | V6 | (true && value:v2[u_825108:2] == 0x5:2) | exact under CFG |
| O10 | B4 | ram:0x825010 + 2 | COPY | V6 | V7 | (true && value:v2[u_825108:2] == 0x5:2) | exact under CFG |
| O11 | B4 | ram:0x825010 + 3 | RETURN | V18 | — | (true && value:v2[u_825108:2] == 0x5:2) | exact under CFG |
| O12 | B5 | ram:0x825020 + 0 | INT_ADD | V11, V19 | V8 | ((true && value:v2[u_825108:2] != 0x5:2) && value:v2[u_825108:2] == 0x6:2) | exact under CFG |
| O13 | B5 | ram:0x825020 + 1 | LOAD | V13, V8 | V9 | ((true && value:v2[u_825108:2] != 0x5:2) && value:v2[u_825108:2] == 0x6:2) | exact under CFG |
| O14 | B5 | ram:0x825020 + 2 | COPY | V9 | V10 | ((true && value:v2[u_825108:2] != 0x5:2) && value:v2[u_825108:2] == 0x6:2) | exact under CFG |
| O15 | B5 | ram:0x825020 + 3 | RETURN | V18 | — | ((true && value:v2[u_825108:2] != 0x5:2) && value:v2[u_825108:2] == 0x6:2) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_825100:8 | O1 | — |  | yes |
| V2 | SSA output | u_825108:2 | O2 | — |  | yes |
| V3 | SSA output | u_82510a:1 | O3 | — |  | yes |
| V4 | SSA output | u_82510b:1 | O5 | — |  | yes |
| V5 | SSA output | u_825110:8 | O8 | — |  | yes |
| V6 | SSA output | u_825118:4 | O9 | — |  | yes |
| V7 | SSA output | register:0x0:4 | O10 | — |  | yes |
| V8 | SSA output | u_825120:8 | O12 | — |  | yes |
| V9 | SSA output | u_825128:8 | O13 | — |  | yes |
| V10 | SSA output | RAX | O14 | — |  | yes |
| V11 | local entry | RCX | — | — |  | yes |
| V12 | constant | 0x2:8 | — | 0x2 |  | yes |
| V13 | constant | 0x1:8 | — | 0x1 |  | yes |
| V14 | constant | 0x5:2 | — | 0x5 |  | yes |
| V15 | constant | 0x825010:8 | — | 0x825010 |  | yes |
| V16 | constant | 0x6:2 | — | 0x6 |  | yes |
| V17 | constant | 0x825020:8 | — | 0x825020 |  | yes |
| V18 | constant | 0x0:8 | — | 0x0 |  | yes |
| V19 | constant | 0x4:8 | — | 0x4 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V11 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_825100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_825108:2 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_82510a:1 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_EQUAL input[0] | V2 | u_825108:2 |
| RCX (register offset 0x8, 8 bytes) | O6 CBRANCH input[1] | V4 | u_82510b:1 |
| RCX (register offset 0x8, 8 bytes) | O8 INT_ADD input[0] | V11 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O9 LOAD input[1] | V5 | u_825110:8 |
| RCX (register offset 0x8, 8 bytes) | O10 COPY input[0] | V6 | u_825118:4 |
| RCX (register offset 0x8, 8 bytes) | O12 INT_ADD input[0] | V11 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O13 LOAD input[1] | V8 | u_825120:8 |
| RCX (register offset 0x8, 8 bytes) | O14 COPY input[0] | V9 | u_825128:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact tracked range |
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 2 | none observed | no |
| M2 | O9 | LOAD | V5 | V6 | 4 | M1 | no |
| M3 | O13 | LOAD | V8 | V9 | 8 | M2 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: s1_8_packet_overlay / V2 SSA output / u_825108:2

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["s1_8_packet_overlay / V1 SSA output<br/>u_825100:8<br/>def O1"])
F0_V2(("s1_8_packet_overlay / V2 SSA output<br/>u_825108:2<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V11(["s1_8_packet_overlay / V11 local entry<br/>RCX"])
class F0_V11 entryPoint;
F0_V12(["s1_8_packet_overlay / V12 constant<br/>0x2:8<br/>0x2"])
class F0_V12 constantValue;
F0_V13(["s1_8_packet_overlay / V13 constant<br/>0x1:8<br/>0x1"])
class F0_V13 constantValue;
F0_O1["s1_8_packet_overlay / O1 INT_ADD<br/>ram:0x825000<br/>writes u_825100:8<br/>inputs RCX, 0x2:8"]
F0_O2["s1_8_packet_overlay / O2 LOAD<br/>ram:0x825000<br/>writes u_825108:2<br/>inputs 0x1:8, u_825100:8"]
class F0_O2 loadStoreOperation;
F0_O2 -->|address / must| F0_V1
F0_O1 -->|value / def-use / must| F0_V11
F0_O1 -->|value / def-use / must| F0_V12
F0_O2 -->|value / def-use / must| F0_V13
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **7**; nodes: **7**; edges: **6**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("s1_8_packet_overlay / V2 SSA output<br/>u_825108:2<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V3(["s1_8_packet_overlay / V3 SSA output<br/>u_82510a:1<br/>def O3"])
F0_V4(["s1_8_packet_overlay / V4 SSA output<br/>u_82510b:1<br/>def O5"])
F0_O3["s1_8_packet_overlay / O3 INT_EQUAL<br/>ram:0x825000<br/>writes u_82510a:1<br/>inputs u_825108:2, 0x5:2"]
F0_O4["s1_8_packet_overlay / O4 CBRANCH<br/>ram:0x825000<br/>inputs 0x825010:8, u_82510a:1"]
F0_O5["s1_8_packet_overlay / O5 INT_EQUAL<br/>ram:0x825001<br/>writes u_82510b:1<br/>inputs u_825108:2, 0x6:2"]
F0_O6["s1_8_packet_overlay / O6 CBRANCH<br/>ram:0x825001<br/>inputs 0x825020:8, u_82510b:1"]
F0_V2 -->|value / def-use / must| F0_O3
F0_V2 -->|value / def-use / must| F0_O5
F0_V3 -->|control / must| F0_O4
F0_V4 -->|control / must| F0_O6
F0_O3 -->|value / def-use / must| F0_V3
F0_O5 -->|value / def-use / must| F0_V4
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

