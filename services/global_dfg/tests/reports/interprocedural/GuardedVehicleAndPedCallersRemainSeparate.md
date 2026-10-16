# Global DFG Integration Report: GuardedVehicleAndPedCallersRemainSeparate

Two callers check different Entity.type values before invoking one common function; the report keeps the callee's local guard separate from both caller-specific contexts and marks predicate compatibility unknown because X has no local tag guard.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["entity_inspect<br/>ram:0x11000"])
CALL_F1(["handle_vehicle<br/>ram:0x12000"])
CALL_F2(["handle_ped<br/>ram:0x13000"])
CALL_F1 -->|O6 at ram:0x12005 / direct| CALL_F0
CALL_F2 -->|O6 at ram:0x13005 / direct| CALL_F0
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
| entity_inspect | none | no | none |
| handle_vehicle | none | no | none |
| handle_ped | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| entity_inspect | ram:0x11000 | 1 | 7 | 10 | 0 | 2 | yes |
| handle_vehicle | ram:0x12000 | 4 | 7 | 10 | 1 | 1 | yes |
| handle_ped | ram:0x13000 | 4 | 7 | 10 | 1 | 1 | yes |

## Query observations

- entity_inspect is built and rendered as its own local graph, without an incoming caller context.
- handle_vehicle has a local type == 1 guard on its direct call to entity_inspect.
- handle_ped has a local type == 2 guard on its direct call to entity_inspect.
- The id LOAD has no callee-local discriminator guard, so predicate compatibility remains unknown even though both caller guards and object bindings are retained.
- Context completeness, object binding, call-site provenance, and local-versus-caller guards come from the service result below.

### Incoming contexts for entity_inspect's id LOAD

Completeness: **complete**; reason: `none`; visited states: **9**; target snapshot: **3**; filtered incompatible contexts: **0**; recursive context edges widened: **0**.

| Context | Call-site chain | Caller guard | Callee-local guard | Predicate compatibility | Object binding | Context status | Graph revision | Target snapshot |
|---:|---|---|---|---|---|---|---:|---:|
| 1 | handle_ped@ram:77824/g:3/call:77829:0 | value:v2[unique:77848:4] == const:2:4 | true (complete) | unknown | proven | resolved context | 1 | 3 |
| 2 | handle_vehicle@ram:73728/g:2/call:73733:0 | value:v2[unique:73752:4] == const:1:4 | true (complete) | unknown | proven | resolved context | 1 | 3 |


## Function entity_inspect

Entry: ram:0x11000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
typedef unsigned int uint32_t;

typedef struct Entity {
    uint32_t id;
    uint32_t type;
} Entity;

void entity_inspect(Entity *entity) {
    // X observes only fields in the shared Entity prefix; its graph has no caller-derived type guard.
    volatile uint32_t observed_id = entity->id;
    volatile uint32_t observed_type = entity->type;
    (void)observed_id;
    (void)observed_type;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x11000 | 0 | INT_ADD | u_10:8 | entity, 0x0:8 |
| ram:0x11001 | 0 | LOAD | u_18:4 | 0x1:8, u_10:8 |
| ram:0x11002 | 0 | COPY | u_30:4 | u_18:4 |
| ram:0x11003 | 0 | INT_ADD | u_20:8 | entity, 0x4:8 |
| ram:0x11004 | 0 | LOAD | u_28:4 | 0x1:8, u_20:8 |
| ram:0x11005 | 0 | COPY | u_38:4 | u_28:4 |
| ram:0x11006 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x11000 … ram:0x11006\nops=7"]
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
F0_V3["V3 SSA output\nu_30:4"]
F0_V6["V6 SSA output\nu_38:4"]
F0_V7["V7 local entry\nentity"]
class F0_V7 entryPoint;
F0_V8["V8 constant\n0x0:8\n0x0"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x1:8\n0x1"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x4:8\n0x4"]
class F0_V10 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 COPY\nB1"]
F0_O4["O4 INT_ADD\nB1"]
F0_O5["O5 LOAD\nB1"]
class F0_O5 loadStoreOperation;
F0_O6["O6 COPY\nB1"]
F0_O7["O7 RETURN\nB1"]
F0_V7 -->|input 0| F0_O1
F0_V8 -->|input 1| F0_O1
F0_V9 -->|input 0| F0_O2
F0_O1 -->|writes u_10:8 / input 1| F0_O2
F0_O2 -->|writes u_18:4 / input 0| F0_O3
F0_O3 -->|writes u_30:4| F0_V3
F0_V7 -->|input 0| F0_O4
F0_V10 -->|input 1| F0_O4
F0_V9 -->|input 0| F0_O5
F0_O4 -->|writes u_20:8 / input 1| F0_O5
F0_O5 -->|writes u_28:4 / input 0| F0_O6
F0_O6 -->|writes u_38:4| F0_V6
F0_V8 -->|input 0| F0_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x11000 + 0 | INT_ADD | V7, V8 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x11001 + 0 | LOAD | V9, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x11002 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x11003 + 0 | INT_ADD | V7, V10 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x11004 + 0 | LOAD | V9, V4 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x11005 + 0 | COPY | V5 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x11006 + 0 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_10:8 | O1 | — |  | yes |
| V2 | SSA output | u_18:4 | O2 | — |  | yes |
| V3 | SSA output | u_30:4 | O3 | — |  | yes |
| V4 | SSA output | u_20:8 | O4 | — |  | yes |
| V5 | SSA output | u_28:4 | O5 | — |  | yes |
| V6 | SSA output | u_38:4 | O6 | — |  | yes |
| V7 | local entry | entity | — | — |  | yes |
| V8 | constant | 0x0:8 | — | 0x0 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x4:8 | — | 0x4 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| entity (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V7 | entity (register offset 0x8, 8 bytes) |
| entity (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_10:8 |
| entity (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_18:4 |
| entity (register offset 0x8, 8 bytes) | O4 INT_ADD input[0] | V7 | entity (register offset 0x8, 8 bytes) |
| entity (register offset 0x8, 8 bytes) | O5 LOAD input[1] | V4 | u_20:8 |
| entity (register offset 0x8, 8 bytes) | O6 COPY input[0] | V5 | u_28:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| entity (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O5 | LOAD | V4 | V5 | 4 | M1 | no |

## Function handle_vehicle

Entry: ram:0x12000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
typedef unsigned int uint32_t;

typedef struct Entity {
    uint32_t id;
    uint32_t type;
} Entity;

void entity_inspect(Entity *entity); // Global prototype for the shared callee.

void handle_vehicle(Entity *entity) {
    // Only the vehicle discriminator reaches the call to X.
    if (entity->type != 1U) {
        return;
    }
    entity_inspect(entity);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x12000 | 0 | INT_ADD | u_12010:8 | entity, 0x4:8 |
| ram:0x12001 | 0 | LOAD | u_12018:4 | 0x1:8, u_12010:8 |
| ram:0x12002 | 0 | INT_EQUAL | is_vehicle | u_12018:4, 0x1:4 |
| ram:0x12003 | 0 | CBRANCH | — | 0x12005:8, is_vehicle |
| ram:0x12004 | 0 | RETURN | — | 0x0:8 |
| ram:0x12005 | 0 | CALL | — | 0x11000:8 |
| ram:0x12006 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x12000 … ram:0x12003\nops=4"]
F1_B2["B2\nram:0x12004 … ram:0x12004\nops=1"]
F1_B3["B3\nram:0x12005 … ram:0x12005\nops=1"]
F1_B4["B4\nram:0x12006 … ram:0x12006\nops=1"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 taken / in-slot 0| F1_B3
F1_B1 -->|e3 fallthrough / in-slot 0| F1_B2
F1_B3 -->|e4 unconditional / in-slot 0| F1_B4
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_12018:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_12018:4] != 0x1:4 | no |
| e4 | B3 | 0 | B4 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V4["V4 local entry\nentity"]
class F1_V4 entryPoint;
F1_V5["V5 constant\n0x4:8\n0x4"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x1:8\n0x1"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x1:4\n0x1"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0x12005:8\n0x12005"]
class F1_V8 constantValue;
F1_V9["V9 constant\n0x0:8\n0x0"]
class F1_V9 constantValue;
F1_V10["V10 constant\n0x11000:8\n0x11000"]
class F1_V10 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 INT_EQUAL\nB1"]
F1_O4["O4 CBRANCH\nB1"]
F1_O5["O5 RETURN\nB2"]
F1_O6["O6 CALL\nB3"]
F1_O7["O7 RETURN\nB4"]
F1_V4 -->|input 0| F1_O1
F1_V5 -->|input 1| F1_O1
F1_V6 -->|input 0| F1_O2
F1_O1 -->|writes u_12010:8 / input 1| F1_O2
F1_O2 -->|writes u_12018:4 / input 0| F1_O3
F1_V7 -->|input 1| F1_O3
F1_V8 -->|input 0| F1_O4
F1_O3 -->|writes is_vehicle / input 1| F1_O4
F1_V9 -->|input 0| F1_O5
F1_V10 -->|input 0| F1_O6
F1_V9 -->|input 0| F1_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x12000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x12001 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x12002 + 0 | INT_EQUAL | V2, V7 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x12003 + 0 | CBRANCH | V8, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x12004 + 0 | RETURN | V9 | — | (true && value:v2[u_12018:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x12005 + 0 | CALL | V10 | — | (true && value:v2[u_12018:4] == 0x1:4) | exact under CFG |
| O7 | B4 | ram:0x12006 + 0 | RETURN | V9 | — | (true && value:v2[u_12018:4] == 0x1:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_12010:8 | O1 | — |  | yes |
| V2 | SSA output | u_12018:4 | O2 | — |  | yes |
| V3 | SSA output | is_vehicle | O3 | — |  | yes |
| V4 | local entry | entity | — | — |  | yes |
| V5 | constant | 0x4:8 | — | 0x4 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x1:4 | — | 0x1 |  | yes |
| V8 | constant | 0x12005:8 | — | 0x12005 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
| V10 | constant | 0x11000:8 | — | 0x11000 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| entity (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | entity (register offset 0x8, 8 bytes) |
| entity (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_12010:8 |
| entity (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_12018:4 |
| entity (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | is_vehicle (register offset 0x90, 1 byte) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| entity (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| is_vehicle (register offset 0x90, 1 byte) | proven no | Single byte-level fact |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| handle_vehicle@ram:73728/g:2/call:73733:0 | 0 | O6 | V10 | 0x11000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function handle_ped

Entry: ram:0x13000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
typedef unsigned int uint32_t;

typedef struct Entity {
    uint32_t id;
    uint32_t type;
} Entity;

void entity_inspect(Entity *entity); // Global prototype for the shared callee.

void handle_ped(Entity *entity) {
    // Only the ped discriminator reaches the call to X.
    if (entity->type != 2U) {
        return;
    }
    entity_inspect(entity);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13000 | 0 | INT_ADD | u_13010:8 | entity, 0x4:8 |
| ram:0x13001 | 0 | LOAD | u_13018:4 | 0x1:8, u_13010:8 |
| ram:0x13002 | 0 | INT_EQUAL | is_ped | u_13018:4, 0x2:4 |
| ram:0x13003 | 0 | CBRANCH | — | 0x13005:8, is_ped |
| ram:0x13004 | 0 | RETURN | — | 0x0:8 |
| ram:0x13005 | 0 | CALL | — | 0x11000:8 |
| ram:0x13006 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x13000 … ram:0x13003\nops=4"]
F2_B2["B2\nram:0x13004 … ram:0x13004\nops=1"]
F2_B3["B3\nram:0x13005 … ram:0x13005\nops=1"]
F2_B4["B4\nram:0x13006 … ram:0x13006\nops=1"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 taken / in-slot 0| F2_B3
F2_B1 -->|e3 fallthrough / in-slot 0| F2_B2
F2_B3 -->|e4 unconditional / in-slot 0| F2_B4
class F2_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_13018:4] == 0x2:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_13018:4] != 0x2:4 | no |
| e4 | B3 | 0 | B4 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F2_V4["V4 local entry\nentity"]
class F2_V4 entryPoint;
F2_V5["V5 constant\n0x4:8\n0x4"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x1:8\n0x1"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0x2:4\n0x2"]
class F2_V7 constantValue;
F2_V8["V8 constant\n0x13005:8\n0x13005"]
class F2_V8 constantValue;
F2_V9["V9 constant\n0x0:8\n0x0"]
class F2_V9 constantValue;
F2_V10["V10 constant\n0x11000:8\n0x11000"]
class F2_V10 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 INT_EQUAL\nB1"]
F2_O4["O4 CBRANCH\nB1"]
F2_O5["O5 RETURN\nB2"]
F2_O6["O6 CALL\nB3"]
F2_O7["O7 RETURN\nB4"]
F2_V4 -->|input 0| F2_O1
F2_V5 -->|input 1| F2_O1
F2_V6 -->|input 0| F2_O2
F2_O1 -->|writes u_13010:8 / input 1| F2_O2
F2_O2 -->|writes u_13018:4 / input 0| F2_O3
F2_V7 -->|input 1| F2_O3
F2_V8 -->|input 0| F2_O4
F2_O3 -->|writes is_ped / input 1| F2_O4
F2_V9 -->|input 0| F2_O5
F2_V10 -->|input 0| F2_O6
F2_V9 -->|input 0| F2_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x13000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x13001 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x13002 + 0 | INT_EQUAL | V2, V7 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x13003 + 0 | CBRANCH | V8, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x13004 + 0 | RETURN | V9 | — | (true && value:v2[u_13018:4] != 0x2:4) | exact under CFG |
| O6 | B3 | ram:0x13005 + 0 | CALL | V10 | — | (true && value:v2[u_13018:4] == 0x2:4) | exact under CFG |
| O7 | B4 | ram:0x13006 + 0 | RETURN | V9 | — | (true && value:v2[u_13018:4] == 0x2:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_13010:8 | O1 | — |  | yes |
| V2 | SSA output | u_13018:4 | O2 | — |  | yes |
| V3 | SSA output | is_ped | O3 | — |  | yes |
| V4 | local entry | entity | — | — |  | yes |
| V5 | constant | 0x4:8 | — | 0x4 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x2:4 | — | 0x2 |  | yes |
| V8 | constant | 0x13005:8 | — | 0x13005 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
| V10 | constant | 0x11000:8 | — | 0x11000 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| entity (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | entity (register offset 0x8, 8 bytes) |
| entity (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_13010:8 |
| entity (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_13018:4 |
| entity (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | is_ped (register offset 0x90, 1 byte) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| entity (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| is_ped (register offset 0x90, 1 byte) | proven no | Single byte-level fact |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| handle_ped@ram:77824/g:3/call:77829:0 | 0 | O6 | V10 | 0x11000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: entity_inspect / V7 local entry / entity

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **4**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V7(("entity_inspect / V7 local entry<br/>entity<br/>[TRAVERSAL ORIGIN]"))
class F0_V7 entryPointOrigin;
F2_V4(["handle_ped / V4 local entry<br/>entity"])
class F2_V4 entryPoint;
F1_V4(["handle_vehicle / V4 local entry<br/>entity"])
class F1_V4 entryPoint;
F0_V7 -.->|call input / may / value:v2&#91;u_13018:4&#93; == 0x2:4| F2_V4
F0_V7 -.->|call input / may / value:v2&#91;u_12018:4&#93; == 0x1:4| F1_V4
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V7_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: handle_vehicle / V4 local entry<br/>entity<br/>guard: unknown<br/>certainty: unknown"}}
F1_V4 -.->|incomplete frontier| F0_V7_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V7_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **27**; nodes: **13**; edges: **12**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["entity_inspect / V1 SSA output<br/>u_10:8<br/>def O1"])
F0_V2(["entity_inspect / V2 SSA output<br/>u_18:4<br/>def O2"])
F0_V3(["entity_inspect / V3 SSA output<br/>u_30:4<br/>def O3"])
F0_V4(["entity_inspect / V4 SSA output<br/>u_20:8<br/>def O4"])
F0_V5(["entity_inspect / V5 SSA output<br/>u_28:4<br/>def O5"])
F0_V6(["entity_inspect / V6 SSA output<br/>u_38:4<br/>def O6"])
F0_V7(("entity_inspect / V7 local entry<br/>entity<br/>[TRAVERSAL ORIGIN]"))
class F0_V7 entryPointOrigin;
F0_O1["entity_inspect / O1 INT_ADD<br/>ram:0x11000<br/>writes u_10:8<br/>inputs entity, 0x0:8"]
F0_O2["entity_inspect / O2 LOAD<br/>ram:0x11001<br/>writes u_18:4<br/>inputs 0x1:8, u_10:8"]
class F0_O2 loadStoreOperation;
F0_O3["entity_inspect / O3 COPY<br/>ram:0x11002<br/>writes u_30:4<br/>inputs u_18:4"]
F0_O4["entity_inspect / O4 INT_ADD<br/>ram:0x11003<br/>writes u_20:8<br/>inputs entity, 0x4:8"]
F0_O5["entity_inspect / O5 LOAD<br/>ram:0x11004<br/>writes u_28:4<br/>inputs 0x1:8, u_20:8"]
class F0_O5 loadStoreOperation;
F0_O6["entity_inspect / O6 COPY<br/>ram:0x11005<br/>writes u_38:4<br/>inputs u_28:4"]
F0_V1 -->|address / must| F0_O2
F0_V2 -->|value / def-use / must| F0_O3
F0_V4 -->|address / must| F0_O5
F0_V5 -->|value / def-use / must| F0_O6
F0_V7 -->|value / def-use / must| F0_O1
F0_V7 -->|value / def-use / must| F0_O4
F0_O1 -->|value / def-use / must| F0_V1
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
F0_O4 -->|value / def-use / must| F0_V4
F0_O5 -->|value / def-use / must| F0_V5
F0_O6 -->|value / def-use / must| F0_V6
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

