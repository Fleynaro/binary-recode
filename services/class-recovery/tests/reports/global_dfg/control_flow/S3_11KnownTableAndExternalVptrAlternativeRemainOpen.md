# Global DFG Integration Report: S3_11KnownTableAndExternalVptrAlternativeRemainOpen

One CALLIND follows an active vptr slot that has two branch-local reaching STOREs. The exact branch points to a read-only table whose +0x08 relocation names the installed Vehicle method; the other branch writes an external/corrupt table address with no mapped slot bytes. Keep the exact candidate and its receiver-field evidence, while retaining an explicit unknown remainder instead of claiming a closed Vehicle target set.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["fx_known_or_external_vptr_dispatch<br/>ram:0xe32000"])
CALL_F1(["fx_known_vehicle_method<br/>ram:0xe32100"])
CALL_F0 -->|O10 at ram:0xe32007 / listed candidate| CALL_F1
CALL_UNKNOWN_F0_C0{{"Residual target/effect unknown"}}
CALL_F0 -.->|O10 at ram:0xe32007 / residual unknown| CALL_UNKNOWN_F0_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_UNKNOWN_F0_C0 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-c7c20cb9d8d260d9800d5350509cfbbdc17cb9ecf0068e776f8fcd9ab1cbca0c` (epoch 1) pinned to Global DFG target revision 3. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| fx_known_or_external_vptr_dispatch | none | no | none |
| fx_known_vehicle_method | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| fx_known_or_external_vptr_dispatch | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| fx_known_vehicle_method | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| fx_known_or_external_vptr_dispatch | ram:0xe32000 | 5 | 11 | 13 | 1 | 4 | yes |
| fx_known_vehicle_method | ram:0xe32100 | 1 | 3 | 6 | 0 | 1 | yes |

## Query observations

- The raw CFG shows the branch that installs the external table and the branch that installs the known table.
- The call-target occurrence is the shared post-join value, so the two table alternatives cannot be mistaken for separate callsites.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| fx_known_or_external_vptr_dispatch@ram:14884864/g:1/call:14884871:0 | fx_known_vehicle_method | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node when `(((true && register:16:8 != const:1:8) \|\| (true && register:16:8 == const:1:8)) && register:16:8 == const:1:8)`<br/>local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node when `(((true && register:16:8 != const:1:8) \|\| (true && register:16:8 == const:1:8)) && register:16:8 != const:1:8)` | No exact caller STORE in query provenance | complete |

## Function fx_known_or_external_vptr_dispatch

Entry: ram:0xe32000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Vehicle { void **vptr; unsigned char reserved[0x18]; unsigned long long payload_0x20; };
extern void **runtime_active_vptr; // The fixture's single mutable vptr slot.
extern void **vehicle_table;
extern void **external_or_corrupt_table;
void dispatch(Vehicle *object, unsigned long long selector) {
    if (selector == 1) runtime_active_vptr = vehicle_table;
    else runtime_active_vptr = external_or_corrupt_table;
    ((void (*)(Vehicle *))runtime_active_vptr[1])(object);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe32000 | 0 | INT_EQUAL | u_e32100:1 | RDX, 0x1:8 |
| ram:0xe32001 | 0 | CBRANCH | — | 0xe32004:8, u_e32100:1 |
| ram:0xe32002 | 0 | STORE | — | 0x1:8, 0x920000:8, 0xfedc0000:8 |
| ram:0xe32003 | 0 | BRANCH | — | 0xe32006:8 |
| ram:0xe32004 | 0 | STORE | — | 0x1:8, 0x920000:8, 0x930000:8 |
| ram:0xe32005 | 0 | BRANCH | — | 0xe32006:8 |
| ram:0xe32006 | 0 | LOAD | u_e32108:8 | 0x1:8, 0x920000:8 |
| ram:0xe32006 | 1 | INT_ADD | u_e32110:8 | u_e32108:8, 0x8:8 |
| ram:0xe32006 | 2 | LOAD | u_e32118:8 | 0x1:8, u_e32110:8 |
| ram:0xe32007 | 0 | CALLIND | — | u_e32118:8 |
| ram:0xe32008 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xe32000 … ram:0xe32001\nops=2"]
F0_B2["B2\nram:0xe32002 … ram:0xe32003\nops=2"]
F0_B3["B3\nram:0xe32004 … ram:0xe32005\nops=2"]
F0_B4["B4\nram:0xe32006 … ram:0xe32007\nops=4"]
F0_B5["B5\nram:0xe32008 … ram:0xe32008\nops=1"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B3
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 unconditional / in-slot 0| F0_B4
F0_B3 -->|e5 unconditional / in-slot 1| F0_B4
F0_B4 -->|e6 unconditional / in-slot 0| F0_B5
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | RDX == 0x1:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | RDX != 0x1:8 | no |
| e4 | B2 | 0 | B4 | 0 | unconditional | true | no |
| e5 | B3 | 0 | B4 | 1 | unconditional | true | no |
| e6 | B4 | 0 | B5 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V5["V5 local entry\nRDX"]
class F0_V5 entryPoint;
F0_V6["V6 constant\n0x1:8\n0x1"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0xe32004:8\n0xe32004"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x920000:8\n0x920000"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0xfedc0000:8\n0xfedc0000"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0xe32006:8\n0xe32006"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x930000:8\n0x930000"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x8:8\n0x8"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x0:8\n0x0"]
class F0_V13 constantValue;
F0_O1["O1 INT_EQUAL\nB1"]
F0_O2["O2 CBRANCH\nB1"]
F0_O3["O3 STORE\nB2"]
class F0_O3 loadStoreOperation;
F0_O4["O4 BRANCH\nB2"]
F0_O5["O5 STORE\nB3"]
class F0_O5 loadStoreOperation;
F0_O6["O6 BRANCH\nB3"]
F0_O7["O7 LOAD\nB4"]
class F0_O7 loadStoreOperation;
F0_O8["O8 INT_ADD\nB4"]
F0_O9["O9 LOAD\nB4"]
class F0_O9 loadStoreOperation;
F0_O10["O10 CALLIND\nB4"]
F0_O11["O11 RETURN\nB5"]
F0_V5 -->|input 0| F0_O1
F0_V6 -->|input 1| F0_O1
F0_V7 -->|input 0| F0_O2
F0_O1 -->|writes u_e32100:1 / input 1| F0_O2
F0_V6 -->|input 0| F0_O3
F0_V8 -->|input 1| F0_O3
F0_V9 -->|input 2| F0_O3
F0_V10 -->|input 0| F0_O4
F0_V6 -->|input 0| F0_O5
F0_V8 -->|input 1| F0_O5
F0_V11 -->|input 2| F0_O5
F0_V10 -->|input 0| F0_O6
F0_V6 -->|input 0| F0_O7
F0_V8 -->|input 1| F0_O7
F0_O7 -->|writes u_e32108:8 / input 0| F0_O8
F0_V12 -->|input 1| F0_O8
F0_V6 -->|input 0| F0_O9
F0_O8 -->|writes u_e32110:8 / input 1| F0_O9
F0_O9 -->|writes u_e32118:8 / input 0| F0_O10
F0_V13 -->|input 0| F0_O11
F0_GM_ram_9568256_8{{"GLOBAL ram [0x920000, 0x920008&#41;"}}
class F0_GM_ram_9568256_8 globalMemory;
F0_O3 -->|STORE writes ram:0x920000 &#40;8 bytes&#41;| F0_GM_ram_9568256_8
F0_O5 -->|STORE writes ram:0x920000 &#40;8 bytes&#41;| F0_GM_ram_9568256_8
F0_GM_ram_9568256_8 -->|LOAD reads ram:0x920000 &#40;8 bytes&#41;| F0_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xe32000 + 0 | INT_EQUAL | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xe32001 + 0 | CBRANCH | V7, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0xe32002 + 0 | STORE | V6, V8, V9 | — | (true && RDX != 0x1:8) | exact under CFG |
| O4 | B2 | ram:0xe32003 + 0 | BRANCH | V10 | — | (true && RDX != 0x1:8) | exact under CFG |
| O5 | B3 | ram:0xe32004 + 0 | STORE | V6, V8, V11 | — | (true && RDX == 0x1:8) | exact under CFG |
| O6 | B3 | ram:0xe32005 + 0 | BRANCH | V10 | — | (true && RDX == 0x1:8) | exact under CFG |
| O7 | B4 | ram:0xe32006 + 0 | LOAD | V6, V8 | V2 | ((true && RDX != 0x1:8) \|\| (true && RDX == 0x1:8)) | exact under CFG |
| O8 | B4 | ram:0xe32006 + 1 | INT_ADD | V2, V12 | V3 | ((true && RDX != 0x1:8) \|\| (true && RDX == 0x1:8)) | exact under CFG |
| O9 | B4 | ram:0xe32006 + 2 | LOAD | V6, V3 | V4 | ((true && RDX != 0x1:8) \|\| (true && RDX == 0x1:8)) | exact under CFG |
| O10 | B4 | ram:0xe32007 + 0 | CALLIND | V4 | — | ((true && RDX != 0x1:8) \|\| (true && RDX == 0x1:8)) | exact under CFG |
| O11 | B5 | ram:0xe32008 + 0 | RETURN | V13 | — | ((true && RDX != 0x1:8) \|\| (true && RDX == 0x1:8)) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_e32100:1 | O1 | — |  | yes |
| V2 | SSA output | u_e32108:8 | O7 | — |  | yes |
| V3 | SSA output | u_e32110:8 | O8 | — |  | yes |
| V4 | SSA output | u_e32118:8 | O9 | — |  | yes |
| V5 | local entry | RDX | — | — |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0xe32004:8 | — | 0xe32004 |  | yes |
| V8 | constant | 0x920000:8 | — | 0x920000 |  | yes |
| V9 | constant | 0xfedc0000:8 | — | 0xfedc0000 |  | yes |
| V10 | constant | 0xe32006:8 | — | 0xe32006 |  | yes |
| V11 | constant | 0x930000:8 | — | 0x930000 |  | yes |
| V12 | constant | 0x8:8 | — | 0x8 |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RDX (register offset 0x10, 8 bytes) | O1 INT_EQUAL input[0] | V5 | RDX (register offset 0x10, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O2 CBRANCH input[1] | V1 | u_e32100:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| fx_known_or_external_vptr_dispatch@ram:14884864/g:1/call:14884871:0 | 1 | O10 | V4 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V8 | V9 | 8 | none observed | no |
| M2 | O5 | STORE | V8 | V11 | 8 | M1 | no |
| M3 | O7 | LOAD | V8 | V2 | 8 | M2 | no |
| M4 | O9 | LOAD | V3 | V4 | 8 | M3 | no |

## Function fx_known_vehicle_method

Entry: ram:0xe32100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void fx_known_vehicle_method(Vehicle *object) {
    observe64(object->payload_0x20);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe32100 | 0 | INT_ADD | u_e32200:8 | RCX, 0x20:8 |
| ram:0xe32101 | 0 | LOAD | u_e32208:8 | 0x1:8, u_e32200:8 |
| ram:0xe32102 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xe32100 … ram:0xe32102\nops=3"]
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
F1_V2["V2 SSA output\nu_e32208:8"]
F1_V3["V3 local entry\nRCX"]
class F1_V3 entryPoint;
F1_V4["V4 constant\n0x20:8\n0x20"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x1:8\n0x1"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x0:8\n0x0"]
class F1_V6 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 RETURN\nB1"]
F1_V3 -->|input 0| F1_O1
F1_V4 -->|input 1| F1_O1
F1_V5 -->|input 0| F1_O2
F1_O1 -->|writes u_e32200:8 / input 1| F1_O2
F1_O2 -->|writes u_e32208:8| F1_V2
F1_V6 -->|input 0| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xe32100 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xe32101 + 0 | LOAD | V5, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xe32102 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_e32200:8 | O1 | — |  | yes |
| V2 | SSA output | u_e32208:8 | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x20:8 | — | 0x20 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_e32200:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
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

### Traversal 1: fx_known_or_external_vptr_dispatch / V4 SSA output / u_e32118:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **13**; nodes: **13**; edges: **18**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["fx_known_or_external_vptr_dispatch / V2 SSA output<br/>u_e32108:8<br/>def O7"])
F0_V3(["fx_known_or_external_vptr_dispatch / V3 SSA output<br/>u_e32110:8<br/>def O8"])
F0_V4(("fx_known_or_external_vptr_dispatch / V4 SSA output<br/>u_e32118:8<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V6(["fx_known_or_external_vptr_dispatch / V6 constant<br/>0x1:8<br/>0x1"])
class F0_V6 constantValue;
F0_V8(["fx_known_or_external_vptr_dispatch / V8 constant<br/>0x920000:8<br/>0x920000"])
class F0_V8 constantValue;
F0_V9(["fx_known_or_external_vptr_dispatch / V9 constant<br/>0xfedc0000:8<br/>0xfedc0000"])
class F0_V9 constantValue;
F0_V11(["fx_known_or_external_vptr_dispatch / V11 constant<br/>0x930000:8<br/>0x930000"])
class F0_V11 constantValue;
F0_V12(["fx_known_or_external_vptr_dispatch / V12 constant<br/>0x8:8<br/>0x8"])
class F0_V12 constantValue;
F0_O3["fx_known_or_external_vptr_dispatch / O3 STORE<br/>ram:0xe32002<br/>inputs 0x1:8, 0x920000:8, 0xfedc0000:8"]
class F0_O3 loadStoreOperation;
F0_O5["fx_known_or_external_vptr_dispatch / O5 STORE<br/>ram:0xe32004<br/>inputs 0x1:8, 0x920000:8, 0x930000:8"]
class F0_O5 loadStoreOperation;
F0_O7["fx_known_or_external_vptr_dispatch / O7 LOAD<br/>ram:0xe32006<br/>writes u_e32108:8<br/>inputs 0x1:8, 0x920000:8"]
class F0_O7 loadStoreOperation;
F0_O8["fx_known_or_external_vptr_dispatch / O8 INT_ADD<br/>ram:0xe32006<br/>writes u_e32110:8<br/>inputs u_e32108:8, 0x8:8"]
F0_O9["fx_known_or_external_vptr_dispatch / O9 LOAD<br/>ram:0xe32006<br/>writes u_e32118:8<br/>inputs 0x1:8, u_e32110:8"]
class F0_O9 loadStoreOperation;
F0_O8 -->|value / def-use / must| F0_V2
F0_O9 -->|address / must| F0_V3
F0_O3 -->|value / def-use / must| F0_V6
F0_O5 -->|value / def-use / must| F0_V6
F0_O7 -->|value / def-use / must| F0_V6
F0_O9 -->|value / def-use / must| F0_V6
F0_O3 -->|address / must| F0_V8
F0_O5 -->|address / must| F0_V8
F0_O7 -->|address / must| F0_V8
F0_O3 -->|value / def-use / must| F0_V9
F0_O5 -->|value / def-use / must| F0_V11
F0_O8 -->|value / def-use / must| F0_V12
F0_O7 -.->|memory contents / may| F0_O3
F0_O7 -.->|memory contents / may| F0_O5
F0_V2 -->|value / def-use / must| F0_O7
F0_O9 -.->|memory contents / unknown| F0_O7
F0_V3 -->|value / def-use / must| F0_O8
F0_V4 -->|value / def-use / must| F0_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **7**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(("fx_known_or_external_vptr_dispatch / V4 SSA output<br/>u_e32118:8<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_O10["fx_known_or_external_vptr_dispatch / O10 CALLIND<br/>ram:0xe32007<br/>inputs u_e32118:8"]
F1_V1(["fx_known_vehicle_method / V1 SSA output<br/>u_e32200:8<br/>def O1"])
F1_V2(["fx_known_vehicle_method / V2 SSA output<br/>u_e32208:8<br/>def O2"])
F1_V3(["fx_known_vehicle_method / V3 local entry<br/>RCX"])
class F1_V3 entryPoint;
F1_O1["fx_known_vehicle_method / O1 INT_ADD<br/>ram:0xe32100<br/>writes u_e32200:8<br/>inputs RCX, 0x20:8"]
F1_O2["fx_known_vehicle_method / O2 LOAD<br/>ram:0xe32101<br/>writes u_e32208:8<br/>inputs 0x1:8, u_e32200:8"]
class F1_O2 loadStoreOperation;
F0_V4 -->|value / def-use / must| F0_O10
F0_O10 -.->|call input / may / &#40;&#40;true &amp;&amp; register:16:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:16:8 == 0x1:8&#41;&#41; / call chain fx_known_or_external_vptr_dispatch@ram:14884864/g:1/call:14884871:0| F1_V3
F1_V1 -->|address / must / &#40;&#40;true &amp;&amp; register:16:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:16:8 == 0x1:8&#41;&#41; / call chain fx_known_or_external_vptr_dispatch@ram:14884864/g:1/call:14884871:0| F1_O2
F1_V3 -->|value / def-use / must / &#40;&#40;true &amp;&amp; register:16:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:16:8 == 0x1:8&#41;&#41; / call chain fx_known_or_external_vptr_dispatch@ram:14884864/g:1/call:14884871:0| F1_O1
F1_O1 -->|value / def-use / must / &#40;&#40;true &amp;&amp; register:16:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:16:8 == 0x1:8&#41;&#41; / call chain fx_known_or_external_vptr_dispatch@ram:14884864/g:1/call:14884871:0| F1_V1
F1_O2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; register:16:8 != 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:16:8 == 0x1:8&#41;&#41; / call chain fx_known_or_external_vptr_dispatch@ram:14884864/g:1/call:14884871:0| F1_V2
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_FORWARD_FRONTIER_0 traversalFrontier;
```

