# Global DFG Integration Report: GuardedRecursiveBitVectorTransformChainsKeepOperationsAndProvenance

A self-recursive function has a literal base return and two guarded recursive routes. Each route applies a full-width bit-vector transform chain to the exact child RAX result. The Global DFG summary must preserve the actual operation nodes and matched call provenance.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["recursive_bitvector_transform_return<br/>ram:0x2f8300"])
CALL_F1(["recursive_bitvector_transform_caller<br/>ram:0x2f8400"])
CALL_F0 -->|O7 at ram:0x2f8306 / direct| CALL_F0
CALL_F0 -->|O15 at ram:0x2f830e / direct| CALL_F0
CALL_F1 -->|O1 at ram:0x2f8400 / direct| CALL_F0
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
| recursive_bitvector_transform_return | none | no | none |
| recursive_bitvector_transform_caller | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| recursive_bitvector_transform_return | ram:0x2f8300 | 7 | 21 | 29 | 2 | 0 | yes |
| recursive_bitvector_transform_caller | ram:0x2f8400 | 2 | 3 | 4 | 1 | 0 | yes |

## Query observations

- The recursive function has an independent 0x41 base and two guarded recursive return routes.
- One route multiplies and ORs before left/right shifting with four-byte shift-count constants; the other XORs, arithmetic-right-shifts, and masks.
- The summary preserves every real arithmetic, bitwise, and shift operation plus the exact matched recursive call site.
- The optimized summary and recursive-reference resolver agree on the base and final computed producers and their guards.
- Backward traversal reaches both complete transform chains and the base producer; forward traversal reaches the caller's consumer.

## Function recursive_bitvector_transform_return

Entry: ram:0x2f8300; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t recursive_bitvector_transform_return(uint64_t value) {
    if (value == 0U) return UINT64_C(0x41);
    if (value == 1U) return ((int64_t)(recursive_bitvector_transform_return(value - 1U) ^ UINT64_C(0x55)) >> 1) & UINT64_C(0xff);
    return (((recursive_bitvector_transform_return(value - 1U) * 3U) | UINT64_C(0x10)) << 2U) >> 1U;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f8300 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2f8301 | 0 | CBRANCH | — | 0x2f8313:8, u_20:1 |
| ram:0x2f8302 | 0 | INT_EQUAL | u_21:1 | RCX, 0x1:8 |
| ram:0x2f8303 | 0 | CBRANCH | — | 0x2f830c:8, u_21:1 |
| ram:0x2f8304 | 0 | INT_SUB | u_28:8 | RCX, 0x1:8 |
| ram:0x2f8305 | 0 | COPY | RCX | u_28:8 |
| ram:0x2f8306 | 0 | CALL | — | 0x2f8300:8 |
| ram:0x2f8307 | 0 | INT_MULT | RAX | RAX, 0x3:8 |
| ram:0x2f8308 | 0 | INT_OR | RAX | RAX, 0x10:8 |
| ram:0x2f8309 | 0 | INT_LEFT | RAX | RAX, 0x2:4 |
| ram:0x2f830a | 0 | INT_RIGHT | RAX | RAX, 0x1:4 |
| ram:0x2f830b | 0 | RETURN | — | 0x0:8 |
| ram:0x2f830c | 0 | INT_SUB | u_28:8 | RCX, 0x1:8 |
| ram:0x2f830d | 0 | COPY | RCX | u_28:8 |
| ram:0x2f830e | 0 | CALL | — | 0x2f8300:8 |
| ram:0x2f830f | 0 | INT_XOR | RAX | RAX, 0x55:8 |
| ram:0x2f8310 | 0 | INT_SRIGHT | RAX | RAX, 0x1:4 |
| ram:0x2f8311 | 0 | INT_AND | RAX | RAX, 0xff:8 |
| ram:0x2f8312 | 0 | RETURN | — | 0x0:8 |
| ram:0x2f8313 | 0 | COPY | RAX | 0x41:8 |
| ram:0x2f8314 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x2f8300 … ram:0x2f8301\nops=2"]
F0_B2["B2\nram:0x2f8302 … ram:0x2f8303\nops=2"]
F0_B3["B3\nram:0x2f8304 … ram:0x2f8306\nops=3"]
F0_B4["B4\nram:0x2f8307 … ram:0x2f830b\nops=5"]
F0_B5["B5\nram:0x2f830c … ram:0x2f830e\nops=3"]
F0_B6["B6\nram:0x2f830f … ram:0x2f8312\nops=4"]
F0_B7["B7\nram:0x2f8313 … ram:0x2f8314\nops=2"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B7
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 taken / in-slot 0| F0_B5
F0_B2 -->|e5 fallthrough / in-slot 0| F0_B3
F0_B3 -->|e6 unconditional / in-slot 0| F0_B4
F0_B5 -->|e7 unconditional / in-slot 0| F0_B6
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B7 | 0 | taken | RCX == 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | RCX != 0x0:8 | no |
| e4 | B2 | 0 | B5 | 0 | taken | RCX == 0x1:8 | no |
| e5 | B2 | 1 | B3 | 0 | fallthrough | RCX != 0x1:8 | no |
| e6 | B3 | 0 | B4 | 0 | unconditional | true | no |
| e7 | B5 | 0 | B6 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nRAX"]
F0_V2["V2 call effect\nRAX"]
F0_V6["V6 SSA output\nRCX"]
F0_V10["V10 SSA output\nRAX"]
F0_V12["V12 SSA output\nRCX"]
F0_V15["V15 SSA output\nRAX"]
F0_V16["V16 SSA output\nRAX"]
F0_V17["V17 local entry\nRCX"]
class F0_V17 entryPoint;
F0_V18["V18 constant\n0x0:8\n0x0"]
class F0_V18 constantValue;
F0_V19["V19 constant\n0x2f8313:8\n0x2f8313"]
class F0_V19 constantValue;
F0_V20["V20 constant\n0x1:8\n0x1"]
class F0_V20 constantValue;
F0_V21["V21 constant\n0x2f830c:8\n0x2f830c"]
class F0_V21 constantValue;
F0_V22["V22 constant\n0x2f8300:8\n0x2f8300"]
class F0_V22 constantValue;
F0_V23["V23 constant\n0x3:8\n0x3"]
class F0_V23 constantValue;
F0_V24["V24 constant\n0x10:8\n0x10"]
class F0_V24 constantValue;
F0_V25["V25 constant\n0x2:4\n0x2"]
class F0_V25 constantValue;
F0_V26["V26 constant\n0x1:4\n0x1"]
class F0_V26 constantValue;
F0_V27["V27 constant\n0x55:8\n0x55"]
class F0_V27 constantValue;
F0_V28["V28 constant\n0xff:8\n0xff"]
class F0_V28 constantValue;
F0_V29["V29 constant\n0x41:8\n0x41"]
class F0_V29 constantValue;
F0_O1["O1 INT_EQUAL\nB1"]
F0_O2["O2 CBRANCH\nB1"]
F0_O3["O3 INT_EQUAL\nB2"]
F0_O4["O4 CBRANCH\nB2"]
F0_O5["O5 INT_SUB\nB3"]
F0_O6["O6 COPY\nB3"]
F0_O7["O7 CALL\nB3"]
F0_O8["O8 INT_MULT\nB4"]
F0_O9["O9 INT_OR\nB4"]
F0_O10["O10 INT_LEFT\nB4"]
F0_O11["O11 INT_RIGHT\nB4"]
F0_O12["O12 RETURN\nB4"]
F0_O13["O13 INT_SUB\nB5"]
F0_O14["O14 COPY\nB5"]
F0_O15["O15 CALL\nB5"]
F0_O16["O16 INT_XOR\nB6"]
F0_O17["O17 INT_SRIGHT\nB6"]
F0_O18["O18 INT_AND\nB6"]
F0_O19["O19 RETURN\nB6"]
F0_O20["O20 COPY\nB7"]
F0_O21["O21 RETURN\nB7"]
F0_V17 -->|input 0| F0_O1
F0_V18 -->|input 1| F0_O1
F0_V19 -->|input 0| F0_O2
F0_O1 -->|writes u_20:1 / input 1| F0_O2
F0_V17 -->|input 0| F0_O3
F0_V20 -->|input 1| F0_O3
F0_V21 -->|input 0| F0_O4
F0_O3 -->|writes u_21:1 / input 1| F0_O4
F0_V17 -->|input 0| F0_O5
F0_V20 -->|input 1| F0_O5
F0_O5 -->|writes u_28:8 / input 0| F0_O6
F0_O6 -->|writes RCX| F0_V6
F0_V22 -->|input 0| F0_O7
F0_V1 -->|input 0| F0_O8
F0_V23 -->|input 1| F0_O8
F0_O8 -->|writes RAX / input 0| F0_O9
F0_V24 -->|input 1| F0_O9
F0_O9 -->|writes RAX / input 0| F0_O10
F0_V25 -->|input 1| F0_O10
F0_O10 -->|writes RAX / input 0| F0_O11
F0_V26 -->|input 1| F0_O11
F0_O11 -->|writes RAX| F0_V10
F0_V18 -->|input 0| F0_O12
F0_V17 -->|input 0| F0_O13
F0_V20 -->|input 1| F0_O13
F0_O13 -->|writes u_28:8 / input 0| F0_O14
F0_O14 -->|writes RCX| F0_V12
F0_V22 -->|input 0| F0_O15
F0_V2 -->|input 0| F0_O16
F0_V27 -->|input 1| F0_O16
F0_O16 -->|writes RAX / input 0| F0_O17
F0_V26 -->|input 1| F0_O17
F0_O17 -->|writes RAX / input 0| F0_O18
F0_V28 -->|input 1| F0_O18
F0_O18 -->|writes RAX| F0_V15
F0_V18 -->|input 0| F0_O19
F0_V29 -->|input 0| F0_O20
F0_O20 -->|writes RAX| F0_V16
F0_V18 -->|input 0| F0_O21
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f8300 + 0 | INT_EQUAL | V17, V18 | V3 | true | exact under CFG |
| O2 | B1 | ram:0x2f8301 + 0 | CBRANCH | V19, V3 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f8302 + 0 | INT_EQUAL | V17, V20 | V4 | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B2 | ram:0x2f8303 + 0 | CBRANCH | V21, V4 | — | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B3 | ram:0x2f8304 + 0 | INT_SUB | V17, V20 | V5 | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O6 | B3 | ram:0x2f8305 + 0 | COPY | V5 | V6 | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O7 | B3 | ram:0x2f8306 + 0 | CALL | V22 | — | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O8 | B4 | ram:0x2f8307 + 0 | INT_MULT | V1, V23 | V7 | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O9 | B4 | ram:0x2f8308 + 0 | INT_OR | V7, V24 | V8 | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O10 | B4 | ram:0x2f8309 + 0 | INT_LEFT | V8, V25 | V9 | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O11 | B4 | ram:0x2f830a + 0 | INT_RIGHT | V9, V26 | V10 | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O12 | B4 | ram:0x2f830b + 0 | RETURN | V18 | — | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O13 | B5 | ram:0x2f830c + 0 | INT_SUB | V17, V20 | V11 | ((true && RCX != 0x0:8) && RCX == 0x1:8) | exact under CFG |
| O14 | B5 | ram:0x2f830d + 0 | COPY | V11 | V12 | ((true && RCX != 0x0:8) && RCX == 0x1:8) | exact under CFG |
| O15 | B5 | ram:0x2f830e + 0 | CALL | V22 | — | ((true && RCX != 0x0:8) && RCX == 0x1:8) | exact under CFG |
| O16 | B6 | ram:0x2f830f + 0 | INT_XOR | V2, V27 | V13 | ((true && RCX != 0x0:8) && RCX == 0x1:8) | exact under CFG |
| O17 | B6 | ram:0x2f8310 + 0 | INT_SRIGHT | V13, V26 | V14 | ((true && RCX != 0x0:8) && RCX == 0x1:8) | exact under CFG |
| O18 | B6 | ram:0x2f8311 + 0 | INT_AND | V14, V28 | V15 | ((true && RCX != 0x0:8) && RCX == 0x1:8) | exact under CFG |
| O19 | B6 | ram:0x2f8312 + 0 | RETURN | V18 | — | ((true && RCX != 0x0:8) && RCX == 0x1:8) | exact under CFG |
| O20 | B7 | ram:0x2f8313 + 0 | COPY | V29 | V16 | (true && RCX == 0x0:8) | exact under CFG |
| O21 | B7 | ram:0x2f8314 + 0 | RETURN | V18 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O7 | — |  | yes |
| V2 | call effect | RAX | O15 | — |  | yes |
| V3 | SSA output | u_20:1 | O1 | — |  | yes |
| V4 | SSA output | u_21:1 | O3 | — |  | yes |
| V5 | SSA output | u_28:8 | O5 | — |  | yes |
| V6 | SSA output | RCX | O6 | — |  | yes |
| V7 | SSA output | RAX | O8 | — |  | yes |
| V8 | SSA output | RAX | O9 | — |  | yes |
| V9 | SSA output | RAX | O10 | — |  | yes |
| V10 | SSA output | RAX | O11 | — |  | yes |
| V11 | SSA output | u_28:8 | O13 | — |  | yes |
| V12 | SSA output | RCX | O14 | — |  | yes |
| V13 | SSA output | RAX | O16 | — |  | yes |
| V14 | SSA output | RAX | O17 | — |  | yes |
| V15 | SSA output | RAX | O18 | — |  | yes |
| V16 | SSA output | RAX | O20 | — |  | yes |
| V17 | local entry | RCX | — | — |  | yes |
| V18 | constant | 0x0:8 | — | 0x0 |  | yes |
| V19 | constant | 0x2f8313:8 | — | 0x2f8313 |  | yes |
| V20 | constant | 0x1:8 | — | 0x1 |  | yes |
| V21 | constant | 0x2f830c:8 | — | 0x2f830c |  | yes |
| V22 | constant | 0x2f8300:8 | — | 0x2f8300 |  | yes |
| V23 | constant | 0x3:8 | — | 0x3 |  | yes |
| V24 | constant | 0x10:8 | — | 0x10 |  | yes |
| V25 | constant | 0x2:4 | — | 0x2 |  | yes |
| V26 | constant | 0x1:4 | — | 0x1 |  | yes |
| V27 | constant | 0x55:8 | — | 0x55 |  | yes |
| V28 | constant | 0xff:8 | — | 0xff |  | yes |
| V29 | constant | 0x41:8 | — | 0x41 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V17 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V3 | u_20:1 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V17 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V4 | u_21:1 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_SUB input[0] | V17 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O6 COPY input[0] | V5 | u_28:8 |
| RCX (register offset 0x8, 8 bytes) | O13 INT_SUB input[0] | V17 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O14 COPY input[0] | V11 | u_28:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| recursive_bitvector_transform_return@ram:3113728/g:1/call:3113734:0 | 0 | O7 | V22 | 0x2f8300 | virtual target/effect relation resolved at query time |
| recursive_bitvector_transform_return@ram:3113728/g:1/call:3113742:0 | 0 | O15 | V22 | 0x2f8300 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function recursive_bitvector_transform_caller

Entry: ram:0x2f8400; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t caller(void) {
    return recursive_bitvector_transform_return(unknown_value);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f8400 | 0 | CALL | — | 0x2f8300:8 |
| ram:0x2f8401 | 0 | COPY | u_40:8 | RAX |
| ram:0x2f8402 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x2f8400 … ram:0x2f8400\nops=1"]
F1_B2["B2\nram:0x2f8401 … ram:0x2f8402\nops=2"]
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
F1_V1["V1 call effect\nRAX"]
F1_V2["V2 SSA output\nu_40:8"]
F1_V3["V3 constant\n0x2f8300:8\n0x2f8300"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x0:8\n0x0"]
class F1_V4 constantValue;
F1_O1["O1 CALL\nB1"]
F1_O2["O2 COPY\nB2"]
F1_O3["O3 RETURN\nB2"]
F1_V3 -->|input 0| F1_O1
F1_V1 -->|input 0| F1_O2
F1_O2 -->|writes u_40:8| F1_V2
F1_V4 -->|input 0| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f8400 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f8401 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x2f8402 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_40:8 | O2 | — |  | yes |
| V3 | constant | 0x2f8300:8 | — | 0x2f8300 |  | yes |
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
| recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0 | 0 | O1 | V3 | 0x2f8300 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: recursive_bitvector_transform_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **partial**; reason: `call_depth_budget`; traversed states: **27**; nodes: **26**; edges: **26**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(("recursive_bitvector_transform_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F0_V1(["recursive_bitvector_transform_return / V1 call effect<br/>RAX<br/>def O7"])
F0_V2(["recursive_bitvector_transform_return / V2 call effect<br/>RAX<br/>def O15"])
F0_V7(["recursive_bitvector_transform_return / V7 SSA output<br/>RAX<br/>def O8"])
F0_V8(["recursive_bitvector_transform_return / V8 SSA output<br/>RAX<br/>def O9"])
F0_V9(["recursive_bitvector_transform_return / V9 SSA output<br/>RAX<br/>def O10"])
F0_V10(["recursive_bitvector_transform_return / V10 SSA output<br/>RAX<br/>def O11"])
F0_V13(["recursive_bitvector_transform_return / V13 SSA output<br/>RAX<br/>def O16"])
F0_V14(["recursive_bitvector_transform_return / V14 SSA output<br/>RAX<br/>def O17"])
F0_V15(["recursive_bitvector_transform_return / V15 SSA output<br/>RAX<br/>def O18"])
F0_V16(["recursive_bitvector_transform_return / V16 SSA output<br/>RAX<br/>def O20"])
F0_V23(["recursive_bitvector_transform_return / V23 constant<br/>0x3:8<br/>0x3"])
class F0_V23 constantValue;
F0_V24(["recursive_bitvector_transform_return / V24 constant<br/>0x10:8<br/>0x10"])
class F0_V24 constantValue;
F0_V25(["recursive_bitvector_transform_return / V25 constant<br/>0x2:4<br/>0x2"])
class F0_V25 constantValue;
F0_V26(["recursive_bitvector_transform_return / V26 constant<br/>0x1:4<br/>0x1"])
class F0_V26 constantValue;
F0_V27(["recursive_bitvector_transform_return / V27 constant<br/>0x55:8<br/>0x55"])
class F0_V27 constantValue;
F0_V28(["recursive_bitvector_transform_return / V28 constant<br/>0xff:8<br/>0xff"])
class F0_V28 constantValue;
F0_V29(["recursive_bitvector_transform_return / V29 constant<br/>0x41:8<br/>0x41"])
class F0_V29 constantValue;
F0_O8["recursive_bitvector_transform_return / O8 INT_MULT<br/>ram:0x2f8307<br/>writes RAX<br/>inputs RAX, 0x3:8"]
F0_O9["recursive_bitvector_transform_return / O9 INT_OR<br/>ram:0x2f8308<br/>writes RAX<br/>inputs RAX, 0x10:8"]
F0_O10["recursive_bitvector_transform_return / O10 INT_LEFT<br/>ram:0x2f8309<br/>writes RAX<br/>inputs RAX, 0x2:4"]
F0_O11["recursive_bitvector_transform_return / O11 INT_RIGHT<br/>ram:0x2f830a<br/>writes RAX<br/>inputs RAX, 0x1:4"]
F0_O16["recursive_bitvector_transform_return / O16 INT_XOR<br/>ram:0x2f830f<br/>writes RAX<br/>inputs RAX, 0x55:8"]
F0_O17["recursive_bitvector_transform_return / O17 INT_SRIGHT<br/>ram:0x2f8310<br/>writes RAX<br/>inputs RAX, 0x1:4"]
F0_O18["recursive_bitvector_transform_return / O18 INT_AND<br/>ram:0x2f8311<br/>writes RAX<br/>inputs RAX, 0xff:8"]
F0_O20["recursive_bitvector_transform_return / O20 COPY<br/>ram:0x2f8313<br/>writes RAX<br/>inputs 0x41:8"]
F0_O8 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_V1
F0_O16 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_V2
F0_O9 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_V7
F0_O10 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_V8
F0_O11 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_V9
F1_V1 -.->|call effect / return state / may / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_V10
F0_O17 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_V13
F0_O18 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_V14
F1_V1 -.->|call effect / return state / may / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_V15
F1_V1 -.->|call effect / return state / may / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_V16
F0_O8 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_V23
F0_O9 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_V24
F0_O10 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_V25
F0_O11 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_V26
F0_O17 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_V26
F0_O16 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_V27
F0_O18 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_V28
F0_O20 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_V29
F0_V7 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_O8
F0_V8 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_O9
F0_V9 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_O10
F0_V10 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_O11
F0_V13 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_O16
F0_V14 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_O17
F0_V15 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_O18
F0_V16 -->|value / def-use / must / &#40;target&#40;recursive_bitvector_transform_return@ram:3113728&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain recursive_bitvector_transform_caller@ram:3113984/g:2/call:3113984:0| F0_O20
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_budget<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(("recursive_bitvector_transform_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F1_V2(["recursive_bitvector_transform_caller / V2 SSA output<br/>u_40:8<br/>def O2"])
F1_O2["recursive_bitvector_transform_caller / O2 COPY<br/>ram:0x2f8401<br/>writes u_40:8<br/>inputs RAX"]
F1_V1 -->|value / def-use / must| F1_O2
F1_O2 -->|value / def-use / must| F1_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
