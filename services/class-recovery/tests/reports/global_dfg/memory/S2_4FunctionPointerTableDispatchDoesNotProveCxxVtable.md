# Global DFG Integration Report: S2_4FunctionPointerTableDispatchDoesNotProveCxxVtable

A read-only callback registry has a pointer-at-zero and a code-pointer slot, so it resembles a minimal virtual table. Global DFG and static dispatch analysis must recover the selected callback target and its image provenance while leaving its source-language role unresolved.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["callback_registry_consumer<br/>ram:0xd30000"])
CALL_F1(["callback_handler_zero<br/>ram:0xd32000"])
CALL_F2(["callback_handler_one<br/>ram:0xd32100"])
CALL_F0 -->|O5 at ram:0xd30004 / listed candidate| CALL_F2
CALL_UNKNOWN_F0_C0{{"Residual target/effect unknown"}}
CALL_F0 -.->|O5 at ram:0xd30004 / residual unknown| CALL_UNKNOWN_F0_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_UNKNOWN_F0_C0 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-93414b51dc285e99bfbd4bfb1ddac2c4db5a40ef64865197c18b69739690f7d1` (epoch 1) pinned to Global DFG target revision 2. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| callback_registry_consumer | none | no | none |
| callback_handler_zero | none | no | none |
| callback_handler_one | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| callback_registry_consumer | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| callback_handler_zero | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| callback_handler_one | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| callback_registry_consumer | ram:0xd30000 | 2 | 6 | 8 | 1 | 2 | yes |
| callback_handler_zero | ram:0xd32000 | 1 | 4 | 7 | 0 | 1 | yes |
| callback_handler_one | ram:0xd32100 | 1 | 4 | 7 | 0 | 1 | yes |

## Query observations

- The source sketch is report-only; analyzer inputs contain generic function names, Low P-code, and image relocations.
- The object field and callback-table slot are separate memory locations, and the table's first entry is not read by this callsite.
- Raw transparent traversal stops at the LOAD memory-content frontier because local Global DFG memory does not include image bytes; the semantic static-dispatch read separately follows the captured relocation to the callback candidate.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| callback_registry_consumer@ram:13828096/g:1/call:13828100:0 | callback_handler_one | `RCX` | No direct callee LOAD supplied | callback_registry_consumer SSA output V4 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function callback_registry_consumer

Entry: ram:0xd30000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_FakeVptr {
    unsigned long long callback_table; // +0x00
    unsigned long long checksum;       // +0x08
    unsigned long long generation;     // +0x10
};
struct fx_CallbackTable {
    unsigned long long callback0; // +0x00
    unsigned long long callback1; // +0x08
};
typedef unsigned long long (*fx_Callback)(void *context);
static const fx_FakeVptr REGISTRY = {0xD31100, 0x1122334455667788, 0x8877665544332211};
static const fx_CallbackTable CALLBACKS = {0xD32000, 0xD32100};
unsigned long long fx_use_callback_table(fx_FakeVptr *p) {
    fx_CallbackTable *table = (fx_CallbackTable *)p->callback_table;
    fx_Callback callback = (fx_Callback)table->callback1;
    return callback(p); // opaque callback context, not a proven C++ this pointer
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd30000 | 0 | LOAD | u_d30100:8 | 0x1:8, 0xd31000:8 |
| ram:0xd30001 | 0 | INT_ADD | u_d30108:8 | u_d30100:8, 0x8:8 |
| ram:0xd30002 | 0 | LOAD | u_d30110:8 | 0x1:8, u_d30108:8 |
| ram:0xd30003 | 0 | COPY | RCX | 0xd31000:8 |
| ram:0xd30004 | 0 | CALLIND | — | u_d30110:8 |
| ram:0xd30005 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd30000 … ram:0xd30004\nops=5"]
F0_B2["B2\nram:0xd30005 … ram:0xd30005\nops=1"]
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
F0_V6["V6 constant\n0xd31000:8\n0xd31000"]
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
F0_O1 -->|writes u_d30100:8 / input 0| F0_O2
F0_V7 -->|input 1| F0_O2
F0_V5 -->|input 0| F0_O3
F0_O2 -->|writes u_d30108:8 / input 1| F0_O3
F0_V6 -->|input 0| F0_O4
F0_O4 -->|writes RCX| F0_V4
F0_O3 -->|writes u_d30110:8 / input 0| F0_O5
F0_V8 -->|input 0| F0_O6
F0_GM_ram_13832192_8{{"GLOBAL ram [0xd31000, 0xd31008&#41;"}}
class F0_GM_ram_13832192_8 globalMemory;
F0_GM_ram_13832192_8 -->|LOAD reads ram:0xd31000 &#40;8 bytes&#41;| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd30000 + 0 | LOAD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd30001 + 0 | INT_ADD | V1, V7 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd30002 + 0 | LOAD | V5, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd30003 + 0 | COPY | V6 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xd30004 + 0 | CALLIND | V3 | — | true | exact under CFG |
| O6 | B2 | ram:0xd30005 + 0 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d30100:8 | O1 | — |  | yes |
| V2 | SSA output | u_d30108:8 | O2 | — |  | yes |
| V3 | SSA output | u_d30110:8 | O3 | — |  | yes |
| V4 | SSA output | RCX | O4 | — |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0xd31000:8 | — | 0xd31000 |  | yes |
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
| callback_registry_consumer@ram:13828096/g:1/call:13828100:0 | 1 | O5 | V3 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | LOAD | V6 | V1 | 8 | none observed | no |
| M2 | O3 | LOAD | V2 | V3 | 8 | M1 | no |

## Function callback_handler_zero

Entry: ram:0xd32000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned long long fx_callback0(void *context) {
    return ((fx_FakeVptr *)context)->checksum;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd32000 | 0 | INT_ADD | u_d32100:8 | RCX, 0x8:8 |
| ram:0xd32001 | 0 | LOAD | u_d32108:8 | 0x1:8, u_d32100:8 |
| ram:0xd32002 | 0 | COPY | RAX | u_d32108:8 |
| ram:0xd32003 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xd32000 … ram:0xd32003\nops=4"]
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
F1_V5["V5 constant\n0x8:8\n0x8"]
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
F1_O1 -->|writes u_d32100:8 / input 1| F1_O2
F1_O2 -->|writes u_d32108:8 / input 0| F1_O3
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
| O1 | B1 | ram:0xd32000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd32001 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd32002 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd32003 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d32100:8 | O1 | — |  | yes |
| V2 | SSA output | u_d32108:8 | O2 | — |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d32100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_d32108:8 |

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

## Function callback_handler_one

Entry: ram:0xd32100; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned long long fx_callback1(void *context) {
    return ((fx_FakeVptr *)context)->generation;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd32100 | 0 | INT_ADD | u_d32200:8 | RCX, 0x10:8 |
| ram:0xd32101 | 0 | LOAD | u_d32208:8 | 0x1:8, u_d32200:8 |
| ram:0xd32102 | 0 | COPY | RAX | u_d32208:8 |
| ram:0xd32103 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xd32100 … ram:0xd32103\nops=4"]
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
F2_O1 -->|writes u_d32200:8 / input 1| F2_O2
F2_O2 -->|writes u_d32208:8 / input 0| F2_O3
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
| O1 | B1 | ram:0xd32100 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd32101 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd32102 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd32103 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d32200:8 | O1 | — |  | yes |
| V2 | SSA output | u_d32208:8 | O2 | — |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d32200:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_d32208:8 |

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

### Traversal 1: callback_registry_consumer / V1 SSA output / u_d30100:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("callback_registry_consumer / V1 SSA output<br/>u_d30100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V5(["callback_registry_consumer / V5 constant<br/>0x1:8<br/>0x1"])
class F0_V5 constantValue;
F0_V6(["callback_registry_consumer / V6 constant<br/>0xd31000:8<br/>0xd31000"])
class F0_V6 constantValue;
F0_O1["callback_registry_consumer / O1 LOAD<br/>ram:0xd30000<br/>writes u_d30100:8<br/>inputs 0x1:8, 0xd31000:8"]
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
F2_V1(["callback_handler_one / V1 SSA output<br/>u_d32200:8<br/>def O1"])
F2_V2(["callback_handler_one / V2 SSA output<br/>u_d32208:8<br/>def O2"])
F2_V3(["callback_handler_one / V3 SSA output<br/>RAX<br/>def O3"])
F2_V4(["callback_handler_one / V4 local entry<br/>RCX"])
class F2_V4 entryPoint;
F2_O1["callback_handler_one / O1 INT_ADD<br/>ram:0xd32100<br/>writes u_d32200:8<br/>inputs RCX, 0x10:8"]
F2_O2["callback_handler_one / O2 LOAD<br/>ram:0xd32101<br/>writes u_d32208:8<br/>inputs 0x1:8, u_d32200:8"]
class F2_O2 loadStoreOperation;
F2_O3["callback_handler_one / O3 COPY<br/>ram:0xd32102<br/>writes RAX<br/>inputs u_d32208:8"]
F0_V1(("callback_registry_consumer / V1 SSA output<br/>u_d30100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["callback_registry_consumer / V2 SSA output<br/>u_d30108:8<br/>def O2"])
F0_V3(["callback_registry_consumer / V3 SSA output<br/>u_d30110:8<br/>def O3"])
F0_O2["callback_registry_consumer / O2 INT_ADD<br/>ram:0xd30001<br/>writes u_d30108:8<br/>inputs u_d30100:8, 0x8:8"]
F0_O3["callback_registry_consumer / O3 LOAD<br/>ram:0xd30002<br/>writes u_d30110:8<br/>inputs 0x1:8, u_d30108:8"]
class F0_O3 loadStoreOperation;
F0_O5["callback_registry_consumer / O5 CALLIND<br/>ram:0xd30004<br/>inputs u_d30110:8"]
F2_V1 -->|address / must / call chain callback_registry_consumer@ram:13828096/g:1/call:13828100:0| F2_O2
F2_V2 -->|value / def-use / must / call chain callback_registry_consumer@ram:13828096/g:1/call:13828100:0| F2_O3
F2_V4 -->|value / def-use / must / call chain callback_registry_consumer@ram:13828096/g:1/call:13828100:0| F2_O1
F2_O1 -->|value / def-use / must / call chain callback_registry_consumer@ram:13828096/g:1/call:13828100:0| F2_V1
F2_O2 -->|value / def-use / must / call chain callback_registry_consumer@ram:13828096/g:1/call:13828100:0| F2_V2
F2_O3 -->|value / def-use / must / call chain callback_registry_consumer@ram:13828096/g:1/call:13828100:0| F2_V3
F0_V1 -->|value / def-use / must| F0_O2
F0_V2 -->|address / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O5
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
F0_O5 -.->|call input / may / call chain callback_registry_consumer@ram:13828096/g:1/call:13828100:0| F2_V4
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: callback_registry_consumer / V3 SSA output / u_d30110:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **9**; nodes: **9**; edges: **10**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["callback_registry_consumer / V1 SSA output<br/>u_d30100:8<br/>def O1"])
F0_V2(["callback_registry_consumer / V2 SSA output<br/>u_d30108:8<br/>def O2"])
F0_V3(("callback_registry_consumer / V3 SSA output<br/>u_d30110:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V5(["callback_registry_consumer / V5 constant<br/>0x1:8<br/>0x1"])
class F0_V5 constantValue;
F0_V6(["callback_registry_consumer / V6 constant<br/>0xd31000:8<br/>0xd31000"])
class F0_V6 constantValue;
F0_V7(["callback_registry_consumer / V7 constant<br/>0x8:8<br/>0x8"])
class F0_V7 constantValue;
F0_O1["callback_registry_consumer / O1 LOAD<br/>ram:0xd30000<br/>writes u_d30100:8<br/>inputs 0x1:8, 0xd31000:8"]
class F0_O1 loadStoreOperation;
F0_O2["callback_registry_consumer / O2 INT_ADD<br/>ram:0xd30001<br/>writes u_d30108:8<br/>inputs u_d30100:8, 0x8:8"]
F0_O3["callback_registry_consumer / O3 LOAD<br/>ram:0xd30002<br/>writes u_d30110:8<br/>inputs 0x1:8, u_d30108:8"]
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
F2_V1(["callback_handler_one / V1 SSA output<br/>u_d32200:8<br/>def O1"])
F2_V2(["callback_handler_one / V2 SSA output<br/>u_d32208:8<br/>def O2"])
F2_V3(["callback_handler_one / V3 SSA output<br/>RAX<br/>def O3"])
F2_V4(["callback_handler_one / V4 local entry<br/>RCX"])
class F2_V4 entryPoint;
F2_O1["callback_handler_one / O1 INT_ADD<br/>ram:0xd32100<br/>writes u_d32200:8<br/>inputs RCX, 0x10:8"]
F2_O2["callback_handler_one / O2 LOAD<br/>ram:0xd32101<br/>writes u_d32208:8<br/>inputs 0x1:8, u_d32200:8"]
class F2_O2 loadStoreOperation;
F2_O3["callback_handler_one / O3 COPY<br/>ram:0xd32102<br/>writes RAX<br/>inputs u_d32208:8"]
F0_V3(("callback_registry_consumer / V3 SSA output<br/>u_d30110:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_O5["callback_registry_consumer / O5 CALLIND<br/>ram:0xd30004<br/>inputs u_d30110:8"]
F2_V1 -->|address / must / call chain callback_registry_consumer@ram:13828096/g:1/call:13828100:0| F2_O2
F2_V2 -->|value / def-use / must / call chain callback_registry_consumer@ram:13828096/g:1/call:13828100:0| F2_O3
F2_V4 -->|value / def-use / must / call chain callback_registry_consumer@ram:13828096/g:1/call:13828100:0| F2_O1
F2_O1 -->|value / def-use / must / call chain callback_registry_consumer@ram:13828096/g:1/call:13828100:0| F2_V1
F2_O2 -->|value / def-use / must / call chain callback_registry_consumer@ram:13828096/g:1/call:13828100:0| F2_V2
F2_O3 -->|value / def-use / must / call chain callback_registry_consumer@ram:13828096/g:1/call:13828100:0| F2_V3
F0_V3 -->|value / def-use / must| F0_O5
F0_O5 -.->|call input / may / call chain callback_registry_consumer@ram:13828096/g:1/call:13828100:0| F2_V4
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_FORWARD_FRONTIER_0 traversalFrontier;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: callback_registry_consumer / V1 / u_d30100:8 / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N0(["callback_registry_consumer / V1 SSA output<br/>u_d30100:8<br/>def O1<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_FRONTIER0(["External or unresolved source frontier"])
VF0_B_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by callback_registry_consumer / O1 LOAD<br/>ram:0xd30000<br/>writes u_d30100:8<br/>inputs 0x1:8, 0xd31000:8| VF0_B_FRONTIER0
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
VF0_F_N1(["callback_registry_consumer / V1 SSA output<br/>u_d30100:8<br/>def O1<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_F_N0(["callback_registry_consumer / V2 SSA output<br/>u_d30108:8<br/>def O2<br/>selected bits [0,64&#41;"])
VF0_F_N2(["callback_registry_consumer / V3 SSA output<br/>u_d30110:8<br/>def O3<br/>selected bits [0,64&#41;"])
VF0_F_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by callback_registry_consumer / O2 INT_ADD<br/>ram:0xd30001<br/>writes u_d30108:8<br/>inputs u_d30100:8, 0x8:8| VF0_F_N0
VF0_F_N0 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / LOAD / role address / LOAD address selects the memory content; address bits are not copied into the loaded value / conservative support / may / witnessed by callback_registry_consumer / O3 LOAD<br/>ram:0xd30002<br/>writes u_d30110:8<br/>inputs 0x1:8, u_d30108:8| VF0_F_N2
class VF0_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_F_STOP0 flowFrontier;
```

