# Interprocedural Class-Recovery Report

The analyzer sees only Low P-code and Global DFG records. Generic recovered identities are generated from machine evidence; discriminator variants do not by themselves prove source-language inheritance.

## Analysis summary

| Measure | Result |
|---|---:|
| Recovered type-like layouts | 11 |
| Retained memory-access evidence | 47 |
| Recovered logical bit fields | 0 |
| Transparent value-flow queries | 26 |
| Value-flow transitions examined | 26 |
| Visited graph/query states | 134 |
| Coherent target snapshot | 28 |
| Completeness | complete |
| Oracle fields matched | 20 / 20 |
| Extra recovered ranges | 0 |

No recovery budget or modeling limit was reported.

Packed-field value-flow analysis: partial. Reasons: `packed_value_flow:unmodeled_dependency_relation`, `packed_value_flow:unsupported_value_transfer`, `packed_value_flow_incomplete`

## Independent source-model oracle

The declarations below explain the fixture only; they are never parsed by the analyzer.

The XXX constructor returns its incoming instance address and performs no field writes. Entity and Actor field uses therefore supply separate XXX field evidence; their pointer slots resolve to one nested target because both store the return of the same direct constructor call. Vehicle's self-reference is linked back to its discriminator variant because the constructor stores the known tag before the self-pointer field.

```cpp
struct XXX {
    unsigned char reserved[0x20];
    unsigned int field_0x20;
    unsigned int field_0x24;
};
// Returns self unchanged; the XXX constructor deliberately writes no field defaults.
XXX *xxx_constructor(XXX *self);

struct Entity {
    unsigned long long id;
    unsigned int type;
    unsigned int reserved_0c;
    XXX *field_0x10;
};
Entity *entity_constructor(Entity *self, XXX *nested);
void entity_access_X(Entity *self);
void entity_nested_writer(Entity *self);
void entity_parameter_B(Entity *self);
void entity_parameter_A(Entity *self);
unsigned long long entity_return_C(Entity *self);
unsigned long long entity_return_B(Entity *self);
unsigned long long entity_return_A(Entity *self);

struct Vehicle : Entity {
    // Explicit fixture padding keeps this member at the Low P-code displacement 0x20.
    unsigned char reserved_18[8];
    unsigned long long vehicle_value;
    Vehicle *self_reference;
};
Vehicle *vehicle_constructor(Vehicle *self, XXX *nested);
void handle_vehicle(Vehicle *self, XXX *nested);
void construct_vehicle_guarded(Vehicle *self, XXX *nested);

struct Ped : Entity {
    // Explicit fixture padding keeps this member at the Low P-code displacement 0x24.
    unsigned char reserved_18[12];
    unsigned int ped_value;
};
void handle_ped(Ped *self);

struct Actor {
    unsigned long long id;
    unsigned int type;
    unsigned int reserved_0c;
    XXX *field_0x10;
};
Actor *actor_constructor(Actor *self, XXX *nested);
void actor_access_X(Actor *self);
void actor_nested_writer(Actor *self);

struct Player : Actor {
    // Explicit fixture padding keeps this member at the Low P-code displacement 0x30.
    unsigned char reserved_18[24];
    unsigned long long player_value;
};
Player *player_constructor(Player *self, XXX *nested);
void actor_player_guard(Player *self, XXX *nested);
void construct_player_guarded(Player *self, XXX *nested);

struct NPC : Actor {
    // Explicit fixture padding keeps this member at the Low P-code displacement 0x34.
    unsigned char reserved_18[28];
    unsigned int npc_value;
};
void actor_npc_guard(NPC *self);

struct Camera {
    unsigned int zoom;
    unsigned int reserved_04;
    unsigned int mode;
    unsigned char reserved_0c[0x34];
    unsigned int samples[8];
};
void camera_sample(Camera *self, unsigned int index);

struct Configuration {
    unsigned int enabled;
    unsigned char reserved_04[4];
    unsigned long long mask;
};
void configuration_read_write(Configuration *self);

struct Payload {
    unsigned char reserved[0x40];
    unsigned long long field_0x40;
};
unsigned long long fifth_argument_method(
    unsigned long long arg0,
    unsigned long long arg1,
    unsigned long long arg2,
    unsigned long long arg3,
    Payload *self);

struct Node {
    unsigned char reserved[8];
    unsigned int remaining;
};
unsigned long long recursive_A(Node *self);
unsigned long long recursive_B(Node *self);
unsigned long long recursive_C(Node *self);

```

## Recovered layout relationships

```mermaid
flowchart LR
T0["recovered:family-actor"]
T1["recovered:family-actor:variant:10 | tag == 10"]
T2["recovered:family-actor:variant:11 | tag == 11"]
T3["recovered:family-camera"]
T4["recovered:family-configuration"]
T5["recovered:family-entity"]
T6["recovered:family-entity:variant:1 | tag == 1"]
T7["recovered:family-entity:variant:2 | tag == 2"]
T8["recovered:family-recursive-node"]
T9["recovered:family-stack-argument"]
T10["recovered:shared-pointer-target:1 | nested target"]
T0 -->|field 0x10| T10
T0 -->|tag variant| T1
T0 -->|tag variant| T2
T5 -->|field 0x10| T10
T5 -->|tag variant| T6
T6 -->|field 0x28| T6
T5 -->|tag variant| T7
```

## Recovered field layouts

### recovered:family-actor

- Parent layout: none
- Discriminator offset: 0x8
- Discriminator value: none
- Candidate families: family-actor

| Offset | Width | Reads | Writes | Role | Array stride | Tags |
|---:|---:|---:|---:|---|---:|---|
| 0x0 | 8 | 1 | 1 | field; shared across observed tags | — | 10, 11 |
| 0x8 | 4 | 1 | 2 | discriminator; shared across observed tags | — | 10, 11 |
| 0x10 | 8 | 3 | 1 | field; pointer; shared across observed tags | — | 10, 11 |

Pointer target for 0x10: recovered:shared-pointer-target:1.

### recovered:family-actor:variant:10

- Parent layout: recovered:family-actor
- Discriminator offset: 0x8
- Discriminator value: 10
- Candidate families: family-actor

| Offset | Width | Reads | Writes | Role | Array stride | Tags |
|---:|---:|---:|---:|---|---:|---|
| 0x30 | 8 | 1 | 2 | field | — | 10 |

### recovered:family-actor:variant:11

- Parent layout: recovered:family-actor
- Discriminator offset: 0x8
- Discriminator value: 11
- Candidate families: family-actor

| Offset | Width | Reads | Writes | Role | Array stride | Tags |
|---:|---:|---:|---:|---|---:|---|
| 0x34 | 4 | 1 | 1 | field | — | 11 |

### recovered:family-camera

- Parent layout: none
- Discriminator offset: none
- Discriminator value: none
- Candidate families: family-camera

| Offset | Width | Reads | Writes | Role | Array stride | Tags |
|---:|---:|---:|---:|---|---:|---|
| 0x0 | 4 | 1 | 0 | field | — | none |
| 0x8 | 4 | 0 | 1 | field | — | none |
| 0x40 | 4 | 1 | 1 | field; indexed element | 4 | none |

### recovered:family-configuration

- Parent layout: none
- Discriminator offset: none
- Discriminator value: none
- Candidate families: family-configuration

| Offset | Width | Reads | Writes | Role | Array stride | Tags |
|---:|---:|---:|---:|---|---:|---|
| 0x0 | 4 | 1 | 1 | field | — | none |
| 0x8 | 8 | 1 | 1 | field | — | none |

### recovered:family-entity

- Parent layout: none
- Discriminator offset: 0x8
- Discriminator value: none
- Candidate families: family-entity

| Offset | Width | Reads | Writes | Role | Array stride | Tags |
|---:|---:|---:|---:|---|---:|---|
| 0x0 | 8 | 1 | 1 | field; shared across observed tags | — | 1, 2 |
| 0x8 | 4 | 1 | 2 | discriminator; shared across observed tags | — | 1, 2 |
| 0x10 | 8 | 3 | 1 | field; pointer; shared across observed tags | — | 1, 2 |

Pointer target for 0x10: recovered:shared-pointer-target:1.

### recovered:family-entity:variant:1

- Parent layout: recovered:family-entity
- Discriminator offset: 0x8
- Discriminator value: 1
- Candidate families: family-entity

| Offset | Width | Reads | Writes | Role | Array stride | Tags |
|---:|---:|---:|---:|---|---:|---|
| 0x20 | 8 | 2 | 2 | field | — | 1 |
| 0x28 | 8 | 1 | 1 | field; pointer | — | 1 |

Pointer target for 0x28: recovered:family-entity:variant:1.

### recovered:family-entity:variant:2

- Parent layout: recovered:family-entity
- Discriminator offset: 0x8
- Discriminator value: 2
- Candidate families: family-entity

| Offset | Width | Reads | Writes | Role | Array stride | Tags |
|---:|---:|---:|---:|---|---:|---|
| 0x24 | 4 | 1 | 1 | field | — | 2 |

### recovered:family-recursive-node

- Parent layout: none
- Discriminator offset: none
- Discriminator value: none
- Candidate families: family-recursive-node

| Offset | Width | Reads | Writes | Role | Array stride | Tags |
|---:|---:|---:|---:|---|---:|---|
| 0x8 | 4 | 1 | 0 | field | — | none |

### recovered:family-stack-argument

- Parent layout: none
- Discriminator offset: none
- Discriminator value: none
- Candidate families: family-stack-argument

| Offset | Width | Reads | Writes | Role | Array stride | Tags |
|---:|---:|---:|---:|---|---:|---|
| 0x40 | 8 | 1 | 0 | field | — | none |

### recovered:shared-pointer-target:1

- Parent layout: none
- Discriminator offset: none
- Discriminator value: none
- Candidate families: family-actor, family-entity

| Offset | Width | Reads | Writes | Role | Array stride | Tags |
|---:|---:|---:|---:|---|---:|---|
| 0x20 | 4 | 2 | 1 | field | — | none |
| 0x24 | 4 | 2 | 1 | field | — | none |

## Memory-access evidence

Each row is one machine LOAD or STORE. Pointer-chain offsets show the nested dereferences from a candidate root; caller and local guards remain explicit machine evidence. A prior exact STORE of a family-known discriminator can tag later accesses in the same basic block; a call or block transition clears that local constructor fact. The tag source operation is retained in evidence provenance.

| Family | Function / operation | Graph revision | Access | Object path | Offset | Width | Local guard | Tags | Index × stride | Context |
|---|---|---:|---|---|---:|---:|---|---|---|---|
| family-actor | actor_access_X / O2 | 8 | LOAD | root | 0x0 | 8 | true | 10, 11 | — | complete |
| family-actor | actor_constructor / O5 | 4 | STORE | root | 0x0 | 8 | true | none | — | complete |
| family-actor | actor_access_X / O5 | 8 | LOAD | root | 0x8 | 4 | true | 10, 11 | — | complete |
| family-actor | actor_constructor / O7 | 4 | STORE | root | 0x8 | 4 | true | none | — | complete |
| family-actor | player_constructor / O7 | 5 | STORE | root | 0x8 | 4 | true | none | — | complete |
| family-actor | actor_access_X / O15 | 8 | LOAD | root | 0x10 | 8 | (true && value:v5[unique:131368:4] == const:10:4) | 10 | — | complete |
| family-actor | actor_access_X / O26 | 8 | LOAD | root | 0x10 | 8 | ((true && value:v5[unique:131368:4] != const:10:4) && value:v5[unique:131368:4] == const:11:4) | 11 | — | complete |
| family-actor | actor_constructor / O9 | 4 | STORE | root | 0x10 | 8 | true | none | — | complete |
| family-actor | actor_nested_writer / O2 | 9 | LOAD | root | 0x10 | 8 | true | none | — | complete |
| family-actor | actor_access_X / O12 | 8 | LOAD | root | 0x30 | 8 | (true && value:v5[unique:131368:4] == const:10:4) | 10 | — | complete |
| family-actor | actor_access_X / O20 | 8 | STORE | root | 0x30 | 8 | (true && value:v5[unique:131368:4] == const:10:4) | 10 | — | complete |
| family-actor | player_constructor / O9 | 5 | STORE | root | 0x30 | 8 | true | 10 | — | complete |
| family-actor | actor_access_X / O23 | 8 | LOAD | root | 0x34 | 4 | ((true && value:v5[unique:131368:4] != const:10:4) && value:v5[unique:131368:4] == const:11:4) | 11 | — | complete |
| family-actor | actor_access_X / O30 | 8 | STORE | root | 0x34 | 4 | ((true && value:v5[unique:131368:4] != const:10:4) && value:v5[unique:131368:4] == const:11:4) | 11 | — | complete |
| family-actor | actor_access_X / O17 | 8 | LOAD | root → 0x10 | 0x24 | 4 | (true && value:v5[unique:131368:4] == const:10:4) | none | — | complete |
| family-actor | actor_access_X / O28 | 8 | LOAD | root → 0x10 | 0x24 | 4 | ((true && value:v5[unique:131368:4] != const:10:4) && value:v5[unique:131368:4] == const:11:4) | none | — | complete |
| family-actor | actor_nested_writer / O4 | 9 | STORE | root → 0x10 | 0x24 | 4 | true | none | — | complete |
| family-camera | camera_sample / O2 | 11 | LOAD | root | 0x0 | 4 | true | none | — | complete |
| family-camera | camera_sample / O5 | 11 | STORE | root | 0x8 | 4 | true | none | — | complete |
| family-camera | camera_sample / O9 | 11 | LOAD | root | 0x40 | 4 | true | none | RDX_index (register:0x10:4) × 4 | complete |
| family-camera | camera_sample / O11 | 11 | STORE | root | 0x40 | 4 | true | none | RDX_index (register:0x10:4) × 4 | complete |
| family-configuration | configuration_read_write / O2 | 12 | LOAD | root | 0x0 | 4 | true | none | — | complete |
| family-configuration | configuration_read_write / O5 | 12 | STORE | root | 0x0 | 4 | true | none | — | complete |
| family-configuration | configuration_read_write / O7 | 12 | LOAD | root | 0x8 | 8 | true | none | — | complete |
| family-configuration | configuration_read_write / O10 | 12 | STORE | root | 0x8 | 8 | true | none | — | complete |
| family-entity | entity_access_X / O2 | 6 | LOAD | root | 0x0 | 8 | true | 1, 2 | — | complete |
| family-entity | entity_constructor / O5 | 2 | STORE | root | 0x0 | 8 | true | none | — | complete |
| family-entity | entity_access_X / O5 | 6 | LOAD | root | 0x8 | 4 | true | 1, 2 | — | complete |
| family-entity | entity_constructor / O7 | 2 | STORE | root | 0x8 | 4 | true | none | — | complete |
| family-entity | vehicle_constructor / O7 | 3 | STORE | root | 0x8 | 4 | true | none | — | complete |
| family-entity | entity_access_X / O15 | 6 | LOAD | root | 0x10 | 8 | (true && value:v5[unique:65832:4] == const:1:4) | 1 | — | complete |
| family-entity | entity_access_X / O30 | 6 | LOAD | root | 0x10 | 8 | ((true && value:v5[unique:65832:4] != const:1:4) && value:v5[unique:65832:4] == const:2:4) | 2 | — | complete |
| family-entity | entity_constructor / O9 | 2 | STORE | root | 0x10 | 8 | true | none | — | complete |
| family-entity | entity_nested_writer / O2 | 7 | LOAD | root | 0x10 | 8 | true | none | — | complete |
| family-entity | entity_access_X / O12 | 6 | LOAD | root | 0x20 | 8 | (true && value:v5[unique:65832:4] == const:1:4) | 1 | — | complete |
| family-entity | entity_access_X / O24 | 6 | STORE | root | 0x20 | 8 | (true && value:v5[unique:65832:4] == const:1:4) | 1 | — | complete |
| family-entity | vehicle_constructor / O9 | 3 | STORE | root | 0x20 | 8 | true | 1 | — | complete |
| family-entity | entity_access_X / O27 | 6 | LOAD | root | 0x24 | 4 | ((true && value:v5[unique:65832:4] != const:1:4) && value:v5[unique:65832:4] == const:2:4) | 2 | — | complete |
| family-entity | entity_access_X / O34 | 6 | STORE | root | 0x24 | 4 | ((true && value:v5[unique:65832:4] != const:1:4) && value:v5[unique:65832:4] == const:2:4) | 2 | — | complete |
| family-entity | entity_access_X / O20 | 6 | LOAD | root | 0x28 | 8 | (true && value:v5[unique:65832:4] == const:1:4) | 1 | — | complete |
| family-entity | vehicle_constructor / O11 | 3 | STORE | root | 0x28 | 8 | true | 1 | — | complete |
| family-entity | entity_access_X / O17 | 6 | LOAD | root → 0x10 | 0x20 | 4 | (true && value:v5[unique:65832:4] == const:1:4) | none | — | complete |
| family-entity | entity_access_X / O32 | 6 | LOAD | root → 0x10 | 0x20 | 4 | ((true && value:v5[unique:65832:4] != const:1:4) && value:v5[unique:65832:4] == const:2:4) | none | — | complete |
| family-entity | entity_nested_writer / O4 | 7 | STORE | root → 0x10 | 0x20 | 4 | true | none | — | complete |
| family-entity | entity_access_X / O22 | 6 | LOAD | root → 0x28 | 0x20 | 8 | (true && value:v5[unique:65832:4] == const:1:4) | none | — | complete |
| family-recursive-node | recursive_A / O2 | 14 | LOAD | root | 0x8 | 4 | true | none | — | complete |
| family-stack-argument | fifth_argument_method / O4 | 13 | LOAD | root | 0x40 | 8 | true | none | — | complete |

## Indexed field-address equations

The base displacement and scaled runtime index are kept as separate machine facts and rendered as an explicit address equation.

| Family | Function | Access | Element width | Address equation |
|---|---|---|---:|---|
| family-camera | camera_sample | LOAD | 4 | `0x40 + RDX_index (register:0x10:4) * 4` |
| family-camera | camera_sample | STORE | 4 | `0x40 + RDX_index (register:0x10:4) * 4` |

## Oracle comparison

Rows compare generic layout ID, offset, access width, array stride, and field role. Semantic labels are introduced only after the machine analysis.

| Oracle field | Recovered layout | Offset | Width | Expected role | Result |
|---|---|---:|---:|---|---|
| Entity.id | recovered:family-entity | 0x0 | 8 | field; shared | MATCH |
| Entity.type | recovered:family-entity | 0x8 | 4 | discriminator; shared | MATCH |
| Entity.field_0x10 | recovered:family-entity | 0x10 | 8 | field; pointer; shared | MATCH |
| Vehicle.vehicle_value | recovered:family-entity:variant:1 | 0x20 | 8 | field | MATCH |
| Vehicle.self_reference | recovered:family-entity:variant:1 | 0x28 | 8 | field; pointer | MATCH |
| Ped.ped_value | recovered:family-entity:variant:2 | 0x24 | 4 | field | MATCH |
| Actor.id | recovered:family-actor | 0x0 | 8 | field; shared | MATCH |
| Actor.type | recovered:family-actor | 0x8 | 4 | discriminator; shared | MATCH |
| Actor.field_0x10 | recovered:family-actor | 0x10 | 8 | field; pointer; shared | MATCH |
| Player.player_value | recovered:family-actor:variant:10 | 0x30 | 8 | field | MATCH |
| NPC.npc_value | recovered:family-actor:variant:11 | 0x34 | 4 | field | MATCH |
| XXX.field_0x20 | recovered:shared-pointer-target:1 | 0x20 | 4 | field | MATCH |
| XXX.field_0x24 | recovered:shared-pointer-target:1 | 0x24 | 4 | field | MATCH |
| Camera.zoom | recovered:family-camera | 0x0 | 4 | field | MATCH |
| Camera.mode | recovered:family-camera | 0x8 | 4 | field | MATCH |
| Camera.samples[i] | recovered:family-camera | 0x40 | 4 | field; array stride 4 | MATCH |
| Configuration.enabled | recovered:family-configuration | 0x0 | 4 | field | MATCH |
| Configuration.mask | recovered:family-configuration | 0x8 | 8 | field | MATCH |
| Payload.field_0x40 | recovered:family-stack-argument | 0x40 | 8 | field | MATCH |
| Node.remaining | recovered:family-recursive-node | 0x8 | 4 | field | MATCH |

Extra recovered ranges outside the oracle: **0**.

## Interprocedural discriminator contexts

Caller guards remain separate from each callee-local field guard. The rows below are returned context records; a shared base layout is concluded only after the final aggregation step.

| Query | Call-site chain | Caller guard | Callee-local guard | Compatibility | Object binding | Context |
|---|---|---|---|---|---|---|
| Entity vehicle_value contexts | entity_parameter_B@ram:77824/g:24/call:77824:0 | true | (true && value:v5[unique:65832:4] == const:1:4) (complete) | unknown | unproven | resolved context |
| Entity vehicle_value contexts | handle_vehicle@ram:69632/g:18/call:69637:0 | (true && value:v2[unique:69896:4] == const:1:4) | (true && value:v5[unique:65832:4] == const:1:4) (complete) | compatible | proven | resolved context |
| Entity vehicle_value contexts | entity_parameter_B@ram:77824/g:24/call:77824:0<br/>entity_parameter_A@ram:78080/g:25/call:78080:0 | true | (true && value:v5[unique:65832:4] == const:1:4) (complete) | unknown | unproven | resolved context |
| Entity ped_value contexts | entity_parameter_B@ram:77824/g:24/call:77824:0 | true | ((true && value:v5[unique:65832:4] != const:1:4) && value:v5[unique:65832:4] == const:2:4) (complete) | unknown | unproven | resolved context |
| Entity ped_value contexts | handle_ped@ram:73728/g:19/call:73733:0 | (true && value:v2[unique:73992:4] == const:2:4) | ((true && value:v5[unique:65832:4] != const:1:4) && value:v5[unique:65832:4] == const:2:4) (complete) | compatible | proven | resolved context |
| Entity ped_value contexts | entity_parameter_B@ram:77824/g:24/call:77824:0<br/>entity_parameter_A@ram:78080/g:25/call:78080:0 | true | ((true && value:v5[unique:65832:4] != const:1:4) && value:v5[unique:65832:4] == const:2:4) (complete) | unknown | unproven | resolved context |
| Actor player_value contexts | actor_player_guard@ram:135168/g:20/call:135173:0 | (true && value:v2[unique:135432:4] == const:10:4) | (true && value:v5[unique:131368:4] == const:10:4) (complete) | compatible | proven | resolved context |
| Actor npc_value contexts | actor_npc_guard@ram:139264/g:21/call:139269:0 | (true && value:v2[unique:139528:4] == const:11:4) | ((true && value:v5[unique:131368:4] != const:10:4) && value:v5[unique:131368:4] == const:11:4) (complete) | compatible | proven | resolved context |

## Caller-provided stack inputs

Demanded callee-entry slots are resolved at each caller's pre-call state. Provenance names the actual graph operations retained by the query, including the stack STORE when one supplies the argument.

| Call site | Callee | Entry slot | Callee LOAD | Resolved source and guard | Source provenance | Result |
|---|---|---|---|---|---|---|
| fifth_argument_caller@ram:262400/g:28/call:262403:0 | fifth_argument_method | `stack:0x28:8` | fifth_argument_method O2 | fifth_argument_caller V1 | fifth_argument_caller/O3<br/>fifth_argument_caller/O4 | complete |

## Verified interprocedural traversal paths

Each route below is asserted against bounded Global DFG query results. The companion report shows the complete returned edge graph, guards, and any unresolved frontier for each selected traversal.

### Transitive parameter: entity_parameter_A → entity_parameter_B → entity_access_X

Query status: **Backward slice partial: no_caller_for_implicit_entry; states 12; edges 10**.

```mermaid
flowchart LR
N0["entity_parameter_A / O1"]
N1["entity_parameter_B / O1"]
N2["entity_access_X / V29"]
N0 -->|argument binding| N1
N1 -->|argument binding| N2

```

### Transitive RAX return: entity_return_C → entity_return_B → entity_return_A

Query status: **Forward slice complete; states 9; edges 5; backward slice partial: no_caller_for_implicit_entry; states 13; edges 13**.

```mermaid
flowchart LR
N0["entity_return_A / O1"]
N1["entity_return_A / V1"]
N2["entity_return_B / O1"]
N3["entity_return_C / V3"]
N0 -->|call return| N1
N2 -->|call return| N0
N3 -->|call return| N2

```

### Fifth stack pointer: caller STORE → CALL → callee entry LOAD

Query status: **Forward slice complete; states 15; edges 10; backward slice partial: no_caller_for_implicit_entry; states 23; edges 24**.

```mermaid
flowchart LR
N0["fifth_argument_caller / O3"]
N1["fifth_argument_caller / O4"]
N2["fifth_argument_method / O2"]
N0 -->|argument binding| N1
N1 -->|argument binding| N2

```

### Implicit recursion with an explicit zero-counter exit

Query status: **resolve_call_output partial: call_depth_or_cycle; visited states 20; zero-counter alternative retained**.

```mermaid
flowchart LR
Driver["recursion_driver CALL"] --> A{"recursive_A remaining == 0?"}
A -->|yes| Zero["RAX = 0"]
A -->|no| B["recursive_B"]
B --> C["recursive_C"]
C --> A

```
