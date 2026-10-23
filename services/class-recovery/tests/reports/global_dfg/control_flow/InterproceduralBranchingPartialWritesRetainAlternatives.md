# Global DFG Integration Report: InterproceduralBranchingPartialWritesRetainAlternatives

The caller stores `0x11223344`, then invokes a callee that writes `0x88` to byte 0 or `0x99` to byte 2. The post-call dword has two guarded values; every untouched byte comes from the caller's prior STORE.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["branching_partial_memory_reader<br/>ram:0x82b000"])
CALL_F1(["branching_partial_memory_writer<br/>ram:0x82b800"])
CALL_F0 -->|O5 at ram:0x82b001 / listed candidate| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v21-b292d5d8c9bad9e7ff1adfce124065e989417938c0c96ba07dad3e066228f50f` (epoch 1) pinned to Global DFG target revision 3. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| branching_partial_memory_reader | none | no | none |
| branching_partial_memory_writer | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| branching_partial_memory_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| branching_partial_memory_writer | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| branching_partial_memory_reader | ram:0x82b000 | 2 | 9 | 15 | 1 | 2 | yes |
| branching_partial_memory_writer | ram:0x82b800 | 4 | 9 | 13 | 0 | 2 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| branching_partial_memory_reader@ram:8564736/g:2/call:8564737:0 | branching_partial_memory_writer | `RDX` | No direct callee LOAD supplied | local entry (`register:0x10:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| branching_partial_memory_reader@ram:8564736/g:2/call:8564737:0 | branching_partial_memory_writer | `RCX` | No direct callee LOAD supplied | branching_partial_memory_reader SSA output V4 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function branching_partial_memory_reader

Entry: ram:0x82b000; local graph revision: 2; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int read_after_branching_write(void) {
    Record local;
    Record *p = &local;
    *(unsigned int *)((unsigned char *)p + 4) = 0x11223344;
    branching_partial_write(p, selector);
    return *(unsigned int *)((unsigned char *)p + 4);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x82b000 | 0 | INT_ADD | u_82b120:8 | RSP, 0x100:8 |
| ram:0x82b000 | 1 | INT_ADD | u_82b100:8 | RSP, 0x104:8 |
| ram:0x82b000 | 2 | STORE | — | 0x1:8, u_82b100:8, 0x11223344:4 |
| ram:0x82b000 | 3 | COPY | RCX | u_82b120:8 |
| ram:0x82b001 | 0 | CALL | — | 0x82b800:8, RCX, RDX |
| ram:0x82b002 | 0 | INT_ADD | u_82b108:8 | RSP, 0x104:8 |
| ram:0x82b002 | 1 | LOAD | u_82b110:4 | 0x1:8, u_82b108:8 |
| ram:0x82b002 | 2 | COPY | register:0x0:4 | u_82b110:4 |
| ram:0x82b002 | 3 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x82b000 … ram:0x82b001\nops=5"]
F0_B2["B2\nram:0x82b002 … ram:0x82b002\nops=4"]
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
F0_V13["V13 constant\n0x82b800:8\n0x82b800"]
class F0_V13 constantValue;
F0_V14["V14 local entry\nRDX"]
class F0_V14 entryPoint;
F0_V15["V15 constant\n0x0:8\n0x0"]
class F0_V15 constantValue;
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
F0_O2 -->|writes u_82b100:8 / input 1| F0_O3
F0_V12 -->|input 2| F0_O3
F0_O1 -->|writes u_82b120:8 / input 0| F0_O4
F0_V13 -->|input 0| F0_O5
F0_O4 -->|writes RCX / input 1| F0_O5
F0_V14 -->|input 2| F0_O5
F0_V1 -->|input 0| F0_O6
F0_V10 -->|input 1| F0_O6
F0_V11 -->|input 0| F0_O7
F0_O6 -->|writes u_82b108:8 / input 1| F0_O7
F0_O7 -->|writes u_82b110:4 / input 0| F0_O8
F0_O8 -->|writes register:0x0:4| F0_V7
F0_V15 -->|input 0| F0_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x82b000 + 0 | INT_ADD | V8, V9 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x82b000 + 1 | INT_ADD | V8, V10 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x82b000 + 2 | STORE | V11, V3, V12 | — | true | exact under CFG |
| O4 | B1 | ram:0x82b000 + 3 | COPY | V2 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x82b001 + 0 | CALL | V13, V4, V14 | — | true | exact under CFG |
| O6 | B2 | ram:0x82b002 + 0 | INT_ADD | V1, V10 | V5 | true | exact under CFG |
| O7 | B2 | ram:0x82b002 + 1 | LOAD | V11, V5 | V6 | true | exact under CFG |
| O8 | B2 | ram:0x82b002 + 2 | COPY | V6 | V7 | true | exact under CFG |
| O9 | B2 | ram:0x82b002 + 3 | RETURN | V15 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSP | O5 | — |  | yes |
| V2 | SSA output | u_82b120:8 | O1 | — |  | yes |
| V3 | SSA output | u_82b100:8 | O2 | — |  | yes |
| V4 | SSA output | RCX | O4 | — |  | yes |
| V5 | SSA output | u_82b108:8 | O6 | — |  | yes |
| V6 | SSA output | u_82b110:4 | O7 | — |  | yes |
| V7 | SSA output | register:0x0:4 | O8 | — |  | yes |
| V8 | local entry | RSP | — | — |  | yes |
| V9 | constant | 0x100:8 | — | 0x100 |  | yes |
| V10 | constant | 0x104:8 | — | 0x104 |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
| V12 | constant | 0x11223344:4 | — | 0x11223344 |  | yes |
| V13 | constant | 0x82b800:8 | — | 0x82b800 |  | yes |
| V14 | local entry | RDX | — | — |  | yes |
| V15 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_ADD input[0] | V8 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V8 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 STORE input[1] | V3 | u_82b100:8 |
| RSP (register offset 0x20, 8 bytes) | O4 COPY input[0] | V2 | u_82b120:8 |
| RSP (register offset 0x20, 8 bytes) | O5 CALL input[1] | V4 | RCX (register offset 0x8, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O5 CALL input[2] | V14 | RDX (register offset 0x10, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| branching_partial_memory_reader@ram:8564736/g:2/call:8564737:0 | 0 | O5 | V13 | 0x82b800 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V3 | V12 | 4 | none observed | no |
| M2 | O7 | LOAD | V5 | V6 | 4 | M1 | yes |

## Function branching_partial_memory_writer

Entry: ram:0x82b800; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void branching_partial_write(Record *p, unsigned long long selector) {
    if (selector != 0) {
        *((unsigned char *)p + 6) = 0x99;
    } else {
        *((unsigned char *)p + 4) = 0x88;
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x82b800 | 0 | INT_NOTEQUAL | u_82b900:1 | RDX, 0x0:8 |
| ram:0x82b800 | 1 | CBRANCH | — | 0x82b803:8, u_82b900:1 |
| ram:0x82b801 | 0 | INT_ADD | u_82b908:8 | RCX, 0x4:8 |
| ram:0x82b801 | 1 | STORE | — | 0x1:8, u_82b908:8, 0x88:1 |
| ram:0x82b801 | 2 | BRANCH | — | 0x82b805:8 |
| ram:0x82b803 | 0 | INT_ADD | u_82b910:8 | RCX, 0x6:8 |
| ram:0x82b803 | 1 | STORE | — | 0x1:8, u_82b910:8, 0x99:1 |
| ram:0x82b803 | 2 | BRANCH | — | 0x82b805:8 |
| ram:0x82b805 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x82b800 … ram:0x82b800\nops=2"]
F1_B2["B2\nram:0x82b801 … ram:0x82b801\nops=3"]
F1_B3["B3\nram:0x82b803 … ram:0x82b803\nops=3"]
F1_B4["B4\nram:0x82b805 … ram:0x82b805\nops=1"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 taken / in-slot 0| F1_B3
F1_B1 -->|e3 fallthrough / in-slot 0| F1_B2
F1_B2 -->|e4 unconditional / in-slot 0| F1_B4
F1_B3 -->|e5 unconditional / in-slot 1| F1_B4
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | RDX != 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | RDX == 0x0:8 | no |
| e4 | B2 | 0 | B4 | 0 | unconditional | true | no |
| e5 | B3 | 0 | B4 | 1 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V4["V4 local entry\nRDX"]
class F1_V4 entryPoint;
F1_V5["V5 constant\n0x0:8\n0x0"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x82b803:8\n0x82b803"]
class F1_V6 constantValue;
F1_V7["V7 local entry\nRCX"]
class F1_V7 entryPoint;
F1_V8["V8 constant\n0x4:8\n0x4"]
class F1_V8 constantValue;
F1_V9["V9 constant\n0x1:8\n0x1"]
class F1_V9 constantValue;
F1_V10["V10 constant\n0x88:1\n0x88"]
class F1_V10 constantValue;
F1_V11["V11 constant\n0x82b805:8\n0x82b805"]
class F1_V11 constantValue;
F1_V12["V12 constant\n0x6:8\n0x6"]
class F1_V12 constantValue;
F1_V13["V13 constant\n0x99:1\n0x99"]
class F1_V13 constantValue;
F1_O1["O1 INT_NOTEQUAL\nB1"]
F1_O2["O2 CBRANCH\nB1"]
F1_O3["O3 INT_ADD\nB2"]
F1_O4["O4 STORE\nB2"]
class F1_O4 loadStoreOperation;
F1_O5["O5 BRANCH\nB2"]
F1_O6["O6 INT_ADD\nB3"]
F1_O7["O7 STORE\nB3"]
class F1_O7 loadStoreOperation;
F1_O8["O8 BRANCH\nB3"]
F1_O9["O9 RETURN\nB4"]
F1_V4 -->|input 0| F1_O1
F1_V5 -->|input 1| F1_O1
F1_V6 -->|input 0| F1_O2
F1_O1 -->|writes u_82b900:1 / input 1| F1_O2
F1_V7 -->|input 0| F1_O3
F1_V8 -->|input 1| F1_O3
F1_V9 -->|input 0| F1_O4
F1_O3 -->|writes u_82b908:8 / input 1| F1_O4
F1_V10 -->|input 2| F1_O4
F1_V11 -->|input 0| F1_O5
F1_V7 -->|input 0| F1_O6
F1_V12 -->|input 1| F1_O6
F1_V9 -->|input 0| F1_O7
F1_O6 -->|writes u_82b910:8 / input 1| F1_O7
F1_V13 -->|input 2| F1_O7
F1_V11 -->|input 0| F1_O8
F1_V5 -->|input 0| F1_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x82b800 + 0 | INT_NOTEQUAL | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x82b800 + 1 | CBRANCH | V6, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x82b801 + 0 | INT_ADD | V7, V8 | V2 | (true && RDX == 0x0:8) | exact under CFG |
| O4 | B2 | ram:0x82b801 + 1 | STORE | V9, V2, V10 | — | (true && RDX == 0x0:8) | exact under CFG |
| O5 | B2 | ram:0x82b801 + 2 | BRANCH | V11 | — | (true && RDX == 0x0:8) | exact under CFG |
| O6 | B3 | ram:0x82b803 + 0 | INT_ADD | V7, V12 | V3 | (true && RDX != 0x0:8) | exact under CFG |
| O7 | B3 | ram:0x82b803 + 1 | STORE | V9, V3, V13 | — | (true && RDX != 0x0:8) | exact under CFG |
| O8 | B3 | ram:0x82b803 + 2 | BRANCH | V11 | — | (true && RDX != 0x0:8) | exact under CFG |
| O9 | B4 | ram:0x82b805 + 0 | RETURN | V5 | — | ((true && RDX != 0x0:8) \|\| (true && RDX == 0x0:8)) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_82b900:1 | O1 | — |  | yes |
| V2 | SSA output | u_82b908:8 | O3 | — |  | yes |
| V3 | SSA output | u_82b910:8 | O6 | — |  | yes |
| V4 | local entry | RDX | — | — |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
| V6 | constant | 0x82b803:8 | — | 0x82b803 |  | yes |
| V7 | local entry | RCX | — | — |  | yes |
| V8 | constant | 0x4:8 | — | 0x4 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x88:1 | — | 0x88 |  | yes |
| V11 | constant | 0x82b805:8 | — | 0x82b805 |  | yes |
| V12 | constant | 0x6:8 | — | 0x6 |  | yes |
| V13 | constant | 0x99:1 | — | 0x99 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RDX (register offset 0x10, 8 bytes) | O1 INT_NOTEQUAL input[0] | V4 | RDX (register offset 0x10, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O2 CBRANCH input[1] | V1 | u_82b900:1 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 STORE input[1] | V2 | u_82b908:8 |
| RCX (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O7 STORE input[1] | V3 | u_82b910:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O4 | STORE | V2 | V10 | 1 | none observed | no |
| M2 | O7 | STORE | V3 | V13 | 1 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: branching_partial_memory_reader / V6 SSA output / u_82b110:4

#### Backward traversal

Completeness: **partial**; reason: `preserved_input_lookup_incomplete`; traversed states: **23**; nodes: **20**; edges: **22**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["branching_partial_memory_reader / V1 call effect<br/>RSP<br/>def O5"])
F0_V2(["branching_partial_memory_reader / V2 SSA output<br/>u_82b120:8<br/>def O1"])
F0_V3(["branching_partial_memory_reader / V3 SSA output<br/>u_82b100:8<br/>def O2"])
F0_V4(["branching_partial_memory_reader / V4 SSA output<br/>RCX<br/>def O4"])
F0_V5(["branching_partial_memory_reader / V5 SSA output<br/>u_82b108:8<br/>def O6"])
F0_V6(("branching_partial_memory_reader / V6 SSA output<br/>u_82b110:4<br/>def O7<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
F0_V8(["branching_partial_memory_reader / V8 local entry<br/>RSP"])
class F0_V8 entryPoint;
F0_V9(["branching_partial_memory_reader / V9 constant<br/>0x100:8<br/>0x100"])
class F0_V9 constantValue;
F0_V10(["branching_partial_memory_reader / V10 constant<br/>0x104:8<br/>0x104"])
class F0_V10 constantValue;
F0_V11(["branching_partial_memory_reader / V11 constant<br/>0x1:8<br/>0x1"])
class F0_V11 constantValue;
F0_V12(["branching_partial_memory_reader / V12 constant<br/>0x11223344:4<br/>0x11223344"])
class F0_V12 constantValue;
F0_V13(["branching_partial_memory_reader / V13 constant<br/>0x82b800:8<br/>0x82b800"])
class F0_V13 constantValue;
F0_V14(["branching_partial_memory_reader / V14 local entry<br/>RDX"])
class F0_V14 entryPoint;
F0_O1["branching_partial_memory_reader / O1 INT_ADD<br/>ram:0x82b000<br/>writes u_82b120:8<br/>inputs RSP, 0x100:8"]
F0_O2["branching_partial_memory_reader / O2 INT_ADD<br/>ram:0x82b000<br/>writes u_82b100:8<br/>inputs RSP, 0x104:8"]
F0_O3["branching_partial_memory_reader / O3 STORE<br/>ram:0x82b000<br/>inputs 0x1:8, u_82b100:8, 0x11223344:4"]
class F0_O3 loadStoreOperation;
F0_O4["branching_partial_memory_reader / O4 COPY<br/>ram:0x82b000<br/>writes RCX<br/>inputs u_82b120:8"]
F0_O5["branching_partial_memory_reader / O5 CALL<br/>ram:0x82b001<br/>inputs 0x82b800:8, RCX, RDX"]
F0_O6["branching_partial_memory_reader / O6 INT_ADD<br/>ram:0x82b002<br/>writes u_82b108:8<br/>inputs RSP, 0x104:8"]
F0_O7["branching_partial_memory_reader / O7 LOAD<br/>ram:0x82b002<br/>writes u_82b110:4<br/>inputs 0x1:8, u_82b108:8"]
class F0_O7 loadStoreOperation;
F0_O6 -->|value / def-use / must| F0_V1
F0_O4 -->|value / def-use / must| F0_V2
F0_O3 -->|address / must| F0_V3
F0_O5 -->|value / def-use / must| F0_V4
F0_O7 -->|address / must| F0_V5
F0_O1 -->|value / def-use / must| F0_V8
F0_O2 -->|value / def-use / must| F0_V8
F0_O1 -->|value / def-use / must| F0_V9
F0_O2 -->|value / def-use / must| F0_V10
F0_O6 -->|value / def-use / must| F0_V10
F0_O3 -->|value / def-use / must| F0_V11
F0_O7 -->|value / def-use / must| F0_V11
F0_O3 -->|value / def-use / must| F0_V12
F0_O5 -->|value / def-use / must| F0_V13
F0_O5 -->|value / def-use / must| F0_V14
F0_V2 -->|value / def-use / must| F0_O1
F0_V3 -->|value / def-use / must| F0_O2
F0_O7 -.->|memory contents / may| F0_O3
F0_V4 -->|value / def-use / must| F0_O4
F0_O7 -.->|memory contents / may| F0_O5
F0_V5 -->|value / def-use / must| F0_O6
F0_V6 -->|value / def-use / must| F0_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V6_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: preserved_input_lookup_incomplete<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V6_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V6(("branching_partial_memory_reader / V6 SSA output<br/>u_82b110:4<br/>def O7<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
F0_V7(["branching_partial_memory_reader / V7 SSA output<br/>register:0x0:4<br/>def O8"])
F0_O8["branching_partial_memory_reader / O8 COPY<br/>ram:0x82b002<br/>writes register:0x0:4<br/>inputs u_82b110:4"]
F0_V6 -->|value / def-use / must| F0_O8
F0_O8 -->|value / def-use / must| F0_V7
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: branching_partial_memory_writer / V1 SSA output / u_82b900:1

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **6**; nodes: **5**; edges: **4**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V14(["branching_partial_memory_reader / V14 local entry<br/>RDX"])
class F0_V14 entryPoint;
F1_V1(("branching_partial_memory_writer / V1 SSA output<br/>u_82b900:1<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F1_V4(["branching_partial_memory_writer / V4 local entry<br/>RDX"])
class F1_V4 entryPoint;
F1_V5(["branching_partial_memory_writer / V5 constant<br/>0x0:8<br/>0x0"])
class F1_V5 constantValue;
F1_O1["branching_partial_memory_writer / O1 INT_NOTEQUAL<br/>ram:0x82b800<br/>writes u_82b900:1<br/>inputs RDX, 0x0:8"]
F1_V4 -.->|call input / may| F0_V14
F1_O1 -->|value / def-use / must| F1_V4
F1_O1 -->|value / def-use / must| F1_V5
F1_V1 -->|value / def-use / must| F1_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **2**; nodes: **2**; edges: **1**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(("branching_partial_memory_writer / V1 SSA output<br/>u_82b900:1<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F1_O2["branching_partial_memory_writer / O2 CBRANCH<br/>ram:0x82b800<br/>inputs 0x82b803:8, u_82b900:1"]
F1_V1 -->|control / must| F1_O2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: branching_partial_memory_reader / V6 / u_82b110:4 / selected bits [0,32)

#### Backward value-flow traversal

Completeness: **partial**; reason: `preserved_input_lookup_incomplete`; visited states: **6**; transitions: **5**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N1(["branching_partial_memory_reader / V12 constant<br/>0x11223344:4<br/>0x11223344<br/>selected bits [0,16&#41;"])
VF0_B_N3(["branching_partial_memory_reader / V12 constant<br/>0x11223344:4<br/>0x11223344<br/>selected bits [24,32&#41;"])
VF0_B_N5(["branching_partial_memory_reader / V12 constant<br/>0x11223344:4<br/>0x11223344<br/>selected bits [8,32&#41;"])
VF0_B_N0(["branching_partial_memory_reader / V6 SSA output<br/>u_82b110:4<br/>def O7<br/>selected bits [0,16&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_B_N6(["branching_partial_memory_reader / V6 SSA output<br/>u_82b110:4<br/>def O7<br/>selected bits [0,8&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_B_N8(["branching_partial_memory_reader / V6 SSA output<br/>u_82b110:4<br/>def O7<br/>selected bits [16,24&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_B_N2(["branching_partial_memory_reader / V6 SSA output<br/>u_82b110:4<br/>def O7<br/>selected bits [24,32&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_B_N4(["branching_partial_memory_reader / V6 SSA output<br/>u_82b110:4<br/>def O7<br/>selected bits [8,32&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_B_N7(["branching_partial_memory_writer / V10 constant<br/>0x88:1<br/>0x88<br/>selected bits [0,8&#41;"])
VF0_B_N9(["branching_partial_memory_writer / V13 constant<br/>0x99:1<br/>0x99<br/>selected bits [0,8&#41;"])
VF0_B_STOP0(["Traversal frontier<br/>reason: preserved_input_lookup_incomplete<br/>scope: traversal result; exact stop node unavailable<br/>selected bits: [0,32&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_B_N0 -.->|extract/compose / source bits &#91;0,16&#41; to destination bits &#91;0,16&#41; / LOAD / role payload / Memory fragment projected through explicit byte order / may / guard &#40;target&#40;branching_partial_memory_writer@ram:8566784&#41; &amp;&amp; register:16:8 != 0x0:8&#41; / calls branching_partial_memory_reader@ram:8564736/g:2/call:8564737:0 / witnessed by branching_partial_memory_reader / O7 LOAD<br/>ram:0x82b002<br/>writes u_82b110:4<br/>inputs 0x1:8, u_82b108:8, branching_partial_memory_reader / O3 STORE<br/>ram:0x82b000<br/>inputs 0x1:8, u_82b100:8, 0x11223344:4, branching_partial_memory_reader / O5 CALL<br/>ram:0x82b001<br/>inputs 0x82b800:8, RCX, RDX| VF0_B_N1
VF0_B_N2 -.->|extract/compose / source bits &#91;24,32&#41; to destination bits &#91;24,32&#41; / LOAD / role payload / Memory fragment projected through explicit byte order / may / guard &#40;target&#40;branching_partial_memory_writer@ram:8566784&#41; &amp;&amp; register:16:8 != 0x0:8&#41; / calls branching_partial_memory_reader@ram:8564736/g:2/call:8564737:0 / witnessed by branching_partial_memory_reader / O7 LOAD<br/>ram:0x82b002<br/>writes u_82b110:4<br/>inputs 0x1:8, u_82b108:8, branching_partial_memory_reader / O3 STORE<br/>ram:0x82b000<br/>inputs 0x1:8, u_82b100:8, 0x11223344:4, branching_partial_memory_reader / O5 CALL<br/>ram:0x82b001<br/>inputs 0x82b800:8, RCX, RDX| VF0_B_N3
VF0_B_N4 -.->|extract/compose / source bits &#91;8,32&#41; to destination bits &#91;8,32&#41; / LOAD / role payload / Memory fragment projected through explicit byte order / may / guard &#40;target&#40;branching_partial_memory_writer@ram:8566784&#41; &amp;&amp; register:16:8 == 0x0:8&#41; / calls branching_partial_memory_reader@ram:8564736/g:2/call:8564737:0 / witnessed by branching_partial_memory_reader / O7 LOAD<br/>ram:0x82b002<br/>writes u_82b110:4<br/>inputs 0x1:8, u_82b108:8, branching_partial_memory_reader / O3 STORE<br/>ram:0x82b000<br/>inputs 0x1:8, u_82b100:8, 0x11223344:4, branching_partial_memory_reader / O5 CALL<br/>ram:0x82b001<br/>inputs 0x82b800:8, RCX, RDX| VF0_B_N5
VF0_B_N6 -.->|extract/compose / source bits &#91;0,8&#41; to destination bits &#91;0,8&#41; / LOAD / role payload / Memory fragment projected through explicit byte order / may / guard &#40;target&#40;branching_partial_memory_writer@ram:8566784&#41; &amp;&amp; register:16:8 == 0x0:8&#41; / calls branching_partial_memory_reader@ram:8564736/g:2/call:8564737:0 / witnessed by branching_partial_memory_reader / O7 LOAD<br/>ram:0x82b002<br/>writes u_82b110:4<br/>inputs 0x1:8, u_82b108:8, branching_partial_memory_writer / O4 STORE<br/>ram:0x82b801<br/>inputs 0x1:8, u_82b908:8, 0x88:1, branching_partial_memory_reader / O5 CALL<br/>ram:0x82b001<br/>inputs 0x82b800:8, RCX, RDX| VF0_B_N7
VF0_B_N8 -.->|extract/compose / source bits &#91;0,8&#41; to destination bits &#91;16,24&#41; / LOAD / role payload / Memory fragment projected through explicit byte order / may / guard &#40;target&#40;branching_partial_memory_writer@ram:8566784&#41; &amp;&amp; register:16:8 != 0x0:8&#41; / calls branching_partial_memory_reader@ram:8564736/g:2/call:8564737:0 / witnessed by branching_partial_memory_reader / O7 LOAD<br/>ram:0x82b002<br/>writes u_82b110:4<br/>inputs 0x1:8, u_82b108:8, branching_partial_memory_writer / O7 STORE<br/>ram:0x82b803<br/>inputs 0x1:8, u_82b910:8, 0x99:1, branching_partial_memory_reader / O5 CALL<br/>ram:0x82b001<br/>inputs 0x82b800:8, RCX, RDX| VF0_B_N9
class VF0_B_N0 valueFlowOrigin;
class VF0_B_N1 constantValue;
class VF0_B_N2 valueFlowOrigin;
class VF0_B_N3 constantValue;
class VF0_B_N4 valueFlowOrigin;
class VF0_B_N5 constantValue;
class VF0_B_N6 valueFlowOrigin;
class VF0_B_N7 constantValue;
class VF0_B_N8 valueFlowOrigin;
class VF0_B_N9 constantValue;
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **2**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N1(["branching_partial_memory_reader / V6 SSA output<br/>u_82b110:4<br/>def O7<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_F_N0(["branching_partial_memory_reader / V7 SSA output<br/>register:0x0:4<br/>def O8<br/>selected bits [0,32&#41;"])
VF0_F_N1 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / COPY / role payload / COPY / witnessed by branching_partial_memory_reader / O8 COPY<br/>ram:0x82b002<br/>writes register:0x0:4<br/>inputs u_82b110:4| VF0_F_N0
class VF0_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 2: branching_partial_memory_reader / V12 / 0x11223344:4 / selected bits [0,32)

#### Backward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **1**; transitions: **0**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N0(["branching_partial_memory_reader / V12 constant<br/>0x11223344:4<br/>0x11223344<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
class VF1_B_N0 constantValueOrigin;
classDef constantValueOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **7**; transitions: **7**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N9(["branching_partial_memory_reader / O3 STORE<br/>ram:0x82b000<br/>inputs 0x1:8, u_82b100:8, 0x11223344:4<br/>selected bits [0,32&#41;"])
VF1_F_N6(["branching_partial_memory_reader / V12 constant<br/>0x11223344:4<br/>0x11223344<br/>selected bits [0,16&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF1_F_N10(["branching_partial_memory_reader / V12 constant<br/>0x11223344:4<br/>0x11223344<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_F_N7(["branching_partial_memory_reader / V12 constant<br/>0x11223344:4<br/>0x11223344<br/>selected bits [24,32&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF1_F_N8(["branching_partial_memory_reader / V12 constant<br/>0x11223344:4<br/>0x11223344<br/>selected bits [8,32&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF1_F_N1(["branching_partial_memory_reader / V6 SSA output<br/>u_82b110:4<br/>def O7<br/>selected bits [0,16&#41;"])
VF1_F_N3(["branching_partial_memory_reader / V6 SSA output<br/>u_82b110:4<br/>def O7<br/>selected bits [24,32&#41;"])
VF1_F_N5(["branching_partial_memory_reader / V6 SSA output<br/>u_82b110:4<br/>def O7<br/>selected bits [8,32&#41;"])
VF1_F_N0(["branching_partial_memory_reader / V7 SSA output<br/>register:0x0:4<br/>def O8<br/>selected bits [0,16&#41;"])
VF1_F_N2(["branching_partial_memory_reader / V7 SSA output<br/>register:0x0:4<br/>def O8<br/>selected bits [24,32&#41;"])
VF1_F_N4(["branching_partial_memory_reader / V7 SSA output<br/>register:0x0:4<br/>def O8<br/>selected bits [8,32&#41;"])
VF1_F_N1 -.->|exact identity / source bits &#91;0,16&#41; to destination bits &#91;0,16&#41; / COPY / role payload / COPY / may / guard &#40;target&#40;branching_partial_memory_writer@ram:8566784&#41; &amp;&amp; register:16:8 != 0x0:8&#41; / calls branching_partial_memory_reader@ram:8564736/g:2/call:8564737:0 / witnessed by branching_partial_memory_reader / O8 COPY<br/>ram:0x82b002<br/>writes register:0x0:4<br/>inputs u_82b110:4| VF1_F_N0
VF1_F_N3 -.->|exact identity / source bits &#91;24,32&#41; to destination bits &#91;24,32&#41; / COPY / role payload / COPY / may / guard &#40;target&#40;branching_partial_memory_writer@ram:8566784&#41; &amp;&amp; register:16:8 != 0x0:8&#41; / calls branching_partial_memory_reader@ram:8564736/g:2/call:8564737:0 / witnessed by branching_partial_memory_reader / O8 COPY<br/>ram:0x82b002<br/>writes register:0x0:4<br/>inputs u_82b110:4| VF1_F_N2
VF1_F_N5 -.->|exact identity / source bits &#91;8,32&#41; to destination bits &#91;8,32&#41; / COPY / role payload / COPY / may / guard &#40;target&#40;branching_partial_memory_writer@ram:8566784&#41; &amp;&amp; register:16:8 == 0x0:8&#41; / calls branching_partial_memory_reader@ram:8564736/g:2/call:8564737:0 / witnessed by branching_partial_memory_reader / O8 COPY<br/>ram:0x82b002<br/>writes register:0x0:4<br/>inputs u_82b110:4| VF1_F_N4
VF1_F_N6 -.->|extract/compose / source bits &#91;0,16&#41; to destination bits &#91;0,16&#41; / LOAD / role payload / Memory fragment projected through explicit byte order / may / guard &#40;target&#40;branching_partial_memory_writer@ram:8566784&#41; &amp;&amp; register:16:8 != 0x0:8&#41; / calls branching_partial_memory_reader@ram:8564736/g:2/call:8564737:0 / witnessed by branching_partial_memory_reader / O7 LOAD<br/>ram:0x82b002<br/>writes u_82b110:4<br/>inputs 0x1:8, u_82b108:8, branching_partial_memory_reader / O3 STORE<br/>ram:0x82b000<br/>inputs 0x1:8, u_82b100:8, 0x11223344:4, branching_partial_memory_reader / O5 CALL<br/>ram:0x82b001<br/>inputs 0x82b800:8, RCX, RDX| VF1_F_N1
VF1_F_N7 -.->|extract/compose / source bits &#91;24,32&#41; to destination bits &#91;24,32&#41; / LOAD / role payload / Memory fragment projected through explicit byte order / may / guard &#40;target&#40;branching_partial_memory_writer@ram:8566784&#41; &amp;&amp; register:16:8 != 0x0:8&#41; / calls branching_partial_memory_reader@ram:8564736/g:2/call:8564737:0 / witnessed by branching_partial_memory_reader / O7 LOAD<br/>ram:0x82b002<br/>writes u_82b110:4<br/>inputs 0x1:8, u_82b108:8, branching_partial_memory_reader / O3 STORE<br/>ram:0x82b000<br/>inputs 0x1:8, u_82b100:8, 0x11223344:4, branching_partial_memory_reader / O5 CALL<br/>ram:0x82b001<br/>inputs 0x82b800:8, RCX, RDX| VF1_F_N3
VF1_F_N8 -.->|extract/compose / source bits &#91;8,32&#41; to destination bits &#91;8,32&#41; / LOAD / role payload / Memory fragment projected through explicit byte order / may / guard &#40;target&#40;branching_partial_memory_writer@ram:8566784&#41; &amp;&amp; register:16:8 == 0x0:8&#41; / calls branching_partial_memory_reader@ram:8564736/g:2/call:8564737:0 / witnessed by branching_partial_memory_reader / O7 LOAD<br/>ram:0x82b002<br/>writes u_82b110:4<br/>inputs 0x1:8, u_82b108:8, branching_partial_memory_reader / O3 STORE<br/>ram:0x82b000<br/>inputs 0x1:8, u_82b100:8, 0x11223344:4, branching_partial_memory_reader / O5 CALL<br/>ram:0x82b001<br/>inputs 0x82b800:8, RCX, RDX| VF1_F_N5
VF1_F_N10 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by branching_partial_memory_reader / O3 STORE<br/>ram:0x82b000<br/>inputs 0x1:8, u_82b100:8, 0x11223344:4| VF1_F_N9
class VF1_F_N10 constantValueOrigin;
class VF1_F_N6 constantValueOrigin;
class VF1_F_N7 constantValueOrigin;
class VF1_F_N8 constantValueOrigin;
class VF1_F_N9 loadStoreOperation;
classDef constantValueOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 3: branching_partial_memory_writer / V10 / 0x88:1 / selected bits [0,8)

#### Backward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **1**; transitions: **0**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_B_N0(["branching_partial_memory_writer / V10 constant<br/>0x88:1<br/>0x88<br/>selected bits [0,8&#41;<br/>[TRAVERSAL ORIGIN]"])
class VF2_B_N0 constantValueOrigin;
classDef constantValueOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **3**; transitions: **3**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_F_N1(["branching_partial_memory_reader / V6 SSA output<br/>u_82b110:4<br/>def O7<br/>selected bits [0,8&#41;"])
VF2_F_N0(["branching_partial_memory_reader / V7 SSA output<br/>register:0x0:4<br/>def O8<br/>selected bits [0,8&#41;"])
VF2_F_N3(["branching_partial_memory_writer / O4 STORE<br/>ram:0x82b801<br/>inputs 0x1:8, u_82b908:8, 0x88:1<br/>selected bits [0,8&#41;"])
VF2_F_N2(["branching_partial_memory_writer / V10 constant<br/>0x88:1<br/>0x88<br/>selected bits [0,8&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_F_N1 -.->|exact identity / source bits &#91;0,8&#41; to destination bits &#91;0,8&#41; / COPY / role payload / COPY / may / guard &#40;target&#40;branching_partial_memory_writer@ram:8566784&#41; &amp;&amp; register:16:8 == 0x0:8&#41; / calls branching_partial_memory_reader@ram:8564736/g:2/call:8564737:0 / witnessed by branching_partial_memory_reader / O8 COPY<br/>ram:0x82b002<br/>writes register:0x0:4<br/>inputs u_82b110:4| VF2_F_N0
VF2_F_N2 -.->|extract/compose / source bits &#91;0,8&#41; to destination bits &#91;0,8&#41; / LOAD / role payload / Memory fragment projected through explicit byte order / may / guard &#40;target&#40;branching_partial_memory_writer@ram:8566784&#41; &amp;&amp; register:16:8 == 0x0:8&#41; / calls branching_partial_memory_reader@ram:8564736/g:2/call:8564737:0 / witnessed by branching_partial_memory_reader / O7 LOAD<br/>ram:0x82b002<br/>writes u_82b110:4<br/>inputs 0x1:8, u_82b108:8, branching_partial_memory_writer / O4 STORE<br/>ram:0x82b801<br/>inputs 0x1:8, u_82b908:8, 0x88:1, branching_partial_memory_reader / O5 CALL<br/>ram:0x82b001<br/>inputs 0x82b800:8, RCX, RDX| VF2_F_N1
VF2_F_N2 -->|exact identity / source bits &#91;0,8&#41; to destination bits &#91;0,8&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by branching_partial_memory_writer / O4 STORE<br/>ram:0x82b801<br/>inputs 0x1:8, u_82b908:8, 0x88:1| VF2_F_N3
class VF2_F_N2 constantValueOrigin;
class VF2_F_N3 loadStoreOperation;
classDef constantValueOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 4: branching_partial_memory_writer / V13 / 0x99:1 / selected bits [0,8)

#### Backward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **1**; transitions: **0**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF3_B_N0(["branching_partial_memory_writer / V13 constant<br/>0x99:1<br/>0x99<br/>selected bits [0,8&#41;<br/>[TRAVERSAL ORIGIN]"])
class VF3_B_N0 constantValueOrigin;
classDef constantValueOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **3**; transitions: **3**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF3_F_N1(["branching_partial_memory_reader / V6 SSA output<br/>u_82b110:4<br/>def O7<br/>selected bits [16,24&#41;"])
VF3_F_N0(["branching_partial_memory_reader / V7 SSA output<br/>register:0x0:4<br/>def O8<br/>selected bits [16,24&#41;"])
VF3_F_N3(["branching_partial_memory_writer / O7 STORE<br/>ram:0x82b803<br/>inputs 0x1:8, u_82b910:8, 0x99:1<br/>selected bits [0,8&#41;"])
VF3_F_N2(["branching_partial_memory_writer / V13 constant<br/>0x99:1<br/>0x99<br/>selected bits [0,8&#41;<br/>[TRAVERSAL ORIGIN]"])
VF3_F_N1 -.->|exact identity / source bits &#91;16,24&#41; to destination bits &#91;16,24&#41; / COPY / role payload / COPY / may / guard &#40;target&#40;branching_partial_memory_writer@ram:8566784&#41; &amp;&amp; register:16:8 != 0x0:8&#41; / calls branching_partial_memory_reader@ram:8564736/g:2/call:8564737:0 / witnessed by branching_partial_memory_reader / O8 COPY<br/>ram:0x82b002<br/>writes register:0x0:4<br/>inputs u_82b110:4| VF3_F_N0
VF3_F_N2 -.->|extract/compose / source bits &#91;0,8&#41; to destination bits &#91;16,24&#41; / LOAD / role payload / Memory fragment projected through explicit byte order / may / guard &#40;target&#40;branching_partial_memory_writer@ram:8566784&#41; &amp;&amp; register:16:8 != 0x0:8&#41; / calls branching_partial_memory_reader@ram:8564736/g:2/call:8564737:0 / witnessed by branching_partial_memory_reader / O7 LOAD<br/>ram:0x82b002<br/>writes u_82b110:4<br/>inputs 0x1:8, u_82b108:8, branching_partial_memory_writer / O7 STORE<br/>ram:0x82b803<br/>inputs 0x1:8, u_82b910:8, 0x99:1, branching_partial_memory_reader / O5 CALL<br/>ram:0x82b001<br/>inputs 0x82b800:8, RCX, RDX| VF3_F_N1
VF3_F_N2 -->|exact identity / source bits &#91;0,8&#41; to destination bits &#91;0,8&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by branching_partial_memory_writer / O7 STORE<br/>ram:0x82b803<br/>inputs 0x1:8, u_82b910:8, 0x99:1| VF3_F_N3
class VF3_F_N2 constantValueOrigin;
class VF3_F_N3 loadStoreOperation;
classDef constantValueOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
