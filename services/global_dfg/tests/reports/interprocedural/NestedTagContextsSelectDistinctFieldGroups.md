# Global DFG Integration Report: NestedTagContextsSelectDistinctFieldGroups

One shared function branches on Entity.type and then Entity.flags; callers constrained to (1, 3) and (2, 4) retain only their compatible field group.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["nested_entity_access<br/>ram:0x15000"])
CALL_F1(["nested_vehicle_handler<br/>ram:0x16000"])
CALL_F2(["nested_ped_handler<br/>ram:0x17000"])
CALL_F1 -->|O11 at ram:0x1600a / direct| CALL_F0
CALL_F2 -->|O11 at ram:0x1700a / direct| CALL_F0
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
| nested_entity_access | none | no | none |
| nested_vehicle_handler | none | no | none |
| nested_ped_handler | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| nested_entity_access | ram:0x15000 | 9 | 23 | 29 | 0 | 5 | yes |
| nested_vehicle_handler | ram:0x16000 | 6 | 12 | 16 | 1 | 2 | yes |
| nested_ped_handler | ram:0x17000 | 6 | 12 | 16 | 1 | 2 | yes |

## Query observations

- The callee's local graph retains both field groups and their own nested tag guards.
- The (type=1, flags=3) caller is compatible with offset 0x50 and filtered from offset 0x60.
- The (type=2, flags=4) caller is compatible with offset 0x60 and filtered from offset 0x50.
- No local graph is cloned or rewritten when caller contexts are queried.

### Incoming contexts for the Entity.vehicle_payload LOAD

Completeness: **complete**; reason: `none`; visited states: **10**; target snapshot: **3**; filtered incompatible contexts: **1**; recursive context edges widened: **0**.

| Context | Call-site chain | Caller guard | Callee-local guard | Predicate compatibility | Object binding | Context status | Graph revision | Target snapshot |
|---:|---|---|---|---|---|---|---:|---:|
| 1 | nested_vehicle_handler@ram:90112/g:2/call:90122:0 | (value:v2[unique:90136:4] == const:1:4 && value:v5[unique:90152:4] == const:3:4) | ((true && value:v2[unique:86040:4] == const:1:4) && value:v6[unique:86056:4] == const:3:4) (complete) | compatible | proven | resolved context | 1 | 3 |


### Incoming contexts for the Entity.ped_payload LOAD

Completeness: **complete**; reason: `none`; visited states: **10**; target snapshot: **3**; filtered incompatible contexts: **1**; recursive context edges widened: **0**.

| Context | Call-site chain | Caller guard | Callee-local guard | Predicate compatibility | Object binding | Context status | Graph revision | Target snapshot |
|---:|---|---|---|---|---|---|---:|---:|
| 1 | nested_ped_handler@ram:94208/g:3/call:94218:0 | (value:v2[unique:94232:4] == const:2:4 && value:v5[unique:94248:4] == const:4:4) | (((true && value:v2[unique:86040:4] != const:1:4) && value:v2[unique:86040:4] == const:2:4) && value:v11[unique:86056:4] == const:4:4) (complete) | compatible | proven | resolved context | 1 | 3 |


## Function nested_entity_access

Entry: ram:0x15000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
typedef unsigned int uint32_t;
typedef unsigned char uint8_t;

typedef struct Entity {
    uint32_t id;
    uint32_t type;
    uint32_t flags;
    uint8_t reserved_0c[0x44];
    uint32_t vehicle_payload;
    uint8_t reserved_54[0x0c];
    uint32_t ped_payload;
} Entity;

void nested_entity_access(Entity *entity) {
    if (entity->type == 1U && entity->flags == 3U) {
        volatile uint32_t observed = entity->vehicle_payload; // Offset 0x50.
        (void)observed;
    }
    if (entity->type == 2U && entity->flags == 4U) {
        volatile uint32_t observed = entity->ped_payload; // Offset 0x60.
        (void)observed;
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x15000 | 0 | INT_ADD | u_15010:8 | entity, 0x4:8 |
| ram:0x15001 | 0 | LOAD | u_15018:4 | 0x1:8, u_15010:8 |
| ram:0x15002 | 0 | INT_EQUAL | register:0x90:1 | u_15018:4, 0x1:4 |
| ram:0x15003 | 0 | CBRANCH | — | 0x15007:8, register:0x90:1 |
| ram:0x15004 | 0 | INT_EQUAL | register:0x90:1 | u_15018:4, 0x2:4 |
| ram:0x15005 | 0 | CBRANCH | — | 0x1500f:8, register:0x90:1 |
| ram:0x15006 | 0 | RETURN | — | 0x0:8 |
| ram:0x15007 | 0 | INT_ADD | u_15020:8 | entity, 0x8:8 |
| ram:0x15008 | 0 | LOAD | u_15028:4 | 0x1:8, u_15020:8 |
| ram:0x15009 | 0 | INT_EQUAL | register:0x91:1 | u_15028:4, 0x3:4 |
| ram:0x1500a | 0 | CBRANCH | — | 0x1500c:8, register:0x91:1 |
| ram:0x1500b | 0 | RETURN | — | 0x0:8 |
| ram:0x1500c | 0 | INT_ADD | u_15030:8 | entity, 0x50:8 |
| ram:0x1500d | 0 | LOAD | u_15038:4 | 0x1:8, u_15030:8 |
| ram:0x1500e | 0 | RETURN | — | 0x0:8 |
| ram:0x1500f | 0 | INT_ADD | u_15020:8 | entity, 0x8:8 |
| ram:0x15010 | 0 | LOAD | u_15028:4 | 0x1:8, u_15020:8 |
| ram:0x15011 | 0 | INT_EQUAL | register:0x91:1 | u_15028:4, 0x4:4 |
| ram:0x15012 | 0 | CBRANCH | — | 0x15014:8, register:0x91:1 |
| ram:0x15013 | 0 | RETURN | — | 0x0:8 |
| ram:0x15014 | 0 | INT_ADD | u_15040:8 | entity, 0x60:8 |
| ram:0x15015 | 0 | LOAD | u_15048:4 | 0x1:8, u_15040:8 |
| ram:0x15016 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x15000 … ram:0x15003\nops=4"]
F0_B2["B2\nram:0x15004 … ram:0x15005\nops=2"]
F0_B3["B3\nram:0x15006 … ram:0x15006\nops=1"]
F0_B4["B4\nram:0x15007 … ram:0x1500a\nops=4"]
F0_B5["B5\nram:0x1500b … ram:0x1500b\nops=1"]
F0_B6["B6\nram:0x1500c … ram:0x1500e\nops=3"]
F0_B7["B7\nram:0x1500f … ram:0x15012\nops=4"]
F0_B8["B8\nram:0x15013 … ram:0x15013\nops=1"]
F0_B9["B9\nram:0x15014 … ram:0x15016\nops=3"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B4
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 taken / in-slot 0| F0_B7
F0_B2 -->|e5 fallthrough / in-slot 0| F0_B3
F0_B4 -->|e6 taken / in-slot 0| F0_B6
F0_B4 -->|e7 fallthrough / in-slot 0| F0_B5
F0_B7 -->|e8 taken / in-slot 0| F0_B9
F0_B7 -->|e9 fallthrough / in-slot 0| F0_B8
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | value:v2[u_15018:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_15018:4] != 0x1:4 | no |
| e4 | B2 | 0 | B7 | 0 | taken | value:v2[u_15018:4] == 0x2:4 | no |
| e5 | B2 | 1 | B3 | 0 | fallthrough | value:v2[u_15018:4] != 0x2:4 | no |
| e6 | B4 | 0 | B6 | 0 | taken | value:v6[u_15028:4] == 0x3:4 | no |
| e7 | B4 | 1 | B5 | 0 | fallthrough | value:v6[u_15028:4] != 0x3:4 | no |
| e8 | B7 | 0 | B9 | 0 | taken | value:v11[u_15028:4] == 0x4:4 | no |
| e9 | B7 | 1 | B8 | 0 | fallthrough | value:v11[u_15028:4] != 0x4:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V9["V9 SSA output\nu_15038:4"]
F0_V14["V14 SSA output\nu_15048:4"]
F0_V15["V15 local entry\nentity"]
class F0_V15 entryPoint;
F0_V16["V16 constant\n0x4:8\n0x4"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0x1:8\n0x1"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0x1:4\n0x1"]
class F0_V18 constantValue;
F0_V19["V19 constant\n0x15007:8\n0x15007"]
class F0_V19 constantValue;
F0_V20["V20 constant\n0x2:4\n0x2"]
class F0_V20 constantValue;
F0_V21["V21 constant\n0x1500f:8\n0x1500f"]
class F0_V21 constantValue;
F0_V22["V22 constant\n0x0:8\n0x0"]
class F0_V22 constantValue;
F0_V23["V23 constant\n0x8:8\n0x8"]
class F0_V23 constantValue;
F0_V24["V24 constant\n0x3:4\n0x3"]
class F0_V24 constantValue;
F0_V25["V25 constant\n0x1500c:8\n0x1500c"]
class F0_V25 constantValue;
F0_V26["V26 constant\n0x50:8\n0x50"]
class F0_V26 constantValue;
F0_V27["V27 constant\n0x4:4\n0x4"]
class F0_V27 constantValue;
F0_V28["V28 constant\n0x15014:8\n0x15014"]
class F0_V28 constantValue;
F0_V29["V29 constant\n0x60:8\n0x60"]
class F0_V29 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_EQUAL\nB1"]
F0_O4["O4 CBRANCH\nB1"]
F0_O5["O5 INT_EQUAL\nB2"]
F0_O6["O6 CBRANCH\nB2"]
F0_O7["O7 RETURN\nB3"]
F0_O8["O8 INT_ADD\nB4"]
F0_O9["O9 LOAD\nB4"]
class F0_O9 loadStoreOperation;
F0_O10["O10 INT_EQUAL\nB4"]
F0_O11["O11 CBRANCH\nB4"]
F0_O12["O12 RETURN\nB5"]
F0_O13["O13 INT_ADD\nB6"]
F0_O14["O14 LOAD\nB6"]
class F0_O14 loadStoreOperation;
F0_O15["O15 RETURN\nB6"]
F0_O16["O16 INT_ADD\nB7"]
F0_O17["O17 LOAD\nB7"]
class F0_O17 loadStoreOperation;
F0_O18["O18 INT_EQUAL\nB7"]
F0_O19["O19 CBRANCH\nB7"]
F0_O20["O20 RETURN\nB8"]
F0_O21["O21 INT_ADD\nB9"]
F0_O22["O22 LOAD\nB9"]
class F0_O22 loadStoreOperation;
F0_O23["O23 RETURN\nB9"]
F0_V15 -->|input 0| F0_O1
F0_V16 -->|input 1| F0_O1
F0_V17 -->|input 0| F0_O2
F0_O1 -->|writes u_15010:8 / input 1| F0_O2
F0_O2 -->|writes u_15018:4 / input 0| F0_O3
F0_V18 -->|input 1| F0_O3
F0_V19 -->|input 0| F0_O4
F0_O3 -->|writes register:0x90:1 / input 1| F0_O4
F0_O2 -->|writes u_15018:4 / input 0| F0_O5
F0_V20 -->|input 1| F0_O5
F0_V21 -->|input 0| F0_O6
F0_O5 -->|writes register:0x90:1 / input 1| F0_O6
F0_V22 -->|input 0| F0_O7
F0_V15 -->|input 0| F0_O8
F0_V23 -->|input 1| F0_O8
F0_V17 -->|input 0| F0_O9
F0_O8 -->|writes u_15020:8 / input 1| F0_O9
F0_O9 -->|writes u_15028:4 / input 0| F0_O10
F0_V24 -->|input 1| F0_O10
F0_V25 -->|input 0| F0_O11
F0_O10 -->|writes register:0x91:1 / input 1| F0_O11
F0_V22 -->|input 0| F0_O12
F0_V15 -->|input 0| F0_O13
F0_V26 -->|input 1| F0_O13
F0_V17 -->|input 0| F0_O14
F0_O13 -->|writes u_15030:8 / input 1| F0_O14
F0_O14 -->|writes u_15038:4| F0_V9
F0_V22 -->|input 0| F0_O15
F0_V15 -->|input 0| F0_O16
F0_V23 -->|input 1| F0_O16
F0_V17 -->|input 0| F0_O17
F0_O16 -->|writes u_15020:8 / input 1| F0_O17
F0_O17 -->|writes u_15028:4 / input 0| F0_O18
F0_V27 -->|input 1| F0_O18
F0_V28 -->|input 0| F0_O19
F0_O18 -->|writes register:0x91:1 / input 1| F0_O19
F0_V22 -->|input 0| F0_O20
F0_V15 -->|input 0| F0_O21
F0_V29 -->|input 1| F0_O21
F0_V17 -->|input 0| F0_O22
F0_O21 -->|writes u_15040:8 / input 1| F0_O22
F0_O22 -->|writes u_15048:4| F0_V14
F0_V22 -->|input 0| F0_O23
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x15000 + 0 | INT_ADD | V15, V16 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x15001 + 0 | LOAD | V17, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x15002 + 0 | INT_EQUAL | V2, V18 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x15003 + 0 | CBRANCH | V19, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x15004 + 0 | INT_EQUAL | V2, V20 | V4 | (true && value:v2[u_15018:4] != 0x1:4) | exact under CFG |
| O6 | B2 | ram:0x15005 + 0 | CBRANCH | V21, V4 | — | (true && value:v2[u_15018:4] != 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x15006 + 0 | RETURN | V22 | — | ((true && value:v2[u_15018:4] != 0x1:4) && value:v2[u_15018:4] != 0x2:4) | exact under CFG |
| O8 | B4 | ram:0x15007 + 0 | INT_ADD | V15, V23 | V5 | (true && value:v2[u_15018:4] == 0x1:4) | exact under CFG |
| O9 | B4 | ram:0x15008 + 0 | LOAD | V17, V5 | V6 | (true && value:v2[u_15018:4] == 0x1:4) | exact under CFG |
| O10 | B4 | ram:0x15009 + 0 | INT_EQUAL | V6, V24 | V7 | (true && value:v2[u_15018:4] == 0x1:4) | exact under CFG |
| O11 | B4 | ram:0x1500a + 0 | CBRANCH | V25, V7 | — | (true && value:v2[u_15018:4] == 0x1:4) | exact under CFG |
| O12 | B5 | ram:0x1500b + 0 | RETURN | V22 | — | ((true && value:v2[u_15018:4] == 0x1:4) && value:v6[u_15028:4] != 0x3:4) | exact under CFG |
| O13 | B6 | ram:0x1500c + 0 | INT_ADD | V15, V26 | V8 | ((true && value:v2[u_15018:4] == 0x1:4) && value:v6[u_15028:4] == 0x3:4) | exact under CFG |
| O14 | B6 | ram:0x1500d + 0 | LOAD | V17, V8 | V9 | ((true && value:v2[u_15018:4] == 0x1:4) && value:v6[u_15028:4] == 0x3:4) | exact under CFG |
| O15 | B6 | ram:0x1500e + 0 | RETURN | V22 | — | ((true && value:v2[u_15018:4] == 0x1:4) && value:v6[u_15028:4] == 0x3:4) | exact under CFG |
| O16 | B7 | ram:0x1500f + 0 | INT_ADD | V15, V23 | V10 | ((true && value:v2[u_15018:4] != 0x1:4) && value:v2[u_15018:4] == 0x2:4) | exact under CFG |
| O17 | B7 | ram:0x15010 + 0 | LOAD | V17, V10 | V11 | ((true && value:v2[u_15018:4] != 0x1:4) && value:v2[u_15018:4] == 0x2:4) | exact under CFG |
| O18 | B7 | ram:0x15011 + 0 | INT_EQUAL | V11, V27 | V12 | ((true && value:v2[u_15018:4] != 0x1:4) && value:v2[u_15018:4] == 0x2:4) | exact under CFG |
| O19 | B7 | ram:0x15012 + 0 | CBRANCH | V28, V12 | — | ((true && value:v2[u_15018:4] != 0x1:4) && value:v2[u_15018:4] == 0x2:4) | exact under CFG |
| O20 | B8 | ram:0x15013 + 0 | RETURN | V22 | — | (((true && value:v2[u_15018:4] != 0x1:4) && value:v2[u_15018:4] == 0x2:4) && value:v11[u_15028:4] != 0x4:4) | exact under CFG |
| O21 | B9 | ram:0x15014 + 0 | INT_ADD | V15, V29 | V13 | (((true && value:v2[u_15018:4] != 0x1:4) && value:v2[u_15018:4] == 0x2:4) && value:v11[u_15028:4] == 0x4:4) | exact under CFG |
| O22 | B9 | ram:0x15015 + 0 | LOAD | V17, V13 | V14 | (((true && value:v2[u_15018:4] != 0x1:4) && value:v2[u_15018:4] == 0x2:4) && value:v11[u_15028:4] == 0x4:4) | exact under CFG |
| O23 | B9 | ram:0x15016 + 0 | RETURN | V22 | — | (((true && value:v2[u_15018:4] != 0x1:4) && value:v2[u_15018:4] == 0x2:4) && value:v11[u_15028:4] == 0x4:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_15010:8 | O1 | — |  | yes |
| V2 | SSA output | u_15018:4 | O2 | — |  | yes |
| V3 | SSA output | register:0x90:1 | O3 | — |  | yes |
| V4 | SSA output | register:0x90:1 | O5 | — |  | yes |
| V5 | SSA output | u_15020:8 | O8 | — |  | yes |
| V6 | SSA output | u_15028:4 | O9 | — |  | yes |
| V7 | SSA output | register:0x91:1 | O10 | — |  | yes |
| V8 | SSA output | u_15030:8 | O13 | — |  | yes |
| V9 | SSA output | u_15038:4 | O14 | — |  | yes |
| V10 | SSA output | u_15020:8 | O16 | — |  | yes |
| V11 | SSA output | u_15028:4 | O17 | — |  | yes |
| V12 | SSA output | register:0x91:1 | O18 | — |  | yes |
| V13 | SSA output | u_15040:8 | O21 | — |  | yes |
| V14 | SSA output | u_15048:4 | O22 | — |  | yes |
| V15 | local entry | entity | — | — |  | yes |
| V16 | constant | 0x4:8 | — | 0x4 |  | yes |
| V17 | constant | 0x1:8 | — | 0x1 |  | yes |
| V18 | constant | 0x1:4 | — | 0x1 |  | yes |
| V19 | constant | 0x15007:8 | — | 0x15007 |  | yes |
| V20 | constant | 0x2:4 | — | 0x2 |  | yes |
| V21 | constant | 0x1500f:8 | — | 0x1500f |  | yes |
| V22 | constant | 0x0:8 | — | 0x0 |  | yes |
| V23 | constant | 0x8:8 | — | 0x8 |  | yes |
| V24 | constant | 0x3:4 | — | 0x3 |  | yes |
| V25 | constant | 0x1500c:8 | — | 0x1500c |  | yes |
| V26 | constant | 0x50:8 | — | 0x50 |  | yes |
| V27 | constant | 0x4:4 | — | 0x4 |  | yes |
| V28 | constant | 0x15014:8 | — | 0x15014 |  | yes |
| V29 | constant | 0x60:8 | — | 0x60 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| entity (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V15 | entity (register offset 0x8, 8 bytes) |
| entity (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_15010:8 |
| entity (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_15018:4 |
| entity (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | unnamed register slice (register offset 0x90, 1 byte) |
| entity (register offset 0x8, 8 bytes) | O5 INT_EQUAL input[0] | V2 | u_15018:4 |
| entity (register offset 0x8, 8 bytes) | O6 CBRANCH input[1] | V4 | unnamed register slice (register offset 0x90, 1 byte) |
| entity (register offset 0x8, 8 bytes) | O8 INT_ADD input[0] | V15 | entity (register offset 0x8, 8 bytes) |
| entity (register offset 0x8, 8 bytes) | O9 LOAD input[1] | V5 | u_15020:8 |
| entity (register offset 0x8, 8 bytes) | O10 INT_EQUAL input[0] | V6 | u_15028:4 |
| entity (register offset 0x8, 8 bytes) | O11 CBRANCH input[1] | V7 | unnamed register slice (register offset 0x91, 1 byte) |
| entity (register offset 0x8, 8 bytes) | O13 INT_ADD input[0] | V15 | entity (register offset 0x8, 8 bytes) |
| entity (register offset 0x8, 8 bytes) | O14 LOAD input[1] | V8 | u_15030:8 |
| entity (register offset 0x8, 8 bytes) | O16 INT_ADD input[0] | V15 | entity (register offset 0x8, 8 bytes) |
| entity (register offset 0x8, 8 bytes) | O17 LOAD input[1] | V10 | u_15020:8 |
| entity (register offset 0x8, 8 bytes) | O18 INT_EQUAL input[0] | V11 | u_15028:4 |
| entity (register offset 0x8, 8 bytes) | O19 CBRANCH input[1] | V12 | unnamed register slice (register offset 0x91, 1 byte) |
| entity (register offset 0x8, 8 bytes) | O21 INT_ADD input[0] | V15 | entity (register offset 0x8, 8 bytes) |
| entity (register offset 0x8, 8 bytes) | O22 LOAD input[1] | V13 | u_15040:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| entity (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| unnamed register slice (register offset 0x90, 2 bytes) | proven no | 2 adjacent byte-level facts |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O9 | LOAD | V5 | V6 | 4 | M1 | no |
| M3 | O14 | LOAD | V8 | V9 | 4 | M2 | no |
| M4 | O17 | LOAD | V10 | V11 | 4 | M3 | no |
| M5 | O22 | LOAD | V13 | V14 | 4 | M4 | no |

## Function nested_vehicle_handler

Entry: ram:0x16000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
typedef unsigned int uint32_t;
typedef struct Entity Entity;
void nested_entity_access(Entity *entity);

void nested_vehicle_handler(Entity *entity) {
    if (entity->type == 1U && entity->flags == 3U) {
        nested_entity_access(entity);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x16000 | 0 | INT_ADD | u_16010:8 | entity, 0x4:8 |
| ram:0x16001 | 0 | LOAD | u_16018:4 | 0x1:8, u_16010:8 |
| ram:0x16002 | 0 | INT_EQUAL | register:0x90:1 | u_16018:4, 0x1:4 |
| ram:0x16003 | 0 | CBRANCH | — | 0x16005:8, register:0x90:1 |
| ram:0x16004 | 0 | RETURN | — | 0x0:8 |
| ram:0x16005 | 0 | INT_ADD | u_16020:8 | entity, 0x8:8 |
| ram:0x16006 | 0 | LOAD | u_16028:4 | 0x1:8, u_16020:8 |
| ram:0x16007 | 0 | INT_EQUAL | register:0x91:1 | u_16028:4, 0x3:4 |
| ram:0x16008 | 0 | CBRANCH | — | 0x1600a:8, register:0x91:1 |
| ram:0x16009 | 0 | RETURN | — | 0x0:8 |
| ram:0x1600a | 0 | CALL | — | 0x15000:8 |
| ram:0x1600b | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x16000 … ram:0x16003\nops=4"]
F1_B2["B2\nram:0x16004 … ram:0x16004\nops=1"]
F1_B3["B3\nram:0x16005 … ram:0x16008\nops=4"]
F1_B4["B4\nram:0x16009 … ram:0x16009\nops=1"]
F1_B5["B5\nram:0x1600a … ram:0x1600a\nops=1"]
F1_B6["B6\nram:0x1600b … ram:0x1600b\nops=1"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 taken / in-slot 0| F1_B3
F1_B1 -->|e3 fallthrough / in-slot 0| F1_B2
F1_B3 -->|e4 taken / in-slot 0| F1_B5
F1_B3 -->|e5 fallthrough / in-slot 0| F1_B4
F1_B5 -->|e6 unconditional / in-slot 0| F1_B6
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_16018:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_16018:4] != 0x1:4 | no |
| e4 | B3 | 0 | B5 | 0 | taken | value:v5[u_16028:4] == 0x3:4 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | value:v5[u_16028:4] != 0x3:4 | no |
| e6 | B5 | 0 | B6 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V7["V7 local entry\nentity"]
class F1_V7 entryPoint;
F1_V8["V8 constant\n0x4:8\n0x4"]
class F1_V8 constantValue;
F1_V9["V9 constant\n0x1:8\n0x1"]
class F1_V9 constantValue;
F1_V10["V10 constant\n0x1:4\n0x1"]
class F1_V10 constantValue;
F1_V11["V11 constant\n0x16005:8\n0x16005"]
class F1_V11 constantValue;
F1_V12["V12 constant\n0x0:8\n0x0"]
class F1_V12 constantValue;
F1_V13["V13 constant\n0x8:8\n0x8"]
class F1_V13 constantValue;
F1_V14["V14 constant\n0x3:4\n0x3"]
class F1_V14 constantValue;
F1_V15["V15 constant\n0x1600a:8\n0x1600a"]
class F1_V15 constantValue;
F1_V16["V16 constant\n0x15000:8\n0x15000"]
class F1_V16 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 INT_EQUAL\nB1"]
F1_O4["O4 CBRANCH\nB1"]
F1_O5["O5 RETURN\nB2"]
F1_O6["O6 INT_ADD\nB3"]
F1_O7["O7 LOAD\nB3"]
class F1_O7 loadStoreOperation;
F1_O8["O8 INT_EQUAL\nB3"]
F1_O9["O9 CBRANCH\nB3"]
F1_O10["O10 RETURN\nB4"]
F1_O11["O11 CALL\nB5"]
F1_O12["O12 RETURN\nB6"]
F1_V7 -->|input 0| F1_O1
F1_V8 -->|input 1| F1_O1
F1_V9 -->|input 0| F1_O2
F1_O1 -->|writes u_16010:8 / input 1| F1_O2
F1_O2 -->|writes u_16018:4 / input 0| F1_O3
F1_V10 -->|input 1| F1_O3
F1_V11 -->|input 0| F1_O4
F1_O3 -->|writes register:0x90:1 / input 1| F1_O4
F1_V12 -->|input 0| F1_O5
F1_V7 -->|input 0| F1_O6
F1_V13 -->|input 1| F1_O6
F1_V9 -->|input 0| F1_O7
F1_O6 -->|writes u_16020:8 / input 1| F1_O7
F1_O7 -->|writes u_16028:4 / input 0| F1_O8
F1_V14 -->|input 1| F1_O8
F1_V15 -->|input 0| F1_O9
F1_O8 -->|writes register:0x91:1 / input 1| F1_O9
F1_V12 -->|input 0| F1_O10
F1_V16 -->|input 0| F1_O11
F1_V12 -->|input 0| F1_O12
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x16000 + 0 | INT_ADD | V7, V8 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x16001 + 0 | LOAD | V9, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x16002 + 0 | INT_EQUAL | V2, V10 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x16003 + 0 | CBRANCH | V11, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x16004 + 0 | RETURN | V12 | — | (true && value:v2[u_16018:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x16005 + 0 | INT_ADD | V7, V13 | V4 | (true && value:v2[u_16018:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x16006 + 0 | LOAD | V9, V4 | V5 | (true && value:v2[u_16018:4] == 0x1:4) | exact under CFG |
| O8 | B3 | ram:0x16007 + 0 | INT_EQUAL | V5, V14 | V6 | (true && value:v2[u_16018:4] == 0x1:4) | exact under CFG |
| O9 | B3 | ram:0x16008 + 0 | CBRANCH | V15, V6 | — | (true && value:v2[u_16018:4] == 0x1:4) | exact under CFG |
| O10 | B4 | ram:0x16009 + 0 | RETURN | V12 | — | ((true && value:v2[u_16018:4] == 0x1:4) && value:v5[u_16028:4] != 0x3:4) | exact under CFG |
| O11 | B5 | ram:0x1600a + 0 | CALL | V16 | — | ((true && value:v2[u_16018:4] == 0x1:4) && value:v5[u_16028:4] == 0x3:4) | exact under CFG |
| O12 | B6 | ram:0x1600b + 0 | RETURN | V12 | — | ((true && value:v2[u_16018:4] == 0x1:4) && value:v5[u_16028:4] == 0x3:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_16010:8 | O1 | — |  | yes |
| V2 | SSA output | u_16018:4 | O2 | — |  | yes |
| V3 | SSA output | register:0x90:1 | O3 | — |  | yes |
| V4 | SSA output | u_16020:8 | O6 | — |  | yes |
| V5 | SSA output | u_16028:4 | O7 | — |  | yes |
| V6 | SSA output | register:0x91:1 | O8 | — |  | yes |
| V7 | local entry | entity | — | — |  | yes |
| V8 | constant | 0x4:8 | — | 0x4 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x1:4 | — | 0x1 |  | yes |
| V11 | constant | 0x16005:8 | — | 0x16005 |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
| V13 | constant | 0x8:8 | — | 0x8 |  | yes |
| V14 | constant | 0x3:4 | — | 0x3 |  | yes |
| V15 | constant | 0x1600a:8 | — | 0x1600a |  | yes |
| V16 | constant | 0x15000:8 | — | 0x15000 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| entity (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V7 | entity (register offset 0x8, 8 bytes) |
| entity (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_16010:8 |
| entity (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_16018:4 |
| entity (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | unnamed register slice (register offset 0x90, 1 byte) |
| entity (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V7 | entity (register offset 0x8, 8 bytes) |
| entity (register offset 0x8, 8 bytes) | O7 LOAD input[1] | V4 | u_16020:8 |
| entity (register offset 0x8, 8 bytes) | O8 INT_EQUAL input[0] | V5 | u_16028:4 |
| entity (register offset 0x8, 8 bytes) | O9 CBRANCH input[1] | V6 | unnamed register slice (register offset 0x91, 1 byte) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| entity (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| unnamed register slice (register offset 0x90, 2 bytes) | proven no | 2 adjacent byte-level facts |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| nested_vehicle_handler@ram:90112/g:2/call:90122:0 | 0 | O11 | V16 | 0x15000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O7 | LOAD | V4 | V5 | 4 | M1 | no |

## Function nested_ped_handler

Entry: ram:0x17000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
typedef unsigned int uint32_t;
typedef struct Entity Entity;
void nested_entity_access(Entity *entity);

void nested_ped_handler(Entity *entity) {
    if (entity->type == 2U && entity->flags == 4U) {
        nested_entity_access(entity);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x17000 | 0 | INT_ADD | u_17010:8 | entity, 0x4:8 |
| ram:0x17001 | 0 | LOAD | u_17018:4 | 0x1:8, u_17010:8 |
| ram:0x17002 | 0 | INT_EQUAL | register:0x90:1 | u_17018:4, 0x2:4 |
| ram:0x17003 | 0 | CBRANCH | — | 0x17005:8, register:0x90:1 |
| ram:0x17004 | 0 | RETURN | — | 0x0:8 |
| ram:0x17005 | 0 | INT_ADD | u_17020:8 | entity, 0x8:8 |
| ram:0x17006 | 0 | LOAD | u_17028:4 | 0x1:8, u_17020:8 |
| ram:0x17007 | 0 | INT_EQUAL | register:0x91:1 | u_17028:4, 0x4:4 |
| ram:0x17008 | 0 | CBRANCH | — | 0x1700a:8, register:0x91:1 |
| ram:0x17009 | 0 | RETURN | — | 0x0:8 |
| ram:0x1700a | 0 | CALL | — | 0x15000:8 |
| ram:0x1700b | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x17000 … ram:0x17003\nops=4"]
F2_B2["B2\nram:0x17004 … ram:0x17004\nops=1"]
F2_B3["B3\nram:0x17005 … ram:0x17008\nops=4"]
F2_B4["B4\nram:0x17009 … ram:0x17009\nops=1"]
F2_B5["B5\nram:0x1700a … ram:0x1700a\nops=1"]
F2_B6["B6\nram:0x1700b … ram:0x1700b\nops=1"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 taken / in-slot 0| F2_B3
F2_B1 -->|e3 fallthrough / in-slot 0| F2_B2
F2_B3 -->|e4 taken / in-slot 0| F2_B5
F2_B3 -->|e5 fallthrough / in-slot 0| F2_B4
F2_B5 -->|e6 unconditional / in-slot 0| F2_B6
class F2_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_17018:4] == 0x2:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_17018:4] != 0x2:4 | no |
| e4 | B3 | 0 | B5 | 0 | taken | value:v5[u_17028:4] == 0x4:4 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | value:v5[u_17028:4] != 0x4:4 | no |
| e6 | B5 | 0 | B6 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F2_V7["V7 local entry\nentity"]
class F2_V7 entryPoint;
F2_V8["V8 constant\n0x4:8\n0x4"]
class F2_V8 constantValue;
F2_V9["V9 constant\n0x1:8\n0x1"]
class F2_V9 constantValue;
F2_V10["V10 constant\n0x2:4\n0x2"]
class F2_V10 constantValue;
F2_V11["V11 constant\n0x17005:8\n0x17005"]
class F2_V11 constantValue;
F2_V12["V12 constant\n0x0:8\n0x0"]
class F2_V12 constantValue;
F2_V13["V13 constant\n0x8:8\n0x8"]
class F2_V13 constantValue;
F2_V14["V14 constant\n0x4:4\n0x4"]
class F2_V14 constantValue;
F2_V15["V15 constant\n0x1700a:8\n0x1700a"]
class F2_V15 constantValue;
F2_V16["V16 constant\n0x15000:8\n0x15000"]
class F2_V16 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 INT_EQUAL\nB1"]
F2_O4["O4 CBRANCH\nB1"]
F2_O5["O5 RETURN\nB2"]
F2_O6["O6 INT_ADD\nB3"]
F2_O7["O7 LOAD\nB3"]
class F2_O7 loadStoreOperation;
F2_O8["O8 INT_EQUAL\nB3"]
F2_O9["O9 CBRANCH\nB3"]
F2_O10["O10 RETURN\nB4"]
F2_O11["O11 CALL\nB5"]
F2_O12["O12 RETURN\nB6"]
F2_V7 -->|input 0| F2_O1
F2_V8 -->|input 1| F2_O1
F2_V9 -->|input 0| F2_O2
F2_O1 -->|writes u_17010:8 / input 1| F2_O2
F2_O2 -->|writes u_17018:4 / input 0| F2_O3
F2_V10 -->|input 1| F2_O3
F2_V11 -->|input 0| F2_O4
F2_O3 -->|writes register:0x90:1 / input 1| F2_O4
F2_V12 -->|input 0| F2_O5
F2_V7 -->|input 0| F2_O6
F2_V13 -->|input 1| F2_O6
F2_V9 -->|input 0| F2_O7
F2_O6 -->|writes u_17020:8 / input 1| F2_O7
F2_O7 -->|writes u_17028:4 / input 0| F2_O8
F2_V14 -->|input 1| F2_O8
F2_V15 -->|input 0| F2_O9
F2_O8 -->|writes register:0x91:1 / input 1| F2_O9
F2_V12 -->|input 0| F2_O10
F2_V16 -->|input 0| F2_O11
F2_V12 -->|input 0| F2_O12
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x17000 + 0 | INT_ADD | V7, V8 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x17001 + 0 | LOAD | V9, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x17002 + 0 | INT_EQUAL | V2, V10 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x17003 + 0 | CBRANCH | V11, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x17004 + 0 | RETURN | V12 | — | (true && value:v2[u_17018:4] != 0x2:4) | exact under CFG |
| O6 | B3 | ram:0x17005 + 0 | INT_ADD | V7, V13 | V4 | (true && value:v2[u_17018:4] == 0x2:4) | exact under CFG |
| O7 | B3 | ram:0x17006 + 0 | LOAD | V9, V4 | V5 | (true && value:v2[u_17018:4] == 0x2:4) | exact under CFG |
| O8 | B3 | ram:0x17007 + 0 | INT_EQUAL | V5, V14 | V6 | (true && value:v2[u_17018:4] == 0x2:4) | exact under CFG |
| O9 | B3 | ram:0x17008 + 0 | CBRANCH | V15, V6 | — | (true && value:v2[u_17018:4] == 0x2:4) | exact under CFG |
| O10 | B4 | ram:0x17009 + 0 | RETURN | V12 | — | ((true && value:v2[u_17018:4] == 0x2:4) && value:v5[u_17028:4] != 0x4:4) | exact under CFG |
| O11 | B5 | ram:0x1700a + 0 | CALL | V16 | — | ((true && value:v2[u_17018:4] == 0x2:4) && value:v5[u_17028:4] == 0x4:4) | exact under CFG |
| O12 | B6 | ram:0x1700b + 0 | RETURN | V12 | — | ((true && value:v2[u_17018:4] == 0x2:4) && value:v5[u_17028:4] == 0x4:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_17010:8 | O1 | — |  | yes |
| V2 | SSA output | u_17018:4 | O2 | — |  | yes |
| V3 | SSA output | register:0x90:1 | O3 | — |  | yes |
| V4 | SSA output | u_17020:8 | O6 | — |  | yes |
| V5 | SSA output | u_17028:4 | O7 | — |  | yes |
| V6 | SSA output | register:0x91:1 | O8 | — |  | yes |
| V7 | local entry | entity | — | — |  | yes |
| V8 | constant | 0x4:8 | — | 0x4 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x2:4 | — | 0x2 |  | yes |
| V11 | constant | 0x17005:8 | — | 0x17005 |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
| V13 | constant | 0x8:8 | — | 0x8 |  | yes |
| V14 | constant | 0x4:4 | — | 0x4 |  | yes |
| V15 | constant | 0x1700a:8 | — | 0x1700a |  | yes |
| V16 | constant | 0x15000:8 | — | 0x15000 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| entity (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V7 | entity (register offset 0x8, 8 bytes) |
| entity (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_17010:8 |
| entity (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_17018:4 |
| entity (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | unnamed register slice (register offset 0x90, 1 byte) |
| entity (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V7 | entity (register offset 0x8, 8 bytes) |
| entity (register offset 0x8, 8 bytes) | O7 LOAD input[1] | V4 | u_17020:8 |
| entity (register offset 0x8, 8 bytes) | O8 INT_EQUAL input[0] | V5 | u_17028:4 |
| entity (register offset 0x8, 8 bytes) | O9 CBRANCH input[1] | V6 | unnamed register slice (register offset 0x91, 1 byte) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| entity (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| unnamed register slice (register offset 0x90, 2 bytes) | proven no | 2 adjacent byte-level facts |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| nested_ped_handler@ram:94208/g:3/call:94218:0 | 0 | O11 | V16 | 0x15000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O7 | LOAD | V4 | V5 | 4 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: nested_entity_access / V15 local entry / entity

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **4**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V15(("nested_entity_access / V15 local entry<br/>entity<br/>[TRAVERSAL ORIGIN]"))
class F0_V15 entryPointOrigin;
F2_V7(["nested_ped_handler / V7 local entry<br/>entity"])
class F2_V7 entryPoint;
F1_V7(["nested_vehicle_handler / V7 local entry<br/>entity"])
class F1_V7 entryPoint;
F0_V15 -.->|call input / may / &#40;value:v2&#91;u_17018:4&#93; == 0x2:4 &amp;&amp; value:v5&#91;u_17028:4&#93; == 0x4:4&#41;| F2_V7
F0_V15 -.->|call input / may / &#40;value:v2&#91;u_16018:4&#93; == 0x1:4 &amp;&amp; value:v5&#91;u_16028:4&#93; == 0x3:4&#41;| F1_V7
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V15_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: nested_vehicle_handler / V7 local entry<br/>entity<br/>guard: unknown<br/>certainty: unknown"}}
F1_V7 -.->|incomplete frontier| F0_V15_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V15_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **231**; nodes: **33**; edges: **32**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["nested_entity_access / V1 SSA output<br/>u_15010:8<br/>def O1"])
F0_V2(["nested_entity_access / V2 SSA output<br/>u_15018:4<br/>def O2"])
F0_V3(["nested_entity_access / V3 SSA output<br/>register:0x90:1<br/>def O3"])
F0_V4(["nested_entity_access / V4 SSA output<br/>register:0x90:1<br/>def O5"])
F0_V5(["nested_entity_access / V5 SSA output<br/>u_15020:8<br/>def O8"])
F0_V6(["nested_entity_access / V6 SSA output<br/>u_15028:4<br/>def O9"])
F0_V7(["nested_entity_access / V7 SSA output<br/>register:0x91:1<br/>def O10"])
F0_V8(["nested_entity_access / V8 SSA output<br/>u_15030:8<br/>def O13"])
F0_V9(["nested_entity_access / V9 SSA output<br/>u_15038:4<br/>def O14"])
F0_V10(["nested_entity_access / V10 SSA output<br/>u_15020:8<br/>def O16"])
F0_V11(["nested_entity_access / V11 SSA output<br/>u_15028:4<br/>def O17"])
F0_V12(["nested_entity_access / V12 SSA output<br/>register:0x91:1<br/>def O18"])
F0_V13(["nested_entity_access / V13 SSA output<br/>u_15040:8<br/>def O21"])
F0_V14(["nested_entity_access / V14 SSA output<br/>u_15048:4<br/>def O22"])
F0_V15(("nested_entity_access / V15 local entry<br/>entity<br/>[TRAVERSAL ORIGIN]"))
class F0_V15 entryPointOrigin;
F0_O1["nested_entity_access / O1 INT_ADD<br/>ram:0x15000<br/>writes u_15010:8<br/>inputs entity, 0x4:8"]
F0_O2["nested_entity_access / O2 LOAD<br/>ram:0x15001<br/>writes u_15018:4<br/>inputs 0x1:8, u_15010:8"]
class F0_O2 loadStoreOperation;
F0_O3["nested_entity_access / O3 INT_EQUAL<br/>ram:0x15002<br/>writes register:0x90:1<br/>inputs u_15018:4, 0x1:4"]
F0_O4["nested_entity_access / O4 CBRANCH<br/>ram:0x15003<br/>inputs 0x15007:8, register:0x90:1"]
F0_O5["nested_entity_access / O5 INT_EQUAL<br/>ram:0x15004<br/>writes register:0x90:1<br/>inputs u_15018:4, 0x2:4"]
F0_O6["nested_entity_access / O6 CBRANCH<br/>ram:0x15005<br/>inputs 0x1500f:8, register:0x90:1"]
F0_O8["nested_entity_access / O8 INT_ADD<br/>ram:0x15007<br/>writes u_15020:8<br/>inputs entity, 0x8:8"]
F0_O9["nested_entity_access / O9 LOAD<br/>ram:0x15008<br/>writes u_15028:4<br/>inputs 0x1:8, u_15020:8"]
class F0_O9 loadStoreOperation;
F0_O10["nested_entity_access / O10 INT_EQUAL<br/>ram:0x15009<br/>writes register:0x91:1<br/>inputs u_15028:4, 0x3:4"]
F0_O11["nested_entity_access / O11 CBRANCH<br/>ram:0x1500a<br/>inputs 0x1500c:8, register:0x91:1"]
F0_O13["nested_entity_access / O13 INT_ADD<br/>ram:0x1500c<br/>writes u_15030:8<br/>inputs entity, 0x50:8"]
F0_O14["nested_entity_access / O14 LOAD<br/>ram:0x1500d<br/>writes u_15038:4<br/>inputs 0x1:8, u_15030:8"]
class F0_O14 loadStoreOperation;
F0_O16["nested_entity_access / O16 INT_ADD<br/>ram:0x1500f<br/>writes u_15020:8<br/>inputs entity, 0x8:8"]
F0_O17["nested_entity_access / O17 LOAD<br/>ram:0x15010<br/>writes u_15028:4<br/>inputs 0x1:8, u_15020:8"]
class F0_O17 loadStoreOperation;
F0_O18["nested_entity_access / O18 INT_EQUAL<br/>ram:0x15011<br/>writes register:0x91:1<br/>inputs u_15028:4, 0x4:4"]
F0_O19["nested_entity_access / O19 CBRANCH<br/>ram:0x15012<br/>inputs 0x15014:8, register:0x91:1"]
F0_O21["nested_entity_access / O21 INT_ADD<br/>ram:0x15014<br/>writes u_15040:8<br/>inputs entity, 0x60:8"]
F0_O22["nested_entity_access / O22 LOAD<br/>ram:0x15015<br/>writes u_15048:4<br/>inputs 0x1:8, u_15040:8"]
class F0_O22 loadStoreOperation;
F0_V1 -->|address / must| F0_O2
F0_V2 -->|value / def-use / must| F0_O3
F0_V2 -->|value / def-use / must| F0_O5
F0_V3 -->|control / must| F0_O4
F0_V4 -->|control / must| F0_O6
F0_V5 -->|address / must| F0_O9
F0_V6 -->|value / def-use / must| F0_O10
F0_V7 -->|control / must| F0_O11
F0_V8 -->|address / must| F0_O14
F0_V10 -->|address / must| F0_O17
F0_V11 -->|value / def-use / must| F0_O18
F0_V12 -->|control / must| F0_O19
F0_V13 -->|address / must| F0_O22
F0_V15 -->|value / def-use / must| F0_O1
F0_V15 -->|value / def-use / must| F0_O8
F0_V15 -->|value / def-use / must| F0_O13
F0_V15 -->|value / def-use / must| F0_O16
F0_V15 -->|value / def-use / must| F0_O21
F0_O1 -->|value / def-use / must| F0_V1
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
F0_O5 -->|value / def-use / must| F0_V4
F0_O8 -->|value / def-use / must| F0_V5
F0_O9 -->|value / def-use / must| F0_V6
F0_O10 -->|value / def-use / must| F0_V7
F0_O13 -->|value / def-use / must| F0_V8
F0_O14 -->|value / def-use / must| F0_V9
F0_O16 -->|value / def-use / must| F0_V10
F0_O17 -->|value / def-use / must| F0_V11
F0_O18 -->|value / def-use / must| F0_V12
F0_O21 -->|value / def-use / must| F0_V13
F0_O22 -->|value / def-use / must| F0_V14
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

