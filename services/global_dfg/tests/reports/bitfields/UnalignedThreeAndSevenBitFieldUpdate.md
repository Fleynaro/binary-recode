# Global DFG Integration Report: UnalignedThreeAndSevenBitFieldUpdate

Traces an unaligned three-bit and seven-bit field through construction, extraction, increment, masking, and re-insertion.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["packed_three_and_seven_bit_fields<br/>ram:0x1b000"])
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
| packed_three_and_seven_bit_fields | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| packed_three_and_seven_bit_fields | ram:0x1b000 | 1 | 15 | 25 | 0 | 1 | yes |

## Query observations

- Field A occupies bits [0,3), and field B occupies unaligned bits [3,10), crossing the byte boundary.
- AND/OR known-bit propagation removes the masked field-A dependency from the selected B-field route.
- INT_ADD is rendered as computed carry support; the output is not described as a copied field.
- The final shift maps source bits [0,7) exactly to packed bits [3,10).
- A backward query on the field-A mask reports a zero-fill frontier for [3,10) and never routes those bits from field A.

## Function packed_three_and_seven_bit_fields

Entry: ram:0x1b000; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint16_t update_fields(uint16_t old, uint16_t a, uint16_t b) {
    uint16_t packed = (old & 0xfc00u) | (a & 0x7u) | ((b & 0x7fu) << 3);
    uint16_t field_b = (packed >> 3) & 0x7fu;
    uint16_t next_b = (field_b + 1u) & 0x7fu;
    return (packed & 0xfc07u) | (next_b << 3);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1b000 | 0 | INT_AND | u_300:2 | register:0x200:2, 0x7:2 |
| ram:0x1b001 | 0 | INT_AND | u_302:2 | register:0x202:2, 0x7f:2 |
| ram:0x1b002 | 0 | INT_LEFT | u_304:2 | u_302:2, 0x3:2 |
| ram:0x1b003 | 0 | INT_OR | u_306:2 | u_300:2, u_304:2 |
| ram:0x1b004 | 0 | INT_AND | u_308:2 | register:0x204:2, 0xfc00:2 |
| ram:0x1b005 | 0 | INT_OR | u_30a:2 | u_306:2, u_308:2 |
| ram:0x1b006 | 0 | INT_RIGHT | u_30c:2 | u_30a:2, 0x3:2 |
| ram:0x1b007 | 0 | INT_AND | u_30e:2 | u_30c:2, 0x7f:2 |
| ram:0x1b008 | 0 | INT_ADD | u_310:2 | u_30e:2, 0x1:2 |
| ram:0x1b009 | 0 | INT_AND | u_312:2 | u_310:2, 0x7f:2 |
| ram:0x1b00a | 0 | INT_LEFT | u_314:2 | u_312:2, 0x3:2 |
| ram:0x1b00b | 0 | INT_AND | u_316:2 | u_30a:2, 0xfc07:2 |
| ram:0x1b00c | 0 | INT_OR | u_318:2 | u_316:2, u_314:2 |
| ram:0x1b00d | 0 | STORE | — | 0x1:8, 0x8000:8, u_318:2 |
| ram:0x1b00e | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x1b000 … ram:0x1b00e\nops=15"]
F0_ENTRY -->|entry e1| F0_B1
class F0_ENTRY entryPoint;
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
F0_V14["V14 local entry\nregister:0x200:2"]
class F0_V14 entryPoint;
F0_V15["V15 constant\n0x7:2\n0x7"]
class F0_V15 constantValue;
F0_V16["V16 local entry\nregister:0x202:2"]
class F0_V16 entryPoint;
F0_V17["V17 constant\n0x7f:2\n0x7f"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0x3:2\n0x3"]
class F0_V18 constantValue;
F0_V19["V19 local entry\nregister:0x204:2"]
class F0_V19 entryPoint;
F0_V20["V20 constant\n0xfc00:2\n0xfc00"]
class F0_V20 constantValue;
F0_V21["V21 constant\n0x1:2\n0x1"]
class F0_V21 constantValue;
F0_V22["V22 constant\n0xfc07:2\n0xfc07"]
class F0_V22 constantValue;
F0_V23["V23 constant\n0x1:8\n0x1"]
class F0_V23 constantValue;
F0_V24["V24 constant\n0x8000:8\n0x8000"]
class F0_V24 constantValue;
F0_V25["V25 constant\n0x0:8\n0x0"]
class F0_V25 constantValue;
F0_O1["O1 INT_AND\nB1"]
F0_O2["O2 INT_AND\nB1"]
F0_O3["O3 INT_LEFT\nB1"]
F0_O4["O4 INT_OR\nB1"]
F0_O5["O5 INT_AND\nB1"]
F0_O6["O6 INT_OR\nB1"]
F0_O7["O7 INT_RIGHT\nB1"]
F0_O8["O8 INT_AND\nB1"]
F0_O9["O9 INT_ADD\nB1"]
F0_O10["O10 INT_AND\nB1"]
F0_O11["O11 INT_LEFT\nB1"]
F0_O12["O12 INT_AND\nB1"]
F0_O13["O13 INT_OR\nB1"]
F0_O14["O14 STORE\nB1"]
class F0_O14 loadStoreOperation;
F0_O15["O15 RETURN\nB1"]
F0_V14 -->|input 0| F0_O1
F0_V15 -->|input 1| F0_O1
F0_V16 -->|input 0| F0_O2
F0_V17 -->|input 1| F0_O2
F0_O2 -->|writes u_302:2 / input 0| F0_O3
F0_V18 -->|input 1| F0_O3
F0_O1 -->|writes u_300:2 / input 0| F0_O4
F0_O3 -->|writes u_304:2 / input 1| F0_O4
F0_V19 -->|input 0| F0_O5
F0_V20 -->|input 1| F0_O5
F0_O4 -->|writes u_306:2 / input 0| F0_O6
F0_O5 -->|writes u_308:2 / input 1| F0_O6
F0_O6 -->|writes u_30a:2 / input 0| F0_O7
F0_V18 -->|input 1| F0_O7
F0_O7 -->|writes u_30c:2 / input 0| F0_O8
F0_V17 -->|input 1| F0_O8
F0_O8 -->|writes u_30e:2 / input 0| F0_O9
F0_V21 -->|input 1| F0_O9
F0_O9 -->|writes u_310:2 / input 0| F0_O10
F0_V17 -->|input 1| F0_O10
F0_O10 -->|writes u_312:2 / input 0| F0_O11
F0_V18 -->|input 1| F0_O11
F0_O6 -->|writes u_30a:2 / input 0| F0_O12
F0_V22 -->|input 1| F0_O12
F0_O12 -->|writes u_316:2 / input 0| F0_O13
F0_O11 -->|writes u_314:2 / input 1| F0_O13
F0_V23 -->|input 0| F0_O14
F0_V24 -->|input 1| F0_O14
F0_O13 -->|writes u_318:2 / input 2| F0_O14
F0_V25 -->|input 0| F0_O15
F0_GM_ram_32768_2{{"GLOBAL ram [0x8000, 0x8002&#41;"}}
class F0_GM_ram_32768_2 globalMemory;
F0_O14 -->|STORE writes ram:0x8000 &#40;2 bytes&#41;| F0_GM_ram_32768_2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1b000 + 0 | INT_AND | V14, V15 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x1b001 + 0 | INT_AND | V16, V17 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x1b002 + 0 | INT_LEFT | V2, V18 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x1b003 + 0 | INT_OR | V1, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x1b004 + 0 | INT_AND | V19, V20 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x1b005 + 0 | INT_OR | V4, V5 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x1b006 + 0 | INT_RIGHT | V6, V18 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x1b007 + 0 | INT_AND | V7, V17 | V8 | true | exact under CFG |
| O9 | B1 | ram:0x1b008 + 0 | INT_ADD | V8, V21 | V9 | true | exact under CFG |
| O10 | B1 | ram:0x1b009 + 0 | INT_AND | V9, V17 | V10 | true | exact under CFG |
| O11 | B1 | ram:0x1b00a + 0 | INT_LEFT | V10, V18 | V11 | true | exact under CFG |
| O12 | B1 | ram:0x1b00b + 0 | INT_AND | V6, V22 | V12 | true | exact under CFG |
| O13 | B1 | ram:0x1b00c + 0 | INT_OR | V12, V11 | V13 | true | exact under CFG |
| O14 | B1 | ram:0x1b00d + 0 | STORE | V23, V24, V13 | — | true | exact under CFG |
| O15 | B1 | ram:0x1b00e + 0 | RETURN | V25 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_300:2 | O1 | — |  | yes |
| V2 | SSA output | u_302:2 | O2 | — |  | yes |
| V3 | SSA output | u_304:2 | O3 | — |  | yes |
| V4 | SSA output | u_306:2 | O4 | — |  | yes |
| V5 | SSA output | u_308:2 | O5 | — |  | yes |
| V6 | SSA output | u_30a:2 | O6 | — |  | yes |
| V7 | SSA output | u_30c:2 | O7 | — |  | yes |
| V8 | SSA output | u_30e:2 | O8 | — |  | yes |
| V9 | SSA output | u_310:2 | O9 | — |  | yes |
| V10 | SSA output | u_312:2 | O10 | — |  | yes |
| V11 | SSA output | u_314:2 | O11 | — |  | yes |
| V12 | SSA output | u_316:2 | O12 | — |  | yes |
| V13 | SSA output | u_318:2 | O13 | — |  | yes |
| V14 | local entry | register:0x200:2 | — | — |  | yes |
| V15 | constant | 0x7:2 | — | 0x7 |  | yes |
| V16 | local entry | register:0x202:2 | — | — |  | yes |
| V17 | constant | 0x7f:2 | — | 0x7f |  | yes |
| V18 | constant | 0x3:2 | — | 0x3 |  | yes |
| V19 | local entry | register:0x204:2 | — | — |  | yes |
| V20 | constant | 0xfc00:2 | — | 0xfc00 |  | yes |
| V21 | constant | 0x1:2 | — | 0x1 |  | yes |
| V22 | constant | 0xfc07:2 | — | 0xfc07 |  | yes |
| V23 | constant | 0x1:8 | — | 0x1 |  | yes |
| V24 | constant | 0x8000:8 | — | 0x8000 |  | yes |
| V25 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| unnamed register slice (register offset 0x200, 2 bytes) | O1 INT_AND input[0] | V14 | unnamed register slice (register offset 0x200, 2 bytes) |
| unnamed register slice (register offset 0x202, 2 bytes) | O2 INT_AND input[0] | V16 | unnamed register slice (register offset 0x202, 2 bytes) |
| unnamed register slice (register offset 0x202, 2 bytes) | O3 INT_LEFT input[0] | V2 | u_302:2 |
| unnamed register slice (register offset 0x200, 2 bytes) | O4 INT_OR input[0] | V1 | u_300:2 |
| unnamed register slice (register offset 0x202, 2 bytes) | O4 INT_OR input[1] | V3 | u_304:2 |
| unnamed register slice (register offset 0x204, 2 bytes) | O5 INT_AND input[0] | V19 | unnamed register slice (register offset 0x204, 2 bytes) |
| unnamed register slice (register offset 0x200, 2 bytes) | O6 INT_OR input[0] | V4 | u_306:2 |
| unnamed register slice (register offset 0x202, 2 bytes) | O6 INT_OR input[0] | V4 | u_306:2 |
| unnamed register slice (register offset 0x204, 2 bytes) | O6 INT_OR input[1] | V5 | u_308:2 |
| unnamed register slice (register offset 0x200, 2 bytes) | O7 INT_RIGHT input[0] | V6 | u_30a:2 |
| unnamed register slice (register offset 0x202, 2 bytes) | O7 INT_RIGHT input[0] | V6 | u_30a:2 |
| unnamed register slice (register offset 0x204, 2 bytes) | O7 INT_RIGHT input[0] | V6 | u_30a:2 |
| unnamed register slice (register offset 0x200, 2 bytes) | O8 INT_AND input[0] | V7 | u_30c:2 |
| unnamed register slice (register offset 0x202, 2 bytes) | O8 INT_AND input[0] | V7 | u_30c:2 |
| unnamed register slice (register offset 0x204, 2 bytes) | O8 INT_AND input[0] | V7 | u_30c:2 |
| unnamed register slice (register offset 0x200, 2 bytes) | O9 INT_ADD input[0] | V8 | u_30e:2 |
| unnamed register slice (register offset 0x202, 2 bytes) | O9 INT_ADD input[0] | V8 | u_30e:2 |
| unnamed register slice (register offset 0x204, 2 bytes) | O9 INT_ADD input[0] | V8 | u_30e:2 |
| unnamed register slice (register offset 0x200, 2 bytes) | O10 INT_AND input[0] | V9 | u_310:2 |
| unnamed register slice (register offset 0x202, 2 bytes) | O10 INT_AND input[0] | V9 | u_310:2 |
| unnamed register slice (register offset 0x204, 2 bytes) | O10 INT_AND input[0] | V9 | u_310:2 |
| unnamed register slice (register offset 0x200, 2 bytes) | O11 INT_LEFT input[0] | V10 | u_312:2 |
| unnamed register slice (register offset 0x202, 2 bytes) | O11 INT_LEFT input[0] | V10 | u_312:2 |
| unnamed register slice (register offset 0x204, 2 bytes) | O11 INT_LEFT input[0] | V10 | u_312:2 |
| unnamed register slice (register offset 0x200, 2 bytes) | O12 INT_AND input[0] | V6 | u_30a:2 |
| unnamed register slice (register offset 0x202, 2 bytes) | O12 INT_AND input[0] | V6 | u_30a:2 |
| unnamed register slice (register offset 0x204, 2 bytes) | O12 INT_AND input[0] | V6 | u_30a:2 |
| unnamed register slice (register offset 0x200, 2 bytes) | O13 INT_OR input[0] | V12 | u_316:2 |
| unnamed register slice (register offset 0x202, 2 bytes) | O13 INT_OR input[0] | V12 | u_316:2 |
| unnamed register slice (register offset 0x204, 2 bytes) | O13 INT_OR input[0] | V12 | u_316:2 |
| unnamed register slice (register offset 0x200, 2 bytes) | O13 INT_OR input[1] | V11 | u_314:2 |
| unnamed register slice (register offset 0x202, 2 bytes) | O13 INT_OR input[1] | V11 | u_314:2 |
| unnamed register slice (register offset 0x204, 2 bytes) | O13 INT_OR input[1] | V11 | u_314:2 |
| unnamed register slice (register offset 0x200, 2 bytes) | O14 STORE input[2] | V13 | u_318:2 |
| unnamed register slice (register offset 0x202, 2 bytes) | O14 STORE input[2] | V13 | u_318:2 |
| unnamed register slice (register offset 0x204, 2 bytes) | O14 STORE input[2] | V13 | u_318:2 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| unnamed register slice (register offset 0x200, 2 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x200, 6 bytes) | must read | 6 adjacent byte-level facts |
| unnamed register slice (register offset 0x202, 2 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x204, 2 bytes) | must read | Exact tracked range |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O14 | STORE | V24 | V13 | 2 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: packed_three_and_seven_bit_fields / V13 SSA output / u_318:2

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **38**; nodes: **35**; edges: **39**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["packed_three_and_seven_bit_fields / V1 SSA output<br/>u_300:2<br/>def O1"])
F0_V2(["packed_three_and_seven_bit_fields / V2 SSA output<br/>u_302:2<br/>def O2"])
F0_V3(["packed_three_and_seven_bit_fields / V3 SSA output<br/>u_304:2<br/>def O3"])
F0_V4(["packed_three_and_seven_bit_fields / V4 SSA output<br/>u_306:2<br/>def O4"])
F0_V5(["packed_three_and_seven_bit_fields / V5 SSA output<br/>u_308:2<br/>def O5"])
F0_V6(["packed_three_and_seven_bit_fields / V6 SSA output<br/>u_30a:2<br/>def O6"])
F0_V7(["packed_three_and_seven_bit_fields / V7 SSA output<br/>u_30c:2<br/>def O7"])
F0_V8(["packed_three_and_seven_bit_fields / V8 SSA output<br/>u_30e:2<br/>def O8"])
F0_V9(["packed_three_and_seven_bit_fields / V9 SSA output<br/>u_310:2<br/>def O9"])
F0_V10(["packed_three_and_seven_bit_fields / V10 SSA output<br/>u_312:2<br/>def O10"])
F0_V11(["packed_three_and_seven_bit_fields / V11 SSA output<br/>u_314:2<br/>def O11"])
F0_V12(["packed_three_and_seven_bit_fields / V12 SSA output<br/>u_316:2<br/>def O12"])
F0_V13(("packed_three_and_seven_bit_fields / V13 SSA output<br/>u_318:2<br/>def O13<br/>[TRAVERSAL ORIGIN]"))
class F0_V13 traversalOrigin;
F0_V14(["packed_three_and_seven_bit_fields / V14 local entry<br/>register:0x200:2"])
class F0_V14 entryPoint;
F0_V15(["packed_three_and_seven_bit_fields / V15 constant<br/>0x7:2<br/>0x7"])
class F0_V15 constantValue;
F0_V16(["packed_three_and_seven_bit_fields / V16 local entry<br/>register:0x202:2"])
class F0_V16 entryPoint;
F0_V17(["packed_three_and_seven_bit_fields / V17 constant<br/>0x7f:2<br/>0x7f"])
class F0_V17 constantValue;
F0_V18(["packed_three_and_seven_bit_fields / V18 constant<br/>0x3:2<br/>0x3"])
class F0_V18 constantValue;
F0_V19(["packed_three_and_seven_bit_fields / V19 local entry<br/>register:0x204:2"])
class F0_V19 entryPoint;
F0_V20(["packed_three_and_seven_bit_fields / V20 constant<br/>0xfc00:2<br/>0xfc00"])
class F0_V20 constantValue;
F0_V21(["packed_three_and_seven_bit_fields / V21 constant<br/>0x1:2<br/>0x1"])
class F0_V21 constantValue;
F0_V22(["packed_three_and_seven_bit_fields / V22 constant<br/>0xfc07:2<br/>0xfc07"])
class F0_V22 constantValue;
F0_O1["packed_three_and_seven_bit_fields / O1 INT_AND<br/>ram:0x1b000<br/>writes u_300:2<br/>inputs register:0x200:2, 0x7:2"]
F0_O2["packed_three_and_seven_bit_fields / O2 INT_AND<br/>ram:0x1b001<br/>writes u_302:2<br/>inputs register:0x202:2, 0x7f:2"]
F0_O3["packed_three_and_seven_bit_fields / O3 INT_LEFT<br/>ram:0x1b002<br/>writes u_304:2<br/>inputs u_302:2, 0x3:2"]
F0_O4["packed_three_and_seven_bit_fields / O4 INT_OR<br/>ram:0x1b003<br/>writes u_306:2<br/>inputs u_300:2, u_304:2"]
F0_O5["packed_three_and_seven_bit_fields / O5 INT_AND<br/>ram:0x1b004<br/>writes u_308:2<br/>inputs register:0x204:2, 0xfc00:2"]
F0_O6["packed_three_and_seven_bit_fields / O6 INT_OR<br/>ram:0x1b005<br/>writes u_30a:2<br/>inputs u_306:2, u_308:2"]
F0_O7["packed_three_and_seven_bit_fields / O7 INT_RIGHT<br/>ram:0x1b006<br/>writes u_30c:2<br/>inputs u_30a:2, 0x3:2"]
F0_O8["packed_three_and_seven_bit_fields / O8 INT_AND<br/>ram:0x1b007<br/>writes u_30e:2<br/>inputs u_30c:2, 0x7f:2"]
F0_O9["packed_three_and_seven_bit_fields / O9 INT_ADD<br/>ram:0x1b008<br/>writes u_310:2<br/>inputs u_30e:2, 0x1:2"]
F0_O10["packed_three_and_seven_bit_fields / O10 INT_AND<br/>ram:0x1b009<br/>writes u_312:2<br/>inputs u_310:2, 0x7f:2"]
F0_O11["packed_three_and_seven_bit_fields / O11 INT_LEFT<br/>ram:0x1b00a<br/>writes u_314:2<br/>inputs u_312:2, 0x3:2"]
F0_O12["packed_three_and_seven_bit_fields / O12 INT_AND<br/>ram:0x1b00b<br/>writes u_316:2<br/>inputs u_30a:2, 0xfc07:2"]
F0_O13["packed_three_and_seven_bit_fields / O13 INT_OR<br/>ram:0x1b00c<br/>writes u_318:2<br/>inputs u_316:2, u_314:2"]
F0_O4 -->|value / def-use / must| F0_V1
F0_O3 -->|value / def-use / must| F0_V2
F0_O4 -->|value / def-use / must| F0_V3
F0_O6 -->|value / def-use / must| F0_V4
F0_O6 -->|value / def-use / must| F0_V5
F0_O7 -->|value / def-use / must| F0_V6
F0_O12 -->|value / def-use / must| F0_V6
F0_O8 -->|value / def-use / must| F0_V7
F0_O9 -->|value / def-use / must| F0_V8
F0_O10 -->|value / def-use / must| F0_V9
F0_O11 -->|value / def-use / must| F0_V10
F0_O13 -->|value / def-use / must| F0_V11
F0_O13 -->|value / def-use / must| F0_V12
F0_O1 -->|value / def-use / must| F0_V14
F0_O1 -->|value / def-use / must| F0_V15
F0_O2 -->|value / def-use / must| F0_V16
F0_O2 -->|value / def-use / must| F0_V17
F0_O8 -->|value / def-use / must| F0_V17
F0_O10 -->|value / def-use / must| F0_V17
F0_O3 -->|value / def-use / must| F0_V18
F0_O7 -->|value / def-use / must| F0_V18
F0_O11 -->|value / def-use / must| F0_V18
F0_O5 -->|value / def-use / must| F0_V19
F0_O5 -->|value / def-use / must| F0_V20
F0_O9 -->|value / def-use / must| F0_V21
F0_O12 -->|value / def-use / must| F0_V22
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
F0_V3 -->|value / def-use / must| F0_O3
F0_V4 -->|value / def-use / must| F0_O4
F0_V5 -->|value / def-use / must| F0_O5
F0_V6 -->|value / def-use / must| F0_O6
F0_V7 -->|value / def-use / must| F0_O7
F0_V8 -->|value / def-use / must| F0_O8
F0_V9 -->|value / def-use / must| F0_O9
F0_V10 -->|value / def-use / must| F0_O10
F0_V11 -->|value / def-use / must| F0_O11
F0_V12 -->|value / def-use / must| F0_O12
F0_V13 -->|value / def-use / must| F0_O13
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V13_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V13_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **2**; nodes: **2**; edges: **1**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V13(("packed_three_and_seven_bit_fields / V13 SSA output<br/>u_318:2<br/>def O13<br/>[TRAVERSAL ORIGIN]"))
class F0_V13 traversalOrigin;
F0_O14["packed_three_and_seven_bit_fields / O14 STORE<br/>ram:0x1b00d<br/>inputs 0x1:8, 0x8000:8, u_318:2"]
class F0_O14 loadStoreOperation;
F0_V13 -->|value / def-use / must| F0_O14
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: packed_three_and_seven_bit_fields / V16 / register:0x202:2 / selected bits [0,7)

#### Backward value-flow traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N0(["packed_three_and_seven_bit_fields / V16 local entry<br/>register:0x202:2<br/>selected bits [0,7&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_FRONTIER0(["External or unresolved source frontier"])
VF0_B_STOP0(["Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: packed_three_and_seven_bit_fields / V16 local entry<br/>register:0x202:2<br/>selected bits: [0,7&#41;<br/>certainty: unknown"])
VF0_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,7&#41; / role payload / Function-entry value has no matched caller binding in the installed graph set / mapping unresolved / unknown| VF0_B_FRONTIER0
VF0_B_N0 -.->|incomplete frontier / no_caller_for_implicit_entry / unknown| VF0_B_STOP0
class VF0_B_N0 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_B_FRONTIER0 flowFrontier;
class VF0_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **11**; transitions: **11**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N11(["packed_three_and_seven_bit_fields / O14 STORE<br/>ram:0x1b00d<br/>inputs 0x1:8, 0x8000:8, u_318:2<br/>selected bits [3,10&#41;"])
VF0_F_N7(["packed_three_and_seven_bit_fields / V10 SSA output<br/>u_312:2<br/>def O10<br/>selected bits [0,7&#41;"])
VF0_F_N9(["packed_three_and_seven_bit_fields / V11 SSA output<br/>u_314:2<br/>def O11<br/>selected bits [3,10&#41;"])
VF0_F_N10(["packed_three_and_seven_bit_fields / V13 SSA output<br/>u_318:2<br/>def O13<br/>selected bits [3,10&#41;"])
VF0_F_N12(["packed_three_and_seven_bit_fields / V16 local entry<br/>register:0x202:2<br/>selected bits [0,7&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_F_N1(["packed_three_and_seven_bit_fields / V2 SSA output<br/>u_302:2<br/>def O2<br/>selected bits [0,7&#41;"])
VF0_F_N0(["packed_three_and_seven_bit_fields / V3 SSA output<br/>u_304:2<br/>def O3<br/>selected bits [3,10&#41;"])
VF0_F_N2(["packed_three_and_seven_bit_fields / V4 SSA output<br/>u_306:2<br/>def O4<br/>selected bits [3,10&#41;"])
VF0_F_N3(["packed_three_and_seven_bit_fields / V6 SSA output<br/>u_30a:2<br/>def O6<br/>selected bits [3,10&#41;"])
VF0_F_N4(["packed_three_and_seven_bit_fields / V7 SSA output<br/>u_30c:2<br/>def O7<br/>selected bits [0,7&#41;"])
VF0_F_N5(["packed_three_and_seven_bit_fields / V8 SSA output<br/>u_30e:2<br/>def O8<br/>selected bits [0,7&#41;"])
VF0_F_N6(["packed_three_and_seven_bit_fields / V9 SSA output<br/>u_310:2<br/>def O9<br/>selected bits [0,16&#41;"])
VF0_F_N8(["packed_three_and_seven_bit_fields / V9 SSA output<br/>u_310:2<br/>def O9<br/>selected bits [0,7&#41;"])
VF0_F_N1 -->|extract/compose / source bits &#91;0,7&#41; to destination bits &#91;3,10&#41; / INT_LEFT / role payload / INT_LEFT moves bits toward more significant positions / witnessed by packed_three_and_seven_bit_fields / O3 INT_LEFT<br/>ram:0x1b002<br/>writes u_304:2<br/>inputs u_302:2, 0x3:2| VF0_F_N0
VF0_F_N0 -->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / INT_OR / role payload / INT_OR constant-bit mapping / witnessed by packed_three_and_seven_bit_fields / O4 INT_OR<br/>ram:0x1b003<br/>writes u_306:2<br/>inputs u_300:2, u_304:2| VF0_F_N2
VF0_F_N2 -->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / INT_OR / role payload / INT_OR constant-bit mapping / witnessed by packed_three_and_seven_bit_fields / O6 INT_OR<br/>ram:0x1b005<br/>writes u_30a:2<br/>inputs u_306:2, u_308:2| VF0_F_N3
VF0_F_N3 -->|extract/compose / source bits &#91;3,10&#41; to destination bits &#91;0,7&#41; / INT_RIGHT / role payload / INT_RIGHT selects the source bit positions / witnessed by packed_three_and_seven_bit_fields / O7 INT_RIGHT<br/>ram:0x1b006<br/>writes u_30c:2<br/>inputs u_30a:2, 0x3:2| VF0_F_N4
VF0_F_N4 -->|exact identity / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by packed_three_and_seven_bit_fields / O8 INT_AND<br/>ram:0x1b007<br/>writes u_30e:2<br/>inputs u_30c:2, 0x7f:2| VF0_F_N5
VF0_F_N5 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,7&#41; to destination bits &#91;0,16&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by packed_three_and_seven_bit_fields / O9 INT_ADD<br/>ram:0x1b008<br/>writes u_310:2<br/>inputs u_30e:2, 0x1:2| VF0_F_N6
VF0_F_N8 -->|exact identity / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by packed_three_and_seven_bit_fields / O10 INT_AND<br/>ram:0x1b009<br/>writes u_312:2<br/>inputs u_310:2, 0x7f:2| VF0_F_N7
VF0_F_N7 -->|extract/compose / source bits &#91;0,7&#41; to destination bits &#91;3,10&#41; / INT_LEFT / role payload / INT_LEFT moves bits toward more significant positions / witnessed by packed_three_and_seven_bit_fields / O11 INT_LEFT<br/>ram:0x1b00a<br/>writes u_314:2<br/>inputs u_312:2, 0x3:2| VF0_F_N9
VF0_F_N9 -->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / INT_OR / role payload / INT_OR constant-bit mapping / witnessed by packed_three_and_seven_bit_fields / O13 INT_OR<br/>ram:0x1b00c<br/>writes u_318:2<br/>inputs u_316:2, u_314:2| VF0_F_N10
VF0_F_N10 -->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by packed_three_and_seven_bit_fields / O14 STORE<br/>ram:0x1b00d<br/>inputs 0x1:8, 0x8000:8, u_318:2| VF0_F_N11
VF0_F_N12 -->|exact identity / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by packed_three_and_seven_bit_fields / O2 INT_AND<br/>ram:0x1b001<br/>writes u_302:2<br/>inputs register:0x202:2, 0x7f:2| VF0_F_N1
class VF0_F_N11 loadStoreOperation;
class VF0_F_N12 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 2: packed_three_and_seven_bit_fields / V13 / u_318:2 / selected bits [3,10)

#### Backward value-flow traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; visited states: **12**; transitions: **12**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N7(["packed_three_and_seven_bit_fields / V10 SSA output<br/>u_312:2<br/>def O10<br/>selected bits [0,7&#41;"])
VF1_B_N8(["packed_three_and_seven_bit_fields / V11 SSA output<br/>u_314:2<br/>def O11<br/>selected bits [3,10&#41;"])
VF1_B_N9(["packed_three_and_seven_bit_fields / V13 SSA output<br/>u_318:2<br/>def O13<br/>selected bits [3,10&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_B_N10(["packed_three_and_seven_bit_fields / V16 local entry<br/>register:0x202:2<br/>selected bits [0,7&#41;"])
VF1_B_N1(["packed_three_and_seven_bit_fields / V2 SSA output<br/>u_302:2<br/>def O2<br/>selected bits [0,7&#41;"])
VF1_B_N11(["packed_three_and_seven_bit_fields / V21 constant<br/>0x1:2<br/>0x1<br/>selected bits [0,7&#41;"])
VF1_B_N0(["packed_three_and_seven_bit_fields / V3 SSA output<br/>u_304:2<br/>def O3<br/>selected bits [3,10&#41;"])
VF1_B_N2(["packed_three_and_seven_bit_fields / V4 SSA output<br/>u_306:2<br/>def O4<br/>selected bits [3,10&#41;"])
VF1_B_N3(["packed_three_and_seven_bit_fields / V6 SSA output<br/>u_30a:2<br/>def O6<br/>selected bits [3,10&#41;"])
VF1_B_N4(["packed_three_and_seven_bit_fields / V7 SSA output<br/>u_30c:2<br/>def O7<br/>selected bits [0,7&#41;"])
VF1_B_N5(["packed_three_and_seven_bit_fields / V8 SSA output<br/>u_30e:2<br/>def O8<br/>selected bits [0,7&#41;"])
VF1_B_N6(["packed_three_and_seven_bit_fields / V9 SSA output<br/>u_310:2<br/>def O9<br/>selected bits [0,7&#41;"])
VF1_B_FRONTIER11(["External or unresolved source frontier"])
VF1_B_STOP0(["Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: packed_three_and_seven_bit_fields / V16 local entry<br/>register:0x202:2<br/>selected bits: [0,7&#41;<br/>certainty: unknown"])
VF1_B_N0 -->|extract/compose / source bits &#91;0,7&#41; to destination bits &#91;3,10&#41; / INT_LEFT / role payload / INT_LEFT preimage / witnessed by packed_three_and_seven_bit_fields / O3 INT_LEFT<br/>ram:0x1b002<br/>writes u_304:2<br/>inputs u_302:2, 0x3:2| VF1_B_N1
VF1_B_N2 -->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / INT_OR / role payload / INT_OR constant-bit mapping / witnessed by packed_three_and_seven_bit_fields / O4 INT_OR<br/>ram:0x1b003<br/>writes u_306:2<br/>inputs u_300:2, u_304:2| VF1_B_N0
VF1_B_N3 -->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / INT_OR / role payload / INT_OR constant-bit mapping / witnessed by packed_three_and_seven_bit_fields / O6 INT_OR<br/>ram:0x1b005<br/>writes u_30a:2<br/>inputs u_306:2, u_308:2| VF1_B_N2
VF1_B_N4 -->|extract/compose / source bits &#91;3,10&#41; to destination bits &#91;0,7&#41; / INT_RIGHT / role payload / INT_RIGHT selects the source bit positions / witnessed by packed_three_and_seven_bit_fields / O7 INT_RIGHT<br/>ram:0x1b006<br/>writes u_30c:2<br/>inputs u_30a:2, 0x3:2| VF1_B_N3
VF1_B_N5 -->|exact identity / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by packed_three_and_seven_bit_fields / O8 INT_AND<br/>ram:0x1b007<br/>writes u_30e:2<br/>inputs u_30c:2, 0x7f:2| VF1_B_N4
VF1_B_N6 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / INT_ADD / role payload / INT_ADD output may depend on all lower input bits / conservative support / witnessed by packed_three_and_seven_bit_fields / O9 INT_ADD<br/>ram:0x1b008<br/>writes u_310:2<br/>inputs u_30e:2, 0x1:2| VF1_B_N5
VF1_B_N7 -->|exact identity / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by packed_three_and_seven_bit_fields / O10 INT_AND<br/>ram:0x1b009<br/>writes u_312:2<br/>inputs u_310:2, 0x7f:2| VF1_B_N6
VF1_B_N8 -->|extract/compose / source bits &#91;0,7&#41; to destination bits &#91;3,10&#41; / INT_LEFT / role payload / INT_LEFT preimage / witnessed by packed_three_and_seven_bit_fields / O11 INT_LEFT<br/>ram:0x1b00a<br/>writes u_314:2<br/>inputs u_312:2, 0x3:2| VF1_B_N7
VF1_B_N9 -->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / INT_OR / role payload / INT_OR constant-bit mapping / witnessed by packed_three_and_seven_bit_fields / O13 INT_OR<br/>ram:0x1b00c<br/>writes u_318:2<br/>inputs u_316:2, u_314:2| VF1_B_N8
VF1_B_N1 -->|exact identity / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by packed_three_and_seven_bit_fields / O2 INT_AND<br/>ram:0x1b001<br/>writes u_302:2<br/>inputs register:0x202:2, 0x7f:2| VF1_B_N10
VF1_B_N6 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / INT_ADD / role payload / INT_ADD output may depend on all lower input bits / conservative support / witnessed by packed_three_and_seven_bit_fields / O9 INT_ADD<br/>ram:0x1b008<br/>writes u_310:2<br/>inputs u_30e:2, 0x1:2| VF1_B_N11
VF1_B_N10 -.->|unresolved dependency / source bits none to destination bits &#91;0,7&#41; / role payload / Function-entry value has no matched caller binding in the installed graph set / mapping unresolved / unknown| VF1_B_FRONTIER11
VF1_B_N10 -.->|incomplete frontier / no_caller_for_implicit_entry / unknown| VF1_B_STOP0
class VF1_B_N10 entryPoint;
class VF1_B_N11 constantValue;
class VF1_B_N9 valueFlowOrigin;
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_B_FRONTIER11 flowFrontier;
class VF1_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **1**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N0(["packed_three_and_seven_bit_fields / O14 STORE<br/>ram:0x1b00d<br/>inputs 0x1:8, 0x8000:8, u_318:2<br/>selected bits [3,10&#41;"])
VF1_F_N1(["packed_three_and_seven_bit_fields / V13 SSA output<br/>u_318:2<br/>def O13<br/>selected bits [3,10&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_F_N1 -->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by packed_three_and_seven_bit_fields / O14 STORE<br/>ram:0x1b00d<br/>inputs 0x1:8, 0x8000:8, u_318:2| VF1_F_N0
class VF1_F_N0 loadStoreOperation;
class VF1_F_N1 valueFlowOrigin;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 3: packed_three_and_seven_bit_fields / V1 / u_300:2 / selected bits [3,10)

#### Backward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **1**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_B_N0(["packed_three_and_seven_bit_fields / V1 SSA output<br/>u_300:2<br/>def O1<br/>selected bits [3,10&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_B_FRONTIER0(["Literal/architectural constant source"])
VF2_B_N0 -->|constant fill / source bits none to destination bits &#91;3,10&#41; / INT_AND / role payload / fill value 0 / INT_AND produces a known zero bit / witnessed by packed_three_and_seven_bit_fields / O1 INT_AND<br/>ram:0x1b000<br/>writes u_300:2<br/>inputs register:0x200:2, 0x7:2| VF2_B_FRONTIER0
class VF2_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF2_B_FRONTIER0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **1**; transitions: **0**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_F_N0(["packed_three_and_seven_bit_fields / V1 SSA output<br/>u_300:2<br/>def O1<br/>selected bits [3,10&#41;<br/>[TRAVERSAL ORIGIN]"])
class VF2_F_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

