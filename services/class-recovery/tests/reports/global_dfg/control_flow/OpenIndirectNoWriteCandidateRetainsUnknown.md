# Global DFG Integration Report: OpenIndirectNoWriteCandidateRetainsUnknown

The CALLIND target view has three known candidates, including a complete no-write leaf, plus an explicit residual unknown target. The no-write route must preserve the caller's earlier object+8 value with its candidate guard and caller provenance; the residual alternative must still prevent a complete result.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["closed_indirect_disjoint_stack_owner<br/>ram:0xa21300"])
CALL_F1(["closed_indirect_exact_stack_writer<br/>ram:0xa21400"])
CALL_F2(["closed_indirect_neighbor_stack_writer<br/>ram:0xa21500"])
CALL_F3(["closed_indirect_no_write_stack_target<br/>ram:0xa21600"])
CALL_F0 -->|O7 at ram:0xa21306 / listed candidate| CALL_F1
CALL_F0 -->|O7 at ram:0xa21306 / listed candidate| CALL_F2
CALL_F0 -->|O7 at ram:0xa21306 / listed candidate| CALL_F3
CALL_UNKNOWN_F0_C0{{"Residual target/effect unknown"}}
CALL_F0 -.->|O7 at ram:0xa21306 / residual unknown| CALL_UNKNOWN_F0_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_UNKNOWN_F0_C0 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use an immutable analysis-owned view (epoch 1) pinned to Global DFG target revision 3. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| closed_indirect_disjoint_stack_owner | class-recovery-stack-origin-fixture | yes | none |
| closed_indirect_exact_stack_writer | class-recovery-stack-origin-fixture | yes | none |
| closed_indirect_neighbor_stack_writer | class-recovery-stack-origin-fixture | yes | none |
| closed_indirect_no_write_stack_target | class-recovery-stack-origin-fixture | yes | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| closed_indirect_disjoint_stack_owner | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| closed_indirect_exact_stack_writer | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| closed_indirect_neighbor_stack_writer | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| closed_indirect_no_write_stack_target | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| closed_indirect_disjoint_stack_owner | ram:0xa21300 | 2 | 10 | 15 | 1 | 2 | yes |
| closed_indirect_exact_stack_writer | ram:0xa21400 | 1 | 3 | 6 | 0 | 1 | yes |
| closed_indirect_neighbor_stack_writer | ram:0xa21500 | 1 | 3 | 6 | 0 | 1 | yes |
| closed_indirect_no_write_stack_target | ram:0xa21600 | 1 | 1 | 1 | 0 | 0 | yes |

## Query observations

- The candidate-specific no-write route carries the pre-call caller STORE through the CALLIND without inventing a callee STORE or pointer-base substitution. The residual target remains outside that proof.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| closed_indirect_disjoint_stack_owner@ram:10621696/g:1/call:10621702:0 | closed_indirect_exact_stack_writer | `RCX` | No direct callee LOAD supplied | closed_indirect_disjoint_stack_owner SSA output V5 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| closed_indirect_disjoint_stack_owner@ram:10621696/g:1/call:10621702:0 | closed_indirect_neighbor_stack_writer | `RCX` | No direct callee LOAD supplied | closed_indirect_disjoint_stack_owner SSA output V5 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function closed_indirect_disjoint_stack_owner

Entry: ram:0xa21300; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void closed_indirect_disjoint_stack_owner(void) {
    unsigned char local_object[0x20];
    *(unsigned int *)(local_object + 8) = 0x4a;
    if (target == closed_indirect_exact_stack_writer)
        closed_indirect_exact_stack_writer(local_object);
    else if (target == closed_indirect_neighbor_stack_writer)
        closed_indirect_neighbor_stack_writer(local_object);
    else
        closed_indirect_no_write_stack_target(local_object);
    consume(*(unsigned int *)(local_object + 8));
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21300 | 0 | INT_SUB | RSP | RSP, 0x38:8 |
| ram:0xa21301 | 0 | INT_ADD | u_a21400:8 | RSP, 0x18:8 |
| ram:0xa21302 | 0 | INT_ADD | u_a21408:8 | u_a21400:8, 0x8:8 |
| ram:0xa21303 | 0 | STORE | — | 0x1:8, u_a21408:8, 0x4a:4 |
| ram:0xa21304 | 0 | COPY | RCX | u_a21400:8 |
| ram:0xa21305 | 0 | COPY | RAX | 0xa21400:8 |
| ram:0xa21306 | 0 | CALLIND | — | RAX, RCX |
| ram:0xa21307 | 0 | LOAD | u_a21410:4 | 0x1:8, u_a21408:8 |
| ram:0xa21308 | 0 | INT_ADD | RSP | RSP, 0x38:8 |
| ram:0xa21309 | 0 | RETURN | — | u_a21410:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa21300 … ram:0xa21306\nops=7"]
F0_B2["B2\nram:0xa21307 … ram:0xa21309\nops=3"]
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
F0_V8["V8 SSA output\nRSP"]
F0_V9["V9 local entry\nRSP"]
class F0_V9 entryPoint;
F0_V10["V10 constant\n0x38:8\n0x38"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x18:8\n0x18"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x8:8\n0x8"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x1:8\n0x1"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x4a:4\n0x4a"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0xa21400:8\n0xa21400"]
class F0_V15 constantValue;
F0_O1["O1 INT_SUB\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 INT_ADD\nB1"]
F0_O4["O4 STORE\nB1"]
class F0_O4 loadStoreOperation;
F0_O5["O5 COPY\nB1"]
F0_O6["O6 COPY\nB1"]
F0_O7["O7 CALLIND\nB1"]
F0_O8["O8 LOAD\nB2"]
class F0_O8 loadStoreOperation;
F0_O9["O9 INT_ADD\nB2"]
F0_O10["O10 RETURN\nB2"]
F0_V9 -->|input 0| F0_O1
F0_V10 -->|input 1| F0_O1
F0_O1 -->|writes RSP / input 0| F0_O2
F0_V11 -->|input 1| F0_O2
F0_O2 -->|writes u_a21400:8 / input 0| F0_O3
F0_V12 -->|input 1| F0_O3
F0_V13 -->|input 0| F0_O4
F0_O3 -->|writes u_a21408:8 / input 1| F0_O4
F0_V14 -->|input 2| F0_O4
F0_O2 -->|writes u_a21400:8 / input 0| F0_O5
F0_V15 -->|input 0| F0_O6
F0_O6 -->|writes RAX / input 0| F0_O7
F0_O5 -->|writes RCX / input 1| F0_O7
F0_V13 -->|input 0| F0_O8
F0_O3 -->|writes u_a21408:8 / input 1| F0_O8
F0_V1 -->|input 0| F0_O9
F0_V10 -->|input 1| F0_O9
F0_O9 -->|writes RSP| F0_V8
F0_O8 -->|writes u_a21410:4 / input 0| F0_O10
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa21300 + 0 | INT_SUB | V9, V10 | V2 | true | exact under CFG |
| O2 | B1 | ram:0xa21301 + 0 | INT_ADD | V2, V11 | V3 | true | exact under CFG |
| O3 | B1 | ram:0xa21302 + 0 | INT_ADD | V3, V12 | V4 | true | exact under CFG |
| O4 | B1 | ram:0xa21303 + 0 | STORE | V13, V4, V14 | — | true | exact under CFG |
| O5 | B1 | ram:0xa21304 + 0 | COPY | V3 | V5 | true | exact under CFG |
| O6 | B1 | ram:0xa21305 + 0 | COPY | V15 | V6 | true | exact under CFG |
| O7 | B1 | ram:0xa21306 + 0 | CALLIND | V6, V5 | — | true | exact under CFG |
| O8 | B2 | ram:0xa21307 + 0 | LOAD | V13, V4 | V7 | true | exact under CFG |
| O9 | B2 | ram:0xa21308 + 0 | INT_ADD | V1, V10 | V8 | true | exact under CFG |
| O10 | B2 | ram:0xa21309 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSP | O7 | — |  | yes |
| V2 | SSA output | RSP | O1 | — |  | yes |
| V3 | SSA output | u_a21400:8 | O2 | — |  | yes |
| V4 | SSA output | u_a21408:8 | O3 | — |  | yes |
| V5 | SSA output | RCX | O5 | — |  | yes |
| V6 | SSA output | RAX | O6 | — |  | yes |
| V7 | SSA output | u_a21410:4 | O8 | — |  | yes |
| V8 | SSA output | RSP | O9 | — |  | yes |
| V9 | local entry | RSP | — | — |  | yes |
| V10 | constant | 0x38:8 | — | 0x38 |  | yes |
| V11 | constant | 0x18:8 | — | 0x18 |  | yes |
| V12 | constant | 0x8:8 | — | 0x8 |  | yes |
| V13 | constant | 0x1:8 | — | 0x1 |  | yes |
| V14 | constant | 0x4a:4 | — | 0x4a |  | yes |
| V15 | constant | 0xa21400:8 | — | 0xa21400 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_SUB input[0] | V9 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V2 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 INT_ADD input[0] | V3 | u_a21400:8 |
| RSP (register offset 0x20, 8 bytes) | O4 STORE input[1] | V4 | u_a21408:8 |
| RSP (register offset 0x20, 8 bytes) | O5 COPY input[0] | V3 | u_a21400:8 |
| RSP (register offset 0x20, 8 bytes) | O7 CALLIND input[1] | V5 | RCX (register offset 0x8, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O8 LOAD input[1] | V4 | u_a21408:8 |
| RSP (register offset 0x20, 8 bytes) | O10 RETURN input[0] | V7 | u_a21410:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| closed_indirect_disjoint_stack_owner@ram:10621696/g:1/call:10621702:0 | 1 | O7 | V6 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O4 | STORE | V4 | V14 | 4 | none observed | no |
| M2 | O8 | LOAD | V4 | V7 | 4 | M1 | yes |

## Function closed_indirect_exact_stack_writer

Entry: ram:0xa21400; local graph revision: 2; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void closed_indirect_exact_stack_writer(unsigned char *object) {
    *(unsigned int *)(object + 8) = 0x7c;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21400 | 0 | INT_ADD | u_a21500:8 | RCX, 0x8:8 |
| ram:0xa21401 | 0 | STORE | — | 0x1:8, u_a21500:8, 0x7c:4 |
| ram:0xa21402 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xa21400 … ram:0xa21402\nops=3"]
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
F1_V3["V3 constant\n0x8:8\n0x8"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x1:8\n0x1"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x7c:4\n0x7c"]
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
F1_O1 -->|writes u_a21500:8 / input 1| F1_O2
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
| O1 | B1 | ram:0xa21400 + 0 | INT_ADD | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa21401 + 0 | STORE | V4, V1, V5 | — | true | exact under CFG |
| O3 | B1 | ram:0xa21402 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a21500:8 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x8:8 | — | 0x8 |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | constant | 0x7c:4 | — | 0x7c |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V2 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_a21500:8 |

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

## Function closed_indirect_neighbor_stack_writer

Entry: ram:0xa21500; local graph revision: 3; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void closed_indirect_neighbor_stack_writer(unsigned char *object) {
    *(unsigned int *)(object + 12) = 0x55;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21500 | 0 | INT_ADD | u_a21600:8 | RCX, 0xc:8 |
| ram:0xa21501 | 0 | STORE | — | 0x1:8, u_a21600:8, 0x55:4 |
| ram:0xa21502 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xa21500 … ram:0xa21502\nops=3"]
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
F2_V2["V2 local entry\nRCX"]
class F2_V2 entryPoint;
F2_V3["V3 constant\n0xc:8\n0xc"]
class F2_V3 constantValue;
F2_V4["V4 constant\n0x1:8\n0x1"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0x55:4\n0x55"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x0:8\n0x0"]
class F2_V6 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 STORE\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 RETURN\nB1"]
F2_V2 -->|input 0| F2_O1
F2_V3 -->|input 1| F2_O1
F2_V4 -->|input 0| F2_O2
F2_O1 -->|writes u_a21600:8 / input 1| F2_O2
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
| O1 | B1 | ram:0xa21500 + 0 | INT_ADD | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa21501 + 0 | STORE | V4, V1, V5 | — | true | exact under CFG |
| O3 | B1 | ram:0xa21502 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a21600:8 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0xc:8 | — | 0xc |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | constant | 0x55:4 | — | 0x55 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V2 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_a21600:8 |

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

## Function closed_indirect_no_write_stack_target

Entry: ram:0xa21600; local graph revision: 4; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void closed_indirect_no_write_stack_target(unsigned char *object) {
    // This target does not access memory.
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21600 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0xa21600 … ram:0xa21600\nops=1"]
F3_ENTRY -->|entry e1| F3_B1
class F3_ENTRY entryPoint;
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
F3_V1["V1 constant\n0x0:8\n0x0"]
class F3_V1 constantValue;
F3_O1["O1 RETURN\nB1"]
F3_V1 -->|input 0| F3_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa21600 + 0 | RETURN | V1 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x0:8 | — | 0x0 |  | yes |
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

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: closed_indirect_disjoint_stack_owner / V3 SSA output / u_a21400:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["closed_indirect_disjoint_stack_owner / V2 SSA output<br/>RSP<br/>def O1"])
F0_V3(("closed_indirect_disjoint_stack_owner / V3 SSA output<br/>u_a21400:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V9(["closed_indirect_disjoint_stack_owner / V9 local entry<br/>RSP"])
class F0_V9 entryPoint;
F0_V10(["closed_indirect_disjoint_stack_owner / V10 constant<br/>0x38:8<br/>0x38"])
class F0_V10 constantValue;
F0_V11(["closed_indirect_disjoint_stack_owner / V11 constant<br/>0x18:8<br/>0x18"])
class F0_V11 constantValue;
F0_O1["closed_indirect_disjoint_stack_owner / O1 INT_SUB<br/>ram:0xa21300<br/>writes RSP<br/>inputs RSP, 0x38:8"]
F0_O2["closed_indirect_disjoint_stack_owner / O2 INT_ADD<br/>ram:0xa21301<br/>writes u_a21400:8<br/>inputs RSP, 0x18:8"]
F0_O2 -->|value / def-use / must| F0_V2
F0_O1 -->|value / def-use / must| F0_V9
F0_O1 -->|value / def-use / must| F0_V10
F0_O2 -->|value / def-use / must| F0_V11
F0_V2 -->|value / def-use / must| F0_O1
F0_V3 -->|value / def-use / must| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `residual_call_target`; traversed states: **21**; nodes: **18**; edges: **20**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("closed_indirect_disjoint_stack_owner / V3 SSA output<br/>u_a21400:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V4(["closed_indirect_disjoint_stack_owner / V4 SSA output<br/>u_a21408:8<br/>def O3"])
F0_V5(["closed_indirect_disjoint_stack_owner / V5 SSA output<br/>RCX<br/>def O5"])
F0_V7(["closed_indirect_disjoint_stack_owner / V7 SSA output<br/>u_a21410:4<br/>def O8"])
F0_O3["closed_indirect_disjoint_stack_owner / O3 INT_ADD<br/>ram:0xa21302<br/>writes u_a21408:8<br/>inputs u_a21400:8, 0x8:8"]
F0_O4["closed_indirect_disjoint_stack_owner / O4 STORE<br/>ram:0xa21303<br/>inputs 0x1:8, u_a21408:8, 0x4a:4"]
class F0_O4 loadStoreOperation;
F0_O5["closed_indirect_disjoint_stack_owner / O5 COPY<br/>ram:0xa21304<br/>writes RCX<br/>inputs u_a21400:8"]
F0_O7["closed_indirect_disjoint_stack_owner / O7 CALLIND<br/>ram:0xa21306<br/>inputs RAX, RCX"]
F0_O8["closed_indirect_disjoint_stack_owner / O8 LOAD<br/>ram:0xa21307<br/>writes u_a21410:4<br/>inputs 0x1:8, u_a21408:8"]
class F0_O8 loadStoreOperation;
F0_O10["closed_indirect_disjoint_stack_owner / O10 RETURN<br/>ram:0xa21309<br/>inputs u_a21410:4"]
F1_V1(["closed_indirect_exact_stack_writer / V1 SSA output<br/>u_a21500:8<br/>def O1"])
F1_V2(["closed_indirect_exact_stack_writer / V2 local entry<br/>RCX"])
class F1_V2 entryPoint;
F1_O1["closed_indirect_exact_stack_writer / O1 INT_ADD<br/>ram:0xa21400<br/>writes u_a21500:8<br/>inputs RCX, 0x8:8"]
F1_O2["closed_indirect_exact_stack_writer / O2 STORE<br/>ram:0xa21401<br/>inputs 0x1:8, u_a21500:8, 0x7c:4"]
class F1_O2 loadStoreOperation;
F2_V1(["closed_indirect_neighbor_stack_writer / V1 SSA output<br/>u_a21600:8<br/>def O1"])
F2_V2(["closed_indirect_neighbor_stack_writer / V2 local entry<br/>RCX"])
class F2_V2 entryPoint;
F2_O1["closed_indirect_neighbor_stack_writer / O1 INT_ADD<br/>ram:0xa21500<br/>writes u_a21600:8<br/>inputs RCX, 0xc:8"]
F2_O2["closed_indirect_neighbor_stack_writer / O2 STORE<br/>ram:0xa21501<br/>inputs 0x1:8, u_a21600:8, 0x55:4"]
class F2_O2 loadStoreOperation;
F0_V3 -->|value / def-use / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O5
F0_V4 -->|address / must| F0_O4
F0_V4 -->|address / must| F0_O8
F0_V5 -->|value / def-use / must| F0_O7
F0_V5 -.->|call input / may / call chain closed_indirect_disjoint_stack_owner@ram:10621696/g:1/call:10621702:0| F1_V2
F0_V5 -.->|call input / may / call chain closed_indirect_disjoint_stack_owner@ram:10621696/g:1/call:10621702:0| F2_V2
F0_V7 -->|value / def-use / must| F0_O10
F0_O3 -->|value / def-use / must| F0_V4
F0_O4 -.->|memory contents / may| F0_O8
F0_O5 -->|value / def-use / must| F0_V5
F0_O7 -.->|call input / may / call chain closed_indirect_disjoint_stack_owner@ram:10621696/g:1/call:10621702:0| F1_V2
F0_O7 -.->|call input / may / call chain closed_indirect_disjoint_stack_owner@ram:10621696/g:1/call:10621702:0| F2_V2
F0_O8 -->|value / def-use / must| F0_V7
F1_V1 -->|address / must / call chain closed_indirect_disjoint_stack_owner@ram:10621696/g:1/call:10621702:0| F1_O2
F1_V2 -->|value / def-use / must / call chain closed_indirect_disjoint_stack_owner@ram:10621696/g:1/call:10621702:0| F1_O1
F1_O1 -->|value / def-use / must / call chain closed_indirect_disjoint_stack_owner@ram:10621696/g:1/call:10621702:0| F1_V1
F2_V1 -->|address / must / call chain closed_indirect_disjoint_stack_owner@ram:10621696/g:1/call:10621702:0| F2_O2
F2_V2 -->|value / def-use / must / call chain closed_indirect_disjoint_stack_owner@ram:10621696/g:1/call:10621702:0| F2_O1
F2_O1 -->|value / def-use / must / call chain closed_indirect_disjoint_stack_owner@ram:10621696/g:1/call:10621702:0| F2_V1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: residual_call_target<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: closed_indirect_exact_stack_writer / V2 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **12**; nodes: **10**; edges: **9**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["closed_indirect_disjoint_stack_owner / V2 SSA output<br/>RSP<br/>def O1"])
F0_V3(["closed_indirect_disjoint_stack_owner / V3 SSA output<br/>u_a21400:8<br/>def O2"])
F0_V5(["closed_indirect_disjoint_stack_owner / V5 SSA output<br/>RCX<br/>def O5"])
F0_V9(["closed_indirect_disjoint_stack_owner / V9 local entry<br/>RSP"])
class F0_V9 entryPoint;
F0_V10(["closed_indirect_disjoint_stack_owner / V10 constant<br/>0x38:8<br/>0x38"])
class F0_V10 constantValue;
F0_V11(["closed_indirect_disjoint_stack_owner / V11 constant<br/>0x18:8<br/>0x18"])
class F0_V11 constantValue;
F0_O1["closed_indirect_disjoint_stack_owner / O1 INT_SUB<br/>ram:0xa21300<br/>writes RSP<br/>inputs RSP, 0x38:8"]
F0_O2["closed_indirect_disjoint_stack_owner / O2 INT_ADD<br/>ram:0xa21301<br/>writes u_a21400:8<br/>inputs RSP, 0x18:8"]
F0_O5["closed_indirect_disjoint_stack_owner / O5 COPY<br/>ram:0xa21304<br/>writes RCX<br/>inputs u_a21400:8"]
F1_V2(("closed_indirect_exact_stack_writer / V2 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 entryPointOrigin;
F0_O2 -->|value / def-use / must| F0_V2
F0_O5 -->|value / def-use / must| F0_V3
F1_V2 -.->|call input / may| F0_V5
F0_O1 -->|value / def-use / must| F0_V9
F0_O1 -->|value / def-use / must| F0_V10
F0_O2 -->|value / def-use / must| F0_V11
F0_V2 -->|value / def-use / must| F0_O1
F0_V3 -->|value / def-use / must| F0_O2
F0_V5 -->|value / def-use / must| F0_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["closed_indirect_exact_stack_writer / V1 SSA output<br/>u_a21500:8<br/>def O1"])
F1_V2(("closed_indirect_exact_stack_writer / V2 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 entryPointOrigin;
F1_O1["closed_indirect_exact_stack_writer / O1 INT_ADD<br/>ram:0xa21400<br/>writes u_a21500:8<br/>inputs RCX, 0x8:8"]
F1_O2["closed_indirect_exact_stack_writer / O2 STORE<br/>ram:0xa21401<br/>inputs 0x1:8, u_a21500:8, 0x7c:4"]
class F1_O2 loadStoreOperation;
F1_V1 -->|address / must| F1_O2
F1_V2 -->|value / def-use / must| F1_O1
F1_O1 -->|value / def-use / must| F1_V1
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 3: closed_indirect_neighbor_stack_writer / V2 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **12**; nodes: **10**; edges: **9**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["closed_indirect_disjoint_stack_owner / V2 SSA output<br/>RSP<br/>def O1"])
F0_V3(["closed_indirect_disjoint_stack_owner / V3 SSA output<br/>u_a21400:8<br/>def O2"])
F0_V5(["closed_indirect_disjoint_stack_owner / V5 SSA output<br/>RCX<br/>def O5"])
F0_V9(["closed_indirect_disjoint_stack_owner / V9 local entry<br/>RSP"])
class F0_V9 entryPoint;
F0_V10(["closed_indirect_disjoint_stack_owner / V10 constant<br/>0x38:8<br/>0x38"])
class F0_V10 constantValue;
F0_V11(["closed_indirect_disjoint_stack_owner / V11 constant<br/>0x18:8<br/>0x18"])
class F0_V11 constantValue;
F0_O1["closed_indirect_disjoint_stack_owner / O1 INT_SUB<br/>ram:0xa21300<br/>writes RSP<br/>inputs RSP, 0x38:8"]
F0_O2["closed_indirect_disjoint_stack_owner / O2 INT_ADD<br/>ram:0xa21301<br/>writes u_a21400:8<br/>inputs RSP, 0x18:8"]
F0_O5["closed_indirect_disjoint_stack_owner / O5 COPY<br/>ram:0xa21304<br/>writes RCX<br/>inputs u_a21400:8"]
F2_V2(("closed_indirect_neighbor_stack_writer / V2 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F2_V2 entryPointOrigin;
F0_O2 -->|value / def-use / must| F0_V2
F0_O5 -->|value / def-use / must| F0_V3
F2_V2 -.->|call input / may| F0_V5
F0_O1 -->|value / def-use / must| F0_V9
F0_O1 -->|value / def-use / must| F0_V10
F0_O2 -->|value / def-use / must| F0_V11
F0_V2 -->|value / def-use / must| F0_O1
F0_V3 -->|value / def-use / must| F0_O2
F0_V5 -->|value / def-use / must| F0_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["closed_indirect_neighbor_stack_writer / V1 SSA output<br/>u_a21600:8<br/>def O1"])
F2_V2(("closed_indirect_neighbor_stack_writer / V2 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F2_V2 entryPointOrigin;
F2_O1["closed_indirect_neighbor_stack_writer / O1 INT_ADD<br/>ram:0xa21500<br/>writes u_a21600:8<br/>inputs RCX, 0xc:8"]
F2_O2["closed_indirect_neighbor_stack_writer / O2 STORE<br/>ram:0xa21501<br/>inputs 0x1:8, u_a21600:8, 0x55:4"]
class F2_O2 loadStoreOperation;
F2_V1 -->|address / must| F2_O2
F2_V2 -->|value / def-use / must| F2_O1
F2_O1 -->|value / def-use / must| F2_V1
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

