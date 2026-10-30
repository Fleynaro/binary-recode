# Global DFG Integration Report: WidenedTargetOverlayInvalidatesGroundedRecursiveReturnComponent

After a grounded A -> B -> C -> A return component has produced a complete summary, C's analysis-owned indirect target set is widened with a residual unknown alternative. The cached proof is specific to the earlier closed target epoch: a fresh query must expose Unknown again while retaining the three independently grounded base producers, and the raw recursive reference must agree on those concrete producers.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["overlay_cycle_caller<br/>ram:0x2f5300"])
CALL_F1(["overlay_cycle_A<br/>ram:0x2f5000"])
CALL_F2(["overlay_cycle_B<br/>ram:0x2f5100"])
CALL_F3(["overlay_cycle_C<br/>ram:0x2f5200"])
CALL_F0 -->|O1 at ram:0x2f5300 / direct| CALL_F1
CALL_F1 -->|O3 at ram:0x2f5002 / listed candidate| CALL_F2
CALL_F2 -->|O3 at ram:0x2f5102 / listed candidate| CALL_F3
CALL_F3 -->|O3 at ram:0x2f5202 / listed candidate| CALL_F1
CALL_UNKNOWN_F3_C0{{"Residual target/effect unknown"}}
CALL_F3 -.->|O3 at ram:0x2f5202 / residual unknown| CALL_UNKNOWN_F3_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_UNKNOWN_F3_C0 unresolvedTarget;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| overlay_cycle_caller | none | no | none |
| overlay_cycle_A | none | no | none |
| overlay_cycle_B | none | no | none |
| overlay_cycle_C | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| overlay_cycle_caller | ram:0x2f5300 | 2 | 3 | 4 | 1 | 0 | yes |
| overlay_cycle_A | ram:0x2f5000 | 4 | 6 | 7 | 1 | 0 | yes |
| overlay_cycle_B | ram:0x2f5100 | 4 | 6 | 7 | 1 | 0 | yes |
| overlay_cycle_C | ram:0x2f5200 | 4 | 6 | 7 | 1 | 0 | yes |

## Query observations

- The closed target snapshot previously certified one grounded A -> B -> C -> A component with three finite base producers.
- The next target snapshot keeps C -> A and adds a residual unknown target without changing any local graph body.
- The new query advances to that target epoch, restores an explicit Unknown alternative, and preserves all three finite producers.
- The raw recursive-reference resolver and generated SCC result agree on the concrete producer set under the widened target view.

## Function overlay_cycle_caller

Entry: ram:0x2f5300; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t overlay_cycle_A(uint64_t value);
uint64_t overlay_cycle_caller(void) {
    uint64_t result = overlay_cycle_A(unknown_input);
    return result;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f5300 | 0 | CALL | — | 0x2f5000:8 |
| ram:0x2f5301 | 0 | COPY | u_40:8 | RAX |
| ram:0x2f5302 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x2f5300 … ram:0x2f5300\nops=1"]
F0_B2["B2\nram:0x2f5301 … ram:0x2f5302\nops=2"]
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
F0_V1["V1 call effect\nRAX"]
F0_V2["V2 SSA output\nu_40:8"]
F0_V3["V3 constant\n0x2f5000:8\n0x2f5000"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0x0:8\n0x0"]
class F0_V4 constantValue;
F0_O1["O1 CALL\nB1"]
F0_O2["O2 COPY\nB2"]
F0_O3["O3 RETURN\nB2"]
F0_V3 -->|input 0| F0_O1
F0_V1 -->|input 0| F0_O2
F0_O2 -->|writes u_40:8| F0_V2
F0_V4 -->|input 0| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f5300 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f5301 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x2f5302 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_40:8 | O2 | — |  | yes |
| V3 | constant | 0x2f5000:8 | — | 0x2f5000 |  | yes |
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
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| overlay_cycle_caller@ram:3101440/g:4/call:3101440:0 | 0 | O1 | V3 | 0x2f5000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function overlay_cycle_A

Entry: ram:0x2f5000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t overlay_cycle_B(uint64_t value);
uint64_t overlay_cycle_A(uint64_t value) {
    if (value == 0U) return UINT64_C(0xa1);
    return overlay_cycle_B(value);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f5000 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2f5001 | 0 | CBRANCH | — | 0x2f5004:8, u_20:1 |
| ram:0x2f5002 | 0 | CALLIND | — | register:0x50:8 |
| ram:0x2f5003 | 0 | RETURN | — | 0x0:8 |
| ram:0x2f5004 | 0 | COPY | RAX | 0xa1:8 |
| ram:0x2f5005 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x2f5000 … ram:0x2f5001\nops=2"]
F1_B2["B2\nram:0x2f5002 … ram:0x2f5002\nops=1"]
F1_B3["B3\nram:0x2f5003 … ram:0x2f5003\nops=1"]
F1_B4["B4\nram:0x2f5004 … ram:0x2f5005\nops=2"]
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
F1_V2["V2 SSA output\nRAX"]
F1_V3["V3 local entry\nRCX"]
class F1_V3 entryPoint;
F1_V4["V4 constant\n0x0:8\n0x0"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x2f5004:8\n0x2f5004"]
class F1_V5 constantValue;
F1_V6["V6 local entry\nregister:0x50:8"]
class F1_V6 entryPoint;
F1_V7["V7 constant\n0xa1:8\n0xa1"]
class F1_V7 constantValue;
F1_O1["O1 INT_EQUAL\nB1"]
F1_O2["O2 CBRANCH\nB1"]
F1_O3["O3 CALLIND\nB2"]
F1_O4["O4 RETURN\nB3"]
F1_O5["O5 COPY\nB4"]
F1_O6["O6 RETURN\nB4"]
F1_V3 -->|input 0| F1_O1
F1_V4 -->|input 1| F1_O1
F1_V5 -->|input 0| F1_O2
F1_O1 -->|writes u_20:1 / input 1| F1_O2
F1_V6 -->|input 0| F1_O3
F1_V4 -->|input 0| F1_O4
F1_V7 -->|input 0| F1_O5
F1_O5 -->|writes RAX| F1_V2
F1_V4 -->|input 0| F1_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f5000 + 0 | INT_EQUAL | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x2f5001 + 0 | CBRANCH | V5, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f5002 + 0 | CALLIND | V6 | — | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B3 | ram:0x2f5003 + 0 | RETURN | V4 | — | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B4 | ram:0x2f5004 + 0 | COPY | V7 | V2 | (true && RCX == 0x0:8) | exact under CFG |
| O6 | B4 | ram:0x2f5005 + 0 | RETURN | V4 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_20:1 | O1 | — |  | yes |
| V2 | SSA output | RAX | O5 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
| V5 | constant | 0x2f5004:8 | — | 0x2f5004 |  | yes |
| V6 | local entry | register:0x50:8 | — | — |  | yes |
| V7 | constant | 0xa1:8 | — | 0xa1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V1 | u_20:1 |
| unnamed register slice (register offset 0x50, 8 bytes) | O3 CALLIND input[0] | V6 | unnamed register slice (register offset 0x50, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| unnamed register slice (register offset 0x50, 8 bytes) | may read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| overlay_cycle_A@ram:3100672/g:1/call:3100674:0 | 1 | O3 | V6 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function overlay_cycle_B

Entry: ram:0x2f5100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t overlay_cycle_C(uint64_t value);
uint64_t overlay_cycle_B(uint64_t value) {
    if (value == 0U) return UINT64_C(0xb2);
    return overlay_cycle_C(value);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f5100 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2f5101 | 0 | CBRANCH | — | 0x2f5104:8, u_20:1 |
| ram:0x2f5102 | 0 | CALLIND | — | register:0x50:8 |
| ram:0x2f5103 | 0 | RETURN | — | 0x0:8 |
| ram:0x2f5104 | 0 | COPY | RAX | 0xb2:8 |
| ram:0x2f5105 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x2f5100 … ram:0x2f5101\nops=2"]
F2_B2["B2\nram:0x2f5102 … ram:0x2f5102\nops=1"]
F2_B3["B3\nram:0x2f5103 … ram:0x2f5103\nops=1"]
F2_B4["B4\nram:0x2f5104 … ram:0x2f5105\nops=2"]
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
F2_V2["V2 SSA output\nRAX"]
F2_V3["V3 local entry\nRCX"]
class F2_V3 entryPoint;
F2_V4["V4 constant\n0x0:8\n0x0"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0x2f5104:8\n0x2f5104"]
class F2_V5 constantValue;
F2_V6["V6 local entry\nregister:0x50:8"]
class F2_V6 entryPoint;
F2_V7["V7 constant\n0xb2:8\n0xb2"]
class F2_V7 constantValue;
F2_O1["O1 INT_EQUAL\nB1"]
F2_O2["O2 CBRANCH\nB1"]
F2_O3["O3 CALLIND\nB2"]
F2_O4["O4 RETURN\nB3"]
F2_O5["O5 COPY\nB4"]
F2_O6["O6 RETURN\nB4"]
F2_V3 -->|input 0| F2_O1
F2_V4 -->|input 1| F2_O1
F2_V5 -->|input 0| F2_O2
F2_O1 -->|writes u_20:1 / input 1| F2_O2
F2_V6 -->|input 0| F2_O3
F2_V4 -->|input 0| F2_O4
F2_V7 -->|input 0| F2_O5
F2_O5 -->|writes RAX| F2_V2
F2_V4 -->|input 0| F2_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f5100 + 0 | INT_EQUAL | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x2f5101 + 0 | CBRANCH | V5, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f5102 + 0 | CALLIND | V6 | — | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B3 | ram:0x2f5103 + 0 | RETURN | V4 | — | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B4 | ram:0x2f5104 + 0 | COPY | V7 | V2 | (true && RCX == 0x0:8) | exact under CFG |
| O6 | B4 | ram:0x2f5105 + 0 | RETURN | V4 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_20:1 | O1 | — |  | yes |
| V2 | SSA output | RAX | O5 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
| V5 | constant | 0x2f5104:8 | — | 0x2f5104 |  | yes |
| V6 | local entry | register:0x50:8 | — | — |  | yes |
| V7 | constant | 0xb2:8 | — | 0xb2 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V1 | u_20:1 |
| unnamed register slice (register offset 0x50, 8 bytes) | O3 CALLIND input[0] | V6 | unnamed register slice (register offset 0x50, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| unnamed register slice (register offset 0x50, 8 bytes) | may read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| overlay_cycle_B@ram:3100928/g:2/call:3100930:0 | 1 | O3 | V6 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function overlay_cycle_C

Entry: ram:0x2f5200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t overlay_cycle_A(uint64_t value);
uint64_t overlay_cycle_C(uint64_t value) {
    if (value == 0U) return UINT64_C(0xc3);
    return overlay_cycle_A(value);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f5200 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2f5201 | 0 | CBRANCH | — | 0x2f5204:8, u_20:1 |
| ram:0x2f5202 | 0 | CALLIND | — | register:0x50:8 |
| ram:0x2f5203 | 0 | RETURN | — | 0x0:8 |
| ram:0x2f5204 | 0 | COPY | RAX | 0xc3:8 |
| ram:0x2f5205 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0x2f5200 … ram:0x2f5201\nops=2"]
F3_B2["B2\nram:0x2f5202 … ram:0x2f5202\nops=1"]
F3_B3["B3\nram:0x2f5203 … ram:0x2f5203\nops=1"]
F3_B4["B4\nram:0x2f5204 … ram:0x2f5205\nops=2"]
F3_ENTRY -->|entry e1| F3_B1
F3_B1 -->|e2 taken / in-slot 0| F3_B4
F3_B1 -->|e3 fallthrough / in-slot 0| F3_B2
F3_B2 -->|e4 unconditional / in-slot 0| F3_B3
class F3_ENTRY entryPoint;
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
F3_V2["V2 SSA output\nRAX"]
F3_V3["V3 local entry\nRCX"]
class F3_V3 entryPoint;
F3_V4["V4 constant\n0x0:8\n0x0"]
class F3_V4 constantValue;
F3_V5["V5 constant\n0x2f5204:8\n0x2f5204"]
class F3_V5 constantValue;
F3_V6["V6 local entry\nregister:0x50:8"]
class F3_V6 entryPoint;
F3_V7["V7 constant\n0xc3:8\n0xc3"]
class F3_V7 constantValue;
F3_O1["O1 INT_EQUAL\nB1"]
F3_O2["O2 CBRANCH\nB1"]
F3_O3["O3 CALLIND\nB2"]
F3_O4["O4 RETURN\nB3"]
F3_O5["O5 COPY\nB4"]
F3_O6["O6 RETURN\nB4"]
F3_V3 -->|input 0| F3_O1
F3_V4 -->|input 1| F3_O1
F3_V5 -->|input 0| F3_O2
F3_O1 -->|writes u_20:1 / input 1| F3_O2
F3_V6 -->|input 0| F3_O3
F3_V4 -->|input 0| F3_O4
F3_V7 -->|input 0| F3_O5
F3_O5 -->|writes RAX| F3_V2
F3_V4 -->|input 0| F3_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f5200 + 0 | INT_EQUAL | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x2f5201 + 0 | CBRANCH | V5, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f5202 + 0 | CALLIND | V6 | — | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B3 | ram:0x2f5203 + 0 | RETURN | V4 | — | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B4 | ram:0x2f5204 + 0 | COPY | V7 | V2 | (true && RCX == 0x0:8) | exact under CFG |
| O6 | B4 | ram:0x2f5205 + 0 | RETURN | V4 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_20:1 | O1 | — |  | yes |
| V2 | SSA output | RAX | O5 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
| V5 | constant | 0x2f5204:8 | — | 0x2f5204 |  | yes |
| V6 | local entry | register:0x50:8 | — | — |  | yes |
| V7 | constant | 0xc3:8 | — | 0xc3 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V1 | u_20:1 |
| unnamed register slice (register offset 0x50, 8 bytes) | O3 CALLIND input[0] | V6 | unnamed register slice (register offset 0x50, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| unnamed register slice (register offset 0x50, 8 bytes) | may read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| overlay_cycle_C@ram:3101184/g:3/call:3101186:0 | 1 | O3 | V6 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: overlay_cycle_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **partial**; reason: `residual_unknown_call_target`; traversed states: **13**; nodes: **13**; edges: **17**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V2(["overlay_cycle_A / V2 SSA output<br/>RAX<br/>def O5"])
F1_V7(["overlay_cycle_A / V7 constant<br/>0xa1:8<br/>0xa1"])
class F1_V7 constantValue;
F1_O3["overlay_cycle_A / O3 CALLIND<br/>ram:0x2f5002<br/>inputs register:0x50:8"]
F1_O5["overlay_cycle_A / O5 COPY<br/>ram:0x2f5004<br/>writes RAX<br/>inputs 0xa1:8"]
F2_V2(["overlay_cycle_B / V2 SSA output<br/>RAX<br/>def O5"])
F2_V7(["overlay_cycle_B / V7 constant<br/>0xb2:8<br/>0xb2"])
class F2_V7 constantValue;
F2_O3["overlay_cycle_B / O3 CALLIND<br/>ram:0x2f5102<br/>inputs register:0x50:8"]
F2_O5["overlay_cycle_B / O5 COPY<br/>ram:0x2f5104<br/>writes RAX<br/>inputs 0xb2:8"]
F3_V2(["overlay_cycle_C / V2 SSA output<br/>RAX<br/>def O5"])
F3_V7(["overlay_cycle_C / V7 constant<br/>0xc3:8<br/>0xc3"])
class F3_V7 constantValue;
F3_O5["overlay_cycle_C / O5 COPY<br/>ram:0x2f5204<br/>writes RAX<br/>inputs 0xc3:8"]
F0_V1(("overlay_cycle_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_O1["overlay_cycle_caller / O1 CALL<br/>ram:0x2f5300<br/>inputs 0x2f5000:8"]
F3_O3["overlay_cycle_C / O3 CALLIND<br/>ram:0x2f5202<br/>inputs register:0x50:8"]
F0_V1 -.->|call effect / return state / may / &#40;target&#40;overlay_cycle_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;overlay_cycle_B@ram:3100928&#41; &amp;&amp; target&#40;overlay_cycle_C@ram:3101184&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain overlay_cycle_caller@ram:3101440/g:4/call:3101440:0| F1_V2
F0_V1 -.->|call effect / return state / may / &#40;target&#40;overlay_cycle_A@ram:3100672&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain overlay_cycle_caller@ram:3101440/g:4/call:3101440:0| F1_V2
F1_O5 -->|value / def-use / must / &#40;target&#40;overlay_cycle_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;overlay_cycle_B@ram:3100928&#41; &amp;&amp; target&#40;overlay_cycle_C@ram:3101184&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain overlay_cycle_caller@ram:3101440/g:4/call:3101440:0| F1_V7
F1_O5 -->|value / def-use / must / &#40;target&#40;overlay_cycle_A@ram:3100672&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain overlay_cycle_caller@ram:3101440/g:4/call:3101440:0| F1_V7
F0_O1 -.->|call effect / return state / may / &#40;target&#40;overlay_cycle_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;overlay_cycle_B@ram:3100928&#41; &amp;&amp; register:8:8 == 0x0:8&#41;| F1_O3
F0_O1 -.->|call effect / return state / may / &#40;target&#40;overlay_cycle_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;overlay_cycle_B@ram:3100928&#41; &amp;&amp; target&#40;overlay_cycle_C@ram:3101184&#41; &amp;&amp; register:8:8 == 0x0:8&#41;| F1_O3
F1_V2 -->|value / def-use / must / &#40;target&#40;overlay_cycle_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;overlay_cycle_B@ram:3100928&#41; &amp;&amp; target&#40;overlay_cycle_C@ram:3101184&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain overlay_cycle_caller@ram:3101440/g:4/call:3101440:0| F1_O5
F1_V2 -->|value / def-use / must / &#40;target&#40;overlay_cycle_A@ram:3100672&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain overlay_cycle_caller@ram:3101440/g:4/call:3101440:0| F1_O5
F1_O3 -.->|call effect / return state / may / &#40;target&#40;overlay_cycle_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;overlay_cycle_B@ram:3100928&#41; &amp;&amp; register:8:8 == 0x0:8&#41;| F2_V2
F2_O5 -->|value / def-use / must / &#40;target&#40;overlay_cycle_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;overlay_cycle_B@ram:3100928&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain overlay_cycle_caller@ram:3101440/g:4/call:3101440:0 -&gt; overlay_cycle_A@ram:3100672/g:1/call:3100674:0| F2_V7
F1_O3 -.->|call effect / return state / may / &#40;target&#40;overlay_cycle_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;overlay_cycle_B@ram:3100928&#41; &amp;&amp; target&#40;overlay_cycle_C@ram:3101184&#41; &amp;&amp; register:8:8 == 0x0:8&#41;| F2_O3
F2_V2 -->|value / def-use / must / &#40;target&#40;overlay_cycle_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;overlay_cycle_B@ram:3100928&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain overlay_cycle_caller@ram:3101440/g:4/call:3101440:0 -&gt; overlay_cycle_A@ram:3100672/g:1/call:3100674:0| F2_O5
F2_O3 -.->|call effect / return state / may / &#40;target&#40;overlay_cycle_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;overlay_cycle_B@ram:3100928&#41; &amp;&amp; target&#40;overlay_cycle_C@ram:3101184&#41; &amp;&amp; register:8:8 == 0x0:8&#41;| F3_V2
F3_O5 -->|value / def-use / must / &#40;target&#40;overlay_cycle_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;overlay_cycle_B@ram:3100928&#41; &amp;&amp; target&#40;overlay_cycle_C@ram:3101184&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain overlay_cycle_caller@ram:3101440/g:4/call:3101440:0 -&gt; overlay_cycle_A@ram:3100672/g:1/call:3100674:0 -&gt; overlay_cycle_B@ram:3100928/g:2/call:3100930:0| F3_V7
F3_V2 -->|value / def-use / must / &#40;target&#40;overlay_cycle_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;overlay_cycle_B@ram:3100928&#41; &amp;&amp; target&#40;overlay_cycle_C@ram:3101184&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain overlay_cycle_caller@ram:3101440/g:4/call:3101440:0 -&gt; overlay_cycle_A@ram:3100672/g:1/call:3100674:0 -&gt; overlay_cycle_B@ram:3100928/g:2/call:3100930:0| F3_O5
F0_V1 -.->|call effect / return state / may / &#40;target&#40;overlay_cycle_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;overlay_cycle_B@ram:3100928&#41; &amp;&amp; register:8:8 == 0x0:8&#41;| F0_O1
F0_V1 -.->|call effect / return state / may / &#40;target&#40;overlay_cycle_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;overlay_cycle_B@ram:3100928&#41; &amp;&amp; target&#40;overlay_cycle_C@ram:3101184&#41; &amp;&amp; register:8:8 == 0x0:8&#41;| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: residual_call_target<br/>node: overlay_cycle_C / O3 CALLIND<br/>ram:0x2f5202<br/>inputs register:0x50:8<br/>guard: &#40;target&#40;overlay_cycle_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8&#41;<br/>call chain: overlay_cycle_caller@ram:3101440/g:4/call:3101440:0<br/>certainty: unknown"}}
F3_O3 -.->|incomplete frontier| F0_V1_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("overlay_cycle_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["overlay_cycle_caller / V2 SSA output<br/>u_40:8<br/>def O2"])
F0_O2["overlay_cycle_caller / O2 COPY<br/>ram:0x2f5301<br/>writes u_40:8<br/>inputs RAX"]
F0_V1 -->|value / def-use / must| F0_O2
F0_O2 -->|value / def-use / must| F0_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
