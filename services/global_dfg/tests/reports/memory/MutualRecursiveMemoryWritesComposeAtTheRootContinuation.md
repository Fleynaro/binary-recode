# Global DFG Integration Report: MutualRecursiveMemoryWritesComposeAtTheRootContinuation

The caller seeds a shared RAM slot with 0x77 and invokes A. A and B mutually recurse on unchanged RCX, each with a terminating RCX == 0 branch. B writes 0xB2 after its recursive call, then A writes 0xA1 after B returns. The exact SCC summary must retain the caller seed and A's final overwrite, exclude B's overwritten intermediate value, and report an Unknown frontier for unbounded recursion.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["mutual_memory_A<br/>ram:0x13c00"])
CALL_F1(["mutual_memory_B<br/>ram:0x13d00"])
CALL_F2(["mutual_memory_caller<br/>ram:0x13e00"])
CALL_F0 -->|O3 at ram:0x13c02 / direct| CALL_F1
CALL_F1 -->|O3 at ram:0x13d02 / direct| CALL_F0
CALL_F2 -->|O2 at ram:0x13e01 / direct| CALL_F0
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
| mutual_memory_A | none | no | none |
| mutual_memory_B | none | no | none |
| mutual_memory_caller | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| mutual_memory_A | ram:0x13c00 | 4 | 6 | 8 | 1 | 1 | yes |
| mutual_memory_B | ram:0x13d00 | 4 | 6 | 8 | 1 | 1 | yes |
| mutual_memory_caller | ram:0x13e00 | 2 | 4 | 6 | 1 | 2 | yes |

## Query observations

- A and B form one exact two-member recursive call SCC with one post-call overwrite per member.
- Either function can return its incoming memory through an independent RCX == 0 base route.
- A's final 0xA1 STORE overwrites B's intermediate 0xB2 value on every returning root-A recursive route.
- The incoming caller value 0x77 and root A value 0xA1 are concrete; 0xB2 is not a root-A result.
- An Unknown frontier is retained with both recursive CALL operations as its A -> B -> A witness.

## Function mutual_memory_A

Entry: ram:0x13c00; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void mutual_memory_A(void) {
    if (RCX == 0U) return;
    mutual_memory_B();
    shared_slot = 0xA1U;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13c00 | 0 | INT_EQUAL | u_13c20:1 | RCX, 0x0:8 |
| ram:0x13c01 | 0 | CBRANCH | — | 0x13c05:8, u_13c20:1 |
| ram:0x13c02 | 0 | CALL | — | 0x13d00:8 |
| ram:0x13c03 | 0 | STORE | — | 0x1:8, 0x7840:8, 0xa1:4 |
| ram:0x13c04 | 0 | RETURN | — | 0x0:8 |
| ram:0x13c05 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x13c00 … ram:0x13c01\nops=2"]
F0_B2["B2\nram:0x13c02 … ram:0x13c02\nops=1"]
F0_B3["B3\nram:0x13c03 … ram:0x13c04\nops=2"]
F0_B4["B4\nram:0x13c05 … ram:0x13c05\nops=1"]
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
F0_V4["V4 constant\n0x13c05:8\n0x13c05"]
class F0_V4 constantValue;
F0_V5["V5 constant\n0x13d00:8\n0x13d00"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x1:8\n0x1"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x7840:8\n0x7840"]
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
F0_O1 -->|writes u_13c20:1 / input 1| F0_O2
F0_V5 -->|input 0| F0_O3
F0_V6 -->|input 0| F0_O4
F0_V7 -->|input 1| F0_O4
F0_V8 -->|input 2| F0_O4
F0_V3 -->|input 0| F0_O5
F0_V3 -->|input 0| F0_O6
F0_GM_ram_30784_4{{"GLOBAL ram [0x7840, 0x7844&#41;"}}
class F0_GM_ram_30784_4 globalMemory;
F0_O4 -->|STORE writes ram:0x7840 &#40;4 bytes&#41;| F0_GM_ram_30784_4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x13c00 + 0 | INT_EQUAL | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x13c01 + 0 | CBRANCH | V4, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x13c02 + 0 | CALL | V5 | — | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B3 | ram:0x13c03 + 0 | STORE | V6, V7, V8 | — | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B3 | ram:0x13c04 + 0 | RETURN | V3 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B4 | ram:0x13c05 + 0 | RETURN | V3 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_13c20:1 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x0:8 | — | 0x0 |  | yes |
| V4 | constant | 0x13c05:8 | — | 0x13c05 |  | yes |
| V5 | constant | 0x13d00:8 | — | 0x13d00 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x7840:8 | — | 0x7840 |  | yes |
| V8 | constant | 0xa1:4 | — | 0xa1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V2 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V1 | u_13c20:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| mutual_memory_A@ram:80896/g:1/call:80898:0 | 0 | O3 | V5 | 0x13d00 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O4 | STORE | V7 | V8 | 4 | none observed | yes |

## Function mutual_memory_B

Entry: ram:0x13d00; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void mutual_memory_B(void) {
    if (RCX == 0U) return;
    mutual_memory_A();
    shared_slot = 0xB2U;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13d00 | 0 | INT_EQUAL | u_13d20:1 | RCX, 0x0:8 |
| ram:0x13d01 | 0 | CBRANCH | — | 0x13d05:8, u_13d20:1 |
| ram:0x13d02 | 0 | CALL | — | 0x13c00:8 |
| ram:0x13d03 | 0 | STORE | — | 0x1:8, 0x7840:8, 0xb2:4 |
| ram:0x13d04 | 0 | RETURN | — | 0x0:8 |
| ram:0x13d05 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x13d00 … ram:0x13d01\nops=2"]
F1_B2["B2\nram:0x13d02 … ram:0x13d02\nops=1"]
F1_B3["B3\nram:0x13d03 … ram:0x13d04\nops=2"]
F1_B4["B4\nram:0x13d05 … ram:0x13d05\nops=1"]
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
F1_V4["V4 constant\n0x13d05:8\n0x13d05"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x13c00:8\n0x13c00"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x1:8\n0x1"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x7840:8\n0x7840"]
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
F1_O1 -->|writes u_13d20:1 / input 1| F1_O2
F1_V5 -->|input 0| F1_O3
F1_V6 -->|input 0| F1_O4
F1_V7 -->|input 1| F1_O4
F1_V8 -->|input 2| F1_O4
F1_V3 -->|input 0| F1_O5
F1_V3 -->|input 0| F1_O6
F1_GM_ram_30784_4{{"GLOBAL ram [0x7840, 0x7844&#41;"}}
class F1_GM_ram_30784_4 globalMemory;
F1_O4 -->|STORE writes ram:0x7840 &#40;4 bytes&#41;| F1_GM_ram_30784_4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x13d00 + 0 | INT_EQUAL | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x13d01 + 0 | CBRANCH | V4, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x13d02 + 0 | CALL | V5 | — | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B3 | ram:0x13d03 + 0 | STORE | V6, V7, V8 | — | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B3 | ram:0x13d04 + 0 | RETURN | V3 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B4 | ram:0x13d05 + 0 | RETURN | V3 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_13d20:1 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x0:8 | — | 0x0 |  | yes |
| V4 | constant | 0x13d05:8 | — | 0x13d05 |  | yes |
| V5 | constant | 0x13c00:8 | — | 0x13c00 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x7840:8 | — | 0x7840 |  | yes |
| V8 | constant | 0xb2:4 | — | 0xb2 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V2 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V1 | u_13d20:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| mutual_memory_B@ram:81152/g:2/call:81154:0 | 0 | O3 | V5 | 0x13c00 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O4 | STORE | V7 | V8 | 4 | none observed | yes |

## Function mutual_memory_caller

Entry: ram:0x13e00; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void mutual_memory_A(void);
extern uint32_t shared_slot;
void mutual_memory_caller(void) {
    shared_slot = 0x77U;
    mutual_memory_A();
    volatile uint32_t observed = shared_slot;
    (void)observed;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13e00 | 0 | STORE | — | 0x1:8, 0x7840:8, 0x77:4 |
| ram:0x13e01 | 0 | CALL | — | 0x13c00:8 |
| ram:0x13e02 | 0 | LOAD | u_13e28:4 | 0x1:8, 0x7840:8 |
| ram:0x13e03 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x13e00 … ram:0x13e01\nops=2"]
F2_B2["B2\nram:0x13e02 … ram:0x13e03\nops=2"]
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
F2_V1["V1 SSA output\nu_13e28:4"]
F2_V2["V2 constant\n0x1:8\n0x1"]
class F2_V2 constantValue;
F2_V3["V3 constant\n0x7840:8\n0x7840"]
class F2_V3 constantValue;
F2_V4["V4 constant\n0x77:4\n0x77"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0x13c00:8\n0x13c00"]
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
F2_O3 -->|writes u_13e28:4| F2_V1
F2_V6 -->|input 0| F2_O4
F2_GM_ram_30784_4{{"GLOBAL ram [0x7840, 0x7844&#41;"}}
class F2_GM_ram_30784_4 globalMemory;
F2_O1 -->|STORE writes ram:0x7840 &#40;4 bytes&#41;| F2_GM_ram_30784_4
F2_GM_ram_30784_4 -->|LOAD reads ram:0x7840 &#40;4 bytes&#41;| F2_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x13e00 + 0 | STORE | V2, V3, V4 | — | true | exact under CFG |
| O2 | B1 | ram:0x13e01 + 0 | CALL | V5 | — | true | exact under CFG |
| O3 | B2 | ram:0x13e02 + 0 | LOAD | V2, V3 | V1 | true | exact under CFG |
| O4 | B2 | ram:0x13e03 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_13e28:4 | O3 | — |  | yes |
| V2 | constant | 0x1:8 | — | 0x1 |  | yes |
| V3 | constant | 0x7840:8 | — | 0x7840 |  | yes |
| V4 | constant | 0x77:4 | — | 0x77 |  | yes |
| V5 | constant | 0x13c00:8 | — | 0x13c00 |  | yes |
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
| mutual_memory_caller@ram:81408/g:3/call:81409:0 | 0 | O2 | V5 | 0x13c00 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | STORE | V3 | V4 | 4 | none observed | no |
| M2 | O3 | LOAD | V3 | V1 | 4 | M1 | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: GLOBAL MEMORY / ram:0x7840 / 4 bytes

#### Backward traversal

Completeness: **partial**; reason: `global_memory_order_unknown`; traversed states: **13**; nodes: **13**; edges: **12**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
GlobalMemory_ram_30784_4(("GLOBAL MEMORY / ram [0x7840, 0x7844&#41; / 4 bytes<br/>[TRAVERSAL ORIGIN]"))
class GlobalMemory_ram_30784_4 globalMemoryOrigin;
F0_V6(["mutual_memory_A / V6 constant<br/>0x1:8<br/>0x1"])
class F0_V6 constantValue;
F0_V7(["mutual_memory_A / V7 constant<br/>0x7840:8<br/>0x7840"])
class F0_V7 constantValue;
F0_V8(["mutual_memory_A / V8 constant<br/>0xa1:4<br/>0xa1"])
class F0_V8 constantValue;
F0_O4["mutual_memory_A / O4 STORE<br/>ram:0x13c03<br/>inputs 0x1:8, 0x7840:8, 0xa1:4"]
class F0_O4 loadStoreOperation;
F1_V6(["mutual_memory_B / V6 constant<br/>0x1:8<br/>0x1"])
class F1_V6 constantValue;
F1_V7(["mutual_memory_B / V7 constant<br/>0x7840:8<br/>0x7840"])
class F1_V7 constantValue;
F1_V8(["mutual_memory_B / V8 constant<br/>0xb2:4<br/>0xb2"])
class F1_V8 constantValue;
F1_O4["mutual_memory_B / O4 STORE<br/>ram:0x13d03<br/>inputs 0x1:8, 0x7840:8, 0xb2:4"]
class F1_O4 loadStoreOperation;
F2_V2(["mutual_memory_caller / V2 constant<br/>0x1:8<br/>0x1"])
class F2_V2 constantValue;
F2_V3(["mutual_memory_caller / V3 constant<br/>0x7840:8<br/>0x7840"])
class F2_V3 constantValue;
F2_V4(["mutual_memory_caller / V4 constant<br/>0x77:4<br/>0x77"])
class F2_V4 constantValue;
F2_O1["mutual_memory_caller / O1 STORE<br/>ram:0x13e00<br/>inputs 0x1:8, 0x7840:8, 0x77:4"]
class F2_O1 loadStoreOperation;
F0_O4 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F0_V6
F0_O4 -->|address / must / unknown&#40;global_memory_execution_context&#41;| F0_V7
F0_O4 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F0_V8
GlobalMemory_ram_30784_4 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x7840 &#40;4 bytes&#41;| F0_O4
F1_O4 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F1_V6
F1_O4 -->|address / must / unknown&#40;global_memory_execution_context&#41;| F1_V7
F1_O4 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F1_V8
GlobalMemory_ram_30784_4 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x7840 &#40;4 bytes&#41;| F1_O4
F2_O1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F2_V2
F2_O1 -->|address / must / unknown&#40;global_memory_execution_context&#41;| F2_V3
F2_O1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F2_V4
GlobalMemory_ram_30784_4 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x7840 &#40;4 bytes&#41;| F2_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemoryOrigin fill:#cfe2f3,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
GlobalMemory_ram_30784_4_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: global_memory_order_unknown<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class GlobalMemory_ram_30784_4_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `global_memory_order_unknown`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
GlobalMemory_ram_30784_4(("GLOBAL MEMORY / ram [0x7840, 0x7844&#41; / 4 bytes<br/>[TRAVERSAL ORIGIN]"))
class GlobalMemory_ram_30784_4 globalMemoryOrigin;
F2_V1(["mutual_memory_caller / V1 SSA output<br/>u_13e28:4<br/>def O3"])
F2_O3["mutual_memory_caller / O3 LOAD<br/>ram:0x13e02<br/>writes u_13e28:4<br/>inputs 0x1:8, 0x7840:8"]
class F2_O3 loadStoreOperation;
GlobalMemory_ram_30784_4 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x7840 &#40;4 bytes&#41;| F2_O3
F2_O3 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F2_V1
classDef globalMemoryOrigin fill:#cfe2f3,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
GlobalMemory_ram_30784_4_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: global_memory_order_unknown<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class GlobalMemory_ram_30784_4_FORWARD_FRONTIER_0 traversalFrontier;
```

