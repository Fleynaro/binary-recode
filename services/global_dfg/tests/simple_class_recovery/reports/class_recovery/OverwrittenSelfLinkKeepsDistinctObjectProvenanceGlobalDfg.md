# Global DFG Integration Report: OverwrittenSelfLinkKeepsDistinctObjectProvenanceGlobalDfg

The constructor stores the object itself in field +0x28. A later method stores that self-link again, overwrites it with a distinct q pointer, loads the current link, and reads q+0x50.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["overwrite_link_caller<br/>ram:0x22200"])
CALL_F1(["overwrite_link_constructor<br/>ram:0x22000"])
CALL_F2(["overwrite_link_method<br/>ram:0x22100"])
CALL_F0 -->|O2 at ram:0x22201 / direct| CALL_F1
CALL_F0 -->|O5 at ram:0x22204 / direct| CALL_F2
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
| overwrite_link_caller | none | no | none |
| overwrite_link_constructor | none | no | none |
| overwrite_link_method | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| overwrite_link_caller | ram:0x22200 | 3 | 6 | 8 | 2 | 0 | yes |
| overwrite_link_constructor | ram:0x22000 | 1 | 5 | 8 | 0 | 2 | yes |
| overwrite_link_method | ram:0x22100 | 3 | 13 | 17 | 0 | 5 | yes |

## Query observations

- The later STORE, rather than the earlier self-link, supplies the pointer used by the +0x50 read.

## Function overwrite_link_caller

Entry: ram:0x22200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t overwrite_link_caller(void) {
    Object *p = (Object *)0x13000;
    Object *q = (Object *)0x14000;
    return overwrite_link_method(p, q);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x22200 | 0 | COPY | RCX_object_p | 0x13000:8 |
| ram:0x22201 | 0 | CALL | — | 0x22000:8 |
| ram:0x22202 | 0 | COPY | RCX_object_p | 0x13000:8 |
| ram:0x22203 | 0 | COPY | RDX_object_q | 0x14000:8 |
| ram:0x22204 | 0 | CALL | — | 0x22100:8 |
| ram:0x22205 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x22200 … ram:0x22201\nops=2"]
F0_B2["B2\nram:0x22202 … ram:0x22204\nops=3"]
F0_B3["B3\nram:0x22205 … ram:0x22205\nops=1"]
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
F0_V1["V1 SSA output\nRCX_object_p"]
F0_V2["V2 SSA output\nRCX_object_p"]
F0_V3["V3 SSA output\nRDX_object_q"]
F0_V4["V4 constant\n0x13000:8\n0x13000"]
class F0_V4 constantValue;
F0_V5["V5 constant\n0x22000:8\n0x22000"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x14000:8\n0x14000"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x22100:8\n0x22100"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x0:8\n0x0"]
class F0_V8 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 CALL\nB1"]
F0_O3["O3 COPY\nB2"]
F0_O4["O4 COPY\nB2"]
F0_O5["O5 CALL\nB2"]
F0_O6["O6 RETURN\nB3"]
F0_V4 -->|input 0| F0_O1
F0_O1 -->|writes RCX_object_p| F0_V1
F0_V5 -->|input 0| F0_O2
F0_V4 -->|input 0| F0_O3
F0_O3 -->|writes RCX_object_p| F0_V2
F0_V6 -->|input 0| F0_O4
F0_O4 -->|writes RDX_object_q| F0_V3
F0_V7 -->|input 0| F0_O5
F0_V8 -->|input 0| F0_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x22200 + 0 | COPY | V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x22201 + 0 | CALL | V5 | — | true | exact under CFG |
| O3 | B2 | ram:0x22202 + 0 | COPY | V4 | V2 | true | exact under CFG |
| O4 | B2 | ram:0x22203 + 0 | COPY | V6 | V3 | true | exact under CFG |
| O5 | B2 | ram:0x22204 + 0 | CALL | V7 | — | true | exact under CFG |
| O6 | B3 | ram:0x22205 + 0 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RCX_object_p | O1 | — |  | yes |
| V2 | SSA output | RCX_object_p | O3 | — |  | yes |
| V3 | SSA output | RDX_object_q | O4 | — |  | yes |
| V4 | constant | 0x13000:8 | — | 0x13000 |  | yes |
| V5 | constant | 0x22000:8 | — | 0x22000 |  | yes |
| V6 | constant | 0x14000:8 | — | 0x14000 |  | yes |
| V7 | constant | 0x22100:8 | — | 0x22100 |  | yes |
| V8 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| RCX_object_p (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RDX_object_q (register offset 0x10, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| overwrite_link_caller@ram:139776/g:3/call:139777:0 | 0 | O2 | V5 | 0x22000 | virtual target/effect relation resolved at query time |
| overwrite_link_caller@ram:139776/g:3/call:139780:0 | 0 | O5 | V7 | 0x22100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function overwrite_link_constructor

Entry: ram:0x22000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void overwrite_link_constructor(Object *p) {
    p->type = 1;
    p->link = p;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x22000 | 0 | INT_ADD | u_20:8 | RCX_this, 0x4:8 |
| ram:0x22001 | 0 | STORE | — | 0x1:8, u_20:8, 0x1:4 |
| ram:0x22002 | 0 | INT_ADD | u_38:8 | RCX_this, 0x28:8 |
| ram:0x22003 | 0 | STORE | — | 0x1:8, u_38:8, RCX_this |
| ram:0x22004 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x22000 … ram:0x22004\nops=5"]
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
F1_V3["V3 local entry\nRCX_this"]
class F1_V3 entryPoint;
F1_V4["V4 constant\n0x4:8\n0x4"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x1:8\n0x1"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x1:4\n0x1"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x28:8\n0x28"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0x0:8\n0x0"]
class F1_V8 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 STORE\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 INT_ADD\nB1"]
F1_O4["O4 STORE\nB1"]
class F1_O4 loadStoreOperation;
F1_O5["O5 RETURN\nB1"]
F1_V3 -->|input 0| F1_O1
F1_V4 -->|input 1| F1_O1
F1_V5 -->|input 0| F1_O2
F1_O1 -->|writes u_20:8 / input 1| F1_O2
F1_V6 -->|input 2| F1_O2
F1_V3 -->|input 0| F1_O3
F1_V7 -->|input 1| F1_O3
F1_V5 -->|input 0| F1_O4
F1_O3 -->|writes u_38:8 / input 1| F1_O4
F1_V3 -->|input 2| F1_O4
F1_V8 -->|input 0| F1_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x22000 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x22001 + 0 | STORE | V5, V1, V6 | — | true | exact under CFG |
| O3 | B1 | ram:0x22002 + 0 | INT_ADD | V3, V7 | V2 | true | exact under CFG |
| O4 | B1 | ram:0x22003 + 0 | STORE | V5, V2, V3 | — | true | exact under CFG |
| O5 | B1 | ram:0x22004 + 0 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_20:8 | O1 | — |  | yes |
| V2 | SSA output | u_38:8 | O3 | — |  | yes |
| V3 | local entry | RCX_this | — | — |  | yes |
| V4 | constant | 0x4:8 | — | 0x4 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x1:4 | — | 0x1 |  | yes |
| V7 | constant | 0x28:8 | — | 0x28 |  | yes |
| V8 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_this (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_20:8 |
| RCX_this (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V3 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O4 STORE input[1] | V2 | u_38:8 |
| RCX_this (register offset 0x8, 8 bytes) | O4 STORE input[2] | V3 | RCX_this (register offset 0x8, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX_this (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V6 | 4 | none observed | no |
| M2 | O4 | STORE | V2 | V3 | 8 | M1 | no |

## Function overwrite_link_method

Entry: ram:0x22100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t overwrite_link_method(Object *p, Object *q) {
    if (p->type == 1) {
        p->link = p;
        p->link = q;
        return p->link->field_0x50;
    }
    return 0;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x22100 | 0 | INT_ADD | u_20:8 | RCX_this, 0x4:8 |
| ram:0x22101 | 0 | LOAD | u_28:4 | 0x1:8, u_20:8 |
| ram:0x22102 | 0 | INT_EQUAL | u_30:1 | u_28:4, 0x1:4 |
| ram:0x22103 | 0 | CBRANCH | — | 0x22105:8, u_30:1 |
| ram:0x22104 | 0 | RETURN | — | 0x0:8 |
| ram:0x22105 | 0 | INT_ADD | u_38:8 | RCX_this, 0x28:8 |
| ram:0x22106 | 0 | STORE | — | 0x1:8, u_38:8, RCX_this |
| ram:0x22107 | 0 | STORE | — | 0x1:8, u_38:8, RDX_other |
| ram:0x22108 | 0 | LOAD | u_40:8 | 0x1:8, u_38:8 |
| ram:0x22109 | 0 | INT_ADD | u_48:8 | u_40:8, 0x50:8 |
| ram:0x2210a | 0 | LOAD | u_50:4 | 0x1:8, u_48:8 |
| ram:0x2210b | 0 | COPY | register:0x0:8 | u_50:4 |
| ram:0x2210c | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x22100 … ram:0x22103\nops=4"]
F2_B2["B2\nram:0x22104 … ram:0x22104\nops=1"]
F2_B3["B3\nram:0x22105 … ram:0x2210c\nops=8"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 taken / in-slot 0| F2_B3
F2_B1 -->|e3 fallthrough / in-slot 0| F2_B2
class F2_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_28:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_28:4] != 0x1:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F2_V8["V8 SSA output\nregister:0x0:8"]
F2_V9["V9 local entry\nRCX_this"]
class F2_V9 entryPoint;
F2_V10["V10 constant\n0x4:8\n0x4"]
class F2_V10 constantValue;
F2_V11["V11 constant\n0x1:8\n0x1"]
class F2_V11 constantValue;
F2_V12["V12 constant\n0x1:4\n0x1"]
class F2_V12 constantValue;
F2_V13["V13 constant\n0x22105:8\n0x22105"]
class F2_V13 constantValue;
F2_V14["V14 constant\n0x0:8\n0x0"]
class F2_V14 constantValue;
F2_V15["V15 constant\n0x28:8\n0x28"]
class F2_V15 constantValue;
F2_V16["V16 local entry\nRDX_other"]
class F2_V16 entryPoint;
F2_V17["V17 constant\n0x50:8\n0x50"]
class F2_V17 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 INT_EQUAL\nB1"]
F2_O4["O4 CBRANCH\nB1"]
F2_O5["O5 RETURN\nB2"]
F2_O6["O6 INT_ADD\nB3"]
F2_O7["O7 STORE\nB3"]
class F2_O7 loadStoreOperation;
F2_O8["O8 STORE\nB3"]
class F2_O8 loadStoreOperation;
F2_O9["O9 LOAD\nB3"]
class F2_O9 loadStoreOperation;
F2_O10["O10 INT_ADD\nB3"]
F2_O11["O11 LOAD\nB3"]
class F2_O11 loadStoreOperation;
F2_O12["O12 COPY\nB3"]
F2_O13["O13 RETURN\nB3"]
F2_V9 -->|input 0| F2_O1
F2_V10 -->|input 1| F2_O1
F2_V11 -->|input 0| F2_O2
F2_O1 -->|writes u_20:8 / input 1| F2_O2
F2_O2 -->|writes u_28:4 / input 0| F2_O3
F2_V12 -->|input 1| F2_O3
F2_V13 -->|input 0| F2_O4
F2_O3 -->|writes u_30:1 / input 1| F2_O4
F2_V14 -->|input 0| F2_O5
F2_V9 -->|input 0| F2_O6
F2_V15 -->|input 1| F2_O6
F2_V11 -->|input 0| F2_O7
F2_O6 -->|writes u_38:8 / input 1| F2_O7
F2_V9 -->|input 2| F2_O7
F2_V11 -->|input 0| F2_O8
F2_O6 -->|writes u_38:8 / input 1| F2_O8
F2_V16 -->|input 2| F2_O8
F2_V11 -->|input 0| F2_O9
F2_O6 -->|writes u_38:8 / input 1| F2_O9
F2_O9 -->|writes u_40:8 / input 0| F2_O10
F2_V17 -->|input 1| F2_O10
F2_V11 -->|input 0| F2_O11
F2_O10 -->|writes u_48:8 / input 1| F2_O11
F2_O11 -->|writes u_50:4 / input 0| F2_O12
F2_O12 -->|writes register:0x0:8| F2_V8
F2_V14 -->|input 0| F2_O13
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x22100 + 0 | INT_ADD | V9, V10 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x22101 + 0 | LOAD | V11, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x22102 + 0 | INT_EQUAL | V2, V12 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x22103 + 0 | CBRANCH | V13, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x22104 + 0 | RETURN | V14 | — | (true && value:v2[u_28:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x22105 + 0 | INT_ADD | V9, V15 | V4 | (true && value:v2[u_28:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x22106 + 0 | STORE | V11, V4, V9 | — | (true && value:v2[u_28:4] == 0x1:4) | exact under CFG |
| O8 | B3 | ram:0x22107 + 0 | STORE | V11, V4, V16 | — | (true && value:v2[u_28:4] == 0x1:4) | exact under CFG |
| O9 | B3 | ram:0x22108 + 0 | LOAD | V11, V4 | V5 | (true && value:v2[u_28:4] == 0x1:4) | exact under CFG |
| O10 | B3 | ram:0x22109 + 0 | INT_ADD | V5, V17 | V6 | (true && value:v2[u_28:4] == 0x1:4) | exact under CFG |
| O11 | B3 | ram:0x2210a + 0 | LOAD | V11, V6 | V7 | (true && value:v2[u_28:4] == 0x1:4) | exact under CFG |
| O12 | B3 | ram:0x2210b + 0 | COPY | V7 | V8 | (true && value:v2[u_28:4] == 0x1:4) | exact under CFG |
| O13 | B3 | ram:0x2210c + 0 | RETURN | V14 | — | (true && value:v2[u_28:4] == 0x1:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_20:8 | O1 | — |  | yes |
| V2 | SSA output | u_28:4 | O2 | — |  | yes |
| V3 | SSA output | u_30:1 | O3 | — |  | yes |
| V4 | SSA output | u_38:8 | O6 | — |  | yes |
| V5 | SSA output | u_40:8 | O9 | — |  | yes |
| V6 | SSA output | u_48:8 | O10 | — |  | yes |
| V7 | SSA output | u_50:4 | O11 | — |  | yes |
| V8 | SSA output | register:0x0:8 | O12 | — |  | yes |
| V9 | local entry | RCX_this | — | — |  | yes |
| V10 | constant | 0x4:8 | — | 0x4 |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
| V12 | constant | 0x1:4 | — | 0x1 |  | yes |
| V13 | constant | 0x22105:8 | — | 0x22105 |  | yes |
| V14 | constant | 0x0:8 | — | 0x0 |  | yes |
| V15 | constant | 0x28:8 | — | 0x28 |  | yes |
| V16 | local entry | RDX_other | — | — |  | yes |
| V17 | constant | 0x50:8 | — | 0x50 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_this (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V9 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_20:8 |
| RCX_this (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_28:4 |
| RCX_this (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_30:1 |
| RCX_this (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V9 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O7 STORE input[1] | V4 | u_38:8 |
| RCX_this (register offset 0x8, 8 bytes) | O7 STORE input[2] | V9 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O8 STORE input[1] | V4 | u_38:8 |
| RDX_other (register offset 0x10, 8 bytes) | O8 STORE input[2] | V16 | RDX_other (register offset 0x10, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O9 LOAD input[1] | V4 | u_38:8 |
| RCX_this (register offset 0x8, 8 bytes) | O10 INT_ADD input[0] | V5 | u_40:8 |
| RCX_this (register offset 0x8, 8 bytes) | O11 LOAD input[1] | V6 | u_48:8 |
| RCX_this (register offset 0x8, 8 bytes) | O12 COPY input[0] | V7 | u_50:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| unnamed register slice (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX_this (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX_other (register offset 0x10, 8 bytes) | may read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O7 | STORE | V4 | V9 | 8 | M1 | no |
| M3 | O8 | STORE | V4 | V16 | 8 | M2 | no |
| M4 | O9 | LOAD | V4 | V5 | 8 | M3 | no |
| M5 | O11 | LOAD | V6 | V7 | 4 | M4 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: overwrite_link_method / V5 SSA output / u_40:8

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **17**; nodes: **15**; edges: **16**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["overwrite_link_caller / V2 SSA output<br/>RCX_object_p<br/>def O3"])
F0_V3(["overwrite_link_caller / V3 SSA output<br/>RDX_object_q<br/>def O4"])
F0_V4(["overwrite_link_caller / V4 constant<br/>0x13000:8<br/>0x13000"])
class F0_V4 constantValue;
F0_V6(["overwrite_link_caller / V6 constant<br/>0x14000:8<br/>0x14000"])
class F0_V6 constantValue;
F0_O3["overwrite_link_caller / O3 COPY<br/>ram:0x22202<br/>writes RCX_object_p<br/>inputs 0x13000:8"]
F0_O4["overwrite_link_caller / O4 COPY<br/>ram:0x22203<br/>writes RDX_object_q<br/>inputs 0x14000:8"]
F2_V4(["overwrite_link_method / V4 SSA output<br/>u_38:8<br/>def O6"])
F2_V5(("overwrite_link_method / V5 SSA output<br/>u_40:8<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F2_V5 traversalOrigin;
F2_V9(["overwrite_link_method / V9 local entry<br/>RCX_this"])
class F2_V9 entryPoint;
F2_V11(["overwrite_link_method / V11 constant<br/>0x1:8<br/>0x1"])
class F2_V11 constantValue;
F2_V15(["overwrite_link_method / V15 constant<br/>0x28:8<br/>0x28"])
class F2_V15 constantValue;
F2_V16(["overwrite_link_method / V16 local entry<br/>RDX_other"])
class F2_V16 entryPoint;
F2_O6["overwrite_link_method / O6 INT_ADD<br/>ram:0x22105<br/>writes u_38:8<br/>inputs RCX_this, 0x28:8"]
F2_O8["overwrite_link_method / O8 STORE<br/>ram:0x22107<br/>inputs 0x1:8, u_38:8, RDX_other"]
class F2_O8 loadStoreOperation;
F2_O9["overwrite_link_method / O9 LOAD<br/>ram:0x22108<br/>writes u_40:8<br/>inputs 0x1:8, u_38:8"]
class F2_O9 loadStoreOperation;
F2_V9 -.->|call input / may| F0_V2
F2_V16 -.->|call input / may| F0_V3
F0_O3 -->|value / def-use / must| F0_V4
F0_O4 -->|value / def-use / must| F0_V6
F0_V2 -->|value / def-use / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O4
F2_O8 -->|address / must| F2_V4
F2_O9 -->|address / must| F2_V4
F2_O6 -->|value / def-use / must| F2_V9
F2_O8 -->|value / def-use / must| F2_V11
F2_O9 -->|value / def-use / must| F2_V11
F2_O6 -->|value / def-use / must| F2_V15
F2_O8 -->|value / def-use / must| F2_V16
F2_V4 -->|value / def-use / must| F2_O6
F2_O9 -.->|memory contents / may| F2_O8
F2_V5 -->|value / def-use / must| F2_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **18**; nodes: **7**; edges: **6**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V5(("overwrite_link_method / V5 SSA output<br/>u_40:8<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F2_V5 traversalOrigin;
F2_V6(["overwrite_link_method / V6 SSA output<br/>u_48:8<br/>def O10"])
F2_V7(["overwrite_link_method / V7 SSA output<br/>u_50:4<br/>def O11"])
F2_V8(["overwrite_link_method / V8 SSA output<br/>register:0x0:8<br/>def O12"])
F2_O10["overwrite_link_method / O10 INT_ADD<br/>ram:0x22109<br/>writes u_48:8<br/>inputs u_40:8, 0x50:8"]
F2_O11["overwrite_link_method / O11 LOAD<br/>ram:0x2210a<br/>writes u_50:4<br/>inputs 0x1:8, u_48:8"]
class F2_O11 loadStoreOperation;
F2_O12["overwrite_link_method / O12 COPY<br/>ram:0x2210b<br/>writes register:0x0:8<br/>inputs u_50:4"]
F2_V5 -->|value / def-use / must| F2_O10
F2_V6 -->|address / must| F2_O11
F2_V7 -->|value / def-use / must| F2_O12
F2_O10 -->|value / def-use / must| F2_V6
F2_O11 -->|value / def-use / must| F2_V7
F2_O12 -->|value / def-use / must| F2_V8
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: overwrite_link_method / V7 SSA output / u_50:4

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **22**; nodes: **20**; edges: **23**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["overwrite_link_caller / V2 SSA output<br/>RCX_object_p<br/>def O3"])
F0_V3(["overwrite_link_caller / V3 SSA output<br/>RDX_object_q<br/>def O4"])
F0_V4(["overwrite_link_caller / V4 constant<br/>0x13000:8<br/>0x13000"])
class F0_V4 constantValue;
F0_V6(["overwrite_link_caller / V6 constant<br/>0x14000:8<br/>0x14000"])
class F0_V6 constantValue;
F0_O3["overwrite_link_caller / O3 COPY<br/>ram:0x22202<br/>writes RCX_object_p<br/>inputs 0x13000:8"]
F0_O4["overwrite_link_caller / O4 COPY<br/>ram:0x22203<br/>writes RDX_object_q<br/>inputs 0x14000:8"]
F2_V4(["overwrite_link_method / V4 SSA output<br/>u_38:8<br/>def O6"])
F2_V5(["overwrite_link_method / V5 SSA output<br/>u_40:8<br/>def O9"])
F2_V6(["overwrite_link_method / V6 SSA output<br/>u_48:8<br/>def O10"])
F2_V7(("overwrite_link_method / V7 SSA output<br/>u_50:4<br/>def O11<br/>[TRAVERSAL ORIGIN]"))
class F2_V7 traversalOrigin;
F2_V9(["overwrite_link_method / V9 local entry<br/>RCX_this"])
class F2_V9 entryPoint;
F2_V11(["overwrite_link_method / V11 constant<br/>0x1:8<br/>0x1"])
class F2_V11 constantValue;
F2_V15(["overwrite_link_method / V15 constant<br/>0x28:8<br/>0x28"])
class F2_V15 constantValue;
F2_V16(["overwrite_link_method / V16 local entry<br/>RDX_other"])
class F2_V16 entryPoint;
F2_V17(["overwrite_link_method / V17 constant<br/>0x50:8<br/>0x50"])
class F2_V17 constantValue;
F2_O6["overwrite_link_method / O6 INT_ADD<br/>ram:0x22105<br/>writes u_38:8<br/>inputs RCX_this, 0x28:8"]
F2_O8["overwrite_link_method / O8 STORE<br/>ram:0x22107<br/>inputs 0x1:8, u_38:8, RDX_other"]
class F2_O8 loadStoreOperation;
F2_O9["overwrite_link_method / O9 LOAD<br/>ram:0x22108<br/>writes u_40:8<br/>inputs 0x1:8, u_38:8"]
class F2_O9 loadStoreOperation;
F2_O10["overwrite_link_method / O10 INT_ADD<br/>ram:0x22109<br/>writes u_48:8<br/>inputs u_40:8, 0x50:8"]
F2_O11["overwrite_link_method / O11 LOAD<br/>ram:0x2210a<br/>writes u_50:4<br/>inputs 0x1:8, u_48:8"]
class F2_O11 loadStoreOperation;
F2_V9 -.->|call input / may| F0_V2
F2_V16 -.->|call input / may| F0_V3
F0_O3 -->|value / def-use / must| F0_V4
F0_O4 -->|value / def-use / must| F0_V6
F0_V2 -->|value / def-use / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O4
F2_O8 -->|address / must| F2_V4
F2_O9 -->|address / must| F2_V4
F2_O10 -->|value / def-use / must| F2_V5
F2_O11 -->|address / must| F2_V6
F2_O6 -->|value / def-use / must| F2_V9
F2_O8 -->|value / def-use / must| F2_V11
F2_O9 -->|value / def-use / must| F2_V11
F2_O11 -->|value / def-use / must| F2_V11
F2_O6 -->|value / def-use / must| F2_V15
F2_O8 -->|value / def-use / must| F2_V16
F2_O10 -->|value / def-use / must| F2_V17
F2_V4 -->|value / def-use / must| F2_O6
F2_O9 -.->|memory contents / may| F2_O8
F2_V5 -->|value / def-use / must| F2_O9
F2_O11 -.->|memory contents / unknown| F2_O9
F2_V6 -->|value / def-use / must| F2_O10
F2_V7 -->|value / def-use / must| F2_O11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V7_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: overwrite_link_caller / V6 constant<br/>0x14000:8<br/>0x14000<br/>guard: unknown<br/>certainty: unknown"}}
F0_V6 -.->|incomplete frontier| F2_V7_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V7_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **14**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V7(("overwrite_link_method / V7 SSA output<br/>u_50:4<br/>def O11<br/>[TRAVERSAL ORIGIN]"))
class F2_V7 traversalOrigin;
F2_V8(["overwrite_link_method / V8 SSA output<br/>register:0x0:8<br/>def O12"])
F2_O12["overwrite_link_method / O12 COPY<br/>ram:0x2210b<br/>writes register:0x0:8<br/>inputs u_50:4"]
F2_V7 -->|value / def-use / must| F2_O12
F2_O12 -->|value / def-use / must| F2_V8
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

