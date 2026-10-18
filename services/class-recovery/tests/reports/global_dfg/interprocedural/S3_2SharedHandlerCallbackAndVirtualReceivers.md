# Global DFG Integration Report: S3_2SharedHandlerCallbackAndVirtualReceivers

The same installed machine handler is a supported target of an ordinary Task callback field and a virtual table slot. Their receiver roots and target-load routes remain callsite-specific; a code-address match alone does not establish that the two source-level receiver types are equal.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["ordinary_callback_dispatch_machine<br/>ram:0xe41000"])
CALL_F1(["virtual_slot_dispatch_machine<br/>ram:0xe42000"])
CALL_F2(["shared_handler_machine<br/>ram:0xe43000"])
CALL_F0 -->|O4 at ram:0xe41003 / listed candidate| CALL_F2
CALL_UNKNOWN_F0_C0{{"Residual target/effect unknown"}}
CALL_F0 -.->|O4 at ram:0xe41003 / residual unknown| CALL_UNKNOWN_F0_C0
CALL_F1 -->|O6 at ram:0xe42005 / listed candidate| CALL_F2
CALL_UNKNOWN_F1_C0{{"Residual target/effect unknown"}}
CALL_F1 -.->|O6 at ram:0xe42005 / residual unknown| CALL_UNKNOWN_F1_C0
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

Interprocedural queries use immutable view `psm-model-sha256-v19-34db8d3e2d1917fc0b3f532e8ad30ce97c69ecf3ef045f01297fe31798c00cfe` (epoch 1) pinned to Global DFG target revision 2. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| ordinary_callback_dispatch_machine | none | no | none |
| virtual_slot_dispatch_machine | none | no | none |
| shared_handler_machine | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| ordinary_callback_dispatch_machine | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| virtual_slot_dispatch_machine | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| shared_handler_machine | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| ordinary_callback_dispatch_machine | ram:0xe41000 | 2 | 5 | 6 | 1 | 1 | yes |
| virtual_slot_dispatch_machine | ram:0xe42000 | 2 | 7 | 9 | 1 | 2 | yes |
| shared_handler_machine | ram:0xe43000 | 1 | 3 | 6 | 0 | 1 | yes |

## Query observations

- The raw image oracle contains exactly three relocations: Task.callback -> handler, VirtualEntity.vfptr -> table, and table[1] -> handler.
- The callback target has one image read; the virtual target has two independent image reads.
- The handler body is installed once and receives distinct callsite-qualified argument routes.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| ordinary_callback_dispatch_machine@ram:14946304/g:1/call:14946307:0 | shared_handler_machine | `RCX` | No direct callee LOAD supplied | ordinary_callback_dispatch_machine SSA output V1 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| virtual_slot_dispatch_machine@ram:14950400/g:2/call:14950405:0 | shared_handler_machine | `RCX` | No direct callee LOAD supplied | virtual_slot_dispatch_machine SSA output V1 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function ordinary_callback_dispatch_machine

Entry: ram:0xe41000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_Task { void (*callback)(void *); unsigned long long value; };
void fx_call_as_callback(void) {
    // The fixture pins a receiver address so the callback slot has a concrete image relocation.
    fx_Task *p = (fx_Task *)0xe50000;
    p->callback(p);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe41000 | 0 | COPY | RCX | 0xe50000:8 |
| ram:0xe41001 | 0 | INT_ADD | u_e41100:8 | RCX, 0x0:8 |
| ram:0xe41002 | 0 | LOAD | u_e41108:8 | 0x1:8, u_e41100:8 |
| ram:0xe41003 | 0 | CALLIND | — | u_e41108:8 |
| ram:0xe41004 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xe41000 … ram:0xe41003\nops=4"]
F0_B2["B2\nram:0xe41004 … ram:0xe41004\nops=1"]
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
F0_V4["V4 constant\n0xe50000:8\n0xe50000"]
class F0_V4 constantValue;
F0_V5["V5 constant\n0x0:8\n0x0"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x1:8\n0x1"]
class F0_V6 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 LOAD\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 CALLIND\nB1"]
F0_O5["O5 RETURN\nB2"]
F0_V4 -->|input 0| F0_O1
F0_O1 -->|writes RCX / input 0| F0_O2
F0_V5 -->|input 1| F0_O2
F0_V6 -->|input 0| F0_O3
F0_O2 -->|writes u_e41100:8 / input 1| F0_O3
F0_O3 -->|writes u_e41108:8 / input 0| F0_O4
F0_V5 -->|input 0| F0_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xe41000 + 0 | COPY | V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xe41001 + 0 | INT_ADD | V1, V5 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xe41002 + 0 | LOAD | V6, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xe41003 + 0 | CALLIND | V3 | — | true | exact under CFG |
| O5 | B2 | ram:0xe41004 + 0 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RCX | O1 | — |  | yes |
| V2 | SSA output | u_e41100:8 | O2 | — |  | yes |
| V3 | SSA output | u_e41108:8 | O3 | — |  | yes |
| V4 | constant | 0xe50000:8 | — | 0xe50000 |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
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
| ordinary_callback_dispatch_machine@ram:14946304/g:1/call:14946307:0 | 1 | O4 | V3 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | LOAD | V2 | V3 | 8 | none observed | no |

## Function virtual_slot_dispatch_machine

Entry: ram:0xe42000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_VirtualEntityImage { void **vfptr; unsigned long long value; };
void fx_call_as_virtual(void) {
    // This fixed image object makes both vptr and function-slot relocations independently auditable.
    fx_VirtualEntityImage *p = (fx_VirtualEntityImage *)0xe50100;
    p->vfptr[1](p);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe42000 | 0 | COPY | RCX | 0xe50100:8 |
| ram:0xe42001 | 0 | INT_ADD | u_e42100:8 | RCX, 0x0:8 |
| ram:0xe42002 | 0 | LOAD | u_e42108:8 | 0x1:8, u_e42100:8 |
| ram:0xe42003 | 0 | INT_ADD | u_e42110:8 | u_e42108:8, 0x8:8 |
| ram:0xe42004 | 0 | LOAD | u_e42118:8 | 0x1:8, u_e42110:8 |
| ram:0xe42005 | 0 | CALLIND | — | u_e42118:8 |
| ram:0xe42006 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xe42000 … ram:0xe42005\nops=6"]
F1_B2["B2\nram:0xe42006 … ram:0xe42006\nops=1"]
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
F1_V6["V6 constant\n0xe50100:8\n0xe50100"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x0:8\n0x0"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0x1:8\n0x1"]
class F1_V8 constantValue;
F1_V9["V9 constant\n0x8:8\n0x8"]
class F1_V9 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 INT_ADD\nB1"]
F1_O3["O3 LOAD\nB1"]
class F1_O3 loadStoreOperation;
F1_O4["O4 INT_ADD\nB1"]
F1_O5["O5 LOAD\nB1"]
class F1_O5 loadStoreOperation;
F1_O6["O6 CALLIND\nB1"]
F1_O7["O7 RETURN\nB2"]
F1_V6 -->|input 0| F1_O1
F1_O1 -->|writes RCX / input 0| F1_O2
F1_V7 -->|input 1| F1_O2
F1_V8 -->|input 0| F1_O3
F1_O2 -->|writes u_e42100:8 / input 1| F1_O3
F1_O3 -->|writes u_e42108:8 / input 0| F1_O4
F1_V9 -->|input 1| F1_O4
F1_V8 -->|input 0| F1_O5
F1_O4 -->|writes u_e42110:8 / input 1| F1_O5
F1_O5 -->|writes u_e42118:8 / input 0| F1_O6
F1_V7 -->|input 0| F1_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xe42000 + 0 | COPY | V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xe42001 + 0 | INT_ADD | V1, V7 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xe42002 + 0 | LOAD | V8, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xe42003 + 0 | INT_ADD | V3, V9 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xe42004 + 0 | LOAD | V8, V4 | V5 | true | exact under CFG |
| O6 | B1 | ram:0xe42005 + 0 | CALLIND | V5 | — | true | exact under CFG |
| O7 | B2 | ram:0xe42006 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RCX | O1 | — |  | yes |
| V2 | SSA output | u_e42100:8 | O2 | — |  | yes |
| V3 | SSA output | u_e42108:8 | O3 | — |  | yes |
| V4 | SSA output | u_e42110:8 | O4 | — |  | yes |
| V5 | SSA output | u_e42118:8 | O5 | — |  | yes |
| V6 | constant | 0xe50100:8 | — | 0xe50100 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
| V8 | constant | 0x1:8 | — | 0x1 |  | yes |
| V9 | constant | 0x8:8 | — | 0x8 |  | yes |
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
| virtual_slot_dispatch_machine@ram:14950400/g:2/call:14950405:0 | 1 | O6 | V5 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | LOAD | V2 | V3 | 8 | none observed | no |
| M2 | O5 | LOAD | V4 | V5 | 8 | M1 | no |

## Function shared_handler_machine

Entry: ram:0xe43000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void fx_universal_handler(void *p) { observe64(*(unsigned long long *)((char *)p + 8)); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe43000 | 0 | INT_ADD | u_e43100:8 | RCX, 0x8:8 |
| ram:0xe43001 | 0 | LOAD | u_e43108:8 | 0x1:8, u_e43100:8 |
| ram:0xe43002 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xe43000 … ram:0xe43002\nops=3"]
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
F2_V2["V2 SSA output\nu_e43108:8"]
F2_V3["V3 local entry\nRCX"]
class F2_V3 entryPoint;
F2_V4["V4 constant\n0x8:8\n0x8"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0x1:8\n0x1"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x0:8\n0x0"]
class F2_V6 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 RETURN\nB1"]
F2_V3 -->|input 0| F2_O1
F2_V4 -->|input 1| F2_O1
F2_V5 -->|input 0| F2_O2
F2_O1 -->|writes u_e43100:8 / input 1| F2_O2
F2_O2 -->|writes u_e43108:8| F2_V2
F2_V6 -->|input 0| F2_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xe43000 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xe43001 + 0 | LOAD | V5, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xe43002 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_e43100:8 | O1 | — |  | yes |
| V2 | SSA output | u_e43108:8 | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x8:8 | — | 0x8 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_e43100:8 |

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

### Traversal 1: ordinary_callback_dispatch_machine / V3 SSA output / u_e41108:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **9**; nodes: **9**; edges: **9**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["ordinary_callback_dispatch_machine / V1 SSA output<br/>RCX<br/>def O1"])
F0_V2(["ordinary_callback_dispatch_machine / V2 SSA output<br/>u_e41100:8<br/>def O2"])
F0_V3(("ordinary_callback_dispatch_machine / V3 SSA output<br/>u_e41108:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V4(["ordinary_callback_dispatch_machine / V4 constant<br/>0xe50000:8<br/>0xe50000"])
class F0_V4 constantValue;
F0_V5(["ordinary_callback_dispatch_machine / V5 constant<br/>0x0:8<br/>0x0"])
class F0_V5 constantValue;
F0_V6(["ordinary_callback_dispatch_machine / V6 constant<br/>0x1:8<br/>0x1"])
class F0_V6 constantValue;
F0_O1["ordinary_callback_dispatch_machine / O1 COPY<br/>ram:0xe41000<br/>writes RCX<br/>inputs 0xe50000:8"]
F0_O2["ordinary_callback_dispatch_machine / O2 INT_ADD<br/>ram:0xe41001<br/>writes u_e41100:8<br/>inputs RCX, 0x0:8"]
F0_O3["ordinary_callback_dispatch_machine / O3 LOAD<br/>ram:0xe41002<br/>writes u_e41108:8<br/>inputs 0x1:8, u_e41100:8"]
class F0_O3 loadStoreOperation;
F0_O2 -->|value / def-use / must| F0_V1
F0_O3 -->|address / must| F0_V2
F0_O1 -->|value / def-use / must| F0_V4
F0_O2 -->|value / def-use / must| F0_V5
F0_O3 -->|value / def-use / must| F0_V6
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

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **7**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("ordinary_callback_dispatch_machine / V3 SSA output<br/>u_e41108:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_O4["ordinary_callback_dispatch_machine / O4 CALLIND<br/>ram:0xe41003<br/>inputs u_e41108:8"]
F2_V1(["shared_handler_machine / V1 SSA output<br/>u_e43100:8<br/>def O1"])
F2_V2(["shared_handler_machine / V2 SSA output<br/>u_e43108:8<br/>def O2"])
F2_V3(["shared_handler_machine / V3 local entry<br/>RCX"])
class F2_V3 entryPoint;
F2_O1["shared_handler_machine / O1 INT_ADD<br/>ram:0xe43000<br/>writes u_e43100:8<br/>inputs RCX, 0x8:8"]
F2_O2["shared_handler_machine / O2 LOAD<br/>ram:0xe43001<br/>writes u_e43108:8<br/>inputs 0x1:8, u_e43100:8"]
class F2_O2 loadStoreOperation;
F0_V3 -->|value / def-use / must| F0_O4
F0_O4 -.->|call input / may / call chain ordinary_callback_dispatch_machine@ram:14946304/g:1/call:14946307:0| F2_V3
F2_V1 -->|address / must / call chain ordinary_callback_dispatch_machine@ram:14946304/g:1/call:14946307:0| F2_O2
F2_V3 -->|value / def-use / must / call chain ordinary_callback_dispatch_machine@ram:14946304/g:1/call:14946307:0| F2_O1
F2_O1 -->|value / def-use / must / call chain ordinary_callback_dispatch_machine@ram:14946304/g:1/call:14946307:0| F2_V1
F2_O2 -->|value / def-use / must / call chain ordinary_callback_dispatch_machine@ram:14946304/g:1/call:14946307:0| F2_V2
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: virtual_slot_dispatch_machine / V3 SSA output / u_e42108:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **9**; nodes: **9**; edges: **9**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["virtual_slot_dispatch_machine / V1 SSA output<br/>RCX<br/>def O1"])
F1_V2(["virtual_slot_dispatch_machine / V2 SSA output<br/>u_e42100:8<br/>def O2"])
F1_V3(("virtual_slot_dispatch_machine / V3 SSA output<br/>u_e42108:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F1_V3 traversalOrigin;
F1_V6(["virtual_slot_dispatch_machine / V6 constant<br/>0xe50100:8<br/>0xe50100"])
class F1_V6 constantValue;
F1_V7(["virtual_slot_dispatch_machine / V7 constant<br/>0x0:8<br/>0x0"])
class F1_V7 constantValue;
F1_V8(["virtual_slot_dispatch_machine / V8 constant<br/>0x1:8<br/>0x1"])
class F1_V8 constantValue;
F1_O1["virtual_slot_dispatch_machine / O1 COPY<br/>ram:0xe42000<br/>writes RCX<br/>inputs 0xe50100:8"]
F1_O2["virtual_slot_dispatch_machine / O2 INT_ADD<br/>ram:0xe42001<br/>writes u_e42100:8<br/>inputs RCX, 0x0:8"]
F1_O3["virtual_slot_dispatch_machine / O3 LOAD<br/>ram:0xe42002<br/>writes u_e42108:8<br/>inputs 0x1:8, u_e42100:8"]
class F1_O3 loadStoreOperation;
F1_O2 -->|value / def-use / must| F1_V1
F1_O3 -->|address / must| F1_V2
F1_O1 -->|value / def-use / must| F1_V6
F1_O2 -->|value / def-use / must| F1_V7
F1_O3 -->|value / def-use / must| F1_V8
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

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **11**; nodes: **11**; edges: **10**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["shared_handler_machine / V1 SSA output<br/>u_e43100:8<br/>def O1"])
F2_V2(["shared_handler_machine / V2 SSA output<br/>u_e43108:8<br/>def O2"])
F2_V3(["shared_handler_machine / V3 local entry<br/>RCX"])
class F2_V3 entryPoint;
F2_O1["shared_handler_machine / O1 INT_ADD<br/>ram:0xe43000<br/>writes u_e43100:8<br/>inputs RCX, 0x8:8"]
F2_O2["shared_handler_machine / O2 LOAD<br/>ram:0xe43001<br/>writes u_e43108:8<br/>inputs 0x1:8, u_e43100:8"]
class F2_O2 loadStoreOperation;
F1_V3(("virtual_slot_dispatch_machine / V3 SSA output<br/>u_e42108:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F1_V3 traversalOrigin;
F1_V4(["virtual_slot_dispatch_machine / V4 SSA output<br/>u_e42110:8<br/>def O4"])
F1_V5(["virtual_slot_dispatch_machine / V5 SSA output<br/>u_e42118:8<br/>def O5"])
F1_O4["virtual_slot_dispatch_machine / O4 INT_ADD<br/>ram:0xe42003<br/>writes u_e42110:8<br/>inputs u_e42108:8, 0x8:8"]
F1_O5["virtual_slot_dispatch_machine / O5 LOAD<br/>ram:0xe42004<br/>writes u_e42118:8<br/>inputs 0x1:8, u_e42110:8"]
class F1_O5 loadStoreOperation;
F1_O6["virtual_slot_dispatch_machine / O6 CALLIND<br/>ram:0xe42005<br/>inputs u_e42118:8"]
F2_V1 -->|address / must / call chain virtual_slot_dispatch_machine@ram:14950400/g:2/call:14950405:0| F2_O2
F2_V3 -->|value / def-use / must / call chain virtual_slot_dispatch_machine@ram:14950400/g:2/call:14950405:0| F2_O1
F2_O1 -->|value / def-use / must / call chain virtual_slot_dispatch_machine@ram:14950400/g:2/call:14950405:0| F2_V1
F2_O2 -->|value / def-use / must / call chain virtual_slot_dispatch_machine@ram:14950400/g:2/call:14950405:0| F2_V2
F1_V3 -->|value / def-use / must| F1_O4
F1_V4 -->|address / must| F1_O5
F1_V5 -->|value / def-use / must| F1_O6
F1_O4 -->|value / def-use / must| F1_V4
F1_O5 -->|value / def-use / must| F1_V5
F1_O6 -.->|call input / may / call chain virtual_slot_dispatch_machine@ram:14950400/g:2/call:14950405:0| F2_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V3_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V3_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 3: virtual_slot_dispatch_machine / V5 SSA output / u_e42118:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **14**; nodes: **14**; edges: **16**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["virtual_slot_dispatch_machine / V1 SSA output<br/>RCX<br/>def O1"])
F1_V2(["virtual_slot_dispatch_machine / V2 SSA output<br/>u_e42100:8<br/>def O2"])
F1_V3(["virtual_slot_dispatch_machine / V3 SSA output<br/>u_e42108:8<br/>def O3"])
F1_V4(["virtual_slot_dispatch_machine / V4 SSA output<br/>u_e42110:8<br/>def O4"])
F1_V5(("virtual_slot_dispatch_machine / V5 SSA output<br/>u_e42118:8<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F1_V5 traversalOrigin;
F1_V6(["virtual_slot_dispatch_machine / V6 constant<br/>0xe50100:8<br/>0xe50100"])
class F1_V6 constantValue;
F1_V7(["virtual_slot_dispatch_machine / V7 constant<br/>0x0:8<br/>0x0"])
class F1_V7 constantValue;
F1_V8(["virtual_slot_dispatch_machine / V8 constant<br/>0x1:8<br/>0x1"])
class F1_V8 constantValue;
F1_V9(["virtual_slot_dispatch_machine / V9 constant<br/>0x8:8<br/>0x8"])
class F1_V9 constantValue;
F1_O1["virtual_slot_dispatch_machine / O1 COPY<br/>ram:0xe42000<br/>writes RCX<br/>inputs 0xe50100:8"]
F1_O2["virtual_slot_dispatch_machine / O2 INT_ADD<br/>ram:0xe42001<br/>writes u_e42100:8<br/>inputs RCX, 0x0:8"]
F1_O3["virtual_slot_dispatch_machine / O3 LOAD<br/>ram:0xe42002<br/>writes u_e42108:8<br/>inputs 0x1:8, u_e42100:8"]
class F1_O3 loadStoreOperation;
F1_O4["virtual_slot_dispatch_machine / O4 INT_ADD<br/>ram:0xe42003<br/>writes u_e42110:8<br/>inputs u_e42108:8, 0x8:8"]
F1_O5["virtual_slot_dispatch_machine / O5 LOAD<br/>ram:0xe42004<br/>writes u_e42118:8<br/>inputs 0x1:8, u_e42110:8"]
class F1_O5 loadStoreOperation;
F1_O2 -->|value / def-use / must| F1_V1
F1_O3 -->|address / must| F1_V2
F1_O4 -->|value / def-use / must| F1_V3
F1_O5 -->|address / must| F1_V4
F1_O1 -->|value / def-use / must| F1_V6
F1_O2 -->|value / def-use / must| F1_V7
F1_O3 -->|value / def-use / must| F1_V8
F1_O5 -->|value / def-use / must| F1_V8
F1_O4 -->|value / def-use / must| F1_V9
F1_V1 -->|value / def-use / must| F1_O1
F1_O3 -.->|memory contents / unknown| F1_O1
F1_V2 -->|value / def-use / must| F1_O2
F1_V3 -->|value / def-use / must| F1_O3
F1_O5 -.->|memory contents / unknown| F1_O3
F1_V4 -->|value / def-use / must| F1_O4
F1_V5 -->|value / def-use / must| F1_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V5_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V5_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **7**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["shared_handler_machine / V1 SSA output<br/>u_e43100:8<br/>def O1"])
F2_V2(["shared_handler_machine / V2 SSA output<br/>u_e43108:8<br/>def O2"])
F2_V3(["shared_handler_machine / V3 local entry<br/>RCX"])
class F2_V3 entryPoint;
F2_O1["shared_handler_machine / O1 INT_ADD<br/>ram:0xe43000<br/>writes u_e43100:8<br/>inputs RCX, 0x8:8"]
F2_O2["shared_handler_machine / O2 LOAD<br/>ram:0xe43001<br/>writes u_e43108:8<br/>inputs 0x1:8, u_e43100:8"]
class F2_O2 loadStoreOperation;
F1_V5(("virtual_slot_dispatch_machine / V5 SSA output<br/>u_e42118:8<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F1_V5 traversalOrigin;
F1_O6["virtual_slot_dispatch_machine / O6 CALLIND<br/>ram:0xe42005<br/>inputs u_e42118:8"]
F2_V1 -->|address / must / call chain virtual_slot_dispatch_machine@ram:14950400/g:2/call:14950405:0| F2_O2
F2_V3 -->|value / def-use / must / call chain virtual_slot_dispatch_machine@ram:14950400/g:2/call:14950405:0| F2_O1
F2_O1 -->|value / def-use / must / call chain virtual_slot_dispatch_machine@ram:14950400/g:2/call:14950405:0| F2_V1
F2_O2 -->|value / def-use / must / call chain virtual_slot_dispatch_machine@ram:14950400/g:2/call:14950405:0| F2_V2
F1_V5 -->|value / def-use / must| F1_O6
F1_O6 -.->|call input / may / call chain virtual_slot_dispatch_machine@ram:14950400/g:2/call:14950405:0| F2_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V5_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V5_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 4: shared_handler_machine / V3 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V3(("shared_handler_machine / V3 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F2_V3 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["shared_handler_machine / V1 SSA output<br/>u_e43100:8<br/>def O1"])
F2_V2(["shared_handler_machine / V2 SSA output<br/>u_e43108:8<br/>def O2"])
F2_V3(("shared_handler_machine / V3 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F2_V3 entryPointOrigin;
F2_O1["shared_handler_machine / O1 INT_ADD<br/>ram:0xe43000<br/>writes u_e43100:8<br/>inputs RCX, 0x8:8"]
F2_O2["shared_handler_machine / O2 LOAD<br/>ram:0xe43001<br/>writes u_e43108:8<br/>inputs 0x1:8, u_e43100:8"]
class F2_O2 loadStoreOperation;
F2_V1 -->|address / must| F2_O2
F2_V3 -->|value / def-use / must| F2_O1
F2_O1 -->|value / def-use / must| F2_V1
F2_O2 -->|value / def-use / must| F2_V2
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: ordinary_callback_dispatch_machine / V3 / u_e41108:8 / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N0(["ordinary_callback_dispatch_machine / V3 SSA output<br/>u_e41108:8<br/>def O3<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_FRONTIER0(["External or unresolved source frontier"])
VF0_B_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / LOAD / role payload / The load has an unresolved memory alternative / mapping unresolved / unknown / witnessed by ordinary_callback_dispatch_machine / O3 LOAD<br/>ram:0xe41002<br/>writes u_e41108:8<br/>inputs 0x1:8, u_e41100:8| VF0_B_FRONTIER0
class VF0_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_B_FRONTIER0 flowFrontier;
class VF0_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **1**; transitions: **0**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N1(["ordinary_callback_dispatch_machine / V3 SSA output<br/>u_e41108:8<br/>def O3<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_F_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
class VF0_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_F_STOP0 flowFrontier;
```

#### Value-flow selection 2: virtual_slot_dispatch_machine / V3 / u_e42108:8 / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N0(["virtual_slot_dispatch_machine / V3 SSA output<br/>u_e42108:8<br/>def O3<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_B_FRONTIER0(["External or unresolved source frontier"])
VF1_B_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF1_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / LOAD / role payload / The load has an unresolved memory alternative / mapping unresolved / unknown / witnessed by virtual_slot_dispatch_machine / O3 LOAD<br/>ram:0xe42002<br/>writes u_e42108:8<br/>inputs 0x1:8, u_e42100:8| VF1_B_FRONTIER0
class VF1_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_B_FRONTIER0 flowFrontier;
class VF1_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **2**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N1(["virtual_slot_dispatch_machine / V3 SSA output<br/>u_e42108:8<br/>def O3<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_F_N0(["virtual_slot_dispatch_machine / V4 SSA output<br/>u_e42110:8<br/>def O4<br/>selected bits [0,64&#41;"])
VF1_F_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF1_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by virtual_slot_dispatch_machine / O4 INT_ADD<br/>ram:0xe42003<br/>writes u_e42110:8<br/>inputs u_e42108:8, 0x8:8| VF1_F_N0
class VF1_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_F_STOP0 flowFrontier;
```

#### Value-flow selection 3: virtual_slot_dispatch_machine / V5 / u_e42118:8 / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_B_N0(["virtual_slot_dispatch_machine / V5 SSA output<br/>u_e42118:8<br/>def O5<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_B_FRONTIER0(["External or unresolved source frontier"])
VF2_B_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF2_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / LOAD / role payload / The load has an unresolved memory alternative / mapping unresolved / unknown / witnessed by virtual_slot_dispatch_machine / O5 LOAD<br/>ram:0xe42004<br/>writes u_e42118:8<br/>inputs 0x1:8, u_e42110:8| VF2_B_FRONTIER0
class VF2_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF2_B_FRONTIER0 flowFrontier;
class VF2_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **1**; transitions: **0**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_F_N1(["virtual_slot_dispatch_machine / V5 SSA output<br/>u_e42118:8<br/>def O5<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_F_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
class VF2_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF2_F_STOP0 flowFrontier;
```

