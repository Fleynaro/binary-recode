# Global DFG Integration Report: S3_8UnsupportedTerminalTransferRemainsAnOpenFrontier

A precise +0x08 field read executes before an opaque terminal transfer. The provider identifies neither its destination nor whether it is an unwind, trap, or architecture-specific transfer. The later decoded +0x10 read therefore remains an open route: it is not falsely labeled unreachable, and its uncertainty does not flow backward to the already established read.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["unsupported_terminal_transfer<br/>ram:0x936300"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-ef0a2b10738a5a7df97cb2aa55cd47cb45bbfd62f41b863abbd1e0095994568a` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| unsupported_terminal_transfer | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| unsupported_terminal_transfer | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| unsupported_terminal_transfer | ram:0x936300 | 2 | 6 | 10 | 0 | 2 | no |

## Query observations

- The CFG diagram keeps the unknown terminal edge separate from all normal edges.
- Backward and forward data traversal retain the early and later LOADs with the latter's incomplete-path context.

## Function unsupported_terminal_transfer

Entry: ram:0x936300; local graph revision: 1; incomplete CFG: yes.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Record { unsigned int before_transfer; unsigned int after_transfer; };
void inspect_before_opaque_terminal(Record *p) {
    read(p->before_transfer);
    opaque_terminal_transfer();
    read(p->after_transfer); // Target reachability is intentionally unresolved.
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x936300 | 0 | INT_ADD | u_936400:8 | RCX, 0x8:8 |
| ram:0x936300 | 1 | LOAD | u_936408:4 | 0x1:8, u_936400:8 |
| ram:0x936301 | 0 | CALLOTHER | — | 0xfeed:8 |
| ram:0x936302 | 0 | INT_ADD | u_936410:8 | RCX, 0x10:8 |
| ram:0x936302 | 1 | LOAD | u_936418:4 | 0x1:8, u_936410:8 |
| ram:0x936303 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x936300 … ram:0x936301\nops=3"]
F0_B2["B2\nram:0x936302 … ram:0x936303\nops=3"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 unresolved target| F0_UNKNOWN([unknown successor])
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | unknown | — | unknown | unknown_terminal_transfer | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V2["V2 SSA output\nu_936408:4"]
F0_V4["V4 SSA output\nu_936418:4"]
F0_V5["V5 local entry\nRCX"]
class F0_V5 entryPoint;
F0_V6["V6 constant\n0x8:8\n0x8"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x1:8\n0x1"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0xfeed:8\n0xfeed"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x10:8\n0x10"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x0:8\n0x0"]
class F0_V10 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 CALLOTHER\nB1"]
F0_O4["O4 INT_ADD\nB2"]
F0_O5["O5 LOAD\nB2"]
class F0_O5 loadStoreOperation;
F0_O6["O6 RETURN\nB2"]
F0_V5 -->|input 0| F0_O1
F0_V6 -->|input 1| F0_O1
F0_V7 -->|input 0| F0_O2
F0_O1 -->|writes u_936400:8 / input 1| F0_O2
F0_O2 -->|writes u_936408:4| F0_V2
F0_V8 -->|input 0| F0_O3
F0_V5 -->|input 0| F0_O4
F0_V9 -->|input 1| F0_O4
F0_V7 -->|input 0| F0_O5
F0_O4 -->|writes u_936410:8 / input 1| F0_O5
F0_O5 -->|writes u_936418:4| F0_V4
F0_V10 -->|input 0| F0_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x936300 + 0 | INT_ADD | V5, V6 | V1 | true | incomplete |
| O2 | B1 | ram:0x936300 + 1 | LOAD | V7, V1 | V2 | true | incomplete |
| O3 | B1 | ram:0x936301 + 0 | CALLOTHER | V8 | — | true | incomplete |
| O4 | B2 | ram:0x936302 + 0 | INT_ADD | V5, V9 | V3 | unknown(cfg_path) | incomplete |
| O5 | B2 | ram:0x936302 + 1 | LOAD | V7, V3 | V4 | unknown(cfg_path) | incomplete |
| O6 | B2 | ram:0x936303 + 0 | RETURN | V10 | — | unknown(cfg_path) | incomplete |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_936400:8 | O1 | — |  | yes |
| V2 | SSA output | u_936408:4 | O2 | — |  | yes |
| V3 | SSA output | u_936410:8 | O4 | — |  | yes |
| V4 | SSA output | u_936418:4 | O5 | — |  | yes |
| V5 | local entry | RCX | — | — |  | yes |
| V6 | constant | 0x8:8 | — | 0x8 |  | yes |
| V7 | constant | 0x1:8 | — | 0x1 |  | yes |
| V8 | constant | 0xfeed:8 | — | 0xfeed |  | yes |
| V9 | constant | 0x10:8 | — | 0x10 |  | yes |
| V10 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_936400:8 |
| RCX (register offset 0x8, 8 bytes) | O4 INT_ADD input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O5 LOAD input[1] | V3 | u_936410:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | unknown | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | yes |
| M2 | O5 | LOAD | V3 | V4 | 4 | M1 | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: unsupported_terminal_transfer / V2 SSA output / u_936408:4

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_local_control_flow`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["unsupported_terminal_transfer / V1 SSA output<br/>u_936400:8<br/>def O1"])
F0_V2(("unsupported_terminal_transfer / V2 SSA output<br/>u_936408:4<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V5(["unsupported_terminal_transfer / V5 local entry<br/>RCX"])
class F0_V5 entryPoint;
F0_V6(["unsupported_terminal_transfer / V6 constant<br/>0x8:8<br/>0x8"])
class F0_V6 constantValue;
F0_V7(["unsupported_terminal_transfer / V7 constant<br/>0x1:8<br/>0x1"])
class F0_V7 constantValue;
F0_O1["unsupported_terminal_transfer / O1 INT_ADD<br/>ram:0x936300<br/>writes u_936400:8<br/>inputs RCX, 0x8:8"]
F0_O2["unsupported_terminal_transfer / O2 LOAD<br/>ram:0x936300<br/>writes u_936408:4<br/>inputs 0x1:8, u_936400:8"]
class F0_O2 loadStoreOperation;
F0_O2 -->|address / must| F0_V1
F0_O1 -->|value / def-use / must| F0_V5
F0_O1 -->|value / def-use / must| F0_V6
F0_O2 -->|value / def-use / must| F0_V7
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_local_control_flow<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_local_control_flow`; traversed states: **1**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("unsupported_terminal_transfer / V2 SSA output<br/>u_936408:4<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_local_control_flow<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: unsupported_terminal_transfer / V4 SSA output / u_936418:4

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_local_control_flow`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(["unsupported_terminal_transfer / V3 SSA output<br/>u_936410:8<br/>def O4"])
F0_V4(("unsupported_terminal_transfer / V4 SSA output<br/>u_936418:4<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V5(["unsupported_terminal_transfer / V5 local entry<br/>RCX"])
class F0_V5 entryPoint;
F0_V7(["unsupported_terminal_transfer / V7 constant<br/>0x1:8<br/>0x1"])
class F0_V7 constantValue;
F0_V9(["unsupported_terminal_transfer / V9 constant<br/>0x10:8<br/>0x10"])
class F0_V9 constantValue;
F0_O4["unsupported_terminal_transfer / O4 INT_ADD<br/>ram:0x936302<br/>writes u_936410:8<br/>inputs RCX, 0x10:8"]
F0_O5["unsupported_terminal_transfer / O5 LOAD<br/>ram:0x936302<br/>writes u_936418:4<br/>inputs 0x1:8, u_936410:8"]
class F0_O5 loadStoreOperation;
F0_O5 -->|address / must| F0_V3
F0_O4 -->|value / def-use / must| F0_V5
F0_O5 -->|value / def-use / must| F0_V7
F0_O4 -->|value / def-use / must| F0_V9
F0_V3 -->|value / def-use / must| F0_O4
F0_V4 -->|value / def-use / must| F0_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_local_control_flow<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_local_control_flow`; traversed states: **1**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(("unsupported_terminal_transfer / V4 SSA output<br/>u_936418:4<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_local_control_flow<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_FORWARD_FRONTIER_0 traversalFrontier;
```
