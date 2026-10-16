# Global DFG Integration Report: OpaqueCallKeepsHistoricalGuardAndLeavesCurrentTagOpen

An opaque call occurs after the exact tag write and before two payload accesses. The first access retains the branch history, while a new post-call tag LOAD can guard the second access; neither justifies treating the pre-call STORE as the complete current state.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["memory_epoch_guard<br/>ram:0xa20900"])
CALL_OUTSIDE_F0_C0["Direct target outside this report<br/>0xa29900"]
CALL_F0 -->|O7 at ram:0xa20903 / direct| CALL_OUTSIDE_F0_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_OUTSIDE_F0_C0 externalTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-fb1f7540137cd0d26be64695893c20af93161363de14e69707461100c2b1f9a9` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| memory_epoch_guard | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| memory_epoch_guard | ram:0xa20900 | 5 | 16 | 20 | 1 | 5 | yes |

## Query observations

No interprocedural query was required for this report.


## Function memory_epoch_guard

Entry: ram:0xa20900; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct MutableTag { unsigned int kind; unsigned int pad; unsigned long long a; unsigned long long b; };
void epoch_guard_with_opaque_mutator(MutableTag *p) {
    unsigned int observed = p->kind;
    if (observed == 1) {
        p->kind = 2;
        opaque_mutator(p);
        observe64(p->a);
        if (p->kind == 2) observe64(p->b);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20900 | 0 | INT_ADD | u_a20a00:8 | RCX, 0x0:8 |
| ram:0xa20900 | 1 | LOAD | u_a20a08:4 | 0x1:8, u_a20a00:8 |
| ram:0xa20900 | 2 | INT_EQUAL | u_a20a0c:1 | u_a20a08:4, 0x1:4 |
| ram:0xa20900 | 3 | CBRANCH | — | 0xa20903:8, u_a20a0c:1 |
| ram:0xa20901 | 0 | RETURN | — | 0x0:8 |
| ram:0xa20903 | 0 | STORE | — | 0x1:8, u_a20a00:8, 0x2:4 |
| ram:0xa20903 | 1 | CALL | — | 0xa29900:8 |
| ram:0xa20903 | 2 | INT_ADD | u_a20a10:8 | RCX, 0x8:8 |
| ram:0xa20903 | 3 | LOAD | u_a20a18:8 | 0x1:8, u_a20a10:8 |
| ram:0xa20903 | 4 | LOAD | u_a20a20:4 | 0x1:8, u_a20a00:8 |
| ram:0xa20903 | 5 | INT_EQUAL | u_a20a24:1 | u_a20a20:4, 0x2:4 |
| ram:0xa20903 | 6 | CBRANCH | — | 0xa20906:8, u_a20a24:1 |
| ram:0xa20904 | 0 | RETURN | — | 0x0:8 |
| ram:0xa20906 | 0 | INT_ADD | u_a20a28:8 | RCX, 0x10:8 |
| ram:0xa20906 | 1 | LOAD | u_a20a30:8 | 0x1:8, u_a20a28:8 |
| ram:0xa20906 | 2 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa20900 … ram:0xa20900\nops=4"]
F0_B2["B2\nram:0xa20901 … ram:0xa20901\nops=1"]
F0_B3["B3\nram:0xa20903 … ram:0xa20903\nops=7"]
F0_B4["B4\nram:0xa20904 … ram:0xa20904\nops=1"]
F0_B5["B5\nram:0xa20906 … ram:0xa20906\nops=3"]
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
| e2 | B1 | 0 | B3 | 0 | taken | value:v3[u_a20a08:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v3[u_a20a08:4] != 0x1:4 | no |
| e4 | B3 | 0 | B5 | 0 | taken | value:v7[u_a20a20:4] == 0x2:4 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | value:v7[u_a20a20:4] != 0x2:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nRCX"]
F0_V6["V6 SSA output\nu_a20a18:8"]
F0_V10["V10 SSA output\nu_a20a30:8"]
F0_V11["V11 local entry\nRCX"]
class F0_V11 entryPoint;
F0_V12["V12 constant\n0x0:8\n0x0"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x1:8\n0x1"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x1:4\n0x1"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0xa20903:8\n0xa20903"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x2:4\n0x2"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0xa29900:8\n0xa29900"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0x8:8\n0x8"]
class F0_V18 constantValue;
F0_V19["V19 constant\n0xa20906:8\n0xa20906"]
class F0_V19 constantValue;
F0_V20["V20 constant\n0x10:8\n0x10"]
class F0_V20 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_EQUAL\nB1"]
F0_O4["O4 CBRANCH\nB1"]
F0_O5["O5 RETURN\nB2"]
F0_O6["O6 STORE\nB3"]
class F0_O6 loadStoreOperation;
F0_O7["O7 CALL\nB3"]
F0_O8["O8 INT_ADD\nB3"]
F0_O9["O9 LOAD\nB3"]
class F0_O9 loadStoreOperation;
F0_O10["O10 LOAD\nB3"]
class F0_O10 loadStoreOperation;
F0_O11["O11 INT_EQUAL\nB3"]
F0_O12["O12 CBRANCH\nB3"]
F0_O13["O13 RETURN\nB4"]
F0_O14["O14 INT_ADD\nB5"]
F0_O15["O15 LOAD\nB5"]
class F0_O15 loadStoreOperation;
F0_O16["O16 RETURN\nB5"]
F0_V11 -->|input 0| F0_O1
F0_V12 -->|input 1| F0_O1
F0_V13 -->|input 0| F0_O2
F0_O1 -->|writes u_a20a00:8 / input 1| F0_O2
F0_O2 -->|writes u_a20a08:4 / input 0| F0_O3
F0_V14 -->|input 1| F0_O3
F0_V15 -->|input 0| F0_O4
F0_O3 -->|writes u_a20a0c:1 / input 1| F0_O4
F0_V12 -->|input 0| F0_O5
F0_V13 -->|input 0| F0_O6
F0_O1 -->|writes u_a20a00:8 / input 1| F0_O6
F0_V16 -->|input 2| F0_O6
F0_V17 -->|input 0| F0_O7
F0_V1 -->|input 0| F0_O8
F0_V18 -->|input 1| F0_O8
F0_V13 -->|input 0| F0_O9
F0_O8 -->|writes u_a20a10:8 / input 1| F0_O9
F0_O9 -->|writes u_a20a18:8| F0_V6
F0_V13 -->|input 0| F0_O10
F0_O1 -->|writes u_a20a00:8 / input 1| F0_O10
F0_O10 -->|writes u_a20a20:4 / input 0| F0_O11
F0_V16 -->|input 1| F0_O11
F0_V19 -->|input 0| F0_O12
F0_O11 -->|writes u_a20a24:1 / input 1| F0_O12
F0_V12 -->|input 0| F0_O13
F0_V1 -->|input 0| F0_O14
F0_V20 -->|input 1| F0_O14
F0_V13 -->|input 0| F0_O15
F0_O14 -->|writes u_a20a28:8 / input 1| F0_O15
F0_O15 -->|writes u_a20a30:8| F0_V10
F0_V12 -->|input 0| F0_O16
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa20900 + 0 | INT_ADD | V11, V12 | V2 | true | exact under CFG |
| O2 | B1 | ram:0xa20900 + 1 | LOAD | V13, V2 | V3 | true | exact under CFG |
| O3 | B1 | ram:0xa20900 + 2 | INT_EQUAL | V3, V14 | V4 | true | exact under CFG |
| O4 | B1 | ram:0xa20900 + 3 | CBRANCH | V15, V4 | — | true | exact under CFG |
| O5 | B2 | ram:0xa20901 + 0 | RETURN | V12 | — | (true && value:v3[u_a20a08:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0xa20903 + 0 | STORE | V13, V2, V16 | — | (true && value:v3[u_a20a08:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0xa20903 + 1 | CALL | V17 | — | (true && value:v3[u_a20a08:4] == 0x1:4) | exact under CFG |
| O8 | B3 | ram:0xa20903 + 2 | INT_ADD | V1, V18 | V5 | (true && value:v3[u_a20a08:4] == 0x1:4) | exact under CFG |
| O9 | B3 | ram:0xa20903 + 3 | LOAD | V13, V5 | V6 | (true && value:v3[u_a20a08:4] == 0x1:4) | exact under CFG |
| O10 | B3 | ram:0xa20903 + 4 | LOAD | V13, V2 | V7 | (true && value:v3[u_a20a08:4] == 0x1:4) | exact under CFG |
| O11 | B3 | ram:0xa20903 + 5 | INT_EQUAL | V7, V16 | V8 | (true && value:v3[u_a20a08:4] == 0x1:4) | exact under CFG |
| O12 | B3 | ram:0xa20903 + 6 | CBRANCH | V19, V8 | — | (true && value:v3[u_a20a08:4] == 0x1:4) | exact under CFG |
| O13 | B4 | ram:0xa20904 + 0 | RETURN | V12 | — | ((true && value:v3[u_a20a08:4] == 0x1:4) && value:v7[u_a20a20:4] != 0x2:4) | exact under CFG |
| O14 | B5 | ram:0xa20906 + 0 | INT_ADD | V1, V20 | V9 | ((true && value:v3[u_a20a08:4] == 0x1:4) && value:v7[u_a20a20:4] == 0x2:4) | exact under CFG |
| O15 | B5 | ram:0xa20906 + 1 | LOAD | V13, V9 | V10 | ((true && value:v3[u_a20a08:4] == 0x1:4) && value:v7[u_a20a20:4] == 0x2:4) | exact under CFG |
| O16 | B5 | ram:0xa20906 + 2 | RETURN | V12 | — | ((true && value:v3[u_a20a08:4] == 0x1:4) && value:v7[u_a20a20:4] == 0x2:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RCX | O7 | — |  | yes |
| V2 | SSA output | u_a20a00:8 | O1 | — |  | yes |
| V3 | SSA output | u_a20a08:4 | O2 | — |  | yes |
| V4 | SSA output | u_a20a0c:1 | O3 | — |  | yes |
| V5 | SSA output | u_a20a10:8 | O8 | — |  | yes |
| V6 | SSA output | u_a20a18:8 | O9 | — |  | yes |
| V7 | SSA output | u_a20a20:4 | O10 | — |  | yes |
| V8 | SSA output | u_a20a24:1 | O11 | — |  | yes |
| V9 | SSA output | u_a20a28:8 | O14 | — |  | yes |
| V10 | SSA output | u_a20a30:8 | O15 | — |  | yes |
| V11 | local entry | RCX | — | — |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
| V13 | constant | 0x1:8 | — | 0x1 |  | yes |
| V14 | constant | 0x1:4 | — | 0x1 |  | yes |
| V15 | constant | 0xa20903:8 | — | 0xa20903 |  | yes |
| V16 | constant | 0x2:4 | — | 0x2 |  | yes |
| V17 | constant | 0xa29900:8 | — | 0xa29900 |  | yes |
| V18 | constant | 0x8:8 | — | 0x8 |  | yes |
| V19 | constant | 0xa20906:8 | — | 0xa20906 |  | yes |
| V20 | constant | 0x10:8 | — | 0x10 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V11 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V2 | u_a20a00:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V3 | u_a20a08:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V4 | u_a20a0c:1 |
| RCX (register offset 0x8, 8 bytes) | O6 STORE input[1] | V2 | u_a20a00:8 |
| RCX (register offset 0x8, 8 bytes) | O10 LOAD input[1] | V2 | u_a20a00:8 |
| RCX (register offset 0x8, 8 bytes) | O11 INT_EQUAL input[0] | V7 | u_a20a20:4 |
| RCX (register offset 0x8, 8 bytes) | O12 CBRANCH input[1] | V8 | u_a20a24:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| memory_epoch_guard@ram:10619136/g:1/call:10619139:1 | 0 | O7 | V17 | 0xa29900 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V2 | V3 | 4 | none observed | no |
| M2 | O6 | STORE | V2 | V16 | 4 | M1 | no |
| M3 | O9 | LOAD | V5 | V6 | 8 | M2 | yes |
| M4 | O10 | LOAD | V2 | V7 | 4 | M3 | yes |
| M5 | O15 | LOAD | V9 | V10 | 8 | M4 | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: memory_epoch_guard / V2 SSA output / u_a20a00:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("memory_epoch_guard / V2 SSA output<br/>u_a20a00:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V11(["memory_epoch_guard / V11 local entry<br/>RCX"])
class F0_V11 entryPoint;
F0_V12(["memory_epoch_guard / V12 constant<br/>0x0:8<br/>0x0"])
class F0_V12 constantValue;
F0_O1["memory_epoch_guard / O1 INT_ADD<br/>ram:0xa20900<br/>writes u_a20a00:8<br/>inputs RCX, 0x0:8"]
F0_O1 -->|value / def-use / must| F0_V11
F0_O1 -->|value / def-use / must| F0_V12
F0_V2 -->|value / def-use / must| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: memory_epoch_guard / V11 local entry<br/>RCX<br/>guard: unknown<br/>certainty: unknown"}}
F0_V11 -.->|incomplete frontier| F0_V2_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `residual_call_target`; traversed states: **12**; nodes: **12**; edges: **11**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("memory_epoch_guard / V2 SSA output<br/>u_a20a00:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V3(["memory_epoch_guard / V3 SSA output<br/>u_a20a08:4<br/>def O2"])
F0_V4(["memory_epoch_guard / V4 SSA output<br/>u_a20a0c:1<br/>def O3"])
F0_V7(["memory_epoch_guard / V7 SSA output<br/>u_a20a20:4<br/>def O10"])
F0_V8(["memory_epoch_guard / V8 SSA output<br/>u_a20a24:1<br/>def O11"])
F0_O2["memory_epoch_guard / O2 LOAD<br/>ram:0xa20900<br/>writes u_a20a08:4<br/>inputs 0x1:8, u_a20a00:8"]
class F0_O2 loadStoreOperation;
F0_O3["memory_epoch_guard / O3 INT_EQUAL<br/>ram:0xa20900<br/>writes u_a20a0c:1<br/>inputs u_a20a08:4, 0x1:4"]
F0_O4["memory_epoch_guard / O4 CBRANCH<br/>ram:0xa20900<br/>inputs 0xa20903:8, u_a20a0c:1"]
F0_O6["memory_epoch_guard / O6 STORE<br/>ram:0xa20903<br/>inputs 0x1:8, u_a20a00:8, 0x2:4"]
class F0_O6 loadStoreOperation;
F0_O10["memory_epoch_guard / O10 LOAD<br/>ram:0xa20903<br/>writes u_a20a20:4<br/>inputs 0x1:8, u_a20a00:8"]
class F0_O10 loadStoreOperation;
F0_O11["memory_epoch_guard / O11 INT_EQUAL<br/>ram:0xa20903<br/>writes u_a20a24:1<br/>inputs u_a20a20:4, 0x2:4"]
F0_O12["memory_epoch_guard / O12 CBRANCH<br/>ram:0xa20903<br/>inputs 0xa20906:8, u_a20a24:1"]
F0_V2 -->|address / must| F0_O2
F0_V2 -->|address / must| F0_O6
F0_V2 -->|address / must| F0_O10
F0_V3 -->|value / def-use / must| F0_O3
F0_V4 -->|control / must| F0_O4
F0_V7 -->|value / def-use / must| F0_O11
F0_V8 -->|control / must| F0_O12
F0_O2 -->|value / def-use / must| F0_V3
F0_O3 -->|value / def-use / must| F0_V4
F0_O10 -->|value / def-use / must| F0_V7
F0_O11 -->|value / def-use / must| F0_V8
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: residual_call_target<br/>node: memory_epoch_guard / O4 CBRANCH<br/>ram:0xa20900<br/>inputs 0xa20903:8, u_a20a0c:1<br/>guard: unknown<br/>certainty: unknown"}}
F0_O4 -.->|incomplete frontier| F0_V2_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_FORWARD_FRONTIER_0 traversalFrontier;
```

