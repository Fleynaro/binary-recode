# Global DFG Integration Report: PackedBigEndianScatteredReadAndWriteRanges

A big-endian 16-bit read-modify-write selects an eight-bit logical field across two physical byte ranges. The report shows the read extraction, arithmetic update, INSERT reconstruction, STORE projection, and both raw DFG traversal directions. Traversal summaries retain explicit completeness reasons where a local memory read lacks a whole-program predecessor or a computed operation has unresolved side dependencies.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["big_endian_scattered_field_update<br/>ram:0x824000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-973f74fcab723460f6f4f3b42c1c58141f2fcd509fd5262e62813cfb87ac54fb` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| big_endian_scattered_field_update | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| big_endian_scattered_field_update | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| big_endian_scattered_field_update | ram:0x824000 | 1 | 8 | 15 | 0 | 2 | yes |

## Query observations

No interprocedural query was required for this report.


## Function big_endian_scattered_field_update

Entry: ram:0x824000; local graph revision: 1; incomplete CFG: no; data byte order: big endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct BigEndianPackedRecord {
    unsigned char low_value_nibble : 4;  // physical bits 12..15 of the 16-bit word
    unsigned char high_value_nibble : 4; // physical bits 0..3 of the 16-bit word
};
void update_packed_field(BigEndianPackedRecord *p) {
    unsigned short word = read16_be((char *)p + 0x20);
    unsigned char field = (word >> 4) & 0xff;
    field = field + 1;
    word = insert_bits(word, field, 4, 8);
    write16_be((char *)p + 0x20, word);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x824000 | 0 | INT_ADD | u_824100:8 | RCX, 0x20:8 |
| ram:0x824000 | 1 | LOAD | u_824108:2 | 0x1:8, u_824100:8 |
| ram:0x824000 | 2 | INT_RIGHT | u_824110:2 | u_824108:2, 0x4:2 |
| ram:0x824000 | 3 | INT_AND | u_824118:2 | u_824110:2, 0xff:2 |
| ram:0x824000 | 4 | INT_ADD | u_824120:2 | u_824118:2, 0x1:2 |
| ram:0x824000 | 5 | INSERT | u_824128:2 | u_824108:2, u_824120:2, 0x4:4, 0x8:4 |
| ram:0x824000 | 6 | STORE | — | 0x1:8, u_824100:8, u_824128:2 |
| ram:0x824000 | 7 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x824000 … ram:0x824000\nops=8"]
F0_ENTRY -->|entry e1| F0_B1
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V7["V7 local entry\nRCX"]
class F0_V7 entryPoint;
F0_V8["V8 constant\n0x20:8\n0x20"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x1:8\n0x1"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x4:2\n0x4"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0xff:2\n0xff"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x1:2\n0x1"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x4:4\n0x4"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x8:4\n0x8"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x0:8\n0x0"]
class F0_V15 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_RIGHT\nB1"]
F0_O4["O4 INT_AND\nB1"]
F0_O5["O5 INT_ADD\nB1"]
F0_O6["O6 INSERT\nB1"]
F0_O7["O7 STORE\nB1"]
class F0_O7 loadStoreOperation;
F0_O8["O8 RETURN\nB1"]
F0_V7 -->|input 0| F0_O1
F0_V8 -->|input 1| F0_O1
F0_V9 -->|input 0| F0_O2
F0_O1 -->|writes u_824100:8 / input 1| F0_O2
F0_O2 -->|writes u_824108:2 / input 0| F0_O3
F0_V10 -->|input 1| F0_O3
F0_O3 -->|writes u_824110:2 / input 0| F0_O4
F0_V11 -->|input 1| F0_O4
F0_O4 -->|writes u_824118:2 / input 0| F0_O5
F0_V12 -->|input 1| F0_O5
F0_O2 -->|writes u_824108:2 / input 0| F0_O6
F0_O5 -->|writes u_824120:2 / input 1| F0_O6
F0_V13 -->|input 2| F0_O6
F0_V14 -->|input 3| F0_O6
F0_V9 -->|input 0| F0_O7
F0_O1 -->|writes u_824100:8 / input 1| F0_O7
F0_O6 -->|writes u_824128:2 / input 2| F0_O7
F0_V15 -->|input 0| F0_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x824000 + 0 | INT_ADD | V7, V8 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x824000 + 1 | LOAD | V9, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x824000 + 2 | INT_RIGHT | V2, V10 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x824000 + 3 | INT_AND | V3, V11 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x824000 + 4 | INT_ADD | V4, V12 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x824000 + 5 | INSERT | V2, V5, V13, V14 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x824000 + 6 | STORE | V9, V1, V6 | — | true | exact under CFG |
| O8 | B1 | ram:0x824000 + 7 | RETURN | V15 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_824100:8 | O1 | — |  | yes |
| V2 | SSA output | u_824108:2 | O2 | — |  | yes |
| V3 | SSA output | u_824110:2 | O3 | — |  | yes |
| V4 | SSA output | u_824118:2 | O4 | — |  | yes |
| V5 | SSA output | u_824120:2 | O5 | — |  | yes |
| V6 | SSA output | u_824128:2 | O6 | — |  | yes |
| V7 | local entry | RCX | — | — |  | yes |
| V8 | constant | 0x20:8 | — | 0x20 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x4:2 | — | 0x4 |  | yes |
| V11 | constant | 0xff:2 | — | 0xff |  | yes |
| V12 | constant | 0x1:2 | — | 0x1 |  | yes |
| V13 | constant | 0x4:4 | — | 0x4 |  | yes |
| V14 | constant | 0x8:4 | — | 0x8 |  | yes |
| V15 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_824100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_RIGHT input[0] | V2 | u_824108:2 |
| RCX (register offset 0x8, 8 bytes) | O4 INT_AND input[0] | V3 | u_824110:2 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_ADD input[0] | V4 | u_824118:2 |
| RCX (register offset 0x8, 8 bytes) | O6 INSERT input[0] | V2 | u_824108:2 |
| RCX (register offset 0x8, 8 bytes) | O6 INSERT input[1] | V5 | u_824120:2 |
| RCX (register offset 0x8, 8 bytes) | O7 STORE input[1] | V1 | u_824100:8 |
| RCX (register offset 0x8, 8 bytes) | O7 STORE input[2] | V6 | u_824128:2 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 2 | none observed | no |
| M2 | O7 | STORE | V1 | V6 | 2 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: big_endian_scattered_field_update / V4 SSA output / u_824118:2

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **14**; nodes: **13**; edges: **12**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["big_endian_scattered_field_update / V1 SSA output<br/>u_824100:8<br/>def O1"])
F0_V2(["big_endian_scattered_field_update / V2 SSA output<br/>u_824108:2<br/>def O2"])
F0_V3(["big_endian_scattered_field_update / V3 SSA output<br/>u_824110:2<br/>def O3"])
F0_V4(("big_endian_scattered_field_update / V4 SSA output<br/>u_824118:2<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V7(["big_endian_scattered_field_update / V7 local entry<br/>RCX"])
class F0_V7 entryPoint;
F0_V8(["big_endian_scattered_field_update / V8 constant<br/>0x20:8<br/>0x20"])
class F0_V8 constantValue;
F0_V9(["big_endian_scattered_field_update / V9 constant<br/>0x1:8<br/>0x1"])
class F0_V9 constantValue;
F0_V10(["big_endian_scattered_field_update / V10 constant<br/>0x4:2<br/>0x4"])
class F0_V10 constantValue;
F0_V11(["big_endian_scattered_field_update / V11 constant<br/>0xff:2<br/>0xff"])
class F0_V11 constantValue;
F0_O1["big_endian_scattered_field_update / O1 INT_ADD<br/>ram:0x824000<br/>writes u_824100:8<br/>inputs RCX, 0x20:8"]
F0_O2["big_endian_scattered_field_update / O2 LOAD<br/>ram:0x824000<br/>writes u_824108:2<br/>inputs 0x1:8, u_824100:8"]
class F0_O2 loadStoreOperation;
F0_O3["big_endian_scattered_field_update / O3 INT_RIGHT<br/>ram:0x824000<br/>writes u_824110:2<br/>inputs u_824108:2, 0x4:2"]
F0_O4["big_endian_scattered_field_update / O4 INT_AND<br/>ram:0x824000<br/>writes u_824118:2<br/>inputs u_824110:2, 0xff:2"]
F0_O2 -->|address / must| F0_V1
F0_O3 -->|value / def-use / must| F0_V2
F0_O4 -->|value / def-use / must| F0_V3
F0_O1 -->|value / def-use / must| F0_V7
F0_O1 -->|value / def-use / must| F0_V8
F0_O2 -->|value / def-use / must| F0_V9
F0_O3 -->|value / def-use / must| F0_V10
F0_O4 -->|value / def-use / must| F0_V11
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
F0_V3 -->|value / def-use / must| F0_O3
F0_V4 -->|value / def-use / must| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **6**; nodes: **6**; edges: **5**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(("big_endian_scattered_field_update / V4 SSA output<br/>u_824118:2<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V5(["big_endian_scattered_field_update / V5 SSA output<br/>u_824120:2<br/>def O5"])
F0_V6(["big_endian_scattered_field_update / V6 SSA output<br/>u_824128:2<br/>def O6"])
F0_O5["big_endian_scattered_field_update / O5 INT_ADD<br/>ram:0x824000<br/>writes u_824120:2<br/>inputs u_824118:2, 0x1:2"]
F0_O6["big_endian_scattered_field_update / O6 INSERT<br/>ram:0x824000<br/>writes u_824128:2<br/>inputs u_824108:2, u_824120:2, 0x4:4, 0x8:4"]
F0_O7["big_endian_scattered_field_update / O7 STORE<br/>ram:0x824000<br/>inputs 0x1:8, u_824100:8, u_824128:2"]
class F0_O7 loadStoreOperation;
F0_V4 -->|value / def-use / must| F0_O5
F0_V5 -->|value / def-use / must| F0_O6
F0_V6 -->|value / def-use / must| F0_O7
F0_O5 -->|value / def-use / must| F0_V5
F0_O6 -->|value / def-use / must| F0_V6
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: big_endian_scattered_field_update / V5 SSA output / u_824120:2

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **17**; nodes: **16**; edges: **15**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["big_endian_scattered_field_update / V1 SSA output<br/>u_824100:8<br/>def O1"])
F0_V2(["big_endian_scattered_field_update / V2 SSA output<br/>u_824108:2<br/>def O2"])
F0_V3(["big_endian_scattered_field_update / V3 SSA output<br/>u_824110:2<br/>def O3"])
F0_V4(["big_endian_scattered_field_update / V4 SSA output<br/>u_824118:2<br/>def O4"])
F0_V5(("big_endian_scattered_field_update / V5 SSA output<br/>u_824120:2<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F0_V5 traversalOrigin;
F0_V7(["big_endian_scattered_field_update / V7 local entry<br/>RCX"])
class F0_V7 entryPoint;
F0_V8(["big_endian_scattered_field_update / V8 constant<br/>0x20:8<br/>0x20"])
class F0_V8 constantValue;
F0_V9(["big_endian_scattered_field_update / V9 constant<br/>0x1:8<br/>0x1"])
class F0_V9 constantValue;
F0_V10(["big_endian_scattered_field_update / V10 constant<br/>0x4:2<br/>0x4"])
class F0_V10 constantValue;
F0_V11(["big_endian_scattered_field_update / V11 constant<br/>0xff:2<br/>0xff"])
class F0_V11 constantValue;
F0_V12(["big_endian_scattered_field_update / V12 constant<br/>0x1:2<br/>0x1"])
class F0_V12 constantValue;
F0_O1["big_endian_scattered_field_update / O1 INT_ADD<br/>ram:0x824000<br/>writes u_824100:8<br/>inputs RCX, 0x20:8"]
F0_O2["big_endian_scattered_field_update / O2 LOAD<br/>ram:0x824000<br/>writes u_824108:2<br/>inputs 0x1:8, u_824100:8"]
class F0_O2 loadStoreOperation;
F0_O3["big_endian_scattered_field_update / O3 INT_RIGHT<br/>ram:0x824000<br/>writes u_824110:2<br/>inputs u_824108:2, 0x4:2"]
F0_O4["big_endian_scattered_field_update / O4 INT_AND<br/>ram:0x824000<br/>writes u_824118:2<br/>inputs u_824110:2, 0xff:2"]
F0_O5["big_endian_scattered_field_update / O5 INT_ADD<br/>ram:0x824000<br/>writes u_824120:2<br/>inputs u_824118:2, 0x1:2"]
F0_O2 -->|address / must| F0_V1
F0_O3 -->|value / def-use / must| F0_V2
F0_O4 -->|value / def-use / must| F0_V3
F0_O5 -->|value / def-use / must| F0_V4
F0_O1 -->|value / def-use / must| F0_V7
F0_O1 -->|value / def-use / must| F0_V8
F0_O2 -->|value / def-use / must| F0_V9
F0_O3 -->|value / def-use / must| F0_V10
F0_O4 -->|value / def-use / must| F0_V11
F0_O5 -->|value / def-use / must| F0_V12
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
F0_V3 -->|value / def-use / must| F0_O3
F0_V4 -->|value / def-use / must| F0_O4
F0_V5 -->|value / def-use / must| F0_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V5_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V5_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V5(("big_endian_scattered_field_update / V5 SSA output<br/>u_824120:2<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F0_V5 traversalOrigin;
F0_V6(["big_endian_scattered_field_update / V6 SSA output<br/>u_824128:2<br/>def O6"])
F0_O6["big_endian_scattered_field_update / O6 INSERT<br/>ram:0x824000<br/>writes u_824128:2<br/>inputs u_824108:2, u_824120:2, 0x4:4, 0x8:4"]
F0_O7["big_endian_scattered_field_update / O7 STORE<br/>ram:0x824000<br/>inputs 0x1:8, u_824100:8, u_824128:2"]
class F0_O7 loadStoreOperation;
F0_V5 -->|value / def-use / must| F0_O6
F0_V6 -->|value / def-use / must| F0_O7
F0_O6 -->|value / def-use / must| F0_V6
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V5_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V5_FORWARD_FRONTIER_0 traversalFrontier;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: big_endian_scattered_field_update / V2 / u_824108:2 / selected bits [0,16)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N0(["big_endian_scattered_field_update / V2 SSA output<br/>u_824108:2<br/>def O2<br/>selected bits [0,16&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_FRONTIER0(["External or unresolved source frontier"])
VF0_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: big_endian_scattered_field_update / V2 SSA output<br/>u_824108:2<br/>def O2<br/>selected bits: [0,16&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,16&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by big_endian_scattered_field_update / O2 LOAD<br/>ram:0x824000<br/>writes u_824108:2<br/>inputs 0x1:8, u_824100:8| VF0_B_FRONTIER0
VF0_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF0_B_STOP0
class VF0_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_B_FRONTIER0 flowFrontier;
class VF0_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **7**; transitions: **9**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N11(["big_endian_scattered_field_update / O7 STORE<br/>ram:0x824000<br/>inputs 0x1:8, u_824100:8, u_824128:2<br/>selected bits [0,4&#41;"])
VF0_F_N12(["big_endian_scattered_field_update / O7 STORE<br/>ram:0x824000<br/>inputs 0x1:8, u_824100:8, u_824128:2<br/>selected bits [12,16&#41;"])
VF0_F_N13(["big_endian_scattered_field_update / O7 STORE<br/>ram:0x824000<br/>inputs 0x1:8, u_824100:8, u_824128:2<br/>selected bits [4,12&#41;"])
VF0_F_N3(["big_endian_scattered_field_update / V2 SSA output<br/>u_824108:2<br/>def O2<br/>selected bits [0,4&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_F_N5(["big_endian_scattered_field_update / V2 SSA output<br/>u_824108:2<br/>def O2<br/>selected bits [12,16&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_F_N1(["big_endian_scattered_field_update / V2 SSA output<br/>u_824108:2<br/>def O2<br/>selected bits [4,16&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_F_N0(["big_endian_scattered_field_update / V3 SSA output<br/>u_824110:2<br/>def O3<br/>selected bits [0,12&#41;"])
VF0_F_N7(["big_endian_scattered_field_update / V3 SSA output<br/>u_824110:2<br/>def O3<br/>selected bits [0,8&#41;"])
VF0_F_N6(["big_endian_scattered_field_update / V4 SSA output<br/>u_824118:2<br/>def O4<br/>selected bits [0,8&#41;"])
VF0_F_N8(["big_endian_scattered_field_update / V5 SSA output<br/>u_824120:2<br/>def O5<br/>selected bits [0,16&#41;"])
VF0_F_N10(["big_endian_scattered_field_update / V5 SSA output<br/>u_824120:2<br/>def O5<br/>selected bits [0,8&#41;"])
VF0_F_N2(["big_endian_scattered_field_update / V6 SSA output<br/>u_824128:2<br/>def O6<br/>selected bits [0,4&#41;"])
VF0_F_N4(["big_endian_scattered_field_update / V6 SSA output<br/>u_824128:2<br/>def O6<br/>selected bits [12,16&#41;"])
VF0_F_N9(["big_endian_scattered_field_update / V6 SSA output<br/>u_824128:2<br/>def O6<br/>selected bits [4,12&#41;"])
VF0_F_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>selected bits: [0,16&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_F_N1 -->|extract/compose / source bits &#91;4,16&#41; to destination bits &#91;0,12&#41; / INT_RIGHT / role payload / INT_RIGHT selects the source bit positions / witnessed by big_endian_scattered_field_update / O3 INT_RIGHT<br/>ram:0x824000<br/>writes u_824110:2<br/>inputs u_824108:2, 0x4:2| VF0_F_N0
VF0_F_N3 -->|extract/compose / source bits &#91;0,4&#41; to destination bits &#91;0,4&#41; / INSERT / role payload / INSERT preserves base bits below the replaced interval / witnessed by big_endian_scattered_field_update / O6 INSERT<br/>ram:0x824000<br/>writes u_824128:2<br/>inputs u_824108:2, u_824120:2, 0x4:4, 0x8:4| VF0_F_N2
VF0_F_N5 -->|extract/compose / source bits &#91;12,16&#41; to destination bits &#91;12,16&#41; / INSERT / role payload / INSERT preserves base bits above the replaced interval / witnessed by big_endian_scattered_field_update / O6 INSERT<br/>ram:0x824000<br/>writes u_824128:2<br/>inputs u_824108:2, u_824120:2, 0x4:4, 0x8:4| VF0_F_N4
VF0_F_N7 -->|exact identity / source bits &#91;0,8&#41; to destination bits &#91;0,8&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by big_endian_scattered_field_update / O4 INT_AND<br/>ram:0x824000<br/>writes u_824118:2<br/>inputs u_824110:2, 0xff:2| VF0_F_N6
VF0_F_N6 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,8&#41; to destination bits &#91;0,16&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by big_endian_scattered_field_update / O5 INT_ADD<br/>ram:0x824000<br/>writes u_824120:2<br/>inputs u_824118:2, 0x1:2| VF0_F_N8
VF0_F_N10 -->|extract/compose / source bits &#91;0,8&#41; to destination bits &#91;4,12&#41; / INSERT / role payload / INSERT composes the selected source bits into the destination interval / witnessed by big_endian_scattered_field_update / O6 INSERT<br/>ram:0x824000<br/>writes u_824128:2<br/>inputs u_824108:2, u_824120:2, 0x4:4, 0x8:4| VF0_F_N9
VF0_F_N2 -->|exact identity / source bits &#91;0,4&#41; to destination bits &#91;0,4&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by big_endian_scattered_field_update / O7 STORE<br/>ram:0x824000<br/>inputs 0x1:8, u_824100:8, u_824128:2| VF0_F_N11
VF0_F_N4 -->|exact identity / source bits &#91;12,16&#41; to destination bits &#91;12,16&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by big_endian_scattered_field_update / O7 STORE<br/>ram:0x824000<br/>inputs 0x1:8, u_824100:8, u_824128:2| VF0_F_N12
VF0_F_N9 -->|exact identity / source bits &#91;4,12&#41; to destination bits &#91;4,12&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by big_endian_scattered_field_update / O7 STORE<br/>ram:0x824000<br/>inputs 0x1:8, u_824100:8, u_824128:2| VF0_F_N13
class VF0_F_N1 valueFlowOrigin;
class VF0_F_N11 loadStoreOperation;
class VF0_F_N12 loadStoreOperation;
class VF0_F_N13 loadStoreOperation;
class VF0_F_N3 valueFlowOrigin;
class VF0_F_N5 valueFlowOrigin;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_F_STOP0 flowFrontier;
```

#### Value-flow selection 2: big_endian_scattered_field_update / V4 / u_824118:2 / selected bits [0,8)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **3**; transitions: **3**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N1(["big_endian_scattered_field_update / V2 SSA output<br/>u_824108:2<br/>def O2<br/>selected bits [4,12&#41;"])
VF1_B_N0(["big_endian_scattered_field_update / V3 SSA output<br/>u_824110:2<br/>def O3<br/>selected bits [0,8&#41;"])
VF1_B_N2(["big_endian_scattered_field_update / V4 SSA output<br/>u_824118:2<br/>def O4<br/>selected bits [0,8&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_B_FRONTIER2(["External or unresolved source frontier"])
VF1_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: big_endian_scattered_field_update / V4 SSA output<br/>u_824118:2<br/>def O4<br/>selected bits: [0,8&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF1_B_N0 -->|extract/compose / source bits &#91;4,12&#41; to destination bits &#91;0,8&#41; / INT_RIGHT / role payload / INT_RIGHT selects the source bit positions / witnessed by big_endian_scattered_field_update / O3 INT_RIGHT<br/>ram:0x824000<br/>writes u_824110:2<br/>inputs u_824108:2, 0x4:2| VF1_B_N1
VF1_B_N2 -->|exact identity / source bits &#91;0,8&#41; to destination bits &#91;0,8&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by big_endian_scattered_field_update / O4 INT_AND<br/>ram:0x824000<br/>writes u_824118:2<br/>inputs u_824110:2, 0xff:2| VF1_B_N0
VF1_B_N1 -.->|unresolved dependency / source bits none to destination bits &#91;4,12&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by big_endian_scattered_field_update / O2 LOAD<br/>ram:0x824000<br/>writes u_824108:2<br/>inputs 0x1:8, u_824100:8| VF1_B_FRONTIER2
VF1_B_N2 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF1_B_STOP0
class VF1_B_N2 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_B_FRONTIER2 flowFrontier;
class VF1_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **3**; transitions: **3**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N4(["big_endian_scattered_field_update / O7 STORE<br/>ram:0x824000<br/>inputs 0x1:8, u_824100:8, u_824128:2<br/>selected bits [4,12&#41;"])
VF1_F_N1(["big_endian_scattered_field_update / V4 SSA output<br/>u_824118:2<br/>def O4<br/>selected bits [0,8&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_F_N0(["big_endian_scattered_field_update / V5 SSA output<br/>u_824120:2<br/>def O5<br/>selected bits [0,16&#41;"])
VF1_F_N3(["big_endian_scattered_field_update / V5 SSA output<br/>u_824120:2<br/>def O5<br/>selected bits [0,8&#41;"])
VF1_F_N2(["big_endian_scattered_field_update / V6 SSA output<br/>u_824128:2<br/>def O6<br/>selected bits [4,12&#41;"])
VF1_F_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>selected bits: [0,8&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF1_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,8&#41; to destination bits &#91;0,16&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by big_endian_scattered_field_update / O5 INT_ADD<br/>ram:0x824000<br/>writes u_824120:2<br/>inputs u_824118:2, 0x1:2| VF1_F_N0
VF1_F_N3 -->|extract/compose / source bits &#91;0,8&#41; to destination bits &#91;4,12&#41; / INSERT / role payload / INSERT composes the selected source bits into the destination interval / witnessed by big_endian_scattered_field_update / O6 INSERT<br/>ram:0x824000<br/>writes u_824128:2<br/>inputs u_824108:2, u_824120:2, 0x4:4, 0x8:4| VF1_F_N2
VF1_F_N2 -->|exact identity / source bits &#91;4,12&#41; to destination bits &#91;4,12&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by big_endian_scattered_field_update / O7 STORE<br/>ram:0x824000<br/>inputs 0x1:8, u_824100:8, u_824128:2| VF1_F_N4
class VF1_F_N1 valueFlowOrigin;
class VF1_F_N4 loadStoreOperation;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_F_STOP0 flowFrontier;
```

#### Value-flow selection 3: big_endian_scattered_field_update / V5 / u_824120:2 / selected bits [0,8)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **5**; transitions: **5**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_B_N4(["big_endian_scattered_field_update / V12 constant<br/>0x1:2<br/>0x1<br/>selected bits [0,8&#41;"])
VF2_B_N1(["big_endian_scattered_field_update / V2 SSA output<br/>u_824108:2<br/>def O2<br/>selected bits [4,12&#41;"])
VF2_B_N0(["big_endian_scattered_field_update / V3 SSA output<br/>u_824110:2<br/>def O3<br/>selected bits [0,8&#41;"])
VF2_B_N2(["big_endian_scattered_field_update / V4 SSA output<br/>u_824118:2<br/>def O4<br/>selected bits [0,8&#41;"])
VF2_B_N3(["big_endian_scattered_field_update / V5 SSA output<br/>u_824120:2<br/>def O5<br/>selected bits [0,8&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_B_FRONTIER4(["External or unresolved source frontier"])
VF2_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: big_endian_scattered_field_update / V5 SSA output<br/>u_824120:2<br/>def O5<br/>selected bits: [0,8&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF2_B_N0 -->|extract/compose / source bits &#91;4,12&#41; to destination bits &#91;0,8&#41; / INT_RIGHT / role payload / INT_RIGHT selects the source bit positions / witnessed by big_endian_scattered_field_update / O3 INT_RIGHT<br/>ram:0x824000<br/>writes u_824110:2<br/>inputs u_824108:2, 0x4:2| VF2_B_N1
VF2_B_N2 -->|exact identity / source bits &#91;0,8&#41; to destination bits &#91;0,8&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by big_endian_scattered_field_update / O4 INT_AND<br/>ram:0x824000<br/>writes u_824118:2<br/>inputs u_824110:2, 0xff:2| VF2_B_N0
VF2_B_N3 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,8&#41; to destination bits &#91;0,8&#41; / INT_ADD / role payload / INT_ADD output may depend on all lower input bits / conservative support / witnessed by big_endian_scattered_field_update / O5 INT_ADD<br/>ram:0x824000<br/>writes u_824120:2<br/>inputs u_824118:2, 0x1:2| VF2_B_N2
VF2_B_N3 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,8&#41; to destination bits &#91;0,8&#41; / INT_ADD / role payload / INT_ADD output may depend on all lower input bits / conservative support / witnessed by big_endian_scattered_field_update / O5 INT_ADD<br/>ram:0x824000<br/>writes u_824120:2<br/>inputs u_824118:2, 0x1:2| VF2_B_N4
VF2_B_N1 -.->|unresolved dependency / source bits none to destination bits &#91;4,12&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by big_endian_scattered_field_update / O2 LOAD<br/>ram:0x824000<br/>writes u_824108:2<br/>inputs 0x1:8, u_824100:8| VF2_B_FRONTIER4
VF2_B_N3 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF2_B_STOP0
class VF2_B_N3 valueFlowOrigin;
class VF2_B_N4 constantValue;
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF2_B_FRONTIER4 flowFrontier;
class VF2_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **2**; transitions: **2**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_F_N2(["big_endian_scattered_field_update / O7 STORE<br/>ram:0x824000<br/>inputs 0x1:8, u_824100:8, u_824128:2<br/>selected bits [4,12&#41;"])
VF2_F_N1(["big_endian_scattered_field_update / V5 SSA output<br/>u_824120:2<br/>def O5<br/>selected bits [0,8&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_F_N0(["big_endian_scattered_field_update / V6 SSA output<br/>u_824128:2<br/>def O6<br/>selected bits [4,12&#41;"])
VF2_F_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>selected bits: [0,8&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF2_F_N1 -->|extract/compose / source bits &#91;0,8&#41; to destination bits &#91;4,12&#41; / INSERT / role payload / INSERT composes the selected source bits into the destination interval / witnessed by big_endian_scattered_field_update / O6 INSERT<br/>ram:0x824000<br/>writes u_824128:2<br/>inputs u_824108:2, u_824120:2, 0x4:4, 0x8:4| VF2_F_N0
VF2_F_N0 -->|exact identity / source bits &#91;4,12&#41; to destination bits &#91;4,12&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by big_endian_scattered_field_update / O7 STORE<br/>ram:0x824000<br/>inputs 0x1:8, u_824100:8, u_824128:2| VF2_F_N2
class VF2_F_N1 valueFlowOrigin;
class VF2_F_N2 loadStoreOperation;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF2_F_STOP0 flowFrontier;
```
