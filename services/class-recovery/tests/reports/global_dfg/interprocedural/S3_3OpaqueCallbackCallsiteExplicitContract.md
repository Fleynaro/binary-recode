# Global DFG Integration Report: S3_3OpaqueCallbackCallsiteExplicitContract

A provider installs one explicit relation between the first registry call and one later event dispatch. The semantic graph records the captured context and event argument as separate hypothesis-strength edges.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["opaque_callback_registry_registration_machine<br/>ram:0xf61000"])
CALL_F1(["opaque_event_dispatch_machine<br/>ram:0xf62000"])
CALL_F2(["registered_callback_machine<br/>ram:0xf63000"])
CALL_OUTSIDE_F0_C0["Direct target outside this report<br/>0xf71000"]
CALL_F0 -->|O5 at ram:0xf61004 / direct| CALL_OUTSIDE_F0_C0
CALL_OUTSIDE_F0_C1["Direct target outside this report<br/>0xf71000"]
CALL_F0 -->|O8 at ram:0xf61007 / direct| CALL_OUTSIDE_F0_C1
CALL_OUTSIDE_F1_C0["Direct target outside this report<br/>0xf72000"]
CALL_F1 -->|O2 at ram:0xf62001 / direct| CALL_OUTSIDE_F1_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_OUTSIDE_F0_C0 externalTarget;
class CALL_OUTSIDE_F0_C1 externalTarget;
class CALL_OUTSIDE_F1_C0 externalTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v16-db4d61f82d025901ab93b8d7b3bad818f07176bc7e4b00d82c7a00fb1d1c431e` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| opaque_callback_registry_registration_machine | none | no | none |
| opaque_event_dispatch_machine | none | no | none |
| registered_callback_machine | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| opaque_callback_registry_registration_machine | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| opaque_event_dispatch_machine | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| registered_callback_machine | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| opaque_callback_registry_registration_machine | ram:0xf61000 | 3 | 9 | 11 | 2 | 0 | yes |
| opaque_event_dispatch_machine | ram:0xf62000 | 2 | 3 | 4 | 1 | 0 | yes |
| registered_callback_machine | ram:0xf63000 | 3 | 6 | 10 | 0 | 1 | yes |

## Query observations

No interprocedural query was required for this report.


## Function opaque_callback_registry_registration_machine

Entry: ram:0xf61000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_CallbackUser { unsigned long long id; unsigned long long payload; };
void fx_register_callback(fx_CallbackUser *p, fx_CallbackUser *q) {
    external_register(fx_registered_callback, p);
    external_register(fx_registered_callback, q);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xf61000 | 0 | COPY | u_f61100:8 | RCX |
| ram:0xf61001 | 0 | COPY | u_f61108:8 | RDX |
| ram:0xf61002 | 0 | COPY | RCX | 0xf63000:8 |
| ram:0xf61003 | 0 | COPY | RDX | u_f61100:8 |
| ram:0xf61004 | 0 | CALL | — | 0xf71000:8 |
| ram:0xf61005 | 0 | COPY | RCX | 0xf63000:8 |
| ram:0xf61006 | 0 | COPY | RDX | u_f61108:8 |
| ram:0xf61007 | 0 | CALL | — | 0xf71000:8 |
| ram:0xf61008 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xf61000 … ram:0xf61004\nops=5"]
F0_B2["B2\nram:0xf61005 … ram:0xf61007\nops=3"]
F0_B3["B3\nram:0xf61008 … ram:0xf61008\nops=1"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 unconditional / in-slot 0| F0_B2
F0_B2 -->|e3 unconditional / in-slot 0| F0_B3
class F0_ENTRY entryPoint;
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
F0_V3["V3 SSA output\nRCX"]
F0_V4["V4 SSA output\nRDX"]
F0_V5["V5 SSA output\nRCX"]
F0_V6["V6 SSA output\nRDX"]
F0_V7["V7 local entry\nRCX"]
class F0_V7 entryPoint;
F0_V8["V8 local entry\nRDX"]
class F0_V8 entryPoint;
F0_V9["V9 constant\n0xf63000:8\n0xf63000"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0xf71000:8\n0xf71000"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x0:8\n0x0"]
class F0_V11 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 COPY\nB1"]
F0_O3["O3 COPY\nB1"]
F0_O4["O4 COPY\nB1"]
F0_O5["O5 CALL\nB1"]
F0_O6["O6 COPY\nB2"]
F0_O7["O7 COPY\nB2"]
F0_O8["O8 CALL\nB2"]
F0_O9["O9 RETURN\nB3"]
F0_V7 -->|input 0| F0_O1
F0_V8 -->|input 0| F0_O2
F0_V9 -->|input 0| F0_O3
F0_O3 -->|writes RCX| F0_V3
F0_O1 -->|writes u_f61100:8 / input 0| F0_O4
F0_O4 -->|writes RDX| F0_V4
F0_V10 -->|input 0| F0_O5
F0_V9 -->|input 0| F0_O6
F0_O6 -->|writes RCX| F0_V5
F0_O2 -->|writes u_f61108:8 / input 0| F0_O7
F0_O7 -->|writes RDX| F0_V6
F0_V10 -->|input 0| F0_O8
F0_V11 -->|input 0| F0_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xf61000 + 0 | COPY | V7 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xf61001 + 0 | COPY | V8 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xf61002 + 0 | COPY | V9 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xf61003 + 0 | COPY | V1 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xf61004 + 0 | CALL | V10 | — | true | exact under CFG |
| O6 | B2 | ram:0xf61005 + 0 | COPY | V9 | V5 | true | exact under CFG |
| O7 | B2 | ram:0xf61006 + 0 | COPY | V2 | V6 | true | exact under CFG |
| O8 | B2 | ram:0xf61007 + 0 | CALL | V10 | — | true | exact under CFG |
| O9 | B3 | ram:0xf61008 + 0 | RETURN | V11 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_f61100:8 | O1 | — |  | yes |
| V2 | SSA output | u_f61108:8 | O2 | — |  | yes |
| V3 | SSA output | RCX | O3 | — |  | yes |
| V4 | SSA output | RDX | O4 | — |  | yes |
| V5 | SSA output | RCX | O6 | — |  | yes |
| V6 | SSA output | RDX | O7 | — |  | yes |
| V7 | local entry | RCX | — | — |  | yes |
| V8 | local entry | RDX | — | — |  | yes |
| V9 | constant | 0xf63000:8 | — | 0xf63000 |  | yes |
| V10 | constant | 0xf71000:8 | — | 0xf71000 |  | yes |
| V11 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O2 COPY input[0] | V8 | RDX (register offset 0x10, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 COPY input[0] | V1 | u_f61100:8 |
| RDX (register offset 0x10, 8 bytes) | O7 COPY input[0] | V2 | u_f61108:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| opaque_callback_registry_registration_machine@ram:16125952/g:1/call:16125956:0 | 0 | O5 | V10 | 0xf71000 | virtual target/effect relation resolved at query time |
| opaque_callback_registry_registration_machine@ram:16125952/g:1/call:16125959:0 | 0 | O8 | V10 | 0xf71000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function opaque_event_dispatch_machine

Entry: ram:0xf62000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void fx_dispatch_external_event(unsigned int event) {
    external_dispatch(event); // May invoke a registered callback later.
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xf62000 | 0 | COPY | u_f62080:4 | register:0x8:4 |
| ram:0xf62001 | 0 | CALL | — | 0xf72000:8 |
| ram:0xf62002 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xf62000 … ram:0xf62001\nops=2"]
F1_B2["B2\nram:0xf62002 … ram:0xf62002\nops=1"]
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
F1_V1["V1 SSA output\nu_f62080:4"]
F1_V2["V2 local entry\nregister:0x8:4"]
class F1_V2 entryPoint;
F1_V3["V3 constant\n0xf72000:8\n0xf72000"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x0:8\n0x0"]
class F1_V4 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 CALL\nB1"]
F1_O3["O3 RETURN\nB2"]
F1_V2 -->|input 0| F1_O1
F1_O1 -->|writes u_f62080:4| F1_V1
F1_V3 -->|input 0| F1_O2
F1_V4 -->|input 0| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xf62000 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xf62001 + 0 | CALL | V3 | — | true | exact under CFG |
| O3 | B2 | ram:0xf62002 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_f62080:4 | O1 | — |  | yes |
| V2 | local entry | register:0x8:4 | — | — |  | yes |
| V3 | constant | 0xf72000:8 | — | 0xf72000 |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX slice at byte +0 (register offset 0x8, 4 bytes) | O1 COPY input[0] | V2 | RCX slice at byte +0 (register offset 0x8, 4 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX slice at byte +0 (register offset 0x8, 4 bytes) | must read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| opaque_event_dispatch_machine@ram:16130048/g:2/call:16130049:0 | 0 | O2 | V3 | 0xf72000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function registered_callback_machine

Entry: ram:0xf63000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_CallbackUser { unsigned long long id; unsigned long long payload; };
void fx_registered_callback(fx_CallbackUser *context, unsigned int event) {
    if (event == 1) observe64(context->payload);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xf63000 | 0 | INT_EQUAL | u_f63100:1 | register:0x10:4, 0x1:4 |
| ram:0xf63000 | 1 | CBRANCH | — | 0xf63003:8, u_f63100:1 |
| ram:0xf63001 | 0 | RETURN | — | 0x0:8 |
| ram:0xf63003 | 0 | INT_ADD | u_f63108:8 | RCX, 0x8:8 |
| ram:0xf63003 | 1 | LOAD | u_f63110:8 | 0x1:8, u_f63108:8 |
| ram:0xf63003 | 2 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xf63000 … ram:0xf63000\nops=2"]
F2_B2["B2\nram:0xf63001 … ram:0xf63001\nops=1"]
F2_B3["B3\nram:0xf63003 … ram:0xf63003\nops=3"]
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
| e2 | B1 | 0 | B3 | 0 | taken | register:16:4 == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | register:16:4 != 0x1:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F2_V3["V3 SSA output\nu_f63110:8"]
F2_V4["V4 local entry\nregister:0x10:4"]
class F2_V4 entryPoint;
F2_V5["V5 constant\n0x1:4\n0x1"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0xf63003:8\n0xf63003"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0x0:8\n0x0"]
class F2_V7 constantValue;
F2_V8["V8 local entry\nRCX"]
class F2_V8 entryPoint;
F2_V9["V9 constant\n0x8:8\n0x8"]
class F2_V9 constantValue;
F2_V10["V10 constant\n0x1:8\n0x1"]
class F2_V10 constantValue;
F2_O1["O1 INT_EQUAL\nB1"]
F2_O2["O2 CBRANCH\nB1"]
F2_O3["O3 RETURN\nB2"]
F2_O4["O4 INT_ADD\nB3"]
F2_O5["O5 LOAD\nB3"]
class F2_O5 loadStoreOperation;
F2_O6["O6 RETURN\nB3"]
F2_V4 -->|input 0| F2_O1
F2_V5 -->|input 1| F2_O1
F2_V6 -->|input 0| F2_O2
F2_O1 -->|writes u_f63100:1 / input 1| F2_O2
F2_V7 -->|input 0| F2_O3
F2_V8 -->|input 0| F2_O4
F2_V9 -->|input 1| F2_O4
F2_V10 -->|input 0| F2_O5
F2_O4 -->|writes u_f63108:8 / input 1| F2_O5
F2_O5 -->|writes u_f63110:8| F2_V3
F2_V7 -->|input 0| F2_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xf63000 + 0 | INT_EQUAL | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xf63000 + 1 | CBRANCH | V6, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0xf63001 + 0 | RETURN | V7 | — | (true && register:16:4 != 0x1:4) | exact under CFG |
| O4 | B3 | ram:0xf63003 + 0 | INT_ADD | V8, V9 | V2 | (true && register:16:4 == 0x1:4) | exact under CFG |
| O5 | B3 | ram:0xf63003 + 1 | LOAD | V10, V2 | V3 | (true && register:16:4 == 0x1:4) | exact under CFG |
| O6 | B3 | ram:0xf63003 + 2 | RETURN | V7 | — | (true && register:16:4 == 0x1:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_f63100:1 | O1 | — |  | yes |
| V2 | SSA output | u_f63108:8 | O4 | — |  | yes |
| V3 | SSA output | u_f63110:8 | O5 | — |  | yes |
| V4 | local entry | register:0x10:4 | — | — |  | yes |
| V5 | constant | 0x1:4 | — | 0x1 |  | yes |
| V6 | constant | 0xf63003:8 | — | 0xf63003 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x8:8 | — | 0x8 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O1 INT_EQUAL input[0] | V4 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O2 CBRANCH input[1] | V1 | u_f63100:1 |
| RCX (register offset 0x8, 8 bytes) | O4 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O5 LOAD input[1] | V2 | u_f63108:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | may read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | must read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O5 | LOAD | V2 | V3 | 8 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: opaque_callback_registry_registration_machine / V1 SSA output / u_f61100:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **4**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("opaque_callback_registry_registration_machine / V1 SSA output<br/>u_f61100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V7(["opaque_callback_registry_registration_machine / V7 local entry<br/>RCX"])
class F0_V7 entryPoint;
F0_O1["opaque_callback_registry_registration_machine / O1 COPY<br/>ram:0xf61000<br/>writes u_f61100:8<br/>inputs RCX"]
F0_O1 -->|value / def-use / must| F0_V7
F0_V1 -->|value / def-use / must| F0_O1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("opaque_callback_registry_registration_machine / V1 SSA output<br/>u_f61100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V4(["opaque_callback_registry_registration_machine / V4 SSA output<br/>RDX<br/>def O4"])
F0_O4["opaque_callback_registry_registration_machine / O4 COPY<br/>ram:0xf61003<br/>writes RDX<br/>inputs u_f61100:8"]
F0_V1 -->|value / def-use / must| F0_O4
F0_O4 -->|value / def-use / must| F0_V4
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_FORWARD_FRONTIER_0 traversalFrontier;
```

