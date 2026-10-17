# Global DFG Integration Report: LifetimeHistoryUsesCfgNotAddressOrder

The merge block has a lower address than the conditional call block. Lifetime views must therefore follow actual CFG predecessor histories rather than assigning epochs by the graph's address-ordered operation list.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["cfg_lifetime_history_join<br/>ram:0xd52000"])
CALL_OUTSIDE_F0_C0["Direct target outside this report<br/>0xf12000"]
CALL_F0 -->|O9 at ram:0xd52020 / direct| CALL_OUTSIDE_F0_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_OUTSIDE_F0_C0 externalTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-1e2dabbec72ead1457f42184c09870c8e01e03d95148f8b9a2c0851b35c972be` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| cfg_lifetime_history_join | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| cfg_lifetime_history_join | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| cfg_lifetime_history_join | ram:0xd52000 | 4 | 10 | 16 | 1 | 2 | yes |

## Query observations

- The raw graph address order places the merge read before the call block; the semantic model must still join the effect from the call predecessor and keep the post-merge field view separate.

## Function cfg_lifetime_history_join

Entry: ram:0xd52000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct ReusedAddress { unsigned int value; };
void conditional_lifetime_path(ReusedAddress *p, bool release) {
    unsigned int before = p->value;
    if (release) external_deallocate(p);
    unsigned int after = p->value; // One incoming path crossed an opaque call.
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd52000 | 0 | INT_ADD | u_d52100:8 | RCX, 0x20:8 |
| ram:0xd52000 | 1 | LOAD | u_d52108:4 | 0x1:8, u_d52100:8 |
| ram:0xd52000 | 2 | INT_NOTEQUAL | u_d5210c:1 | 0x1:1, 0x0:1 |
| ram:0xd52000 | 3 | CBRANCH | — | 0xd52020:8, u_d5210c:1 |
| ram:0xd52001 | 0 | BRANCH | — | 0xd52010:8 |
| ram:0xd52010 | 0 | INT_ADD | u_d52110:8 | RCX, 0x20:8 |
| ram:0xd52010 | 1 | LOAD | u_d52118:4 | 0x1:8, u_d52110:8 |
| ram:0xd52010 | 2 | RETURN | — | 0x0:8 |
| ram:0xd52020 | 0 | CALL | — | 0xf12000:8, RCX |
| ram:0xd52020 | 1 | BRANCH | — | 0xd52010:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd52000 … ram:0xd52000\nops=4"]
F0_B2["B2\nram:0xd52001 … ram:0xd52001\nops=1"]
F0_B3["B3\nram:0xd52010 … ram:0xd52010\nops=3"]
F0_B4["B4\nram:0xd52020 … ram:0xd52020\nops=2"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B4
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 unconditional / in-slot 0| F0_B3
F0_B4 -->|e5 unconditional / in-slot 1| F0_B3
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | 0x1:1 != 0x0:1 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | 0x1:1 == 0x0:1 | no |
| e4 | B2 | 0 | B3 | 0 | unconditional | true | no |
| e5 | B4 | 0 | B3 | 1 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nRCX"]
F0_V3["V3 SSA output\nu_d52108:4"]
F0_V6["V6 SSA output\nu_d52118:4"]
F0_V7["V7 local entry\nRCX"]
class F0_V7 entryPoint;
F0_V8["V8 constant\n0x20:8\n0x20"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x1:8\n0x1"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x1:1\n0x1"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x0:1\n0x0"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0xd52020:8\n0xd52020"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0xd52010:8\n0xd52010"]
class F0_V13 constantValue;
F0_V14["V14 PHI\nRCX"]
F0_V15["V15 constant\n0x0:8\n0x0"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0xf12000:8\n0xf12000"]
class F0_V16 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_NOTEQUAL\nB1"]
F0_O4["O4 CBRANCH\nB1"]
F0_O5["O5 BRANCH\nB2"]
F0_O6["O6 INT_ADD\nB3"]
F0_O7["O7 LOAD\nB3"]
class F0_O7 loadStoreOperation;
F0_O8["O8 RETURN\nB3"]
F0_O9["O9 CALL\nB4"]
F0_O10["O10 BRANCH\nB4"]
F0_V7 -->|input 0| F0_O1
F0_V8 -->|input 1| F0_O1
F0_V9 -->|input 0| F0_O2
F0_O1 -->|writes u_d52100:8 / input 1| F0_O2
F0_O2 -->|writes u_d52108:4| F0_V3
F0_V10 -->|input 0| F0_O3
F0_V11 -->|input 1| F0_O3
F0_V12 -->|input 0| F0_O4
F0_O3 -->|writes u_d5210c:1 / input 1| F0_O4
F0_V13 -->|input 0| F0_O5
F0_V14 -->|input 0| F0_O6
F0_V8 -->|input 1| F0_O6
F0_V9 -->|input 0| F0_O7
F0_O6 -->|writes u_d52110:8 / input 1| F0_O7
F0_O7 -->|writes u_d52118:4| F0_V6
F0_V15 -->|input 0| F0_O8
F0_V16 -->|input 0| F0_O9
F0_V7 -->|input 1| F0_O9
F0_V13 -->|input 0| F0_O10
F0_V7 -->|phi e4 slot 0| F0_V14
F0_V1 -->|phi e5 slot 1| F0_V14
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd52000 + 0 | INT_ADD | V7, V8 | V2 | true | exact under CFG |
| O2 | B1 | ram:0xd52000 + 1 | LOAD | V9, V2 | V3 | true | exact under CFG |
| O3 | B1 | ram:0xd52000 + 2 | INT_NOTEQUAL | V10, V11 | V4 | true | exact under CFG |
| O4 | B1 | ram:0xd52000 + 3 | CBRANCH | V12, V4 | — | true | exact under CFG |
| O5 | B2 | ram:0xd52001 + 0 | BRANCH | V13 | — | (true && 0x1:1 == 0x0:1) | exact under CFG |
| O6 | B3 | ram:0xd52010 + 0 | INT_ADD | V14, V8 | V5 | ((true && 0x1:1 != 0x0:1) \|\| (true && 0x1:1 == 0x0:1)) | exact under CFG |
| O7 | B3 | ram:0xd52010 + 1 | LOAD | V9, V5 | V6 | ((true && 0x1:1 != 0x0:1) \|\| (true && 0x1:1 == 0x0:1)) | exact under CFG |
| O8 | B3 | ram:0xd52010 + 2 | RETURN | V15 | — | ((true && 0x1:1 != 0x0:1) \|\| (true && 0x1:1 == 0x0:1)) | exact under CFG |
| O9 | B4 | ram:0xd52020 + 0 | CALL | V16, V7 | — | (true && 0x1:1 != 0x0:1) | exact under CFG |
| O10 | B4 | ram:0xd52020 + 1 | BRANCH | V13 | — | (true && 0x1:1 != 0x0:1) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RCX | O9 | — |  | yes |
| V2 | SSA output | u_d52100:8 | O1 | — |  | yes |
| V3 | SSA output | u_d52108:4 | O2 | — |  | yes |
| V4 | SSA output | u_d5210c:1 | O3 | — |  | yes |
| V5 | SSA output | u_d52110:8 | O6 | — |  | yes |
| V6 | SSA output | u_d52118:4 | O7 | — |  | yes |
| V7 | local entry | RCX | — | — |  | yes |
| V8 | constant | 0x20:8 | — | 0x20 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x1:1 | — | 0x1 |  | yes |
| V11 | constant | 0x0:1 | — | 0x0 |  | yes |
| V12 | constant | 0xd52020:8 | — | 0xd52020 |  | yes |
| V13 | constant | 0xd52010:8 | — | 0xd52010 |  | yes |
| V14 | PHI | RCX | — | — | V7 via e4[slot 0], V1 via e5[slot 1] | yes |
| V15 | constant | 0x0:8 | — | 0x0 |  | yes |
| V16 | constant | 0xf12000:8 | — | 0xf12000 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V2 | u_d52100:8 |
| RCX (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V14 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O7 LOAD input[1] | V5 | u_d52110:8 |
| RCX (register offset 0x8, 8 bytes) | O9 CALL input[1] | V7 | RCX (register offset 0x8, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| cfg_lifetime_history_join@ram:13967360/g:1/call:13967392:0 | 0 | O9 | V16 | 0xf12000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V2 | V3 | 4 | none observed | no |
| M2 | O7 | LOAD | V5 | V6 | 4 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: cfg_lifetime_history_join / V3 SSA output / u_d52108:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["cfg_lifetime_history_join / V2 SSA output<br/>u_d52100:8<br/>def O1"])
F0_V3(("cfg_lifetime_history_join / V3 SSA output<br/>u_d52108:4<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V7(["cfg_lifetime_history_join / V7 local entry<br/>RCX"])
class F0_V7 entryPoint;
F0_V8(["cfg_lifetime_history_join / V8 constant<br/>0x20:8<br/>0x20"])
class F0_V8 constantValue;
F0_V9(["cfg_lifetime_history_join / V9 constant<br/>0x1:8<br/>0x1"])
class F0_V9 constantValue;
F0_O1["cfg_lifetime_history_join / O1 INT_ADD<br/>ram:0xd52000<br/>writes u_d52100:8<br/>inputs RCX, 0x20:8"]
F0_O2["cfg_lifetime_history_join / O2 LOAD<br/>ram:0xd52000<br/>writes u_d52108:4<br/>inputs 0x1:8, u_d52100:8"]
class F0_O2 loadStoreOperation;
F0_O2 -->|address / must| F0_V2
F0_O1 -->|value / def-use / must| F0_V7
F0_O1 -->|value / def-use / must| F0_V8
F0_O2 -->|value / def-use / must| F0_V9
F0_V2 -->|value / def-use / must| F0_O1
F0_V3 -->|value / def-use / must| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: cfg_lifetime_history_join / V9 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F0_V9 -.->|incomplete frontier| F0_V3_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **1**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("cfg_lifetime_history_join / V3 SSA output<br/>u_d52108:4<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: cfg_lifetime_history_join / V3 SSA output<br/>u_d52108:4<br/>def O2<br/>guard: unknown<br/>certainty: unknown"}}
F0_V3 -.->|incomplete frontier| F0_V3_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: cfg_lifetime_history_join / V6 SSA output / u_d52118:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **12**; nodes: **11**; edges: **11**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["cfg_lifetime_history_join / V1 call effect<br/>RCX<br/>def O9"])
F0_V5(["cfg_lifetime_history_join / V5 SSA output<br/>u_d52110:8<br/>def O6"])
F0_V6(("cfg_lifetime_history_join / V6 SSA output<br/>u_d52118:4<br/>def O7<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
F0_V7(["cfg_lifetime_history_join / V7 local entry<br/>RCX"])
class F0_V7 entryPoint;
F0_V8(["cfg_lifetime_history_join / V8 constant<br/>0x20:8<br/>0x20"])
class F0_V8 constantValue;
F0_V9(["cfg_lifetime_history_join / V9 constant<br/>0x1:8<br/>0x1"])
class F0_V9 constantValue;
F0_V14(["cfg_lifetime_history_join / V14 PHI<br/>RCX<br/>2 incoming alternatives"])
F0_V16(["cfg_lifetime_history_join / V16 constant<br/>0xf12000:8<br/>0xf12000"])
class F0_V16 constantValue;
F0_O6["cfg_lifetime_history_join / O6 INT_ADD<br/>ram:0xd52010<br/>writes u_d52110:8<br/>inputs RCX, 0x20:8"]
F0_O7["cfg_lifetime_history_join / O7 LOAD<br/>ram:0xd52010<br/>writes u_d52118:4<br/>inputs 0x1:8, u_d52110:8"]
class F0_O7 loadStoreOperation;
F0_O9["cfg_lifetime_history_join / O9 CALL<br/>ram:0xd52020<br/>inputs 0xf12000:8, RCX"]
F0_V14 -.->|PHI alternative / may| F0_V1
F0_O7 -->|address / must| F0_V5
F0_V14 -.->|PHI alternative / may| F0_V7
F0_O9 -->|value / def-use / must| F0_V7
F0_O6 -->|value / def-use / must| F0_V8
F0_O7 -->|value / def-use / must| F0_V9
F0_O6 -->|value / def-use / must| F0_V14
F0_O9 -->|value / def-use / must| F0_V16
F0_V5 -->|value / def-use / must| F0_O6
F0_V6 -->|value / def-use / must| F0_O7
F0_O7 -.->|memory contents / unknown| F0_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V6_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: cfg_lifetime_history_join / V16 constant<br/>0xf12000:8<br/>0xf12000<br/>guard: unknown<br/>certainty: unknown"}}
F0_V16 -.->|incomplete frontier| F0_V6_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V6_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **1**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V6(("cfg_lifetime_history_join / V6 SSA output<br/>u_d52118:4<br/>def O7<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V6_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: cfg_lifetime_history_join / V6 SSA output<br/>u_d52118:4<br/>def O7<br/>guard: unknown<br/>certainty: unknown"}}
F0_V6 -.->|incomplete frontier| F0_V6_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V6_FORWARD_FRONTIER_0 traversalFrontier;
```

