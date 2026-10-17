# Global DFG Integration Report: MultipleInheritanceSecondaryVptrRebasesToCompleteObject

A fixed machine-image object has a primary vptr at +0x00 and a secondary vptr at +0x10. The secondary table resolves to a thunk that subtracts 0x10 before the complete-object implementation reads health at +0x20. The report keeps both dispatch routes and pointer views separately navigable.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["mi_primary_virtual_call<br/>ram:0xc10000"])
CALL_F1(["mi_secondary_virtual_call<br/>ram:0xc11000"])
CALL_F2(["mi_get_id<br/>ram:0xc20000"])
CALL_F3(["mi_secondary_get_health_thunk<br/>ram:0xc21000"])
CALL_F4(["mi_get_health<br/>ram:0xc22000"])
CALL_F0 -->|O5 at ram:0xc10003 / listed candidate| CALL_F2
CALL_UNKNOWN_F0_C0{{"Residual target/effect unknown"}}
CALL_F0 -.->|O5 at ram:0xc10003 / residual unknown| CALL_UNKNOWN_F0_C0
CALL_F1 -->|O5 at ram:0xc11003 / listed candidate| CALL_F3
CALL_UNKNOWN_F1_C0{{"Residual target/effect unknown"}}
CALL_F1 -.->|O5 at ram:0xc11003 / residual unknown| CALL_UNKNOWN_F1_C0
CALL_F3 -->|O3 at ram:0xc21002 / direct| CALL_F4
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_F4 reportFunction;
class CALL_UNKNOWN_F0_C0 unresolvedTarget;
class CALL_UNKNOWN_F1_C0 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-a563f722c1b1b5e2280912c17119df286bc8f4689ea1d09a5d38691c42a7c248` (epoch 1) pinned to Global DFG target revision 6. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| mi_primary_virtual_call | none | no | none |
| mi_secondary_virtual_call | none | no | none |
| mi_get_id | none | no | none |
| mi_secondary_get_health_thunk | none | no | none |
| mi_get_health | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| mi_primary_virtual_call | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| mi_secondary_virtual_call | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| mi_get_id | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| mi_secondary_get_health_thunk | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| mi_get_health | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| mi_primary_virtual_call | ram:0xc10000 | 2 | 6 | 7 | 1 | 2 | yes |
| mi_secondary_virtual_call | ram:0xc11000 | 2 | 6 | 7 | 1 | 2 | yes |
| mi_get_id | ram:0xc20000 | 1 | 4 | 7 | 0 | 1 | yes |
| mi_secondary_get_health_thunk | ram:0xc21000 | 2 | 4 | 6 | 1 | 0 | yes |
| mi_get_health | ram:0xc22000 | 1 | 4 | 7 | 0 | 1 | yes |

## Query observations

- The secondary CALLIND's vptr read, table-slot read, target candidate, receiver binding, -0x10 thunk, and complete-object +0x20 field read are retained as separate evidence.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| mi_primary_virtual_call@ram:12648448/g:4/call:12648451:0 | mi_get_id | `RCX` | No direct callee LOAD supplied | mi_primary_virtual_call SSA output V1 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| mi_secondary_virtual_call@ram:12652544/g:5/call:12652547:0 | mi_secondary_get_health_thunk | `RCX` | No direct callee LOAD supplied | mi_secondary_virtual_call SSA output V1 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| mi_secondary_get_health_thunk@ram:12718080/g:2/call:12718082:0 | mi_get_health | `RCX` | No direct callee LOAD supplied | mi_secondary_get_health_thunk SSA output V2 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function mi_primary_virtual_call

Entry: ram:0xc10000; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
typedef unsigned long long (*codeptr)(void *);
struct fx_PrimaryImage { codeptr *vptr; unsigned long long id; };
struct fx_SecondaryImage { codeptr *vptr; unsigned int faction; unsigned int padding; };
struct fx_MIEnemyImage { struct fx_PrimaryImage primary; struct fx_SecondaryImage secondary; unsigned long long health; };
unsigned long long call_primary(fx_MIEnemyImage *complete) {
    return complete->primary.vptr[0](complete);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xc10000 | 0 | COPY | RCX | 0xc00000:8 |
| ram:0xc10001 | 0 | LOAD | u_c10100:8 | 0x1:8, 0xc00000:8 |
| ram:0xc10002 | 0 | INT_ADD | u_c10108:8 | u_c10100:8, 0x0:8 |
| ram:0xc10002 | 1 | LOAD | u_c10110:8 | 0x1:8, u_c10108:8 |
| ram:0xc10003 | 0 | CALLIND | — | u_c10110:8 |
| ram:0xc10004 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xc10000 … ram:0xc10003\nops=5"]
F0_B2["B2\nram:0xc10004 … ram:0xc10004\nops=1"]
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
F0_V1["V1 SSA output\nRCX"]
F0_V5["V5 constant\n0xc00000:8\n0xc00000"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x1:8\n0x1"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x0:8\n0x0"]
class F0_V7 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_ADD\nB1"]
F0_O4["O4 LOAD\nB1"]
class F0_O4 loadStoreOperation;
F0_O5["O5 CALLIND\nB1"]
F0_O6["O6 RETURN\nB2"]
F0_V5 -->|input 0| F0_O1
F0_O1 -->|writes RCX| F0_V1
F0_V6 -->|input 0| F0_O2
F0_V5 -->|input 1| F0_O2
F0_O2 -->|writes u_c10100:8 / input 0| F0_O3
F0_V7 -->|input 1| F0_O3
F0_V6 -->|input 0| F0_O4
F0_O3 -->|writes u_c10108:8 / input 1| F0_O4
F0_O4 -->|writes u_c10110:8 / input 0| F0_O5
F0_V7 -->|input 0| F0_O6
F0_GM_ram_12582912_8{{"GLOBAL ram [0xc00000, 0xc00008&#41;"}}
class F0_GM_ram_12582912_8 globalMemory;
F0_GM_ram_12582912_8 -->|LOAD reads ram:0xc00000 &#40;8 bytes&#41;| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xc10000 + 0 | COPY | V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xc10001 + 0 | LOAD | V6, V5 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xc10002 + 0 | INT_ADD | V2, V7 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xc10002 + 1 | LOAD | V6, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xc10003 + 0 | CALLIND | V4 | — | true | exact under CFG |
| O6 | B2 | ram:0xc10004 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RCX | O1 | — |  | yes |
| V2 | SSA output | u_c10100:8 | O2 | — |  | yes |
| V3 | SSA output | u_c10108:8 | O3 | — |  | yes |
| V4 | SSA output | u_c10110:8 | O4 | — |  | yes |
| V5 | constant | 0xc00000:8 | — | 0xc00000 |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| mi_primary_virtual_call@ram:12648448/g:4/call:12648451:0 | 1 | O5 | V4 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V5 | V2 | 8 | none observed | no |
| M2 | O4 | LOAD | V3 | V4 | 8 | M1 | no |

## Function mi_secondary_virtual_call

Entry: ram:0xc11000; local graph revision: 5; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
typedef unsigned long long (*codeptr)(void *);
struct fx_SecondaryImage { codeptr *vptr; unsigned int faction; unsigned int padding; };
unsigned long long call_secondary(fx_SecondaryImage *view) {
    return view->vptr[0](view);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xc11000 | 0 | COPY | RCX | 0xc00010:8 |
| ram:0xc11001 | 0 | LOAD | u_c11100:8 | 0x1:8, 0xc00010:8 |
| ram:0xc11002 | 0 | INT_ADD | u_c11108:8 | u_c11100:8, 0x0:8 |
| ram:0xc11002 | 1 | LOAD | u_c11110:8 | 0x1:8, u_c11108:8 |
| ram:0xc11003 | 0 | CALLIND | — | u_c11110:8 |
| ram:0xc11004 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xc11000 … ram:0xc11003\nops=5"]
F1_B2["B2\nram:0xc11004 … ram:0xc11004\nops=1"]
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
F1_V1["V1 SSA output\nRCX"]
F1_V5["V5 constant\n0xc00010:8\n0xc00010"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x1:8\n0x1"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x0:8\n0x0"]
class F1_V7 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 INT_ADD\nB1"]
F1_O4["O4 LOAD\nB1"]
class F1_O4 loadStoreOperation;
F1_O5["O5 CALLIND\nB1"]
F1_O6["O6 RETURN\nB2"]
F1_V5 -->|input 0| F1_O1
F1_O1 -->|writes RCX| F1_V1
F1_V6 -->|input 0| F1_O2
F1_V5 -->|input 1| F1_O2
F1_O2 -->|writes u_c11100:8 / input 0| F1_O3
F1_V7 -->|input 1| F1_O3
F1_V6 -->|input 0| F1_O4
F1_O3 -->|writes u_c11108:8 / input 1| F1_O4
F1_O4 -->|writes u_c11110:8 / input 0| F1_O5
F1_V7 -->|input 0| F1_O6
F1_GM_ram_12582928_8{{"GLOBAL ram [0xc00010, 0xc00018&#41;"}}
class F1_GM_ram_12582928_8 globalMemory;
F1_GM_ram_12582928_8 -->|LOAD reads ram:0xc00010 &#40;8 bytes&#41;| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xc11000 + 0 | COPY | V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xc11001 + 0 | LOAD | V6, V5 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xc11002 + 0 | INT_ADD | V2, V7 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xc11002 + 1 | LOAD | V6, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xc11003 + 0 | CALLIND | V4 | — | true | exact under CFG |
| O6 | B2 | ram:0xc11004 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RCX | O1 | — |  | yes |
| V2 | SSA output | u_c11100:8 | O2 | — |  | yes |
| V3 | SSA output | u_c11108:8 | O3 | — |  | yes |
| V4 | SSA output | u_c11110:8 | O4 | — |  | yes |
| V5 | constant | 0xc00010:8 | — | 0xc00010 |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| mi_secondary_virtual_call@ram:12652544/g:5/call:12652547:0 | 1 | O5 | V4 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V5 | V2 | 8 | none observed | no |
| M2 | O4 | LOAD | V3 | V4 | 8 | M1 | no |

## Function mi_get_id

Entry: ram:0xc20000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned long long fx_enemy_get_id(unsigned char *complete_this) {
    return *(unsigned long long *)(complete_this + 0x08);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xc20000 | 0 | INT_ADD | u_c20100:8 | RCX, 0x8:8 |
| ram:0xc20001 | 0 | LOAD | u_c20108:8 | 0x1:8, u_c20100:8 |
| ram:0xc20002 | 0 | COPY | RAX | u_c20108:8 |
| ram:0xc20002 | 1 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xc20000 … ram:0xc20002\nops=4"]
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
F2_V5["V5 constant\n0x8:8\n0x8"]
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
F2_O1 -->|writes u_c20100:8 / input 1| F2_O2
F2_O2 -->|writes u_c20108:8 / input 0| F2_O3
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
| O1 | B1 | ram:0xc20000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xc20001 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xc20002 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xc20002 + 1 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_c20100:8 | O1 | — |  | yes |
| V2 | SSA output | u_c20108:8 | O2 | — |  | yes |
| V3 | SSA output | RAX | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x8:8 | — | 0x8 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_c20100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_c20108:8 |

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

## Function mi_secondary_get_health_thunk

Entry: ram:0xc21000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned long long fx_enemy_secondary_get_health_thunk(unsigned char *secondary_this) {
    return fx_enemy_get_health(secondary_this - 0x10);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xc21000 | 0 | INT_ADD | u_c21100:8 | RCX, 0xfffffffffffffff0:8 |
| ram:0xc21001 | 0 | COPY | RCX | u_c21100:8 |
| ram:0xc21002 | 0 | CALL | — | 0xc22000:8 |
| ram:0xc21003 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0xc21000 … ram:0xc21002\nops=3"]
F3_B2["B2\nram:0xc21003 … ram:0xc21003\nops=1"]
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
F3_V2["V2 SSA output\nRCX"]
F3_V3["V3 local entry\nRCX"]
class F3_V3 entryPoint;
F3_V4["V4 constant\n0xfffffffffffffff0:8\n0xfffffffffffffff0"]
class F3_V4 constantValue;
F3_V5["V5 constant\n0xc22000:8\n0xc22000"]
class F3_V5 constantValue;
F3_V6["V6 constant\n0x0:8\n0x0"]
class F3_V6 constantValue;
F3_O1["O1 INT_ADD\nB1"]
F3_O2["O2 COPY\nB1"]
F3_O3["O3 CALL\nB1"]
F3_O4["O4 RETURN\nB2"]
F3_V3 -->|input 0| F3_O1
F3_V4 -->|input 1| F3_O1
F3_O1 -->|writes u_c21100:8 / input 0| F3_O2
F3_O2 -->|writes RCX| F3_V2
F3_V5 -->|input 0| F3_O3
F3_V6 -->|input 0| F3_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xc21000 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xc21001 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xc21002 + 0 | CALL | V5 | — | true | exact under CFG |
| O4 | B2 | ram:0xc21003 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_c21100:8 | O1 | — |  | yes |
| V2 | SSA output | RCX | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0xfffffffffffffff0:8 | — | 0xfffffffffffffff0 |  | yes |
| V5 | constant | 0xc22000:8 | — | 0xc22000 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 COPY input[0] | V1 | u_c21100:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| mi_secondary_get_health_thunk@ram:12718080/g:2/call:12718082:0 | 0 | O3 | V5 | 0xc22000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function mi_get_health

Entry: ram:0xc22000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned long long fx_enemy_get_health(unsigned char *complete_this) {
    return *(unsigned long long *)(complete_this + 0x20);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xc22000 | 0 | INT_ADD | u_c22100:8 | RCX, 0x20:8 |
| ram:0xc22001 | 0 | LOAD | u_c22108:8 | 0x1:8, u_c22100:8 |
| ram:0xc22002 | 0 | COPY | RAX | u_c22108:8 |
| ram:0xc22002 | 1 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F4_ENTRY([function entry])
F4_B1["B1\nram:0xc22000 … ram:0xc22002\nops=4"]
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
F4_O1 -->|writes u_c22100:8 / input 1| F4_O2
F4_O2 -->|writes u_c22108:8 / input 0| F4_O3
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
| O1 | B1 | ram:0xc22000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xc22001 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xc22002 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xc22002 + 1 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_c22100:8 | O1 | — |  | yes |
| V2 | SSA output | u_c22108:8 | O2 | — |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_c22100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_c22108:8 |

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


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: mi_secondary_virtual_call / V4 SSA output / u_c11110:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **9**; nodes: **9**; edges: **10**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V2(["mi_secondary_virtual_call / V2 SSA output<br/>u_c11100:8<br/>def O2"])
F1_V3(["mi_secondary_virtual_call / V3 SSA output<br/>u_c11108:8<br/>def O3"])
F1_V4(("mi_secondary_virtual_call / V4 SSA output<br/>u_c11110:8<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F1_V4 traversalOrigin;
F1_V5(["mi_secondary_virtual_call / V5 constant<br/>0xc00010:8<br/>0xc00010"])
class F1_V5 constantValue;
F1_V6(["mi_secondary_virtual_call / V6 constant<br/>0x1:8<br/>0x1"])
class F1_V6 constantValue;
F1_V7(["mi_secondary_virtual_call / V7 constant<br/>0x0:8<br/>0x0"])
class F1_V7 constantValue;
F1_O2["mi_secondary_virtual_call / O2 LOAD<br/>ram:0xc11001<br/>writes u_c11100:8<br/>inputs 0x1:8, 0xc00010:8"]
class F1_O2 loadStoreOperation;
F1_O3["mi_secondary_virtual_call / O3 INT_ADD<br/>ram:0xc11002<br/>writes u_c11108:8<br/>inputs u_c11100:8, 0x0:8"]
F1_O4["mi_secondary_virtual_call / O4 LOAD<br/>ram:0xc11002<br/>writes u_c11110:8<br/>inputs 0x1:8, u_c11108:8"]
class F1_O4 loadStoreOperation;
F1_O3 -->|value / def-use / must| F1_V2
F1_O4 -->|address / must| F1_V3
F1_O2 -->|address / must| F1_V5
F1_O2 -->|value / def-use / must| F1_V6
F1_O4 -->|value / def-use / must| F1_V6
F1_O3 -->|value / def-use / must| F1_V7
F1_V2 -->|value / def-use / must| F1_O2
F1_O4 -.->|memory contents / unknown| F1_O2
F1_V3 -->|value / def-use / must| F1_O3
F1_V4 -->|value / def-use / must| F1_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V4_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: mi_secondary_virtual_call / V6 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F1_V6 -.->|incomplete frontier| F1_V4_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V4_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **20**; nodes: **14**; edges: **13**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F4_V1(["mi_get_health / V1 SSA output<br/>u_c22100:8<br/>def O1"])
F4_V2(["mi_get_health / V2 SSA output<br/>u_c22108:8<br/>def O2"])
F4_V3(["mi_get_health / V3 SSA output<br/>RAX<br/>def O3"])
F4_V4(["mi_get_health / V4 local entry<br/>RCX"])
class F4_V4 entryPoint;
F4_O1["mi_get_health / O1 INT_ADD<br/>ram:0xc22000<br/>writes u_c22100:8<br/>inputs RCX, 0x20:8"]
F4_O2["mi_get_health / O2 LOAD<br/>ram:0xc22001<br/>writes u_c22108:8<br/>inputs 0x1:8, u_c22100:8"]
class F4_O2 loadStoreOperation;
F4_O3["mi_get_health / O3 COPY<br/>ram:0xc22002<br/>writes RAX<br/>inputs u_c22108:8"]
F3_V1(["mi_secondary_get_health_thunk / V1 SSA output<br/>u_c21100:8<br/>def O1"])
F3_V2(["mi_secondary_get_health_thunk / V2 SSA output<br/>RCX<br/>def O2"])
F3_V3(["mi_secondary_get_health_thunk / V3 local entry<br/>RCX"])
class F3_V3 entryPoint;
F3_O1["mi_secondary_get_health_thunk / O1 INT_ADD<br/>ram:0xc21000<br/>writes u_c21100:8<br/>inputs RCX, 0xfffffffffffffff0:8"]
F3_O2["mi_secondary_get_health_thunk / O2 COPY<br/>ram:0xc21001<br/>writes RCX<br/>inputs u_c21100:8"]
F1_V4(("mi_secondary_virtual_call / V4 SSA output<br/>u_c11110:8<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F1_V4 traversalOrigin;
F1_O5["mi_secondary_virtual_call / O5 CALLIND<br/>ram:0xc11003<br/>inputs u_c11110:8"]
F4_V1 -->|address / must / call chain mi_secondary_virtual_call@ram:12652544/g:5/call:12652547:0 -&gt; mi_secondary_get_health_thunk@ram:12718080/g:2/call:12718082:0| F4_O2
F4_V2 -->|value / def-use / must / call chain mi_secondary_virtual_call@ram:12652544/g:5/call:12652547:0 -&gt; mi_secondary_get_health_thunk@ram:12718080/g:2/call:12718082:0| F4_O3
F4_V4 -->|value / def-use / must / call chain mi_secondary_virtual_call@ram:12652544/g:5/call:12652547:0 -&gt; mi_secondary_get_health_thunk@ram:12718080/g:2/call:12718082:0| F4_O1
F4_O1 -->|value / def-use / must / call chain mi_secondary_virtual_call@ram:12652544/g:5/call:12652547:0 -&gt; mi_secondary_get_health_thunk@ram:12718080/g:2/call:12718082:0| F4_V1
F4_O2 -->|value / def-use / must / call chain mi_secondary_virtual_call@ram:12652544/g:5/call:12652547:0 -&gt; mi_secondary_get_health_thunk@ram:12718080/g:2/call:12718082:0| F4_V2
F4_O3 -->|value / def-use / must / call chain mi_secondary_virtual_call@ram:12652544/g:5/call:12652547:0 -&gt; mi_secondary_get_health_thunk@ram:12718080/g:2/call:12718082:0| F4_V3
F3_V1 -->|value / def-use / must / call chain mi_secondary_virtual_call@ram:12652544/g:5/call:12652547:0| F3_O2
F3_V2 -.->|call input / may / call chain mi_secondary_virtual_call@ram:12652544/g:5/call:12652547:0 -&gt; mi_secondary_get_health_thunk@ram:12718080/g:2/call:12718082:0| F4_V4
F3_V3 -->|value / def-use / must / call chain mi_secondary_virtual_call@ram:12652544/g:5/call:12652547:0| F3_O1
F3_O1 -->|value / def-use / must / call chain mi_secondary_virtual_call@ram:12652544/g:5/call:12652547:0| F3_V1
F3_O2 -->|value / def-use / must / call chain mi_secondary_virtual_call@ram:12652544/g:5/call:12652547:0| F3_V2
F1_V4 -->|value / def-use / must| F1_O5
F1_O5 -.->|call input / may / call chain mi_secondary_virtual_call@ram:12652544/g:5/call:12652547:0| F3_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V4_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: mi_get_health / V3 SSA output<br/>RAX<br/>def O3<br/>guard: unknown<br/>certainty: unknown"}}
F4_V3 -.->|incomplete frontier| F1_V4_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V4_FORWARD_FRONTIER_0 traversalFrontier;
```

