# Global DFG Integration Report: OverlappingSubregisterWritesThroughLoopJoins

Two branches write overlapping pieces of an eight-byte register before a loop-carried whole-register read and five-byte SUBPIECE.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["partial_register_feedback<br/>ram:0x8400"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| partial_register_feedback | fixture_explicit_preserving_register_slices | no | accumulator bytes 2 through 5 -> accumulator (preserve other bits); accumulator bytes 1 through 2 -> accumulator (preserve other bits) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| partial_register_feedback | ram:0x8400 | 7 | 19 | 39 | 0 | 0 | yes |

## Query observations

- The fixture adapts AdvancedOverlappingSubregisterWritesThroughLoopJoins from services/decompiler/tests/decompiler_integration_tests.cppm.
- The report applies two explicit preserve-unwritten-bits rules and keeps their alternatives on the join PHI; no other register mapping is inferred.

## Function partial_register_feedback

Entry: ram:0x8400; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t partial_register_feedback(uint64_t initial_accumulator, uint32_t initial_count,
                                  uint16_t narrow_replacement, uint32_t wide_replacement) {
    uint64_t accumulator = initial_accumulator;
    uint32_t count = initial_count;

    // The loop snapshots the full register before selecting one of two overlapping byte-range writes.
    while (count != 0U) {
        uint64_t snapshot = accumulator;
        if ((count & 1U) != 0U) {
            // This input supplies the two bytes written at accumulator offset one; its register alias is kept
            // separate from the destination subregister so the report does not imply storage identity.
            const uint64_t mask = UINT64_C(0xffff) << 8U;
            accumulator = (accumulator & ~mask) | ((uint64_t)narrow_replacement << 8U);
        } else {
            // Model the four-byte write at byte offset two with the same preserve-unwritten-bits contract.
            const uint64_t mask = UINT64_C(0xffffffff) << 16U;
            accumulator = (accumulator & ~mask) | ((uint64_t)wide_replacement << 16U);
        }

        // The low-P-code loop shifts, mixes with the prior snapshot, and decrements its induction value.
        accumulator = (accumulator >> 1U) ^ snapshot;
        --count;
    }

    // SUBPIECE extracts five bytes beginning at byte one, then zero-extends them to the return width.
    return (accumulator >> 8U) & UINT64_C(0xffffffffff);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x8400 | 0 | COPY | accumulator | initial_accumulator |
| ram:0x8401 | 0 | COPY | count | initial_count |
| ram:0x8402 | 0 | BRANCH | — | 0x8403:8 |
| ram:0x8403 | 0 | INT_EQUAL | condition | count, 0x0:4 |
| ram:0x8404 | 0 | CBRANCH | — | 0x8410:8, condition |
| ram:0x8405 | 0 | COPY | snapshot | accumulator |
| ram:0x8406 | 0 | INT_AND | mask | count, 0x1:4 |
| ram:0x8407 | 0 | INT_NOTEQUAL | condition | mask, 0x0:4 |
| ram:0x8408 | 0 | CBRANCH | — | 0x840b:8, condition |
| ram:0x8409 | 0 | COPY | accumulator bytes 2 through 5 | wide_replacement |
| ram:0x840a | 0 | BRANCH | — | 0x840c:8 |
| ram:0x840b | 0 | COPY | accumulator bytes 1 through 2 | narrow_replacement |
| ram:0x840c | 0 | INT_RIGHT | mask | accumulator, 0x1:4 |
| ram:0x840d | 0 | INT_XOR | accumulator | mask, snapshot |
| ram:0x840e | 0 | INT_SUB | count | count, 0x1:4 |
| ram:0x840f | 0 | BRANCH | — | 0x8403:8 |
| ram:0x8410 | 0 | SUBPIECE | u_20:5 | accumulator, 0x1:4 |
| ram:0x8411 | 0 | INT_ZEXT | return_value | u_20:5 |
| ram:0x8412 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x8400 … ram:0x8402\nops=3"]
F0_B2["B2\nram:0x8403 … ram:0x8404\nops=2\nloop header"]
F0_B3["B3\nram:0x8405 … ram:0x8408\nops=4"]
F0_B4["B4\nram:0x8409 … ram:0x840a\nops=2"]
F0_B5["B5\nram:0x840b … ram:0x840b\nops=1"]
F0_B6["B6\nram:0x840c … ram:0x840f\nops=4"]
F0_B7["B7\nram:0x8410 … ram:0x8412\nops=3"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 unconditional / in-slot 0| F0_B2
F0_B2 -->|e3 taken / in-slot 0| F0_B7
F0_B2 -->|e4 fallthrough / in-slot 0| F0_B3
F0_B3 -->|e5 taken / in-slot 0| F0_B5
F0_B3 -->|e6 fallthrough / in-slot 0| F0_B4
F0_B4 -->|e7 unconditional / in-slot 0| F0_B6
F0_B5 -->|e8 unconditional / in-slot 1| F0_B6
F0_B6 -->|e9 unconditional / in-slot 1| F0_B2
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B2 | 0 | unconditional | true | no |
| e3 | B2 | 0 | B7 | 0 | taken | value:v17[count] == 0x0:4 | no |
| e4 | B2 | 1 | B3 | 0 | fallthrough | value:v17[count] != 0x0:4 | no |
| e5 | B3 | 0 | B5 | 0 | taken | value:v5[mask] != 0x0:4 | no |
| e6 | B3 | 1 | B4 | 0 | fallthrough | value:v5[mask] == 0x0:4 | no |
| e7 | B4 | 0 | B6 | 0 | unconditional | true | no |
| e8 | B5 | 0 | B6 | 1 | unconditional | true | no |
| e9 | B6 | 0 | B2 | 1 | unconditional | true | yes |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V13["V13 SSA output\nreturn_value"]
F0_V14["V14 local entry\ninitial_accumulator"]
class F0_V14 entryPoint;
F0_V15["V15 local entry\ninitial_count"]
class F0_V15 entryPoint;
F0_V16["V16 constant\n0x8403:8\n0x8403"]
class F0_V16 constantValue;
F0_V17["V17 PHI\ncount"]
F0_V18["V18 constant\n0x0:4\n0x0"]
class F0_V18 constantValue;
F0_V19["V19 constant\n0x8410:8\n0x8410"]
class F0_V19 constantValue;
F0_V20["V20 PHI\naccumulator"]
F0_V21["V21 constant\n0x1:4\n0x1"]
class F0_V21 constantValue;
F0_V22["V22 constant\n0x840b:8\n0x840b"]
class F0_V22 constantValue;
F0_V23["V23 PHI\nwide_replacement"]
F0_V24["V24 local entry\nwide_replacement"]
class F0_V24 entryPoint;
F0_V25["V25 PHI\nwide_replacement"]
F0_V26["V26 PHI\nwide_replacement"]
F0_V27["V27 PHI\nwide_replacement"]
F0_V28["V28 constant\n0x840c:8\n0x840c"]
class F0_V28 constantValue;
F0_V29["V29 PHI\nnarrow_replacement"]
F0_V30["V30 local entry\nnarrow_replacement"]
class F0_V30 entryPoint;
F0_V31["V31 PHI\nnarrow_replacement"]
F0_V32["V32 PHI\nnarrow_replacement"]
F0_V33["V33 PHI\nnarrow_replacement"]
F0_V34["V34 PHI\naccumulator"]
F0_V35["V35 register composition\naccumulator"]
F0_V36["V36 register composition\naccumulator"]
F0_V37["V37 PHI\nsnapshot"]
F0_V38["V38 PHI\ncount"]
F0_V39["V39 constant\n0x0:8\n0x0"]
class F0_V39 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 COPY\nB1"]
F0_O3["O3 BRANCH\nB1"]
F0_O4["O4 INT_EQUAL\nB2"]
F0_O5["O5 CBRANCH\nB2"]
F0_O6["O6 COPY\nB3"]
F0_O7["O7 INT_AND\nB3"]
F0_O8["O8 INT_NOTEQUAL\nB3"]
F0_O9["O9 CBRANCH\nB3"]
F0_O10["O10 COPY\nB4"]
F0_O11["O11 BRANCH\nB4"]
F0_O12["O12 COPY\nB5"]
F0_O13["O13 INT_RIGHT\nB6"]
F0_O14["O14 INT_XOR\nB6"]
F0_O15["O15 INT_SUB\nB6"]
F0_O16["O16 BRANCH\nB6"]
F0_O17["O17 SUBPIECE\nB7"]
F0_O18["O18 INT_ZEXT\nB7"]
F0_O19["O19 RETURN\nB7"]
F0_V14 -->|input 0| F0_O1
F0_V15 -->|input 0| F0_O2
F0_V16 -->|input 0| F0_O3
F0_V17 -->|input 0| F0_O4
F0_V18 -->|input 1| F0_O4
F0_V19 -->|input 0| F0_O5
F0_O4 -->|writes condition / input 1| F0_O5
F0_V20 -->|input 0| F0_O6
F0_V17 -->|input 0| F0_O7
F0_V21 -->|input 1| F0_O7
F0_O7 -->|writes mask / input 0| F0_O8
F0_V18 -->|input 1| F0_O8
F0_V22 -->|input 0| F0_O9
F0_O8 -->|writes condition / input 1| F0_O9
F0_V26 -->|input 0| F0_O10
F0_V28 -->|input 0| F0_O11
F0_V33 -->|input 0| F0_O12
F0_V34 -->|input 0| F0_O13
F0_V21 -->|input 1| F0_O13
F0_O13 -->|writes mask / input 0| F0_O14
F0_V37 -->|input 1| F0_O14
F0_V38 -->|input 0| F0_O15
F0_V21 -->|input 1| F0_O15
F0_V16 -->|input 0| F0_O16
F0_V20 -->|input 0| F0_O17
F0_V21 -->|input 1| F0_O17
F0_O17 -->|writes u_20:5 / input 0| F0_O18
F0_O18 -->|writes return_value| F0_V13
F0_V39 -->|input 0| F0_O19
F0_O2 -->|writes count / phi e2 slot 0| F0_V17
F0_O15 -->|writes count / phi e9 slot 1| F0_V17
F0_O1 -->|writes accumulator / phi e2 slot 0| F0_V20
F0_O14 -->|writes accumulator / phi e9 slot 1| F0_V20
F0_V24 -->|phi e2 slot 0| F0_V23
F0_V25 -->|phi e9 slot 1| F0_V23
F0_V26 -->|phi e7 slot 0| F0_V25
F0_V27 -->|phi e8 slot 1| F0_V25
F0_V27 -->|phi e6 slot 0| F0_V26
F0_V23 -->|phi e4 slot 0| F0_V27
F0_V30 -->|phi e2 slot 0| F0_V29
F0_V31 -->|phi e9 slot 1| F0_V29
F0_V32 -->|phi e7 slot 0| F0_V31
F0_V33 -->|phi e8 slot 1| F0_V31
F0_V29 -->|phi e4 slot 0| F0_V32
F0_V32 -->|phi e5 slot 0| F0_V33
F0_V35 -->|phi e7 slot 0| F0_V34
F0_V36 -->|phi e8 slot 1| F0_V34
F0_V20 -->|preserved prior bits| F0_V35
F0_O10 -->|writes accumulator bytes 2 through 5 / newly written bits| F0_V35
F0_V20 -->|preserved prior bits| F0_V36
F0_O12 -->|writes accumulator bytes 1 through 2 / newly written bits| F0_V36
F0_O6 -->|writes snapshot / phi e7 slot 0| F0_V37
F0_O6 -->|writes snapshot / phi e8 slot 1| F0_V37
F0_V17 -->|phi e7 slot 0| F0_V38
F0_V17 -->|phi e8 slot 1| F0_V38
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x8400 + 0 | COPY | V14 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x8401 + 0 | COPY | V15 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x8402 + 0 | BRANCH | V16 | — | true | exact under CFG |
| O4 | B2 | ram:0x8403 + 0 | INT_EQUAL | V17, V18 | V3 | unknown(widened:true) | incomplete |
| O5 | B2 | ram:0x8404 + 0 | CBRANCH | V19, V3 | — | unknown(widened:true) | incomplete |
| O6 | B3 | ram:0x8405 + 0 | COPY | V20 | V4 | unknown(cfg_path) | incomplete |
| O7 | B3 | ram:0x8406 + 0 | INT_AND | V17, V21 | V5 | unknown(cfg_path) | incomplete |
| O8 | B3 | ram:0x8407 + 0 | INT_NOTEQUAL | V5, V18 | V6 | unknown(cfg_path) | incomplete |
| O9 | B3 | ram:0x8408 + 0 | CBRANCH | V22, V6 | — | unknown(cfg_path) | incomplete |
| O10 | B4 | ram:0x8409 + 0 | COPY | V26 | V7 | unknown(cfg_path) | incomplete |
| O11 | B4 | ram:0x840a + 0 | BRANCH | V28 | — | unknown(cfg_path) | incomplete |
| O12 | B5 | ram:0x840b + 0 | COPY | V33 | V8 | unknown(cfg_path) | incomplete |
| O13 | B6 | ram:0x840c + 0 | INT_RIGHT | V34, V21 | V9 | unknown(cfg_path) | incomplete |
| O14 | B6 | ram:0x840d + 0 | INT_XOR | V9, V37 | V10 | unknown(cfg_path) | incomplete |
| O15 | B6 | ram:0x840e + 0 | INT_SUB | V38, V21 | V11 | unknown(cfg_path) | incomplete |
| O16 | B6 | ram:0x840f + 0 | BRANCH | V16 | — | unknown(cfg_path) | incomplete |
| O17 | B7 | ram:0x8410 + 0 | SUBPIECE | V20, V21 | V12 | unknown(cfg_path) | incomplete |
| O18 | B7 | ram:0x8411 + 0 | INT_ZEXT | V12 | V13 | unknown(cfg_path) | incomplete |
| O19 | B7 | ram:0x8412 + 0 | RETURN | V39 | — | unknown(cfg_path) | incomplete |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | accumulator | O1 | — |  | yes |
| V2 | SSA output | count | O2 | — |  | yes |
| V3 | SSA output | condition | O4 | — |  | yes |
| V4 | SSA output | snapshot | O6 | — |  | yes |
| V5 | SSA output | mask | O7 | — |  | yes |
| V6 | SSA output | condition | O8 | — |  | yes |
| V7 | SSA output | accumulator bytes 2 through 5 | O10 | — |  | yes |
| V8 | SSA output | accumulator bytes 1 through 2 | O12 | — |  | yes |
| V9 | SSA output | mask | O13 | — |  | yes |
| V10 | SSA output | accumulator | O14 | — |  | yes |
| V11 | SSA output | count | O15 | — |  | yes |
| V12 | SSA output | u_20:5 | O17 | — |  | yes |
| V13 | SSA output | return_value | O18 | — |  | yes |
| V14 | local entry | initial_accumulator | — | — |  | yes |
| V15 | local entry | initial_count | — | — |  | yes |
| V16 | constant | 0x8403:8 | — | 0x8403 |  | yes |
| V17 | PHI | count | — | — | V2 via e2[slot 0], V11 via e9[slot 1] | yes |
| V18 | constant | 0x0:4 | — | 0x0 |  | yes |
| V19 | constant | 0x8410:8 | — | 0x8410 |  | yes |
| V20 | PHI | accumulator | — | — | V1 via e2[slot 0], V10 via e9[slot 1] | yes |
| V21 | constant | 0x1:4 | — | 0x1 |  | yes |
| V22 | constant | 0x840b:8 | — | 0x840b |  | yes |
| V23 | PHI | wide_replacement | — | — | V24 via e2[slot 0], V25 via e9[slot 1] | yes |
| V24 | local entry | wide_replacement | — | — |  | yes |
| V25 | PHI | wide_replacement | — | — | V26 via e7[slot 0], V27 via e8[slot 1] | yes |
| V26 | PHI | wide_replacement | — | — | V27 via e6[slot 0] | yes |
| V27 | PHI | wide_replacement | — | — | V23 via e4[slot 0] | yes |
| V28 | constant | 0x840c:8 | — | 0x840c |  | yes |
| V29 | PHI | narrow_replacement | — | — | V30 via e2[slot 0], V31 via e9[slot 1] | yes |
| V30 | local entry | narrow_replacement | — | — |  | yes |
| V31 | PHI | narrow_replacement | — | — | V32 via e7[slot 0], V33 via e8[slot 1] | yes |
| V32 | PHI | narrow_replacement | — | — | V29 via e4[slot 0] | yes |
| V33 | PHI | narrow_replacement | — | — | V32 via e5[slot 0] | yes |
| V34 | PHI | accumulator | — | — | V35 via e7[slot 0], V36 via e8[slot 1] | yes |
| V35 | register composition | accumulator | O10 | — | V20, V7; write accumulator bytes 2 through 5; preserve other bits | yes |
| V36 | register composition | accumulator | O12 | — | V20, V8; write accumulator bytes 1 through 2; preserve other bits | yes |
| V37 | PHI | snapshot | — | — | V4 via e7[slot 0], V4 via e8[slot 1] | yes |
| V38 | PHI | count | — | — | V17 via e7[slot 0], V17 via e8[slot 1] | yes |
| V39 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| initial_accumulator (register offset 0x10, 8 bytes) | O1 COPY input[0] | V14 | initial_accumulator (register offset 0x10, 8 bytes) |
| initial_count (register offset 0x28, 4 bytes) | O2 COPY input[0] | V15 | initial_count (register offset 0x28, 4 bytes) |
| initial_count (register offset 0x28, 4 bytes) | O4 INT_EQUAL input[0] | V17 | count (register offset 0x88, 4 bytes) |
| initial_count (register offset 0x28, 4 bytes) | O5 CBRANCH input[1] | V3 | condition (register offset 0x90, 1 byte) |
| initial_accumulator (register offset 0x10, 8 bytes) | O6 COPY input[0] | V20 | accumulator (register offset 0x80, 8 bytes) |
| initial_count (register offset 0x28, 4 bytes) | O7 INT_AND input[0] | V17 | count (register offset 0x88, 4 bytes) |
| initial_count (register offset 0x28, 4 bytes) | O8 INT_NOTEQUAL input[0] | V5 | mask (register offset 0xa0, 8 bytes) |
| initial_count (register offset 0x28, 4 bytes) | O9 CBRANCH input[1] | V6 | condition (register offset 0x90, 1 byte) |
| wide_replacement (register offset 0x20, 4 bytes) | O10 COPY input[0] | V26 | wide_replacement (register offset 0x20, 4 bytes) |
| narrow_replacement (register offset 0x18, 2 bytes) | O12 COPY input[0] | V33 | narrow_replacement (register offset 0x18, 2 bytes) |
| initial_accumulator (register offset 0x10, 8 bytes) | O13 INT_RIGHT input[0] | V34 | accumulator (register offset 0x80, 8 bytes) |
| narrow_replacement (register offset 0x18, 2 bytes) | O13 INT_RIGHT input[0] | V34 | accumulator (register offset 0x80, 8 bytes) |
| wide_replacement (register offset 0x20, 4 bytes) | O13 INT_RIGHT input[0] | V34 | accumulator (register offset 0x80, 8 bytes) |
| initial_accumulator (register offset 0x10, 8 bytes) | O14 INT_XOR input[0] | V9 | mask (register offset 0xa0, 8 bytes) |
| narrow_replacement (register offset 0x18, 2 bytes) | O14 INT_XOR input[0] | V9 | mask (register offset 0xa0, 8 bytes) |
| wide_replacement (register offset 0x20, 4 bytes) | O14 INT_XOR input[0] | V9 | mask (register offset 0xa0, 8 bytes) |
| initial_accumulator (register offset 0x10, 8 bytes) | O14 INT_XOR input[1] | V37 | snapshot (register offset 0x98, 8 bytes) |
| narrow_replacement (register offset 0x18, 2 bytes) | O14 INT_XOR input[1] | V37 | snapshot (register offset 0x98, 8 bytes) |
| wide_replacement (register offset 0x20, 4 bytes) | O14 INT_XOR input[1] | V37 | snapshot (register offset 0x98, 8 bytes) |
| initial_count (register offset 0x28, 4 bytes) | O15 INT_SUB input[0] | V38 | count (register offset 0x88, 4 bytes) |
| initial_accumulator (register offset 0x10, 8 bytes) | O17 SUBPIECE input[0] | V20 | accumulator (register offset 0x80, 8 bytes) |
| narrow_replacement (register offset 0x18, 2 bytes) | O17 SUBPIECE input[0] | V20 | accumulator (register offset 0x80, 8 bytes) |
| wide_replacement (register offset 0x20, 4 bytes) | O17 SUBPIECE input[0] | V20 | accumulator (register offset 0x80, 8 bytes) |
| initial_accumulator (register offset 0x10, 8 bytes) | O18 INT_ZEXT input[0] | V12 | u_20:5 |
| narrow_replacement (register offset 0x18, 2 bytes) | O18 INT_ZEXT input[0] | V12 | u_20:5 |
| wide_replacement (register offset 0x20, 4 bytes) | O18 INT_ZEXT input[0] | V12 | u_20:5 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| return_value (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| initial_accumulator (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |
| narrow_replacement (register offset 0x18, 2 bytes) | must read | Exact range and 2 byte facts agree |
| wide_replacement (register offset 0x20, 4 bytes) | must read | Exact range and 4 byte facts agree |
| initial_count (register offset 0x28, 4 bytes) | must read | Exact range and 4 byte facts agree |
| accumulator slice at byte +0 (register offset 0x80, 1 byte) | proven no | Single byte-level fact |
| accumulator (register offset 0x80, 8 bytes) | proven no | Exact tracked range |
| accumulator bytes 1 through 2 slice at byte +0 (register offset 0x81, 1 byte) | proven no | Single byte-level fact |
| accumulator bytes 1 through 2 (register offset 0x81, 2 bytes) | proven no | Exact tracked range |
| accumulator bytes 1 through 2 slice at byte +1 (register offset 0x82, 1 byte) | proven no | Single byte-level fact |
| accumulator bytes 2 through 5 (register offset 0x82, 4 bytes) | proven no | Exact tracked range |
| accumulator bytes 2 through 5 slice at byte +1 (register offset 0x83, 3 bytes) | proven no | 3 adjacent byte-level facts |
| accumulator slice at byte +6 (register offset 0x86, 2 bytes) | proven no | 2 adjacent byte-level facts |
| count (register offset 0x88, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| condition (register offset 0x90, 1 byte) | proven no | Single byte-level fact |
| snapshot (register offset 0x98, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| mask (register offset 0xa0, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: partial_register_feedback / V17 PHI / count

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **14**; nodes: **8**; edges: **11**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["partial_register_feedback / V2 SSA output<br/>count<br/>def O2"])
F0_V11(["partial_register_feedback / V11 SSA output<br/>count<br/>def O15"])
F0_V15(["partial_register_feedback / V15 local entry<br/>initial_count"])
class F0_V15 entryPoint;
F0_V17(("partial_register_feedback / V17 PHI<br/>count<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V17 traversalOrigin;
F0_V21(["partial_register_feedback / V21 constant<br/>0x1:4<br/>0x1"])
class F0_V21 constantValue;
F0_V38(["partial_register_feedback / V38 PHI<br/>count<br/>2 incoming alternatives"])
F0_O2["partial_register_feedback / O2 COPY<br/>ram:0x8401<br/>writes count<br/>inputs initial_count"]
F0_O15["partial_register_feedback / O15 INT_SUB<br/>ram:0x840e<br/>writes count<br/>inputs count, 0x1:4"]
F0_V17 -.->|PHI alternative / may| F0_V2
F0_V17 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V2
F0_V17 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V11
F0_O2 -->|value / def-use / must| F0_V15
F0_O2 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V15
F0_V38 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V17
F0_O15 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V21
F0_O15 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V38
F0_V2 -->|value / def-use / must| F0_O2
F0_V2 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O2
F0_V11 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O15
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V17_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: partial_register_feedback / V15 local entry<br/>initial_count<br/>guard: unknown<br/>certainty: unknown"}}
F0_V15 -.->|incomplete frontier| F0_V17_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V17_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **24**; nodes: **12**; edges: **23**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(["partial_register_feedback / V3 SSA output<br/>condition<br/>def O4"])
F0_V5(["partial_register_feedback / V5 SSA output<br/>mask<br/>def O7"])
F0_V6(["partial_register_feedback / V6 SSA output<br/>condition<br/>def O8"])
F0_V11(["partial_register_feedback / V11 SSA output<br/>count<br/>def O15"])
F0_V17(("partial_register_feedback / V17 PHI<br/>count<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V17 traversalOrigin;
F0_V38(["partial_register_feedback / V38 PHI<br/>count<br/>2 incoming alternatives"])
F0_O4["partial_register_feedback / O4 INT_EQUAL<br/>ram:0x8403<br/>writes condition<br/>inputs count, 0x0:4"]
F0_O5["partial_register_feedback / O5 CBRANCH<br/>ram:0x8404<br/>inputs 0x8410:8, condition"]
F0_O7["partial_register_feedback / O7 INT_AND<br/>ram:0x8406<br/>writes mask<br/>inputs count, 0x1:4"]
F0_O8["partial_register_feedback / O8 INT_NOTEQUAL<br/>ram:0x8407<br/>writes condition<br/>inputs mask, 0x0:4"]
F0_O9["partial_register_feedback / O9 CBRANCH<br/>ram:0x8408<br/>inputs 0x840b:8, condition"]
F0_O15["partial_register_feedback / O15 INT_SUB<br/>ram:0x840e<br/>writes count<br/>inputs count, 0x1:4"]
F0_V3 -->|control / must| F0_O5
F0_V3 -->|control / must / unknown&#40;slice_loop_guard&#41;| F0_O5
F0_V5 -->|value / def-use / must| F0_O8
F0_V5 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O8
F0_V6 -->|control / must| F0_O9
F0_V6 -->|control / must / unknown&#40;slice_loop_guard&#41;| F0_O9
F0_V11 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V17
F0_V17 -.->|PHI alternative / may| F0_V38
F0_V17 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V38
F0_V17 -->|value / def-use / must| F0_O4
F0_V17 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O4
F0_V17 -->|value / def-use / must| F0_O7
F0_V17 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O7
F0_V38 -->|value / def-use / must| F0_O15
F0_V38 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O15
F0_O4 -->|value / def-use / must| F0_V3
F0_O4 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V3
F0_O7 -->|value / def-use / must| F0_V5
F0_O7 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V5
F0_O8 -->|value / def-use / must| F0_V6
F0_O8 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V6
F0_O15 -->|value / def-use / must| F0_V11
F0_O15 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V11
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V17_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: partial_register_feedback / O5 CBRANCH<br/>ram:0x8404<br/>inputs 0x8410:8, condition<br/>guard: unknown<br/>certainty: unknown"}}
F0_O5 -.->|incomplete frontier| F0_V17_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V17_FORWARD_FRONTIER_0 traversalFrontier;
```

