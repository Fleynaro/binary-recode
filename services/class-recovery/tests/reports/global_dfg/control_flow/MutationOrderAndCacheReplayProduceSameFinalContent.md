# Global DFG Integration Report: MutationOrderAndCacheReplayProduceSameFinalContent

Two valid traces installed the same caller and target in different orders, temporarily applied and removed the same client field-layout hypothesis, removed the target body, and rebuilt from a portable source snapshot. Their final content-addressed semantic models agree.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["late_body_dispatch_caller<br/>ram:0x92d000"])
CALL_ADDRESS_F0_C0_A0["Candidate entry not installed<br/>ram:0x92e000"]
CALL_F0 -->|O2 at ram:0x92d001 / listed address| CALL_ADDRESS_F0_C0_A0
CALL_UNKNOWN_F0_C0{{"Residual target/effect unknown"}}
CALL_F0 -.->|O2 at ram:0x92d001 / residual unknown| CALL_UNKNOWN_F0_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_ADDRESS_F0_C0_A0 externalTarget;
class CALL_UNKNOWN_F0_C0 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-0c13300d06ce3c32ca1d3a293c1c5fead5d77a74e0b696b29a7b7412eb6b120f` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| late_body_dispatch_caller | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| late_body_dispatch_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| late_body_dispatch_caller | ram:0x92d000 | 2 | 3 | 3 | 1 | 0 | yes |

## Query observations

No interprocedural query was required for this report.


## Function late_body_dispatch_caller

Entry: ram:0x92d000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void dispatch_if_available(Object *object) { call_indirect(0x92e000, object); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x92d000 | 0 | COPY | RAX | 0x92e000:8 |
| ram:0x92d001 | 0 | CALLIND | — | RAX |
| ram:0x92d002 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x92d000 … ram:0x92d001\nops=2"]
F0_B2["B2\nram:0x92d002 … ram:0x92d002\nops=1"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 unconditional / in-slot 0| F0_B2
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B2 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V2["V2 constant\n0x92e000:8\n0x92e000"]
class F0_V2 constantValue;
F0_V3["V3 constant\n0x0:8\n0x0"]
class F0_V3 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 CALLIND\nB1"]
F0_O3["O3 RETURN\nB2"]
F0_V2 -->|input 0| F0_O1
F0_O1 -->|writes RAX / input 0| F0_O2
F0_V3 -->|input 0| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x92d000 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x92d001 + 0 | CALLIND | V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x92d002 + 0 | RETURN | V3 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | constant | 0x92e000:8 | — | 0x92e000 |  | yes |
| V3 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| late_body_dispatch_caller@ram:9621504/g:2/call:9621505:0 | 1 | O2 | V1 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: late_body_dispatch_caller / V1 SSA output / RAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("late_body_dispatch_caller / V1 SSA output<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["late_body_dispatch_caller / V2 constant<br/>0x92e000:8<br/>0x92e000"])
class F0_V2 constantValue;
F0_O1["late_body_dispatch_caller / O1 COPY<br/>ram:0x92d000<br/>writes RAX<br/>inputs 0x92e000:8"]
F0_O1 -->|value / def-use / must| F0_V2
F0_V1 -->|value / def-use / must| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **2**; nodes: **2**; edges: **1**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("late_body_dispatch_caller / V1 SSA output<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_O2["late_body_dispatch_caller / O2 CALLIND<br/>ram:0x92d001<br/>inputs RAX"]
F0_V1 -->|value / def-use / must| F0_O2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: late_body_dispatch_caller / O2 CALLIND<br/>ram:0x92d001<br/>inputs RAX<br/>guard: unknown<br/>certainty: unknown"}}
F0_O2 -.->|incomplete frontier| F0_V1_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_FORWARD_FRONTIER_0 traversalFrontier;
```

