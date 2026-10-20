# Global DFG Integration Report: S3_9VolatileAndAtomicTagStoresKeepCurrentStateOpen

The volatile and atomic fixtures each store the constant tag value 2 after a historical kind == 1 guard. Since externally mutable volatile memory and concurrent atomic memory are not modeled as stable sequential state, a later tag read remains unresolved. The raw graph labels the exact access annotation explicitly.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["volatile_tag_store<br/>ram:0xa20f00"])
CALL_F1(["atomic_tag_store<br/>ram:0xa21000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-23b22ced7431610130674a904bb1595c7b267dd2b3f150d8ffd1e6e4cd880f55` (epoch 1) pinned to Global DFG target revision 2. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| volatile_tag_store | none | no | none |
| atomic_tag_store | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| volatile_tag_store | ram:0xa20f00 | 5 | 15 | 18 | 0 | 5 | yes |
| atomic_tag_store | ram:0xa21000 | 5 | 15 | 18 | 0 | 5 | yes |

## Query observations

No interprocedural query was required for this report.


## Function volatile_tag_store

Entry: ram:0xa20f00; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct MutableTag { unsigned int kind; unsigned int pad; unsigned long long payload; };
void volatile_tag_store(MutableTag *p) {
    unsigned int observed = p->kind;
    if (observed == 1) {
        volatile_store(&p->kind, 2);
        observe64(p->payload);
        if (p->kind == 2) observe64(p->payload);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20f00 | 0 | INT_ADD | u_a21000:8 | RCX, 0x0:8 |
| ram:0xa20f00 | 1 | LOAD | u_a21008:4 | 0x1:8, u_a21000:8 |
| ram:0xa20f00 | 2 | INT_EQUAL | u_a2100c:1 | u_a21008:4, 0x1:4 |
| ram:0xa20f00 | 3 | CBRANCH | — | 0xa20f03:8, u_a2100c:1 |
| ram:0xa20f01 | 0 | RETURN | — | 0x0:8 |
| ram:0xa20f03 | 0 | STORE | — | 0x1:8, u_a21000:8, 0x2:4 |
| ram:0xa20f03 | 1 | INT_ADD | u_a21010:8 | RCX, 0x8:8 |
| ram:0xa20f03 | 2 | LOAD | u_a21018:8 | 0x1:8, u_a21010:8 |
| ram:0xa20f03 | 3 | LOAD | u_a21020:4 | 0x1:8, u_a21000:8 |
| ram:0xa20f03 | 4 | INT_EQUAL | u_a21024:1 | u_a21020:4, 0x2:4 |
| ram:0xa20f03 | 5 | CBRANCH | — | 0xa20f06:8, u_a21024:1 |
| ram:0xa20f04 | 0 | RETURN | — | 0x0:8 |
| ram:0xa20f06 | 0 | INT_ADD | u_a21028:8 | RCX, 0x10:8 |
| ram:0xa20f06 | 1 | LOAD | u_a21030:8 | 0x1:8, u_a21028:8 |
| ram:0xa20f06 | 2 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa20f00 … ram:0xa20f00\nops=4"]
F0_B2["B2\nram:0xa20f01 … ram:0xa20f01\nops=1"]
F0_B3["B3\nram:0xa20f03 … ram:0xa20f03\nops=6"]
F0_B4["B4\nram:0xa20f04 … ram:0xa20f04\nops=1"]
F0_B5["B5\nram:0xa20f06 … ram:0xa20f06\nops=3"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B3
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B3 -->|e4 taken / in-slot 0| F0_B5
F0_B3 -->|e5 fallthrough / in-slot 0| F0_B4
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_a21008:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_a21008:4] != 0x1:4 | no |
| e4 | B3 | 0 | B5 | 0 | taken | value:v6[u_a21020:4] == 0x2:4 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | value:v6[u_a21020:4] != 0x2:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V5["V5 SSA output\nu_a21018:8"]
F0_V9["V9 SSA output\nu_a21030:8"]
F0_V10["V10 local entry\nRCX"]
class F0_V10 entryPoint;
F0_V11["V11 constant\n0x0:8\n0x0"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x1:8\n0x1"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x1:4\n0x1"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0xa20f03:8\n0xa20f03"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x2:4\n0x2"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x8:8\n0x8"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0xa20f06:8\n0xa20f06"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0x10:8\n0x10"]
class F0_V18 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_EQUAL\nB1"]
F0_O4["O4 CBRANCH\nB1"]
F0_O5["O5 RETURN\nB2"]
F0_O6["O6 STORE\nB3"]
class F0_O6 loadStoreOperation;
F0_O7["O7 INT_ADD\nB3"]
F0_O8["O8 LOAD\nB3"]
class F0_O8 loadStoreOperation;
F0_O9["O9 LOAD\nB3"]
class F0_O9 loadStoreOperation;
F0_O10["O10 INT_EQUAL\nB3"]
F0_O11["O11 CBRANCH\nB3"]
F0_O12["O12 RETURN\nB4"]
F0_O13["O13 INT_ADD\nB5"]
F0_O14["O14 LOAD\nB5"]
class F0_O14 loadStoreOperation;
F0_O15["O15 RETURN\nB5"]
F0_V10 -->|input 0| F0_O1
F0_V11 -->|input 1| F0_O1
F0_V12 -->|input 0| F0_O2
F0_O1 -->|writes u_a21000:8 / input 1| F0_O2
F0_O2 -->|writes u_a21008:4 / input 0| F0_O3
F0_V13 -->|input 1| F0_O3
F0_V14 -->|input 0| F0_O4
F0_O3 -->|writes u_a2100c:1 / input 1| F0_O4
F0_V11 -->|input 0| F0_O5
F0_V12 -->|input 0| F0_O6
F0_O1 -->|writes u_a21000:8 / input 1| F0_O6
F0_V15 -->|input 2| F0_O6
F0_V10 -->|input 0| F0_O7
F0_V16 -->|input 1| F0_O7
F0_V12 -->|input 0| F0_O8
F0_O7 -->|writes u_a21010:8 / input 1| F0_O8
F0_O8 -->|writes u_a21018:8| F0_V5
F0_V12 -->|input 0| F0_O9
F0_O1 -->|writes u_a21000:8 / input 1| F0_O9
F0_O9 -->|writes u_a21020:4 / input 0| F0_O10
F0_V15 -->|input 1| F0_O10
F0_V17 -->|input 0| F0_O11
F0_O10 -->|writes u_a21024:1 / input 1| F0_O11
F0_V11 -->|input 0| F0_O12
F0_V10 -->|input 0| F0_O13
F0_V18 -->|input 1| F0_O13
F0_V12 -->|input 0| F0_O14
F0_O13 -->|writes u_a21028:8 / input 1| F0_O14
F0_O14 -->|writes u_a21030:8| F0_V9
F0_V11 -->|input 0| F0_O15
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa20f00 + 0 | INT_ADD | V10, V11 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa20f00 + 1 | LOAD | V12, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa20f00 + 2 | INT_EQUAL | V2, V13 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xa20f00 + 3 | CBRANCH | V14, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0xa20f01 + 0 | RETURN | V11 | — | (true && value:v2[u_a21008:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0xa20f03 + 0 | STORE [volatile] | V12, V1, V15 | — | (true && value:v2[u_a21008:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0xa20f03 + 1 | INT_ADD | V10, V16 | V4 | (true && value:v2[u_a21008:4] == 0x1:4) | exact under CFG |
| O8 | B3 | ram:0xa20f03 + 2 | LOAD | V12, V4 | V5 | (true && value:v2[u_a21008:4] == 0x1:4) | exact under CFG |
| O9 | B3 | ram:0xa20f03 + 3 | LOAD | V12, V1 | V6 | (true && value:v2[u_a21008:4] == 0x1:4) | exact under CFG |
| O10 | B3 | ram:0xa20f03 + 4 | INT_EQUAL | V6, V15 | V7 | (true && value:v2[u_a21008:4] == 0x1:4) | exact under CFG |
| O11 | B3 | ram:0xa20f03 + 5 | CBRANCH | V17, V7 | — | (true && value:v2[u_a21008:4] == 0x1:4) | exact under CFG |
| O12 | B4 | ram:0xa20f04 + 0 | RETURN | V11 | — | ((true && value:v2[u_a21008:4] == 0x1:4) && value:v6[u_a21020:4] != 0x2:4) | exact under CFG |
| O13 | B5 | ram:0xa20f06 + 0 | INT_ADD | V10, V18 | V8 | ((true && value:v2[u_a21008:4] == 0x1:4) && value:v6[u_a21020:4] == 0x2:4) | exact under CFG |
| O14 | B5 | ram:0xa20f06 + 1 | LOAD | V12, V8 | V9 | ((true && value:v2[u_a21008:4] == 0x1:4) && value:v6[u_a21020:4] == 0x2:4) | exact under CFG |
| O15 | B5 | ram:0xa20f06 + 2 | RETURN | V11 | — | ((true && value:v2[u_a21008:4] == 0x1:4) && value:v6[u_a21020:4] == 0x2:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a21000:8 | O1 | — |  | yes |
| V2 | SSA output | u_a21008:4 | O2 | — |  | yes |
| V3 | SSA output | u_a2100c:1 | O3 | — |  | yes |
| V4 | SSA output | u_a21010:8 | O7 | — |  | yes |
| V5 | SSA output | u_a21018:8 | O8 | — |  | yes |
| V6 | SSA output | u_a21020:4 | O9 | — |  | yes |
| V7 | SSA output | u_a21024:1 | O10 | — |  | yes |
| V8 | SSA output | u_a21028:8 | O13 | — |  | yes |
| V9 | SSA output | u_a21030:8 | O14 | — |  | yes |
| V10 | local entry | RCX | — | — |  | yes |
| V11 | constant | 0x0:8 | — | 0x0 |  | yes |
| V12 | constant | 0x1:8 | — | 0x1 |  | yes |
| V13 | constant | 0x1:4 | — | 0x1 |  | yes |
| V14 | constant | 0xa20f03:8 | — | 0xa20f03 |  | yes |
| V15 | constant | 0x2:4 | — | 0x2 |  | yes |
| V16 | constant | 0x8:8 | — | 0x8 |  | yes |
| V17 | constant | 0xa20f06:8 | — | 0xa20f06 |  | yes |
| V18 | constant | 0x10:8 | — | 0x10 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V10 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_a21000:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_a21008:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_a2100c:1 |
| RCX (register offset 0x8, 8 bytes) | O6 STORE input[1] | V1 | u_a21000:8 |
| RCX (register offset 0x8, 8 bytes) | O7 INT_ADD input[0] | V10 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O8 LOAD input[1] | V4 | u_a21010:8 |
| RCX (register offset 0x8, 8 bytes) | O9 LOAD input[1] | V1 | u_a21000:8 |
| RCX (register offset 0x8, 8 bytes) | O10 INT_EQUAL input[0] | V6 | u_a21020:4 |
| RCX (register offset 0x8, 8 bytes) | O11 CBRANCH input[1] | V7 | u_a21024:1 |
| RCX (register offset 0x8, 8 bytes) | O13 INT_ADD input[0] | V10 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O14 LOAD input[1] | V8 | u_a21028:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O6 | STORE | V1 | V15 | 4 | M1 | no |
| M3 | O8 | LOAD | V4 | V5 | 8 | M2 | no |
| M4 | O9 | LOAD | V1 | V6 | 4 | M3 | no |
| M5 | O14 | LOAD | V8 | V9 | 8 | M4 | no |

## Function atomic_tag_store

Entry: ram:0xa21000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct MutableTag { unsigned int kind; unsigned int pad; unsigned long long payload; };
void atomic_tag_store(MutableTag *p) {
    unsigned int observed = p->kind;
    if (observed == 1) {
        atomic_store(&p->kind, 2);
        observe64(p->payload);
        if (p->kind == 2) observe64(p->payload);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21000 | 0 | INT_ADD | u_a21100:8 | RCX, 0x0:8 |
| ram:0xa21000 | 1 | LOAD | u_a21108:4 | 0x1:8, u_a21100:8 |
| ram:0xa21000 | 2 | INT_EQUAL | u_a2110c:1 | u_a21108:4, 0x1:4 |
| ram:0xa21000 | 3 | CBRANCH | — | 0xa21003:8, u_a2110c:1 |
| ram:0xa21001 | 0 | RETURN | — | 0x0:8 |
| ram:0xa21003 | 0 | STORE | — | 0x1:8, u_a21100:8, 0x2:4 |
| ram:0xa21003 | 1 | INT_ADD | u_a21110:8 | RCX, 0x8:8 |
| ram:0xa21003 | 2 | LOAD | u_a21118:8 | 0x1:8, u_a21110:8 |
| ram:0xa21003 | 3 | LOAD | u_a21120:4 | 0x1:8, u_a21100:8 |
| ram:0xa21003 | 4 | INT_EQUAL | u_a21124:1 | u_a21120:4, 0x2:4 |
| ram:0xa21003 | 5 | CBRANCH | — | 0xa21006:8, u_a21124:1 |
| ram:0xa21004 | 0 | RETURN | — | 0x0:8 |
| ram:0xa21006 | 0 | INT_ADD | u_a21128:8 | RCX, 0x10:8 |
| ram:0xa21006 | 1 | LOAD | u_a21130:8 | 0x1:8, u_a21128:8 |
| ram:0xa21006 | 2 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xa21000 … ram:0xa21000\nops=4"]
F1_B2["B2\nram:0xa21001 … ram:0xa21001\nops=1"]
F1_B3["B3\nram:0xa21003 … ram:0xa21003\nops=6"]
F1_B4["B4\nram:0xa21004 … ram:0xa21004\nops=1"]
F1_B5["B5\nram:0xa21006 … ram:0xa21006\nops=3"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 taken / in-slot 0| F1_B3
F1_B1 -->|e3 fallthrough / in-slot 0| F1_B2
F1_B3 -->|e4 taken / in-slot 0| F1_B5
F1_B3 -->|e5 fallthrough / in-slot 0| F1_B4
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_a21108:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_a21108:4] != 0x1:4 | no |
| e4 | B3 | 0 | B5 | 0 | taken | value:v6[u_a21120:4] == 0x2:4 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | value:v6[u_a21120:4] != 0x2:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V5["V5 SSA output\nu_a21118:8"]
F1_V9["V9 SSA output\nu_a21130:8"]
F1_V10["V10 local entry\nRCX"]
class F1_V10 entryPoint;
F1_V11["V11 constant\n0x0:8\n0x0"]
class F1_V11 constantValue;
F1_V12["V12 constant\n0x1:8\n0x1"]
class F1_V12 constantValue;
F1_V13["V13 constant\n0x1:4\n0x1"]
class F1_V13 constantValue;
F1_V14["V14 constant\n0xa21003:8\n0xa21003"]
class F1_V14 constantValue;
F1_V15["V15 constant\n0x2:4\n0x2"]
class F1_V15 constantValue;
F1_V16["V16 constant\n0x8:8\n0x8"]
class F1_V16 constantValue;
F1_V17["V17 constant\n0xa21006:8\n0xa21006"]
class F1_V17 constantValue;
F1_V18["V18 constant\n0x10:8\n0x10"]
class F1_V18 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 INT_EQUAL\nB1"]
F1_O4["O4 CBRANCH\nB1"]
F1_O5["O5 RETURN\nB2"]
F1_O6["O6 STORE\nB3"]
class F1_O6 loadStoreOperation;
F1_O7["O7 INT_ADD\nB3"]
F1_O8["O8 LOAD\nB3"]
class F1_O8 loadStoreOperation;
F1_O9["O9 LOAD\nB3"]
class F1_O9 loadStoreOperation;
F1_O10["O10 INT_EQUAL\nB3"]
F1_O11["O11 CBRANCH\nB3"]
F1_O12["O12 RETURN\nB4"]
F1_O13["O13 INT_ADD\nB5"]
F1_O14["O14 LOAD\nB5"]
class F1_O14 loadStoreOperation;
F1_O15["O15 RETURN\nB5"]
F1_V10 -->|input 0| F1_O1
F1_V11 -->|input 1| F1_O1
F1_V12 -->|input 0| F1_O2
F1_O1 -->|writes u_a21100:8 / input 1| F1_O2
F1_O2 -->|writes u_a21108:4 / input 0| F1_O3
F1_V13 -->|input 1| F1_O3
F1_V14 -->|input 0| F1_O4
F1_O3 -->|writes u_a2110c:1 / input 1| F1_O4
F1_V11 -->|input 0| F1_O5
F1_V12 -->|input 0| F1_O6
F1_O1 -->|writes u_a21100:8 / input 1| F1_O6
F1_V15 -->|input 2| F1_O6
F1_V10 -->|input 0| F1_O7
F1_V16 -->|input 1| F1_O7
F1_V12 -->|input 0| F1_O8
F1_O7 -->|writes u_a21110:8 / input 1| F1_O8
F1_O8 -->|writes u_a21118:8| F1_V5
F1_V12 -->|input 0| F1_O9
F1_O1 -->|writes u_a21100:8 / input 1| F1_O9
F1_O9 -->|writes u_a21120:4 / input 0| F1_O10
F1_V15 -->|input 1| F1_O10
F1_V17 -->|input 0| F1_O11
F1_O10 -->|writes u_a21124:1 / input 1| F1_O11
F1_V11 -->|input 0| F1_O12
F1_V10 -->|input 0| F1_O13
F1_V18 -->|input 1| F1_O13
F1_V12 -->|input 0| F1_O14
F1_O13 -->|writes u_a21128:8 / input 1| F1_O14
F1_O14 -->|writes u_a21130:8| F1_V9
F1_V11 -->|input 0| F1_O15
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa21000 + 0 | INT_ADD | V10, V11 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa21000 + 1 | LOAD | V12, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa21000 + 2 | INT_EQUAL | V2, V13 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xa21000 + 3 | CBRANCH | V14, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0xa21001 + 0 | RETURN | V11 | — | (true && value:v2[u_a21108:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0xa21003 + 0 | STORE [atomic] | V12, V1, V15 | — | (true && value:v2[u_a21108:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0xa21003 + 1 | INT_ADD | V10, V16 | V4 | (true && value:v2[u_a21108:4] == 0x1:4) | exact under CFG |
| O8 | B3 | ram:0xa21003 + 2 | LOAD | V12, V4 | V5 | (true && value:v2[u_a21108:4] == 0x1:4) | exact under CFG |
| O9 | B3 | ram:0xa21003 + 3 | LOAD | V12, V1 | V6 | (true && value:v2[u_a21108:4] == 0x1:4) | exact under CFG |
| O10 | B3 | ram:0xa21003 + 4 | INT_EQUAL | V6, V15 | V7 | (true && value:v2[u_a21108:4] == 0x1:4) | exact under CFG |
| O11 | B3 | ram:0xa21003 + 5 | CBRANCH | V17, V7 | — | (true && value:v2[u_a21108:4] == 0x1:4) | exact under CFG |
| O12 | B4 | ram:0xa21004 + 0 | RETURN | V11 | — | ((true && value:v2[u_a21108:4] == 0x1:4) && value:v6[u_a21120:4] != 0x2:4) | exact under CFG |
| O13 | B5 | ram:0xa21006 + 0 | INT_ADD | V10, V18 | V8 | ((true && value:v2[u_a21108:4] == 0x1:4) && value:v6[u_a21120:4] == 0x2:4) | exact under CFG |
| O14 | B5 | ram:0xa21006 + 1 | LOAD | V12, V8 | V9 | ((true && value:v2[u_a21108:4] == 0x1:4) && value:v6[u_a21120:4] == 0x2:4) | exact under CFG |
| O15 | B5 | ram:0xa21006 + 2 | RETURN | V11 | — | ((true && value:v2[u_a21108:4] == 0x1:4) && value:v6[u_a21120:4] == 0x2:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a21100:8 | O1 | — |  | yes |
| V2 | SSA output | u_a21108:4 | O2 | — |  | yes |
| V3 | SSA output | u_a2110c:1 | O3 | — |  | yes |
| V4 | SSA output | u_a21110:8 | O7 | — |  | yes |
| V5 | SSA output | u_a21118:8 | O8 | — |  | yes |
| V6 | SSA output | u_a21120:4 | O9 | — |  | yes |
| V7 | SSA output | u_a21124:1 | O10 | — |  | yes |
| V8 | SSA output | u_a21128:8 | O13 | — |  | yes |
| V9 | SSA output | u_a21130:8 | O14 | — |  | yes |
| V10 | local entry | RCX | — | — |  | yes |
| V11 | constant | 0x0:8 | — | 0x0 |  | yes |
| V12 | constant | 0x1:8 | — | 0x1 |  | yes |
| V13 | constant | 0x1:4 | — | 0x1 |  | yes |
| V14 | constant | 0xa21003:8 | — | 0xa21003 |  | yes |
| V15 | constant | 0x2:4 | — | 0x2 |  | yes |
| V16 | constant | 0x8:8 | — | 0x8 |  | yes |
| V17 | constant | 0xa21006:8 | — | 0xa21006 |  | yes |
| V18 | constant | 0x10:8 | — | 0x10 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V10 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_a21100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_a21108:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_a2110c:1 |
| RCX (register offset 0x8, 8 bytes) | O6 STORE input[1] | V1 | u_a21100:8 |
| RCX (register offset 0x8, 8 bytes) | O7 INT_ADD input[0] | V10 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O8 LOAD input[1] | V4 | u_a21110:8 |
| RCX (register offset 0x8, 8 bytes) | O9 LOAD input[1] | V1 | u_a21100:8 |
| RCX (register offset 0x8, 8 bytes) | O10 INT_EQUAL input[0] | V6 | u_a21120:4 |
| RCX (register offset 0x8, 8 bytes) | O11 CBRANCH input[1] | V7 | u_a21124:1 |
| RCX (register offset 0x8, 8 bytes) | O13 INT_ADD input[0] | V10 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O14 LOAD input[1] | V8 | u_a21128:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O6 | STORE | V1 | V15 | 4 | M1 | no |
| M3 | O8 | LOAD | V4 | V5 | 8 | M2 | no |
| M4 | O9 | LOAD | V1 | V6 | 4 | M3 | no |
| M5 | O14 | LOAD | V8 | V9 | 8 | M4 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: volatile_tag_store / V1 SSA output / u_a21000:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("volatile_tag_store / V1 SSA output<br/>u_a21000:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V10(["volatile_tag_store / V10 local entry<br/>RCX"])
class F0_V10 entryPoint;
F0_V11(["volatile_tag_store / V11 constant<br/>0x0:8<br/>0x0"])
class F0_V11 constantValue;
F0_O1["volatile_tag_store / O1 INT_ADD<br/>ram:0xa20f00<br/>writes u_a21000:8<br/>inputs RCX, 0x0:8"]
F0_O1 -->|value / def-use / must| F0_V10
F0_O1 -->|value / def-use / must| F0_V11
F0_V1 -->|value / def-use / must| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **12**; nodes: **12**; edges: **11**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("volatile_tag_store / V1 SSA output<br/>u_a21000:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["volatile_tag_store / V2 SSA output<br/>u_a21008:4<br/>def O2"])
F0_V3(["volatile_tag_store / V3 SSA output<br/>u_a2100c:1<br/>def O3"])
F0_V6(["volatile_tag_store / V6 SSA output<br/>u_a21020:4<br/>def O9"])
F0_V7(["volatile_tag_store / V7 SSA output<br/>u_a21024:1<br/>def O10"])
F0_O2["volatile_tag_store / O2 LOAD<br/>ram:0xa20f00<br/>writes u_a21008:4<br/>inputs 0x1:8, u_a21000:8"]
class F0_O2 loadStoreOperation;
F0_O3["volatile_tag_store / O3 INT_EQUAL<br/>ram:0xa20f00<br/>writes u_a2100c:1<br/>inputs u_a21008:4, 0x1:4"]
F0_O4["volatile_tag_store / O4 CBRANCH<br/>ram:0xa20f00<br/>inputs 0xa20f03:8, u_a2100c:1"]
F0_O6["volatile_tag_store / O6 STORE<br/>ram:0xa20f03<br/>inputs 0x1:8, u_a21000:8, 0x2:4"]
class F0_O6 loadStoreOperation;
F0_O9["volatile_tag_store / O9 LOAD<br/>ram:0xa20f03<br/>writes u_a21020:4<br/>inputs 0x1:8, u_a21000:8"]
class F0_O9 loadStoreOperation;
F0_O10["volatile_tag_store / O10 INT_EQUAL<br/>ram:0xa20f03<br/>writes u_a21024:1<br/>inputs u_a21020:4, 0x2:4"]
F0_O11["volatile_tag_store / O11 CBRANCH<br/>ram:0xa20f03<br/>inputs 0xa20f06:8, u_a21024:1"]
F0_V1 -->|address / must| F0_O2
F0_V1 -->|address / must| F0_O6
F0_V1 -->|address / must| F0_O9
F0_V2 -->|value / def-use / must| F0_O3
F0_V3 -->|control / must| F0_O4
F0_V6 -->|value / def-use / must| F0_O10
F0_V7 -->|control / must| F0_O11
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
F0_O9 -->|value / def-use / must| F0_V6
F0_O10 -->|value / def-use / must| F0_V7
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_FORWARD_FRONTIER_0 traversalFrontier;
```
