# Global DFG Integration Report: TenThousandFunctionRelayUsesIterativePointerTransfer

A 10,000-function direct-call chain carries one Win64 RCX object pointer to a leaf field read. The model must preserve every adjacent ABI binding, propagate the pointer interpretation to the root without host recursion, and retain the leaf's +0x10 four-byte field.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["relay_0<br/>ram:0xa00000"])
CALL_F1(["relay_5000<br/>ram:0xa13880"])
CALL_F2(["relay_9999<br/>ram:0xa270f0"])
CALL_OUTSIDE_F0_C0["Direct target outside this report<br/>0xa00010"]
CALL_F0 -->|O2 at ram:0xa00001 / direct| CALL_OUTSIDE_F0_C0
CALL_OUTSIDE_F1_C0["Direct target outside this report<br/>0xa13890"]
CALL_F1 -->|O2 at ram:0xa13881 / direct| CALL_OUTSIDE_F1_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_OUTSIDE_F0_C0 externalTarget;
class CALL_OUTSIDE_F1_C0 externalTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-cb964fa3fb316df39cc3ace42394247c689670a609fa997c428ef394b316f84d` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| relay_0 | none | no | none |
| relay_5000 | none | no | none |
| relay_9999 | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| relay_0 | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| relay_5000 | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| relay_9999 | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| relay_0 | ram:0xa00000 | 2 | 3 | 4 | 1 | 0 | yes |
| relay_5000 | ram:0xa13880 | 2 | 3 | 4 | 1 | 0 | yes |
| relay_9999 | ram:0xa270f0 | 1 | 4 | 7 | 0 | 1 | yes |

## Query observations

- The model relation scan forms a complete 9,999-edge call-argument chain; the raw resolver independently checks the root edge maps the child's RCX formal to the root's real local-entry value.
- Dedicated 10,000-function forward traversal: states=40005, nodes=30004, edges=30003, interned call contexts=9999, deepest exact route=9999 call sites; the leaf LOAD is reached. The overall result is correctly marked partial because separate caller-saved return-state expansion reaches call_depth_or_cycle.

## Function relay_0

Entry: ram:0xa00000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
// First function: the incoming RCX pointer is forwarded by the direct call.
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa00000 | 0 | COPY | u_a00100:8 | RCX |
| ram:0xa00001 | 0 | CALL | — | 0xa00010:8 |
| ram:0xa00002 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa00000 … ram:0xa00001\nops=2"]
F0_B2["B2\nram:0xa00002 … ram:0xa00002\nops=1"]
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
F0_V1["V1 SSA output\nu_a00100:8"]
F0_V2["V2 local entry\nRCX"]
class F0_V2 entryPoint;
F0_V3["V3 constant\n0xa00010:8\n0xa00010"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0x0:8\n0x0"]
class F0_V4 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 CALL\nB1"]
F0_O3["O3 RETURN\nB2"]
F0_V2 -->|input 0| F0_O1
F0_O1 -->|writes u_a00100:8| F0_V1
F0_V3 -->|input 0| F0_O2
F0_V4 -->|input 0| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa00000 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa00001 + 0 | CALL | V3 | — | true | exact under CFG |
| O3 | B2 | ram:0xa00002 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a00100:8 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0xa00010:8 | — | 0xa00010 |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V2 | RCX (register offset 0x8, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| relay_0@ram:10485760/g:1/call:10485761:0 | 0 | O2 | V3 | 0xa00010 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function relay_5000

Entry: ram:0xa13880; local graph revision: 5001; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
// Middle function: no local pointer copy interrupts the call relay.
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa13880 | 0 | COPY | u_a13980:8 | RCX |
| ram:0xa13881 | 0 | CALL | — | 0xa13890:8 |
| ram:0xa13882 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xa13880 … ram:0xa13881\nops=2"]
F1_B2["B2\nram:0xa13882 … ram:0xa13882\nops=1"]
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
F1_V1["V1 SSA output\nu_a13980:8"]
F1_V2["V2 local entry\nRCX"]
class F1_V2 entryPoint;
F1_V3["V3 constant\n0xa13890:8\n0xa13890"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x0:8\n0x0"]
class F1_V4 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 CALL\nB1"]
F1_O3["O3 RETURN\nB2"]
F1_V2 -->|input 0| F1_O1
F1_O1 -->|writes u_a13980:8| F1_V1
F1_V3 -->|input 0| F1_O2
F1_V4 -->|input 0| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa13880 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa13881 + 0 | CALL | V3 | — | true | exact under CFG |
| O3 | B2 | ram:0xa13882 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a13980:8 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0xa13890:8 | — | 0xa13890 |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V2 | RCX (register offset 0x8, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| relay_5000@ram:10565760/g:5001/call:10565761:0 | 0 | O2 | V3 | 0xa13890 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function relay_9999

Entry: ram:0xa270f0; local graph revision: 10000; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
// Leaf function: read the four-byte field at receiver offset +0x10.
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa270f0 | 0 | INT_ADD | u_a271f0:8 | RCX, 0x10:8 |
| ram:0xa270f0 | 1 | LOAD | u_a271f8:4 | 0x1:8, u_a271f0:8 |
| ram:0xa270f0 | 2 | COPY | register:0x0:4 | u_a271f8:4 |
| ram:0xa270f0 | 3 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xa270f0 … ram:0xa270f0\nops=4"]
F2_ENTRY -->|entry e1| F2_B1
class F2_ENTRY entryPoint;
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
F2_V3["V3 SSA output\nregister:0x0:4"]
F2_V4["V4 local entry\nRCX"]
class F2_V4 entryPoint;
F2_V5["V5 constant\n0x10:8\n0x10"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x1:8\n0x1"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0x0:8\n0x0"]
class F2_V7 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 COPY\nB1"]
F2_O4["O4 RETURN\nB1"]
F2_V4 -->|input 0| F2_O1
F2_V5 -->|input 1| F2_O1
F2_V6 -->|input 0| F2_O2
F2_O1 -->|writes u_a271f0:8 / input 1| F2_O2
F2_O2 -->|writes u_a271f8:4 / input 0| F2_O3
F2_O3 -->|writes register:0x0:4| F2_V3
F2_V7 -->|input 0| F2_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa270f0 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa270f0 + 1 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa270f0 + 2 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xa270f0 + 3 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a271f0:8 | O1 | — |  | yes |
| V2 | SSA output | u_a271f8:4 | O2 | — |  | yes |
| V3 | SSA output | register:0x0:4 | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x10:8 | — | 0x10 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_a271f0:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_a271f8:4 |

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


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: relay_0 / V2 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("relay_0 / V2 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: relay_0 / V2 local entry<br/>RCX<br/>guard: unknown<br/>certainty: unknown"}}
F0_V2 -.->|incomplete frontier| F0_V2_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `call_depth_budget`; traversed states: **35**; nodes: **27**; edges: **26**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["relay_0 / V1 SSA output<br/>u_a00100:8<br/>def O1"])
F0_V2(("relay_0 / V2 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 entryPointOrigin;
F0_O1["relay_0 / O1 COPY<br/>ram:0xa00000<br/>writes u_a00100:8<br/>inputs RCX"]
External_relay_1_V1_R2(["relay_1 / value V1 / graph revision 2"])
External_relay_1_V2_R2(["relay_1 / value V2 / graph revision 2"])
External_relay_1_O1_R2["relay_1 / operation O1 / graph revision 2"]
External_relay_2_V1_R3(["relay_2 / value V1 / graph revision 3"])
External_relay_2_V2_R3(["relay_2 / value V2 / graph revision 3"])
External_relay_2_O1_R3["relay_2 / operation O1 / graph revision 3"]
External_relay_3_V1_R4(["relay_3 / value V1 / graph revision 4"])
External_relay_3_V2_R4(["relay_3 / value V2 / graph revision 4"])
External_relay_3_O1_R4["relay_3 / operation O1 / graph revision 4"]
External_relay_4_V1_R5(["relay_4 / value V1 / graph revision 5"])
External_relay_4_V2_R5(["relay_4 / value V2 / graph revision 5"])
External_relay_4_O1_R5["relay_4 / operation O1 / graph revision 5"]
External_relay_5_V1_R6(["relay_5 / value V1 / graph revision 6"])
External_relay_5_V2_R6(["relay_5 / value V2 / graph revision 6"])
External_relay_5_O1_R6["relay_5 / operation O1 / graph revision 6"]
External_relay_6_V1_R7(["relay_6 / value V1 / graph revision 7"])
External_relay_6_V2_R7(["relay_6 / value V2 / graph revision 7"])
External_relay_6_O1_R7["relay_6 / operation O1 / graph revision 7"]
External_relay_7_V1_R8(["relay_7 / value V1 / graph revision 8"])
External_relay_7_V2_R8(["relay_7 / value V2 / graph revision 8"])
External_relay_7_O1_R8["relay_7 / operation O1 / graph revision 8"]
External_relay_8_V1_R9(["relay_8 / value V1 / graph revision 9"])
External_relay_8_V2_R9(["relay_8 / value V2 / graph revision 9"])
External_relay_8_O1_R9["relay_8 / operation O1 / graph revision 9"]
F0_V2 -->|value / def-use / must| F0_O1
F0_V2 -.->|call input / may / call chain relay_0@ram:10485760/g:1/call:10485761:0| External_relay_1_V2_R2
F0_O1 -->|value / def-use / must| F0_V1
External_relay_1_V2_R2 -->|value / def-use / must / call chain relay_0@ram:10485760/g:1/call:10485761:0| External_relay_1_O1_R2
External_relay_1_V2_R2 -.->|call input / may / call chain relay_0@ram:10485760/g:1/call:10485761:0 -&gt; relay_1@ram:10485776/g:2/call:10485777:0| External_relay_2_V2_R3
External_relay_1_O1_R2 -->|value / def-use / must / call chain relay_0@ram:10485760/g:1/call:10485761:0| External_relay_1_V1_R2
External_relay_2_V2_R3 -->|value / def-use / must / call chain relay_0@ram:10485760/g:1/call:10485761:0 -&gt; relay_1@ram:10485776/g:2/call:10485777:0| External_relay_2_O1_R3
External_relay_2_V2_R3 -.->|call input / may / call chain relay_0@ram:10485760/g:1/call:10485761:0 -&gt; relay_1@ram:10485776/g:2/call:10485777:0 -&gt; relay_2@ram:10485792/g:3/call:10485793:0| External_relay_3_V2_R4
External_relay_2_O1_R3 -->|value / def-use / must / call chain relay_0@ram:10485760/g:1/call:10485761:0 -&gt; relay_1@ram:10485776/g:2/call:10485777:0| External_relay_2_V1_R3
External_relay_3_V2_R4 -->|value / def-use / must / call chain relay_0@ram:10485760/g:1/call:10485761:0 -&gt; relay_1@ram:10485776/g:2/call:10485777:0 -&gt; relay_2@ram:10485792/g:3/call:10485793:0| External_relay_3_O1_R4
External_relay_3_V2_R4 -.->|call input / may / call chain relay_0@ram:10485760/g:1/call:10485761:0 -&gt; relay_1@ram:10485776/g:2/call:10485777:0 -&gt; relay_2@ram:10485792/g:3/call:10485793:0 -&gt; relay_3@ram:10485808/g:4/call:10485809:0| External_relay_4_V2_R5
External_relay_3_O1_R4 -->|value / def-use / must / call chain relay_0@ram:10485760/g:1/call:10485761:0 -&gt; relay_1@ram:10485776/g:2/call:10485777:0 -&gt; relay_2@ram:10485792/g:3/call:10485793:0| External_relay_3_V1_R4
External_relay_4_V2_R5 -->|value / def-use / must / call chain relay_0@ram:10485760/g:1/call:10485761:0 -&gt; relay_1@ram:10485776/g:2/call:10485777:0 -&gt; relay_2@ram:10485792/g:3/call:10485793:0 -&gt; relay_3@ram:10485808/g:4/call:10485809:0| External_relay_4_O1_R5
External_relay_4_V2_R5 -.->|call input / may / call chain relay_0@ram:10485760/g:1/call:10485761:0 -&gt; relay_1@ram:10485776/g:2/call:10485777:0 -&gt; relay_2@ram:10485792/g:3/call:10485793:0 -&gt; relay_3@ram:10485808/g:4/call:10485809:0 -&gt; relay_4@ram:10485824/g:5/call:10485825:0| External_relay_5_V2_R6
External_relay_4_O1_R5 -->|value / def-use / must / call chain relay_0@ram:10485760/g:1/call:10485761:0 -&gt; relay_1@ram:10485776/g:2/call:10485777:0 -&gt; relay_2@ram:10485792/g:3/call:10485793:0 -&gt; relay_3@ram:10485808/g:4/call:10485809:0| External_relay_4_V1_R5
External_relay_5_V2_R6 -->|value / def-use / must / call chain relay_0@ram:10485760/g:1/call:10485761:0 -&gt; relay_1@ram:10485776/g:2/call:10485777:0 -&gt; relay_2@ram:10485792/g:3/call:10485793:0 -&gt; relay_3@ram:10485808/g:4/call:10485809:0 -&gt; relay_4@ram:10485824/g:5/call:10485825:0| External_relay_5_O1_R6
External_relay_5_V2_R6 -.->|call input / may / call chain relay_0@ram:10485760/g:1/call:10485761:0 -&gt; relay_1@ram:10485776/g:2/call:10485777:0 -&gt; relay_2@ram:10485792/g:3/call:10485793:0 -&gt; relay_3@ram:10485808/g:4/call:10485809:0 -&gt; relay_4@ram:10485824/g:5/call:10485825:0 -&gt; relay_5@ram:10485840/g:6/call:10485841:0| External_relay_6_V2_R7
External_relay_5_O1_R6 -->|value / def-use / must / call chain relay_0@ram:10485760/g:1/call:10485761:0 -&gt; relay_1@ram:10485776/g:2/call:10485777:0 -&gt; relay_2@ram:10485792/g:3/call:10485793:0 -&gt; relay_3@ram:10485808/g:4/call:10485809:0 -&gt; relay_4@ram:10485824/g:5/call:10485825:0| External_relay_5_V1_R6
External_relay_6_V2_R7 -->|value / def-use / must / call chain relay_0@ram:10485760/g:1/call:10485761:0 -&gt; relay_1@ram:10485776/g:2/call:10485777:0 -&gt; relay_2@ram:10485792/g:3/call:10485793:0 -&gt; relay_3@ram:10485808/g:4/call:10485809:0 -&gt; relay_4@ram:10485824/g:5/call:10485825:0 -&gt; relay_5@ram:10485840/g:6/call:10485841:0| External_relay_6_O1_R7
External_relay_6_V2_R7 -.->|call input / may / call chain relay_0@ram:10485760/g:1/call:10485761:0 -&gt; relay_1@ram:10485776/g:2/call:10485777:0 -&gt; relay_2@ram:10485792/g:3/call:10485793:0 -&gt; relay_3@ram:10485808/g:4/call:10485809:0 -&gt; relay_4@ram:10485824/g:5/call:10485825:0 -&gt; relay_5@ram:10485840/g:6/call:10485841:0 -&gt; relay_6@ram:10485856/g:7/call:10485857:0| External_relay_7_V2_R8
External_relay_6_O1_R7 -->|value / def-use / must / call chain relay_0@ram:10485760/g:1/call:10485761:0 -&gt; relay_1@ram:10485776/g:2/call:10485777:0 -&gt; relay_2@ram:10485792/g:3/call:10485793:0 -&gt; relay_3@ram:10485808/g:4/call:10485809:0 -&gt; relay_4@ram:10485824/g:5/call:10485825:0 -&gt; relay_5@ram:10485840/g:6/call:10485841:0| External_relay_6_V1_R7
External_relay_7_V2_R8 -->|value / def-use / must / call chain relay_0@ram:10485760/g:1/call:10485761:0 -&gt; relay_1@ram:10485776/g:2/call:10485777:0 -&gt; relay_2@ram:10485792/g:3/call:10485793:0 -&gt; relay_3@ram:10485808/g:4/call:10485809:0 -&gt; relay_4@ram:10485824/g:5/call:10485825:0 -&gt; relay_5@ram:10485840/g:6/call:10485841:0 -&gt; relay_6@ram:10485856/g:7/call:10485857:0| External_relay_7_O1_R8
External_relay_7_V2_R8 -.->|call input / may / call chain relay_0@ram:10485760/g:1/call:10485761:0 -&gt; relay_1@ram:10485776/g:2/call:10485777:0 -&gt; relay_2@ram:10485792/g:3/call:10485793:0 -&gt; relay_3@ram:10485808/g:4/call:10485809:0 -&gt; relay_4@ram:10485824/g:5/call:10485825:0 -&gt; relay_5@ram:10485840/g:6/call:10485841:0 -&gt; relay_6@ram:10485856/g:7/call:10485857:0 -&gt; relay_7@ram:10485872/g:8/call:10485873:0| External_relay_8_V2_R9
External_relay_7_O1_R8 -->|value / def-use / must / call chain relay_0@ram:10485760/g:1/call:10485761:0 -&gt; relay_1@ram:10485776/g:2/call:10485777:0 -&gt; relay_2@ram:10485792/g:3/call:10485793:0 -&gt; relay_3@ram:10485808/g:4/call:10485809:0 -&gt; relay_4@ram:10485824/g:5/call:10485825:0 -&gt; relay_5@ram:10485840/g:6/call:10485841:0 -&gt; relay_6@ram:10485856/g:7/call:10485857:0| External_relay_7_V1_R8
External_relay_8_V2_R9 -->|value / def-use / must / call chain relay_0@ram:10485760/g:1/call:10485761:0 -&gt; relay_1@ram:10485776/g:2/call:10485777:0 -&gt; relay_2@ram:10485792/g:3/call:10485793:0 -&gt; relay_3@ram:10485808/g:4/call:10485809:0 -&gt; relay_4@ram:10485824/g:5/call:10485825:0 -&gt; relay_5@ram:10485840/g:6/call:10485841:0 -&gt; relay_6@ram:10485856/g:7/call:10485857:0 -&gt; relay_7@ram:10485872/g:8/call:10485873:0| External_relay_8_O1_R9
External_relay_8_O1_R9 -->|value / def-use / must / call chain relay_0@ram:10485760/g:1/call:10485761:0 -&gt; relay_1@ram:10485776/g:2/call:10485777:0 -&gt; relay_2@ram:10485792/g:3/call:10485793:0 -&gt; relay_3@ram:10485808/g:4/call:10485809:0 -&gt; relay_4@ram:10485824/g:5/call:10485825:0 -&gt; relay_5@ram:10485840/g:6/call:10485841:0 -&gt; relay_6@ram:10485856/g:7/call:10485857:0 -&gt; relay_7@ram:10485872/g:8/call:10485873:0| External_relay_8_V1_R9
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_budget<br/>node: relay_0 / V1 SSA output<br/>u_a00100:8<br/>def O1<br/>guard: unknown<br/>certainty: unknown"}}
F0_V1 -.->|incomplete frontier| F0_V2_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_FORWARD_FRONTIER_0 traversalFrontier;
```

