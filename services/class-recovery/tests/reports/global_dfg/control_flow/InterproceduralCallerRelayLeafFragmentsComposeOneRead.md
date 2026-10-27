# Global DFG Integration Report: InterproceduralCallerRelayLeafFragmentsComposeOneRead

The caller seeds a dword, the relay replaces byte zero, and the nested leaf replaces bytes one and two. The final byte still comes from the caller seed, so the complete value is `0x11aabb88`.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["fragmented_memory_reader<br/>ram:0x829000"])
CALL_F1(["fragmented_memory_relay<br/>ram:0x829800"])
CALL_F2(["fragmented_memory_writer<br/>ram:0x82a000"])
CALL_F0 -->|O5 at ram:0x829001 / listed candidate| CALL_F1
CALL_F1 -->|O5 at ram:0x829801 / listed candidate| CALL_F2
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-2e8b2394668d974c4401609de63e96ec1d50adee56be4ca53edca9cbcdd571be` (epoch 1) pinned to Global DFG target revision 5. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| fragmented_memory_reader | test.msvc_x64.fragmented_memory.v1 | yes | none |
| fragmented_memory_relay | none | no | none |
| fragmented_memory_writer | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| fragmented_memory_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| fragmented_memory_relay | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| fragmented_memory_writer | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| fragmented_memory_reader | ram:0x829000 | 2 | 9 | 14 | 1 | 2 | yes |
| fragmented_memory_relay | ram:0x829800 | 2 | 6 | 10 | 1 | 1 | yes |
| fragmented_memory_writer | ram:0x82a000 | 1 | 3 | 6 | 0 | 1 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| fragmented_memory_reader@ram:8556544/g:3/call:8556545:0 | fragmented_memory_relay | `RCX` | No direct callee LOAD supplied | fragmented_memory_reader SSA output V4 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| fragmented_memory_relay@ram:8558592/g:2/call:8558593:0 | fragmented_memory_writer | `RDX` | No direct callee LOAD supplied | fragmented_memory_relay SSA output V3 (`RDX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function fragmented_memory_reader

Entry: ram:0x829000; local graph revision: 3; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int read_after_nested_partial_updates(void) {
    Record local;
    Record *p = &local;
    *(unsigned int *)((unsigned char *)p + 4) = 0x11223344;
    relay_update(p);
    return *(unsigned int *)((unsigned char *)p + 4);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x829000 | 0 | INT_ADD | u_829120:8 | RSP, 0x100:8 |
| ram:0x829000 | 1 | INT_ADD | u_829100:8 | RSP, 0x104:8 |
| ram:0x829000 | 2 | STORE | — | 0x1:8, u_829100:8, 0x11223344:4 |
| ram:0x829000 | 3 | COPY | RCX | u_829120:8 |
| ram:0x829001 | 0 | CALL | — | 0x829800:8, RCX |
| ram:0x829002 | 0 | INT_ADD | u_829108:8 | RSP, 0x104:8 |
| ram:0x829002 | 1 | LOAD | u_829110:4 | 0x1:8, u_829108:8 |
| ram:0x829002 | 2 | COPY | register:0x0:4 | u_829110:4 |
| ram:0x829002 | 3 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x829000 … ram:0x829001\nops=5"]
F0_B2["B2\nram:0x829002 … ram:0x829002\nops=4"]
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
F0_V1["V1 call effect\nRSP"]
F0_V7["V7 SSA output\nregister:0x0:4"]
F0_V8["V8 local entry\nRSP"]
class F0_V8 entryPoint;
F0_V9["V9 constant\n0x100:8\n0x100"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x104:8\n0x104"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x1:8\n0x1"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x11223344:4\n0x11223344"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x829800:8\n0x829800"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x0:8\n0x0"]
class F0_V14 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 STORE\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 COPY\nB1"]
F0_O5["O5 CALL\nB1"]
F0_O6["O6 INT_ADD\nB2"]
F0_O7["O7 LOAD\nB2"]
class F0_O7 loadStoreOperation;
F0_O8["O8 COPY\nB2"]
F0_O9["O9 RETURN\nB2"]
F0_V8 -->|input 0| F0_O1
F0_V9 -->|input 1| F0_O1
F0_V8 -->|input 0| F0_O2
F0_V10 -->|input 1| F0_O2
F0_V11 -->|input 0| F0_O3
F0_O2 -->|writes u_829100:8 / input 1| F0_O3
F0_V12 -->|input 2| F0_O3
F0_O1 -->|writes u_829120:8 / input 0| F0_O4
F0_V13 -->|input 0| F0_O5
F0_O4 -->|writes RCX / input 1| F0_O5
F0_V1 -->|input 0| F0_O6
F0_V10 -->|input 1| F0_O6
F0_V11 -->|input 0| F0_O7
F0_O6 -->|writes u_829108:8 / input 1| F0_O7
F0_O7 -->|writes u_829110:4 / input 0| F0_O8
F0_O8 -->|writes register:0x0:4| F0_V7
F0_V14 -->|input 0| F0_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x829000 + 0 | INT_ADD | V8, V9 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x829000 + 1 | INT_ADD | V8, V10 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x829000 + 2 | STORE | V11, V3, V12 | — | true | exact under CFG |
| O4 | B1 | ram:0x829000 + 3 | COPY | V2 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x829001 + 0 | CALL | V13, V4 | — | true | exact under CFG |
| O6 | B2 | ram:0x829002 + 0 | INT_ADD | V1, V10 | V5 | true | exact under CFG |
| O7 | B2 | ram:0x829002 + 1 | LOAD | V11, V5 | V6 | true | exact under CFG |
| O8 | B2 | ram:0x829002 + 2 | COPY | V6 | V7 | true | exact under CFG |
| O9 | B2 | ram:0x829002 + 3 | RETURN | V14 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSP | O5 | — |  | yes |
| V2 | SSA output | u_829120:8 | O1 | — |  | yes |
| V3 | SSA output | u_829100:8 | O2 | — |  | yes |
| V4 | SSA output | RCX | O4 | — |  | yes |
| V5 | SSA output | u_829108:8 | O6 | — |  | yes |
| V6 | SSA output | u_829110:4 | O7 | — |  | yes |
| V7 | SSA output | register:0x0:4 | O8 | — |  | yes |
| V8 | local entry | RSP | — | — |  | yes |
| V9 | constant | 0x100:8 | — | 0x100 |  | yes |
| V10 | constant | 0x104:8 | — | 0x104 |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
| V12 | constant | 0x11223344:4 | — | 0x11223344 |  | yes |
| V13 | constant | 0x829800:8 | — | 0x829800 |  | yes |
| V14 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_ADD input[0] | V8 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V8 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 STORE input[1] | V3 | u_829100:8 |
| RSP (register offset 0x20, 8 bytes) | O4 COPY input[0] | V2 | u_829120:8 |
| RSP (register offset 0x20, 8 bytes) | O5 CALL input[1] | V4 | RCX (register offset 0x8, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| fragmented_memory_reader@ram:8556544/g:3/call:8556545:0 | 0 | O5 | V13 | 0x829800 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V3 | V12 | 4 | none observed | no |
| M2 | O7 | LOAD | V5 | V6 | 4 | M1 | yes |

## Function fragmented_memory_relay

Entry: ram:0x829800; local graph revision: 2; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void relay_update(Record *p) {
    *(unsigned char *)((unsigned char *)p + 4) = 0x88;
    write_middle_bytes((unsigned char *)p + 0x10);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x829800 | 0 | INT_ADD | u_829908:8 | RCX, 0x4:8 |
| ram:0x829800 | 1 | STORE | — | 0x1:8, u_829908:8, 0x88:1 |
| ram:0x829800 | 2 | INT_ADD | u_829900:8 | RCX, 0x10:8 |
| ram:0x829800 | 3 | COPY | RDX | u_829900:8 |
| ram:0x829801 | 0 | CALL | — | 0x82a000:8, RDX |
| ram:0x829802 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x829800 … ram:0x829801\nops=5"]
F1_B2["B2\nram:0x829802 … ram:0x829802\nops=1"]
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
F1_V4["V4 local entry\nRCX"]
class F1_V4 entryPoint;
F1_V5["V5 constant\n0x4:8\n0x4"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x1:8\n0x1"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x88:1\n0x88"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0x10:8\n0x10"]
class F1_V8 constantValue;
F1_V9["V9 constant\n0x82a000:8\n0x82a000"]
class F1_V9 constantValue;
F1_V10["V10 constant\n0x0:8\n0x0"]
class F1_V10 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 STORE\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 INT_ADD\nB1"]
F1_O4["O4 COPY\nB1"]
F1_O5["O5 CALL\nB1"]
F1_O6["O6 RETURN\nB2"]
F1_V4 -->|input 0| F1_O1
F1_V5 -->|input 1| F1_O1
F1_V6 -->|input 0| F1_O2
F1_O1 -->|writes u_829908:8 / input 1| F1_O2
F1_V7 -->|input 2| F1_O2
F1_V4 -->|input 0| F1_O3
F1_V8 -->|input 1| F1_O3
F1_O3 -->|writes u_829900:8 / input 0| F1_O4
F1_V9 -->|input 0| F1_O5
F1_O4 -->|writes RDX / input 1| F1_O5
F1_V10 -->|input 0| F1_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x829800 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x829800 + 1 | STORE | V6, V1, V7 | — | true | exact under CFG |
| O3 | B1 | ram:0x829800 + 2 | INT_ADD | V4, V8 | V2 | true | exact under CFG |
| O4 | B1 | ram:0x829800 + 3 | COPY | V2 | V3 | true | exact under CFG |
| O5 | B1 | ram:0x829801 + 0 | CALL | V9, V3 | — | true | exact under CFG |
| O6 | B2 | ram:0x829802 + 0 | RETURN | V10 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_829908:8 | O1 | — |  | yes |
| V2 | SSA output | u_829900:8 | O3 | — |  | yes |
| V3 | SSA output | RDX | O4 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x4:8 | — | 0x4 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x88:1 | — | 0x88 |  | yes |
| V8 | constant | 0x10:8 | — | 0x10 |  | yes |
| V9 | constant | 0x82a000:8 | — | 0x82a000 |  | yes |
| V10 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_829908:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 COPY input[0] | V2 | u_829900:8 |
| RCX (register offset 0x8, 8 bytes) | O5 CALL input[1] | V3 | RDX (register offset 0x10, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| fragmented_memory_relay@ram:8558592/g:2/call:8558593:0 | 0 | O5 | V9 | 0x82a000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V7 | 1 | none observed | no |

## Function fragmented_memory_writer

Entry: ram:0x82a000; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void write_middle_bytes(unsigned char *adjusted) {
    *(unsigned short *)(adjusted - 0x0b) = 0xaabb;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x82a000 | 0 | INT_SUB | u_82a100:8 | RDX, 0xb:8 |
| ram:0x82a000 | 1 | STORE | — | 0x1:8, u_82a100:8, 0xaabb:2 |
| ram:0x82a000 | 2 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x82a000 … ram:0x82a000\nops=3"]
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
F2_V2["V2 local entry\nRDX"]
class F2_V2 entryPoint;
F2_V3["V3 constant\n0xb:8\n0xb"]
class F2_V3 constantValue;
F2_V4["V4 constant\n0x1:8\n0x1"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0xaabb:2\n0xaabb"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x0:8\n0x0"]
class F2_V6 constantValue;
F2_O1["O1 INT_SUB\nB1"]
F2_O2["O2 STORE\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 RETURN\nB1"]
F2_V2 -->|input 0| F2_O1
F2_V3 -->|input 1| F2_O1
F2_V4 -->|input 0| F2_O2
F2_O1 -->|writes u_82a100:8 / input 1| F2_O2
F2_V5 -->|input 2| F2_O2
F2_V6 -->|input 0| F2_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x82a000 + 0 | INT_SUB | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x82a000 + 1 | STORE | V4, V1, V5 | — | true | exact under CFG |
| O3 | B1 | ram:0x82a000 + 2 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_82a100:8 | O1 | — |  | yes |
| V2 | local entry | RDX | — | — |  | yes |
| V3 | constant | 0xb:8 | — | 0xb |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | constant | 0xaabb:2 | — | 0xaabb |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RDX (register offset 0x10, 8 bytes) | O1 INT_SUB input[0] | V2 | RDX (register offset 0x10, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O2 STORE input[1] | V1 | u_82a100:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V5 | 2 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: fragmented_memory_relay / V4 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **9**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["fragmented_memory_reader / V2 SSA output<br/>u_829120:8<br/>def O1"])
F0_V4(["fragmented_memory_reader / V4 SSA output<br/>RCX<br/>def O4"])
F0_V8(["fragmented_memory_reader / V8 local entry<br/>RSP"])
class F0_V8 entryPoint;
F0_V9(["fragmented_memory_reader / V9 constant<br/>0x100:8<br/>0x100"])
class F0_V9 constantValue;
F0_O1["fragmented_memory_reader / O1 INT_ADD<br/>ram:0x829000<br/>writes u_829120:8<br/>inputs RSP, 0x100:8"]
F0_O4["fragmented_memory_reader / O4 COPY<br/>ram:0x829000<br/>writes RCX<br/>inputs u_829120:8"]
F1_V4(("fragmented_memory_relay / V4 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V4 entryPointOrigin;
F0_O4 -->|value / def-use / must| F0_V2
F1_V4 -.->|call input / may| F0_V4
F0_O1 -->|value / def-use / must| F0_V8
F0_O1 -->|value / def-use / must| F0_V9
F0_V2 -->|value / def-use / must| F0_O1
F0_V4 -->|value / def-use / must| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V4_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V4_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **15**; nodes: **13**; edges: **13**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["fragmented_memory_relay / V1 SSA output<br/>u_829908:8<br/>def O1"])
F1_V2(["fragmented_memory_relay / V2 SSA output<br/>u_829900:8<br/>def O3"])
F1_V3(["fragmented_memory_relay / V3 SSA output<br/>RDX<br/>def O4"])
F1_V4(("fragmented_memory_relay / V4 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V4 entryPointOrigin;
F1_O1["fragmented_memory_relay / O1 INT_ADD<br/>ram:0x829800<br/>writes u_829908:8<br/>inputs RCX, 0x4:8"]
F1_O2["fragmented_memory_relay / O2 STORE<br/>ram:0x829800<br/>inputs 0x1:8, u_829908:8, 0x88:1"]
class F1_O2 loadStoreOperation;
F1_O3["fragmented_memory_relay / O3 INT_ADD<br/>ram:0x829800<br/>writes u_829900:8<br/>inputs RCX, 0x10:8"]
F1_O4["fragmented_memory_relay / O4 COPY<br/>ram:0x829800<br/>writes RDX<br/>inputs u_829900:8"]
F1_O5["fragmented_memory_relay / O5 CALL<br/>ram:0x829801<br/>inputs 0x82a000:8, RDX"]
F2_V1(["fragmented_memory_writer / V1 SSA output<br/>u_82a100:8<br/>def O1"])
F2_V2(["fragmented_memory_writer / V2 local entry<br/>RDX"])
class F2_V2 entryPoint;
F2_O1["fragmented_memory_writer / O1 INT_SUB<br/>ram:0x82a000<br/>writes u_82a100:8<br/>inputs RDX, 0xb:8"]
F2_O2["fragmented_memory_writer / O2 STORE<br/>ram:0x82a000<br/>inputs 0x1:8, u_82a100:8, 0xaabb:2"]
class F2_O2 loadStoreOperation;
F1_V1 -->|address / must| F1_O2
F1_V2 -->|value / def-use / must| F1_O4
F1_V3 -->|value / def-use / must| F1_O5
F1_V3 -.->|call input / may / call chain fragmented_memory_relay@ram:8558592/g:2/call:8558593:0| F2_V2
F1_V4 -->|value / def-use / must| F1_O1
F1_V4 -->|value / def-use / must| F1_O3
F1_O1 -->|value / def-use / must| F1_V1
F1_O3 -->|value / def-use / must| F1_V2
F1_O4 -->|value / def-use / must| F1_V3
F1_O5 -.->|call input / may / call chain fragmented_memory_relay@ram:8558592/g:2/call:8558593:0| F2_V2
F2_V1 -->|address / must / call chain fragmented_memory_relay@ram:8558592/g:2/call:8558593:0| F2_O2
F2_V2 -->|value / def-use / must / call chain fragmented_memory_relay@ram:8558592/g:2/call:8558593:0| F2_O1
F2_O1 -->|value / def-use / must / call chain fragmented_memory_relay@ram:8558592/g:2/call:8558593:0| F2_V1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
