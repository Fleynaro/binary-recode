# Global DFG Integration Report: RemovingOneFieldSupportRetainsOtherObservation

The original body had two independent four-byte reads at +0x20. Its replacement retains one of those machine observations and adds a read at +0x38; the old generation remains immutable.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["two_field_support_reader<br/>ram:0x928000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-07f340b90dd6272aec2cb8d974712dbcd05e6f2f684b50d88fa4682fff94774c` (epoch 1) pinned to Global DFG target revision 2. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| two_field_support_reader | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| two_field_support_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| two_field_support_reader | ram:0x928000 | 1 | 7 | 11 | 0 | 2 | yes |

## Query observations

No interprocedural query was required for this report.


## Function two_field_support_reader

Entry: ram:0x928000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct FxSupportRecord { unsigned char prefix[0x20]; unsigned int shared; unsigned char gap[0x14]; unsigned int added; };
unsigned int read_support_fields(FxSupportRecord *p) { return p->shared + p->added; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x928000 | 0 | INT_ADD | u_928200:8 | RCX, 0x20:8 |
| ram:0x928000 | 1 | LOAD | u_928208:4 | 0x1:8, u_928200:8 |
| ram:0x928000 | 2 | INT_ADD | u_928210:8 | RCX, 0x38:8 |
| ram:0x928000 | 3 | LOAD | u_928218:4 | 0x1:8, u_928210:8 |
| ram:0x928000 | 4 | INT_ADD | u_928220:4 | u_928208:4, u_928218:4 |
| ram:0x928000 | 5 | COPY | register:0x0:4 | u_928220:4 |
| ram:0x928000 | 6 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x928000 … ram:0x928000\nops=7"]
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
F0_V6["V6 SSA output\nregister:0x0:4"]
F0_V7["V7 local entry\nRCX"]
class F0_V7 entryPoint;
F0_V8["V8 constant\n0x20:8\n0x20"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x1:8\n0x1"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x38:8\n0x38"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x0:8\n0x0"]
class F0_V11 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_ADD\nB1"]
F0_O4["O4 LOAD\nB1"]
class F0_O4 loadStoreOperation;
F0_O5["O5 INT_ADD\nB1"]
F0_O6["O6 COPY\nB1"]
F0_O7["O7 RETURN\nB1"]
F0_V7 -->|input 0| F0_O1
F0_V8 -->|input 1| F0_O1
F0_V9 -->|input 0| F0_O2
F0_O1 -->|writes u_928200:8 / input 1| F0_O2
F0_V7 -->|input 0| F0_O3
F0_V10 -->|input 1| F0_O3
F0_V9 -->|input 0| F0_O4
F0_O3 -->|writes u_928210:8 / input 1| F0_O4
F0_O2 -->|writes u_928208:4 / input 0| F0_O5
F0_O4 -->|writes u_928218:4 / input 1| F0_O5
F0_O5 -->|writes u_928220:4 / input 0| F0_O6
F0_O6 -->|writes register:0x0:4| F0_V6
F0_V11 -->|input 0| F0_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x928000 + 0 | INT_ADD | V7, V8 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x928000 + 1 | LOAD | V9, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x928000 + 2 | INT_ADD | V7, V10 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x928000 + 3 | LOAD | V9, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x928000 + 4 | INT_ADD | V2, V4 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x928000 + 5 | COPY | V5 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x928000 + 6 | RETURN | V11 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_928200:8 | O1 | — |  | yes |
| V2 | SSA output | u_928208:4 | O2 | — |  | yes |
| V3 | SSA output | u_928210:8 | O3 | — |  | yes |
| V4 | SSA output | u_928218:4 | O4 | — |  | yes |
| V5 | SSA output | u_928220:4 | O5 | — |  | yes |
| V6 | SSA output | register:0x0:4 | O6 | — |  | yes |
| V7 | local entry | RCX | — | — |  | yes |
| V8 | constant | 0x20:8 | — | 0x20 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x38:8 | — | 0x38 |  | yes |
| V11 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_928200:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 LOAD input[1] | V3 | u_928210:8 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_ADD input[0] | V2 | u_928208:4 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_ADD input[1] | V4 | u_928218:4 |
| RCX (register offset 0x8, 8 bytes) | O6 COPY input[0] | V5 | u_928220:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O4 | LOAD | V3 | V4 | 4 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: two_field_support_reader / V1 SSA output / u_928200:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("two_field_support_reader / V1 SSA output<br/>u_928200:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V7(["two_field_support_reader / V7 local entry<br/>RCX"])
class F0_V7 entryPoint;
F0_V8(["two_field_support_reader / V8 constant<br/>0x20:8<br/>0x20"])
class F0_V8 constantValue;
F0_O1["two_field_support_reader / O1 INT_ADD<br/>ram:0x928000<br/>writes u_928200:8<br/>inputs RCX, 0x20:8"]
F0_O1 -->|value / def-use / must| F0_V7
F0_O1 -->|value / def-use / must| F0_V8
F0_V1 -->|value / def-use / must| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: two_field_support_reader / V7 local entry<br/>RCX<br/>guard: unknown<br/>certainty: unknown"}}
F0_V7 -.->|incomplete frontier| F0_V1_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **7**; nodes: **7**; edges: **6**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("two_field_support_reader / V1 SSA output<br/>u_928200:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["two_field_support_reader / V2 SSA output<br/>u_928208:4<br/>def O2"])
F0_V5(["two_field_support_reader / V5 SSA output<br/>u_928220:4<br/>def O5"])
F0_V6(["two_field_support_reader / V6 SSA output<br/>register:0x0:4<br/>def O6"])
F0_O2["two_field_support_reader / O2 LOAD<br/>ram:0x928000<br/>writes u_928208:4<br/>inputs 0x1:8, u_928200:8"]
class F0_O2 loadStoreOperation;
F0_O5["two_field_support_reader / O5 INT_ADD<br/>ram:0x928000<br/>writes u_928220:4<br/>inputs u_928208:4, u_928218:4"]
F0_O6["two_field_support_reader / O6 COPY<br/>ram:0x928000<br/>writes register:0x0:4<br/>inputs u_928220:4"]
F0_V1 -->|address / must| F0_O2
F0_V2 -->|value / def-use / must| F0_O5
F0_V5 -->|value / def-use / must| F0_O6
F0_O2 -->|value / def-use / must| F0_V2
F0_O5 -->|value / def-use / must| F0_V5
F0_O6 -->|value / def-use / must| F0_V6
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

