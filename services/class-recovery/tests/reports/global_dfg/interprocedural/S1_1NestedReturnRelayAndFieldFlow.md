# Global DFG Integration Report: S1_1NestedReturnRelayAndFieldFlow

One RCX object is read, returned through two call-only relay functions, written by the top caller, and read again by the user. The report exposes matched call/return movement and keeps the three field access provenance sites separate.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["fx_relay_leaf<br/>ram:0x851300"])
CALL_F1(["fx_relay_middle<br/>ram:0x851200"])
CALL_F2(["fx_relay_top<br/>ram:0x851100"])
CALL_F3(["fx_relay_user<br/>ram:0x851000"])
CALL_F1 -->|O1 at ram:0x851200 / direct| CALL_F0
CALL_F2 -->|O1 at ram:0x851100 / direct| CALL_F1
CALL_F3 -->|O1 at ram:0x851000 / direct| CALL_F2
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-8176771a580a1f004fc27247fdfe6aadf365d4024dee2db06d7064ac29246518` (epoch 1) pinned to Global DFG target revision 4. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| fx_relay_leaf | none | no | none |
| fx_relay_middle | none | no | none |
| fx_relay_top | none | no | none |
| fx_relay_user | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| fx_relay_leaf | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| fx_relay_middle | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| fx_relay_top | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| fx_relay_user | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| fx_relay_leaf | ram:0x851300 | 1 | 4 | 7 | 0 | 1 | yes |
| fx_relay_middle | ram:0x851200 | 2 | 2 | 2 | 1 | 0 | yes |
| fx_relay_top | ram:0x851100 | 2 | 4 | 7 | 1 | 1 | yes |
| fx_relay_user | ram:0x851000 | 2 | 4 | 7 | 1 | 1 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| fx_relay_middle@ram:8720896/g:2/call:8720896:0 | fx_relay_leaf | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |

## Function fx_relay_leaf

Entry: ram:0x851300; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_RelayThing { unsigned long long id; unsigned int flags; unsigned int padding; unsigned long long energy; unsigned long long last_tick; };
fx_RelayThing *fx_relay_leaf(fx_RelayThing *p) { observe64(read64((addr)p + 0x10)); return p; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x851300 | 0 | INT_ADD | u_851400:8 | RCX, 0x10:8 |
| ram:0x851301 | 0 | LOAD | u_851408:8 | 0x1:8, u_851400:8 |
| ram:0x851302 | 0 | COPY | RAX | RCX |
| ram:0x851303 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x851300 … ram:0x851303\nops=4"]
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
F0_V2["V2 SSA output\nu_851408:8"]
F0_V3["V3 SSA output\nRAX"]
F0_V4["V4 local entry\nRCX"]
class F0_V4 entryPoint;
F0_V5["V5 constant\n0x10:8\n0x10"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x1:8\n0x1"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x0:8\n0x0"]
class F0_V7 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 COPY\nB1"]
F0_O4["O4 RETURN\nB1"]
F0_V4 -->|input 0| F0_O1
F0_V5 -->|input 1| F0_O1
F0_V6 -->|input 0| F0_O2
F0_O1 -->|writes u_851400:8 / input 1| F0_O2
F0_O2 -->|writes u_851408:8| F0_V2
F0_V4 -->|input 0| F0_O3
F0_O3 -->|writes RAX| F0_V3
F0_V7 -->|input 0| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x851300 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x851301 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x851302 + 0 | COPY | V4 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x851303 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_851400:8 | O1 | — |  | yes |
| V2 | SSA output | u_851408:8 | O2 | — |  | yes |
| V3 | SSA output | RAX | O3 | — |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_851400:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V4 | RCX (register offset 0x8, 8 bytes) |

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

## Function fx_relay_middle

Entry: ram:0x851200; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
fx_RelayThing *fx_relay_middle(fx_RelayThing *p) { return fx_relay_leaf(p); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x851200 | 0 | CALL | — | 0x851300:8 |
| ram:0x851201 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x851200 … ram:0x851200\nops=1"]
F1_B2["B2\nram:0x851201 … ram:0x851201\nops=1"]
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
F1_V1["V1 constant\n0x851300:8\n0x851300"]
class F1_V1 constantValue;
F1_V2["V2 constant\n0x0:8\n0x0"]
class F1_V2 constantValue;
F1_O1["O1 CALL\nB1"]
F1_O2["O2 RETURN\nB2"]
F1_V1 -->|input 0| F1_O1
F1_V2 -->|input 0| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x851200 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x851201 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x851300:8 | — | 0x851300 |  | yes |
| V2 | constant | 0x0:8 | — | 0x0 |  | yes |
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

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| fx_relay_middle@ram:8720896/g:2/call:8720896:0 | 0 | O1 | V1 | 0x851300 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function fx_relay_top

Entry: ram:0x851100; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
fx_RelayThing *fx_relay_top(fx_RelayThing *p) { fx_RelayThing *r = fx_relay_middle(p); write64((addr)r + 0x18, 0x777); return r; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x851100 | 0 | CALL | — | 0x851200:8 |
| ram:0x851101 | 0 | INT_ADD | u_851200:8 | RAX, 0x18:8 |
| ram:0x851102 | 0 | STORE | — | 0x1:8, u_851200:8, 0x777:8 |
| ram:0x851103 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x851100 … ram:0x851100\nops=1"]
F2_B2["B2\nram:0x851101 … ram:0x851103\nops=3"]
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
F2_V1["V1 call effect\nRAX"]
F2_V3["V3 constant\n0x851200:8\n0x851200"]
class F2_V3 constantValue;
F2_V4["V4 constant\n0x18:8\n0x18"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0x1:8\n0x1"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x777:8\n0x777"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0x0:8\n0x0"]
class F2_V7 constantValue;
F2_O1["O1 CALL\nB1"]
F2_O2["O2 INT_ADD\nB2"]
F2_O3["O3 STORE\nB2"]
class F2_O3 loadStoreOperation;
F2_O4["O4 RETURN\nB2"]
F2_V3 -->|input 0| F2_O1
F2_V1 -->|input 0| F2_O2
F2_V4 -->|input 1| F2_O2
F2_V5 -->|input 0| F2_O3
F2_O2 -->|writes u_851200:8 / input 1| F2_O3
F2_V6 -->|input 2| F2_O3
F2_V7 -->|input 0| F2_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x851100 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x851101 + 0 | INT_ADD | V1, V4 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x851102 + 0 | STORE | V5, V2, V6 | — | true | exact under CFG |
| O4 | B2 | ram:0x851103 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_851200:8 | O2 | — |  | yes |
| V3 | constant | 0x851200:8 | — | 0x851200 |  | yes |
| V4 | constant | 0x18:8 | — | 0x18 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x777:8 | — | 0x777 |  | yes |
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
| fx_relay_top@ram:8720640/g:3/call:8720640:0 | 0 | O1 | V3 | 0x851200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V2 | V6 | 8 | none observed | yes |

## Function fx_relay_user

Entry: ram:0x851000; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void fx_relay_user(fx_RelayThing *p) { fx_RelayThing *q = fx_relay_top(p); observe32(read32((addr)q + 0x08)); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x851000 | 0 | CALL | — | 0x851100:8 |
| ram:0x851001 | 0 | INT_ADD | u_851100:8 | RAX, 0x8:8 |
| ram:0x851002 | 0 | LOAD | u_851108:4 | 0x1:8, u_851100:8 |
| ram:0x851003 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0x851000 … ram:0x851000\nops=1"]
F3_B2["B2\nram:0x851001 … ram:0x851003\nops=3"]
F3_ENTRY -->|entry e1| F3_B1
F3_B1 -->|e2 unconditional / in-slot 0| F3_B2
class F3_ENTRY entryPoint;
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
F3_V1["V1 call effect\nRAX"]
F3_V3["V3 SSA output\nu_851108:4"]
F3_V4["V4 constant\n0x851100:8\n0x851100"]
class F3_V4 constantValue;
F3_V5["V5 constant\n0x8:8\n0x8"]
class F3_V5 constantValue;
F3_V6["V6 constant\n0x1:8\n0x1"]
class F3_V6 constantValue;
F3_V7["V7 constant\n0x0:8\n0x0"]
class F3_V7 constantValue;
F3_O1["O1 CALL\nB1"]
F3_O2["O2 INT_ADD\nB2"]
F3_O3["O3 LOAD\nB2"]
class F3_O3 loadStoreOperation;
F3_O4["O4 RETURN\nB2"]
F3_V4 -->|input 0| F3_O1
F3_V1 -->|input 0| F3_O2
F3_V5 -->|input 1| F3_O2
F3_V6 -->|input 0| F3_O3
F3_O2 -->|writes u_851100:8 / input 1| F3_O3
F3_O3 -->|writes u_851108:4| F3_V3
F3_V7 -->|input 0| F3_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x851000 + 0 | CALL | V4 | — | true | exact under CFG |
| O2 | B2 | ram:0x851001 + 0 | INT_ADD | V1, V5 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x851002 + 0 | LOAD | V6, V2 | V3 | true | exact under CFG |
| O4 | B2 | ram:0x851003 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_851100:8 | O2 | — |  | yes |
| V3 | SSA output | u_851108:4 | O3 | — |  | yes |
| V4 | constant | 0x851100:8 | — | 0x851100 |  | yes |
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
| fx_relay_user@ram:8720384/g:4/call:8720384:0 | 0 | O1 | V4 | 0x851100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | LOAD | V2 | V3 | 4 | none observed | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: fx_relay_user / V1 call effect / RAX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **9**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(["fx_relay_leaf / V3 SSA output<br/>RAX<br/>def O3"])
F0_V4(["fx_relay_leaf / V4 local entry<br/>RCX"])
class F0_V4 entryPoint;
F0_O3["fx_relay_leaf / O3 COPY<br/>ram:0x851302<br/>writes RAX<br/>inputs RCX"]
F1_O1["fx_relay_middle / O1 CALL<br/>ram:0x851200<br/>inputs 0x851300:8"]
F2_O1["fx_relay_top / O1 CALL<br/>ram:0x851100<br/>inputs 0x851200:8"]
F3_V1(("fx_relay_user / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F3_V1 traversalOrigin;
F3_O1["fx_relay_user / O1 CALL<br/>ram:0x851000<br/>inputs 0x851100:8"]
F1_O1 -.->|call effect / return state / may / &#40;target&#40;fx_relay_top@ram:8720640&#41; &amp;&amp; target&#40;fx_relay_middle@ram:8720896&#41; &amp;&amp; target&#40;fx_relay_leaf@ram:8721152&#41;&#41;| F0_V3
F0_O3 -->|value / def-use / must / &#40;target&#40;fx_relay_top@ram:8720640&#41; &amp;&amp; target&#40;fx_relay_middle@ram:8720896&#41; &amp;&amp; target&#40;fx_relay_leaf@ram:8721152&#41;&#41; / call chain fx_relay_user@ram:8720384/g:4/call:8720384:0 -&gt; fx_relay_top@ram:8720640/g:3/call:8720640:0 -&gt; fx_relay_middle@ram:8720896/g:2/call:8720896:0| F0_V4
F0_V3 -->|value / def-use / must / &#40;target&#40;fx_relay_top@ram:8720640&#41; &amp;&amp; target&#40;fx_relay_middle@ram:8720896&#41; &amp;&amp; target&#40;fx_relay_leaf@ram:8721152&#41;&#41; / call chain fx_relay_user@ram:8720384/g:4/call:8720384:0 -&gt; fx_relay_top@ram:8720640/g:3/call:8720640:0 -&gt; fx_relay_middle@ram:8720896/g:2/call:8720896:0| F0_O3
F0_V4 -.->|call input / may / &#40;target&#40;fx_relay_top@ram:8720640&#41; &amp;&amp; target&#40;fx_relay_middle@ram:8720896&#41; &amp;&amp; target&#40;fx_relay_leaf@ram:8721152&#41;&#41; / call chain fx_relay_user@ram:8720384/g:4/call:8720384:0 -&gt; fx_relay_top@ram:8720640/g:3/call:8720640:0| F1_O1
F2_O1 -.->|call effect / return state / may / &#40;target&#40;fx_relay_top@ram:8720640&#41; &amp;&amp; target&#40;fx_relay_middle@ram:8720896&#41; &amp;&amp; target&#40;fx_relay_leaf@ram:8721152&#41;&#41;| F1_O1
F1_O1 -.->|call input / may / &#40;target&#40;fx_relay_top@ram:8720640&#41; &amp;&amp; target&#40;fx_relay_middle@ram:8720896&#41; &amp;&amp; target&#40;fx_relay_leaf@ram:8721152&#41;&#41; / call chain fx_relay_user@ram:8720384/g:4/call:8720384:0| F2_O1
F3_O1 -.->|call effect / return state / may / &#40;target&#40;fx_relay_top@ram:8720640&#41; &amp;&amp; target&#40;fx_relay_middle@ram:8720896&#41; &amp;&amp; target&#40;fx_relay_leaf@ram:8721152&#41;&#41;| F2_O1
F2_O1 -.->|call input / may / &#40;target&#40;fx_relay_top@ram:8720640&#41; &amp;&amp; target&#40;fx_relay_middle@ram:8720896&#41; &amp;&amp; target&#40;fx_relay_leaf@ram:8721152&#41;&#41;| F3_O1
F3_V1 -.->|call effect / return state / may / &#40;target&#40;fx_relay_top@ram:8720640&#41; &amp;&amp; target&#40;fx_relay_middle@ram:8720896&#41; &amp;&amp; target&#40;fx_relay_leaf@ram:8721152&#41;&#41;| F3_O1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F3_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: fx_relay_user / O1 CALL<br/>ram:0x851000<br/>inputs 0x851100:8<br/>guard: unknown<br/>certainty: unknown"}}
F3_O1 -.->|incomplete frontier| F3_V1_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F3_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V1(("fx_relay_user / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F3_V1 traversalOrigin;
F3_V2(["fx_relay_user / V2 SSA output<br/>u_851100:8<br/>def O2"])
F3_V3(["fx_relay_user / V3 SSA output<br/>u_851108:4<br/>def O3"])
F3_O2["fx_relay_user / O2 INT_ADD<br/>ram:0x851001<br/>writes u_851100:8<br/>inputs RAX, 0x8:8"]
F3_O3["fx_relay_user / O3 LOAD<br/>ram:0x851002<br/>writes u_851108:4<br/>inputs 0x1:8, u_851100:8"]
class F3_O3 loadStoreOperation;
F3_V1 -->|value / def-use / must| F3_O2
F3_V2 -->|address / must| F3_O3
F3_O2 -->|value / def-use / must| F3_V2
F3_O3 -->|value / def-use / must| F3_V3
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: fx_relay_user / V1 / RAX / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `call_boundary_value_unmaterialized`; visited states: **3**; transitions: **3**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_N1(["fx_relay_leaf / V3 SSA output<br/>RAX<br/>def O3<br/>selected bits [0,64&#41;"])
VF0_N2(["fx_relay_leaf / V4 local entry<br/>RCX<br/>selected bits [0,64&#41;"])
VF0_N0(["fx_relay_user / V1 call effect<br/>RAX<br/>def O1<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_FRONTIER2(["External or unresolved source frontier"])
VF0_STOP0(["Traversal frontier<br/>reason: call_boundary_value_unmaterialized<br/>node: fx_relay_user / V1 call effect<br/>RAX<br/>def O1<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_N0 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / guard &#40;target&#40;fx_relay_top@ram:8720640&#41; &amp;&amp; target&#40;fx_relay_middle@ram:8720896&#41; &amp;&amp; target&#40;fx_relay_leaf@ram:8721152&#41;&#41; / calls fx_relay_user@ram:8720384/g:4/call:8720384:0 -&gt; fx_relay_top@ram:8720640/g:3/call:8720640:0 -&gt; fx_relay_middle@ram:8720896/g:2/call:8720896:0 / witnessed by fx_relay_user / O1 CALL<br/>ram:0x851000<br/>inputs 0x851100:8, fx_relay_top / O1 CALL<br/>ram:0x851100<br/>inputs 0x851200:8, fx_relay_middle / O1 CALL<br/>ram:0x851200<br/>inputs 0x851300:8| VF0_N1
VF0_N1 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / may / guard &#40;target&#40;fx_relay_top@ram:8720640&#41; &amp;&amp; target&#40;fx_relay_middle@ram:8720896&#41; &amp;&amp; target&#40;fx_relay_leaf@ram:8721152&#41;&#41; / calls fx_relay_user@ram:8720384/g:4/call:8720384:0 -&gt; fx_relay_top@ram:8720640/g:3/call:8720640:0 -&gt; fx_relay_middle@ram:8720896/g:2/call:8720896:0 / witnessed by fx_relay_leaf / O3 COPY<br/>ram:0x851302<br/>writes RAX<br/>inputs RCX| VF0_N2
VF0_N2 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / CALL / role payload / CALL relay reached an implicit caller value with no persistent SSA node / mapping unresolved / unknown / guard &#40;target&#40;fx_relay_top@ram:8720640&#41; &amp;&amp; target&#40;fx_relay_middle@ram:8720896&#41; &amp;&amp; target&#40;fx_relay_leaf@ram:8721152&#41;&#41; / calls fx_relay_user@ram:8720384/g:4/call:8720384:0 -&gt; fx_relay_top@ram:8720640/g:3/call:8720640:0 -&gt; fx_relay_middle@ram:8720896/g:2/call:8720896:0 / witnessed by fx_relay_user / O1 CALL<br/>ram:0x851000<br/>inputs 0x851100:8, fx_relay_middle / O1 CALL<br/>ram:0x851200<br/>inputs 0x851300:8, fx_relay_top / O1 CALL<br/>ram:0x851100<br/>inputs 0x851200:8| VF0_FRONTIER2
VF0_N0 -.->|incomplete frontier / call_boundary_value_unmaterialized / unknown| VF0_STOP0
class VF0_N0 valueFlowOrigin;
class VF0_N2 entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_FRONTIER2 flowFrontier;
class VF0_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **2**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_N1(["fx_relay_user / V1 call effect<br/>RAX<br/>def O1<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_N0(["fx_relay_user / V2 SSA output<br/>u_851100:8<br/>def O2<br/>selected bits [0,64&#41;"])
VF0_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by fx_relay_user / O2 INT_ADD<br/>ram:0x851001<br/>writes u_851100:8<br/>inputs RAX, 0x8:8| VF0_N0
class VF0_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

