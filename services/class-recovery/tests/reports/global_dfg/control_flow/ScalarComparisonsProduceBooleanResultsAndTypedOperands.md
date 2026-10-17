# Global DFG Integration Report: ScalarComparisonsProduceBooleanResultsAndTypedOperands

Floating and integer comparisons constrain their inputs independently from their Boolean results; Boolean XOR and negation preserve predicate use.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["scalar_type_evidence<br/>ram:0x9a0000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-4c7bd9a911e3ceec173571d7ba1cb201b904a587436df20263dd83adfb163797` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| scalar_type_evidence | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| scalar_type_evidence | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| scalar_type_evidence | ram:0x9a0000 | 3 | 10 | 14 | 0 | 0 | yes |

## Query observations

No interprocedural query was required for this report.


## Function scalar_type_evidence

Entry: ram:0x9a0000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
bool scalar_type_evidence(float f, unsigned int x) {
    bool a = (f == 1.0f);
    float converted = (float)x;
    unsigned int truncated = (unsigned int)f;
    unsigned int sum = x + 2;
    bool b = (sum < 10);
    if (!(a ^ b)) return 0;
    return 0;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9a0000 | 0 | FLOAT_EQUAL | u_9a0100:1 | register:0x80:4, 0x3f800000:4 |
| ram:0x9a0000 | 1 | INT2FLOAT | u_9a0114:4 | register:0x90:4 |
| ram:0x9a0000 | 2 | FLOAT_TRUNC | u_9a0118:4 | register:0x80:4 |
| ram:0x9a0000 | 3 | INT_ADD | u_9a0104:4 | register:0x90:4, 0x2:4 |
| ram:0x9a0000 | 4 | INT_LESS | u_9a0108:1 | u_9a0104:4, 0xa:4 |
| ram:0x9a0000 | 5 | BOOL_XOR | u_9a010c:1 | u_9a0100:1, u_9a0108:1 |
| ram:0x9a0000 | 6 | BOOL_NEGATE | u_9a0110:1 | u_9a010c:1 |
| ram:0x9a0000 | 7 | CBRANCH | — | 0x9a0002:8, u_9a0110:1 |
| ram:0x9a0001 | 0 | RETURN | — | 0x0:8 |
| ram:0x9a0002 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x9a0000 … ram:0x9a0000\nops=8"]
F0_B2["B2\nram:0x9a0001 … ram:0x9a0001\nops=1"]
F0_B3["B3\nram:0x9a0002 … ram:0x9a0002\nops=1"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B3
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v6 == 0 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v6 != 0 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V2["V2 SSA output\nu_9a0114:4"]
F0_V3["V3 SSA output\nu_9a0118:4"]
F0_V8["V8 local entry\nregister:0x80:4"]
class F0_V8 entryPoint;
F0_V9["V9 constant\n0x3f800000:4\n0x3f800000"]
class F0_V9 constantValue;
F0_V10["V10 local entry\nregister:0x90:4"]
class F0_V10 entryPoint;
F0_V11["V11 constant\n0x2:4\n0x2"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0xa:4\n0xa"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x9a0002:8\n0x9a0002"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x0:8\n0x0"]
class F0_V14 constantValue;
F0_O1["O1 FLOAT_EQUAL\nB1"]
F0_O2["O2 INT2FLOAT\nB1"]
F0_O3["O3 FLOAT_TRUNC\nB1"]
F0_O4["O4 INT_ADD\nB1"]
F0_O5["O5 INT_LESS\nB1"]
F0_O6["O6 BOOL_XOR\nB1"]
F0_O7["O7 BOOL_NEGATE\nB1"]
F0_O8["O8 CBRANCH\nB1"]
F0_O9["O9 RETURN\nB2"]
F0_O10["O10 RETURN\nB3"]
F0_V8 -->|input 0| F0_O1
F0_V9 -->|input 1| F0_O1
F0_V10 -->|input 0| F0_O2
F0_O2 -->|writes u_9a0114:4| F0_V2
F0_V8 -->|input 0| F0_O3
F0_O3 -->|writes u_9a0118:4| F0_V3
F0_V10 -->|input 0| F0_O4
F0_V11 -->|input 1| F0_O4
F0_O4 -->|writes u_9a0104:4 / input 0| F0_O5
F0_V12 -->|input 1| F0_O5
F0_O1 -->|writes u_9a0100:1 / input 0| F0_O6
F0_O5 -->|writes u_9a0108:1 / input 1| F0_O6
F0_O6 -->|writes u_9a010c:1 / input 0| F0_O7
F0_V13 -->|input 0| F0_O8
F0_O7 -->|writes u_9a0110:1 / input 1| F0_O8
F0_V14 -->|input 0| F0_O9
F0_V14 -->|input 0| F0_O10
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x9a0000 + 0 | FLOAT_EQUAL | V8, V9 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x9a0000 + 1 | INT2FLOAT | V10 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x9a0000 + 2 | FLOAT_TRUNC | V8 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x9a0000 + 3 | INT_ADD | V10, V11 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x9a0000 + 4 | INT_LESS | V4, V12 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x9a0000 + 5 | BOOL_XOR | V1, V5 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x9a0000 + 6 | BOOL_NEGATE | V6 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x9a0000 + 7 | CBRANCH | V13, V7 | — | true | exact under CFG |
| O9 | B2 | ram:0x9a0001 + 0 | RETURN | V14 | — | (true && value:v6 != 0) | exact under CFG |
| O10 | B3 | ram:0x9a0002 + 0 | RETURN | V14 | — | (true && value:v6 == 0) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_9a0100:1 | O1 | — |  | yes |
| V2 | SSA output | u_9a0114:4 | O2 | — |  | yes |
| V3 | SSA output | u_9a0118:4 | O3 | — |  | yes |
| V4 | SSA output | u_9a0104:4 | O4 | — |  | yes |
| V5 | SSA output | u_9a0108:1 | O5 | — |  | yes |
| V6 | SSA output | u_9a010c:1 | O6 | — |  | yes |
| V7 | SSA output | u_9a0110:1 | O7 | — |  | yes |
| V8 | local entry | register:0x80:4 | — | — |  | yes |
| V9 | constant | 0x3f800000:4 | — | 0x3f800000 |  | yes |
| V10 | local entry | register:0x90:4 | — | — |  | yes |
| V11 | constant | 0x2:4 | — | 0x2 |  | yes |
| V12 | constant | 0xa:4 | — | 0xa |  | yes |
| V13 | constant | 0x9a0002:8 | — | 0x9a0002 |  | yes |
| V14 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| unnamed register slice (register offset 0x80, 4 bytes) | O1 FLOAT_EQUAL input[0] | V8 | unnamed register slice (register offset 0x80, 4 bytes) |
| unnamed register slice (register offset 0x90, 4 bytes) | O2 INT2FLOAT input[0] | V10 | unnamed register slice (register offset 0x90, 4 bytes) |
| unnamed register slice (register offset 0x80, 4 bytes) | O3 FLOAT_TRUNC input[0] | V8 | unnamed register slice (register offset 0x80, 4 bytes) |
| unnamed register slice (register offset 0x90, 4 bytes) | O4 INT_ADD input[0] | V10 | unnamed register slice (register offset 0x90, 4 bytes) |
| unnamed register slice (register offset 0x90, 4 bytes) | O5 INT_LESS input[0] | V4 | u_9a0104:4 |
| unnamed register slice (register offset 0x80, 4 bytes) | O6 BOOL_XOR input[0] | V1 | u_9a0100:1 |
| unnamed register slice (register offset 0x90, 4 bytes) | O6 BOOL_XOR input[1] | V5 | u_9a0108:1 |
| unnamed register slice (register offset 0x80, 4 bytes) | O7 BOOL_NEGATE input[0] | V6 | u_9a010c:1 |
| unnamed register slice (register offset 0x90, 4 bytes) | O7 BOOL_NEGATE input[0] | V6 | u_9a010c:1 |
| unnamed register slice (register offset 0x80, 4 bytes) | O8 CBRANCH input[1] | V7 | u_9a0110:1 |
| unnamed register slice (register offset 0x90, 4 bytes) | O8 CBRANCH input[1] | V7 | u_9a0110:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| unnamed register slice (register offset 0x80, 4 bytes) | must read | Exact range and 4 byte facts agree |
| unnamed register slice (register offset 0x90, 4 bytes) | must read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: scalar_type_evidence / V1 SSA output / u_9a0100:1

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("scalar_type_evidence / V1 SSA output<br/>u_9a0100:1<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V8(["scalar_type_evidence / V8 local entry<br/>register:0x80:4"])
class F0_V8 entryPoint;
F0_V9(["scalar_type_evidence / V9 constant<br/>0x3f800000:4<br/>0x3f800000"])
class F0_V9 constantValue;
F0_O1["scalar_type_evidence / O1 FLOAT_EQUAL<br/>ram:0x9a0000<br/>writes u_9a0100:1<br/>inputs register:0x80:4, 0x3f800000:4"]
F0_O1 -->|value / def-use / must| F0_V8
F0_O1 -->|value / def-use / must| F0_V9
F0_V1 -->|value / def-use / must| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: scalar_type_evidence / V8 local entry<br/>register:0x80:4<br/>guard: unknown<br/>certainty: unknown"}}
F0_V8 -.->|incomplete frontier| F0_V1_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **6**; nodes: **6**; edges: **5**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("scalar_type_evidence / V1 SSA output<br/>u_9a0100:1<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V6(["scalar_type_evidence / V6 SSA output<br/>u_9a010c:1<br/>def O6"])
F0_V7(["scalar_type_evidence / V7 SSA output<br/>u_9a0110:1<br/>def O7"])
F0_O6["scalar_type_evidence / O6 BOOL_XOR<br/>ram:0x9a0000<br/>writes u_9a010c:1<br/>inputs u_9a0100:1, u_9a0108:1"]
F0_O7["scalar_type_evidence / O7 BOOL_NEGATE<br/>ram:0x9a0000<br/>writes u_9a0110:1<br/>inputs u_9a010c:1"]
F0_O8["scalar_type_evidence / O8 CBRANCH<br/>ram:0x9a0000<br/>inputs 0x9a0002:8, u_9a0110:1"]
F0_V1 -->|value / def-use / must| F0_O6
F0_V6 -->|value / def-use / must| F0_O7
F0_V7 -->|control / must| F0_O8
F0_O6 -->|value / def-use / must| F0_V6
F0_O7 -->|value / def-use / must| F0_V7
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

