# Global DFG Integration Report: LoopCarriedPointerPhiKeepsFieldEvidenceAndTerminates

A loop carries a record pointer through an exact back-edge PHI, reads a field at +0x08, and advances the pointer by a machine-observed 0x10-byte stride.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["loop_carried_object<br/>ram:0x931000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-76b6e15427cee9b4c0b163584ae87f110c3c76ac793908043279d9903faddb90` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| loop_carried_object | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| loop_carried_object | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| loop_carried_object | ram:0x931000 | 4 | 10 | 16 | 0 | 1 | yes |

## Query observations

No interprocedural query was required for this report.


## Function loop_carried_object

Entry: ram:0x931000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct FxRecord { unsigned int value_0x08; unsigned char padding[4]; };
void scan(FxRecord *records, unsigned long long count) {
    while (count != 0) {
        observe32(records->value_0x08);
        records = (FxRecord *)((unsigned char *)records + 0x10);
        --count;
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x931000 | 0 | BRANCH | — | 0x931001:8 |
| ram:0x931001 | 0 | INT_EQUAL | u_931100:1 | RDX, 0x0:8 |
| ram:0x931001 | 1 | CBRANCH | — | 0x931007:8, u_931100:1 |
| ram:0x931002 | 0 | INT_ADD | u_931108:8 | RCX, 0x8:8 |
| ram:0x931002 | 1 | LOAD | u_931110:4 | 0x1:8, u_931108:8 |
| ram:0x931002 | 2 | INT_ADD | u_931118:8 | RCX, 0x10:8 |
| ram:0x931002 | 3 | COPY | RCX | u_931118:8 |
| ram:0x931002 | 4 | INT_SUB | RDX | RDX, 0x1:8 |
| ram:0x931002 | 5 | BRANCH | — | 0x931001:8 |
| ram:0x931007 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x931000 … ram:0x931000\nops=1"]
F0_B2["B2\nram:0x931001 … ram:0x931001\nops=2\nloop header"]
F0_B3["B3\nram:0x931002 … ram:0x931002\nops=6"]
F0_B4["B4\nram:0x931007 … ram:0x931007\nops=1"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 unconditional / in-slot 0| F0_B2
F0_B2 -->|e3 taken / in-slot 0| F0_B4
F0_B2 -->|e4 fallthrough / in-slot 0| F0_B3
F0_B3 -->|e5 unconditional / in-slot 1| F0_B2
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B2 | 0 | unconditional | true | no |
| e3 | B2 | 0 | B4 | 0 | taken | value:v8[RDX] == 0x0:8 | no |
| e4 | B2 | 1 | B3 | 0 | fallthrough | value:v8[RDX] != 0x0:8 | no |
| e5 | B3 | 0 | B2 | 1 | unconditional | true | yes |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V3["V3 SSA output\nu_931110:4"]
F0_V7["V7 constant\n0x931001:8\n0x931001"]
class F0_V7 constantValue;
F0_V8["V8 PHI\nRDX"]
F0_V9["V9 local entry\nRDX"]
class F0_V9 entryPoint;
F0_V10["V10 constant\n0x0:8\n0x0"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x931007:8\n0x931007"]
class F0_V11 constantValue;
F0_V12["V12 PHI\nRCX"]
F0_V13["V13 local entry\nRCX"]
class F0_V13 entryPoint;
F0_V14["V14 constant\n0x8:8\n0x8"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x1:8\n0x1"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x10:8\n0x10"]
class F0_V16 constantValue;
F0_O1["O1 BRANCH\nB1"]
F0_O2["O2 INT_EQUAL\nB2"]
F0_O3["O3 CBRANCH\nB2"]
F0_O4["O4 INT_ADD\nB3"]
F0_O5["O5 LOAD\nB3"]
class F0_O5 loadStoreOperation;
F0_O6["O6 INT_ADD\nB3"]
F0_O7["O7 COPY\nB3"]
F0_O8["O8 INT_SUB\nB3"]
F0_O9["O9 BRANCH\nB3"]
F0_O10["O10 RETURN\nB4"]
F0_V7 -->|input 0| F0_O1
F0_V8 -->|input 0| F0_O2
F0_V10 -->|input 1| F0_O2
F0_V11 -->|input 0| F0_O3
F0_O2 -->|writes u_931100:1 / input 1| F0_O3
F0_V12 -->|input 0| F0_O4
F0_V14 -->|input 1| F0_O4
F0_V15 -->|input 0| F0_O5
F0_O4 -->|writes u_931108:8 / input 1| F0_O5
F0_O5 -->|writes u_931110:4| F0_V3
F0_V12 -->|input 0| F0_O6
F0_V16 -->|input 1| F0_O6
F0_O6 -->|writes u_931118:8 / input 0| F0_O7
F0_V8 -->|input 0| F0_O8
F0_V15 -->|input 1| F0_O8
F0_V7 -->|input 0| F0_O9
F0_V10 -->|input 0| F0_O10
F0_V9 -->|phi e2 slot 0| F0_V8
F0_O8 -->|writes RDX / phi e5 slot 1| F0_V8
F0_V13 -->|phi e2 slot 0| F0_V12
F0_O7 -->|writes RCX / phi e5 slot 1| F0_V12
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x931000 + 0 | BRANCH | V7 | — | true | exact under CFG |
| O2 | B2 | ram:0x931001 + 0 | INT_EQUAL | V8, V10 | V1 | unknown(widened:true) | incomplete |
| O3 | B2 | ram:0x931001 + 1 | CBRANCH | V11, V1 | — | unknown(widened:true) | incomplete |
| O4 | B3 | ram:0x931002 + 0 | INT_ADD | V12, V14 | V2 | unknown(cfg_path) | incomplete |
| O5 | B3 | ram:0x931002 + 1 | LOAD | V15, V2 | V3 | unknown(cfg_path) | incomplete |
| O6 | B3 | ram:0x931002 + 2 | INT_ADD | V12, V16 | V4 | unknown(cfg_path) | incomplete |
| O7 | B3 | ram:0x931002 + 3 | COPY | V4 | V5 | unknown(cfg_path) | incomplete |
| O8 | B3 | ram:0x931002 + 4 | INT_SUB | V8, V15 | V6 | unknown(cfg_path) | incomplete |
| O9 | B3 | ram:0x931002 + 5 | BRANCH | V7 | — | unknown(cfg_path) | incomplete |
| O10 | B4 | ram:0x931007 + 0 | RETURN | V10 | — | unknown(cfg_path) | incomplete |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_931100:1 | O2 | — |  | yes |
| V2 | SSA output | u_931108:8 | O4 | — |  | yes |
| V3 | SSA output | u_931110:4 | O5 | — |  | yes |
| V4 | SSA output | u_931118:8 | O6 | — |  | yes |
| V5 | SSA output | RCX | O7 | — |  | yes |
| V6 | SSA output | RDX | O8 | — |  | yes |
| V7 | constant | 0x931001:8 | — | 0x931001 |  | yes |
| V8 | PHI | RDX | — | — | V9 via e2[slot 0], V6 via e5[slot 1] | yes |
| V9 | local entry | RDX | — | — |  | yes |
| V10 | constant | 0x0:8 | — | 0x0 |  | yes |
| V11 | constant | 0x931007:8 | — | 0x931007 |  | yes |
| V12 | PHI | RCX | — | — | V13 via e2[slot 0], V5 via e5[slot 1] | yes |
| V13 | local entry | RCX | — | — |  | yes |
| V14 | constant | 0x8:8 | — | 0x8 |  | yes |
| V15 | constant | 0x1:8 | — | 0x1 |  | yes |
| V16 | constant | 0x10:8 | — | 0x10 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RDX (register offset 0x10, 8 bytes) | O2 INT_EQUAL input[0] | V8 | RDX (register offset 0x10, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O3 CBRANCH input[1] | V1 | u_931100:1 |
| RCX (register offset 0x8, 8 bytes) | O4 INT_ADD input[0] | V12 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O5 LOAD input[1] | V2 | u_931108:8 |
| RCX (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V12 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O7 COPY input[0] | V4 | u_931118:8 |
| RDX (register offset 0x10, 8 bytes) | O8 INT_SUB input[0] | V8 | RDX (register offset 0x10, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | may read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O5 | LOAD | V2 | V3 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: loop_carried_object / V8 PHI / RDX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **9**; nodes: **5**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V6(["loop_carried_object / V6 SSA output<br/>RDX<br/>def O8"])
F0_V8(("loop_carried_object / V8 PHI<br/>RDX<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V8 traversalOrigin;
F0_V9(["loop_carried_object / V9 local entry<br/>RDX"])
class F0_V9 entryPoint;
F0_V15(["loop_carried_object / V15 constant<br/>0x1:8<br/>0x1"])
class F0_V15 constantValue;
F0_O8["loop_carried_object / O8 INT_SUB<br/>ram:0x931002<br/>writes RDX<br/>inputs RDX, 0x1:8"]
F0_V8 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V6
F0_O8 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V8
F0_V8 -.->|PHI alternative / may| F0_V9
F0_V8 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V9
F0_O8 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V15
F0_V6 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V8_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: loop_carried_object / V9 local entry<br/>RDX<br/>guard: unknown<br/>certainty: unknown"}}
F0_V9 -.->|incomplete frontier| F0_V8_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V8_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **12**; nodes: **6**; edges: **11**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["loop_carried_object / V1 SSA output<br/>u_931100:1<br/>def O2"])
F0_V6(["loop_carried_object / V6 SSA output<br/>RDX<br/>def O8"])
F0_V8(("loop_carried_object / V8 PHI<br/>RDX<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V8 traversalOrigin;
F0_O2["loop_carried_object / O2 INT_EQUAL<br/>ram:0x931001<br/>writes u_931100:1<br/>inputs RDX, 0x0:8"]
F0_O3["loop_carried_object / O3 CBRANCH<br/>ram:0x931001<br/>inputs 0x931007:8, u_931100:1"]
F0_O8["loop_carried_object / O8 INT_SUB<br/>ram:0x931002<br/>writes RDX<br/>inputs RDX, 0x1:8"]
F0_V1 -->|control / must| F0_O3
F0_V1 -->|control / must / unknown&#40;slice_loop_guard&#41;| F0_O3
F0_V6 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V8
F0_V8 -->|value / def-use / must| F0_O2
F0_V8 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O2
F0_V8 -->|value / def-use / must| F0_O8
F0_V8 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O8
F0_O2 -->|value / def-use / must| F0_V1
F0_O2 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V1
F0_O8 -->|value / def-use / must| F0_V6
F0_O8 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V6
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V8_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: loop_carried_object / O3 CBRANCH<br/>ram:0x931001<br/>inputs 0x931007:8, u_931100:1<br/>guard: unknown<br/>certainty: unknown"}}
F0_O3 -.->|incomplete frontier| F0_V8_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V8_FORWARD_FRONTIER_0 traversalFrontier;
```

