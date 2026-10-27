# Global DFG Integration Report: ThreeMemberRecursiveMemoryCycleComposesAtTheRootContinuation

The caller seeds one RAM slot with 0x55 and calls A. A, B and C form a guarded A -> B -> C -> A cycle; each recursive continuation writes its own constant after the callee returns. The query must retain the caller seed and A's final overwrite, exclude B and C's intermediate stores, and expose the full cycle frontier.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["cycle_memory_A<br/>ram:0x13f00"])
CALL_F1(["cycle_memory_B<br/>ram:0x14000"])
CALL_F2(["cycle_memory_C<br/>ram:0x14100"])
CALL_F3(["cycle_memory_caller<br/>ram:0x14200"])
CALL_F0 -->|O3 at ram:0x13f02 / direct| CALL_F1
CALL_F1 -->|O3 at ram:0x14002 / direct| CALL_F2
CALL_F2 -->|O3 at ram:0x14102 / direct| CALL_F0
CALL_F3 -->|O2 at ram:0x14201 / direct| CALL_F0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| cycle_memory_A | none | no | none |
| cycle_memory_B | none | no | none |
| cycle_memory_C | none | no | none |
| cycle_memory_caller | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| cycle_memory_A | ram:0x13f00 | 4 | 6 | 8 | 1 | 1 | yes |
| cycle_memory_B | ram:0x14000 | 4 | 6 | 8 | 1 | 1 | yes |
| cycle_memory_C | ram:0x14100 | 4 | 6 | 8 | 1 | 1 | yes |
| cycle_memory_caller | ram:0x14200 | 2 | 4 | 6 | 1 | 2 | yes |

## Query observations

- A -> B -> C -> A is one closed direct-call cycle with three base routes.
- Every return from B or C reaches A's exact 0xA1 overwrite before the root query completes.
- The exact root result includes caller entry memory 0x55 and A's 0xA1, but excludes 0xB2 and 0xC3.
- The unbounded activation chain remains an explicit Unknown with all three CALL operations in provenance.

## Function cycle_memory_A

Entry: ram:0x13f00; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
extern unsigned long long RCX;
extern unsigned int shared_slot;
void cycle_memory_B(void);
void cycle_memory_A(void) {
    if (RCX == 0U) return;
    cycle_memory_B();
    shared_slot = 0xA1U;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13f00 | 0 | INT_EQUAL | u_13f20:1 | RCX, 0x0:8 |
| ram:0x13f01 | 0 | CBRANCH | — | 0x13f05:8, u_13f20:1 |
| ram:0x13f02 | 0 | CALL | — | 0x14000:8 |
| ram:0x13f03 | 0 | STORE | — | 0x1:8, 0x7880:8, 0xa1:4 |
| ram:0x13f04 | 0 | RETURN | — | 0x0:8 |
| ram:0x13f05 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x13f00 … ram:0x13f01\nops=2"]
F0_B2["B2\nram:0x13f02 … ram:0x13f02\nops=1"]
F0_B3["B3\nram:0x13f03 … ram:0x13f04\nops=2"]
F0_B4["B4\nram:0x13f05 … ram:0x13f05\nops=1"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B4
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 unconditional / in-slot 0| F0_B3
class F0_ENTRY entryPoint;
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
F0_V2["V2 local entry\nRCX"]
class F0_V2 entryPoint;
F0_V3["V3 constant\n0x0:8\n0x0"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0x13f05:8\n0x13f05"]
class F0_V4 constantValue;
F0_V5["V5 constant\n0x14000:8\n0x14000"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x1:8\n0x1"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x7880:8\n0x7880"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0xa1:4\n0xa1"]
class F0_V8 constantValue;
F0_O1["O1 INT_EQUAL\nB1"]
F0_O2["O2 CBRANCH\nB1"]
F0_O3["O3 CALL\nB2"]
F0_O4["O4 STORE\nB3"]
class F0_O4 loadStoreOperation;
F0_O5["O5 RETURN\nB3"]
F0_O6["O6 RETURN\nB4"]
F0_V2 -->|input 0| F0_O1
F0_V3 -->|input 1| F0_O1
F0_V4 -->|input 0| F0_O2
F0_O1 -->|writes u_13f20:1 / input 1| F0_O2
F0_V5 -->|input 0| F0_O3
F0_V6 -->|input 0| F0_O4
F0_V7 -->|input 1| F0_O4
F0_V8 -->|input 2| F0_O4
F0_V3 -->|input 0| F0_O5
F0_V3 -->|input 0| F0_O6
F0_GM_ram_30848_4{{"GLOBAL ram [0x7880, 0x7884&#41;"}}
class F0_GM_ram_30848_4 globalMemory;
F0_O4 -->|STORE writes ram:0x7880 &#40;4 bytes&#41;| F0_GM_ram_30848_4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x13f00 + 0 | INT_EQUAL | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x13f01 + 0 | CBRANCH | V4, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x13f02 + 0 | CALL | V5 | — | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B3 | ram:0x13f03 + 0 | STORE | V6, V7, V8 | — | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B3 | ram:0x13f04 + 0 | RETURN | V3 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B4 | ram:0x13f05 + 0 | RETURN | V3 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_13f20:1 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x0:8 | — | 0x0 |  | yes |
| V4 | constant | 0x13f05:8 | — | 0x13f05 |  | yes |
| V5 | constant | 0x14000:8 | — | 0x14000 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x7880:8 | — | 0x7880 |  | yes |
| V8 | constant | 0xa1:4 | — | 0xa1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V2 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V1 | u_13f20:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| cycle_memory_A@ram:81664/g:1/call:81666:0 | 0 | O3 | V5 | 0x14000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O4 | STORE | V7 | V8 | 4 | none observed | yes |

## Function cycle_memory_B

Entry: ram:0x14000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
extern unsigned long long RCX;
extern unsigned int shared_slot;
void cycle_memory_C(void);
void cycle_memory_B(void) {
    if (RCX == 0U) return;
    cycle_memory_C();
    shared_slot = 0xB2U;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x14000 | 0 | INT_EQUAL | u_14020:1 | RCX, 0x0:8 |
| ram:0x14001 | 0 | CBRANCH | — | 0x14005:8, u_14020:1 |
| ram:0x14002 | 0 | CALL | — | 0x14100:8 |
| ram:0x14003 | 0 | STORE | — | 0x1:8, 0x7880:8, 0xb2:4 |
| ram:0x14004 | 0 | RETURN | — | 0x0:8 |
| ram:0x14005 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x14000 … ram:0x14001\nops=2"]
F1_B2["B2\nram:0x14002 … ram:0x14002\nops=1"]
F1_B3["B3\nram:0x14003 … ram:0x14004\nops=2"]
F1_B4["B4\nram:0x14005 … ram:0x14005\nops=1"]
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
F1_V4["V4 constant\n0x14005:8\n0x14005"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x14100:8\n0x14100"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x1:8\n0x1"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x7880:8\n0x7880"]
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
F1_O1 -->|writes u_14020:1 / input 1| F1_O2
F1_V5 -->|input 0| F1_O3
F1_V6 -->|input 0| F1_O4
F1_V7 -->|input 1| F1_O4
F1_V8 -->|input 2| F1_O4
F1_V3 -->|input 0| F1_O5
F1_V3 -->|input 0| F1_O6
F1_GM_ram_30848_4{{"GLOBAL ram [0x7880, 0x7884&#41;"}}
class F1_GM_ram_30848_4 globalMemory;
F1_O4 -->|STORE writes ram:0x7880 &#40;4 bytes&#41;| F1_GM_ram_30848_4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x14000 + 0 | INT_EQUAL | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x14001 + 0 | CBRANCH | V4, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x14002 + 0 | CALL | V5 | — | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B3 | ram:0x14003 + 0 | STORE | V6, V7, V8 | — | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B3 | ram:0x14004 + 0 | RETURN | V3 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B4 | ram:0x14005 + 0 | RETURN | V3 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_14020:1 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x0:8 | — | 0x0 |  | yes |
| V4 | constant | 0x14005:8 | — | 0x14005 |  | yes |
| V5 | constant | 0x14100:8 | — | 0x14100 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x7880:8 | — | 0x7880 |  | yes |
| V8 | constant | 0xb2:4 | — | 0xb2 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V2 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V1 | u_14020:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| cycle_memory_B@ram:81920/g:2/call:81922:0 | 0 | O3 | V5 | 0x14100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O4 | STORE | V7 | V8 | 4 | none observed | yes |

## Function cycle_memory_C

Entry: ram:0x14100; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
extern unsigned long long RCX;
extern unsigned int shared_slot;
void cycle_memory_A(void);
void cycle_memory_C(void) {
    if (RCX == 0U) return;
    cycle_memory_A();
    shared_slot = 0xC3U;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x14100 | 0 | INT_EQUAL | u_14120:1 | RCX, 0x0:8 |
| ram:0x14101 | 0 | CBRANCH | — | 0x14105:8, u_14120:1 |
| ram:0x14102 | 0 | CALL | — | 0x13f00:8 |
| ram:0x14103 | 0 | STORE | — | 0x1:8, 0x7880:8, 0xc3:4 |
| ram:0x14104 | 0 | RETURN | — | 0x0:8 |
| ram:0x14105 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x14100 … ram:0x14101\nops=2"]
F2_B2["B2\nram:0x14102 … ram:0x14102\nops=1"]
F2_B3["B3\nram:0x14103 … ram:0x14104\nops=2"]
F2_B4["B4\nram:0x14105 … ram:0x14105\nops=1"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 taken / in-slot 0| F2_B4
F2_B1 -->|e3 fallthrough / in-slot 0| F2_B2
F2_B2 -->|e4 unconditional / in-slot 0| F2_B3
class F2_ENTRY entryPoint;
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
F2_V2["V2 local entry\nRCX"]
class F2_V2 entryPoint;
F2_V3["V3 constant\n0x0:8\n0x0"]
class F2_V3 constantValue;
F2_V4["V4 constant\n0x14105:8\n0x14105"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0x13f00:8\n0x13f00"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x1:8\n0x1"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0x7880:8\n0x7880"]
class F2_V7 constantValue;
F2_V8["V8 constant\n0xc3:4\n0xc3"]
class F2_V8 constantValue;
F2_O1["O1 INT_EQUAL\nB1"]
F2_O2["O2 CBRANCH\nB1"]
F2_O3["O3 CALL\nB2"]
F2_O4["O4 STORE\nB3"]
class F2_O4 loadStoreOperation;
F2_O5["O5 RETURN\nB3"]
F2_O6["O6 RETURN\nB4"]
F2_V2 -->|input 0| F2_O1
F2_V3 -->|input 1| F2_O1
F2_V4 -->|input 0| F2_O2
F2_O1 -->|writes u_14120:1 / input 1| F2_O2
F2_V5 -->|input 0| F2_O3
F2_V6 -->|input 0| F2_O4
F2_V7 -->|input 1| F2_O4
F2_V8 -->|input 2| F2_O4
F2_V3 -->|input 0| F2_O5
F2_V3 -->|input 0| F2_O6
F2_GM_ram_30848_4{{"GLOBAL ram [0x7880, 0x7884&#41;"}}
class F2_GM_ram_30848_4 globalMemory;
F2_O4 -->|STORE writes ram:0x7880 &#40;4 bytes&#41;| F2_GM_ram_30848_4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x14100 + 0 | INT_EQUAL | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x14101 + 0 | CBRANCH | V4, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x14102 + 0 | CALL | V5 | — | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B3 | ram:0x14103 + 0 | STORE | V6, V7, V8 | — | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B3 | ram:0x14104 + 0 | RETURN | V3 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B4 | ram:0x14105 + 0 | RETURN | V3 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_14120:1 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x0:8 | — | 0x0 |  | yes |
| V4 | constant | 0x14105:8 | — | 0x14105 |  | yes |
| V5 | constant | 0x13f00:8 | — | 0x13f00 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x7880:8 | — | 0x7880 |  | yes |
| V8 | constant | 0xc3:4 | — | 0xc3 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V2 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V1 | u_14120:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| cycle_memory_C@ram:82176/g:3/call:82178:0 | 0 | O3 | V5 | 0x13f00 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O4 | STORE | V7 | V8 | 4 | none observed | yes |

## Function cycle_memory_caller

Entry: ram:0x14200; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
extern unsigned int shared_slot;
void cycle_memory_A(void);
void cycle_memory_caller(void) {
    shared_slot = 0x55U;
    cycle_memory_A();
    volatile unsigned int observed = shared_slot;
    (void)observed;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x14200 | 0 | STORE | — | 0x1:8, 0x7880:8, 0x55:4 |
| ram:0x14201 | 0 | CALL | — | 0x13f00:8 |
| ram:0x14202 | 0 | LOAD | post-call memory read | 0x1:8, 0x7880:8 |
| ram:0x14203 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0x14200 … ram:0x14201\nops=2"]
F3_B2["B2\nram:0x14202 … ram:0x14203\nops=2"]
F3_ENTRY -->|entry e1| F3_B1
F3_B1 -->|e2 unconditional / in-slot 0| F3_B2
class F3_ENTRY entryPoint;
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
F3_V1["V1 SSA output\npost-call memory read"]
F3_V2["V2 constant\n0x1:8\n0x1"]
class F3_V2 constantValue;
F3_V3["V3 constant\n0x7880:8\n0x7880"]
class F3_V3 constantValue;
F3_V4["V4 constant\n0x55:4\n0x55"]
class F3_V4 constantValue;
F3_V5["V5 constant\n0x13f00:8\n0x13f00"]
class F3_V5 constantValue;
F3_V6["V6 constant\n0x0:8\n0x0"]
class F3_V6 constantValue;
F3_O1["O1 STORE\nB1"]
class F3_O1 loadStoreOperation;
F3_O2["O2 CALL\nB1"]
F3_O3["O3 LOAD\nB2"]
class F3_O3 loadStoreOperation;
F3_O4["O4 RETURN\nB2"]
F3_V2 -->|input 0| F3_O1
F3_V3 -->|input 1| F3_O1
F3_V4 -->|input 2| F3_O1
F3_V5 -->|input 0| F3_O2
F3_V2 -->|input 0| F3_O3
F3_V3 -->|input 1| F3_O3
F3_O3 -->|writes post-call memory read| F3_V1
F3_V6 -->|input 0| F3_O4
F3_GM_ram_30848_4{{"GLOBAL ram [0x7880, 0x7884&#41;"}}
class F3_GM_ram_30848_4 globalMemory;
F3_O1 -->|STORE writes ram:0x7880 &#40;4 bytes&#41;| F3_GM_ram_30848_4
F3_GM_ram_30848_4 -->|LOAD reads ram:0x7880 &#40;4 bytes&#41;| F3_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x14200 + 0 | STORE | V2, V3, V4 | — | true | exact under CFG |
| O2 | B1 | ram:0x14201 + 0 | CALL | V5 | — | true | exact under CFG |
| O3 | B2 | ram:0x14202 + 0 | LOAD | V2, V3 | V1 | true | exact under CFG |
| O4 | B2 | ram:0x14203 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | post-call memory read | O3 | — |  | yes |
| V2 | constant | 0x1:8 | — | 0x1 |  | yes |
| V3 | constant | 0x7880:8 | — | 0x7880 |  | yes |
| V4 | constant | 0x55:4 | — | 0x55 |  | yes |
| V5 | constant | 0x13f00:8 | — | 0x13f00 |  | yes |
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
| cycle_memory_caller@ram:82432/g:4/call:82433:0 | 0 | O2 | V5 | 0x13f00 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | STORE | V3 | V4 | 4 | none observed | no |
| M2 | O3 | LOAD | V3 | V1 | 4 | M1 | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: GLOBAL MEMORY / ram:0x7880 / 4 bytes

#### Backward traversal

Completeness: **partial**; reason: `global_memory_order_unknown`; traversed states: **17**; nodes: **17**; edges: **16**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
GlobalMemory_ram_30848_4(("GLOBAL MEMORY / ram [0x7880, 0x7884&#41; / 4 bytes<br/>[TRAVERSAL ORIGIN]"))
class GlobalMemory_ram_30848_4 globalMemoryOrigin;
F0_V6(["cycle_memory_A / V6 constant<br/>0x1:8<br/>0x1"])
class F0_V6 constantValue;
F0_V7(["cycle_memory_A / V7 constant<br/>0x7880:8<br/>0x7880"])
class F0_V7 constantValue;
F0_V8(["cycle_memory_A / V8 constant<br/>0xa1:4<br/>0xa1"])
class F0_V8 constantValue;
F0_O4["cycle_memory_A / O4 STORE<br/>ram:0x13f03<br/>inputs 0x1:8, 0x7880:8, 0xa1:4"]
class F0_O4 loadStoreOperation;
F1_V6(["cycle_memory_B / V6 constant<br/>0x1:8<br/>0x1"])
class F1_V6 constantValue;
F1_V7(["cycle_memory_B / V7 constant<br/>0x7880:8<br/>0x7880"])
class F1_V7 constantValue;
F1_V8(["cycle_memory_B / V8 constant<br/>0xb2:4<br/>0xb2"])
class F1_V8 constantValue;
F1_O4["cycle_memory_B / O4 STORE<br/>ram:0x14003<br/>inputs 0x1:8, 0x7880:8, 0xb2:4"]
class F1_O4 loadStoreOperation;
F2_V6(["cycle_memory_C / V6 constant<br/>0x1:8<br/>0x1"])
class F2_V6 constantValue;
F2_V7(["cycle_memory_C / V7 constant<br/>0x7880:8<br/>0x7880"])
class F2_V7 constantValue;
F2_V8(["cycle_memory_C / V8 constant<br/>0xc3:4<br/>0xc3"])
class F2_V8 constantValue;
F2_O4["cycle_memory_C / O4 STORE<br/>ram:0x14103<br/>inputs 0x1:8, 0x7880:8, 0xc3:4"]
class F2_O4 loadStoreOperation;
F3_V2(["cycle_memory_caller / V2 constant<br/>0x1:8<br/>0x1"])
class F3_V2 constantValue;
F3_V3(["cycle_memory_caller / V3 constant<br/>0x7880:8<br/>0x7880"])
class F3_V3 constantValue;
F3_V4(["cycle_memory_caller / V4 constant<br/>0x55:4<br/>0x55"])
class F3_V4 constantValue;
F3_O1["cycle_memory_caller / O1 STORE<br/>ram:0x14200<br/>inputs 0x1:8, 0x7880:8, 0x55:4"]
class F3_O1 loadStoreOperation;
F0_O4 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F0_V6
F0_O4 -->|address / must / unknown&#40;global_memory_execution_context&#41;| F0_V7
F0_O4 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F0_V8
GlobalMemory_ram_30848_4 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x7880 &#40;4 bytes&#41;| F0_O4
F1_O4 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F1_V6
F1_O4 -->|address / must / unknown&#40;global_memory_execution_context&#41;| F1_V7
F1_O4 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F1_V8
GlobalMemory_ram_30848_4 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x7880 &#40;4 bytes&#41;| F1_O4
F2_O4 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F2_V6
F2_O4 -->|address / must / unknown&#40;global_memory_execution_context&#41;| F2_V7
F2_O4 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F2_V8
GlobalMemory_ram_30848_4 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x7880 &#40;4 bytes&#41;| F2_O4
F3_O1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F3_V2
F3_O1 -->|address / must / unknown&#40;global_memory_execution_context&#41;| F3_V3
F3_O1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F3_V4
GlobalMemory_ram_30848_4 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x7880 &#40;4 bytes&#41;| F3_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemoryOrigin fill:#cfe2f3,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
GlobalMemory_ram_30848_4_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: global_memory_order_unknown<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class GlobalMemory_ram_30848_4_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `global_memory_order_unknown`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
GlobalMemory_ram_30848_4(("GLOBAL MEMORY / ram [0x7880, 0x7884&#41; / 4 bytes<br/>[TRAVERSAL ORIGIN]"))
class GlobalMemory_ram_30848_4 globalMemoryOrigin;
F3_V1(["cycle_memory_caller / V1 SSA output<br/>post-call memory read<br/>def O3"])
F3_O3["cycle_memory_caller / O3 LOAD<br/>ram:0x14202<br/>writes post-call memory read<br/>inputs 0x1:8, 0x7880:8"]
class F3_O3 loadStoreOperation;
GlobalMemory_ram_30848_4 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x7880 &#40;4 bytes&#41;| F3_O3
F3_O3 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F3_V1
classDef globalMemoryOrigin fill:#cfe2f3,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
GlobalMemory_ram_30848_4_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: global_memory_order_unknown<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class GlobalMemory_ram_30848_4_FORWARD_FRONTIER_0 traversalFrontier;
```

