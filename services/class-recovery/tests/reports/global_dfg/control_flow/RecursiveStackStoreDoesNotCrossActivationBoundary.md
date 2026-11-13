# Global DFG Integration Report: RecursiveStackStoreDoesNotCrossActivationBoundary

A recursive function stores its depth in an RSP-relative local, recurses with a decremented depth, and has a distinct base-case STORE. Class Recovery exports an exact root-frame coordinate with its owning function attached; Global DFG must translate the physical address into the child frame and retain Unknown for any recursive memory history that is not proven.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["recursive_stack_memory_activation<br/>ram:0xa21800"])
CALL_F0 -->|O8 at ram:0xa21807 / direct| CALL_F0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use an immutable analysis-owned view (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| recursive_stack_memory_activation | class-recovery-s1-15-stack-frame-effects-v1 | yes | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| recursive_stack_memory_activation | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| recursive_stack_memory_activation | ram:0xa21800 | 4 | 14 | 18 | 1 | 3 | yes |

## Query observations

- Root pre-call stack query: 1 alternatives, root-store certainty `must`, unresolved remainder no; post-call stack query: 2 alternatives, incomplete reason `unknown_call_or_memory_history`; no recursive base-case constant was promoted to MUST.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| recursive_stack_memory_activation@ram:10622976/g:1/call:10622983:0 | recursive_stack_memory_activation | `RDX` | No direct callee LOAD supplied | recursive_stack_memory_activation SSA output V6 (`RDX`): local SSA value when `(true && register:16:8 != const:0:8)` | No exact caller STORE in query provenance | complete |

## Function recursive_stack_memory_activation

Entry: ram:0xa21800; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Frame { unsigned long long slot; };
unsigned long long recursive_frame(unsigned long long depth) {
    Frame local; local.slot = depth;
    if (depth == 0) { local.slot = 0x22; return 0; }
    recursive_frame(depth - 1);
    (void)local.slot;
    return 0;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21800 | 0 | INT_SUB | RSP | RSP, 0x40:8 |
| ram:0xa21801 | 0 | INT_ADD | u_a21900:8 | RSP, 0x20:8 |
| ram:0xa21802 | 0 | STORE | — | 0x1:8, u_a21900:8, RDX |
| ram:0xa21803 | 0 | INT_EQUAL | u_a21908:1 | RDX, 0x0:8 |
| ram:0xa21804 | 0 | CBRANCH | — | 0xa21820:8, u_a21908:1 |
| ram:0xa21805 | 0 | INT_SUB | u_a21910:8 | RDX, 0x1:8 |
| ram:0xa21806 | 0 | COPY | RDX | u_a21910:8 |
| ram:0xa21807 | 0 | CALL | — | 0xa21800:8, RDX |
| ram:0xa21808 | 0 | LOAD | u_a21918:8 | 0x1:8, u_a21900:8 |
| ram:0xa21809 | 0 | INT_ADD | RSP | RSP, 0x40:8 |
| ram:0xa2180a | 0 | RETURN | — | 0x0:8 |
| ram:0xa21820 | 0 | STORE | — | 0x1:8, u_a21900:8, 0x22:8 |
| ram:0xa21821 | 0 | INT_ADD | RSP | RSP, 0x40:8 |
| ram:0xa21822 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa21800 … ram:0xa21804\nops=5"]
F0_B2["B2\nram:0xa21805 … ram:0xa21807\nops=3"]
F0_B3["B3\nram:0xa21808 … ram:0xa2180a\nops=3"]
F0_B4["B4\nram:0xa21820 … ram:0xa21822\nops=3"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B4
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 unconditional / in-slot 0| F0_B3
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | RDX == 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | RDX != 0x0:8 | no |
| e4 | B2 | 0 | B3 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nRSP"]
F0_V7["V7 SSA output\nu_a21918:8"]
F0_V8["V8 SSA output\nRSP"]
F0_V9["V9 SSA output\nRSP"]
F0_V10["V10 local entry\nRSP"]
class F0_V10 entryPoint;
F0_V11["V11 constant\n0x40:8\n0x40"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x20:8\n0x20"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x1:8\n0x1"]
class F0_V13 constantValue;
F0_V14["V14 local entry\nRDX"]
class F0_V14 entryPoint;
F0_V15["V15 constant\n0x0:8\n0x0"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0xa21820:8\n0xa21820"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0xa21800:8\n0xa21800"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0x22:8\n0x22"]
class F0_V18 constantValue;
F0_O1["O1 INT_SUB\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 STORE\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 INT_EQUAL\nB1"]
F0_O5["O5 CBRANCH\nB1"]
F0_O6["O6 INT_SUB\nB2"]
F0_O7["O7 COPY\nB2"]
F0_O8["O8 CALL\nB2"]
F0_O9["O9 LOAD\nB3"]
class F0_O9 loadStoreOperation;
F0_O10["O10 INT_ADD\nB3"]
F0_O11["O11 RETURN\nB3"]
F0_O12["O12 STORE\nB4"]
class F0_O12 loadStoreOperation;
F0_O13["O13 INT_ADD\nB4"]
F0_O14["O14 RETURN\nB4"]
F0_V10 -->|input 0| F0_O1
F0_V11 -->|input 1| F0_O1
F0_O1 -->|writes RSP / input 0| F0_O2
F0_V12 -->|input 1| F0_O2
F0_V13 -->|input 0| F0_O3
F0_O2 -->|writes u_a21900:8 / input 1| F0_O3
F0_V14 -->|input 2| F0_O3
F0_V14 -->|input 0| F0_O4
F0_V15 -->|input 1| F0_O4
F0_V16 -->|input 0| F0_O5
F0_O4 -->|writes u_a21908:1 / input 1| F0_O5
F0_V14 -->|input 0| F0_O6
F0_V13 -->|input 1| F0_O6
F0_O6 -->|writes u_a21910:8 / input 0| F0_O7
F0_V17 -->|input 0| F0_O8
F0_O7 -->|writes RDX / input 1| F0_O8
F0_V13 -->|input 0| F0_O9
F0_O2 -->|writes u_a21900:8 / input 1| F0_O9
F0_O9 -->|writes u_a21918:8| F0_V7
F0_V1 -->|input 0| F0_O10
F0_V11 -->|input 1| F0_O10
F0_O10 -->|writes RSP| F0_V8
F0_V15 -->|input 0| F0_O11
F0_V13 -->|input 0| F0_O12
F0_O2 -->|writes u_a21900:8 / input 1| F0_O12
F0_V18 -->|input 2| F0_O12
F0_O1 -->|writes RSP / input 0| F0_O13
F0_V11 -->|input 1| F0_O13
F0_O13 -->|writes RSP| F0_V9
F0_V15 -->|input 0| F0_O14
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa21800 + 0 | INT_SUB | V10, V11 | V2 | true | exact under CFG |
| O2 | B1 | ram:0xa21801 + 0 | INT_ADD | V2, V12 | V3 | true | exact under CFG |
| O3 | B1 | ram:0xa21802 + 0 | STORE | V13, V3, V14 | — | true | exact under CFG |
| O4 | B1 | ram:0xa21803 + 0 | INT_EQUAL | V14, V15 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xa21804 + 0 | CBRANCH | V16, V4 | — | true | exact under CFG |
| O6 | B2 | ram:0xa21805 + 0 | INT_SUB | V14, V13 | V5 | (true && RDX != 0x0:8) | exact under CFG |
| O7 | B2 | ram:0xa21806 + 0 | COPY | V5 | V6 | (true && RDX != 0x0:8) | exact under CFG |
| O8 | B2 | ram:0xa21807 + 0 | CALL | V17, V6 | — | (true && RDX != 0x0:8) | exact under CFG |
| O9 | B3 | ram:0xa21808 + 0 | LOAD | V13, V3 | V7 | (true && RDX != 0x0:8) | exact under CFG |
| O10 | B3 | ram:0xa21809 + 0 | INT_ADD | V1, V11 | V8 | (true && RDX != 0x0:8) | exact under CFG |
| O11 | B3 | ram:0xa2180a + 0 | RETURN | V15 | — | (true && RDX != 0x0:8) | exact under CFG |
| O12 | B4 | ram:0xa21820 + 0 | STORE | V13, V3, V18 | — | (true && RDX == 0x0:8) | exact under CFG |
| O13 | B4 | ram:0xa21821 + 0 | INT_ADD | V2, V11 | V9 | (true && RDX == 0x0:8) | exact under CFG |
| O14 | B4 | ram:0xa21822 + 0 | RETURN | V15 | — | (true && RDX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSP | O8 | — |  | yes |
| V2 | SSA output | RSP | O1 | — |  | yes |
| V3 | SSA output | u_a21900:8 | O2 | — |  | yes |
| V4 | SSA output | u_a21908:1 | O4 | — |  | yes |
| V5 | SSA output | u_a21910:8 | O6 | — |  | yes |
| V6 | SSA output | RDX | O7 | — |  | yes |
| V7 | SSA output | u_a21918:8 | O9 | — |  | yes |
| V8 | SSA output | RSP | O10 | — |  | yes |
| V9 | SSA output | RSP | O13 | — |  | yes |
| V10 | local entry | RSP | — | — |  | yes |
| V11 | constant | 0x40:8 | — | 0x40 |  | yes |
| V12 | constant | 0x20:8 | — | 0x20 |  | yes |
| V13 | constant | 0x1:8 | — | 0x1 |  | yes |
| V14 | local entry | RDX | — | — |  | yes |
| V15 | constant | 0x0:8 | — | 0x0 |  | yes |
| V16 | constant | 0xa21820:8 | — | 0xa21820 |  | yes |
| V17 | constant | 0xa21800:8 | — | 0xa21800 |  | yes |
| V18 | constant | 0x22:8 | — | 0x22 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_SUB input[0] | V10 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V2 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 STORE input[1] | V3 | u_a21900:8 |
| RDX (register offset 0x10, 8 bytes) | O3 STORE input[2] | V14 | RDX (register offset 0x10, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O4 INT_EQUAL input[0] | V14 | RDX (register offset 0x10, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O5 CBRANCH input[1] | V4 | u_a21908:1 |
| RDX (register offset 0x10, 8 bytes) | O6 INT_SUB input[0] | V14 | RDX (register offset 0x10, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O7 COPY input[0] | V5 | u_a21910:8 |
| RDX (register offset 0x10, 8 bytes) | O8 CALL input[1] | V6 | RDX (register offset 0x10, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O9 LOAD input[1] | V3 | u_a21900:8 |
| RSP (register offset 0x20, 8 bytes) | O12 STORE input[1] | V3 | u_a21900:8 |
| RSP (register offset 0x20, 8 bytes) | O13 INT_ADD input[0] | V2 | RSP (register offset 0x20, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| recursive_stack_memory_activation@ram:10622976/g:1/call:10622983:0 | 0 | O8 | V17 | 0xa21800 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V3 | V14 | 8 | none observed | no |
| M2 | O9 | LOAD | V3 | V7 | 8 | M1 | yes |
| M3 | O12 | STORE | V3 | V18 | 8 | M2 | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: recursive_stack_memory_activation / V18 constant / 0x22:8

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **1**; nodes: **1**; edges: **0**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V18(("recursive_stack_memory_activation / V18 constant<br/>0x22:8<br/>0x22<br/>[TRAVERSAL ORIGIN]"))
class F0_V18 constantValueOrigin;
classDef constantValueOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **partial**; reason: `unknown_store_aliases`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V7(["recursive_stack_memory_activation / V7 SSA output<br/>u_a21918:8<br/>def O9"])
F0_V18(("recursive_stack_memory_activation / V18 constant<br/>0x22:8<br/>0x22<br/>[TRAVERSAL ORIGIN]"))
class F0_V18 constantValueOrigin;
F0_O9["recursive_stack_memory_activation / O9 LOAD<br/>ram:0xa21808<br/>writes u_a21918:8<br/>inputs 0x1:8, u_a21900:8"]
class F0_O9 loadStoreOperation;
F0_O12["recursive_stack_memory_activation / O12 STORE<br/>ram:0xa21820<br/>inputs 0x1:8, u_a21900:8, 0x22:8"]
class F0_O12 loadStoreOperation;
F0_V18 -->|value / def-use / must| F0_O12
F0_O9 -->|value / def-use / must| F0_V7
F0_O12 -.->|memory contents / may| F0_O9
classDef constantValueOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
F0_V18_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_store_aliases<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V18_FORWARD_FRONTIER_0 traversalFrontier;
```

