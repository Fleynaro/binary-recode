# Global DFG Integration Report: InterproceduralVolatileAndAtomicMemoryBarriers

Each caller seeds Record::payload, calls a direct writer whose STORE is annotated volatile or atomic, and reads the same field after return. The current-memory route must retain the matching incomplete reason and must not promote the callee's written constant to a stable exact value.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["volatile_memory_reader<br/>ram:0x82d000"])
CALL_F1(["volatile_memory_writer<br/>ram:0x82d800"])
CALL_F2(["atomic_memory_reader<br/>ram:0x82e000"])
CALL_F3(["atomic_memory_writer<br/>ram:0x82e800"])
CALL_F0 -->|O4 at ram:0x82d001 / listed candidate| CALL_F1
CALL_F2 -->|O4 at ram:0x82e001 / listed candidate| CALL_F3
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-83a45e0e414fa71895d0f2b3f89cbc723837e1d098b2066c8a9bfc31267c51cf` (epoch 1) pinned to Global DFG target revision 6. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| volatile_memory_reader | test.msvc_x64.rdi_preserved.v1 | yes | none |
| volatile_memory_writer | none | no | none |
| atomic_memory_reader | test.msvc_x64.rdi_preserved.v1 | yes | none |
| atomic_memory_writer | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| volatile_memory_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| volatile_memory_writer | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| atomic_memory_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| atomic_memory_writer | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| volatile_memory_reader | ram:0x82d000 | 2 | 8 | 12 | 1 | 2 | yes |
| volatile_memory_writer | ram:0x82d800 | 1 | 3 | 6 | 0 | 1 | yes |
| atomic_memory_reader | ram:0x82e000 | 2 | 8 | 12 | 1 | 2 | yes |
| atomic_memory_writer | ram:0x82e800 | 1 | 3 | 6 | 0 | 1 | yes |

## Query observations

- Volatile writer at 0x82d800: post-call LOAD has 1 alternatives, unresolved=true, reason=volatile_memory_access; caller CALL provenance retained.
- Atomic writer at 0x82e800: post-call LOAD has 1 alternatives, unresolved=true, reason=atomic_memory_access; caller CALL provenance retained.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| volatile_memory_reader@ram:8572928/g:2/call:8572929:0 | volatile_memory_writer | `RCX` | No direct callee LOAD supplied | volatile_memory_reader SSA output V2 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| atomic_memory_reader@ram:8577024/g:4/call:8577025:0 | atomic_memory_writer | `RCX` | No direct callee LOAD supplied | atomic_memory_reader SSA output V2 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function volatile_memory_reader

Entry: ram:0x82d000; local graph revision: 2; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int read_after_volatile_write(Record *p) {
    p->payload = 0x5e4d3c2b;
    write_volatile(p);
    return p->payload;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x82d000 | 0 | COPY | RCX | RDI |
| ram:0x82d000 | 1 | INT_ADD | u_82d120:8 | RDI, 0x10:8 |
| ram:0x82d000 | 2 | STORE | — | 0x1:8, u_82d120:8, 0x5e4d3c2b:4 |
| ram:0x82d001 | 0 | CALL | — | 0x82d800:8 |
| ram:0x82d002 | 0 | INT_ADD | u_82d100:8 | RDI, 0x10:8 |
| ram:0x82d002 | 1 | LOAD | u_82d108:4 | 0x1:8, u_82d100:8 |
| ram:0x82d002 | 2 | COPY | register:0x0:4 | u_82d108:4 |
| ram:0x82d002 | 3 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x82d000 … ram:0x82d001\nops=4"]
F0_B2["B2\nram:0x82d002 … ram:0x82d002\nops=4"]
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
F0_V1["V1 call effect\nRDI"]
F0_V2["V2 SSA output\nRCX"]
F0_V6["V6 SSA output\nregister:0x0:4"]
F0_V7["V7 local entry\nRDI"]
class F0_V7 entryPoint;
F0_V8["V8 constant\n0x10:8\n0x10"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x1:8\n0x1"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x5e4d3c2b:4\n0x5e4d3c2b"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x82d800:8\n0x82d800"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x0:8\n0x0"]
class F0_V12 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 STORE\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 CALL\nB1"]
F0_O5["O5 INT_ADD\nB2"]
F0_O6["O6 LOAD\nB2"]
class F0_O6 loadStoreOperation;
F0_O7["O7 COPY\nB2"]
F0_O8["O8 RETURN\nB2"]
F0_V7 -->|input 0| F0_O1
F0_O1 -->|writes RCX| F0_V2
F0_V7 -->|input 0| F0_O2
F0_V8 -->|input 1| F0_O2
F0_V9 -->|input 0| F0_O3
F0_O2 -->|writes u_82d120:8 / input 1| F0_O3
F0_V10 -->|input 2| F0_O3
F0_V11 -->|input 0| F0_O4
F0_V1 -->|input 0| F0_O5
F0_V8 -->|input 1| F0_O5
F0_V9 -->|input 0| F0_O6
F0_O5 -->|writes u_82d100:8 / input 1| F0_O6
F0_O6 -->|writes u_82d108:4 / input 0| F0_O7
F0_O7 -->|writes register:0x0:4| F0_V6
F0_V12 -->|input 0| F0_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x82d000 + 0 | COPY | V7 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x82d000 + 1 | INT_ADD | V7, V8 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x82d000 + 2 | STORE | V9, V3, V10 | — | true | exact under CFG |
| O4 | B1 | ram:0x82d001 + 0 | CALL | V11 | — | true | exact under CFG |
| O5 | B2 | ram:0x82d002 + 0 | INT_ADD | V1, V8 | V4 | true | exact under CFG |
| O6 | B2 | ram:0x82d002 + 1 | LOAD | V9, V4 | V5 | true | exact under CFG |
| O7 | B2 | ram:0x82d002 + 2 | COPY | V5 | V6 | true | exact under CFG |
| O8 | B2 | ram:0x82d002 + 3 | RETURN | V12 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RDI | O4 | — |  | yes |
| V2 | SSA output | RCX | O1 | — |  | yes |
| V3 | SSA output | u_82d120:8 | O2 | — |  | yes |
| V4 | SSA output | u_82d100:8 | O5 | — |  | yes |
| V5 | SSA output | u_82d108:4 | O6 | — |  | yes |
| V6 | SSA output | register:0x0:4 | O7 | — |  | yes |
| V7 | local entry | RDI | — | — |  | yes |
| V8 | constant | 0x10:8 | — | 0x10 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x5e4d3c2b:4 | — | 0x5e4d3c2b |  | yes |
| V11 | constant | 0x82d800:8 | — | 0x82d800 |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RDI (register offset 0x38, 8 bytes) | O1 COPY input[0] | V7 | RDI (register offset 0x38, 8 bytes) |
| RDI (register offset 0x38, 8 bytes) | O2 INT_ADD input[0] | V7 | RDI (register offset 0x38, 8 bytes) |
| RDI (register offset 0x38, 8 bytes) | O3 STORE input[1] | V3 | u_82d120:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RDI (register offset 0x38, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| volatile_memory_reader@ram:8572928/g:2/call:8572929:0 | 0 | O4 | V11 | 0x82d800 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V3 | V10 | 4 | none observed | no |
| M2 | O6 | LOAD | V4 | V5 | 4 | M1 | yes |

## Function volatile_memory_writer

Entry: ram:0x82d800; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void write_volatile(Record *p) {
    p->payload = 0xa1b2c3d4; // volatile STORE
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x82d800 | 0 | INT_ADD | u_82d900:8 | RCX, 0x10:8 |
| ram:0x82d800 | 1 | STORE | — | 0x1:8, u_82d900:8, 0xa1b2c3d4:4 |
| ram:0x82d800 | 2 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x82d800 … ram:0x82d800\nops=3"]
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
F1_V2["V2 local entry\nRCX"]
class F1_V2 entryPoint;
F1_V3["V3 constant\n0x10:8\n0x10"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x1:8\n0x1"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0xa1b2c3d4:4\n0xa1b2c3d4"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x0:8\n0x0"]
class F1_V6 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 STORE\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 RETURN\nB1"]
F1_V2 -->|input 0| F1_O1
F1_V3 -->|input 1| F1_O1
F1_V4 -->|input 0| F1_O2
F1_O1 -->|writes u_82d900:8 / input 1| F1_O2
F1_V5 -->|input 2| F1_O2
F1_V6 -->|input 0| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x82d800 + 0 | INT_ADD | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x82d800 + 1 | STORE [volatile] | V4, V1, V5 | — | true | exact under CFG |
| O3 | B1 | ram:0x82d800 + 2 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_82d900:8 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x10:8 | — | 0x10 |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | constant | 0xa1b2c3d4:4 | — | 0xa1b2c3d4 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V2 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_82d900:8 |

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
| M1 | O2 | STORE | V1 | V5 | 4 | none observed | no |

## Function atomic_memory_reader

Entry: ram:0x82e000; local graph revision: 4; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int read_after_atomic_write(Record *p) {
    p->payload = 0x2b3c4d5e;
    write_atomic(p);
    return p->payload;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x82e000 | 0 | COPY | RCX | RDI |
| ram:0x82e000 | 1 | INT_ADD | u_82e120:8 | RDI, 0x10:8 |
| ram:0x82e000 | 2 | STORE | — | 0x1:8, u_82e120:8, 0x2b3c4d5e:4 |
| ram:0x82e001 | 0 | CALL | — | 0x82e800:8 |
| ram:0x82e002 | 0 | INT_ADD | u_82e100:8 | RDI, 0x10:8 |
| ram:0x82e002 | 1 | LOAD | u_82e108:4 | 0x1:8, u_82e100:8 |
| ram:0x82e002 | 2 | COPY | register:0x0:4 | u_82e108:4 |
| ram:0x82e002 | 3 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x82e000 … ram:0x82e001\nops=4"]
F2_B2["B2\nram:0x82e002 … ram:0x82e002\nops=4"]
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
F2_V1["V1 call effect\nRDI"]
F2_V2["V2 SSA output\nRCX"]
F2_V6["V6 SSA output\nregister:0x0:4"]
F2_V7["V7 local entry\nRDI"]
class F2_V7 entryPoint;
F2_V8["V8 constant\n0x10:8\n0x10"]
class F2_V8 constantValue;
F2_V9["V9 constant\n0x1:8\n0x1"]
class F2_V9 constantValue;
F2_V10["V10 constant\n0x2b3c4d5e:4\n0x2b3c4d5e"]
class F2_V10 constantValue;
F2_V11["V11 constant\n0x82e800:8\n0x82e800"]
class F2_V11 constantValue;
F2_V12["V12 constant\n0x0:8\n0x0"]
class F2_V12 constantValue;
F2_O1["O1 COPY\nB1"]
F2_O2["O2 INT_ADD\nB1"]
F2_O3["O3 STORE\nB1"]
class F2_O3 loadStoreOperation;
F2_O4["O4 CALL\nB1"]
F2_O5["O5 INT_ADD\nB2"]
F2_O6["O6 LOAD\nB2"]
class F2_O6 loadStoreOperation;
F2_O7["O7 COPY\nB2"]
F2_O8["O8 RETURN\nB2"]
F2_V7 -->|input 0| F2_O1
F2_O1 -->|writes RCX| F2_V2
F2_V7 -->|input 0| F2_O2
F2_V8 -->|input 1| F2_O2
F2_V9 -->|input 0| F2_O3
F2_O2 -->|writes u_82e120:8 / input 1| F2_O3
F2_V10 -->|input 2| F2_O3
F2_V11 -->|input 0| F2_O4
F2_V1 -->|input 0| F2_O5
F2_V8 -->|input 1| F2_O5
F2_V9 -->|input 0| F2_O6
F2_O5 -->|writes u_82e100:8 / input 1| F2_O6
F2_O6 -->|writes u_82e108:4 / input 0| F2_O7
F2_O7 -->|writes register:0x0:4| F2_V6
F2_V12 -->|input 0| F2_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x82e000 + 0 | COPY | V7 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x82e000 + 1 | INT_ADD | V7, V8 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x82e000 + 2 | STORE | V9, V3, V10 | — | true | exact under CFG |
| O4 | B1 | ram:0x82e001 + 0 | CALL | V11 | — | true | exact under CFG |
| O5 | B2 | ram:0x82e002 + 0 | INT_ADD | V1, V8 | V4 | true | exact under CFG |
| O6 | B2 | ram:0x82e002 + 1 | LOAD | V9, V4 | V5 | true | exact under CFG |
| O7 | B2 | ram:0x82e002 + 2 | COPY | V5 | V6 | true | exact under CFG |
| O8 | B2 | ram:0x82e002 + 3 | RETURN | V12 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RDI | O4 | — |  | yes |
| V2 | SSA output | RCX | O1 | — |  | yes |
| V3 | SSA output | u_82e120:8 | O2 | — |  | yes |
| V4 | SSA output | u_82e100:8 | O5 | — |  | yes |
| V5 | SSA output | u_82e108:4 | O6 | — |  | yes |
| V6 | SSA output | register:0x0:4 | O7 | — |  | yes |
| V7 | local entry | RDI | — | — |  | yes |
| V8 | constant | 0x10:8 | — | 0x10 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x2b3c4d5e:4 | — | 0x2b3c4d5e |  | yes |
| V11 | constant | 0x82e800:8 | — | 0x82e800 |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RDI (register offset 0x38, 8 bytes) | O1 COPY input[0] | V7 | RDI (register offset 0x38, 8 bytes) |
| RDI (register offset 0x38, 8 bytes) | O2 INT_ADD input[0] | V7 | RDI (register offset 0x38, 8 bytes) |
| RDI (register offset 0x38, 8 bytes) | O3 STORE input[1] | V3 | u_82e120:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RDI (register offset 0x38, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| atomic_memory_reader@ram:8577024/g:4/call:8577025:0 | 0 | O4 | V11 | 0x82e800 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V3 | V10 | 4 | none observed | no |
| M2 | O6 | LOAD | V4 | V5 | 4 | M1 | yes |

## Function atomic_memory_writer

Entry: ram:0x82e800; local graph revision: 3; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void write_atomic(Record *p) {
    p->payload = 0xd4c3b2a1; // atomic STORE
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x82e800 | 0 | INT_ADD | u_82e900:8 | RCX, 0x10:8 |
| ram:0x82e800 | 1 | STORE | — | 0x1:8, u_82e900:8, 0xd4c3b2a1:4 |
| ram:0x82e800 | 2 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0x82e800 … ram:0x82e800\nops=3"]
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
F3_V2["V2 local entry\nRCX"]
class F3_V2 entryPoint;
F3_V3["V3 constant\n0x10:8\n0x10"]
class F3_V3 constantValue;
F3_V4["V4 constant\n0x1:8\n0x1"]
class F3_V4 constantValue;
F3_V5["V5 constant\n0xd4c3b2a1:4\n0xd4c3b2a1"]
class F3_V5 constantValue;
F3_V6["V6 constant\n0x0:8\n0x0"]
class F3_V6 constantValue;
F3_O1["O1 INT_ADD\nB1"]
F3_O2["O2 STORE\nB1"]
class F3_O2 loadStoreOperation;
F3_O3["O3 RETURN\nB1"]
F3_V2 -->|input 0| F3_O1
F3_V3 -->|input 1| F3_O1
F3_V4 -->|input 0| F3_O2
F3_O1 -->|writes u_82e900:8 / input 1| F3_O2
F3_V5 -->|input 2| F3_O2
F3_V6 -->|input 0| F3_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x82e800 + 0 | INT_ADD | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x82e800 + 1 | STORE [atomic] | V4, V1, V5 | — | true | exact under CFG |
| O3 | B1 | ram:0x82e800 + 2 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_82e900:8 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x10:8 | — | 0x10 |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | constant | 0xd4c3b2a1:4 | — | 0xd4c3b2a1 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V2 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_82e900:8 |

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
| M1 | O2 | STORE | V1 | V5 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: volatile_memory_writer / V2 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **6**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["volatile_memory_reader / V2 SSA output<br/>RCX<br/>def O1"])
F0_V7(["volatile_memory_reader / V7 local entry<br/>RDI"])
class F0_V7 entryPoint;
F0_O1["volatile_memory_reader / O1 COPY<br/>ram:0x82d000<br/>writes RCX<br/>inputs RDI"]
F1_V2(("volatile_memory_writer / V2 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 entryPointOrigin;
F1_V2 -.->|call input / may| F0_V2
F0_O1 -->|value / def-use / must| F0_V7
F0_V2 -->|value / def-use / must| F0_O1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["volatile_memory_writer / V1 SSA output<br/>u_82d900:8<br/>def O1"])
F1_V2(("volatile_memory_writer / V2 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 entryPointOrigin;
F1_O1["volatile_memory_writer / O1 INT_ADD<br/>ram:0x82d800<br/>writes u_82d900:8<br/>inputs RCX, 0x10:8"]
F1_O2["volatile_memory_writer / O2 STORE<br/>ram:0x82d800<br/>inputs 0x1:8, u_82d900:8, 0xa1b2c3d4:4"]
class F1_O2 loadStoreOperation;
F1_V1 -->|address / must| F1_O2
F1_V2 -->|value / def-use / must| F1_O1
F1_O1 -->|value / def-use / must| F1_V1
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
