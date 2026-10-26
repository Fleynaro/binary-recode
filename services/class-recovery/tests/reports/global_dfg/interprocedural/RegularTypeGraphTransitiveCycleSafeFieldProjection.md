# Global DFG Integration Report: RegularTypeGraphTransitiveCycleSafeFieldProjection

Three functions form the recursive call cycle A -> B -> C -> A. Each reads a local marker and forwards the same receiver. A field observed in C must be visible in B and then A through two distinct callsite views, while the recursive SCC boundary prevents a third lap. The report keeps each view connected to the original machine LOAD and labels its immediate call provenance.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["projection_cycle_A<br/>ram:0x9d4000"])
CALL_F1(["projection_cycle_B<br/>ram:0x9d5000"])
CALL_F2(["projection_cycle_C<br/>ram:0x9d6000"])
CALL_F0 -->|O3 at ram:0x9d4002 / direct| CALL_F1
CALL_F1 -->|O3 at ram:0x9d5002 / direct| CALL_F2
CALL_F2 -->|O3 at ram:0x9d6002 / direct| CALL_F0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-e260f635aa17b963e2748e31e99a7a189f3aa7dd55ba6b442401b663d582a478` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| projection_cycle_A | none | no | none |
| projection_cycle_B | none | no | none |
| projection_cycle_C | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| projection_cycle_A | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| projection_cycle_B | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| projection_cycle_C | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| projection_cycle_A | ram:0x9d4000 | 2 | 4 | 7 | 1 | 1 | yes |
| projection_cycle_B | ram:0x9d5000 | 2 | 4 | 7 | 1 | 1 | yes |
| projection_cycle_C | ram:0x9d6000 | 2 | 4 | 7 | 1 | 1 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| projection_cycle_A@ram:10305536/g:1/call:10305538:0 | projection_cycle_B | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| projection_cycle_B@ram:10309632/g:2/call:10309634:0 | projection_cycle_C | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| projection_cycle_C@ram:10313728/g:3/call:10313730:0 | projection_cycle_A | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |

## Function projection_cycle_A

Entry: ram:0x9d4000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void projection_cycle_A(Node *p) { read p->marker; projection_cycle_B(p); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9d4000 | 0 | INT_ADD | u_9d4100:8 | RCX, 0x20:8 |
| ram:0x9d4001 | 0 | LOAD | u_9d4108:4 | 0x1:8, u_9d4100:8 |
| ram:0x9d4002 | 0 | CALL | — | 0x9d5000:8 |
| ram:0x9d4003 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x9d4000 … ram:0x9d4002\nops=3"]
F0_B2["B2\nram:0x9d4003 … ram:0x9d4003\nops=1"]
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
F0_V2["V2 SSA output\nu_9d4108:4"]
F0_V3["V3 local entry\nRCX"]
class F0_V3 entryPoint;
F0_V4["V4 constant\n0x20:8\n0x20"]
class F0_V4 constantValue;
F0_V5["V5 constant\n0x1:8\n0x1"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x9d5000:8\n0x9d5000"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x0:8\n0x0"]
class F0_V7 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 CALL\nB1"]
F0_O4["O4 RETURN\nB2"]
F0_V3 -->|input 0| F0_O1
F0_V4 -->|input 1| F0_O1
F0_V5 -->|input 0| F0_O2
F0_O1 -->|writes u_9d4100:8 / input 1| F0_O2
F0_O2 -->|writes u_9d4108:4| F0_V2
F0_V6 -->|input 0| F0_O3
F0_V7 -->|input 0| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x9d4000 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x9d4001 + 0 | LOAD | V5, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x9d4002 + 0 | CALL | V6 | — | true | exact under CFG |
| O4 | B2 | ram:0x9d4003 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_9d4100:8 | O1 | — |  | yes |
| V2 | SSA output | u_9d4108:4 | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x20:8 | — | 0x20 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x9d5000:8 | — | 0x9d5000 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_9d4100:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| projection_cycle_A@ram:10305536/g:1/call:10305538:0 | 0 | O3 | V6 | 0x9d5000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function projection_cycle_B

Entry: ram:0x9d5000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void projection_cycle_B(Node *p) { read p->marker; projection_cycle_C(p); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9d5000 | 0 | INT_ADD | u_9d5100:8 | RCX, 0x20:8 |
| ram:0x9d5001 | 0 | LOAD | u_9d5108:4 | 0x1:8, u_9d5100:8 |
| ram:0x9d5002 | 0 | CALL | — | 0x9d6000:8 |
| ram:0x9d5003 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x9d5000 … ram:0x9d5002\nops=3"]
F1_B2["B2\nram:0x9d5003 … ram:0x9d5003\nops=1"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 unconditional / in-slot 0| F1_B2
class F1_ENTRY entryPoint;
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
F1_V2["V2 SSA output\nu_9d5108:4"]
F1_V3["V3 local entry\nRCX"]
class F1_V3 entryPoint;
F1_V4["V4 constant\n0x20:8\n0x20"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x1:8\n0x1"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x9d6000:8\n0x9d6000"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x0:8\n0x0"]
class F1_V7 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 CALL\nB1"]
F1_O4["O4 RETURN\nB2"]
F1_V3 -->|input 0| F1_O1
F1_V4 -->|input 1| F1_O1
F1_V5 -->|input 0| F1_O2
F1_O1 -->|writes u_9d5100:8 / input 1| F1_O2
F1_O2 -->|writes u_9d5108:4| F1_V2
F1_V6 -->|input 0| F1_O3
F1_V7 -->|input 0| F1_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x9d5000 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x9d5001 + 0 | LOAD | V5, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x9d5002 + 0 | CALL | V6 | — | true | exact under CFG |
| O4 | B2 | ram:0x9d5003 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_9d5100:8 | O1 | — |  | yes |
| V2 | SSA output | u_9d5108:4 | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x20:8 | — | 0x20 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x9d6000:8 | — | 0x9d6000 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_9d5100:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| projection_cycle_B@ram:10309632/g:2/call:10309634:0 | 0 | O3 | V6 | 0x9d6000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function projection_cycle_C

Entry: ram:0x9d6000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void projection_cycle_C(Node *p) { read p->marker; projection_cycle_A(p); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9d6000 | 0 | INT_ADD | u_9d6100:8 | RCX, 0x20:8 |
| ram:0x9d6001 | 0 | LOAD | u_9d6108:4 | 0x1:8, u_9d6100:8 |
| ram:0x9d6002 | 0 | CALL | — | 0x9d4000:8 |
| ram:0x9d6003 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x9d6000 … ram:0x9d6002\nops=3"]
F2_B2["B2\nram:0x9d6003 … ram:0x9d6003\nops=1"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 unconditional / in-slot 0| F2_B2
class F2_ENTRY entryPoint;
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
F2_V2["V2 SSA output\nu_9d6108:4"]
F2_V3["V3 local entry\nRCX"]
class F2_V3 entryPoint;
F2_V4["V4 constant\n0x20:8\n0x20"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0x1:8\n0x1"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x9d4000:8\n0x9d4000"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0x0:8\n0x0"]
class F2_V7 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 CALL\nB1"]
F2_O4["O4 RETURN\nB2"]
F2_V3 -->|input 0| F2_O1
F2_V4 -->|input 1| F2_O1
F2_V5 -->|input 0| F2_O2
F2_O1 -->|writes u_9d6100:8 / input 1| F2_O2
F2_O2 -->|writes u_9d6108:4| F2_V2
F2_V6 -->|input 0| F2_O3
F2_V7 -->|input 0| F2_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x9d6000 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x9d6001 + 0 | LOAD | V5, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x9d6002 + 0 | CALL | V6 | — | true | exact under CFG |
| O4 | B2 | ram:0x9d6003 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_9d6100:8 | O1 | — |  | yes |
| V2 | SSA output | u_9d6108:4 | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x20:8 | — | 0x20 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x9d4000:8 | — | 0x9d4000 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_9d6100:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| projection_cycle_C@ram:10313728/g:3/call:10313730:0 | 0 | O3 | V6 | 0x9d4000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: projection_cycle_A / V3 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `call_depth_budget`; traversed states: **10**; nodes: **3**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("projection_cycle_A / V3 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 entryPointOrigin;
F1_V3(["projection_cycle_B / V3 local entry<br/>RCX"])
class F1_V3 entryPoint;
F2_V3(["projection_cycle_C / V3 local entry<br/>RCX"])
class F2_V3 entryPoint;
F1_V3 -.->|call input / may| F0_V3
F2_V3 -.->|call input / may| F1_V3
F0_V3 -.->|call input / may| F2_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_budget<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `call_depth_budget`; traversed states: **54**; nodes: **15**; edges: **44**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["projection_cycle_A / V1 SSA output<br/>u_9d4100:8<br/>def O1"])
F0_V2(["projection_cycle_A / V2 SSA output<br/>u_9d4108:4<br/>def O2"])
F0_V3(("projection_cycle_A / V3 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 entryPointOrigin;
F0_O1["projection_cycle_A / O1 INT_ADD<br/>ram:0x9d4000<br/>writes u_9d4100:8<br/>inputs RCX, 0x20:8"]
F0_O2["projection_cycle_A / O2 LOAD<br/>ram:0x9d4001<br/>writes u_9d4108:4<br/>inputs 0x1:8, u_9d4100:8"]
class F0_O2 loadStoreOperation;
F1_V1(["projection_cycle_B / V1 SSA output<br/>u_9d5100:8<br/>def O1"])
F1_V2(["projection_cycle_B / V2 SSA output<br/>u_9d5108:4<br/>def O2"])
F1_V3(["projection_cycle_B / V3 local entry<br/>RCX"])
class F1_V3 entryPoint;
F1_O1["projection_cycle_B / O1 INT_ADD<br/>ram:0x9d5000<br/>writes u_9d5100:8<br/>inputs RCX, 0x20:8"]
F1_O2["projection_cycle_B / O2 LOAD<br/>ram:0x9d5001<br/>writes u_9d5108:4<br/>inputs 0x1:8, u_9d5100:8"]
class F1_O2 loadStoreOperation;
F2_V1(["projection_cycle_C / V1 SSA output<br/>u_9d6100:8<br/>def O1"])
F2_V2(["projection_cycle_C / V2 SSA output<br/>u_9d6108:4<br/>def O2"])
F2_V3(["projection_cycle_C / V3 local entry<br/>RCX"])
class F2_V3 entryPoint;
F2_O1["projection_cycle_C / O1 INT_ADD<br/>ram:0x9d6000<br/>writes u_9d6100:8<br/>inputs RCX, 0x20:8"]
F2_O2["projection_cycle_C / O2 LOAD<br/>ram:0x9d6001<br/>writes u_9d6108:4<br/>inputs 0x1:8, u_9d6100:8"]
class F2_O2 loadStoreOperation;
F0_V1 -->|address / must| F0_O2
F0_V1 -->|address / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0| F0_O2
F0_V1 -->|address / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0| F0_O2
F0_V3 -->|value / def-use / must| F0_O1
F0_V3 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0| F0_O1
F0_V3 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0| F0_O1
F0_V3 -.->|call input / may / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0| F1_V3
F0_V3 -.->|call input / may / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0| F1_V3
F0_V3 -.->|call input / may / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0| F1_V3
F0_O1 -->|value / def-use / must| F0_V1
F0_O1 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0| F0_V1
F0_O1 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0| F0_V1
F0_O2 -->|value / def-use / must| F0_V2
F0_O2 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0| F0_V2
F0_O2 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0| F0_V2
F1_V1 -->|address / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0| F1_O2
F1_V1 -->|address / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0| F1_O2
F1_V1 -->|address / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0| F1_O2
F1_V3 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0| F1_O1
F1_V3 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0| F1_O1
F1_V3 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0| F1_O1
F1_V3 -.->|call input / may / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0| F2_V3
F1_V3 -.->|call input / may / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0| F2_V3
F1_V3 -.->|call input / may / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0| F2_V3
F1_O1 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0| F1_V1
F1_O1 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0| F1_V1
F1_O1 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0| F1_V1
F1_O2 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0| F1_V2
F1_O2 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0| F1_V2
F1_O2 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0| F1_V2
F2_V1 -->|address / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0| F2_O2
F2_V1 -->|address / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0| F2_O2
F2_V1 -->|address / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0| F2_O2
F2_V3 -.->|call input / may / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0| F0_V3
F2_V3 -.->|call input / may / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0| F0_V3
F2_V3 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0| F2_O1
F2_V3 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0| F2_O1
F2_V3 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0| F2_O1
F2_O1 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0| F2_V1
F2_O1 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0| F2_V1
F2_O1 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0| F2_V1
F2_O2 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0| F2_V2
F2_O2 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0| F2_V2
F2_O2 -->|value / def-use / must / call chain projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0 -&gt; projection_cycle_C@ram:10313728/g:3/call:10313730:0 -&gt; projection_cycle_A@ram:10305536/g:1/call:10305538:0 -&gt; projection_cycle_B@ram:10309632/g:2/call:10309634:0| F2_V2
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
F0_V3_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_budget<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_FORWARD_FRONTIER_0 traversalFrontier;
```
