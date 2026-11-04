# Global DFG Integration Report: CallsiteStackAddressTranslationKeepsCallsiteOffsetsSeparate

Two callsites pass different RSP-relative objects to one writer. The callee stores at RCX+4; exact query-time address rebasing maps RSP+0x104 and RSP+0x204 to that same callee range while preserving each call identity.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["stack_address_caller<br/>ram:0x4a80"])
CALL_F1(["stack_address_writer<br/>ram:0x4a90"])
CALL_F0 -->|O3 at ram:0x4a82 / direct| CALL_F1
CALL_F0 -->|O8 at ram:0x4a87 / direct| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| stack_address_caller | none | no | none |
| stack_address_writer | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| stack_address_caller | service default | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: unnamed register slice (register offset 0x10, 8 bytes)<br/>#1 scalar float: unnamed register slice (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: unnamed register slice (register offset 0x40, 8 bytes)<br/>#2 scalar float: unnamed register slice (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: unnamed register slice (register offset 0x48, 8 bytes)<br/>#3 scalar float: unnamed register slice (register offset 0x118, 8 bytes) | integer/pointer: unnamed register slice (register offset 0x0, 8 bytes)<br/>scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>vector: unnamed register slice (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | unnamed register slice (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), unnamed register slice (register offset 0x28, 8 bytes), unnamed register slice (register offset 0x30, 8 bytes), unnamed register slice (register offset 0x38, 8 bytes), unnamed register slice (register offset 0x60, 8 bytes), unnamed register slice (register offset 0x68, 8 bytes), unnamed register slice (register offset 0x70, 8 bytes), unnamed register slice (register offset 0x78, 8 bytes), unnamed register slice (register offset 0x130, 16 bytes), unnamed register slice (register offset 0x138, 16 bytes), unnamed register slice (register offset 0x140, 16 bytes), unnamed register slice (register offset 0x148, 16 bytes), unnamed register slice (register offset 0x150, 16 bytes), unnamed register slice (register offset 0x158, 16 bytes), unnamed register slice (register offset 0x160, 16 bytes), unnamed register slice (register offset 0x168, 16 bytes), unnamed register slice (register offset 0x170, 16 bytes), unnamed register slice (register offset 0x178, 16 bytes) |
| stack_address_writer | service default | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: unnamed register slice (register offset 0x10, 8 bytes)<br/>#1 scalar float: unnamed register slice (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: unnamed register slice (register offset 0x40, 8 bytes)<br/>#2 scalar float: unnamed register slice (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: unnamed register slice (register offset 0x48, 8 bytes)<br/>#3 scalar float: unnamed register slice (register offset 0x118, 8 bytes) | integer/pointer: unnamed register slice (register offset 0x0, 8 bytes)<br/>scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>vector: unnamed register slice (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | unnamed register slice (register offset 0x18, 8 bytes), unnamed register slice (register offset 0x20, 8 bytes), unnamed register slice (register offset 0x28, 8 bytes), unnamed register slice (register offset 0x30, 8 bytes), unnamed register slice (register offset 0x38, 8 bytes), unnamed register slice (register offset 0x60, 8 bytes), unnamed register slice (register offset 0x68, 8 bytes), unnamed register slice (register offset 0x70, 8 bytes), unnamed register slice (register offset 0x78, 8 bytes), unnamed register slice (register offset 0x130, 16 bytes), unnamed register slice (register offset 0x138, 16 bytes), unnamed register slice (register offset 0x140, 16 bytes), unnamed register slice (register offset 0x148, 16 bytes), unnamed register slice (register offset 0x150, 16 bytes), unnamed register slice (register offset 0x158, 16 bytes), unnamed register slice (register offset 0x160, 16 bytes), unnamed register slice (register offset 0x168, 16 bytes), unnamed register slice (register offset 0x170, 16 bytes), unnamed register slice (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| stack_address_caller | ram:0x4a80 | 3 | 11 | 18 | 2 | 2 | yes |
| stack_address_writer | ram:0x4a90 | 1 | 3 | 6 | 0 | 1 | yes |

## Query observations

- First invocation resolves caller RSP+0x104 to callee RCX+0x4 and returns the writer's exact 0x42 value.
- Second invocation keeps caller RSP+0x204 separate while mapping the same callee RCX+0x4 STORE.
- Both call-input observations preserve the distinct argument-producing SSA chains and their callsite identities.
- Backward and forward DFG traversals start from each caller object pointer and show its own CALL boundary.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| stack_address_caller@ram:19072/g:2/call:19074:0 | stack_address_writer | `RCX` | No direct callee LOAD supplied | stack_address_caller SSA output V4 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| stack_address_caller@ram:19072/g:2/call:19079:0 | stack_address_writer | `RCX` | No direct callee LOAD supplied | stack_address_caller SSA output V8 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function stack_address_caller

Entry: ram:0x4a80; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void stack_address_caller(void) {
    void stack_address_writer(uint8_t *object);
    uint8_t frame[0x300];
    uint8_t *first_object = &frame[0x100];
    stack_address_writer(first_object);
    uint32_t first = *(uint32_t *)&frame[0x104];
    uint8_t *second_object = &frame[0x200];
    stack_address_writer(second_object);
    uint32_t second = *(uint32_t *)&frame[0x204];
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x4a80 | 0 | INT_ADD | first object | RSP, 0x100:8 |
| ram:0x4a81 | 0 | COPY | RCX | first object |
| ram:0x4a82 | 0 | CALL | — | 0x4a90:8, RCX |
| ram:0x4a83 | 0 | INT_ADD | u_788:8 | RSP, 0x104:8 |
| ram:0x4a84 | 0 | LOAD | first field read | 0x1:8, u_788:8 |
| ram:0x4a85 | 0 | INT_ADD | second object | RSP, 0x200:8 |
| ram:0x4a86 | 0 | COPY | RCX | second object |
| ram:0x4a87 | 0 | CALL | — | 0x4a90:8, RCX |
| ram:0x4a88 | 0 | INT_ADD | u_7a0:8 | RSP, 0x204:8 |
| ram:0x4a89 | 0 | LOAD | second field read | 0x1:8, u_7a0:8 |
| ram:0x4a8a | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x4a80 … ram:0x4a82\nops=3"]
F0_B2["B2\nram:0x4a83 … ram:0x4a87\nops=5"]
F0_B3["B3\nram:0x4a88 … ram:0x4a8a\nops=3"]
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
F0_V1["V1 call effect\nRSP"]
F0_V2["V2 call effect\nRSP"]
F0_V6["V6 SSA output\nfirst field read"]
F0_V10["V10 SSA output\nsecond field read"]
F0_V11["V11 local entry\nRSP"]
class F0_V11 entryPoint;
F0_V12["V12 constant\n0x100:8\n0x100"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x4a90:8\n0x4a90"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x104:8\n0x104"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x1:8\n0x1"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x200:8\n0x200"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0x204:8\n0x204"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0x0:8\n0x0"]
class F0_V18 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 COPY\nB1"]
F0_O3["O3 CALL\nB1"]
F0_O4["O4 INT_ADD\nB2"]
F0_O5["O5 LOAD\nB2"]
class F0_O5 loadStoreOperation;
F0_O6["O6 INT_ADD\nB2"]
F0_O7["O7 COPY\nB2"]
F0_O8["O8 CALL\nB2"]
F0_O9["O9 INT_ADD\nB3"]
F0_O10["O10 LOAD\nB3"]
class F0_O10 loadStoreOperation;
F0_O11["O11 RETURN\nB3"]
F0_V11 -->|input 0| F0_O1
F0_V12 -->|input 1| F0_O1
F0_O1 -->|writes first object / input 0| F0_O2
F0_V13 -->|input 0| F0_O3
F0_O2 -->|writes RCX / input 1| F0_O3
F0_V1 -->|input 0| F0_O4
F0_V14 -->|input 1| F0_O4
F0_V15 -->|input 0| F0_O5
F0_O4 -->|writes u_788:8 / input 1| F0_O5
F0_O5 -->|writes first field read| F0_V6
F0_V1 -->|input 0| F0_O6
F0_V16 -->|input 1| F0_O6
F0_O6 -->|writes second object / input 0| F0_O7
F0_V13 -->|input 0| F0_O8
F0_O7 -->|writes RCX / input 1| F0_O8
F0_V2 -->|input 0| F0_O9
F0_V17 -->|input 1| F0_O9
F0_V15 -->|input 0| F0_O10
F0_O9 -->|writes u_7a0:8 / input 1| F0_O10
F0_O10 -->|writes second field read| F0_V10
F0_V18 -->|input 0| F0_O11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x4a80 + 0 | INT_ADD | V11, V12 | V3 | true | exact under CFG |
| O2 | B1 | ram:0x4a81 + 0 | COPY | V3 | V4 | true | exact under CFG |
| O3 | B1 | ram:0x4a82 + 0 | CALL | V13, V4 | — | true | exact under CFG |
| O4 | B2 | ram:0x4a83 + 0 | INT_ADD | V1, V14 | V5 | true | exact under CFG |
| O5 | B2 | ram:0x4a84 + 0 | LOAD | V15, V5 | V6 | true | exact under CFG |
| O6 | B2 | ram:0x4a85 + 0 | INT_ADD | V1, V16 | V7 | true | exact under CFG |
| O7 | B2 | ram:0x4a86 + 0 | COPY | V7 | V8 | true | exact under CFG |
| O8 | B2 | ram:0x4a87 + 0 | CALL | V13, V8 | — | true | exact under CFG |
| O9 | B3 | ram:0x4a88 + 0 | INT_ADD | V2, V17 | V9 | true | exact under CFG |
| O10 | B3 | ram:0x4a89 + 0 | LOAD | V15, V9 | V10 | true | exact under CFG |
| O11 | B3 | ram:0x4a8a + 0 | RETURN | V18 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSP | O3 | — |  | yes |
| V2 | call effect | RSP | O8 | — |  | yes |
| V3 | SSA output | first object | O1 | — |  | yes |
| V4 | SSA output | RCX | O2 | — |  | yes |
| V5 | SSA output | u_788:8 | O4 | — |  | yes |
| V6 | SSA output | first field read | O5 | — |  | yes |
| V7 | SSA output | second object | O6 | — |  | yes |
| V8 | SSA output | RCX | O7 | — |  | yes |
| V9 | SSA output | u_7a0:8 | O9 | — |  | yes |
| V10 | SSA output | second field read | O10 | — |  | yes |
| V11 | local entry | RSP | — | — |  | yes |
| V12 | constant | 0x100:8 | — | 0x100 |  | yes |
| V13 | constant | 0x4a90:8 | — | 0x4a90 |  | yes |
| V14 | constant | 0x104:8 | — | 0x104 |  | yes |
| V15 | constant | 0x1:8 | — | 0x1 |  | yes |
| V16 | constant | 0x200:8 | — | 0x200 |  | yes |
| V17 | constant | 0x204:8 | — | 0x204 |  | yes |
| V18 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_ADD input[0] | V11 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 COPY input[0] | V3 | first object |
| RSP (register offset 0x20, 8 bytes) | O3 CALL input[1] | V4 | RCX (register offset 0x8, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| stack_address_caller@ram:19072/g:2/call:19074:0 | 0 | O3 | V13 | 0x4a90 | virtual target/effect relation resolved at query time |
| stack_address_caller@ram:19072/g:2/call:19079:0 | 0 | O8 | V13 | 0x4a90 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O5 | LOAD | V5 | V6 | 4 | none observed | yes |
| M2 | O10 | LOAD | V9 | V10 | 4 | M1 | yes |

## Function stack_address_writer

Entry: ram:0x4a90; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void stack_address_writer(uint8_t *object) {
    *(uint32_t *)(object + 4) = 0x42;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x4a90 | 0 | INT_ADD | u_7b0:8 | RCX, 0x4:8 |
| ram:0x4a91 | 0 | STORE | — | 0x1:8, u_7b0:8, 0x42:4 |
| ram:0x4a92 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x4a90 … ram:0x4a92\nops=3"]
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
F1_V2["V2 local entry\nRCX"]
class F1_V2 entryPoint;
F1_V3["V3 constant\n0x4:8\n0x4"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x1:8\n0x1"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x42:4\n0x42"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x0:8\n0x0"]
class F1_V6 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 STORE\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 RETURN\nB1"]
F1_V2 -->|input 0| F1_O1
F1_V3 -->|input 1| F1_O1
F1_V4 -->|input 0| F1_O2
F1_O1 -->|writes u_7b0:8 / input 1| F1_O2
F1_V5 -->|input 2| F1_O2
F1_V6 -->|input 0| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x4a90 + 0 | INT_ADD | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x4a91 + 0 | STORE | V4, V1, V5 | — | true | exact under CFG |
| O3 | B1 | ram:0x4a92 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_7b0:8 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x4:8 | — | 0x4 |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | constant | 0x42:4 | — | 0x42 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V2 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_7b0:8 |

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
| M1 | O2 | STORE | V1 | V5 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: stack_address_caller / V3 SSA output / first object

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("stack_address_caller / V3 SSA output<br/>first object<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V11(["stack_address_caller / V11 local entry<br/>RSP"])
class F0_V11 entryPoint;
F0_V12(["stack_address_caller / V12 constant<br/>0x100:8<br/>0x100"])
class F0_V12 constantValue;
F0_O1["stack_address_caller / O1 INT_ADD<br/>ram:0x4a80<br/>writes first object<br/>inputs RSP, 0x100:8"]
F0_O1 -->|value / def-use / must| F0_V11
F0_O1 -->|value / def-use / must| F0_V12
F0_V3 -->|value / def-use / must| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **9**; nodes: **8**; edges: **8**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("stack_address_caller / V3 SSA output<br/>first object<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V4(["stack_address_caller / V4 SSA output<br/>RCX<br/>def O2"])
F0_O2["stack_address_caller / O2 COPY<br/>ram:0x4a81<br/>writes RCX<br/>inputs first object"]
F0_O3["stack_address_caller / O3 CALL<br/>ram:0x4a82<br/>inputs 0x4a90:8, RCX"]
F1_V1(["stack_address_writer / V1 SSA output<br/>u_7b0:8<br/>def O1"])
F1_V2(["stack_address_writer / V2 local entry<br/>RCX"])
class F1_V2 entryPoint;
F1_O1["stack_address_writer / O1 INT_ADD<br/>ram:0x4a90<br/>writes u_7b0:8<br/>inputs RCX, 0x4:8"]
F1_O2["stack_address_writer / O2 STORE<br/>ram:0x4a91<br/>inputs 0x1:8, u_7b0:8, 0x42:4"]
class F1_O2 loadStoreOperation;
F0_V3 -->|value / def-use / must| F0_O2
F0_V4 -->|value / def-use / must| F0_O3
F0_V4 -.->|call input / may / call chain stack_address_caller@ram:19072/g:2/call:19074:0| F1_V2
F0_O2 -->|value / def-use / must| F0_V4
F0_O3 -.->|call input / may / call chain stack_address_caller@ram:19072/g:2/call:19074:0| F1_V2
F1_V1 -->|address / must / call chain stack_address_caller@ram:19072/g:2/call:19074:0| F1_O2
F1_V2 -->|value / def-use / must / call chain stack_address_caller@ram:19072/g:2/call:19074:0| F1_O1
F1_O1 -->|value / def-use / must / call chain stack_address_caller@ram:19072/g:2/call:19074:0| F1_V1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: stack_address_caller / V7 SSA output / second object

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **6**; nodes: **5**; edges: **4**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["stack_address_caller / V1 call effect<br/>RSP<br/>def O3"])
F0_V7(("stack_address_caller / V7 SSA output<br/>second object<br/>def O6<br/>[TRAVERSAL ORIGIN]"))
class F0_V7 traversalOrigin;
F0_V11(["stack_address_caller / V11 local entry<br/>RSP"])
class F0_V11 entryPoint;
F0_V16(["stack_address_caller / V16 constant<br/>0x200:8<br/>0x200"])
class F0_V16 constantValue;
F0_O6["stack_address_caller / O6 INT_ADD<br/>ram:0x4a85<br/>writes second object<br/>inputs RSP, 0x200:8"]
F0_O6 -->|value / def-use / must| F0_V1
F0_V1 -.->|call effect / return state / may| F0_V11
F0_O6 -->|value / def-use / must| F0_V16
F0_V7 -->|value / def-use / must| F0_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V7_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V7_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **9**; nodes: **8**; edges: **8**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V7(("stack_address_caller / V7 SSA output<br/>second object<br/>def O6<br/>[TRAVERSAL ORIGIN]"))
class F0_V7 traversalOrigin;
F0_V8(["stack_address_caller / V8 SSA output<br/>RCX<br/>def O7"])
F0_O7["stack_address_caller / O7 COPY<br/>ram:0x4a86<br/>writes RCX<br/>inputs second object"]
F0_O8["stack_address_caller / O8 CALL<br/>ram:0x4a87<br/>inputs 0x4a90:8, RCX"]
F1_V1(["stack_address_writer / V1 SSA output<br/>u_7b0:8<br/>def O1"])
F1_V2(["stack_address_writer / V2 local entry<br/>RCX"])
class F1_V2 entryPoint;
F1_O1["stack_address_writer / O1 INT_ADD<br/>ram:0x4a90<br/>writes u_7b0:8<br/>inputs RCX, 0x4:8"]
F1_O2["stack_address_writer / O2 STORE<br/>ram:0x4a91<br/>inputs 0x1:8, u_7b0:8, 0x42:4"]
class F1_O2 loadStoreOperation;
F0_V7 -->|value / def-use / must| F0_O7
F0_V8 -->|value / def-use / must| F0_O8
F0_V8 -.->|call input / may / call chain stack_address_caller@ram:19072/g:2/call:19079:0| F1_V2
F0_O7 -->|value / def-use / must| F0_V8
F0_O8 -.->|call input / may / call chain stack_address_caller@ram:19072/g:2/call:19079:0| F1_V2
F1_V1 -->|address / must / call chain stack_address_caller@ram:19072/g:2/call:19079:0| F1_O2
F1_V2 -->|value / def-use / must / call chain stack_address_caller@ram:19072/g:2/call:19079:0| F1_O1
F1_O1 -->|value / def-use / must / call chain stack_address_caller@ram:19072/g:2/call:19079:0| F1_V1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

