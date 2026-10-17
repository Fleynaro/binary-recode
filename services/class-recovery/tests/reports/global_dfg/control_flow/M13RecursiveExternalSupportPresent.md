# Global DFG Integration Report: M13RecursiveExternalSupportPresent

One external function injects a concrete object pointer into an A-to-B-to-C-to-A call component. The report shows the seed edge separately from the three recursive transfers.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["recursive_external_support<br/>ram:0x928000"])
CALL_F1(["recursive_member_A<br/>ram:0x928100"])
CALL_F2(["recursive_member_B<br/>ram:0x928200"])
CALL_F3(["recursive_member_C<br/>ram:0x928300"])
CALL_F0 -->|O2 at ram:0x928000 / direct| CALL_F1
CALL_F1 -->|O3 at ram:0x928100 / direct| CALL_F2
CALL_F2 -->|O3 at ram:0x928200 / direct| CALL_F3
CALL_F3 -->|O3 at ram:0x928300 / direct| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-44bea2ad902420ca1350612b4a23c49549951071375bbf5a2150efdbc6914906` (epoch 1) pinned to Global DFG target revision 4. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| recursive_external_support | none | no | none |
| recursive_member_A | none | no | none |
| recursive_member_B | none | no | none |
| recursive_member_C | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| recursive_external_support | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| recursive_member_A | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| recursive_member_B | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| recursive_member_C | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| recursive_external_support | ram:0x928000 | 1 | 3 | 4 | 1 | 0 | yes |
| recursive_member_A | ram:0x928100 | 1 | 4 | 7 | 1 | 1 | yes |
| recursive_member_B | ram:0x928200 | 1 | 4 | 7 | 1 | 1 | yes |
| recursive_member_C | ram:0x928300 | 1 | 4 | 7 | 1 | 1 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| recursive_external_support@ram:9601024/g:1/call:9601024:1 | recursive_member_A | `RCX` | No direct callee LOAD supplied | recursive_external_support SSA output V1 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| recursive_member_A@ram:9601280/g:2/call:9601280:2 | recursive_member_B | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| recursive_member_B@ram:9601536/g:3/call:9601536:2 | recursive_member_C | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| recursive_member_C@ram:9601792/g:4/call:9601792:2 | recursive_member_A | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |

## Function recursive_external_support

Entry: ram:0x928000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void seed_component(Token *token) { recursive_member_A(token); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x928000 | 0 | COPY | RCX | 0xa12000:8 |
| ram:0x928000 | 1 | CALL | — | 0x928100:8 |
| ram:0x928000 | 2 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x928000 … ram:0x928000\nops=3"]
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
F0_V1["V1 SSA output\nRCX"]
F0_V2["V2 constant\n0xa12000:8\n0xa12000"]
class F0_V2 constantValue;
F0_V3["V3 constant\n0x928100:8\n0x928100"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0x0:8\n0x0"]
class F0_V4 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 CALL\nB1"]
F0_O3["O3 RETURN\nB1"]
F0_V2 -->|input 0| F0_O1
F0_O1 -->|writes RCX| F0_V1
F0_V3 -->|input 0| F0_O2
F0_V4 -->|input 0| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x928000 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x928000 + 1 | CALL | V3 | — | true | exact under CFG |
| O3 | B1 | ram:0x928000 + 2 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RCX | O1 | — |  | yes |
| V2 | constant | 0xa12000:8 | — | 0xa12000 |  | yes |
| V3 | constant | 0x928100:8 | — | 0x928100 |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| recursive_external_support@ram:9601024/g:1/call:9601024:1 | 0 | O2 | V3 | 0x928100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function recursive_member_A

Entry: ram:0x928100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void recursive_member_A(Token *token) { (void)token->field_0x20; recursive_member_B(token); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x928100 | 0 | INT_ADD | u_928200:8 | RCX, 0x20:8 |
| ram:0x928100 | 1 | LOAD | u_928208:4 | 0x1:8, u_928200:8 |
| ram:0x928100 | 2 | CALL | — | 0x928200:8 |
| ram:0x928100 | 3 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x928100 … ram:0x928100\nops=4"]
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
F1_V2["V2 SSA output\nu_928208:4"]
F1_V3["V3 local entry\nRCX"]
class F1_V3 entryPoint;
F1_V4["V4 constant\n0x20:8\n0x20"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x1:8\n0x1"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x928200:8\n0x928200"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x0:8\n0x0"]
class F1_V7 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 CALL\nB1"]
F1_O4["O4 RETURN\nB1"]
F1_V3 -->|input 0| F1_O1
F1_V4 -->|input 1| F1_O1
F1_V5 -->|input 0| F1_O2
F1_O1 -->|writes u_928200:8 / input 1| F1_O2
F1_O2 -->|writes u_928208:4| F1_V2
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
| O1 | B1 | ram:0x928100 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x928100 + 1 | LOAD | V5, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x928100 + 2 | CALL | V6 | — | true | exact under CFG |
| O4 | B1 | ram:0x928100 + 3 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_928200:8 | O1 | — |  | yes |
| V2 | SSA output | u_928208:4 | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x20:8 | — | 0x20 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x928200:8 | — | 0x928200 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_928200:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| recursive_member_A@ram:9601280/g:2/call:9601280:2 | 0 | O3 | V6 | 0x928200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function recursive_member_B

Entry: ram:0x928200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void recursive_member_B(Token *token) { (void)token->field_0x28; recursive_member_C(token); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x928200 | 0 | INT_ADD | u_928300:8 | RCX, 0x28:8 |
| ram:0x928200 | 1 | LOAD | u_928308:4 | 0x1:8, u_928300:8 |
| ram:0x928200 | 2 | CALL | — | 0x928300:8 |
| ram:0x928200 | 3 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x928200 … ram:0x928200\nops=4"]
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
F2_V2["V2 SSA output\nu_928308:4"]
F2_V3["V3 local entry\nRCX"]
class F2_V3 entryPoint;
F2_V4["V4 constant\n0x28:8\n0x28"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0x1:8\n0x1"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x928300:8\n0x928300"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0x0:8\n0x0"]
class F2_V7 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 CALL\nB1"]
F2_O4["O4 RETURN\nB1"]
F2_V3 -->|input 0| F2_O1
F2_V4 -->|input 1| F2_O1
F2_V5 -->|input 0| F2_O2
F2_O1 -->|writes u_928300:8 / input 1| F2_O2
F2_O2 -->|writes u_928308:4| F2_V2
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
| O1 | B1 | ram:0x928200 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x928200 + 1 | LOAD | V5, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x928200 + 2 | CALL | V6 | — | true | exact under CFG |
| O4 | B1 | ram:0x928200 + 3 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_928300:8 | O1 | — |  | yes |
| V2 | SSA output | u_928308:4 | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x28:8 | — | 0x28 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x928300:8 | — | 0x928300 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_928300:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| recursive_member_B@ram:9601536/g:3/call:9601536:2 | 0 | O3 | V6 | 0x928300 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function recursive_member_C

Entry: ram:0x928300; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void recursive_member_C(Token *token) { (void)token->field_0x30; recursive_member_A(token); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x928300 | 0 | INT_ADD | u_928400:8 | RCX, 0x30:8 |
| ram:0x928300 | 1 | LOAD | u_928408:4 | 0x1:8, u_928400:8 |
| ram:0x928300 | 2 | CALL | — | 0x928100:8 |
| ram:0x928300 | 3 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0x928300 … ram:0x928300\nops=4"]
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
F3_V2["V2 SSA output\nu_928408:4"]
F3_V3["V3 local entry\nRCX"]
class F3_V3 entryPoint;
F3_V4["V4 constant\n0x30:8\n0x30"]
class F3_V4 constantValue;
F3_V5["V5 constant\n0x1:8\n0x1"]
class F3_V5 constantValue;
F3_V6["V6 constant\n0x928100:8\n0x928100"]
class F3_V6 constantValue;
F3_V7["V7 constant\n0x0:8\n0x0"]
class F3_V7 constantValue;
F3_O1["O1 INT_ADD\nB1"]
F3_O2["O2 LOAD\nB1"]
class F3_O2 loadStoreOperation;
F3_O3["O3 CALL\nB1"]
F3_O4["O4 RETURN\nB1"]
F3_V3 -->|input 0| F3_O1
F3_V4 -->|input 1| F3_O1
F3_V5 -->|input 0| F3_O2
F3_O1 -->|writes u_928400:8 / input 1| F3_O2
F3_O2 -->|writes u_928408:4| F3_V2
F3_V6 -->|input 0| F3_O3
F3_V7 -->|input 0| F3_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x928300 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x928300 + 1 | LOAD | V5, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x928300 + 2 | CALL | V6 | — | true | exact under CFG |
| O4 | B1 | ram:0x928300 + 3 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_928400:8 | O1 | — |  | yes |
| V2 | SSA output | u_928408:4 | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x30:8 | — | 0x30 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x928100:8 | — | 0x928100 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_928400:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| recursive_member_C@ram:9601792/g:4/call:9601792:2 | 0 | O3 | V6 | 0x928100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: recursive_member_A / V3 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `call_depth_budget`; traversed states: **19**; nodes: **6**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["recursive_external_support / V1 SSA output<br/>RCX<br/>def O1"])
F0_V2(["recursive_external_support / V2 constant<br/>0xa12000:8<br/>0xa12000"])
class F0_V2 constantValue;
F0_O1["recursive_external_support / O1 COPY<br/>ram:0x928000<br/>writes RCX<br/>inputs 0xa12000:8"]
F1_V3(("recursive_member_A / V3 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V3 entryPointOrigin;
F2_V3(["recursive_member_B / V3 local entry<br/>RCX"])
class F2_V3 entryPoint;
F3_V3(["recursive_member_C / V3 local entry<br/>RCX"])
class F3_V3 entryPoint;
F1_V3 -.->|call input / may| F0_V1
F0_O1 -->|value / def-use / must| F0_V2
F0_V1 -->|value / def-use / must| F0_O1
F2_V3 -.->|call input / may| F1_V3
F3_V3 -.->|call input / may| F2_V3
F1_V3 -.->|call input / may| F3_V3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_budget<br/>node: recursive_external_support / V2 constant<br/>0xa12000:8<br/>0xa12000<br/>guard: unknown<br/>certainty: unknown"}}
F0_V2 -.->|incomplete frontier| F1_V3_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `call_depth_budget`; traversed states: **54**; nodes: **15**; edges: **44**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["recursive_member_A / V1 SSA output<br/>u_928200:8<br/>def O1"])
F1_V2(["recursive_member_A / V2 SSA output<br/>u_928208:4<br/>def O2"])
F1_V3(("recursive_member_A / V3 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V3 entryPointOrigin;
F1_O1["recursive_member_A / O1 INT_ADD<br/>ram:0x928100<br/>writes u_928200:8<br/>inputs RCX, 0x20:8"]
F1_O2["recursive_member_A / O2 LOAD<br/>ram:0x928100<br/>writes u_928208:4<br/>inputs 0x1:8, u_928200:8"]
class F1_O2 loadStoreOperation;
F2_V1(["recursive_member_B / V1 SSA output<br/>u_928300:8<br/>def O1"])
F2_V2(["recursive_member_B / V2 SSA output<br/>u_928308:4<br/>def O2"])
F2_V3(["recursive_member_B / V3 local entry<br/>RCX"])
class F2_V3 entryPoint;
F2_O1["recursive_member_B / O1 INT_ADD<br/>ram:0x928200<br/>writes u_928300:8<br/>inputs RCX, 0x28:8"]
F2_O2["recursive_member_B / O2 LOAD<br/>ram:0x928200<br/>writes u_928308:4<br/>inputs 0x1:8, u_928300:8"]
class F2_O2 loadStoreOperation;
F3_V1(["recursive_member_C / V1 SSA output<br/>u_928400:8<br/>def O1"])
F3_V2(["recursive_member_C / V2 SSA output<br/>u_928408:4<br/>def O2"])
F3_V3(["recursive_member_C / V3 local entry<br/>RCX"])
class F3_V3 entryPoint;
F3_O1["recursive_member_C / O1 INT_ADD<br/>ram:0x928300<br/>writes u_928400:8<br/>inputs RCX, 0x30:8"]
F3_O2["recursive_member_C / O2 LOAD<br/>ram:0x928300<br/>writes u_928408:4<br/>inputs 0x1:8, u_928400:8"]
class F3_O2 loadStoreOperation;
F1_V1 -->|address / must| F1_O2
F1_V1 -->|address / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2| F1_O2
F1_V1 -->|address / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2| F1_O2
F1_V3 -->|value / def-use / must| F1_O1
F1_V3 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2| F1_O1
F1_V3 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2| F1_O1
F1_V3 -.->|call input / may / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2| F2_V3
F1_V3 -.->|call input / may / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2| F2_V3
F1_V3 -.->|call input / may / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2| F2_V3
F1_O1 -->|value / def-use / must| F1_V1
F1_O1 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2| F1_V1
F1_O1 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2| F1_V1
F1_O2 -->|value / def-use / must| F1_V2
F1_O2 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2| F1_V2
F1_O2 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2| F1_V2
F2_V1 -->|address / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2| F2_O2
F2_V1 -->|address / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2| F2_O2
F2_V1 -->|address / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2| F2_O2
F2_V3 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2| F2_O1
F2_V3 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2| F2_O1
F2_V3 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2| F2_O1
F2_V3 -.->|call input / may / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2| F3_V3
F2_V3 -.->|call input / may / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2| F3_V3
F2_V3 -.->|call input / may / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2| F3_V3
F2_O1 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2| F2_V1
F2_O1 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2| F2_V1
F2_O1 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2| F2_V1
F2_O2 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2| F2_V2
F2_O2 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2| F2_V2
F2_O2 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2| F2_V2
F3_V1 -->|address / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2| F3_O2
F3_V1 -->|address / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2| F3_O2
F3_V1 -->|address / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2| F3_O2
F3_V3 -.->|call input / may / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2| F1_V3
F3_V3 -.->|call input / may / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2| F1_V3
F3_V3 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2| F3_O1
F3_V3 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2| F3_O1
F3_V3 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2| F3_O1
F3_O1 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2| F3_V1
F3_O1 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2| F3_V1
F3_O1 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2| F3_V1
F3_O2 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2| F3_V2
F3_O2 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2| F3_V2
F3_O2 -->|value / def-use / must / call chain recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2 -&gt; recursive_member_C@ram:9601792/g:4/call:9601792:2 -&gt; recursive_member_A@ram:9601280/g:2/call:9601280:2 -&gt; recursive_member_B@ram:9601536/g:3/call:9601536:2| F3_V2
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
F1_V3_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_budget<br/>node: recursive_member_A / V2 SSA output<br/>u_928208:4<br/>def O2<br/>guard: unknown<br/>certainty: unknown"}}
F1_V2 -.->|incomplete frontier| F1_V3_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V3_FORWARD_FRONTIER_0 traversalFrontier;
```

