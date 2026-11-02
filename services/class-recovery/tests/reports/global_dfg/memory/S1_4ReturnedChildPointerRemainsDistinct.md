# Global DFG Integration Report: S1_4ReturnedChildPointerRemainsDistinct

The unconditional getter returns the pointer loaded from the parent's +0 slot, while the conditional getter returns either that child pointer or the parent itself. Both caller continuations read +8. The reports must retain each return alternative, path condition, and object owner.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["child_pointer_return_callee<br/>ram:0x833100"])
CALL_F1(["child_pointer_return_caller<br/>ram:0x833000"])
CALL_F2(["conditional_child_pointer_return_callee<br/>ram:0x833300"])
CALL_F3(["conditional_child_pointer_return_caller<br/>ram:0x833200"])
CALL_F1 -->|O1 at ram:0x833000 / direct| CALL_F0
CALL_F3 -->|O1 at ram:0x833200 / direct| CALL_F2
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-cb61ca380da01810b987bbb62270b40834b8be85f7e343e010ea8bf7fc251fec` (epoch 1) pinned to Global DFG target revision 4. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| child_pointer_return_callee | none | no | none |
| child_pointer_return_caller | none | no | none |
| conditional_child_pointer_return_callee | none | no | none |
| conditional_child_pointer_return_caller | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| child_pointer_return_callee | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| child_pointer_return_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| conditional_child_pointer_return_callee | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| conditional_child_pointer_return_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| child_pointer_return_callee | ram:0x833100 | 1 | 4 | 6 | 0 | 1 | yes |
| child_pointer_return_caller | ram:0x833000 | 1 | 4 | 7 | 1 | 1 | yes |
| conditional_child_pointer_return_callee | ram:0x833300 | 3 | 8 | 10 | 0 | 1 | yes |
| conditional_child_pointer_return_caller | ram:0x833200 | 1 | 4 | 7 | 1 | 1 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| child_pointer_return_caller@ram:8597504/g:2/call:8597504:0 | child_pointer_return_callee | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| conditional_child_pointer_return_caller@ram:8598016/g:4/call:8598016:0 | conditional_child_pointer_return_callee | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| conditional_child_pointer_return_caller@ram:8598016/g:4/call:8598016:0 | conditional_child_pointer_return_callee | `RDX` | No direct callee LOAD supplied | local entry (`register:0x10:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |

## Function child_pointer_return_callee

Entry: ram:0x833100; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_Node { fx_Node *next; unsigned long long value; };
fx_Node *fx_get_next(fx_Node *p) { return p->next; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x833100 | 0 | INT_ADD | u_833200:8 | RCX, 0x0:8 |
| ram:0x833100 | 1 | LOAD | u_833208:8 | 0x1:8, u_833200:8 |
| ram:0x833100 | 2 | COPY | RAX | u_833208:8 |
| ram:0x833100 | 3 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x833100 … ram:0x833100\nops=4"]
F0_ENTRY -->|entry e1| F0_B1
class F0_ENTRY entryPoint;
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
F0_V3["V3 SSA output\nRAX"]
F0_V4["V4 local entry\nRCX"]
class F0_V4 entryPoint;
F0_V5["V5 constant\n0x0:8\n0x0"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x1:8\n0x1"]
class F0_V6 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 COPY\nB1"]
F0_O4["O4 RETURN\nB1"]
F0_V4 -->|input 0| F0_O1
F0_V5 -->|input 1| F0_O1
F0_V6 -->|input 0| F0_O2
F0_O1 -->|writes u_833200:8 / input 1| F0_O2
F0_O2 -->|writes u_833208:8 / input 0| F0_O3
F0_O3 -->|writes RAX| F0_V3
F0_V5 -->|input 0| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x833100 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x833100 + 1 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x833100 + 2 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x833100 + 3 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_833200:8 | O1 | — |  | yes |
| V2 | SSA output | u_833208:8 | O2 | — |  | yes |
| V3 | SSA output | RAX | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_833200:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_833208:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |

## Function child_pointer_return_caller

Entry: ram:0x833000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned long long fx_read_next_value(fx_Node *p) {
    return fx_get_next(p)->value;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x833000 | 0 | CALL | — | 0x833100:8 |
| ram:0x833000 | 1 | INT_ADD | u_833100:8 | RAX, 0x8:8 |
| ram:0x833000 | 2 | LOAD | u_833108:8 | 0x1:8, u_833100:8 |
| ram:0x833000 | 3 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x833000 … ram:0x833000\nops=4"]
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
F1_V1["V1 call effect\nRAX"]
F1_V3["V3 SSA output\nu_833108:8"]
F1_V4["V4 constant\n0x833100:8\n0x833100"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x8:8\n0x8"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x1:8\n0x1"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x0:8\n0x0"]
class F1_V7 constantValue;
F1_O1["O1 CALL\nB1"]
F1_O2["O2 INT_ADD\nB1"]
F1_O3["O3 LOAD\nB1"]
class F1_O3 loadStoreOperation;
F1_O4["O4 RETURN\nB1"]
F1_V4 -->|input 0| F1_O1
F1_V1 -->|input 0| F1_O2
F1_V5 -->|input 1| F1_O2
F1_V6 -->|input 0| F1_O3
F1_O2 -->|writes u_833100:8 / input 1| F1_O3
F1_O3 -->|writes u_833108:8| F1_V3
F1_V7 -->|input 0| F1_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x833000 + 0 | CALL | V4 | — | true | exact under CFG |
| O2 | B1 | ram:0x833000 + 1 | INT_ADD | V1, V5 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x833000 + 2 | LOAD | V6, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x833000 + 3 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_833100:8 | O2 | — |  | yes |
| V3 | SSA output | u_833108:8 | O3 | — |  | yes |
| V4 | constant | 0x833100:8 | — | 0x833100 |  | yes |
| V5 | constant | 0x8:8 | — | 0x8 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| child_pointer_return_caller@ram:8597504/g:2/call:8597504:0 | 0 | O1 | V4 | 0x833100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | LOAD | V2 | V3 | 8 | none observed | yes |

## Function conditional_child_pointer_return_callee

Entry: ram:0x833300; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
fx_Node *fx_get_next_or_self(fx_Node *p, bool choose_next) {
    return choose_next ? p->next : p;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x833300 | 0 | INT_ADD | u_833400:8 | RCX, 0x0:8 |
| ram:0x833300 | 1 | LOAD | u_833408:8 | 0x1:8, u_833400:8 |
| ram:0x833300 | 2 | INT_NOTEQUAL | u_833410:1 | RDX, 0x0:8 |
| ram:0x833300 | 3 | CBRANCH | — | 0x833303:8, u_833410:1 |
| ram:0x833301 | 0 | COPY | RAX | RCX |
| ram:0x833301 | 1 | RETURN | — | 0x0:8 |
| ram:0x833303 | 0 | COPY | RAX | u_833408:8 |
| ram:0x833303 | 1 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x833300 … ram:0x833300\nops=4"]
F2_B2["B2\nram:0x833301 … ram:0x833301\nops=2"]
F2_B3["B3\nram:0x833303 … ram:0x833303\nops=2"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 taken / in-slot 0| F2_B3
F2_B1 -->|e3 fallthrough / in-slot 0| F2_B2
class F2_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | RDX != 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | RDX == 0x0:8 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F2_V4["V4 SSA output\nRAX"]
F2_V5["V5 SSA output\nRAX"]
F2_V6["V6 local entry\nRCX"]
class F2_V6 entryPoint;
F2_V7["V7 constant\n0x0:8\n0x0"]
class F2_V7 constantValue;
F2_V8["V8 constant\n0x1:8\n0x1"]
class F2_V8 constantValue;
F2_V9["V9 local entry\nRDX"]
class F2_V9 entryPoint;
F2_V10["V10 constant\n0x833303:8\n0x833303"]
class F2_V10 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 INT_NOTEQUAL\nB1"]
F2_O4["O4 CBRANCH\nB1"]
F2_O5["O5 COPY\nB2"]
F2_O6["O6 RETURN\nB2"]
F2_O7["O7 COPY\nB3"]
F2_O8["O8 RETURN\nB3"]
F2_V6 -->|input 0| F2_O1
F2_V7 -->|input 1| F2_O1
F2_V8 -->|input 0| F2_O2
F2_O1 -->|writes u_833400:8 / input 1| F2_O2
F2_V9 -->|input 0| F2_O3
F2_V7 -->|input 1| F2_O3
F2_V10 -->|input 0| F2_O4
F2_O3 -->|writes u_833410:1 / input 1| F2_O4
F2_V6 -->|input 0| F2_O5
F2_O5 -->|writes RAX| F2_V4
F2_V7 -->|input 0| F2_O6
F2_O2 -->|writes u_833408:8 / input 0| F2_O7
F2_O7 -->|writes RAX| F2_V5
F2_V7 -->|input 0| F2_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x833300 + 0 | INT_ADD | V6, V7 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x833300 + 1 | LOAD | V8, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x833300 + 2 | INT_NOTEQUAL | V9, V7 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x833300 + 3 | CBRANCH | V10, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x833301 + 0 | COPY | V6 | V4 | (true && RDX == 0x0:8) | exact under CFG |
| O6 | B2 | ram:0x833301 + 1 | RETURN | V7 | — | (true && RDX == 0x0:8) | exact under CFG |
| O7 | B3 | ram:0x833303 + 0 | COPY | V2 | V5 | (true && RDX != 0x0:8) | exact under CFG |
| O8 | B3 | ram:0x833303 + 1 | RETURN | V7 | — | (true && RDX != 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_833400:8 | O1 | — |  | yes |
| V2 | SSA output | u_833408:8 | O2 | — |  | yes |
| V3 | SSA output | u_833410:1 | O3 | — |  | yes |
| V4 | SSA output | RAX | O5 | — |  | yes |
| V5 | SSA output | RAX | O7 | — |  | yes |
| V6 | local entry | RCX | — | — |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
| V8 | constant | 0x1:8 | — | 0x1 |  | yes |
| V9 | local entry | RDX | — | — |  | yes |
| V10 | constant | 0x833303:8 | — | 0x833303 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V6 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_833400:8 |
| RDX (register offset 0x10, 8 bytes) | O3 INT_NOTEQUAL input[0] | V9 | RDX (register offset 0x10, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O4 CBRANCH input[1] | V3 | u_833410:1 |
| RCX (register offset 0x8, 8 bytes) | O5 COPY input[0] | V6 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O7 COPY input[0] | V2 | u_833408:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |

## Function conditional_child_pointer_return_caller

Entry: ram:0x833200; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned long long fx_read_conditional_value(fx_Node *p, bool choose_next) {
    return fx_get_next_or_self(p, choose_next)->value;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x833200 | 0 | CALL | — | 0x833300:8 |
| ram:0x833200 | 1 | INT_ADD | u_833300:8 | RAX, 0x8:8 |
| ram:0x833200 | 2 | LOAD | u_833308:8 | 0x1:8, u_833300:8 |
| ram:0x833200 | 3 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0x833200 … ram:0x833200\nops=4"]
F3_ENTRY -->|entry e1| F3_B1
class F3_ENTRY entryPoint;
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
F3_V1["V1 call effect\nRAX"]
F3_V3["V3 SSA output\nu_833308:8"]
F3_V4["V4 constant\n0x833300:8\n0x833300"]
class F3_V4 constantValue;
F3_V5["V5 constant\n0x8:8\n0x8"]
class F3_V5 constantValue;
F3_V6["V6 constant\n0x1:8\n0x1"]
class F3_V6 constantValue;
F3_V7["V7 constant\n0x0:8\n0x0"]
class F3_V7 constantValue;
F3_O1["O1 CALL\nB1"]
F3_O2["O2 INT_ADD\nB1"]
F3_O3["O3 LOAD\nB1"]
class F3_O3 loadStoreOperation;
F3_O4["O4 RETURN\nB1"]
F3_V4 -->|input 0| F3_O1
F3_V1 -->|input 0| F3_O2
F3_V5 -->|input 1| F3_O2
F3_V6 -->|input 0| F3_O3
F3_O2 -->|writes u_833300:8 / input 1| F3_O3
F3_O3 -->|writes u_833308:8| F3_V3
F3_V7 -->|input 0| F3_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x833200 + 0 | CALL | V4 | — | true | exact under CFG |
| O2 | B1 | ram:0x833200 + 1 | INT_ADD | V1, V5 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x833200 + 2 | LOAD | V6, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x833200 + 3 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_833300:8 | O2 | — |  | yes |
| V3 | SSA output | u_833308:8 | O3 | — |  | yes |
| V4 | constant | 0x833300:8 | — | 0x833300 |  | yes |
| V5 | constant | 0x8:8 | — | 0x8 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| conditional_child_pointer_return_caller@ram:8598016/g:4/call:8598016:0 | 0 | O1 | V4 | 0x833300 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | LOAD | V2 | V3 | 8 | none observed | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: conditional_child_pointer_return_callee / V6 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **3**; nodes: **2**; edges: **1**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V6(("conditional_child_pointer_return_callee / V6 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F2_V6 entryPointOrigin;
F3_O1["conditional_child_pointer_return_caller / O1 CALL<br/>ram:0x833200<br/>inputs 0x833300:8"]
F2_V6 -.->|call input / may| F3_O1
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V6_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V6_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **14**; nodes: **14**; edges: **14**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["conditional_child_pointer_return_callee / V1 SSA output<br/>u_833400:8<br/>def O1"])
F2_V2(["conditional_child_pointer_return_callee / V2 SSA output<br/>u_833408:8<br/>def O2"])
F2_V4(["conditional_child_pointer_return_callee / V4 SSA output<br/>RAX<br/>def O5"])
F2_V5(["conditional_child_pointer_return_callee / V5 SSA output<br/>RAX<br/>def O7"])
F2_V6(("conditional_child_pointer_return_callee / V6 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F2_V6 entryPointOrigin;
F2_O1["conditional_child_pointer_return_callee / O1 INT_ADD<br/>ram:0x833300<br/>writes u_833400:8<br/>inputs RCX, 0x0:8"]
F2_O2["conditional_child_pointer_return_callee / O2 LOAD<br/>ram:0x833300<br/>writes u_833408:8<br/>inputs 0x1:8, u_833400:8"]
class F2_O2 loadStoreOperation;
F2_O5["conditional_child_pointer_return_callee / O5 COPY<br/>ram:0x833301<br/>writes RAX<br/>inputs RCX"]
F2_O7["conditional_child_pointer_return_callee / O7 COPY<br/>ram:0x833303<br/>writes RAX<br/>inputs u_833408:8"]
F3_V1(["conditional_child_pointer_return_caller / V1 call effect<br/>RAX<br/>def O1"])
F3_V2(["conditional_child_pointer_return_caller / V2 SSA output<br/>u_833300:8<br/>def O2"])
F3_V3(["conditional_child_pointer_return_caller / V3 SSA output<br/>u_833308:8<br/>def O3"])
F3_O2["conditional_child_pointer_return_caller / O2 INT_ADD<br/>ram:0x833200<br/>writes u_833300:8<br/>inputs RAX, 0x8:8"]
F3_O3["conditional_child_pointer_return_caller / O3 LOAD<br/>ram:0x833200<br/>writes u_833308:8<br/>inputs 0x1:8, u_833300:8"]
class F3_O3 loadStoreOperation;
F2_V1 -->|address / must| F2_O2
F2_V2 -->|value / def-use / must| F2_O7
F2_V4 -.->|call effect / return state / may| F3_V1
F2_V5 -.->|call effect / return state / may| F3_V1
F2_V6 -->|value / def-use / must| F2_O1
F2_V6 -->|value / def-use / must| F2_O5
F2_O1 -->|value / def-use / must| F2_V1
F2_O2 -->|value / def-use / must| F2_V2
F2_O5 -->|value / def-use / must| F2_V4
F2_O7 -->|value / def-use / must| F2_V5
F3_V1 -->|value / def-use / must| F3_O2
F3_V2 -->|address / must| F3_O3
F3_O2 -->|value / def-use / must| F3_V2
F3_O3 -->|value / def-use / must| F3_V3
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: child_pointer_return_callee / V2 / u_833208:8 / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N0(["child_pointer_return_callee / V2 SSA output<br/>u_833208:8<br/>def O2<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_FRONTIER0(["External or unresolved source frontier"])
VF0_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: child_pointer_return_callee / V2 SSA output<br/>u_833208:8<br/>def O2<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by child_pointer_return_callee / O2 LOAD<br/>ram:0x833100<br/>writes u_833208:8<br/>inputs 0x1:8, u_833200:8| VF0_B_FRONTIER0
VF0_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF0_B_STOP0
class VF0_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_B_FRONTIER0 flowFrontier;
class VF0_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **4**; transitions: **3**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N1(["child_pointer_return_callee / V2 SSA output<br/>u_833208:8<br/>def O2<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_F_N0(["child_pointer_return_callee / V3 SSA output<br/>RAX<br/>def O3<br/>selected bits [0,64&#41;"])
VF0_F_N2(["child_pointer_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>selected bits [0,64&#41;"])
VF0_F_N3(["child_pointer_return_caller / V2 SSA output<br/>u_833100:8<br/>def O2<br/>selected bits [0,64&#41;"])
VF0_F_N1 -->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / witnessed by child_pointer_return_callee / O3 COPY<br/>ram:0x833100<br/>writes RAX<br/>inputs u_833208:8| VF0_F_N0
VF0_F_N0 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / calls child_pointer_return_caller@ram:8597504/g:2/call:8597504:0 / witnessed by child_pointer_return_caller / O1 CALL<br/>ram:0x833000<br/>inputs 0x833100:8| VF0_F_N2
VF0_F_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / may / calls child_pointer_return_caller@ram:8597504/g:2/call:8597504:0 / witnessed by child_pointer_return_caller / O2 INT_ADD<br/>ram:0x833000<br/>writes u_833100:8<br/>inputs RAX, 0x8:8| VF0_F_N3
class VF0_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 2: conditional_child_pointer_return_callee / V2 / u_833408:8 / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N0(["conditional_child_pointer_return_callee / V2 SSA output<br/>u_833408:8<br/>def O2<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_B_FRONTIER0(["External or unresolved source frontier"])
VF1_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: conditional_child_pointer_return_callee / V2 SSA output<br/>u_833408:8<br/>def O2<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF1_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by conditional_child_pointer_return_callee / O2 LOAD<br/>ram:0x833300<br/>writes u_833408:8<br/>inputs 0x1:8, u_833400:8| VF1_B_FRONTIER0
VF1_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF1_B_STOP0
class VF1_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_B_FRONTIER0 flowFrontier;
class VF1_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **4**; transitions: **3**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N1(["conditional_child_pointer_return_callee / V2 SSA output<br/>u_833408:8<br/>def O2<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_F_N0(["conditional_child_pointer_return_callee / V5 SSA output<br/>RAX<br/>def O7<br/>selected bits [0,64&#41;"])
VF1_F_N2(["conditional_child_pointer_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>selected bits [0,64&#41;"])
VF1_F_N3(["conditional_child_pointer_return_caller / V2 SSA output<br/>u_833300:8<br/>def O2<br/>selected bits [0,64&#41;"])
VF1_F_N1 -->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / guard &#40;true &amp;&amp; register:16:8 != 0x0:8&#41; / witnessed by conditional_child_pointer_return_callee / O7 COPY<br/>ram:0x833303<br/>writes RAX<br/>inputs u_833408:8| VF1_F_N0
VF1_F_N0 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / guard &#40;true &amp;&amp; register:16:8 != 0x0:8&#41; / calls conditional_child_pointer_return_caller@ram:8598016/g:4/call:8598016:0 / witnessed by conditional_child_pointer_return_caller / O1 CALL<br/>ram:0x833200<br/>inputs 0x833300:8| VF1_F_N2
VF1_F_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / may / guard &#40;true &amp;&amp; register:16:8 != 0x0:8&#41; / calls conditional_child_pointer_return_caller@ram:8598016/g:4/call:8598016:0 / witnessed by conditional_child_pointer_return_caller / O2 INT_ADD<br/>ram:0x833200<br/>writes u_833300:8<br/>inputs RAX, 0x8:8| VF1_F_N3
class VF1_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 3: conditional_child_pointer_return_caller / V1 / RAX / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `call_boundary_value_unmaterialized`; visited states: **5**; transitions: **7**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_B_N1(["conditional_child_pointer_return_callee / V2 SSA output<br/>u_833408:8<br/>def O2<br/>selected bits [0,64&#41;"])
VF2_B_N3(["conditional_child_pointer_return_callee / V4 SSA output<br/>RAX<br/>def O5<br/>selected bits [0,64&#41;"])
VF2_B_N0(["conditional_child_pointer_return_callee / V5 SSA output<br/>RAX<br/>def O7<br/>selected bits [0,64&#41;"])
VF2_B_N4(["conditional_child_pointer_return_callee / V6 local entry<br/>RCX<br/>selected bits [0,64&#41;"])
VF2_B_N2(["conditional_child_pointer_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_B_FRONTIER4(["External or unresolved source frontier"])
VF2_B_FRONTIER5(["External or unresolved source frontier"])
VF2_B_FRONTIER6(["External or unresolved source frontier"])
VF2_B_STOP0(["Traversal frontier<br/>reason: call_boundary_value_unmaterialized<br/>node: conditional_child_pointer_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF2_B_N0 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / may / guard &#40;&#40;target&#40;conditional_child_pointer_return_callee@ram:8598272&#41; &amp;&amp; register:16:8 != 0x0:8&#41; &amp;&amp; &#40;true &amp;&amp; register:16:8 != 0x0:8&#41;&#41; / calls conditional_child_pointer_return_caller@ram:8598016/g:4/call:8598016:0 / witnessed by conditional_child_pointer_return_callee / O7 COPY<br/>ram:0x833303<br/>writes RAX<br/>inputs u_833408:8| VF2_B_N1
VF2_B_N2 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / guard &#40;target&#40;conditional_child_pointer_return_callee@ram:8598272&#41; &amp;&amp; register:16:8 == 0x0:8&#41; / calls conditional_child_pointer_return_caller@ram:8598016/g:4/call:8598016:0 / witnessed by conditional_child_pointer_return_caller / O1 CALL<br/>ram:0x833200<br/>inputs 0x833300:8| VF2_B_N3
VF2_B_N2 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / guard &#40;target&#40;conditional_child_pointer_return_callee@ram:8598272&#41; &amp;&amp; register:16:8 != 0x0:8&#41; / calls conditional_child_pointer_return_caller@ram:8598016/g:4/call:8598016:0 / witnessed by conditional_child_pointer_return_caller / O1 CALL<br/>ram:0x833200<br/>inputs 0x833300:8| VF2_B_N0
VF2_B_N3 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / may / guard &#40;&#40;target&#40;conditional_child_pointer_return_callee@ram:8598272&#41; &amp;&amp; register:16:8 == 0x0:8&#41; &amp;&amp; &#40;true &amp;&amp; register:16:8 == 0x0:8&#41;&#41; / calls conditional_child_pointer_return_caller@ram:8598016/g:4/call:8598016:0 / witnessed by conditional_child_pointer_return_callee / O5 COPY<br/>ram:0x833301<br/>writes RAX<br/>inputs RCX| VF2_B_N4
VF2_B_N1 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / guard &#40;&#40;target&#40;conditional_child_pointer_return_callee@ram:8598272&#41; &amp;&amp; register:16:8 != 0x0:8&#41; &amp;&amp; &#40;true &amp;&amp; register:16:8 != 0x0:8&#41;&#41; / calls conditional_child_pointer_return_caller@ram:8598016/g:4/call:8598016:0 / witnessed by conditional_child_pointer_return_callee / O2 LOAD<br/>ram:0x833300<br/>writes u_833408:8<br/>inputs 0x1:8, u_833400:8| VF2_B_FRONTIER4
VF2_B_N4 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / CALL / role payload / CALL relay reached an implicit caller value with no persistent SSA node / mapping unresolved / unknown / guard &#40;&#40;&#40;target&#40;conditional_child_pointer_return_callee@ram:8598272&#41; &amp;&amp; register:16:8 == 0x0:8&#41; &amp;&amp; &#40;true &amp;&amp; register:16:8 == 0x0:8&#41;&#41; &amp;&amp; &#40;target&#40;conditional_child_pointer_return_callee@ram:8598272&#41; &amp;&amp; register:16:8 != 0x0:8&#41;&#41; / calls conditional_child_pointer_return_caller@ram:8598016/g:4/call:8598016:0 / witnessed by conditional_child_pointer_return_caller / O1 CALL<br/>ram:0x833200<br/>inputs 0x833300:8| VF2_B_FRONTIER5
VF2_B_N4 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / CALL / role payload / CALL relay reached an implicit caller value with no persistent SSA node / mapping unresolved / unknown / guard &#40;&#40;&#40;target&#40;conditional_child_pointer_return_callee@ram:8598272&#41; &amp;&amp; register:16:8 == 0x0:8&#41; &amp;&amp; &#40;true &amp;&amp; register:16:8 == 0x0:8&#41;&#41; &amp;&amp; &#40;target&#40;conditional_child_pointer_return_callee@ram:8598272&#41; &amp;&amp; register:16:8 == 0x0:8&#41;&#41; / calls conditional_child_pointer_return_caller@ram:8598016/g:4/call:8598016:0 / witnessed by conditional_child_pointer_return_caller / O1 CALL<br/>ram:0x833200<br/>inputs 0x833300:8| VF2_B_FRONTIER6
VF2_B_N2 -.->|incomplete frontier / call_boundary_value_unmaterialized / unknown| VF2_B_STOP0
class VF2_B_N2 valueFlowOrigin;
class VF2_B_N4 entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF2_B_FRONTIER4 flowFrontier;
class VF2_B_FRONTIER5 flowFrontier;
class VF2_B_FRONTIER6 flowFrontier;
class VF2_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **2**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_F_N1(["conditional_child_pointer_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_F_N0(["conditional_child_pointer_return_caller / V2 SSA output<br/>u_833300:8<br/>def O2<br/>selected bits [0,64&#41;"])
VF2_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by conditional_child_pointer_return_caller / O2 INT_ADD<br/>ram:0x833200<br/>writes u_833300:8<br/>inputs RAX, 0x8:8| VF2_F_N0
class VF2_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
