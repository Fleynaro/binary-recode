# Global DFG Integration Report: S3_13ExternalObjectDispatchShapeRemainsUnknown

An externally supplied object is read at +0x00, the resulting pointer is dereferenced at +0x08, and that second LOAD feeds CALLIND. The program contains no constructor, static table bytes, relocation, or installed callee, so the model must preserve the observed dispatch-shaped route while keeping every target family unknown.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["fx_external_virtual_call<br/>ram:0xe33000"])
CALL_UNKNOWN_F0_C0{{"Indirect target unresolved"}}
CALL_F0 -.->|O5 at ram:0xe33004 / indirect| CALL_UNKNOWN_F0_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_UNKNOWN_F0_C0 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v19-c7d3b8288b68cd425422a1769018041f644f0e2d298dc85d508fe0d0f9136cd9` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| fx_external_virtual_call | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| fx_external_virtual_call | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| fx_external_virtual_call | ram:0xe33000 | 2 | 6 | 8 | 1 | 2 | yes |

## Query observations

- The backward and forward slices start at both loaded pointer values and follow the raw pointer-table route.
- The semantic +0x08 offset belongs to a runtime dereference through the loaded +0x00 value; it is not a static image address or a proven C++ vtable slot.

## Function fx_external_virtual_call

Entry: ram:0xe33000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_ExternallyConstructed {
    unsigned long long vfptr; // observed +0x00 pointer-sized slot
    unsigned long long state; // not accessed in this fixture
};
void fx_external_virtual_call(fx_ExternallyConstructed *p) {
    unsigned long long vt = read64((unsigned long long)p + 0x00);
    unsigned long long target = read64(vt + 0x08);
    call_indirect_void(target, p);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe33000 | 0 | INT_ADD | u_e33100:8 | RCX, 0x0:8 |
| ram:0xe33001 | 0 | LOAD | u_e33110:8 | 0x1:8, u_e33100:8 |
| ram:0xe33002 | 0 | INT_ADD | u_e33108:8 | u_e33110:8, 0x8:8 |
| ram:0xe33003 | 0 | LOAD | u_e33118:8 | 0x1:8, u_e33108:8 |
| ram:0xe33004 | 0 | CALLIND | — | u_e33118:8, RCX |
| ram:0xe33005 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xe33000 … ram:0xe33004\nops=5"]
F0_B2["B2\nram:0xe33005 … ram:0xe33005\nops=1"]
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
F0_V5["V5 local entry\nRCX"]
class F0_V5 entryPoint;
F0_V6["V6 constant\n0x0:8\n0x0"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x1:8\n0x1"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x8:8\n0x8"]
class F0_V8 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_ADD\nB1"]
F0_O4["O4 LOAD\nB1"]
class F0_O4 loadStoreOperation;
F0_O5["O5 CALLIND\nB1"]
F0_O6["O6 RETURN\nB2"]
F0_V5 -->|input 0| F0_O1
F0_V6 -->|input 1| F0_O1
F0_V7 -->|input 0| F0_O2
F0_O1 -->|writes u_e33100:8 / input 1| F0_O2
F0_O2 -->|writes u_e33110:8 / input 0| F0_O3
F0_V8 -->|input 1| F0_O3
F0_V7 -->|input 0| F0_O4
F0_O3 -->|writes u_e33108:8 / input 1| F0_O4
F0_O4 -->|writes u_e33118:8 / input 0| F0_O5
F0_V5 -->|input 1| F0_O5
F0_V6 -->|input 0| F0_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xe33000 + 0 | INT_ADD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xe33001 + 0 | LOAD | V7, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xe33002 + 0 | INT_ADD | V2, V8 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xe33003 + 0 | LOAD | V7, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xe33004 + 0 | CALLIND | V4, V5 | — | true | exact under CFG |
| O6 | B2 | ram:0xe33005 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_e33100:8 | O1 | — |  | yes |
| V2 | SSA output | u_e33110:8 | O2 | — |  | yes |
| V3 | SSA output | u_e33108:8 | O3 | — |  | yes |
| V4 | SSA output | u_e33118:8 | O4 | — |  | yes |
| V5 | local entry | RCX | — | — |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
| V7 | constant | 0x1:8 | — | 0x1 |  | yes |
| V8 | constant | 0x8:8 | — | 0x8 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_e33100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V2 | u_e33110:8 |
| RCX (register offset 0x8, 8 bytes) | O4 LOAD input[1] | V3 | u_e33108:8 |
| RCX (register offset 0x8, 8 bytes) | O5 CALLIND input[0] | V4 | u_e33118:8 |
| RCX (register offset 0x8, 8 bytes) | O5 CALLIND input[1] | V5 | RCX (register offset 0x8, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| fx_external_virtual_call@ram:14888960/g:1/call:14888964:0 | 1 | O5 | V4 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |
| M2 | O4 | LOAD | V3 | V4 | 8 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: fx_external_virtual_call / V2 SSA output / u_e33110:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["fx_external_virtual_call / V1 SSA output<br/>u_e33100:8<br/>def O1"])
F0_V2(("fx_external_virtual_call / V2 SSA output<br/>u_e33110:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V5(["fx_external_virtual_call / V5 local entry<br/>RCX"])
class F0_V5 entryPoint;
F0_V6(["fx_external_virtual_call / V6 constant<br/>0x0:8<br/>0x0"])
class F0_V6 constantValue;
F0_V7(["fx_external_virtual_call / V7 constant<br/>0x1:8<br/>0x1"])
class F0_V7 constantValue;
F0_O1["fx_external_virtual_call / O1 INT_ADD<br/>ram:0xe33000<br/>writes u_e33100:8<br/>inputs RCX, 0x0:8"]
F0_O2["fx_external_virtual_call / O2 LOAD<br/>ram:0xe33001<br/>writes u_e33110:8<br/>inputs 0x1:8, u_e33100:8"]
class F0_O2 loadStoreOperation;
F0_O2 -->|address / must| F0_V1
F0_O1 -->|value / def-use / must| F0_V5
F0_O1 -->|value / def-use / must| F0_V6
F0_O2 -->|value / def-use / must| F0_V7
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

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **6**; nodes: **6**; edges: **5**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("fx_external_virtual_call / V2 SSA output<br/>u_e33110:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V3(["fx_external_virtual_call / V3 SSA output<br/>u_e33108:8<br/>def O3"])
F0_V4(["fx_external_virtual_call / V4 SSA output<br/>u_e33118:8<br/>def O4"])
F0_O3["fx_external_virtual_call / O3 INT_ADD<br/>ram:0xe33002<br/>writes u_e33108:8<br/>inputs u_e33110:8, 0x8:8"]
F0_O4["fx_external_virtual_call / O4 LOAD<br/>ram:0xe33003<br/>writes u_e33118:8<br/>inputs 0x1:8, u_e33108:8"]
class F0_O4 loadStoreOperation;
F0_O5["fx_external_virtual_call / O5 CALLIND<br/>ram:0xe33004<br/>inputs u_e33118:8, RCX"]
F0_V2 -->|value / def-use / must| F0_O3
F0_V3 -->|address / must| F0_O4
F0_V4 -->|value / def-use / must| F0_O5
F0_O3 -->|value / def-use / must| F0_V3
F0_O4 -->|value / def-use / must| F0_V4
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: fx_external_virtual_call / V4 SSA output / u_e33118:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **13**; nodes: **12**; edges: **13**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["fx_external_virtual_call / V1 SSA output<br/>u_e33100:8<br/>def O1"])
F0_V2(["fx_external_virtual_call / V2 SSA output<br/>u_e33110:8<br/>def O2"])
F0_V3(["fx_external_virtual_call / V3 SSA output<br/>u_e33108:8<br/>def O3"])
F0_V4(("fx_external_virtual_call / V4 SSA output<br/>u_e33118:8<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V5(["fx_external_virtual_call / V5 local entry<br/>RCX"])
class F0_V5 entryPoint;
F0_V6(["fx_external_virtual_call / V6 constant<br/>0x0:8<br/>0x0"])
class F0_V6 constantValue;
F0_V7(["fx_external_virtual_call / V7 constant<br/>0x1:8<br/>0x1"])
class F0_V7 constantValue;
F0_V8(["fx_external_virtual_call / V8 constant<br/>0x8:8<br/>0x8"])
class F0_V8 constantValue;
F0_O1["fx_external_virtual_call / O1 INT_ADD<br/>ram:0xe33000<br/>writes u_e33100:8<br/>inputs RCX, 0x0:8"]
F0_O2["fx_external_virtual_call / O2 LOAD<br/>ram:0xe33001<br/>writes u_e33110:8<br/>inputs 0x1:8, u_e33100:8"]
class F0_O2 loadStoreOperation;
F0_O3["fx_external_virtual_call / O3 INT_ADD<br/>ram:0xe33002<br/>writes u_e33108:8<br/>inputs u_e33110:8, 0x8:8"]
F0_O4["fx_external_virtual_call / O4 LOAD<br/>ram:0xe33003<br/>writes u_e33118:8<br/>inputs 0x1:8, u_e33108:8"]
class F0_O4 loadStoreOperation;
F0_O2 -->|address / must| F0_V1
F0_O3 -->|value / def-use / must| F0_V2
F0_O4 -->|address / must| F0_V3
F0_O1 -->|value / def-use / must| F0_V5
F0_O1 -->|value / def-use / must| F0_V6
F0_O2 -->|value / def-use / must| F0_V7
F0_O4 -->|value / def-use / must| F0_V7
F0_O3 -->|value / def-use / must| F0_V8
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
F0_O4 -.->|memory contents / unknown| F0_O2
F0_V3 -->|value / def-use / must| F0_O3
F0_V4 -->|value / def-use / must| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **2**; nodes: **2**; edges: **1**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(("fx_external_virtual_call / V4 SSA output<br/>u_e33118:8<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_O5["fx_external_virtual_call / O5 CALLIND<br/>ram:0xe33004<br/>inputs u_e33118:8, RCX"]
F0_V4 -->|value / def-use / must| F0_O5
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_FORWARD_FRONTIER_0 traversalFrontier;
```

