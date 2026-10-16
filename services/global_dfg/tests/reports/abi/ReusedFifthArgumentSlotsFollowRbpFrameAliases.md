# Global DFG Integration Report: ReusedFifthArgumentSlotsFollowRbpFrameAliases

The caller establishes RBP from entry RSP, reserves 0x40 bytes, writes one pointer into an RBP-relative slot, and re-establishes RSP from RBP before reusing that slot for a second call. The callee reserves 0x30 bytes before loading the incoming slot through RSP+0x58.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["rbp_fifth_slot_caller<br/>ram:0x1f000"])
CALL_F1(["rbp_fifth_slot_reader<br/>ram:0x1f100"])
CALL_F0 -->|O6 at ram:0x1f005 / direct| CALL_F1
CALL_F0 -->|O11 at ram:0x1f00a / direct| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| rbp_fifth_slot_caller | rbp-reused-fifth-slot-caller | yes | none |
| rbp_fifth_slot_reader | rbp-reused-fifth-slot-callee | yes | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| rbp_fifth_slot_caller | ram:0x1f000 | 3 | 13 | 18 | 2 | 2 | yes |
| rbp_fifth_slot_reader | ram:0x1f100 | 1 | 7 | 12 | 0 | 2 | yes |

## Query observations

- The first call binds the first STORE's pointer and the second call binds the later STORE at the reused slot.
- The callee's 0x30-byte prologue is accounted for once when mapping its RSP+0x58 LOAD to entry RSP+0x28.
- Traversal 1 starts from u_70:8, the first 0xc000 pointer value, and reaches only its STORE, first CALL, and callee LOAD.
- Traversal 2 starts from u_78:8, the later 0xd000 value, and reaches only its replacement STORE, second CALL, and the same callee LOAD; its unknown_store_aliases marker retains the dynamic frame's remaining alias uncertainty.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| first fifth-argument read | rbp_fifth_slot_reader | `stack:0x28:8` | M1 / rbp_fifth_slot_reader O3 LOAD | rbp_fifth_slot_caller SSA output V6 (`u_70:8`): local SSA value | rbp_fifth_slot_caller O5 STORE at [RBP - 0x20] | complete |
| second fifth-argument read | rbp_fifth_slot_reader | `stack:0x28:8` | M1 / rbp_fifth_slot_reader O3 LOAD | rbp_fifth_slot_caller SSA output V9 (`u_78:8`): local SSA value | rbp_fifth_slot_caller O10 STORE at [RBP - 0x20] | complete |

## Function rbp_fifth_slot_caller

Entry: ram:0x1f000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t rbp_fifth_slot_caller(void) {
    uint8_t *frame = (uint8_t *)__read_rsp();
    frame -= 0x40;
    *(void **)(frame + 0x20) = (void *)0xc000;
    uint32_t first = rbp_fifth_slot_reader();
    rsp = rbp;
    rsp -= 0x40; // Re-establish the proven frame after the call boundary.
    *(void **)(frame + 0x20) = (void *)0xd000;
    rsp = rbp;
    rsp -= 0x40;
    return rbp_fifth_slot_reader() + first;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1f000 | 0 | COPY | RBP | RSP |
| ram:0x1f001 | 0 | INT_SUB | RSP | RSP, 0x40:8 |
| ram:0x1f002 | 0 | INT_ADD | u_40:8 | RBP, 0xffffffffffffffe0:8 |
| ram:0x1f003 | 0 | COPY | u_70:8 | 0xc000:8 |
| ram:0x1f004 | 0 | STORE | — | 0x1:8, u_40:8, u_70:8 |
| ram:0x1f005 | 0 | CALL | — | 0x1f100:8 |
| ram:0x1f006 | 0 | COPY | RSP | RBP |
| ram:0x1f007 | 0 | INT_SUB | RSP | RSP, 0x40:8 |
| ram:0x1f008 | 0 | COPY | u_78:8 | 0xd000:8 |
| ram:0x1f009 | 0 | STORE | — | 0x1:8, u_40:8, u_78:8 |
| ram:0x1f00a | 0 | CALL | — | 0x1f100:8 |
| ram:0x1f00b | 0 | COPY | RSP | RBP |
| ram:0x1f00c | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x1f000 … ram:0x1f005\nops=6"]
F0_B2["B2\nram:0x1f006 … ram:0x1f00a\nops=5"]
F0_B3["B3\nram:0x1f00b … ram:0x1f00c\nops=2"]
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
F0_V1["V1 call effect\nRBP"]
F0_V2["V2 call effect\nRBP"]
F0_V4["V4 SSA output\nRSP"]
F0_V8["V8 SSA output\nRSP"]
F0_V10["V10 SSA output\nRSP"]
F0_V11["V11 local entry\nRSP"]
class F0_V11 entryPoint;
F0_V12["V12 constant\n0x40:8\n0x40"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0xffffffffffffffe0:8\n0xffffffffffffffe0"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0xc000:8\n0xc000"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x1:8\n0x1"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x1f100:8\n0x1f100"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0xd000:8\n0xd000"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0x0:8\n0x0"]
class F0_V18 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 INT_SUB\nB1"]
F0_O3["O3 INT_ADD\nB1"]
F0_O4["O4 COPY\nB1"]
F0_O5["O5 STORE\nB1"]
class F0_O5 loadStoreOperation;
F0_O6["O6 CALL\nB1"]
F0_O7["O7 COPY\nB2"]
F0_O8["O8 INT_SUB\nB2"]
F0_O9["O9 COPY\nB2"]
F0_O10["O10 STORE\nB2"]
class F0_O10 loadStoreOperation;
F0_O11["O11 CALL\nB2"]
F0_O12["O12 COPY\nB3"]
F0_O13["O13 RETURN\nB3"]
F0_V11 -->|input 0| F0_O1
F0_V11 -->|input 0| F0_O2
F0_V12 -->|input 1| F0_O2
F0_O2 -->|writes RSP| F0_V4
F0_O1 -->|writes RBP / input 0| F0_O3
F0_V13 -->|input 1| F0_O3
F0_V14 -->|input 0| F0_O4
F0_V15 -->|input 0| F0_O5
F0_O3 -->|writes u_40:8 / input 1| F0_O5
F0_O4 -->|writes u_70:8 / input 2| F0_O5
F0_V16 -->|input 0| F0_O6
F0_V1 -->|input 0| F0_O7
F0_O7 -->|writes RSP / input 0| F0_O8
F0_V12 -->|input 1| F0_O8
F0_O8 -->|writes RSP| F0_V8
F0_V17 -->|input 0| F0_O9
F0_V15 -->|input 0| F0_O10
F0_O3 -->|writes u_40:8 / input 1| F0_O10
F0_O9 -->|writes u_78:8 / input 2| F0_O10
F0_V16 -->|input 0| F0_O11
F0_V2 -->|input 0| F0_O12
F0_O12 -->|writes RSP| F0_V10
F0_V18 -->|input 0| F0_O13
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1f000 + 0 | COPY | V11 | V3 | true | exact under CFG |
| O2 | B1 | ram:0x1f001 + 0 | INT_SUB | V11, V12 | V4 | true | exact under CFG |
| O3 | B1 | ram:0x1f002 + 0 | INT_ADD | V3, V13 | V5 | true | exact under CFG |
| O4 | B1 | ram:0x1f003 + 0 | COPY | V14 | V6 | true | exact under CFG |
| O5 | B1 | ram:0x1f004 + 0 | STORE | V15, V5, V6 | — | true | exact under CFG |
| O6 | B1 | ram:0x1f005 + 0 | CALL | V16 | — | true | exact under CFG |
| O7 | B2 | ram:0x1f006 + 0 | COPY | V1 | V7 | true | exact under CFG |
| O8 | B2 | ram:0x1f007 + 0 | INT_SUB | V7, V12 | V8 | true | exact under CFG |
| O9 | B2 | ram:0x1f008 + 0 | COPY | V17 | V9 | true | exact under CFG |
| O10 | B2 | ram:0x1f009 + 0 | STORE | V15, V5, V9 | — | true | exact under CFG |
| O11 | B2 | ram:0x1f00a + 0 | CALL | V16 | — | true | exact under CFG |
| O12 | B3 | ram:0x1f00b + 0 | COPY | V2 | V10 | true | exact under CFG |
| O13 | B3 | ram:0x1f00c + 0 | RETURN | V18 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RBP | O6 | — |  | yes |
| V2 | call effect | RBP | O11 | — |  | yes |
| V3 | SSA output | RBP | O1 | — |  | yes |
| V4 | SSA output | RSP | O2 | — |  | yes |
| V5 | SSA output | u_40:8 | O3 | — |  | yes |
| V6 | SSA output | u_70:8 | O4 | — |  | yes |
| V7 | SSA output | RSP | O7 | — |  | yes |
| V8 | SSA output | RSP | O8 | — |  | yes |
| V9 | SSA output | u_78:8 | O9 | — |  | yes |
| V10 | SSA output | RSP | O12 | — |  | yes |
| V11 | local entry | RSP | — | — |  | yes |
| V12 | constant | 0x40:8 | — | 0x40 |  | yes |
| V13 | constant | 0xffffffffffffffe0:8 | — | 0xffffffffffffffe0 |  | yes |
| V14 | constant | 0xc000:8 | — | 0xc000 |  | yes |
| V15 | constant | 0x1:8 | — | 0x1 |  | yes |
| V16 | constant | 0x1f100:8 | — | 0x1f100 |  | yes |
| V17 | constant | 0xd000:8 | — | 0xd000 |  | yes |
| V18 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 COPY input[0] | V11 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_SUB input[0] | V11 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 INT_ADD input[0] | V3 | RBP (register offset 0x28, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O5 STORE input[1] | V5 | u_40:8 |
| RSP (register offset 0x20, 8 bytes) | O10 STORE input[1] | V5 | u_40:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RBP (register offset 0x28, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| rbp_fifth_slot_caller@ram:126976/g:2/call:126981:0 | 0 | O6 | V16 | 0x1f100 | virtual target/effect relation resolved at query time |
| rbp_fifth_slot_caller@ram:126976/g:2/call:126986:0 | 0 | O11 | V16 | 0x1f100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O5 | STORE | V5 | V6 | 8 | none observed | no |
| M2 | O10 | STORE | V5 | V9 | 8 | M1 | yes |

## Function rbp_fifth_slot_reader

Entry: ram:0x1f100; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t rbp_fifth_slot_reader(void) {
    uint8_t *local_rsp = (uint8_t *)__read_rsp() - 0x30;
    void *argument_five = *(void **)(local_rsp + 0x58);
    return *(uint32_t *)((uint8_t *)argument_five + 0x20);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1f100 | 0 | INT_SUB | RSP | RSP, 0x30:8 |
| ram:0x1f101 | 0 | INT_ADD | u_48:8 | RSP, 0x58:8 |
| ram:0x1f102 | 0 | LOAD | u_50:8 | 0x1:8, u_48:8 |
| ram:0x1f103 | 0 | INT_ADD | u_58:8 | u_50:8, 0x20:8 |
| ram:0x1f104 | 0 | LOAD | u_60:4 | 0x1:8, u_58:8 |
| ram:0x1f105 | 0 | COPY | register:0x0:8 | u_60:4 |
| ram:0x1f106 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x1f100 … ram:0x1f106\nops=7"]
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
F1_V6["V6 SSA output\nregister:0x0:8"]
F1_V7["V7 local entry\nRSP"]
class F1_V7 entryPoint;
F1_V8["V8 constant\n0x30:8\n0x30"]
class F1_V8 constantValue;
F1_V9["V9 constant\n0x58:8\n0x58"]
class F1_V9 constantValue;
F1_V10["V10 constant\n0x1:8\n0x1"]
class F1_V10 constantValue;
F1_V11["V11 constant\n0x20:8\n0x20"]
class F1_V11 constantValue;
F1_V12["V12 constant\n0x0:8\n0x0"]
class F1_V12 constantValue;
F1_O1["O1 INT_SUB\nB1"]
F1_O2["O2 INT_ADD\nB1"]
F1_O3["O3 LOAD\nB1"]
class F1_O3 loadStoreOperation;
F1_O4["O4 INT_ADD\nB1"]
F1_O5["O5 LOAD\nB1"]
class F1_O5 loadStoreOperation;
F1_O6["O6 COPY\nB1"]
F1_O7["O7 RETURN\nB1"]
F1_V7 -->|input 0| F1_O1
F1_V8 -->|input 1| F1_O1
F1_O1 -->|writes RSP / input 0| F1_O2
F1_V9 -->|input 1| F1_O2
F1_V10 -->|input 0| F1_O3
F1_O2 -->|writes u_48:8 / input 1| F1_O3
F1_O3 -->|writes u_50:8 / input 0| F1_O4
F1_V11 -->|input 1| F1_O4
F1_V10 -->|input 0| F1_O5
F1_O4 -->|writes u_58:8 / input 1| F1_O5
F1_O5 -->|writes u_60:4 / input 0| F1_O6
F1_O6 -->|writes register:0x0:8| F1_V6
F1_V12 -->|input 0| F1_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1f100 + 0 | INT_SUB | V7, V8 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x1f101 + 0 | INT_ADD | V1, V9 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x1f102 + 0 | LOAD | V10, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x1f103 + 0 | INT_ADD | V3, V11 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x1f104 + 0 | LOAD | V10, V4 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x1f105 + 0 | COPY | V5 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x1f106 + 0 | RETURN | V12 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RSP | O1 | — |  | yes |
| V2 | SSA output | u_48:8 | O2 | — |  | yes |
| V3 | SSA output | u_50:8 | O3 | — |  | yes |
| V4 | SSA output | u_58:8 | O4 | — |  | yes |
| V5 | SSA output | u_60:4 | O5 | — |  | yes |
| V6 | SSA output | register:0x0:8 | O6 | — |  | yes |
| V7 | local entry | RSP | — | — |  | yes |
| V8 | constant | 0x30:8 | — | 0x30 |  | yes |
| V9 | constant | 0x58:8 | — | 0x58 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x20:8 | — | 0x20 |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_SUB input[0] | V7 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V1 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 LOAD input[1] | V2 | u_48:8 |
| RSP (register offset 0x20, 8 bytes) | O4 INT_ADD input[0] | V3 | u_50:8 |
| RSP (register offset 0x20, 8 bytes) | O5 LOAD input[1] | V4 | u_58:8 |
| RSP (register offset 0x20, 8 bytes) | O6 COPY input[0] | V5 | u_60:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| unnamed register slice (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | LOAD | V2 | V3 | 8 | none observed | no |
| M2 | O5 | LOAD | V4 | V5 | 4 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: rbp_fifth_slot_caller / V6 SSA output / u_70:8

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V6(("rbp_fifth_slot_caller / V6 SSA output<br/>u_70:8<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
F0_V14(["rbp_fifth_slot_caller / V14 constant<br/>0xc000:8<br/>0xc000"])
class F0_V14 constantValue;
F0_O4["rbp_fifth_slot_caller / O4 COPY<br/>ram:0x1f003<br/>writes u_70:8<br/>inputs 0xc000:8"]
F0_O4 -->|value / def-use / must| F0_V14
F0_V6 -->|value / def-use / must| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **15**; nodes: **11**; edges: **10**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V6(("rbp_fifth_slot_caller / V6 SSA output<br/>u_70:8<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
F0_O5["rbp_fifth_slot_caller / O5 STORE<br/>ram:0x1f004<br/>inputs 0x1:8, u_40:8, u_70:8"]
class F0_O5 loadStoreOperation;
F0_O6["rbp_fifth_slot_caller / O6 CALL<br/>ram:0x1f005<br/>inputs 0x1f100:8"]
F1_V3(["rbp_fifth_slot_reader / V3 SSA output<br/>u_50:8<br/>def O3"])
F1_V4(["rbp_fifth_slot_reader / V4 SSA output<br/>u_58:8<br/>def O4"])
F1_V5(["rbp_fifth_slot_reader / V5 SSA output<br/>u_60:4<br/>def O5"])
F1_V6(["rbp_fifth_slot_reader / V6 SSA output<br/>register:0x0:8<br/>def O6"])
F1_O3["rbp_fifth_slot_reader / O3 LOAD<br/>ram:0x1f102<br/>writes u_50:8<br/>inputs 0x1:8, u_48:8"]
class F1_O3 loadStoreOperation;
F1_O4["rbp_fifth_slot_reader / O4 INT_ADD<br/>ram:0x1f103<br/>writes u_58:8<br/>inputs u_50:8, 0x20:8"]
F1_O5["rbp_fifth_slot_reader / O5 LOAD<br/>ram:0x1f104<br/>writes u_60:4<br/>inputs 0x1:8, u_58:8"]
class F1_O5 loadStoreOperation;
F1_O6["rbp_fifth_slot_reader / O6 COPY<br/>ram:0x1f105<br/>writes register:0x0:8<br/>inputs u_60:4"]
F0_V6 -->|value / def-use / must| F0_O5
F0_O5 -.->|call input / may / call chain rbp_fifth_slot_caller@ram:126976/g:2/call:126981:0| F0_O6
F0_O6 -.->|call input / may / call chain rbp_fifth_slot_caller@ram:126976/g:2/call:126981:0| F1_O3
F1_V3 -->|value / def-use / must / call chain rbp_fifth_slot_caller@ram:126976/g:2/call:126981:0| F1_O4
F1_V4 -->|address / must / call chain rbp_fifth_slot_caller@ram:126976/g:2/call:126981:0| F1_O5
F1_V5 -->|value / def-use / must / call chain rbp_fifth_slot_caller@ram:126976/g:2/call:126981:0| F1_O6
F1_O3 -->|value / def-use / must / call chain rbp_fifth_slot_caller@ram:126976/g:2/call:126981:0| F1_V3
F1_O4 -->|value / def-use / must / call chain rbp_fifth_slot_caller@ram:126976/g:2/call:126981:0| F1_V4
F1_O5 -->|value / def-use / must / call chain rbp_fifth_slot_caller@ram:126976/g:2/call:126981:0| F1_V5
F1_O6 -->|value / def-use / must / call chain rbp_fifth_slot_caller@ram:126976/g:2/call:126981:0| F1_V6
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: rbp_fifth_slot_caller / V9 SSA output / u_78:8

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V9(("rbp_fifth_slot_caller / V9 SSA output<br/>u_78:8<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F0_V9 traversalOrigin;
F0_V17(["rbp_fifth_slot_caller / V17 constant<br/>0xd000:8<br/>0xd000"])
class F0_V17 constantValue;
F0_O9["rbp_fifth_slot_caller / O9 COPY<br/>ram:0x1f008<br/>writes u_78:8<br/>inputs 0xd000:8"]
F0_O9 -->|value / def-use / must| F0_V17
F0_V9 -->|value / def-use / must| F0_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **partial**; reason: `unknown_store_aliases`; traversed states: **15**; nodes: **11**; edges: **10**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V9(("rbp_fifth_slot_caller / V9 SSA output<br/>u_78:8<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F0_V9 traversalOrigin;
F0_O10["rbp_fifth_slot_caller / O10 STORE<br/>ram:0x1f009<br/>inputs 0x1:8, u_40:8, u_78:8"]
class F0_O10 loadStoreOperation;
F0_O11["rbp_fifth_slot_caller / O11 CALL<br/>ram:0x1f00a<br/>inputs 0x1f100:8"]
F1_V3(["rbp_fifth_slot_reader / V3 SSA output<br/>u_50:8<br/>def O3"])
F1_V4(["rbp_fifth_slot_reader / V4 SSA output<br/>u_58:8<br/>def O4"])
F1_V5(["rbp_fifth_slot_reader / V5 SSA output<br/>u_60:4<br/>def O5"])
F1_V6(["rbp_fifth_slot_reader / V6 SSA output<br/>register:0x0:8<br/>def O6"])
F1_O3["rbp_fifth_slot_reader / O3 LOAD<br/>ram:0x1f102<br/>writes u_50:8<br/>inputs 0x1:8, u_48:8"]
class F1_O3 loadStoreOperation;
F1_O4["rbp_fifth_slot_reader / O4 INT_ADD<br/>ram:0x1f103<br/>writes u_58:8<br/>inputs u_50:8, 0x20:8"]
F1_O5["rbp_fifth_slot_reader / O5 LOAD<br/>ram:0x1f104<br/>writes u_60:4<br/>inputs 0x1:8, u_58:8"]
class F1_O5 loadStoreOperation;
F1_O6["rbp_fifth_slot_reader / O6 COPY<br/>ram:0x1f105<br/>writes register:0x0:8<br/>inputs u_60:4"]
F0_V9 -->|value / def-use / must| F0_O10
F0_O10 -.->|call input / may / call chain rbp_fifth_slot_caller@ram:126976/g:2/call:126986:0| F0_O11
F0_O11 -.->|call input / may / call chain rbp_fifth_slot_caller@ram:126976/g:2/call:126986:0| F1_O3
F1_V3 -->|value / def-use / must / call chain rbp_fifth_slot_caller@ram:126976/g:2/call:126986:0| F1_O4
F1_V4 -->|address / must / call chain rbp_fifth_slot_caller@ram:126976/g:2/call:126986:0| F1_O5
F1_V5 -->|value / def-use / must / call chain rbp_fifth_slot_caller@ram:126976/g:2/call:126986:0| F1_O6
F1_O3 -->|value / def-use / must / call chain rbp_fifth_slot_caller@ram:126976/g:2/call:126986:0| F1_V3
F1_O4 -->|value / def-use / must / call chain rbp_fifth_slot_caller@ram:126976/g:2/call:126986:0| F1_V4
F1_O5 -->|value / def-use / must / call chain rbp_fifth_slot_caller@ram:126976/g:2/call:126986:0| F1_V5
F1_O6 -->|value / def-use / must / call chain rbp_fifth_slot_caller@ram:126976/g:2/call:126986:0| F1_V6
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V9_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_store_aliases<br/>node: rbp_fifth_slot_reader / V6 SSA output<br/>register:0x0:8<br/>def O6<br/>guard: unknown<br/>certainty: unknown"}}
F1_V6 -.->|incomplete frontier| F0_V9_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V9_FORWARD_FRONTIER_0 traversalFrontier;
```

