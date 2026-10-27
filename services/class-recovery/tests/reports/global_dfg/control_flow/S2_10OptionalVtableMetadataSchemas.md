# Global DFG Integration Report: S2_10OptionalVtableMetadataSchemas

Three machine-only virtual-dispatch fixtures pin the real address point from an exact object-vptr relocation. One table has Itanium type_info, one has a structurally checked MSVC x64 Complete Object Locator, and one has mapped arbitrary bytes. The reports must distinguish the call's method slot from table[-1], preserve digest-only read provenance, and leave the decoy and all source-level hierarchy claims unresolved.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["metadata_dispatch_A<br/>ram:0xe10000"])
CALL_F1(["metadata_dispatch_B<br/>ram:0xe10100"])
CALL_F2(["metadata_dispatch_C<br/>ram:0xe10200"])
CALL_F3(["metadata_target_A<br/>ram:0xe20000"])
CALL_F4(["metadata_target_B<br/>ram:0xe20100"])
CALL_F5(["metadata_target_C<br/>ram:0xe20200"])
CALL_F6(["metadata_slot_zero<br/>ram:0xe20300"])
CALL_F0 -->|O5 at ram:0xe10004 / listed candidate| CALL_F3
CALL_UNKNOWN_F0_C0{{"Residual target/effect unknown"}}
CALL_F0 -.->|O5 at ram:0xe10004 / residual unknown| CALL_UNKNOWN_F0_C0
CALL_F1 -->|O5 at ram:0xe10104 / listed candidate| CALL_F4
CALL_UNKNOWN_F1_C0{{"Residual target/effect unknown"}}
CALL_F1 -.->|O5 at ram:0xe10104 / residual unknown| CALL_UNKNOWN_F1_C0
CALL_F2 -->|O5 at ram:0xe10204 / listed candidate| CALL_F5
CALL_UNKNOWN_F2_C0{{"Residual target/effect unknown"}}
CALL_F2 -.->|O5 at ram:0xe10204 / residual unknown| CALL_UNKNOWN_F2_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_F4 reportFunction;
class CALL_F5 reportFunction;
class CALL_F6 reportFunction;
class CALL_UNKNOWN_F0_C0 unresolvedTarget;
class CALL_UNKNOWN_F1_C0 unresolvedTarget;
class CALL_UNKNOWN_F2_C0 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-aaefe1576d83ccfcfe156d73245cc798c9fef97ab4f5f47a2a33da105d0648b3` (epoch 1) pinned to Global DFG target revision 2. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| metadata_dispatch_A | none | no | none |
| metadata_dispatch_B | none | no | none |
| metadata_dispatch_C | none | no | none |
| metadata_target_A | none | no | none |
| metadata_target_B | none | no | none |
| metadata_target_C | none | no | none |
| metadata_slot_zero | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| metadata_dispatch_A | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| metadata_dispatch_B | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| metadata_dispatch_C | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| metadata_target_A | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| metadata_target_B | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| metadata_target_C | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| metadata_dispatch_A | ram:0xe10000 | 2 | 6 | 8 | 1 | 2 | yes |
| metadata_dispatch_B | ram:0xe10100 | 2 | 6 | 8 | 1 | 2 | yes |
| metadata_dispatch_C | ram:0xe10200 | 2 | 6 | 8 | 1 | 2 | yes |
| metadata_target_A | ram:0xe20000 | 1 | 4 | 7 | 0 | 1 | yes |
| metadata_target_B | ram:0xe20100 | 1 | 4 | 7 | 0 | 1 | yes |
| metadata_target_C | ram:0xe20200 | 1 | 4 | 7 | 0 | 1 | yes |
| metadata_slot_zero | ram:0xe20300 | 1 | 1 | 1 | 0 | 0 | yes |

## Query observations

- The source sketches are report-only; analyzer inputs contain generic Low P-code, explicit machine-data bytes, exact relocations, and one module map.
- The table address point comes from the object's exact vptr relocation and is checked against the selected method-slot address before table[-1] is probed.
- The schema parser rejects mapped arbitrary bytes and retains uncertainty rather than treating absence as proof that the binary has no RTTI.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| metadata_dispatch_A@ram:14745600/g:1/call:14745604:0 | metadata_target_A | `RCX` | No direct callee LOAD supplied | metadata_dispatch_A SSA output V4 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| metadata_dispatch_B@ram:14745856/g:2/call:14745860:0 | metadata_target_B | `RCX` | No direct callee LOAD supplied | metadata_dispatch_B SSA output V4 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| metadata_dispatch_C@ram:14746112/g:3/call:14746116:0 | metadata_target_C | `RCX` | No direct callee LOAD supplied | metadata_dispatch_C SSA output V4 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function metadata_dispatch_A

Entry: ram:0xe10000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void metadata_dispatch_A(void *object) { call_update(object); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe10000 | 0 | LOAD | u_e10100:8 | 0x1:8, 0xe01000:8 |
| ram:0xe10001 | 0 | INT_ADD | u_e10108:8 | u_e10100:8, 0x8:8 |
| ram:0xe10002 | 0 | LOAD | u_e10110:8 | 0x1:8, u_e10108:8 |
| ram:0xe10003 | 0 | COPY | RCX | 0xe01000:8 |
| ram:0xe10004 | 0 | CALLIND | — | u_e10110:8 |
| ram:0xe10005 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xe10000 … ram:0xe10004\nops=5"]
F0_B2["B2\nram:0xe10005 … ram:0xe10005\nops=1"]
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
F0_V4["V4 SSA output\nRCX"]
F0_V5["V5 constant\n0x1:8\n0x1"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0xe01000:8\n0xe01000"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x8:8\n0x8"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x0:8\n0x0"]
class F0_V8 constantValue;
F0_O1["O1 LOAD\nB1"]
class F0_O1 loadStoreOperation;
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 LOAD\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 COPY\nB1"]
F0_O5["O5 CALLIND\nB1"]
F0_O6["O6 RETURN\nB2"]
F0_V5 -->|input 0| F0_O1
F0_V6 -->|input 1| F0_O1
F0_O1 -->|writes u_e10100:8 / input 0| F0_O2
F0_V7 -->|input 1| F0_O2
F0_V5 -->|input 0| F0_O3
F0_O2 -->|writes u_e10108:8 / input 1| F0_O3
F0_V6 -->|input 0| F0_O4
F0_O4 -->|writes RCX| F0_V4
F0_O3 -->|writes u_e10110:8 / input 0| F0_O5
F0_V8 -->|input 0| F0_O6
F0_GM_ram_14684160_8{{"GLOBAL ram [0xe01000, 0xe01008&#41;"}}
class F0_GM_ram_14684160_8 globalMemory;
F0_GM_ram_14684160_8 -->|LOAD reads ram:0xe01000 &#40;8 bytes&#41;| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xe10000 + 0 | LOAD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xe10001 + 0 | INT_ADD | V1, V7 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xe10002 + 0 | LOAD | V5, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xe10003 + 0 | COPY | V6 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xe10004 + 0 | CALLIND | V3 | — | true | exact under CFG |
| O6 | B2 | ram:0xe10005 + 0 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_e10100:8 | O1 | — |  | yes |
| V2 | SSA output | u_e10108:8 | O2 | — |  | yes |
| V3 | SSA output | u_e10110:8 | O3 | — |  | yes |
| V4 | SSA output | RCX | O4 | — |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0xe01000:8 | — | 0xe01000 |  | yes |
| V7 | constant | 0x8:8 | — | 0x8 |  | yes |
| V8 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| metadata_dispatch_A@ram:14745600/g:1/call:14745604:0 | 1 | O5 | V3 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | LOAD | V6 | V1 | 8 | none observed | no |
| M2 | O3 | LOAD | V2 | V3 | 8 | M1 | no |

## Function metadata_dispatch_B

Entry: ram:0xe10100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void metadata_dispatch_B(void *object) { call_update(object); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe10100 | 0 | LOAD | u_e10200:8 | 0x1:8, 0xe01100:8 |
| ram:0xe10101 | 0 | INT_ADD | u_e10208:8 | u_e10200:8, 0x8:8 |
| ram:0xe10102 | 0 | LOAD | u_e10210:8 | 0x1:8, u_e10208:8 |
| ram:0xe10103 | 0 | COPY | RCX | 0xe01100:8 |
| ram:0xe10104 | 0 | CALLIND | — | u_e10210:8 |
| ram:0xe10105 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xe10100 … ram:0xe10104\nops=5"]
F1_B2["B2\nram:0xe10105 … ram:0xe10105\nops=1"]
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
F1_V4["V4 SSA output\nRCX"]
F1_V5["V5 constant\n0x1:8\n0x1"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0xe01100:8\n0xe01100"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x8:8\n0x8"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0x0:8\n0x0"]
class F1_V8 constantValue;
F1_O1["O1 LOAD\nB1"]
class F1_O1 loadStoreOperation;
F1_O2["O2 INT_ADD\nB1"]
F1_O3["O3 LOAD\nB1"]
class F1_O3 loadStoreOperation;
F1_O4["O4 COPY\nB1"]
F1_O5["O5 CALLIND\nB1"]
F1_O6["O6 RETURN\nB2"]
F1_V5 -->|input 0| F1_O1
F1_V6 -->|input 1| F1_O1
F1_O1 -->|writes u_e10200:8 / input 0| F1_O2
F1_V7 -->|input 1| F1_O2
F1_V5 -->|input 0| F1_O3
F1_O2 -->|writes u_e10208:8 / input 1| F1_O3
F1_V6 -->|input 0| F1_O4
F1_O4 -->|writes RCX| F1_V4
F1_O3 -->|writes u_e10210:8 / input 0| F1_O5
F1_V8 -->|input 0| F1_O6
F1_GM_ram_14684416_8{{"GLOBAL ram [0xe01100, 0xe01108&#41;"}}
class F1_GM_ram_14684416_8 globalMemory;
F1_GM_ram_14684416_8 -->|LOAD reads ram:0xe01100 &#40;8 bytes&#41;| F1_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xe10100 + 0 | LOAD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xe10101 + 0 | INT_ADD | V1, V7 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xe10102 + 0 | LOAD | V5, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xe10103 + 0 | COPY | V6 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xe10104 + 0 | CALLIND | V3 | — | true | exact under CFG |
| O6 | B2 | ram:0xe10105 + 0 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_e10200:8 | O1 | — |  | yes |
| V2 | SSA output | u_e10208:8 | O2 | — |  | yes |
| V3 | SSA output | u_e10210:8 | O3 | — |  | yes |
| V4 | SSA output | RCX | O4 | — |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0xe01100:8 | — | 0xe01100 |  | yes |
| V7 | constant | 0x8:8 | — | 0x8 |  | yes |
| V8 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| metadata_dispatch_B@ram:14745856/g:2/call:14745860:0 | 1 | O5 | V3 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | LOAD | V6 | V1 | 8 | none observed | no |
| M2 | O3 | LOAD | V2 | V3 | 8 | M1 | no |

## Function metadata_dispatch_C

Entry: ram:0xe10200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void metadata_dispatch_C(void *object) { call_update(object); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe10200 | 0 | LOAD | u_e10300:8 | 0x1:8, 0xe01200:8 |
| ram:0xe10201 | 0 | INT_ADD | u_e10308:8 | u_e10300:8, 0x8:8 |
| ram:0xe10202 | 0 | LOAD | u_e10310:8 | 0x1:8, u_e10308:8 |
| ram:0xe10203 | 0 | COPY | RCX | 0xe01200:8 |
| ram:0xe10204 | 0 | CALLIND | — | u_e10310:8 |
| ram:0xe10205 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xe10200 … ram:0xe10204\nops=5"]
F2_B2["B2\nram:0xe10205 … ram:0xe10205\nops=1"]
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
F2_V4["V4 SSA output\nRCX"]
F2_V5["V5 constant\n0x1:8\n0x1"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0xe01200:8\n0xe01200"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0x8:8\n0x8"]
class F2_V7 constantValue;
F2_V8["V8 constant\n0x0:8\n0x0"]
class F2_V8 constantValue;
F2_O1["O1 LOAD\nB1"]
class F2_O1 loadStoreOperation;
F2_O2["O2 INT_ADD\nB1"]
F2_O3["O3 LOAD\nB1"]
class F2_O3 loadStoreOperation;
F2_O4["O4 COPY\nB1"]
F2_O5["O5 CALLIND\nB1"]
F2_O6["O6 RETURN\nB2"]
F2_V5 -->|input 0| F2_O1
F2_V6 -->|input 1| F2_O1
F2_O1 -->|writes u_e10300:8 / input 0| F2_O2
F2_V7 -->|input 1| F2_O2
F2_V5 -->|input 0| F2_O3
F2_O2 -->|writes u_e10308:8 / input 1| F2_O3
F2_V6 -->|input 0| F2_O4
F2_O4 -->|writes RCX| F2_V4
F2_O3 -->|writes u_e10310:8 / input 0| F2_O5
F2_V8 -->|input 0| F2_O6
F2_GM_ram_14684672_8{{"GLOBAL ram [0xe01200, 0xe01208&#41;"}}
class F2_GM_ram_14684672_8 globalMemory;
F2_GM_ram_14684672_8 -->|LOAD reads ram:0xe01200 &#40;8 bytes&#41;| F2_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xe10200 + 0 | LOAD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xe10201 + 0 | INT_ADD | V1, V7 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xe10202 + 0 | LOAD | V5, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xe10203 + 0 | COPY | V6 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xe10204 + 0 | CALLIND | V3 | — | true | exact under CFG |
| O6 | B2 | ram:0xe10205 + 0 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_e10300:8 | O1 | — |  | yes |
| V2 | SSA output | u_e10308:8 | O2 | — |  | yes |
| V3 | SSA output | u_e10310:8 | O3 | — |  | yes |
| V4 | SSA output | RCX | O4 | — |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0xe01200:8 | — | 0xe01200 |  | yes |
| V7 | constant | 0x8:8 | — | 0x8 |  | yes |
| V8 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| metadata_dispatch_C@ram:14746112/g:3/call:14746116:0 | 1 | O5 | V3 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | LOAD | V6 | V1 | 8 | none observed | no |
| M2 | O3 | LOAD | V2 | V3 | 8 | M1 | no |

## Function metadata_target_A

Entry: ram:0xe20000; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t metadata_target_A(void *self) { return read64(self + 0x20); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe20000 | 0 | INT_ADD | u_e20100:8 | RCX, 0x20:8 |
| ram:0xe20001 | 0 | LOAD | u_e20108:8 | 0x1:8, u_e20100:8 |
| ram:0xe20002 | 0 | COPY | RAX | u_e20108:8 |
| ram:0xe20003 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0xe20000 … ram:0xe20003\nops=4"]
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
F3_V3["V3 SSA output\nRAX"]
F3_V4["V4 local entry\nRCX"]
class F3_V4 entryPoint;
F3_V5["V5 constant\n0x20:8\n0x20"]
class F3_V5 constantValue;
F3_V6["V6 constant\n0x1:8\n0x1"]
class F3_V6 constantValue;
F3_V7["V7 constant\n0x0:8\n0x0"]
class F3_V7 constantValue;
F3_O1["O1 INT_ADD\nB1"]
F3_O2["O2 LOAD\nB1"]
class F3_O2 loadStoreOperation;
F3_O3["O3 COPY\nB1"]
F3_O4["O4 RETURN\nB1"]
F3_V4 -->|input 0| F3_O1
F3_V5 -->|input 1| F3_O1
F3_V6 -->|input 0| F3_O2
F3_O1 -->|writes u_e20100:8 / input 1| F3_O2
F3_O2 -->|writes u_e20108:8 / input 0| F3_O3
F3_O3 -->|writes RAX| F3_V3
F3_V7 -->|input 0| F3_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xe20000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xe20001 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xe20002 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xe20003 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_e20100:8 | O1 | — |  | yes |
| V2 | SSA output | u_e20108:8 | O2 | — |  | yes |
| V3 | SSA output | RAX | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x20:8 | — | 0x20 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_e20100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_e20108:8 |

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

## Function metadata_target_B

Entry: ram:0xe20100; local graph revision: 5; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t metadata_target_B(void *self) { return read64(self + 0x20); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe20100 | 0 | INT_ADD | u_e20200:8 | RCX, 0x20:8 |
| ram:0xe20101 | 0 | LOAD | u_e20208:8 | 0x1:8, u_e20200:8 |
| ram:0xe20102 | 0 | COPY | RAX | u_e20208:8 |
| ram:0xe20103 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F4_ENTRY([function entry])
F4_B1["B1\nram:0xe20100 … ram:0xe20103\nops=4"]
F4_ENTRY -->|entry e1| F4_B1
class F4_ENTRY entryPoint;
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
F4_V3["V3 SSA output\nRAX"]
F4_V4["V4 local entry\nRCX"]
class F4_V4 entryPoint;
F4_V5["V5 constant\n0x20:8\n0x20"]
class F4_V5 constantValue;
F4_V6["V6 constant\n0x1:8\n0x1"]
class F4_V6 constantValue;
F4_V7["V7 constant\n0x0:8\n0x0"]
class F4_V7 constantValue;
F4_O1["O1 INT_ADD\nB1"]
F4_O2["O2 LOAD\nB1"]
class F4_O2 loadStoreOperation;
F4_O3["O3 COPY\nB1"]
F4_O4["O4 RETURN\nB1"]
F4_V4 -->|input 0| F4_O1
F4_V5 -->|input 1| F4_O1
F4_V6 -->|input 0| F4_O2
F4_O1 -->|writes u_e20200:8 / input 1| F4_O2
F4_O2 -->|writes u_e20208:8 / input 0| F4_O3
F4_O3 -->|writes RAX| F4_V3
F4_V7 -->|input 0| F4_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xe20100 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xe20101 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xe20102 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xe20103 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_e20200:8 | O1 | — |  | yes |
| V2 | SSA output | u_e20208:8 | O2 | — |  | yes |
| V3 | SSA output | RAX | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x20:8 | — | 0x20 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_e20200:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_e20208:8 |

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

## Function metadata_target_C

Entry: ram:0xe20200; local graph revision: 6; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t metadata_target_C(void *self) { return read64(self + 0x20); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe20200 | 0 | INT_ADD | u_e20300:8 | RCX, 0x20:8 |
| ram:0xe20201 | 0 | LOAD | u_e20308:8 | 0x1:8, u_e20300:8 |
| ram:0xe20202 | 0 | COPY | RAX | u_e20308:8 |
| ram:0xe20203 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F5_ENTRY([function entry])
F5_B1["B1\nram:0xe20200 … ram:0xe20203\nops=4"]
F5_ENTRY -->|entry e1| F5_B1
class F5_ENTRY entryPoint;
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
F5_V3["V3 SSA output\nRAX"]
F5_V4["V4 local entry\nRCX"]
class F5_V4 entryPoint;
F5_V5["V5 constant\n0x20:8\n0x20"]
class F5_V5 constantValue;
F5_V6["V6 constant\n0x1:8\n0x1"]
class F5_V6 constantValue;
F5_V7["V7 constant\n0x0:8\n0x0"]
class F5_V7 constantValue;
F5_O1["O1 INT_ADD\nB1"]
F5_O2["O2 LOAD\nB1"]
class F5_O2 loadStoreOperation;
F5_O3["O3 COPY\nB1"]
F5_O4["O4 RETURN\nB1"]
F5_V4 -->|input 0| F5_O1
F5_V5 -->|input 1| F5_O1
F5_V6 -->|input 0| F5_O2
F5_O1 -->|writes u_e20300:8 / input 1| F5_O2
F5_O2 -->|writes u_e20308:8 / input 0| F5_O3
F5_O3 -->|writes RAX| F5_V3
F5_V7 -->|input 0| F5_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xe20200 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xe20201 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xe20202 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xe20203 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_e20300:8 | O1 | — |  | yes |
| V2 | SSA output | u_e20308:8 | O2 | — |  | yes |
| V3 | SSA output | RAX | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x20:8 | — | 0x20 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_e20300:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_e20308:8 |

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

## Function metadata_slot_zero

Entry: ram:0xe20300; local graph revision: 7; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void metadata_slot_zero(void) { return; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe20300 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F6_ENTRY([function entry])
F6_B1["B1\nram:0xe20300 … ram:0xe20300\nops=1"]
F6_ENTRY -->|entry e1| F6_B1
class F6_ENTRY entryPoint;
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
F6_V1["V1 constant\n0x0:8\n0x0"]
class F6_V1 constantValue;
F6_O1["O1 RETURN\nB1"]
F6_V1 -->|input 0| F6_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xe20300 + 0 | RETURN | V1 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x0:8 | — | 0x0 |  | yes |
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

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: metadata_dispatch_A / V1 SSA output / u_e10100:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("metadata_dispatch_A / V1 SSA output<br/>u_e10100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V5(["metadata_dispatch_A / V5 constant<br/>0x1:8<br/>0x1"])
class F0_V5 constantValue;
F0_V6(["metadata_dispatch_A / V6 constant<br/>0xe01000:8<br/>0xe01000"])
class F0_V6 constantValue;
F0_O1["metadata_dispatch_A / O1 LOAD<br/>ram:0xe10000<br/>writes u_e10100:8<br/>inputs 0x1:8, 0xe01000:8"]
class F0_O1 loadStoreOperation;
F0_O1 -->|value / def-use / must| F0_V5
F0_O1 -->|address / must| F0_V6
F0_V1 -->|value / def-use / must| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **13**; nodes: **13**; edges: **12**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("metadata_dispatch_A / V1 SSA output<br/>u_e10100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["metadata_dispatch_A / V2 SSA output<br/>u_e10108:8<br/>def O2"])
F0_V3(["metadata_dispatch_A / V3 SSA output<br/>u_e10110:8<br/>def O3"])
F0_O2["metadata_dispatch_A / O2 INT_ADD<br/>ram:0xe10001<br/>writes u_e10108:8<br/>inputs u_e10100:8, 0x8:8"]
F0_O3["metadata_dispatch_A / O3 LOAD<br/>ram:0xe10002<br/>writes u_e10110:8<br/>inputs 0x1:8, u_e10108:8"]
class F0_O3 loadStoreOperation;
F0_O5["metadata_dispatch_A / O5 CALLIND<br/>ram:0xe10004<br/>inputs u_e10110:8"]
F3_V1(["metadata_target_A / V1 SSA output<br/>u_e20100:8<br/>def O1"])
F3_V2(["metadata_target_A / V2 SSA output<br/>u_e20108:8<br/>def O2"])
F3_V3(["metadata_target_A / V3 SSA output<br/>RAX<br/>def O3"])
F3_V4(["metadata_target_A / V4 local entry<br/>RCX"])
class F3_V4 entryPoint;
F3_O1["metadata_target_A / O1 INT_ADD<br/>ram:0xe20000<br/>writes u_e20100:8<br/>inputs RCX, 0x20:8"]
F3_O2["metadata_target_A / O2 LOAD<br/>ram:0xe20001<br/>writes u_e20108:8<br/>inputs 0x1:8, u_e20100:8"]
class F3_O2 loadStoreOperation;
F3_O3["metadata_target_A / O3 COPY<br/>ram:0xe20002<br/>writes RAX<br/>inputs u_e20108:8"]
F0_V1 -->|value / def-use / must| F0_O2
F0_V2 -->|address / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O5
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
F0_O5 -.->|call input / may / call chain metadata_dispatch_A@ram:14745600/g:1/call:14745604:0| F3_V4
F3_V1 -->|address / must / call chain metadata_dispatch_A@ram:14745600/g:1/call:14745604:0| F3_O2
F3_V2 -->|value / def-use / must / call chain metadata_dispatch_A@ram:14745600/g:1/call:14745604:0| F3_O3
F3_V4 -->|value / def-use / must / call chain metadata_dispatch_A@ram:14745600/g:1/call:14745604:0| F3_O1
F3_O1 -->|value / def-use / must / call chain metadata_dispatch_A@ram:14745600/g:1/call:14745604:0| F3_V1
F3_O2 -->|value / def-use / must / call chain metadata_dispatch_A@ram:14745600/g:1/call:14745604:0| F3_V2
F3_O3 -->|value / def-use / must / call chain metadata_dispatch_A@ram:14745600/g:1/call:14745604:0| F3_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: metadata_dispatch_A / V3 SSA output / u_e10110:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **9**; nodes: **9**; edges: **10**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["metadata_dispatch_A / V1 SSA output<br/>u_e10100:8<br/>def O1"])
F0_V2(["metadata_dispatch_A / V2 SSA output<br/>u_e10108:8<br/>def O2"])
F0_V3(("metadata_dispatch_A / V3 SSA output<br/>u_e10110:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V5(["metadata_dispatch_A / V5 constant<br/>0x1:8<br/>0x1"])
class F0_V5 constantValue;
F0_V6(["metadata_dispatch_A / V6 constant<br/>0xe01000:8<br/>0xe01000"])
class F0_V6 constantValue;
F0_V7(["metadata_dispatch_A / V7 constant<br/>0x8:8<br/>0x8"])
class F0_V7 constantValue;
F0_O1["metadata_dispatch_A / O1 LOAD<br/>ram:0xe10000<br/>writes u_e10100:8<br/>inputs 0x1:8, 0xe01000:8"]
class F0_O1 loadStoreOperation;
F0_O2["metadata_dispatch_A / O2 INT_ADD<br/>ram:0xe10001<br/>writes u_e10108:8<br/>inputs u_e10100:8, 0x8:8"]
F0_O3["metadata_dispatch_A / O3 LOAD<br/>ram:0xe10002<br/>writes u_e10110:8<br/>inputs 0x1:8, u_e10108:8"]
class F0_O3 loadStoreOperation;
F0_O2 -->|value / def-use / must| F0_V1
F0_O3 -->|address / must| F0_V2
F0_O1 -->|value / def-use / must| F0_V5
F0_O3 -->|value / def-use / must| F0_V5
F0_O1 -->|address / must| F0_V6
F0_O2 -->|value / def-use / must| F0_V7
F0_V1 -->|value / def-use / must| F0_O1
F0_O3 -.->|memory contents / unknown| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
F0_V3 -->|value / def-use / must| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **9**; nodes: **9**; edges: **8**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("metadata_dispatch_A / V3 SSA output<br/>u_e10110:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_O5["metadata_dispatch_A / O5 CALLIND<br/>ram:0xe10004<br/>inputs u_e10110:8"]
F3_V1(["metadata_target_A / V1 SSA output<br/>u_e20100:8<br/>def O1"])
F3_V2(["metadata_target_A / V2 SSA output<br/>u_e20108:8<br/>def O2"])
F3_V3(["metadata_target_A / V3 SSA output<br/>RAX<br/>def O3"])
F3_V4(["metadata_target_A / V4 local entry<br/>RCX"])
class F3_V4 entryPoint;
F3_O1["metadata_target_A / O1 INT_ADD<br/>ram:0xe20000<br/>writes u_e20100:8<br/>inputs RCX, 0x20:8"]
F3_O2["metadata_target_A / O2 LOAD<br/>ram:0xe20001<br/>writes u_e20108:8<br/>inputs 0x1:8, u_e20100:8"]
class F3_O2 loadStoreOperation;
F3_O3["metadata_target_A / O3 COPY<br/>ram:0xe20002<br/>writes RAX<br/>inputs u_e20108:8"]
F0_V3 -->|value / def-use / must| F0_O5
F0_O5 -.->|call input / may / call chain metadata_dispatch_A@ram:14745600/g:1/call:14745604:0| F3_V4
F3_V1 -->|address / must / call chain metadata_dispatch_A@ram:14745600/g:1/call:14745604:0| F3_O2
F3_V2 -->|value / def-use / must / call chain metadata_dispatch_A@ram:14745600/g:1/call:14745604:0| F3_O3
F3_V4 -->|value / def-use / must / call chain metadata_dispatch_A@ram:14745600/g:1/call:14745604:0| F3_O1
F3_O1 -->|value / def-use / must / call chain metadata_dispatch_A@ram:14745600/g:1/call:14745604:0| F3_V1
F3_O2 -->|value / def-use / must / call chain metadata_dispatch_A@ram:14745600/g:1/call:14745604:0| F3_V2
F3_O3 -->|value / def-use / must / call chain metadata_dispatch_A@ram:14745600/g:1/call:14745604:0| F3_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 3: metadata_dispatch_B / V1 SSA output / u_e10200:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(("metadata_dispatch_B / V1 SSA output<br/>u_e10200:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F1_V5(["metadata_dispatch_B / V5 constant<br/>0x1:8<br/>0x1"])
class F1_V5 constantValue;
F1_V6(["metadata_dispatch_B / V6 constant<br/>0xe01100:8<br/>0xe01100"])
class F1_V6 constantValue;
F1_O1["metadata_dispatch_B / O1 LOAD<br/>ram:0xe10100<br/>writes u_e10200:8<br/>inputs 0x1:8, 0xe01100:8"]
class F1_O1 loadStoreOperation;
F1_O1 -->|value / def-use / must| F1_V5
F1_O1 -->|address / must| F1_V6
F1_V1 -->|value / def-use / must| F1_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **13**; nodes: **13**; edges: **12**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(("metadata_dispatch_B / V1 SSA output<br/>u_e10200:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F1_V2(["metadata_dispatch_B / V2 SSA output<br/>u_e10208:8<br/>def O2"])
F1_V3(["metadata_dispatch_B / V3 SSA output<br/>u_e10210:8<br/>def O3"])
F1_O2["metadata_dispatch_B / O2 INT_ADD<br/>ram:0xe10101<br/>writes u_e10208:8<br/>inputs u_e10200:8, 0x8:8"]
F1_O3["metadata_dispatch_B / O3 LOAD<br/>ram:0xe10102<br/>writes u_e10210:8<br/>inputs 0x1:8, u_e10208:8"]
class F1_O3 loadStoreOperation;
F1_O5["metadata_dispatch_B / O5 CALLIND<br/>ram:0xe10104<br/>inputs u_e10210:8"]
F4_V1(["metadata_target_B / V1 SSA output<br/>u_e20200:8<br/>def O1"])
F4_V2(["metadata_target_B / V2 SSA output<br/>u_e20208:8<br/>def O2"])
F4_V3(["metadata_target_B / V3 SSA output<br/>RAX<br/>def O3"])
F4_V4(["metadata_target_B / V4 local entry<br/>RCX"])
class F4_V4 entryPoint;
F4_O1["metadata_target_B / O1 INT_ADD<br/>ram:0xe20100<br/>writes u_e20200:8<br/>inputs RCX, 0x20:8"]
F4_O2["metadata_target_B / O2 LOAD<br/>ram:0xe20101<br/>writes u_e20208:8<br/>inputs 0x1:8, u_e20200:8"]
class F4_O2 loadStoreOperation;
F4_O3["metadata_target_B / O3 COPY<br/>ram:0xe20102<br/>writes RAX<br/>inputs u_e20208:8"]
F1_V1 -->|value / def-use / must| F1_O2
F1_V2 -->|address / must| F1_O3
F1_V3 -->|value / def-use / must| F1_O5
F1_O2 -->|value / def-use / must| F1_V2
F1_O3 -->|value / def-use / must| F1_V3
F1_O5 -.->|call input / may / call chain metadata_dispatch_B@ram:14745856/g:2/call:14745860:0| F4_V4
F4_V1 -->|address / must / call chain metadata_dispatch_B@ram:14745856/g:2/call:14745860:0| F4_O2
F4_V2 -->|value / def-use / must / call chain metadata_dispatch_B@ram:14745856/g:2/call:14745860:0| F4_O3
F4_V4 -->|value / def-use / must / call chain metadata_dispatch_B@ram:14745856/g:2/call:14745860:0| F4_O1
F4_O1 -->|value / def-use / must / call chain metadata_dispatch_B@ram:14745856/g:2/call:14745860:0| F4_V1
F4_O2 -->|value / def-use / must / call chain metadata_dispatch_B@ram:14745856/g:2/call:14745860:0| F4_V2
F4_O3 -->|value / def-use / must / call chain metadata_dispatch_B@ram:14745856/g:2/call:14745860:0| F4_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V1_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V1_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 4: metadata_dispatch_B / V3 SSA output / u_e10210:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **9**; nodes: **9**; edges: **10**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["metadata_dispatch_B / V1 SSA output<br/>u_e10200:8<br/>def O1"])
F1_V2(["metadata_dispatch_B / V2 SSA output<br/>u_e10208:8<br/>def O2"])
F1_V3(("metadata_dispatch_B / V3 SSA output<br/>u_e10210:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F1_V3 traversalOrigin;
F1_V5(["metadata_dispatch_B / V5 constant<br/>0x1:8<br/>0x1"])
class F1_V5 constantValue;
F1_V6(["metadata_dispatch_B / V6 constant<br/>0xe01100:8<br/>0xe01100"])
class F1_V6 constantValue;
F1_V7(["metadata_dispatch_B / V7 constant<br/>0x8:8<br/>0x8"])
class F1_V7 constantValue;
F1_O1["metadata_dispatch_B / O1 LOAD<br/>ram:0xe10100<br/>writes u_e10200:8<br/>inputs 0x1:8, 0xe01100:8"]
class F1_O1 loadStoreOperation;
F1_O2["metadata_dispatch_B / O2 INT_ADD<br/>ram:0xe10101<br/>writes u_e10208:8<br/>inputs u_e10200:8, 0x8:8"]
F1_O3["metadata_dispatch_B / O3 LOAD<br/>ram:0xe10102<br/>writes u_e10210:8<br/>inputs 0x1:8, u_e10208:8"]
class F1_O3 loadStoreOperation;
F1_O2 -->|value / def-use / must| F1_V1
F1_O3 -->|address / must| F1_V2
F1_O1 -->|value / def-use / must| F1_V5
F1_O3 -->|value / def-use / must| F1_V5
F1_O1 -->|address / must| F1_V6
F1_O2 -->|value / def-use / must| F1_V7
F1_V1 -->|value / def-use / must| F1_O1
F1_O3 -.->|memory contents / unknown| F1_O1
F1_V2 -->|value / def-use / must| F1_O2
F1_V3 -->|value / def-use / must| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **9**; nodes: **9**; edges: **8**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V3(("metadata_dispatch_B / V3 SSA output<br/>u_e10210:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F1_V3 traversalOrigin;
F1_O5["metadata_dispatch_B / O5 CALLIND<br/>ram:0xe10104<br/>inputs u_e10210:8"]
F4_V1(["metadata_target_B / V1 SSA output<br/>u_e20200:8<br/>def O1"])
F4_V2(["metadata_target_B / V2 SSA output<br/>u_e20208:8<br/>def O2"])
F4_V3(["metadata_target_B / V3 SSA output<br/>RAX<br/>def O3"])
F4_V4(["metadata_target_B / V4 local entry<br/>RCX"])
class F4_V4 entryPoint;
F4_O1["metadata_target_B / O1 INT_ADD<br/>ram:0xe20100<br/>writes u_e20200:8<br/>inputs RCX, 0x20:8"]
F4_O2["metadata_target_B / O2 LOAD<br/>ram:0xe20101<br/>writes u_e20208:8<br/>inputs 0x1:8, u_e20200:8"]
class F4_O2 loadStoreOperation;
F4_O3["metadata_target_B / O3 COPY<br/>ram:0xe20102<br/>writes RAX<br/>inputs u_e20208:8"]
F1_V3 -->|value / def-use / must| F1_O5
F1_O5 -.->|call input / may / call chain metadata_dispatch_B@ram:14745856/g:2/call:14745860:0| F4_V4
F4_V1 -->|address / must / call chain metadata_dispatch_B@ram:14745856/g:2/call:14745860:0| F4_O2
F4_V2 -->|value / def-use / must / call chain metadata_dispatch_B@ram:14745856/g:2/call:14745860:0| F4_O3
F4_V4 -->|value / def-use / must / call chain metadata_dispatch_B@ram:14745856/g:2/call:14745860:0| F4_O1
F4_O1 -->|value / def-use / must / call chain metadata_dispatch_B@ram:14745856/g:2/call:14745860:0| F4_V1
F4_O2 -->|value / def-use / must / call chain metadata_dispatch_B@ram:14745856/g:2/call:14745860:0| F4_V2
F4_O3 -->|value / def-use / must / call chain metadata_dispatch_B@ram:14745856/g:2/call:14745860:0| F4_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V3_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V3_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 5: metadata_dispatch_C / V1 SSA output / u_e10300:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(("metadata_dispatch_C / V1 SSA output<br/>u_e10300:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F2_V1 traversalOrigin;
F2_V5(["metadata_dispatch_C / V5 constant<br/>0x1:8<br/>0x1"])
class F2_V5 constantValue;
F2_V6(["metadata_dispatch_C / V6 constant<br/>0xe01200:8<br/>0xe01200"])
class F2_V6 constantValue;
F2_O1["metadata_dispatch_C / O1 LOAD<br/>ram:0xe10200<br/>writes u_e10300:8<br/>inputs 0x1:8, 0xe01200:8"]
class F2_O1 loadStoreOperation;
F2_O1 -->|value / def-use / must| F2_V5
F2_O1 -->|address / must| F2_V6
F2_V1 -->|value / def-use / must| F2_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **13**; nodes: **13**; edges: **12**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(("metadata_dispatch_C / V1 SSA output<br/>u_e10300:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F2_V1 traversalOrigin;
F2_V2(["metadata_dispatch_C / V2 SSA output<br/>u_e10308:8<br/>def O2"])
F2_V3(["metadata_dispatch_C / V3 SSA output<br/>u_e10310:8<br/>def O3"])
F2_O2["metadata_dispatch_C / O2 INT_ADD<br/>ram:0xe10201<br/>writes u_e10308:8<br/>inputs u_e10300:8, 0x8:8"]
F2_O3["metadata_dispatch_C / O3 LOAD<br/>ram:0xe10202<br/>writes u_e10310:8<br/>inputs 0x1:8, u_e10308:8"]
class F2_O3 loadStoreOperation;
F2_O5["metadata_dispatch_C / O5 CALLIND<br/>ram:0xe10204<br/>inputs u_e10310:8"]
F5_V1(["metadata_target_C / V1 SSA output<br/>u_e20300:8<br/>def O1"])
F5_V2(["metadata_target_C / V2 SSA output<br/>u_e20308:8<br/>def O2"])
F5_V3(["metadata_target_C / V3 SSA output<br/>RAX<br/>def O3"])
F5_V4(["metadata_target_C / V4 local entry<br/>RCX"])
class F5_V4 entryPoint;
F5_O1["metadata_target_C / O1 INT_ADD<br/>ram:0xe20200<br/>writes u_e20300:8<br/>inputs RCX, 0x20:8"]
F5_O2["metadata_target_C / O2 LOAD<br/>ram:0xe20201<br/>writes u_e20308:8<br/>inputs 0x1:8, u_e20300:8"]
class F5_O2 loadStoreOperation;
F5_O3["metadata_target_C / O3 COPY<br/>ram:0xe20202<br/>writes RAX<br/>inputs u_e20308:8"]
F2_V1 -->|value / def-use / must| F2_O2
F2_V2 -->|address / must| F2_O3
F2_V3 -->|value / def-use / must| F2_O5
F2_O2 -->|value / def-use / must| F2_V2
F2_O3 -->|value / def-use / must| F2_V3
F2_O5 -.->|call input / may / call chain metadata_dispatch_C@ram:14746112/g:3/call:14746116:0| F5_V4
F5_V1 -->|address / must / call chain metadata_dispatch_C@ram:14746112/g:3/call:14746116:0| F5_O2
F5_V2 -->|value / def-use / must / call chain metadata_dispatch_C@ram:14746112/g:3/call:14746116:0| F5_O3
F5_V4 -->|value / def-use / must / call chain metadata_dispatch_C@ram:14746112/g:3/call:14746116:0| F5_O1
F5_O1 -->|value / def-use / must / call chain metadata_dispatch_C@ram:14746112/g:3/call:14746116:0| F5_V1
F5_O2 -->|value / def-use / must / call chain metadata_dispatch_C@ram:14746112/g:3/call:14746116:0| F5_V2
F5_O3 -->|value / def-use / must / call chain metadata_dispatch_C@ram:14746112/g:3/call:14746116:0| F5_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V1_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V1_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 6: metadata_dispatch_C / V3 SSA output / u_e10310:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **9**; nodes: **9**; edges: **10**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["metadata_dispatch_C / V1 SSA output<br/>u_e10300:8<br/>def O1"])
F2_V2(["metadata_dispatch_C / V2 SSA output<br/>u_e10308:8<br/>def O2"])
F2_V3(("metadata_dispatch_C / V3 SSA output<br/>u_e10310:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F2_V3 traversalOrigin;
F2_V5(["metadata_dispatch_C / V5 constant<br/>0x1:8<br/>0x1"])
class F2_V5 constantValue;
F2_V6(["metadata_dispatch_C / V6 constant<br/>0xe01200:8<br/>0xe01200"])
class F2_V6 constantValue;
F2_V7(["metadata_dispatch_C / V7 constant<br/>0x8:8<br/>0x8"])
class F2_V7 constantValue;
F2_O1["metadata_dispatch_C / O1 LOAD<br/>ram:0xe10200<br/>writes u_e10300:8<br/>inputs 0x1:8, 0xe01200:8"]
class F2_O1 loadStoreOperation;
F2_O2["metadata_dispatch_C / O2 INT_ADD<br/>ram:0xe10201<br/>writes u_e10308:8<br/>inputs u_e10300:8, 0x8:8"]
F2_O3["metadata_dispatch_C / O3 LOAD<br/>ram:0xe10202<br/>writes u_e10310:8<br/>inputs 0x1:8, u_e10308:8"]
class F2_O3 loadStoreOperation;
F2_O2 -->|value / def-use / must| F2_V1
F2_O3 -->|address / must| F2_V2
F2_O1 -->|value / def-use / must| F2_V5
F2_O3 -->|value / def-use / must| F2_V5
F2_O1 -->|address / must| F2_V6
F2_O2 -->|value / def-use / must| F2_V7
F2_V1 -->|value / def-use / must| F2_O1
F2_O3 -.->|memory contents / unknown| F2_O1
F2_V2 -->|value / def-use / must| F2_O2
F2_V3 -->|value / def-use / must| F2_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **9**; nodes: **9**; edges: **8**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V3(("metadata_dispatch_C / V3 SSA output<br/>u_e10310:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F2_V3 traversalOrigin;
F2_O5["metadata_dispatch_C / O5 CALLIND<br/>ram:0xe10204<br/>inputs u_e10310:8"]
F5_V1(["metadata_target_C / V1 SSA output<br/>u_e20300:8<br/>def O1"])
F5_V2(["metadata_target_C / V2 SSA output<br/>u_e20308:8<br/>def O2"])
F5_V3(["metadata_target_C / V3 SSA output<br/>RAX<br/>def O3"])
F5_V4(["metadata_target_C / V4 local entry<br/>RCX"])
class F5_V4 entryPoint;
F5_O1["metadata_target_C / O1 INT_ADD<br/>ram:0xe20200<br/>writes u_e20300:8<br/>inputs RCX, 0x20:8"]
F5_O2["metadata_target_C / O2 LOAD<br/>ram:0xe20201<br/>writes u_e20308:8<br/>inputs 0x1:8, u_e20300:8"]
class F5_O2 loadStoreOperation;
F5_O3["metadata_target_C / O3 COPY<br/>ram:0xe20202<br/>writes RAX<br/>inputs u_e20308:8"]
F2_V3 -->|value / def-use / must| F2_O5
F2_O5 -.->|call input / may / call chain metadata_dispatch_C@ram:14746112/g:3/call:14746116:0| F5_V4
F5_V1 -->|address / must / call chain metadata_dispatch_C@ram:14746112/g:3/call:14746116:0| F5_O2
F5_V2 -->|value / def-use / must / call chain metadata_dispatch_C@ram:14746112/g:3/call:14746116:0| F5_O3
F5_V4 -->|value / def-use / must / call chain metadata_dispatch_C@ram:14746112/g:3/call:14746116:0| F5_O1
F5_O1 -->|value / def-use / must / call chain metadata_dispatch_C@ram:14746112/g:3/call:14746116:0| F5_V1
F5_O2 -->|value / def-use / must / call chain metadata_dispatch_C@ram:14746112/g:3/call:14746116:0| F5_V2
F5_O3 -->|value / def-use / must / call chain metadata_dispatch_C@ram:14746112/g:3/call:14746116:0| F5_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V3_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V3_FORWARD_FRONTIER_0 traversalFrontier;
```

