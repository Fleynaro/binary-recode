# Global DFG Integration Report: CovariantPointerReturnPreservesNullBeforeSecondaryBaseAdjustment

A covariant-return thunk converts a derived pointer to a secondary-base view. The raw Low P-code tests the pointer for zero, adjusts only the non-null path by +0x10, merges both paths, and lets the caller read the base field at +0x08.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["covariant_derived_implementation<br/>ram:0xd20000"])
CALL_F1(["covariant_secondary_base_return_thunk<br/>ram:0xd21000"])
CALL_F2(["covariant_secondary_base_return_caller<br/>ram:0xd22000"])
CALL_F1 -->|O1 at ram:0xd21000 / direct| CALL_F0
CALL_F2 -->|O1 at ram:0xd22000 / direct| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-49dd837757c234b50fee5cc4b1e7a8e02b8422c6bae930a2ba5875deb665edc7` (epoch 1) pinned to Global DFG target revision 3. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| covariant_derived_implementation | none | no | none |
| covariant_secondary_base_return_thunk | none | no | none |
| covariant_secondary_base_return_caller | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| covariant_derived_implementation | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| covariant_secondary_base_return_thunk | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| covariant_secondary_base_return_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| covariant_derived_implementation | ram:0xd20000 | 1 | 2 | 3 | 0 | 0 | yes |
| covariant_secondary_base_return_thunk | ram:0xd21000 | 4 | 8 | 9 | 1 | 0 | yes |
| covariant_secondary_base_return_caller | ram:0xd22000 | 1 | 5 | 8 | 1 | 1 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| covariant_secondary_base_return_thunk@ram:13766656/g:2/call:13766656:0 | covariant_derived_implementation | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |

## Function covariant_derived_implementation

Entry: ram:0xd20000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_Derived { unsigned long long primary; unsigned long long prefix; unsigned long long base_id; };
fx_Derived *derived_factory(fx_Derived *complete) { return complete; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd20000 | 0 | COPY | RAX | RCX |
| ram:0xd20001 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd20000 … ram:0xd20001\nops=2"]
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
F0_V2["V2 local entry\nRCX"]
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
| O1 | B1 | ram:0xd20000 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd20001 + 0 | RETURN | V3 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V2 | RCX (register offset 0x8, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function covariant_secondary_base_return_thunk

Entry: ram:0xd21000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_Base { unsigned long long reserved; unsigned int id; };
struct fx_Derived { unsigned long long primary; unsigned long long prefix; fx_Base base; };
fx_Base *covariant_thunk(fx_Derived *complete) {
    fx_Derived *result = derived_factory(complete);
    return result != nullptr ? (fx_Base *)((char *)result + 0x10) : nullptr;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd21000 | 0 | CALL | — | 0xd20000:8 |
| ram:0xd21000 | 1 | INT_NOTEQUAL | u_d21108:1 | RAX, 0x0:8 |
| ram:0xd21000 | 2 | CBRANCH | — | 0xd21003:8, u_d21108:1 |
| ram:0xd21001 | 0 | BRANCH | — | 0xd21002:8 |
| ram:0xd21002 | 0 | RETURN | — | 0x0:8 |
| ram:0xd21003 | 0 | INT_ADD | u_d21100:8 | RAX, 0x10:8 |
| ram:0xd21003 | 1 | COPY | RAX | u_d21100:8 |
| ram:0xd21003 | 2 | BRANCH | — | 0xd21002:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xd21000 … ram:0xd21000\nops=3"]
F1_B2["B2\nram:0xd21001 … ram:0xd21001\nops=1"]
F1_B3["B3\nram:0xd21002 … ram:0xd21002\nops=1"]
F1_B4["B4\nram:0xd21003 … ram:0xd21003\nops=3"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 taken / in-slot 0| F1_B4
F1_B1 -->|e3 fallthrough / in-slot 0| F1_B2
F1_B2 -->|e4 unconditional / in-slot 0| F1_B3
F1_B4 -->|e5 unconditional / in-slot 1| F1_B3
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | value:v1[RAX] != 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v1[RAX] == 0x0:8 | no |
| e4 | B2 | 0 | B3 | 0 | unconditional | true | no |
| e5 | B4 | 0 | B3 | 1 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V1["V1 call effect\nRAX"]
F1_V4["V4 SSA output\nRAX"]
F1_V5["V5 constant\n0xd20000:8\n0xd20000"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x0:8\n0x0"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0xd21003:8\n0xd21003"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0xd21002:8\n0xd21002"]
class F1_V8 constantValue;
F1_V9["V9 constant\n0x10:8\n0x10"]
class F1_V9 constantValue;
F1_O1["O1 CALL\nB1"]
F1_O2["O2 INT_NOTEQUAL\nB1"]
F1_O3["O3 CBRANCH\nB1"]
F1_O4["O4 BRANCH\nB2"]
F1_O5["O5 RETURN\nB3"]
F1_O6["O6 INT_ADD\nB4"]
F1_O7["O7 COPY\nB4"]
F1_O8["O8 BRANCH\nB4"]
F1_V5 -->|input 0| F1_O1
F1_V1 -->|input 0| F1_O2
F1_V6 -->|input 1| F1_O2
F1_V7 -->|input 0| F1_O3
F1_O2 -->|writes u_d21108:1 / input 1| F1_O3
F1_V8 -->|input 0| F1_O4
F1_V6 -->|input 0| F1_O5
F1_V1 -->|input 0| F1_O6
F1_V9 -->|input 1| F1_O6
F1_O6 -->|writes u_d21100:8 / input 0| F1_O7
F1_O7 -->|writes RAX| F1_V4
F1_V8 -->|input 0| F1_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd21000 + 0 | CALL | V5 | — | true | exact under CFG |
| O2 | B1 | ram:0xd21000 + 1 | INT_NOTEQUAL | V1, V6 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd21000 + 2 | CBRANCH | V7, V2 | — | true | exact under CFG |
| O4 | B2 | ram:0xd21001 + 0 | BRANCH | V8 | — | (true && value:v1[RAX] == 0x0:8) | exact under CFG |
| O5 | B3 | ram:0xd21002 + 0 | RETURN | V6 | — | ((true && value:v1[RAX] != 0x0:8) \|\| (true && value:v1[RAX] == 0x0:8)) | exact under CFG |
| O6 | B4 | ram:0xd21003 + 0 | INT_ADD | V1, V9 | V3 | (true && value:v1[RAX] != 0x0:8) | exact under CFG |
| O7 | B4 | ram:0xd21003 + 1 | COPY | V3 | V4 | (true && value:v1[RAX] != 0x0:8) | exact under CFG |
| O8 | B4 | ram:0xd21003 + 2 | BRANCH | V8 | — | (true && value:v1[RAX] != 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_d21108:1 | O2 | — |  | yes |
| V3 | SSA output | u_d21100:8 | O6 | — |  | yes |
| V4 | SSA output | RAX | O7 | — |  | yes |
| V5 | constant | 0xd20000:8 | — | 0xd20000 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
| V7 | constant | 0xd21003:8 | — | 0xd21003 |  | yes |
| V8 | constant | 0xd21002:8 | — | 0xd21002 |  | yes |
| V9 | constant | 0x10:8 | — | 0x10 |  | yes |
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
| covariant_secondary_base_return_thunk@ram:13766656/g:2/call:13766656:0 | 0 | O1 | V5 | 0xd20000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function covariant_secondary_base_return_caller

Entry: ram:0xd22000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int read_covariant_id(fx_Derived *complete) {
    fx_Base *base = covariant_thunk(complete);
    return base->id;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd22000 | 0 | CALL | — | 0xd21000:8 |
| ram:0xd22000 | 1 | INT_ADD | u_d22100:8 | RAX, 0x8:8 |
| ram:0xd22000 | 2 | LOAD | u_d22108:4 | 0x1:8, u_d22100:8 |
| ram:0xd22000 | 3 | COPY | register:0x0:4 | u_d22108:4 |
| ram:0xd22000 | 4 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xd22000 … ram:0xd22000\nops=5"]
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
F2_V1["V1 call effect\nRAX"]
F2_V4["V4 SSA output\nregister:0x0:4"]
F2_V5["V5 constant\n0xd21000:8\n0xd21000"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x8:8\n0x8"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0x1:8\n0x1"]
class F2_V7 constantValue;
F2_V8["V8 constant\n0x0:8\n0x0"]
class F2_V8 constantValue;
F2_O1["O1 CALL\nB1"]
F2_O2["O2 INT_ADD\nB1"]
F2_O3["O3 LOAD\nB1"]
class F2_O3 loadStoreOperation;
F2_O4["O4 COPY\nB1"]
F2_O5["O5 RETURN\nB1"]
F2_V5 -->|input 0| F2_O1
F2_V1 -->|input 0| F2_O2
F2_V6 -->|input 1| F2_O2
F2_V7 -->|input 0| F2_O3
F2_O2 -->|writes u_d22100:8 / input 1| F2_O3
F2_O3 -->|writes u_d22108:4 / input 0| F2_O4
F2_O4 -->|writes register:0x0:4| F2_V4
F2_V8 -->|input 0| F2_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd22000 + 0 | CALL | V5 | — | true | exact under CFG |
| O2 | B1 | ram:0xd22000 + 1 | INT_ADD | V1, V6 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd22000 + 2 | LOAD | V7, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd22000 + 3 | COPY | V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xd22000 + 4 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_d22100:8 | O2 | — |  | yes |
| V3 | SSA output | u_d22108:4 | O3 | — |  | yes |
| V4 | SSA output | register:0x0:4 | O4 | — |  | yes |
| V5 | constant | 0xd21000:8 | — | 0xd21000 |  | yes |
| V6 | constant | 0x8:8 | — | 0x8 |  | yes |
| V7 | constant | 0x1:8 | — | 0x1 |  | yes |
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
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | unknown | Exact tracked range |
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| covariant_secondary_base_return_caller@ram:13770752/g:3/call:13770752:0 | 0 | O1 | V5 | 0xd21000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | LOAD | V2 | V3 | 4 | none observed | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: covariant_secondary_base_return_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **19**; nodes: **12**; edges: **18**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["covariant_derived_implementation / V1 SSA output<br/>RAX<br/>def O1"])
F0_V2(["covariant_derived_implementation / V2 local entry<br/>RCX"])
class F0_V2 entryPoint;
F0_O1["covariant_derived_implementation / O1 COPY<br/>ram:0xd20000<br/>writes RAX<br/>inputs RCX"]
F2_V1(("covariant_secondary_base_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F2_V1 traversalOrigin;
F2_O1["covariant_secondary_base_return_caller / O1 CALL<br/>ram:0xd22000<br/>inputs 0xd21000:8"]
F1_V1(["covariant_secondary_base_return_thunk / V1 call effect<br/>RAX<br/>def O1"])
F1_V3(["covariant_secondary_base_return_thunk / V3 SSA output<br/>u_d21100:8<br/>def O6"])
F1_V4(["covariant_secondary_base_return_thunk / V4 SSA output<br/>RAX<br/>def O7"])
F1_V9(["covariant_secondary_base_return_thunk / V9 constant<br/>0x10:8<br/>0x10"])
class F1_V9 constantValue;
F1_O1["covariant_secondary_base_return_thunk / O1 CALL<br/>ram:0xd21000<br/>inputs 0xd20000:8"]
F1_O6["covariant_secondary_base_return_thunk / O6 INT_ADD<br/>ram:0xd21003<br/>writes u_d21100:8<br/>inputs RAX, 0x10:8"]
F1_O7["covariant_secondary_base_return_thunk / O7 COPY<br/>ram:0xd21003<br/>writes RAX<br/>inputs u_d21100:8"]
F1_V1 -.->|call effect / return state / may / &#40;target&#40;covariant_secondary_base_return_thunk@ram:13766656&#41; &amp;&amp; &#40;&#40;true &amp;&amp; value:v1&#91;register:0:8&#93; != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8&#41;&#41; &amp;&amp; target&#40;covariant_derived_implementation@ram:13762560&#41;&#41; / call chain covariant_secondary_base_return_caller@ram:13770752/g:3/call:13770752:0 -&gt; covariant_secondary_base_return_thunk@ram:13766656/g:2/call:13766656:0| F0_V1
F1_O1 -.->|call effect / return state / may / &#40;target&#40;covariant_secondary_base_return_thunk@ram:13766656&#41; &amp;&amp; &#40;&#40;true &amp;&amp; value:v1&#91;register:0:8&#93; != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8&#41;&#41; &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8 &amp;&amp; target&#40;covariant_derived_implementation@ram:13762560&#41;&#41;| F0_V1
F0_O1 -->|value / def-use / must / &#40;target&#40;covariant_secondary_base_return_thunk@ram:13766656&#41; &amp;&amp; &#40;&#40;true &amp;&amp; value:v1&#91;register:0:8&#93; != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8&#41;&#41; &amp;&amp; target&#40;covariant_derived_implementation@ram:13762560&#41;&#41; / call chain covariant_secondary_base_return_caller@ram:13770752/g:3/call:13770752:0 -&gt; covariant_secondary_base_return_thunk@ram:13766656/g:2/call:13766656:0| F0_V2
F0_O1 -->|value / def-use / must / &#40;target&#40;covariant_secondary_base_return_thunk@ram:13766656&#41; &amp;&amp; &#40;&#40;true &amp;&amp; value:v1&#91;register:0:8&#93; != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8&#41;&#41; &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8 &amp;&amp; target&#40;covariant_derived_implementation@ram:13762560&#41;&#41; / call chain covariant_secondary_base_return_caller@ram:13770752/g:3/call:13770752:0 -&gt; covariant_secondary_base_return_thunk@ram:13766656/g:2/call:13766656:0| F0_V2
F0_V1 -->|value / def-use / must / &#40;target&#40;covariant_secondary_base_return_thunk@ram:13766656&#41; &amp;&amp; &#40;&#40;true &amp;&amp; value:v1&#91;register:0:8&#93; != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8&#41;&#41; &amp;&amp; target&#40;covariant_derived_implementation@ram:13762560&#41;&#41; / call chain covariant_secondary_base_return_caller@ram:13770752/g:3/call:13770752:0 -&gt; covariant_secondary_base_return_thunk@ram:13766656/g:2/call:13766656:0| F0_O1
F0_V1 -->|value / def-use / must / &#40;target&#40;covariant_secondary_base_return_thunk@ram:13766656&#41; &amp;&amp; &#40;&#40;true &amp;&amp; value:v1&#91;register:0:8&#93; != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8&#41;&#41; &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8 &amp;&amp; target&#40;covariant_derived_implementation@ram:13762560&#41;&#41; / call chain covariant_secondary_base_return_caller@ram:13770752/g:3/call:13770752:0 -&gt; covariant_secondary_base_return_thunk@ram:13766656/g:2/call:13766656:0| F0_O1
F2_V1 -.->|call effect / return state / may / &#40;target&#40;covariant_secondary_base_return_thunk@ram:13766656&#41; &amp;&amp; &#40;&#40;true &amp;&amp; value:v1&#91;register:0:8&#93; != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8&#41;&#41; &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8 &amp;&amp; target&#40;covariant_derived_implementation@ram:13762560&#41;&#41;| F2_O1
F1_O1 -.->|call input / may / &#40;target&#40;covariant_secondary_base_return_thunk@ram:13766656&#41; &amp;&amp; &#40;&#40;true &amp;&amp; value:v1&#91;register:0:8&#93; != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8&#41;&#41; &amp;&amp; target&#40;covariant_derived_implementation@ram:13762560&#41;&#41;| F2_O1
F1_O1 -.->|call input / may / &#40;target&#40;covariant_secondary_base_return_thunk@ram:13766656&#41; &amp;&amp; &#40;&#40;true &amp;&amp; value:v1&#91;register:0:8&#93; != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8&#41;&#41; &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8 &amp;&amp; target&#40;covariant_derived_implementation@ram:13762560&#41;&#41;| F2_O1
F1_O6 -->|value / def-use / must / &#40;target&#40;covariant_secondary_base_return_thunk@ram:13766656&#41; &amp;&amp; &#40;&#40;true &amp;&amp; value:v1&#91;register:0:8&#93; != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8&#41;&#41;&#41; / call chain covariant_secondary_base_return_caller@ram:13770752/g:3/call:13770752:0| F1_V1
F1_O7 -->|value / def-use / must / &#40;target&#40;covariant_secondary_base_return_thunk@ram:13766656&#41; &amp;&amp; &#40;&#40;true &amp;&amp; value:v1&#91;register:0:8&#93; != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8&#41;&#41;&#41; / call chain covariant_secondary_base_return_caller@ram:13770752/g:3/call:13770752:0| F1_V3
F2_V1 -.->|call effect / return state / may / &#40;target&#40;covariant_secondary_base_return_thunk@ram:13766656&#41; &amp;&amp; &#40;&#40;true &amp;&amp; value:v1&#91;register:0:8&#93; != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8&#41;&#41;&#41; / call chain covariant_secondary_base_return_caller@ram:13770752/g:3/call:13770752:0| F1_V4
F1_O6 -->|value / def-use / must / &#40;target&#40;covariant_secondary_base_return_thunk@ram:13766656&#41; &amp;&amp; &#40;&#40;true &amp;&amp; value:v1&#91;register:0:8&#93; != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8&#41;&#41;&#41; / call chain covariant_secondary_base_return_caller@ram:13770752/g:3/call:13770752:0| F1_V9
F0_V2 -.->|call input / may / &#40;target&#40;covariant_secondary_base_return_thunk@ram:13766656&#41; &amp;&amp; &#40;&#40;true &amp;&amp; value:v1&#91;register:0:8&#93; != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8&#41;&#41; &amp;&amp; target&#40;covariant_derived_implementation@ram:13762560&#41;&#41; / call chain covariant_secondary_base_return_caller@ram:13770752/g:3/call:13770752:0| F1_O1
F0_V2 -.->|call input / may / &#40;target&#40;covariant_secondary_base_return_thunk@ram:13766656&#41; &amp;&amp; &#40;&#40;true &amp;&amp; value:v1&#91;register:0:8&#93; != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8&#41;&#41; &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8 &amp;&amp; target&#40;covariant_derived_implementation@ram:13762560&#41;&#41; / call chain covariant_secondary_base_return_caller@ram:13770752/g:3/call:13770752:0| F1_O1
F2_O1 -.->|call effect / return state / may / &#40;target&#40;covariant_secondary_base_return_thunk@ram:13766656&#41; &amp;&amp; &#40;&#40;true &amp;&amp; value:v1&#91;register:0:8&#93; != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8&#41;&#41; &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8 &amp;&amp; target&#40;covariant_derived_implementation@ram:13762560&#41;&#41;| F1_O1
F1_V3 -->|value / def-use / must / &#40;target&#40;covariant_secondary_base_return_thunk@ram:13766656&#41; &amp;&amp; &#40;&#40;true &amp;&amp; value:v1&#91;register:0:8&#93; != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8&#41;&#41;&#41; / call chain covariant_secondary_base_return_caller@ram:13770752/g:3/call:13770752:0| F1_O6
F1_V4 -->|value / def-use / must / &#40;target&#40;covariant_secondary_base_return_thunk@ram:13766656&#41; &amp;&amp; &#40;&#40;true &amp;&amp; value:v1&#91;register:0:8&#93; != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; value:v1&#91;register:0:8&#93; == 0x0:8&#41;&#41;&#41; / call chain covariant_secondary_base_return_caller@ram:13770752/g:3/call:13770752:0| F1_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: covariant_secondary_base_return_caller / O1 CALL<br/>ram:0xd22000<br/>inputs 0xd21000:8<br/>guard: unknown<br/>certainty: unknown"}}
F2_O1 -.->|incomplete frontier| F2_V1_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **7**; nodes: **7**; edges: **6**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(("covariant_secondary_base_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F2_V1 traversalOrigin;
F2_V2(["covariant_secondary_base_return_caller / V2 SSA output<br/>u_d22100:8<br/>def O2"])
F2_V3(["covariant_secondary_base_return_caller / V3 SSA output<br/>u_d22108:4<br/>def O3"])
F2_V4(["covariant_secondary_base_return_caller / V4 SSA output<br/>register:0x0:4<br/>def O4"])
F2_O2["covariant_secondary_base_return_caller / O2 INT_ADD<br/>ram:0xd22000<br/>writes u_d22100:8<br/>inputs RAX, 0x8:8"]
F2_O3["covariant_secondary_base_return_caller / O3 LOAD<br/>ram:0xd22000<br/>writes u_d22108:4<br/>inputs 0x1:8, u_d22100:8"]
class F2_O3 loadStoreOperation;
F2_O4["covariant_secondary_base_return_caller / O4 COPY<br/>ram:0xd22000<br/>writes register:0x0:4<br/>inputs u_d22108:4"]
F2_V1 -->|value / def-use / must| F2_O2
F2_V2 -->|address / must| F2_O3
F2_V3 -->|value / def-use / must| F2_O4
F2_O2 -->|value / def-use / must| F2_V2
F2_O3 -->|value / def-use / must| F2_V3
F2_O4 -->|value / def-use / must| F2_V4
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

