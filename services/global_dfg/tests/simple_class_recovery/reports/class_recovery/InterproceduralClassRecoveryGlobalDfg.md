# Global DFG Integration Report: InterproceduralClassRecoveryGlobalDfg

A large hand-authored Low P-code program exercises constructor-linked nested XXX fields across two discriminator families, a recursive Vehicle pointer, untagged layouts, an indexed field array, a fifth stack pointer argument, parameter and return relays, and a terminating recursive call cycle.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["xxx_constructor<br/>ram:0x16000"])
CALL_F1(["entity_constructor<br/>ram:0x16100"])
CALL_F2(["vehicle_constructor<br/>ram:0x16200"])
CALL_F3(["actor_constructor<br/>ram:0x26000"])
CALL_F4(["player_constructor<br/>ram:0x26100"])
CALL_F5(["entity_access_X<br/>ram:0x10000"])
CALL_F6(["entity_nested_writer<br/>ram:0x15000"])
CALL_F7(["actor_access_X<br/>ram:0x20000"])
CALL_F8(["actor_nested_writer<br/>ram:0x25000"])
CALL_F9(["entity_return_C<br/>ram:0x14000"])
CALL_F10(["camera_sample<br/>ram:0x30000"])
CALL_F11(["configuration_read_write<br/>ram:0x31000"])
CALL_F12(["fifth_argument_method<br/>ram:0x40000"])
CALL_F13(["recursive_A<br/>ram:0x50000"])
CALL_F14(["recursive_B<br/>ram:0x50100"])
CALL_F15(["recursive_C<br/>ram:0x50200"])
CALL_F16(["recursion_driver<br/>ram:0x50300"])
CALL_F17(["handle_vehicle<br/>ram:0x11000"])
CALL_F18(["handle_ped<br/>ram:0x12000"])
CALL_F19(["actor_player_guard<br/>ram:0x21000"])
CALL_F20(["actor_npc_guard<br/>ram:0x22000"])
CALL_F21(["construct_vehicle_guarded<br/>ram:0x17000"])
CALL_F22(["construct_player_guarded<br/>ram:0x27000"])
CALL_F23(["entity_parameter_B<br/>ram:0x13000"])
CALL_F24(["entity_parameter_A<br/>ram:0x13100"])
CALL_F25(["entity_return_B<br/>ram:0x14100"])
CALL_F26(["entity_return_A<br/>ram:0x14200"])
CALL_F27(["fifth_argument_caller<br/>ram:0x40100"])
CALL_F1 -->|O3 at ram:0x16102 / direct| CALL_F0
CALL_F2 -->|O5 at ram:0x16204 / direct| CALL_F1
CALL_F3 -->|O3 at ram:0x26002 / direct| CALL_F0
CALL_F4 -->|O5 at ram:0x26104 / direct| CALL_F3
CALL_F13 -->|O6 at ram:0x50005 / direct| CALL_F14
CALL_F14 -->|O1 at ram:0x50100 / direct| CALL_F15
CALL_F15 -->|O1 at ram:0x50200 / direct| CALL_F13
CALL_F16 -->|O1 at ram:0x50300 / direct| CALL_F13
CALL_F17 -->|O6 at ram:0x11005 / direct| CALL_F5
CALL_F18 -->|O6 at ram:0x12005 / direct| CALL_F5
CALL_F19 -->|O6 at ram:0x21005 / direct| CALL_F7
CALL_F20 -->|O6 at ram:0x22005 / direct| CALL_F7
CALL_F21 -->|O6 at ram:0x17005 / direct| CALL_F2
CALL_F22 -->|O6 at ram:0x27005 / direct| CALL_F4
CALL_F23 -->|O1 at ram:0x13000 / direct| CALL_F5
CALL_F24 -->|O1 at ram:0x13100 / direct| CALL_F23
CALL_F25 -->|O1 at ram:0x14100 / direct| CALL_F9
CALL_F26 -->|O1 at ram:0x14200 / direct| CALL_F25
CALL_F27 -->|O4 at ram:0x40103 / direct| CALL_F12
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_F4 reportFunction;
class CALL_F5 reportFunction;
class CALL_F6 reportFunction;
class CALL_F7 reportFunction;
class CALL_F8 reportFunction;
class CALL_F9 reportFunction;
class CALL_F10 reportFunction;
class CALL_F11 reportFunction;
class CALL_F12 reportFunction;
class CALL_F13 reportFunction;
class CALL_F14 reportFunction;
class CALL_F15 reportFunction;
class CALL_F16 reportFunction;
class CALL_F17 reportFunction;
class CALL_F18 reportFunction;
class CALL_F19 reportFunction;
class CALL_F20 reportFunction;
class CALL_F21 reportFunction;
class CALL_F22 reportFunction;
class CALL_F23 reportFunction;
class CALL_F24 reportFunction;
class CALL_F25 reportFunction;
class CALL_F26 reportFunction;
class CALL_F27 reportFunction;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| xxx_constructor | none | no | none |
| entity_constructor | none | no | none |
| vehicle_constructor | none | no | none |
| actor_constructor | none | no | none |
| player_constructor | none | no | none |
| entity_access_X | none | no | none |
| entity_nested_writer | none | no | none |
| actor_access_X | none | no | none |
| actor_nested_writer | none | no | none |
| entity_return_C | none | no | none |
| camera_sample | none | no | none |
| configuration_read_write | none | no | none |
| fifth_argument_method | fixture-win64-stack-argument | yes | none |
| recursive_A | none | no | none |
| recursive_B | none | no | none |
| recursive_C | none | no | none |
| recursion_driver | none | no | none |
| handle_vehicle | none | no | none |
| handle_ped | none | no | none |
| actor_player_guard | none | no | none |
| actor_npc_guard | none | no | none |
| construct_vehicle_guarded | none | no | none |
| construct_player_guarded | none | no | none |
| entity_parameter_B | none | no | none |
| entity_parameter_A | none | no | none |
| entity_return_B | none | no | none |
| entity_return_A | none | no | none |
| fifth_argument_caller | fixture-win64-stack-argument | yes | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| xxx_constructor | ram:0x16000 | 1 | 2 | 3 | 0 | 0 | yes |
| entity_constructor | ram:0x16100 | 2 | 11 | 15 | 1 | 3 | yes |
| vehicle_constructor | ram:0x16200 | 2 | 13 | 18 | 1 | 3 | yes |
| actor_constructor | ram:0x26000 | 2 | 11 | 15 | 1 | 3 | yes |
| player_constructor | ram:0x26100 | 2 | 11 | 16 | 1 | 2 | yes |
| entity_access_X | ram:0x10000 | 5 | 35 | 42 | 0 | 12 | yes |
| entity_nested_writer | ram:0x15000 | 1 | 5 | 9 | 0 | 2 | yes |
| actor_access_X | ram:0x20000 | 5 | 31 | 38 | 0 | 10 | yes |
| actor_nested_writer | ram:0x25000 | 1 | 5 | 9 | 0 | 2 | yes |
| entity_return_C | ram:0x14000 | 1 | 4 | 6 | 0 | 1 | yes |
| camera_sample | ram:0x30000 | 1 | 12 | 18 | 0 | 4 | yes |
| configuration_read_write | ram:0x31000 | 1 | 11 | 14 | 0 | 4 | yes |
| fifth_argument_method | ram:0x40000 | 1 | 6 | 10 | 0 | 2 | yes |
| recursive_A | ram:0x50000 | 4 | 10 | 14 | 1 | 1 | yes |
| recursive_B | ram:0x50100 | 2 | 2 | 2 | 1 | 0 | yes |
| recursive_C | ram:0x50200 | 2 | 2 | 2 | 1 | 0 | yes |
| recursion_driver | ram:0x50300 | 2 | 2 | 2 | 1 | 0 | yes |
| handle_vehicle | ram:0x11000 | 4 | 7 | 10 | 1 | 1 | yes |
| handle_ped | ram:0x12000 | 4 | 7 | 10 | 1 | 1 | yes |
| actor_player_guard | ram:0x21000 | 4 | 7 | 10 | 1 | 1 | yes |
| actor_npc_guard | ram:0x22000 | 4 | 7 | 10 | 1 | 1 | yes |
| construct_vehicle_guarded | ram:0x17000 | 4 | 7 | 10 | 1 | 1 | yes |
| construct_player_guarded | ram:0x27000 | 4 | 7 | 10 | 1 | 1 | yes |
| entity_parameter_B | ram:0x13000 | 2 | 2 | 2 | 1 | 0 | yes |
| entity_parameter_A | ram:0x13100 | 2 | 2 | 2 | 1 | 0 | yes |
| entity_return_B | ram:0x14100 | 2 | 2 | 2 | 1 | 0 | yes |
| entity_return_A | ram:0x14200 | 2 | 3 | 4 | 1 | 0 | yes |
| fifth_argument_caller | ram:0x40100 | 2 | 5 | 8 | 1 | 1 | yes |

## Query observations

- Local and contextual discriminator evidence remains machine-derived.
- Class recovery consumes no source declaration, semantic field name, or prototype.
- The fifth class pointer is written at caller RSP+0x20 and loaded at callee entry RSP+0x28.
- Entity and Actor field_0x10 stores share the same direct XXX-constructor return identity.
- Vehicle.self_reference stores Vehicle.this and the report links that pointer back to the Vehicle variant.
- Backward and forward slices show the fifth-argument route through the caller STORE, CALL, and callee LOAD.
- The return relay contains no artificial RAX self-copy in its middle function.
- Recursive output resolution retains the zero-counter base case within bounded query work.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| fifth_argument_caller@ram:262400/g:28/call:262403:0 | fifth_argument_method | `stack:0x28:8` | M1 / fifth_argument_method O2 LOAD | fifth_argument_caller SSA output V1 (`u_40108:8`): local SSA value | fifth_argument_caller O3 STORE at [RSP + 0x20] | complete |

### Entity vehicle_value contexts

Completeness: **complete**; reason: `none`; visited states: **14**; target snapshot: **28**; filtered incompatible contexts: **1**; recursive context edges widened: **0**.

| Context | Call-site chain | Caller guard | Callee-local guard | Predicate compatibility | Object binding | Context status | Graph revision | Target snapshot |
|---:|---|---|---|---|---|---|---:|---:|
| 1 | entity_parameter_B@ram:77824/g:24/call:77824:0 | true | (true && value:v5[unique:65832:4] == const:1:4) (complete) | unknown | unproven | resolved context | 6 | 28 |
| 2 | handle_vehicle@ram:69632/g:18/call:69637:0 | value:v2[unique:69896:4] == const:1:4 | (true && value:v5[unique:65832:4] == const:1:4) (complete) | compatible | proven | resolved context | 6 | 28 |
| 3 | entity_parameter_B@ram:77824/g:24/call:77824:0<br/>entity_parameter_A@ram:78080/g:25/call:78080:0 | true | (true && value:v5[unique:65832:4] == const:1:4) (complete) | unknown | unproven | resolved context | 6 | 28 |


### Entity ped_value contexts

Completeness: **complete**; reason: `none`; visited states: **14**; target snapshot: **28**; filtered incompatible contexts: **1**; recursive context edges widened: **0**.

| Context | Call-site chain | Caller guard | Callee-local guard | Predicate compatibility | Object binding | Context status | Graph revision | Target snapshot |
|---:|---|---|---|---|---|---|---:|---:|
| 1 | entity_parameter_B@ram:77824/g:24/call:77824:0 | true | ((true && value:v5[unique:65832:4] != const:1:4) && value:v5[unique:65832:4] == const:2:4) (complete) | unknown | unproven | resolved context | 6 | 28 |
| 2 | handle_ped@ram:73728/g:19/call:73733:0 | value:v2[unique:73992:4] == const:2:4 | ((true && value:v5[unique:65832:4] != const:1:4) && value:v5[unique:65832:4] == const:2:4) (complete) | compatible | proven | resolved context | 6 | 28 |
| 3 | entity_parameter_B@ram:77824/g:24/call:77824:0<br/>entity_parameter_A@ram:78080/g:25/call:78080:0 | true | ((true && value:v5[unique:65832:4] != const:1:4) && value:v5[unique:65832:4] == const:2:4) (complete) | unknown | unproven | resolved context | 6 | 28 |


### Actor player_value contexts

Completeness: **complete**; reason: `none`; visited states: **8**; target snapshot: **28**; filtered incompatible contexts: **1**; recursive context edges widened: **0**.

| Context | Call-site chain | Caller guard | Callee-local guard | Predicate compatibility | Object binding | Context status | Graph revision | Target snapshot |
|---:|---|---|---|---|---|---|---:|---:|
| 1 | actor_player_guard@ram:135168/g:20/call:135173:0 | value:v2[unique:135432:4] == const:10:4 | (true && value:v5[unique:131368:4] == const:10:4) (complete) | compatible | proven | resolved context | 8 | 28 |


### Actor npc_value contexts

Completeness: **complete**; reason: `none`; visited states: **8**; target snapshot: **28**; filtered incompatible contexts: **1**; recursive context edges widened: **0**.

| Context | Call-site chain | Caller guard | Callee-local guard | Predicate compatibility | Object binding | Context status | Graph revision | Target snapshot |
|---:|---|---|---|---|---|---|---:|---:|
| 1 | actor_npc_guard@ram:139264/g:21/call:139269:0 | value:v2[unique:139528:4] == const:11:4 | ((true && value:v5[unique:131368:4] != const:10:4) && value:v5[unique:131368:4] == const:11:4) (complete) | compatible | proven | resolved context | 8 | 28 |


## Function xxx_constructor

Entry: ram:0x16000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
XXX *xxx_constructor(XXX *self) {
    // Return the instance address without writing either XXX data field.
    return self;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x16000 | 0 | COPY | RAX | RCX_this |
| ram:0x16001 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x16000 … ram:0x16001\nops=2"]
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
F0_V1["V1 SSA output\nRAX"]
F0_V2["V2 local entry\nRCX_this"]
class F0_V2 entryPoint;
F0_V3["V3 constant\n0x0:8\n0x0"]
class F0_V3 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 RETURN\nB1"]
F0_V2 -->|input 0| F0_O1
F0_O1 -->|writes RAX| F0_V1
F0_V3 -->|input 0| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x16000 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x16001 + 0 | RETURN | V3 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | local entry | RCX_this | — | — |  | yes |
| V3 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_this (register offset 0x8, 8 bytes) | O1 COPY input[0] | V2 | RCX_this (register offset 0x8, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX_this (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function entity_constructor

Entry: ram:0x16100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
Entity *entity_constructor(Entity *self, XXX *nested) {
    self->id = 0;
    self->type = 0;
    self->field_0x10 = xxx_constructor(nested);
    return self;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x16100 | 0 | COPY | u_16200:8 | RCX_this |
| ram:0x16101 | 0 | COPY | RCX_this | register:0x10:8 |
| ram:0x16102 | 0 | CALL | — | 0x16000:8 |
| ram:0x16103 | 0 | INT_ADD | u_16210:8 | u_16200:8, 0x0:8 |
| ram:0x16104 | 0 | STORE | — | 0x1:8, u_16210:8, 0x0:8 |
| ram:0x16105 | 0 | INT_ADD | u_16220:8 | u_16200:8, 0x8:8 |
| ram:0x16106 | 0 | STORE | — | 0x1:8, u_16220:8, 0x0:4 |
| ram:0x16107 | 0 | INT_ADD | u_16230:8 | u_16200:8, 0x10:8 |
| ram:0x16108 | 0 | STORE | — | 0x1:8, u_16230:8, RAX |
| ram:0x16109 | 0 | COPY | RAX | u_16200:8 |
| ram:0x1610a | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x16100 … ram:0x16102\nops=3"]
F1_B2["B2\nram:0x16103 … ram:0x1610a\nops=8"]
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
F1_V3["V3 SSA output\nRCX_this"]
F1_V7["V7 SSA output\nRAX"]
F1_V8["V8 local entry\nRCX_this"]
class F1_V8 entryPoint;
F1_V9["V9 local entry\nregister:0x10:8"]
class F1_V9 entryPoint;
F1_V10["V10 constant\n0x16000:8\n0x16000"]
class F1_V10 constantValue;
F1_V11["V11 constant\n0x0:8\n0x0"]
class F1_V11 constantValue;
F1_V12["V12 constant\n0x1:8\n0x1"]
class F1_V12 constantValue;
F1_V13["V13 constant\n0x8:8\n0x8"]
class F1_V13 constantValue;
F1_V14["V14 constant\n0x0:4\n0x0"]
class F1_V14 constantValue;
F1_V15["V15 constant\n0x10:8\n0x10"]
class F1_V15 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 COPY\nB1"]
F1_O3["O3 CALL\nB1"]
F1_O4["O4 INT_ADD\nB2"]
F1_O5["O5 STORE\nB2"]
class F1_O5 loadStoreOperation;
F1_O6["O6 INT_ADD\nB2"]
F1_O7["O7 STORE\nB2"]
class F1_O7 loadStoreOperation;
F1_O8["O8 INT_ADD\nB2"]
F1_O9["O9 STORE\nB2"]
class F1_O9 loadStoreOperation;
F1_O10["O10 COPY\nB2"]
F1_O11["O11 RETURN\nB2"]
F1_V8 -->|input 0| F1_O1
F1_V9 -->|input 0| F1_O2
F1_O2 -->|writes RCX_this| F1_V3
F1_V10 -->|input 0| F1_O3
F1_O1 -->|writes u_16200:8 / input 0| F1_O4
F1_V11 -->|input 1| F1_O4
F1_V12 -->|input 0| F1_O5
F1_O4 -->|writes u_16210:8 / input 1| F1_O5
F1_V11 -->|input 2| F1_O5
F1_O1 -->|writes u_16200:8 / input 0| F1_O6
F1_V13 -->|input 1| F1_O6
F1_V12 -->|input 0| F1_O7
F1_O6 -->|writes u_16220:8 / input 1| F1_O7
F1_V14 -->|input 2| F1_O7
F1_O1 -->|writes u_16200:8 / input 0| F1_O8
F1_V15 -->|input 1| F1_O8
F1_V12 -->|input 0| F1_O9
F1_O8 -->|writes u_16230:8 / input 1| F1_O9
F1_V1 -->|input 2| F1_O9
F1_O1 -->|writes u_16200:8 / input 0| F1_O10
F1_O10 -->|writes RAX| F1_V7
F1_V11 -->|input 0| F1_O11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x16100 + 0 | COPY | V8 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x16101 + 0 | COPY | V9 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x16102 + 0 | CALL | V10 | — | true | exact under CFG |
| O4 | B2 | ram:0x16103 + 0 | INT_ADD | V2, V11 | V4 | true | exact under CFG |
| O5 | B2 | ram:0x16104 + 0 | STORE | V12, V4, V11 | — | true | exact under CFG |
| O6 | B2 | ram:0x16105 + 0 | INT_ADD | V2, V13 | V5 | true | exact under CFG |
| O7 | B2 | ram:0x16106 + 0 | STORE | V12, V5, V14 | — | true | exact under CFG |
| O8 | B2 | ram:0x16107 + 0 | INT_ADD | V2, V15 | V6 | true | exact under CFG |
| O9 | B2 | ram:0x16108 + 0 | STORE | V12, V6, V1 | — | true | exact under CFG |
| O10 | B2 | ram:0x16109 + 0 | COPY | V2 | V7 | true | exact under CFG |
| O11 | B2 | ram:0x1610a + 0 | RETURN | V11 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O3 | — |  | yes |
| V2 | SSA output | u_16200:8 | O1 | — |  | yes |
| V3 | SSA output | RCX_this | O2 | — |  | yes |
| V4 | SSA output | u_16210:8 | O4 | — |  | yes |
| V5 | SSA output | u_16220:8 | O6 | — |  | yes |
| V6 | SSA output | u_16230:8 | O8 | — |  | yes |
| V7 | SSA output | RAX | O10 | — |  | yes |
| V8 | local entry | RCX_this | — | — |  | yes |
| V9 | local entry | register:0x10:8 | — | — |  | yes |
| V10 | constant | 0x16000:8 | — | 0x16000 |  | yes |
| V11 | constant | 0x0:8 | — | 0x0 |  | yes |
| V12 | constant | 0x1:8 | — | 0x1 |  | yes |
| V13 | constant | 0x8:8 | — | 0x8 |  | yes |
| V14 | constant | 0x0:4 | — | 0x0 |  | yes |
| V15 | constant | 0x10:8 | — | 0x10 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_this (register offset 0x8, 8 bytes) | O1 COPY input[0] | V8 | RCX_this (register offset 0x8, 8 bytes) |
| unnamed register slice (register offset 0x10, 8 bytes) | O2 COPY input[0] | V9 | unnamed register slice (register offset 0x10, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O4 INT_ADD input[0] | V2 | u_16200:8 |
| RCX_this (register offset 0x8, 8 bytes) | O5 STORE input[1] | V4 | u_16210:8 |
| RCX_this (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V2 | u_16200:8 |
| RCX_this (register offset 0x8, 8 bytes) | O7 STORE input[1] | V5 | u_16220:8 |
| RCX_this (register offset 0x8, 8 bytes) | O8 INT_ADD input[0] | V2 | u_16200:8 |
| RCX_this (register offset 0x8, 8 bytes) | O9 STORE input[1] | V6 | u_16230:8 |
| RCX_this (register offset 0x8, 8 bytes) | O10 COPY input[0] | V2 | u_16200:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RCX_this (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| unnamed register slice (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| entity_constructor@ram:90368/g:2/call:90370:0 | 0 | O3 | V10 | 0x16000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O5 | STORE | V4 | V11 | 8 | none observed | yes |
| M2 | O7 | STORE | V5 | V14 | 4 | M1 | yes |
| M3 | O9 | STORE | V6 | V1 | 8 | M2 | yes |

## Function vehicle_constructor

Entry: ram:0x16200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
Vehicle *vehicle_constructor(Vehicle *self, XXX *nested) {
    entity_constructor(self, nested);
    self->type = 1;
    self->vehicle_value = 0x101;
    self->self_reference = self;
    return self;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x16200 | 0 | COPY | u_16300:8 | RCX_this |
| ram:0x16201 | 0 | COPY | u_16308:8 | register:0x10:8 |
| ram:0x16202 | 0 | COPY | RCX_this | u_16300:8 |
| ram:0x16203 | 0 | COPY | register:0x10:8 | u_16308:8 |
| ram:0x16204 | 0 | CALL | — | 0x16100:8 |
| ram:0x16205 | 0 | INT_ADD | u_16310:8 | u_16300:8, 0x8:8 |
| ram:0x16206 | 0 | STORE | — | 0x1:8, u_16310:8, 0x1:4 |
| ram:0x16207 | 0 | INT_ADD | u_16318:8 | u_16300:8, 0x20:8 |
| ram:0x16208 | 0 | STORE | — | 0x1:8, u_16318:8, 0x101:8 |
| ram:0x16209 | 0 | INT_ADD | u_16328:8 | u_16300:8, 0x28:8 |
| ram:0x1620a | 0 | STORE | — | 0x1:8, u_16328:8, u_16300:8 |
| ram:0x1620b | 0 | COPY | RAX | u_16300:8 |
| ram:0x1620c | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x16200 … ram:0x16204\nops=5"]
F2_B2["B2\nram:0x16205 … ram:0x1620c\nops=8"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 unconditional / in-slot 0| F2_B2
class F2_ENTRY entryPoint;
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
F2_V3["V3 SSA output\nRCX_this"]
F2_V4["V4 SSA output\nregister:0x10:8"]
F2_V8["V8 SSA output\nRAX"]
F2_V9["V9 local entry\nRCX_this"]
class F2_V9 entryPoint;
F2_V10["V10 local entry\nregister:0x10:8"]
class F2_V10 entryPoint;
F2_V11["V11 constant\n0x16100:8\n0x16100"]
class F2_V11 constantValue;
F2_V12["V12 constant\n0x8:8\n0x8"]
class F2_V12 constantValue;
F2_V13["V13 constant\n0x1:8\n0x1"]
class F2_V13 constantValue;
F2_V14["V14 constant\n0x1:4\n0x1"]
class F2_V14 constantValue;
F2_V15["V15 constant\n0x20:8\n0x20"]
class F2_V15 constantValue;
F2_V16["V16 constant\n0x101:8\n0x101"]
class F2_V16 constantValue;
F2_V17["V17 constant\n0x28:8\n0x28"]
class F2_V17 constantValue;
F2_V18["V18 constant\n0x0:8\n0x0"]
class F2_V18 constantValue;
F2_O1["O1 COPY\nB1"]
F2_O2["O2 COPY\nB1"]
F2_O3["O3 COPY\nB1"]
F2_O4["O4 COPY\nB1"]
F2_O5["O5 CALL\nB1"]
F2_O6["O6 INT_ADD\nB2"]
F2_O7["O7 STORE\nB2"]
class F2_O7 loadStoreOperation;
F2_O8["O8 INT_ADD\nB2"]
F2_O9["O9 STORE\nB2"]
class F2_O9 loadStoreOperation;
F2_O10["O10 INT_ADD\nB2"]
F2_O11["O11 STORE\nB2"]
class F2_O11 loadStoreOperation;
F2_O12["O12 COPY\nB2"]
F2_O13["O13 RETURN\nB2"]
F2_V9 -->|input 0| F2_O1
F2_V10 -->|input 0| F2_O2
F2_O1 -->|writes u_16300:8 / input 0| F2_O3
F2_O3 -->|writes RCX_this| F2_V3
F2_O2 -->|writes u_16308:8 / input 0| F2_O4
F2_O4 -->|writes register:0x10:8| F2_V4
F2_V11 -->|input 0| F2_O5
F2_O1 -->|writes u_16300:8 / input 0| F2_O6
F2_V12 -->|input 1| F2_O6
F2_V13 -->|input 0| F2_O7
F2_O6 -->|writes u_16310:8 / input 1| F2_O7
F2_V14 -->|input 2| F2_O7
F2_O1 -->|writes u_16300:8 / input 0| F2_O8
F2_V15 -->|input 1| F2_O8
F2_V13 -->|input 0| F2_O9
F2_O8 -->|writes u_16318:8 / input 1| F2_O9
F2_V16 -->|input 2| F2_O9
F2_O1 -->|writes u_16300:8 / input 0| F2_O10
F2_V17 -->|input 1| F2_O10
F2_V13 -->|input 0| F2_O11
F2_O10 -->|writes u_16328:8 / input 1| F2_O11
F2_O1 -->|writes u_16300:8 / input 2| F2_O11
F2_O1 -->|writes u_16300:8 / input 0| F2_O12
F2_O12 -->|writes RAX| F2_V8
F2_V18 -->|input 0| F2_O13
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x16200 + 0 | COPY | V9 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x16201 + 0 | COPY | V10 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x16202 + 0 | COPY | V1 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x16203 + 0 | COPY | V2 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x16204 + 0 | CALL | V11 | — | true | exact under CFG |
| O6 | B2 | ram:0x16205 + 0 | INT_ADD | V1, V12 | V5 | true | exact under CFG |
| O7 | B2 | ram:0x16206 + 0 | STORE | V13, V5, V14 | — | true | exact under CFG |
| O8 | B2 | ram:0x16207 + 0 | INT_ADD | V1, V15 | V6 | true | exact under CFG |
| O9 | B2 | ram:0x16208 + 0 | STORE | V13, V6, V16 | — | true | exact under CFG |
| O10 | B2 | ram:0x16209 + 0 | INT_ADD | V1, V17 | V7 | true | exact under CFG |
| O11 | B2 | ram:0x1620a + 0 | STORE | V13, V7, V1 | — | true | exact under CFG |
| O12 | B2 | ram:0x1620b + 0 | COPY | V1 | V8 | true | exact under CFG |
| O13 | B2 | ram:0x1620c + 0 | RETURN | V18 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_16300:8 | O1 | — |  | yes |
| V2 | SSA output | u_16308:8 | O2 | — |  | yes |
| V3 | SSA output | RCX_this | O3 | — |  | yes |
| V4 | SSA output | register:0x10:8 | O4 | — |  | yes |
| V5 | SSA output | u_16310:8 | O6 | — |  | yes |
| V6 | SSA output | u_16318:8 | O8 | — |  | yes |
| V7 | SSA output | u_16328:8 | O10 | — |  | yes |
| V8 | SSA output | RAX | O12 | — |  | yes |
| V9 | local entry | RCX_this | — | — |  | yes |
| V10 | local entry | register:0x10:8 | — | — |  | yes |
| V11 | constant | 0x16100:8 | — | 0x16100 |  | yes |
| V12 | constant | 0x8:8 | — | 0x8 |  | yes |
| V13 | constant | 0x1:8 | — | 0x1 |  | yes |
| V14 | constant | 0x1:4 | — | 0x1 |  | yes |
| V15 | constant | 0x20:8 | — | 0x20 |  | yes |
| V16 | constant | 0x101:8 | — | 0x101 |  | yes |
| V17 | constant | 0x28:8 | — | 0x28 |  | yes |
| V18 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_this (register offset 0x8, 8 bytes) | O1 COPY input[0] | V9 | RCX_this (register offset 0x8, 8 bytes) |
| unnamed register slice (register offset 0x10, 8 bytes) | O2 COPY input[0] | V10 | unnamed register slice (register offset 0x10, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O3 COPY input[0] | V1 | u_16300:8 |
| unnamed register slice (register offset 0x10, 8 bytes) | O4 COPY input[0] | V2 | u_16308:8 |
| RCX_this (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V1 | u_16300:8 |
| RCX_this (register offset 0x8, 8 bytes) | O7 STORE input[1] | V5 | u_16310:8 |
| RCX_this (register offset 0x8, 8 bytes) | O8 INT_ADD input[0] | V1 | u_16300:8 |
| RCX_this (register offset 0x8, 8 bytes) | O9 STORE input[1] | V6 | u_16318:8 |
| RCX_this (register offset 0x8, 8 bytes) | O10 INT_ADD input[0] | V1 | u_16300:8 |
| RCX_this (register offset 0x8, 8 bytes) | O11 STORE input[1] | V7 | u_16328:8 |
| RCX_this (register offset 0x8, 8 bytes) | O11 STORE input[2] | V1 | u_16300:8 |
| RCX_this (register offset 0x8, 8 bytes) | O12 COPY input[0] | V1 | u_16300:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX_this (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| unnamed register slice (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| vehicle_constructor@ram:90624/g:3/call:90628:0 | 0 | O5 | V11 | 0x16100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O7 | STORE | V5 | V14 | 4 | none observed | yes |
| M2 | O9 | STORE | V6 | V16 | 8 | M1 | yes |
| M3 | O11 | STORE | V7 | V1 | 8 | M2 | yes |

## Function actor_constructor

Entry: ram:0x26000; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
Actor *actor_constructor(Actor *self, XXX *nested) {
    self->id = 0;
    self->type = 0;
    self->field_0x10 = xxx_constructor(nested);
    return self;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x26000 | 0 | COPY | u_26100:8 | RCX_this |
| ram:0x26001 | 0 | COPY | RCX_this | register:0x10:8 |
| ram:0x26002 | 0 | CALL | — | 0x16000:8 |
| ram:0x26003 | 0 | INT_ADD | u_26110:8 | u_26100:8, 0x0:8 |
| ram:0x26004 | 0 | STORE | — | 0x1:8, u_26110:8, 0x0:8 |
| ram:0x26005 | 0 | INT_ADD | u_26120:8 | u_26100:8, 0x8:8 |
| ram:0x26006 | 0 | STORE | — | 0x1:8, u_26120:8, 0x0:4 |
| ram:0x26007 | 0 | INT_ADD | u_26130:8 | u_26100:8, 0x10:8 |
| ram:0x26008 | 0 | STORE | — | 0x1:8, u_26130:8, RAX |
| ram:0x26009 | 0 | COPY | RAX | u_26100:8 |
| ram:0x2600a | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0x26000 … ram:0x26002\nops=3"]
F3_B2["B2\nram:0x26003 … ram:0x2600a\nops=8"]
F3_ENTRY -->|entry e1| F3_B1
F3_B1 -->|e2 unconditional / in-slot 0| F3_B2
class F3_ENTRY entryPoint;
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
F3_V1["V1 call effect\nRAX"]
F3_V3["V3 SSA output\nRCX_this"]
F3_V7["V7 SSA output\nRAX"]
F3_V8["V8 local entry\nRCX_this"]
class F3_V8 entryPoint;
F3_V9["V9 local entry\nregister:0x10:8"]
class F3_V9 entryPoint;
F3_V10["V10 constant\n0x16000:8\n0x16000"]
class F3_V10 constantValue;
F3_V11["V11 constant\n0x0:8\n0x0"]
class F3_V11 constantValue;
F3_V12["V12 constant\n0x1:8\n0x1"]
class F3_V12 constantValue;
F3_V13["V13 constant\n0x8:8\n0x8"]
class F3_V13 constantValue;
F3_V14["V14 constant\n0x0:4\n0x0"]
class F3_V14 constantValue;
F3_V15["V15 constant\n0x10:8\n0x10"]
class F3_V15 constantValue;
F3_O1["O1 COPY\nB1"]
F3_O2["O2 COPY\nB1"]
F3_O3["O3 CALL\nB1"]
F3_O4["O4 INT_ADD\nB2"]
F3_O5["O5 STORE\nB2"]
class F3_O5 loadStoreOperation;
F3_O6["O6 INT_ADD\nB2"]
F3_O7["O7 STORE\nB2"]
class F3_O7 loadStoreOperation;
F3_O8["O8 INT_ADD\nB2"]
F3_O9["O9 STORE\nB2"]
class F3_O9 loadStoreOperation;
F3_O10["O10 COPY\nB2"]
F3_O11["O11 RETURN\nB2"]
F3_V8 -->|input 0| F3_O1
F3_V9 -->|input 0| F3_O2
F3_O2 -->|writes RCX_this| F3_V3
F3_V10 -->|input 0| F3_O3
F3_O1 -->|writes u_26100:8 / input 0| F3_O4
F3_V11 -->|input 1| F3_O4
F3_V12 -->|input 0| F3_O5
F3_O4 -->|writes u_26110:8 / input 1| F3_O5
F3_V11 -->|input 2| F3_O5
F3_O1 -->|writes u_26100:8 / input 0| F3_O6
F3_V13 -->|input 1| F3_O6
F3_V12 -->|input 0| F3_O7
F3_O6 -->|writes u_26120:8 / input 1| F3_O7
F3_V14 -->|input 2| F3_O7
F3_O1 -->|writes u_26100:8 / input 0| F3_O8
F3_V15 -->|input 1| F3_O8
F3_V12 -->|input 0| F3_O9
F3_O8 -->|writes u_26130:8 / input 1| F3_O9
F3_V1 -->|input 2| F3_O9
F3_O1 -->|writes u_26100:8 / input 0| F3_O10
F3_O10 -->|writes RAX| F3_V7
F3_V11 -->|input 0| F3_O11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x26000 + 0 | COPY | V8 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x26001 + 0 | COPY | V9 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x26002 + 0 | CALL | V10 | — | true | exact under CFG |
| O4 | B2 | ram:0x26003 + 0 | INT_ADD | V2, V11 | V4 | true | exact under CFG |
| O5 | B2 | ram:0x26004 + 0 | STORE | V12, V4, V11 | — | true | exact under CFG |
| O6 | B2 | ram:0x26005 + 0 | INT_ADD | V2, V13 | V5 | true | exact under CFG |
| O7 | B2 | ram:0x26006 + 0 | STORE | V12, V5, V14 | — | true | exact under CFG |
| O8 | B2 | ram:0x26007 + 0 | INT_ADD | V2, V15 | V6 | true | exact under CFG |
| O9 | B2 | ram:0x26008 + 0 | STORE | V12, V6, V1 | — | true | exact under CFG |
| O10 | B2 | ram:0x26009 + 0 | COPY | V2 | V7 | true | exact under CFG |
| O11 | B2 | ram:0x2600a + 0 | RETURN | V11 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O3 | — |  | yes |
| V2 | SSA output | u_26100:8 | O1 | — |  | yes |
| V3 | SSA output | RCX_this | O2 | — |  | yes |
| V4 | SSA output | u_26110:8 | O4 | — |  | yes |
| V5 | SSA output | u_26120:8 | O6 | — |  | yes |
| V6 | SSA output | u_26130:8 | O8 | — |  | yes |
| V7 | SSA output | RAX | O10 | — |  | yes |
| V8 | local entry | RCX_this | — | — |  | yes |
| V9 | local entry | register:0x10:8 | — | — |  | yes |
| V10 | constant | 0x16000:8 | — | 0x16000 |  | yes |
| V11 | constant | 0x0:8 | — | 0x0 |  | yes |
| V12 | constant | 0x1:8 | — | 0x1 |  | yes |
| V13 | constant | 0x8:8 | — | 0x8 |  | yes |
| V14 | constant | 0x0:4 | — | 0x0 |  | yes |
| V15 | constant | 0x10:8 | — | 0x10 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_this (register offset 0x8, 8 bytes) | O1 COPY input[0] | V8 | RCX_this (register offset 0x8, 8 bytes) |
| unnamed register slice (register offset 0x10, 8 bytes) | O2 COPY input[0] | V9 | unnamed register slice (register offset 0x10, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O4 INT_ADD input[0] | V2 | u_26100:8 |
| RCX_this (register offset 0x8, 8 bytes) | O5 STORE input[1] | V4 | u_26110:8 |
| RCX_this (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V2 | u_26100:8 |
| RCX_this (register offset 0x8, 8 bytes) | O7 STORE input[1] | V5 | u_26120:8 |
| RCX_this (register offset 0x8, 8 bytes) | O8 INT_ADD input[0] | V2 | u_26100:8 |
| RCX_this (register offset 0x8, 8 bytes) | O9 STORE input[1] | V6 | u_26130:8 |
| RCX_this (register offset 0x8, 8 bytes) | O10 COPY input[0] | V2 | u_26100:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RCX_this (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| unnamed register slice (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| actor_constructor@ram:155648/g:4/call:155650:0 | 0 | O3 | V10 | 0x16000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O5 | STORE | V4 | V11 | 8 | none observed | yes |
| M2 | O7 | STORE | V5 | V14 | 4 | M1 | yes |
| M3 | O9 | STORE | V6 | V1 | 8 | M2 | yes |

## Function player_constructor

Entry: ram:0x26100; local graph revision: 5; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
Player *player_constructor(Player *self, XXX *nested) {
    actor_constructor(self, nested);
    self->type = 10;
    self->player_value = 0x303;
    return self;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x26100 | 0 | COPY | u_26200:8 | RCX_this |
| ram:0x26101 | 0 | COPY | u_26208:8 | register:0x10:8 |
| ram:0x26102 | 0 | COPY | RCX_this | u_26200:8 |
| ram:0x26103 | 0 | COPY | register:0x10:8 | u_26208:8 |
| ram:0x26104 | 0 | CALL | — | 0x26000:8 |
| ram:0x26105 | 0 | INT_ADD | u_26210:8 | u_26200:8, 0x8:8 |
| ram:0x26106 | 0 | STORE | — | 0x1:8, u_26210:8, 0xa:4 |
| ram:0x26107 | 0 | INT_ADD | u_26220:8 | u_26200:8, 0x30:8 |
| ram:0x26108 | 0 | STORE | — | 0x1:8, u_26220:8, 0x303:8 |
| ram:0x26109 | 0 | COPY | RAX | u_26200:8 |
| ram:0x2610a | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F4_ENTRY([function entry])
F4_B1["B1\nram:0x26100 … ram:0x26104\nops=5"]
F4_B2["B2\nram:0x26105 … ram:0x2610a\nops=6"]
F4_ENTRY -->|entry e1| F4_B1
F4_B1 -->|e2 unconditional / in-slot 0| F4_B2
class F4_ENTRY entryPoint;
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
F4_V3["V3 SSA output\nRCX_this"]
F4_V4["V4 SSA output\nregister:0x10:8"]
F4_V7["V7 SSA output\nRAX"]
F4_V8["V8 local entry\nRCX_this"]
class F4_V8 entryPoint;
F4_V9["V9 local entry\nregister:0x10:8"]
class F4_V9 entryPoint;
F4_V10["V10 constant\n0x26000:8\n0x26000"]
class F4_V10 constantValue;
F4_V11["V11 constant\n0x8:8\n0x8"]
class F4_V11 constantValue;
F4_V12["V12 constant\n0x1:8\n0x1"]
class F4_V12 constantValue;
F4_V13["V13 constant\n0xa:4\n0xa"]
class F4_V13 constantValue;
F4_V14["V14 constant\n0x30:8\n0x30"]
class F4_V14 constantValue;
F4_V15["V15 constant\n0x303:8\n0x303"]
class F4_V15 constantValue;
F4_V16["V16 constant\n0x0:8\n0x0"]
class F4_V16 constantValue;
F4_O1["O1 COPY\nB1"]
F4_O2["O2 COPY\nB1"]
F4_O3["O3 COPY\nB1"]
F4_O4["O4 COPY\nB1"]
F4_O5["O5 CALL\nB1"]
F4_O6["O6 INT_ADD\nB2"]
F4_O7["O7 STORE\nB2"]
class F4_O7 loadStoreOperation;
F4_O8["O8 INT_ADD\nB2"]
F4_O9["O9 STORE\nB2"]
class F4_O9 loadStoreOperation;
F4_O10["O10 COPY\nB2"]
F4_O11["O11 RETURN\nB2"]
F4_V8 -->|input 0| F4_O1
F4_V9 -->|input 0| F4_O2
F4_O1 -->|writes u_26200:8 / input 0| F4_O3
F4_O3 -->|writes RCX_this| F4_V3
F4_O2 -->|writes u_26208:8 / input 0| F4_O4
F4_O4 -->|writes register:0x10:8| F4_V4
F4_V10 -->|input 0| F4_O5
F4_O1 -->|writes u_26200:8 / input 0| F4_O6
F4_V11 -->|input 1| F4_O6
F4_V12 -->|input 0| F4_O7
F4_O6 -->|writes u_26210:8 / input 1| F4_O7
F4_V13 -->|input 2| F4_O7
F4_O1 -->|writes u_26200:8 / input 0| F4_O8
F4_V14 -->|input 1| F4_O8
F4_V12 -->|input 0| F4_O9
F4_O8 -->|writes u_26220:8 / input 1| F4_O9
F4_V15 -->|input 2| F4_O9
F4_O1 -->|writes u_26200:8 / input 0| F4_O10
F4_O10 -->|writes RAX| F4_V7
F4_V16 -->|input 0| F4_O11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x26100 + 0 | COPY | V8 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x26101 + 0 | COPY | V9 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x26102 + 0 | COPY | V1 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x26103 + 0 | COPY | V2 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x26104 + 0 | CALL | V10 | — | true | exact under CFG |
| O6 | B2 | ram:0x26105 + 0 | INT_ADD | V1, V11 | V5 | true | exact under CFG |
| O7 | B2 | ram:0x26106 + 0 | STORE | V12, V5, V13 | — | true | exact under CFG |
| O8 | B2 | ram:0x26107 + 0 | INT_ADD | V1, V14 | V6 | true | exact under CFG |
| O9 | B2 | ram:0x26108 + 0 | STORE | V12, V6, V15 | — | true | exact under CFG |
| O10 | B2 | ram:0x26109 + 0 | COPY | V1 | V7 | true | exact under CFG |
| O11 | B2 | ram:0x2610a + 0 | RETURN | V16 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_26200:8 | O1 | — |  | yes |
| V2 | SSA output | u_26208:8 | O2 | — |  | yes |
| V3 | SSA output | RCX_this | O3 | — |  | yes |
| V4 | SSA output | register:0x10:8 | O4 | — |  | yes |
| V5 | SSA output | u_26210:8 | O6 | — |  | yes |
| V6 | SSA output | u_26220:8 | O8 | — |  | yes |
| V7 | SSA output | RAX | O10 | — |  | yes |
| V8 | local entry | RCX_this | — | — |  | yes |
| V9 | local entry | register:0x10:8 | — | — |  | yes |
| V10 | constant | 0x26000:8 | — | 0x26000 |  | yes |
| V11 | constant | 0x8:8 | — | 0x8 |  | yes |
| V12 | constant | 0x1:8 | — | 0x1 |  | yes |
| V13 | constant | 0xa:4 | — | 0xa |  | yes |
| V14 | constant | 0x30:8 | — | 0x30 |  | yes |
| V15 | constant | 0x303:8 | — | 0x303 |  | yes |
| V16 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_this (register offset 0x8, 8 bytes) | O1 COPY input[0] | V8 | RCX_this (register offset 0x8, 8 bytes) |
| unnamed register slice (register offset 0x10, 8 bytes) | O2 COPY input[0] | V9 | unnamed register slice (register offset 0x10, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O3 COPY input[0] | V1 | u_26200:8 |
| unnamed register slice (register offset 0x10, 8 bytes) | O4 COPY input[0] | V2 | u_26208:8 |
| RCX_this (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V1 | u_26200:8 |
| RCX_this (register offset 0x8, 8 bytes) | O7 STORE input[1] | V5 | u_26210:8 |
| RCX_this (register offset 0x8, 8 bytes) | O8 INT_ADD input[0] | V1 | u_26200:8 |
| RCX_this (register offset 0x8, 8 bytes) | O9 STORE input[1] | V6 | u_26220:8 |
| RCX_this (register offset 0x8, 8 bytes) | O10 COPY input[0] | V1 | u_26200:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX_this (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| unnamed register slice (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| player_constructor@ram:155904/g:5/call:155908:0 | 0 | O5 | V10 | 0x26000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O7 | STORE | V5 | V13 | 4 | none observed | yes |
| M2 | O9 | STORE | V6 | V15 | 8 | M1 | yes |

## Function entity_access_X

Entry: ram:0x10000; local graph revision: 6; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void entity_access_X(Entity *p) {
    read p->id;
    switch (p->type) {
        case 1:
            read ((Vehicle *)p)->vehicle_value;
            read p->field_0x10->field_0x20;
            read ((Vehicle *)p)->self_reference->vehicle_value;
            break;
        case 2:
            read ((Ped *)p)->ped_value;
            write p->field_0x10->field_0x20;
            break;
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x10000 | 0 | INT_ADD | u_10100:8 | RCX_this, 0x0:8 |
| ram:0x10001 | 0 | LOAD | u_10108:8 | 0x1:8, u_10100:8 |
| ram:0x10002 | 0 | COPY | u_10110:8 | u_10108:8 |
| ram:0x10003 | 0 | INT_ADD | u_10120:8 | RCX_this, 0x8:8 |
| ram:0x10004 | 0 | LOAD | u_10128:4 | 0x1:8, u_10120:8 |
| ram:0x10005 | 0 | INT_EQUAL | u_10028:1 | u_10128:4, 0x1:4 |
| ram:0x10006 | 0 | CBRANCH | — | 0x1000a:8, u_10028:1 |
| ram:0x10007 | 0 | INT_EQUAL | u_10030:1 | u_10128:4, 0x2:4 |
| ram:0x10008 | 0 | CBRANCH | — | 0x10019:8, u_10030:1 |
| ram:0x10009 | 0 | RETURN | — | 0x0:8 |
| ram:0x1000a | 0 | INT_ADD | u_10200:8 | RCX_this, 0x20:8 |
| ram:0x1000b | 0 | LOAD | u_10208:8 | 0x1:8, u_10200:8 |
| ram:0x1000c | 0 | COPY | u_10210:8 | u_10208:8 |
| ram:0x1000d | 0 | INT_ADD | u_10220:8 | RCX_this, 0x10:8 |
| ram:0x1000e | 0 | LOAD | u_10228:8 | 0x1:8, u_10220:8 |
| ram:0x1000f | 0 | INT_ADD | u_10240:8 | u_10228:8, 0x20:8 |
| ram:0x10010 | 0 | LOAD | u_10248:4 | 0x1:8, u_10240:8 |
| ram:0x10011 | 0 | COPY | u_10230:4 | u_10248:4 |
| ram:0x10012 | 0 | INT_ADD | u_10238:8 | RCX_this, 0x28:8 |
| ram:0x10013 | 0 | LOAD | u_10240:8 | 0x1:8, u_10238:8 |
| ram:0x10014 | 0 | INT_ADD | u_10258:8 | u_10240:8, 0x20:8 |
| ram:0x10015 | 0 | LOAD | u_10260:8 | 0x1:8, u_10258:8 |
| ram:0x10016 | 0 | INT_ADD | u_10240:8 | RCX_this, 0x20:8 |
| ram:0x10017 | 0 | STORE | — | 0x1:8, u_10240:8, 0x101:8 |
| ram:0x10018 | 0 | RETURN | — | 0x0:8 |
| ram:0x10019 | 0 | INT_ADD | u_10300:8 | RCX_this, 0x24:8 |
| ram:0x1001a | 0 | LOAD | u_10308:4 | 0x1:8, u_10300:8 |
| ram:0x1001b | 0 | COPY | u_10310:4 | u_10308:4 |
| ram:0x1001c | 0 | INT_ADD | u_10320:8 | RCX_this, 0x10:8 |
| ram:0x1001d | 0 | LOAD | u_10328:8 | 0x1:8, u_10320:8 |
| ram:0x1001e | 0 | INT_ADD | u_10340:8 | u_10328:8, 0x20:8 |
| ram:0x1001f | 0 | LOAD | u_10348:4 | 0x1:8, u_10340:8 |
| ram:0x10020 | 0 | INT_ADD | u_10340:8 | RCX_this, 0x24:8 |
| ram:0x10021 | 0 | STORE | — | 0x1:8, u_10340:8, 0x202:4 |
| ram:0x10022 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F5_ENTRY([function entry])
F5_B1["B1\nram:0x10000 … ram:0x10006\nops=7"]
F5_B2["B2\nram:0x10007 … ram:0x10008\nops=2"]
F5_B3["B3\nram:0x10009 … ram:0x10009\nops=1"]
F5_B4["B4\nram:0x1000a … ram:0x10018\nops=15"]
F5_B5["B5\nram:0x10019 … ram:0x10022\nops=10"]
F5_ENTRY -->|entry e1| F5_B1
F5_B1 -->|e2 taken / in-slot 0| F5_B4
F5_B1 -->|e3 fallthrough / in-slot 0| F5_B2
F5_B2 -->|e4 taken / in-slot 0| F5_B5
F5_B2 -->|e5 fallthrough / in-slot 0| F5_B3
class F5_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | value:v5[u_10128:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v5[u_10128:4] != 0x1:4 | no |
| e4 | B2 | 0 | B5 | 0 | taken | value:v5[u_10128:4] == 0x2:4 | no |
| e5 | B2 | 1 | B3 | 0 | fallthrough | value:v5[u_10128:4] != 0x2:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F5_V3["V3 SSA output\nu_10110:8"]
F5_V10["V10 SSA output\nu_10210:8"]
F5_V15["V15 SSA output\nu_10230:4"]
F5_V19["V19 SSA output\nu_10260:8"]
F5_V23["V23 SSA output\nu_10310:4"]
F5_V27["V27 SSA output\nu_10348:4"]
F5_V29["V29 local entry\nRCX_this"]
class F5_V29 entryPoint;
F5_V30["V30 constant\n0x0:8\n0x0"]
class F5_V30 constantValue;
F5_V31["V31 constant\n0x1:8\n0x1"]
class F5_V31 constantValue;
F5_V32["V32 constant\n0x8:8\n0x8"]
class F5_V32 constantValue;
F5_V33["V33 constant\n0x1:4\n0x1"]
class F5_V33 constantValue;
F5_V34["V34 constant\n0x1000a:8\n0x1000a"]
class F5_V34 constantValue;
F5_V35["V35 constant\n0x2:4\n0x2"]
class F5_V35 constantValue;
F5_V36["V36 constant\n0x10019:8\n0x10019"]
class F5_V36 constantValue;
F5_V37["V37 constant\n0x20:8\n0x20"]
class F5_V37 constantValue;
F5_V38["V38 constant\n0x10:8\n0x10"]
class F5_V38 constantValue;
F5_V39["V39 constant\n0x28:8\n0x28"]
class F5_V39 constantValue;
F5_V40["V40 constant\n0x101:8\n0x101"]
class F5_V40 constantValue;
F5_V41["V41 constant\n0x24:8\n0x24"]
class F5_V41 constantValue;
F5_V42["V42 constant\n0x202:4\n0x202"]
class F5_V42 constantValue;
F5_O1["O1 INT_ADD\nB1"]
F5_O2["O2 LOAD\nB1"]
class F5_O2 loadStoreOperation;
F5_O3["O3 COPY\nB1"]
F5_O4["O4 INT_ADD\nB1"]
F5_O5["O5 LOAD\nB1"]
class F5_O5 loadStoreOperation;
F5_O6["O6 INT_EQUAL\nB1"]
F5_O7["O7 CBRANCH\nB1"]
F5_O8["O8 INT_EQUAL\nB2"]
F5_O9["O9 CBRANCH\nB2"]
F5_O10["O10 RETURN\nB3"]
F5_O11["O11 INT_ADD\nB4"]
F5_O12["O12 LOAD\nB4"]
class F5_O12 loadStoreOperation;
F5_O13["O13 COPY\nB4"]
F5_O14["O14 INT_ADD\nB4"]
F5_O15["O15 LOAD\nB4"]
class F5_O15 loadStoreOperation;
F5_O16["O16 INT_ADD\nB4"]
F5_O17["O17 LOAD\nB4"]
class F5_O17 loadStoreOperation;
F5_O18["O18 COPY\nB4"]
F5_O19["O19 INT_ADD\nB4"]
F5_O20["O20 LOAD\nB4"]
class F5_O20 loadStoreOperation;
F5_O21["O21 INT_ADD\nB4"]
F5_O22["O22 LOAD\nB4"]
class F5_O22 loadStoreOperation;
F5_O23["O23 INT_ADD\nB4"]
F5_O24["O24 STORE\nB4"]
class F5_O24 loadStoreOperation;
F5_O25["O25 RETURN\nB4"]
F5_O26["O26 INT_ADD\nB5"]
F5_O27["O27 LOAD\nB5"]
class F5_O27 loadStoreOperation;
F5_O28["O28 COPY\nB5"]
F5_O29["O29 INT_ADD\nB5"]
F5_O30["O30 LOAD\nB5"]
class F5_O30 loadStoreOperation;
F5_O31["O31 INT_ADD\nB5"]
F5_O32["O32 LOAD\nB5"]
class F5_O32 loadStoreOperation;
F5_O33["O33 INT_ADD\nB5"]
F5_O34["O34 STORE\nB5"]
class F5_O34 loadStoreOperation;
F5_O35["O35 RETURN\nB5"]
F5_V29 -->|input 0| F5_O1
F5_V30 -->|input 1| F5_O1
F5_V31 -->|input 0| F5_O2
F5_O1 -->|writes u_10100:8 / input 1| F5_O2
F5_O2 -->|writes u_10108:8 / input 0| F5_O3
F5_O3 -->|writes u_10110:8| F5_V3
F5_V29 -->|input 0| F5_O4
F5_V32 -->|input 1| F5_O4
F5_V31 -->|input 0| F5_O5
F5_O4 -->|writes u_10120:8 / input 1| F5_O5
F5_O5 -->|writes u_10128:4 / input 0| F5_O6
F5_V33 -->|input 1| F5_O6
F5_V34 -->|input 0| F5_O7
F5_O6 -->|writes u_10028:1 / input 1| F5_O7
F5_O5 -->|writes u_10128:4 / input 0| F5_O8
F5_V35 -->|input 1| F5_O8
F5_V36 -->|input 0| F5_O9
F5_O8 -->|writes u_10030:1 / input 1| F5_O9
F5_V30 -->|input 0| F5_O10
F5_V29 -->|input 0| F5_O11
F5_V37 -->|input 1| F5_O11
F5_V31 -->|input 0| F5_O12
F5_O11 -->|writes u_10200:8 / input 1| F5_O12
F5_O12 -->|writes u_10208:8 / input 0| F5_O13
F5_O13 -->|writes u_10210:8| F5_V10
F5_V29 -->|input 0| F5_O14
F5_V38 -->|input 1| F5_O14
F5_V31 -->|input 0| F5_O15
F5_O14 -->|writes u_10220:8 / input 1| F5_O15
F5_O15 -->|writes u_10228:8 / input 0| F5_O16
F5_V37 -->|input 1| F5_O16
F5_V31 -->|input 0| F5_O17
F5_O16 -->|writes u_10240:8 / input 1| F5_O17
F5_O17 -->|writes u_10248:4 / input 0| F5_O18
F5_O18 -->|writes u_10230:4| F5_V15
F5_V29 -->|input 0| F5_O19
F5_V39 -->|input 1| F5_O19
F5_V31 -->|input 0| F5_O20
F5_O19 -->|writes u_10238:8 / input 1| F5_O20
F5_O20 -->|writes u_10240:8 / input 0| F5_O21
F5_V37 -->|input 1| F5_O21
F5_V31 -->|input 0| F5_O22
F5_O21 -->|writes u_10258:8 / input 1| F5_O22
F5_O22 -->|writes u_10260:8| F5_V19
F5_V29 -->|input 0| F5_O23
F5_V37 -->|input 1| F5_O23
F5_V31 -->|input 0| F5_O24
F5_O23 -->|writes u_10240:8 / input 1| F5_O24
F5_V40 -->|input 2| F5_O24
F5_V30 -->|input 0| F5_O25
F5_V29 -->|input 0| F5_O26
F5_V41 -->|input 1| F5_O26
F5_V31 -->|input 0| F5_O27
F5_O26 -->|writes u_10300:8 / input 1| F5_O27
F5_O27 -->|writes u_10308:4 / input 0| F5_O28
F5_O28 -->|writes u_10310:4| F5_V23
F5_V29 -->|input 0| F5_O29
F5_V38 -->|input 1| F5_O29
F5_V31 -->|input 0| F5_O30
F5_O29 -->|writes u_10320:8 / input 1| F5_O30
F5_O30 -->|writes u_10328:8 / input 0| F5_O31
F5_V37 -->|input 1| F5_O31
F5_V31 -->|input 0| F5_O32
F5_O31 -->|writes u_10340:8 / input 1| F5_O32
F5_O32 -->|writes u_10348:4| F5_V27
F5_V29 -->|input 0| F5_O33
F5_V41 -->|input 1| F5_O33
F5_V31 -->|input 0| F5_O34
F5_O33 -->|writes u_10340:8 / input 1| F5_O34
F5_V42 -->|input 2| F5_O34
F5_V30 -->|input 0| F5_O35
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x10000 + 0 | INT_ADD | V29, V30 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x10001 + 0 | LOAD | V31, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x10002 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x10003 + 0 | INT_ADD | V29, V32 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x10004 + 0 | LOAD | V31, V4 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x10005 + 0 | INT_EQUAL | V5, V33 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x10006 + 0 | CBRANCH | V34, V6 | — | true | exact under CFG |
| O8 | B2 | ram:0x10007 + 0 | INT_EQUAL | V5, V35 | V7 | (true && value:v5[u_10128:4] != 0x1:4) | exact under CFG |
| O9 | B2 | ram:0x10008 + 0 | CBRANCH | V36, V7 | — | (true && value:v5[u_10128:4] != 0x1:4) | exact under CFG |
| O10 | B3 | ram:0x10009 + 0 | RETURN | V30 | — | ((true && value:v5[u_10128:4] != 0x1:4) && value:v5[u_10128:4] != 0x2:4) | exact under CFG |
| O11 | B4 | ram:0x1000a + 0 | INT_ADD | V29, V37 | V8 | (true && value:v5[u_10128:4] == 0x1:4) | exact under CFG |
| O12 | B4 | ram:0x1000b + 0 | LOAD | V31, V8 | V9 | (true && value:v5[u_10128:4] == 0x1:4) | exact under CFG |
| O13 | B4 | ram:0x1000c + 0 | COPY | V9 | V10 | (true && value:v5[u_10128:4] == 0x1:4) | exact under CFG |
| O14 | B4 | ram:0x1000d + 0 | INT_ADD | V29, V38 | V11 | (true && value:v5[u_10128:4] == 0x1:4) | exact under CFG |
| O15 | B4 | ram:0x1000e + 0 | LOAD | V31, V11 | V12 | (true && value:v5[u_10128:4] == 0x1:4) | exact under CFG |
| O16 | B4 | ram:0x1000f + 0 | INT_ADD | V12, V37 | V13 | (true && value:v5[u_10128:4] == 0x1:4) | exact under CFG |
| O17 | B4 | ram:0x10010 + 0 | LOAD | V31, V13 | V14 | (true && value:v5[u_10128:4] == 0x1:4) | exact under CFG |
| O18 | B4 | ram:0x10011 + 0 | COPY | V14 | V15 | (true && value:v5[u_10128:4] == 0x1:4) | exact under CFG |
| O19 | B4 | ram:0x10012 + 0 | INT_ADD | V29, V39 | V16 | (true && value:v5[u_10128:4] == 0x1:4) | exact under CFG |
| O20 | B4 | ram:0x10013 + 0 | LOAD | V31, V16 | V17 | (true && value:v5[u_10128:4] == 0x1:4) | exact under CFG |
| O21 | B4 | ram:0x10014 + 0 | INT_ADD | V17, V37 | V18 | (true && value:v5[u_10128:4] == 0x1:4) | exact under CFG |
| O22 | B4 | ram:0x10015 + 0 | LOAD | V31, V18 | V19 | (true && value:v5[u_10128:4] == 0x1:4) | exact under CFG |
| O23 | B4 | ram:0x10016 + 0 | INT_ADD | V29, V37 | V20 | (true && value:v5[u_10128:4] == 0x1:4) | exact under CFG |
| O24 | B4 | ram:0x10017 + 0 | STORE | V31, V20, V40 | — | (true && value:v5[u_10128:4] == 0x1:4) | exact under CFG |
| O25 | B4 | ram:0x10018 + 0 | RETURN | V30 | — | (true && value:v5[u_10128:4] == 0x1:4) | exact under CFG |
| O26 | B5 | ram:0x10019 + 0 | INT_ADD | V29, V41 | V21 | ((true && value:v5[u_10128:4] != 0x1:4) && value:v5[u_10128:4] == 0x2:4) | exact under CFG |
| O27 | B5 | ram:0x1001a + 0 | LOAD | V31, V21 | V22 | ((true && value:v5[u_10128:4] != 0x1:4) && value:v5[u_10128:4] == 0x2:4) | exact under CFG |
| O28 | B5 | ram:0x1001b + 0 | COPY | V22 | V23 | ((true && value:v5[u_10128:4] != 0x1:4) && value:v5[u_10128:4] == 0x2:4) | exact under CFG |
| O29 | B5 | ram:0x1001c + 0 | INT_ADD | V29, V38 | V24 | ((true && value:v5[u_10128:4] != 0x1:4) && value:v5[u_10128:4] == 0x2:4) | exact under CFG |
| O30 | B5 | ram:0x1001d + 0 | LOAD | V31, V24 | V25 | ((true && value:v5[u_10128:4] != 0x1:4) && value:v5[u_10128:4] == 0x2:4) | exact under CFG |
| O31 | B5 | ram:0x1001e + 0 | INT_ADD | V25, V37 | V26 | ((true && value:v5[u_10128:4] != 0x1:4) && value:v5[u_10128:4] == 0x2:4) | exact under CFG |
| O32 | B5 | ram:0x1001f + 0 | LOAD | V31, V26 | V27 | ((true && value:v5[u_10128:4] != 0x1:4) && value:v5[u_10128:4] == 0x2:4) | exact under CFG |
| O33 | B5 | ram:0x10020 + 0 | INT_ADD | V29, V41 | V28 | ((true && value:v5[u_10128:4] != 0x1:4) && value:v5[u_10128:4] == 0x2:4) | exact under CFG |
| O34 | B5 | ram:0x10021 + 0 | STORE | V31, V28, V42 | — | ((true && value:v5[u_10128:4] != 0x1:4) && value:v5[u_10128:4] == 0x2:4) | exact under CFG |
| O35 | B5 | ram:0x10022 + 0 | RETURN | V30 | — | ((true && value:v5[u_10128:4] != 0x1:4) && value:v5[u_10128:4] == 0x2:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_10100:8 | O1 | — |  | yes |
| V2 | SSA output | u_10108:8 | O2 | — |  | yes |
| V3 | SSA output | u_10110:8 | O3 | — |  | yes |
| V4 | SSA output | u_10120:8 | O4 | — |  | yes |
| V5 | SSA output | u_10128:4 | O5 | — |  | yes |
| V6 | SSA output | u_10028:1 | O6 | — |  | yes |
| V7 | SSA output | u_10030:1 | O8 | — |  | yes |
| V8 | SSA output | u_10200:8 | O11 | — |  | yes |
| V9 | SSA output | u_10208:8 | O12 | — |  | yes |
| V10 | SSA output | u_10210:8 | O13 | — |  | yes |
| V11 | SSA output | u_10220:8 | O14 | — |  | yes |
| V12 | SSA output | u_10228:8 | O15 | — |  | yes |
| V13 | SSA output | u_10240:8 | O16 | — |  | yes |
| V14 | SSA output | u_10248:4 | O17 | — |  | yes |
| V15 | SSA output | u_10230:4 | O18 | — |  | yes |
| V16 | SSA output | u_10238:8 | O19 | — |  | yes |
| V17 | SSA output | u_10240:8 | O20 | — |  | yes |
| V18 | SSA output | u_10258:8 | O21 | — |  | yes |
| V19 | SSA output | u_10260:8 | O22 | — |  | yes |
| V20 | SSA output | u_10240:8 | O23 | — |  | yes |
| V21 | SSA output | u_10300:8 | O26 | — |  | yes |
| V22 | SSA output | u_10308:4 | O27 | — |  | yes |
| V23 | SSA output | u_10310:4 | O28 | — |  | yes |
| V24 | SSA output | u_10320:8 | O29 | — |  | yes |
| V25 | SSA output | u_10328:8 | O30 | — |  | yes |
| V26 | SSA output | u_10340:8 | O31 | — |  | yes |
| V27 | SSA output | u_10348:4 | O32 | — |  | yes |
| V28 | SSA output | u_10340:8 | O33 | — |  | yes |
| V29 | local entry | RCX_this | — | — |  | yes |
| V30 | constant | 0x0:8 | — | 0x0 |  | yes |
| V31 | constant | 0x1:8 | — | 0x1 |  | yes |
| V32 | constant | 0x8:8 | — | 0x8 |  | yes |
| V33 | constant | 0x1:4 | — | 0x1 |  | yes |
| V34 | constant | 0x1000a:8 | — | 0x1000a |  | yes |
| V35 | constant | 0x2:4 | — | 0x2 |  | yes |
| V36 | constant | 0x10019:8 | — | 0x10019 |  | yes |
| V37 | constant | 0x20:8 | — | 0x20 |  | yes |
| V38 | constant | 0x10:8 | — | 0x10 |  | yes |
| V39 | constant | 0x28:8 | — | 0x28 |  | yes |
| V40 | constant | 0x101:8 | — | 0x101 |  | yes |
| V41 | constant | 0x24:8 | — | 0x24 |  | yes |
| V42 | constant | 0x202:4 | — | 0x202 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_this (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V29 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_10100:8 |
| RCX_this (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_10108:8 |
| RCX_this (register offset 0x8, 8 bytes) | O4 INT_ADD input[0] | V29 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O5 LOAD input[1] | V4 | u_10120:8 |
| RCX_this (register offset 0x8, 8 bytes) | O6 INT_EQUAL input[0] | V5 | u_10128:4 |
| RCX_this (register offset 0x8, 8 bytes) | O7 CBRANCH input[1] | V6 | u_10028:1 |
| RCX_this (register offset 0x8, 8 bytes) | O8 INT_EQUAL input[0] | V5 | u_10128:4 |
| RCX_this (register offset 0x8, 8 bytes) | O9 CBRANCH input[1] | V7 | u_10030:1 |
| RCX_this (register offset 0x8, 8 bytes) | O11 INT_ADD input[0] | V29 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O12 LOAD input[1] | V8 | u_10200:8 |
| RCX_this (register offset 0x8, 8 bytes) | O13 COPY input[0] | V9 | u_10208:8 |
| RCX_this (register offset 0x8, 8 bytes) | O14 INT_ADD input[0] | V29 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O15 LOAD input[1] | V11 | u_10220:8 |
| RCX_this (register offset 0x8, 8 bytes) | O16 INT_ADD input[0] | V12 | u_10228:8 |
| RCX_this (register offset 0x8, 8 bytes) | O17 LOAD input[1] | V13 | u_10240:8 |
| RCX_this (register offset 0x8, 8 bytes) | O18 COPY input[0] | V14 | u_10248:4 |
| RCX_this (register offset 0x8, 8 bytes) | O19 INT_ADD input[0] | V29 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O20 LOAD input[1] | V16 | u_10238:8 |
| RCX_this (register offset 0x8, 8 bytes) | O21 INT_ADD input[0] | V17 | u_10240:8 |
| RCX_this (register offset 0x8, 8 bytes) | O22 LOAD input[1] | V18 | u_10258:8 |
| RCX_this (register offset 0x8, 8 bytes) | O23 INT_ADD input[0] | V29 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O24 STORE input[1] | V20 | u_10240:8 |
| RCX_this (register offset 0x8, 8 bytes) | O26 INT_ADD input[0] | V29 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O27 LOAD input[1] | V21 | u_10300:8 |
| RCX_this (register offset 0x8, 8 bytes) | O28 COPY input[0] | V22 | u_10308:4 |
| RCX_this (register offset 0x8, 8 bytes) | O29 INT_ADD input[0] | V29 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O30 LOAD input[1] | V24 | u_10320:8 |
| RCX_this (register offset 0x8, 8 bytes) | O31 INT_ADD input[0] | V25 | u_10328:8 |
| RCX_this (register offset 0x8, 8 bytes) | O32 LOAD input[1] | V26 | u_10340:8 |
| RCX_this (register offset 0x8, 8 bytes) | O33 INT_ADD input[0] | V29 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O34 STORE input[1] | V28 | u_10340:8 |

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
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |
| M2 | O5 | LOAD | V4 | V5 | 4 | M1 | no |
| M3 | O12 | LOAD | V8 | V9 | 8 | M2 | no |
| M4 | O15 | LOAD | V11 | V12 | 8 | M3 | no |
| M5 | O17 | LOAD | V13 | V14 | 4 | M4 | no |
| M6 | O20 | LOAD | V16 | V17 | 8 | M5 | no |
| M7 | O22 | LOAD | V18 | V19 | 8 | M6 | no |
| M8 | O24 | STORE | V20 | V40 | 8 | M7 | no |
| M9 | O27 | LOAD | V21 | V22 | 4 | M8 | no |
| M10 | O30 | LOAD | V24 | V25 | 8 | M9 | no |
| M11 | O32 | LOAD | V26 | V27 | 4 | M10 | no |
| M12 | O34 | STORE | V28 | V42 | 4 | M11 | no |

## Function entity_nested_writer

Entry: ram:0x15000; local graph revision: 7; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void nested_writer(Parent *p) {
    write p->field_0x10->field_0x20;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x15000 | 0 | INT_ADD | u_15100:8 | RCX_this, 0x10:8 |
| ram:0x15001 | 0 | LOAD | u_15108:8 | 0x1:8, u_15100:8 |
| ram:0x15002 | 0 | INT_ADD | u_15120:8 | u_15108:8, 0x20:8 |
| ram:0x15003 | 0 | STORE | — | 0x1:8, u_15120:8, 0x55:4 |
| ram:0x15004 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F6_ENTRY([function entry])
F6_B1["B1\nram:0x15000 … ram:0x15004\nops=5"]
F6_ENTRY -->|entry e1| F6_B1
class F6_ENTRY entryPoint;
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
F6_V4["V4 local entry\nRCX_this"]
class F6_V4 entryPoint;
F6_V5["V5 constant\n0x10:8\n0x10"]
class F6_V5 constantValue;
F6_V6["V6 constant\n0x1:8\n0x1"]
class F6_V6 constantValue;
F6_V7["V7 constant\n0x20:8\n0x20"]
class F6_V7 constantValue;
F6_V8["V8 constant\n0x55:4\n0x55"]
class F6_V8 constantValue;
F6_V9["V9 constant\n0x0:8\n0x0"]
class F6_V9 constantValue;
F6_O1["O1 INT_ADD\nB1"]
F6_O2["O2 LOAD\nB1"]
class F6_O2 loadStoreOperation;
F6_O3["O3 INT_ADD\nB1"]
F6_O4["O4 STORE\nB1"]
class F6_O4 loadStoreOperation;
F6_O5["O5 RETURN\nB1"]
F6_V4 -->|input 0| F6_O1
F6_V5 -->|input 1| F6_O1
F6_V6 -->|input 0| F6_O2
F6_O1 -->|writes u_15100:8 / input 1| F6_O2
F6_O2 -->|writes u_15108:8 / input 0| F6_O3
F6_V7 -->|input 1| F6_O3
F6_V6 -->|input 0| F6_O4
F6_O3 -->|writes u_15120:8 / input 1| F6_O4
F6_V8 -->|input 2| F6_O4
F6_V9 -->|input 0| F6_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x15000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x15001 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x15002 + 0 | INT_ADD | V2, V7 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x15003 + 0 | STORE | V6, V3, V8 | — | true | exact under CFG |
| O5 | B1 | ram:0x15004 + 0 | RETURN | V9 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_15100:8 | O1 | — |  | yes |
| V2 | SSA output | u_15108:8 | O2 | — |  | yes |
| V3 | SSA output | u_15120:8 | O3 | — |  | yes |
| V4 | local entry | RCX_this | — | — |  | yes |
| V5 | constant | 0x10:8 | — | 0x10 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x20:8 | — | 0x20 |  | yes |
| V8 | constant | 0x55:4 | — | 0x55 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_this (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_15100:8 |
| RCX_this (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V2 | u_15108:8 |
| RCX_this (register offset 0x8, 8 bytes) | O4 STORE input[1] | V3 | u_15120:8 |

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
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |
| M2 | O4 | STORE | V3 | V8 | 4 | M1 | no |

## Function actor_access_X

Entry: ram:0x20000; local graph revision: 8; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void actor_access_X(Actor *p) {
    read p->id;
    switch (p->type) {
        case 10:
            read ((Player *)p)->player_value;
            read p->field_0x10->field_0x24;
            break;
        case 11:
            read ((NPC *)p)->npc_value;
            write p->field_0x10->field_0x24;
            break;
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x20000 | 0 | INT_ADD | u_20100:8 | RCX_this, 0x0:8 |
| ram:0x20001 | 0 | LOAD | u_20108:8 | 0x1:8, u_20100:8 |
| ram:0x20002 | 0 | COPY | u_20110:8 | u_20108:8 |
| ram:0x20003 | 0 | INT_ADD | u_20120:8 | RCX_this, 0x8:8 |
| ram:0x20004 | 0 | LOAD | u_20128:4 | 0x1:8, u_20120:8 |
| ram:0x20005 | 0 | INT_EQUAL | u_20028:1 | u_20128:4, 0xa:4 |
| ram:0x20006 | 0 | CBRANCH | — | 0x2000a:8, u_20028:1 |
| ram:0x20007 | 0 | INT_EQUAL | u_20030:1 | u_20128:4, 0xb:4 |
| ram:0x20008 | 0 | CBRANCH | — | 0x20015:8, u_20030:1 |
| ram:0x20009 | 0 | RETURN | — | 0x0:8 |
| ram:0x2000a | 0 | INT_ADD | u_20200:8 | RCX_this, 0x30:8 |
| ram:0x2000b | 0 | LOAD | u_20208:8 | 0x1:8, u_20200:8 |
| ram:0x2000c | 0 | COPY | u_20210:8 | u_20208:8 |
| ram:0x2000d | 0 | INT_ADD | u_20220:8 | RCX_this, 0x10:8 |
| ram:0x2000e | 0 | LOAD | u_20228:8 | 0x1:8, u_20220:8 |
| ram:0x2000f | 0 | INT_ADD | u_20240:8 | u_20228:8, 0x24:8 |
| ram:0x20010 | 0 | LOAD | u_20248:4 | 0x1:8, u_20240:8 |
| ram:0x20011 | 0 | COPY | u_20230:4 | u_20248:4 |
| ram:0x20012 | 0 | INT_ADD | u_20250:8 | RCX_this, 0x30:8 |
| ram:0x20013 | 0 | STORE | — | 0x1:8, u_20250:8, 0x303:8 |
| ram:0x20014 | 0 | RETURN | — | 0x0:8 |
| ram:0x20015 | 0 | INT_ADD | u_20300:8 | RCX_this, 0x34:8 |
| ram:0x20016 | 0 | LOAD | u_20308:4 | 0x1:8, u_20300:8 |
| ram:0x20017 | 0 | COPY | u_20310:4 | u_20308:4 |
| ram:0x20018 | 0 | INT_ADD | u_20320:8 | RCX_this, 0x10:8 |
| ram:0x20019 | 0 | LOAD | u_20328:8 | 0x1:8, u_20320:8 |
| ram:0x2001a | 0 | INT_ADD | u_20340:8 | u_20328:8, 0x24:8 |
| ram:0x2001b | 0 | LOAD | u_20348:4 | 0x1:8, u_20340:8 |
| ram:0x2001c | 0 | INT_ADD | u_20350:8 | RCX_this, 0x34:8 |
| ram:0x2001d | 0 | STORE | — | 0x1:8, u_20350:8, 0x404:4 |
| ram:0x2001e | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F7_ENTRY([function entry])
F7_B1["B1\nram:0x20000 … ram:0x20006\nops=7"]
F7_B2["B2\nram:0x20007 … ram:0x20008\nops=2"]
F7_B3["B3\nram:0x20009 … ram:0x20009\nops=1"]
F7_B4["B4\nram:0x2000a … ram:0x20014\nops=11"]
F7_B5["B5\nram:0x20015 … ram:0x2001e\nops=10"]
F7_ENTRY -->|entry e1| F7_B1
F7_B1 -->|e2 taken / in-slot 0| F7_B4
F7_B1 -->|e3 fallthrough / in-slot 0| F7_B2
F7_B2 -->|e4 taken / in-slot 0| F7_B5
F7_B2 -->|e5 fallthrough / in-slot 0| F7_B3
class F7_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | value:v5[u_20128:4] == 0xa:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v5[u_20128:4] != 0xa:4 | no |
| e4 | B2 | 0 | B5 | 0 | taken | value:v5[u_20128:4] == 0xb:4 | no |
| e5 | B2 | 1 | B3 | 0 | fallthrough | value:v5[u_20128:4] != 0xb:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F7_V3["V3 SSA output\nu_20110:8"]
F7_V10["V10 SSA output\nu_20210:8"]
F7_V15["V15 SSA output\nu_20230:4"]
F7_V19["V19 SSA output\nu_20310:4"]
F7_V23["V23 SSA output\nu_20348:4"]
F7_V25["V25 local entry\nRCX_this"]
class F7_V25 entryPoint;
F7_V26["V26 constant\n0x0:8\n0x0"]
class F7_V26 constantValue;
F7_V27["V27 constant\n0x1:8\n0x1"]
class F7_V27 constantValue;
F7_V28["V28 constant\n0x8:8\n0x8"]
class F7_V28 constantValue;
F7_V29["V29 constant\n0xa:4\n0xa"]
class F7_V29 constantValue;
F7_V30["V30 constant\n0x2000a:8\n0x2000a"]
class F7_V30 constantValue;
F7_V31["V31 constant\n0xb:4\n0xb"]
class F7_V31 constantValue;
F7_V32["V32 constant\n0x20015:8\n0x20015"]
class F7_V32 constantValue;
F7_V33["V33 constant\n0x30:8\n0x30"]
class F7_V33 constantValue;
F7_V34["V34 constant\n0x10:8\n0x10"]
class F7_V34 constantValue;
F7_V35["V35 constant\n0x24:8\n0x24"]
class F7_V35 constantValue;
F7_V36["V36 constant\n0x303:8\n0x303"]
class F7_V36 constantValue;
F7_V37["V37 constant\n0x34:8\n0x34"]
class F7_V37 constantValue;
F7_V38["V38 constant\n0x404:4\n0x404"]
class F7_V38 constantValue;
F7_O1["O1 INT_ADD\nB1"]
F7_O2["O2 LOAD\nB1"]
class F7_O2 loadStoreOperation;
F7_O3["O3 COPY\nB1"]
F7_O4["O4 INT_ADD\nB1"]
F7_O5["O5 LOAD\nB1"]
class F7_O5 loadStoreOperation;
F7_O6["O6 INT_EQUAL\nB1"]
F7_O7["O7 CBRANCH\nB1"]
F7_O8["O8 INT_EQUAL\nB2"]
F7_O9["O9 CBRANCH\nB2"]
F7_O10["O10 RETURN\nB3"]
F7_O11["O11 INT_ADD\nB4"]
F7_O12["O12 LOAD\nB4"]
class F7_O12 loadStoreOperation;
F7_O13["O13 COPY\nB4"]
F7_O14["O14 INT_ADD\nB4"]
F7_O15["O15 LOAD\nB4"]
class F7_O15 loadStoreOperation;
F7_O16["O16 INT_ADD\nB4"]
F7_O17["O17 LOAD\nB4"]
class F7_O17 loadStoreOperation;
F7_O18["O18 COPY\nB4"]
F7_O19["O19 INT_ADD\nB4"]
F7_O20["O20 STORE\nB4"]
class F7_O20 loadStoreOperation;
F7_O21["O21 RETURN\nB4"]
F7_O22["O22 INT_ADD\nB5"]
F7_O23["O23 LOAD\nB5"]
class F7_O23 loadStoreOperation;
F7_O24["O24 COPY\nB5"]
F7_O25["O25 INT_ADD\nB5"]
F7_O26["O26 LOAD\nB5"]
class F7_O26 loadStoreOperation;
F7_O27["O27 INT_ADD\nB5"]
F7_O28["O28 LOAD\nB5"]
class F7_O28 loadStoreOperation;
F7_O29["O29 INT_ADD\nB5"]
F7_O30["O30 STORE\nB5"]
class F7_O30 loadStoreOperation;
F7_O31["O31 RETURN\nB5"]
F7_V25 -->|input 0| F7_O1
F7_V26 -->|input 1| F7_O1
F7_V27 -->|input 0| F7_O2
F7_O1 -->|writes u_20100:8 / input 1| F7_O2
F7_O2 -->|writes u_20108:8 / input 0| F7_O3
F7_O3 -->|writes u_20110:8| F7_V3
F7_V25 -->|input 0| F7_O4
F7_V28 -->|input 1| F7_O4
F7_V27 -->|input 0| F7_O5
F7_O4 -->|writes u_20120:8 / input 1| F7_O5
F7_O5 -->|writes u_20128:4 / input 0| F7_O6
F7_V29 -->|input 1| F7_O6
F7_V30 -->|input 0| F7_O7
F7_O6 -->|writes u_20028:1 / input 1| F7_O7
F7_O5 -->|writes u_20128:4 / input 0| F7_O8
F7_V31 -->|input 1| F7_O8
F7_V32 -->|input 0| F7_O9
F7_O8 -->|writes u_20030:1 / input 1| F7_O9
F7_V26 -->|input 0| F7_O10
F7_V25 -->|input 0| F7_O11
F7_V33 -->|input 1| F7_O11
F7_V27 -->|input 0| F7_O12
F7_O11 -->|writes u_20200:8 / input 1| F7_O12
F7_O12 -->|writes u_20208:8 / input 0| F7_O13
F7_O13 -->|writes u_20210:8| F7_V10
F7_V25 -->|input 0| F7_O14
F7_V34 -->|input 1| F7_O14
F7_V27 -->|input 0| F7_O15
F7_O14 -->|writes u_20220:8 / input 1| F7_O15
F7_O15 -->|writes u_20228:8 / input 0| F7_O16
F7_V35 -->|input 1| F7_O16
F7_V27 -->|input 0| F7_O17
F7_O16 -->|writes u_20240:8 / input 1| F7_O17
F7_O17 -->|writes u_20248:4 / input 0| F7_O18
F7_O18 -->|writes u_20230:4| F7_V15
F7_V25 -->|input 0| F7_O19
F7_V33 -->|input 1| F7_O19
F7_V27 -->|input 0| F7_O20
F7_O19 -->|writes u_20250:8 / input 1| F7_O20
F7_V36 -->|input 2| F7_O20
F7_V26 -->|input 0| F7_O21
F7_V25 -->|input 0| F7_O22
F7_V37 -->|input 1| F7_O22
F7_V27 -->|input 0| F7_O23
F7_O22 -->|writes u_20300:8 / input 1| F7_O23
F7_O23 -->|writes u_20308:4 / input 0| F7_O24
F7_O24 -->|writes u_20310:4| F7_V19
F7_V25 -->|input 0| F7_O25
F7_V34 -->|input 1| F7_O25
F7_V27 -->|input 0| F7_O26
F7_O25 -->|writes u_20320:8 / input 1| F7_O26
F7_O26 -->|writes u_20328:8 / input 0| F7_O27
F7_V35 -->|input 1| F7_O27
F7_V27 -->|input 0| F7_O28
F7_O27 -->|writes u_20340:8 / input 1| F7_O28
F7_O28 -->|writes u_20348:4| F7_V23
F7_V25 -->|input 0| F7_O29
F7_V37 -->|input 1| F7_O29
F7_V27 -->|input 0| F7_O30
F7_O29 -->|writes u_20350:8 / input 1| F7_O30
F7_V38 -->|input 2| F7_O30
F7_V26 -->|input 0| F7_O31
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x20000 + 0 | INT_ADD | V25, V26 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x20001 + 0 | LOAD | V27, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x20002 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x20003 + 0 | INT_ADD | V25, V28 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x20004 + 0 | LOAD | V27, V4 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x20005 + 0 | INT_EQUAL | V5, V29 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x20006 + 0 | CBRANCH | V30, V6 | — | true | exact under CFG |
| O8 | B2 | ram:0x20007 + 0 | INT_EQUAL | V5, V31 | V7 | (true && value:v5[u_20128:4] != 0xa:4) | exact under CFG |
| O9 | B2 | ram:0x20008 + 0 | CBRANCH | V32, V7 | — | (true && value:v5[u_20128:4] != 0xa:4) | exact under CFG |
| O10 | B3 | ram:0x20009 + 0 | RETURN | V26 | — | ((true && value:v5[u_20128:4] != 0xa:4) && value:v5[u_20128:4] != 0xb:4) | exact under CFG |
| O11 | B4 | ram:0x2000a + 0 | INT_ADD | V25, V33 | V8 | (true && value:v5[u_20128:4] == 0xa:4) | exact under CFG |
| O12 | B4 | ram:0x2000b + 0 | LOAD | V27, V8 | V9 | (true && value:v5[u_20128:4] == 0xa:4) | exact under CFG |
| O13 | B4 | ram:0x2000c + 0 | COPY | V9 | V10 | (true && value:v5[u_20128:4] == 0xa:4) | exact under CFG |
| O14 | B4 | ram:0x2000d + 0 | INT_ADD | V25, V34 | V11 | (true && value:v5[u_20128:4] == 0xa:4) | exact under CFG |
| O15 | B4 | ram:0x2000e + 0 | LOAD | V27, V11 | V12 | (true && value:v5[u_20128:4] == 0xa:4) | exact under CFG |
| O16 | B4 | ram:0x2000f + 0 | INT_ADD | V12, V35 | V13 | (true && value:v5[u_20128:4] == 0xa:4) | exact under CFG |
| O17 | B4 | ram:0x20010 + 0 | LOAD | V27, V13 | V14 | (true && value:v5[u_20128:4] == 0xa:4) | exact under CFG |
| O18 | B4 | ram:0x20011 + 0 | COPY | V14 | V15 | (true && value:v5[u_20128:4] == 0xa:4) | exact under CFG |
| O19 | B4 | ram:0x20012 + 0 | INT_ADD | V25, V33 | V16 | (true && value:v5[u_20128:4] == 0xa:4) | exact under CFG |
| O20 | B4 | ram:0x20013 + 0 | STORE | V27, V16, V36 | — | (true && value:v5[u_20128:4] == 0xa:4) | exact under CFG |
| O21 | B4 | ram:0x20014 + 0 | RETURN | V26 | — | (true && value:v5[u_20128:4] == 0xa:4) | exact under CFG |
| O22 | B5 | ram:0x20015 + 0 | INT_ADD | V25, V37 | V17 | ((true && value:v5[u_20128:4] != 0xa:4) && value:v5[u_20128:4] == 0xb:4) | exact under CFG |
| O23 | B5 | ram:0x20016 + 0 | LOAD | V27, V17 | V18 | ((true && value:v5[u_20128:4] != 0xa:4) && value:v5[u_20128:4] == 0xb:4) | exact under CFG |
| O24 | B5 | ram:0x20017 + 0 | COPY | V18 | V19 | ((true && value:v5[u_20128:4] != 0xa:4) && value:v5[u_20128:4] == 0xb:4) | exact under CFG |
| O25 | B5 | ram:0x20018 + 0 | INT_ADD | V25, V34 | V20 | ((true && value:v5[u_20128:4] != 0xa:4) && value:v5[u_20128:4] == 0xb:4) | exact under CFG |
| O26 | B5 | ram:0x20019 + 0 | LOAD | V27, V20 | V21 | ((true && value:v5[u_20128:4] != 0xa:4) && value:v5[u_20128:4] == 0xb:4) | exact under CFG |
| O27 | B5 | ram:0x2001a + 0 | INT_ADD | V21, V35 | V22 | ((true && value:v5[u_20128:4] != 0xa:4) && value:v5[u_20128:4] == 0xb:4) | exact under CFG |
| O28 | B5 | ram:0x2001b + 0 | LOAD | V27, V22 | V23 | ((true && value:v5[u_20128:4] != 0xa:4) && value:v5[u_20128:4] == 0xb:4) | exact under CFG |
| O29 | B5 | ram:0x2001c + 0 | INT_ADD | V25, V37 | V24 | ((true && value:v5[u_20128:4] != 0xa:4) && value:v5[u_20128:4] == 0xb:4) | exact under CFG |
| O30 | B5 | ram:0x2001d + 0 | STORE | V27, V24, V38 | — | ((true && value:v5[u_20128:4] != 0xa:4) && value:v5[u_20128:4] == 0xb:4) | exact under CFG |
| O31 | B5 | ram:0x2001e + 0 | RETURN | V26 | — | ((true && value:v5[u_20128:4] != 0xa:4) && value:v5[u_20128:4] == 0xb:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_20100:8 | O1 | — |  | yes |
| V2 | SSA output | u_20108:8 | O2 | — |  | yes |
| V3 | SSA output | u_20110:8 | O3 | — |  | yes |
| V4 | SSA output | u_20120:8 | O4 | — |  | yes |
| V5 | SSA output | u_20128:4 | O5 | — |  | yes |
| V6 | SSA output | u_20028:1 | O6 | — |  | yes |
| V7 | SSA output | u_20030:1 | O8 | — |  | yes |
| V8 | SSA output | u_20200:8 | O11 | — |  | yes |
| V9 | SSA output | u_20208:8 | O12 | — |  | yes |
| V10 | SSA output | u_20210:8 | O13 | — |  | yes |
| V11 | SSA output | u_20220:8 | O14 | — |  | yes |
| V12 | SSA output | u_20228:8 | O15 | — |  | yes |
| V13 | SSA output | u_20240:8 | O16 | — |  | yes |
| V14 | SSA output | u_20248:4 | O17 | — |  | yes |
| V15 | SSA output | u_20230:4 | O18 | — |  | yes |
| V16 | SSA output | u_20250:8 | O19 | — |  | yes |
| V17 | SSA output | u_20300:8 | O22 | — |  | yes |
| V18 | SSA output | u_20308:4 | O23 | — |  | yes |
| V19 | SSA output | u_20310:4 | O24 | — |  | yes |
| V20 | SSA output | u_20320:8 | O25 | — |  | yes |
| V21 | SSA output | u_20328:8 | O26 | — |  | yes |
| V22 | SSA output | u_20340:8 | O27 | — |  | yes |
| V23 | SSA output | u_20348:4 | O28 | — |  | yes |
| V24 | SSA output | u_20350:8 | O29 | — |  | yes |
| V25 | local entry | RCX_this | — | — |  | yes |
| V26 | constant | 0x0:8 | — | 0x0 |  | yes |
| V27 | constant | 0x1:8 | — | 0x1 |  | yes |
| V28 | constant | 0x8:8 | — | 0x8 |  | yes |
| V29 | constant | 0xa:4 | — | 0xa |  | yes |
| V30 | constant | 0x2000a:8 | — | 0x2000a |  | yes |
| V31 | constant | 0xb:4 | — | 0xb |  | yes |
| V32 | constant | 0x20015:8 | — | 0x20015 |  | yes |
| V33 | constant | 0x30:8 | — | 0x30 |  | yes |
| V34 | constant | 0x10:8 | — | 0x10 |  | yes |
| V35 | constant | 0x24:8 | — | 0x24 |  | yes |
| V36 | constant | 0x303:8 | — | 0x303 |  | yes |
| V37 | constant | 0x34:8 | — | 0x34 |  | yes |
| V38 | constant | 0x404:4 | — | 0x404 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_this (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V25 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_20100:8 |
| RCX_this (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_20108:8 |
| RCX_this (register offset 0x8, 8 bytes) | O4 INT_ADD input[0] | V25 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O5 LOAD input[1] | V4 | u_20120:8 |
| RCX_this (register offset 0x8, 8 bytes) | O6 INT_EQUAL input[0] | V5 | u_20128:4 |
| RCX_this (register offset 0x8, 8 bytes) | O7 CBRANCH input[1] | V6 | u_20028:1 |
| RCX_this (register offset 0x8, 8 bytes) | O8 INT_EQUAL input[0] | V5 | u_20128:4 |
| RCX_this (register offset 0x8, 8 bytes) | O9 CBRANCH input[1] | V7 | u_20030:1 |
| RCX_this (register offset 0x8, 8 bytes) | O11 INT_ADD input[0] | V25 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O12 LOAD input[1] | V8 | u_20200:8 |
| RCX_this (register offset 0x8, 8 bytes) | O13 COPY input[0] | V9 | u_20208:8 |
| RCX_this (register offset 0x8, 8 bytes) | O14 INT_ADD input[0] | V25 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O15 LOAD input[1] | V11 | u_20220:8 |
| RCX_this (register offset 0x8, 8 bytes) | O16 INT_ADD input[0] | V12 | u_20228:8 |
| RCX_this (register offset 0x8, 8 bytes) | O17 LOAD input[1] | V13 | u_20240:8 |
| RCX_this (register offset 0x8, 8 bytes) | O18 COPY input[0] | V14 | u_20248:4 |
| RCX_this (register offset 0x8, 8 bytes) | O19 INT_ADD input[0] | V25 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O20 STORE input[1] | V16 | u_20250:8 |
| RCX_this (register offset 0x8, 8 bytes) | O22 INT_ADD input[0] | V25 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O23 LOAD input[1] | V17 | u_20300:8 |
| RCX_this (register offset 0x8, 8 bytes) | O24 COPY input[0] | V18 | u_20308:4 |
| RCX_this (register offset 0x8, 8 bytes) | O25 INT_ADD input[0] | V25 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O26 LOAD input[1] | V20 | u_20320:8 |
| RCX_this (register offset 0x8, 8 bytes) | O27 INT_ADD input[0] | V21 | u_20328:8 |
| RCX_this (register offset 0x8, 8 bytes) | O28 LOAD input[1] | V22 | u_20340:8 |
| RCX_this (register offset 0x8, 8 bytes) | O29 INT_ADD input[0] | V25 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O30 STORE input[1] | V24 | u_20350:8 |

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
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |
| M2 | O5 | LOAD | V4 | V5 | 4 | M1 | no |
| M3 | O12 | LOAD | V8 | V9 | 8 | M2 | no |
| M4 | O15 | LOAD | V11 | V12 | 8 | M3 | no |
| M5 | O17 | LOAD | V13 | V14 | 4 | M4 | no |
| M6 | O20 | STORE | V16 | V36 | 8 | M5 | no |
| M7 | O23 | LOAD | V17 | V18 | 4 | M6 | no |
| M8 | O26 | LOAD | V20 | V21 | 8 | M7 | no |
| M9 | O28 | LOAD | V22 | V23 | 4 | M8 | no |
| M10 | O30 | STORE | V24 | V38 | 4 | M9 | no |

## Function actor_nested_writer

Entry: ram:0x25000; local graph revision: 9; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void nested_writer(Parent *p) {
    write p->field_0x10->field_0x24;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x25000 | 0 | INT_ADD | u_25100:8 | RCX_this, 0x10:8 |
| ram:0x25001 | 0 | LOAD | u_25108:8 | 0x1:8, u_25100:8 |
| ram:0x25002 | 0 | INT_ADD | u_25120:8 | u_25108:8, 0x24:8 |
| ram:0x25003 | 0 | STORE | — | 0x1:8, u_25120:8, 0x55:4 |
| ram:0x25004 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F8_ENTRY([function entry])
F8_B1["B1\nram:0x25000 … ram:0x25004\nops=5"]
F8_ENTRY -->|entry e1| F8_B1
class F8_ENTRY entryPoint;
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
F8_V4["V4 local entry\nRCX_this"]
class F8_V4 entryPoint;
F8_V5["V5 constant\n0x10:8\n0x10"]
class F8_V5 constantValue;
F8_V6["V6 constant\n0x1:8\n0x1"]
class F8_V6 constantValue;
F8_V7["V7 constant\n0x24:8\n0x24"]
class F8_V7 constantValue;
F8_V8["V8 constant\n0x55:4\n0x55"]
class F8_V8 constantValue;
F8_V9["V9 constant\n0x0:8\n0x0"]
class F8_V9 constantValue;
F8_O1["O1 INT_ADD\nB1"]
F8_O2["O2 LOAD\nB1"]
class F8_O2 loadStoreOperation;
F8_O3["O3 INT_ADD\nB1"]
F8_O4["O4 STORE\nB1"]
class F8_O4 loadStoreOperation;
F8_O5["O5 RETURN\nB1"]
F8_V4 -->|input 0| F8_O1
F8_V5 -->|input 1| F8_O1
F8_V6 -->|input 0| F8_O2
F8_O1 -->|writes u_25100:8 / input 1| F8_O2
F8_O2 -->|writes u_25108:8 / input 0| F8_O3
F8_V7 -->|input 1| F8_O3
F8_V6 -->|input 0| F8_O4
F8_O3 -->|writes u_25120:8 / input 1| F8_O4
F8_V8 -->|input 2| F8_O4
F8_V9 -->|input 0| F8_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x25000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x25001 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x25002 + 0 | INT_ADD | V2, V7 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x25003 + 0 | STORE | V6, V3, V8 | — | true | exact under CFG |
| O5 | B1 | ram:0x25004 + 0 | RETURN | V9 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_25100:8 | O1 | — |  | yes |
| V2 | SSA output | u_25108:8 | O2 | — |  | yes |
| V3 | SSA output | u_25120:8 | O3 | — |  | yes |
| V4 | local entry | RCX_this | — | — |  | yes |
| V5 | constant | 0x10:8 | — | 0x10 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x24:8 | — | 0x24 |  | yes |
| V8 | constant | 0x55:4 | — | 0x55 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_this (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_25100:8 |
| RCX_this (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V2 | u_25108:8 |
| RCX_this (register offset 0x8, 8 bytes) | O4 STORE input[1] | V3 | u_25120:8 |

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
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |
| M2 | O4 | STORE | V3 | V8 | 4 | M1 | no |

## Function entity_return_C

Entry: ram:0x14000; local graph revision: 10; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t entity_return_method(Entity *p) {
    return p->id;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x14000 | 0 | INT_ADD | u_14100:8 | RCX_this, 0x0:8 |
| ram:0x14001 | 0 | LOAD | u_14108:8 | 0x1:8, u_14100:8 |
| ram:0x14002 | 0 | COPY | RAX | u_14108:8 |
| ram:0x14003 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F9_ENTRY([function entry])
F9_B1["B1\nram:0x14000 … ram:0x14003\nops=4"]
F9_ENTRY -->|entry e1| F9_B1
class F9_ENTRY entryPoint;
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
F9_V3["V3 SSA output\nRAX"]
F9_V4["V4 local entry\nRCX_this"]
class F9_V4 entryPoint;
F9_V5["V5 constant\n0x0:8\n0x0"]
class F9_V5 constantValue;
F9_V6["V6 constant\n0x1:8\n0x1"]
class F9_V6 constantValue;
F9_O1["O1 INT_ADD\nB1"]
F9_O2["O2 LOAD\nB1"]
class F9_O2 loadStoreOperation;
F9_O3["O3 COPY\nB1"]
F9_O4["O4 RETURN\nB1"]
F9_V4 -->|input 0| F9_O1
F9_V5 -->|input 1| F9_O1
F9_V6 -->|input 0| F9_O2
F9_O1 -->|writes u_14100:8 / input 1| F9_O2
F9_O2 -->|writes u_14108:8 / input 0| F9_O3
F9_O3 -->|writes RAX| F9_V3
F9_V5 -->|input 0| F9_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x14000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x14001 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x14002 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x14003 + 0 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_14100:8 | O1 | — |  | yes |
| V2 | SSA output | u_14108:8 | O2 | — |  | yes |
| V3 | SSA output | RAX | O3 | — |  | yes |
| V4 | local entry | RCX_this | — | — |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_this (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_14100:8 |
| RCX_this (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_14108:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX_this (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |

## Function camera_sample

Entry: ram:0x30000; local graph revision: 11; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void camera_sample(Camera *p, uint32_t i) {
    read p->zoom;
    write p->mode;
    read p->samples[i];
    write p->samples[i];
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x30000 | 0 | INT_ADD | u_30020:8 | RCX_this, 0x0:8 |
| ram:0x30001 | 0 | LOAD | u_30028:4 | 0x1:8, u_30020:8 |
| ram:0x30002 | 0 | COPY | u_30028:4 | u_30028:4 |
| ram:0x30003 | 0 | INT_ADD | u_30030:8 | RCX_this, 0x8:8 |
| ram:0x30004 | 0 | STORE | — | 0x1:8, u_30030:8, 0xcafe:4 |
| ram:0x30005 | 0 | INT_ADD | u_30100:8 | RCX_this, 0x40:8 |
| ram:0x30006 | 0 | INT_MULT | u_30108:8 | RDX_index, 0x4:8 |
| ram:0x30007 | 0 | INT_ADD | u_30110:8 | u_30100:8, u_30108:8 |
| ram:0x30008 | 0 | LOAD | u_30118:4 | 0x1:8, u_30110:8 |
| ram:0x30009 | 0 | COPY | u_30120:4 | u_30118:4 |
| ram:0x3000a | 0 | STORE | — | 0x1:8, u_30110:8, 0x1234:4 |
| ram:0x3000b | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F10_ENTRY([function entry])
F10_B1["B1\nram:0x30000 … ram:0x3000b\nops=12"]
F10_ENTRY -->|entry e1| F10_B1
class F10_ENTRY entryPoint;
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
F10_V3["V3 SSA output\nu_30028:4"]
F10_V9["V9 SSA output\nu_30120:4"]
F10_V10["V10 local entry\nRCX_this"]
class F10_V10 entryPoint;
F10_V11["V11 constant\n0x0:8\n0x0"]
class F10_V11 constantValue;
F10_V12["V12 constant\n0x1:8\n0x1"]
class F10_V12 constantValue;
F10_V13["V13 constant\n0x8:8\n0x8"]
class F10_V13 constantValue;
F10_V14["V14 constant\n0xcafe:4\n0xcafe"]
class F10_V14 constantValue;
F10_V15["V15 constant\n0x40:8\n0x40"]
class F10_V15 constantValue;
F10_V16["V16 local entry\nRDX_index"]
class F10_V16 entryPoint;
F10_V17["V17 constant\n0x4:8\n0x4"]
class F10_V17 constantValue;
F10_V18["V18 constant\n0x1234:4\n0x1234"]
class F10_V18 constantValue;
F10_O1["O1 INT_ADD\nB1"]
F10_O2["O2 LOAD\nB1"]
class F10_O2 loadStoreOperation;
F10_O3["O3 COPY\nB1"]
F10_O4["O4 INT_ADD\nB1"]
F10_O5["O5 STORE\nB1"]
class F10_O5 loadStoreOperation;
F10_O6["O6 INT_ADD\nB1"]
F10_O7["O7 INT_MULT\nB1"]
F10_O8["O8 INT_ADD\nB1"]
F10_O9["O9 LOAD\nB1"]
class F10_O9 loadStoreOperation;
F10_O10["O10 COPY\nB1"]
F10_O11["O11 STORE\nB1"]
class F10_O11 loadStoreOperation;
F10_O12["O12 RETURN\nB1"]
F10_V10 -->|input 0| F10_O1
F10_V11 -->|input 1| F10_O1
F10_V12 -->|input 0| F10_O2
F10_O1 -->|writes u_30020:8 / input 1| F10_O2
F10_O2 -->|writes u_30028:4 / input 0| F10_O3
F10_O3 -->|writes u_30028:4| F10_V3
F10_V10 -->|input 0| F10_O4
F10_V13 -->|input 1| F10_O4
F10_V12 -->|input 0| F10_O5
F10_O4 -->|writes u_30030:8 / input 1| F10_O5
F10_V14 -->|input 2| F10_O5
F10_V10 -->|input 0| F10_O6
F10_V15 -->|input 1| F10_O6
F10_V16 -->|input 0| F10_O7
F10_V17 -->|input 1| F10_O7
F10_O6 -->|writes u_30100:8 / input 0| F10_O8
F10_O7 -->|writes u_30108:8 / input 1| F10_O8
F10_V12 -->|input 0| F10_O9
F10_O8 -->|writes u_30110:8 / input 1| F10_O9
F10_O9 -->|writes u_30118:4 / input 0| F10_O10
F10_O10 -->|writes u_30120:4| F10_V9
F10_V12 -->|input 0| F10_O11
F10_O8 -->|writes u_30110:8 / input 1| F10_O11
F10_V18 -->|input 2| F10_O11
F10_V11 -->|input 0| F10_O12
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x30000 + 0 | INT_ADD | V10, V11 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x30001 + 0 | LOAD | V12, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x30002 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x30003 + 0 | INT_ADD | V10, V13 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x30004 + 0 | STORE | V12, V4, V14 | — | true | exact under CFG |
| O6 | B1 | ram:0x30005 + 0 | INT_ADD | V10, V15 | V5 | true | exact under CFG |
| O7 | B1 | ram:0x30006 + 0 | INT_MULT | V16, V17 | V6 | true | exact under CFG |
| O8 | B1 | ram:0x30007 + 0 | INT_ADD | V5, V6 | V7 | true | exact under CFG |
| O9 | B1 | ram:0x30008 + 0 | LOAD | V12, V7 | V8 | true | exact under CFG |
| O10 | B1 | ram:0x30009 + 0 | COPY | V8 | V9 | true | exact under CFG |
| O11 | B1 | ram:0x3000a + 0 | STORE | V12, V7, V18 | — | true | exact under CFG |
| O12 | B1 | ram:0x3000b + 0 | RETURN | V11 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_30020:8 | O1 | — |  | yes |
| V2 | SSA output | u_30028:4 | O2 | — |  | yes |
| V3 | SSA output | u_30028:4 | O3 | — |  | yes |
| V4 | SSA output | u_30030:8 | O4 | — |  | yes |
| V5 | SSA output | u_30100:8 | O6 | — |  | yes |
| V6 | SSA output | u_30108:8 | O7 | — |  | yes |
| V7 | SSA output | u_30110:8 | O8 | — |  | yes |
| V8 | SSA output | u_30118:4 | O9 | — |  | yes |
| V9 | SSA output | u_30120:4 | O10 | — |  | yes |
| V10 | local entry | RCX_this | — | — |  | yes |
| V11 | constant | 0x0:8 | — | 0x0 |  | yes |
| V12 | constant | 0x1:8 | — | 0x1 |  | yes |
| V13 | constant | 0x8:8 | — | 0x8 |  | yes |
| V14 | constant | 0xcafe:4 | — | 0xcafe |  | yes |
| V15 | constant | 0x40:8 | — | 0x40 |  | yes |
| V16 | local entry | RDX_index | — | — |  | yes |
| V17 | constant | 0x4:8 | — | 0x4 |  | yes |
| V18 | constant | 0x1234:4 | — | 0x1234 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_this (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V10 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_30020:8 |
| RCX_this (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_30028:4 |
| RCX_this (register offset 0x8, 8 bytes) | O4 INT_ADD input[0] | V10 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O5 STORE input[1] | V4 | u_30030:8 |
| RCX_this (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V10 | RCX_this (register offset 0x8, 8 bytes) |
| RDX_index (register offset 0x10, 4 bytes) | O7 INT_MULT input[0] | V16 | RDX_index (register offset 0x10, 4 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O8 INT_ADD input[0] | V5 | u_30100:8 |
| RDX_index (register offset 0x10, 4 bytes) | O8 INT_ADD input[1] | V6 | u_30108:8 |
| RDX_index (register offset 0x10, 4 bytes) | O9 LOAD input[1] | V7 | u_30110:8 |
| RCX_this (register offset 0x8, 8 bytes) | O9 LOAD input[1] | V7 | u_30110:8 |
| RDX_index (register offset 0x10, 4 bytes) | O10 COPY input[0] | V8 | u_30118:4 |
| RCX_this (register offset 0x8, 8 bytes) | O10 COPY input[0] | V8 | u_30118:4 |
| RDX_index (register offset 0x10, 4 bytes) | O11 STORE input[1] | V7 | u_30110:8 |
| RCX_this (register offset 0x8, 8 bytes) | O11 STORE input[1] | V7 | u_30110:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX_this (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX_index (register offset 0x10, 4 bytes) | must read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O5 | STORE | V4 | V14 | 4 | M1 | no |
| M3 | O9 | LOAD | V7 | V8 | 4 | M2 | no |
| M4 | O11 | STORE | V7 | V18 | 4 | M3 | no |

## Function configuration_read_write

Entry: ram:0x31000; local graph revision: 12; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void configuration_read_write(Configuration *p) {
    read p->enabled;
    write p->mask;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x31000 | 0 | INT_ADD | u_31010:8 | RCX_this, 0x0:8 |
| ram:0x31001 | 0 | LOAD | u_31018:4 | 0x1:8, u_31010:8 |
| ram:0x31002 | 0 | COPY | u_31018:4 | u_31018:4 |
| ram:0x31003 | 0 | INT_ADD | u_31020:8 | RCX_this, 0x0:8 |
| ram:0x31004 | 0 | STORE | — | 0x1:8, u_31020:8, 0x11:4 |
| ram:0x31005 | 0 | INT_ADD | u_31030:8 | RCX_this, 0x8:8 |
| ram:0x31006 | 0 | LOAD | u_31038:8 | 0x1:8, u_31030:8 |
| ram:0x31007 | 0 | COPY | u_31038:8 | u_31038:8 |
| ram:0x31008 | 0 | INT_ADD | u_31040:8 | RCX_this, 0x8:8 |
| ram:0x31009 | 0 | STORE | — | 0x1:8, u_31040:8, 0x22:8 |
| ram:0x3100a | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F11_ENTRY([function entry])
F11_B1["B1\nram:0x31000 … ram:0x3100a\nops=11"]
F11_ENTRY -->|entry e1| F11_B1
class F11_ENTRY entryPoint;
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
F11_V3["V3 SSA output\nu_31018:4"]
F11_V7["V7 SSA output\nu_31038:8"]
F11_V9["V9 local entry\nRCX_this"]
class F11_V9 entryPoint;
F11_V10["V10 constant\n0x0:8\n0x0"]
class F11_V10 constantValue;
F11_V11["V11 constant\n0x1:8\n0x1"]
class F11_V11 constantValue;
F11_V12["V12 constant\n0x11:4\n0x11"]
class F11_V12 constantValue;
F11_V13["V13 constant\n0x8:8\n0x8"]
class F11_V13 constantValue;
F11_V14["V14 constant\n0x22:8\n0x22"]
class F11_V14 constantValue;
F11_O1["O1 INT_ADD\nB1"]
F11_O2["O2 LOAD\nB1"]
class F11_O2 loadStoreOperation;
F11_O3["O3 COPY\nB1"]
F11_O4["O4 INT_ADD\nB1"]
F11_O5["O5 STORE\nB1"]
class F11_O5 loadStoreOperation;
F11_O6["O6 INT_ADD\nB1"]
F11_O7["O7 LOAD\nB1"]
class F11_O7 loadStoreOperation;
F11_O8["O8 COPY\nB1"]
F11_O9["O9 INT_ADD\nB1"]
F11_O10["O10 STORE\nB1"]
class F11_O10 loadStoreOperation;
F11_O11["O11 RETURN\nB1"]
F11_V9 -->|input 0| F11_O1
F11_V10 -->|input 1| F11_O1
F11_V11 -->|input 0| F11_O2
F11_O1 -->|writes u_31010:8 / input 1| F11_O2
F11_O2 -->|writes u_31018:4 / input 0| F11_O3
F11_O3 -->|writes u_31018:4| F11_V3
F11_V9 -->|input 0| F11_O4
F11_V10 -->|input 1| F11_O4
F11_V11 -->|input 0| F11_O5
F11_O4 -->|writes u_31020:8 / input 1| F11_O5
F11_V12 -->|input 2| F11_O5
F11_V9 -->|input 0| F11_O6
F11_V13 -->|input 1| F11_O6
F11_V11 -->|input 0| F11_O7
F11_O6 -->|writes u_31030:8 / input 1| F11_O7
F11_O7 -->|writes u_31038:8 / input 0| F11_O8
F11_O8 -->|writes u_31038:8| F11_V7
F11_V9 -->|input 0| F11_O9
F11_V13 -->|input 1| F11_O9
F11_V11 -->|input 0| F11_O10
F11_O9 -->|writes u_31040:8 / input 1| F11_O10
F11_V14 -->|input 2| F11_O10
F11_V10 -->|input 0| F11_O11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x31000 + 0 | INT_ADD | V9, V10 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x31001 + 0 | LOAD | V11, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x31002 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x31003 + 0 | INT_ADD | V9, V10 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x31004 + 0 | STORE | V11, V4, V12 | — | true | exact under CFG |
| O6 | B1 | ram:0x31005 + 0 | INT_ADD | V9, V13 | V5 | true | exact under CFG |
| O7 | B1 | ram:0x31006 + 0 | LOAD | V11, V5 | V6 | true | exact under CFG |
| O8 | B1 | ram:0x31007 + 0 | COPY | V6 | V7 | true | exact under CFG |
| O9 | B1 | ram:0x31008 + 0 | INT_ADD | V9, V13 | V8 | true | exact under CFG |
| O10 | B1 | ram:0x31009 + 0 | STORE | V11, V8, V14 | — | true | exact under CFG |
| O11 | B1 | ram:0x3100a + 0 | RETURN | V10 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_31010:8 | O1 | — |  | yes |
| V2 | SSA output | u_31018:4 | O2 | — |  | yes |
| V3 | SSA output | u_31018:4 | O3 | — |  | yes |
| V4 | SSA output | u_31020:8 | O4 | — |  | yes |
| V5 | SSA output | u_31030:8 | O6 | — |  | yes |
| V6 | SSA output | u_31038:8 | O7 | — |  | yes |
| V7 | SSA output | u_31038:8 | O8 | — |  | yes |
| V8 | SSA output | u_31040:8 | O9 | — |  | yes |
| V9 | local entry | RCX_this | — | — |  | yes |
| V10 | constant | 0x0:8 | — | 0x0 |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
| V12 | constant | 0x11:4 | — | 0x11 |  | yes |
| V13 | constant | 0x8:8 | — | 0x8 |  | yes |
| V14 | constant | 0x22:8 | — | 0x22 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_this (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V9 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_31010:8 |
| RCX_this (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_31018:4 |
| RCX_this (register offset 0x8, 8 bytes) | O4 INT_ADD input[0] | V9 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O5 STORE input[1] | V4 | u_31020:8 |
| RCX_this (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V9 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O7 LOAD input[1] | V5 | u_31030:8 |
| RCX_this (register offset 0x8, 8 bytes) | O8 COPY input[0] | V6 | u_31038:8 |
| RCX_this (register offset 0x8, 8 bytes) | O9 INT_ADD input[0] | V9 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O10 STORE input[1] | V8 | u_31040:8 |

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
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O5 | STORE | V4 | V12 | 4 | M1 | no |
| M3 | O7 | LOAD | V5 | V6 | 8 | M2 | no |
| M4 | O10 | STORE | V8 | V14 | 8 | M3 | no |

## Function fifth_argument_method

Entry: ram:0x40000; local graph revision: 13; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void fifth_argument_method(
    uint64_t a,
    uint64_t b,
    uint64_t c,
    uint64_t d,
    Payload *p) {
    read p->field_0x40;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x40000 | 0 | INT_ADD | u_40100:8 | RSP, 0x28:8 |
| ram:0x40001 | 0 | LOAD | u_40108:8 | 0x1:8, u_40100:8 |
| ram:0x40002 | 0 | INT_ADD | u_40110:8 | u_40108:8, 0x40:8 |
| ram:0x40003 | 0 | LOAD | u_40118:8 | 0x1:8, u_40110:8 |
| ram:0x40004 | 0 | COPY | register:0xa0:8 | u_40118:8 |
| ram:0x40005 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F12_ENTRY([function entry])
F12_B1["B1\nram:0x40000 … ram:0x40005\nops=6"]
F12_ENTRY -->|entry e1| F12_B1
class F12_ENTRY entryPoint;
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
F12_V5["V5 SSA output\nregister:0xa0:8"]
F12_V6["V6 local entry\nRSP"]
class F12_V6 entryPoint;
F12_V7["V7 constant\n0x28:8\n0x28"]
class F12_V7 constantValue;
F12_V8["V8 constant\n0x1:8\n0x1"]
class F12_V8 constantValue;
F12_V9["V9 constant\n0x40:8\n0x40"]
class F12_V9 constantValue;
F12_V10["V10 constant\n0x0:8\n0x0"]
class F12_V10 constantValue;
F12_O1["O1 INT_ADD\nB1"]
F12_O2["O2 LOAD\nB1"]
class F12_O2 loadStoreOperation;
F12_O3["O3 INT_ADD\nB1"]
F12_O4["O4 LOAD\nB1"]
class F12_O4 loadStoreOperation;
F12_O5["O5 COPY\nB1"]
F12_O6["O6 RETURN\nB1"]
F12_V6 -->|input 0| F12_O1
F12_V7 -->|input 1| F12_O1
F12_V8 -->|input 0| F12_O2
F12_O1 -->|writes u_40100:8 / input 1| F12_O2
F12_O2 -->|writes u_40108:8 / input 0| F12_O3
F12_V9 -->|input 1| F12_O3
F12_V8 -->|input 0| F12_O4
F12_O3 -->|writes u_40110:8 / input 1| F12_O4
F12_O4 -->|writes u_40118:8 / input 0| F12_O5
F12_O5 -->|writes register:0xa0:8| F12_V5
F12_V10 -->|input 0| F12_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x40000 + 0 | INT_ADD | V6, V7 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x40001 + 0 | LOAD | V8, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x40002 + 0 | INT_ADD | V2, V9 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x40003 + 0 | LOAD | V8, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x40004 + 0 | COPY | V4 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x40005 + 0 | RETURN | V10 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_40100:8 | O1 | — |  | yes |
| V2 | SSA output | u_40108:8 | O2 | — |  | yes |
| V3 | SSA output | u_40110:8 | O3 | — |  | yes |
| V4 | SSA output | u_40118:8 | O4 | — |  | yes |
| V5 | SSA output | register:0xa0:8 | O5 | — |  | yes |
| V6 | local entry | RSP | — | — |  | yes |
| V7 | constant | 0x28:8 | — | 0x28 |  | yes |
| V8 | constant | 0x1:8 | — | 0x1 |  | yes |
| V9 | constant | 0x40:8 | — | 0x40 |  | yes |
| V10 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_ADD input[0] | V6 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 LOAD input[1] | V1 | u_40100:8 |
| RSP (register offset 0x20, 8 bytes) | O3 INT_ADD input[0] | V2 | u_40108:8 |
| RSP (register offset 0x20, 8 bytes) | O4 LOAD input[1] | V3 | u_40110:8 |
| RSP (register offset 0x20, 8 bytes) | O5 COPY input[0] | V4 | u_40118:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |
| unnamed register slice (register offset 0xa0, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |
| M2 | O4 | LOAD | V3 | V4 | 8 | M1 | no |

## Function recursive_A

Entry: ram:0x50000; local graph revision: 14; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t recursive_A(Node *p) {
    if (p->remaining == 0) {
        return 0;
    }
    return recursive_B(p);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x50000 | 0 | INT_ADD | u_50100:8 | RCX_this, 0x8:8 |
| ram:0x50001 | 0 | LOAD | u_50108:4 | 0x1:8, u_50100:8 |
| ram:0x50002 | 0 | COPY | u_50010:4 | u_50108:4 |
| ram:0x50003 | 0 | INT_EQUAL | u_50018:1 | u_50010:4, 0x0:4 |
| ram:0x50004 | 0 | CBRANCH | — | 0x50008:8, u_50018:1 |
| ram:0x50005 | 0 | CALL | — | 0x50100:8 |
| ram:0x50006 | 0 | COPY | u_50200:8 | RAX |
| ram:0x50007 | 0 | RETURN | — | 0x0:8 |
| ram:0x50008 | 0 | COPY | RAX | 0x0:8 |
| ram:0x50009 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F13_ENTRY([function entry])
F13_B1["B1\nram:0x50000 … ram:0x50004\nops=5"]
F13_B2["B2\nram:0x50005 … ram:0x50005\nops=1"]
F13_B3["B3\nram:0x50006 … ram:0x50007\nops=2"]
F13_B4["B4\nram:0x50008 … ram:0x50009\nops=2"]
F13_ENTRY -->|entry e1| F13_B1
F13_B1 -->|e2 taken / in-slot 0| F13_B4
F13_B1 -->|e3 fallthrough / in-slot 0| F13_B2
F13_B2 -->|e4 unconditional / in-slot 0| F13_B3
class F13_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | value:v4[u_50010:4] == 0x0:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v4[u_50010:4] != 0x0:4 | no |
| e4 | B2 | 0 | B3 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F13_V1["V1 call effect\nRAX"]
F13_V6["V6 SSA output\nu_50200:8"]
F13_V7["V7 SSA output\nRAX"]
F13_V8["V8 local entry\nRCX_this"]
class F13_V8 entryPoint;
F13_V9["V9 constant\n0x8:8\n0x8"]
class F13_V9 constantValue;
F13_V10["V10 constant\n0x1:8\n0x1"]
class F13_V10 constantValue;
F13_V11["V11 constant\n0x0:4\n0x0"]
class F13_V11 constantValue;
F13_V12["V12 constant\n0x50008:8\n0x50008"]
class F13_V12 constantValue;
F13_V13["V13 constant\n0x50100:8\n0x50100"]
class F13_V13 constantValue;
F13_V14["V14 constant\n0x0:8\n0x0"]
class F13_V14 constantValue;
F13_O1["O1 INT_ADD\nB1"]
F13_O2["O2 LOAD\nB1"]
class F13_O2 loadStoreOperation;
F13_O3["O3 COPY\nB1"]
F13_O4["O4 INT_EQUAL\nB1"]
F13_O5["O5 CBRANCH\nB1"]
F13_O6["O6 CALL\nB2"]
F13_O7["O7 COPY\nB3"]
F13_O8["O8 RETURN\nB3"]
F13_O9["O9 COPY\nB4"]
F13_O10["O10 RETURN\nB4"]
F13_V8 -->|input 0| F13_O1
F13_V9 -->|input 1| F13_O1
F13_V10 -->|input 0| F13_O2
F13_O1 -->|writes u_50100:8 / input 1| F13_O2
F13_O2 -->|writes u_50108:4 / input 0| F13_O3
F13_O3 -->|writes u_50010:4 / input 0| F13_O4
F13_V11 -->|input 1| F13_O4
F13_V12 -->|input 0| F13_O5
F13_O4 -->|writes u_50018:1 / input 1| F13_O5
F13_V13 -->|input 0| F13_O6
F13_V1 -->|input 0| F13_O7
F13_O7 -->|writes u_50200:8| F13_V6
F13_V14 -->|input 0| F13_O8
F13_V14 -->|input 0| F13_O9
F13_O9 -->|writes RAX| F13_V7
F13_V14 -->|input 0| F13_O10
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x50000 + 0 | INT_ADD | V8, V9 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x50001 + 0 | LOAD | V10, V2 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x50002 + 0 | COPY | V3 | V4 | true | exact under CFG |
| O4 | B1 | ram:0x50003 + 0 | INT_EQUAL | V4, V11 | V5 | true | exact under CFG |
| O5 | B1 | ram:0x50004 + 0 | CBRANCH | V12, V5 | — | true | exact under CFG |
| O6 | B2 | ram:0x50005 + 0 | CALL | V13 | — | (true && value:v4[u_50010:4] != 0x0:4) | exact under CFG |
| O7 | B3 | ram:0x50006 + 0 | COPY | V1 | V6 | (true && value:v4[u_50010:4] != 0x0:4) | exact under CFG |
| O8 | B3 | ram:0x50007 + 0 | RETURN | V14 | — | (true && value:v4[u_50010:4] != 0x0:4) | exact under CFG |
| O9 | B4 | ram:0x50008 + 0 | COPY | V14 | V7 | (true && value:v4[u_50010:4] == 0x0:4) | exact under CFG |
| O10 | B4 | ram:0x50009 + 0 | RETURN | V14 | — | (true && value:v4[u_50010:4] == 0x0:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O6 | — |  | yes |
| V2 | SSA output | u_50100:8 | O1 | — |  | yes |
| V3 | SSA output | u_50108:4 | O2 | — |  | yes |
| V4 | SSA output | u_50010:4 | O3 | — |  | yes |
| V5 | SSA output | u_50018:1 | O4 | — |  | yes |
| V6 | SSA output | u_50200:8 | O7 | — |  | yes |
| V7 | SSA output | RAX | O9 | — |  | yes |
| V8 | local entry | RCX_this | — | — |  | yes |
| V9 | constant | 0x8:8 | — | 0x8 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x0:4 | — | 0x0 |  | yes |
| V12 | constant | 0x50008:8 | — | 0x50008 |  | yes |
| V13 | constant | 0x50100:8 | — | 0x50100 |  | yes |
| V14 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_this (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V8 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V2 | u_50100:8 |
| RCX_this (register offset 0x8, 8 bytes) | O3 COPY input[0] | V3 | u_50108:4 |
| RCX_this (register offset 0x8, 8 bytes) | O4 INT_EQUAL input[0] | V4 | u_50010:4 |
| RCX_this (register offset 0x8, 8 bytes) | O5 CBRANCH input[1] | V5 | u_50018:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RCX_this (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| recursive_A@ram:327680/g:14/call:327685:0 | 0 | O6 | V13 | 0x50100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V2 | V3 | 4 | none observed | no |

## Function recursive_B

Entry: ram:0x50100; local graph revision: 15; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t recursive_relay(Node *p) {
    return recursive_child(p);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x50100 | 0 | CALL | — | 0x50200:8 |
| ram:0x50101 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F14_ENTRY([function entry])
F14_B1["B1\nram:0x50100 … ram:0x50100\nops=1"]
F14_B2["B2\nram:0x50101 … ram:0x50101\nops=1"]
F14_ENTRY -->|entry e1| F14_B1
F14_B1 -->|e2 unconditional / in-slot 0| F14_B2
class F14_ENTRY entryPoint;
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
F14_V1["V1 constant\n0x50200:8\n0x50200"]
class F14_V1 constantValue;
F14_V2["V2 constant\n0x0:8\n0x0"]
class F14_V2 constantValue;
F14_O1["O1 CALL\nB1"]
F14_O2["O2 RETURN\nB2"]
F14_V1 -->|input 0| F14_O1
F14_V2 -->|input 0| F14_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x50100 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x50101 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x50200:8 | — | 0x50200 |  | yes |
| V2 | constant | 0x0:8 | — | 0x0 |  | yes |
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

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| recursive_B@ram:327936/g:15/call:327936:0 | 0 | O1 | V1 | 0x50200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function recursive_C

Entry: ram:0x50200; local graph revision: 16; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t recursive_relay(Node *p) {
    return recursive_child(p);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x50200 | 0 | CALL | — | 0x50000:8 |
| ram:0x50201 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F15_ENTRY([function entry])
F15_B1["B1\nram:0x50200 … ram:0x50200\nops=1"]
F15_B2["B2\nram:0x50201 … ram:0x50201\nops=1"]
F15_ENTRY -->|entry e1| F15_B1
F15_B1 -->|e2 unconditional / in-slot 0| F15_B2
class F15_ENTRY entryPoint;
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
F15_V1["V1 constant\n0x50000:8\n0x50000"]
class F15_V1 constantValue;
F15_V2["V2 constant\n0x0:8\n0x0"]
class F15_V2 constantValue;
F15_O1["O1 CALL\nB1"]
F15_O2["O2 RETURN\nB2"]
F15_V1 -->|input 0| F15_O1
F15_V2 -->|input 0| F15_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x50200 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x50201 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x50000:8 | — | 0x50000 |  | yes |
| V2 | constant | 0x0:8 | — | 0x0 |  | yes |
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

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| recursive_C@ram:328192/g:16/call:328192:0 | 0 | O1 | V1 | 0x50000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function recursion_driver

Entry: ram:0x50300; local graph revision: 17; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void fixture_function(void) {
    /* The graph section below shows this function's raw Low P-code. */
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x50300 | 0 | CALL | — | 0x50000:8 |
| ram:0x50301 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F16_ENTRY([function entry])
F16_B1["B1\nram:0x50300 … ram:0x50300\nops=1"]
F16_B2["B2\nram:0x50301 … ram:0x50301\nops=1"]
F16_ENTRY -->|entry e1| F16_B1
F16_B1 -->|e2 unconditional / in-slot 0| F16_B2
class F16_ENTRY entryPoint;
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
F16_V1["V1 constant\n0x50000:8\n0x50000"]
class F16_V1 constantValue;
F16_V2["V2 constant\n0x0:8\n0x0"]
class F16_V2 constantValue;
F16_O1["O1 CALL\nB1"]
F16_O2["O2 RETURN\nB2"]
F16_V1 -->|input 0| F16_O1
F16_V2 -->|input 0| F16_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x50300 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x50301 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x50000:8 | — | 0x50000 |  | yes |
| V2 | constant | 0x0:8 | — | 0x0 |  | yes |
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

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| recursion_driver@ram:328448/g:17/call:328448:0 | 0 | O1 | V1 | 0x50000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function handle_vehicle

Entry: ram:0x11000; local graph revision: 18; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void guarded_entity_caller(Vehicle *p, XXX *nested) {
    if (p->type == expected_type) {
        entity_access_X(p);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x11000 | 0 | INT_ADD | u_11100:8 | RCX_this, 0x8:8 |
| ram:0x11001 | 0 | LOAD | u_11108:4 | 0x1:8, u_11100:8 |
| ram:0x11002 | 0 | INT_EQUAL | u_11028:1 | u_11108:4, 0x1:4 |
| ram:0x11003 | 0 | CBRANCH | — | 0x11005:8, u_11028:1 |
| ram:0x11004 | 0 | RETURN | — | 0x0:8 |
| ram:0x11005 | 0 | CALL | — | 0x10000:8 |
| ram:0x11006 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F17_ENTRY([function entry])
F17_B1["B1\nram:0x11000 … ram:0x11003\nops=4"]
F17_B2["B2\nram:0x11004 … ram:0x11004\nops=1"]
F17_B3["B3\nram:0x11005 … ram:0x11005\nops=1"]
F17_B4["B4\nram:0x11006 … ram:0x11006\nops=1"]
F17_ENTRY -->|entry e1| F17_B1
F17_B1 -->|e2 taken / in-slot 0| F17_B3
F17_B1 -->|e3 fallthrough / in-slot 0| F17_B2
F17_B3 -->|e4 unconditional / in-slot 0| F17_B4
class F17_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_11108:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_11108:4] != 0x1:4 | no |
| e4 | B3 | 0 | B4 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F17_V4["V4 local entry\nRCX_this"]
class F17_V4 entryPoint;
F17_V5["V5 constant\n0x8:8\n0x8"]
class F17_V5 constantValue;
F17_V6["V6 constant\n0x1:8\n0x1"]
class F17_V6 constantValue;
F17_V7["V7 constant\n0x1:4\n0x1"]
class F17_V7 constantValue;
F17_V8["V8 constant\n0x11005:8\n0x11005"]
class F17_V8 constantValue;
F17_V9["V9 constant\n0x0:8\n0x0"]
class F17_V9 constantValue;
F17_V10["V10 constant\n0x10000:8\n0x10000"]
class F17_V10 constantValue;
F17_O1["O1 INT_ADD\nB1"]
F17_O2["O2 LOAD\nB1"]
class F17_O2 loadStoreOperation;
F17_O3["O3 INT_EQUAL\nB1"]
F17_O4["O4 CBRANCH\nB1"]
F17_O5["O5 RETURN\nB2"]
F17_O6["O6 CALL\nB3"]
F17_O7["O7 RETURN\nB4"]
F17_V4 -->|input 0| F17_O1
F17_V5 -->|input 1| F17_O1
F17_V6 -->|input 0| F17_O2
F17_O1 -->|writes u_11100:8 / input 1| F17_O2
F17_O2 -->|writes u_11108:4 / input 0| F17_O3
F17_V7 -->|input 1| F17_O3
F17_V8 -->|input 0| F17_O4
F17_O3 -->|writes u_11028:1 / input 1| F17_O4
F17_V9 -->|input 0| F17_O5
F17_V10 -->|input 0| F17_O6
F17_V9 -->|input 0| F17_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x11000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x11001 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x11002 + 0 | INT_EQUAL | V2, V7 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x11003 + 0 | CBRANCH | V8, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x11004 + 0 | RETURN | V9 | — | (true && value:v2[u_11108:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x11005 + 0 | CALL | V10 | — | (true && value:v2[u_11108:4] == 0x1:4) | exact under CFG |
| O7 | B4 | ram:0x11006 + 0 | RETURN | V9 | — | (true && value:v2[u_11108:4] == 0x1:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_11100:8 | O1 | — |  | yes |
| V2 | SSA output | u_11108:4 | O2 | — |  | yes |
| V3 | SSA output | u_11028:1 | O3 | — |  | yes |
| V4 | local entry | RCX_this | — | — |  | yes |
| V5 | constant | 0x8:8 | — | 0x8 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x1:4 | — | 0x1 |  | yes |
| V8 | constant | 0x11005:8 | — | 0x11005 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
| V10 | constant | 0x10000:8 | — | 0x10000 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_this (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_11100:8 |
| RCX_this (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_11108:4 |
| RCX_this (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_11028:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX_this (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| handle_vehicle@ram:69632/g:18/call:69637:0 | 0 | O6 | V10 | 0x10000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function handle_ped

Entry: ram:0x12000; local graph revision: 19; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void guarded_entity_caller(Entity *p) {
    if (p->type == expected_type) {
        entity_access_X(p);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x12000 | 0 | INT_ADD | u_12100:8 | RCX_this, 0x8:8 |
| ram:0x12001 | 0 | LOAD | u_12108:4 | 0x1:8, u_12100:8 |
| ram:0x12002 | 0 | INT_EQUAL | u_12028:1 | u_12108:4, 0x2:4 |
| ram:0x12003 | 0 | CBRANCH | — | 0x12005:8, u_12028:1 |
| ram:0x12004 | 0 | RETURN | — | 0x0:8 |
| ram:0x12005 | 0 | CALL | — | 0x10000:8 |
| ram:0x12006 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F18_ENTRY([function entry])
F18_B1["B1\nram:0x12000 … ram:0x12003\nops=4"]
F18_B2["B2\nram:0x12004 … ram:0x12004\nops=1"]
F18_B3["B3\nram:0x12005 … ram:0x12005\nops=1"]
F18_B4["B4\nram:0x12006 … ram:0x12006\nops=1"]
F18_ENTRY -->|entry e1| F18_B1
F18_B1 -->|e2 taken / in-slot 0| F18_B3
F18_B1 -->|e3 fallthrough / in-slot 0| F18_B2
F18_B3 -->|e4 unconditional / in-slot 0| F18_B4
class F18_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_12108:4] == 0x2:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_12108:4] != 0x2:4 | no |
| e4 | B3 | 0 | B4 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F18_V4["V4 local entry\nRCX_this"]
class F18_V4 entryPoint;
F18_V5["V5 constant\n0x8:8\n0x8"]
class F18_V5 constantValue;
F18_V6["V6 constant\n0x1:8\n0x1"]
class F18_V6 constantValue;
F18_V7["V7 constant\n0x2:4\n0x2"]
class F18_V7 constantValue;
F18_V8["V8 constant\n0x12005:8\n0x12005"]
class F18_V8 constantValue;
F18_V9["V9 constant\n0x0:8\n0x0"]
class F18_V9 constantValue;
F18_V10["V10 constant\n0x10000:8\n0x10000"]
class F18_V10 constantValue;
F18_O1["O1 INT_ADD\nB1"]
F18_O2["O2 LOAD\nB1"]
class F18_O2 loadStoreOperation;
F18_O3["O3 INT_EQUAL\nB1"]
F18_O4["O4 CBRANCH\nB1"]
F18_O5["O5 RETURN\nB2"]
F18_O6["O6 CALL\nB3"]
F18_O7["O7 RETURN\nB4"]
F18_V4 -->|input 0| F18_O1
F18_V5 -->|input 1| F18_O1
F18_V6 -->|input 0| F18_O2
F18_O1 -->|writes u_12100:8 / input 1| F18_O2
F18_O2 -->|writes u_12108:4 / input 0| F18_O3
F18_V7 -->|input 1| F18_O3
F18_V8 -->|input 0| F18_O4
F18_O3 -->|writes u_12028:1 / input 1| F18_O4
F18_V9 -->|input 0| F18_O5
F18_V10 -->|input 0| F18_O6
F18_V9 -->|input 0| F18_O7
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
| O5 | B2 | ram:0x12004 + 0 | RETURN | V9 | — | (true && value:v2[u_12108:4] != 0x2:4) | exact under CFG |
| O6 | B3 | ram:0x12005 + 0 | CALL | V10 | — | (true && value:v2[u_12108:4] == 0x2:4) | exact under CFG |
| O7 | B4 | ram:0x12006 + 0 | RETURN | V9 | — | (true && value:v2[u_12108:4] == 0x2:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_12100:8 | O1 | — |  | yes |
| V2 | SSA output | u_12108:4 | O2 | — |  | yes |
| V3 | SSA output | u_12028:1 | O3 | — |  | yes |
| V4 | local entry | RCX_this | — | — |  | yes |
| V5 | constant | 0x8:8 | — | 0x8 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x2:4 | — | 0x2 |  | yes |
| V8 | constant | 0x12005:8 | — | 0x12005 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
| V10 | constant | 0x10000:8 | — | 0x10000 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_this (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_12100:8 |
| RCX_this (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_12108:4 |
| RCX_this (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_12028:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX_this (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| handle_ped@ram:73728/g:19/call:73733:0 | 0 | O6 | V10 | 0x10000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function actor_player_guard

Entry: ram:0x21000; local graph revision: 20; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void guarded_actor_caller(Player *p, XXX *nested) {
    if (p->type == expected_type) {
        actor_access_X(p);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x21000 | 0 | INT_ADD | u_21100:8 | RCX_this, 0x8:8 |
| ram:0x21001 | 0 | LOAD | u_21108:4 | 0x1:8, u_21100:8 |
| ram:0x21002 | 0 | INT_EQUAL | u_21028:1 | u_21108:4, 0xa:4 |
| ram:0x21003 | 0 | CBRANCH | — | 0x21005:8, u_21028:1 |
| ram:0x21004 | 0 | RETURN | — | 0x0:8 |
| ram:0x21005 | 0 | CALL | — | 0x20000:8 |
| ram:0x21006 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F19_ENTRY([function entry])
F19_B1["B1\nram:0x21000 … ram:0x21003\nops=4"]
F19_B2["B2\nram:0x21004 … ram:0x21004\nops=1"]
F19_B3["B3\nram:0x21005 … ram:0x21005\nops=1"]
F19_B4["B4\nram:0x21006 … ram:0x21006\nops=1"]
F19_ENTRY -->|entry e1| F19_B1
F19_B1 -->|e2 taken / in-slot 0| F19_B3
F19_B1 -->|e3 fallthrough / in-slot 0| F19_B2
F19_B3 -->|e4 unconditional / in-slot 0| F19_B4
class F19_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_21108:4] == 0xa:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_21108:4] != 0xa:4 | no |
| e4 | B3 | 0 | B4 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F19_V4["V4 local entry\nRCX_this"]
class F19_V4 entryPoint;
F19_V5["V5 constant\n0x8:8\n0x8"]
class F19_V5 constantValue;
F19_V6["V6 constant\n0x1:8\n0x1"]
class F19_V6 constantValue;
F19_V7["V7 constant\n0xa:4\n0xa"]
class F19_V7 constantValue;
F19_V8["V8 constant\n0x21005:8\n0x21005"]
class F19_V8 constantValue;
F19_V9["V9 constant\n0x0:8\n0x0"]
class F19_V9 constantValue;
F19_V10["V10 constant\n0x20000:8\n0x20000"]
class F19_V10 constantValue;
F19_O1["O1 INT_ADD\nB1"]
F19_O2["O2 LOAD\nB1"]
class F19_O2 loadStoreOperation;
F19_O3["O3 INT_EQUAL\nB1"]
F19_O4["O4 CBRANCH\nB1"]
F19_O5["O5 RETURN\nB2"]
F19_O6["O6 CALL\nB3"]
F19_O7["O7 RETURN\nB4"]
F19_V4 -->|input 0| F19_O1
F19_V5 -->|input 1| F19_O1
F19_V6 -->|input 0| F19_O2
F19_O1 -->|writes u_21100:8 / input 1| F19_O2
F19_O2 -->|writes u_21108:4 / input 0| F19_O3
F19_V7 -->|input 1| F19_O3
F19_V8 -->|input 0| F19_O4
F19_O3 -->|writes u_21028:1 / input 1| F19_O4
F19_V9 -->|input 0| F19_O5
F19_V10 -->|input 0| F19_O6
F19_V9 -->|input 0| F19_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x21000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x21001 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x21002 + 0 | INT_EQUAL | V2, V7 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x21003 + 0 | CBRANCH | V8, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x21004 + 0 | RETURN | V9 | — | (true && value:v2[u_21108:4] != 0xa:4) | exact under CFG |
| O6 | B3 | ram:0x21005 + 0 | CALL | V10 | — | (true && value:v2[u_21108:4] == 0xa:4) | exact under CFG |
| O7 | B4 | ram:0x21006 + 0 | RETURN | V9 | — | (true && value:v2[u_21108:4] == 0xa:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_21100:8 | O1 | — |  | yes |
| V2 | SSA output | u_21108:4 | O2 | — |  | yes |
| V3 | SSA output | u_21028:1 | O3 | — |  | yes |
| V4 | local entry | RCX_this | — | — |  | yes |
| V5 | constant | 0x8:8 | — | 0x8 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0xa:4 | — | 0xa |  | yes |
| V8 | constant | 0x21005:8 | — | 0x21005 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
| V10 | constant | 0x20000:8 | — | 0x20000 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_this (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_21100:8 |
| RCX_this (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_21108:4 |
| RCX_this (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_21028:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX_this (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| actor_player_guard@ram:135168/g:20/call:135173:0 | 0 | O6 | V10 | 0x20000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function actor_npc_guard

Entry: ram:0x22000; local graph revision: 21; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void guarded_actor_caller(Actor *p) {
    if (p->type == expected_type) {
        actor_access_X(p);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x22000 | 0 | INT_ADD | u_22100:8 | RCX_this, 0x8:8 |
| ram:0x22001 | 0 | LOAD | u_22108:4 | 0x1:8, u_22100:8 |
| ram:0x22002 | 0 | INT_EQUAL | u_22028:1 | u_22108:4, 0xb:4 |
| ram:0x22003 | 0 | CBRANCH | — | 0x22005:8, u_22028:1 |
| ram:0x22004 | 0 | RETURN | — | 0x0:8 |
| ram:0x22005 | 0 | CALL | — | 0x20000:8 |
| ram:0x22006 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F20_ENTRY([function entry])
F20_B1["B1\nram:0x22000 … ram:0x22003\nops=4"]
F20_B2["B2\nram:0x22004 … ram:0x22004\nops=1"]
F20_B3["B3\nram:0x22005 … ram:0x22005\nops=1"]
F20_B4["B4\nram:0x22006 … ram:0x22006\nops=1"]
F20_ENTRY -->|entry e1| F20_B1
F20_B1 -->|e2 taken / in-slot 0| F20_B3
F20_B1 -->|e3 fallthrough / in-slot 0| F20_B2
F20_B3 -->|e4 unconditional / in-slot 0| F20_B4
class F20_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_22108:4] == 0xb:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_22108:4] != 0xb:4 | no |
| e4 | B3 | 0 | B4 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F20_V4["V4 local entry\nRCX_this"]
class F20_V4 entryPoint;
F20_V5["V5 constant\n0x8:8\n0x8"]
class F20_V5 constantValue;
F20_V6["V6 constant\n0x1:8\n0x1"]
class F20_V6 constantValue;
F20_V7["V7 constant\n0xb:4\n0xb"]
class F20_V7 constantValue;
F20_V8["V8 constant\n0x22005:8\n0x22005"]
class F20_V8 constantValue;
F20_V9["V9 constant\n0x0:8\n0x0"]
class F20_V9 constantValue;
F20_V10["V10 constant\n0x20000:8\n0x20000"]
class F20_V10 constantValue;
F20_O1["O1 INT_ADD\nB1"]
F20_O2["O2 LOAD\nB1"]
class F20_O2 loadStoreOperation;
F20_O3["O3 INT_EQUAL\nB1"]
F20_O4["O4 CBRANCH\nB1"]
F20_O5["O5 RETURN\nB2"]
F20_O6["O6 CALL\nB3"]
F20_O7["O7 RETURN\nB4"]
F20_V4 -->|input 0| F20_O1
F20_V5 -->|input 1| F20_O1
F20_V6 -->|input 0| F20_O2
F20_O1 -->|writes u_22100:8 / input 1| F20_O2
F20_O2 -->|writes u_22108:4 / input 0| F20_O3
F20_V7 -->|input 1| F20_O3
F20_V8 -->|input 0| F20_O4
F20_O3 -->|writes u_22028:1 / input 1| F20_O4
F20_V9 -->|input 0| F20_O5
F20_V10 -->|input 0| F20_O6
F20_V9 -->|input 0| F20_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x22000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x22001 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x22002 + 0 | INT_EQUAL | V2, V7 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x22003 + 0 | CBRANCH | V8, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x22004 + 0 | RETURN | V9 | — | (true && value:v2[u_22108:4] != 0xb:4) | exact under CFG |
| O6 | B3 | ram:0x22005 + 0 | CALL | V10 | — | (true && value:v2[u_22108:4] == 0xb:4) | exact under CFG |
| O7 | B4 | ram:0x22006 + 0 | RETURN | V9 | — | (true && value:v2[u_22108:4] == 0xb:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_22100:8 | O1 | — |  | yes |
| V2 | SSA output | u_22108:4 | O2 | — |  | yes |
| V3 | SSA output | u_22028:1 | O3 | — |  | yes |
| V4 | local entry | RCX_this | — | — |  | yes |
| V5 | constant | 0x8:8 | — | 0x8 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0xb:4 | — | 0xb |  | yes |
| V8 | constant | 0x22005:8 | — | 0x22005 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
| V10 | constant | 0x20000:8 | — | 0x20000 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_this (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_22100:8 |
| RCX_this (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_22108:4 |
| RCX_this (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_22028:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX_this (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| actor_npc_guard@ram:139264/g:21/call:139269:0 | 0 | O6 | V10 | 0x20000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function construct_vehicle_guarded

Entry: ram:0x17000; local graph revision: 22; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void construct_vehicle_guarded(Vehicle *self, XXX *nested) {
    if (self->type == 1) {
        vehicle_constructor(self, nested);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x17000 | 0 | INT_ADD | u_17100:8 | RCX_this, 0x8:8 |
| ram:0x17001 | 0 | LOAD | u_17108:4 | 0x1:8, u_17100:8 |
| ram:0x17002 | 0 | INT_EQUAL | u_17028:1 | u_17108:4, 0x1:4 |
| ram:0x17003 | 0 | CBRANCH | — | 0x17005:8, u_17028:1 |
| ram:0x17004 | 0 | RETURN | — | 0x0:8 |
| ram:0x17005 | 0 | CALL | — | 0x16200:8 |
| ram:0x17006 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F21_ENTRY([function entry])
F21_B1["B1\nram:0x17000 … ram:0x17003\nops=4"]
F21_B2["B2\nram:0x17004 … ram:0x17004\nops=1"]
F21_B3["B3\nram:0x17005 … ram:0x17005\nops=1"]
F21_B4["B4\nram:0x17006 … ram:0x17006\nops=1"]
F21_ENTRY -->|entry e1| F21_B1
F21_B1 -->|e2 taken / in-slot 0| F21_B3
F21_B1 -->|e3 fallthrough / in-slot 0| F21_B2
F21_B3 -->|e4 unconditional / in-slot 0| F21_B4
class F21_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_17108:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_17108:4] != 0x1:4 | no |
| e4 | B3 | 0 | B4 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F21_V4["V4 local entry\nRCX_this"]
class F21_V4 entryPoint;
F21_V5["V5 constant\n0x8:8\n0x8"]
class F21_V5 constantValue;
F21_V6["V6 constant\n0x1:8\n0x1"]
class F21_V6 constantValue;
F21_V7["V7 constant\n0x1:4\n0x1"]
class F21_V7 constantValue;
F21_V8["V8 constant\n0x17005:8\n0x17005"]
class F21_V8 constantValue;
F21_V9["V9 constant\n0x0:8\n0x0"]
class F21_V9 constantValue;
F21_V10["V10 constant\n0x16200:8\n0x16200"]
class F21_V10 constantValue;
F21_O1["O1 INT_ADD\nB1"]
F21_O2["O2 LOAD\nB1"]
class F21_O2 loadStoreOperation;
F21_O3["O3 INT_EQUAL\nB1"]
F21_O4["O4 CBRANCH\nB1"]
F21_O5["O5 RETURN\nB2"]
F21_O6["O6 CALL\nB3"]
F21_O7["O7 RETURN\nB4"]
F21_V4 -->|input 0| F21_O1
F21_V5 -->|input 1| F21_O1
F21_V6 -->|input 0| F21_O2
F21_O1 -->|writes u_17100:8 / input 1| F21_O2
F21_O2 -->|writes u_17108:4 / input 0| F21_O3
F21_V7 -->|input 1| F21_O3
F21_V8 -->|input 0| F21_O4
F21_O3 -->|writes u_17028:1 / input 1| F21_O4
F21_V9 -->|input 0| F21_O5
F21_V10 -->|input 0| F21_O6
F21_V9 -->|input 0| F21_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x17000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x17001 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x17002 + 0 | INT_EQUAL | V2, V7 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x17003 + 0 | CBRANCH | V8, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x17004 + 0 | RETURN | V9 | — | (true && value:v2[u_17108:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x17005 + 0 | CALL | V10 | — | (true && value:v2[u_17108:4] == 0x1:4) | exact under CFG |
| O7 | B4 | ram:0x17006 + 0 | RETURN | V9 | — | (true && value:v2[u_17108:4] == 0x1:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_17100:8 | O1 | — |  | yes |
| V2 | SSA output | u_17108:4 | O2 | — |  | yes |
| V3 | SSA output | u_17028:1 | O3 | — |  | yes |
| V4 | local entry | RCX_this | — | — |  | yes |
| V5 | constant | 0x8:8 | — | 0x8 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x1:4 | — | 0x1 |  | yes |
| V8 | constant | 0x17005:8 | — | 0x17005 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
| V10 | constant | 0x16200:8 | — | 0x16200 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_this (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_17100:8 |
| RCX_this (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_17108:4 |
| RCX_this (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_17028:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX_this (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| construct_vehicle_guarded@ram:94208/g:22/call:94213:0 | 0 | O6 | V10 | 0x16200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function construct_player_guarded

Entry: ram:0x27000; local graph revision: 23; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void construct_player_guarded(Player *self, XXX *nested) {
    if (self->type == 10) {
        player_constructor(self, nested);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x27000 | 0 | INT_ADD | u_27100:8 | RCX_this, 0x8:8 |
| ram:0x27001 | 0 | LOAD | u_27108:4 | 0x1:8, u_27100:8 |
| ram:0x27002 | 0 | INT_EQUAL | u_27028:1 | u_27108:4, 0xa:4 |
| ram:0x27003 | 0 | CBRANCH | — | 0x27005:8, u_27028:1 |
| ram:0x27004 | 0 | RETURN | — | 0x0:8 |
| ram:0x27005 | 0 | CALL | — | 0x26100:8 |
| ram:0x27006 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F22_ENTRY([function entry])
F22_B1["B1\nram:0x27000 … ram:0x27003\nops=4"]
F22_B2["B2\nram:0x27004 … ram:0x27004\nops=1"]
F22_B3["B3\nram:0x27005 … ram:0x27005\nops=1"]
F22_B4["B4\nram:0x27006 … ram:0x27006\nops=1"]
F22_ENTRY -->|entry e1| F22_B1
F22_B1 -->|e2 taken / in-slot 0| F22_B3
F22_B1 -->|e3 fallthrough / in-slot 0| F22_B2
F22_B3 -->|e4 unconditional / in-slot 0| F22_B4
class F22_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_27108:4] == 0xa:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_27108:4] != 0xa:4 | no |
| e4 | B3 | 0 | B4 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F22_V4["V4 local entry\nRCX_this"]
class F22_V4 entryPoint;
F22_V5["V5 constant\n0x8:8\n0x8"]
class F22_V5 constantValue;
F22_V6["V6 constant\n0x1:8\n0x1"]
class F22_V6 constantValue;
F22_V7["V7 constant\n0xa:4\n0xa"]
class F22_V7 constantValue;
F22_V8["V8 constant\n0x27005:8\n0x27005"]
class F22_V8 constantValue;
F22_V9["V9 constant\n0x0:8\n0x0"]
class F22_V9 constantValue;
F22_V10["V10 constant\n0x26100:8\n0x26100"]
class F22_V10 constantValue;
F22_O1["O1 INT_ADD\nB1"]
F22_O2["O2 LOAD\nB1"]
class F22_O2 loadStoreOperation;
F22_O3["O3 INT_EQUAL\nB1"]
F22_O4["O4 CBRANCH\nB1"]
F22_O5["O5 RETURN\nB2"]
F22_O6["O6 CALL\nB3"]
F22_O7["O7 RETURN\nB4"]
F22_V4 -->|input 0| F22_O1
F22_V5 -->|input 1| F22_O1
F22_V6 -->|input 0| F22_O2
F22_O1 -->|writes u_27100:8 / input 1| F22_O2
F22_O2 -->|writes u_27108:4 / input 0| F22_O3
F22_V7 -->|input 1| F22_O3
F22_V8 -->|input 0| F22_O4
F22_O3 -->|writes u_27028:1 / input 1| F22_O4
F22_V9 -->|input 0| F22_O5
F22_V10 -->|input 0| F22_O6
F22_V9 -->|input 0| F22_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x27000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x27001 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x27002 + 0 | INT_EQUAL | V2, V7 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x27003 + 0 | CBRANCH | V8, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x27004 + 0 | RETURN | V9 | — | (true && value:v2[u_27108:4] != 0xa:4) | exact under CFG |
| O6 | B3 | ram:0x27005 + 0 | CALL | V10 | — | (true && value:v2[u_27108:4] == 0xa:4) | exact under CFG |
| O7 | B4 | ram:0x27006 + 0 | RETURN | V9 | — | (true && value:v2[u_27108:4] == 0xa:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_27100:8 | O1 | — |  | yes |
| V2 | SSA output | u_27108:4 | O2 | — |  | yes |
| V3 | SSA output | u_27028:1 | O3 | — |  | yes |
| V4 | local entry | RCX_this | — | — |  | yes |
| V5 | constant | 0x8:8 | — | 0x8 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0xa:4 | — | 0xa |  | yes |
| V8 | constant | 0x27005:8 | — | 0x27005 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
| V10 | constant | 0x26100:8 | — | 0x26100 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_this (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX_this (register offset 0x8, 8 bytes) |
| RCX_this (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_27100:8 |
| RCX_this (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_27108:4 |
| RCX_this (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_27028:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX_this (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| construct_player_guarded@ram:159744/g:23/call:159749:0 | 0 | O6 | V10 | 0x26100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function entity_parameter_B

Entry: ram:0x13000; local graph revision: 24; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void entity_parameter_relay(Entity *p) {
    entity_access_X(p);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13000 | 0 | CALL | — | 0x10000:8 |
| ram:0x13001 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F23_ENTRY([function entry])
F23_B1["B1\nram:0x13000 … ram:0x13000\nops=1"]
F23_B2["B2\nram:0x13001 … ram:0x13001\nops=1"]
F23_ENTRY -->|entry e1| F23_B1
F23_B1 -->|e2 unconditional / in-slot 0| F23_B2
class F23_ENTRY entryPoint;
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
F23_V1["V1 constant\n0x10000:8\n0x10000"]
class F23_V1 constantValue;
F23_V2["V2 constant\n0x0:8\n0x0"]
class F23_V2 constantValue;
F23_O1["O1 CALL\nB1"]
F23_O2["O2 RETURN\nB2"]
F23_V1 -->|input 0| F23_O1
F23_V2 -->|input 0| F23_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x13000 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x13001 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x10000:8 | — | 0x10000 |  | yes |
| V2 | constant | 0x0:8 | — | 0x0 |  | yes |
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

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| entity_parameter_B@ram:77824/g:24/call:77824:0 | 0 | O1 | V1 | 0x10000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function entity_parameter_A

Entry: ram:0x13100; local graph revision: 25; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void entity_parameter_relay(Entity *p) {
    entity_access_X(p);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13100 | 0 | CALL | — | 0x13000:8 |
| ram:0x13101 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F24_ENTRY([function entry])
F24_B1["B1\nram:0x13100 … ram:0x13100\nops=1"]
F24_B2["B2\nram:0x13101 … ram:0x13101\nops=1"]
F24_ENTRY -->|entry e1| F24_B1
F24_B1 -->|e2 unconditional / in-slot 0| F24_B2
class F24_ENTRY entryPoint;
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
F24_V1["V1 constant\n0x13000:8\n0x13000"]
class F24_V1 constantValue;
F24_V2["V2 constant\n0x0:8\n0x0"]
class F24_V2 constantValue;
F24_O1["O1 CALL\nB1"]
F24_O2["O2 RETURN\nB2"]
F24_V1 -->|input 0| F24_O1
F24_V2 -->|input 0| F24_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x13100 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x13101 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x13000:8 | — | 0x13000 |  | yes |
| V2 | constant | 0x0:8 | — | 0x0 |  | yes |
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

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| entity_parameter_A@ram:78080/g:25/call:78080:0 | 0 | O1 | V1 | 0x13000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function entity_return_B

Entry: ram:0x14100; local graph revision: 26; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t entity_return_method(Entity *p) {
    return p->id;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x14100 | 0 | CALL | — | 0x14000:8 |
| ram:0x14101 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F25_ENTRY([function entry])
F25_B1["B1\nram:0x14100 … ram:0x14100\nops=1"]
F25_B2["B2\nram:0x14101 … ram:0x14101\nops=1"]
F25_ENTRY -->|entry e1| F25_B1
F25_B1 -->|e2 unconditional / in-slot 0| F25_B2
class F25_ENTRY entryPoint;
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
F25_V1["V1 constant\n0x14000:8\n0x14000"]
class F25_V1 constantValue;
F25_V2["V2 constant\n0x0:8\n0x0"]
class F25_V2 constantValue;
F25_O1["O1 CALL\nB1"]
F25_O2["O2 RETURN\nB2"]
F25_V1 -->|input 0| F25_O1
F25_V2 -->|input 0| F25_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x14100 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x14101 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x14000:8 | — | 0x14000 |  | yes |
| V2 | constant | 0x0:8 | — | 0x0 |  | yes |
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

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| entity_return_B@ram:82176/g:26/call:82176:0 | 0 | O1 | V1 | 0x14000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function entity_return_A

Entry: ram:0x14200; local graph revision: 27; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t entity_return_method(Entity *p) {
    return p->id;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x14200 | 0 | CALL | — | 0x14100:8 |
| ram:0x14201 | 0 | COPY | u_14220:8 | RAX |
| ram:0x14202 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F26_ENTRY([function entry])
F26_B1["B1\nram:0x14200 … ram:0x14200\nops=1"]
F26_B2["B2\nram:0x14201 … ram:0x14202\nops=2"]
F26_ENTRY -->|entry e1| F26_B1
F26_B1 -->|e2 unconditional / in-slot 0| F26_B2
class F26_ENTRY entryPoint;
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
F26_V1["V1 call effect\nRAX"]
F26_V2["V2 SSA output\nu_14220:8"]
F26_V3["V3 constant\n0x14100:8\n0x14100"]
class F26_V3 constantValue;
F26_V4["V4 constant\n0x0:8\n0x0"]
class F26_V4 constantValue;
F26_O1["O1 CALL\nB1"]
F26_O2["O2 COPY\nB2"]
F26_O3["O3 RETURN\nB2"]
F26_V3 -->|input 0| F26_O1
F26_V1 -->|input 0| F26_O2
F26_O2 -->|writes u_14220:8| F26_V2
F26_V4 -->|input 0| F26_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x14200 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x14201 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x14202 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_14220:8 | O2 | — |  | yes |
| V3 | constant | 0x14100:8 | — | 0x14100 |  | yes |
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
| entity_return_A@ram:82432/g:27/call:82432:0 | 0 | O1 | V3 | 0x14100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function fifth_argument_caller

Entry: ram:0x40100; local graph revision: 28; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void fifth_argument_caller(void) {
    Payload payload;
    fifth_argument_method(0, 0, 0, 0, &payload);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x40100 | 0 | COPY | u_40108:8 | 0x710000:8 |
| ram:0x40101 | 0 | INT_ADD | u_40110:8 | RSP, 0x20:8 |
| ram:0x40102 | 0 | STORE | — | 0x1:8, u_40110:8, u_40108:8 |
| ram:0x40103 | 0 | CALL | — | 0x40000:8 |
| ram:0x40104 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F27_ENTRY([function entry])
F27_B1["B1\nram:0x40100 … ram:0x40103\nops=4"]
F27_B2["B2\nram:0x40104 … ram:0x40104\nops=1"]
F27_ENTRY -->|entry e1| F27_B1
F27_B1 -->|e2 unconditional / in-slot 0| F27_B2
class F27_ENTRY entryPoint;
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
F27_V3["V3 constant\n0x710000:8\n0x710000"]
class F27_V3 constantValue;
F27_V4["V4 local entry\nRSP"]
class F27_V4 entryPoint;
F27_V5["V5 constant\n0x20:8\n0x20"]
class F27_V5 constantValue;
F27_V6["V6 constant\n0x1:8\n0x1"]
class F27_V6 constantValue;
F27_V7["V7 constant\n0x40000:8\n0x40000"]
class F27_V7 constantValue;
F27_V8["V8 constant\n0x0:8\n0x0"]
class F27_V8 constantValue;
F27_O1["O1 COPY\nB1"]
F27_O2["O2 INT_ADD\nB1"]
F27_O3["O3 STORE\nB1"]
class F27_O3 loadStoreOperation;
F27_O4["O4 CALL\nB1"]
F27_O5["O5 RETURN\nB2"]
F27_V3 -->|input 0| F27_O1
F27_V4 -->|input 0| F27_O2
F27_V5 -->|input 1| F27_O2
F27_V6 -->|input 0| F27_O3
F27_O2 -->|writes u_40110:8 / input 1| F27_O3
F27_O1 -->|writes u_40108:8 / input 2| F27_O3
F27_V7 -->|input 0| F27_O4
F27_V8 -->|input 0| F27_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x40100 + 0 | COPY | V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x40101 + 0 | INT_ADD | V4, V5 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x40102 + 0 | STORE | V6, V2, V1 | — | true | exact under CFG |
| O4 | B1 | ram:0x40103 + 0 | CALL | V7 | — | true | exact under CFG |
| O5 | B2 | ram:0x40104 + 0 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_40108:8 | O1 | — |  | yes |
| V2 | SSA output | u_40110:8 | O2 | — |  | yes |
| V3 | constant | 0x710000:8 | — | 0x710000 |  | yes |
| V4 | local entry | RSP | — | — |  | yes |
| V5 | constant | 0x20:8 | — | 0x20 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x40000:8 | — | 0x40000 |  | yes |
| V8 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V4 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 STORE input[1] | V2 | u_40110:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| fifth_argument_caller@ram:262400/g:28/call:262403:0 | 0 | O4 | V7 | 0x40000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V2 | V1 | 8 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: entity_access_X / V9 SSA output / u_10208:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **12**; nodes: **11**; edges: **10**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F5_V8(["entity_access_X / V8 SSA output<br/>u_10200:8<br/>def O11"])
F5_V9(("entity_access_X / V9 SSA output<br/>u_10208:8<br/>def O12<br/>[TRAVERSAL ORIGIN]"))
class F5_V9 traversalOrigin;
F5_V29(["entity_access_X / V29 local entry<br/>RCX_this"])
class F5_V29 entryPoint;
F5_V31(["entity_access_X / V31 constant<br/>0x1:8<br/>0x1"])
class F5_V31 constantValue;
F5_V37(["entity_access_X / V37 constant<br/>0x20:8<br/>0x20"])
class F5_V37 constantValue;
F5_O11["entity_access_X / O11 INT_ADD<br/>ram:0x1000a<br/>writes u_10200:8<br/>inputs RCX_this, 0x20:8"]
F5_O12["entity_access_X / O12 LOAD<br/>ram:0x1000b<br/>writes u_10208:8<br/>inputs 0x1:8, u_10200:8"]
class F5_O12 loadStoreOperation;
F24_O1["entity_parameter_A / O1 CALL<br/>ram:0x13100<br/>inputs 0x13000:8"]
F23_O1["entity_parameter_B / O1 CALL<br/>ram:0x13000<br/>inputs 0x10000:8"]
F18_V4(["handle_ped / V4 local entry<br/>RCX_this"])
class F18_V4 entryPoint;
F17_V4(["handle_vehicle / V4 local entry<br/>RCX_this"])
class F17_V4 entryPoint;
F5_O12 -->|address / must| F5_V8
F5_O11 -->|value / def-use / must| F5_V29
F5_O12 -->|value / def-use / must| F5_V31
F5_O11 -->|value / def-use / must| F5_V37
F5_V8 -->|value / def-use / must| F5_O11
F5_V9 -->|value / def-use / must| F5_O12
F23_O1 -.->|call input / may| F24_O1
F5_V29 -.->|call input / may| F23_O1
F5_V29 -.->|call input / may / value:v2&#91;u_12108:4&#93; == 0x2:4| F18_V4
F5_V29 -.->|call input / may / value:v2&#91;u_11108:4&#93; == 0x1:4| F17_V4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F5_V9_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: entity_access_X / V31 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F5_V31 -.->|incomplete frontier| F5_V9_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F5_V9_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F5_V9(("entity_access_X / V9 SSA output<br/>u_10208:8<br/>def O12<br/>[TRAVERSAL ORIGIN]"))
class F5_V9 traversalOrigin;
F5_V10(["entity_access_X / V10 SSA output<br/>u_10210:8<br/>def O13"])
F5_O13["entity_access_X / O13 COPY<br/>ram:0x1000c<br/>writes u_10210:8<br/>inputs u_10208:8"]
F5_V9 -->|value / def-use / must| F5_O13
F5_O13 -->|value / def-use / must| F5_V10
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: entity_return_A / V1 call effect / RAX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **13**; nodes: **12**; edges: **13**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F26_V1(("entity_return_A / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F26_V1 traversalOrigin;
F26_O1["entity_return_A / O1 CALL<br/>ram:0x14200<br/>inputs 0x14100:8"]
F25_O1["entity_return_B / O1 CALL<br/>ram:0x14100<br/>inputs 0x14000:8"]
F9_V1(["entity_return_C / V1 SSA output<br/>u_14100:8<br/>def O1"])
F9_V2(["entity_return_C / V2 SSA output<br/>u_14108:8<br/>def O2"])
F9_V3(["entity_return_C / V3 SSA output<br/>RAX<br/>def O3"])
F9_V4(["entity_return_C / V4 local entry<br/>RCX_this"])
class F9_V4 entryPoint;
F9_V5(["entity_return_C / V5 constant<br/>0x0:8<br/>0x0"])
class F9_V5 constantValue;
F9_V6(["entity_return_C / V6 constant<br/>0x1:8<br/>0x1"])
class F9_V6 constantValue;
F9_O1["entity_return_C / O1 INT_ADD<br/>ram:0x14000<br/>writes u_14100:8<br/>inputs RCX_this, 0x0:8"]
F9_O2["entity_return_C / O2 LOAD<br/>ram:0x14001<br/>writes u_14108:8<br/>inputs 0x1:8, u_14100:8"]
class F9_O2 loadStoreOperation;
F9_O3["entity_return_C / O3 COPY<br/>ram:0x14002<br/>writes RAX<br/>inputs u_14108:8"]
F26_V1 -.->|call effect / return state / may / &#40;target&#40;entity_return_B@ram:82176&#41; &amp;&amp; target&#40;entity_return_C@ram:81920&#41;&#41;| F26_O1
F25_O1 -.->|call input / may / &#40;target&#40;entity_return_B@ram:82176&#41; &amp;&amp; target&#40;entity_return_C@ram:81920&#41;&#41;| F26_O1
F26_O1 -.->|call effect / return state / may / &#40;target&#40;entity_return_B@ram:82176&#41; &amp;&amp; target&#40;entity_return_C@ram:81920&#41;&#41;| F25_O1
F9_V4 -.->|call input / may / &#40;target&#40;entity_return_B@ram:82176&#41; &amp;&amp; target&#40;entity_return_C@ram:81920&#41;&#41; / call chain entity_return_A@ram:82432/g:27/call:82432:0| F25_O1
F9_O2 -->|address / must / &#40;target&#40;entity_return_B@ram:82176&#41; &amp;&amp; target&#40;entity_return_C@ram:81920&#41;&#41; / call chain entity_return_A@ram:82432/g:27/call:82432:0 -&gt; entity_return_B@ram:82176/g:26/call:82176:0| F9_V1
F9_O3 -->|value / def-use / must / &#40;target&#40;entity_return_B@ram:82176&#41; &amp;&amp; target&#40;entity_return_C@ram:81920&#41;&#41; / call chain entity_return_A@ram:82432/g:27/call:82432:0 -&gt; entity_return_B@ram:82176/g:26/call:82176:0| F9_V2
F25_O1 -.->|call effect / return state / may / &#40;target&#40;entity_return_B@ram:82176&#41; &amp;&amp; target&#40;entity_return_C@ram:81920&#41;&#41;| F9_V3
F9_O1 -->|value / def-use / must / &#40;target&#40;entity_return_B@ram:82176&#41; &amp;&amp; target&#40;entity_return_C@ram:81920&#41;&#41; / call chain entity_return_A@ram:82432/g:27/call:82432:0 -&gt; entity_return_B@ram:82176/g:26/call:82176:0| F9_V4
F9_O1 -->|value / def-use / must / &#40;target&#40;entity_return_B@ram:82176&#41; &amp;&amp; target&#40;entity_return_C@ram:81920&#41;&#41; / call chain entity_return_A@ram:82432/g:27/call:82432:0 -&gt; entity_return_B@ram:82176/g:26/call:82176:0| F9_V5
F9_O2 -->|value / def-use / must / &#40;target&#40;entity_return_B@ram:82176&#41; &amp;&amp; target&#40;entity_return_C@ram:81920&#41;&#41; / call chain entity_return_A@ram:82432/g:27/call:82432:0 -&gt; entity_return_B@ram:82176/g:26/call:82176:0| F9_V6
F9_V1 -->|value / def-use / must / &#40;target&#40;entity_return_B@ram:82176&#41; &amp;&amp; target&#40;entity_return_C@ram:81920&#41;&#41; / call chain entity_return_A@ram:82432/g:27/call:82432:0 -&gt; entity_return_B@ram:82176/g:26/call:82176:0| F9_O1
F9_V2 -->|value / def-use / must / &#40;target&#40;entity_return_B@ram:82176&#41; &amp;&amp; target&#40;entity_return_C@ram:81920&#41;&#41; / call chain entity_return_A@ram:82432/g:27/call:82432:0 -&gt; entity_return_B@ram:82176/g:26/call:82176:0| F9_O2
F9_V3 -->|value / def-use / must / &#40;target&#40;entity_return_B@ram:82176&#41; &amp;&amp; target&#40;entity_return_C@ram:81920&#41;&#41; / call chain entity_return_A@ram:82432/g:27/call:82432:0 -&gt; entity_return_B@ram:82176/g:26/call:82176:0| F9_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F26_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: entity_return_C / V6 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F9_V6 -.->|incomplete frontier| F26_V1_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F26_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F26_V1(("entity_return_A / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F26_V1 traversalOrigin;
F26_V2(["entity_return_A / V2 SSA output<br/>u_14220:8<br/>def O2"])
F26_O2["entity_return_A / O2 COPY<br/>ram:0x14201<br/>writes u_14220:8<br/>inputs RAX"]
F26_V1 -->|value / def-use / must| F26_O2
F26_O2 -->|value / def-use / must| F26_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 3: camera_sample / V8 SSA output / u_30118:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **20**; nodes: **18**; edges: **19**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F10_V4(["camera_sample / V4 SSA output<br/>u_30030:8<br/>def O4"])
F10_V5(["camera_sample / V5 SSA output<br/>u_30100:8<br/>def O6"])
F10_V6(["camera_sample / V6 SSA output<br/>u_30108:8<br/>def O7"])
F10_V7(["camera_sample / V7 SSA output<br/>u_30110:8<br/>def O8"])
F10_V8(("camera_sample / V8 SSA output<br/>u_30118:4<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F10_V8 traversalOrigin;
F10_V10(["camera_sample / V10 local entry<br/>RCX_this"])
class F10_V10 entryPoint;
F10_V12(["camera_sample / V12 constant<br/>0x1:8<br/>0x1"])
class F10_V12 constantValue;
F10_V13(["camera_sample / V13 constant<br/>0x8:8<br/>0x8"])
class F10_V13 constantValue;
F10_V14(["camera_sample / V14 constant<br/>0xcafe:4<br/>0xcafe"])
class F10_V14 constantValue;
F10_V15(["camera_sample / V15 constant<br/>0x40:8<br/>0x40"])
class F10_V15 constantValue;
F10_V16(["camera_sample / V16 local entry<br/>RDX_index"])
class F10_V16 entryPoint;
F10_V17(["camera_sample / V17 constant<br/>0x4:8<br/>0x4"])
class F10_V17 constantValue;
F10_O4["camera_sample / O4 INT_ADD<br/>ram:0x30003<br/>writes u_30030:8<br/>inputs RCX_this, 0x8:8"]
F10_O5["camera_sample / O5 STORE<br/>ram:0x30004<br/>inputs 0x1:8, u_30030:8, 0xcafe:4"]
class F10_O5 loadStoreOperation;
F10_O6["camera_sample / O6 INT_ADD<br/>ram:0x30005<br/>writes u_30100:8<br/>inputs RCX_this, 0x40:8"]
F10_O7["camera_sample / O7 INT_MULT<br/>ram:0x30006<br/>writes u_30108:8<br/>inputs RDX_index, 0x4:8"]
F10_O8["camera_sample / O8 INT_ADD<br/>ram:0x30007<br/>writes u_30110:8<br/>inputs u_30100:8, u_30108:8"]
F10_O9["camera_sample / O9 LOAD<br/>ram:0x30008<br/>writes u_30118:4<br/>inputs 0x1:8, u_30110:8"]
class F10_O9 loadStoreOperation;
F10_O5 -->|address / must| F10_V4
F10_O8 -->|value / def-use / must| F10_V5
F10_O8 -->|value / def-use / must| F10_V6
F10_O9 -->|address / must| F10_V7
F10_O4 -->|value / def-use / must| F10_V10
F10_O6 -->|value / def-use / must| F10_V10
F10_O5 -->|value / def-use / must| F10_V12
F10_O9 -->|value / def-use / must| F10_V12
F10_O4 -->|value / def-use / must| F10_V13
F10_O5 -->|value / def-use / must| F10_V14
F10_O6 -->|value / def-use / must| F10_V15
F10_O7 -->|value / def-use / must| F10_V16
F10_O7 -->|value / def-use / must| F10_V17
F10_V4 -->|value / def-use / must| F10_O4
F10_O9 -.->|memory contents / may| F10_O5
F10_V5 -->|value / def-use / must| F10_O6
F10_V6 -->|value / def-use / must| F10_O7
F10_V7 -->|value / def-use / must| F10_O8
F10_V8 -->|value / def-use / must| F10_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F10_V8_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: camera_sample / V13 constant<br/>0x8:8<br/>0x8<br/>guard: unknown<br/>certainty: unknown"}}
F10_V13 -.->|incomplete frontier| F10_V8_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F10_V8_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F10_V8(("camera_sample / V8 SSA output<br/>u_30118:4<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F10_V8 traversalOrigin;
F10_V9(["camera_sample / V9 SSA output<br/>u_30120:4<br/>def O10"])
F10_O10["camera_sample / O10 COPY<br/>ram:0x30009<br/>writes u_30120:4<br/>inputs u_30118:4"]
F10_V8 -->|value / def-use / must| F10_O10
F10_O10 -->|value / def-use / must| F10_V9
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 4: fifth_argument_method / V4 SSA output / u_40118:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **23**; nodes: **22**; edges: **24**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F27_V1(["fifth_argument_caller / V1 SSA output<br/>u_40108:8<br/>def O1"])
F27_V2(["fifth_argument_caller / V2 SSA output<br/>u_40110:8<br/>def O2"])
F27_V3(["fifth_argument_caller / V3 constant<br/>0x710000:8<br/>0x710000"])
class F27_V3 constantValue;
F27_V4(["fifth_argument_caller / V4 local entry<br/>RSP"])
class F27_V4 entryPoint;
F27_V5(["fifth_argument_caller / V5 constant<br/>0x20:8<br/>0x20"])
class F27_V5 constantValue;
F27_V6(["fifth_argument_caller / V6 constant<br/>0x1:8<br/>0x1"])
class F27_V6 constantValue;
F27_O1["fifth_argument_caller / O1 COPY<br/>ram:0x40100<br/>writes u_40108:8<br/>inputs 0x710000:8"]
F27_O2["fifth_argument_caller / O2 INT_ADD<br/>ram:0x40101<br/>writes u_40110:8<br/>inputs RSP, 0x20:8"]
F27_O3["fifth_argument_caller / O3 STORE<br/>ram:0x40102<br/>inputs 0x1:8, u_40110:8, u_40108:8"]
class F27_O3 loadStoreOperation;
F27_O4["fifth_argument_caller / O4 CALL<br/>ram:0x40103<br/>inputs 0x40000:8"]
F12_V1(["fifth_argument_method / V1 SSA output<br/>u_40100:8<br/>def O1"])
F12_V2(["fifth_argument_method / V2 SSA output<br/>u_40108:8<br/>def O2"])
F12_V3(["fifth_argument_method / V3 SSA output<br/>u_40110:8<br/>def O3"])
F12_V4(("fifth_argument_method / V4 SSA output<br/>u_40118:8<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F12_V4 traversalOrigin;
F12_V6(["fifth_argument_method / V6 local entry<br/>RSP"])
class F12_V6 entryPoint;
F12_V7(["fifth_argument_method / V7 constant<br/>0x28:8<br/>0x28"])
class F12_V7 constantValue;
F12_V8(["fifth_argument_method / V8 constant<br/>0x1:8<br/>0x1"])
class F12_V8 constantValue;
F12_V9(["fifth_argument_method / V9 constant<br/>0x40:8<br/>0x40"])
class F12_V9 constantValue;
F12_O1["fifth_argument_method / O1 INT_ADD<br/>ram:0x40000<br/>writes u_40100:8<br/>inputs RSP, 0x28:8"]
F12_O2["fifth_argument_method / O2 LOAD<br/>ram:0x40001<br/>writes u_40108:8<br/>inputs 0x1:8, u_40100:8"]
class F12_O2 loadStoreOperation;
F12_O3["fifth_argument_method / O3 INT_ADD<br/>ram:0x40002<br/>writes u_40110:8<br/>inputs u_40108:8, 0x40:8"]
F12_O4["fifth_argument_method / O4 LOAD<br/>ram:0x40003<br/>writes u_40118:8<br/>inputs 0x1:8, u_40110:8"]
class F12_O4 loadStoreOperation;
F27_O3 -->|value / def-use / must| F27_V1
F27_O3 -->|address / must| F27_V2
F27_O1 -->|value / def-use / must| F27_V3
F27_O2 -->|value / def-use / must| F27_V4
F12_V6 -.->|call input / may| F27_V4
F27_O2 -->|value / def-use / must| F27_V5
F27_O3 -->|value / def-use / must| F27_V6
F27_V1 -->|value / def-use / must| F27_O1
F27_V2 -->|value / def-use / must| F27_O2
F27_O4 -.->|call input / may / call chain fifth_argument_caller@ram:262400/g:28/call:262403:0| F27_O3
F12_O2 -.->|call input / may / call chain fifth_argument_caller@ram:262400/g:28/call:262403:0| F27_O4
F12_O2 -->|address / must| F12_V1
F12_O3 -->|value / def-use / must| F12_V2
F12_O4 -->|address / must| F12_V3
F12_O1 -->|value / def-use / must| F12_V6
F12_O1 -->|value / def-use / must| F12_V7
F12_O2 -->|value / def-use / must| F12_V8
F12_O4 -->|value / def-use / must| F12_V8
F12_O3 -->|value / def-use / must| F12_V9
F12_V1 -->|value / def-use / must| F12_O1
F12_V2 -->|value / def-use / must| F12_O2
F12_O4 -.->|memory contents / unknown| F12_O2
F12_V3 -->|value / def-use / must| F12_O3
F12_V4 -->|value / def-use / must| F12_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F12_V4_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: fifth_argument_caller / V6 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F27_V6 -.->|incomplete frontier| F12_V4_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F12_V4_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **8**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F12_V4(("fifth_argument_method / V4 SSA output<br/>u_40118:8<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F12_V4 traversalOrigin;
F12_V5(["fifth_argument_method / V5 SSA output<br/>register:0xa0:8<br/>def O5"])
F12_O5["fifth_argument_method / O5 COPY<br/>ram:0x40004<br/>writes register:0xa0:8<br/>inputs u_40118:8"]
F12_V4 -->|value / def-use / must| F12_O5
F12_O5 -->|value / def-use / must| F12_V5
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 5: fifth_argument_caller / V1 SSA output / u_40108:8

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F27_V1(("fifth_argument_caller / V1 SSA output<br/>u_40108:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F27_V1 traversalOrigin;
F27_V3(["fifth_argument_caller / V3 constant<br/>0x710000:8<br/>0x710000"])
class F27_V3 constantValue;
F27_O1["fifth_argument_caller / O1 COPY<br/>ram:0x40100<br/>writes u_40108:8<br/>inputs 0x710000:8"]
F27_O1 -->|value / def-use / must| F27_V3
F27_V1 -->|value / def-use / must| F27_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **15**; nodes: **11**; edges: **10**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F27_V1(("fifth_argument_caller / V1 SSA output<br/>u_40108:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F27_V1 traversalOrigin;
F27_O3["fifth_argument_caller / O3 STORE<br/>ram:0x40102<br/>inputs 0x1:8, u_40110:8, u_40108:8"]
class F27_O3 loadStoreOperation;
F27_O4["fifth_argument_caller / O4 CALL<br/>ram:0x40103<br/>inputs 0x40000:8"]
F12_V2(["fifth_argument_method / V2 SSA output<br/>u_40108:8<br/>def O2"])
F12_V3(["fifth_argument_method / V3 SSA output<br/>u_40110:8<br/>def O3"])
F12_V4(["fifth_argument_method / V4 SSA output<br/>u_40118:8<br/>def O4"])
F12_V5(["fifth_argument_method / V5 SSA output<br/>register:0xa0:8<br/>def O5"])
F12_O2["fifth_argument_method / O2 LOAD<br/>ram:0x40001<br/>writes u_40108:8<br/>inputs 0x1:8, u_40100:8"]
class F12_O2 loadStoreOperation;
F12_O3["fifth_argument_method / O3 INT_ADD<br/>ram:0x40002<br/>writes u_40110:8<br/>inputs u_40108:8, 0x40:8"]
F12_O4["fifth_argument_method / O4 LOAD<br/>ram:0x40003<br/>writes u_40118:8<br/>inputs 0x1:8, u_40110:8"]
class F12_O4 loadStoreOperation;
F12_O5["fifth_argument_method / O5 COPY<br/>ram:0x40004<br/>writes register:0xa0:8<br/>inputs u_40118:8"]
F27_V1 -->|value / def-use / must| F27_O3
F27_O3 -.->|call input / may / call chain fifth_argument_caller@ram:262400/g:28/call:262403:0| F27_O4
F27_O4 -.->|call input / may / call chain fifth_argument_caller@ram:262400/g:28/call:262403:0| F12_O2
F12_V2 -->|value / def-use / must / call chain fifth_argument_caller@ram:262400/g:28/call:262403:0| F12_O3
F12_V3 -->|address / must / call chain fifth_argument_caller@ram:262400/g:28/call:262403:0| F12_O4
F12_V4 -->|value / def-use / must / call chain fifth_argument_caller@ram:262400/g:28/call:262403:0| F12_O5
F12_O2 -->|value / def-use / must / call chain fifth_argument_caller@ram:262400/g:28/call:262403:0| F12_V2
F12_O3 -->|value / def-use / must / call chain fifth_argument_caller@ram:262400/g:28/call:262403:0| F12_V3
F12_O4 -->|value / def-use / must / call chain fifth_argument_caller@ram:262400/g:28/call:262403:0| F12_V4
F12_O5 -->|value / def-use / must / call chain fifth_argument_caller@ram:262400/g:28/call:262403:0| F12_V5
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 6: recursive_A / V3 SSA output / u_50108:4

#### Backward traversal

Completeness: **partial**; reason: `call_depth_budget`; traversed states: **19**; nodes: **10**; edges: **13**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F16_O1["recursion_driver / O1 CALL<br/>ram:0x50300<br/>inputs 0x50000:8"]
F13_V2(["recursive_A / V2 SSA output<br/>u_50100:8<br/>def O1"])
F13_V3(("recursive_A / V3 SSA output<br/>u_50108:4<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F13_V3 traversalOrigin;
F13_V8(["recursive_A / V8 local entry<br/>RCX_this"])
class F13_V8 entryPoint;
F13_V9(["recursive_A / V9 constant<br/>0x8:8<br/>0x8"])
class F13_V9 constantValue;
F13_V10(["recursive_A / V10 constant<br/>0x1:8<br/>0x1"])
class F13_V10 constantValue;
F13_O1["recursive_A / O1 INT_ADD<br/>ram:0x50000<br/>writes u_50100:8<br/>inputs RCX_this, 0x8:8"]
F13_O2["recursive_A / O2 LOAD<br/>ram:0x50001<br/>writes u_50108:4<br/>inputs 0x1:8, u_50100:8"]
class F13_O2 loadStoreOperation;
F14_O1["recursive_B / O1 CALL<br/>ram:0x50100<br/>inputs 0x50200:8"]
F15_O1["recursive_C / O1 CALL<br/>ram:0x50200<br/>inputs 0x50000:8"]
F13_V8 -.->|call input / may| F16_O1
F13_V8 -.->|call input / may / value:v4&#91;u_50010:4&#93; != 0x0:4| F16_O1
F13_O2 -->|address / must| F13_V2
F13_O1 -->|value / def-use / must| F13_V8
F14_O1 -.->|call input / may / value:v4&#91;u_50010:4&#93; != 0x0:4| F13_V8
F13_O1 -->|value / def-use / must| F13_V9
F13_O2 -->|value / def-use / must| F13_V10
F13_V2 -->|value / def-use / must| F13_O1
F13_V3 -->|value / def-use / must| F13_O2
F15_O1 -.->|call input / may| F14_O1
F15_O1 -.->|call input / may / value:v4&#91;u_50010:4&#93; != 0x0:4| F14_O1
F13_V8 -.->|call input / may| F15_O1
F13_V8 -.->|call input / may / value:v4&#91;u_50010:4&#93; != 0x0:4| F15_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F13_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_budget<br/>node: recursive_A / V10 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F13_V10 -.->|incomplete frontier| F13_V3_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F13_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **6**; nodes: **6**; edges: **5**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F13_V3(("recursive_A / V3 SSA output<br/>u_50108:4<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F13_V3 traversalOrigin;
F13_V4(["recursive_A / V4 SSA output<br/>u_50010:4<br/>def O3"])
F13_V5(["recursive_A / V5 SSA output<br/>u_50018:1<br/>def O4"])
F13_O3["recursive_A / O3 COPY<br/>ram:0x50002<br/>writes u_50010:4<br/>inputs u_50108:4"]
F13_O4["recursive_A / O4 INT_EQUAL<br/>ram:0x50003<br/>writes u_50018:1<br/>inputs u_50010:4, 0x0:4"]
F13_O5["recursive_A / O5 CBRANCH<br/>ram:0x50004<br/>inputs 0x50008:8, u_50018:1"]
F13_V3 -->|value / def-use / must| F13_O3
F13_V4 -->|value / def-use / must| F13_O4
F13_V5 -->|control / must| F13_O5
F13_O3 -->|value / def-use / must| F13_V4
F13_O4 -->|value / def-use / must| F13_V5
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
