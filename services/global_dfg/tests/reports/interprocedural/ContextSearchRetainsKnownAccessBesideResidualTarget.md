# Global DFG Integration Report: ContextSearchRetainsKnownAccessBesideResidualTarget

An indirect caller has one installed known target and an unresolved residual target. Context search retains the known field access while returning an incomplete result and marking that context unresolved.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["residual_context_target<br/>ram:0x19000"])
CALL_F1(["residual_context_caller<br/>ram:0x19100"])
CALL_F1 -->|O3 at ram:0x19102 / listed candidate| CALL_F0
CALL_UNKNOWN_F1_C0{{"Residual target/effect unknown"}}
CALL_F1 -.->|O3 at ram:0x19102 / residual unknown| CALL_UNKNOWN_F1_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_UNKNOWN_F1_C0 unresolvedTarget;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| residual_context_target | none | no | none |
| residual_context_caller | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| residual_context_target | ram:0x19000 | 1 | 3 | 6 | 0 | 1 | yes |
| residual_context_caller | ram:0x19100 | 2 | 4 | 5 | 1 | 0 | yes |

## Query observations

- The known indirect target contributes one caller context for the target's field LOAD.
- The unresolved residual target remains present, so both the overall context search and retained context report context_residual_target as incomplete.

### Known field access beside the residual target

Completeness: **incomplete**; reason: `context_residual_target`; visited states: **4**; target snapshot: **3**; filtered incompatible contexts: **0**; recursive context edges widened: **0**.

| Context | Call-site chain | Caller guard | Callee-local guard | Predicate compatibility | Object binding | Context status | Graph revision | Target snapshot |
|---:|---|---|---|---|---|---|---:|---:|
| 1 | residual_context_caller@ram:102656/g:2/call:102658:0 | true | true (complete) | unknown | unproven | unresolved alternatives remain | 1 | 3 |


## Function residual_context_target

Entry: ram:0x19000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t residual_context_target(Object *object) {
    return object->field_0x30;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x19000 | 0 | INT_ADD | u_28:8 | object_pointer, 0x30:8 |
| ram:0x19001 | 0 | LOAD | u_30:4 | 0x1:4, u_28:8 |
| ram:0x19002 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x19000 … ram:0x19002\nops=3"]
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
F0_V2["V2 SSA output\nu_30:4"]
F0_V3["V3 local entry\nobject_pointer"]
class F0_V3 entryPoint;
F0_V4["V4 constant\n0x30:8\n0x30"]
class F0_V4 constantValue;
F0_V5["V5 constant\n0x1:4\n0x1"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x0:8\n0x0"]
class F0_V6 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 RETURN\nB1"]
F0_V3 -->|input 0| F0_O1
F0_V4 -->|input 1| F0_O1
F0_V5 -->|input 0| F0_O2
F0_O1 -->|writes u_28:8 / input 1| F0_O2
F0_O2 -->|writes u_30:4| F0_V2
F0_V6 -->|input 0| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x19000 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x19001 + 0 | LOAD | V5, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x19002 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_28:8 | O1 | — |  | yes |
| V2 | SSA output | u_30:4 | O2 | — |  | yes |
| V3 | local entry | object_pointer | — | — |  | yes |
| V4 | constant | 0x30:8 | — | 0x30 |  | yes |
| V5 | constant | 0x1:4 | — | 0x1 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| object_pointer (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | object_pointer (register offset 0x8, 8 bytes) |
| object_pointer (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_28:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| object_pointer (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function residual_context_caller

Entry: ram:0x19100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void residual_context_caller(void) {
    Object *object = (Object *)0x7000;
    Function target = residual_context_target;
    target(object);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x19100 | 0 | COPY | object_pointer | 0x7000:8 |
| ram:0x19101 | 0 | COPY | u_20:8 | 0x19000:8 |
| ram:0x19102 | 0 | CALLIND | — | u_20:8 |
| ram:0x19103 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x19100 … ram:0x19102\nops=3"]
F1_B2["B2\nram:0x19103 … ram:0x19103\nops=1"]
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
F1_V1["V1 SSA output\nobject_pointer"]
F1_V3["V3 constant\n0x7000:8\n0x7000"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x19000:8\n0x19000"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x0:8\n0x0"]
class F1_V5 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 COPY\nB1"]
F1_O3["O3 CALLIND\nB1"]
F1_O4["O4 RETURN\nB2"]
F1_V3 -->|input 0| F1_O1
F1_O1 -->|writes object_pointer| F1_V1
F1_V4 -->|input 0| F1_O2
F1_O2 -->|writes u_20:8 / input 0| F1_O3
F1_V5 -->|input 0| F1_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x19100 + 0 | COPY | V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x19101 + 0 | COPY | V4 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x19102 + 0 | CALLIND | V2 | — | true | exact under CFG |
| O4 | B2 | ram:0x19103 + 0 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | object_pointer | O1 | — |  | yes |
| V2 | SSA output | u_20:8 | O2 | — |  | yes |
| V3 | constant | 0x7000:8 | — | 0x7000 |  | yes |
| V4 | constant | 0x19000:8 | — | 0x19000 |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| object_pointer (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| residual_context_caller@ram:102656/g:2/call:102658:0 | 1 | O3 | V2 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: residual_context_caller / V2 SSA output / u_20:8

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V2(("residual_context_caller / V2 SSA output<br/>u_20:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 traversalOrigin;
F1_V4(["residual_context_caller / V4 constant<br/>0x19000:8<br/>0x19000"])
class F1_V4 constantValue;
F1_O2["residual_context_caller / O2 COPY<br/>ram:0x19101<br/>writes u_20:8<br/>inputs 0x19000:8"]
F1_O2 -->|value / def-use / must| F1_V4
F1_V2 -->|value / def-use / must| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **partial**; reason: `residual_return_target`; traversed states: **11**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V2(("residual_context_caller / V2 SSA output<br/>u_20:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 traversalOrigin;
F1_O3["residual_context_caller / O3 CALLIND<br/>ram:0x19102<br/>inputs u_20:8"]
F0_V1(["residual_context_target / V1 SSA output<br/>u_28:8<br/>def O1"])
F0_V2(["residual_context_target / V2 SSA output<br/>u_30:4<br/>def O2"])
F0_V3(["residual_context_target / V3 local entry<br/>object_pointer"])
class F0_V3 entryPoint;
F0_O1["residual_context_target / O1 INT_ADD<br/>ram:0x19000<br/>writes u_28:8<br/>inputs object_pointer, 0x30:8"]
F0_O2["residual_context_target / O2 LOAD<br/>ram:0x19001<br/>writes u_30:4<br/>inputs 0x1:4, u_28:8"]
class F0_O2 loadStoreOperation;
F1_V2 -->|value / def-use / must| F1_O3
F1_O3 -.->|call input / may / call chain residual_context_caller@ram:102656/g:2/call:102658:0| F0_V3
F0_V1 -->|address / must / call chain residual_context_caller@ram:102656/g:2/call:102658:0| F0_O2
F0_V3 -->|value / def-use / must / call chain residual_context_caller@ram:102656/g:2/call:102658:0| F0_O1
F0_O1 -->|value / def-use / must / call chain residual_context_caller@ram:102656/g:2/call:102658:0| F0_V1
F0_O2 -->|value / def-use / must / call chain residual_context_caller@ram:102656/g:2/call:102658:0| F0_V2
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V2_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: residual_return_target<br/>node: residual_context_target / V2 SSA output<br/>u_30:4<br/>def O2<br/>guard: unknown<br/>certainty: unknown"}}
F0_V2 -.->|incomplete frontier| F1_V2_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V2_FORWARD_FRONTIER_0 traversalFrontier;
```

