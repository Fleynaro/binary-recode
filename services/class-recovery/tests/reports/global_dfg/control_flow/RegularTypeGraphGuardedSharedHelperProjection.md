# Global DFG Integration Report: RegularTypeGraphGuardedSharedHelperProjection

Two independent caller functions pass unadjusted object pointers to one helper. The helper reads +0x10 only under its own +0x08 tag-equals-one guard. The semantic index must project that machine field into each caller without mixing either caller's invocation context with the helper-local predicate scope.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["guarded_shared_helper<br/>ram:0x9d1000"])
CALL_F1(["first_guarded_helper_caller<br/>ram:0x9d2000"])
CALL_F2(["second_guarded_helper_caller<br/>ram:0x9d3000"])
CALL_F1 -->|O3 at ram:0x9d2002 / direct| CALL_F0
CALL_F2 -->|O3 at ram:0x9d3002 / direct| CALL_F0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-77d5fadd5487e0fa32769070d49a217aca41e13b5cece56b835a77f9bf506b3b` (epoch 1) pinned to Global DFG target revision 3. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| guarded_shared_helper | none | no | none |
| first_guarded_helper_caller | none | no | none |
| second_guarded_helper_caller | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| guarded_shared_helper | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| first_guarded_helper_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| second_guarded_helper_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| guarded_shared_helper | ram:0x9d1000 | 3 | 11 | 16 | 0 | 3 | yes |
| first_guarded_helper_caller | ram:0x9d2000 | 2 | 4 | 7 | 1 | 1 | yes |
| second_guarded_helper_caller | ram:0x9d3000 | 2 | 4 | 7 | 1 | 1 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| first_guarded_helper_caller@ram:10297344/g:2/call:10297346:0 | guarded_shared_helper | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| second_guarded_helper_caller@ram:10301440/g:3/call:10301442:0 | guarded_shared_helper | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |

## Function guarded_shared_helper

Entry: ram:0x9d1000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int guarded_shared_helper(Record *p) {
    if (p->tag == 1) return p->payload->value + 1U;
    return 0;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9d1000 | 0 | INT_ADD | u_9d1100:8 | RCX, 0x8:8 |
| ram:0x9d1001 | 0 | LOAD | u_9d1108:4 | 0x1:8, u_9d1100:8 |
| ram:0x9d1002 | 0 | INT_EQUAL | u_9d1110:1 | u_9d1108:4, 0x1:4 |
| ram:0x9d1003 | 0 | CBRANCH | — | 0x9d1006:8, u_9d1110:1 |
| ram:0x9d1004 | 0 | RETURN | — | 0x0:8 |
| ram:0x9d1006 | 0 | INT_ADD | u_9d1118:8 | RCX, 0x10:8 |
| ram:0x9d1007 | 0 | LOAD | u_9d1120:8 | 0x1:8, u_9d1118:8 |
| ram:0x9d1008 | 0 | INT_ADD | u_9d1128:8 | u_9d1120:8, 0x20:8 |
| ram:0x9d1009 | 0 | LOAD | u_9d1130:4 | 0x1:8, u_9d1128:8 |
| ram:0x9d100a | 0 | INT_ADD | register:0x0:4 | u_9d1130:4, 0x1:4 |
| ram:0x9d100b | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x9d1000 … ram:0x9d1003\nops=4"]
F0_B2["B2\nram:0x9d1004 … ram:0x9d1004\nops=1"]
F0_B3["B3\nram:0x9d1006 … ram:0x9d100b\nops=6"]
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
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_9d1108:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_9d1108:4] != 0x1:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V8["V8 SSA output\nregister:0x0:4"]
F0_V9["V9 local entry\nRCX"]
class F0_V9 entryPoint;
F0_V10["V10 constant\n0x8:8\n0x8"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x1:8\n0x1"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x1:4\n0x1"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x9d1006:8\n0x9d1006"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x0:8\n0x0"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x10:8\n0x10"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x20:8\n0x20"]
class F0_V16 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_EQUAL\nB1"]
F0_O4["O4 CBRANCH\nB1"]
F0_O5["O5 RETURN\nB2"]
F0_O6["O6 INT_ADD\nB3"]
F0_O7["O7 LOAD\nB3"]
class F0_O7 loadStoreOperation;
F0_O8["O8 INT_ADD\nB3"]
F0_O9["O9 LOAD\nB3"]
class F0_O9 loadStoreOperation;
F0_O10["O10 INT_ADD\nB3"]
F0_O11["O11 RETURN\nB3"]
F0_V9 -->|input 0| F0_O1
F0_V10 -->|input 1| F0_O1
F0_V11 -->|input 0| F0_O2
F0_O1 -->|writes u_9d1100:8 / input 1| F0_O2
F0_O2 -->|writes u_9d1108:4 / input 0| F0_O3
F0_V12 -->|input 1| F0_O3
F0_V13 -->|input 0| F0_O4
F0_O3 -->|writes u_9d1110:1 / input 1| F0_O4
F0_V14 -->|input 0| F0_O5
F0_V9 -->|input 0| F0_O6
F0_V15 -->|input 1| F0_O6
F0_V11 -->|input 0| F0_O7
F0_O6 -->|writes u_9d1118:8 / input 1| F0_O7
F0_O7 -->|writes u_9d1120:8 / input 0| F0_O8
F0_V16 -->|input 1| F0_O8
F0_V11 -->|input 0| F0_O9
F0_O8 -->|writes u_9d1128:8 / input 1| F0_O9
F0_O9 -->|writes u_9d1130:4 / input 0| F0_O10
F0_V12 -->|input 1| F0_O10
F0_O10 -->|writes register:0x0:4| F0_V8
F0_V14 -->|input 0| F0_O11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x9d1000 + 0 | INT_ADD | V9, V10 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x9d1001 + 0 | LOAD | V11, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x9d1002 + 0 | INT_EQUAL | V2, V12 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x9d1003 + 0 | CBRANCH | V13, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x9d1004 + 0 | RETURN | V14 | — | (true && value:v2[u_9d1108:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x9d1006 + 0 | INT_ADD | V9, V15 | V4 | (true && value:v2[u_9d1108:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x9d1007 + 0 | LOAD | V11, V4 | V5 | (true && value:v2[u_9d1108:4] == 0x1:4) | exact under CFG |
| O8 | B3 | ram:0x9d1008 + 0 | INT_ADD | V5, V16 | V6 | (true && value:v2[u_9d1108:4] == 0x1:4) | exact under CFG |
| O9 | B3 | ram:0x9d1009 + 0 | LOAD | V11, V6 | V7 | (true && value:v2[u_9d1108:4] == 0x1:4) | exact under CFG |
| O10 | B3 | ram:0x9d100a + 0 | INT_ADD | V7, V12 | V8 | (true && value:v2[u_9d1108:4] == 0x1:4) | exact under CFG |
| O11 | B3 | ram:0x9d100b + 0 | RETURN | V14 | — | (true && value:v2[u_9d1108:4] == 0x1:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_9d1100:8 | O1 | — |  | yes |
| V2 | SSA output | u_9d1108:4 | O2 | — |  | yes |
| V3 | SSA output | u_9d1110:1 | O3 | — |  | yes |
| V4 | SSA output | u_9d1118:8 | O6 | — |  | yes |
| V5 | SSA output | u_9d1120:8 | O7 | — |  | yes |
| V6 | SSA output | u_9d1128:8 | O8 | — |  | yes |
| V7 | SSA output | u_9d1130:4 | O9 | — |  | yes |
| V8 | SSA output | register:0x0:4 | O10 | — |  | yes |
| V9 | local entry | RCX | — | — |  | yes |
| V10 | constant | 0x8:8 | — | 0x8 |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
| V12 | constant | 0x1:4 | — | 0x1 |  | yes |
| V13 | constant | 0x9d1006:8 | — | 0x9d1006 |  | yes |
| V14 | constant | 0x0:8 | — | 0x0 |  | yes |
| V15 | constant | 0x10:8 | — | 0x10 |  | yes |
| V16 | constant | 0x20:8 | — | 0x20 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_9d1100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_9d1108:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_9d1110:1 |
| RCX (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O7 LOAD input[1] | V4 | u_9d1118:8 |
| RCX (register offset 0x8, 8 bytes) | O8 INT_ADD input[0] | V5 | u_9d1120:8 |
| RCX (register offset 0x8, 8 bytes) | O9 LOAD input[1] | V6 | u_9d1128:8 |
| RCX (register offset 0x8, 8 bytes) | O10 INT_ADD input[0] | V7 | u_9d1130:4 |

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
| M2 | O7 | LOAD | V4 | V5 | 8 | M1 | no |
| M3 | O9 | LOAD | V6 | V7 | 4 | M2 | no |

## Function first_guarded_helper_caller

Entry: ram:0x9d2000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void first_caller(Record *p) {
    (void)p->marker;
    (void)guarded_shared_helper(p);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9d2000 | 0 | INT_ADD | u_9d2100:8 | RCX, 0x20:8 |
| ram:0x9d2001 | 0 | LOAD | u_9d2108:4 | 0x1:8, u_9d2100:8 |
| ram:0x9d2002 | 0 | CALL | — | 0x9d1000:8 |
| ram:0x9d2003 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x9d2000 … ram:0x9d2002\nops=3"]
F1_B2["B2\nram:0x9d2003 … ram:0x9d2003\nops=1"]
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
F1_V2["V2 SSA output\nu_9d2108:4"]
F1_V3["V3 local entry\nRCX"]
class F1_V3 entryPoint;
F1_V4["V4 constant\n0x20:8\n0x20"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x1:8\n0x1"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x9d1000:8\n0x9d1000"]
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
F1_O1 -->|writes u_9d2100:8 / input 1| F1_O2
F1_O2 -->|writes u_9d2108:4| F1_V2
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
| O1 | B1 | ram:0x9d2000 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x9d2001 + 0 | LOAD | V5, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x9d2002 + 0 | CALL | V6 | — | true | exact under CFG |
| O4 | B2 | ram:0x9d2003 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_9d2100:8 | O1 | — |  | yes |
| V2 | SSA output | u_9d2108:4 | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x20:8 | — | 0x20 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x9d1000:8 | — | 0x9d1000 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_9d2100:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| first_guarded_helper_caller@ram:10297344/g:2/call:10297346:0 | 0 | O3 | V6 | 0x9d1000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function second_guarded_helper_caller

Entry: ram:0x9d3000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void second_caller(Record *p) {
    (void)p->marker;
    (void)guarded_shared_helper(p);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9d3000 | 0 | INT_ADD | u_9d3100:8 | RCX, 0x20:8 |
| ram:0x9d3001 | 0 | LOAD | u_9d3108:4 | 0x1:8, u_9d3100:8 |
| ram:0x9d3002 | 0 | CALL | — | 0x9d1000:8 |
| ram:0x9d3003 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x9d3000 … ram:0x9d3002\nops=3"]
F2_B2["B2\nram:0x9d3003 … ram:0x9d3003\nops=1"]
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
F2_V2["V2 SSA output\nu_9d3108:4"]
F2_V3["V3 local entry\nRCX"]
class F2_V3 entryPoint;
F2_V4["V4 constant\n0x20:8\n0x20"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0x1:8\n0x1"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x9d1000:8\n0x9d1000"]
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
F2_O1 -->|writes u_9d3100:8 / input 1| F2_O2
F2_O2 -->|writes u_9d3108:4| F2_V2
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
| O1 | B1 | ram:0x9d3000 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x9d3001 + 0 | LOAD | V5, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x9d3002 + 0 | CALL | V6 | — | true | exact under CFG |
| O4 | B2 | ram:0x9d3003 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_9d3100:8 | O1 | — |  | yes |
| V2 | SSA output | u_9d3108:4 | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x20:8 | — | 0x20 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x9d1000:8 | — | 0x9d1000 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_9d3100:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| second_guarded_helper_caller@ram:10301440/g:3/call:10301442:0 | 0 | O3 | V6 | 0x9d1000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: guarded_shared_helper / V9 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **4**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V3(["first_guarded_helper_caller / V3 local entry<br/>RCX"])
class F1_V3 entryPoint;
F0_V9(("guarded_shared_helper / V9 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F0_V9 entryPointOrigin;
F2_V3(["second_guarded_helper_caller / V3 local entry<br/>RCX"])
class F2_V3 entryPoint;
F0_V9 -.->|call input / may| F1_V3
F0_V9 -.->|call input / may| F2_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V9_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V9_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **34**; nodes: **18**; edges: **17**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["guarded_shared_helper / V1 SSA output<br/>u_9d1100:8<br/>def O1"])
F0_V2(["guarded_shared_helper / V2 SSA output<br/>u_9d1108:4<br/>def O2"])
F0_V3(["guarded_shared_helper / V3 SSA output<br/>u_9d1110:1<br/>def O3"])
F0_V4(["guarded_shared_helper / V4 SSA output<br/>u_9d1118:8<br/>def O6"])
F0_V5(["guarded_shared_helper / V5 SSA output<br/>u_9d1120:8<br/>def O7"])
F0_V6(["guarded_shared_helper / V6 SSA output<br/>u_9d1128:8<br/>def O8"])
F0_V7(["guarded_shared_helper / V7 SSA output<br/>u_9d1130:4<br/>def O9"])
F0_V8(["guarded_shared_helper / V8 SSA output<br/>register:0x0:4<br/>def O10"])
F0_V9(("guarded_shared_helper / V9 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F0_V9 entryPointOrigin;
F0_O1["guarded_shared_helper / O1 INT_ADD<br/>ram:0x9d1000<br/>writes u_9d1100:8<br/>inputs RCX, 0x8:8"]
F0_O2["guarded_shared_helper / O2 LOAD<br/>ram:0x9d1001<br/>writes u_9d1108:4<br/>inputs 0x1:8, u_9d1100:8"]
class F0_O2 loadStoreOperation;
F0_O3["guarded_shared_helper / O3 INT_EQUAL<br/>ram:0x9d1002<br/>writes u_9d1110:1<br/>inputs u_9d1108:4, 0x1:4"]
F0_O4["guarded_shared_helper / O4 CBRANCH<br/>ram:0x9d1003<br/>inputs 0x9d1006:8, u_9d1110:1"]
F0_O6["guarded_shared_helper / O6 INT_ADD<br/>ram:0x9d1006<br/>writes u_9d1118:8<br/>inputs RCX, 0x10:8"]
F0_O7["guarded_shared_helper / O7 LOAD<br/>ram:0x9d1007<br/>writes u_9d1120:8<br/>inputs 0x1:8, u_9d1118:8"]
class F0_O7 loadStoreOperation;
F0_O8["guarded_shared_helper / O8 INT_ADD<br/>ram:0x9d1008<br/>writes u_9d1128:8<br/>inputs u_9d1120:8, 0x20:8"]
F0_O9["guarded_shared_helper / O9 LOAD<br/>ram:0x9d1009<br/>writes u_9d1130:4<br/>inputs 0x1:8, u_9d1128:8"]
class F0_O9 loadStoreOperation;
F0_O10["guarded_shared_helper / O10 INT_ADD<br/>ram:0x9d100a<br/>writes register:0x0:4<br/>inputs u_9d1130:4, 0x1:4"]
F0_V1 -->|address / must| F0_O2
F0_V2 -->|value / def-use / must| F0_O3
F0_V3 -->|control / must| F0_O4
F0_V4 -->|address / must| F0_O7
F0_V5 -->|value / def-use / must| F0_O8
F0_V6 -->|address / must| F0_O9
F0_V7 -->|value / def-use / must| F0_O10
F0_V9 -->|value / def-use / must| F0_O1
F0_V9 -->|value / def-use / must| F0_O6
F0_O1 -->|value / def-use / must| F0_V1
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
F0_O6 -->|value / def-use / must| F0_V4
F0_O7 -->|value / def-use / must| F0_V5
F0_O8 -->|value / def-use / must| F0_V6
F0_O9 -->|value / def-use / must| F0_V7
F0_O10 -->|value / def-use / must| F0_V8
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
