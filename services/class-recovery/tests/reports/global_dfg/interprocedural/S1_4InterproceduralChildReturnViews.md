# Global DFG Integration Report: S1_4InterproceduralChildReturnViews

A pointer field LOAD returns a child object through one function, while another function conditionally returns either its own input or that child. Caller fields stay attached to context-qualified object views.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["s1_4_get_next<br/>ram:0x980100"])
CALL_F1(["s1_4_choose_next_or_self<br/>ram:0x980200"])
CALL_F2(["s1_4_child_return_caller<br/>ram:0x980300"])
CALL_F2 -->|O3 at ram:0x980301 / direct| CALL_F0
CALL_F2 -->|O8 at ram:0x980305 / direct| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-da65c332b1105762c1a85c3ac1ad4d3b36ccf30c2b32d65ab822f8627c380e4c` (epoch 1) pinned to Global DFG target revision 3. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| s1_4_get_next | none | no | none |
| s1_4_choose_next_or_self | none | no | none |
| s1_4_child_return_caller | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| s1_4_get_next | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| s1_4_choose_next_or_self | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| s1_4_child_return_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| s1_4_get_next | ram:0x980100 | 1 | 4 | 6 | 0 | 1 | yes |
| s1_4_choose_next_or_self | ram:0x980200 | 4 | 9 | 12 | 0 | 1 | yes |
| s1_4_child_return_caller | ram:0x980300 | 3 | 11 | 19 | 2 | 2 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| s1_4_child_return_caller@ram:9962240/g:3/call:9962241:0 | s1_4_get_next | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| s1_4_child_return_caller@ram:9962240/g:3/call:9962245:0 | s1_4_choose_next_or_self | `register:0x10:4` | No direct callee LOAD supplied | s1_4_child_return_caller SSA output V10 (`register:0x10:4`): local SSA value | No exact caller STORE in query provenance | complete |
| s1_4_child_return_caller@ram:9962240/g:3/call:9962245:0 | s1_4_choose_next_or_self | `RCX` | No direct callee LOAD supplied | s1_4_child_return_caller SSA output V9 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function s1_4_get_next

Entry: ram:0x980100; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Node { Node *next; unsigned int value; };
Node *get_next(Node *p) { return p->next; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x980100 | 0 | INT_ADD | u_980200:8 | RCX, 0x0:8 |
| ram:0x980101 | 0 | LOAD | u_980208:8 | 0x1:8, u_980200:8 |
| ram:0x980102 | 0 | COPY | RAX | u_980208:8 |
| ram:0x980103 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x980100 … ram:0x980103\nops=4"]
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
F0_O1 -->|writes u_980200:8 / input 1| F0_O2
F0_O2 -->|writes u_980208:8 / input 0| F0_O3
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
| O1 | B1 | ram:0x980100 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x980101 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x980102 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x980103 + 0 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_980200:8 | O1 | — |  | yes |
| V2 | SSA output | u_980208:8 | O2 | — |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_980200:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_980208:8 |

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

## Function s1_4_choose_next_or_self

Entry: ram:0x980200; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Node { Node *next; unsigned int value; };
Node *choose_next_or_self(Node *p, bool choose_next) {
    return choose_next ? p->next : p;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x980200 | 0 | INT_EQUAL | u_980300:1 | register:0x10:4, 0x1:4 |
| ram:0x980200 | 1 | CBRANCH | — | 0x980203:8, u_980300:1 |
| ram:0x980201 | 0 | COPY | RAX | RCX |
| ram:0x980201 | 1 | BRANCH | — | 0x980204:8 |
| ram:0x980203 | 0 | INT_ADD | u_980308:8 | RCX, 0x0:8 |
| ram:0x980203 | 1 | LOAD | u_980310:8 | 0x1:8, u_980308:8 |
| ram:0x980203 | 2 | COPY | RAX | u_980310:8 |
| ram:0x980203 | 3 | BRANCH | — | 0x980204:8 |
| ram:0x980204 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x980200 … ram:0x980200\nops=2"]
F1_B2["B2\nram:0x980201 … ram:0x980201\nops=2"]
F1_B3["B3\nram:0x980203 … ram:0x980203\nops=4"]
F1_B4["B4\nram:0x980204 … ram:0x980204\nops=1"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 taken / in-slot 0| F1_B3
F1_B1 -->|e3 fallthrough / in-slot 0| F1_B2
F1_B2 -->|e4 unconditional / in-slot 0| F1_B4
F1_B3 -->|e5 unconditional / in-slot 1| F1_B4
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | register:16:4 == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | register:16:4 != 0x1:4 | no |
| e4 | B2 | 0 | B4 | 0 | unconditional | true | no |
| e5 | B3 | 0 | B4 | 1 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V2["V2 SSA output\nRAX"]
F1_V5["V5 SSA output\nRAX"]
F1_V6["V6 local entry\nregister:0x10:4"]
class F1_V6 entryPoint;
F1_V7["V7 constant\n0x1:4\n0x1"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0x980203:8\n0x980203"]
class F1_V8 constantValue;
F1_V9["V9 local entry\nRCX"]
class F1_V9 entryPoint;
F1_V10["V10 constant\n0x980204:8\n0x980204"]
class F1_V10 constantValue;
F1_V11["V11 constant\n0x0:8\n0x0"]
class F1_V11 constantValue;
F1_V12["V12 constant\n0x1:8\n0x1"]
class F1_V12 constantValue;
F1_O1["O1 INT_EQUAL\nB1"]
F1_O2["O2 CBRANCH\nB1"]
F1_O3["O3 COPY\nB2"]
F1_O4["O4 BRANCH\nB2"]
F1_O5["O5 INT_ADD\nB3"]
F1_O6["O6 LOAD\nB3"]
class F1_O6 loadStoreOperation;
F1_O7["O7 COPY\nB3"]
F1_O8["O8 BRANCH\nB3"]
F1_O9["O9 RETURN\nB4"]
F1_V6 -->|input 0| F1_O1
F1_V7 -->|input 1| F1_O1
F1_V8 -->|input 0| F1_O2
F1_O1 -->|writes u_980300:1 / input 1| F1_O2
F1_V9 -->|input 0| F1_O3
F1_O3 -->|writes RAX| F1_V2
F1_V10 -->|input 0| F1_O4
F1_V9 -->|input 0| F1_O5
F1_V11 -->|input 1| F1_O5
F1_V12 -->|input 0| F1_O6
F1_O5 -->|writes u_980308:8 / input 1| F1_O6
F1_O6 -->|writes u_980310:8 / input 0| F1_O7
F1_O7 -->|writes RAX| F1_V5
F1_V10 -->|input 0| F1_O8
F1_V11 -->|input 0| F1_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x980200 + 0 | INT_EQUAL | V6, V7 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x980200 + 1 | CBRANCH | V8, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x980201 + 0 | COPY | V9 | V2 | (true && register:16:4 != 0x1:4) | exact under CFG |
| O4 | B2 | ram:0x980201 + 1 | BRANCH | V10 | — | (true && register:16:4 != 0x1:4) | exact under CFG |
| O5 | B3 | ram:0x980203 + 0 | INT_ADD | V9, V11 | V3 | (true && register:16:4 == 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x980203 + 1 | LOAD | V12, V3 | V4 | (true && register:16:4 == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x980203 + 2 | COPY | V4 | V5 | (true && register:16:4 == 0x1:4) | exact under CFG |
| O8 | B3 | ram:0x980203 + 3 | BRANCH | V10 | — | (true && register:16:4 == 0x1:4) | exact under CFG |
| O9 | B4 | ram:0x980204 + 0 | RETURN | V11 | — | ((true && register:16:4 != 0x1:4) \|\| (true && register:16:4 == 0x1:4)) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_980300:1 | O1 | — |  | yes |
| V2 | SSA output | RAX | O3 | — |  | yes |
| V3 | SSA output | u_980308:8 | O5 | — |  | yes |
| V4 | SSA output | u_980310:8 | O6 | — |  | yes |
| V5 | SSA output | RAX | O7 | — |  | yes |
| V6 | local entry | register:0x10:4 | — | — |  | yes |
| V7 | constant | 0x1:4 | — | 0x1 |  | yes |
| V8 | constant | 0x980203:8 | — | 0x980203 |  | yes |
| V9 | local entry | RCX | — | — |  | yes |
| V10 | constant | 0x980204:8 | — | 0x980204 |  | yes |
| V11 | constant | 0x0:8 | — | 0x0 |  | yes |
| V12 | constant | 0x1:8 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O1 INT_EQUAL input[0] | V6 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O2 CBRANCH input[1] | V1 | u_980300:1 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O5 INT_ADD input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O6 LOAD input[1] | V3 | u_980308:8 |
| RCX (register offset 0x8, 8 bytes) | O7 COPY input[0] | V4 | u_980310:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | must read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O6 | LOAD | V3 | V4 | 8 | none observed | no |

## Function s1_4_child_return_caller

Entry: ram:0x980300; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Node { Node *next; unsigned int value; };
unsigned int inspect_children(Node *root, bool choose_next) {
    Node *child = get_next(root);
    observe(child->value);
    Node *selected = choose_next_or_self(root, choose_next);
    return selected->value;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x980300 | 0 | COPY | RBX | RCX |
| ram:0x980300 | 1 | COPY | RSI | RDX |
| ram:0x980301 | 0 | CALL | — | 0x980100:8 |
| ram:0x980302 | 0 | INT_ADD | u_980400:8 | RAX, 0x8:8 |
| ram:0x980303 | 0 | LOAD | u_980408:4 | 0x1:8, u_980400:8 |
| ram:0x980304 | 0 | COPY | RCX | RBX |
| ram:0x980304 | 1 | COPY | register:0x10:4 | register:0x30:4 |
| ram:0x980305 | 0 | CALL | — | 0x980200:8 |
| ram:0x980306 | 0 | INT_ADD | u_980410:8 | RAX, 0x8:8 |
| ram:0x980307 | 0 | LOAD | u_980418:4 | 0x1:8, u_980410:8 |
| ram:0x980308 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x980300 … ram:0x980301\nops=3"]
F2_B2["B2\nram:0x980302 … ram:0x980305\nops=5"]
F2_B3["B3\nram:0x980306 … ram:0x980308\nops=3"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 unconditional / in-slot 0| F2_B2
F2_B2 -->|e3 unconditional / in-slot 0| F2_B3
class F2_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B2 | 0 | unconditional | true | no |
| e3 | B2 | 0 | B3 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F2_V1["V1 call effect\nRAX"]
F2_V2["V2 call effect\nRBX"]
F2_V3["V3 call effect\nregister:0x30:4"]
F2_V4["V4 call effect\nRAX"]
F2_V5["V5 SSA output\nRBX"]
F2_V6["V6 SSA output\nRSI"]
F2_V8["V8 SSA output\nu_980408:4"]
F2_V9["V9 SSA output\nRCX"]
F2_V10["V10 SSA output\nregister:0x10:4"]
F2_V12["V12 SSA output\nu_980418:4"]
F2_V13["V13 local entry\nRCX"]
class F2_V13 entryPoint;
F2_V14["V14 local entry\nRDX"]
class F2_V14 entryPoint;
F2_V15["V15 constant\n0x980100:8\n0x980100"]
class F2_V15 constantValue;
F2_V16["V16 constant\n0x8:8\n0x8"]
class F2_V16 constantValue;
F2_V17["V17 constant\n0x1:8\n0x1"]
class F2_V17 constantValue;
F2_V18["V18 constant\n0x980200:8\n0x980200"]
class F2_V18 constantValue;
F2_V19["V19 constant\n0x0:8\n0x0"]
class F2_V19 constantValue;
F2_O1["O1 COPY\nB1"]
F2_O2["O2 COPY\nB1"]
F2_O3["O3 CALL\nB1"]
F2_O4["O4 INT_ADD\nB2"]
F2_O5["O5 LOAD\nB2"]
class F2_O5 loadStoreOperation;
F2_O6["O6 COPY\nB2"]
F2_O7["O7 COPY\nB2"]
F2_O8["O8 CALL\nB2"]
F2_O9["O9 INT_ADD\nB3"]
F2_O10["O10 LOAD\nB3"]
class F2_O10 loadStoreOperation;
F2_O11["O11 RETURN\nB3"]
F2_V13 -->|input 0| F2_O1
F2_O1 -->|writes RBX| F2_V5
F2_V14 -->|input 0| F2_O2
F2_O2 -->|writes RSI| F2_V6
F2_V15 -->|input 0| F2_O3
F2_V1 -->|input 0| F2_O4
F2_V16 -->|input 1| F2_O4
F2_V17 -->|input 0| F2_O5
F2_O4 -->|writes u_980400:8 / input 1| F2_O5
F2_O5 -->|writes u_980408:4| F2_V8
F2_V2 -->|input 0| F2_O6
F2_O6 -->|writes RCX| F2_V9
F2_V3 -->|input 0| F2_O7
F2_O7 -->|writes register:0x10:4| F2_V10
F2_V18 -->|input 0| F2_O8
F2_V4 -->|input 0| F2_O9
F2_V16 -->|input 1| F2_O9
F2_V17 -->|input 0| F2_O10
F2_O9 -->|writes u_980410:8 / input 1| F2_O10
F2_O10 -->|writes u_980418:4| F2_V12
F2_V19 -->|input 0| F2_O11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x980300 + 0 | COPY | V13 | V5 | true | exact under CFG |
| O2 | B1 | ram:0x980300 + 1 | COPY | V14 | V6 | true | exact under CFG |
| O3 | B1 | ram:0x980301 + 0 | CALL | V15 | — | true | exact under CFG |
| O4 | B2 | ram:0x980302 + 0 | INT_ADD | V1, V16 | V7 | true | exact under CFG |
| O5 | B2 | ram:0x980303 + 0 | LOAD | V17, V7 | V8 | true | exact under CFG |
| O6 | B2 | ram:0x980304 + 0 | COPY | V2 | V9 | true | exact under CFG |
| O7 | B2 | ram:0x980304 + 1 | COPY | V3 | V10 | true | exact under CFG |
| O8 | B2 | ram:0x980305 + 0 | CALL | V18 | — | true | exact under CFG |
| O9 | B3 | ram:0x980306 + 0 | INT_ADD | V4, V16 | V11 | true | exact under CFG |
| O10 | B3 | ram:0x980307 + 0 | LOAD | V17, V11 | V12 | true | exact under CFG |
| O11 | B3 | ram:0x980308 + 0 | RETURN | V19 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O3 | — |  | yes |
| V2 | call effect | RBX | O3 | — |  | yes |
| V3 | call effect | register:0x30:4 | O3 | — |  | yes |
| V4 | call effect | RAX | O8 | — |  | yes |
| V5 | SSA output | RBX | O1 | — |  | yes |
| V6 | SSA output | RSI | O2 | — |  | yes |
| V7 | SSA output | u_980400:8 | O4 | — |  | yes |
| V8 | SSA output | u_980408:4 | O5 | — |  | yes |
| V9 | SSA output | RCX | O6 | — |  | yes |
| V10 | SSA output | register:0x10:4 | O7 | — |  | yes |
| V11 | SSA output | u_980410:8 | O9 | — |  | yes |
| V12 | SSA output | u_980418:4 | O10 | — |  | yes |
| V13 | local entry | RCX | — | — |  | yes |
| V14 | local entry | RDX | — | — |  | yes |
| V15 | constant | 0x980100:8 | — | 0x980100 |  | yes |
| V16 | constant | 0x8:8 | — | 0x8 |  | yes |
| V17 | constant | 0x1:8 | — | 0x1 |  | yes |
| V18 | constant | 0x980200:8 | — | 0x980200 |  | yes |
| V19 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V13 | RCX (register offset 0x8, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O2 COPY input[0] | V14 | RDX (register offset 0x10, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | must read | Exact tracked range |
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RBX (register offset 0x18, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RSI slice at byte +0 (register offset 0x30, 4 bytes) | proven no | Exact tracked range |
| RSI (register offset 0x30, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| s1_4_child_return_caller@ram:9962240/g:3/call:9962241:0 | 0 | O3 | V15 | 0x980100 | virtual target/effect relation resolved at query time |
| s1_4_child_return_caller@ram:9962240/g:3/call:9962245:0 | 0 | O8 | V18 | 0x980200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O5 | LOAD | V7 | V8 | 4 | none observed | yes |
| M2 | O10 | LOAD | V11 | V12 | 4 | M1 | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: s1_4_choose_next_or_self / V5 SSA output / RAX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **18**; nodes: **15**; edges: **14**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V2(["s1_4_child_return_caller / V2 call effect<br/>RBX<br/>def O3"])
F2_V5(["s1_4_child_return_caller / V5 SSA output<br/>RBX<br/>def O1"])
F2_V9(["s1_4_child_return_caller / V9 SSA output<br/>RCX<br/>def O6"])
F2_V13(["s1_4_child_return_caller / V13 local entry<br/>RCX"])
class F2_V13 entryPoint;
F2_O1["s1_4_child_return_caller / O1 COPY<br/>ram:0x980300<br/>writes RBX<br/>inputs RCX"]
F2_O6["s1_4_child_return_caller / O6 COPY<br/>ram:0x980304<br/>writes RCX<br/>inputs RBX"]
F1_V3(["s1_4_choose_next_or_self / V3 SSA output<br/>u_980308:8<br/>def O5"])
F1_V4(["s1_4_choose_next_or_self / V4 SSA output<br/>u_980310:8<br/>def O6"])
F1_V5(("s1_4_choose_next_or_self / V5 SSA output<br/>RAX<br/>def O7<br/>[TRAVERSAL ORIGIN]"))
class F1_V5 traversalOrigin;
F1_V9(["s1_4_choose_next_or_self / V9 local entry<br/>RCX"])
class F1_V9 entryPoint;
F1_V11(["s1_4_choose_next_or_self / V11 constant<br/>0x0:8<br/>0x0"])
class F1_V11 constantValue;
F1_V12(["s1_4_choose_next_or_self / V12 constant<br/>0x1:8<br/>0x1"])
class F1_V12 constantValue;
F1_O5["s1_4_choose_next_or_self / O5 INT_ADD<br/>ram:0x980203<br/>writes u_980308:8<br/>inputs RCX, 0x0:8"]
F1_O6["s1_4_choose_next_or_self / O6 LOAD<br/>ram:0x980203<br/>writes u_980310:8<br/>inputs 0x1:8, u_980308:8"]
class F1_O6 loadStoreOperation;
F1_O7["s1_4_choose_next_or_self / O7 COPY<br/>ram:0x980203<br/>writes RAX<br/>inputs u_980310:8"]
F2_O6 -->|value / def-use / must| F2_V2
F2_V2 -.->|call effect / return state / may / target&#40;s1_4_get_next@ram:9961728&#41;| F2_V5
F1_V9 -.->|call input / may| F2_V9
F2_O1 -->|value / def-use / must / target&#40;s1_4_get_next@ram:9961728&#41;| F2_V13
F2_V5 -->|value / def-use / must / target&#40;s1_4_get_next@ram:9961728&#41;| F2_O1
F2_V9 -->|value / def-use / must| F2_O6
F1_O6 -->|address / must| F1_V3
F1_O7 -->|value / def-use / must| F1_V4
F1_O5 -->|value / def-use / must| F1_V9
F1_O5 -->|value / def-use / must| F1_V11
F1_O6 -->|value / def-use / must| F1_V12
F1_V3 -->|value / def-use / must| F1_O5
F1_V4 -->|value / def-use / must| F1_O6
F1_V5 -->|value / def-use / must| F1_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V5_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: s1_4_choose_next_or_self / V12 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F1_V12 -.->|incomplete frontier| F1_V5_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V5_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **6**; nodes: **6**; edges: **5**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V4(["s1_4_child_return_caller / V4 call effect<br/>RAX<br/>def O8"])
F2_V11(["s1_4_child_return_caller / V11 SSA output<br/>u_980410:8<br/>def O9"])
F2_V12(["s1_4_child_return_caller / V12 SSA output<br/>u_980418:4<br/>def O10"])
F2_O9["s1_4_child_return_caller / O9 INT_ADD<br/>ram:0x980306<br/>writes u_980410:8<br/>inputs RAX, 0x8:8"]
F2_O10["s1_4_child_return_caller / O10 LOAD<br/>ram:0x980307<br/>writes u_980418:4<br/>inputs 0x1:8, u_980410:8"]
class F2_O10 loadStoreOperation;
F1_V5(("s1_4_choose_next_or_self / V5 SSA output<br/>RAX<br/>def O7<br/>[TRAVERSAL ORIGIN]"))
class F1_V5 traversalOrigin;
F2_V4 -->|value / def-use / must| F2_O9
F2_V11 -->|address / must| F2_O10
F2_O9 -->|value / def-use / must| F2_V11
F2_O10 -->|value / def-use / must| F2_V12
F1_V5 -.->|call effect / return state / may| F2_V4
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: s1_4_choose_next_or_self / V2 SSA output / RAX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **12**; nodes: **9**; edges: **8**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V2(["s1_4_child_return_caller / V2 call effect<br/>RBX<br/>def O3"])
F2_V5(["s1_4_child_return_caller / V5 SSA output<br/>RBX<br/>def O1"])
F2_V9(["s1_4_child_return_caller / V9 SSA output<br/>RCX<br/>def O6"])
F2_V13(["s1_4_child_return_caller / V13 local entry<br/>RCX"])
class F2_V13 entryPoint;
F2_O1["s1_4_child_return_caller / O1 COPY<br/>ram:0x980300<br/>writes RBX<br/>inputs RCX"]
F2_O6["s1_4_child_return_caller / O6 COPY<br/>ram:0x980304<br/>writes RCX<br/>inputs RBX"]
F1_V2(("s1_4_choose_next_or_self / V2 SSA output<br/>RAX<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 traversalOrigin;
F1_V9(["s1_4_choose_next_or_self / V9 local entry<br/>RCX"])
class F1_V9 entryPoint;
F1_O3["s1_4_choose_next_or_self / O3 COPY<br/>ram:0x980201<br/>writes RAX<br/>inputs RCX"]
F2_O6 -->|value / def-use / must| F2_V2
F2_V2 -.->|call effect / return state / may / target&#40;s1_4_get_next@ram:9961728&#41;| F2_V5
F1_V9 -.->|call input / may| F2_V9
F2_O1 -->|value / def-use / must / target&#40;s1_4_get_next@ram:9961728&#41;| F2_V13
F2_V5 -->|value / def-use / must / target&#40;s1_4_get_next@ram:9961728&#41;| F2_O1
F2_V9 -->|value / def-use / must| F2_O6
F1_O3 -->|value / def-use / must| F1_V9
F1_V2 -->|value / def-use / must| F1_O3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: s1_4_child_return_caller / V13 local entry<br/>RCX<br/>guard: unknown<br/>certainty: unknown"}}
F2_V13 -.->|incomplete frontier| F1_V2_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **6**; nodes: **6**; edges: **5**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V4(["s1_4_child_return_caller / V4 call effect<br/>RAX<br/>def O8"])
F2_V11(["s1_4_child_return_caller / V11 SSA output<br/>u_980410:8<br/>def O9"])
F2_V12(["s1_4_child_return_caller / V12 SSA output<br/>u_980418:4<br/>def O10"])
F2_O9["s1_4_child_return_caller / O9 INT_ADD<br/>ram:0x980306<br/>writes u_980410:8<br/>inputs RAX, 0x8:8"]
F2_O10["s1_4_child_return_caller / O10 LOAD<br/>ram:0x980307<br/>writes u_980418:4<br/>inputs 0x1:8, u_980410:8"]
class F2_O10 loadStoreOperation;
F1_V2(("s1_4_choose_next_or_self / V2 SSA output<br/>RAX<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 traversalOrigin;
F2_V4 -->|value / def-use / must| F2_O9
F2_V11 -->|address / must| F2_O10
F2_O9 -->|value / def-use / must| F2_V11
F2_O10 -->|value / def-use / must| F2_V12
F1_V2 -.->|call effect / return state / may| F2_V4
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: s1_4_choose_next_or_self / V5 / RAX / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **2**; transitions: **2**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_N1(["s1_4_choose_next_or_self / V4 SSA output<br/>u_980310:8<br/>def O6<br/>selected bits [0,64&#41;"])
VF0_N0(["s1_4_choose_next_or_self / V5 SSA output<br/>RAX<br/>def O7<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_FRONTIER1(["External or unresolved source frontier"])
VF0_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: s1_4_choose_next_or_self / V5 SSA output<br/>RAX<br/>def O7<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_N0 -->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / guard &#40;true &amp;&amp; register:16:4 == 0x1:4&#41; / witnessed by s1_4_choose_next_or_self / O7 COPY<br/>ram:0x980203<br/>writes RAX<br/>inputs u_980310:8| VF0_N1
VF0_N1 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / guard &#40;true &amp;&amp; register:16:4 == 0x1:4&#41; / witnessed by s1_4_choose_next_or_self / O6 LOAD<br/>ram:0x980203<br/>writes u_980310:8<br/>inputs 0x1:8, u_980308:8| VF0_FRONTIER1
VF0_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF0_STOP0
class VF0_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_FRONTIER1 flowFrontier;
class VF0_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **3**; transitions: **2**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_N2(["s1_4_choose_next_or_self / V5 SSA output<br/>RAX<br/>def O7<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_N0(["s1_4_child_return_caller / V11 SSA output<br/>u_980410:8<br/>def O9<br/>selected bits [0,64&#41;"])
VF0_N1(["s1_4_child_return_caller / V4 call effect<br/>RAX<br/>def O8<br/>selected bits [0,64&#41;"])
VF0_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / may / calls s1_4_child_return_caller@ram:9962240/g:3/call:9962245:0 / witnessed by s1_4_child_return_caller / O9 INT_ADD<br/>ram:0x980306<br/>writes u_980410:8<br/>inputs RAX, 0x8:8| VF0_N0
VF0_N2 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / calls s1_4_child_return_caller@ram:9962240/g:3/call:9962245:0 / witnessed by s1_4_child_return_caller / O8 CALL<br/>ram:0x980305<br/>inputs 0x980200:8| VF0_N1
class VF0_N2 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 2: s1_4_choose_next_or_self / V2 / RAX / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; visited states: **6**; transitions: **6**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_N5(["s1_4_choose_next_or_self / V2 SSA output<br/>RAX<br/>def O3<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_N3(["s1_4_choose_next_or_self / V9 local entry<br/>RCX<br/>selected bits [0,64&#41;"])
VF1_N4(["s1_4_child_return_caller / V13 local entry<br/>RCX<br/>selected bits [0,64&#41;"])
VF1_N1(["s1_4_child_return_caller / V2 call effect<br/>RBX<br/>def O3<br/>selected bits [0,64&#41;"])
VF1_N2(["s1_4_child_return_caller / V5 SSA output<br/>RBX<br/>def O1<br/>selected bits [0,64&#41;"])
VF1_N0(["s1_4_child_return_caller / V9 SSA output<br/>RCX<br/>def O6<br/>selected bits [0,64&#41;"])
VF1_FRONTIER5(["External or unresolved source frontier"])
VF1_STOP0(["Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: s1_4_child_return_caller / V13 local entry<br/>RCX<br/>selected bits: [0,64&#41;<br/>guard: &#40;&#40;true &amp;&amp; register:16:4 != 0x1:4&#41; &amp;&amp; target&#40;s1_4_get_next@ram:9961728&#41;&#41;<br/>call chain: s1_4_child_return_caller@ram:9962240/g:3/call:9962241:0<br/>certainty: unknown"])
VF1_N0 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / may / guard &#40;true &amp;&amp; register:16:4 != 0x1:4&#41; / witnessed by s1_4_child_return_caller / O6 COPY<br/>ram:0x980304<br/>writes RCX<br/>inputs RBX| VF1_N1
VF1_N1 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / guard &#40;&#40;true &amp;&amp; register:16:4 != 0x1:4&#41; &amp;&amp; target&#40;s1_4_get_next@ram:9961728&#41;&#41; / calls s1_4_child_return_caller@ram:9962240/g:3/call:9962241:0 / witnessed by s1_4_child_return_caller / O3 CALL<br/>ram:0x980301<br/>inputs 0x980100:8| VF1_N2
VF1_N3 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / guard &#40;true &amp;&amp; register:16:4 != 0x1:4&#41;| VF1_N0
VF1_N2 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / may / guard &#40;&#40;true &amp;&amp; register:16:4 != 0x1:4&#41; &amp;&amp; target&#40;s1_4_get_next@ram:9961728&#41;&#41; / calls s1_4_child_return_caller@ram:9962240/g:3/call:9962241:0 / witnessed by s1_4_child_return_caller / O1 COPY<br/>ram:0x980300<br/>writes RBX<br/>inputs RCX| VF1_N4
VF1_N5 -->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / guard &#40;true &amp;&amp; register:16:4 != 0x1:4&#41; / witnessed by s1_4_choose_next_or_self / O3 COPY<br/>ram:0x980201<br/>writes RAX<br/>inputs RCX| VF1_N3
VF1_N4 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / role payload / Function-entry value has no matched caller binding in the installed graph set / mapping unresolved / unknown / guard &#40;&#40;true &amp;&amp; register:16:4 != 0x1:4&#41; &amp;&amp; target&#40;s1_4_get_next@ram:9961728&#41;&#41; / calls s1_4_child_return_caller@ram:9962240/g:3/call:9962241:0| VF1_FRONTIER5
VF1_N4 -.->|incomplete frontier / no_caller_for_implicit_entry / unknown| VF1_STOP0
class VF1_N3 entryPoint;
class VF1_N4 entryPoint;
class VF1_N5 valueFlowOrigin;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_FRONTIER5 flowFrontier;
class VF1_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **3**; transitions: **2**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_N2(["s1_4_choose_next_or_self / V2 SSA output<br/>RAX<br/>def O3<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_N0(["s1_4_child_return_caller / V11 SSA output<br/>u_980410:8<br/>def O9<br/>selected bits [0,64&#41;"])
VF1_N1(["s1_4_child_return_caller / V4 call effect<br/>RAX<br/>def O8<br/>selected bits [0,64&#41;"])
VF1_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / may / calls s1_4_child_return_caller@ram:9962240/g:3/call:9962245:0 / witnessed by s1_4_child_return_caller / O9 INT_ADD<br/>ram:0x980306<br/>writes u_980410:8<br/>inputs RAX, 0x8:8| VF1_N0
VF1_N2 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / calls s1_4_child_return_caller@ram:9962240/g:3/call:9962245:0 / witnessed by s1_4_child_return_caller / O8 CALL<br/>ram:0x980305<br/>inputs 0x980200:8| VF1_N1
class VF1_N2 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

