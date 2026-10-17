# Global DFG Integration Report: LoopCarriedLifetimeHistoryRemainsIncomplete

The function entry contains a loop back edge and an unresolved deallocation call. A finite analysis must converge without counting dynamic iterations and must keep the shared static view explicitly incomplete.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["loop_carried_lifetime_history<br/>ram:0xd53000"])
CALL_OUTSIDE_F0_C0["Direct target outside this report<br/>0xf13000"]
CALL_F0 -->|O5 at ram:0xd53000 / direct| CALL_OUTSIDE_F0_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_OUTSIDE_F0_C0 externalTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-f90b095d34c246aee85c9e9d9c8fd995de17c889e4a0e40b3ebfd0a770b2495e` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| loop_carried_lifetime_history | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| loop_carried_lifetime_history | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| loop_carried_lifetime_history | ram:0xd53000 | 2 | 11 | 18 | 1 | 2 | yes |

## Query observations

- Loop-carried lifetime uncertainty is retained as an explicit frontier instead of recursively expanding the same call boundary for every possible iteration.

## Function loop_carried_lifetime_history

Entry: ram:0xd53000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct ReusedAddress { unsigned int value; };
void repeated_lifetime(ReusedAddress *p) {
    do {
        unsigned int before = p->value;
        external_deallocate(p);
        unsigned int after = p->value;
    } while (repeat);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd53000 | 0 | COPY | u_d53100:8 | RCX |
| ram:0xd53000 | 1 | INT_ADD | u_d53108:8 | u_d53100:8, 0x20:8 |
| ram:0xd53000 | 2 | LOAD | u_d53110:4 | 0x1:8, u_d53108:8 |
| ram:0xd53000 | 3 | COPY | u_d53114:4 | u_d53110:4 |
| ram:0xd53000 | 4 | CALL | — | 0xf13000:8, RCX |
| ram:0xd53000 | 5 | INT_ADD | u_d53118:8 | u_d53100:8, 0x20:8 |
| ram:0xd53000 | 6 | LOAD | u_d53120:4 | 0x1:8, u_d53118:8 |
| ram:0xd53000 | 7 | COPY | register:0x0:4 | u_d53120:4 |
| ram:0xd53000 | 8 | INT_NOTEQUAL | u_d53124:1 | 0x1:1, 0x0:1 |
| ram:0xd53000 | 9 | CBRANCH | — | 0xd53000:8, u_d53124:1 |
| ram:0xd53001 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd53000 … ram:0xd53000\nops=10\nloop header"]
F0_B2["B2\nram:0xd53001 … ram:0xd53001\nops=1"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 1| F0_B1
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B1 | 1 | taken | 0x1:1 != 0x0:1 | yes |
| e3 | B1 | 1 | B2 | 0 | fallthrough | 0x1:1 == 0x0:1 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nRCX"]
F0_V5["V5 SSA output\nu_d53114:4"]
F0_V8["V8 SSA output\nregister:0x0:4"]
F0_V10["V10 PHI\nRCX"]
F0_V11["V11 local entry\nRCX"]
class F0_V11 entryPoint;
F0_V12["V12 constant\n0x20:8\n0x20"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x1:8\n0x1"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0xf13000:8\n0xf13000"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x1:1\n0x1"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x0:1\n0x0"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0xd53000:8\n0xd53000"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0x0:8\n0x0"]
class F0_V18 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 LOAD\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 COPY\nB1"]
F0_O5["O5 CALL\nB1"]
F0_O6["O6 INT_ADD\nB1"]
F0_O7["O7 LOAD\nB1"]
class F0_O7 loadStoreOperation;
F0_O8["O8 COPY\nB1"]
F0_O9["O9 INT_NOTEQUAL\nB1"]
F0_O10["O10 CBRANCH\nB1"]
F0_O11["O11 RETURN\nB2"]
F0_V10 -->|input 0| F0_O1
F0_O1 -->|writes u_d53100:8 / input 0| F0_O2
F0_V12 -->|input 1| F0_O2
F0_V13 -->|input 0| F0_O3
F0_O2 -->|writes u_d53108:8 / input 1| F0_O3
F0_O3 -->|writes u_d53110:4 / input 0| F0_O4
F0_O4 -->|writes u_d53114:4| F0_V5
F0_V14 -->|input 0| F0_O5
F0_V10 -->|input 1| F0_O5
F0_O1 -->|writes u_d53100:8 / input 0| F0_O6
F0_V12 -->|input 1| F0_O6
F0_V13 -->|input 0| F0_O7
F0_O6 -->|writes u_d53118:8 / input 1| F0_O7
F0_O7 -->|writes u_d53120:4 / input 0| F0_O8
F0_O8 -->|writes register:0x0:4| F0_V8
F0_V15 -->|input 0| F0_O9
F0_V16 -->|input 1| F0_O9
F0_V17 -->|input 0| F0_O10
F0_O9 -->|writes u_d53124:1 / input 1| F0_O10
F0_V18 -->|input 0| F0_O11
F0_V11 -->|phi e1 slot 0| F0_V10
F0_V1 -->|phi e2 slot 1| F0_V10
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd53000 + 0 | COPY | V10 | V2 | true | exact under CFG |
| O2 | B1 | ram:0xd53000 + 1 | INT_ADD | V2, V12 | V3 | true | exact under CFG |
| O3 | B1 | ram:0xd53000 + 2 | LOAD | V13, V3 | V4 | true | exact under CFG |
| O4 | B1 | ram:0xd53000 + 3 | COPY | V4 | V5 | true | exact under CFG |
| O5 | B1 | ram:0xd53000 + 4 | CALL | V14, V10 | — | true | exact under CFG |
| O6 | B1 | ram:0xd53000 + 5 | INT_ADD | V2, V12 | V6 | true | exact under CFG |
| O7 | B1 | ram:0xd53000 + 6 | LOAD | V13, V6 | V7 | true | exact under CFG |
| O8 | B1 | ram:0xd53000 + 7 | COPY | V7 | V8 | true | exact under CFG |
| O9 | B1 | ram:0xd53000 + 8 | INT_NOTEQUAL | V15, V16 | V9 | true | exact under CFG |
| O10 | B1 | ram:0xd53000 + 9 | CBRANCH | V17, V9 | — | true | exact under CFG |
| O11 | B2 | ram:0xd53001 + 0 | RETURN | V18 | — | (true && 0x1:1 == 0x0:1) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RCX | O5 | — |  | yes |
| V2 | SSA output | u_d53100:8 | O1 | — |  | yes |
| V3 | SSA output | u_d53108:8 | O2 | — |  | yes |
| V4 | SSA output | u_d53110:4 | O3 | — |  | yes |
| V5 | SSA output | u_d53114:4 | O4 | — |  | yes |
| V6 | SSA output | u_d53118:8 | O6 | — |  | yes |
| V7 | SSA output | u_d53120:4 | O7 | — |  | yes |
| V8 | SSA output | register:0x0:4 | O8 | — |  | yes |
| V9 | SSA output | u_d53124:1 | O9 | — |  | yes |
| V10 | PHI | RCX | — | — | V11 via e1[slot 0], V1 via e2[slot 1] | yes |
| V11 | local entry | RCX | — | — |  | yes |
| V12 | constant | 0x20:8 | — | 0x20 |  | yes |
| V13 | constant | 0x1:8 | — | 0x1 |  | yes |
| V14 | constant | 0xf13000:8 | — | 0xf13000 |  | yes |
| V15 | constant | 0x1:1 | — | 0x1 |  | yes |
| V16 | constant | 0x0:1 | — | 0x0 |  | yes |
| V17 | constant | 0xd53000:8 | — | 0xd53000 |  | yes |
| V18 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V10 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 INT_ADD input[0] | V2 | u_d53100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 LOAD input[1] | V3 | u_d53108:8 |
| RCX (register offset 0x8, 8 bytes) | O4 COPY input[0] | V4 | u_d53110:4 |
| RCX (register offset 0x8, 8 bytes) | O5 CALL input[1] | V10 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V2 | u_d53100:8 |
| RCX (register offset 0x8, 8 bytes) | O7 LOAD input[1] | V6 | u_d53118:8 |
| RCX (register offset 0x8, 8 bytes) | O8 COPY input[0] | V7 | u_d53120:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| loop_carried_lifetime_history@ram:13971456/g:1/call:13971456:4 | 0 | O5 | V14 | 0xf13000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | LOAD | V3 | V4 | 4 | none observed | no |
| M2 | O7 | LOAD | V6 | V7 | 4 | M1 | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: loop_carried_lifetime_history / V4 SSA output / u_d53110:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **14**; nodes: **13**; edges: **13**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["loop_carried_lifetime_history / V1 call effect<br/>RCX<br/>def O5"])
F0_V2(["loop_carried_lifetime_history / V2 SSA output<br/>u_d53100:8<br/>def O1"])
F0_V3(["loop_carried_lifetime_history / V3 SSA output<br/>u_d53108:8<br/>def O2"])
F0_V4(("loop_carried_lifetime_history / V4 SSA output<br/>u_d53110:4<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V10(["loop_carried_lifetime_history / V10 PHI<br/>RCX<br/>2 incoming alternatives"])
F0_V11(["loop_carried_lifetime_history / V11 local entry<br/>RCX"])
class F0_V11 entryPoint;
F0_V12(["loop_carried_lifetime_history / V12 constant<br/>0x20:8<br/>0x20"])
class F0_V12 constantValue;
F0_V13(["loop_carried_lifetime_history / V13 constant<br/>0x1:8<br/>0x1"])
class F0_V13 constantValue;
F0_V14(["loop_carried_lifetime_history / V14 constant<br/>0xf13000:8<br/>0xf13000"])
class F0_V14 constantValue;
F0_O1["loop_carried_lifetime_history / O1 COPY<br/>ram:0xd53000<br/>writes u_d53100:8<br/>inputs RCX"]
F0_O2["loop_carried_lifetime_history / O2 INT_ADD<br/>ram:0xd53000<br/>writes u_d53108:8<br/>inputs u_d53100:8, 0x20:8"]
F0_O3["loop_carried_lifetime_history / O3 LOAD<br/>ram:0xd53000<br/>writes u_d53110:4<br/>inputs 0x1:8, u_d53108:8"]
class F0_O3 loadStoreOperation;
F0_O5["loop_carried_lifetime_history / O5 CALL<br/>ram:0xd53000<br/>inputs 0xf13000:8, RCX"]
F0_V10 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V1
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|address / must| F0_V3
F0_O1 -->|value / def-use / must| F0_V10
F0_O5 -->|value / def-use / must| F0_V10
F0_V10 -.->|PHI alternative / may| F0_V11
F0_O2 -->|value / def-use / must| F0_V12
F0_O3 -->|value / def-use / must| F0_V13
F0_O5 -->|value / def-use / must| F0_V14
F0_V2 -->|value / def-use / must| F0_O1
F0_V3 -->|value / def-use / must| F0_O2
F0_V4 -->|value / def-use / must| F0_O3
F0_O3 -.->|memory contents / unknown| F0_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: loop_carried_lifetime_history / V14 constant<br/>0xf13000:8<br/>0xf13000<br/>guard: unknown<br/>certainty: unknown"}}
F0_V14 -.->|incomplete frontier| F0_V4_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(("loop_carried_lifetime_history / V4 SSA output<br/>u_d53110:4<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V5(["loop_carried_lifetime_history / V5 SSA output<br/>u_d53114:4<br/>def O4"])
F0_O4["loop_carried_lifetime_history / O4 COPY<br/>ram:0xd53000<br/>writes u_d53114:4<br/>inputs u_d53110:4"]
F0_V4 -->|value / def-use / must| F0_O4
F0_O4 -->|value / def-use / must| F0_V5
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: loop_carried_lifetime_history / V5 SSA output<br/>u_d53114:4<br/>def O4<br/>guard: unknown<br/>certainty: unknown"}}
F0_V5 -.->|incomplete frontier| F0_V4_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: loop_carried_lifetime_history / V7 SSA output / u_d53120:4

#### Backward traversal

Completeness: **partial**; reason: `unknown_memory_effect`; traversed states: **14**; nodes: **13**; edges: **13**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["loop_carried_lifetime_history / V1 call effect<br/>RCX<br/>def O5"])
F0_V2(["loop_carried_lifetime_history / V2 SSA output<br/>u_d53100:8<br/>def O1"])
F0_V6(["loop_carried_lifetime_history / V6 SSA output<br/>u_d53118:8<br/>def O6"])
F0_V7(("loop_carried_lifetime_history / V7 SSA output<br/>u_d53120:4<br/>def O7<br/>[TRAVERSAL ORIGIN]"))
class F0_V7 traversalOrigin;
F0_V10(["loop_carried_lifetime_history / V10 PHI<br/>RCX<br/>2 incoming alternatives"])
F0_V11(["loop_carried_lifetime_history / V11 local entry<br/>RCX"])
class F0_V11 entryPoint;
F0_V12(["loop_carried_lifetime_history / V12 constant<br/>0x20:8<br/>0x20"])
class F0_V12 constantValue;
F0_V13(["loop_carried_lifetime_history / V13 constant<br/>0x1:8<br/>0x1"])
class F0_V13 constantValue;
F0_V14(["loop_carried_lifetime_history / V14 constant<br/>0xf13000:8<br/>0xf13000"])
class F0_V14 constantValue;
F0_O1["loop_carried_lifetime_history / O1 COPY<br/>ram:0xd53000<br/>writes u_d53100:8<br/>inputs RCX"]
F0_O5["loop_carried_lifetime_history / O5 CALL<br/>ram:0xd53000<br/>inputs 0xf13000:8, RCX"]
F0_O6["loop_carried_lifetime_history / O6 INT_ADD<br/>ram:0xd53000<br/>writes u_d53118:8<br/>inputs u_d53100:8, 0x20:8"]
F0_O7["loop_carried_lifetime_history / O7 LOAD<br/>ram:0xd53000<br/>writes u_d53120:4<br/>inputs 0x1:8, u_d53118:8"]
class F0_O7 loadStoreOperation;
F0_V10 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V1
F0_O6 -->|value / def-use / must| F0_V2
F0_O7 -->|address / must| F0_V6
F0_O1 -->|value / def-use / must| F0_V10
F0_O5 -->|value / def-use / must| F0_V10
F0_V10 -.->|PHI alternative / may| F0_V11
F0_O6 -->|value / def-use / must| F0_V12
F0_O7 -->|value / def-use / must| F0_V13
F0_O5 -->|value / def-use / must| F0_V14
F0_V2 -->|value / def-use / must| F0_O1
F0_O7 -.->|memory contents / unknown| F0_O5
F0_V6 -->|value / def-use / must| F0_O6
F0_V7 -->|value / def-use / must| F0_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V7_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_memory_effect<br/>node: loop_carried_lifetime_history / V14 constant<br/>0xf13000:8<br/>0xf13000<br/>guard: unknown<br/>certainty: unknown"}}
F0_V14 -.->|incomplete frontier| F0_V7_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V7_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V7(("loop_carried_lifetime_history / V7 SSA output<br/>u_d53120:4<br/>def O7<br/>[TRAVERSAL ORIGIN]"))
class F0_V7 traversalOrigin;
F0_V8(["loop_carried_lifetime_history / V8 SSA output<br/>register:0x0:4<br/>def O8"])
F0_O8["loop_carried_lifetime_history / O8 COPY<br/>ram:0xd53000<br/>writes register:0x0:4<br/>inputs u_d53120:4"]
F0_V7 -->|value / def-use / must| F0_O8
F0_O8 -->|value / def-use / must| F0_V8
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

