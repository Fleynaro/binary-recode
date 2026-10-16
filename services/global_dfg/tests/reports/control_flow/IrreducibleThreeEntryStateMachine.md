# Global DFG Integration Report: IrreducibleThreeEntryStateMachine

A three-entry irreducible Low P-code loop updates a wrapping state and exits when its path budget reaches zero.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["irreducible_state_machine<br/>ram:0x8000"])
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
| irreducible_state_machine | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| irreducible_state_machine | ram:0x8000 | 13 | 35 | 43 | 0 | 0 | yes |

## Query observations

- The fixture preserves separate A/B/C branch destinations and cyclic back edges.
- Expected invariants: at least seven basic blocks, one INT_MULT operation, loop headers, and edge-indexed PHIs.

## Function irreducible_state_machine

Entry: ram:0x8000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t irreducible_state_machine(uint32_t seed, uint32_t left_input, uint32_t selector_input) {
    // Keep the selector's low two bits so the entry can dispatch to three distinct regions.
    uint32_t state = seed;
    uint32_t left = left_input;
    uint32_t start = selector_input & 3U;
    uint32_t bit = 0U;

    // This dispatch deliberately enters A, B, or C directly; these entries form an irreducible loop.
    if (start == 0U) goto A;
    if (start == 1U) goto B;
    goto C;

A:
    // Every region consumes one unit of the shared budget before changing the rolling state.
    if (left == 0U) goto done;
    --left;
    state ^= 1U;
    bit = state & 1U;
    if (bit != 0U) goto B;
    goto C;

B:
    // B feeds either A or C based on the low two bits after adding three.
    if (left == 0U) goto done;
    --left;
    state += 3U;
    bit = state & 3U;
    if (bit == 0U) goto C;
    goto A;

C:
    // C applies an affine state update and chooses the next entry from its high bit.
    if (left == 0U) goto done;
    --left;
    state = state * 5U + 7U;
    bit = state & 0x80000000U;
    if (bit != 0U) goto A;
    goto B;

done:
    // The low-P-code fixture copies the final state into the return register.
    return state;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x8000 | 0 | COPY | state | seed |
| ram:0x8001 | 0 | COPY | left | left_input |
| ram:0x8002 | 0 | INT_AND | start | selector_input, 0x3:4 |
| ram:0x8003 | 0 | INT_EQUAL | condition | start, 0x0:4 |
| ram:0x8004 | 0 | CBRANCH | — | 0x8008:8, condition |
| ram:0x8005 | 0 | INT_EQUAL | condition | start, 0x1:4 |
| ram:0x8006 | 0 | CBRANCH | — | 0x8010:8, condition |
| ram:0x8007 | 0 | BRANCH | — | 0x8018:8 |
| ram:0x8008 | 0 | INT_EQUAL | condition | left, 0x0:4 |
| ram:0x8009 | 0 | CBRANCH | — | 0x8021:8, condition |
| ram:0x800a | 0 | INT_SUB | left | left, 0x1:4 |
| ram:0x800b | 0 | INT_XOR | state | state, 0x1:4 |
| ram:0x800c | 0 | INT_AND | bit | state, 0x1:4 |
| ram:0x800d | 0 | INT_NOTEQUAL | condition | bit, 0x0:4 |
| ram:0x800e | 0 | CBRANCH | — | 0x8010:8, condition |
| ram:0x800f | 0 | BRANCH | — | 0x8018:8 |
| ram:0x8010 | 0 | INT_EQUAL | condition | left, 0x0:4 |
| ram:0x8011 | 0 | CBRANCH | — | 0x8021:8, condition |
| ram:0x8012 | 0 | INT_SUB | left | left, 0x1:4 |
| ram:0x8013 | 0 | INT_ADD | state | state, 0x3:4 |
| ram:0x8014 | 0 | INT_AND | bit | state, 0x3:4 |
| ram:0x8015 | 0 | INT_EQUAL | condition | bit, 0x0:4 |
| ram:0x8016 | 0 | CBRANCH | — | 0x8018:8, condition |
| ram:0x8017 | 0 | BRANCH | — | 0x8008:8 |
| ram:0x8018 | 0 | INT_EQUAL | condition | left, 0x0:4 |
| ram:0x8019 | 0 | CBRANCH | — | 0x8021:8, condition |
| ram:0x801a | 0 | INT_SUB | left | left, 0x1:4 |
| ram:0x801b | 0 | INT_MULT | state | state, 0x5:4 |
| ram:0x801c | 0 | INT_ADD | state | state, 0x7:4 |
| ram:0x801d | 0 | INT_AND | bit | state, 0x80000000:4 |
| ram:0x801e | 0 | INT_NOTEQUAL | condition | bit, 0x0:4 |
| ram:0x801f | 0 | CBRANCH | — | 0x8008:8, condition |
| ram:0x8020 | 0 | BRANCH | — | 0x8010:8 |
| ram:0x8021 | 0 | COPY | return_value | state |
| ram:0x8022 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x8000 … ram:0x8004\nops=5"]
F0_B2["B2\nram:0x8005 … ram:0x8006\nops=2"]
F0_B3["B3\nram:0x8007 … ram:0x8007\nops=1"]
F0_B4["B4\nram:0x8008 … ram:0x8009\nops=2\nloop header"]
F0_B5["B5\nram:0x800a … ram:0x800e\nops=5"]
F0_B6["B6\nram:0x800f … ram:0x800f\nops=1"]
F0_B7["B7\nram:0x8010 … ram:0x8011\nops=2\nloop header"]
F0_B8["B8\nram:0x8012 … ram:0x8016\nops=5"]
F0_B9["B9\nram:0x8017 … ram:0x8017\nops=1"]
F0_B10["B10\nram:0x8018 … ram:0x8019\nops=2"]
F0_B11["B11\nram:0x801a … ram:0x801f\nops=6"]
F0_B12["B12\nram:0x8020 … ram:0x8020\nops=1"]
F0_B13["B13\nram:0x8021 … ram:0x8022\nops=2"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B4
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 taken / in-slot 0| F0_B7
F0_B2 -->|e5 fallthrough / in-slot 0| F0_B3
F0_B3 -->|e6 unconditional / in-slot 0| F0_B10
F0_B4 -->|e7 taken / in-slot 0| F0_B13
F0_B4 -->|e8 fallthrough / in-slot 0| F0_B5
F0_B5 -->|e9 taken / in-slot 1| F0_B7
F0_B5 -->|e10 fallthrough / in-slot 0| F0_B6
F0_B6 -->|e11 unconditional / in-slot 1| F0_B10
F0_B7 -->|e12 taken / in-slot 1| F0_B13
F0_B7 -->|e13 fallthrough / in-slot 0| F0_B8
F0_B8 -->|e14 taken / in-slot 2| F0_B10
F0_B8 -->|e15 fallthrough / in-slot 0| F0_B9
F0_B9 -->|e16 unconditional / in-slot 1| F0_B4
F0_B10 -->|e17 taken / in-slot 2| F0_B13
F0_B10 -->|e18 fallthrough / in-slot 0| F0_B11
F0_B11 -->|e19 taken / in-slot 2| F0_B4
F0_B11 -->|e20 fallthrough / in-slot 0| F0_B12
F0_B12 -->|e21 unconditional / in-slot 2| F0_B7
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | value:v3[start] == 0x0:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v3[start] != 0x0:4 | no |
| e4 | B2 | 0 | B7 | 0 | taken | value:v3[start] == 0x1:4 | no |
| e5 | B2 | 1 | B3 | 0 | fallthrough | value:v3[start] != 0x1:4 | no |
| e6 | B3 | 0 | B10 | 0 | unconditional | true | no |
| e7 | B4 | 0 | B13 | 0 | taken | value:v32[left] == 0x0:4 | no |
| e8 | B4 | 1 | B5 | 0 | fallthrough | value:v32[left] != 0x0:4 | no |
| e9 | B5 | 0 | B7 | 1 | taken | value:v9[bit] != 0x0:4 | no |
| e10 | B5 | 1 | B6 | 0 | fallthrough | value:v9[bit] == 0x0:4 | no |
| e11 | B6 | 0 | B10 | 1 | unconditional | true | no |
| e12 | B7 | 0 | B13 | 1 | taken | value:v35[left] == 0x0:4 | no |
| e13 | B7 | 1 | B8 | 0 | fallthrough | value:v35[left] != 0x0:4 | no |
| e14 | B8 | 0 | B10 | 2 | taken | value:v14[bit] == 0x0:4 | no |
| e15 | B8 | 1 | B9 | 0 | fallthrough | value:v14[bit] != 0x0:4 | no |
| e16 | B9 | 0 | B4 | 1 | unconditional | true | yes |
| e17 | B10 | 0 | B13 | 2 | taken | value:v37[left] == 0x0:4 | no |
| e18 | B10 | 1 | B11 | 0 | fallthrough | value:v37[left] != 0x0:4 | no |
| e19 | B11 | 0 | B4 | 2 | taken | value:v20[bit] != 0x0:4 | yes |
| e20 | B11 | 1 | B12 | 0 | fallthrough | value:v20[bit] == 0x0:4 | no |
| e21 | B12 | 0 | B7 | 2 | unconditional | true | yes |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V22["V22 SSA output\nreturn_value"]
F0_V23["V23 local entry\nseed"]
class F0_V23 entryPoint;
F0_V24["V24 local entry\nleft_input"]
class F0_V24 entryPoint;
F0_V25["V25 local entry\nselector_input"]
class F0_V25 entryPoint;
F0_V26["V26 constant\n0x3:4\n0x3"]
class F0_V26 constantValue;
F0_V27["V27 constant\n0x0:4\n0x0"]
class F0_V27 constantValue;
F0_V28["V28 constant\n0x8008:8\n0x8008"]
class F0_V28 constantValue;
F0_V29["V29 constant\n0x1:4\n0x1"]
class F0_V29 constantValue;
F0_V30["V30 constant\n0x8010:8\n0x8010"]
class F0_V30 constantValue;
F0_V31["V31 constant\n0x8018:8\n0x8018"]
class F0_V31 constantValue;
F0_V32["V32 PHI\nleft"]
F0_V33["V33 constant\n0x8021:8\n0x8021"]
class F0_V33 constantValue;
F0_V34["V34 PHI\nstate"]
F0_V35["V35 PHI\nleft"]
F0_V36["V36 PHI\nstate"]
F0_V37["V37 PHI\nleft"]
F0_V38["V38 PHI\nstate"]
F0_V39["V39 constant\n0x5:4\n0x5"]
class F0_V39 constantValue;
F0_V40["V40 constant\n0x7:4\n0x7"]
class F0_V40 constantValue;
F0_V41["V41 constant\n0x80000000:4\n0x80000000"]
class F0_V41 constantValue;
F0_V42["V42 PHI\nstate"]
F0_V43["V43 constant\n0x0:8\n0x0"]
class F0_V43 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 COPY\nB1"]
F0_O3["O3 INT_AND\nB1"]
F0_O4["O4 INT_EQUAL\nB1"]
F0_O5["O5 CBRANCH\nB1"]
F0_O6["O6 INT_EQUAL\nB2"]
F0_O7["O7 CBRANCH\nB2"]
F0_O8["O8 BRANCH\nB3"]
F0_O9["O9 INT_EQUAL\nB4"]
F0_O10["O10 CBRANCH\nB4"]
F0_O11["O11 INT_SUB\nB5"]
F0_O12["O12 INT_XOR\nB5"]
F0_O13["O13 INT_AND\nB5"]
F0_O14["O14 INT_NOTEQUAL\nB5"]
F0_O15["O15 CBRANCH\nB5"]
F0_O16["O16 BRANCH\nB6"]
F0_O17["O17 INT_EQUAL\nB7"]
F0_O18["O18 CBRANCH\nB7"]
F0_O19["O19 INT_SUB\nB8"]
F0_O20["O20 INT_ADD\nB8"]
F0_O21["O21 INT_AND\nB8"]
F0_O22["O22 INT_EQUAL\nB8"]
F0_O23["O23 CBRANCH\nB8"]
F0_O24["O24 BRANCH\nB9"]
F0_O25["O25 INT_EQUAL\nB10"]
F0_O26["O26 CBRANCH\nB10"]
F0_O27["O27 INT_SUB\nB11"]
F0_O28["O28 INT_MULT\nB11"]
F0_O29["O29 INT_ADD\nB11"]
F0_O30["O30 INT_AND\nB11"]
F0_O31["O31 INT_NOTEQUAL\nB11"]
F0_O32["O32 CBRANCH\nB11"]
F0_O33["O33 BRANCH\nB12"]
F0_O34["O34 COPY\nB13"]
F0_O35["O35 RETURN\nB13"]
F0_V23 -->|input 0| F0_O1
F0_V24 -->|input 0| F0_O2
F0_V25 -->|input 0| F0_O3
F0_V26 -->|input 1| F0_O3
F0_O3 -->|writes start / input 0| F0_O4
F0_V27 -->|input 1| F0_O4
F0_V28 -->|input 0| F0_O5
F0_O4 -->|writes condition / input 1| F0_O5
F0_O3 -->|writes start / input 0| F0_O6
F0_V29 -->|input 1| F0_O6
F0_V30 -->|input 0| F0_O7
F0_O6 -->|writes condition / input 1| F0_O7
F0_V31 -->|input 0| F0_O8
F0_V32 -->|input 0| F0_O9
F0_V27 -->|input 1| F0_O9
F0_V33 -->|input 0| F0_O10
F0_O9 -->|writes condition / input 1| F0_O10
F0_V32 -->|input 0| F0_O11
F0_V29 -->|input 1| F0_O11
F0_V34 -->|input 0| F0_O12
F0_V29 -->|input 1| F0_O12
F0_O12 -->|writes state / input 0| F0_O13
F0_V29 -->|input 1| F0_O13
F0_O13 -->|writes bit / input 0| F0_O14
F0_V27 -->|input 1| F0_O14
F0_V30 -->|input 0| F0_O15
F0_O14 -->|writes condition / input 1| F0_O15
F0_V31 -->|input 0| F0_O16
F0_V35 -->|input 0| F0_O17
F0_V27 -->|input 1| F0_O17
F0_V33 -->|input 0| F0_O18
F0_O17 -->|writes condition / input 1| F0_O18
F0_V35 -->|input 0| F0_O19
F0_V29 -->|input 1| F0_O19
F0_V36 -->|input 0| F0_O20
F0_V26 -->|input 1| F0_O20
F0_O20 -->|writes state / input 0| F0_O21
F0_V26 -->|input 1| F0_O21
F0_O21 -->|writes bit / input 0| F0_O22
F0_V27 -->|input 1| F0_O22
F0_V31 -->|input 0| F0_O23
F0_O22 -->|writes condition / input 1| F0_O23
F0_V28 -->|input 0| F0_O24
F0_V37 -->|input 0| F0_O25
F0_V27 -->|input 1| F0_O25
F0_V33 -->|input 0| F0_O26
F0_O25 -->|writes condition / input 1| F0_O26
F0_V37 -->|input 0| F0_O27
F0_V29 -->|input 1| F0_O27
F0_V38 -->|input 0| F0_O28
F0_V39 -->|input 1| F0_O28
F0_O28 -->|writes state / input 0| F0_O29
F0_V40 -->|input 1| F0_O29
F0_O29 -->|writes state / input 0| F0_O30
F0_V41 -->|input 1| F0_O30
F0_O30 -->|writes bit / input 0| F0_O31
F0_V27 -->|input 1| F0_O31
F0_V28 -->|input 0| F0_O32
F0_O31 -->|writes condition / input 1| F0_O32
F0_V30 -->|input 0| F0_O33
F0_V42 -->|input 0| F0_O34
F0_O34 -->|writes return_value| F0_V22
F0_V43 -->|input 0| F0_O35
F0_O2 -->|writes left / phi e2 slot 0| F0_V32
F0_O19 -->|writes left / phi e16 slot 1| F0_V32
F0_O27 -->|writes left / phi e19 slot 2| F0_V32
F0_O1 -->|writes state / phi e2 slot 0| F0_V34
F0_O20 -->|writes state / phi e16 slot 1| F0_V34
F0_O29 -->|writes state / phi e19 slot 2| F0_V34
F0_O2 -->|writes left / phi e4 slot 0| F0_V35
F0_O11 -->|writes left / phi e9 slot 1| F0_V35
F0_O27 -->|writes left / phi e21 slot 2| F0_V35
F0_O1 -->|writes state / phi e4 slot 0| F0_V36
F0_O12 -->|writes state / phi e9 slot 1| F0_V36
F0_O29 -->|writes state / phi e21 slot 2| F0_V36
F0_O2 -->|writes left / phi e6 slot 0| F0_V37
F0_O11 -->|writes left / phi e11 slot 1| F0_V37
F0_O19 -->|writes left / phi e14 slot 2| F0_V37
F0_O1 -->|writes state / phi e6 slot 0| F0_V38
F0_O12 -->|writes state / phi e11 slot 1| F0_V38
F0_O20 -->|writes state / phi e14 slot 2| F0_V38
F0_V34 -->|phi e7 slot 0| F0_V42
F0_V36 -->|phi e12 slot 1| F0_V42
F0_V38 -->|phi e17 slot 2| F0_V42
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x8000 + 0 | COPY | V23 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x8001 + 0 | COPY | V24 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x8002 + 0 | INT_AND | V25, V26 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x8003 + 0 | INT_EQUAL | V3, V27 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x8004 + 0 | CBRANCH | V28, V4 | — | true | exact under CFG |
| O6 | B2 | ram:0x8005 + 0 | INT_EQUAL | V3, V29 | V5 | (true && value:v3[start] != 0x0:4) | exact under CFG |
| O7 | B2 | ram:0x8006 + 0 | CBRANCH | V30, V5 | — | (true && value:v3[start] != 0x0:4) | exact under CFG |
| O8 | B3 | ram:0x8007 + 0 | BRANCH | V31 | — | ((true && value:v3[start] != 0x0:4) && value:v3[start] != 0x1:4) | exact under CFG |
| O9 | B4 | ram:0x8008 + 0 | INT_EQUAL | V32, V27 | V6 | unknown(widened:(true && value:v3[start] == 0x0:4)) | incomplete |
| O10 | B4 | ram:0x8009 + 0 | CBRANCH | V33, V6 | — | unknown(widened:(true && value:v3[start] == 0x0:4)) | incomplete |
| O11 | B5 | ram:0x800a + 0 | INT_SUB | V32, V29 | V7 | unknown(cfg_path) | incomplete |
| O12 | B5 | ram:0x800b + 0 | INT_XOR | V34, V29 | V8 | unknown(cfg_path) | incomplete |
| O13 | B5 | ram:0x800c + 0 | INT_AND | V8, V29 | V9 | unknown(cfg_path) | incomplete |
| O14 | B5 | ram:0x800d + 0 | INT_NOTEQUAL | V9, V27 | V10 | unknown(cfg_path) | incomplete |
| O15 | B5 | ram:0x800e + 0 | CBRANCH | V30, V10 | — | unknown(cfg_path) | incomplete |
| O16 | B6 | ram:0x800f + 0 | BRANCH | V31 | — | unknown(cfg_path) | incomplete |
| O17 | B7 | ram:0x8010 + 0 | INT_EQUAL | V35, V27 | V11 | unknown(widened:((true && value:v3[start] != 0x0:4) && value:v3[start] == 0x1:4)) | incomplete |
| O18 | B7 | ram:0x8011 + 0 | CBRANCH | V33, V11 | — | unknown(widened:((true && value:v3[start] != 0x0:4) && value:v3[start] == 0x1:4)) | incomplete |
| O19 | B8 | ram:0x8012 + 0 | INT_SUB | V35, V29 | V12 | unknown(cfg_path) | incomplete |
| O20 | B8 | ram:0x8013 + 0 | INT_ADD | V36, V26 | V13 | unknown(cfg_path) | incomplete |
| O21 | B8 | ram:0x8014 + 0 | INT_AND | V13, V26 | V14 | unknown(cfg_path) | incomplete |
| O22 | B8 | ram:0x8015 + 0 | INT_EQUAL | V14, V27 | V15 | unknown(cfg_path) | incomplete |
| O23 | B8 | ram:0x8016 + 0 | CBRANCH | V31, V15 | — | unknown(cfg_path) | incomplete |
| O24 | B9 | ram:0x8017 + 0 | BRANCH | V28 | — | unknown(cfg_path) | incomplete |
| O25 | B10 | ram:0x8018 + 0 | INT_EQUAL | V37, V27 | V16 | unknown(widened:((true && value:v3[start] != 0x0:4) && value:v3[start] != 0x1:4)) | incomplete |
| O26 | B10 | ram:0x8019 + 0 | CBRANCH | V33, V16 | — | unknown(widened:((true && value:v3[start] != 0x0:4) && value:v3[start] != 0x1:4)) | incomplete |
| O27 | B11 | ram:0x801a + 0 | INT_SUB | V37, V29 | V17 | unknown(cfg_path) | incomplete |
| O28 | B11 | ram:0x801b + 0 | INT_MULT | V38, V39 | V18 | unknown(cfg_path) | incomplete |
| O29 | B11 | ram:0x801c + 0 | INT_ADD | V18, V40 | V19 | unknown(cfg_path) | incomplete |
| O30 | B11 | ram:0x801d + 0 | INT_AND | V19, V41 | V20 | unknown(cfg_path) | incomplete |
| O31 | B11 | ram:0x801e + 0 | INT_NOTEQUAL | V20, V27 | V21 | unknown(cfg_path) | incomplete |
| O32 | B11 | ram:0x801f + 0 | CBRANCH | V28, V21 | — | unknown(cfg_path) | incomplete |
| O33 | B12 | ram:0x8020 + 0 | BRANCH | V30 | — | unknown(cfg_path) | incomplete |
| O34 | B13 | ram:0x8021 + 0 | COPY | V42 | V22 | unknown(cfg_path) | incomplete |
| O35 | B13 | ram:0x8022 + 0 | RETURN | V43 | — | unknown(cfg_path) | incomplete |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | state | O1 | — |  | yes |
| V2 | SSA output | left | O2 | — |  | yes |
| V3 | SSA output | start | O3 | — |  | yes |
| V4 | SSA output | condition | O4 | — |  | yes |
| V5 | SSA output | condition | O6 | — |  | yes |
| V6 | SSA output | condition | O9 | — |  | yes |
| V7 | SSA output | left | O11 | — |  | yes |
| V8 | SSA output | state | O12 | — |  | yes |
| V9 | SSA output | bit | O13 | — |  | yes |
| V10 | SSA output | condition | O14 | — |  | yes |
| V11 | SSA output | condition | O17 | — |  | yes |
| V12 | SSA output | left | O19 | — |  | yes |
| V13 | SSA output | state | O20 | — |  | yes |
| V14 | SSA output | bit | O21 | — |  | yes |
| V15 | SSA output | condition | O22 | — |  | yes |
| V16 | SSA output | condition | O25 | — |  | yes |
| V17 | SSA output | left | O27 | — |  | yes |
| V18 | SSA output | state | O28 | — |  | yes |
| V19 | SSA output | state | O29 | — |  | yes |
| V20 | SSA output | bit | O30 | — |  | yes |
| V21 | SSA output | condition | O31 | — |  | yes |
| V22 | SSA output | return_value | O34 | — |  | yes |
| V23 | local entry | seed | — | — |  | yes |
| V24 | local entry | left_input | — | — |  | yes |
| V25 | local entry | selector_input | — | — |  | yes |
| V26 | constant | 0x3:4 | — | 0x3 |  | yes |
| V27 | constant | 0x0:4 | — | 0x0 |  | yes |
| V28 | constant | 0x8008:8 | — | 0x8008 |  | yes |
| V29 | constant | 0x1:4 | — | 0x1 |  | yes |
| V30 | constant | 0x8010:8 | — | 0x8010 |  | yes |
| V31 | constant | 0x8018:8 | — | 0x8018 |  | yes |
| V32 | PHI | left | — | — | V2 via e2[slot 0], V12 via e16[slot 1], V17 via e19[slot 2] | yes |
| V33 | constant | 0x8021:8 | — | 0x8021 |  | yes |
| V34 | PHI | state | — | — | V1 via e2[slot 0], V13 via e16[slot 1], V19 via e19[slot 2] | yes |
| V35 | PHI | left | — | — | V2 via e4[slot 0], V7 via e9[slot 1], V17 via e21[slot 2] | yes |
| V36 | PHI | state | — | — | V1 via e4[slot 0], V8 via e9[slot 1], V19 via e21[slot 2] | yes |
| V37 | PHI | left | — | — | V2 via e6[slot 0], V7 via e11[slot 1], V12 via e14[slot 2] | yes |
| V38 | PHI | state | — | — | V1 via e6[slot 0], V8 via e11[slot 1], V13 via e14[slot 2] | yes |
| V39 | constant | 0x5:4 | — | 0x5 |  | yes |
| V40 | constant | 0x7:4 | — | 0x7 |  | yes |
| V41 | constant | 0x80000000:4 | — | 0x80000000 |  | yes |
| V42 | PHI | state | — | — | V34 via e7[slot 0], V36 via e12[slot 1], V38 via e17[slot 2] | yes |
| V43 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| seed (register offset 0x10, 4 bytes) | O1 COPY input[0] | V23 | seed (register offset 0x10, 4 bytes) |
| left_input (register offset 0x18, 4 bytes) | O2 COPY input[0] | V24 | left_input (register offset 0x18, 4 bytes) |
| selector_input (register offset 0x20, 4 bytes) | O3 INT_AND input[0] | V25 | selector_input (register offset 0x20, 4 bytes) |
| selector_input (register offset 0x20, 4 bytes) | O4 INT_EQUAL input[0] | V3 | start (register offset 0x90, 4 bytes) |
| selector_input (register offset 0x20, 4 bytes) | O5 CBRANCH input[1] | V4 | condition (register offset 0xa0, 1 byte) |
| selector_input (register offset 0x20, 4 bytes) | O6 INT_EQUAL input[0] | V3 | start (register offset 0x90, 4 bytes) |
| selector_input (register offset 0x20, 4 bytes) | O7 CBRANCH input[1] | V5 | condition (register offset 0xa0, 1 byte) |
| left_input (register offset 0x18, 4 bytes) | O9 INT_EQUAL input[0] | V32 | left (register offset 0x88, 4 bytes) |
| left_input (register offset 0x18, 4 bytes) | O10 CBRANCH input[1] | V6 | condition (register offset 0xa0, 1 byte) |
| left_input (register offset 0x18, 4 bytes) | O11 INT_SUB input[0] | V32 | left (register offset 0x88, 4 bytes) |
| seed (register offset 0x10, 4 bytes) | O12 INT_XOR input[0] | V34 | state (register offset 0x80, 4 bytes) |
| seed (register offset 0x10, 4 bytes) | O13 INT_AND input[0] | V8 | state (register offset 0x80, 4 bytes) |
| seed (register offset 0x10, 4 bytes) | O14 INT_NOTEQUAL input[0] | V9 | bit (register offset 0x98, 4 bytes) |
| seed (register offset 0x10, 4 bytes) | O15 CBRANCH input[1] | V10 | condition (register offset 0xa0, 1 byte) |
| left_input (register offset 0x18, 4 bytes) | O17 INT_EQUAL input[0] | V35 | left (register offset 0x88, 4 bytes) |
| left_input (register offset 0x18, 4 bytes) | O18 CBRANCH input[1] | V11 | condition (register offset 0xa0, 1 byte) |
| left_input (register offset 0x18, 4 bytes) | O19 INT_SUB input[0] | V35 | left (register offset 0x88, 4 bytes) |
| seed (register offset 0x10, 4 bytes) | O20 INT_ADD input[0] | V36 | state (register offset 0x80, 4 bytes) |
| seed (register offset 0x10, 4 bytes) | O21 INT_AND input[0] | V13 | state (register offset 0x80, 4 bytes) |
| seed (register offset 0x10, 4 bytes) | O22 INT_EQUAL input[0] | V14 | bit (register offset 0x98, 4 bytes) |
| seed (register offset 0x10, 4 bytes) | O23 CBRANCH input[1] | V15 | condition (register offset 0xa0, 1 byte) |
| left_input (register offset 0x18, 4 bytes) | O25 INT_EQUAL input[0] | V37 | left (register offset 0x88, 4 bytes) |
| left_input (register offset 0x18, 4 bytes) | O26 CBRANCH input[1] | V16 | condition (register offset 0xa0, 1 byte) |
| left_input (register offset 0x18, 4 bytes) | O27 INT_SUB input[0] | V37 | left (register offset 0x88, 4 bytes) |
| seed (register offset 0x10, 4 bytes) | O28 INT_MULT input[0] | V38 | state (register offset 0x80, 4 bytes) |
| seed (register offset 0x10, 4 bytes) | O29 INT_ADD input[0] | V18 | state (register offset 0x80, 4 bytes) |
| seed (register offset 0x10, 4 bytes) | O30 INT_AND input[0] | V19 | state (register offset 0x80, 4 bytes) |
| seed (register offset 0x10, 4 bytes) | O31 INT_NOTEQUAL input[0] | V20 | bit (register offset 0x98, 4 bytes) |
| seed (register offset 0x10, 4 bytes) | O32 CBRANCH input[1] | V21 | condition (register offset 0xa0, 1 byte) |
| seed (register offset 0x10, 4 bytes) | O34 COPY input[0] | V42 | state (register offset 0x80, 4 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| return_value (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| seed (register offset 0x10, 4 bytes) | must read | Exact range and 4 byte facts agree |
| left_input (register offset 0x18, 4 bytes) | must read | Exact range and 4 byte facts agree |
| selector_input (register offset 0x20, 4 bytes) | must read | Exact range and 4 byte facts agree |
| state (register offset 0x80, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| left (register offset 0x88, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| start (register offset 0x90, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| bit (register offset 0x98, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| condition (register offset 0xa0, 1 byte) | proven no | Single byte-level fact |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: irreducible_state_machine / V32 PHI / left

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **19**; nodes: **13**; edges: **23**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["irreducible_state_machine / V2 SSA output<br/>left<br/>def O2"])
F0_V7(["irreducible_state_machine / V7 SSA output<br/>left<br/>def O11"])
F0_V12(["irreducible_state_machine / V12 SSA output<br/>left<br/>def O19"])
F0_V17(["irreducible_state_machine / V17 SSA output<br/>left<br/>def O27"])
F0_V24(["irreducible_state_machine / V24 local entry<br/>left_input"])
class F0_V24 entryPoint;
F0_V29(["irreducible_state_machine / V29 constant<br/>0x1:4<br/>0x1"])
class F0_V29 constantValue;
F0_V32(("irreducible_state_machine / V32 PHI<br/>left<br/>3 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V32 traversalOrigin;
F0_V35(["irreducible_state_machine / V35 PHI<br/>left<br/>3 incoming alternatives"])
F0_V37(["irreducible_state_machine / V37 PHI<br/>left<br/>3 incoming alternatives"])
F0_O2["irreducible_state_machine / O2 COPY<br/>ram:0x8001<br/>writes left<br/>inputs left_input"]
F0_O11["irreducible_state_machine / O11 INT_SUB<br/>ram:0x800a<br/>writes left<br/>inputs left, 0x1:4"]
F0_O19["irreducible_state_machine / O19 INT_SUB<br/>ram:0x8012<br/>writes left<br/>inputs left, 0x1:4"]
F0_O27["irreducible_state_machine / O27 INT_SUB<br/>ram:0x801a<br/>writes left<br/>inputs left, 0x1:4"]
F0_V32 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V2
F0_V32 -.->|PHI alternative / may / value:v3&#91;register:144:4&#93; == 0x0:4| F0_V2
F0_V35 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V2
F0_V37 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V2
F0_V35 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V7
F0_V37 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V7
F0_V32 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V12
F0_V37 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V12
F0_V32 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V17
F0_V35 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V17
F0_O2 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V24
F0_O2 -->|value / def-use / must / value:v3&#91;register:144:4&#93; == 0x0:4| F0_V24
F0_O11 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V29
F0_O19 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V29
F0_O27 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V29
F0_O11 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V32
F0_O19 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V35
F0_O27 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V37
F0_V2 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O2
F0_V2 -->|value / def-use / must / value:v3&#91;register:144:4&#93; == 0x0:4| F0_O2
F0_V7 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O11
F0_V12 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O19
F0_V17 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O27
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V32_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: irreducible_state_machine / V24 local entry<br/>left_input<br/>guard: unknown<br/>certainty: unknown"}}
F0_V24 -.->|incomplete frontier| F0_V32_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V32_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `loop_reaching_definition_cycle`; traversed states: **42**; nodes: **18**; edges: **44**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V6(["irreducible_state_machine / V6 SSA output<br/>condition<br/>def O9"])
F0_V7(["irreducible_state_machine / V7 SSA output<br/>left<br/>def O11"])
F0_V11(["irreducible_state_machine / V11 SSA output<br/>condition<br/>def O17"])
F0_V12(["irreducible_state_machine / V12 SSA output<br/>left<br/>def O19"])
F0_V16(["irreducible_state_machine / V16 SSA output<br/>condition<br/>def O25"])
F0_V17(["irreducible_state_machine / V17 SSA output<br/>left<br/>def O27"])
F0_V32(("irreducible_state_machine / V32 PHI<br/>left<br/>3 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V32 traversalOrigin;
F0_V35(["irreducible_state_machine / V35 PHI<br/>left<br/>3 incoming alternatives"])
F0_V37(["irreducible_state_machine / V37 PHI<br/>left<br/>3 incoming alternatives"])
F0_O9["irreducible_state_machine / O9 INT_EQUAL<br/>ram:0x8008<br/>writes condition<br/>inputs left, 0x0:4"]
F0_O10["irreducible_state_machine / O10 CBRANCH<br/>ram:0x8009<br/>inputs 0x8021:8, condition"]
F0_O11["irreducible_state_machine / O11 INT_SUB<br/>ram:0x800a<br/>writes left<br/>inputs left, 0x1:4"]
F0_O17["irreducible_state_machine / O17 INT_EQUAL<br/>ram:0x8010<br/>writes condition<br/>inputs left, 0x0:4"]
F0_O18["irreducible_state_machine / O18 CBRANCH<br/>ram:0x8011<br/>inputs 0x8021:8, condition"]
F0_O19["irreducible_state_machine / O19 INT_SUB<br/>ram:0x8012<br/>writes left<br/>inputs left, 0x1:4"]
F0_O25["irreducible_state_machine / O25 INT_EQUAL<br/>ram:0x8018<br/>writes condition<br/>inputs left, 0x0:4"]
F0_O26["irreducible_state_machine / O26 CBRANCH<br/>ram:0x8019<br/>inputs 0x8021:8, condition"]
F0_O27["irreducible_state_machine / O27 INT_SUB<br/>ram:0x801a<br/>writes left<br/>inputs left, 0x1:4"]
F0_V6 -->|control / must| F0_O10
F0_V6 -->|control / must / unknown&#40;slice_loop_guard&#41;| F0_O10
F0_V7 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V35
F0_V7 -.->|PHI alternative / may / value:v9&#91;register:152:4&#93; != 0x0:4| F0_V35
F0_V7 -.->|PHI alternative / may| F0_V37
F0_V7 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V37
F0_V11 -->|control / must / unknown&#40;slice_loop_guard&#41;| F0_O18
F0_V11 -->|control / must / value:v9&#91;register:152:4&#93; != 0x0:4| F0_O18
F0_V12 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V32
F0_V12 -.->|PHI alternative / may / &#40;value:v9&#91;register:152:4&#93; != 0x0:4 &amp;&amp; value:v14&#91;register:152:4&#93; == 0x0:4&#41;| F0_V37
F0_V12 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V37
F0_V16 -->|control / must / &#40;value:v9&#91;register:152:4&#93; != 0x0:4 &amp;&amp; value:v14&#91;register:152:4&#93; == 0x0:4&#41;| F0_O26
F0_V16 -->|control / must| F0_O26
F0_V16 -->|control / must / unknown&#40;slice_loop_guard&#41;| F0_O26
F0_V17 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V32
F0_V17 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V35
F0_V32 -->|value / def-use / must| F0_O9
F0_V32 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O9
F0_V32 -->|value / def-use / must| F0_O11
F0_V32 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O11
F0_V35 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O17
F0_V35 -->|value / def-use / must / value:v9&#91;register:152:4&#93; != 0x0:4| F0_O17
F0_V35 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O19
F0_V35 -->|value / def-use / must / value:v9&#91;register:152:4&#93; != 0x0:4| F0_O19
F0_V37 -->|value / def-use / must / &#40;value:v9&#91;register:152:4&#93; != 0x0:4 &amp;&amp; value:v14&#91;register:152:4&#93; == 0x0:4&#41;| F0_O25
F0_V37 -->|value / def-use / must| F0_O25
F0_V37 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O25
F0_V37 -->|value / def-use / must / &#40;value:v9&#91;register:152:4&#93; != 0x0:4 &amp;&amp; value:v14&#91;register:152:4&#93; == 0x0:4&#41;| F0_O27
F0_V37 -->|value / def-use / must| F0_O27
F0_V37 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O27
F0_O9 -->|value / def-use / must| F0_V6
F0_O9 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V6
F0_O11 -->|value / def-use / must| F0_V7
F0_O11 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V7
F0_O17 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V11
F0_O17 -->|value / def-use / must / value:v9&#91;register:152:4&#93; != 0x0:4| F0_V11
F0_O19 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V12
F0_O19 -->|value / def-use / must / value:v9&#91;register:152:4&#93; != 0x0:4| F0_V12
F0_O25 -->|value / def-use / must / &#40;value:v9&#91;register:152:4&#93; != 0x0:4 &amp;&amp; value:v14&#91;register:152:4&#93; == 0x0:4&#41;| F0_V16
F0_O25 -->|value / def-use / must| F0_V16
F0_O25 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V16
F0_O27 -->|value / def-use / must / &#40;value:v9&#91;register:152:4&#93; != 0x0:4 &amp;&amp; value:v14&#91;register:152:4&#93; == 0x0:4&#41;| F0_V17
F0_O27 -->|value / def-use / must| F0_V17
F0_O27 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V17
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V32_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: loop_reaching_definition_cycle<br/>node: irreducible_state_machine / O10 CBRANCH<br/>ram:0x8009<br/>inputs 0x8021:8, condition<br/>guard: unknown<br/>certainty: unknown"}}
F0_O10 -.->|incomplete frontier| F0_V32_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V32_FORWARD_FRONTIER_0 traversalFrontier;
```

