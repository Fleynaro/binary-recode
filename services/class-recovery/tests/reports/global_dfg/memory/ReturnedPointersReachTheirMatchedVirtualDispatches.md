# Global DFG Integration Report: ReturnedPointersReachTheirMatchedVirtualDispatches

Two static callsites pass distinct object addresses through one pointer-return bridge. Each exact RAX call effect is retained across the other call and then selects its own image-backed vptr, slot, and indirect method target. The raw graph report includes both return origins so cross-return contamination is visible.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["return_virtual_receiver<br/>ram:0xd94000"])
CALL_F1(["vehicle_virtual_update<br/>ram:0xd94100"])
CALL_F2(["ped_virtual_update<br/>ram:0xd94200"])
CALL_F3(["dispatch_returned_receivers<br/>ram:0xd94300"])
CALL_F3 -->|O2 at ram:0xd94301 / direct| CALL_F0
CALL_F3 -->|O5 at ram:0xd94304 / direct| CALL_F0
CALL_F3 -->|O12 at ram:0xd9430b / listed candidate| CALL_F1
CALL_UNKNOWN_F3_C2{{"Residual target/effect unknown"}}
CALL_F3 -.->|O12 at ram:0xd9430b / residual unknown| CALL_UNKNOWN_F3_C2
CALL_F3 -->|O18 at ram:0xd94311 / listed candidate| CALL_F2
CALL_UNKNOWN_F3_C3{{"Residual target/effect unknown"}}
CALL_F3 -.->|O18 at ram:0xd94311 / residual unknown| CALL_UNKNOWN_F3_C3
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_UNKNOWN_F3_C2 unresolvedTarget;
class CALL_UNKNOWN_F3_C3 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-9e13a52c4bc4cda282c8af10b7304b700733525d4a757d77052f30fd79b3ca61` (epoch 1) pinned to Global DFG target revision 6. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| return_virtual_receiver | none | no | none |
| vehicle_virtual_update | none | no | none |
| ped_virtual_update | none | no | none |
| dispatch_returned_receivers | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| return_virtual_receiver | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| vehicle_virtual_update | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| ped_virtual_update | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| dispatch_returned_receivers | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| return_virtual_receiver | ram:0xd94000 | 1 | 2 | 3 | 0 | 0 | yes |
| vehicle_virtual_update | ram:0xd94100 | 1 | 4 | 7 | 0 | 1 | yes |
| ped_virtual_update | ram:0xd94200 | 1 | 4 | 7 | 0 | 1 | yes |
| dispatch_returned_receivers | ram:0xd94300 | 5 | 19 | 24 | 4 | 4 | yes |

## Query observations

- The vptr relocation for 0x8b0000 selects the vehicle table; the relocation for 0x8b0100 selects the ped table. Each table's +0x08 slot independently supplies one method address. Open CALLIND candidates are published back to Global DFG before the refreshed report model is captured.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| dispatch_returned_receivers@ram:14238464/g:4/call:14238465:0 | return_virtual_receiver | `RCX` | No direct callee LOAD supplied | dispatch_returned_receivers SSA output V5 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| dispatch_returned_receivers@ram:14238464/g:4/call:14238468:0 | return_virtual_receiver | `RCX` | No direct callee LOAD supplied | dispatch_returned_receivers SSA output V7 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| dispatch_returned_receivers@ram:14238464/g:4/call:14238475:0 | vehicle_virtual_update | `RCX` | No direct callee LOAD supplied | dispatch_returned_receivers SSA output V9 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| dispatch_returned_receivers@ram:14238464/g:4/call:14238481:0 | ped_virtual_update | `RCX` | No direct callee LOAD supplied | dispatch_returned_receivers SSA output V14 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function return_virtual_receiver

Entry: ram:0xd94000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
template <class T> T *return_virtual_receiver(T *value) {
    return value;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd94000 | 0 | COPY | RAX | RCX |
| ram:0xd94001 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd94000 … ram:0xd94001\nops=2"]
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
F0_V1["V1 SSA output\nRAX"]
F0_V2["V2 local entry\nRCX"]
class F0_V2 entryPoint;
F0_V3["V3 constant\n0x0:8\n0x0"]
class F0_V3 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 RETURN\nB1"]
F0_V2 -->|input 0| F0_O1
F0_O1 -->|writes RAX| F0_V1
F0_V3 -->|input 0| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd94000 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd94001 + 0 | RETURN | V3 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function vehicle_virtual_update

Entry: ram:0xd94100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_VehicleImage { void **vptr; unsigned long long marker; unsigned long long vehicle_payload; };
unsigned long long vehicle_virtual_update(fx_VehicleImage *self) {
    return self->vehicle_payload; // field at +0x10
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd94100 | 0 | INT_ADD | u_d94200:8 | RCX, 0x10:8 |
| ram:0xd94101 | 0 | LOAD | u_d94208:8 | 0x1:8, u_d94200:8 |
| ram:0xd94102 | 0 | COPY | RAX | u_d94208:8 |
| ram:0xd94103 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xd94100 … ram:0xd94103\nops=4"]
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
F1_V3["V3 SSA output\nRAX"]
F1_V4["V4 local entry\nRCX"]
class F1_V4 entryPoint;
F1_V5["V5 constant\n0x10:8\n0x10"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x1:8\n0x1"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x0:8\n0x0"]
class F1_V7 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 COPY\nB1"]
F1_O4["O4 RETURN\nB1"]
F1_V4 -->|input 0| F1_O1
F1_V5 -->|input 1| F1_O1
F1_V6 -->|input 0| F1_O2
F1_O1 -->|writes u_d94200:8 / input 1| F1_O2
F1_O2 -->|writes u_d94208:8 / input 0| F1_O3
F1_O3 -->|writes RAX| F1_V3
F1_V7 -->|input 0| F1_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd94100 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd94101 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd94102 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd94103 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d94200:8 | O1 | — |  | yes |
| V2 | SSA output | u_d94208:8 | O2 | — |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d94200:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_d94208:8 |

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

## Function ped_virtual_update

Entry: ram:0xd94200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_PedImage { void **vptr; unsigned long long marker; unsigned long long reserved_0x10; unsigned int ped_payload; };
unsigned int ped_virtual_update(fx_PedImage *self) {
    return self->ped_payload; // field at +0x18
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd94200 | 0 | INT_ADD | u_d94300:8 | RCX, 0x18:8 |
| ram:0xd94201 | 0 | LOAD | u_d94308:4 | 0x1:8, u_d94300:8 |
| ram:0xd94202 | 0 | COPY | RAX | u_d94308:4 |
| ram:0xd94203 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xd94200 … ram:0xd94203\nops=4"]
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
F2_V3["V3 SSA output\nRAX"]
F2_V4["V4 local entry\nRCX"]
class F2_V4 entryPoint;
F2_V5["V5 constant\n0x18:8\n0x18"]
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
F2_O1 -->|writes u_d94300:8 / input 1| F2_O2
F2_O2 -->|writes u_d94308:4 / input 0| F2_O3
F2_O3 -->|writes RAX| F2_V3
F2_V7 -->|input 0| F2_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd94200 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd94201 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd94202 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd94203 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d94300:8 | O1 | — |  | yes |
| V2 | SSA output | u_d94308:4 | O2 | — |  | yes |
| V3 | SSA output | RAX | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x18:8 | — | 0x18 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d94300:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_d94308:4 |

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
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function dispatch_returned_receivers

Entry: ram:0xd94300; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void dispatch_returned_receivers(void) {
    fx_VehicleImage *vehicle = return_virtual_receiver((fx_VehicleImage *)0x8b0000); // call site 1
    fx_PedImage *ped = return_virtual_receiver((fx_PedImage *)0x8b0100); // call site 2
    vehicle->vptr[1](vehicle); // follows only call site's returned vehicle pointer
    ped->vptr[1](ped);         // follows only call site's returned ped pointer
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd94300 | 0 | COPY | RCX | 0x8b0000:8 |
| ram:0xd94301 | 0 | CALL | — | 0xd94000:8 |
| ram:0xd94302 | 0 | COPY | RSI | RAX |
| ram:0xd94303 | 0 | COPY | RCX | 0x8b0100:8 |
| ram:0xd94304 | 0 | CALL | — | 0xd94000:8 |
| ram:0xd94305 | 0 | COPY | RDI | RAX |
| ram:0xd94306 | 0 | COPY | RCX | RSI |
| ram:0xd94307 | 0 | INT_ADD | u_d94400:8 | RCX, 0x0:8 |
| ram:0xd94308 | 0 | LOAD | u_d94408:8 | 0x1:8, u_d94400:8 |
| ram:0xd94309 | 0 | INT_ADD | u_d94410:8 | u_d94408:8, 0x8:8 |
| ram:0xd9430a | 0 | LOAD | u_d94418:8 | 0x1:8, u_d94410:8 |
| ram:0xd9430b | 0 | CALLIND | — | u_d94418:8 |
| ram:0xd9430c | 0 | COPY | RCX | RDI |
| ram:0xd9430d | 0 | INT_ADD | u_d94420:8 | RCX, 0x0:8 |
| ram:0xd9430e | 0 | LOAD | u_d94428:8 | 0x1:8, u_d94420:8 |
| ram:0xd9430f | 0 | INT_ADD | u_d94430:8 | u_d94428:8, 0x8:8 |
| ram:0xd94310 | 0 | LOAD | u_d94438:8 | 0x1:8, u_d94430:8 |
| ram:0xd94311 | 0 | CALLIND | — | u_d94438:8 |
| ram:0xd94312 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0xd94300 … ram:0xd94301\nops=2"]
F3_B2["B2\nram:0xd94302 … ram:0xd94304\nops=3"]
F3_B3["B3\nram:0xd94305 … ram:0xd9430b\nops=7"]
F3_B4["B4\nram:0xd9430c … ram:0xd94311\nops=6"]
F3_B5["B5\nram:0xd94312 … ram:0xd94312\nops=1"]
F3_ENTRY -->|entry e1| F3_B1
F3_B1 -->|e2 unconditional / in-slot 0| F3_B2
F3_B2 -->|e3 unconditional / in-slot 0| F3_B3
F3_B3 -->|e4 unconditional / in-slot 0| F3_B4
F3_B4 -->|e5 unconditional / in-slot 0| F3_B5
class F3_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B2 | 0 | unconditional | true | no |
| e3 | B2 | 0 | B3 | 0 | unconditional | true | no |
| e4 | B3 | 0 | B4 | 0 | unconditional | true | no |
| e5 | B4 | 0 | B5 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F3_V1["V1 call effect\nRAX"]
F3_V2["V2 call effect\nRAX"]
F3_V3["V3 call effect\nRSI"]
F3_V4["V4 call effect\nRDI"]
F3_V5["V5 SSA output\nRCX"]
F3_V6["V6 SSA output\nRSI"]
F3_V7["V7 SSA output\nRCX"]
F3_V8["V8 SSA output\nRDI"]
F3_V19["V19 constant\n0x8b0000:8\n0x8b0000"]
class F3_V19 constantValue;
F3_V20["V20 constant\n0xd94000:8\n0xd94000"]
class F3_V20 constantValue;
F3_V21["V21 constant\n0x8b0100:8\n0x8b0100"]
class F3_V21 constantValue;
F3_V22["V22 constant\n0x0:8\n0x0"]
class F3_V22 constantValue;
F3_V23["V23 constant\n0x1:8\n0x1"]
class F3_V23 constantValue;
F3_V24["V24 constant\n0x8:8\n0x8"]
class F3_V24 constantValue;
F3_O1["O1 COPY\nB1"]
F3_O2["O2 CALL\nB1"]
F3_O3["O3 COPY\nB2"]
F3_O4["O4 COPY\nB2"]
F3_O5["O5 CALL\nB2"]
F3_O6["O6 COPY\nB3"]
F3_O7["O7 COPY\nB3"]
F3_O8["O8 INT_ADD\nB3"]
F3_O9["O9 LOAD\nB3"]
class F3_O9 loadStoreOperation;
F3_O10["O10 INT_ADD\nB3"]
F3_O11["O11 LOAD\nB3"]
class F3_O11 loadStoreOperation;
F3_O12["O12 CALLIND\nB3"]
F3_O13["O13 COPY\nB4"]
F3_O14["O14 INT_ADD\nB4"]
F3_O15["O15 LOAD\nB4"]
class F3_O15 loadStoreOperation;
F3_O16["O16 INT_ADD\nB4"]
F3_O17["O17 LOAD\nB4"]
class F3_O17 loadStoreOperation;
F3_O18["O18 CALLIND\nB4"]
F3_O19["O19 RETURN\nB5"]
F3_V19 -->|input 0| F3_O1
F3_O1 -->|writes RCX| F3_V5
F3_V20 -->|input 0| F3_O2
F3_V1 -->|input 0| F3_O3
F3_O3 -->|writes RSI| F3_V6
F3_V21 -->|input 0| F3_O4
F3_O4 -->|writes RCX| F3_V7
F3_V20 -->|input 0| F3_O5
F3_V2 -->|input 0| F3_O6
F3_O6 -->|writes RDI| F3_V8
F3_V3 -->|input 0| F3_O7
F3_O7 -->|writes RCX / input 0| F3_O8
F3_V22 -->|input 1| F3_O8
F3_V23 -->|input 0| F3_O9
F3_O8 -->|writes u_d94400:8 / input 1| F3_O9
F3_O9 -->|writes u_d94408:8 / input 0| F3_O10
F3_V24 -->|input 1| F3_O10
F3_V23 -->|input 0| F3_O11
F3_O10 -->|writes u_d94410:8 / input 1| F3_O11
F3_O11 -->|writes u_d94418:8 / input 0| F3_O12
F3_V4 -->|input 0| F3_O13
F3_O13 -->|writes RCX / input 0| F3_O14
F3_V22 -->|input 1| F3_O14
F3_V23 -->|input 0| F3_O15
F3_O14 -->|writes u_d94420:8 / input 1| F3_O15
F3_O15 -->|writes u_d94428:8 / input 0| F3_O16
F3_V24 -->|input 1| F3_O16
F3_V23 -->|input 0| F3_O17
F3_O16 -->|writes u_d94430:8 / input 1| F3_O17
F3_O17 -->|writes u_d94438:8 / input 0| F3_O18
F3_V22 -->|input 0| F3_O19
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd94300 + 0 | COPY | V19 | V5 | true | exact under CFG |
| O2 | B1 | ram:0xd94301 + 0 | CALL | V20 | — | true | exact under CFG |
| O3 | B2 | ram:0xd94302 + 0 | COPY | V1 | V6 | true | exact under CFG |
| O4 | B2 | ram:0xd94303 + 0 | COPY | V21 | V7 | true | exact under CFG |
| O5 | B2 | ram:0xd94304 + 0 | CALL | V20 | — | true | exact under CFG |
| O6 | B3 | ram:0xd94305 + 0 | COPY | V2 | V8 | true | exact under CFG |
| O7 | B3 | ram:0xd94306 + 0 | COPY | V3 | V9 | true | exact under CFG |
| O8 | B3 | ram:0xd94307 + 0 | INT_ADD | V9, V22 | V10 | true | exact under CFG |
| O9 | B3 | ram:0xd94308 + 0 | LOAD | V23, V10 | V11 | true | exact under CFG |
| O10 | B3 | ram:0xd94309 + 0 | INT_ADD | V11, V24 | V12 | true | exact under CFG |
| O11 | B3 | ram:0xd9430a + 0 | LOAD | V23, V12 | V13 | true | exact under CFG |
| O12 | B3 | ram:0xd9430b + 0 | CALLIND | V13 | — | true | exact under CFG |
| O13 | B4 | ram:0xd9430c + 0 | COPY | V4 | V14 | true | exact under CFG |
| O14 | B4 | ram:0xd9430d + 0 | INT_ADD | V14, V22 | V15 | true | exact under CFG |
| O15 | B4 | ram:0xd9430e + 0 | LOAD | V23, V15 | V16 | true | exact under CFG |
| O16 | B4 | ram:0xd9430f + 0 | INT_ADD | V16, V24 | V17 | true | exact under CFG |
| O17 | B4 | ram:0xd94310 + 0 | LOAD | V23, V17 | V18 | true | exact under CFG |
| O18 | B4 | ram:0xd94311 + 0 | CALLIND | V18 | — | true | exact under CFG |
| O19 | B5 | ram:0xd94312 + 0 | RETURN | V22 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O2 | — |  | yes |
| V2 | call effect | RAX | O5 | — |  | yes |
| V3 | call effect | RSI | O5 | — |  | yes |
| V4 | call effect | RDI | O12 | — |  | yes |
| V5 | SSA output | RCX | O1 | — |  | yes |
| V6 | SSA output | RSI | O3 | — |  | yes |
| V7 | SSA output | RCX | O4 | — |  | yes |
| V8 | SSA output | RDI | O6 | — |  | yes |
| V9 | SSA output | RCX | O7 | — |  | yes |
| V10 | SSA output | u_d94400:8 | O8 | — |  | yes |
| V11 | SSA output | u_d94408:8 | O9 | — |  | yes |
| V12 | SSA output | u_d94410:8 | O10 | — |  | yes |
| V13 | SSA output | u_d94418:8 | O11 | — |  | yes |
| V14 | SSA output | RCX | O13 | — |  | yes |
| V15 | SSA output | u_d94420:8 | O14 | — |  | yes |
| V16 | SSA output | u_d94428:8 | O15 | — |  | yes |
| V17 | SSA output | u_d94430:8 | O16 | — |  | yes |
| V18 | SSA output | u_d94438:8 | O17 | — |  | yes |
| V19 | constant | 0x8b0000:8 | — | 0x8b0000 |  | yes |
| V20 | constant | 0xd94000:8 | — | 0xd94000 |  | yes |
| V21 | constant | 0x8b0100:8 | — | 0x8b0100 |  | yes |
| V22 | constant | 0x0:8 | — | 0x0 |  | yes |
| V23 | constant | 0x1:8 | — | 0x1 |  | yes |
| V24 | constant | 0x8:8 | — | 0x8 |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RSI (register offset 0x30, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RDI (register offset 0x38, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| dispatch_returned_receivers@ram:14238464/g:4/call:14238465:0 | 0 | O2 | V20 | 0xd94000 | virtual target/effect relation resolved at query time |
| dispatch_returned_receivers@ram:14238464/g:4/call:14238468:0 | 0 | O5 | V20 | 0xd94000 | virtual target/effect relation resolved at query time |
| dispatch_returned_receivers@ram:14238464/g:4/call:14238475:0 | 1 | O12 | V13 | unresolved | virtual target/effect relation resolved at query time |
| dispatch_returned_receivers@ram:14238464/g:4/call:14238481:0 | 1 | O18 | V18 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O9 | LOAD | V10 | V11 | 8 | none observed | yes |
| M2 | O11 | LOAD | V12 | V13 | 8 | M1 | yes |
| M3 | O15 | LOAD | V15 | V16 | 8 | M2 | yes |
| M4 | O17 | LOAD | V17 | V18 | 8 | M3 | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: dispatch_returned_receivers / V1 call effect / RAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V1(("dispatch_returned_receivers / V1 call effect<br/>RAX<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F3_V1 traversalOrigin;
F3_V5(["dispatch_returned_receivers / V5 SSA output<br/>RCX<br/>def O1"])
F3_V19(["dispatch_returned_receivers / V19 constant<br/>0x8b0000:8<br/>0x8b0000"])
class F3_V19 constantValue;
F3_O1["dispatch_returned_receivers / O1 COPY<br/>ram:0xd94300<br/>writes RCX<br/>inputs 0x8b0000:8"]
F0_V1(["return_virtual_receiver / V1 SSA output<br/>RAX<br/>def O1"])
F0_V2(["return_virtual_receiver / V2 local entry<br/>RCX"])
class F0_V2 entryPoint;
F0_O1["return_virtual_receiver / O1 COPY<br/>ram:0xd94000<br/>writes RAX<br/>inputs RCX"]
F0_V2 -.->|call input / may / target&#40;return_virtual_receiver@ram:14237696&#41;| F3_V5
F3_O1 -->|value / def-use / must / target&#40;return_virtual_receiver@ram:14237696&#41;| F3_V19
F3_V5 -->|value / def-use / must / target&#40;return_virtual_receiver@ram:14237696&#41;| F3_O1
F3_V1 -.->|call effect / return state / may / target&#40;return_virtual_receiver@ram:14237696&#41; / call chain dispatch_returned_receivers@ram:14238464/g:4/call:14238465:0| F0_V1
F0_O1 -->|value / def-use / must / target&#40;return_virtual_receiver@ram:14237696&#41; / call chain dispatch_returned_receivers@ram:14238464/g:4/call:14238465:0| F0_V2
F0_V1 -->|value / def-use / must / target&#40;return_virtual_receiver@ram:14237696&#41; / call chain dispatch_returned_receivers@ram:14238464/g:4/call:14238465:0| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **partial**; reason: `residual_unknown_call_target`; traversed states: **9**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V1(("dispatch_returned_receivers / V1 call effect<br/>RAX<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F3_V1 traversalOrigin;
F3_V6(["dispatch_returned_receivers / V6 SSA output<br/>RSI<br/>def O3"])
F3_O3["dispatch_returned_receivers / O3 COPY<br/>ram:0xd94302<br/>writes RSI<br/>inputs RAX"]
F3_O18["dispatch_returned_receivers / O18 CALLIND<br/>ram:0xd94311<br/>inputs u_d94438:8"]
F3_V1 -->|value / def-use / must| F3_O3
F3_O3 -->|value / def-use / must| F3_V6
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F3_V1_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: residual_unknown_call_target<br/>node: dispatch_returned_receivers / O18 CALLIND<br/>ram:0xd94311<br/>inputs u_d94438:8<br/>guard: target&#40;ped_virtual_update@ram:14238208&#41; &amp;&amp; unknown<br/>certainty: unknown"}}
F3_O18 -.->|incomplete frontier| F3_V1_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F3_V1_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: dispatch_returned_receivers / V2 call effect / RAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V2(("dispatch_returned_receivers / V2 call effect<br/>RAX<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F3_V2 traversalOrigin;
F3_V7(["dispatch_returned_receivers / V7 SSA output<br/>RCX<br/>def O4"])
F3_V21(["dispatch_returned_receivers / V21 constant<br/>0x8b0100:8<br/>0x8b0100"])
class F3_V21 constantValue;
F3_O4["dispatch_returned_receivers / O4 COPY<br/>ram:0xd94303<br/>writes RCX<br/>inputs 0x8b0100:8"]
F0_V1(["return_virtual_receiver / V1 SSA output<br/>RAX<br/>def O1"])
F0_V2(["return_virtual_receiver / V2 local entry<br/>RCX"])
class F0_V2 entryPoint;
F0_O1["return_virtual_receiver / O1 COPY<br/>ram:0xd94000<br/>writes RAX<br/>inputs RCX"]
F0_V2 -.->|call input / may / target&#40;return_virtual_receiver@ram:14237696&#41;| F3_V7
F3_O4 -->|value / def-use / must / target&#40;return_virtual_receiver@ram:14237696&#41;| F3_V21
F3_V7 -->|value / def-use / must / target&#40;return_virtual_receiver@ram:14237696&#41;| F3_O4
F3_V2 -.->|call effect / return state / may / target&#40;return_virtual_receiver@ram:14237696&#41; / call chain dispatch_returned_receivers@ram:14238464/g:4/call:14238468:0| F0_V1
F0_O1 -->|value / def-use / must / target&#40;return_virtual_receiver@ram:14237696&#41; / call chain dispatch_returned_receivers@ram:14238464/g:4/call:14238468:0| F0_V2
F0_V1 -->|value / def-use / must / target&#40;return_virtual_receiver@ram:14237696&#41; / call chain dispatch_returned_receivers@ram:14238464/g:4/call:14238468:0| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **partial**; reason: `residual_unknown_call_target`; traversed states: **7**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V2(("dispatch_returned_receivers / V2 call effect<br/>RAX<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F3_V2 traversalOrigin;
F3_V8(["dispatch_returned_receivers / V8 SSA output<br/>RDI<br/>def O6"])
F3_O6["dispatch_returned_receivers / O6 COPY<br/>ram:0xd94305<br/>writes RDI<br/>inputs RAX"]
F3_O18["dispatch_returned_receivers / O18 CALLIND<br/>ram:0xd94311<br/>inputs u_d94438:8"]
F3_V2 -->|value / def-use / must| F3_O6
F3_O6 -->|value / def-use / must| F3_V8
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F3_V2_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: residual_unknown_call_target<br/>node: dispatch_returned_receivers / O18 CALLIND<br/>ram:0xd94311<br/>inputs u_d94438:8<br/>guard: target&#40;ped_virtual_update@ram:14238208&#41; &amp;&amp; unknown<br/>certainty: unknown"}}
F3_O18 -.->|incomplete frontier| F3_V2_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F3_V2_FORWARD_FRONTIER_0 traversalFrontier;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: dispatch_returned_receivers / V1 / RAX / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **5**; transitions: **4**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N4(["return_virtual_receiver / V1 SSA output<br/>RAX<br/>def O1<br/>selected bits [0,64&#41;"])
VF0_B_N0(["return_virtual_receiver / V2 local entry<br/>RCX<br/>selected bits [0,64&#41;"])
VF0_B_N3(["dispatch_returned_receivers / V1 call effect<br/>RAX<br/>def O2<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_N2(["dispatch_returned_receivers / V19 constant<br/>0x8b0000:8<br/>0x8b0000<br/>selected bits [0,64&#41;"])
VF0_B_N1(["dispatch_returned_receivers / V5 SSA output<br/>RCX<br/>def O1<br/>selected bits [0,64&#41;"])
VF0_B_N0 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / guard target&#40;return_virtual_receiver@ram:14237696&#41; / calls dispatch_returned_receivers@ram:14238464/g:4/call:14238465:0 / witnessed by dispatch_returned_receivers / O2 CALL<br/>ram:0xd94301<br/>inputs 0xd94000:8| VF0_B_N1
VF0_B_N1 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / may / guard target&#40;return_virtual_receiver@ram:14237696&#41; / calls dispatch_returned_receivers@ram:14238464/g:4/call:14238465:0 / witnessed by dispatch_returned_receivers / O1 COPY<br/>ram:0xd94300<br/>writes RCX<br/>inputs 0x8b0000:8| VF0_B_N2
VF0_B_N3 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / guard target&#40;return_virtual_receiver@ram:14237696&#41; / calls dispatch_returned_receivers@ram:14238464/g:4/call:14238465:0 / witnessed by dispatch_returned_receivers / O2 CALL<br/>ram:0xd94301<br/>inputs 0xd94000:8| VF0_B_N4
VF0_B_N4 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / may / guard target&#40;return_virtual_receiver@ram:14237696&#41; / calls dispatch_returned_receivers@ram:14238464/g:4/call:14238465:0 / witnessed by return_virtual_receiver / O1 COPY<br/>ram:0xd94000<br/>writes RAX<br/>inputs RCX| VF0_B_N0
class VF0_B_N0 entryPoint;
class VF0_B_N2 constantValue;
class VF0_B_N3 valueFlowOrigin;
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward value-flow traversal

Completeness: **partial**; reason: `residual_unknown_call_target`; visited states: **9**; transitions: **7**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N9(["dispatch_returned_receivers / O18 CALLIND<br/>ram:0xd94311<br/>inputs u_d94438:8<br/>selected bits [0,64&#41;"])
VF0_F_N1(["dispatch_returned_receivers / V1 call effect<br/>RAX<br/>def O2<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_F_N4(["dispatch_returned_receivers / V10 SSA output<br/>u_d94400:8<br/>def O8<br/>selected bits [0,64&#41;"])
VF0_F_N5(["dispatch_returned_receivers / V11 SSA output<br/>u_d94408:8<br/>def O9<br/>selected bits [0,64&#41;"])
VF0_F_N6(["dispatch_returned_receivers / V12 SSA output<br/>u_d94410:8<br/>def O10<br/>selected bits [0,64&#41;"])
VF0_F_N7(["dispatch_returned_receivers / V13 SSA output<br/>u_d94418:8<br/>def O11<br/>selected bits [0,64&#41;"])
VF0_F_N3(["dispatch_returned_receivers / V3 call effect<br/>RSI<br/>def O5<br/>selected bits [0,64&#41;"])
VF0_F_N0(["dispatch_returned_receivers / V6 SSA output<br/>RSI<br/>def O3<br/>selected bits [0,64&#41;"])
VF0_F_N2(["dispatch_returned_receivers / V9 SSA output<br/>RCX<br/>def O7<br/>selected bits [0,64&#41;"])
VF0_F_STOP0(["Traversal frontier<br/>reason: residual_unknown_call_target<br/>node: dispatch_returned_receivers / O18 CALLIND<br/>ram:0xd94311<br/>inputs u_d94438:8<br/>selected bits: [0,64&#41;<br/>guard: target&#40;ped_virtual_update@ram:14238208&#41; &amp;&amp; unknown<br/>certainty: unknown"])
VF0_F_N1 -->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / witnessed by dispatch_returned_receivers / O3 COPY<br/>ram:0xd94302<br/>writes RSI<br/>inputs RAX| VF0_F_N0
VF0_F_N3 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / may / guard target&#40;return_virtual_receiver@ram:14237696&#41; / calls dispatch_returned_receivers@ram:14238464/g:4/call:14238468:0 / witnessed by dispatch_returned_receivers / O7 COPY<br/>ram:0xd94306<br/>writes RCX<br/>inputs RSI| VF0_F_N2
VF0_F_N0 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / CALL / role payload / ABI-preserved register state crosses this CALL unchanged / may / guard target&#40;return_virtual_receiver@ram:14237696&#41; / calls dispatch_returned_receivers@ram:14238464/g:4/call:14238468:0 / witnessed by dispatch_returned_receivers / O5 CALL<br/>ram:0xd94304<br/>inputs 0xd94000:8| VF0_F_N3
VF0_F_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / may / guard target&#40;return_virtual_receiver@ram:14237696&#41; / calls dispatch_returned_receivers@ram:14238464/g:4/call:14238468:0 / witnessed by dispatch_returned_receivers / O8 INT_ADD<br/>ram:0xd94307<br/>writes u_d94400:8<br/>inputs RCX, 0x0:8| VF0_F_N4
VF0_F_N4 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / LOAD / role address / LOAD address selects the memory content; address bits are not copied into the loaded value / conservative support / may / guard target&#40;return_virtual_receiver@ram:14237696&#41; / calls dispatch_returned_receivers@ram:14238464/g:4/call:14238468:0 / witnessed by dispatch_returned_receivers / O9 LOAD<br/>ram:0xd94308<br/>writes u_d94408:8<br/>inputs 0x1:8, u_d94400:8| VF0_F_N5
VF0_F_N5 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / may / guard target&#40;return_virtual_receiver@ram:14237696&#41; / calls dispatch_returned_receivers@ram:14238464/g:4/call:14238468:0 / witnessed by dispatch_returned_receivers / O10 INT_ADD<br/>ram:0xd94309<br/>writes u_d94410:8<br/>inputs u_d94408:8, 0x8:8| VF0_F_N6
VF0_F_N6 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / LOAD / role address / LOAD address selects the memory content; address bits are not copied into the loaded value / conservative support / may / guard target&#40;return_virtual_receiver@ram:14237696&#41; / calls dispatch_returned_receivers@ram:14238464/g:4/call:14238468:0 / witnessed by dispatch_returned_receivers / O11 LOAD<br/>ram:0xd9430a<br/>writes u_d94418:8<br/>inputs 0x1:8, u_d94410:8| VF0_F_N7
VF0_F_N9 -.->|incomplete frontier / residual_unknown_call_target / unknown| VF0_F_STOP0
class VF0_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_F_STOP0 flowFrontier;
```

#### Value-flow selection 2: dispatch_returned_receivers / V2 / RAX / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **5**; transitions: **4**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N4(["return_virtual_receiver / V1 SSA output<br/>RAX<br/>def O1<br/>selected bits [0,64&#41;"])
VF1_B_N0(["return_virtual_receiver / V2 local entry<br/>RCX<br/>selected bits [0,64&#41;"])
VF1_B_N3(["dispatch_returned_receivers / V2 call effect<br/>RAX<br/>def O5<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_B_N2(["dispatch_returned_receivers / V21 constant<br/>0x8b0100:8<br/>0x8b0100<br/>selected bits [0,64&#41;"])
VF1_B_N1(["dispatch_returned_receivers / V7 SSA output<br/>RCX<br/>def O4<br/>selected bits [0,64&#41;"])
VF1_B_N0 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / guard target&#40;return_virtual_receiver@ram:14237696&#41; / calls dispatch_returned_receivers@ram:14238464/g:4/call:14238468:0 / witnessed by dispatch_returned_receivers / O5 CALL<br/>ram:0xd94304<br/>inputs 0xd94000:8| VF1_B_N1
VF1_B_N1 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / may / guard target&#40;return_virtual_receiver@ram:14237696&#41; / calls dispatch_returned_receivers@ram:14238464/g:4/call:14238468:0 / witnessed by dispatch_returned_receivers / O4 COPY<br/>ram:0xd94303<br/>writes RCX<br/>inputs 0x8b0100:8| VF1_B_N2
VF1_B_N3 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / guard target&#40;return_virtual_receiver@ram:14237696&#41; / calls dispatch_returned_receivers@ram:14238464/g:4/call:14238468:0 / witnessed by dispatch_returned_receivers / O5 CALL<br/>ram:0xd94304<br/>inputs 0xd94000:8| VF1_B_N4
VF1_B_N4 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / may / guard target&#40;return_virtual_receiver@ram:14237696&#41; / calls dispatch_returned_receivers@ram:14238464/g:4/call:14238468:0 / witnessed by return_virtual_receiver / O1 COPY<br/>ram:0xd94000<br/>writes RAX<br/>inputs RCX| VF1_B_N0
class VF1_B_N0 entryPoint;
class VF1_B_N2 constantValue;
class VF1_B_N3 valueFlowOrigin;
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward value-flow traversal

Completeness: **partial**; reason: `residual_unknown_call_target`; visited states: **9**; transitions: **7**; structured frontiers: **2**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N9(["dispatch_returned_receivers / O12 CALLIND<br/>ram:0xd9430b<br/>inputs u_d94418:8<br/>selected bits [0,64&#41;"])
VF1_F_N11(["dispatch_returned_receivers / O18 CALLIND<br/>ram:0xd94311<br/>inputs u_d94438:8<br/>selected bits [0,64&#41;"])
VF1_F_N2(["dispatch_returned_receivers / V14 SSA output<br/>RCX<br/>def O13<br/>selected bits [0,64&#41;"])
VF1_F_N4(["dispatch_returned_receivers / V15 SSA output<br/>u_d94420:8<br/>def O14<br/>selected bits [0,64&#41;"])
VF1_F_N5(["dispatch_returned_receivers / V16 SSA output<br/>u_d94428:8<br/>def O15<br/>selected bits [0,64&#41;"])
VF1_F_N6(["dispatch_returned_receivers / V17 SSA output<br/>u_d94430:8<br/>def O16<br/>selected bits [0,64&#41;"])
VF1_F_N7(["dispatch_returned_receivers / V18 SSA output<br/>u_d94438:8<br/>def O17<br/>selected bits [0,64&#41;"])
VF1_F_N1(["dispatch_returned_receivers / V2 call effect<br/>RAX<br/>def O5<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_F_N3(["dispatch_returned_receivers / V4 call effect<br/>RDI<br/>def O12<br/>selected bits [0,64&#41;"])
VF1_F_N0(["dispatch_returned_receivers / V8 SSA output<br/>RDI<br/>def O6<br/>selected bits [0,64&#41;"])
VF1_F_STOP0(["Traversal frontier<br/>reason: residual_call_target<br/>node: dispatch_returned_receivers / O12 CALLIND<br/>ram:0xd9430b<br/>inputs u_d94418:8<br/>selected bits: [0,64&#41;<br/>guard: target&#40;unknown&#41;<br/>certainty: unknown"])
VF1_F_STOP1(["Traversal frontier<br/>reason: residual_unknown_call_target<br/>node: dispatch_returned_receivers / O18 CALLIND<br/>ram:0xd94311<br/>inputs u_d94438:8<br/>selected bits: [0,64&#41;<br/>guard: target&#40;ped_virtual_update@ram:14238208&#41; &amp;&amp; unknown<br/>certainty: unknown"])
VF1_F_N1 -->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / witnessed by dispatch_returned_receivers / O6 COPY<br/>ram:0xd94305<br/>writes RDI<br/>inputs RAX| VF1_F_N0
VF1_F_N3 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / may / guard target&#40;vehicle_virtual_update@ram:14237952&#41; / calls dispatch_returned_receivers@ram:14238464/g:4/call:14238475:0 / witnessed by dispatch_returned_receivers / O13 COPY<br/>ram:0xd9430c<br/>writes RCX<br/>inputs RDI| VF1_F_N2
VF1_F_N0 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / CALLIND / role payload / ABI-preserved register state crosses this CALL unchanged / may / guard target&#40;vehicle_virtual_update@ram:14237952&#41; / calls dispatch_returned_receivers@ram:14238464/g:4/call:14238475:0 / witnessed by dispatch_returned_receivers / O12 CALLIND<br/>ram:0xd9430b<br/>inputs u_d94418:8| VF1_F_N3
VF1_F_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / may / guard target&#40;vehicle_virtual_update@ram:14237952&#41; / calls dispatch_returned_receivers@ram:14238464/g:4/call:14238475:0 / witnessed by dispatch_returned_receivers / O14 INT_ADD<br/>ram:0xd9430d<br/>writes u_d94420:8<br/>inputs RCX, 0x0:8| VF1_F_N4
VF1_F_N4 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / LOAD / role address / LOAD address selects the memory content; address bits are not copied into the loaded value / conservative support / may / guard target&#40;vehicle_virtual_update@ram:14237952&#41; / calls dispatch_returned_receivers@ram:14238464/g:4/call:14238475:0 / witnessed by dispatch_returned_receivers / O15 LOAD<br/>ram:0xd9430e<br/>writes u_d94428:8<br/>inputs 0x1:8, u_d94420:8| VF1_F_N5
VF1_F_N5 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / may / guard target&#40;vehicle_virtual_update@ram:14237952&#41; / calls dispatch_returned_receivers@ram:14238464/g:4/call:14238475:0 / witnessed by dispatch_returned_receivers / O16 INT_ADD<br/>ram:0xd9430f<br/>writes u_d94430:8<br/>inputs u_d94428:8, 0x8:8| VF1_F_N6
VF1_F_N6 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / LOAD / role address / LOAD address selects the memory content; address bits are not copied into the loaded value / conservative support / may / guard target&#40;vehicle_virtual_update@ram:14237952&#41; / calls dispatch_returned_receivers@ram:14238464/g:4/call:14238475:0 / witnessed by dispatch_returned_receivers / O17 LOAD<br/>ram:0xd94310<br/>writes u_d94438:8<br/>inputs 0x1:8, u_d94430:8| VF1_F_N7
VF1_F_N9 -.->|incomplete frontier / residual_call_target / unknown| VF1_F_STOP0
VF1_F_N11 -.->|incomplete frontier / residual_unknown_call_target / unknown| VF1_F_STOP1
class VF1_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_F_STOP0 flowFrontier;
class VF1_F_STOP1 flowFrontier;
```

