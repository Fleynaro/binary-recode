# Global DFG Integration Report: VtableDiscoveryUnlocksMoreDiscovery

An image-backed first CALLIND resolves to A. A writes B's entry address to a global target slot; a later LOAD and CALLIND in the original driver can resolve only after Global DFG evaluates that call under the current immutable target overlay. B then contributes an exact object field observation.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["feedback_dispatch_driver<br/>ram:0xd62000"])
CALL_F1(["feedback_target_writer_A<br/>ram:0xd62100"])
CALL_F2(["feedback_field_reader_B<br/>ram:0xd62200"])
CALL_F0 -->|O3 at ram:0xd62001 / listed candidate| CALL_F1
CALL_UNKNOWN_F0_C0{{"Residual target/effect unknown"}}
CALL_F0 -.->|O3 at ram:0xd62001 / residual unknown| CALL_UNKNOWN_F0_C0
CALL_F0 -->|O6 at ram:0xd62003 / listed candidate| CALL_F2
CALL_UNKNOWN_F0_C1{{"Residual target/effect unknown"}}
CALL_F0 -.->|O6 at ram:0xd62003 / residual unknown| CALL_UNKNOWN_F0_C1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_UNKNOWN_F0_C0 unresolvedTarget;
class CALL_UNKNOWN_F0_C1 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-04a09df412e4626c1160d768fae44cd1d42ed07cb045d774bd57ca8140a3c3a0` (epoch 1) pinned to Global DFG target revision 4. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| feedback_dispatch_driver | none | no | none |
| feedback_target_writer_A | none | no | none |
| feedback_field_reader_B | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| feedback_dispatch_driver | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| feedback_target_writer_A | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| feedback_field_reader_B | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| feedback_dispatch_driver | ram:0xd62000 | 3 | 7 | 10 | 2 | 2 | yes |
| feedback_target_writer_A | ram:0xd62100 | 1 | 2 | 4 | 0 | 1 | yes |
| feedback_field_reader_B | ram:0xd62200 | 1 | 4 | 7 | 0 | 1 | yes |

## Query observations

- The report presents all three Low P-code bodies, the image relocation, the two CALLIND target facts, and the receiver field route from B.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| feedback_dispatch_driver@ram:14032896/g:1/call:14032899:0 | feedback_field_reader_B | `RCX` | No direct callee LOAD supplied | feedback_dispatch_driver SSA output V4 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function feedback_dispatch_driver

Entry: ram:0xd62000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned run_dispatches(Object *object) {
    void (*first)(Object *) = *(void (**)(Object *))0x8a0000;
    first(object); // The exact read-only image relocation selects A.
    void (*second)(Object *) = *(void (**)(Object *))0x8a0100;
    second(object); // A stores this slot's target during the first call.
    return 0;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd62000 | 0 | COPY | RBX | RCX |
| ram:0xd62000 | 1 | LOAD | u_d62100:8 | 0x1:8, 0x8a0000:8 |
| ram:0xd62001 | 0 | CALLIND | — | u_d62100:8 |
| ram:0xd62002 | 0 | COPY | RCX | RBX |
| ram:0xd62002 | 1 | LOAD | u_d62108:8 | 0x1:8, 0x8a0100:8 |
| ram:0xd62003 | 0 | CALLIND | — | u_d62108:8 |
| ram:0xd62004 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd62000 … ram:0xd62001\nops=3"]
F0_B2["B2\nram:0xd62002 … ram:0xd62003\nops=3"]
F0_B3["B3\nram:0xd62004 … ram:0xd62004\nops=1"]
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
F0_V1["V1 call effect\nRBX"]
F0_V2["V2 SSA output\nRBX"]
F0_V4["V4 SSA output\nRCX"]
F0_V6["V6 local entry\nRCX"]
class F0_V6 entryPoint;
F0_V7["V7 constant\n0x1:8\n0x1"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x8a0000:8\n0x8a0000"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x8a0100:8\n0x8a0100"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x0:8\n0x0"]
class F0_V10 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 CALLIND\nB1"]
F0_O4["O4 COPY\nB2"]
F0_O5["O5 LOAD\nB2"]
class F0_O5 loadStoreOperation;
F0_O6["O6 CALLIND\nB2"]
F0_O7["O7 RETURN\nB3"]
F0_V6 -->|input 0| F0_O1
F0_O1 -->|writes RBX| F0_V2
F0_V7 -->|input 0| F0_O2
F0_V8 -->|input 1| F0_O2
F0_O2 -->|writes u_d62100:8 / input 0| F0_O3
F0_V1 -->|input 0| F0_O4
F0_O4 -->|writes RCX| F0_V4
F0_V7 -->|input 0| F0_O5
F0_V9 -->|input 1| F0_O5
F0_O5 -->|writes u_d62108:8 / input 0| F0_O6
F0_V10 -->|input 0| F0_O7
F0_GM_ram_9043968_8{{"GLOBAL ram [0x8a0000, 0x8a0008&#41;"}}
class F0_GM_ram_9043968_8 globalMemory;
F0_GM_ram_9043968_8 -->|LOAD reads ram:0x8a0000 &#40;8 bytes&#41;| F0_O2
F0_GM_ram_9044224_8{{"GLOBAL ram [0x8a0100, 0x8a0108&#41;"}}
class F0_GM_ram_9044224_8 globalMemory;
F0_GM_ram_9044224_8 -->|LOAD reads ram:0x8a0100 &#40;8 bytes&#41;| F0_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd62000 + 0 | COPY | V6 | V2 | true | exact under CFG |
| O2 | B1 | ram:0xd62000 + 1 | LOAD | V7, V8 | V3 | true | exact under CFG |
| O3 | B1 | ram:0xd62001 + 0 | CALLIND | V3 | — | true | exact under CFG |
| O4 | B2 | ram:0xd62002 + 0 | COPY | V1 | V4 | true | exact under CFG |
| O5 | B2 | ram:0xd62002 + 1 | LOAD | V7, V9 | V5 | true | exact under CFG |
| O6 | B2 | ram:0xd62003 + 0 | CALLIND | V5 | — | true | exact under CFG |
| O7 | B3 | ram:0xd62004 + 0 | RETURN | V10 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RBX | O3 | — |  | yes |
| V2 | SSA output | RBX | O1 | — |  | yes |
| V3 | SSA output | u_d62100:8 | O2 | — |  | yes |
| V4 | SSA output | RCX | O4 | — |  | yes |
| V5 | SSA output | u_d62108:8 | O5 | — |  | yes |
| V6 | local entry | RCX | — | — |  | yes |
| V7 | constant | 0x1:8 | — | 0x1 |  | yes |
| V8 | constant | 0x8a0000:8 | — | 0x8a0000 |  | yes |
| V9 | constant | 0x8a0100:8 | — | 0x8a0100 |  | yes |
| V10 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V6 | RCX (register offset 0x8, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RBX (register offset 0x18, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| feedback_dispatch_driver@ram:14032896/g:1/call:14032897:0 | 1 | O3 | V3 | unresolved | virtual target/effect relation resolved at query time |
| feedback_dispatch_driver@ram:14032896/g:1/call:14032899:0 | 1 | O6 | V5 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V8 | V3 | 8 | none observed | no |
| M2 | O5 | LOAD | V9 | V5 | 8 | M1 | yes |

## Function feedback_target_writer_A

Entry: ram:0xd62100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void feedback_target_writer_A(void) {
    *(void **)0x8a0100 = feedback_field_reader_B;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd62100 | 0 | STORE | — | 0x1:8, 0x8a0100:8, 0xd62200:8 |
| ram:0xd62101 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xd62100 … ram:0xd62101\nops=2"]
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
F1_V1["V1 constant\n0x1:8\n0x1"]
class F1_V1 constantValue;
F1_V2["V2 constant\n0x8a0100:8\n0x8a0100"]
class F1_V2 constantValue;
F1_V3["V3 constant\n0xd62200:8\n0xd62200"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x0:8\n0x0"]
class F1_V4 constantValue;
F1_O1["O1 STORE\nB1"]
class F1_O1 loadStoreOperation;
F1_O2["O2 RETURN\nB1"]
F1_V1 -->|input 0| F1_O1
F1_V2 -->|input 1| F1_O1
F1_V3 -->|input 2| F1_O1
F1_V4 -->|input 0| F1_O2
F1_GM_ram_9044224_8{{"GLOBAL ram [0x8a0100, 0x8a0108&#41;"}}
class F1_GM_ram_9044224_8 globalMemory;
F1_O1 -->|STORE writes ram:0x8a0100 &#40;8 bytes&#41;| F1_GM_ram_9044224_8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd62100 + 0 | STORE | V1, V2, V3 | — | true | exact under CFG |
| O2 | B1 | ram:0xd62101 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x1:8 | — | 0x1 |  | yes |
| V2 | constant | 0x8a0100:8 | — | 0x8a0100 |  | yes |
| V3 | constant | 0xd62200:8 | — | 0xd62200 |  | yes |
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

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | STORE | V2 | V3 | 8 | none observed | no |

## Function feedback_field_reader_B

Entry: ram:0xd62200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned feedback_field_reader_B(Object *object) {
    return object->field_0x20;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd62200 | 0 | INT_ADD | u_d62300:8 | RCX, 0x20:8 |
| ram:0xd62201 | 0 | LOAD | u_d62308:4 | 0x1:8, u_d62300:8 |
| ram:0xd62202 | 0 | COPY | u_d62310:4 | u_d62308:4 |
| ram:0xd62203 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xd62200 … ram:0xd62203\nops=4"]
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
F2_V3["V3 SSA output\nu_d62310:4"]
F2_V4["V4 local entry\nRCX"]
class F2_V4 entryPoint;
F2_V5["V5 constant\n0x20:8\n0x20"]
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
F2_O1 -->|writes u_d62300:8 / input 1| F2_O2
F2_O2 -->|writes u_d62308:4 / input 0| F2_O3
F2_O3 -->|writes u_d62310:4| F2_V3
F2_V7 -->|input 0| F2_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd62200 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd62201 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd62202 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd62203 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d62300:8 | O1 | — |  | yes |
| V2 | SSA output | u_d62308:4 | O2 | — |  | yes |
| V3 | SSA output | u_d62310:4 | O3 | — |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d62300:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_d62308:4 |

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
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: feedback_field_reader_B / V2 SSA output / u_d62308:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["feedback_field_reader_B / V1 SSA output<br/>u_d62300:8<br/>def O1"])
F2_V2(("feedback_field_reader_B / V2 SSA output<br/>u_d62308:4<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F2_V2 traversalOrigin;
F2_V4(["feedback_field_reader_B / V4 local entry<br/>RCX"])
class F2_V4 entryPoint;
F2_V5(["feedback_field_reader_B / V5 constant<br/>0x20:8<br/>0x20"])
class F2_V5 constantValue;
F2_V6(["feedback_field_reader_B / V6 constant<br/>0x1:8<br/>0x1"])
class F2_V6 constantValue;
F2_O1["feedback_field_reader_B / O1 INT_ADD<br/>ram:0xd62200<br/>writes u_d62300:8<br/>inputs RCX, 0x20:8"]
F2_O2["feedback_field_reader_B / O2 LOAD<br/>ram:0xd62201<br/>writes u_d62308:4<br/>inputs 0x1:8, u_d62300:8"]
class F2_O2 loadStoreOperation;
F2_O2 -->|address / must| F2_V1
F2_O1 -->|value / def-use / must| F2_V4
F2_O1 -->|value / def-use / must| F2_V5
F2_O2 -->|value / def-use / must| F2_V6
F2_V1 -->|value / def-use / must| F2_O1
F2_V2 -->|value / def-use / must| F2_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: feedback_field_reader_B / V6 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F2_V6 -.->|incomplete frontier| F2_V2_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V2(("feedback_field_reader_B / V2 SSA output<br/>u_d62308:4<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F2_V2 traversalOrigin;
F2_V3(["feedback_field_reader_B / V3 SSA output<br/>u_d62310:4<br/>def O3"])
F2_O3["feedback_field_reader_B / O3 COPY<br/>ram:0xd62202<br/>writes u_d62310:4<br/>inputs u_d62308:4"]
F2_V2 -->|value / def-use / must| F2_O3
F2_O3 -->|value / def-use / must| F2_V3
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

