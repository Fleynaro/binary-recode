# Global DFG Integration Report: CallsiteNestedStackAddressTranslationComposesPartialByteFragments

The caller seeds four bytes at RSP+0x104, passes its object through a relay that adds 0x10, and the leaf writes two bytes at RDX-0x0b. The full query must retain caller bytes 0 and 3, overlay writer bytes 1-2, and expose an extra uncovered byte as unresolved. A follow-up opens the relay's target set and verifies that the known writer route remains visible beside an unresolved target.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["fragment_stack_caller<br/>ram:0x4b80"])
CALL_F1(["fragment_stack_relay<br/>ram:0x4ba0"])
CALL_F2(["fragment_stack_writer<br/>ram:0x4bc0"])
CALL_F0 -->|O5 at ram:0x4b84 / listed candidate| CALL_F1
CALL_F1 -->|O3 at ram:0x4ba2 / listed candidate| CALL_F2
CALL_UNKNOWN_F1_C0{{"Residual target/effect unknown"}}
CALL_F1 -.->|O3 at ram:0x4ba2 / residual unknown| CALL_UNKNOWN_F1_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_UNKNOWN_F1_C0 unresolvedTarget;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| fragment_stack_caller | none | no | none |
| fragment_stack_relay | none | no | none |
| fragment_stack_writer | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| fragment_stack_caller | service default | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: unnamed register slice (register offset 0x10, 8 bytes)<br/>#1 scalar float: unnamed register slice (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: unnamed register slice (register offset 0x40, 8 bytes)<br/>#2 scalar float: unnamed register slice (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: unnamed register slice (register offset 0x48, 8 bytes)<br/>#3 scalar float: unnamed register slice (register offset 0x118, 8 bytes) | integer/pointer: unnamed register slice (register offset 0x0, 8 bytes)<br/>scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>vector: unnamed register slice (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | unnamed register slice (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), unnamed register slice (register offset 0x28, 8 bytes), unnamed register slice (register offset 0x30, 8 bytes), unnamed register slice (register offset 0x38, 8 bytes), unnamed register slice (register offset 0x60, 8 bytes), unnamed register slice (register offset 0x68, 8 bytes), unnamed register slice (register offset 0x70, 8 bytes), unnamed register slice (register offset 0x78, 8 bytes), unnamed register slice (register offset 0x130, 16 bytes), unnamed register slice (register offset 0x138, 16 bytes), unnamed register slice (register offset 0x140, 16 bytes), unnamed register slice (register offset 0x148, 16 bytes), unnamed register slice (register offset 0x150, 16 bytes), unnamed register slice (register offset 0x158, 16 bytes), unnamed register slice (register offset 0x160, 16 bytes), unnamed register slice (register offset 0x168, 16 bytes), unnamed register slice (register offset 0x170, 16 bytes), unnamed register slice (register offset 0x178, 16 bytes) |
| fragment_stack_relay | service default | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: unnamed register slice (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: unnamed register slice (register offset 0x40, 8 bytes)<br/>#2 scalar float: unnamed register slice (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: unnamed register slice (register offset 0x48, 8 bytes)<br/>#3 scalar float: unnamed register slice (register offset 0x118, 8 bytes) | integer/pointer: unnamed register slice (register offset 0x0, 8 bytes)<br/>scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>vector: unnamed register slice (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | unnamed register slice (register offset 0x18, 8 bytes), unnamed register slice (register offset 0x20, 8 bytes), unnamed register slice (register offset 0x28, 8 bytes), unnamed register slice (register offset 0x30, 8 bytes), unnamed register slice (register offset 0x38, 8 bytes), unnamed register slice (register offset 0x60, 8 bytes), unnamed register slice (register offset 0x68, 8 bytes), unnamed register slice (register offset 0x70, 8 bytes), unnamed register slice (register offset 0x78, 8 bytes), unnamed register slice (register offset 0x130, 16 bytes), unnamed register slice (register offset 0x138, 16 bytes), unnamed register slice (register offset 0x140, 16 bytes), unnamed register slice (register offset 0x148, 16 bytes), unnamed register slice (register offset 0x150, 16 bytes), unnamed register slice (register offset 0x158, 16 bytes), unnamed register slice (register offset 0x160, 16 bytes), unnamed register slice (register offset 0x168, 16 bytes), unnamed register slice (register offset 0x170, 16 bytes), unnamed register slice (register offset 0x178, 16 bytes) |
| fragment_stack_writer | service default | `microsoft-x64.windows.v1` | #0 integer/pointer: unnamed register slice (register offset 0x8, 8 bytes)<br/>#0 scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: unnamed register slice (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: unnamed register slice (register offset 0x40, 8 bytes)<br/>#2 scalar float: unnamed register slice (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: unnamed register slice (register offset 0x48, 8 bytes)<br/>#3 scalar float: unnamed register slice (register offset 0x118, 8 bytes) | integer/pointer: unnamed register slice (register offset 0x0, 8 bytes)<br/>scalar float: unnamed register slice (register offset 0x100, 8 bytes)<br/>vector: unnamed register slice (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | unnamed register slice (register offset 0x18, 8 bytes), unnamed register slice (register offset 0x20, 8 bytes), unnamed register slice (register offset 0x28, 8 bytes), unnamed register slice (register offset 0x30, 8 bytes), unnamed register slice (register offset 0x38, 8 bytes), unnamed register slice (register offset 0x60, 8 bytes), unnamed register slice (register offset 0x68, 8 bytes), unnamed register slice (register offset 0x70, 8 bytes), unnamed register slice (register offset 0x78, 8 bytes), unnamed register slice (register offset 0x130, 16 bytes), unnamed register slice (register offset 0x138, 16 bytes), unnamed register slice (register offset 0x140, 16 bytes), unnamed register slice (register offset 0x148, 16 bytes), unnamed register slice (register offset 0x150, 16 bytes), unnamed register slice (register offset 0x158, 16 bytes), unnamed register slice (register offset 0x160, 16 bytes), unnamed register slice (register offset 0x168, 16 bytes), unnamed register slice (register offset 0x170, 16 bytes), unnamed register slice (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| fragment_stack_caller | ram:0x4b80 | 2 | 8 | 13 | 1 | 2 | yes |
| fragment_stack_relay | ram:0x4ba0 | 2 | 4 | 6 | 1 | 0 | yes |
| fragment_stack_writer | ram:0x4bc0 | 1 | 3 | 6 | 0 | 1 | yes |

## Query observations

- The full query composes address-ordered fragments: caller byte 0, writer bytes 1-2, and caller byte 3.
- The exact route is RSP+0x104 -> relay RCX+4 -> writer RDX-0x0c; the STORE begins one byte inside it.
- Observed address-order fragments: destination bytes [0,1) <- fragment_stack_caller V11 source bytes [0,1) via O3 STORE; destination bytes [1,3) <- fragment_stack_writer V5 source bytes [0,2) via O2 STORE; destination bytes [3,4) <- fragment_stack_caller V11 source bytes [3,4) via O3 STORE
- Observed five-byte query: partial (`partial_memory_byte_coverage`), with 3 known fragments and an explicit Unknown remainder.
- After publishing the writer as known but leaving the target set open, the result retains both its provenance-bearing fragment map and an explicit Unknown alternative for a target that may modify memory.
- Backward and forward traversals start at the caller object pointer and include the relay and writer calls.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| fragment_stack_caller@ram:19328/g:3/call:19332:0 | fragment_stack_relay | `RCX` | No direct callee LOAD supplied | fragment_stack_caller SSA output V4 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| fragment_stack_relay@ram:19360/g:2/call:19362:0 | fragment_stack_writer | `RDX` | No direct callee LOAD supplied | fragment_stack_relay SSA output V2 (`RDX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function fragment_stack_caller

Entry: ram:0x4b80; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void fragment_stack_caller(void) {
    uint8_t frame[0x200];
    uint8_t *object = &frame[0x100];
    *(uint32_t *)&frame[0x104] = 0x11223344;
    fragment_stack_relay(object);
    uint32_t value = *(uint32_t *)&frame[0x104];
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x4b80 | 0 | INT_ADD | caller object | RSP, 0x100:8 |
| ram:0x4b81 | 0 | INT_ADD | u_828:8 | RSP, 0x104:8 |
| ram:0x4b82 | 0 | STORE | — | 0x1:8, u_828:8, 0x11223344:4 |
| ram:0x4b83 | 0 | COPY | RCX | caller object |
| ram:0x4b84 | 0 | CALL | — | 0x4ba0:8, RCX |
| ram:0x4b85 | 0 | INT_ADD | u_830:8 | RSP, 0x104:8 |
| ram:0x4b86 | 0 | LOAD | four-byte post-call read | 0x1:8, u_830:8 |
| ram:0x4b87 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x4b80 … ram:0x4b84\nops=5"]
F0_B2["B2\nram:0x4b85 … ram:0x4b87\nops=3"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 unconditional / in-slot 0| F0_B2
class F0_ENTRY entryPoint;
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
F0_V1["V1 call effect\nRSP"]
F0_V6["V6 SSA output\nfour-byte post-call read"]
F0_V7["V7 local entry\nRSP"]
class F0_V7 entryPoint;
F0_V8["V8 constant\n0x100:8\n0x100"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x104:8\n0x104"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x1:8\n0x1"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x11223344:4\n0x11223344"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x4ba0:8\n0x4ba0"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x0:8\n0x0"]
class F0_V13 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 STORE\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 COPY\nB1"]
F0_O5["O5 CALL\nB1"]
F0_O6["O6 INT_ADD\nB2"]
F0_O7["O7 LOAD\nB2"]
class F0_O7 loadStoreOperation;
F0_O8["O8 RETURN\nB2"]
F0_V7 -->|input 0| F0_O1
F0_V8 -->|input 1| F0_O1
F0_V7 -->|input 0| F0_O2
F0_V9 -->|input 1| F0_O2
F0_V10 -->|input 0| F0_O3
F0_O2 -->|writes u_828:8 / input 1| F0_O3
F0_V11 -->|input 2| F0_O3
F0_O1 -->|writes caller object / input 0| F0_O4
F0_V12 -->|input 0| F0_O5
F0_O4 -->|writes RCX / input 1| F0_O5
F0_V1 -->|input 0| F0_O6
F0_V9 -->|input 1| F0_O6
F0_V10 -->|input 0| F0_O7
F0_O6 -->|writes u_830:8 / input 1| F0_O7
F0_O7 -->|writes four-byte post-call read| F0_V6
F0_V13 -->|input 0| F0_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x4b80 + 0 | INT_ADD | V7, V8 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x4b81 + 0 | INT_ADD | V7, V9 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x4b82 + 0 | STORE | V10, V3, V11 | — | true | exact under CFG |
| O4 | B1 | ram:0x4b83 + 0 | COPY | V2 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x4b84 + 0 | CALL | V12, V4 | — | true | exact under CFG |
| O6 | B2 | ram:0x4b85 + 0 | INT_ADD | V1, V9 | V5 | true | exact under CFG |
| O7 | B2 | ram:0x4b86 + 0 | LOAD | V10, V5 | V6 | true | exact under CFG |
| O8 | B2 | ram:0x4b87 + 0 | RETURN | V13 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSP | O5 | — |  | yes |
| V2 | SSA output | caller object | O1 | — |  | yes |
| V3 | SSA output | u_828:8 | O2 | — |  | yes |
| V4 | SSA output | RCX | O4 | — |  | yes |
| V5 | SSA output | u_830:8 | O6 | — |  | yes |
| V6 | SSA output | four-byte post-call read | O7 | — |  | yes |
| V7 | local entry | RSP | — | — |  | yes |
| V8 | constant | 0x100:8 | — | 0x100 |  | yes |
| V9 | constant | 0x104:8 | — | 0x104 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x11223344:4 | — | 0x11223344 |  | yes |
| V12 | constant | 0x4ba0:8 | — | 0x4ba0 |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_ADD input[0] | V7 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V7 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 STORE input[1] | V3 | u_828:8 |
| RSP (register offset 0x20, 8 bytes) | O4 COPY input[0] | V2 | caller object |
| RSP (register offset 0x20, 8 bytes) | O5 CALL input[1] | V4 | RCX (register offset 0x8, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| fragment_stack_caller@ram:19328/g:3/call:19332:0 | 0 | O5 | V12 | 0x4ba0 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V3 | V11 | 4 | none observed | no |
| M2 | O7 | LOAD | V5 | V6 | 4 | M1 | yes |

## Function fragment_stack_relay

Entry: ram:0x4ba0; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void fragment_stack_relay(uint8_t *object) {
    fragment_stack_writer(object + 0x10);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x4ba0 | 0 | INT_ADD | u_840:8 | RCX, 0x10:8 |
| ram:0x4ba1 | 0 | COPY | RDX | u_840:8 |
| ram:0x4ba2 | 0 | CALL | — | 0x4bc0:8, RDX |
| ram:0x4ba3 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x4ba0 … ram:0x4ba2\nops=3"]
F1_B2["B2\nram:0x4ba3 … ram:0x4ba3\nops=1"]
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
F1_V3["V3 local entry\nRCX"]
class F1_V3 entryPoint;
F1_V4["V4 constant\n0x10:8\n0x10"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x4bc0:8\n0x4bc0"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x0:8\n0x0"]
class F1_V6 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 COPY\nB1"]
F1_O3["O3 CALL\nB1"]
F1_O4["O4 RETURN\nB2"]
F1_V3 -->|input 0| F1_O1
F1_V4 -->|input 1| F1_O1
F1_O1 -->|writes u_840:8 / input 0| F1_O2
F1_V5 -->|input 0| F1_O3
F1_O2 -->|writes RDX / input 1| F1_O3
F1_V6 -->|input 0| F1_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x4ba0 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x4ba1 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x4ba2 + 0 | CALL | V5, V2 | — | true | exact under CFG |
| O4 | B2 | ram:0x4ba3 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_840:8 | O1 | — |  | yes |
| V2 | SSA output | RDX | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x10:8 | — | 0x10 |  | yes |
| V5 | constant | 0x4bc0:8 | — | 0x4bc0 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 COPY input[0] | V1 | u_840:8 |
| RCX (register offset 0x8, 8 bytes) | O3 CALL input[1] | V2 | RDX (register offset 0x10, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| fragment_stack_relay@ram:19360/g:2/call:19362:0 | 0 | O3 | V5 | 0x4bc0 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function fragment_stack_writer

Entry: ram:0x4bc0; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void fragment_stack_writer(uint8_t *adjusted) {
    *(uint16_t *)(adjusted - 0x0b) = 0xaabb;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x4bc0 | 0 | INT_SUB | u_848:8 | RDX, 0xb:8 |
| ram:0x4bc1 | 0 | STORE | — | 0x1:8, u_848:8, 0xaabb:2 |
| ram:0x4bc2 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x4bc0 … ram:0x4bc2\nops=3"]
F2_ENTRY -->|entry e1| F2_B1
class F2_ENTRY entryPoint;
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
F2_V2["V2 local entry\nRDX"]
class F2_V2 entryPoint;
F2_V3["V3 constant\n0xb:8\n0xb"]
class F2_V3 constantValue;
F2_V4["V4 constant\n0x1:8\n0x1"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0xaabb:2\n0xaabb"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x0:8\n0x0"]
class F2_V6 constantValue;
F2_O1["O1 INT_SUB\nB1"]
F2_O2["O2 STORE\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 RETURN\nB1"]
F2_V2 -->|input 0| F2_O1
F2_V3 -->|input 1| F2_O1
F2_V4 -->|input 0| F2_O2
F2_O1 -->|writes u_848:8 / input 1| F2_O2
F2_V5 -->|input 2| F2_O2
F2_V6 -->|input 0| F2_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x4bc0 + 0 | INT_SUB | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x4bc1 + 0 | STORE | V4, V1, V5 | — | true | exact under CFG |
| O3 | B1 | ram:0x4bc2 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_848:8 | O1 | — |  | yes |
| V2 | local entry | RDX | — | — |  | yes |
| V3 | constant | 0xb:8 | — | 0xb |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | constant | 0xaabb:2 | — | 0xaabb |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RDX (register offset 0x10, 8 bytes) | O1 INT_SUB input[0] | V2 | RDX (register offset 0x10, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O2 STORE input[1] | V1 | u_848:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V5 | 2 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: fragment_stack_caller / V2 SSA output / caller object

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("fragment_stack_caller / V2 SSA output<br/>caller object<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V7(["fragment_stack_caller / V7 local entry<br/>RSP"])
class F0_V7 entryPoint;
F0_V8(["fragment_stack_caller / V8 constant<br/>0x100:8<br/>0x100"])
class F0_V8 constantValue;
F0_O1["fragment_stack_caller / O1 INT_ADD<br/>ram:0x4b80<br/>writes caller object<br/>inputs RSP, 0x100:8"]
F0_O1 -->|value / def-use / must| F0_V7
F0_O1 -->|value / def-use / must| F0_V8
F0_V2 -->|value / def-use / must| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **20**; nodes: **14**; edges: **15**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("fragment_stack_caller / V2 SSA output<br/>caller object<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V4(["fragment_stack_caller / V4 SSA output<br/>RCX<br/>def O4"])
F0_O4["fragment_stack_caller / O4 COPY<br/>ram:0x4b83<br/>writes RCX<br/>inputs caller object"]
F0_O5["fragment_stack_caller / O5 CALL<br/>ram:0x4b84<br/>inputs 0x4ba0:8, RCX"]
F1_V1(["fragment_stack_relay / V1 SSA output<br/>u_840:8<br/>def O1"])
F1_V2(["fragment_stack_relay / V2 SSA output<br/>RDX<br/>def O2"])
F1_V3(["fragment_stack_relay / V3 local entry<br/>RCX"])
class F1_V3 entryPoint;
F1_O1["fragment_stack_relay / O1 INT_ADD<br/>ram:0x4ba0<br/>writes u_840:8<br/>inputs RCX, 0x10:8"]
F1_O2["fragment_stack_relay / O2 COPY<br/>ram:0x4ba1<br/>writes RDX<br/>inputs u_840:8"]
F1_O3["fragment_stack_relay / O3 CALL<br/>ram:0x4ba2<br/>inputs 0x4bc0:8, RDX"]
F2_V1(["fragment_stack_writer / V1 SSA output<br/>u_848:8<br/>def O1"])
F2_V2(["fragment_stack_writer / V2 local entry<br/>RDX"])
class F2_V2 entryPoint;
F2_O1["fragment_stack_writer / O1 INT_SUB<br/>ram:0x4bc0<br/>writes u_848:8<br/>inputs RDX, 0xb:8"]
F2_O2["fragment_stack_writer / O2 STORE<br/>ram:0x4bc1<br/>inputs 0x1:8, u_848:8, 0xaabb:2"]
class F2_O2 loadStoreOperation;
F0_V2 -->|value / def-use / must| F0_O4
F0_V4 -->|value / def-use / must| F0_O5
F0_V4 -.->|call input / may / call chain fragment_stack_caller@ram:19328/g:3/call:19332:0| F1_V3
F0_O4 -->|value / def-use / must| F0_V4
F0_O5 -.->|call input / may / call chain fragment_stack_caller@ram:19328/g:3/call:19332:0| F1_V3
F1_V1 -->|value / def-use / must / call chain fragment_stack_caller@ram:19328/g:3/call:19332:0| F1_O2
F1_V2 -->|value / def-use / must / call chain fragment_stack_caller@ram:19328/g:3/call:19332:0| F1_O3
F1_V2 -.->|call input / may / call chain fragment_stack_caller@ram:19328/g:3/call:19332:0 -&gt; fragment_stack_relay@ram:19360/g:2/call:19362:0| F2_V2
F1_V3 -->|value / def-use / must / call chain fragment_stack_caller@ram:19328/g:3/call:19332:0| F1_O1
F1_O1 -->|value / def-use / must / call chain fragment_stack_caller@ram:19328/g:3/call:19332:0| F1_V1
F1_O2 -->|value / def-use / must / call chain fragment_stack_caller@ram:19328/g:3/call:19332:0| F1_V2
F1_O3 -.->|call input / may / call chain fragment_stack_caller@ram:19328/g:3/call:19332:0 -&gt; fragment_stack_relay@ram:19360/g:2/call:19362:0| F2_V2
F2_V1 -->|address / must / call chain fragment_stack_caller@ram:19328/g:3/call:19332:0 -&gt; fragment_stack_relay@ram:19360/g:2/call:19362:0| F2_O2
F2_V2 -->|value / def-use / must / call chain fragment_stack_caller@ram:19328/g:3/call:19332:0 -&gt; fragment_stack_relay@ram:19360/g:2/call:19362:0| F2_O1
F2_O1 -->|value / def-use / must / call chain fragment_stack_caller@ram:19328/g:3/call:19332:0 -&gt; fragment_stack_relay@ram:19360/g:2/call:19362:0| F2_V1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_FORWARD_FRONTIER_0 traversalFrontier;
```
