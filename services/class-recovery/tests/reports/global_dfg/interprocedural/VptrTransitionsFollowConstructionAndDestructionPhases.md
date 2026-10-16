# Global DFG Integration Report: VptrTransitionsFollowConstructionAndDestructionPhases

The same object address receives base and derived vptr stores, dispatches the derived and base destructor slots in order, crosses an unresolved deallocation call, and is then reused with a Ped vptr. The report shows each call's current reaching STORE and the new lifetime's separate field view.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["construct_destroy_reuse_image<br/>ram:0xd50000"])
CALL_F1(["stale_image_virtual_method<br/>ram:0xd51000"])
CALL_F2(["entity_virtual_destructor<br/>ram:0xd51100"])
CALL_F3(["vehicle_virtual_destructor<br/>ram:0xd51200"])
CALL_F4(["vehicle_virtual_query<br/>ram:0xd51300"])
CALL_F5(["ped_virtual_query<br/>ram:0xd51400"])
CALL_F0 -->|O10 at ram:0xd50009 / listed candidate| CALL_F4
CALL_UNKNOWN_F0_C0{{"Residual target/effect unknown"}}
CALL_F0 -.->|O10 at ram:0xd50009 / residual unknown| CALL_UNKNOWN_F0_C0
CALL_F0 -->|O16 at ram:0xd5000f / listed candidate| CALL_F3
CALL_UNKNOWN_F0_C1{{"Residual target/effect unknown"}}
CALL_F0 -.->|O16 at ram:0xd5000f / residual unknown| CALL_UNKNOWN_F0_C1
CALL_F0 -->|O22 at ram:0xd50015 / listed candidate| CALL_F2
CALL_UNKNOWN_F0_C2{{"Residual target/effect unknown"}}
CALL_F0 -.->|O22 at ram:0xd50015 / residual unknown| CALL_UNKNOWN_F0_C2
CALL_OUTSIDE_F0_C3["Direct target outside this report<br/>0xf00000"]
CALL_F0 -->|O23 at ram:0xd50016 / direct| CALL_OUTSIDE_F0_C3
CALL_F0 -->|O31 at ram:0xd5001e / listed candidate| CALL_F5
CALL_UNKNOWN_F0_C4{{"Residual target/effect unknown"}}
CALL_F0 -.->|O31 at ram:0xd5001e / residual unknown| CALL_UNKNOWN_F0_C4
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_F4 reportFunction;
class CALL_F5 reportFunction;
class CALL_UNKNOWN_F0_C0 unresolvedTarget;
class CALL_UNKNOWN_F0_C1 unresolvedTarget;
class CALL_UNKNOWN_F0_C2 unresolvedTarget;
class CALL_OUTSIDE_F0_C3 externalTarget;
class CALL_UNKNOWN_F0_C4 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-b12e764fc20c12639b8c0ce8529306e026a4d5a795b666fa5a3021c2a7288015` (epoch 1) pinned to Global DFG target revision 3. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| construct_destroy_reuse_image | none | no | none |
| stale_image_virtual_method | none | no | none |
| entity_virtual_destructor | none | no | none |
| vehicle_virtual_destructor | none | no | none |
| vehicle_virtual_query | none | no | none |
| ped_virtual_query | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| construct_destroy_reuse_image | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| stale_image_virtual_method | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| entity_virtual_destructor | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| vehicle_virtual_destructor | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| vehicle_virtual_query | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| ped_virtual_query | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| construct_destroy_reuse_image | ram:0xd50000 | 6 | 32 | 30 | 5 | 15 | yes |
| stale_image_virtual_method | ram:0xd51000 | 1 | 4 | 7 | 0 | 1 | yes |
| entity_virtual_destructor | ram:0xd51100 | 1 | 4 | 7 | 0 | 1 | yes |
| vehicle_virtual_destructor | ram:0xd51200 | 1 | 4 | 7 | 0 | 1 | yes |
| vehicle_virtual_query | ram:0xd51300 | 1 | 4 | 7 | 0 | 1 | yes |
| ped_virtual_query | ram:0xd51400 | 1 | 4 | 7 | 0 | 1 | yes |

## Query observations

- The Low P-code operation order records Entity vptr installation, Vehicle installation, derived destructor dispatch, base destructor dispatch, the unresolved external deallocator, then Ped installation at the same address.
- The installed object bytes begin with a different vptr relocation; phase-specific target facts must follow the local STOREs instead of reading that stale image value.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| construct_destroy_reuse_image@ram:13959168/g:1/call:13959177:0 | vehicle_virtual_query | `RCX` | No direct callee LOAD supplied | construct_destroy_reuse_image SSA output V7 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| construct_destroy_reuse_image@ram:13959168/g:1/call:13959183:0 | vehicle_virtual_destructor | `RCX` | No direct callee LOAD supplied | construct_destroy_reuse_image SSA output V11 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| construct_destroy_reuse_image@ram:13959168/g:1/call:13959189:0 | entity_virtual_destructor | `RCX` | No direct callee LOAD supplied | construct_destroy_reuse_image SSA output V15 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| construct_destroy_reuse_image@ram:13959168/g:1/call:13959198:0 | ped_virtual_query | `RCX` | No direct callee LOAD supplied | construct_destroy_reuse_image SSA output V21 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function construct_destroy_reuse_image

Entry: ram:0xd50000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct EntityImage { void *vptr; unsigned long long id; unsigned int value; };
struct VehicleImage : EntityImage { unsigned int vehicle_value; };
struct PedImage : EntityImage { unsigned int ped_value; };
void construct_destroy_reuse(EntityImage *p) {
    p->vptr = VT_Entity;             // Base construction phase.
    p->vptr = VT_Vehicle;            // Derived construction completes.
    p->vptr[1](p);                   // Vehicle virtual query.
    p->vptr = VT_Vehicle;            // Derived destructor phase.
    p->vptr[0](p);                   // Possible virtual destructor slot.
    p->vptr = VT_Entity;             // Base destructor phase.
    p->vptr[0](p);
    external_deallocate(p);
    p->vptr = VT_Ped;                // The same address starts another lifetime.
    p->vptr[1](p);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd50000 | 0 | STORE | — | 0x1:8, 0x840000:8, 0x880100:8 |
| ram:0xd50001 | 0 | STORE | — | 0x1:8, 0x840000:8, 0x880200:8 |
| ram:0xd50002 | 0 | COPY | u_d502f0:8 | 0x840000:8 |
| ram:0xd50003 | 0 | INT_ADD | u_d50300:8 | u_d502f0:8, 0x20:8 |
| ram:0xd50004 | 0 | LOAD | u_d50308:4 | 0x1:8, u_d50300:8 |
| ram:0xd50005 | 0 | LOAD | u_d50100:8 | 0x1:8, 0x840000:8 |
| ram:0xd50006 | 0 | INT_ADD | u_d50108:8 | u_d50100:8, 0x8:8 |
| ram:0xd50007 | 0 | LOAD | u_d50110:8 | 0x1:8, u_d50108:8 |
| ram:0xd50008 | 0 | COPY | RCX | 0x840000:8 |
| ram:0xd50009 | 0 | CALLIND | — | u_d50110:8 |
| ram:0xd5000a | 0 | STORE | — | 0x1:8, 0x840000:8, 0x880200:8 |
| ram:0xd5000b | 0 | LOAD | u_d50120:8 | 0x1:8, 0x840000:8 |
| ram:0xd5000c | 0 | INT_ADD | u_d50128:8 | u_d50120:8, 0x0:8 |
| ram:0xd5000d | 0 | LOAD | u_d50130:8 | 0x1:8, u_d50128:8 |
| ram:0xd5000e | 0 | COPY | RCX | 0x840000:8 |
| ram:0xd5000f | 0 | CALLIND | — | u_d50130:8 |
| ram:0xd50010 | 0 | STORE | — | 0x1:8, 0x840000:8, 0x880100:8 |
| ram:0xd50011 | 0 | LOAD | u_d50140:8 | 0x1:8, 0x840000:8 |
| ram:0xd50012 | 0 | INT_ADD | u_d50148:8 | u_d50140:8, 0x0:8 |
| ram:0xd50013 | 0 | LOAD | u_d50150:8 | 0x1:8, u_d50148:8 |
| ram:0xd50014 | 0 | COPY | RCX | 0x840000:8 |
| ram:0xd50015 | 0 | CALLIND | — | u_d50150:8 |
| ram:0xd50016 | 0 | CALL | — | 0xf00000:8, 0x840000:8 |
| ram:0xd50017 | 0 | STORE | — | 0x1:8, 0x840000:8, 0x880300:8 |
| ram:0xd50018 | 0 | INT_ADD | u_d50310:8 | u_d502f0:8, 0x20:8 |
| ram:0xd50019 | 0 | LOAD | u_d50318:4 | 0x1:8, u_d50310:8 |
| ram:0xd5001a | 0 | LOAD | u_d50160:8 | 0x1:8, 0x840000:8 |
| ram:0xd5001b | 0 | INT_ADD | u_d50168:8 | u_d50160:8, 0x8:8 |
| ram:0xd5001c | 0 | LOAD | u_d50170:8 | 0x1:8, u_d50168:8 |
| ram:0xd5001d | 0 | COPY | RCX | 0x840000:8 |
| ram:0xd5001e | 0 | CALLIND | — | u_d50170:8 |
| ram:0xd5001f | 0 | RETURN | — | 0x0:8 |

### Installed machine-image inputs

These exact bytes and relocation formulas were installed in the shared Global DFG image snapshot. They are machine evidence consumed by bounded LOAD evaluation; the source sketch does not supply their values.

| Start | Size | Bytes | Permissions | Byte order |
|---|---:|---|---|---|
| `ram:0x840000` | 64 | `00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000` | writable, non-executable | little-endian |
| `ram:0x880000` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |
| `ram:0x880100` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |
| `ram:0x880200` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |
| `ram:0x880300` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |

| Relocation place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0x840000` | 8 bytes | absolute | `ram:0x880000` | 0 |
| `ram:0x880008` | 8 bytes | absolute | `ram:0xd51000` | 0 |
| `ram:0x880100` | 8 bytes | absolute | `ram:0xd51100` | 0 |
| `ram:0x880108` | 8 bytes | absolute | `ram:0xd51000` | 0 |
| `ram:0x880200` | 8 bytes | absolute | `ram:0xd51200` | 0 |
| `ram:0x880208` | 8 bytes | absolute | `ram:0xd51300` | 0 |
| `ram:0x880300` | 8 bytes | absolute | `ram:0xd51100` | 0 |
| `ram:0x880308` | 8 bytes | absolute | `ram:0xd51400` | 0 |


### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd50000 … ram:0xd50009\nops=10"]
F0_B2["B2\nram:0xd5000a … ram:0xd5000f\nops=6"]
F0_B3["B3\nram:0xd50010 … ram:0xd50015\nops=6"]
F0_B4["B4\nram:0xd50016 … ram:0xd50016\nops=1"]
F0_B5["B5\nram:0xd50017 … ram:0xd5001e\nops=8"]
F0_B6["B6\nram:0xd5001f … ram:0xd5001f\nops=1"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 unconditional / in-slot 0| F0_B2
F0_B2 -->|e3 unconditional / in-slot 0| F0_B3
F0_B3 -->|e4 unconditional / in-slot 0| F0_B4
F0_B4 -->|e5 unconditional / in-slot 0| F0_B5
F0_B5 -->|e6 unconditional / in-slot 0| F0_B6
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
| e4 | B3 | 0 | B4 | 0 | unconditional | true | no |
| e5 | B4 | 0 | B5 | 0 | unconditional | true | no |
| e6 | B5 | 0 | B6 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V3["V3 SSA output\nu_d50308:4"]
F0_V7["V7 SSA output\nRCX"]
F0_V11["V11 SSA output\nRCX"]
F0_V15["V15 SSA output\nRCX"]
F0_V17["V17 SSA output\nu_d50318:4"]
F0_V21["V21 SSA output\nRCX"]
F0_V22["V22 constant\n0x1:8\n0x1"]
class F0_V22 constantValue;
F0_V23["V23 constant\n0x840000:8\n0x840000"]
class F0_V23 constantValue;
F0_V24["V24 constant\n0x880100:8\n0x880100"]
class F0_V24 constantValue;
F0_V25["V25 constant\n0x880200:8\n0x880200"]
class F0_V25 constantValue;
F0_V26["V26 constant\n0x20:8\n0x20"]
class F0_V26 constantValue;
F0_V27["V27 constant\n0x8:8\n0x8"]
class F0_V27 constantValue;
F0_V28["V28 constant\n0x0:8\n0x0"]
class F0_V28 constantValue;
F0_V29["V29 constant\n0xf00000:8\n0xf00000"]
class F0_V29 constantValue;
F0_V30["V30 constant\n0x880300:8\n0x880300"]
class F0_V30 constantValue;
F0_O1["O1 STORE\nB1"]
class F0_O1 loadStoreOperation;
F0_O2["O2 STORE\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 COPY\nB1"]
F0_O4["O4 INT_ADD\nB1"]
F0_O5["O5 LOAD\nB1"]
class F0_O5 loadStoreOperation;
F0_O6["O6 LOAD\nB1"]
class F0_O6 loadStoreOperation;
F0_O7["O7 INT_ADD\nB1"]
F0_O8["O8 LOAD\nB1"]
class F0_O8 loadStoreOperation;
F0_O9["O9 COPY\nB1"]
F0_O10["O10 CALLIND\nB1"]
F0_O11["O11 STORE\nB2"]
class F0_O11 loadStoreOperation;
F0_O12["O12 LOAD\nB2"]
class F0_O12 loadStoreOperation;
F0_O13["O13 INT_ADD\nB2"]
F0_O14["O14 LOAD\nB2"]
class F0_O14 loadStoreOperation;
F0_O15["O15 COPY\nB2"]
F0_O16["O16 CALLIND\nB2"]
F0_O17["O17 STORE\nB3"]
class F0_O17 loadStoreOperation;
F0_O18["O18 LOAD\nB3"]
class F0_O18 loadStoreOperation;
F0_O19["O19 INT_ADD\nB3"]
F0_O20["O20 LOAD\nB3"]
class F0_O20 loadStoreOperation;
F0_O21["O21 COPY\nB3"]
F0_O22["O22 CALLIND\nB3"]
F0_O23["O23 CALL\nB4"]
F0_O24["O24 STORE\nB5"]
class F0_O24 loadStoreOperation;
F0_O25["O25 INT_ADD\nB5"]
F0_O26["O26 LOAD\nB5"]
class F0_O26 loadStoreOperation;
F0_O27["O27 LOAD\nB5"]
class F0_O27 loadStoreOperation;
F0_O28["O28 INT_ADD\nB5"]
F0_O29["O29 LOAD\nB5"]
class F0_O29 loadStoreOperation;
F0_O30["O30 COPY\nB5"]
F0_O31["O31 CALLIND\nB5"]
F0_O32["O32 RETURN\nB6"]
F0_V22 -->|input 0| F0_O1
F0_V23 -->|input 1| F0_O1
F0_V24 -->|input 2| F0_O1
F0_V22 -->|input 0| F0_O2
F0_V23 -->|input 1| F0_O2
F0_V25 -->|input 2| F0_O2
F0_V23 -->|input 0| F0_O3
F0_O3 -->|writes u_d502f0:8 / input 0| F0_O4
F0_V26 -->|input 1| F0_O4
F0_V22 -->|input 0| F0_O5
F0_O4 -->|writes u_d50300:8 / input 1| F0_O5
F0_O5 -->|writes u_d50308:4| F0_V3
F0_V22 -->|input 0| F0_O6
F0_V23 -->|input 1| F0_O6
F0_O6 -->|writes u_d50100:8 / input 0| F0_O7
F0_V27 -->|input 1| F0_O7
F0_V22 -->|input 0| F0_O8
F0_O7 -->|writes u_d50108:8 / input 1| F0_O8
F0_V23 -->|input 0| F0_O9
F0_O9 -->|writes RCX| F0_V7
F0_O8 -->|writes u_d50110:8 / input 0| F0_O10
F0_V22 -->|input 0| F0_O11
F0_V23 -->|input 1| F0_O11
F0_V25 -->|input 2| F0_O11
F0_V22 -->|input 0| F0_O12
F0_V23 -->|input 1| F0_O12
F0_O12 -->|writes u_d50120:8 / input 0| F0_O13
F0_V28 -->|input 1| F0_O13
F0_V22 -->|input 0| F0_O14
F0_O13 -->|writes u_d50128:8 / input 1| F0_O14
F0_V23 -->|input 0| F0_O15
F0_O15 -->|writes RCX| F0_V11
F0_O14 -->|writes u_d50130:8 / input 0| F0_O16
F0_V22 -->|input 0| F0_O17
F0_V23 -->|input 1| F0_O17
F0_V24 -->|input 2| F0_O17
F0_V22 -->|input 0| F0_O18
F0_V23 -->|input 1| F0_O18
F0_O18 -->|writes u_d50140:8 / input 0| F0_O19
F0_V28 -->|input 1| F0_O19
F0_V22 -->|input 0| F0_O20
F0_O19 -->|writes u_d50148:8 / input 1| F0_O20
F0_V23 -->|input 0| F0_O21
F0_O21 -->|writes RCX| F0_V15
F0_O20 -->|writes u_d50150:8 / input 0| F0_O22
F0_V29 -->|input 0| F0_O23
F0_V23 -->|input 1| F0_O23
F0_V22 -->|input 0| F0_O24
F0_V23 -->|input 1| F0_O24
F0_V30 -->|input 2| F0_O24
F0_O3 -->|writes u_d502f0:8 / input 0| F0_O25
F0_V26 -->|input 1| F0_O25
F0_V22 -->|input 0| F0_O26
F0_O25 -->|writes u_d50310:8 / input 1| F0_O26
F0_O26 -->|writes u_d50318:4| F0_V17
F0_V22 -->|input 0| F0_O27
F0_V23 -->|input 1| F0_O27
F0_O27 -->|writes u_d50160:8 / input 0| F0_O28
F0_V27 -->|input 1| F0_O28
F0_V22 -->|input 0| F0_O29
F0_O28 -->|writes u_d50168:8 / input 1| F0_O29
F0_V23 -->|input 0| F0_O30
F0_O30 -->|writes RCX| F0_V21
F0_O29 -->|writes u_d50170:8 / input 0| F0_O31
F0_V28 -->|input 0| F0_O32
F0_GM_ram_8650752_8{{"GLOBAL ram [0x840000, 0x840008&#41;"}}
class F0_GM_ram_8650752_8 globalMemory;
F0_O1 -->|STORE writes ram:0x840000 &#40;8 bytes&#41;| F0_GM_ram_8650752_8
F0_O2 -->|STORE writes ram:0x840000 &#40;8 bytes&#41;| F0_GM_ram_8650752_8
F0_GM_ram_8650752_8 -->|LOAD reads ram:0x840000 &#40;8 bytes&#41;| F0_O6
F0_O11 -->|STORE writes ram:0x840000 &#40;8 bytes&#41;| F0_GM_ram_8650752_8
F0_GM_ram_8650752_8 -->|LOAD reads ram:0x840000 &#40;8 bytes&#41;| F0_O12
F0_O17 -->|STORE writes ram:0x840000 &#40;8 bytes&#41;| F0_GM_ram_8650752_8
F0_GM_ram_8650752_8 -->|LOAD reads ram:0x840000 &#40;8 bytes&#41;| F0_O18
F0_O24 -->|STORE writes ram:0x840000 &#40;8 bytes&#41;| F0_GM_ram_8650752_8
F0_GM_ram_8650752_8 -->|LOAD reads ram:0x840000 &#40;8 bytes&#41;| F0_O27
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd50000 + 0 | STORE | V22, V23, V24 | — | true | exact under CFG |
| O2 | B1 | ram:0xd50001 + 0 | STORE | V22, V23, V25 | — | true | exact under CFG |
| O3 | B1 | ram:0xd50002 + 0 | COPY | V23 | V1 | true | exact under CFG |
| O4 | B1 | ram:0xd50003 + 0 | INT_ADD | V1, V26 | V2 | true | exact under CFG |
| O5 | B1 | ram:0xd50004 + 0 | LOAD | V22, V2 | V3 | true | exact under CFG |
| O6 | B1 | ram:0xd50005 + 0 | LOAD | V22, V23 | V4 | true | exact under CFG |
| O7 | B1 | ram:0xd50006 + 0 | INT_ADD | V4, V27 | V5 | true | exact under CFG |
| O8 | B1 | ram:0xd50007 + 0 | LOAD | V22, V5 | V6 | true | exact under CFG |
| O9 | B1 | ram:0xd50008 + 0 | COPY | V23 | V7 | true | exact under CFG |
| O10 | B1 | ram:0xd50009 + 0 | CALLIND | V6 | — | true | exact under CFG |
| O11 | B2 | ram:0xd5000a + 0 | STORE | V22, V23, V25 | — | true | exact under CFG |
| O12 | B2 | ram:0xd5000b + 0 | LOAD | V22, V23 | V8 | true | exact under CFG |
| O13 | B2 | ram:0xd5000c + 0 | INT_ADD | V8, V28 | V9 | true | exact under CFG |
| O14 | B2 | ram:0xd5000d + 0 | LOAD | V22, V9 | V10 | true | exact under CFG |
| O15 | B2 | ram:0xd5000e + 0 | COPY | V23 | V11 | true | exact under CFG |
| O16 | B2 | ram:0xd5000f + 0 | CALLIND | V10 | — | true | exact under CFG |
| O17 | B3 | ram:0xd50010 + 0 | STORE | V22, V23, V24 | — | true | exact under CFG |
| O18 | B3 | ram:0xd50011 + 0 | LOAD | V22, V23 | V12 | true | exact under CFG |
| O19 | B3 | ram:0xd50012 + 0 | INT_ADD | V12, V28 | V13 | true | exact under CFG |
| O20 | B3 | ram:0xd50013 + 0 | LOAD | V22, V13 | V14 | true | exact under CFG |
| O21 | B3 | ram:0xd50014 + 0 | COPY | V23 | V15 | true | exact under CFG |
| O22 | B3 | ram:0xd50015 + 0 | CALLIND | V14 | — | true | exact under CFG |
| O23 | B4 | ram:0xd50016 + 0 | CALL | V29, V23 | — | true | exact under CFG |
| O24 | B5 | ram:0xd50017 + 0 | STORE | V22, V23, V30 | — | true | exact under CFG |
| O25 | B5 | ram:0xd50018 + 0 | INT_ADD | V1, V26 | V16 | true | exact under CFG |
| O26 | B5 | ram:0xd50019 + 0 | LOAD | V22, V16 | V17 | true | exact under CFG |
| O27 | B5 | ram:0xd5001a + 0 | LOAD | V22, V23 | V18 | true | exact under CFG |
| O28 | B5 | ram:0xd5001b + 0 | INT_ADD | V18, V27 | V19 | true | exact under CFG |
| O29 | B5 | ram:0xd5001c + 0 | LOAD | V22, V19 | V20 | true | exact under CFG |
| O30 | B5 | ram:0xd5001d + 0 | COPY | V23 | V21 | true | exact under CFG |
| O31 | B5 | ram:0xd5001e + 0 | CALLIND | V20 | — | true | exact under CFG |
| O32 | B6 | ram:0xd5001f + 0 | RETURN | V28 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d502f0:8 | O3 | — |  | yes |
| V2 | SSA output | u_d50300:8 | O4 | — |  | yes |
| V3 | SSA output | u_d50308:4 | O5 | — |  | yes |
| V4 | SSA output | u_d50100:8 | O6 | — |  | yes |
| V5 | SSA output | u_d50108:8 | O7 | — |  | yes |
| V6 | SSA output | u_d50110:8 | O8 | — |  | yes |
| V7 | SSA output | RCX | O9 | — |  | yes |
| V8 | SSA output | u_d50120:8 | O12 | — |  | yes |
| V9 | SSA output | u_d50128:8 | O13 | — |  | yes |
| V10 | SSA output | u_d50130:8 | O14 | — |  | yes |
| V11 | SSA output | RCX | O15 | — |  | yes |
| V12 | SSA output | u_d50140:8 | O18 | — |  | yes |
| V13 | SSA output | u_d50148:8 | O19 | — |  | yes |
| V14 | SSA output | u_d50150:8 | O20 | — |  | yes |
| V15 | SSA output | RCX | O21 | — |  | yes |
| V16 | SSA output | u_d50310:8 | O25 | — |  | yes |
| V17 | SSA output | u_d50318:4 | O26 | — |  | yes |
| V18 | SSA output | u_d50160:8 | O27 | — |  | yes |
| V19 | SSA output | u_d50168:8 | O28 | — |  | yes |
| V20 | SSA output | u_d50170:8 | O29 | — |  | yes |
| V21 | SSA output | RCX | O30 | — |  | yes |
| V22 | constant | 0x1:8 | — | 0x1 |  | yes |
| V23 | constant | 0x840000:8 | — | 0x840000 |  | yes |
| V24 | constant | 0x880100:8 | — | 0x880100 |  | yes |
| V25 | constant | 0x880200:8 | — | 0x880200 |  | yes |
| V26 | constant | 0x20:8 | — | 0x20 |  | yes |
| V27 | constant | 0x8:8 | — | 0x8 |  | yes |
| V28 | constant | 0x0:8 | — | 0x0 |  | yes |
| V29 | constant | 0xf00000:8 | — | 0xf00000 |  | yes |
| V30 | constant | 0x880300:8 | — | 0x880300 |  | yes |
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
| construct_destroy_reuse_image@ram:13959168/g:1/call:13959177:0 | 1 | O10 | V6 | unresolved | virtual target/effect relation resolved at query time |
| construct_destroy_reuse_image@ram:13959168/g:1/call:13959183:0 | 1 | O16 | V10 | unresolved | virtual target/effect relation resolved at query time |
| construct_destroy_reuse_image@ram:13959168/g:1/call:13959189:0 | 1 | O22 | V14 | unresolved | virtual target/effect relation resolved at query time |
| construct_destroy_reuse_image@ram:13959168/g:1/call:13959190:0 | 0 | O23 | V29 | 0xf00000 | virtual target/effect relation resolved at query time |
| construct_destroy_reuse_image@ram:13959168/g:1/call:13959198:0 | 1 | O31 | V20 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | STORE | V23 | V24 | 8 | none observed | no |
| M2 | O2 | STORE | V23 | V25 | 8 | M1 | no |
| M3 | O5 | LOAD | V2 | V3 | 4 | M2 | no |
| M4 | O6 | LOAD | V23 | V4 | 8 | M3 | no |
| M5 | O8 | LOAD | V5 | V6 | 8 | M4 | no |
| M6 | O11 | STORE | V23 | V25 | 8 | M5 | yes |
| M7 | O12 | LOAD | V23 | V8 | 8 | M6 | yes |
| M8 | O14 | LOAD | V9 | V10 | 8 | M7 | yes |
| M9 | O17 | STORE | V23 | V24 | 8 | M8 | yes |
| M10 | O18 | LOAD | V23 | V12 | 8 | M9 | yes |
| M11 | O20 | LOAD | V13 | V14 | 8 | M10 | yes |
| M12 | O24 | STORE | V23 | V30 | 8 | M11 | yes |
| M13 | O26 | LOAD | V16 | V17 | 4 | M12 | yes |
| M14 | O27 | LOAD | V23 | V18 | 8 | M13 | yes |
| M15 | O29 | LOAD | V19 | V20 | 8 | M14 | yes |

## Function stale_image_virtual_method

Entry: ram:0xd51000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned stale_image_virtual_method(EntityImage *p) { return p->value; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd51000 | 0 | INT_ADD | u_d51100:8 | RCX, 0x18:8 |
| ram:0xd51001 | 0 | LOAD | u_d51108:4 | 0x1:8, u_d51100:8 |
| ram:0xd51002 | 0 | COPY | register:0x0:4 | u_d51108:4 |
| ram:0xd51003 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xd51000 … ram:0xd51003\nops=4"]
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
F1_V3["V3 SSA output\nregister:0x0:4"]
F1_V4["V4 local entry\nRCX"]
class F1_V4 entryPoint;
F1_V5["V5 constant\n0x18:8\n0x18"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x1:8\n0x1"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x0:8\n0x0"]
class F1_V7 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 COPY\nB1"]
F1_O4["O4 RETURN\nB1"]
F1_V4 -->|input 0| F1_O1
F1_V5 -->|input 1| F1_O1
F1_V6 -->|input 0| F1_O2
F1_O1 -->|writes u_d51100:8 / input 1| F1_O2
F1_O2 -->|writes u_d51108:4 / input 0| F1_O3
F1_O3 -->|writes register:0x0:4| F1_V3
F1_V7 -->|input 0| F1_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd51000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd51001 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd51002 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd51003 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d51100:8 | O1 | — |  | yes |
| V2 | SSA output | u_d51108:4 | O2 | — |  | yes |
| V3 | SSA output | register:0x0:4 | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x18:8 | — | 0x18 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d51100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_d51108:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function entity_virtual_destructor

Entry: ram:0xd51100; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void entity_virtual_destructor(EntityImage *p) { (void)p->value; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd51100 | 0 | INT_ADD | u_d51200:8 | RCX, 0x10:8 |
| ram:0xd51101 | 0 | LOAD | u_d51208:4 | 0x1:8, u_d51200:8 |
| ram:0xd51102 | 0 | COPY | register:0x0:4 | u_d51208:4 |
| ram:0xd51103 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xd51100 … ram:0xd51103\nops=4"]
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
F2_V3["V3 SSA output\nregister:0x0:4"]
F2_V4["V4 local entry\nRCX"]
class F2_V4 entryPoint;
F2_V5["V5 constant\n0x10:8\n0x10"]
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
F2_O1 -->|writes u_d51200:8 / input 1| F2_O2
F2_O2 -->|writes u_d51208:4 / input 0| F2_O3
F2_O3 -->|writes register:0x0:4| F2_V3
F2_V7 -->|input 0| F2_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd51100 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd51101 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd51102 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd51103 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d51200:8 | O1 | — |  | yes |
| V2 | SSA output | u_d51208:4 | O2 | — |  | yes |
| V3 | SSA output | register:0x0:4 | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x10:8 | — | 0x10 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d51200:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_d51208:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function vehicle_virtual_destructor

Entry: ram:0xd51200; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void vehicle_virtual_destructor(VehicleImage *p) { (void)p->vehicle_value; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd51200 | 0 | INT_ADD | u_d51300:8 | RCX, 0x28:8 |
| ram:0xd51201 | 0 | LOAD | u_d51308:4 | 0x1:8, u_d51300:8 |
| ram:0xd51202 | 0 | COPY | register:0x0:4 | u_d51308:4 |
| ram:0xd51203 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0xd51200 … ram:0xd51203\nops=4"]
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
F3_V3["V3 SSA output\nregister:0x0:4"]
F3_V4["V4 local entry\nRCX"]
class F3_V4 entryPoint;
F3_V5["V5 constant\n0x28:8\n0x28"]
class F3_V5 constantValue;
F3_V6["V6 constant\n0x1:8\n0x1"]
class F3_V6 constantValue;
F3_V7["V7 constant\n0x0:8\n0x0"]
class F3_V7 constantValue;
F3_O1["O1 INT_ADD\nB1"]
F3_O2["O2 LOAD\nB1"]
class F3_O2 loadStoreOperation;
F3_O3["O3 COPY\nB1"]
F3_O4["O4 RETURN\nB1"]
F3_V4 -->|input 0| F3_O1
F3_V5 -->|input 1| F3_O1
F3_V6 -->|input 0| F3_O2
F3_O1 -->|writes u_d51300:8 / input 1| F3_O2
F3_O2 -->|writes u_d51308:4 / input 0| F3_O3
F3_O3 -->|writes register:0x0:4| F3_V3
F3_V7 -->|input 0| F3_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd51200 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd51201 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd51202 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd51203 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d51300:8 | O1 | — |  | yes |
| V2 | SSA output | u_d51308:4 | O2 | — |  | yes |
| V3 | SSA output | register:0x0:4 | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x28:8 | — | 0x28 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d51300:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_d51308:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function vehicle_virtual_query

Entry: ram:0xd51300; local graph revision: 5; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned vehicle_virtual_query(VehicleImage *p) { return p->vehicle_value; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd51300 | 0 | INT_ADD | u_d51400:8 | RCX, 0x20:8 |
| ram:0xd51301 | 0 | LOAD | u_d51408:4 | 0x1:8, u_d51400:8 |
| ram:0xd51302 | 0 | COPY | register:0x0:4 | u_d51408:4 |
| ram:0xd51303 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F4_ENTRY([function entry])
F4_B1["B1\nram:0xd51300 … ram:0xd51303\nops=4"]
F4_ENTRY -->|entry e1| F4_B1
class F4_ENTRY entryPoint;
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
F4_V3["V3 SSA output\nregister:0x0:4"]
F4_V4["V4 local entry\nRCX"]
class F4_V4 entryPoint;
F4_V5["V5 constant\n0x20:8\n0x20"]
class F4_V5 constantValue;
F4_V6["V6 constant\n0x1:8\n0x1"]
class F4_V6 constantValue;
F4_V7["V7 constant\n0x0:8\n0x0"]
class F4_V7 constantValue;
F4_O1["O1 INT_ADD\nB1"]
F4_O2["O2 LOAD\nB1"]
class F4_O2 loadStoreOperation;
F4_O3["O3 COPY\nB1"]
F4_O4["O4 RETURN\nB1"]
F4_V4 -->|input 0| F4_O1
F4_V5 -->|input 1| F4_O1
F4_V6 -->|input 0| F4_O2
F4_O1 -->|writes u_d51400:8 / input 1| F4_O2
F4_O2 -->|writes u_d51408:4 / input 0| F4_O3
F4_O3 -->|writes register:0x0:4| F4_V3
F4_V7 -->|input 0| F4_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd51300 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd51301 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd51302 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd51303 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d51400:8 | O1 | — |  | yes |
| V2 | SSA output | u_d51408:4 | O2 | — |  | yes |
| V3 | SSA output | register:0x0:4 | O3 | — |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d51400:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_d51408:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function ped_virtual_query

Entry: ram:0xd51400; local graph revision: 6; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned ped_virtual_query(PedImage *p) { return p->ped_value; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd51400 | 0 | INT_ADD | u_d51500:8 | RCX, 0x18:8 |
| ram:0xd51401 | 0 | LOAD | u_d51508:4 | 0x1:8, u_d51500:8 |
| ram:0xd51402 | 0 | COPY | register:0x0:4 | u_d51508:4 |
| ram:0xd51403 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F5_ENTRY([function entry])
F5_B1["B1\nram:0xd51400 … ram:0xd51403\nops=4"]
F5_ENTRY -->|entry e1| F5_B1
class F5_ENTRY entryPoint;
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
F5_V3["V3 SSA output\nregister:0x0:4"]
F5_V4["V4 local entry\nRCX"]
class F5_V4 entryPoint;
F5_V5["V5 constant\n0x18:8\n0x18"]
class F5_V5 constantValue;
F5_V6["V6 constant\n0x1:8\n0x1"]
class F5_V6 constantValue;
F5_V7["V7 constant\n0x0:8\n0x0"]
class F5_V7 constantValue;
F5_O1["O1 INT_ADD\nB1"]
F5_O2["O2 LOAD\nB1"]
class F5_O2 loadStoreOperation;
F5_O3["O3 COPY\nB1"]
F5_O4["O4 RETURN\nB1"]
F5_V4 -->|input 0| F5_O1
F5_V5 -->|input 1| F5_O1
F5_V6 -->|input 0| F5_O2
F5_O1 -->|writes u_d51500:8 / input 1| F5_O2
F5_O2 -->|writes u_d51508:4 / input 0| F5_O3
F5_O3 -->|writes register:0x0:4| F5_V3
F5_V7 -->|input 0| F5_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd51400 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd51401 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd51402 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd51403 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d51500:8 | O1 | — |  | yes |
| V2 | SSA output | u_d51508:4 | O2 | — |  | yes |
| V3 | SSA output | register:0x0:4 | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x18:8 | — | 0x18 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d51500:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_d51508:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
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

### Traversal 1: construct_destroy_reuse_image / V6 SSA output / u_d50110:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **11**; nodes: **11**; edges: **14**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(["construct_destroy_reuse_image / V4 SSA output<br/>u_d50100:8<br/>def O6"])
F0_V5(["construct_destroy_reuse_image / V5 SSA output<br/>u_d50108:8<br/>def O7"])
F0_V6(("construct_destroy_reuse_image / V6 SSA output<br/>u_d50110:8<br/>def O8<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
F0_V22(["construct_destroy_reuse_image / V22 constant<br/>0x1:8<br/>0x1"])
class F0_V22 constantValue;
F0_V23(["construct_destroy_reuse_image / V23 constant<br/>0x840000:8<br/>0x840000"])
class F0_V23 constantValue;
F0_V25(["construct_destroy_reuse_image / V25 constant<br/>0x880200:8<br/>0x880200"])
class F0_V25 constantValue;
F0_V27(["construct_destroy_reuse_image / V27 constant<br/>0x8:8<br/>0x8"])
class F0_V27 constantValue;
F0_O2["construct_destroy_reuse_image / O2 STORE<br/>ram:0xd50001<br/>inputs 0x1:8, 0x840000:8, 0x880200:8"]
class F0_O2 loadStoreOperation;
F0_O6["construct_destroy_reuse_image / O6 LOAD<br/>ram:0xd50005<br/>writes u_d50100:8<br/>inputs 0x1:8, 0x840000:8"]
class F0_O6 loadStoreOperation;
F0_O7["construct_destroy_reuse_image / O7 INT_ADD<br/>ram:0xd50006<br/>writes u_d50108:8<br/>inputs u_d50100:8, 0x8:8"]
F0_O8["construct_destroy_reuse_image / O8 LOAD<br/>ram:0xd50007<br/>writes u_d50110:8<br/>inputs 0x1:8, u_d50108:8"]
class F0_O8 loadStoreOperation;
F0_O7 -->|value / def-use / must| F0_V4
F0_O8 -->|address / must| F0_V5
F0_O2 -->|value / def-use / must| F0_V22
F0_O6 -->|value / def-use / must| F0_V22
F0_O8 -->|value / def-use / must| F0_V22
F0_O2 -->|address / must| F0_V23
F0_O6 -->|address / must| F0_V23
F0_O2 -->|value / def-use / must| F0_V25
F0_O7 -->|value / def-use / must| F0_V27
F0_O6 -.->|memory contents / may| F0_O2
F0_V4 -->|value / def-use / must| F0_O6
F0_O8 -.->|memory contents / unknown| F0_O6
F0_V5 -->|value / def-use / must| F0_O7
F0_V6 -->|value / def-use / must| F0_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V6_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: construct_destroy_reuse_image / V25 constant<br/>0x880200:8<br/>0x880200<br/>guard: unknown<br/>certainty: unknown"}}
F0_V25 -.->|incomplete frontier| F0_V6_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V6_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **9**; nodes: **9**; edges: **8**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V6(("construct_destroy_reuse_image / V6 SSA output<br/>u_d50110:8<br/>def O8<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
F0_O10["construct_destroy_reuse_image / O10 CALLIND<br/>ram:0xd50009<br/>inputs u_d50110:8"]
F4_V1(["vehicle_virtual_query / V1 SSA output<br/>u_d51400:8<br/>def O1"])
F4_V2(["vehicle_virtual_query / V2 SSA output<br/>u_d51408:4<br/>def O2"])
F4_V3(["vehicle_virtual_query / V3 SSA output<br/>register:0x0:4<br/>def O3"])
F4_V4(["vehicle_virtual_query / V4 local entry<br/>RCX"])
class F4_V4 entryPoint;
F4_O1["vehicle_virtual_query / O1 INT_ADD<br/>ram:0xd51300<br/>writes u_d51400:8<br/>inputs RCX, 0x20:8"]
F4_O2["vehicle_virtual_query / O2 LOAD<br/>ram:0xd51301<br/>writes u_d51408:4<br/>inputs 0x1:8, u_d51400:8"]
class F4_O2 loadStoreOperation;
F4_O3["vehicle_virtual_query / O3 COPY<br/>ram:0xd51302<br/>writes register:0x0:4<br/>inputs u_d51408:4"]
F0_V6 -->|value / def-use / must| F0_O10
F0_O10 -.->|call input / may / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959177:0| F4_V4
F4_V1 -->|address / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959177:0| F4_O2
F4_V2 -->|value / def-use / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959177:0| F4_O3
F4_V4 -->|value / def-use / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959177:0| F4_O1
F4_O1 -->|value / def-use / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959177:0| F4_V1
F4_O2 -->|value / def-use / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959177:0| F4_V2
F4_O3 -->|value / def-use / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959177:0| F4_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V6_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: vehicle_virtual_query / V3 SSA output<br/>register:0x0:4<br/>def O3<br/>guard: unknown<br/>certainty: unknown"}}
F4_V3 -.->|incomplete frontier| F0_V6_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V6_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: construct_destroy_reuse_image / V10 SSA output / u_d50130:8

#### Backward traversal

Completeness: **partial**; reason: `unknown_memory_effect`; traversed states: **20**; nodes: **20**; edges: **30**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(["construct_destroy_reuse_image / V4 SSA output<br/>u_d50100:8<br/>def O6"])
F0_V5(["construct_destroy_reuse_image / V5 SSA output<br/>u_d50108:8<br/>def O7"])
F0_V6(["construct_destroy_reuse_image / V6 SSA output<br/>u_d50110:8<br/>def O8"])
F0_V8(["construct_destroy_reuse_image / V8 SSA output<br/>u_d50120:8<br/>def O12"])
F0_V9(["construct_destroy_reuse_image / V9 SSA output<br/>u_d50128:8<br/>def O13"])
F0_V10(("construct_destroy_reuse_image / V10 SSA output<br/>u_d50130:8<br/>def O14<br/>[TRAVERSAL ORIGIN]"))
class F0_V10 traversalOrigin;
F0_V22(["construct_destroy_reuse_image / V22 constant<br/>0x1:8<br/>0x1"])
class F0_V22 constantValue;
F0_V23(["construct_destroy_reuse_image / V23 constant<br/>0x840000:8<br/>0x840000"])
class F0_V23 constantValue;
F0_V25(["construct_destroy_reuse_image / V25 constant<br/>0x880200:8<br/>0x880200"])
class F0_V25 constantValue;
F0_V27(["construct_destroy_reuse_image / V27 constant<br/>0x8:8<br/>0x8"])
class F0_V27 constantValue;
F0_V28(["construct_destroy_reuse_image / V28 constant<br/>0x0:8<br/>0x0"])
class F0_V28 constantValue;
F0_O2["construct_destroy_reuse_image / O2 STORE<br/>ram:0xd50001<br/>inputs 0x1:8, 0x840000:8, 0x880200:8"]
class F0_O2 loadStoreOperation;
F0_O6["construct_destroy_reuse_image / O6 LOAD<br/>ram:0xd50005<br/>writes u_d50100:8<br/>inputs 0x1:8, 0x840000:8"]
class F0_O6 loadStoreOperation;
F0_O7["construct_destroy_reuse_image / O7 INT_ADD<br/>ram:0xd50006<br/>writes u_d50108:8<br/>inputs u_d50100:8, 0x8:8"]
F0_O8["construct_destroy_reuse_image / O8 LOAD<br/>ram:0xd50007<br/>writes u_d50110:8<br/>inputs 0x1:8, u_d50108:8"]
class F0_O8 loadStoreOperation;
F0_O10["construct_destroy_reuse_image / O10 CALLIND<br/>ram:0xd50009<br/>inputs u_d50110:8"]
F0_O11["construct_destroy_reuse_image / O11 STORE<br/>ram:0xd5000a<br/>inputs 0x1:8, 0x840000:8, 0x880200:8"]
class F0_O11 loadStoreOperation;
F0_O12["construct_destroy_reuse_image / O12 LOAD<br/>ram:0xd5000b<br/>writes u_d50120:8<br/>inputs 0x1:8, 0x840000:8"]
class F0_O12 loadStoreOperation;
F0_O13["construct_destroy_reuse_image / O13 INT_ADD<br/>ram:0xd5000c<br/>writes u_d50128:8<br/>inputs u_d50120:8, 0x0:8"]
F0_O14["construct_destroy_reuse_image / O14 LOAD<br/>ram:0xd5000d<br/>writes u_d50130:8<br/>inputs 0x1:8, u_d50128:8"]
class F0_O14 loadStoreOperation;
F0_O7 -->|value / def-use / must| F0_V4
F0_O8 -->|address / must| F0_V5
F0_O10 -->|value / def-use / must| F0_V6
F0_O13 -->|value / def-use / must| F0_V8
F0_O14 -->|address / must| F0_V9
F0_O2 -->|value / def-use / must| F0_V22
F0_O6 -->|value / def-use / must| F0_V22
F0_O8 -->|value / def-use / must| F0_V22
F0_O11 -->|value / def-use / must| F0_V22
F0_O12 -->|value / def-use / must| F0_V22
F0_O14 -->|value / def-use / must| F0_V22
F0_O2 -->|address / must| F0_V23
F0_O6 -->|address / must| F0_V23
F0_O11 -->|address / must| F0_V23
F0_O12 -->|address / must| F0_V23
F0_O2 -->|value / def-use / must| F0_V25
F0_O11 -->|value / def-use / must| F0_V25
F0_O7 -->|value / def-use / must| F0_V27
F0_O13 -->|value / def-use / must| F0_V28
F0_O6 -.->|memory contents / may| F0_O2
F0_V4 -->|value / def-use / must| F0_O6
F0_O8 -.->|memory contents / unknown| F0_O6
F0_V5 -->|value / def-use / must| F0_O7
F0_V6 -->|value / def-use / must| F0_O8
F0_O14 -.->|memory contents / unknown| F0_O10
F0_O12 -.->|memory contents / may| F0_O11
F0_V8 -->|value / def-use / must| F0_O12
F0_O14 -.->|memory contents / unknown| F0_O12
F0_V9 -->|value / def-use / must| F0_O13
F0_V10 -->|value / def-use / must| F0_O14
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V10_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_memory_effect<br/>node: construct_destroy_reuse_image / V25 constant<br/>0x880200:8<br/>0x880200<br/>guard: unknown<br/>certainty: unknown"}}
F0_V25 -.->|incomplete frontier| F0_V10_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V10_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **9**; nodes: **9**; edges: **8**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V10(("construct_destroy_reuse_image / V10 SSA output<br/>u_d50130:8<br/>def O14<br/>[TRAVERSAL ORIGIN]"))
class F0_V10 traversalOrigin;
F0_O16["construct_destroy_reuse_image / O16 CALLIND<br/>ram:0xd5000f<br/>inputs u_d50130:8"]
F3_V1(["vehicle_virtual_destructor / V1 SSA output<br/>u_d51300:8<br/>def O1"])
F3_V2(["vehicle_virtual_destructor / V2 SSA output<br/>u_d51308:4<br/>def O2"])
F3_V3(["vehicle_virtual_destructor / V3 SSA output<br/>register:0x0:4<br/>def O3"])
F3_V4(["vehicle_virtual_destructor / V4 local entry<br/>RCX"])
class F3_V4 entryPoint;
F3_O1["vehicle_virtual_destructor / O1 INT_ADD<br/>ram:0xd51200<br/>writes u_d51300:8<br/>inputs RCX, 0x28:8"]
F3_O2["vehicle_virtual_destructor / O2 LOAD<br/>ram:0xd51201<br/>writes u_d51308:4<br/>inputs 0x1:8, u_d51300:8"]
class F3_O2 loadStoreOperation;
F3_O3["vehicle_virtual_destructor / O3 COPY<br/>ram:0xd51202<br/>writes register:0x0:4<br/>inputs u_d51308:4"]
F0_V10 -->|value / def-use / must| F0_O16
F0_O16 -.->|call input / may / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959183:0| F3_V4
F3_V1 -->|address / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959183:0| F3_O2
F3_V2 -->|value / def-use / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959183:0| F3_O3
F3_V4 -->|value / def-use / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959183:0| F3_O1
F3_O1 -->|value / def-use / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959183:0| F3_V1
F3_O2 -->|value / def-use / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959183:0| F3_V2
F3_O3 -->|value / def-use / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959183:0| F3_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V10_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: vehicle_virtual_destructor / V3 SSA output<br/>register:0x0:4<br/>def O3<br/>guard: unknown<br/>certainty: unknown"}}
F3_V3 -.->|incomplete frontier| F0_V10_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V10_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 3: construct_destroy_reuse_image / V14 SSA output / u_d50150:8

#### Backward traversal

Completeness: **partial**; reason: `unknown_memory_effect`; traversed states: **29**; nodes: **29**; edges: **47**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(["construct_destroy_reuse_image / V4 SSA output<br/>u_d50100:8<br/>def O6"])
F0_V5(["construct_destroy_reuse_image / V5 SSA output<br/>u_d50108:8<br/>def O7"])
F0_V6(["construct_destroy_reuse_image / V6 SSA output<br/>u_d50110:8<br/>def O8"])
F0_V8(["construct_destroy_reuse_image / V8 SSA output<br/>u_d50120:8<br/>def O12"])
F0_V9(["construct_destroy_reuse_image / V9 SSA output<br/>u_d50128:8<br/>def O13"])
F0_V10(["construct_destroy_reuse_image / V10 SSA output<br/>u_d50130:8<br/>def O14"])
F0_V12(["construct_destroy_reuse_image / V12 SSA output<br/>u_d50140:8<br/>def O18"])
F0_V13(["construct_destroy_reuse_image / V13 SSA output<br/>u_d50148:8<br/>def O19"])
F0_V14(("construct_destroy_reuse_image / V14 SSA output<br/>u_d50150:8<br/>def O20<br/>[TRAVERSAL ORIGIN]"))
class F0_V14 traversalOrigin;
F0_V22(["construct_destroy_reuse_image / V22 constant<br/>0x1:8<br/>0x1"])
class F0_V22 constantValue;
F0_V23(["construct_destroy_reuse_image / V23 constant<br/>0x840000:8<br/>0x840000"])
class F0_V23 constantValue;
F0_V24(["construct_destroy_reuse_image / V24 constant<br/>0x880100:8<br/>0x880100"])
class F0_V24 constantValue;
F0_V25(["construct_destroy_reuse_image / V25 constant<br/>0x880200:8<br/>0x880200"])
class F0_V25 constantValue;
F0_V27(["construct_destroy_reuse_image / V27 constant<br/>0x8:8<br/>0x8"])
class F0_V27 constantValue;
F0_V28(["construct_destroy_reuse_image / V28 constant<br/>0x0:8<br/>0x0"])
class F0_V28 constantValue;
F0_O2["construct_destroy_reuse_image / O2 STORE<br/>ram:0xd50001<br/>inputs 0x1:8, 0x840000:8, 0x880200:8"]
class F0_O2 loadStoreOperation;
F0_O6["construct_destroy_reuse_image / O6 LOAD<br/>ram:0xd50005<br/>writes u_d50100:8<br/>inputs 0x1:8, 0x840000:8"]
class F0_O6 loadStoreOperation;
F0_O7["construct_destroy_reuse_image / O7 INT_ADD<br/>ram:0xd50006<br/>writes u_d50108:8<br/>inputs u_d50100:8, 0x8:8"]
F0_O8["construct_destroy_reuse_image / O8 LOAD<br/>ram:0xd50007<br/>writes u_d50110:8<br/>inputs 0x1:8, u_d50108:8"]
class F0_O8 loadStoreOperation;
F0_O10["construct_destroy_reuse_image / O10 CALLIND<br/>ram:0xd50009<br/>inputs u_d50110:8"]
F0_O11["construct_destroy_reuse_image / O11 STORE<br/>ram:0xd5000a<br/>inputs 0x1:8, 0x840000:8, 0x880200:8"]
class F0_O11 loadStoreOperation;
F0_O12["construct_destroy_reuse_image / O12 LOAD<br/>ram:0xd5000b<br/>writes u_d50120:8<br/>inputs 0x1:8, 0x840000:8"]
class F0_O12 loadStoreOperation;
F0_O13["construct_destroy_reuse_image / O13 INT_ADD<br/>ram:0xd5000c<br/>writes u_d50128:8<br/>inputs u_d50120:8, 0x0:8"]
F0_O14["construct_destroy_reuse_image / O14 LOAD<br/>ram:0xd5000d<br/>writes u_d50130:8<br/>inputs 0x1:8, u_d50128:8"]
class F0_O14 loadStoreOperation;
F0_O16["construct_destroy_reuse_image / O16 CALLIND<br/>ram:0xd5000f<br/>inputs u_d50130:8"]
F0_O17["construct_destroy_reuse_image / O17 STORE<br/>ram:0xd50010<br/>inputs 0x1:8, 0x840000:8, 0x880100:8"]
class F0_O17 loadStoreOperation;
F0_O18["construct_destroy_reuse_image / O18 LOAD<br/>ram:0xd50011<br/>writes u_d50140:8<br/>inputs 0x1:8, 0x840000:8"]
class F0_O18 loadStoreOperation;
F0_O19["construct_destroy_reuse_image / O19 INT_ADD<br/>ram:0xd50012<br/>writes u_d50148:8<br/>inputs u_d50140:8, 0x0:8"]
F0_O20["construct_destroy_reuse_image / O20 LOAD<br/>ram:0xd50013<br/>writes u_d50150:8<br/>inputs 0x1:8, u_d50148:8"]
class F0_O20 loadStoreOperation;
F0_O7 -->|value / def-use / must| F0_V4
F0_O8 -->|address / must| F0_V5
F0_O10 -->|value / def-use / must| F0_V6
F0_O13 -->|value / def-use / must| F0_V8
F0_O14 -->|address / must| F0_V9
F0_O16 -->|value / def-use / must| F0_V10
F0_O19 -->|value / def-use / must| F0_V12
F0_O20 -->|address / must| F0_V13
F0_O2 -->|value / def-use / must| F0_V22
F0_O6 -->|value / def-use / must| F0_V22
F0_O8 -->|value / def-use / must| F0_V22
F0_O11 -->|value / def-use / must| F0_V22
F0_O12 -->|value / def-use / must| F0_V22
F0_O14 -->|value / def-use / must| F0_V22
F0_O17 -->|value / def-use / must| F0_V22
F0_O18 -->|value / def-use / must| F0_V22
F0_O20 -->|value / def-use / must| F0_V22
F0_O2 -->|address / must| F0_V23
F0_O6 -->|address / must| F0_V23
F0_O11 -->|address / must| F0_V23
F0_O12 -->|address / must| F0_V23
F0_O17 -->|address / must| F0_V23
F0_O18 -->|address / must| F0_V23
F0_O17 -->|value / def-use / must| F0_V24
F0_O2 -->|value / def-use / must| F0_V25
F0_O11 -->|value / def-use / must| F0_V25
F0_O7 -->|value / def-use / must| F0_V27
F0_O13 -->|value / def-use / must| F0_V28
F0_O19 -->|value / def-use / must| F0_V28
F0_O6 -.->|memory contents / may| F0_O2
F0_V4 -->|value / def-use / must| F0_O6
F0_O8 -.->|memory contents / unknown| F0_O6
F0_V5 -->|value / def-use / must| F0_O7
F0_V6 -->|value / def-use / must| F0_O8
F0_O14 -.->|memory contents / unknown| F0_O10
F0_O20 -.->|memory contents / unknown| F0_O10
F0_O12 -.->|memory contents / may| F0_O11
F0_V8 -->|value / def-use / must| F0_O12
F0_O14 -.->|memory contents / unknown| F0_O12
F0_V9 -->|value / def-use / must| F0_O13
F0_V10 -->|value / def-use / must| F0_O14
F0_O20 -.->|memory contents / unknown| F0_O16
F0_O18 -.->|memory contents / may| F0_O17
F0_V12 -->|value / def-use / must| F0_O18
F0_O20 -.->|memory contents / unknown| F0_O18
F0_V13 -->|value / def-use / must| F0_O19
F0_V14 -->|value / def-use / must| F0_O20
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V14_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_memory_effect<br/>node: construct_destroy_reuse_image / V25 constant<br/>0x880200:8<br/>0x880200<br/>guard: unknown<br/>certainty: unknown"}}
F0_V25 -.->|incomplete frontier| F0_V14_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V14_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **9**; nodes: **9**; edges: **8**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V14(("construct_destroy_reuse_image / V14 SSA output<br/>u_d50150:8<br/>def O20<br/>[TRAVERSAL ORIGIN]"))
class F0_V14 traversalOrigin;
F0_O22["construct_destroy_reuse_image / O22 CALLIND<br/>ram:0xd50015<br/>inputs u_d50150:8"]
F2_V1(["entity_virtual_destructor / V1 SSA output<br/>u_d51200:8<br/>def O1"])
F2_V2(["entity_virtual_destructor / V2 SSA output<br/>u_d51208:4<br/>def O2"])
F2_V3(["entity_virtual_destructor / V3 SSA output<br/>register:0x0:4<br/>def O3"])
F2_V4(["entity_virtual_destructor / V4 local entry<br/>RCX"])
class F2_V4 entryPoint;
F2_O1["entity_virtual_destructor / O1 INT_ADD<br/>ram:0xd51100<br/>writes u_d51200:8<br/>inputs RCX, 0x10:8"]
F2_O2["entity_virtual_destructor / O2 LOAD<br/>ram:0xd51101<br/>writes u_d51208:4<br/>inputs 0x1:8, u_d51200:8"]
class F2_O2 loadStoreOperation;
F2_O3["entity_virtual_destructor / O3 COPY<br/>ram:0xd51102<br/>writes register:0x0:4<br/>inputs u_d51208:4"]
F0_V14 -->|value / def-use / must| F0_O22
F0_O22 -.->|call input / may / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959189:0| F2_V4
F2_V1 -->|address / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959189:0| F2_O2
F2_V2 -->|value / def-use / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959189:0| F2_O3
F2_V4 -->|value / def-use / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959189:0| F2_O1
F2_O1 -->|value / def-use / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959189:0| F2_V1
F2_O2 -->|value / def-use / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959189:0| F2_V2
F2_O3 -->|value / def-use / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959189:0| F2_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V14_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: entity_virtual_destructor / V3 SSA output<br/>register:0x0:4<br/>def O3<br/>guard: unknown<br/>certainty: unknown"}}
F2_V3 -.->|incomplete frontier| F0_V14_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V14_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 4: construct_destroy_reuse_image / V20 SSA output / u_d50170:8

#### Backward traversal

Completeness: **partial**; reason: `unknown_memory_effect`; traversed states: **13**; nodes: **13**; edges: **17**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V18(["construct_destroy_reuse_image / V18 SSA output<br/>u_d50160:8<br/>def O27"])
F0_V19(["construct_destroy_reuse_image / V19 SSA output<br/>u_d50168:8<br/>def O28"])
F0_V20(("construct_destroy_reuse_image / V20 SSA output<br/>u_d50170:8<br/>def O29<br/>[TRAVERSAL ORIGIN]"))
class F0_V20 traversalOrigin;
F0_V22(["construct_destroy_reuse_image / V22 constant<br/>0x1:8<br/>0x1"])
class F0_V22 constantValue;
F0_V23(["construct_destroy_reuse_image / V23 constant<br/>0x840000:8<br/>0x840000"])
class F0_V23 constantValue;
F0_V27(["construct_destroy_reuse_image / V27 constant<br/>0x8:8<br/>0x8"])
class F0_V27 constantValue;
F0_V29(["construct_destroy_reuse_image / V29 constant<br/>0xf00000:8<br/>0xf00000"])
class F0_V29 constantValue;
F0_V30(["construct_destroy_reuse_image / V30 constant<br/>0x880300:8<br/>0x880300"])
class F0_V30 constantValue;
F0_O23["construct_destroy_reuse_image / O23 CALL<br/>ram:0xd50016<br/>inputs 0xf00000:8, 0x840000:8"]
F0_O24["construct_destroy_reuse_image / O24 STORE<br/>ram:0xd50017<br/>inputs 0x1:8, 0x840000:8, 0x880300:8"]
class F0_O24 loadStoreOperation;
F0_O27["construct_destroy_reuse_image / O27 LOAD<br/>ram:0xd5001a<br/>writes u_d50160:8<br/>inputs 0x1:8, 0x840000:8"]
class F0_O27 loadStoreOperation;
F0_O28["construct_destroy_reuse_image / O28 INT_ADD<br/>ram:0xd5001b<br/>writes u_d50168:8<br/>inputs u_d50160:8, 0x8:8"]
F0_O29["construct_destroy_reuse_image / O29 LOAD<br/>ram:0xd5001c<br/>writes u_d50170:8<br/>inputs 0x1:8, u_d50168:8"]
class F0_O29 loadStoreOperation;
F0_O28 -->|value / def-use / must| F0_V18
F0_O29 -->|address / must| F0_V19
F0_O24 -->|value / def-use / must| F0_V22
F0_O27 -->|value / def-use / must| F0_V22
F0_O29 -->|value / def-use / must| F0_V22
F0_O23 -->|value / def-use / must| F0_V23
F0_O24 -->|address / must| F0_V23
F0_O27 -->|address / must| F0_V23
F0_O28 -->|value / def-use / must| F0_V27
F0_O23 -->|value / def-use / must| F0_V29
F0_O24 -->|value / def-use / must| F0_V30
F0_O29 -.->|memory contents / unknown| F0_O23
F0_O27 -.->|memory contents / may| F0_O24
F0_V18 -->|value / def-use / must| F0_O27
F0_O29 -.->|memory contents / unknown| F0_O27
F0_V19 -->|value / def-use / must| F0_O28
F0_V20 -->|value / def-use / must| F0_O29
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V20_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_memory_effect<br/>node: construct_destroy_reuse_image / V29 constant<br/>0xf00000:8<br/>0xf00000<br/>guard: unknown<br/>certainty: unknown"}}
F0_V29 -.->|incomplete frontier| F0_V20_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V20_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **9**; nodes: **9**; edges: **8**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V20(("construct_destroy_reuse_image / V20 SSA output<br/>u_d50170:8<br/>def O29<br/>[TRAVERSAL ORIGIN]"))
class F0_V20 traversalOrigin;
F0_O31["construct_destroy_reuse_image / O31 CALLIND<br/>ram:0xd5001e<br/>inputs u_d50170:8"]
F5_V1(["ped_virtual_query / V1 SSA output<br/>u_d51500:8<br/>def O1"])
F5_V2(["ped_virtual_query / V2 SSA output<br/>u_d51508:4<br/>def O2"])
F5_V3(["ped_virtual_query / V3 SSA output<br/>register:0x0:4<br/>def O3"])
F5_V4(["ped_virtual_query / V4 local entry<br/>RCX"])
class F5_V4 entryPoint;
F5_O1["ped_virtual_query / O1 INT_ADD<br/>ram:0xd51400<br/>writes u_d51500:8<br/>inputs RCX, 0x18:8"]
F5_O2["ped_virtual_query / O2 LOAD<br/>ram:0xd51401<br/>writes u_d51508:4<br/>inputs 0x1:8, u_d51500:8"]
class F5_O2 loadStoreOperation;
F5_O3["ped_virtual_query / O3 COPY<br/>ram:0xd51402<br/>writes register:0x0:4<br/>inputs u_d51508:4"]
F0_V20 -->|value / def-use / must| F0_O31
F0_O31 -.->|call input / may / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959198:0| F5_V4
F5_V1 -->|address / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959198:0| F5_O2
F5_V2 -->|value / def-use / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959198:0| F5_O3
F5_V4 -->|value / def-use / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959198:0| F5_O1
F5_O1 -->|value / def-use / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959198:0| F5_V1
F5_O2 -->|value / def-use / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959198:0| F5_V2
F5_O3 -->|value / def-use / must / call chain construct_destroy_reuse_image@ram:13959168/g:1/call:13959198:0| F5_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V20_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: ped_virtual_query / V3 SSA output<br/>register:0x0:4<br/>def O3<br/>guard: unknown<br/>certainty: unknown"}}
F5_V3 -.->|incomplete frontier| F0_V20_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V20_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 5: construct_destroy_reuse_image / V3 SSA output / u_d50308:4

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **9**; nodes: **9**; edges: **9**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["construct_destroy_reuse_image / V1 SSA output<br/>u_d502f0:8<br/>def O3"])
F0_V2(["construct_destroy_reuse_image / V2 SSA output<br/>u_d50300:8<br/>def O4"])
F0_V3(("construct_destroy_reuse_image / V3 SSA output<br/>u_d50308:4<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V22(["construct_destroy_reuse_image / V22 constant<br/>0x1:8<br/>0x1"])
class F0_V22 constantValue;
F0_V23(["construct_destroy_reuse_image / V23 constant<br/>0x840000:8<br/>0x840000"])
class F0_V23 constantValue;
F0_V26(["construct_destroy_reuse_image / V26 constant<br/>0x20:8<br/>0x20"])
class F0_V26 constantValue;
F0_O3["construct_destroy_reuse_image / O3 COPY<br/>ram:0xd50002<br/>writes u_d502f0:8<br/>inputs 0x840000:8"]
F0_O4["construct_destroy_reuse_image / O4 INT_ADD<br/>ram:0xd50003<br/>writes u_d50300:8<br/>inputs u_d502f0:8, 0x20:8"]
F0_O5["construct_destroy_reuse_image / O5 LOAD<br/>ram:0xd50004<br/>writes u_d50308:4<br/>inputs 0x1:8, u_d50300:8"]
class F0_O5 loadStoreOperation;
F0_O4 -->|value / def-use / must| F0_V1
F0_O5 -->|address / must| F0_V2
F0_O5 -->|value / def-use / must| F0_V22
F0_O3 -->|value / def-use / must| F0_V23
F0_O4 -->|value / def-use / must| F0_V26
F0_V1 -->|value / def-use / must| F0_O3
F0_O5 -.->|memory contents / unknown| F0_O3
F0_V2 -->|value / def-use / must| F0_O4
F0_V3 -->|value / def-use / must| F0_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: construct_destroy_reuse_image / V22 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F0_V22 -.->|incomplete frontier| F0_V3_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **1**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("construct_destroy_reuse_image / V3 SSA output<br/>u_d50308:4<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: construct_destroy_reuse_image / V3 SSA output<br/>u_d50308:4<br/>def O5<br/>guard: unknown<br/>certainty: unknown"}}
F0_V3 -.->|incomplete frontier| F0_V3_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 6: construct_destroy_reuse_image / V17 SSA output / u_d50318:4

#### Backward traversal

Completeness: **partial**; reason: `unknown_memory_effect`; traversed states: **13**; nodes: **13**; edges: **15**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["construct_destroy_reuse_image / V1 SSA output<br/>u_d502f0:8<br/>def O3"])
F0_V16(["construct_destroy_reuse_image / V16 SSA output<br/>u_d50310:8<br/>def O25"])
F0_V17(("construct_destroy_reuse_image / V17 SSA output<br/>u_d50318:4<br/>def O26<br/>[TRAVERSAL ORIGIN]"))
class F0_V17 traversalOrigin;
F0_V22(["construct_destroy_reuse_image / V22 constant<br/>0x1:8<br/>0x1"])
class F0_V22 constantValue;
F0_V23(["construct_destroy_reuse_image / V23 constant<br/>0x840000:8<br/>0x840000"])
class F0_V23 constantValue;
F0_V26(["construct_destroy_reuse_image / V26 constant<br/>0x20:8<br/>0x20"])
class F0_V26 constantValue;
F0_V29(["construct_destroy_reuse_image / V29 constant<br/>0xf00000:8<br/>0xf00000"])
class F0_V29 constantValue;
F0_V30(["construct_destroy_reuse_image / V30 constant<br/>0x880300:8<br/>0x880300"])
class F0_V30 constantValue;
F0_O3["construct_destroy_reuse_image / O3 COPY<br/>ram:0xd50002<br/>writes u_d502f0:8<br/>inputs 0x840000:8"]
F0_O23["construct_destroy_reuse_image / O23 CALL<br/>ram:0xd50016<br/>inputs 0xf00000:8, 0x840000:8"]
F0_O24["construct_destroy_reuse_image / O24 STORE<br/>ram:0xd50017<br/>inputs 0x1:8, 0x840000:8, 0x880300:8"]
class F0_O24 loadStoreOperation;
F0_O25["construct_destroy_reuse_image / O25 INT_ADD<br/>ram:0xd50018<br/>writes u_d50310:8<br/>inputs u_d502f0:8, 0x20:8"]
F0_O26["construct_destroy_reuse_image / O26 LOAD<br/>ram:0xd50019<br/>writes u_d50318:4<br/>inputs 0x1:8, u_d50310:8"]
class F0_O26 loadStoreOperation;
F0_O25 -->|value / def-use / must| F0_V1
F0_O26 -->|address / must| F0_V16
F0_O24 -->|value / def-use / must| F0_V22
F0_O26 -->|value / def-use / must| F0_V22
F0_O3 -->|value / def-use / must| F0_V23
F0_O23 -->|value / def-use / must| F0_V23
F0_O24 -->|address / must| F0_V23
F0_O25 -->|value / def-use / must| F0_V26
F0_O23 -->|value / def-use / must| F0_V29
F0_O24 -->|value / def-use / must| F0_V30
F0_V1 -->|value / def-use / must| F0_O3
F0_O26 -.->|memory contents / unknown| F0_O23
F0_O26 -.->|memory contents / may| F0_O24
F0_V16 -->|value / def-use / must| F0_O25
F0_V17 -->|value / def-use / must| F0_O26
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V17_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_memory_effect<br/>node: construct_destroy_reuse_image / V30 constant<br/>0x880300:8<br/>0x880300<br/>guard: unknown<br/>certainty: unknown"}}
F0_V30 -.->|incomplete frontier| F0_V17_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V17_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **1**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V17(("construct_destroy_reuse_image / V17 SSA output<br/>u_d50318:4<br/>def O26<br/>[TRAVERSAL ORIGIN]"))
class F0_V17 traversalOrigin;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V17_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: construct_destroy_reuse_image / V17 SSA output<br/>u_d50318:4<br/>def O26<br/>guard: unknown<br/>certainty: unknown"}}
F0_V17 -.->|incomplete frontier| F0_V17_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V17_FORWARD_FRONTIER_0 traversalFrontier;
```

