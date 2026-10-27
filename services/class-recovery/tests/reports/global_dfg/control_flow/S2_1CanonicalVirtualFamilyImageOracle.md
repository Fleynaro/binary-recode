# Global DFG Integration Report: S2_1CanonicalVirtualFamilyImageOracle

The source-only oracle describes an Entity/Vehicle/Ped virtual family, while the analyzer receives generic machine labels and explicit fixture-defined object and three-slot table images. The reports show two update CALLINDs resolving through distinct vptr and +0x08 table-slot relocations. The host compiler's class layout and names are not analyzer inputs, and residual runtime targets remain open.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["image_callsite_A<br/>ram:0xd10000"])
CALL_F1(["image_callsite_B<br/>ram:0xd10100"])
CALL_F2(["image_method_A<br/>ram:0xd21100"])
CALL_F3(["image_method_B<br/>ram:0xd22100"])
CALL_F0 -->|O5 at ram:0xd10004 / listed candidate| CALL_F2
CALL_UNKNOWN_F0_C0{{"Residual target/effect unknown"}}
CALL_F0 -.->|O5 at ram:0xd10004 / residual unknown| CALL_UNKNOWN_F0_C0
CALL_F1 -->|O5 at ram:0xd10104 / listed candidate| CALL_F3
CALL_UNKNOWN_F1_C0{{"Residual target/effect unknown"}}
CALL_F1 -.->|O5 at ram:0xd10104 / residual unknown| CALL_UNKNOWN_F1_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_UNKNOWN_F0_C0 unresolvedTarget;
class CALL_UNKNOWN_F1_C0 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-02f047821766ebea52ee9c9a2d0e104f944e86230bb36c4ae470004aa8997fed` (epoch 1) pinned to Global DFG target revision 2. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| image_callsite_A | none | no | none |
| image_callsite_B | none | no | none |
| image_method_A | none | no | none |
| image_method_B | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| image_callsite_A | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| image_callsite_B | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| image_method_A | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| image_method_B | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| image_callsite_A | ram:0xd10000 | 2 | 6 | 8 | 1 | 2 | yes |
| image_callsite_B | ram:0xd10100 | 2 | 6 | 8 | 1 | 2 | yes |
| image_method_A | ram:0xd21100 | 1 | 4 | 7 | 0 | 1 | yes |
| image_method_B | ram:0xd22100 | 1 | 5 | 8 | 0 | 1 | yes |

## Query observations

- Each forward traversal follows the local vptr LOAD, the update-slot address calculation and LOAD, then CALLIND.
- Semantic target facts link each callsite to its own object's vptr read and table+0x08 relocation.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| image_callsite_A@ram:13697024/g:1/call:13697028:0 | image_method_A | `RCX` | No direct callee LOAD supplied | image_callsite_A SSA output V4 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| image_callsite_B@ram:13697280/g:2/call:13697284:0 | image_method_B | `RCX` | No direct callee LOAD supplied | image_callsite_B SSA output V4 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function image_callsite_A

Entry: ram:0xd10000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_VirtualEntity {
    virtual ~fx_VirtualEntity();
    virtual unsigned long long update(unsigned int delta) = 0;
    virtual fx_VirtualEntity *get_self();
    unsigned long long id;
    unsigned int kind;
    unsigned int flags;
    void *child;
};
struct fx_VirtualVehicle : fx_VirtualEntity {
    unsigned long long speed;
    unsigned long long update(unsigned int delta) override;
    fx_VirtualVehicle *get_self() override;
};
struct fx_VirtualPed : fx_VirtualEntity {
    unsigned int stamina;
    unsigned int pose;
    unsigned long long update(unsigned int delta) override;
    fx_VirtualPed *get_self() override;
};
// These records document fixture bytes; the host C++ compiler layout is not used.
struct fx_EntityImage {
    unsigned long long vfptr;
    unsigned long long id;
    unsigned int kind;
    unsigned int flags;
    unsigned long long child;
}; // size 0x20
struct fx_VehicleImage {
    fx_EntityImage base;
    unsigned long long speed; // +0x20
};
struct fx_PedImage {
    fx_EntityImage base;
    unsigned int stamina; // +0x20
    unsigned int pose; // +0x24
};
struct fx_VtableImage {
    unsigned long long deleting_destructor; // slot +0x00
    unsigned long long update; // slot +0x08
    unsigned long long get_self; // slot +0x10
};
static const fx_VtableImage VT_ENTITY = {0xD20000, 0xD20100, 0xD20200};
static const fx_VtableImage VT_VEHICLE = {0xD21000, 0xD21100, 0xD21200};
static const fx_VtableImage VT_PED = {0xD22000, 0xD22100, 0xD22200};
static const fx_VehicleImage VEHICLE_IMAGE = {
    {0xD01100, 0x1111222233334444, 1, 0x101, 0}, 0x200
};
static const fx_PedImage PED_IMAGE = {
    {0xD01200, 0x5555666677778888, 2, 0x202, 0}, 0x33, 0x44
};
unsigned long long call_vehicle_update(fx_VirtualVehicle *object) {
    return object->update(1);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd10000 | 0 | LOAD | u_d10100:8 | 0x1:8, 0xd00000:8 |
| ram:0xd10001 | 0 | INT_ADD | u_d10108:8 | u_d10100:8, 0x8:8 |
| ram:0xd10002 | 0 | LOAD | u_d10110:8 | 0x1:8, u_d10108:8 |
| ram:0xd10003 | 0 | COPY | RCX | 0xd00000:8 |
| ram:0xd10004 | 0 | CALLIND | — | u_d10110:8 |
| ram:0xd10005 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd10000 … ram:0xd10004\nops=5"]
F0_B2["B2\nram:0xd10005 … ram:0xd10005\nops=1"]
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
F0_V4["V4 SSA output\nRCX"]
F0_V5["V5 constant\n0x1:8\n0x1"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0xd00000:8\n0xd00000"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x8:8\n0x8"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x0:8\n0x0"]
class F0_V8 constantValue;
F0_O1["O1 LOAD\nB1"]
class F0_O1 loadStoreOperation;
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 LOAD\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 COPY\nB1"]
F0_O5["O5 CALLIND\nB1"]
F0_O6["O6 RETURN\nB2"]
F0_V5 -->|input 0| F0_O1
F0_V6 -->|input 1| F0_O1
F0_O1 -->|writes u_d10100:8 / input 0| F0_O2
F0_V7 -->|input 1| F0_O2
F0_V5 -->|input 0| F0_O3
F0_O2 -->|writes u_d10108:8 / input 1| F0_O3
F0_V6 -->|input 0| F0_O4
F0_O4 -->|writes RCX| F0_V4
F0_O3 -->|writes u_d10110:8 / input 0| F0_O5
F0_V8 -->|input 0| F0_O6
F0_GM_ram_13631488_8{{"GLOBAL ram [0xd00000, 0xd00008&#41;"}}
class F0_GM_ram_13631488_8 globalMemory;
F0_GM_ram_13631488_8 -->|LOAD reads ram:0xd00000 &#40;8 bytes&#41;| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd10000 + 0 | LOAD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd10001 + 0 | INT_ADD | V1, V7 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd10002 + 0 | LOAD | V5, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd10003 + 0 | COPY | V6 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xd10004 + 0 | CALLIND | V3 | — | true | exact under CFG |
| O6 | B2 | ram:0xd10005 + 0 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d10100:8 | O1 | — |  | yes |
| V2 | SSA output | u_d10108:8 | O2 | — |  | yes |
| V3 | SSA output | u_d10110:8 | O3 | — |  | yes |
| V4 | SSA output | RCX | O4 | — |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0xd00000:8 | — | 0xd00000 |  | yes |
| V7 | constant | 0x8:8 | — | 0x8 |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| image_callsite_A@ram:13697024/g:1/call:13697028:0 | 1 | O5 | V3 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | LOAD | V6 | V1 | 8 | none observed | no |
| M2 | O3 | LOAD | V2 | V3 | 8 | M1 | no |

## Function image_callsite_B

Entry: ram:0xd10100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_VirtualEntity {
    virtual ~fx_VirtualEntity();
    virtual unsigned long long update(unsigned int delta) = 0;
    virtual fx_VirtualEntity *get_self();
    unsigned long long id;
    unsigned int kind;
    unsigned int flags;
    void *child;
};
struct fx_VirtualVehicle : fx_VirtualEntity {
    unsigned long long speed;
    unsigned long long update(unsigned int delta) override;
    fx_VirtualVehicle *get_self() override;
};
struct fx_VirtualPed : fx_VirtualEntity {
    unsigned int stamina;
    unsigned int pose;
    unsigned long long update(unsigned int delta) override;
    fx_VirtualPed *get_self() override;
};
// These records document fixture bytes; the host C++ compiler layout is not used.
struct fx_EntityImage {
    unsigned long long vfptr;
    unsigned long long id;
    unsigned int kind;
    unsigned int flags;
    unsigned long long child;
}; // size 0x20
struct fx_VehicleImage {
    fx_EntityImage base;
    unsigned long long speed; // +0x20
};
struct fx_PedImage {
    fx_EntityImage base;
    unsigned int stamina; // +0x20
    unsigned int pose; // +0x24
};
struct fx_VtableImage {
    unsigned long long deleting_destructor; // slot +0x00
    unsigned long long update; // slot +0x08
    unsigned long long get_self; // slot +0x10
};
static const fx_VtableImage VT_ENTITY = {0xD20000, 0xD20100, 0xD20200};
static const fx_VtableImage VT_VEHICLE = {0xD21000, 0xD21100, 0xD21200};
static const fx_VtableImage VT_PED = {0xD22000, 0xD22100, 0xD22200};
static const fx_VehicleImage VEHICLE_IMAGE = {
    {0xD01100, 0x1111222233334444, 1, 0x101, 0}, 0x200
};
static const fx_PedImage PED_IMAGE = {
    {0xD01200, 0x5555666677778888, 2, 0x202, 0}, 0x33, 0x44
};
unsigned long long call_ped_update(fx_VirtualPed *object) {
    return object->update(1);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd10100 | 0 | LOAD | u_d10200:8 | 0x1:8, 0xd00100:8 |
| ram:0xd10101 | 0 | INT_ADD | u_d10208:8 | u_d10200:8, 0x8:8 |
| ram:0xd10102 | 0 | LOAD | u_d10210:8 | 0x1:8, u_d10208:8 |
| ram:0xd10103 | 0 | COPY | RCX | 0xd00100:8 |
| ram:0xd10104 | 0 | CALLIND | — | u_d10210:8 |
| ram:0xd10105 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xd10100 … ram:0xd10104\nops=5"]
F1_B2["B2\nram:0xd10105 … ram:0xd10105\nops=1"]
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
F1_V4["V4 SSA output\nRCX"]
F1_V5["V5 constant\n0x1:8\n0x1"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0xd00100:8\n0xd00100"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x8:8\n0x8"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0x0:8\n0x0"]
class F1_V8 constantValue;
F1_O1["O1 LOAD\nB1"]
class F1_O1 loadStoreOperation;
F1_O2["O2 INT_ADD\nB1"]
F1_O3["O3 LOAD\nB1"]
class F1_O3 loadStoreOperation;
F1_O4["O4 COPY\nB1"]
F1_O5["O5 CALLIND\nB1"]
F1_O6["O6 RETURN\nB2"]
F1_V5 -->|input 0| F1_O1
F1_V6 -->|input 1| F1_O1
F1_O1 -->|writes u_d10200:8 / input 0| F1_O2
F1_V7 -->|input 1| F1_O2
F1_V5 -->|input 0| F1_O3
F1_O2 -->|writes u_d10208:8 / input 1| F1_O3
F1_V6 -->|input 0| F1_O4
F1_O4 -->|writes RCX| F1_V4
F1_O3 -->|writes u_d10210:8 / input 0| F1_O5
F1_V8 -->|input 0| F1_O6
F1_GM_ram_13631744_8{{"GLOBAL ram [0xd00100, 0xd00108&#41;"}}
class F1_GM_ram_13631744_8 globalMemory;
F1_GM_ram_13631744_8 -->|LOAD reads ram:0xd00100 &#40;8 bytes&#41;| F1_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd10100 + 0 | LOAD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd10101 + 0 | INT_ADD | V1, V7 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd10102 + 0 | LOAD | V5, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd10103 + 0 | COPY | V6 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xd10104 + 0 | CALLIND | V3 | — | true | exact under CFG |
| O6 | B2 | ram:0xd10105 + 0 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d10200:8 | O1 | — |  | yes |
| V2 | SSA output | u_d10208:8 | O2 | — |  | yes |
| V3 | SSA output | u_d10210:8 | O3 | — |  | yes |
| V4 | SSA output | RCX | O4 | — |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0xd00100:8 | — | 0xd00100 |  | yes |
| V7 | constant | 0x8:8 | — | 0x8 |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| image_callsite_B@ram:13697280/g:2/call:13697284:0 | 1 | O5 | V3 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | LOAD | V6 | V1 | 8 | none observed | no |
| M2 | O3 | LOAD | V2 | V3 | 8 | M1 | no |

## Function image_method_A

Entry: ram:0xd21100; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned long long fx_VirtualVehicle_update(fx_VirtualVehicle *self, unsigned int delta) {
    return self->speed;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd21100 | 0 | INT_ADD | u_d21200:8 | RCX, 0x20:8 |
| ram:0xd21101 | 0 | LOAD | u_d21208:8 | 0x1:8, u_d21200:8 |
| ram:0xd21102 | 0 | COPY | RAX | u_d21208:8 |
| ram:0xd21103 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xd21100 … ram:0xd21103\nops=4"]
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
F2_V3["V3 SSA output\nRAX"]
F2_V4["V4 local entry\nRCX"]
class F2_V4 entryPoint;
F2_V5["V5 constant\n0x20:8\n0x20"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x1:8\n0x1"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0x0:8\n0x0"]
class F2_V7 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 COPY\nB1"]
F2_O4["O4 RETURN\nB1"]
F2_V4 -->|input 0| F2_O1
F2_V5 -->|input 1| F2_O1
F2_V6 -->|input 0| F2_O2
F2_O1 -->|writes u_d21200:8 / input 1| F2_O2
F2_O2 -->|writes u_d21208:8 / input 0| F2_O3
F2_O3 -->|writes RAX| F2_V3
F2_V7 -->|input 0| F2_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd21100 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd21101 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd21102 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd21103 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d21200:8 | O1 | — |  | yes |
| V2 | SSA output | u_d21208:8 | O2 | — |  | yes |
| V3 | SSA output | RAX | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x20:8 | — | 0x20 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d21200:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_d21208:8 |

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
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |

## Function image_method_B

Entry: ram:0xd22100; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned long long fx_VirtualPed_update(fx_VirtualPed *self, unsigned int delta) {
    return (unsigned long long)self->stamina;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd22100 | 0 | INT_ADD | u_d22200:8 | RCX, 0x20:8 |
| ram:0xd22101 | 0 | LOAD | u_d22208:4 | 0x1:8, u_d22200:8 |
| ram:0xd22102 | 0 | INT_ZEXT | u_d22210:8 | u_d22208:4 |
| ram:0xd22103 | 0 | COPY | RAX | u_d22210:8 |
| ram:0xd22104 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0xd22100 … ram:0xd22104\nops=5"]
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
F3_V4["V4 SSA output\nRAX"]
F3_V5["V5 local entry\nRCX"]
class F3_V5 entryPoint;
F3_V6["V6 constant\n0x20:8\n0x20"]
class F3_V6 constantValue;
F3_V7["V7 constant\n0x1:8\n0x1"]
class F3_V7 constantValue;
F3_V8["V8 constant\n0x0:8\n0x0"]
class F3_V8 constantValue;
F3_O1["O1 INT_ADD\nB1"]
F3_O2["O2 LOAD\nB1"]
class F3_O2 loadStoreOperation;
F3_O3["O3 INT_ZEXT\nB1"]
F3_O4["O4 COPY\nB1"]
F3_O5["O5 RETURN\nB1"]
F3_V5 -->|input 0| F3_O1
F3_V6 -->|input 1| F3_O1
F3_V7 -->|input 0| F3_O2
F3_O1 -->|writes u_d22200:8 / input 1| F3_O2
F3_O2 -->|writes u_d22208:4 / input 0| F3_O3
F3_O3 -->|writes u_d22210:8 / input 0| F3_O4
F3_O4 -->|writes RAX| F3_V4
F3_V8 -->|input 0| F3_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd22100 + 0 | INT_ADD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd22101 + 0 | LOAD | V7, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd22102 + 0 | INT_ZEXT | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd22103 + 0 | COPY | V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xd22104 + 0 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d22200:8 | O1 | — |  | yes |
| V2 | SSA output | u_d22208:4 | O2 | — |  | yes |
| V3 | SSA output | u_d22210:8 | O3 | — |  | yes |
| V4 | SSA output | RAX | O4 | — |  | yes |
| V5 | local entry | RCX | — | — |  | yes |
| V6 | constant | 0x20:8 | — | 0x20 |  | yes |
| V7 | constant | 0x1:8 | — | 0x1 |  | yes |
| V8 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d22200:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ZEXT input[0] | V2 | u_d22208:4 |
| RCX (register offset 0x8, 8 bytes) | O4 COPY input[0] | V3 | u_d22210:8 |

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
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: image_callsite_A / V1 SSA output / u_d10100:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("image_callsite_A / V1 SSA output<br/>u_d10100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V5(["image_callsite_A / V5 constant<br/>0x1:8<br/>0x1"])
class F0_V5 constantValue;
F0_V6(["image_callsite_A / V6 constant<br/>0xd00000:8<br/>0xd00000"])
class F0_V6 constantValue;
F0_O1["image_callsite_A / O1 LOAD<br/>ram:0xd10000<br/>writes u_d10100:8<br/>inputs 0x1:8, 0xd00000:8"]
class F0_O1 loadStoreOperation;
F0_O1 -->|value / def-use / must| F0_V5
F0_O1 -->|address / must| F0_V6
F0_V1 -->|value / def-use / must| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **13**; nodes: **13**; edges: **12**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("image_callsite_A / V1 SSA output<br/>u_d10100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["image_callsite_A / V2 SSA output<br/>u_d10108:8<br/>def O2"])
F0_V3(["image_callsite_A / V3 SSA output<br/>u_d10110:8<br/>def O3"])
F0_O2["image_callsite_A / O2 INT_ADD<br/>ram:0xd10001<br/>writes u_d10108:8<br/>inputs u_d10100:8, 0x8:8"]
F0_O3["image_callsite_A / O3 LOAD<br/>ram:0xd10002<br/>writes u_d10110:8<br/>inputs 0x1:8, u_d10108:8"]
class F0_O3 loadStoreOperation;
F0_O5["image_callsite_A / O5 CALLIND<br/>ram:0xd10004<br/>inputs u_d10110:8"]
F2_V1(["image_method_A / V1 SSA output<br/>u_d21200:8<br/>def O1"])
F2_V2(["image_method_A / V2 SSA output<br/>u_d21208:8<br/>def O2"])
F2_V3(["image_method_A / V3 SSA output<br/>RAX<br/>def O3"])
F2_V4(["image_method_A / V4 local entry<br/>RCX"])
class F2_V4 entryPoint;
F2_O1["image_method_A / O1 INT_ADD<br/>ram:0xd21100<br/>writes u_d21200:8<br/>inputs RCX, 0x20:8"]
F2_O2["image_method_A / O2 LOAD<br/>ram:0xd21101<br/>writes u_d21208:8<br/>inputs 0x1:8, u_d21200:8"]
class F2_O2 loadStoreOperation;
F2_O3["image_method_A / O3 COPY<br/>ram:0xd21102<br/>writes RAX<br/>inputs u_d21208:8"]
F0_V1 -->|value / def-use / must| F0_O2
F0_V2 -->|address / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O5
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
F0_O5 -.->|call input / may / call chain image_callsite_A@ram:13697024/g:1/call:13697028:0| F2_V4
F2_V1 -->|address / must / call chain image_callsite_A@ram:13697024/g:1/call:13697028:0| F2_O2
F2_V2 -->|value / def-use / must / call chain image_callsite_A@ram:13697024/g:1/call:13697028:0| F2_O3
F2_V4 -->|value / def-use / must / call chain image_callsite_A@ram:13697024/g:1/call:13697028:0| F2_O1
F2_O1 -->|value / def-use / must / call chain image_callsite_A@ram:13697024/g:1/call:13697028:0| F2_V1
F2_O2 -->|value / def-use / must / call chain image_callsite_A@ram:13697024/g:1/call:13697028:0| F2_V2
F2_O3 -->|value / def-use / must / call chain image_callsite_A@ram:13697024/g:1/call:13697028:0| F2_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: image_callsite_B / V1 SSA output / u_d10200:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(("image_callsite_B / V1 SSA output<br/>u_d10200:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F1_V5(["image_callsite_B / V5 constant<br/>0x1:8<br/>0x1"])
class F1_V5 constantValue;
F1_V6(["image_callsite_B / V6 constant<br/>0xd00100:8<br/>0xd00100"])
class F1_V6 constantValue;
F1_O1["image_callsite_B / O1 LOAD<br/>ram:0xd10100<br/>writes u_d10200:8<br/>inputs 0x1:8, 0xd00100:8"]
class F1_O1 loadStoreOperation;
F1_O1 -->|value / def-use / must| F1_V5
F1_O1 -->|address / must| F1_V6
F1_V1 -->|value / def-use / must| F1_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **15**; nodes: **15**; edges: **14**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(("image_callsite_B / V1 SSA output<br/>u_d10200:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F1_V2(["image_callsite_B / V2 SSA output<br/>u_d10208:8<br/>def O2"])
F1_V3(["image_callsite_B / V3 SSA output<br/>u_d10210:8<br/>def O3"])
F1_O2["image_callsite_B / O2 INT_ADD<br/>ram:0xd10101<br/>writes u_d10208:8<br/>inputs u_d10200:8, 0x8:8"]
F1_O3["image_callsite_B / O3 LOAD<br/>ram:0xd10102<br/>writes u_d10210:8<br/>inputs 0x1:8, u_d10208:8"]
class F1_O3 loadStoreOperation;
F1_O5["image_callsite_B / O5 CALLIND<br/>ram:0xd10104<br/>inputs u_d10210:8"]
F3_V1(["image_method_B / V1 SSA output<br/>u_d22200:8<br/>def O1"])
F3_V2(["image_method_B / V2 SSA output<br/>u_d22208:4<br/>def O2"])
F3_V3(["image_method_B / V3 SSA output<br/>u_d22210:8<br/>def O3"])
F3_V4(["image_method_B / V4 SSA output<br/>RAX<br/>def O4"])
F3_V5(["image_method_B / V5 local entry<br/>RCX"])
class F3_V5 entryPoint;
F3_O1["image_method_B / O1 INT_ADD<br/>ram:0xd22100<br/>writes u_d22200:8<br/>inputs RCX, 0x20:8"]
F3_O2["image_method_B / O2 LOAD<br/>ram:0xd22101<br/>writes u_d22208:4<br/>inputs 0x1:8, u_d22200:8"]
class F3_O2 loadStoreOperation;
F3_O3["image_method_B / O3 INT_ZEXT<br/>ram:0xd22102<br/>writes u_d22210:8<br/>inputs u_d22208:4"]
F3_O4["image_method_B / O4 COPY<br/>ram:0xd22103<br/>writes RAX<br/>inputs u_d22210:8"]
F1_V1 -->|value / def-use / must| F1_O2
F1_V2 -->|address / must| F1_O3
F1_V3 -->|value / def-use / must| F1_O5
F1_O2 -->|value / def-use / must| F1_V2
F1_O3 -->|value / def-use / must| F1_V3
F1_O5 -.->|call input / may / call chain image_callsite_B@ram:13697280/g:2/call:13697284:0| F3_V5
F3_V1 -->|address / must / call chain image_callsite_B@ram:13697280/g:2/call:13697284:0| F3_O2
F3_V2 -->|value / def-use / must / call chain image_callsite_B@ram:13697280/g:2/call:13697284:0| F3_O3
F3_V3 -->|value / def-use / must / call chain image_callsite_B@ram:13697280/g:2/call:13697284:0| F3_O4
F3_V5 -->|value / def-use / must / call chain image_callsite_B@ram:13697280/g:2/call:13697284:0| F3_O1
F3_O1 -->|value / def-use / must / call chain image_callsite_B@ram:13697280/g:2/call:13697284:0| F3_V1
F3_O2 -->|value / def-use / must / call chain image_callsite_B@ram:13697280/g:2/call:13697284:0| F3_V2
F3_O3 -->|value / def-use / must / call chain image_callsite_B@ram:13697280/g:2/call:13697284:0| F3_V3
F3_O4 -->|value / def-use / must / call chain image_callsite_B@ram:13697280/g:2/call:13697284:0| F3_V4
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V1_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V1_FORWARD_FRONTIER_0 traversalFrontier;
```

