# Global DFG Integration Report: DiscriminatorSelectsVehicleAndPedFields

One entity function reads common id/type fields, then follows separate vehicle and ped discriminator guards to subtype-only data.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["inspect_entity<br/>ram:0xf000"])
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
| inspect_entity | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| inspect_entity | ram:0xf000 | 5 | 23 | 31 | 0 | 6 | yes |

## Query observations

- The common prefix loads id at offset 0 and type at offset 4 before either subtype branch.
- Vehicle reads at offsets 8 and 12 occur only on the type == 1 control-flow arm.
- Ped reads at offsets 16 and 20 occur only on the type == 2 control-flow arm.

## Function inspect_entity

Entry: ram:0xf000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
typedef unsigned int uint32_t;

typedef struct Entity {
    uint32_t id;   // Shared identity field at byte offset 0.
    uint32_t type; // Shared discriminator at byte offset 4: 1 means vehicle, 2 means ped.
} Entity;

typedef struct Vehicle {
    Entity common;
    float speed; // Vehicle-only field at byte offset 8.
    float fuel;  // Vehicle-only field at byte offset 12.
} Vehicle;

typedef struct Ped {
    Entity common;
    uint32_t reserved[2]; // Explicit padding keeps the following fields at byte offsets 16 and 20.
    float health;  // Ped-only field at byte offset 16.
    float stamina; // Ped-only field at byte offset 20.
} Ped;

float inspect_entity(Entity *entity) {
    // Keep the shared identifier read visible alongside the discriminator load.
    volatile uint32_t observed_id = entity->id;
    uint32_t type = entity->type;
    (void)observed_id;

    if (type == 1U) {
        Vehicle *vehicle = (Vehicle *)entity;
        return vehicle->speed + vehicle->fuel;
    }
    if (type == 2U) {
        Ped *ped = (Ped *)entity;
        return ped->health + ped->stamina;
    }
    return 0.0f;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xf000 | 0 | INT_ADD | u_20:8 | entity, 0x0:8 |
| ram:0xf001 | 0 | LOAD | u_28:4 | 0x1:8, u_20:8 |
| ram:0xf002 | 0 | COPY | u_30:4 | u_28:4 |
| ram:0xf003 | 0 | INT_ADD | u_38:8 | entity, 0x4:8 |
| ram:0xf004 | 0 | LOAD | u_40:4 | 0x1:8, u_38:8 |
| ram:0xf005 | 0 | INT_EQUAL | is_vehicle | u_40:4, 0x1:4 |
| ram:0xf006 | 0 | CBRANCH | — | 0xf00b:8, is_vehicle |
| ram:0xf007 | 0 | INT_EQUAL | is_ped | u_40:4, 0x2:4 |
| ram:0xf008 | 0 | CBRANCH | — | 0xf011:8, is_ped |
| ram:0xf009 | 0 | COPY | return_value | 0x0:4 |
| ram:0xf00a | 0 | RETURN | — | 0x0:8 |
| ram:0xf00b | 0 | INT_ADD | u_48:8 | entity, 0x8:8 |
| ram:0xf00c | 0 | LOAD | u_50:4 | 0x1:8, u_48:8 |
| ram:0xf00d | 0 | INT_ADD | u_58:8 | entity, 0xc:8 |
| ram:0xf00e | 0 | LOAD | u_60:4 | 0x1:8, u_58:8 |
| ram:0xf00f | 0 | FLOAT_ADD | return_value | u_50:4, u_60:4 |
| ram:0xf010 | 0 | RETURN | — | 0x0:8 |
| ram:0xf011 | 0 | INT_ADD | u_68:8 | entity, 0x10:8 |
| ram:0xf012 | 0 | LOAD | u_70:4 | 0x1:8, u_68:8 |
| ram:0xf013 | 0 | INT_ADD | u_78:8 | entity, 0x14:8 |
| ram:0xf014 | 0 | LOAD | u_80:4 | 0x1:8, u_78:8 |
| ram:0xf015 | 0 | FLOAT_ADD | return_value | u_70:4, u_80:4 |
| ram:0xf016 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xf000 … ram:0xf006\nops=7"]
F0_B2["B2\nram:0xf007 … ram:0xf008\nops=2"]
F0_B3["B3\nram:0xf009 … ram:0xf00a\nops=2"]
F0_B4["B4\nram:0xf00b … ram:0xf010\nops=6"]
F0_B5["B5\nram:0xf011 … ram:0xf016\nops=6"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B4
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 taken / in-slot 0| F0_B5
F0_B2 -->|e5 fallthrough / in-slot 0| F0_B3
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | value:v5[u_40:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v5[u_40:4] != 0x1:4 | no |
| e4 | B2 | 0 | B5 | 0 | taken | value:v5[u_40:4] == 0x2:4 | no |
| e5 | B2 | 1 | B3 | 0 | fallthrough | value:v5[u_40:4] != 0x2:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V3["V3 SSA output\nu_30:4"]
F0_V8["V8 SSA output\nreturn_value"]
F0_V13["V13 SSA output\nreturn_value"]
F0_V18["V18 SSA output\nreturn_value"]
F0_V19["V19 local entry\nentity"]
class F0_V19 entryPoint;
F0_V20["V20 constant\n0x0:8\n0x0"]
class F0_V20 constantValue;
F0_V21["V21 constant\n0x1:8\n0x1"]
class F0_V21 constantValue;
F0_V22["V22 constant\n0x4:8\n0x4"]
class F0_V22 constantValue;
F0_V23["V23 constant\n0x1:4\n0x1"]
class F0_V23 constantValue;
F0_V24["V24 constant\n0xf00b:8\n0xf00b"]
class F0_V24 constantValue;
F0_V25["V25 constant\n0x2:4\n0x2"]
class F0_V25 constantValue;
F0_V26["V26 constant\n0xf011:8\n0xf011"]
class F0_V26 constantValue;
F0_V27["V27 constant\n0x0:4\n0x0"]
class F0_V27 constantValue;
F0_V28["V28 constant\n0x8:8\n0x8"]
class F0_V28 constantValue;
F0_V29["V29 constant\n0xc:8\n0xc"]
class F0_V29 constantValue;
F0_V30["V30 constant\n0x10:8\n0x10"]
class F0_V30 constantValue;
F0_V31["V31 constant\n0x14:8\n0x14"]
class F0_V31 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 COPY\nB1"]
F0_O4["O4 INT_ADD\nB1"]
F0_O5["O5 LOAD\nB1"]
class F0_O5 loadStoreOperation;
F0_O6["O6 INT_EQUAL\nB1"]
F0_O7["O7 CBRANCH\nB1"]
F0_O8["O8 INT_EQUAL\nB2"]
F0_O9["O9 CBRANCH\nB2"]
F0_O10["O10 COPY\nB3"]
F0_O11["O11 RETURN\nB3"]
F0_O12["O12 INT_ADD\nB4"]
F0_O13["O13 LOAD\nB4"]
class F0_O13 loadStoreOperation;
F0_O14["O14 INT_ADD\nB4"]
F0_O15["O15 LOAD\nB4"]
class F0_O15 loadStoreOperation;
F0_O16["O16 FLOAT_ADD\nB4"]
F0_O17["O17 RETURN\nB4"]
F0_O18["O18 INT_ADD\nB5"]
F0_O19["O19 LOAD\nB5"]
class F0_O19 loadStoreOperation;
F0_O20["O20 INT_ADD\nB5"]
F0_O21["O21 LOAD\nB5"]
class F0_O21 loadStoreOperation;
F0_O22["O22 FLOAT_ADD\nB5"]
F0_O23["O23 RETURN\nB5"]
F0_V19 -->|input 0| F0_O1
F0_V20 -->|input 1| F0_O1
F0_V21 -->|input 0| F0_O2
F0_O1 -->|writes u_20:8 / input 1| F0_O2
F0_O2 -->|writes u_28:4 / input 0| F0_O3
F0_O3 -->|writes u_30:4| F0_V3
F0_V19 -->|input 0| F0_O4
F0_V22 -->|input 1| F0_O4
F0_V21 -->|input 0| F0_O5
F0_O4 -->|writes u_38:8 / input 1| F0_O5
F0_O5 -->|writes u_40:4 / input 0| F0_O6
F0_V23 -->|input 1| F0_O6
F0_V24 -->|input 0| F0_O7
F0_O6 -->|writes is_vehicle / input 1| F0_O7
F0_O5 -->|writes u_40:4 / input 0| F0_O8
F0_V25 -->|input 1| F0_O8
F0_V26 -->|input 0| F0_O9
F0_O8 -->|writes is_ped / input 1| F0_O9
F0_V27 -->|input 0| F0_O10
F0_O10 -->|writes return_value| F0_V8
F0_V20 -->|input 0| F0_O11
F0_V19 -->|input 0| F0_O12
F0_V28 -->|input 1| F0_O12
F0_V21 -->|input 0| F0_O13
F0_O12 -->|writes u_48:8 / input 1| F0_O13
F0_V19 -->|input 0| F0_O14
F0_V29 -->|input 1| F0_O14
F0_V21 -->|input 0| F0_O15
F0_O14 -->|writes u_58:8 / input 1| F0_O15
F0_O13 -->|writes u_50:4 / input 0| F0_O16
F0_O15 -->|writes u_60:4 / input 1| F0_O16
F0_O16 -->|writes return_value| F0_V13
F0_V20 -->|input 0| F0_O17
F0_V19 -->|input 0| F0_O18
F0_V30 -->|input 1| F0_O18
F0_V21 -->|input 0| F0_O19
F0_O18 -->|writes u_68:8 / input 1| F0_O19
F0_V19 -->|input 0| F0_O20
F0_V31 -->|input 1| F0_O20
F0_V21 -->|input 0| F0_O21
F0_O20 -->|writes u_78:8 / input 1| F0_O21
F0_O19 -->|writes u_70:4 / input 0| F0_O22
F0_O21 -->|writes u_80:4 / input 1| F0_O22
F0_O22 -->|writes return_value| F0_V18
F0_V20 -->|input 0| F0_O23
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xf000 + 0 | INT_ADD | V19, V20 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xf001 + 0 | LOAD | V21, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xf002 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xf003 + 0 | INT_ADD | V19, V22 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xf004 + 0 | LOAD | V21, V4 | V5 | true | exact under CFG |
| O6 | B1 | ram:0xf005 + 0 | INT_EQUAL | V5, V23 | V6 | true | exact under CFG |
| O7 | B1 | ram:0xf006 + 0 | CBRANCH | V24, V6 | — | true | exact under CFG |
| O8 | B2 | ram:0xf007 + 0 | INT_EQUAL | V5, V25 | V7 | (true && value:v5[u_40:4] != 0x1:4) | exact under CFG |
| O9 | B2 | ram:0xf008 + 0 | CBRANCH | V26, V7 | — | (true && value:v5[u_40:4] != 0x1:4) | exact under CFG |
| O10 | B3 | ram:0xf009 + 0 | COPY | V27 | V8 | ((true && value:v5[u_40:4] != 0x1:4) && value:v5[u_40:4] != 0x2:4) | exact under CFG |
| O11 | B3 | ram:0xf00a + 0 | RETURN | V20 | — | ((true && value:v5[u_40:4] != 0x1:4) && value:v5[u_40:4] != 0x2:4) | exact under CFG |
| O12 | B4 | ram:0xf00b + 0 | INT_ADD | V19, V28 | V9 | (true && value:v5[u_40:4] == 0x1:4) | exact under CFG |
| O13 | B4 | ram:0xf00c + 0 | LOAD | V21, V9 | V10 | (true && value:v5[u_40:4] == 0x1:4) | exact under CFG |
| O14 | B4 | ram:0xf00d + 0 | INT_ADD | V19, V29 | V11 | (true && value:v5[u_40:4] == 0x1:4) | exact under CFG |
| O15 | B4 | ram:0xf00e + 0 | LOAD | V21, V11 | V12 | (true && value:v5[u_40:4] == 0x1:4) | exact under CFG |
| O16 | B4 | ram:0xf00f + 0 | FLOAT_ADD | V10, V12 | V13 | (true && value:v5[u_40:4] == 0x1:4) | exact under CFG |
| O17 | B4 | ram:0xf010 + 0 | RETURN | V20 | — | (true && value:v5[u_40:4] == 0x1:4) | exact under CFG |
| O18 | B5 | ram:0xf011 + 0 | INT_ADD | V19, V30 | V14 | ((true && value:v5[u_40:4] != 0x1:4) && value:v5[u_40:4] == 0x2:4) | exact under CFG |
| O19 | B5 | ram:0xf012 + 0 | LOAD | V21, V14 | V15 | ((true && value:v5[u_40:4] != 0x1:4) && value:v5[u_40:4] == 0x2:4) | exact under CFG |
| O20 | B5 | ram:0xf013 + 0 | INT_ADD | V19, V31 | V16 | ((true && value:v5[u_40:4] != 0x1:4) && value:v5[u_40:4] == 0x2:4) | exact under CFG |
| O21 | B5 | ram:0xf014 + 0 | LOAD | V21, V16 | V17 | ((true && value:v5[u_40:4] != 0x1:4) && value:v5[u_40:4] == 0x2:4) | exact under CFG |
| O22 | B5 | ram:0xf015 + 0 | FLOAT_ADD | V15, V17 | V18 | ((true && value:v5[u_40:4] != 0x1:4) && value:v5[u_40:4] == 0x2:4) | exact under CFG |
| O23 | B5 | ram:0xf016 + 0 | RETURN | V20 | — | ((true && value:v5[u_40:4] != 0x1:4) && value:v5[u_40:4] == 0x2:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_20:8 | O1 | — |  | yes |
| V2 | SSA output | u_28:4 | O2 | — |  | yes |
| V3 | SSA output | u_30:4 | O3 | — |  | yes |
| V4 | SSA output | u_38:8 | O4 | — |  | yes |
| V5 | SSA output | u_40:4 | O5 | — |  | yes |
| V6 | SSA output | is_vehicle | O6 | — |  | yes |
| V7 | SSA output | is_ped | O8 | — |  | yes |
| V8 | SSA output | return_value | O10 | — |  | yes |
| V9 | SSA output | u_48:8 | O12 | — |  | yes |
| V10 | SSA output | u_50:4 | O13 | — |  | yes |
| V11 | SSA output | u_58:8 | O14 | — |  | yes |
| V12 | SSA output | u_60:4 | O15 | — |  | yes |
| V13 | SSA output | return_value | O16 | — |  | yes |
| V14 | SSA output | u_68:8 | O18 | — |  | yes |
| V15 | SSA output | u_70:4 | O19 | — |  | yes |
| V16 | SSA output | u_78:8 | O20 | — |  | yes |
| V17 | SSA output | u_80:4 | O21 | — |  | yes |
| V18 | SSA output | return_value | O22 | — |  | yes |
| V19 | local entry | entity | — | — |  | yes |
| V20 | constant | 0x0:8 | — | 0x0 |  | yes |
| V21 | constant | 0x1:8 | — | 0x1 |  | yes |
| V22 | constant | 0x4:8 | — | 0x4 |  | yes |
| V23 | constant | 0x1:4 | — | 0x1 |  | yes |
| V24 | constant | 0xf00b:8 | — | 0xf00b |  | yes |
| V25 | constant | 0x2:4 | — | 0x2 |  | yes |
| V26 | constant | 0xf011:8 | — | 0xf011 |  | yes |
| V27 | constant | 0x0:4 | — | 0x0 |  | yes |
| V28 | constant | 0x8:8 | — | 0x8 |  | yes |
| V29 | constant | 0xc:8 | — | 0xc |  | yes |
| V30 | constant | 0x10:8 | — | 0x10 |  | yes |
| V31 | constant | 0x14:8 | — | 0x14 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| entity (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V19 | entity (register offset 0x8, 8 bytes) |
| entity (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_20:8 |
| entity (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_28:4 |
| entity (register offset 0x8, 8 bytes) | O4 INT_ADD input[0] | V19 | entity (register offset 0x8, 8 bytes) |
| entity (register offset 0x8, 8 bytes) | O5 LOAD input[1] | V4 | u_38:8 |
| entity (register offset 0x8, 8 bytes) | O6 INT_EQUAL input[0] | V5 | u_40:4 |
| entity (register offset 0x8, 8 bytes) | O7 CBRANCH input[1] | V6 | is_vehicle (register offset 0x90, 1 byte) |
| entity (register offset 0x8, 8 bytes) | O8 INT_EQUAL input[0] | V5 | u_40:4 |
| entity (register offset 0x8, 8 bytes) | O9 CBRANCH input[1] | V7 | is_ped (register offset 0x91, 1 byte) |
| entity (register offset 0x8, 8 bytes) | O12 INT_ADD input[0] | V19 | entity (register offset 0x8, 8 bytes) |
| entity (register offset 0x8, 8 bytes) | O13 LOAD input[1] | V9 | u_48:8 |
| entity (register offset 0x8, 8 bytes) | O14 INT_ADD input[0] | V19 | entity (register offset 0x8, 8 bytes) |
| entity (register offset 0x8, 8 bytes) | O15 LOAD input[1] | V11 | u_58:8 |
| entity (register offset 0x8, 8 bytes) | O16 FLOAT_ADD input[0] | V10 | u_50:4 |
| entity (register offset 0x8, 8 bytes) | O16 FLOAT_ADD input[1] | V12 | u_60:4 |
| entity (register offset 0x8, 8 bytes) | O18 INT_ADD input[0] | V19 | entity (register offset 0x8, 8 bytes) |
| entity (register offset 0x8, 8 bytes) | O19 LOAD input[1] | V14 | u_68:8 |
| entity (register offset 0x8, 8 bytes) | O20 INT_ADD input[0] | V19 | entity (register offset 0x8, 8 bytes) |
| entity (register offset 0x8, 8 bytes) | O21 LOAD input[1] | V16 | u_78:8 |
| entity (register offset 0x8, 8 bytes) | O22 FLOAT_ADD input[0] | V15 | u_70:4 |
| entity (register offset 0x8, 8 bytes) | O22 FLOAT_ADD input[1] | V17 | u_80:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| entity (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| is_vehicle (register offset 0x90, 1 byte) | proven no | Single byte-level fact |
| is_ped (register offset 0x91, 1 byte) | proven no | Single byte-level fact |
| return_value (register offset 0x100, 4 bytes) | proven no | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O5 | LOAD | V4 | V5 | 4 | M1 | no |
| M3 | O13 | LOAD | V9 | V10 | 4 | M2 | no |
| M4 | O15 | LOAD | V11 | V12 | 4 | M3 | no |
| M5 | O19 | LOAD | V14 | V15 | 4 | M4 | no |
| M6 | O21 | LOAD | V16 | V17 | 4 | M5 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: inspect_entity / V6 SSA output / is_vehicle

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **11**; nodes: **10**; edges: **9**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(["inspect_entity / V4 SSA output<br/>u_38:8<br/>def O4"])
F0_V5(["inspect_entity / V5 SSA output<br/>u_40:4<br/>def O5"])
F0_V6(("inspect_entity / V6 SSA output<br/>is_vehicle<br/>def O6<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
F0_V19(["inspect_entity / V19 local entry<br/>entity"])
class F0_V19 entryPoint;
F0_V21(["inspect_entity / V21 constant<br/>0x1:8<br/>0x1"])
class F0_V21 constantValue;
F0_V22(["inspect_entity / V22 constant<br/>0x4:8<br/>0x4"])
class F0_V22 constantValue;
F0_V23(["inspect_entity / V23 constant<br/>0x1:4<br/>0x1"])
class F0_V23 constantValue;
F0_O4["inspect_entity / O4 INT_ADD<br/>ram:0xf003<br/>writes u_38:8<br/>inputs entity, 0x4:8"]
F0_O5["inspect_entity / O5 LOAD<br/>ram:0xf004<br/>writes u_40:4<br/>inputs 0x1:8, u_38:8"]
class F0_O5 loadStoreOperation;
F0_O6["inspect_entity / O6 INT_EQUAL<br/>ram:0xf005<br/>writes is_vehicle<br/>inputs u_40:4, 0x1:4"]
F0_O5 -->|address / must| F0_V4
F0_O6 -->|value / def-use / must| F0_V5
F0_O4 -->|value / def-use / must| F0_V19
F0_O5 -->|value / def-use / must| F0_V21
F0_O4 -->|value / def-use / must| F0_V22
F0_O6 -->|value / def-use / must| F0_V23
F0_V4 -->|value / def-use / must| F0_O4
F0_V5 -->|value / def-use / must| F0_O5
F0_V6 -->|value / def-use / must| F0_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V6_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: inspect_entity / V21 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F0_V21 -.->|incomplete frontier| F0_V6_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V6_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **2**; nodes: **2**; edges: **1**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V6(("inspect_entity / V6 SSA output<br/>is_vehicle<br/>def O6<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
F0_O7["inspect_entity / O7 CBRANCH<br/>ram:0xf006<br/>inputs 0xf00b:8, is_vehicle"]
F0_V6 -->|control / must| F0_O7
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

