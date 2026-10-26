# Global DFG Integration Report: LoopCarriedCalleeWriteKeepsZeroAndRepeatedUpdatesOpen

The caller seeds record+0x10 with zero, skips the loop when the incoming count is zero, and otherwise invokes one direct increment helper repeatedly before reading the field. The model keeps zero as a possible zero-iteration source while leaving repeated update history open.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["counted_loop_memory_driver<br/>ram:0x82c000"])
CALL_F1(["counted_loop_memory_increment<br/>ram:0x82c800"])
CALL_F0 -->|O9 at ram:0x82c008 / listed candidate| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-a8a316c56cc0421bbeab58185705b7da140936d21556c74839ef49d5ae21c2ac` (epoch 1) pinned to Global DFG target revision 3. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| counted_loop_memory_driver | test.microsoft_x64.counted_loop.v1 | yes | none |
| counted_loop_memory_increment | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| counted_loop_memory_driver | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| counted_loop_memory_increment | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| counted_loop_memory_driver | ram:0x82c000 | 6 | 17 | 23 | 1 | 2 | yes |
| counted_loop_memory_increment | ram:0x82c800 | 1 | 5 | 8 | 0 | 2 | yes |

## Query observations

- Pre-LOAD memory query: visited 33 states, returned 2 listed alternatives, unresolved remainder: true, reason: unknown_call_or_memory_history.
- Caller LOAD memory base: register:0x38:8 + 16; callee STORE memory base: register:0x8:8 + 16.
- Direct call-output memory query: returned 1 alternatives, unresolved remainder: true, reason: caller_call_guard_incomplete.
- Direct call-output call context counted_loop_memory_driver@ram:8568832/g:1/call:8568840:0 guard unknown(call_context_guard); caller memory base register:0x38:8 + 16; callee memory base register:0x8:8 + 16.
- Memory-base binding span: status exact, caller alternatives 1, unresolved false, reason , pointer routes agree true, callee candidates 1, exact input matches 1, ambiguous false.
- Memory-base binding span: status exact, caller alternatives 1, unresolved false, reason , pointer routes agree true, callee candidates 1, exact input matches 1, ambiguous false.
- Memory-base binding span: status exact, caller alternatives 1, unresolved false, reason , pointer routes agree true, callee candidates 1, exact input matches 1, ambiguous false.
- Caller RDI state before the loop call: visited 8 states, returned 2 alternatives, unresolved remainder: true, reason: caller_call_guard_incomplete.
- Caller RDI alternative: operation_output value V3, guard unknown(widened:(true && value:v4[register:24:8] != const:0:8)).
- Caller RDI alternative: operation_output value V3, guard unknown(widened:(true && value:v4[register:24:8] != const:0:8)).
- Raw alternative: operation_output value, constant unknown, certainty must, guard (unknown(memory_path) && unknown(call_context_guard)).
- Call context counted_loop_memory_driver@ram:8568832/g:1/call:8568840:0 guard unknown(call_context_guard); caller memory base register:0x38:8 + 16; callee memory base register:0x8:8 + 16.
- Raw alternative: constant value, constant 0x0, certainty may, guard value:v4[register:24:8] == const:0:8.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| counted_loop_memory_driver@ram:8568832/g:1/call:8568840:0 | counted_loop_memory_increment | `RCX` | No direct callee LOAD supplied | counted_loop_memory_driver SSA output V7 (`RCX`): local SSA value when `unknown(widened:(true && value:v4[register:24:8] != const:0:8))` | No exact caller STORE in query provenance | complete |

## Function counted_loop_memory_driver

Entry: ram:0x82c000; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct CounterRecord { unsigned int value_0x10; };
unsigned int counted_loop_memory_driver(CounterRecord *record, unsigned int count) {
    record->value_0x10 = 0;
    while (count != 0) {
        counted_loop_memory_increment(record);
        --count;
    }
    return record->value_0x10;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x82c000 | 0 | COPY | RDI | RCX |
| ram:0x82c001 | 0 | COPY | RBX | RDX |
| ram:0x82c002 | 0 | INT_ADD | u_82c100:8 | RDI, 0x10:8 |
| ram:0x82c003 | 0 | STORE | — | 0x1:8, u_82c100:8, 0x0:4 |
| ram:0x82c004 | 0 | INT_NOTEQUAL | u_82c108:1 | RBX, 0x0:8 |
| ram:0x82c005 | 0 | CBRANCH | — | 0x82c007:8, u_82c108:1 |
| ram:0x82c006 | 0 | BRANCH | — | 0x82c00d:8 |
| ram:0x82c007 | 0 | COPY | RCX | RDI |
| ram:0x82c008 | 0 | CALL | — | 0x82c800:8, RCX |
| ram:0x82c009 | 0 | INT_SUB | RBX | RBX, 0x1:8 |
| ram:0x82c00a | 0 | INT_NOTEQUAL | u_82c110:1 | RBX, 0x0:8 |
| ram:0x82c00b | 0 | CBRANCH | — | 0x82c007:8, u_82c110:1 |
| ram:0x82c00c | 0 | BRANCH | — | 0x82c00d:8 |
| ram:0x82c00d | 0 | INT_ADD | u_82c118:8 | RDI, 0x10:8 |
| ram:0x82c00e | 0 | LOAD | u_82c120:4 | 0x1:8, u_82c118:8 |
| ram:0x82c00f | 0 | COPY | register:0x0:4 | u_82c120:4 |
| ram:0x82c010 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x82c000 … ram:0x82c005\nops=6"]
F0_B2["B2\nram:0x82c006 … ram:0x82c006\nops=1"]
F0_B3["B3\nram:0x82c007 … ram:0x82c008\nops=2\nloop header"]
F0_B4["B4\nram:0x82c009 … ram:0x82c00b\nops=3"]
F0_B5["B5\nram:0x82c00c … ram:0x82c00c\nops=1"]
F0_B6["B6\nram:0x82c00d … ram:0x82c010\nops=4"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B3
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 unconditional / in-slot 0| F0_B6
F0_B3 -->|e5 unconditional / in-slot 0| F0_B4
F0_B4 -->|e6 taken / in-slot 1| F0_B3
F0_B4 -->|e7 fallthrough / in-slot 0| F0_B5
F0_B5 -->|e8 unconditional / in-slot 1| F0_B6
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v4[RBX] != 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v4[RBX] == 0x0:8 | no |
| e4 | B2 | 0 | B6 | 0 | unconditional | true | no |
| e5 | B3 | 0 | B4 | 0 | unconditional | true | no |
| e6 | B4 | 0 | B3 | 1 | taken | value:v8[RBX] != 0x0:8 | yes |
| e7 | B4 | 1 | B5 | 0 | fallthrough | value:v8[RBX] == 0x0:8 | no |
| e8 | B5 | 0 | B6 | 1 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nRBX"]
F0_V2["V2 call effect\nRDI"]
F0_V12["V12 SSA output\nregister:0x0:4"]
F0_V13["V13 local entry\nRCX"]
class F0_V13 entryPoint;
F0_V14["V14 local entry\nRDX"]
class F0_V14 entryPoint;
F0_V15["V15 constant\n0x10:8\n0x10"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x1:8\n0x1"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0x0:4\n0x0"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0x0:8\n0x0"]
class F0_V18 constantValue;
F0_V19["V19 constant\n0x82c007:8\n0x82c007"]
class F0_V19 constantValue;
F0_V20["V20 constant\n0x82c00d:8\n0x82c00d"]
class F0_V20 constantValue;
F0_V21["V21 PHI\nRDI"]
F0_V22["V22 constant\n0x82c800:8\n0x82c800"]
class F0_V22 constantValue;
F0_V23["V23 PHI\nRDI"]
F0_O1["O1 COPY\nB1"]
F0_O2["O2 COPY\nB1"]
F0_O3["O3 INT_ADD\nB1"]
F0_O4["O4 STORE\nB1"]
class F0_O4 loadStoreOperation;
F0_O5["O5 INT_NOTEQUAL\nB1"]
F0_O6["O6 CBRANCH\nB1"]
F0_O7["O7 BRANCH\nB2"]
F0_O8["O8 COPY\nB3"]
F0_O9["O9 CALL\nB3"]
F0_O10["O10 INT_SUB\nB4"]
F0_O11["O11 INT_NOTEQUAL\nB4"]
F0_O12["O12 CBRANCH\nB4"]
F0_O13["O13 BRANCH\nB5"]
F0_O14["O14 INT_ADD\nB6"]
F0_O15["O15 LOAD\nB6"]
class F0_O15 loadStoreOperation;
F0_O16["O16 COPY\nB6"]
F0_O17["O17 RETURN\nB6"]
F0_V13 -->|input 0| F0_O1
F0_V14 -->|input 0| F0_O2
F0_O1 -->|writes RDI / input 0| F0_O3
F0_V15 -->|input 1| F0_O3
F0_V16 -->|input 0| F0_O4
F0_O3 -->|writes u_82c100:8 / input 1| F0_O4
F0_V17 -->|input 2| F0_O4
F0_O2 -->|writes RBX / input 0| F0_O5
F0_V18 -->|input 1| F0_O5
F0_V19 -->|input 0| F0_O6
F0_O5 -->|writes u_82c108:1 / input 1| F0_O6
F0_V20 -->|input 0| F0_O7
F0_V21 -->|input 0| F0_O8
F0_V22 -->|input 0| F0_O9
F0_O8 -->|writes RCX / input 1| F0_O9
F0_V1 -->|input 0| F0_O10
F0_V16 -->|input 1| F0_O10
F0_O10 -->|writes RBX / input 0| F0_O11
F0_V18 -->|input 1| F0_O11
F0_V19 -->|input 0| F0_O12
F0_O11 -->|writes u_82c110:1 / input 1| F0_O12
F0_V20 -->|input 0| F0_O13
F0_V23 -->|input 0| F0_O14
F0_V15 -->|input 1| F0_O14
F0_V16 -->|input 0| F0_O15
F0_O14 -->|writes u_82c118:8 / input 1| F0_O15
F0_O15 -->|writes u_82c120:4 / input 0| F0_O16
F0_O16 -->|writes register:0x0:4| F0_V12
F0_V18 -->|input 0| F0_O17
F0_O1 -->|writes RDI / phi e2 slot 0| F0_V21
F0_V2 -->|phi e6 slot 1| F0_V21
F0_O1 -->|writes RDI / phi e4 slot 0| F0_V23
F0_V2 -->|phi e8 slot 1| F0_V23
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x82c000 + 0 | COPY | V13 | V3 | true | exact under CFG |
| O2 | B1 | ram:0x82c001 + 0 | COPY | V14 | V4 | true | exact under CFG |
| O3 | B1 | ram:0x82c002 + 0 | INT_ADD | V3, V15 | V5 | true | exact under CFG |
| O4 | B1 | ram:0x82c003 + 0 | STORE | V16, V5, V17 | — | true | exact under CFG |
| O5 | B1 | ram:0x82c004 + 0 | INT_NOTEQUAL | V4, V18 | V6 | true | exact under CFG |
| O6 | B1 | ram:0x82c005 + 0 | CBRANCH | V19, V6 | — | true | exact under CFG |
| O7 | B2 | ram:0x82c006 + 0 | BRANCH | V20 | — | (true && value:v4[RBX] == 0x0:8) | exact under CFG |
| O8 | B3 | ram:0x82c007 + 0 | COPY | V21 | V7 | unknown(widened:(true && value:v4[RBX] != 0x0:8)) | incomplete |
| O9 | B3 | ram:0x82c008 + 0 | CALL | V22, V7 | — | unknown(widened:(true && value:v4[RBX] != 0x0:8)) | incomplete |
| O10 | B4 | ram:0x82c009 + 0 | INT_SUB | V1, V16 | V8 | unknown(cfg_path) | incomplete |
| O11 | B4 | ram:0x82c00a + 0 | INT_NOTEQUAL | V8, V18 | V9 | unknown(cfg_path) | incomplete |
| O12 | B4 | ram:0x82c00b + 0 | CBRANCH | V19, V9 | — | unknown(cfg_path) | incomplete |
| O13 | B5 | ram:0x82c00c + 0 | BRANCH | V20 | — | unknown(cfg_path) | incomplete |
| O14 | B6 | ram:0x82c00d + 0 | INT_ADD | V23, V15 | V10 | unknown(widened:(true && value:v4[RBX] == 0x0:8)) | incomplete |
| O15 | B6 | ram:0x82c00e + 0 | LOAD | V16, V10 | V11 | unknown(widened:(true && value:v4[RBX] == 0x0:8)) | incomplete |
| O16 | B6 | ram:0x82c00f + 0 | COPY | V11 | V12 | unknown(widened:(true && value:v4[RBX] == 0x0:8)) | incomplete |
| O17 | B6 | ram:0x82c010 + 0 | RETURN | V18 | — | unknown(widened:(true && value:v4[RBX] == 0x0:8)) | incomplete |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RBX | O9 | — |  | yes |
| V2 | call effect | RDI | O9 | — |  | yes |
| V3 | SSA output | RDI | O1 | — |  | yes |
| V4 | SSA output | RBX | O2 | — |  | yes |
| V5 | SSA output | u_82c100:8 | O3 | — |  | yes |
| V6 | SSA output | u_82c108:1 | O5 | — |  | yes |
| V7 | SSA output | RCX | O8 | — |  | yes |
| V8 | SSA output | RBX | O10 | — |  | yes |
| V9 | SSA output | u_82c110:1 | O11 | — |  | yes |
| V10 | SSA output | u_82c118:8 | O14 | — |  | yes |
| V11 | SSA output | u_82c120:4 | O15 | — |  | yes |
| V12 | SSA output | register:0x0:4 | O16 | — |  | yes |
| V13 | local entry | RCX | — | — |  | yes |
| V14 | local entry | RDX | — | — |  | yes |
| V15 | constant | 0x10:8 | — | 0x10 |  | yes |
| V16 | constant | 0x1:8 | — | 0x1 |  | yes |
| V17 | constant | 0x0:4 | — | 0x0 |  | yes |
| V18 | constant | 0x0:8 | — | 0x0 |  | yes |
| V19 | constant | 0x82c007:8 | — | 0x82c007 |  | yes |
| V20 | constant | 0x82c00d:8 | — | 0x82c00d |  | yes |
| V21 | PHI | RDI | — | — | V3 via e2[slot 0], V2 via e6[slot 1] | yes |
| V22 | constant | 0x82c800:8 | — | 0x82c800 |  | yes |
| V23 | PHI | RDI | — | — | V3 via e4[slot 0], V2 via e8[slot 1] | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V13 | RCX (register offset 0x8, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O2 COPY input[0] | V14 | RDX (register offset 0x10, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V3 | RDI (register offset 0x38, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 STORE input[1] | V5 | u_82c100:8 |
| RDX (register offset 0x10, 8 bytes) | O5 INT_NOTEQUAL input[0] | V4 | RBX (register offset 0x18, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O6 CBRANCH input[1] | V6 | u_82c108:1 |
| RCX (register offset 0x8, 8 bytes) | O8 COPY input[0] | V21 | RDI (register offset 0x38, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O9 CALL input[1] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O14 INT_ADD input[0] | V23 | RDI (register offset 0x38, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O15 LOAD input[1] | V10 | u_82c118:8 |
| RCX (register offset 0x8, 8 bytes) | O16 COPY input[0] | V11 | u_82c120:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RBX (register offset 0x18, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RDI (register offset 0x38, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| counted_loop_memory_driver@ram:8568832/g:1/call:8568840:0 | 0 | O9 | V22 | 0x82c800 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O4 | STORE | V5 | V17 | 4 | none observed | no |
| M2 | O15 | LOAD | V10 | V11 | 4 | M1 | yes |

## Function counted_loop_memory_increment

Entry: ram:0x82c800; local graph revision: 2; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void counted_loop_memory_increment(CounterRecord *record) {
    ++record->value_0x10;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x82c800 | 0 | INT_ADD | u_82c900:8 | RCX, 0x10:8 |
| ram:0x82c801 | 0 | LOAD | u_82c908:4 | 0x1:8, u_82c900:8 |
| ram:0x82c802 | 0 | INT_ADD | u_82c910:4 | u_82c908:4, 0x1:4 |
| ram:0x82c803 | 0 | STORE | — | 0x1:8, u_82c900:8, u_82c910:4 |
| ram:0x82c804 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x82c800 … ram:0x82c804\nops=5"]
F1_ENTRY -->|entry e1| F1_B1
class F1_ENTRY entryPoint;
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
F1_V4["V4 local entry\nRCX"]
class F1_V4 entryPoint;
F1_V5["V5 constant\n0x10:8\n0x10"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x1:8\n0x1"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x1:4\n0x1"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0x0:8\n0x0"]
class F1_V8 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 INT_ADD\nB1"]
F1_O4["O4 STORE\nB1"]
class F1_O4 loadStoreOperation;
F1_O5["O5 RETURN\nB1"]
F1_V4 -->|input 0| F1_O1
F1_V5 -->|input 1| F1_O1
F1_V6 -->|input 0| F1_O2
F1_O1 -->|writes u_82c900:8 / input 1| F1_O2
F1_O2 -->|writes u_82c908:4 / input 0| F1_O3
F1_V7 -->|input 1| F1_O3
F1_V6 -->|input 0| F1_O4
F1_O1 -->|writes u_82c900:8 / input 1| F1_O4
F1_O3 -->|writes u_82c910:4 / input 2| F1_O4
F1_V8 -->|input 0| F1_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x82c800 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x82c801 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x82c802 + 0 | INT_ADD | V2, V7 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x82c803 + 0 | STORE | V6, V1, V3 | — | true | exact under CFG |
| O5 | B1 | ram:0x82c804 + 0 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_82c900:8 | O1 | — |  | yes |
| V2 | SSA output | u_82c908:4 | O2 | — |  | yes |
| V3 | SSA output | u_82c910:4 | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x10:8 | — | 0x10 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x1:4 | — | 0x1 |  | yes |
| V8 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_82c900:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V2 | u_82c908:4 |
| RCX (register offset 0x8, 8 bytes) | O4 STORE input[1] | V1 | u_82c900:8 |
| RCX (register offset 0x8, 8 bytes) | O4 STORE input[2] | V3 | u_82c910:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O4 | STORE | V1 | V3 | 4 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: counted_loop_memory_driver / V11 SSA output / u_82c120:4

#### Backward traversal

Completeness: **partial**; reason: `unknown_memory_effect`; traversed states: **50**; nodes: **20**; edges: **32**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["counted_loop_memory_driver / V2 call effect<br/>RDI<br/>def O9"])
F0_V3(["counted_loop_memory_driver / V3 SSA output<br/>RDI<br/>def O1"])
F0_V5(["counted_loop_memory_driver / V5 SSA output<br/>u_82c100:8<br/>def O3"])
F0_V7(["counted_loop_memory_driver / V7 SSA output<br/>RCX<br/>def O8"])
F0_V10(["counted_loop_memory_driver / V10 SSA output<br/>u_82c118:8<br/>def O14"])
F0_V11(("counted_loop_memory_driver / V11 SSA output<br/>u_82c120:4<br/>def O15<br/>[TRAVERSAL ORIGIN]"))
class F0_V11 traversalOrigin;
F0_V13(["counted_loop_memory_driver / V13 local entry<br/>RCX"])
class F0_V13 entryPoint;
F0_V15(["counted_loop_memory_driver / V15 constant<br/>0x10:8<br/>0x10"])
class F0_V15 constantValue;
F0_V16(["counted_loop_memory_driver / V16 constant<br/>0x1:8<br/>0x1"])
class F0_V16 constantValue;
F0_V17(["counted_loop_memory_driver / V17 constant<br/>0x0:4<br/>0x0"])
class F0_V17 constantValue;
F0_V21(["counted_loop_memory_driver / V21 PHI<br/>RDI<br/>2 incoming alternatives"])
F0_V22(["counted_loop_memory_driver / V22 constant<br/>0x82c800:8<br/>0x82c800"])
class F0_V22 constantValue;
F0_V23(["counted_loop_memory_driver / V23 PHI<br/>RDI<br/>2 incoming alternatives"])
F0_O1["counted_loop_memory_driver / O1 COPY<br/>ram:0x82c000<br/>writes RDI<br/>inputs RCX"]
F0_O3["counted_loop_memory_driver / O3 INT_ADD<br/>ram:0x82c002<br/>writes u_82c100:8<br/>inputs RDI, 0x10:8"]
F0_O4["counted_loop_memory_driver / O4 STORE<br/>ram:0x82c003<br/>inputs 0x1:8, u_82c100:8, 0x0:4"]
class F0_O4 loadStoreOperation;
F0_O8["counted_loop_memory_driver / O8 COPY<br/>ram:0x82c007<br/>writes RCX<br/>inputs RDI"]
F0_O9["counted_loop_memory_driver / O9 CALL<br/>ram:0x82c008<br/>inputs 0x82c800:8, RCX"]
F0_O14["counted_loop_memory_driver / O14 INT_ADD<br/>ram:0x82c00d<br/>writes u_82c118:8<br/>inputs RDI, 0x10:8"]
F0_O15["counted_loop_memory_driver / O15 LOAD<br/>ram:0x82c00e<br/>writes u_82c120:4<br/>inputs 0x1:8, u_82c118:8"]
class F0_O15 loadStoreOperation;
F0_V21 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V2
F0_V23 -.->|PHI alternative / may| F0_V2
F0_V2 -.->|call effect / return state / unknown / unknown&#40;slice_loop_guard&#41;| F0_V3
F0_V2 -.->|call effect / return state / unknown / unknown&#40;widened:&#40;true &amp;&amp; value:v4&#91;register:24:8&#93; != 0x0:8&#41;&#41;| F0_V3
F0_V21 -.->|PHI alternative / may / value:v4&#91;register:24:8&#93; != 0x0:8| F0_V3
F0_V23 -.->|PHI alternative / may| F0_V3
F0_O3 -->|value / def-use / must| F0_V3
F0_O4 -->|address / must| F0_V5
F0_O9 -->|value / def-use / must| F0_V7
F0_O15 -->|address / must| F0_V10
F0_O1 -->|value / def-use / must| F0_V13
F0_O1 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V13
F0_O1 -->|value / def-use / must / unknown&#40;widened:&#40;true &amp;&amp; value:v4&#91;register:24:8&#93; != 0x0:8&#41;&#41;| F0_V13
F0_O1 -->|value / def-use / must / value:v4&#91;register:24:8&#93; != 0x0:8| F0_V13
F0_O3 -->|value / def-use / must| F0_V15
F0_O14 -->|value / def-use / must| F0_V15
F0_O4 -->|value / def-use / must| F0_V16
F0_O15 -->|value / def-use / must| F0_V16
F0_O4 -->|value / def-use / must| F0_V17
F0_O8 -->|value / def-use / must| F0_V21
F0_O9 -->|value / def-use / must| F0_V22
F0_O14 -->|value / def-use / must| F0_V23
F0_V3 -->|value / def-use / must| F0_O1
F0_V3 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O1
F0_V3 -->|value / def-use / must / unknown&#40;widened:&#40;true &amp;&amp; value:v4&#91;register:24:8&#93; != 0x0:8&#41;&#41;| F0_O1
F0_V3 -->|value / def-use / must / value:v4&#91;register:24:8&#93; != 0x0:8| F0_O1
F0_V5 -->|value / def-use / must| F0_O3
F0_O15 -.->|memory contents / may| F0_O4
F0_V7 -->|value / def-use / must| F0_O8
F0_O15 -->|memory contents / must| F0_O9
F0_V10 -->|value / def-use / must| F0_O14
F0_V11 -->|value / def-use / must| F0_O15
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V11_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_memory_effect<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V11_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V11(("counted_loop_memory_driver / V11 SSA output<br/>u_82c120:4<br/>def O15<br/>[TRAVERSAL ORIGIN]"))
class F0_V11 traversalOrigin;
F0_V12(["counted_loop_memory_driver / V12 SSA output<br/>register:0x0:4<br/>def O16"])
F0_O16["counted_loop_memory_driver / O16 COPY<br/>ram:0x82c00f<br/>writes register:0x0:4<br/>inputs u_82c120:4"]
F0_V11 -->|value / def-use / must| F0_O16
F0_O16 -->|value / def-use / must| F0_V12
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

