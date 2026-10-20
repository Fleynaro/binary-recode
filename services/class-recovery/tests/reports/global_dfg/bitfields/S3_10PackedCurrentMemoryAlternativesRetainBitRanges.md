# Global DFG Integration Report: S3_10PackedCurrentMemoryAlternativesRetainBitRanges

Two CFG branches each load, mask, insert a different three-bit constant into byte bits [3,6), and store the computed byte. A joined LOAD extracts the packed field. The semantic report separates the exact STORE-value-to-container mapping from the computed producer, and the raw report shows both guarded paths.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["packed_memory_epoch_rmw<br/>ram:0xa21100"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-4dffbd9cf14c6131392f989e5e908a95b304f0abef54cdf68beb3598a7549ec4` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| packed_memory_epoch_rmw | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| packed_memory_epoch_rmw | ram:0xa21100 | 4 | 20 | 27 | 0 | 5 | yes |

## Query observations

No interprocedural query was required for this report.


## Function packed_memory_epoch_rmw

Entry: ram:0xa21100; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct PackedFlagByte { unsigned char reserved_low : 3; unsigned char state : 3; unsigned char reserved_high : 2; };
unsigned char update_and_read(PackedFlagByte *p, bool choose) {
    if (choose) { p->state = 2; } else { p->state = 5; }
    return (unsigned char)(p->state + 1);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21100 | 0 | INT_NOTEQUAL | u_a21200:1 | RDX, 0x0:8 |
| ram:0xa21100 | 1 | CBRANCH | — | 0xa21102:8, u_a21200:1 |
| ram:0xa21101 | 0 | LOAD | u_a21210:1 | 0x1:8, RCX |
| ram:0xa21101 | 1 | INT_AND | u_a21218:1 | u_a21210:1, 0xc7:1 |
| ram:0xa21101 | 2 | INT_LEFT | u_a21220:1 | 0x5:1, 0x3:1 |
| ram:0xa21101 | 3 | INT_OR | u_a21228:1 | u_a21218:1, u_a21220:1 |
| ram:0xa21101 | 4 | STORE | — | 0x1:8, RCX, u_a21228:1 |
| ram:0xa21101 | 5 | BRANCH | — | 0xa21103:8 |
| ram:0xa21102 | 0 | LOAD | u_a21230:1 | 0x1:8, RCX |
| ram:0xa21102 | 1 | INT_AND | u_a21238:1 | u_a21230:1, 0xc7:1 |
| ram:0xa21102 | 2 | INT_LEFT | u_a21240:1 | 0x2:1, 0x3:1 |
| ram:0xa21102 | 3 | INT_OR | u_a21248:1 | u_a21238:1, u_a21240:1 |
| ram:0xa21102 | 4 | STORE | — | 0x1:8, RCX, u_a21248:1 |
| ram:0xa21102 | 5 | BRANCH | — | 0xa21103:8 |
| ram:0xa21103 | 0 | LOAD | u_a21250:1 | 0x1:8, RCX |
| ram:0xa21103 | 1 | INT_RIGHT | u_a21258:1 | u_a21250:1, 0x3:1 |
| ram:0xa21103 | 2 | INT_AND | u_a21260:1 | u_a21258:1, 0x7:1 |
| ram:0xa21103 | 3 | INT_ADD | u_a21268:1 | u_a21260:1, 0x1:1 |
| ram:0xa21103 | 4 | COPY | register:0x0:1 | u_a21268:1 |
| ram:0xa21103 | 5 | RETURN | — | register:0x0:1 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa21100 … ram:0xa21100\nops=2"]
F0_B2["B2\nram:0xa21101 … ram:0xa21101\nops=6"]
F0_B3["B3\nram:0xa21102 … ram:0xa21102\nops=6"]
F0_B4["B4\nram:0xa21103 … ram:0xa21103\nops=6"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B3
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 unconditional / in-slot 0| F0_B4
F0_B3 -->|e5 unconditional / in-slot 1| F0_B4
class F0_ENTRY entryPoint;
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
F0_V15["V15 local entry\nRDX"]
class F0_V15 entryPoint;
F0_V16["V16 constant\n0x0:8\n0x0"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0xa21102:8\n0xa21102"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0x1:8\n0x1"]
class F0_V18 constantValue;
F0_V19["V19 local entry\nRCX"]
class F0_V19 entryPoint;
F0_V20["V20 constant\n0xc7:1\n0xc7"]
class F0_V20 constantValue;
F0_V21["V21 constant\n0x5:1\n0x5"]
class F0_V21 constantValue;
F0_V22["V22 constant\n0x3:1\n0x3"]
class F0_V22 constantValue;
F0_V23["V23 constant\n0xa21103:8\n0xa21103"]
class F0_V23 constantValue;
F0_V24["V24 constant\n0x2:1\n0x2"]
class F0_V24 constantValue;
F0_V25["V25 PHI\nRCX"]
F0_V26["V26 constant\n0x7:1\n0x7"]
class F0_V26 constantValue;
F0_V27["V27 constant\n0x1:1\n0x1"]
class F0_V27 constantValue;
F0_O1["O1 INT_NOTEQUAL\nB1"]
F0_O2["O2 CBRANCH\nB1"]
F0_O3["O3 LOAD\nB2"]
class F0_O3 loadStoreOperation;
F0_O4["O4 INT_AND\nB2"]
F0_O5["O5 INT_LEFT\nB2"]
F0_O6["O6 INT_OR\nB2"]
F0_O7["O7 STORE\nB2"]
class F0_O7 loadStoreOperation;
F0_O8["O8 BRANCH\nB2"]
F0_O9["O9 LOAD\nB3"]
class F0_O9 loadStoreOperation;
F0_O10["O10 INT_AND\nB3"]
F0_O11["O11 INT_LEFT\nB3"]
F0_O12["O12 INT_OR\nB3"]
F0_O13["O13 STORE\nB3"]
class F0_O13 loadStoreOperation;
F0_O14["O14 BRANCH\nB3"]
F0_O15["O15 LOAD\nB4"]
class F0_O15 loadStoreOperation;
F0_O16["O16 INT_RIGHT\nB4"]
F0_O17["O17 INT_AND\nB4"]
F0_O18["O18 INT_ADD\nB4"]
F0_O19["O19 COPY\nB4"]
F0_O20["O20 RETURN\nB4"]
F0_V15 -->|input 0| F0_O1
F0_V16 -->|input 1| F0_O1
F0_V17 -->|input 0| F0_O2
F0_O1 -->|writes u_a21200:1 / input 1| F0_O2
F0_V18 -->|input 0| F0_O3
F0_V19 -->|input 1| F0_O3
F0_O3 -->|writes u_a21210:1 / input 0| F0_O4
F0_V20 -->|input 1| F0_O4
F0_V21 -->|input 0| F0_O5
F0_V22 -->|input 1| F0_O5
F0_O4 -->|writes u_a21218:1 / input 0| F0_O6
F0_O5 -->|writes u_a21220:1 / input 1| F0_O6
F0_V18 -->|input 0| F0_O7
F0_V19 -->|input 1| F0_O7
F0_O6 -->|writes u_a21228:1 / input 2| F0_O7
F0_V23 -->|input 0| F0_O8
F0_V18 -->|input 0| F0_O9
F0_V19 -->|input 1| F0_O9
F0_O9 -->|writes u_a21230:1 / input 0| F0_O10
F0_V20 -->|input 1| F0_O10
F0_V24 -->|input 0| F0_O11
F0_V22 -->|input 1| F0_O11
F0_O10 -->|writes u_a21238:1 / input 0| F0_O12
F0_O11 -->|writes u_a21240:1 / input 1| F0_O12
F0_V18 -->|input 0| F0_O13
F0_V19 -->|input 1| F0_O13
F0_O12 -->|writes u_a21248:1 / input 2| F0_O13
F0_V23 -->|input 0| F0_O14
F0_V18 -->|input 0| F0_O15
F0_V25 -->|input 1| F0_O15
F0_O15 -->|writes u_a21250:1 / input 0| F0_O16
F0_V22 -->|input 1| F0_O16
F0_O16 -->|writes u_a21258:1 / input 0| F0_O17
F0_V26 -->|input 1| F0_O17
F0_O17 -->|writes u_a21260:1 / input 0| F0_O18
F0_V27 -->|input 1| F0_O18
F0_O18 -->|writes u_a21268:1 / input 0| F0_O19
F0_O19 -->|writes register:0x0:1 / input 0| F0_O20
F0_V19 -->|phi e4 slot 0| F0_V25
F0_V19 -->|phi e5 slot 1| F0_V25
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa21100 + 0 | INT_NOTEQUAL | V15, V16 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa21100 + 1 | CBRANCH | V17, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0xa21101 + 0 | LOAD | V18, V19 | V2 | (true && RDX == 0x0:8) | exact under CFG |
| O4 | B2 | ram:0xa21101 + 1 | INT_AND | V2, V20 | V3 | (true && RDX == 0x0:8) | exact under CFG |
| O5 | B2 | ram:0xa21101 + 2 | INT_LEFT | V21, V22 | V4 | (true && RDX == 0x0:8) | exact under CFG |
| O6 | B2 | ram:0xa21101 + 3 | INT_OR | V3, V4 | V5 | (true && RDX == 0x0:8) | exact under CFG |
| O7 | B2 | ram:0xa21101 + 4 | STORE | V18, V19, V5 | — | (true && RDX == 0x0:8) | exact under CFG |
| O8 | B2 | ram:0xa21101 + 5 | BRANCH | V23 | — | (true && RDX == 0x0:8) | exact under CFG |
| O9 | B3 | ram:0xa21102 + 0 | LOAD | V18, V19 | V6 | (true && RDX != 0x0:8) | exact under CFG |
| O10 | B3 | ram:0xa21102 + 1 | INT_AND | V6, V20 | V7 | (true && RDX != 0x0:8) | exact under CFG |
| O11 | B3 | ram:0xa21102 + 2 | INT_LEFT | V24, V22 | V8 | (true && RDX != 0x0:8) | exact under CFG |
| O12 | B3 | ram:0xa21102 + 3 | INT_OR | V7, V8 | V9 | (true && RDX != 0x0:8) | exact under CFG |
| O13 | B3 | ram:0xa21102 + 4 | STORE | V18, V19, V9 | — | (true && RDX != 0x0:8) | exact under CFG |
| O14 | B3 | ram:0xa21102 + 5 | BRANCH | V23 | — | (true && RDX != 0x0:8) | exact under CFG |
| O15 | B4 | ram:0xa21103 + 0 | LOAD | V18, V25 | V10 | ((true && RDX != 0x0:8) \|\| (true && RDX == 0x0:8)) | exact under CFG |
| O16 | B4 | ram:0xa21103 + 1 | INT_RIGHT | V10, V22 | V11 | ((true && RDX != 0x0:8) \|\| (true && RDX == 0x0:8)) | exact under CFG |
| O17 | B4 | ram:0xa21103 + 2 | INT_AND | V11, V26 | V12 | ((true && RDX != 0x0:8) \|\| (true && RDX == 0x0:8)) | exact under CFG |
| O18 | B4 | ram:0xa21103 + 3 | INT_ADD | V12, V27 | V13 | ((true && RDX != 0x0:8) \|\| (true && RDX == 0x0:8)) | exact under CFG |
| O19 | B4 | ram:0xa21103 + 4 | COPY | V13 | V14 | ((true && RDX != 0x0:8) \|\| (true && RDX == 0x0:8)) | exact under CFG |
| O20 | B4 | ram:0xa21103 + 5 | RETURN | V14 | — | ((true && RDX != 0x0:8) \|\| (true && RDX == 0x0:8)) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a21200:1 | O1 | — |  | yes |
| V2 | SSA output | u_a21210:1 | O3 | — |  | yes |
| V3 | SSA output | u_a21218:1 | O4 | — |  | yes |
| V4 | SSA output | u_a21220:1 | O5 | — |  | yes |
| V5 | SSA output | u_a21228:1 | O6 | — |  | yes |
| V6 | SSA output | u_a21230:1 | O9 | — |  | yes |
| V7 | SSA output | u_a21238:1 | O10 | — |  | yes |
| V8 | SSA output | u_a21240:1 | O11 | — |  | yes |
| V9 | SSA output | u_a21248:1 | O12 | — |  | yes |
| V10 | SSA output | u_a21250:1 | O15 | — |  | yes |
| V11 | SSA output | u_a21258:1 | O16 | — |  | yes |
| V12 | SSA output | u_a21260:1 | O17 | — |  | yes |
| V13 | SSA output | u_a21268:1 | O18 | — |  | yes |
| V14 | SSA output | register:0x0:1 | O19 | — |  | yes |
| V15 | local entry | RDX | — | — |  | yes |
| V16 | constant | 0x0:8 | — | 0x0 |  | yes |
| V17 | constant | 0xa21102:8 | — | 0xa21102 |  | yes |
| V18 | constant | 0x1:8 | — | 0x1 |  | yes |
| V19 | local entry | RCX | — | — |  | yes |
| V20 | constant | 0xc7:1 | — | 0xc7 |  | yes |
| V21 | constant | 0x5:1 | — | 0x5 |  | yes |
| V22 | constant | 0x3:1 | — | 0x3 |  | yes |
| V23 | constant | 0xa21103:8 | — | 0xa21103 |  | yes |
| V24 | constant | 0x2:1 | — | 0x2 |  | yes |
| V25 | PHI | RCX | — | — | V19 via e4[slot 0], V19 via e5[slot 1] | yes |
| V26 | constant | 0x7:1 | — | 0x7 |  | yes |
| V27 | constant | 0x1:1 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RDX (register offset 0x10, 8 bytes) | O1 INT_NOTEQUAL input[0] | V15 | RDX (register offset 0x10, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O2 CBRANCH input[1] | V1 | u_a21200:1 |
| RCX (register offset 0x8, 8 bytes) | O3 LOAD input[1] | V19 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 INT_AND input[0] | V2 | u_a21210:1 |
| RCX (register offset 0x8, 8 bytes) | O6 INT_OR input[0] | V3 | u_a21218:1 |
| RCX (register offset 0x8, 8 bytes) | O7 STORE input[1] | V19 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O7 STORE input[2] | V5 | u_a21228:1 |
| RCX (register offset 0x8, 8 bytes) | O9 LOAD input[1] | V19 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 INT_AND input[0] | V6 | u_a21230:1 |
| RCX (register offset 0x8, 8 bytes) | O12 INT_OR input[0] | V7 | u_a21238:1 |
| RCX (register offset 0x8, 8 bytes) | O13 STORE input[1] | V19 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O13 STORE input[2] | V9 | u_a21248:1 |
| RCX (register offset 0x8, 8 bytes) | O15 LOAD input[1] | V25 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O16 INT_RIGHT input[0] | V10 | u_a21250:1 |
| RCX (register offset 0x8, 8 bytes) | O17 INT_AND input[0] | V11 | u_a21258:1 |
| RCX (register offset 0x8, 8 bytes) | O18 INT_ADD input[0] | V12 | u_a21260:1 |
| RCX (register offset 0x8, 8 bytes) | O19 COPY input[0] | V13 | u_a21268:1 |
| RCX (register offset 0x8, 8 bytes) | O20 RETURN input[0] | V14 | RAX slice at byte +0 (register offset 0x0, 1 byte) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 1 byte) | proven no | Single byte-level fact |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | LOAD | V19 | V2 | 1 | none observed | no |
| M2 | O7 | STORE | V19 | V5 | 1 | M1 | no |
| M3 | O9 | LOAD | V19 | V6 | 1 | M2 | no |
| M4 | O13 | STORE | V19 | V9 | 1 | M3 | no |
| M5 | O15 | LOAD | V25 | V10 | 1 | M4 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: packed_memory_epoch_rmw / V25 PHI / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **3**; nodes: **2**; edges: **1**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V19(["packed_memory_epoch_rmw / V19 local entry<br/>RCX"])
class F0_V19 entryPoint;
F0_V25(("packed_memory_epoch_rmw / V25 PHI<br/>RCX<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V25 traversalOrigin;
F0_V25 -.->|PHI alternative / may| F0_V19
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V25_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V25_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **12**; nodes: **12**; edges: **11**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V10(["packed_memory_epoch_rmw / V10 SSA output<br/>u_a21250:1<br/>def O15"])
F0_V11(["packed_memory_epoch_rmw / V11 SSA output<br/>u_a21258:1<br/>def O16"])
F0_V12(["packed_memory_epoch_rmw / V12 SSA output<br/>u_a21260:1<br/>def O17"])
F0_V13(["packed_memory_epoch_rmw / V13 SSA output<br/>u_a21268:1<br/>def O18"])
F0_V14(["packed_memory_epoch_rmw / V14 SSA output<br/>register:0x0:1<br/>def O19"])
F0_V25(("packed_memory_epoch_rmw / V25 PHI<br/>RCX<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V25 traversalOrigin;
F0_O15["packed_memory_epoch_rmw / O15 LOAD<br/>ram:0xa21103<br/>writes u_a21250:1<br/>inputs 0x1:8, RCX"]
class F0_O15 loadStoreOperation;
F0_O16["packed_memory_epoch_rmw / O16 INT_RIGHT<br/>ram:0xa21103<br/>writes u_a21258:1<br/>inputs u_a21250:1, 0x3:1"]
F0_O17["packed_memory_epoch_rmw / O17 INT_AND<br/>ram:0xa21103<br/>writes u_a21260:1<br/>inputs u_a21258:1, 0x7:1"]
F0_O18["packed_memory_epoch_rmw / O18 INT_ADD<br/>ram:0xa21103<br/>writes u_a21268:1<br/>inputs u_a21260:1, 0x1:1"]
F0_O19["packed_memory_epoch_rmw / O19 COPY<br/>ram:0xa21103<br/>writes register:0x0:1<br/>inputs u_a21268:1"]
F0_O20["packed_memory_epoch_rmw / O20 RETURN<br/>ram:0xa21103<br/>inputs register:0x0:1"]
F0_V10 -->|value / def-use / must| F0_O16
F0_V11 -->|value / def-use / must| F0_O17
F0_V12 -->|value / def-use / must| F0_O18
F0_V13 -->|value / def-use / must| F0_O19
F0_V14 -->|value / def-use / must| F0_O20
F0_V25 -->|address / must| F0_O15
F0_O15 -->|value / def-use / must| F0_V10
F0_O16 -->|value / def-use / must| F0_V11
F0_O17 -->|value / def-use / must| F0_V12
F0_O18 -->|value / def-use / must| F0_V13
F0_O19 -->|value / def-use / must| F0_V14
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
