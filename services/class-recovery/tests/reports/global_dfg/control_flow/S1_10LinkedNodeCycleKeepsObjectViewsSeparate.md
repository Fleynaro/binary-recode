# Global DFG Integration Report: S1_10LinkedNodeCycleKeepsObjectViewsSeparate

This machine-only program walks nullable World head/last pointers through a bounded loop, reads a guarded nested next->value path and recursive Link fields, stores reciprocal next/previous links, and invokes splice once with the same actual pointer in both argument positions. The report must keep pointer-slot storage, loaded pointee views, loop recurrence, and call-boundary aliasing inspectable without treating every node as one runtime object.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["s1_10_link_world_walk<br/>ram:0x9b0000"])
CALL_F1(["s1_10_link_splice<br/>ram:0x9b1000"])
CALL_F2(["s1_10_link_self_splice<br/>ram:0x9b2000"])
CALL_F2 -->|O4 at ram:0x9b2003 / direct| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v21-4eca42a26dbb26a94c4efb1bf086ecb3944c565f10896b6181dfe7aece10b2d3` (epoch 1) pinned to Global DFG target revision 3. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| s1_10_link_world_walk | none | no | none |
| s1_10_link_splice | none | no | none |
| s1_10_link_self_splice | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| s1_10_link_world_walk | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| s1_10_link_splice | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| s1_10_link_self_splice | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| s1_10_link_world_walk | ram:0x9b0000 | 9 | 29 | 39 | 0 | 6 | yes |
| s1_10_link_splice | ram:0x9b1000 | 1 | 5 | 7 | 0 | 2 | yes |
| s1_10_link_self_splice | ram:0x9b2000 | 2 | 5 | 6 | 1 | 0 | yes |

## Query observations

- Backward and forward traversal from the loaded head pointer show World.head -> Link.next -> the loop PHI and the null-guarded child value read.
- Traversal from the loaded next pointer follows its null check, child LOAD and loop back-edge route; it remains finite even when the runtime link can point back to itself.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| s1_10_link_self_splice@ram:10166272/g:3/call:10166275:0 | s1_10_link_splice | `RCX` | No direct callee LOAD supplied | s1_10_link_self_splice SSA output V2 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| s1_10_link_self_splice@ram:10166272/g:3/call:10166275:0 | s1_10_link_splice | `RDX` | No direct callee LOAD supplied | s1_10_link_self_splice SSA output V3 (`RDX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function s1_10_link_world_walk

Entry: ram:0x9b0000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct FxLink { FxLink *next; FxLink *previous; unsigned long long value; };
struct FxWorld { FxLink *head; FxLink *last; };
void fx_link_walk(FxWorld *world) {
    FxLink *node = world->head;
    for (unsigned int k = 0; node != nullptr && k != 64; ++k) {
        (void)node->value;
        FxLink *next = node->next;
        if (next != nullptr) (void)next->value;
        node = next;
    }
    if (world->last != nullptr) (void)world->last->value;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9b0000 | 0 | INT_ADD | u_9b0100:8 | RCX, 0x0:8 |
| ram:0x9b0000 | 1 | LOAD | u_9b0108:8 | 0x1:8, u_9b0100:8 |
| ram:0x9b0000 | 2 | INT_ADD | u_9b0110:8 | RCX, 0x8:8 |
| ram:0x9b0000 | 3 | LOAD | u_9b0118:8 | 0x1:8, u_9b0110:8 |
| ram:0x9b0000 | 4 | COPY | R8 | u_9b0108:8 |
| ram:0x9b0000 | 5 | COPY | u_9b0128:4 | 0x0:4 |
| ram:0x9b0000 | 6 | BRANCH | — | 0x9b0010:8 |
| ram:0x9b0010 | 0 | INT_EQUAL | u_9b0120:1 | R8, 0x0:8 |
| ram:0x9b0010 | 1 | CBRANCH | — | 0x9b0015:8, u_9b0120:1 |
| ram:0x9b0011 | 0 | INT_EQUAL | u_9b0130:1 | u_9b0128:4, 0x40:4 |
| ram:0x9b0011 | 1 | CBRANCH | — | 0x9b0015:8, u_9b0130:1 |
| ram:0x9b0012 | 0 | INT_ADD | u_9b0138:8 | R8, 0x10:8 |
| ram:0x9b0012 | 1 | LOAD | u_9b0140:8 | 0x1:8, u_9b0138:8 |
| ram:0x9b0012 | 2 | INT_ADD | u_9b0148:8 | R8, 0x0:8 |
| ram:0x9b0012 | 3 | LOAD | u_9b0150:8 | 0x1:8, u_9b0148:8 |
| ram:0x9b0012 | 4 | INT_EQUAL | u_9b0158:1 | u_9b0150:8, 0x0:8 |
| ram:0x9b0012 | 5 | CBRANCH | — | 0x9b0014:8, u_9b0158:1 |
| ram:0x9b0013 | 0 | INT_ADD | u_9b0160:8 | u_9b0150:8, 0x10:8 |
| ram:0x9b0013 | 1 | LOAD | u_9b0168:8 | 0x1:8, u_9b0160:8 |
| ram:0x9b0013 | 2 | BRANCH | — | 0x9b0014:8 |
| ram:0x9b0014 | 0 | COPY | R8 | u_9b0150:8 |
| ram:0x9b0014 | 1 | INT_ADD | u_9b0128:4 | u_9b0128:4, 0x1:4 |
| ram:0x9b0014 | 2 | BRANCH | — | 0x9b0010:8 |
| ram:0x9b0015 | 0 | INT_EQUAL | u_9b0170:1 | u_9b0118:8, 0x0:8 |
| ram:0x9b0015 | 1 | CBRANCH | — | 0x9b0018:8, u_9b0170:1 |
| ram:0x9b0016 | 0 | INT_ADD | u_9b0178:8 | u_9b0118:8, 0x10:8 |
| ram:0x9b0016 | 1 | LOAD | u_9b0180:8 | 0x1:8, u_9b0178:8 |
| ram:0x9b0016 | 2 | BRANCH | — | 0x9b0018:8 |
| ram:0x9b0018 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x9b0000 … ram:0x9b0000\nops=7"]
F0_B2["B2\nram:0x9b0010 … ram:0x9b0010\nops=2\nloop header"]
F0_B3["B3\nram:0x9b0011 … ram:0x9b0011\nops=2"]
F0_B4["B4\nram:0x9b0012 … ram:0x9b0012\nops=6"]
F0_B5["B5\nram:0x9b0013 … ram:0x9b0013\nops=3"]
F0_B6["B6\nram:0x9b0014 … ram:0x9b0014\nops=3"]
F0_B7["B7\nram:0x9b0015 … ram:0x9b0015\nops=2"]
F0_B8["B8\nram:0x9b0016 … ram:0x9b0016\nops=3"]
F0_B9["B9\nram:0x9b0018 … ram:0x9b0018\nops=1"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 unconditional / in-slot 0| F0_B2
F0_B2 -->|e3 taken / in-slot 0| F0_B7
F0_B2 -->|e4 fallthrough / in-slot 0| F0_B3
F0_B3 -->|e5 taken / in-slot 1| F0_B7
F0_B3 -->|e6 fallthrough / in-slot 0| F0_B4
F0_B4 -->|e7 taken / in-slot 0| F0_B6
F0_B4 -->|e8 fallthrough / in-slot 0| F0_B5
F0_B5 -->|e9 unconditional / in-slot 1| F0_B6
F0_B6 -->|e10 unconditional / in-slot 1| F0_B2
F0_B7 -->|e11 taken / in-slot 0| F0_B9
F0_B7 -->|e12 fallthrough / in-slot 0| F0_B8
F0_B8 -->|e13 unconditional / in-slot 1| F0_B9
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B2 | 0 | unconditional | true | no |
| e3 | B2 | 0 | B7 | 0 | taken | value:v27[R8] == 0x0:8 | no |
| e4 | B2 | 1 | B3 | 0 | fallthrough | value:v27[R8] != 0x0:8 | no |
| e5 | B3 | 0 | B7 | 1 | taken | value:v29[u_9b0128:4] == 0x40:4 | no |
| e6 | B3 | 1 | B4 | 0 | fallthrough | value:v29[u_9b0128:4] != 0x40:4 | no |
| e7 | B4 | 0 | B6 | 0 | taken | value:v12[u_9b0150:8] == 0x0:8 | no |
| e8 | B4 | 1 | B5 | 0 | fallthrough | value:v12[u_9b0150:8] != 0x0:8 | no |
| e9 | B5 | 0 | B6 | 1 | unconditional | true | no |
| e10 | B6 | 0 | B2 | 1 | unconditional | true | yes |
| e11 | B7 | 0 | B9 | 0 | taken | value:v36[u_9b0118:8] == 0x0:8 | no |
| e12 | B7 | 1 | B8 | 0 | fallthrough | value:v36[u_9b0118:8] != 0x0:8 | no |
| e13 | B8 | 0 | B9 | 1 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V10["V10 SSA output\nu_9b0140:8"]
F0_V15["V15 SSA output\nu_9b0168:8"]
F0_V20["V20 SSA output\nu_9b0180:8"]
F0_V21["V21 local entry\nRCX"]
class F0_V21 entryPoint;
F0_V22["V22 constant\n0x0:8\n0x0"]
class F0_V22 constantValue;
F0_V23["V23 constant\n0x1:8\n0x1"]
class F0_V23 constantValue;
F0_V24["V24 constant\n0x8:8\n0x8"]
class F0_V24 constantValue;
F0_V25["V25 constant\n0x0:4\n0x0"]
class F0_V25 constantValue;
F0_V26["V26 constant\n0x9b0010:8\n0x9b0010"]
class F0_V26 constantValue;
F0_V27["V27 PHI\nR8"]
F0_V28["V28 constant\n0x9b0015:8\n0x9b0015"]
class F0_V28 constantValue;
F0_V29["V29 PHI\nu_9b0128:4"]
F0_V30["V30 constant\n0x40:4\n0x40"]
class F0_V30 constantValue;
F0_V31["V31 constant\n0x10:8\n0x10"]
class F0_V31 constantValue;
F0_V32["V32 constant\n0x9b0014:8\n0x9b0014"]
class F0_V32 constantValue;
F0_V33["V33 PHI\nu_9b0150:8"]
F0_V34["V34 PHI\nu_9b0128:4"]
F0_V35["V35 constant\n0x1:4\n0x1"]
class F0_V35 constantValue;
F0_V36["V36 PHI\nu_9b0118:8"]
F0_V37["V37 PHI\nu_9b0118:8"]
F0_V38["V38 PHI\nu_9b0118:8"]
F0_V39["V39 constant\n0x9b0018:8\n0x9b0018"]
class F0_V39 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_ADD\nB1"]
F0_O4["O4 LOAD\nB1"]
class F0_O4 loadStoreOperation;
F0_O5["O5 COPY\nB1"]
F0_O6["O6 COPY\nB1"]
F0_O7["O7 BRANCH\nB1"]
F0_O8["O8 INT_EQUAL\nB2"]
F0_O9["O9 CBRANCH\nB2"]
F0_O10["O10 INT_EQUAL\nB3"]
F0_O11["O11 CBRANCH\nB3"]
F0_O12["O12 INT_ADD\nB4"]
F0_O13["O13 LOAD\nB4"]
class F0_O13 loadStoreOperation;
F0_O14["O14 INT_ADD\nB4"]
F0_O15["O15 LOAD\nB4"]
class F0_O15 loadStoreOperation;
F0_O16["O16 INT_EQUAL\nB4"]
F0_O17["O17 CBRANCH\nB4"]
F0_O18["O18 INT_ADD\nB5"]
F0_O19["O19 LOAD\nB5"]
class F0_O19 loadStoreOperation;
F0_O20["O20 BRANCH\nB5"]
F0_O21["O21 COPY\nB6"]
F0_O22["O22 INT_ADD\nB6"]
F0_O23["O23 BRANCH\nB6"]
F0_O24["O24 INT_EQUAL\nB7"]
F0_O25["O25 CBRANCH\nB7"]
F0_O26["O26 INT_ADD\nB8"]
F0_O27["O27 LOAD\nB8"]
class F0_O27 loadStoreOperation;
F0_O28["O28 BRANCH\nB8"]
F0_O29["O29 RETURN\nB9"]
F0_V21 -->|input 0| F0_O1
F0_V22 -->|input 1| F0_O1
F0_V23 -->|input 0| F0_O2
F0_O1 -->|writes u_9b0100:8 / input 1| F0_O2
F0_V21 -->|input 0| F0_O3
F0_V24 -->|input 1| F0_O3
F0_V23 -->|input 0| F0_O4
F0_O3 -->|writes u_9b0110:8 / input 1| F0_O4
F0_O2 -->|writes u_9b0108:8 / input 0| F0_O5
F0_V25 -->|input 0| F0_O6
F0_V26 -->|input 0| F0_O7
F0_V27 -->|input 0| F0_O8
F0_V22 -->|input 1| F0_O8
F0_V28 -->|input 0| F0_O9
F0_O8 -->|writes u_9b0120:1 / input 1| F0_O9
F0_V29 -->|input 0| F0_O10
F0_V30 -->|input 1| F0_O10
F0_V28 -->|input 0| F0_O11
F0_O10 -->|writes u_9b0130:1 / input 1| F0_O11
F0_V27 -->|input 0| F0_O12
F0_V31 -->|input 1| F0_O12
F0_V23 -->|input 0| F0_O13
F0_O12 -->|writes u_9b0138:8 / input 1| F0_O13
F0_O13 -->|writes u_9b0140:8| F0_V10
F0_V27 -->|input 0| F0_O14
F0_V22 -->|input 1| F0_O14
F0_V23 -->|input 0| F0_O15
F0_O14 -->|writes u_9b0148:8 / input 1| F0_O15
F0_O15 -->|writes u_9b0150:8 / input 0| F0_O16
F0_V22 -->|input 1| F0_O16
F0_V32 -->|input 0| F0_O17
F0_O16 -->|writes u_9b0158:1 / input 1| F0_O17
F0_O15 -->|writes u_9b0150:8 / input 0| F0_O18
F0_V31 -->|input 1| F0_O18
F0_V23 -->|input 0| F0_O19
F0_O18 -->|writes u_9b0160:8 / input 1| F0_O19
F0_O19 -->|writes u_9b0168:8| F0_V15
F0_V32 -->|input 0| F0_O20
F0_V33 -->|input 0| F0_O21
F0_V34 -->|input 0| F0_O22
F0_V35 -->|input 1| F0_O22
F0_V26 -->|input 0| F0_O23
F0_V36 -->|input 0| F0_O24
F0_V22 -->|input 1| F0_O24
F0_V39 -->|input 0| F0_O25
F0_O24 -->|writes u_9b0170:1 / input 1| F0_O25
F0_V36 -->|input 0| F0_O26
F0_V31 -->|input 1| F0_O26
F0_V23 -->|input 0| F0_O27
F0_O26 -->|writes u_9b0178:8 / input 1| F0_O27
F0_O27 -->|writes u_9b0180:8| F0_V20
F0_V39 -->|input 0| F0_O28
F0_V22 -->|input 0| F0_O29
F0_O5 -->|writes R8 / phi e2 slot 0| F0_V27
F0_O21 -->|writes R8 / phi e10 slot 1| F0_V27
F0_O6 -->|writes u_9b0128:4 / phi e2 slot 0| F0_V29
F0_O22 -->|writes u_9b0128:4 / phi e10 slot 1| F0_V29
F0_O15 -->|writes u_9b0150:8 / phi e7 slot 0| F0_V33
F0_O15 -->|writes u_9b0150:8 / phi e9 slot 1| F0_V33
F0_V29 -->|phi e7 slot 0| F0_V34
F0_V29 -->|phi e9 slot 1| F0_V34
F0_V37 -->|phi e3 slot 0| F0_V36
F0_V37 -->|phi e5 slot 1| F0_V36
F0_O4 -->|writes u_9b0118:8 / phi e2 slot 0| F0_V37
F0_V38 -->|phi e10 slot 1| F0_V37
F0_V37 -->|phi e7 slot 0| F0_V38
F0_V37 -->|phi e9 slot 1| F0_V38
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x9b0000 + 0 | INT_ADD | V21, V22 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x9b0000 + 1 | LOAD | V23, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x9b0000 + 2 | INT_ADD | V21, V24 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x9b0000 + 3 | LOAD | V23, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x9b0000 + 4 | COPY | V2 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x9b0000 + 5 | COPY | V25 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x9b0000 + 6 | BRANCH | V26 | — | true | exact under CFG |
| O8 | B2 | ram:0x9b0010 + 0 | INT_EQUAL | V27, V22 | V7 | unknown(widened:true) | incomplete |
| O9 | B2 | ram:0x9b0010 + 1 | CBRANCH | V28, V7 | — | unknown(widened:true) | incomplete |
| O10 | B3 | ram:0x9b0011 + 0 | INT_EQUAL | V29, V30 | V8 | unknown(cfg_path) | incomplete |
| O11 | B3 | ram:0x9b0011 + 1 | CBRANCH | V28, V8 | — | unknown(cfg_path) | incomplete |
| O12 | B4 | ram:0x9b0012 + 0 | INT_ADD | V27, V31 | V9 | unknown(cfg_path) | incomplete |
| O13 | B4 | ram:0x9b0012 + 1 | LOAD | V23, V9 | V10 | unknown(cfg_path) | incomplete |
| O14 | B4 | ram:0x9b0012 + 2 | INT_ADD | V27, V22 | V11 | unknown(cfg_path) | incomplete |
| O15 | B4 | ram:0x9b0012 + 3 | LOAD | V23, V11 | V12 | unknown(cfg_path) | incomplete |
| O16 | B4 | ram:0x9b0012 + 4 | INT_EQUAL | V12, V22 | V13 | unknown(cfg_path) | incomplete |
| O17 | B4 | ram:0x9b0012 + 5 | CBRANCH | V32, V13 | — | unknown(cfg_path) | incomplete |
| O18 | B5 | ram:0x9b0013 + 0 | INT_ADD | V12, V31 | V14 | unknown(cfg_path) | incomplete |
| O19 | B5 | ram:0x9b0013 + 1 | LOAD | V23, V14 | V15 | unknown(cfg_path) | incomplete |
| O20 | B5 | ram:0x9b0013 + 2 | BRANCH | V32 | — | unknown(cfg_path) | incomplete |
| O21 | B6 | ram:0x9b0014 + 0 | COPY | V33 | V16 | unknown(cfg_path) | incomplete |
| O22 | B6 | ram:0x9b0014 + 1 | INT_ADD | V34, V35 | V17 | unknown(cfg_path) | incomplete |
| O23 | B6 | ram:0x9b0014 + 2 | BRANCH | V26 | — | unknown(cfg_path) | incomplete |
| O24 | B7 | ram:0x9b0015 + 0 | INT_EQUAL | V36, V22 | V18 | unknown(cfg_path) | incomplete |
| O25 | B7 | ram:0x9b0015 + 1 | CBRANCH | V39, V18 | — | unknown(cfg_path) | incomplete |
| O26 | B8 | ram:0x9b0016 + 0 | INT_ADD | V36, V31 | V19 | unknown(cfg_path) | incomplete |
| O27 | B8 | ram:0x9b0016 + 1 | LOAD | V23, V19 | V20 | unknown(cfg_path) | incomplete |
| O28 | B8 | ram:0x9b0016 + 2 | BRANCH | V39 | — | unknown(cfg_path) | incomplete |
| O29 | B9 | ram:0x9b0018 + 0 | RETURN | V22 | — | unknown(cfg_path) | incomplete |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_9b0100:8 | O1 | — |  | yes |
| V2 | SSA output | u_9b0108:8 | O2 | — |  | yes |
| V3 | SSA output | u_9b0110:8 | O3 | — |  | yes |
| V4 | SSA output | u_9b0118:8 | O4 | — |  | yes |
| V5 | SSA output | R8 | O5 | — |  | yes |
| V6 | SSA output | u_9b0128:4 | O6 | — |  | yes |
| V7 | SSA output | u_9b0120:1 | O8 | — |  | yes |
| V8 | SSA output | u_9b0130:1 | O10 | — |  | yes |
| V9 | SSA output | u_9b0138:8 | O12 | — |  | yes |
| V10 | SSA output | u_9b0140:8 | O13 | — |  | yes |
| V11 | SSA output | u_9b0148:8 | O14 | — |  | yes |
| V12 | SSA output | u_9b0150:8 | O15 | — |  | yes |
| V13 | SSA output | u_9b0158:1 | O16 | — |  | yes |
| V14 | SSA output | u_9b0160:8 | O18 | — |  | yes |
| V15 | SSA output | u_9b0168:8 | O19 | — |  | yes |
| V16 | SSA output | R8 | O21 | — |  | yes |
| V17 | SSA output | u_9b0128:4 | O22 | — |  | yes |
| V18 | SSA output | u_9b0170:1 | O24 | — |  | yes |
| V19 | SSA output | u_9b0178:8 | O26 | — |  | yes |
| V20 | SSA output | u_9b0180:8 | O27 | — |  | yes |
| V21 | local entry | RCX | — | — |  | yes |
| V22 | constant | 0x0:8 | — | 0x0 |  | yes |
| V23 | constant | 0x1:8 | — | 0x1 |  | yes |
| V24 | constant | 0x8:8 | — | 0x8 |  | yes |
| V25 | constant | 0x0:4 | — | 0x0 |  | yes |
| V26 | constant | 0x9b0010:8 | — | 0x9b0010 |  | yes |
| V27 | PHI | R8 | — | — | V5 via e2[slot 0], V16 via e10[slot 1] | yes |
| V28 | constant | 0x9b0015:8 | — | 0x9b0015 |  | yes |
| V29 | PHI | u_9b0128:4 | — | — | V6 via e2[slot 0], V17 via e10[slot 1] | yes |
| V30 | constant | 0x40:4 | — | 0x40 |  | yes |
| V31 | constant | 0x10:8 | — | 0x10 |  | yes |
| V32 | constant | 0x9b0014:8 | — | 0x9b0014 |  | yes |
| V33 | PHI | u_9b0150:8 | — | — | V12 via e7[slot 0], V12 via e9[slot 1] | yes |
| V34 | PHI | u_9b0128:4 | — | — | V29 via e7[slot 0], V29 via e9[slot 1] | yes |
| V35 | constant | 0x1:4 | — | 0x1 |  | yes |
| V36 | PHI | u_9b0118:8 | — | — | V37 via e3[slot 0], V37 via e5[slot 1] | yes |
| V37 | PHI | u_9b0118:8 | — | — | V4 via e2[slot 0], V38 via e10[slot 1] | yes |
| V38 | PHI | u_9b0118:8 | — | — | V37 via e7[slot 0], V37 via e9[slot 1] | yes |
| V39 | constant | 0x9b0018:8 | — | 0x9b0018 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V21 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_9b0100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V21 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 LOAD input[1] | V3 | u_9b0110:8 |
| RCX (register offset 0x8, 8 bytes) | O5 COPY input[0] | V2 | u_9b0108:8 |
| RCX (register offset 0x8, 8 bytes) | O8 INT_EQUAL input[0] | V27 | R8 (register offset 0x40, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O9 CBRANCH input[1] | V7 | u_9b0120:1 |
| RCX (register offset 0x8, 8 bytes) | O12 INT_ADD input[0] | V27 | R8 (register offset 0x40, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O13 LOAD input[1] | V9 | u_9b0138:8 |
| RCX (register offset 0x8, 8 bytes) | O14 INT_ADD input[0] | V27 | R8 (register offset 0x40, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O15 LOAD input[1] | V11 | u_9b0148:8 |
| RCX (register offset 0x8, 8 bytes) | O16 INT_EQUAL input[0] | V12 | u_9b0150:8 |
| RCX (register offset 0x8, 8 bytes) | O17 CBRANCH input[1] | V13 | u_9b0158:1 |
| RCX (register offset 0x8, 8 bytes) | O18 INT_ADD input[0] | V12 | u_9b0150:8 |
| RCX (register offset 0x8, 8 bytes) | O19 LOAD input[1] | V14 | u_9b0160:8 |
| RCX (register offset 0x8, 8 bytes) | O21 COPY input[0] | V33 | u_9b0150:8 |
| RCX (register offset 0x8, 8 bytes) | O24 INT_EQUAL input[0] | V36 | u_9b0118:8 |
| RCX (register offset 0x8, 8 bytes) | O25 CBRANCH input[1] | V18 | u_9b0170:1 |
| RCX (register offset 0x8, 8 bytes) | O26 INT_ADD input[0] | V36 | u_9b0118:8 |
| RCX (register offset 0x8, 8 bytes) | O27 LOAD input[1] | V19 | u_9b0178:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| R8 (register offset 0x40, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |
| M2 | O4 | LOAD | V3 | V4 | 8 | M1 | no |
| M3 | O13 | LOAD | V9 | V10 | 8 | M2 | no |
| M4 | O15 | LOAD | V11 | V12 | 8 | M3 | no |
| M5 | O19 | LOAD | V14 | V15 | 8 | M4 | no |
| M6 | O27 | LOAD | V19 | V20 | 8 | M5 | no |

## Function s1_10_link_splice

Entry: ram:0x9b1000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct FxLink { FxLink *next; FxLink *previous; unsigned long long value; };
void fx_link_splice(FxLink *a, FxLink *b) {
    a->next = b;
    b->previous = a;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9b1000 | 0 | INT_ADD | u_9b1100:8 | RCX, 0x0:8 |
| ram:0x9b1001 | 0 | STORE | — | 0x1:8, u_9b1100:8, RDX |
| ram:0x9b1002 | 0 | INT_ADD | u_9b1108:8 | RDX, 0x8:8 |
| ram:0x9b1003 | 0 | STORE | — | 0x1:8, u_9b1108:8, RCX |
| ram:0x9b1004 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x9b1000 … ram:0x9b1004\nops=5"]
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
F1_V3["V3 local entry\nRCX"]
class F1_V3 entryPoint;
F1_V4["V4 constant\n0x0:8\n0x0"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x1:8\n0x1"]
class F1_V5 constantValue;
F1_V6["V6 local entry\nRDX"]
class F1_V6 entryPoint;
F1_V7["V7 constant\n0x8:8\n0x8"]
class F1_V7 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 STORE\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 INT_ADD\nB1"]
F1_O4["O4 STORE\nB1"]
class F1_O4 loadStoreOperation;
F1_O5["O5 RETURN\nB1"]
F1_V3 -->|input 0| F1_O1
F1_V4 -->|input 1| F1_O1
F1_V5 -->|input 0| F1_O2
F1_O1 -->|writes u_9b1100:8 / input 1| F1_O2
F1_V6 -->|input 2| F1_O2
F1_V6 -->|input 0| F1_O3
F1_V7 -->|input 1| F1_O3
F1_V5 -->|input 0| F1_O4
F1_O3 -->|writes u_9b1108:8 / input 1| F1_O4
F1_V3 -->|input 2| F1_O4
F1_V4 -->|input 0| F1_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x9b1000 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x9b1001 + 0 | STORE | V5, V1, V6 | — | true | exact under CFG |
| O3 | B1 | ram:0x9b1002 + 0 | INT_ADD | V6, V7 | V2 | true | exact under CFG |
| O4 | B1 | ram:0x9b1003 + 0 | STORE | V5, V2, V3 | — | true | exact under CFG |
| O5 | B1 | ram:0x9b1004 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_9b1100:8 | O1 | — |  | yes |
| V2 | SSA output | u_9b1108:8 | O3 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | local entry | RDX | — | — |  | yes |
| V7 | constant | 0x8:8 | — | 0x8 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_9b1100:8 |
| RDX (register offset 0x10, 8 bytes) | O2 STORE input[2] | V6 | RDX (register offset 0x10, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O3 INT_ADD input[0] | V6 | RDX (register offset 0x10, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O4 STORE input[1] | V2 | u_9b1108:8 |
| RCX (register offset 0x8, 8 bytes) | O4 STORE input[2] | V3 | RCX (register offset 0x8, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V6 | 8 | none observed | no |
| M2 | O4 | STORE | V2 | V3 | 8 | M1 | no |

## Function s1_10_link_self_splice

Entry: ram:0x9b2000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void fx_link_self_splice(FxLink *node) {
    fx_link_splice(node, node);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9b2000 | 0 | COPY | RBX | RCX |
| ram:0x9b2001 | 0 | COPY | RCX | RBX |
| ram:0x9b2002 | 0 | COPY | RDX | RBX |
| ram:0x9b2003 | 0 | CALL | — | 0x9b1000:8 |
| ram:0x9b2004 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x9b2000 … ram:0x9b2003\nops=4"]
F2_B2["B2\nram:0x9b2004 … ram:0x9b2004\nops=1"]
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
F2_V2["V2 SSA output\nRCX"]
F2_V3["V3 SSA output\nRDX"]
F2_V4["V4 local entry\nRCX"]
class F2_V4 entryPoint;
F2_V5["V5 constant\n0x9b1000:8\n0x9b1000"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x0:8\n0x0"]
class F2_V6 constantValue;
F2_O1["O1 COPY\nB1"]
F2_O2["O2 COPY\nB1"]
F2_O3["O3 COPY\nB1"]
F2_O4["O4 CALL\nB1"]
F2_O5["O5 RETURN\nB2"]
F2_V4 -->|input 0| F2_O1
F2_O1 -->|writes RBX / input 0| F2_O2
F2_O2 -->|writes RCX| F2_V2
F2_O1 -->|writes RBX / input 0| F2_O3
F2_O3 -->|writes RDX| F2_V3
F2_V5 -->|input 0| F2_O4
F2_V6 -->|input 0| F2_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x9b2000 + 0 | COPY | V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x9b2001 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x9b2002 + 0 | COPY | V1 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x9b2003 + 0 | CALL | V5 | — | true | exact under CFG |
| O5 | B2 | ram:0x9b2004 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RBX | O1 | — |  | yes |
| V2 | SSA output | RCX | O2 | — |  | yes |
| V3 | SSA output | RDX | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x9b1000:8 | — | 0x9b1000 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 COPY input[0] | V1 | RBX (register offset 0x18, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V1 | RBX (register offset 0x18, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RBX (register offset 0x18, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| s1_10_link_self_splice@ram:10166272/g:3/call:10166275:0 | 0 | O4 | V5 | 0x9b1000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: s1_10_link_world_walk / V2 SSA output / u_9b0108:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["s1_10_link_world_walk / V1 SSA output<br/>u_9b0100:8<br/>def O1"])
F0_V2(("s1_10_link_world_walk / V2 SSA output<br/>u_9b0108:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V21(["s1_10_link_world_walk / V21 local entry<br/>RCX"])
class F0_V21 entryPoint;
F0_V22(["s1_10_link_world_walk / V22 constant<br/>0x0:8<br/>0x0"])
class F0_V22 constantValue;
F0_V23(["s1_10_link_world_walk / V23 constant<br/>0x1:8<br/>0x1"])
class F0_V23 constantValue;
F0_O1["s1_10_link_world_walk / O1 INT_ADD<br/>ram:0x9b0000<br/>writes u_9b0100:8<br/>inputs RCX, 0x0:8"]
F0_O2["s1_10_link_world_walk / O2 LOAD<br/>ram:0x9b0000<br/>writes u_9b0108:8<br/>inputs 0x1:8, u_9b0100:8"]
class F0_O2 loadStoreOperation;
F0_O2 -->|address / must| F0_V1
F0_O1 -->|value / def-use / must| F0_V21
F0_O1 -->|value / def-use / must| F0_V22
F0_O2 -->|value / def-use / must| F0_V23
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **50**; nodes: **25**; edges: **49**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("s1_10_link_world_walk / V2 SSA output<br/>u_9b0108:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V5(["s1_10_link_world_walk / V5 SSA output<br/>R8<br/>def O5"])
F0_V7(["s1_10_link_world_walk / V7 SSA output<br/>u_9b0120:1<br/>def O8"])
F0_V9(["s1_10_link_world_walk / V9 SSA output<br/>u_9b0138:8<br/>def O12"])
F0_V10(["s1_10_link_world_walk / V10 SSA output<br/>u_9b0140:8<br/>def O13"])
F0_V11(["s1_10_link_world_walk / V11 SSA output<br/>u_9b0148:8<br/>def O14"])
F0_V12(["s1_10_link_world_walk / V12 SSA output<br/>u_9b0150:8<br/>def O15"])
F0_V13(["s1_10_link_world_walk / V13 SSA output<br/>u_9b0158:1<br/>def O16"])
F0_V14(["s1_10_link_world_walk / V14 SSA output<br/>u_9b0160:8<br/>def O18"])
F0_V15(["s1_10_link_world_walk / V15 SSA output<br/>u_9b0168:8<br/>def O19"])
F0_V16(["s1_10_link_world_walk / V16 SSA output<br/>R8<br/>def O21"])
F0_V27(["s1_10_link_world_walk / V27 PHI<br/>R8<br/>2 incoming alternatives"])
F0_V33(["s1_10_link_world_walk / V33 PHI<br/>u_9b0150:8<br/>2 incoming alternatives"])
F0_O5["s1_10_link_world_walk / O5 COPY<br/>ram:0x9b0000<br/>writes R8<br/>inputs u_9b0108:8"]
F0_O8["s1_10_link_world_walk / O8 INT_EQUAL<br/>ram:0x9b0010<br/>writes u_9b0120:1<br/>inputs R8, 0x0:8"]
F0_O9["s1_10_link_world_walk / O9 CBRANCH<br/>ram:0x9b0010<br/>inputs 0x9b0015:8, u_9b0120:1"]
F0_O12["s1_10_link_world_walk / O12 INT_ADD<br/>ram:0x9b0012<br/>writes u_9b0138:8<br/>inputs R8, 0x10:8"]
F0_O13["s1_10_link_world_walk / O13 LOAD<br/>ram:0x9b0012<br/>writes u_9b0140:8<br/>inputs 0x1:8, u_9b0138:8"]
class F0_O13 loadStoreOperation;
F0_O14["s1_10_link_world_walk / O14 INT_ADD<br/>ram:0x9b0012<br/>writes u_9b0148:8<br/>inputs R8, 0x0:8"]
F0_O15["s1_10_link_world_walk / O15 LOAD<br/>ram:0x9b0012<br/>writes u_9b0150:8<br/>inputs 0x1:8, u_9b0148:8"]
class F0_O15 loadStoreOperation;
F0_O16["s1_10_link_world_walk / O16 INT_EQUAL<br/>ram:0x9b0012<br/>writes u_9b0158:1<br/>inputs u_9b0150:8, 0x0:8"]
F0_O17["s1_10_link_world_walk / O17 CBRANCH<br/>ram:0x9b0012<br/>inputs 0x9b0014:8, u_9b0158:1"]
F0_O18["s1_10_link_world_walk / O18 INT_ADD<br/>ram:0x9b0013<br/>writes u_9b0160:8<br/>inputs u_9b0150:8, 0x10:8"]
F0_O19["s1_10_link_world_walk / O19 LOAD<br/>ram:0x9b0013<br/>writes u_9b0168:8<br/>inputs 0x1:8, u_9b0160:8"]
class F0_O19 loadStoreOperation;
F0_O21["s1_10_link_world_walk / O21 COPY<br/>ram:0x9b0014<br/>writes R8<br/>inputs u_9b0150:8"]
F0_V2 -->|value / def-use / must| F0_O5
F0_V5 -.->|PHI alternative / may| F0_V27
F0_V7 -->|control / must| F0_O9
F0_V7 -->|control / must / unknown&#40;slice_loop_guard&#41;| F0_O9
F0_V9 -->|address / must| F0_O13
F0_V9 -->|address / must / unknown&#40;slice_loop_guard&#41;| F0_O13
F0_V11 -->|address / must| F0_O15
F0_V11 -->|address / must / unknown&#40;slice_loop_guard&#41;| F0_O15
F0_V12 -.->|PHI alternative / may| F0_V33
F0_V12 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V33
F0_V12 -.->|PHI alternative / may / value:v12&#91;u_9b0150:8&#93; == 0x0:8| F0_V33
F0_V12 -->|value / def-use / must| F0_O16
F0_V12 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O16
F0_V12 -->|value / def-use / must| F0_O18
F0_V12 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O18
F0_V13 -->|control / must| F0_O17
F0_V13 -->|control / must / unknown&#40;slice_loop_guard&#41;| F0_O17
F0_V14 -->|address / must| F0_O19
F0_V14 -->|address / must / unknown&#40;slice_loop_guard&#41;| F0_O19
F0_V16 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V27
F0_V27 -->|value / def-use / must| F0_O8
F0_V27 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O8
F0_V27 -->|value / def-use / must| F0_O12
F0_V27 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O12
F0_V27 -->|value / def-use / must| F0_O14
F0_V27 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O14
F0_V33 -->|value / def-use / must| F0_O21
F0_V33 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O21
F0_V33 -->|value / def-use / must / value:v12&#91;u_9b0150:8&#93; == 0x0:8| F0_O21
F0_O5 -->|value / def-use / must| F0_V5
F0_O8 -->|value / def-use / must| F0_V7
F0_O8 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V7
F0_O12 -->|value / def-use / must| F0_V9
F0_O12 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V9
F0_O13 -->|value / def-use / must| F0_V10
F0_O13 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V10
F0_O14 -->|value / def-use / must| F0_V11
F0_O14 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V11
F0_O15 -->|value / def-use / must| F0_V12
F0_O15 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V12
F0_O16 -->|value / def-use / must| F0_V13
F0_O16 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V13
F0_O18 -->|value / def-use / must| F0_V14
F0_O18 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V14
F0_O19 -->|value / def-use / must| F0_V15
F0_O19 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V15
F0_O21 -->|value / def-use / must| F0_V16
F0_O21 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V16
F0_O21 -->|value / def-use / must / value:v12&#91;u_9b0150:8&#93; == 0x0:8| F0_V16
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: s1_10_link_world_walk / V12 SSA output / u_9b0150:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **33**; nodes: **17**; edges: **34**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["s1_10_link_world_walk / V1 SSA output<br/>u_9b0100:8<br/>def O1"])
F0_V2(["s1_10_link_world_walk / V2 SSA output<br/>u_9b0108:8<br/>def O2"])
F0_V5(["s1_10_link_world_walk / V5 SSA output<br/>R8<br/>def O5"])
F0_V11(["s1_10_link_world_walk / V11 SSA output<br/>u_9b0148:8<br/>def O14"])
F0_V12(("s1_10_link_world_walk / V12 SSA output<br/>u_9b0150:8<br/>def O15<br/>[TRAVERSAL ORIGIN]"))
class F0_V12 traversalOrigin;
F0_V16(["s1_10_link_world_walk / V16 SSA output<br/>R8<br/>def O21"])
F0_V21(["s1_10_link_world_walk / V21 local entry<br/>RCX"])
class F0_V21 entryPoint;
F0_V22(["s1_10_link_world_walk / V22 constant<br/>0x0:8<br/>0x0"])
class F0_V22 constantValue;
F0_V23(["s1_10_link_world_walk / V23 constant<br/>0x1:8<br/>0x1"])
class F0_V23 constantValue;
F0_V27(["s1_10_link_world_walk / V27 PHI<br/>R8<br/>2 incoming alternatives"])
F0_V33(["s1_10_link_world_walk / V33 PHI<br/>u_9b0150:8<br/>2 incoming alternatives"])
F0_O1["s1_10_link_world_walk / O1 INT_ADD<br/>ram:0x9b0000<br/>writes u_9b0100:8<br/>inputs RCX, 0x0:8"]
F0_O2["s1_10_link_world_walk / O2 LOAD<br/>ram:0x9b0000<br/>writes u_9b0108:8<br/>inputs 0x1:8, u_9b0100:8"]
class F0_O2 loadStoreOperation;
F0_O5["s1_10_link_world_walk / O5 COPY<br/>ram:0x9b0000<br/>writes R8<br/>inputs u_9b0108:8"]
F0_O14["s1_10_link_world_walk / O14 INT_ADD<br/>ram:0x9b0012<br/>writes u_9b0148:8<br/>inputs R8, 0x0:8"]
F0_O15["s1_10_link_world_walk / O15 LOAD<br/>ram:0x9b0012<br/>writes u_9b0150:8<br/>inputs 0x1:8, u_9b0148:8"]
class F0_O15 loadStoreOperation;
F0_O21["s1_10_link_world_walk / O21 COPY<br/>ram:0x9b0014<br/>writes R8<br/>inputs u_9b0150:8"]
F0_O2 -->|address / must| F0_V1
F0_O2 -->|address / must / unknown&#40;slice_loop_guard&#41;| F0_V1
F0_O5 -->|value / def-use / must| F0_V2
F0_O5 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V2
F0_V27 -.->|PHI alternative / may| F0_V5
F0_V27 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V5
F0_O15 -->|address / must| F0_V11
F0_O15 -->|address / must / unknown&#40;slice_loop_guard&#41;| F0_V11
F0_V33 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V12
F0_V27 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V16
F0_O1 -->|value / def-use / must| F0_V21
F0_O1 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V21
F0_O1 -->|value / def-use / must| F0_V22
F0_O1 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V22
F0_O14 -->|value / def-use / must| F0_V22
F0_O14 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V22
F0_O2 -->|value / def-use / must| F0_V23
F0_O2 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V23
F0_O15 -->|value / def-use / must| F0_V23
F0_O15 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V23
F0_O14 -->|value / def-use / must| F0_V27
F0_O14 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V27
F0_O21 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V33
F0_V1 -->|value / def-use / must| F0_O1
F0_V1 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
F0_V2 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O2
F0_V5 -->|value / def-use / must| F0_O5
F0_V5 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O5
F0_V11 -->|value / def-use / must| F0_O14
F0_V11 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O14
F0_V12 -->|value / def-use / must| F0_O15
F0_V12 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O15
F0_V16 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O21
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V12_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V12_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **36**; nodes: **22**; edges: **35**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V7(["s1_10_link_world_walk / V7 SSA output<br/>u_9b0120:1<br/>def O8"])
F0_V9(["s1_10_link_world_walk / V9 SSA output<br/>u_9b0138:8<br/>def O12"])
F0_V10(["s1_10_link_world_walk / V10 SSA output<br/>u_9b0140:8<br/>def O13"])
F0_V11(["s1_10_link_world_walk / V11 SSA output<br/>u_9b0148:8<br/>def O14"])
F0_V12(("s1_10_link_world_walk / V12 SSA output<br/>u_9b0150:8<br/>def O15<br/>[TRAVERSAL ORIGIN]"))
class F0_V12 traversalOrigin;
F0_V13(["s1_10_link_world_walk / V13 SSA output<br/>u_9b0158:1<br/>def O16"])
F0_V14(["s1_10_link_world_walk / V14 SSA output<br/>u_9b0160:8<br/>def O18"])
F0_V15(["s1_10_link_world_walk / V15 SSA output<br/>u_9b0168:8<br/>def O19"])
F0_V16(["s1_10_link_world_walk / V16 SSA output<br/>R8<br/>def O21"])
F0_V27(["s1_10_link_world_walk / V27 PHI<br/>R8<br/>2 incoming alternatives"])
F0_V33(["s1_10_link_world_walk / V33 PHI<br/>u_9b0150:8<br/>2 incoming alternatives"])
F0_O8["s1_10_link_world_walk / O8 INT_EQUAL<br/>ram:0x9b0010<br/>writes u_9b0120:1<br/>inputs R8, 0x0:8"]
F0_O9["s1_10_link_world_walk / O9 CBRANCH<br/>ram:0x9b0010<br/>inputs 0x9b0015:8, u_9b0120:1"]
F0_O12["s1_10_link_world_walk / O12 INT_ADD<br/>ram:0x9b0012<br/>writes u_9b0138:8<br/>inputs R8, 0x10:8"]
F0_O13["s1_10_link_world_walk / O13 LOAD<br/>ram:0x9b0012<br/>writes u_9b0140:8<br/>inputs 0x1:8, u_9b0138:8"]
class F0_O13 loadStoreOperation;
F0_O14["s1_10_link_world_walk / O14 INT_ADD<br/>ram:0x9b0012<br/>writes u_9b0148:8<br/>inputs R8, 0x0:8"]
F0_O15["s1_10_link_world_walk / O15 LOAD<br/>ram:0x9b0012<br/>writes u_9b0150:8<br/>inputs 0x1:8, u_9b0148:8"]
class F0_O15 loadStoreOperation;
F0_O16["s1_10_link_world_walk / O16 INT_EQUAL<br/>ram:0x9b0012<br/>writes u_9b0158:1<br/>inputs u_9b0150:8, 0x0:8"]
F0_O17["s1_10_link_world_walk / O17 CBRANCH<br/>ram:0x9b0012<br/>inputs 0x9b0014:8, u_9b0158:1"]
F0_O18["s1_10_link_world_walk / O18 INT_ADD<br/>ram:0x9b0013<br/>writes u_9b0160:8<br/>inputs u_9b0150:8, 0x10:8"]
F0_O19["s1_10_link_world_walk / O19 LOAD<br/>ram:0x9b0013<br/>writes u_9b0168:8<br/>inputs 0x1:8, u_9b0160:8"]
class F0_O19 loadStoreOperation;
F0_O21["s1_10_link_world_walk / O21 COPY<br/>ram:0x9b0014<br/>writes R8<br/>inputs u_9b0150:8"]
F0_V7 -->|control / must / unknown&#40;slice_loop_guard&#41;| F0_O9
F0_V9 -->|address / must / unknown&#40;slice_loop_guard&#41;| F0_O13
F0_V11 -->|address / must / unknown&#40;slice_loop_guard&#41;| F0_O15
F0_V12 -.->|PHI alternative / may| F0_V33
F0_V12 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V33
F0_V12 -.->|PHI alternative / may / value:v12&#91;u_9b0150:8&#93; == 0x0:8| F0_V33
F0_V12 -->|value / def-use / must| F0_O16
F0_V12 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O16
F0_V12 -->|value / def-use / must| F0_O18
F0_V12 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O18
F0_V13 -->|control / must| F0_O17
F0_V13 -->|control / must / unknown&#40;slice_loop_guard&#41;| F0_O17
F0_V14 -->|address / must| F0_O19
F0_V14 -->|address / must / unknown&#40;slice_loop_guard&#41;| F0_O19
F0_V16 -.->|PHI alternative / may / unknown&#40;slice_loop_guard&#41;| F0_V27
F0_V27 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O8
F0_V27 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O12
F0_V27 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O14
F0_V33 -->|value / def-use / must| F0_O21
F0_V33 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_O21
F0_V33 -->|value / def-use / must / value:v12&#91;u_9b0150:8&#93; == 0x0:8| F0_O21
F0_O8 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V7
F0_O12 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V9
F0_O13 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V10
F0_O14 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V11
F0_O15 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V12
F0_O16 -->|value / def-use / must| F0_V13
F0_O16 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V13
F0_O18 -->|value / def-use / must| F0_V14
F0_O18 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V14
F0_O19 -->|value / def-use / must| F0_V15
F0_O19 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V15
F0_O21 -->|value / def-use / must| F0_V16
F0_O21 -->|value / def-use / must / unknown&#40;slice_loop_guard&#41;| F0_V16
F0_O21 -->|value / def-use / must / value:v12&#91;u_9b0150:8&#93; == 0x0:8| F0_V16
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V12_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V12_FORWARD_FRONTIER_0 traversalFrontier;
```

