# Global DFG Integration Report: BranchingRecursiveMemoryCyclePreservesMemoryOnOneLeaf

The caller seeds a shared RAM slot and enters A -> B -> A. After B returns, A either stores 0xA1 or returns without writing the queried range. The summary must decline this shape so B's 0xB2 write can flow through the preserving branch; the report keeps that route beside A's overwrite and the recursive frontier.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["preserving_branch_memory_A<br/>ram:0x14600"])
CALL_F1(["preserving_branch_memory_B<br/>ram:0x14700"])
CALL_F2(["preserving_branch_memory_caller<br/>ram:0x14800"])
CALL_F0 -->|O3 at ram:0x14602 / direct| CALL_F1
CALL_F1 -->|O3 at ram:0x14702 / direct| CALL_F0
CALL_F2 -->|O2 at ram:0x14801 / direct| CALL_F0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| preserving_branch_memory_A | none | no | none |
| preserving_branch_memory_B | none | no | none |
| preserving_branch_memory_caller | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| preserving_branch_memory_A | ram:0x14600 | 6 | 9 | 11 | 1 | 1 | yes |
| preserving_branch_memory_B | ram:0x14700 | 4 | 6 | 8 | 1 | 1 | yes |
| preserving_branch_memory_caller | ram:0x14800 | 2 | 4 | 6 | 1 | 2 | yes |

## Query observations

- The exact two-member call SCC has independent RCX == 0 base exits, but one post-call branch leaf preserves memory.
- The branch-aware exact-overwrite proof is rejected before a component equation is published.
- The raw resolver retains caller seed 0x66, root-A write 0xA1, and child-B write 0xB2 through A's no-write leaf.
- The finite routes remain partial because the mutual-recursion frontier is not a termination proof.

## Function preserving_branch_memory_A

Entry: ram:0x14600; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
extern unsigned long long RCX;
extern unsigned long long R8;
extern unsigned int shared_slot;
void preserving_branch_memory_B(void);
void preserving_branch_memory_A(void) {
    if (RCX == 0U) return;
    preserving_branch_memory_B();
    if (R8 == 0U) return; // Preserve the value written by B.
    shared_slot = 0xA1U;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x14600 | 0 | INT_EQUAL | u_14620:1 | RCX, 0x0:8 |
| ram:0x14601 | 0 | CBRANCH | — | 0x14608:8, u_14620:1 |
| ram:0x14602 | 0 | CALL | — | 0x14700:8 |
| ram:0x14603 | 0 | INT_EQUAL | u_14628:1 | R8, 0x0:8 |
| ram:0x14604 | 0 | CBRANCH | — | 0x14607:8, u_14628:1 |
| ram:0x14605 | 0 | STORE | — | 0x1:8, 0x78e0:8, 0xa1:4 |
| ram:0x14606 | 0 | RETURN | — | 0x0:8 |
| ram:0x14607 | 0 | RETURN | — | 0x0:8 |
| ram:0x14608 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x14600 … ram:0x14601\nops=2"]
F0_B2["B2\nram:0x14602 … ram:0x14602\nops=1"]
F0_B3["B3\nram:0x14603 … ram:0x14604\nops=2"]
F0_B4["B4\nram:0x14605 … ram:0x14606\nops=2"]
F0_B5["B5\nram:0x14607 … ram:0x14607\nops=1"]
F0_B6["B6\nram:0x14608 … ram:0x14608\nops=1"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B6
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 unconditional / in-slot 0| F0_B3
F0_B3 -->|e5 taken / in-slot 0| F0_B5
F0_B3 -->|e6 fallthrough / in-slot 0| F0_B4
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B6 | 0 | taken | RCX == 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | RCX != 0x0:8 | no |
| e4 | B2 | 0 | B3 | 0 | unconditional | true | no |
| e5 | B3 | 0 | B5 | 0 | taken | value:v1[R8] == 0x0:8 | no |
| e6 | B3 | 1 | B4 | 0 | fallthrough | value:v1[R8] != 0x0:8 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nR8"]
F0_V4["V4 local entry\nRCX"]
class F0_V4 entryPoint;
F0_V5["V5 constant\n0x0:8\n0x0"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x14608:8\n0x14608"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x14700:8\n0x14700"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x14607:8\n0x14607"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x1:8\n0x1"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x78e0:8\n0x78e0"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0xa1:4\n0xa1"]
class F0_V11 constantValue;
F0_O1["O1 INT_EQUAL\nB1"]
F0_O2["O2 CBRANCH\nB1"]
F0_O3["O3 CALL\nB2"]
F0_O4["O4 INT_EQUAL\nB3"]
F0_O5["O5 CBRANCH\nB3"]
F0_O6["O6 STORE\nB4"]
class F0_O6 loadStoreOperation;
F0_O7["O7 RETURN\nB4"]
F0_O8["O8 RETURN\nB5"]
F0_O9["O9 RETURN\nB6"]
F0_V4 -->|input 0| F0_O1
F0_V5 -->|input 1| F0_O1
F0_V6 -->|input 0| F0_O2
F0_O1 -->|writes u_14620:1 / input 1| F0_O2
F0_V7 -->|input 0| F0_O3
F0_V1 -->|input 0| F0_O4
F0_V5 -->|input 1| F0_O4
F0_V8 -->|input 0| F0_O5
F0_O4 -->|writes u_14628:1 / input 1| F0_O5
F0_V9 -->|input 0| F0_O6
F0_V10 -->|input 1| F0_O6
F0_V11 -->|input 2| F0_O6
F0_V5 -->|input 0| F0_O7
F0_V5 -->|input 0| F0_O8
F0_V5 -->|input 0| F0_O9
F0_GM_ram_30944_4{{"GLOBAL ram [0x78e0, 0x78e4&#41;"}}
class F0_GM_ram_30944_4 globalMemory;
F0_O6 -->|STORE writes ram:0x78e0 &#40;4 bytes&#41;| F0_GM_ram_30944_4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x14600 + 0 | INT_EQUAL | V4, V5 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x14601 + 0 | CBRANCH | V6, V2 | — | true | exact under CFG |
| O3 | B2 | ram:0x14602 + 0 | CALL | V7 | — | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B3 | ram:0x14603 + 0 | INT_EQUAL | V1, V5 | V3 | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B3 | ram:0x14604 + 0 | CBRANCH | V8, V3 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B4 | ram:0x14605 + 0 | STORE | V9, V10, V11 | — | ((true && RCX != 0x0:8) && value:v1[R8] != 0x0:8) | exact under CFG |
| O7 | B4 | ram:0x14606 + 0 | RETURN | V5 | — | ((true && RCX != 0x0:8) && value:v1[R8] != 0x0:8) | exact under CFG |
| O8 | B5 | ram:0x14607 + 0 | RETURN | V5 | — | ((true && RCX != 0x0:8) && value:v1[R8] == 0x0:8) | exact under CFG |
| O9 | B6 | ram:0x14608 + 0 | RETURN | V5 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | R8 | O3 | — |  | yes |
| V2 | SSA output | u_14620:1 | O1 | — |  | yes |
| V3 | SSA output | u_14628:1 | O4 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
| V6 | constant | 0x14608:8 | — | 0x14608 |  | yes |
| V7 | constant | 0x14700:8 | — | 0x14700 |  | yes |
| V8 | constant | 0x14607:8 | — | 0x14607 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x78e0:8 | — | 0x78e0 |  | yes |
| V11 | constant | 0xa1:4 | — | 0xa1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V2 | u_14620:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| R8 (register offset 0x40, 8 bytes) | unknown | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| preserving_branch_memory_A@ram:83456/g:1/call:83458:0 | 0 | O3 | V7 | 0x14700 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O6 | STORE | V10 | V11 | 4 | none observed | yes |

## Function preserving_branch_memory_B

Entry: ram:0x14700; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
extern unsigned long long RCX;
extern unsigned int shared_slot;
void preserving_branch_memory_A(void);
void preserving_branch_memory_B(void) {
    if (RCX == 0U) return;
    preserving_branch_memory_A();
    shared_slot = 0xB2U;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x14700 | 0 | INT_EQUAL | u_14720:1 | RCX, 0x0:8 |
| ram:0x14701 | 0 | CBRANCH | — | 0x14705:8, u_14720:1 |
| ram:0x14702 | 0 | CALL | — | 0x14600:8 |
| ram:0x14703 | 0 | STORE | — | 0x1:8, 0x78e0:8, 0xb2:4 |
| ram:0x14704 | 0 | RETURN | — | 0x0:8 |
| ram:0x14705 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x14700 … ram:0x14701\nops=2"]
F1_B2["B2\nram:0x14702 … ram:0x14702\nops=1"]
F1_B3["B3\nram:0x14703 … ram:0x14704\nops=2"]
F1_B4["B4\nram:0x14705 … ram:0x14705\nops=1"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 taken / in-slot 0| F1_B4
F1_B1 -->|e3 fallthrough / in-slot 0| F1_B2
F1_B2 -->|e4 unconditional / in-slot 0| F1_B3
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | RCX == 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | RCX != 0x0:8 | no |
| e4 | B2 | 0 | B3 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V2["V2 local entry\nRCX"]
class F1_V2 entryPoint;
F1_V3["V3 constant\n0x0:8\n0x0"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x14705:8\n0x14705"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x14600:8\n0x14600"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x1:8\n0x1"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x78e0:8\n0x78e0"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0xb2:4\n0xb2"]
class F1_V8 constantValue;
F1_O1["O1 INT_EQUAL\nB1"]
F1_O2["O2 CBRANCH\nB1"]
F1_O3["O3 CALL\nB2"]
F1_O4["O4 STORE\nB3"]
class F1_O4 loadStoreOperation;
F1_O5["O5 RETURN\nB3"]
F1_O6["O6 RETURN\nB4"]
F1_V2 -->|input 0| F1_O1
F1_V3 -->|input 1| F1_O1
F1_V4 -->|input 0| F1_O2
F1_O1 -->|writes u_14720:1 / input 1| F1_O2
F1_V5 -->|input 0| F1_O3
F1_V6 -->|input 0| F1_O4
F1_V7 -->|input 1| F1_O4
F1_V8 -->|input 2| F1_O4
F1_V3 -->|input 0| F1_O5
F1_V3 -->|input 0| F1_O6
F1_GM_ram_30944_4{{"GLOBAL ram [0x78e0, 0x78e4&#41;"}}
class F1_GM_ram_30944_4 globalMemory;
F1_O4 -->|STORE writes ram:0x78e0 &#40;4 bytes&#41;| F1_GM_ram_30944_4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x14700 + 0 | INT_EQUAL | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x14701 + 0 | CBRANCH | V4, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x14702 + 0 | CALL | V5 | — | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B3 | ram:0x14703 + 0 | STORE | V6, V7, V8 | — | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B3 | ram:0x14704 + 0 | RETURN | V3 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B4 | ram:0x14705 + 0 | RETURN | V3 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_14720:1 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x0:8 | — | 0x0 |  | yes |
| V4 | constant | 0x14705:8 | — | 0x14705 |  | yes |
| V5 | constant | 0x14600:8 | — | 0x14600 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x78e0:8 | — | 0x78e0 |  | yes |
| V8 | constant | 0xb2:4 | — | 0xb2 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V2 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V1 | u_14720:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| preserving_branch_memory_B@ram:83712/g:2/call:83714:0 | 0 | O3 | V5 | 0x14600 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O4 | STORE | V7 | V8 | 4 | none observed | yes |

## Function preserving_branch_memory_caller

Entry: ram:0x14800; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
extern unsigned int shared_slot;
void preserving_branch_memory_A(void);
void preserving_branch_memory_caller(void) {
    shared_slot = 0x66U;
    preserving_branch_memory_A();
    volatile unsigned int observed = shared_slot;
    (void)observed;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x14800 | 0 | STORE | — | 0x1:8, 0x78e0:8, 0x66:4 |
| ram:0x14801 | 0 | CALL | — | 0x14600:8 |
| ram:0x14802 | 0 | LOAD | post-call memory read | 0x1:8, 0x78e0:8 |
| ram:0x14803 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x14800 … ram:0x14801\nops=2"]
F2_B2["B2\nram:0x14802 … ram:0x14803\nops=2"]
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
F2_V1["V1 SSA output\npost-call memory read"]
F2_V2["V2 constant\n0x1:8\n0x1"]
class F2_V2 constantValue;
F2_V3["V3 constant\n0x78e0:8\n0x78e0"]
class F2_V3 constantValue;
F2_V4["V4 constant\n0x66:4\n0x66"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0x14600:8\n0x14600"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x0:8\n0x0"]
class F2_V6 constantValue;
F2_O1["O1 STORE\nB1"]
class F2_O1 loadStoreOperation;
F2_O2["O2 CALL\nB1"]
F2_O3["O3 LOAD\nB2"]
class F2_O3 loadStoreOperation;
F2_O4["O4 RETURN\nB2"]
F2_V2 -->|input 0| F2_O1
F2_V3 -->|input 1| F2_O1
F2_V4 -->|input 2| F2_O1
F2_V5 -->|input 0| F2_O2
F2_V2 -->|input 0| F2_O3
F2_V3 -->|input 1| F2_O3
F2_O3 -->|writes post-call memory read| F2_V1
F2_V6 -->|input 0| F2_O4
F2_GM_ram_30944_4{{"GLOBAL ram [0x78e0, 0x78e4&#41;"}}
class F2_GM_ram_30944_4 globalMemory;
F2_O1 -->|STORE writes ram:0x78e0 &#40;4 bytes&#41;| F2_GM_ram_30944_4
F2_GM_ram_30944_4 -->|LOAD reads ram:0x78e0 &#40;4 bytes&#41;| F2_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x14800 + 0 | STORE | V2, V3, V4 | — | true | exact under CFG |
| O2 | B1 | ram:0x14801 + 0 | CALL | V5 | — | true | exact under CFG |
| O3 | B2 | ram:0x14802 + 0 | LOAD | V2, V3 | V1 | true | exact under CFG |
| O4 | B2 | ram:0x14803 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | post-call memory read | O3 | — |  | yes |
| V2 | constant | 0x1:8 | — | 0x1 |  | yes |
| V3 | constant | 0x78e0:8 | — | 0x78e0 |  | yes |
| V4 | constant | 0x66:4 | — | 0x66 |  | yes |
| V5 | constant | 0x14600:8 | — | 0x14600 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| preserving_branch_memory_caller@ram:83968/g:3/call:83969:0 | 0 | O2 | V5 | 0x14600 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | STORE | V3 | V4 | 4 | none observed | no |
| M2 | O3 | LOAD | V3 | V1 | 4 | M1 | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: GLOBAL MEMORY / ram:0x78e0 / 4 bytes

#### Backward traversal

Completeness: **partial**; reason: `global_memory_order_unknown`; traversed states: **13**; nodes: **13**; edges: **12**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
GlobalMemory_ram_30944_4(("GLOBAL MEMORY / ram [0x78e0, 0x78e4&#41; / 4 bytes<br/>[TRAVERSAL ORIGIN]"))
class GlobalMemory_ram_30944_4 globalMemoryOrigin;
F0_V9(["preserving_branch_memory_A / V9 constant<br/>0x1:8<br/>0x1"])
class F0_V9 constantValue;
F0_V10(["preserving_branch_memory_A / V10 constant<br/>0x78e0:8<br/>0x78e0"])
class F0_V10 constantValue;
F0_V11(["preserving_branch_memory_A / V11 constant<br/>0xa1:4<br/>0xa1"])
class F0_V11 constantValue;
F0_O6["preserving_branch_memory_A / O6 STORE<br/>ram:0x14605<br/>inputs 0x1:8, 0x78e0:8, 0xa1:4"]
class F0_O6 loadStoreOperation;
F1_V6(["preserving_branch_memory_B / V6 constant<br/>0x1:8<br/>0x1"])
class F1_V6 constantValue;
F1_V7(["preserving_branch_memory_B / V7 constant<br/>0x78e0:8<br/>0x78e0"])
class F1_V7 constantValue;
F1_V8(["preserving_branch_memory_B / V8 constant<br/>0xb2:4<br/>0xb2"])
class F1_V8 constantValue;
F1_O4["preserving_branch_memory_B / O4 STORE<br/>ram:0x14703<br/>inputs 0x1:8, 0x78e0:8, 0xb2:4"]
class F1_O4 loadStoreOperation;
F2_V2(["preserving_branch_memory_caller / V2 constant<br/>0x1:8<br/>0x1"])
class F2_V2 constantValue;
F2_V3(["preserving_branch_memory_caller / V3 constant<br/>0x78e0:8<br/>0x78e0"])
class F2_V3 constantValue;
F2_V4(["preserving_branch_memory_caller / V4 constant<br/>0x66:4<br/>0x66"])
class F2_V4 constantValue;
F2_O1["preserving_branch_memory_caller / O1 STORE<br/>ram:0x14800<br/>inputs 0x1:8, 0x78e0:8, 0x66:4"]
class F2_O1 loadStoreOperation;
F0_O6 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F0_V9
F0_O6 -->|address / must / unknown&#40;global_memory_execution_context&#41;| F0_V10
F0_O6 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F0_V11
GlobalMemory_ram_30944_4 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x78e0 &#40;4 bytes&#41;| F0_O6
F1_O4 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F1_V6
F1_O4 -->|address / must / unknown&#40;global_memory_execution_context&#41;| F1_V7
F1_O4 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F1_V8
GlobalMemory_ram_30944_4 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x78e0 &#40;4 bytes&#41;| F1_O4
F2_O1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F2_V2
F2_O1 -->|address / must / unknown&#40;global_memory_execution_context&#41;| F2_V3
F2_O1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F2_V4
GlobalMemory_ram_30944_4 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x78e0 &#40;4 bytes&#41;| F2_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemoryOrigin fill:#cfe2f3,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
GlobalMemory_ram_30944_4_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: global_memory_order_unknown<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class GlobalMemory_ram_30944_4_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `global_memory_order_unknown`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
GlobalMemory_ram_30944_4(("GLOBAL MEMORY / ram [0x78e0, 0x78e4&#41; / 4 bytes<br/>[TRAVERSAL ORIGIN]"))
class GlobalMemory_ram_30944_4 globalMemoryOrigin;
F2_V1(["preserving_branch_memory_caller / V1 SSA output<br/>post-call memory read<br/>def O3"])
F2_O3["preserving_branch_memory_caller / O3 LOAD<br/>ram:0x14802<br/>writes post-call memory read<br/>inputs 0x1:8, 0x78e0:8"]
class F2_O3 loadStoreOperation;
GlobalMemory_ram_30944_4 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x78e0 &#40;4 bytes&#41;| F2_O3
F2_O3 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F2_V1
classDef globalMemoryOrigin fill:#cfe2f3,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
GlobalMemory_ram_30944_4_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: global_memory_order_unknown<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class GlobalMemory_ram_30944_4_FORWARD_FRONTIER_0 traversalFrontier;
```

