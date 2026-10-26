# Global DFG Integration Report: S2_5MultipleTablesShareOneImplementation

Two object views use different immutable tables and different physical update slots. Both selected slots point to one implementation entry, so the model must preserve table, slot, callsite, and implementation identity without claiming that the receiver types are nominally equal.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["dispatch_view_a<br/>ram:0xd40000"])
CALL_F1(["dispatch_view_b<br/>ram:0xd40100"])
CALL_F2(["shared_table_update<br/>ram:0xd42000"])
CALL_F0 -->|O5 at ram:0xd40004 / listed candidate| CALL_F2
CALL_UNKNOWN_F0_C0{{"Residual target/effect unknown"}}
CALL_F0 -.->|O5 at ram:0xd40004 / residual unknown| CALL_UNKNOWN_F0_C0
CALL_F1 -->|O5 at ram:0xd40104 / listed candidate| CALL_F2
CALL_UNKNOWN_F1_C0{{"Residual target/effect unknown"}}
CALL_F1 -.->|O5 at ram:0xd40104 / residual unknown| CALL_UNKNOWN_F1_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_UNKNOWN_F0_C0 unresolvedTarget;
class CALL_UNKNOWN_F1_C0 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-b169132fd10b56f4f74646a502e5791d76b352e7a2c440390bc768e11bfe00fe` (epoch 1) pinned to Global DFG target revision 2. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| dispatch_view_a | none | no | none |
| dispatch_view_b | none | no | none |
| shared_table_update | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| dispatch_view_a | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| dispatch_view_b | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| shared_table_update | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| dispatch_view_a | ram:0xd40000 | 2 | 6 | 8 | 1 | 2 | yes |
| dispatch_view_b | ram:0xd40100 | 2 | 6 | 8 | 1 | 2 | yes |
| shared_table_update | ram:0xd42000 | 1 | 6 | 10 | 0 | 1 | yes |

## Query observations

- The source sketch is report-only; analyzer inputs contain generic function names, Low P-code and explicit object/table bytes and relocations.
- The shared slot offset is +0x08 in each table, but the absolute slot locations differ at 0xD41108 and 0xD41208.
- The distinct destroy/self slot relocations remain in the canonical image even though these callsites read only the update slot.
- The two image-read routes are attached to different CALLIND facts; raw local value flow does not include the immutable image bytes themselves.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| dispatch_view_a@ram:13893632/g:1/call:13893636:0 | shared_table_update | `RCX` | No direct callee LOAD supplied | dispatch_view_a SSA output V4 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| dispatch_view_a@ram:13893632/g:1/call:13893636:0 | shared_table_update | `register:0x10:4` | No direct callee LOAD supplied | local entry (`register:0x10:4`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| dispatch_view_b@ram:13893888/g:2/call:13893892:0 | shared_table_update | `RCX` | No direct callee LOAD supplied | dispatch_view_b SSA output V4 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| dispatch_view_b@ram:13893888/g:2/call:13893892:0 | shared_table_update | `register:0x10:4` | No direct callee LOAD supplied | local entry (`register:0x10:4`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |

## Function dispatch_view_a

Entry: ram:0xd40000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_VirtualSlotTable {
    codeptr destroy; // +0x00
    codeptr update;  // +0x08
    codeptr self;    // +0x10
};
u64 fx_shared_noop_update(addr self, u32 dt) { return read64(self + 8) + dt; }
static fx_VirtualSlotTable VT_SIBLING_A = {fx_a_destroy, fx_shared_noop_update, fx_a_self};
static fx_VirtualSlotTable VT_SIBLING_B = {fx_b_destroy, fx_shared_noop_update, fx_b_self};
u64 fx_dispatch_sibling_a(void) { return call_indirect(read64(read64(0xD41000) + 8), 0xD41000); }
u64 fx_dispatch_sibling_b(void) { return call_indirect(read64(read64(0xD41008) + 8), 0xD41008); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd40000 | 0 | LOAD | u_d40100:8 | 0x1:8, 0xd41000:8 |
| ram:0xd40001 | 0 | INT_ADD | u_d40108:8 | u_d40100:8, 0x8:8 |
| ram:0xd40002 | 0 | LOAD | u_d40110:8 | 0x1:8, u_d40108:8 |
| ram:0xd40003 | 0 | COPY | RCX | 0xd41000:8 |
| ram:0xd40004 | 0 | CALLIND | — | u_d40110:8 |
| ram:0xd40005 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd40000 … ram:0xd40004\nops=5"]
F0_B2["B2\nram:0xd40005 … ram:0xd40005\nops=1"]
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
F0_V6["V6 constant\n0xd41000:8\n0xd41000"]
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
F0_O1 -->|writes u_d40100:8 / input 0| F0_O2
F0_V7 -->|input 1| F0_O2
F0_V5 -->|input 0| F0_O3
F0_O2 -->|writes u_d40108:8 / input 1| F0_O3
F0_V6 -->|input 0| F0_O4
F0_O4 -->|writes RCX| F0_V4
F0_O3 -->|writes u_d40110:8 / input 0| F0_O5
F0_V8 -->|input 0| F0_O6
F0_GM_ram_13897728_8{{"GLOBAL ram [0xd41000, 0xd41008&#41;"}}
class F0_GM_ram_13897728_8 globalMemory;
F0_GM_ram_13897728_8 -->|LOAD reads ram:0xd41000 &#40;8 bytes&#41;| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd40000 + 0 | LOAD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd40001 + 0 | INT_ADD | V1, V7 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd40002 + 0 | LOAD | V5, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd40003 + 0 | COPY | V6 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xd40004 + 0 | CALLIND | V3 | — | true | exact under CFG |
| O6 | B2 | ram:0xd40005 + 0 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d40100:8 | O1 | — |  | yes |
| V2 | SSA output | u_d40108:8 | O2 | — |  | yes |
| V3 | SSA output | u_d40110:8 | O3 | — |  | yes |
| V4 | SSA output | RCX | O4 | — |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0xd41000:8 | — | 0xd41000 |  | yes |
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
| dispatch_view_a@ram:13893632/g:1/call:13893636:0 | 1 | O5 | V3 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | LOAD | V6 | V1 | 8 | none observed | no |
| M2 | O3 | LOAD | V2 | V3 | 8 | M1 | no |

## Function dispatch_view_b

Entry: ram:0xd40100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
u64 fx_dispatch_sibling_b(void) {
    return call_indirect(read64(read64(0xD41008) + 8), 0xD41008);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd40100 | 0 | LOAD | u_d40200:8 | 0x1:8, 0xd41008:8 |
| ram:0xd40101 | 0 | INT_ADD | u_d40208:8 | u_d40200:8, 0x8:8 |
| ram:0xd40102 | 0 | LOAD | u_d40210:8 | 0x1:8, u_d40208:8 |
| ram:0xd40103 | 0 | COPY | RCX | 0xd41008:8 |
| ram:0xd40104 | 0 | CALLIND | — | u_d40210:8 |
| ram:0xd40105 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xd40100 … ram:0xd40104\nops=5"]
F1_B2["B2\nram:0xd40105 … ram:0xd40105\nops=1"]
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
F1_V6["V6 constant\n0xd41008:8\n0xd41008"]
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
F1_O1 -->|writes u_d40200:8 / input 0| F1_O2
F1_V7 -->|input 1| F1_O2
F1_V5 -->|input 0| F1_O3
F1_O2 -->|writes u_d40208:8 / input 1| F1_O3
F1_V6 -->|input 0| F1_O4
F1_O4 -->|writes RCX| F1_V4
F1_O3 -->|writes u_d40210:8 / input 0| F1_O5
F1_V8 -->|input 0| F1_O6
F1_GM_ram_13897736_8{{"GLOBAL ram [0xd41008, 0xd41010&#41;"}}
class F1_GM_ram_13897736_8 globalMemory;
F1_GM_ram_13897736_8 -->|LOAD reads ram:0xd41008 &#40;8 bytes&#41;| F1_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd40100 + 0 | LOAD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd40101 + 0 | INT_ADD | V1, V7 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd40102 + 0 | LOAD | V5, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd40103 + 0 | COPY | V6 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xd40104 + 0 | CALLIND | V3 | — | true | exact under CFG |
| O6 | B2 | ram:0xd40105 + 0 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d40200:8 | O1 | — |  | yes |
| V2 | SSA output | u_d40208:8 | O2 | — |  | yes |
| V3 | SSA output | u_d40210:8 | O3 | — |  | yes |
| V4 | SSA output | RCX | O4 | — |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0xd41008:8 | — | 0xd41008 |  | yes |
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
| dispatch_view_b@ram:13893888/g:2/call:13893892:0 | 1 | O5 | V3 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | LOAD | V6 | V1 | 8 | none observed | no |
| M2 | O3 | LOAD | V2 | V3 | 8 | M1 | no |

## Function shared_table_update

Entry: ram:0xd42000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
u64 fx_shared_noop_update(addr self, u32 dt) {
    return read64(self + 8) + dt;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd42000 | 0 | INT_ADD | u_d42100:8 | RCX, 0x8:8 |
| ram:0xd42001 | 0 | LOAD | u_d42108:8 | 0x1:8, u_d42100:8 |
| ram:0xd42002 | 0 | INT_ZEXT | u_d42110:8 | register:0x10:4 |
| ram:0xd42003 | 0 | INT_ADD | u_d42118:8 | u_d42108:8, u_d42110:8 |
| ram:0xd42004 | 0 | COPY | RAX | u_d42118:8 |
| ram:0xd42005 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xd42000 … ram:0xd42005\nops=6"]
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
F2_V5["V5 SSA output\nRAX"]
F2_V6["V6 local entry\nRCX"]
class F2_V6 entryPoint;
F2_V7["V7 constant\n0x8:8\n0x8"]
class F2_V7 constantValue;
F2_V8["V8 constant\n0x1:8\n0x1"]
class F2_V8 constantValue;
F2_V9["V9 local entry\nregister:0x10:4"]
class F2_V9 entryPoint;
F2_V10["V10 constant\n0x0:8\n0x0"]
class F2_V10 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 INT_ZEXT\nB1"]
F2_O4["O4 INT_ADD\nB1"]
F2_O5["O5 COPY\nB1"]
F2_O6["O6 RETURN\nB1"]
F2_V6 -->|input 0| F2_O1
F2_V7 -->|input 1| F2_O1
F2_V8 -->|input 0| F2_O2
F2_O1 -->|writes u_d42100:8 / input 1| F2_O2
F2_V9 -->|input 0| F2_O3
F2_O2 -->|writes u_d42108:8 / input 0| F2_O4
F2_O3 -->|writes u_d42110:8 / input 1| F2_O4
F2_O4 -->|writes u_d42118:8 / input 0| F2_O5
F2_O5 -->|writes RAX| F2_V5
F2_V10 -->|input 0| F2_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd42000 + 0 | INT_ADD | V6, V7 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd42001 + 0 | LOAD | V8, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd42002 + 0 | INT_ZEXT | V9 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd42003 + 0 | INT_ADD | V2, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xd42004 + 0 | COPY | V4 | V5 | true | exact under CFG |
| O6 | B1 | ram:0xd42005 + 0 | RETURN | V10 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d42100:8 | O1 | — |  | yes |
| V2 | SSA output | u_d42108:8 | O2 | — |  | yes |
| V3 | SSA output | u_d42110:8 | O3 | — |  | yes |
| V4 | SSA output | u_d42118:8 | O4 | — |  | yes |
| V5 | SSA output | RAX | O5 | — |  | yes |
| V6 | local entry | RCX | — | — |  | yes |
| V7 | constant | 0x8:8 | — | 0x8 |  | yes |
| V8 | constant | 0x1:8 | — | 0x1 |  | yes |
| V9 | local entry | register:0x10:4 | — | — |  | yes |
| V10 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V6 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d42100:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O3 INT_ZEXT input[0] | V9 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 INT_ADD input[0] | V2 | u_d42108:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O4 INT_ADD input[1] | V3 | u_d42110:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O5 COPY input[0] | V4 | u_d42118:8 |
| RCX (register offset 0x8, 8 bytes) | O5 COPY input[0] | V4 | u_d42118:8 |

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
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: dispatch_view_a / V1 SSA output / u_d40100:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("dispatch_view_a / V1 SSA output<br/>u_d40100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V5(["dispatch_view_a / V5 constant<br/>0x1:8<br/>0x1"])
class F0_V5 constantValue;
F0_V6(["dispatch_view_a / V6 constant<br/>0xd41000:8<br/>0xd41000"])
class F0_V6 constantValue;
F0_O1["dispatch_view_a / O1 LOAD<br/>ram:0xd40000<br/>writes u_d40100:8<br/>inputs 0x1:8, 0xd41000:8"]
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

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **18**; nodes: **18**; edges: **18**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("dispatch_view_a / V1 SSA output<br/>u_d40100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["dispatch_view_a / V2 SSA output<br/>u_d40108:8<br/>def O2"])
F0_V3(["dispatch_view_a / V3 SSA output<br/>u_d40110:8<br/>def O3"])
F0_O2["dispatch_view_a / O2 INT_ADD<br/>ram:0xd40001<br/>writes u_d40108:8<br/>inputs u_d40100:8, 0x8:8"]
F0_O3["dispatch_view_a / O3 LOAD<br/>ram:0xd40002<br/>writes u_d40110:8<br/>inputs 0x1:8, u_d40108:8"]
class F0_O3 loadStoreOperation;
F0_O5["dispatch_view_a / O5 CALLIND<br/>ram:0xd40004<br/>inputs u_d40110:8"]
F2_V1(["shared_table_update / V1 SSA output<br/>u_d42100:8<br/>def O1"])
F2_V2(["shared_table_update / V2 SSA output<br/>u_d42108:8<br/>def O2"])
F2_V3(["shared_table_update / V3 SSA output<br/>u_d42110:8<br/>def O3"])
F2_V4(["shared_table_update / V4 SSA output<br/>u_d42118:8<br/>def O4"])
F2_V5(["shared_table_update / V5 SSA output<br/>RAX<br/>def O5"])
F2_V6(["shared_table_update / V6 local entry<br/>RCX"])
class F2_V6 entryPoint;
F2_V9(["shared_table_update / V9 local entry<br/>register:0x10:4"])
class F2_V9 entryPoint;
F2_O1["shared_table_update / O1 INT_ADD<br/>ram:0xd42000<br/>writes u_d42100:8<br/>inputs RCX, 0x8:8"]
F2_O2["shared_table_update / O2 LOAD<br/>ram:0xd42001<br/>writes u_d42108:8<br/>inputs 0x1:8, u_d42100:8"]
class F2_O2 loadStoreOperation;
F2_O3["shared_table_update / O3 INT_ZEXT<br/>ram:0xd42002<br/>writes u_d42110:8<br/>inputs register:0x10:4"]
F2_O4["shared_table_update / O4 INT_ADD<br/>ram:0xd42003<br/>writes u_d42118:8<br/>inputs u_d42108:8, u_d42110:8"]
F2_O5["shared_table_update / O5 COPY<br/>ram:0xd42004<br/>writes RAX<br/>inputs u_d42118:8"]
F0_V1 -->|value / def-use / must| F0_O2
F0_V2 -->|address / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O5
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
F0_O5 -.->|call input / may / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_V6
F0_O5 -.->|call input / may / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_V9
F2_V1 -->|address / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_O2
F2_V2 -->|value / def-use / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_O4
F2_V3 -->|value / def-use / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_O4
F2_V4 -->|value / def-use / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_O5
F2_V6 -->|value / def-use / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_O1
F2_V9 -->|value / def-use / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_O3
F2_O1 -->|value / def-use / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_V1
F2_O2 -->|value / def-use / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_V2
F2_O3 -->|value / def-use / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_V3
F2_O4 -->|value / def-use / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_V4
F2_O5 -->|value / def-use / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_V5
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: dispatch_view_a / V3 SSA output / u_d40110:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **9**; nodes: **9**; edges: **10**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["dispatch_view_a / V1 SSA output<br/>u_d40100:8<br/>def O1"])
F0_V2(["dispatch_view_a / V2 SSA output<br/>u_d40108:8<br/>def O2"])
F0_V3(("dispatch_view_a / V3 SSA output<br/>u_d40110:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V5(["dispatch_view_a / V5 constant<br/>0x1:8<br/>0x1"])
class F0_V5 constantValue;
F0_V6(["dispatch_view_a / V6 constant<br/>0xd41000:8<br/>0xd41000"])
class F0_V6 constantValue;
F0_V7(["dispatch_view_a / V7 constant<br/>0x8:8<br/>0x8"])
class F0_V7 constantValue;
F0_O1["dispatch_view_a / O1 LOAD<br/>ram:0xd40000<br/>writes u_d40100:8<br/>inputs 0x1:8, 0xd41000:8"]
class F0_O1 loadStoreOperation;
F0_O2["dispatch_view_a / O2 INT_ADD<br/>ram:0xd40001<br/>writes u_d40108:8<br/>inputs u_d40100:8, 0x8:8"]
F0_O3["dispatch_view_a / O3 LOAD<br/>ram:0xd40002<br/>writes u_d40110:8<br/>inputs 0x1:8, u_d40108:8"]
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

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **14**; nodes: **14**; edges: **14**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("dispatch_view_a / V3 SSA output<br/>u_d40110:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_O5["dispatch_view_a / O5 CALLIND<br/>ram:0xd40004<br/>inputs u_d40110:8"]
F2_V1(["shared_table_update / V1 SSA output<br/>u_d42100:8<br/>def O1"])
F2_V2(["shared_table_update / V2 SSA output<br/>u_d42108:8<br/>def O2"])
F2_V3(["shared_table_update / V3 SSA output<br/>u_d42110:8<br/>def O3"])
F2_V4(["shared_table_update / V4 SSA output<br/>u_d42118:8<br/>def O4"])
F2_V5(["shared_table_update / V5 SSA output<br/>RAX<br/>def O5"])
F2_V6(["shared_table_update / V6 local entry<br/>RCX"])
class F2_V6 entryPoint;
F2_V9(["shared_table_update / V9 local entry<br/>register:0x10:4"])
class F2_V9 entryPoint;
F2_O1["shared_table_update / O1 INT_ADD<br/>ram:0xd42000<br/>writes u_d42100:8<br/>inputs RCX, 0x8:8"]
F2_O2["shared_table_update / O2 LOAD<br/>ram:0xd42001<br/>writes u_d42108:8<br/>inputs 0x1:8, u_d42100:8"]
class F2_O2 loadStoreOperation;
F2_O3["shared_table_update / O3 INT_ZEXT<br/>ram:0xd42002<br/>writes u_d42110:8<br/>inputs register:0x10:4"]
F2_O4["shared_table_update / O4 INT_ADD<br/>ram:0xd42003<br/>writes u_d42118:8<br/>inputs u_d42108:8, u_d42110:8"]
F2_O5["shared_table_update / O5 COPY<br/>ram:0xd42004<br/>writes RAX<br/>inputs u_d42118:8"]
F0_V3 -->|value / def-use / must| F0_O5
F0_O5 -.->|call input / may / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_V6
F0_O5 -.->|call input / may / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_V9
F2_V1 -->|address / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_O2
F2_V2 -->|value / def-use / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_O4
F2_V3 -->|value / def-use / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_O4
F2_V4 -->|value / def-use / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_O5
F2_V6 -->|value / def-use / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_O1
F2_V9 -->|value / def-use / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_O3
F2_O1 -->|value / def-use / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_V1
F2_O2 -->|value / def-use / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_V2
F2_O3 -->|value / def-use / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_V3
F2_O4 -->|value / def-use / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_V4
F2_O5 -->|value / def-use / must / call chain dispatch_view_a@ram:13893632/g:1/call:13893636:0| F2_V5
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 3: dispatch_view_b / V1 SSA output / u_d40200:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(("dispatch_view_b / V1 SSA output<br/>u_d40200:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F1_V5(["dispatch_view_b / V5 constant<br/>0x1:8<br/>0x1"])
class F1_V5 constantValue;
F1_V6(["dispatch_view_b / V6 constant<br/>0xd41008:8<br/>0xd41008"])
class F1_V6 constantValue;
F1_O1["dispatch_view_b / O1 LOAD<br/>ram:0xd40100<br/>writes u_d40200:8<br/>inputs 0x1:8, 0xd41008:8"]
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

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **18**; nodes: **18**; edges: **18**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(("dispatch_view_b / V1 SSA output<br/>u_d40200:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F1_V2(["dispatch_view_b / V2 SSA output<br/>u_d40208:8<br/>def O2"])
F1_V3(["dispatch_view_b / V3 SSA output<br/>u_d40210:8<br/>def O3"])
F1_O2["dispatch_view_b / O2 INT_ADD<br/>ram:0xd40101<br/>writes u_d40208:8<br/>inputs u_d40200:8, 0x8:8"]
F1_O3["dispatch_view_b / O3 LOAD<br/>ram:0xd40102<br/>writes u_d40210:8<br/>inputs 0x1:8, u_d40208:8"]
class F1_O3 loadStoreOperation;
F1_O5["dispatch_view_b / O5 CALLIND<br/>ram:0xd40104<br/>inputs u_d40210:8"]
F2_V1(["shared_table_update / V1 SSA output<br/>u_d42100:8<br/>def O1"])
F2_V2(["shared_table_update / V2 SSA output<br/>u_d42108:8<br/>def O2"])
F2_V3(["shared_table_update / V3 SSA output<br/>u_d42110:8<br/>def O3"])
F2_V4(["shared_table_update / V4 SSA output<br/>u_d42118:8<br/>def O4"])
F2_V5(["shared_table_update / V5 SSA output<br/>RAX<br/>def O5"])
F2_V6(["shared_table_update / V6 local entry<br/>RCX"])
class F2_V6 entryPoint;
F2_V9(["shared_table_update / V9 local entry<br/>register:0x10:4"])
class F2_V9 entryPoint;
F2_O1["shared_table_update / O1 INT_ADD<br/>ram:0xd42000<br/>writes u_d42100:8<br/>inputs RCX, 0x8:8"]
F2_O2["shared_table_update / O2 LOAD<br/>ram:0xd42001<br/>writes u_d42108:8<br/>inputs 0x1:8, u_d42100:8"]
class F2_O2 loadStoreOperation;
F2_O3["shared_table_update / O3 INT_ZEXT<br/>ram:0xd42002<br/>writes u_d42110:8<br/>inputs register:0x10:4"]
F2_O4["shared_table_update / O4 INT_ADD<br/>ram:0xd42003<br/>writes u_d42118:8<br/>inputs u_d42108:8, u_d42110:8"]
F2_O5["shared_table_update / O5 COPY<br/>ram:0xd42004<br/>writes RAX<br/>inputs u_d42118:8"]
F1_V1 -->|value / def-use / must| F1_O2
F1_V2 -->|address / must| F1_O3
F1_V3 -->|value / def-use / must| F1_O5
F1_O2 -->|value / def-use / must| F1_V2
F1_O3 -->|value / def-use / must| F1_V3
F1_O5 -.->|call input / may / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_V6
F1_O5 -.->|call input / may / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_V9
F2_V1 -->|address / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_O2
F2_V2 -->|value / def-use / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_O4
F2_V3 -->|value / def-use / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_O4
F2_V4 -->|value / def-use / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_O5
F2_V6 -->|value / def-use / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_O1
F2_V9 -->|value / def-use / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_O3
F2_O1 -->|value / def-use / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_V1
F2_O2 -->|value / def-use / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_V2
F2_O3 -->|value / def-use / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_V3
F2_O4 -->|value / def-use / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_V4
F2_O5 -->|value / def-use / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_V5
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V1_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V1_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 4: dispatch_view_b / V3 SSA output / u_d40210:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **9**; nodes: **9**; edges: **10**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["dispatch_view_b / V1 SSA output<br/>u_d40200:8<br/>def O1"])
F1_V2(["dispatch_view_b / V2 SSA output<br/>u_d40208:8<br/>def O2"])
F1_V3(("dispatch_view_b / V3 SSA output<br/>u_d40210:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F1_V3 traversalOrigin;
F1_V5(["dispatch_view_b / V5 constant<br/>0x1:8<br/>0x1"])
class F1_V5 constantValue;
F1_V6(["dispatch_view_b / V6 constant<br/>0xd41008:8<br/>0xd41008"])
class F1_V6 constantValue;
F1_V7(["dispatch_view_b / V7 constant<br/>0x8:8<br/>0x8"])
class F1_V7 constantValue;
F1_O1["dispatch_view_b / O1 LOAD<br/>ram:0xd40100<br/>writes u_d40200:8<br/>inputs 0x1:8, 0xd41008:8"]
class F1_O1 loadStoreOperation;
F1_O2["dispatch_view_b / O2 INT_ADD<br/>ram:0xd40101<br/>writes u_d40208:8<br/>inputs u_d40200:8, 0x8:8"]
F1_O3["dispatch_view_b / O3 LOAD<br/>ram:0xd40102<br/>writes u_d40210:8<br/>inputs 0x1:8, u_d40208:8"]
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

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **14**; nodes: **14**; edges: **14**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V3(("dispatch_view_b / V3 SSA output<br/>u_d40210:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F1_V3 traversalOrigin;
F1_O5["dispatch_view_b / O5 CALLIND<br/>ram:0xd40104<br/>inputs u_d40210:8"]
F2_V1(["shared_table_update / V1 SSA output<br/>u_d42100:8<br/>def O1"])
F2_V2(["shared_table_update / V2 SSA output<br/>u_d42108:8<br/>def O2"])
F2_V3(["shared_table_update / V3 SSA output<br/>u_d42110:8<br/>def O3"])
F2_V4(["shared_table_update / V4 SSA output<br/>u_d42118:8<br/>def O4"])
F2_V5(["shared_table_update / V5 SSA output<br/>RAX<br/>def O5"])
F2_V6(["shared_table_update / V6 local entry<br/>RCX"])
class F2_V6 entryPoint;
F2_V9(["shared_table_update / V9 local entry<br/>register:0x10:4"])
class F2_V9 entryPoint;
F2_O1["shared_table_update / O1 INT_ADD<br/>ram:0xd42000<br/>writes u_d42100:8<br/>inputs RCX, 0x8:8"]
F2_O2["shared_table_update / O2 LOAD<br/>ram:0xd42001<br/>writes u_d42108:8<br/>inputs 0x1:8, u_d42100:8"]
class F2_O2 loadStoreOperation;
F2_O3["shared_table_update / O3 INT_ZEXT<br/>ram:0xd42002<br/>writes u_d42110:8<br/>inputs register:0x10:4"]
F2_O4["shared_table_update / O4 INT_ADD<br/>ram:0xd42003<br/>writes u_d42118:8<br/>inputs u_d42108:8, u_d42110:8"]
F2_O5["shared_table_update / O5 COPY<br/>ram:0xd42004<br/>writes RAX<br/>inputs u_d42118:8"]
F1_V3 -->|value / def-use / must| F1_O5
F1_O5 -.->|call input / may / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_V6
F1_O5 -.->|call input / may / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_V9
F2_V1 -->|address / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_O2
F2_V2 -->|value / def-use / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_O4
F2_V3 -->|value / def-use / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_O4
F2_V4 -->|value / def-use / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_O5
F2_V6 -->|value / def-use / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_O1
F2_V9 -->|value / def-use / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_O3
F2_O1 -->|value / def-use / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_V1
F2_O2 -->|value / def-use / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_V2
F2_O3 -->|value / def-use / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_V3
F2_O4 -->|value / def-use / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_V4
F2_O5 -->|value / def-use / must / call chain dispatch_view_b@ram:13893888/g:2/call:13893892:0| F2_V5
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V3_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V3_FORWARD_FRONTIER_0 traversalFrontier;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: dispatch_view_a / V1 / u_d40100:8 / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N0(["dispatch_view_a / V1 SSA output<br/>u_d40100:8<br/>def O1<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_FRONTIER0(["External or unresolved source frontier"])
VF0_B_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by dispatch_view_a / O1 LOAD<br/>ram:0xd40000<br/>writes u_d40100:8<br/>inputs 0x1:8, 0xd41000:8| VF0_B_FRONTIER0
class VF0_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_B_FRONTIER0 flowFrontier;
class VF0_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **3**; transitions: **2**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N1(["dispatch_view_a / V1 SSA output<br/>u_d40100:8<br/>def O1<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_F_N0(["dispatch_view_a / V2 SSA output<br/>u_d40108:8<br/>def O2<br/>selected bits [0,64&#41;"])
VF0_F_N2(["dispatch_view_a / V3 SSA output<br/>u_d40110:8<br/>def O3<br/>selected bits [0,64&#41;"])
VF0_F_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by dispatch_view_a / O2 INT_ADD<br/>ram:0xd40001<br/>writes u_d40108:8<br/>inputs u_d40100:8, 0x8:8| VF0_F_N0
VF0_F_N0 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / LOAD / role address / LOAD address selects the memory content; address bits are not copied into the loaded value / conservative support / may / witnessed by dispatch_view_a / O3 LOAD<br/>ram:0xd40002<br/>writes u_d40110:8<br/>inputs 0x1:8, u_d40108:8| VF0_F_N2
class VF0_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_F_STOP0 flowFrontier;
```

#### Value-flow selection 2: dispatch_view_b / V1 / u_d40200:8 / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N0(["dispatch_view_b / V1 SSA output<br/>u_d40200:8<br/>def O1<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_B_FRONTIER0(["External or unresolved source frontier"])
VF1_B_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF1_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by dispatch_view_b / O1 LOAD<br/>ram:0xd40100<br/>writes u_d40200:8<br/>inputs 0x1:8, 0xd41008:8| VF1_B_FRONTIER0
class VF1_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_B_FRONTIER0 flowFrontier;
class VF1_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **3**; transitions: **2**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N1(["dispatch_view_b / V1 SSA output<br/>u_d40200:8<br/>def O1<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_F_N0(["dispatch_view_b / V2 SSA output<br/>u_d40208:8<br/>def O2<br/>selected bits [0,64&#41;"])
VF1_F_N2(["dispatch_view_b / V3 SSA output<br/>u_d40210:8<br/>def O3<br/>selected bits [0,64&#41;"])
VF1_F_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF1_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by dispatch_view_b / O2 INT_ADD<br/>ram:0xd40101<br/>writes u_d40208:8<br/>inputs u_d40200:8, 0x8:8| VF1_F_N0
VF1_F_N0 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / LOAD / role address / LOAD address selects the memory content; address bits are not copied into the loaded value / conservative support / may / witnessed by dispatch_view_b / O3 LOAD<br/>ram:0xd40102<br/>writes u_d40210:8<br/>inputs 0x1:8, u_d40208:8| VF1_F_N2
class VF1_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_F_STOP0 flowFrontier;
```

