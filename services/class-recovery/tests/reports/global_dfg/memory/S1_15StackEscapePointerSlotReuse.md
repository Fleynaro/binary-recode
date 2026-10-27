# Global DFG Integration Report: S1_15StackEscapePointerSlotReuse

An RSP-relative slot is reused after an unknown-effect call, a local object's address is published through global memory and later observed by a second function, and a spilled receiver remains separate from its +0x20 object field. The stack-address route demonstrates provenance only; it does not claim the local remains alive after its publisher returns. The graphs omit RBP and retain exact frame and cross-function routes.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["stack_slot_reuse_after_unknown_effect<br/>ram:0xa21000"])
CALL_F1(["stack_address_escape_publisher<br/>ram:0xa21100"])
CALL_F2(["stack_address_escape_reader<br/>ram:0xa21200"])
CALL_F3(["receiver_spill_and_object_field<br/>ram:0xa21300"])
CALL_OUTSIDE_F0_C0["Direct target outside this report<br/>0xdead7000"]
CALL_F0 -->|O4 at ram:0xa21003 / direct| CALL_OUTSIDE_F0_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_OUTSIDE_F0_C0 externalTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-b18b02fbf64744d46ff5aed95a7a8c8bb31f11979a9a60185a03ef3ecd8cebe9` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| stack_slot_reuse_after_unknown_effect | class-recovery-s1-15-stack-frame-effects-v1 | yes | none |
| stack_address_escape_publisher | class-recovery-s1-15-stack-frame-effects-v1 | yes | none |
| stack_address_escape_reader | none | no | none |
| receiver_spill_and_object_field | class-recovery-s1-15-stack-frame-effects-v1 | yes | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| stack_slot_reuse_after_unknown_effect | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| stack_address_escape_publisher | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| stack_address_escape_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| receiver_spill_and_object_field | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| stack_slot_reuse_after_unknown_effect | ram:0xa21000 | 2 | 8 | 12 | 1 | 3 | yes |
| stack_address_escape_publisher | ram:0xa21100 | 1 | 7 | 12 | 0 | 2 | yes |
| stack_address_escape_reader | ram:0xa21200 | 1 | 4 | 7 | 0 | 2 | yes |
| receiver_spill_and_object_field | ram:0xa21300 | 1 | 8 | 12 | 0 | 3 | yes |

## Query observations

- Backward and forward slices from the reused slot, escaped local base, and reloaded receiver show stack address formation, the lifetime boundary, the global-memory pointer transfer, and the receiver spill-to-field route without merging the stack slot into the pointee.

## Function stack_slot_reuse_after_unknown_effect

Entry: ram:0xa21000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void reuse_stack_slot(void) {
    unsigned long long first = 1;
    opaque_call();
    unsigned long long second = 2;
    (void)second;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21000 | 0 | INT_SUB | RSP | RSP, 0x40:8 |
| ram:0xa21001 | 0 | INT_ADD | u_a21100:8 | RSP, 0x20:8 |
| ram:0xa21002 | 0 | STORE | — | 0x1:8, u_a21100:8, 0x1:8 |
| ram:0xa21003 | 0 | CALL | — | 0xdead7000:8 |
| ram:0xa21004 | 0 | STORE | — | 0x1:8, u_a21100:8, 0x2:8 |
| ram:0xa21005 | 0 | LOAD | u_a21108:8 | 0x1:8, u_a21100:8 |
| ram:0xa21006 | 0 | INT_ADD | RSP | RSP, 0x40:8 |
| ram:0xa21007 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa21000 … ram:0xa21003\nops=4"]
F0_B2["B2\nram:0xa21004 … ram:0xa21007\nops=4"]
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
F0_V4["V4 SSA output\nu_a21108:8"]
F0_V5["V5 SSA output\nRSP"]
F0_V6["V6 local entry\nRSP"]
class F0_V6 entryPoint;
F0_V7["V7 constant\n0x40:8\n0x40"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x20:8\n0x20"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x1:8\n0x1"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0xdead7000:8\n0xdead7000"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x2:8\n0x2"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x0:8\n0x0"]
class F0_V12 constantValue;
F0_O1["O1 INT_SUB\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 STORE\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 CALL\nB1"]
F0_O5["O5 STORE\nB2"]
class F0_O5 loadStoreOperation;
F0_O6["O6 LOAD\nB2"]
class F0_O6 loadStoreOperation;
F0_O7["O7 INT_ADD\nB2"]
F0_O8["O8 RETURN\nB2"]
F0_V6 -->|input 0| F0_O1
F0_V7 -->|input 1| F0_O1
F0_O1 -->|writes RSP / input 0| F0_O2
F0_V8 -->|input 1| F0_O2
F0_V9 -->|input 0| F0_O3
F0_O2 -->|writes u_a21100:8 / input 1| F0_O3
F0_V9 -->|input 2| F0_O3
F0_V10 -->|input 0| F0_O4
F0_V9 -->|input 0| F0_O5
F0_O2 -->|writes u_a21100:8 / input 1| F0_O5
F0_V11 -->|input 2| F0_O5
F0_V9 -->|input 0| F0_O6
F0_O2 -->|writes u_a21100:8 / input 1| F0_O6
F0_O6 -->|writes u_a21108:8| F0_V4
F0_V1 -->|input 0| F0_O7
F0_V7 -->|input 1| F0_O7
F0_O7 -->|writes RSP| F0_V5
F0_V12 -->|input 0| F0_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa21000 + 0 | INT_SUB | V6, V7 | V2 | true | exact under CFG |
| O2 | B1 | ram:0xa21001 + 0 | INT_ADD | V2, V8 | V3 | true | exact under CFG |
| O3 | B1 | ram:0xa21002 + 0 | STORE | V9, V3, V9 | — | true | exact under CFG |
| O4 | B1 | ram:0xa21003 + 0 | CALL | V10 | — | true | exact under CFG |
| O5 | B2 | ram:0xa21004 + 0 | STORE | V9, V3, V11 | — | true | exact under CFG |
| O6 | B2 | ram:0xa21005 + 0 | LOAD | V9, V3 | V4 | true | exact under CFG |
| O7 | B2 | ram:0xa21006 + 0 | INT_ADD | V1, V7 | V5 | true | exact under CFG |
| O8 | B2 | ram:0xa21007 + 0 | RETURN | V12 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSP | O4 | — |  | yes |
| V2 | SSA output | RSP | O1 | — |  | yes |
| V3 | SSA output | u_a21100:8 | O2 | — |  | yes |
| V4 | SSA output | u_a21108:8 | O6 | — |  | yes |
| V5 | SSA output | RSP | O7 | — |  | yes |
| V6 | local entry | RSP | — | — |  | yes |
| V7 | constant | 0x40:8 | — | 0x40 |  | yes |
| V8 | constant | 0x20:8 | — | 0x20 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0xdead7000:8 | — | 0xdead7000 |  | yes |
| V11 | constant | 0x2:8 | — | 0x2 |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_SUB input[0] | V6 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V2 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 STORE input[1] | V3 | u_a21100:8 |
| RSP (register offset 0x20, 8 bytes) | O5 STORE input[1] | V3 | u_a21100:8 |
| RSP (register offset 0x20, 8 bytes) | O6 LOAD input[1] | V3 | u_a21100:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| stack_slot_reuse_after_unknown_effect@ram:10620928/g:1/call:10620931:0 | 0 | O4 | V10 | 0xdead7000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V3 | V9 | 8 | none observed | no |
| M2 | O5 | STORE | V3 | V11 | 8 | M1 | yes |
| M3 | O6 | LOAD | V3 | V4 | 8 | M2 | yes |

## Function stack_address_escape_publisher

Entry: ram:0xa21100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct LocalRecord { unsigned long long escaped_field; };
LocalRecord *shared_local;
void publish_stack_address(void) {
    LocalRecord local; local.escaped_field = 0x1234;
    shared_local = &local;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21100 | 0 | INT_SUB | RSP | RSP, 0x40:8 |
| ram:0xa21101 | 0 | INT_ADD | u_a21200:8 | RSP, 0x20:8 |
| ram:0xa21102 | 0 | INT_ADD | u_a21208:8 | u_a21200:8, 0x8:8 |
| ram:0xa21103 | 0 | STORE | — | 0x1:8, u_a21208:8, 0x1234:8 |
| ram:0xa21104 | 0 | STORE | — | 0x1:8, 0xb02000:8, u_a21200:8 |
| ram:0xa21105 | 0 | INT_ADD | RSP | RSP, 0x40:8 |
| ram:0xa21106 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xa21100 … ram:0xa21106\nops=7"]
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
F1_V4["V4 SSA output\nRSP"]
F1_V5["V5 local entry\nRSP"]
class F1_V5 entryPoint;
F1_V6["V6 constant\n0x40:8\n0x40"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x20:8\n0x20"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0x8:8\n0x8"]
class F1_V8 constantValue;
F1_V9["V9 constant\n0x1:8\n0x1"]
class F1_V9 constantValue;
F1_V10["V10 constant\n0x1234:8\n0x1234"]
class F1_V10 constantValue;
F1_V11["V11 constant\n0xb02000:8\n0xb02000"]
class F1_V11 constantValue;
F1_V12["V12 constant\n0x0:8\n0x0"]
class F1_V12 constantValue;
F1_O1["O1 INT_SUB\nB1"]
F1_O2["O2 INT_ADD\nB1"]
F1_O3["O3 INT_ADD\nB1"]
F1_O4["O4 STORE\nB1"]
class F1_O4 loadStoreOperation;
F1_O5["O5 STORE\nB1"]
class F1_O5 loadStoreOperation;
F1_O6["O6 INT_ADD\nB1"]
F1_O7["O7 RETURN\nB1"]
F1_V5 -->|input 0| F1_O1
F1_V6 -->|input 1| F1_O1
F1_O1 -->|writes RSP / input 0| F1_O2
F1_V7 -->|input 1| F1_O2
F1_O2 -->|writes u_a21200:8 / input 0| F1_O3
F1_V8 -->|input 1| F1_O3
F1_V9 -->|input 0| F1_O4
F1_O3 -->|writes u_a21208:8 / input 1| F1_O4
F1_V10 -->|input 2| F1_O4
F1_V9 -->|input 0| F1_O5
F1_V11 -->|input 1| F1_O5
F1_O2 -->|writes u_a21200:8 / input 2| F1_O5
F1_O1 -->|writes RSP / input 0| F1_O6
F1_V6 -->|input 1| F1_O6
F1_O6 -->|writes RSP| F1_V4
F1_V12 -->|input 0| F1_O7
F1_GM_ram_11542528_8{{"GLOBAL ram [0xb02000, 0xb02008&#41;"}}
class F1_GM_ram_11542528_8 globalMemory;
F1_O5 -->|STORE writes ram:0xb02000 &#40;8 bytes&#41;| F1_GM_ram_11542528_8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa21100 + 0 | INT_SUB | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa21101 + 0 | INT_ADD | V1, V7 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa21102 + 0 | INT_ADD | V2, V8 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xa21103 + 0 | STORE | V9, V3, V10 | — | true | exact under CFG |
| O5 | B1 | ram:0xa21104 + 0 | STORE | V9, V11, V2 | — | true | exact under CFG |
| O6 | B1 | ram:0xa21105 + 0 | INT_ADD | V1, V6 | V4 | true | exact under CFG |
| O7 | B1 | ram:0xa21106 + 0 | RETURN | V12 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RSP | O1 | — |  | yes |
| V2 | SSA output | u_a21200:8 | O2 | — |  | yes |
| V3 | SSA output | u_a21208:8 | O3 | — |  | yes |
| V4 | SSA output | RSP | O6 | — |  | yes |
| V5 | local entry | RSP | — | — |  | yes |
| V6 | constant | 0x40:8 | — | 0x40 |  | yes |
| V7 | constant | 0x20:8 | — | 0x20 |  | yes |
| V8 | constant | 0x8:8 | — | 0x8 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x1234:8 | — | 0x1234 |  | yes |
| V11 | constant | 0xb02000:8 | — | 0xb02000 |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_SUB input[0] | V5 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V1 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 INT_ADD input[0] | V2 | u_a21200:8 |
| RSP (register offset 0x20, 8 bytes) | O4 STORE input[1] | V3 | u_a21208:8 |
| RSP (register offset 0x20, 8 bytes) | O5 STORE input[2] | V2 | u_a21200:8 |
| RSP (register offset 0x20, 8 bytes) | O6 INT_ADD input[0] | V1 | RSP (register offset 0x20, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O4 | STORE | V3 | V10 | 8 | none observed | no |
| M2 | O5 | STORE | V11 | V2 | 8 | M1 | no |

## Function stack_address_escape_reader

Entry: ram:0xa21200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
// The later machine-level observation may use a dangling pointer; it is not a lifetime-validity claim.
unsigned long long consume_escaped_local(void) {
    return shared_local->escaped_field;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21200 | 0 | LOAD | u_a21300:8 | 0x1:8, 0xb02000:8 |
| ram:0xa21201 | 0 | INT_ADD | u_a21308:8 | u_a21300:8, 0x8:8 |
| ram:0xa21202 | 0 | LOAD | u_a21310:8 | 0x1:8, u_a21308:8 |
| ram:0xa21203 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xa21200 … ram:0xa21203\nops=4"]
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
F2_V3["V3 SSA output\nu_a21310:8"]
F2_V4["V4 constant\n0x1:8\n0x1"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0xb02000:8\n0xb02000"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x8:8\n0x8"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0x0:8\n0x0"]
class F2_V7 constantValue;
F2_O1["O1 LOAD\nB1"]
class F2_O1 loadStoreOperation;
F2_O2["O2 INT_ADD\nB1"]
F2_O3["O3 LOAD\nB1"]
class F2_O3 loadStoreOperation;
F2_O4["O4 RETURN\nB1"]
F2_V4 -->|input 0| F2_O1
F2_V5 -->|input 1| F2_O1
F2_O1 -->|writes u_a21300:8 / input 0| F2_O2
F2_V6 -->|input 1| F2_O2
F2_V4 -->|input 0| F2_O3
F2_O2 -->|writes u_a21308:8 / input 1| F2_O3
F2_O3 -->|writes u_a21310:8| F2_V3
F2_V7 -->|input 0| F2_O4
F2_GM_ram_11542528_8{{"GLOBAL ram [0xb02000, 0xb02008&#41;"}}
class F2_GM_ram_11542528_8 globalMemory;
F2_GM_ram_11542528_8 -->|LOAD reads ram:0xb02000 &#40;8 bytes&#41;| F2_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa21200 + 0 | LOAD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa21201 + 0 | INT_ADD | V1, V6 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa21202 + 0 | LOAD | V4, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xa21203 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a21300:8 | O1 | — |  | yes |
| V2 | SSA output | u_a21308:8 | O2 | — |  | yes |
| V3 | SSA output | u_a21310:8 | O3 | — |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | constant | 0xb02000:8 | — | 0xb02000 |  | yes |
| V6 | constant | 0x8:8 | — | 0x8 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| M1 | O1 | LOAD | V5 | V1 | 8 | none observed | no |
| M2 | O3 | LOAD | V2 | V3 | 8 | M1 | no |

## Function receiver_spill_and_object_field

Entry: ram:0xa21300; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Receiver { unsigned int field_0x20; };
unsigned int receiver_method(Receiver *self) {
    Receiver *saved = self;
    return saved->field_0x20;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21300 | 0 | INT_SUB | RSP | RSP, 0x38:8 |
| ram:0xa21301 | 0 | INT_ADD | u_a21400:8 | RSP, 0x20:8 |
| ram:0xa21302 | 0 | STORE | — | 0x1:8, u_a21400:8, RCX |
| ram:0xa21303 | 0 | LOAD | u_a21408:8 | 0x1:8, u_a21400:8 |
| ram:0xa21304 | 0 | INT_ADD | u_a21410:8 | u_a21408:8, 0x20:8 |
| ram:0xa21305 | 0 | LOAD | u_a21418:4 | 0x1:8, u_a21410:8 |
| ram:0xa21306 | 0 | INT_ADD | RSP | RSP, 0x38:8 |
| ram:0xa21307 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0xa21300 … ram:0xa21307\nops=8"]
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
F3_V5["V5 SSA output\nu_a21418:4"]
F3_V6["V6 SSA output\nRSP"]
F3_V7["V7 local entry\nRSP"]
class F3_V7 entryPoint;
F3_V8["V8 constant\n0x38:8\n0x38"]
class F3_V8 constantValue;
F3_V9["V9 constant\n0x20:8\n0x20"]
class F3_V9 constantValue;
F3_V10["V10 constant\n0x1:8\n0x1"]
class F3_V10 constantValue;
F3_V11["V11 local entry\nRCX"]
class F3_V11 entryPoint;
F3_V12["V12 constant\n0x0:8\n0x0"]
class F3_V12 constantValue;
F3_O1["O1 INT_SUB\nB1"]
F3_O2["O2 INT_ADD\nB1"]
F3_O3["O3 STORE\nB1"]
class F3_O3 loadStoreOperation;
F3_O4["O4 LOAD\nB1"]
class F3_O4 loadStoreOperation;
F3_O5["O5 INT_ADD\nB1"]
F3_O6["O6 LOAD\nB1"]
class F3_O6 loadStoreOperation;
F3_O7["O7 INT_ADD\nB1"]
F3_O8["O8 RETURN\nB1"]
F3_V7 -->|input 0| F3_O1
F3_V8 -->|input 1| F3_O1
F3_O1 -->|writes RSP / input 0| F3_O2
F3_V9 -->|input 1| F3_O2
F3_V10 -->|input 0| F3_O3
F3_O2 -->|writes u_a21400:8 / input 1| F3_O3
F3_V11 -->|input 2| F3_O3
F3_V10 -->|input 0| F3_O4
F3_O2 -->|writes u_a21400:8 / input 1| F3_O4
F3_O4 -->|writes u_a21408:8 / input 0| F3_O5
F3_V9 -->|input 1| F3_O5
F3_V10 -->|input 0| F3_O6
F3_O5 -->|writes u_a21410:8 / input 1| F3_O6
F3_O6 -->|writes u_a21418:4| F3_V5
F3_O1 -->|writes RSP / input 0| F3_O7
F3_V8 -->|input 1| F3_O7
F3_O7 -->|writes RSP| F3_V6
F3_V12 -->|input 0| F3_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa21300 + 0 | INT_SUB | V7, V8 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa21301 + 0 | INT_ADD | V1, V9 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa21302 + 0 | STORE | V10, V2, V11 | — | true | exact under CFG |
| O4 | B1 | ram:0xa21303 + 0 | LOAD | V10, V2 | V3 | true | exact under CFG |
| O5 | B1 | ram:0xa21304 + 0 | INT_ADD | V3, V9 | V4 | true | exact under CFG |
| O6 | B1 | ram:0xa21305 + 0 | LOAD | V10, V4 | V5 | true | exact under CFG |
| O7 | B1 | ram:0xa21306 + 0 | INT_ADD | V1, V8 | V6 | true | exact under CFG |
| O8 | B1 | ram:0xa21307 + 0 | RETURN | V12 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RSP | O1 | — |  | yes |
| V2 | SSA output | u_a21400:8 | O2 | — |  | yes |
| V3 | SSA output | u_a21408:8 | O4 | — |  | yes |
| V4 | SSA output | u_a21410:8 | O5 | — |  | yes |
| V5 | SSA output | u_a21418:4 | O6 | — |  | yes |
| V6 | SSA output | RSP | O7 | — |  | yes |
| V7 | local entry | RSP | — | — |  | yes |
| V8 | constant | 0x38:8 | — | 0x38 |  | yes |
| V9 | constant | 0x20:8 | — | 0x20 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | local entry | RCX | — | — |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_SUB input[0] | V7 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V1 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 STORE input[1] | V2 | u_a21400:8 |
| RCX (register offset 0x8, 8 bytes) | O3 STORE input[2] | V11 | RCX (register offset 0x8, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O4 LOAD input[1] | V2 | u_a21400:8 |
| RSP (register offset 0x20, 8 bytes) | O5 INT_ADD input[0] | V3 | u_a21408:8 |
| RSP (register offset 0x20, 8 bytes) | O6 LOAD input[1] | V4 | u_a21410:8 |
| RSP (register offset 0x20, 8 bytes) | O7 INT_ADD input[0] | V1 | RSP (register offset 0x20, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V2 | V11 | 8 | none observed | no |
| M2 | O4 | LOAD | V2 | V3 | 8 | M1 | no |
| M3 | O6 | LOAD | V4 | V5 | 4 | M2 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: stack_slot_reuse_after_unknown_effect / V3 SSA output / u_a21100:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["stack_slot_reuse_after_unknown_effect / V2 SSA output<br/>RSP<br/>def O1"])
F0_V3(("stack_slot_reuse_after_unknown_effect / V3 SSA output<br/>u_a21100:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V6(["stack_slot_reuse_after_unknown_effect / V6 local entry<br/>RSP"])
class F0_V6 entryPoint;
F0_V7(["stack_slot_reuse_after_unknown_effect / V7 constant<br/>0x40:8<br/>0x40"])
class F0_V7 constantValue;
F0_V8(["stack_slot_reuse_after_unknown_effect / V8 constant<br/>0x20:8<br/>0x20"])
class F0_V8 constantValue;
F0_O1["stack_slot_reuse_after_unknown_effect / O1 INT_SUB<br/>ram:0xa21000<br/>writes RSP<br/>inputs RSP, 0x40:8"]
F0_O2["stack_slot_reuse_after_unknown_effect / O2 INT_ADD<br/>ram:0xa21001<br/>writes u_a21100:8<br/>inputs RSP, 0x20:8"]
F0_O2 -->|value / def-use / must| F0_V2
F0_O1 -->|value / def-use / must| F0_V6
F0_O1 -->|value / def-use / must| F0_V7
F0_O2 -->|value / def-use / must| F0_V8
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

Completeness: **partial**; reason: `unknown_store_aliases`; traversed states: **5**; nodes: **5**; edges: **5**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("stack_slot_reuse_after_unknown_effect / V3 SSA output<br/>u_a21100:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V4(["stack_slot_reuse_after_unknown_effect / V4 SSA output<br/>u_a21108:8<br/>def O6"])
F0_O3["stack_slot_reuse_after_unknown_effect / O3 STORE<br/>ram:0xa21002<br/>inputs 0x1:8, u_a21100:8, 0x1:8"]
class F0_O3 loadStoreOperation;
F0_O5["stack_slot_reuse_after_unknown_effect / O5 STORE<br/>ram:0xa21004<br/>inputs 0x1:8, u_a21100:8, 0x2:8"]
class F0_O5 loadStoreOperation;
F0_O6["stack_slot_reuse_after_unknown_effect / O6 LOAD<br/>ram:0xa21005<br/>writes u_a21108:8<br/>inputs 0x1:8, u_a21100:8"]
class F0_O6 loadStoreOperation;
F0_V3 -->|address / must| F0_O3
F0_V3 -->|address / must| F0_O5
F0_V3 -->|address / must| F0_O6
F0_O5 -.->|memory contents / may| F0_O6
F0_O6 -->|value / def-use / must| F0_V4
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_store_aliases<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: stack_address_escape_publisher / V2 SSA output / u_a21200:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["stack_address_escape_publisher / V1 SSA output<br/>RSP<br/>def O1"])
F1_V2(("stack_address_escape_publisher / V2 SSA output<br/>u_a21200:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 traversalOrigin;
F1_V5(["stack_address_escape_publisher / V5 local entry<br/>RSP"])
class F1_V5 entryPoint;
F1_V6(["stack_address_escape_publisher / V6 constant<br/>0x40:8<br/>0x40"])
class F1_V6 constantValue;
F1_V7(["stack_address_escape_publisher / V7 constant<br/>0x20:8<br/>0x20"])
class F1_V7 constantValue;
F1_O1["stack_address_escape_publisher / O1 INT_SUB<br/>ram:0xa21100<br/>writes RSP<br/>inputs RSP, 0x40:8"]
F1_O2["stack_address_escape_publisher / O2 INT_ADD<br/>ram:0xa21101<br/>writes u_a21200:8<br/>inputs RSP, 0x20:8"]
F1_O2 -->|value / def-use / must| F1_V1
F1_O1 -->|value / def-use / must| F1_V5
F1_O1 -->|value / def-use / must| F1_V6
F1_O2 -->|value / def-use / must| F1_V7
F1_V1 -->|value / def-use / must| F1_O1
F1_V2 -->|value / def-use / must| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `global_memory_order_unknown`; traversed states: **12**; nodes: **12**; edges: **11**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
GlobalMemory_ram_11542528_8{{"GLOBAL MEMORY / ram [0xb02000, 0xb02008&#41; / 8 bytes"}}
class GlobalMemory_ram_11542528_8 globalMemory;
F1_V2(("stack_address_escape_publisher / V2 SSA output<br/>u_a21200:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 traversalOrigin;
F1_V3(["stack_address_escape_publisher / V3 SSA output<br/>u_a21208:8<br/>def O3"])
F1_O3["stack_address_escape_publisher / O3 INT_ADD<br/>ram:0xa21102<br/>writes u_a21208:8<br/>inputs u_a21200:8, 0x8:8"]
F1_O4["stack_address_escape_publisher / O4 STORE<br/>ram:0xa21103<br/>inputs 0x1:8, u_a21208:8, 0x1234:8"]
class F1_O4 loadStoreOperation;
F1_O5["stack_address_escape_publisher / O5 STORE<br/>ram:0xa21104<br/>inputs 0x1:8, 0xb02000:8, u_a21200:8"]
class F1_O5 loadStoreOperation;
F2_V1(["stack_address_escape_reader / V1 SSA output<br/>u_a21300:8<br/>def O1"])
F2_V2(["stack_address_escape_reader / V2 SSA output<br/>u_a21308:8<br/>def O2"])
F2_V3(["stack_address_escape_reader / V3 SSA output<br/>u_a21310:8<br/>def O3"])
F2_O1["stack_address_escape_reader / O1 LOAD<br/>ram:0xa21200<br/>writes u_a21300:8<br/>inputs 0x1:8, 0xb02000:8"]
class F2_O1 loadStoreOperation;
F2_O2["stack_address_escape_reader / O2 INT_ADD<br/>ram:0xa21201<br/>writes u_a21308:8<br/>inputs u_a21300:8, 0x8:8"]
F2_O3["stack_address_escape_reader / O3 LOAD<br/>ram:0xa21202<br/>writes u_a21310:8<br/>inputs 0x1:8, u_a21308:8"]
class F2_O3 loadStoreOperation;
GlobalMemory_ram_11542528_8 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0xb02000 &#40;8 bytes&#41;| F2_O1
F1_V2 -->|value / def-use / must| F1_O3
F1_V2 -->|value / def-use / must| F1_O5
F1_V3 -->|address / must| F1_O4
F1_O3 -->|value / def-use / must| F1_V3
F1_O5 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0xb02000 &#40;8 bytes&#41;| GlobalMemory_ram_11542528_8
F2_V1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F2_O2
F2_V2 -->|address / must / unknown&#40;global_memory_execution_context&#41;| F2_O3
F2_O1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F2_V1
F2_O2 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F2_V2
F2_O3 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F2_V3
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V2_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: global_memory_order_unknown<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V2_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 3: receiver_spill_and_object_field / V3 SSA output / u_a21408:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **14**; nodes: **12**; edges: **13**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V1(["receiver_spill_and_object_field / V1 SSA output<br/>RSP<br/>def O1"])
F3_V2(["receiver_spill_and_object_field / V2 SSA output<br/>u_a21400:8<br/>def O2"])
F3_V3(("receiver_spill_and_object_field / V3 SSA output<br/>u_a21408:8<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F3_V3 traversalOrigin;
F3_V7(["receiver_spill_and_object_field / V7 local entry<br/>RSP"])
class F3_V7 entryPoint;
F3_V8(["receiver_spill_and_object_field / V8 constant<br/>0x38:8<br/>0x38"])
class F3_V8 constantValue;
F3_V9(["receiver_spill_and_object_field / V9 constant<br/>0x20:8<br/>0x20"])
class F3_V9 constantValue;
F3_V10(["receiver_spill_and_object_field / V10 constant<br/>0x1:8<br/>0x1"])
class F3_V10 constantValue;
F3_V11(["receiver_spill_and_object_field / V11 local entry<br/>RCX"])
class F3_V11 entryPoint;
F3_O1["receiver_spill_and_object_field / O1 INT_SUB<br/>ram:0xa21300<br/>writes RSP<br/>inputs RSP, 0x38:8"]
F3_O2["receiver_spill_and_object_field / O2 INT_ADD<br/>ram:0xa21301<br/>writes u_a21400:8<br/>inputs RSP, 0x20:8"]
F3_O3["receiver_spill_and_object_field / O3 STORE<br/>ram:0xa21302<br/>inputs 0x1:8, u_a21400:8, RCX"]
class F3_O3 loadStoreOperation;
F3_O4["receiver_spill_and_object_field / O4 LOAD<br/>ram:0xa21303<br/>writes u_a21408:8<br/>inputs 0x1:8, u_a21400:8"]
class F3_O4 loadStoreOperation;
F3_O2 -->|value / def-use / must| F3_V1
F3_O3 -->|address / must| F3_V2
F3_O4 -->|address / must| F3_V2
F3_O1 -->|value / def-use / must| F3_V7
F3_O1 -->|value / def-use / must| F3_V8
F3_O2 -->|value / def-use / must| F3_V9
F3_O3 -->|value / def-use / must| F3_V10
F3_O4 -->|value / def-use / must| F3_V10
F3_O3 -->|value / def-use / must| F3_V11
F3_V1 -->|value / def-use / must| F3_O1
F3_V2 -->|value / def-use / must| F3_O2
F3_O4 -->|memory contents / must| F3_O3
F3_V3 -->|value / def-use / must| F3_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F3_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F3_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V3(("receiver_spill_and_object_field / V3 SSA output<br/>u_a21408:8<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F3_V3 traversalOrigin;
F3_V4(["receiver_spill_and_object_field / V4 SSA output<br/>u_a21410:8<br/>def O5"])
F3_V5(["receiver_spill_and_object_field / V5 SSA output<br/>u_a21418:4<br/>def O6"])
F3_O5["receiver_spill_and_object_field / O5 INT_ADD<br/>ram:0xa21304<br/>writes u_a21410:8<br/>inputs u_a21408:8, 0x20:8"]
F3_O6["receiver_spill_and_object_field / O6 LOAD<br/>ram:0xa21305<br/>writes u_a21418:4<br/>inputs 0x1:8, u_a21410:8"]
class F3_O6 loadStoreOperation;
F3_V3 -->|value / def-use / must| F3_O5
F3_V4 -->|address / must| F3_O6
F3_O5 -->|value / def-use / must| F3_V4
F3_O6 -->|value / def-use / must| F3_V5
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

