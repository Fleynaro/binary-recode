# Global DFG Integration Report: NewMayTargetInvalidatesGuarantee

One CALLIND executes in a loop. Its writable target slot is initialized from an exact image relocation to the preserving callee; that body writes the mutator address back to the slot. The canonical SSA PHI at the loop header merges the initial RAX target with the target reloaded on the backedge, so the same static callsite can reach the mutator on a later visit. The payload access remains visible under the historical kind == 1 branch, while the target/effect remainder stays open.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["late_may_target_driver<br/>ram:0xd63000"])
CALL_F1(["late_may_target_preserving_A<br/>ram:0xd63100"])
CALL_F2(["late_may_target_mutator_B<br/>ram:0xd63200"])
CALL_F0 -->|O13 at ram:0xd63004 / listed candidate| CALL_F2
CALL_F0 -->|O13 at ram:0xd63004 / listed candidate| CALL_F1
CALL_UNKNOWN_F0_C0{{"Residual target/effect unknown"}}
CALL_F0 -.->|O13 at ram:0xd63004 / residual unknown| CALL_UNKNOWN_F0_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_UNKNOWN_F0_C0 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-b96cd41b5f3be563bbf48eeecdd8fed88219955ec61472fc3e39e3946b257a22` (epoch 1) pinned to Global DFG target revision 4. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| late_may_target_driver | none | no | none |
| late_may_target_preserving_A | none | no | none |
| late_may_target_mutator_B | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| late_may_target_driver | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| late_may_target_preserving_A | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| late_may_target_mutator_B | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| late_may_target_driver | ram:0xd63000 | 7 | 23 | 27 | 1 | 6 | yes |
| late_may_target_preserving_A | ram:0xd63100 | 1 | 2 | 4 | 0 | 1 | yes |
| late_may_target_mutator_B | ram:0xd63200 | 1 | 3 | 5 | 0 | 1 | yes |

## Query observations

- The report traverses both the pre-call discriminator and the target PHI, then shows both discovered targets for that one loop-carried callsite, B's tag STORE, the driver's guarded payload read, and the absence of a must-current discriminator certificate after dispatch.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| late_may_target_driver@ram:14036992/g:1/call:14036996:1 | late_may_target_mutator_B | `RCX` | No direct callee LOAD supplied | late_may_target_driver SSA output V8 (`RCX`): local SSA value when `unknown(widened:(true && value:v3[unique:14037256:4] == const:1:4))` | No exact caller STORE in query provenance | complete |

## Function late_may_target_driver

Entry: ram:0xd63000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct MutableTag { unsigned int kind; unsigned int payload; };
void driver(MutableTag *object) {
    object->kind = 1;
    if (object->kind == 1) {
        void **dispatch_slot = (void **)0x8a0300;
        *dispatch_slot = *(void **)0x8a0200; // The image relocation initially selects A.
        do { ((void (*)(MutableTag *))*dispatch_slot)(object); } while (repeat_once);
        consume(object->payload);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd63000 | 0 | INT_ADD | u_d63100:8 | RCX, 0x0:8 |
| ram:0xd63000 | 1 | STORE | — | 0x1:8, u_d63100:8, 0x1:4 |
| ram:0xd63000 | 2 | LOAD | u_d63108:4 | 0x1:8, u_d63100:8 |
| ram:0xd63000 | 3 | INT_EQUAL | u_d6310c:1 | u_d63108:4, 0x1:4 |
| ram:0xd63000 | 4 | CBRANCH | — | 0xd63003:8, u_d6310c:1 |
| ram:0xd63001 | 0 | RETURN | — | 0x0:8 |
| ram:0xd63003 | 0 | LOAD | RAX | 0x1:8, 0x8a0200:8 |
| ram:0xd63003 | 1 | STORE | — | 0x1:8, 0x8a0300:8, RAX |
| ram:0xd63003 | 2 | COPY | u_d63110:8 | RCX |
| ram:0xd63003 | 3 | COPY | RBX | 0x0:8 |
| ram:0xd63003 | 4 | BRANCH | — | 0xd63004:8 |
| ram:0xd63004 | 0 | COPY | RCX | u_d63110:8 |
| ram:0xd63004 | 1 | CALLIND | — | RAX |
| ram:0xd63005 | 0 | INT_EQUAL | u_d63130:1 | RBX, 0x0:8 |
| ram:0xd63005 | 1 | INT_ADD | u_d63138:8 | RBX, 0x1:8 |
| ram:0xd63005 | 2 | COPY | RBX | u_d63138:8 |
| ram:0xd63005 | 3 | CBRANCH | — | 0xd63008:8, u_d63130:1 |
| ram:0xd63006 | 0 | COPY | RCX | u_d63110:8 |
| ram:0xd63006 | 1 | INT_ADD | u_d63140:8 | RCX, 0x8:8 |
| ram:0xd63006 | 2 | LOAD | u_d63148:4 | 0x1:8, u_d63140:8 |
| ram:0xd63006 | 3 | RETURN | — | 0x0:8 |
| ram:0xd63008 | 0 | LOAD | RAX | 0x1:8, 0x8a0300:8 |
| ram:0xd63008 | 1 | BRANCH | — | 0xd63004:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd63000 … ram:0xd63000\nops=5"]
F0_B2["B2\nram:0xd63001 … ram:0xd63001\nops=1"]
F0_B3["B3\nram:0xd63003 … ram:0xd63003\nops=5"]
F0_B4["B4\nram:0xd63004 … ram:0xd63004\nops=2\nloop header"]
F0_B5["B5\nram:0xd63005 … ram:0xd63005\nops=4"]
F0_B6["B6\nram:0xd63006 … ram:0xd63006\nops=4"]
F0_B7["B7\nram:0xd63008 … ram:0xd63008\nops=2"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B3
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B3 -->|e4 unconditional / in-slot 0| F0_B4
F0_B4 -->|e5 unconditional / in-slot 0| F0_B5
F0_B5 -->|e6 taken / in-slot 0| F0_B7
F0_B5 -->|e7 fallthrough / in-slot 0| F0_B6
F0_B7 -->|e8 unconditional / in-slot 1| F0_B4
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v3[u_d63108:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v3[u_d63108:4] != 0x1:4 | no |
| e4 | B3 | 0 | B4 | 0 | unconditional | true | no |
| e5 | B4 | 0 | B5 | 0 | unconditional | true | no |
| e6 | B5 | 0 | B7 | 0 | taken | value:v1[RBX] == 0x0:8 | no |
| e7 | B5 | 1 | B6 | 0 | fallthrough | value:v1[RBX] != 0x0:8 | no |
| e8 | B7 | 0 | B4 | 1 | unconditional | true | yes |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nRBX"]
F0_V7["V7 SSA output\nRBX"]
F0_V8["V8 SSA output\nRCX"]
F0_V11["V11 SSA output\nRBX"]
F0_V14["V14 SSA output\nu_d63148:4"]
F0_V16["V16 local entry\nRCX"]
class F0_V16 entryPoint;
F0_V17["V17 constant\n0x0:8\n0x0"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0x1:8\n0x1"]
class F0_V18 constantValue;
F0_V19["V19 constant\n0x1:4\n0x1"]
class F0_V19 constantValue;
F0_V20["V20 constant\n0xd63003:8\n0xd63003"]
class F0_V20 constantValue;
F0_V21["V21 constant\n0x8a0200:8\n0x8a0200"]
class F0_V21 constantValue;
F0_V22["V22 constant\n0x8a0300:8\n0x8a0300"]
class F0_V22 constantValue;
F0_V23["V23 constant\n0xd63004:8\n0xd63004"]
class F0_V23 constantValue;
F0_V24["V24 PHI\nu_d63110:8"]
F0_V25["V25 PHI\nRAX"]
F0_V26["V26 constant\n0xd63008:8\n0xd63008"]
class F0_V26 constantValue;
F0_V27["V27 constant\n0x8:8\n0x8"]
class F0_V27 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 STORE\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 LOAD\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 INT_EQUAL\nB1"]
F0_O5["O5 CBRANCH\nB1"]
F0_O6["O6 RETURN\nB2"]
F0_O7["O7 LOAD\nB3"]
class F0_O7 loadStoreOperation;
F0_O8["O8 STORE\nB3"]
class F0_O8 loadStoreOperation;
F0_O9["O9 COPY\nB3"]
F0_O10["O10 COPY\nB3"]
F0_O11["O11 BRANCH\nB3"]
F0_O12["O12 COPY\nB4"]
F0_O13["O13 CALLIND\nB4"]
F0_O14["O14 INT_EQUAL\nB5"]
F0_O15["O15 INT_ADD\nB5"]
F0_O16["O16 COPY\nB5"]
F0_O17["O17 CBRANCH\nB5"]
F0_O18["O18 COPY\nB6"]
F0_O19["O19 INT_ADD\nB6"]
F0_O20["O20 LOAD\nB6"]
class F0_O20 loadStoreOperation;
F0_O21["O21 RETURN\nB6"]
F0_O22["O22 LOAD\nB7"]
class F0_O22 loadStoreOperation;
F0_O23["O23 BRANCH\nB7"]
F0_V16 -->|input 0| F0_O1
F0_V17 -->|input 1| F0_O1
F0_V18 -->|input 0| F0_O2
F0_O1 -->|writes u_d63100:8 / input 1| F0_O2
F0_V19 -->|input 2| F0_O2
F0_V18 -->|input 0| F0_O3
F0_O1 -->|writes u_d63100:8 / input 1| F0_O3
F0_O3 -->|writes u_d63108:4 / input 0| F0_O4
F0_V19 -->|input 1| F0_O4
F0_V20 -->|input 0| F0_O5
F0_O4 -->|writes u_d6310c:1 / input 1| F0_O5
F0_V17 -->|input 0| F0_O6
F0_V18 -->|input 0| F0_O7
F0_V21 -->|input 1| F0_O7
F0_V18 -->|input 0| F0_O8
F0_V22 -->|input 1| F0_O8
F0_O7 -->|writes RAX / input 2| F0_O8
F0_V16 -->|input 0| F0_O9
F0_V17 -->|input 0| F0_O10
F0_O10 -->|writes RBX| F0_V7
F0_V23 -->|input 0| F0_O11
F0_V24 -->|input 0| F0_O12
F0_O12 -->|writes RCX| F0_V8
F0_V25 -->|input 0| F0_O13
F0_V1 -->|input 0| F0_O14
F0_V17 -->|input 1| F0_O14
F0_V1 -->|input 0| F0_O15
F0_V18 -->|input 1| F0_O15
F0_O15 -->|writes u_d63138:8 / input 0| F0_O16
F0_O16 -->|writes RBX| F0_V11
F0_V26 -->|input 0| F0_O17
F0_O14 -->|writes u_d63130:1 / input 1| F0_O17
F0_V24 -->|input 0| F0_O18
F0_O18 -->|writes RCX / input 0| F0_O19
F0_V27 -->|input 1| F0_O19
F0_V18 -->|input 0| F0_O20
F0_O19 -->|writes u_d63140:8 / input 1| F0_O20
F0_O20 -->|writes u_d63148:4| F0_V14
F0_V17 -->|input 0| F0_O21
F0_V18 -->|input 0| F0_O22
F0_V22 -->|input 1| F0_O22
F0_V23 -->|input 0| F0_O23
F0_O9 -->|writes u_d63110:8 / phi e4 slot 0| F0_V24
F0_V24 -->|phi e8 slot 1| F0_V24
F0_O7 -->|writes RAX / phi e4 slot 0| F0_V25
F0_O22 -->|writes RAX / phi e8 slot 1| F0_V25
F0_GM_ram_9044480_8{{"GLOBAL ram [0x8a0200, 0x8a0208&#41;"}}
class F0_GM_ram_9044480_8 globalMemory;
F0_GM_ram_9044480_8 -->|LOAD reads ram:0x8a0200 &#40;8 bytes&#41;| F0_O7
F0_GM_ram_9044736_8{{"GLOBAL ram [0x8a0300, 0x8a0308&#41;"}}
class F0_GM_ram_9044736_8 globalMemory;
F0_O8 -->|STORE writes ram:0x8a0300 &#40;8 bytes&#41;| F0_GM_ram_9044736_8
F0_GM_ram_9044736_8 -->|LOAD reads ram:0x8a0300 &#40;8 bytes&#41;| F0_O22
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd63000 + 0 | INT_ADD | V16, V17 | V2 | true | exact under CFG |
| O2 | B1 | ram:0xd63000 + 1 | STORE | V18, V2, V19 | — | true | exact under CFG |
| O3 | B1 | ram:0xd63000 + 2 | LOAD | V18, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd63000 + 3 | INT_EQUAL | V3, V19 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xd63000 + 4 | CBRANCH | V20, V4 | — | true | exact under CFG |
| O6 | B2 | ram:0xd63001 + 0 | RETURN | V17 | — | (true && value:v3[u_d63108:4] != 0x1:4) | exact under CFG |
| O7 | B3 | ram:0xd63003 + 0 | LOAD | V18, V21 | V5 | (true && value:v3[u_d63108:4] == 0x1:4) | exact under CFG |
| O8 | B3 | ram:0xd63003 + 1 | STORE | V18, V22, V5 | — | (true && value:v3[u_d63108:4] == 0x1:4) | exact under CFG |
| O9 | B3 | ram:0xd63003 + 2 | COPY | V16 | V6 | (true && value:v3[u_d63108:4] == 0x1:4) | exact under CFG |
| O10 | B3 | ram:0xd63003 + 3 | COPY | V17 | V7 | (true && value:v3[u_d63108:4] == 0x1:4) | exact under CFG |
| O11 | B3 | ram:0xd63003 + 4 | BRANCH | V23 | — | (true && value:v3[u_d63108:4] == 0x1:4) | exact under CFG |
| O12 | B4 | ram:0xd63004 + 0 | COPY | V24 | V8 | unknown(widened:(true && value:v3[u_d63108:4] == 0x1:4)) | incomplete |
| O13 | B4 | ram:0xd63004 + 1 | CALLIND | V25 | — | unknown(widened:(true && value:v3[u_d63108:4] == 0x1:4)) | incomplete |
| O14 | B5 | ram:0xd63005 + 0 | INT_EQUAL | V1, V17 | V9 | unknown(cfg_path) | incomplete |
| O15 | B5 | ram:0xd63005 + 1 | INT_ADD | V1, V18 | V10 | unknown(cfg_path) | incomplete |
| O16 | B5 | ram:0xd63005 + 2 | COPY | V10 | V11 | unknown(cfg_path) | incomplete |
| O17 | B5 | ram:0xd63005 + 3 | CBRANCH | V26, V9 | — | unknown(cfg_path) | incomplete |
| O18 | B6 | ram:0xd63006 + 0 | COPY | V24 | V12 | unknown(cfg_path) | incomplete |
| O19 | B6 | ram:0xd63006 + 1 | INT_ADD | V12, V27 | V13 | unknown(cfg_path) | incomplete |
| O20 | B6 | ram:0xd63006 + 2 | LOAD | V18, V13 | V14 | unknown(cfg_path) | incomplete |
| O21 | B6 | ram:0xd63006 + 3 | RETURN | V17 | — | unknown(cfg_path) | incomplete |
| O22 | B7 | ram:0xd63008 + 0 | LOAD | V18, V22 | V15 | unknown(cfg_path) | incomplete |
| O23 | B7 | ram:0xd63008 + 1 | BRANCH | V23 | — | unknown(cfg_path) | incomplete |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RBX | O13 | — |  | yes |
| V2 | SSA output | u_d63100:8 | O1 | — |  | yes |
| V3 | SSA output | u_d63108:4 | O3 | — |  | yes |
| V4 | SSA output | u_d6310c:1 | O4 | — |  | yes |
| V5 | SSA output | RAX | O7 | — |  | yes |
| V6 | SSA output | u_d63110:8 | O9 | — |  | yes |
| V7 | SSA output | RBX | O10 | — |  | yes |
| V8 | SSA output | RCX | O12 | — |  | yes |
| V9 | SSA output | u_d63130:1 | O14 | — |  | yes |
| V10 | SSA output | u_d63138:8 | O15 | — |  | yes |
| V11 | SSA output | RBX | O16 | — |  | yes |
| V12 | SSA output | RCX | O18 | — |  | yes |
| V13 | SSA output | u_d63140:8 | O19 | — |  | yes |
| V14 | SSA output | u_d63148:4 | O20 | — |  | yes |
| V15 | SSA output | RAX | O22 | — |  | yes |
| V16 | local entry | RCX | — | — |  | yes |
| V17 | constant | 0x0:8 | — | 0x0 |  | yes |
| V18 | constant | 0x1:8 | — | 0x1 |  | yes |
| V19 | constant | 0x1:4 | — | 0x1 |  | yes |
| V20 | constant | 0xd63003:8 | — | 0xd63003 |  | yes |
| V21 | constant | 0x8a0200:8 | — | 0x8a0200 |  | yes |
| V22 | constant | 0x8a0300:8 | — | 0x8a0300 |  | yes |
| V23 | constant | 0xd63004:8 | — | 0xd63004 |  | yes |
| V24 | PHI | u_d63110:8 | — | — | V6 via e4[slot 0], V24 via e8[slot 1] | yes |
| V25 | PHI | RAX | — | — | V5 via e4[slot 0], V15 via e8[slot 1] | yes |
| V26 | constant | 0xd63008:8 | — | 0xd63008 |  | yes |
| V27 | constant | 0x8:8 | — | 0x8 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V16 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V2 | u_d63100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 LOAD input[1] | V2 | u_d63100:8 |
| RCX (register offset 0x8, 8 bytes) | O4 INT_EQUAL input[0] | V3 | u_d63108:4 |
| RCX (register offset 0x8, 8 bytes) | O5 CBRANCH input[1] | V4 | u_d6310c:1 |
| RCX (register offset 0x8, 8 bytes) | O9 COPY input[0] | V16 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O12 COPY input[0] | V24 | u_d63110:8 |
| RCX (register offset 0x8, 8 bytes) | O18 COPY input[0] | V24 | u_d63110:8 |
| RCX (register offset 0x8, 8 bytes) | O19 INT_ADD input[0] | V12 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O20 LOAD input[1] | V13 | u_d63140:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RBX (register offset 0x18, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| late_may_target_driver@ram:14036992/g:1/call:14036996:1 | 1 | O13 | V25 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V2 | V19 | 4 | none observed | no |
| M2 | O3 | LOAD | V2 | V3 | 4 | M1 | no |
| M3 | O7 | LOAD | V21 | V5 | 8 | M2 | no |
| M4 | O8 | STORE | V22 | V5 | 8 | M3 | no |
| M5 | O20 | LOAD | V13 | V14 | 4 | M4 | yes |
| M6 | O22 | LOAD | V22 | V15 | 8 | M5 | yes |

## Function late_may_target_preserving_A

Entry: ram:0xd63100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void preserving_target(MutableTag *object) {
    feedback_slot = mutating_target;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd63100 | 0 | STORE | — | 0x1:8, 0x8a0300:8, 0xd63200:8 |
| ram:0xd63101 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xd63100 … ram:0xd63101\nops=2"]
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
F1_V1["V1 constant\n0x1:8\n0x1"]
class F1_V1 constantValue;
F1_V2["V2 constant\n0x8a0300:8\n0x8a0300"]
class F1_V2 constantValue;
F1_V3["V3 constant\n0xd63200:8\n0xd63200"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x0:8\n0x0"]
class F1_V4 constantValue;
F1_O1["O1 STORE\nB1"]
class F1_O1 loadStoreOperation;
F1_O2["O2 RETURN\nB1"]
F1_V1 -->|input 0| F1_O1
F1_V2 -->|input 1| F1_O1
F1_V3 -->|input 2| F1_O1
F1_V4 -->|input 0| F1_O2
F1_GM_ram_9044736_8{{"GLOBAL ram [0x8a0300, 0x8a0308&#41;"}}
class F1_GM_ram_9044736_8 globalMemory;
F1_O1 -->|STORE writes ram:0x8a0300 &#40;8 bytes&#41;| F1_GM_ram_9044736_8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd63100 + 0 | STORE | V1, V2, V3 | — | true | exact under CFG |
| O2 | B1 | ram:0xd63101 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x1:8 | — | 0x1 |  | yes |
| V2 | constant | 0x8a0300:8 | — | 0x8a0300 |  | yes |
| V3 | constant | 0xd63200:8 | — | 0xd63200 |  | yes |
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

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | STORE | V2 | V3 | 8 | none observed | no |

## Function late_may_target_mutator_B

Entry: ram:0xd63200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void mutating_target_B(MutableTag *object) {
    object->kind = 2;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd63200 | 0 | INT_ADD | u_d63300:8 | RCX, 0x0:8 |
| ram:0xd63201 | 0 | STORE | — | 0x1:8, u_d63300:8, 0x2:4 |
| ram:0xd63202 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xd63200 … ram:0xd63202\nops=3"]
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
F2_V3["V3 constant\n0x0:8\n0x0"]
class F2_V3 constantValue;
F2_V4["V4 constant\n0x1:8\n0x1"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0x2:4\n0x2"]
class F2_V5 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 STORE\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 RETURN\nB1"]
F2_V2 -->|input 0| F2_O1
F2_V3 -->|input 1| F2_O1
F2_V4 -->|input 0| F2_O2
F2_O1 -->|writes u_d63300:8 / input 1| F2_O2
F2_V5 -->|input 2| F2_O2
F2_V3 -->|input 0| F2_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd63200 + 0 | INT_ADD | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd63201 + 0 | STORE | V4, V1, V5 | — | true | exact under CFG |
| O3 | B1 | ram:0xd63202 + 0 | RETURN | V3 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d63300:8 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x0:8 | — | 0x0 |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | constant | 0x2:4 | — | 0x2 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V2 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_d63300:8 |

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

### Traversal 1: late_may_target_driver / V3 SSA output / u_d63108:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **10**; nodes: **9**; edges: **10**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["late_may_target_driver / V2 SSA output<br/>u_d63100:8<br/>def O1"])
F0_V3(("late_may_target_driver / V3 SSA output<br/>u_d63108:4<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V16(["late_may_target_driver / V16 local entry<br/>RCX"])
class F0_V16 entryPoint;
F0_V17(["late_may_target_driver / V17 constant<br/>0x0:8<br/>0x0"])
class F0_V17 constantValue;
F0_V18(["late_may_target_driver / V18 constant<br/>0x1:8<br/>0x1"])
class F0_V18 constantValue;
F0_V19(["late_may_target_driver / V19 constant<br/>0x1:4<br/>0x1"])
class F0_V19 constantValue;
F0_O1["late_may_target_driver / O1 INT_ADD<br/>ram:0xd63000<br/>writes u_d63100:8<br/>inputs RCX, 0x0:8"]
F0_O2["late_may_target_driver / O2 STORE<br/>ram:0xd63000<br/>inputs 0x1:8, u_d63100:8, 0x1:4"]
class F0_O2 loadStoreOperation;
F0_O3["late_may_target_driver / O3 LOAD<br/>ram:0xd63000<br/>writes u_d63108:4<br/>inputs 0x1:8, u_d63100:8"]
class F0_O3 loadStoreOperation;
F0_O2 -->|address / must| F0_V2
F0_O3 -->|address / must| F0_V2
F0_O1 -->|value / def-use / must| F0_V16
F0_O1 -->|value / def-use / must| F0_V17
F0_O2 -->|value / def-use / must| F0_V18
F0_O3 -->|value / def-use / must| F0_V18
F0_O2 -->|value / def-use / must| F0_V19
F0_V2 -->|value / def-use / must| F0_O1
F0_O3 -.->|memory contents / may| F0_O2
F0_V3 -->|value / def-use / must| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: late_may_target_driver / V19 constant<br/>0x1:4<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F0_V19 -.->|incomplete frontier| F0_V3_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("late_may_target_driver / V3 SSA output<br/>u_d63108:4<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V4(["late_may_target_driver / V4 SSA output<br/>u_d6310c:1<br/>def O4"])
F0_O4["late_may_target_driver / O4 INT_EQUAL<br/>ram:0xd63000<br/>writes u_d6310c:1<br/>inputs u_d63108:4, 0x1:4"]
F0_O5["late_may_target_driver / O5 CBRANCH<br/>ram:0xd63000<br/>inputs 0xd63003:8, u_d6310c:1"]
F0_V3 -->|value / def-use / must| F0_O4
F0_V4 -->|control / must| F0_O5
F0_O4 -->|value / def-use / must| F0_V4
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: late_may_target_driver / O5 CBRANCH<br/>ram:0xd63000<br/>inputs 0xd63003:8, u_d6310c:1<br/>guard: unknown<br/>certainty: unknown"}}
F0_O5 -.->|incomplete frontier| F0_V3_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: late_may_target_driver / V25 PHI / RAX

#### Backward traversal

Completeness: **partial**; reason: `unknown_memory_effect`; traversed states: **34**; nodes: **21**; edges: **38**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
GlobalMemory_ram_9044736_8{{"GLOBAL MEMORY / ram [0x8a0300, 0x8a0308&#41; / 8 bytes"}}
class GlobalMemory_ram_9044736_8 globalMemory;
F0_V2(["late_may_target_driver / V2 SSA output<br/>u_d63100:8<br/>def O1"])
F0_V5(["late_may_target_driver / V5 SSA output<br/>RAX<br/>def O7"])
F0_V15(["late_may_target_driver / V15 SSA output<br/>RAX<br/>def O22"])
F0_V16(["late_may_target_driver / V16 local entry<br/>RCX"])
class F0_V16 entryPoint;
F0_V17(["late_may_target_driver / V17 constant<br/>0x0:8<br/>0x0"])
class F0_V17 constantValue;
F0_V18(["late_may_target_driver / V18 constant<br/>0x1:8<br/>0x1"])
class F0_V18 constantValue;
F0_V19(["late_may_target_driver / V19 constant<br/>0x1:4<br/>0x1"])
class F0_V19 constantValue;
F0_V21(["late_may_target_driver / V21 constant<br/>0x8a0200:8<br/>0x8a0200"])
class F0_V21 constantValue;
F0_V22(["late_may_target_driver / V22 constant<br/>0x8a0300:8<br/>0x8a0300"])
class F0_V22 constantValue;
F0_V25(("late_may_target_driver / V25 PHI<br/>RAX<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V25 traversalOrigin;
F0_O1["late_may_target_driver / O1 INT_ADD<br/>ram:0xd63000<br/>writes u_d63100:8<br/>inputs RCX, 0x0:8"]
F0_O2["late_may_target_driver / O2 STORE<br/>ram:0xd63000<br/>inputs 0x1:8, u_d63100:8, 0x1:4"]
class F0_O2 loadStoreOperation;
F0_O7["late_may_target_driver / O7 LOAD<br/>ram:0xd63003<br/>writes RAX<br/>inputs 0x1:8, 0x8a0200:8"]
class F0_O7 loadStoreOperation;
F0_O8["late_may_target_driver / O8 STORE<br/>ram:0xd63003<br/>inputs 0x1:8, 0x8a0300:8, RAX"]
class F0_O8 loadStoreOperation;
F0_O13["late_may_target_driver / O13 CALLIND<br/>ram:0xd63004<br/>inputs RAX"]
F0_O22["late_may_target_driver / O22 LOAD<br/>ram:0xd63008<br/>writes RAX<br/>inputs 0x1:8, 0x8a0300:8"]
class F0_O22 loadStoreOperation;
F1_V1(["late_may_target_preserving_A / V1 constant<br/>0x1:8<br/>0x1"])
class F1_V1 constantValue;
F1_V2(["late_may_target_preserving_A / V2 constant<br/>0x8a0300:8<br/>0x8a0300"])
class F1_V2 constantValue;
F1_V3(["late_may_target_preserving_A / V3 constant<br/>0xd63200:8<br/>0xd63200"])
class F1_V3 constantValue;
F1_O1["late_may_target_preserving_A / O1 STORE<br/>ram:0xd63100<br/>inputs 0x1:8, 0x8a0300:8, 0xd63200:8"]
class F1_O1 loadStoreOperation;
F0_O22 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x8a0300 &#40;8 bytes&#41;| GlobalMemory_ram_9044736_8
F0_O2 -->|address / must| F0_V2
F0_O2 -->|address / must / unknown&#40;slice_loop_guard&#41;| F0_V2
F0_V25 -.->|PHI alternative / may| F0_V5
F0_V25 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V5
F0_O8 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V5
F0_V25 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V15
F0_O1 -->|value / def-use / must| F0_V16
F0_O1 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V16
F0_O1 -->|value / def-use / must| F0_V17
F0_O1 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V17
F0_O2 -->|value / def-use / must| F0_V18
F0_O2 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V18
F0_O7 -->|value / def-use / must| F0_V18
F0_O7 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V18
F0_O8 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V18
F0_O22 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V18
F0_O2 -->|value / def-use / must| F0_V19
F0_O2 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V19
F0_O7 -->|address / must| F0_V21
F0_O7 -->|address / must / unknown&#40;slice_loop_guard&#41;| F0_V21
F0_O8 -->|address / must / unknown&#40;slice_loop_guard&#41;| F0_V22
F0_O22 -->|address / must / unknown&#40;slice_loop_guard&#41;| F0_V22
F0_O13 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V25
F0_V2 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O1
F0_O7 -.->|memory contents / may| F0_O2
F0_O7 -.->|memory contents / may / unknown&#40;slice_loop_guard&#41;| F0_O2
F0_V5 -->|value / def-use / must| F0_O7
F0_V5 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O7
F0_O22 -.->|memory contents / may / unknown&#40;slice_loop_guard&#41;| F0_O8
F0_O22 -.->|memory contents / may / unknown&#40;slice_loop_guard&#41;| F0_O13
F0_O22 -.->|memory contents / unknown / unknown&#40;slice_loop_guard&#41;| F0_O13
F0_V15 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O22
F1_O1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F1_V1
F1_O1 -->|address / must / unknown&#40;global_memory_execution_context&#41;| F1_V2
F1_O1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F1_V3
GlobalMemory_ram_9044736_8 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x8a0300 &#40;8 bytes&#41;| F1_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V25_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_memory_effect<br/>node: late_may_target_driver / V16 local entry<br/>RCX<br/>guard: unknown<br/>certainty: unknown"}}
F0_V16 -.->|incomplete frontier| F0_V25_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V25_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **8**; nodes: **6**; edges: **5**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V25(("late_may_target_driver / V25 PHI<br/>RAX<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V25 traversalOrigin;
F0_O13["late_may_target_driver / O13 CALLIND<br/>ram:0xd63004<br/>inputs RAX"]
F2_V1(["late_may_target_mutator_B / V1 SSA output<br/>u_d63300:8<br/>def O1"])
F2_V2(["late_may_target_mutator_B / V2 local entry<br/>RCX"])
class F2_V2 entryPoint;
F2_O1["late_may_target_mutator_B / O1 INT_ADD<br/>ram:0xd63200<br/>writes u_d63300:8<br/>inputs RCX, 0x0:8"]
F2_O2["late_may_target_mutator_B / O2 STORE<br/>ram:0xd63201<br/>inputs 0x1:8, u_d63300:8, 0x2:4"]
class F2_O2 loadStoreOperation;
F0_V25 -->|value / def-use / must| F0_O13
F0_O13 -.->|call input / may / unknown&#40;call_context_guard&#41; / call chain late_may_target_driver@ram:14036992/g:1/call:14036996:1| F2_V2
F2_V1 -->|address / must / unknown&#40;call_context_guard&#41; / call chain late_may_target_driver@ram:14036992/g:1/call:14036996:1| F2_O2
F2_V2 -->|value / def-use / must / unknown&#40;call_context_guard&#41; / call chain late_may_target_driver@ram:14036992/g:1/call:14036996:1| F2_O1
F2_O1 -->|value / def-use / must / unknown&#40;call_context_guard&#41; / call chain late_may_target_driver@ram:14036992/g:1/call:14036996:1| F2_V1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V25_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: late_may_target_mutator_B / O2 STORE<br/>ram:0xd63201<br/>inputs 0x1:8, u_d63300:8, 0x2:4<br/>guard: unknown<br/>certainty: unknown"}}
F2_O2 -.->|incomplete frontier| F0_V25_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V25_FORWARD_FRONTIER_0 traversalFrontier;
```

