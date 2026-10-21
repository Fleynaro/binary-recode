# Global DFG Integration Report: ProgramSemanticModelMegaInterproceduralRecovery

Composed whole-program fixture: two discriminator-based object families and two untagged standalone types, guarded subtype fields, nested object pointers, an affine array, a fifth Win64 stack argument, a packed XMM round trip, exact and adjusted guarded caller relays, and a bounded three-function recursive call component. The source sketches are independent oracles; the analyzer receives only Low P-code, ABI effects, and Graph service inputs.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["psm_shared_object_reader<br/>ram:0x910000"])
CALL_F1(["psm_shared_object_relay<br/>ram:0x91a000"])
CALL_F2(["psm_adjusted_object_relay<br/>ram:0x91b000"])
CALL_F3(["psm_vehicle_guarded_caller<br/>ram:0x911000"])
CALL_F4(["psm_ped_guarded_caller<br/>ram:0x912000"])
CALL_F5(["psm_unknown_guard_caller<br/>ram:0x919000"])
CALL_F6(["psm_vehicle_relay_guarded_caller<br/>ram:0x91c000"])
CALL_F7(["psm_ped_adjusted_relay_caller<br/>ram:0x91d000"])
CALL_F8(["psm_shared_device_reader<br/>ram:0x921000"])
CALL_F9(["psm_weapon_guarded_caller<br/>ram:0x922000"])
CALL_F10(["psm_tool_guarded_caller<br/>ram:0x923000"])
CALL_F11(["psm_standalone_configuration<br/>ram:0x924000"])
CALL_F12(["psm_stack_pointer_callee<br/>ram:0x913000"])
CALL_F13(["psm_stack_pointer_caller<br/>ram:0x914000"])
CALL_F14(["psm_recursive_A<br/>ram:0x915000"])
CALL_F15(["psm_recursive_B<br/>ram:0x916000"])
CALL_F16(["psm_recursive_C<br/>ram:0x917000"])
CALL_F17(["psm_packed_lane_transform<br/>ram:0x918000"])
CALL_F1 -->|O2 at ram:0x91a000 / direct| CALL_F0
CALL_F2 -->|O3 at ram:0x91b000 / direct| CALL_F0
CALL_F3 -->|O6 at ram:0x911002 / direct| CALL_F0
CALL_F4 -->|O6 at ram:0x912002 / direct| CALL_F0
CALL_F5 -->|O2 at ram:0x919000 / direct| CALL_F0
CALL_F6 -->|O6 at ram:0x91c002 / direct| CALL_F1
CALL_F7 -->|O6 at ram:0x91d002 / direct| CALL_F2
CALL_F9 -->|O6 at ram:0x922002 / direct| CALL_F8
CALL_F10 -->|O6 at ram:0x923002 / direct| CALL_F8
CALL_F13 -->|O4 at ram:0x914000 / direct| CALL_F12
CALL_F14 -->|O5 at ram:0x915001 / direct| CALL_F15
CALL_F15 -->|O3 at ram:0x916000 / direct| CALL_F16
CALL_F16 -->|O3 at ram:0x917000 / direct| CALL_F14
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_F4 reportFunction;
class CALL_F5 reportFunction;
class CALL_F6 reportFunction;
class CALL_F7 reportFunction;
class CALL_F8 reportFunction;
class CALL_F9 reportFunction;
class CALL_F10 reportFunction;
class CALL_F11 reportFunction;
class CALL_F12 reportFunction;
class CALL_F13 reportFunction;
class CALL_F14 reportFunction;
class CALL_F15 reportFunction;
class CALL_F16 reportFunction;
class CALL_F17 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-9dad1eba496cd723f02ba9d28f85eea2f5a65d08ca0e994c5138dc229a2a1b54` (epoch 1) pinned to Global DFG target revision 18. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| psm_shared_object_reader | none | no | none |
| psm_shared_object_relay | none | no | none |
| psm_adjusted_object_relay | none | no | none |
| psm_vehicle_guarded_caller | none | no | none |
| psm_ped_guarded_caller | none | no | none |
| psm_unknown_guard_caller | none | no | none |
| psm_vehicle_relay_guarded_caller | none | no | none |
| psm_ped_adjusted_relay_caller | none | no | none |
| psm_shared_device_reader | none | no | none |
| psm_weapon_guarded_caller | none | no | none |
| psm_tool_guarded_caller | none | no | none |
| psm_standalone_configuration | none | no | none |
| psm_stack_pointer_callee | psm-mega-fixture-win64-v1 | yes | none |
| psm_stack_pointer_caller | psm-mega-fixture-win64-v1 | yes | none |
| psm_recursive_A | none | no | none |
| psm_recursive_B | none | no | none |
| psm_recursive_C | none | no | none |
| psm_packed_lane_transform | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| psm_shared_object_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| psm_shared_object_relay | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| psm_adjusted_object_relay | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| psm_vehicle_guarded_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| psm_ped_guarded_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| psm_unknown_guard_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| psm_vehicle_relay_guarded_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| psm_ped_adjusted_relay_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| psm_shared_device_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| psm_weapon_guarded_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| psm_tool_guarded_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| psm_standalone_configuration | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| psm_stack_pointer_callee | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| psm_stack_pointer_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| psm_recursive_A | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| psm_recursive_B | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| psm_recursive_C | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| psm_packed_lane_transform | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| psm_shared_object_reader | ram:0x910000 | 1 | 15 | 25 | 0 | 5 | yes |
| psm_shared_object_relay | ram:0x91a000 | 1 | 3 | 4 | 1 | 0 | yes |
| psm_adjusted_object_relay | ram:0x91b000 | 1 | 4 | 6 | 1 | 0 | yes |
| psm_vehicle_guarded_caller | ram:0x911000 | 3 | 10 | 15 | 1 | 2 | yes |
| psm_ped_guarded_caller | ram:0x912000 | 3 | 10 | 16 | 1 | 2 | yes |
| psm_unknown_guard_caller | ram:0x919000 | 1 | 3 | 4 | 1 | 0 | yes |
| psm_vehicle_relay_guarded_caller | ram:0x91c000 | 3 | 10 | 15 | 1 | 2 | yes |
| psm_ped_adjusted_relay_caller | ram:0x91d000 | 3 | 10 | 16 | 1 | 2 | yes |
| psm_shared_device_reader | ram:0x921000 | 1 | 8 | 13 | 0 | 3 | yes |
| psm_weapon_guarded_caller | ram:0x922000 | 3 | 10 | 15 | 1 | 2 | yes |
| psm_tool_guarded_caller | ram:0x923000 | 3 | 10 | 16 | 1 | 2 | yes |
| psm_standalone_configuration | ram:0x924000 | 1 | 5 | 8 | 0 | 2 | yes |
| psm_stack_pointer_callee | ram:0x913000 | 1 | 6 | 10 | 0 | 2 | yes |
| psm_stack_pointer_caller | ram:0x914000 | 1 | 5 | 8 | 1 | 1 | yes |
| psm_recursive_A | ram:0x915000 | 3 | 8 | 11 | 1 | 1 | yes |
| psm_recursive_B | ram:0x916000 | 1 | 5 | 9 | 1 | 1 | yes |
| psm_recursive_C | ram:0x917000 | 1 | 5 | 9 | 1 | 1 | yes |
| psm_packed_lane_transform | ram:0x918000 | 1 | 9 | 15 | 0 | 2 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| psm_shared_object_relay@ram:9543680/g:2/call:9543680:1 | psm_shared_object_reader | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| psm_shared_object_relay@ram:9543680/g:2/call:9543680:1 | psm_shared_object_reader | `register:0x10:4` | No direct callee LOAD supplied | local entry (`register:0x10:4`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| psm_adjusted_object_relay@ram:9547776/g:3/call:9547776:2 | psm_shared_object_reader | `RCX` | No direct callee LOAD supplied | psm_adjusted_object_relay SSA output V2 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| psm_adjusted_object_relay@ram:9547776/g:3/call:9547776:2 | psm_shared_object_reader | `register:0x10:4` | No direct callee LOAD supplied | local entry (`register:0x10:4`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| psm_vehicle_guarded_caller@ram:9506816/g:4/call:9506818:0 | psm_shared_object_reader | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node when `value:v3[unique:9507080:4] == const:1:4` | No exact caller STORE in query provenance | complete |
| psm_vehicle_guarded_caller@ram:9506816/g:4/call:9506818:0 | psm_shared_object_reader | `register:0x10:4` | No direct callee LOAD supplied | local entry (`register:0x10:4`): ImplicitEntryRef; no persistent local node when `value:v3[unique:9507080:4] == const:1:4` | No exact caller STORE in query provenance | complete |
| psm_ped_guarded_caller@ram:9510912/g:5/call:9510914:0 | psm_shared_object_reader | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node when `value:v3[unique:9511176:4] == const:2:4` | No exact caller STORE in query provenance | complete |
| psm_ped_guarded_caller@ram:9510912/g:5/call:9510914:0 | psm_shared_object_reader | `register:0x10:4` | No direct callee LOAD supplied | local entry (`register:0x10:4`): ImplicitEntryRef; no persistent local node when `value:v3[unique:9511176:4] == const:2:4` | No exact caller STORE in query provenance | complete |
| psm_unknown_guard_caller@ram:9539584/g:6/call:9539584:1 | psm_shared_object_reader | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| psm_unknown_guard_caller@ram:9539584/g:6/call:9539584:1 | psm_shared_object_reader | `register:0x10:4` | No direct callee LOAD supplied | local entry (`register:0x10:4`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| psm_vehicle_relay_guarded_caller@ram:9551872/g:7/call:9551874:0 | psm_shared_object_relay | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node when `value:v3[unique:9552136:4] == const:1:4` | No exact caller STORE in query provenance | complete |
| psm_ped_adjusted_relay_caller@ram:9555968/g:8/call:9555970:0 | psm_adjusted_object_relay | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node when `value:v3[unique:9556232:4] == const:2:4` | No exact caller STORE in query provenance | complete |
| psm_weapon_guarded_caller@ram:9576448/g:10/call:9576450:0 | psm_shared_device_reader | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node when `value:v3[unique:9576712:4] == const:3:4` | No exact caller STORE in query provenance | complete |
| psm_tool_guarded_caller@ram:9580544/g:11/call:9580546:0 | psm_shared_device_reader | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node when `value:v3[unique:9580808:4] == const:4:4` | No exact caller STORE in query provenance | complete |
| psm_stack_pointer_caller@ram:9519104/g:14/call:9519104:3 | psm_stack_pointer_callee | `stack:0x28:8` | M1 / psm_stack_pointer_callee O2 LOAD | psm_stack_pointer_caller SSA output V1 (`u_914108:8`): local SSA value | psm_stack_pointer_caller O3 STORE at [RSP + 0x20] | complete |
| psm_recursive_A@ram:9523200/g:15/call:9523201:0 | psm_recursive_B | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node when `value:v2[unique:9523464:4] != const:0:4` | No exact caller STORE in query provenance | complete |
| psm_recursive_B@ram:9527296/g:16/call:9527296:2 | psm_recursive_C | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| psm_recursive_C@ram:9531392/g:17/call:9531392:2 | psm_recursive_A | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |

## Function psm_shared_object_reader

Entry: ram:0x910000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct MegaNested { unsigned int value_0x20; };
struct MegaEmbedded { unsigned int value_0x08; };
struct MegaEntity { unsigned int kind_0x08; MegaNested *nested_0x10; MegaEmbedded embedded_0x30; unsigned long long direct_0x18; unsigned int samples_0x40[8]; };
struct MegaVehicle : MegaEntity { unsigned long long vehicle_value_0x50; };
struct MegaPed : MegaEntity { unsigned int ped_value_0x58; };
unsigned long long inspect(MegaEntity *p, unsigned int i) {
    return p->direct_0x18 + p->nested_0x10->value_0x20 + p->embedded_0x30.value_0x08 + p->samples_0x40[i];
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x910000 | 0 | INT_ADD | u_910140:8 | RCX, 0x18:8 |
| ram:0x910000 | 1 | LOAD | u_910148:8 | 0x1:8, u_910140:8 |
| ram:0x910000 | 2 | INT_ADD | u_910100:8 | RCX, 0x10:8 |
| ram:0x910000 | 3 | LOAD | u_910108:8 | 0x1:8, u_910100:8 |
| ram:0x910000 | 4 | INT_ADD | u_910110:8 | u_910108:8, 0x20:8 |
| ram:0x910000 | 5 | LOAD | u_910118:4 | 0x1:8, u_910110:8 |
| ram:0x910000 | 6 | INT_ADD | u_910120:8 | RCX, 0x40:8 |
| ram:0x910000 | 7 | INT_MULT | u_910128:8 | register:0x10:4, 0x4:8 |
| ram:0x910000 | 8 | INT_ADD | u_910130:8 | u_910120:8, u_910128:8 |
| ram:0x910000 | 9 | LOAD | u_910138:4 | 0x1:8, u_910130:8 |
| ram:0x910000 | 10 | INT_ADD | u_910150:8 | RCX, 0x30:8 |
| ram:0x910000 | 11 | INT_ADD | u_910158:8 | u_910150:8, 0x8:8 |
| ram:0x910000 | 12 | LOAD | u_910160:4 | 0x1:8, u_910158:8 |
| ram:0x910000 | 13 | COPY | RAX | u_910148:8 |
| ram:0x910000 | 14 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x910000 … ram:0x910000\nops=15"]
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
F0_V6["V6 SSA output\nu_910118:4"]
F0_V10["V10 SSA output\nu_910138:4"]
F0_V13["V13 SSA output\nu_910160:4"]
F0_V14["V14 SSA output\nRAX"]
F0_V15["V15 local entry\nRCX"]
class F0_V15 entryPoint;
F0_V16["V16 constant\n0x18:8\n0x18"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0x1:8\n0x1"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0x10:8\n0x10"]
class F0_V18 constantValue;
F0_V19["V19 constant\n0x20:8\n0x20"]
class F0_V19 constantValue;
F0_V20["V20 constant\n0x40:8\n0x40"]
class F0_V20 constantValue;
F0_V21["V21 local entry\nregister:0x10:4"]
class F0_V21 entryPoint;
F0_V22["V22 constant\n0x4:8\n0x4"]
class F0_V22 constantValue;
F0_V23["V23 constant\n0x30:8\n0x30"]
class F0_V23 constantValue;
F0_V24["V24 constant\n0x8:8\n0x8"]
class F0_V24 constantValue;
F0_V25["V25 constant\n0x0:8\n0x0"]
class F0_V25 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_ADD\nB1"]
F0_O4["O4 LOAD\nB1"]
class F0_O4 loadStoreOperation;
F0_O5["O5 INT_ADD\nB1"]
F0_O6["O6 LOAD\nB1"]
class F0_O6 loadStoreOperation;
F0_O7["O7 INT_ADD\nB1"]
F0_O8["O8 INT_MULT\nB1"]
F0_O9["O9 INT_ADD\nB1"]
F0_O10["O10 LOAD\nB1"]
class F0_O10 loadStoreOperation;
F0_O11["O11 INT_ADD\nB1"]
F0_O12["O12 INT_ADD\nB1"]
F0_O13["O13 LOAD\nB1"]
class F0_O13 loadStoreOperation;
F0_O14["O14 COPY\nB1"]
F0_O15["O15 RETURN\nB1"]
F0_V15 -->|input 0| F0_O1
F0_V16 -->|input 1| F0_O1
F0_V17 -->|input 0| F0_O2
F0_O1 -->|writes u_910140:8 / input 1| F0_O2
F0_V15 -->|input 0| F0_O3
F0_V18 -->|input 1| F0_O3
F0_V17 -->|input 0| F0_O4
F0_O3 -->|writes u_910100:8 / input 1| F0_O4
F0_O4 -->|writes u_910108:8 / input 0| F0_O5
F0_V19 -->|input 1| F0_O5
F0_V17 -->|input 0| F0_O6
F0_O5 -->|writes u_910110:8 / input 1| F0_O6
F0_O6 -->|writes u_910118:4| F0_V6
F0_V15 -->|input 0| F0_O7
F0_V20 -->|input 1| F0_O7
F0_V21 -->|input 0| F0_O8
F0_V22 -->|input 1| F0_O8
F0_O7 -->|writes u_910120:8 / input 0| F0_O9
F0_O8 -->|writes u_910128:8 / input 1| F0_O9
F0_V17 -->|input 0| F0_O10
F0_O9 -->|writes u_910130:8 / input 1| F0_O10
F0_O10 -->|writes u_910138:4| F0_V10
F0_V15 -->|input 0| F0_O11
F0_V23 -->|input 1| F0_O11
F0_O11 -->|writes u_910150:8 / input 0| F0_O12
F0_V24 -->|input 1| F0_O12
F0_V17 -->|input 0| F0_O13
F0_O12 -->|writes u_910158:8 / input 1| F0_O13
F0_O13 -->|writes u_910160:4| F0_V13
F0_O2 -->|writes u_910148:8 / input 0| F0_O14
F0_O14 -->|writes RAX| F0_V14
F0_V25 -->|input 0| F0_O15
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x910000 + 0 | INT_ADD | V15, V16 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x910000 + 1 | LOAD | V17, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x910000 + 2 | INT_ADD | V15, V18 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x910000 + 3 | LOAD | V17, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x910000 + 4 | INT_ADD | V4, V19 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x910000 + 5 | LOAD | V17, V5 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x910000 + 6 | INT_ADD | V15, V20 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x910000 + 7 | INT_MULT | V21, V22 | V8 | true | exact under CFG |
| O9 | B1 | ram:0x910000 + 8 | INT_ADD | V7, V8 | V9 | true | exact under CFG |
| O10 | B1 | ram:0x910000 + 9 | LOAD | V17, V9 | V10 | true | exact under CFG |
| O11 | B1 | ram:0x910000 + 10 | INT_ADD | V15, V23 | V11 | true | exact under CFG |
| O12 | B1 | ram:0x910000 + 11 | INT_ADD | V11, V24 | V12 | true | exact under CFG |
| O13 | B1 | ram:0x910000 + 12 | LOAD | V17, V12 | V13 | true | exact under CFG |
| O14 | B1 | ram:0x910000 + 13 | COPY | V2 | V14 | true | exact under CFG |
| O15 | B1 | ram:0x910000 + 14 | RETURN | V25 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_910140:8 | O1 | — |  | yes |
| V2 | SSA output | u_910148:8 | O2 | — |  | yes |
| V3 | SSA output | u_910100:8 | O3 | — |  | yes |
| V4 | SSA output | u_910108:8 | O4 | — |  | yes |
| V5 | SSA output | u_910110:8 | O5 | — |  | yes |
| V6 | SSA output | u_910118:4 | O6 | — |  | yes |
| V7 | SSA output | u_910120:8 | O7 | — |  | yes |
| V8 | SSA output | u_910128:8 | O8 | — |  | yes |
| V9 | SSA output | u_910130:8 | O9 | — |  | yes |
| V10 | SSA output | u_910138:4 | O10 | — |  | yes |
| V11 | SSA output | u_910150:8 | O11 | — |  | yes |
| V12 | SSA output | u_910158:8 | O12 | — |  | yes |
| V13 | SSA output | u_910160:4 | O13 | — |  | yes |
| V14 | SSA output | RAX | O14 | — |  | yes |
| V15 | local entry | RCX | — | — |  | yes |
| V16 | constant | 0x18:8 | — | 0x18 |  | yes |
| V17 | constant | 0x1:8 | — | 0x1 |  | yes |
| V18 | constant | 0x10:8 | — | 0x10 |  | yes |
| V19 | constant | 0x20:8 | — | 0x20 |  | yes |
| V20 | constant | 0x40:8 | — | 0x40 |  | yes |
| V21 | local entry | register:0x10:4 | — | — |  | yes |
| V22 | constant | 0x4:8 | — | 0x4 |  | yes |
| V23 | constant | 0x30:8 | — | 0x30 |  | yes |
| V24 | constant | 0x8:8 | — | 0x8 |  | yes |
| V25 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V15 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_910140:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V15 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 LOAD input[1] | V3 | u_910100:8 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_ADD input[0] | V4 | u_910108:8 |
| RCX (register offset 0x8, 8 bytes) | O6 LOAD input[1] | V5 | u_910110:8 |
| RCX (register offset 0x8, 8 bytes) | O7 INT_ADD input[0] | V15 | RCX (register offset 0x8, 8 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O8 INT_MULT input[0] | V21 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O9 INT_ADD input[0] | V7 | u_910120:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O9 INT_ADD input[1] | V8 | u_910128:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O10 LOAD input[1] | V9 | u_910130:8 |
| RCX (register offset 0x8, 8 bytes) | O10 LOAD input[1] | V9 | u_910130:8 |
| RCX (register offset 0x8, 8 bytes) | O11 INT_ADD input[0] | V15 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O12 INT_ADD input[0] | V11 | u_910150:8 |
| RCX (register offset 0x8, 8 bytes) | O13 LOAD input[1] | V12 | u_910158:8 |
| RCX (register offset 0x8, 8 bytes) | O14 COPY input[0] | V2 | u_910148:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | must read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |
| M2 | O4 | LOAD | V3 | V4 | 8 | M1 | no |
| M3 | O6 | LOAD | V5 | V6 | 4 | M2 | no |
| M4 | O10 | LOAD | V9 | V10 | 4 | M3 | no |
| M5 | O13 | LOAD | V12 | V13 | 4 | M4 | no |

## Function psm_shared_object_relay

Entry: ram:0x91a000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned long long relay(MegaEntity *p, unsigned int i) {
    return inspect(p, i);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x91a000 | 0 | COPY | u_91a100:8 | RCX |
| ram:0x91a000 | 1 | CALL | — | 0x910000:8 |
| ram:0x91a000 | 2 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x91a000 … ram:0x91a000\nops=3"]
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
F1_V1["V1 SSA output\nu_91a100:8"]
F1_V2["V2 local entry\nRCX"]
class F1_V2 entryPoint;
F1_V3["V3 constant\n0x910000:8\n0x910000"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x0:8\n0x0"]
class F1_V4 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 CALL\nB1"]
F1_O3["O3 RETURN\nB1"]
F1_V2 -->|input 0| F1_O1
F1_O1 -->|writes u_91a100:8| F1_V1
F1_V3 -->|input 0| F1_O2
F1_V4 -->|input 0| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x91a000 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x91a000 + 1 | CALL | V3 | — | true | exact under CFG |
| O3 | B1 | ram:0x91a000 + 2 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_91a100:8 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x910000:8 | — | 0x910000 |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| psm_shared_object_relay@ram:9543680/g:2/call:9543680:1 | 0 | O2 | V3 | 0x910000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function psm_adjusted_object_relay

Entry: ram:0x91b000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned long long adjusted_relay(MegaEntity *p, unsigned int i) {
    return inspect((unsigned char *)p + 0x10, i);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x91b000 | 0 | INT_ADD | u_91b100:8 | RCX, 0x10:8 |
| ram:0x91b000 | 1 | COPY | RCX | u_91b100:8 |
| ram:0x91b000 | 2 | CALL | — | 0x910000:8 |
| ram:0x91b000 | 3 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x91b000 … ram:0x91b000\nops=4"]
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
F2_V2["V2 SSA output\nRCX"]
F2_V3["V3 local entry\nRCX"]
class F2_V3 entryPoint;
F2_V4["V4 constant\n0x10:8\n0x10"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0x910000:8\n0x910000"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x0:8\n0x0"]
class F2_V6 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 COPY\nB1"]
F2_O3["O3 CALL\nB1"]
F2_O4["O4 RETURN\nB1"]
F2_V3 -->|input 0| F2_O1
F2_V4 -->|input 1| F2_O1
F2_O1 -->|writes u_91b100:8 / input 0| F2_O2
F2_O2 -->|writes RCX| F2_V2
F2_V5 -->|input 0| F2_O3
F2_V6 -->|input 0| F2_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x91b000 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x91b000 + 1 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x91b000 + 2 | CALL | V5 | — | true | exact under CFG |
| O4 | B1 | ram:0x91b000 + 3 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_91b100:8 | O1 | — |  | yes |
| V2 | SSA output | RCX | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x10:8 | — | 0x10 |  | yes |
| V5 | constant | 0x910000:8 | — | 0x910000 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 COPY input[0] | V1 | u_91b100:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| psm_adjusted_object_relay@ram:9547776/g:3/call:9547776:2 | 0 | O3 | V5 | 0x910000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function psm_vehicle_guarded_caller

Entry: ram:0x911000; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void vehicle_path(MegaEntity *p, unsigned int i) {
    if (p->kind_0x08 == 1) { inspect(p, i); use(p->vehicle_value_0x50); }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x911000 | 0 | INT_ADD | u_911100:8 | RCX, 0x8:8 |
| ram:0x911000 | 1 | LOAD | u_911108:4 | 0x1:8, u_911100:8 |
| ram:0x911000 | 2 | INT_EQUAL | u_911110:1 | u_911108:4, 0x1:4 |
| ram:0x911000 | 3 | CBRANCH | — | 0x911002:8, u_911110:1 |
| ram:0x911001 | 0 | RETURN | — | 0x0:8 |
| ram:0x911002 | 0 | CALL | — | 0x910000:8 |
| ram:0x911002 | 1 | INT_ADD | u_911118:8 | RCX, 0x50:8 |
| ram:0x911002 | 2 | LOAD | u_911120:8 | 0x1:8, u_911118:8 |
| ram:0x911002 | 3 | INT_ADD | u_911128:8 | u_911120:8, 0x1:8 |
| ram:0x911002 | 4 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0x911000 … ram:0x911000\nops=4"]
F3_B2["B2\nram:0x911001 … ram:0x911001\nops=1"]
F3_B3["B3\nram:0x911002 … ram:0x911002\nops=5"]
F3_ENTRY -->|entry e1| F3_B1
F3_B1 -->|e2 taken / in-slot 0| F3_B3
F3_B1 -->|e3 fallthrough / in-slot 0| F3_B2
class F3_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v3[u_911108:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v3[u_911108:4] != 0x1:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F3_V1["V1 call effect\nRCX"]
F3_V7["V7 SSA output\nu_911128:8"]
F3_V8["V8 local entry\nRCX"]
class F3_V8 entryPoint;
F3_V9["V9 constant\n0x8:8\n0x8"]
class F3_V9 constantValue;
F3_V10["V10 constant\n0x1:8\n0x1"]
class F3_V10 constantValue;
F3_V11["V11 constant\n0x1:4\n0x1"]
class F3_V11 constantValue;
F3_V12["V12 constant\n0x911002:8\n0x911002"]
class F3_V12 constantValue;
F3_V13["V13 constant\n0x0:8\n0x0"]
class F3_V13 constantValue;
F3_V14["V14 constant\n0x910000:8\n0x910000"]
class F3_V14 constantValue;
F3_V15["V15 constant\n0x50:8\n0x50"]
class F3_V15 constantValue;
F3_O1["O1 INT_ADD\nB1"]
F3_O2["O2 LOAD\nB1"]
class F3_O2 loadStoreOperation;
F3_O3["O3 INT_EQUAL\nB1"]
F3_O4["O4 CBRANCH\nB1"]
F3_O5["O5 RETURN\nB2"]
F3_O6["O6 CALL\nB3"]
F3_O7["O7 INT_ADD\nB3"]
F3_O8["O8 LOAD\nB3"]
class F3_O8 loadStoreOperation;
F3_O9["O9 INT_ADD\nB3"]
F3_O10["O10 RETURN\nB3"]
F3_V8 -->|input 0| F3_O1
F3_V9 -->|input 1| F3_O1
F3_V10 -->|input 0| F3_O2
F3_O1 -->|writes u_911100:8 / input 1| F3_O2
F3_O2 -->|writes u_911108:4 / input 0| F3_O3
F3_V11 -->|input 1| F3_O3
F3_V12 -->|input 0| F3_O4
F3_O3 -->|writes u_911110:1 / input 1| F3_O4
F3_V13 -->|input 0| F3_O5
F3_V14 -->|input 0| F3_O6
F3_V1 -->|input 0| F3_O7
F3_V15 -->|input 1| F3_O7
F3_V10 -->|input 0| F3_O8
F3_O7 -->|writes u_911118:8 / input 1| F3_O8
F3_O8 -->|writes u_911120:8 / input 0| F3_O9
F3_V10 -->|input 1| F3_O9
F3_O9 -->|writes u_911128:8| F3_V7
F3_V13 -->|input 0| F3_O10
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x911000 + 0 | INT_ADD | V8, V9 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x911000 + 1 | LOAD | V10, V2 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x911000 + 2 | INT_EQUAL | V3, V11 | V4 | true | exact under CFG |
| O4 | B1 | ram:0x911000 + 3 | CBRANCH | V12, V4 | — | true | exact under CFG |
| O5 | B2 | ram:0x911001 + 0 | RETURN | V13 | — | (true && value:v3[u_911108:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x911002 + 0 | CALL | V14 | — | (true && value:v3[u_911108:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x911002 + 1 | INT_ADD | V1, V15 | V5 | (true && value:v3[u_911108:4] == 0x1:4) | exact under CFG |
| O8 | B3 | ram:0x911002 + 2 | LOAD | V10, V5 | V6 | (true && value:v3[u_911108:4] == 0x1:4) | exact under CFG |
| O9 | B3 | ram:0x911002 + 3 | INT_ADD | V6, V10 | V7 | (true && value:v3[u_911108:4] == 0x1:4) | exact under CFG |
| O10 | B3 | ram:0x911002 + 4 | RETURN | V13 | — | (true && value:v3[u_911108:4] == 0x1:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RCX | O6 | — |  | yes |
| V2 | SSA output | u_911100:8 | O1 | — |  | yes |
| V3 | SSA output | u_911108:4 | O2 | — |  | yes |
| V4 | SSA output | u_911110:1 | O3 | — |  | yes |
| V5 | SSA output | u_911118:8 | O7 | — |  | yes |
| V6 | SSA output | u_911120:8 | O8 | — |  | yes |
| V7 | SSA output | u_911128:8 | O9 | — |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x8:8 | — | 0x8 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x1:4 | — | 0x1 |  | yes |
| V12 | constant | 0x911002:8 | — | 0x911002 |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
| V14 | constant | 0x910000:8 | — | 0x910000 |  | yes |
| V15 | constant | 0x50:8 | — | 0x50 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V2 | u_911100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V3 | u_911108:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V4 | u_911110:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| psm_vehicle_guarded_caller@ram:9506816/g:4/call:9506818:0 | 0 | O6 | V14 | 0x910000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V2 | V3 | 4 | none observed | no |
| M2 | O8 | LOAD | V5 | V6 | 8 | M1 | yes |

## Function psm_ped_guarded_caller

Entry: ram:0x912000; local graph revision: 5; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void pedestrian_path(MegaEntity *p, unsigned int i) {
    if (p->kind_0x08 == 2) { inspect(p, i); use(p->ped_value_0x58); }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x912000 | 0 | INT_ADD | u_912100:8 | RCX, 0x8:8 |
| ram:0x912000 | 1 | LOAD | u_912108:4 | 0x1:8, u_912100:8 |
| ram:0x912000 | 2 | INT_EQUAL | u_912110:1 | u_912108:4, 0x2:4 |
| ram:0x912000 | 3 | CBRANCH | — | 0x912002:8, u_912110:1 |
| ram:0x912001 | 0 | RETURN | — | 0x0:8 |
| ram:0x912002 | 0 | CALL | — | 0x910000:8 |
| ram:0x912002 | 1 | INT_ADD | u_912118:8 | RCX, 0x58:8 |
| ram:0x912002 | 2 | LOAD | u_912120:4 | 0x1:8, u_912118:8 |
| ram:0x912002 | 3 | INT_ADD | u_912128:4 | u_912120:4, 0x1:4 |
| ram:0x912002 | 4 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F4_ENTRY([function entry])
F4_B1["B1\nram:0x912000 … ram:0x912000\nops=4"]
F4_B2["B2\nram:0x912001 … ram:0x912001\nops=1"]
F4_B3["B3\nram:0x912002 … ram:0x912002\nops=5"]
F4_ENTRY -->|entry e1| F4_B1
F4_B1 -->|e2 taken / in-slot 0| F4_B3
F4_B1 -->|e3 fallthrough / in-slot 0| F4_B2
class F4_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v3[u_912108:4] == 0x2:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v3[u_912108:4] != 0x2:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F4_V1["V1 call effect\nRCX"]
F4_V7["V7 SSA output\nu_912128:4"]
F4_V8["V8 local entry\nRCX"]
class F4_V8 entryPoint;
F4_V9["V9 constant\n0x8:8\n0x8"]
class F4_V9 constantValue;
F4_V10["V10 constant\n0x1:8\n0x1"]
class F4_V10 constantValue;
F4_V11["V11 constant\n0x2:4\n0x2"]
class F4_V11 constantValue;
F4_V12["V12 constant\n0x912002:8\n0x912002"]
class F4_V12 constantValue;
F4_V13["V13 constant\n0x0:8\n0x0"]
class F4_V13 constantValue;
F4_V14["V14 constant\n0x910000:8\n0x910000"]
class F4_V14 constantValue;
F4_V15["V15 constant\n0x58:8\n0x58"]
class F4_V15 constantValue;
F4_V16["V16 constant\n0x1:4\n0x1"]
class F4_V16 constantValue;
F4_O1["O1 INT_ADD\nB1"]
F4_O2["O2 LOAD\nB1"]
class F4_O2 loadStoreOperation;
F4_O3["O3 INT_EQUAL\nB1"]
F4_O4["O4 CBRANCH\nB1"]
F4_O5["O5 RETURN\nB2"]
F4_O6["O6 CALL\nB3"]
F4_O7["O7 INT_ADD\nB3"]
F4_O8["O8 LOAD\nB3"]
class F4_O8 loadStoreOperation;
F4_O9["O9 INT_ADD\nB3"]
F4_O10["O10 RETURN\nB3"]
F4_V8 -->|input 0| F4_O1
F4_V9 -->|input 1| F4_O1
F4_V10 -->|input 0| F4_O2
F4_O1 -->|writes u_912100:8 / input 1| F4_O2
F4_O2 -->|writes u_912108:4 / input 0| F4_O3
F4_V11 -->|input 1| F4_O3
F4_V12 -->|input 0| F4_O4
F4_O3 -->|writes u_912110:1 / input 1| F4_O4
F4_V13 -->|input 0| F4_O5
F4_V14 -->|input 0| F4_O6
F4_V1 -->|input 0| F4_O7
F4_V15 -->|input 1| F4_O7
F4_V10 -->|input 0| F4_O8
F4_O7 -->|writes u_912118:8 / input 1| F4_O8
F4_O8 -->|writes u_912120:4 / input 0| F4_O9
F4_V16 -->|input 1| F4_O9
F4_O9 -->|writes u_912128:4| F4_V7
F4_V13 -->|input 0| F4_O10
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x912000 + 0 | INT_ADD | V8, V9 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x912000 + 1 | LOAD | V10, V2 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x912000 + 2 | INT_EQUAL | V3, V11 | V4 | true | exact under CFG |
| O4 | B1 | ram:0x912000 + 3 | CBRANCH | V12, V4 | — | true | exact under CFG |
| O5 | B2 | ram:0x912001 + 0 | RETURN | V13 | — | (true && value:v3[u_912108:4] != 0x2:4) | exact under CFG |
| O6 | B3 | ram:0x912002 + 0 | CALL | V14 | — | (true && value:v3[u_912108:4] == 0x2:4) | exact under CFG |
| O7 | B3 | ram:0x912002 + 1 | INT_ADD | V1, V15 | V5 | (true && value:v3[u_912108:4] == 0x2:4) | exact under CFG |
| O8 | B3 | ram:0x912002 + 2 | LOAD | V10, V5 | V6 | (true && value:v3[u_912108:4] == 0x2:4) | exact under CFG |
| O9 | B3 | ram:0x912002 + 3 | INT_ADD | V6, V16 | V7 | (true && value:v3[u_912108:4] == 0x2:4) | exact under CFG |
| O10 | B3 | ram:0x912002 + 4 | RETURN | V13 | — | (true && value:v3[u_912108:4] == 0x2:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RCX | O6 | — |  | yes |
| V2 | SSA output | u_912100:8 | O1 | — |  | yes |
| V3 | SSA output | u_912108:4 | O2 | — |  | yes |
| V4 | SSA output | u_912110:1 | O3 | — |  | yes |
| V5 | SSA output | u_912118:8 | O7 | — |  | yes |
| V6 | SSA output | u_912120:4 | O8 | — |  | yes |
| V7 | SSA output | u_912128:4 | O9 | — |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x8:8 | — | 0x8 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x2:4 | — | 0x2 |  | yes |
| V12 | constant | 0x912002:8 | — | 0x912002 |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
| V14 | constant | 0x910000:8 | — | 0x910000 |  | yes |
| V15 | constant | 0x58:8 | — | 0x58 |  | yes |
| V16 | constant | 0x1:4 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V2 | u_912100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V3 | u_912108:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V4 | u_912110:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| psm_ped_guarded_caller@ram:9510912/g:5/call:9510914:0 | 0 | O6 | V14 | 0x910000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V2 | V3 | 4 | none observed | no |
| M2 | O8 | LOAD | V5 | V6 | 4 | M1 | yes |

## Function psm_unknown_guard_caller

Entry: ram:0x919000; local graph revision: 6; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void unrefined_path(MegaEntity *p, unsigned int i) {
    inspect(p, i); // No discriminator is established at this callsite.
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x919000 | 0 | COPY | u_919100:8 | RCX |
| ram:0x919000 | 1 | CALL | — | 0x910000:8 |
| ram:0x919000 | 2 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F5_ENTRY([function entry])
F5_B1["B1\nram:0x919000 … ram:0x919000\nops=3"]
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
F5_V1["V1 SSA output\nu_919100:8"]
F5_V2["V2 local entry\nRCX"]
class F5_V2 entryPoint;
F5_V3["V3 constant\n0x910000:8\n0x910000"]
class F5_V3 constantValue;
F5_V4["V4 constant\n0x0:8\n0x0"]
class F5_V4 constantValue;
F5_O1["O1 COPY\nB1"]
F5_O2["O2 CALL\nB1"]
F5_O3["O3 RETURN\nB1"]
F5_V2 -->|input 0| F5_O1
F5_O1 -->|writes u_919100:8| F5_V1
F5_V3 -->|input 0| F5_O2
F5_V4 -->|input 0| F5_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x919000 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x919000 + 1 | CALL | V3 | — | true | exact under CFG |
| O3 | B1 | ram:0x919000 + 2 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_919100:8 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x910000:8 | — | 0x910000 |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| psm_unknown_guard_caller@ram:9539584/g:6/call:9539584:1 | 0 | O2 | V3 | 0x910000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function psm_vehicle_relay_guarded_caller

Entry: ram:0x91c000; local graph revision: 7; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void vehicle_relay_path(MegaEntity *p, unsigned int i) {
    if (p->kind_0x08 == 1) { relay(p, i); use(p->vehicle_value_0x50); }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x91c000 | 0 | INT_ADD | u_91c100:8 | RCX, 0x8:8 |
| ram:0x91c000 | 1 | LOAD | u_91c108:4 | 0x1:8, u_91c100:8 |
| ram:0x91c000 | 2 | INT_EQUAL | u_91c110:1 | u_91c108:4, 0x1:4 |
| ram:0x91c000 | 3 | CBRANCH | — | 0x91c002:8, u_91c110:1 |
| ram:0x91c001 | 0 | RETURN | — | 0x0:8 |
| ram:0x91c002 | 0 | CALL | — | 0x91a000:8 |
| ram:0x91c002 | 1 | INT_ADD | u_91c118:8 | RCX, 0x50:8 |
| ram:0x91c002 | 2 | LOAD | u_91c120:8 | 0x1:8, u_91c118:8 |
| ram:0x91c002 | 3 | INT_ADD | u_91c128:8 | u_91c120:8, 0x1:8 |
| ram:0x91c002 | 4 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F6_ENTRY([function entry])
F6_B1["B1\nram:0x91c000 … ram:0x91c000\nops=4"]
F6_B2["B2\nram:0x91c001 … ram:0x91c001\nops=1"]
F6_B3["B3\nram:0x91c002 … ram:0x91c002\nops=5"]
F6_ENTRY -->|entry e1| F6_B1
F6_B1 -->|e2 taken / in-slot 0| F6_B3
F6_B1 -->|e3 fallthrough / in-slot 0| F6_B2
class F6_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v3[u_91c108:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v3[u_91c108:4] != 0x1:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F6_V1["V1 call effect\nRCX"]
F6_V7["V7 SSA output\nu_91c128:8"]
F6_V8["V8 local entry\nRCX"]
class F6_V8 entryPoint;
F6_V9["V9 constant\n0x8:8\n0x8"]
class F6_V9 constantValue;
F6_V10["V10 constant\n0x1:8\n0x1"]
class F6_V10 constantValue;
F6_V11["V11 constant\n0x1:4\n0x1"]
class F6_V11 constantValue;
F6_V12["V12 constant\n0x91c002:8\n0x91c002"]
class F6_V12 constantValue;
F6_V13["V13 constant\n0x0:8\n0x0"]
class F6_V13 constantValue;
F6_V14["V14 constant\n0x91a000:8\n0x91a000"]
class F6_V14 constantValue;
F6_V15["V15 constant\n0x50:8\n0x50"]
class F6_V15 constantValue;
F6_O1["O1 INT_ADD\nB1"]
F6_O2["O2 LOAD\nB1"]
class F6_O2 loadStoreOperation;
F6_O3["O3 INT_EQUAL\nB1"]
F6_O4["O4 CBRANCH\nB1"]
F6_O5["O5 RETURN\nB2"]
F6_O6["O6 CALL\nB3"]
F6_O7["O7 INT_ADD\nB3"]
F6_O8["O8 LOAD\nB3"]
class F6_O8 loadStoreOperation;
F6_O9["O9 INT_ADD\nB3"]
F6_O10["O10 RETURN\nB3"]
F6_V8 -->|input 0| F6_O1
F6_V9 -->|input 1| F6_O1
F6_V10 -->|input 0| F6_O2
F6_O1 -->|writes u_91c100:8 / input 1| F6_O2
F6_O2 -->|writes u_91c108:4 / input 0| F6_O3
F6_V11 -->|input 1| F6_O3
F6_V12 -->|input 0| F6_O4
F6_O3 -->|writes u_91c110:1 / input 1| F6_O4
F6_V13 -->|input 0| F6_O5
F6_V14 -->|input 0| F6_O6
F6_V1 -->|input 0| F6_O7
F6_V15 -->|input 1| F6_O7
F6_V10 -->|input 0| F6_O8
F6_O7 -->|writes u_91c118:8 / input 1| F6_O8
F6_O8 -->|writes u_91c120:8 / input 0| F6_O9
F6_V10 -->|input 1| F6_O9
F6_O9 -->|writes u_91c128:8| F6_V7
F6_V13 -->|input 0| F6_O10
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x91c000 + 0 | INT_ADD | V8, V9 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x91c000 + 1 | LOAD | V10, V2 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x91c000 + 2 | INT_EQUAL | V3, V11 | V4 | true | exact under CFG |
| O4 | B1 | ram:0x91c000 + 3 | CBRANCH | V12, V4 | — | true | exact under CFG |
| O5 | B2 | ram:0x91c001 + 0 | RETURN | V13 | — | (true && value:v3[u_91c108:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x91c002 + 0 | CALL | V14 | — | (true && value:v3[u_91c108:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x91c002 + 1 | INT_ADD | V1, V15 | V5 | (true && value:v3[u_91c108:4] == 0x1:4) | exact under CFG |
| O8 | B3 | ram:0x91c002 + 2 | LOAD | V10, V5 | V6 | (true && value:v3[u_91c108:4] == 0x1:4) | exact under CFG |
| O9 | B3 | ram:0x91c002 + 3 | INT_ADD | V6, V10 | V7 | (true && value:v3[u_91c108:4] == 0x1:4) | exact under CFG |
| O10 | B3 | ram:0x91c002 + 4 | RETURN | V13 | — | (true && value:v3[u_91c108:4] == 0x1:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RCX | O6 | — |  | yes |
| V2 | SSA output | u_91c100:8 | O1 | — |  | yes |
| V3 | SSA output | u_91c108:4 | O2 | — |  | yes |
| V4 | SSA output | u_91c110:1 | O3 | — |  | yes |
| V5 | SSA output | u_91c118:8 | O7 | — |  | yes |
| V6 | SSA output | u_91c120:8 | O8 | — |  | yes |
| V7 | SSA output | u_91c128:8 | O9 | — |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x8:8 | — | 0x8 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x1:4 | — | 0x1 |  | yes |
| V12 | constant | 0x91c002:8 | — | 0x91c002 |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
| V14 | constant | 0x91a000:8 | — | 0x91a000 |  | yes |
| V15 | constant | 0x50:8 | — | 0x50 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V2 | u_91c100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V3 | u_91c108:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V4 | u_91c110:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| psm_vehicle_relay_guarded_caller@ram:9551872/g:7/call:9551874:0 | 0 | O6 | V14 | 0x91a000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V2 | V3 | 4 | none observed | no |
| M2 | O8 | LOAD | V5 | V6 | 8 | M1 | yes |

## Function psm_ped_adjusted_relay_caller

Entry: ram:0x91d000; local graph revision: 8; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void adjusted_ped_path(MegaEntity *p, unsigned int i) {
    if (p->kind_0x08 == 2) { adjusted_relay(p, i); use(p->ped_value_0x58); }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x91d000 | 0 | INT_ADD | u_91d100:8 | RCX, 0x8:8 |
| ram:0x91d000 | 1 | LOAD | u_91d108:4 | 0x1:8, u_91d100:8 |
| ram:0x91d000 | 2 | INT_EQUAL | u_91d110:1 | u_91d108:4, 0x2:4 |
| ram:0x91d000 | 3 | CBRANCH | — | 0x91d002:8, u_91d110:1 |
| ram:0x91d001 | 0 | RETURN | — | 0x0:8 |
| ram:0x91d002 | 0 | CALL | — | 0x91b000:8 |
| ram:0x91d002 | 1 | INT_ADD | u_91d118:8 | RCX, 0x58:8 |
| ram:0x91d002 | 2 | LOAD | u_91d120:4 | 0x1:8, u_91d118:8 |
| ram:0x91d002 | 3 | INT_ADD | u_91d128:4 | u_91d120:4, 0x1:4 |
| ram:0x91d002 | 4 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F7_ENTRY([function entry])
F7_B1["B1\nram:0x91d000 … ram:0x91d000\nops=4"]
F7_B2["B2\nram:0x91d001 … ram:0x91d001\nops=1"]
F7_B3["B3\nram:0x91d002 … ram:0x91d002\nops=5"]
F7_ENTRY -->|entry e1| F7_B1
F7_B1 -->|e2 taken / in-slot 0| F7_B3
F7_B1 -->|e3 fallthrough / in-slot 0| F7_B2
class F7_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v3[u_91d108:4] == 0x2:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v3[u_91d108:4] != 0x2:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F7_V1["V1 call effect\nRCX"]
F7_V7["V7 SSA output\nu_91d128:4"]
F7_V8["V8 local entry\nRCX"]
class F7_V8 entryPoint;
F7_V9["V9 constant\n0x8:8\n0x8"]
class F7_V9 constantValue;
F7_V10["V10 constant\n0x1:8\n0x1"]
class F7_V10 constantValue;
F7_V11["V11 constant\n0x2:4\n0x2"]
class F7_V11 constantValue;
F7_V12["V12 constant\n0x91d002:8\n0x91d002"]
class F7_V12 constantValue;
F7_V13["V13 constant\n0x0:8\n0x0"]
class F7_V13 constantValue;
F7_V14["V14 constant\n0x91b000:8\n0x91b000"]
class F7_V14 constantValue;
F7_V15["V15 constant\n0x58:8\n0x58"]
class F7_V15 constantValue;
F7_V16["V16 constant\n0x1:4\n0x1"]
class F7_V16 constantValue;
F7_O1["O1 INT_ADD\nB1"]
F7_O2["O2 LOAD\nB1"]
class F7_O2 loadStoreOperation;
F7_O3["O3 INT_EQUAL\nB1"]
F7_O4["O4 CBRANCH\nB1"]
F7_O5["O5 RETURN\nB2"]
F7_O6["O6 CALL\nB3"]
F7_O7["O7 INT_ADD\nB3"]
F7_O8["O8 LOAD\nB3"]
class F7_O8 loadStoreOperation;
F7_O9["O9 INT_ADD\nB3"]
F7_O10["O10 RETURN\nB3"]
F7_V8 -->|input 0| F7_O1
F7_V9 -->|input 1| F7_O1
F7_V10 -->|input 0| F7_O2
F7_O1 -->|writes u_91d100:8 / input 1| F7_O2
F7_O2 -->|writes u_91d108:4 / input 0| F7_O3
F7_V11 -->|input 1| F7_O3
F7_V12 -->|input 0| F7_O4
F7_O3 -->|writes u_91d110:1 / input 1| F7_O4
F7_V13 -->|input 0| F7_O5
F7_V14 -->|input 0| F7_O6
F7_V1 -->|input 0| F7_O7
F7_V15 -->|input 1| F7_O7
F7_V10 -->|input 0| F7_O8
F7_O7 -->|writes u_91d118:8 / input 1| F7_O8
F7_O8 -->|writes u_91d120:4 / input 0| F7_O9
F7_V16 -->|input 1| F7_O9
F7_O9 -->|writes u_91d128:4| F7_V7
F7_V13 -->|input 0| F7_O10
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x91d000 + 0 | INT_ADD | V8, V9 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x91d000 + 1 | LOAD | V10, V2 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x91d000 + 2 | INT_EQUAL | V3, V11 | V4 | true | exact under CFG |
| O4 | B1 | ram:0x91d000 + 3 | CBRANCH | V12, V4 | — | true | exact under CFG |
| O5 | B2 | ram:0x91d001 + 0 | RETURN | V13 | — | (true && value:v3[u_91d108:4] != 0x2:4) | exact under CFG |
| O6 | B3 | ram:0x91d002 + 0 | CALL | V14 | — | (true && value:v3[u_91d108:4] == 0x2:4) | exact under CFG |
| O7 | B3 | ram:0x91d002 + 1 | INT_ADD | V1, V15 | V5 | (true && value:v3[u_91d108:4] == 0x2:4) | exact under CFG |
| O8 | B3 | ram:0x91d002 + 2 | LOAD | V10, V5 | V6 | (true && value:v3[u_91d108:4] == 0x2:4) | exact under CFG |
| O9 | B3 | ram:0x91d002 + 3 | INT_ADD | V6, V16 | V7 | (true && value:v3[u_91d108:4] == 0x2:4) | exact under CFG |
| O10 | B3 | ram:0x91d002 + 4 | RETURN | V13 | — | (true && value:v3[u_91d108:4] == 0x2:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RCX | O6 | — |  | yes |
| V2 | SSA output | u_91d100:8 | O1 | — |  | yes |
| V3 | SSA output | u_91d108:4 | O2 | — |  | yes |
| V4 | SSA output | u_91d110:1 | O3 | — |  | yes |
| V5 | SSA output | u_91d118:8 | O7 | — |  | yes |
| V6 | SSA output | u_91d120:4 | O8 | — |  | yes |
| V7 | SSA output | u_91d128:4 | O9 | — |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x8:8 | — | 0x8 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x2:4 | — | 0x2 |  | yes |
| V12 | constant | 0x91d002:8 | — | 0x91d002 |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
| V14 | constant | 0x91b000:8 | — | 0x91b000 |  | yes |
| V15 | constant | 0x58:8 | — | 0x58 |  | yes |
| V16 | constant | 0x1:4 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V2 | u_91d100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V3 | u_91d108:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V4 | u_91d110:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| psm_ped_adjusted_relay_caller@ram:9555968/g:8/call:9555970:0 | 0 | O6 | V14 | 0x91b000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V2 | V3 | 4 | none observed | no |
| M2 | O8 | LOAD | V5 | V6 | 4 | M1 | yes |

## Function psm_shared_device_reader

Entry: ram:0x921000; local graph revision: 9; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct MegaNested { unsigned int value_0x20; };
struct MegaDevice { unsigned int type_0x08; unsigned int reserved_0c; MegaNested *nested_0x10; unsigned long long common_value_0x18; };
struct MegaWeapon : MegaDevice { unsigned long long ammo_0x20; };
struct MegaTool : MegaDevice { float charge_0x24; };
unsigned long long inspect_device(MegaDevice *p) { return p->common_value_0x18; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x921000 | 0 | INT_ADD | u_921100:8 | RCX, 0x10:8 |
| ram:0x921000 | 1 | LOAD | u_921108:8 | 0x1:8, u_921100:8 |
| ram:0x921000 | 2 | INT_ADD | u_921110:8 | u_921108:8, 0x20:8 |
| ram:0x921000 | 3 | LOAD | u_921118:4 | 0x1:8, u_921110:8 |
| ram:0x921000 | 4 | INT_ADD | u_921120:8 | RCX, 0x18:8 |
| ram:0x921000 | 5 | LOAD | u_921128:8 | 0x1:8, u_921120:8 |
| ram:0x921000 | 6 | COPY | RAX | u_921128:8 |
| ram:0x921000 | 7 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F8_ENTRY([function entry])
F8_B1["B1\nram:0x921000 … ram:0x921000\nops=8"]
F8_ENTRY -->|entry e1| F8_B1
class F8_ENTRY entryPoint;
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
F8_V4["V4 SSA output\nu_921118:4"]
F8_V7["V7 SSA output\nRAX"]
F8_V8["V8 local entry\nRCX"]
class F8_V8 entryPoint;
F8_V9["V9 constant\n0x10:8\n0x10"]
class F8_V9 constantValue;
F8_V10["V10 constant\n0x1:8\n0x1"]
class F8_V10 constantValue;
F8_V11["V11 constant\n0x20:8\n0x20"]
class F8_V11 constantValue;
F8_V12["V12 constant\n0x18:8\n0x18"]
class F8_V12 constantValue;
F8_V13["V13 constant\n0x0:8\n0x0"]
class F8_V13 constantValue;
F8_O1["O1 INT_ADD\nB1"]
F8_O2["O2 LOAD\nB1"]
class F8_O2 loadStoreOperation;
F8_O3["O3 INT_ADD\nB1"]
F8_O4["O4 LOAD\nB1"]
class F8_O4 loadStoreOperation;
F8_O5["O5 INT_ADD\nB1"]
F8_O6["O6 LOAD\nB1"]
class F8_O6 loadStoreOperation;
F8_O7["O7 COPY\nB1"]
F8_O8["O8 RETURN\nB1"]
F8_V8 -->|input 0| F8_O1
F8_V9 -->|input 1| F8_O1
F8_V10 -->|input 0| F8_O2
F8_O1 -->|writes u_921100:8 / input 1| F8_O2
F8_O2 -->|writes u_921108:8 / input 0| F8_O3
F8_V11 -->|input 1| F8_O3
F8_V10 -->|input 0| F8_O4
F8_O3 -->|writes u_921110:8 / input 1| F8_O4
F8_O4 -->|writes u_921118:4| F8_V4
F8_V8 -->|input 0| F8_O5
F8_V12 -->|input 1| F8_O5
F8_V10 -->|input 0| F8_O6
F8_O5 -->|writes u_921120:8 / input 1| F8_O6
F8_O6 -->|writes u_921128:8 / input 0| F8_O7
F8_O7 -->|writes RAX| F8_V7
F8_V13 -->|input 0| F8_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x921000 + 0 | INT_ADD | V8, V9 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x921000 + 1 | LOAD | V10, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x921000 + 2 | INT_ADD | V2, V11 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x921000 + 3 | LOAD | V10, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x921000 + 4 | INT_ADD | V8, V12 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x921000 + 5 | LOAD | V10, V5 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x921000 + 6 | COPY | V6 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x921000 + 7 | RETURN | V13 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_921100:8 | O1 | — |  | yes |
| V2 | SSA output | u_921108:8 | O2 | — |  | yes |
| V3 | SSA output | u_921110:8 | O3 | — |  | yes |
| V4 | SSA output | u_921118:4 | O4 | — |  | yes |
| V5 | SSA output | u_921120:8 | O5 | — |  | yes |
| V6 | SSA output | u_921128:8 | O6 | — |  | yes |
| V7 | SSA output | RAX | O7 | — |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x10:8 | — | 0x10 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x20:8 | — | 0x20 |  | yes |
| V12 | constant | 0x18:8 | — | 0x18 |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_921100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V2 | u_921108:8 |
| RCX (register offset 0x8, 8 bytes) | O4 LOAD input[1] | V3 | u_921110:8 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O6 LOAD input[1] | V5 | u_921120:8 |
| RCX (register offset 0x8, 8 bytes) | O7 COPY input[0] | V6 | u_921128:8 |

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
| M2 | O4 | LOAD | V3 | V4 | 4 | M1 | no |
| M3 | O6 | LOAD | V5 | V6 | 8 | M2 | no |

## Function psm_weapon_guarded_caller

Entry: ram:0x922000; local graph revision: 10; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void weapon_path(MegaDevice *p) {
    if (p->type_0x08 == 3) { inspect_device(p); use(p->ammo_0x20); }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x922000 | 0 | INT_ADD | u_922100:8 | RCX, 0x8:8 |
| ram:0x922000 | 1 | LOAD | u_922108:4 | 0x1:8, u_922100:8 |
| ram:0x922000 | 2 | INT_EQUAL | u_922110:1 | u_922108:4, 0x3:4 |
| ram:0x922000 | 3 | CBRANCH | — | 0x922002:8, u_922110:1 |
| ram:0x922001 | 0 | RETURN | — | 0x0:8 |
| ram:0x922002 | 0 | CALL | — | 0x921000:8 |
| ram:0x922002 | 1 | INT_ADD | u_922118:8 | RCX, 0x20:8 |
| ram:0x922002 | 2 | LOAD | u_922120:8 | 0x1:8, u_922118:8 |
| ram:0x922002 | 3 | INT_ADD | u_922128:8 | u_922120:8, 0x1:8 |
| ram:0x922002 | 4 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F9_ENTRY([function entry])
F9_B1["B1\nram:0x922000 … ram:0x922000\nops=4"]
F9_B2["B2\nram:0x922001 … ram:0x922001\nops=1"]
F9_B3["B3\nram:0x922002 … ram:0x922002\nops=5"]
F9_ENTRY -->|entry e1| F9_B1
F9_B1 -->|e2 taken / in-slot 0| F9_B3
F9_B1 -->|e3 fallthrough / in-slot 0| F9_B2
class F9_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v3[u_922108:4] == 0x3:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v3[u_922108:4] != 0x3:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F9_V1["V1 call effect\nRCX"]
F9_V7["V7 SSA output\nu_922128:8"]
F9_V8["V8 local entry\nRCX"]
class F9_V8 entryPoint;
F9_V9["V9 constant\n0x8:8\n0x8"]
class F9_V9 constantValue;
F9_V10["V10 constant\n0x1:8\n0x1"]
class F9_V10 constantValue;
F9_V11["V11 constant\n0x3:4\n0x3"]
class F9_V11 constantValue;
F9_V12["V12 constant\n0x922002:8\n0x922002"]
class F9_V12 constantValue;
F9_V13["V13 constant\n0x0:8\n0x0"]
class F9_V13 constantValue;
F9_V14["V14 constant\n0x921000:8\n0x921000"]
class F9_V14 constantValue;
F9_V15["V15 constant\n0x20:8\n0x20"]
class F9_V15 constantValue;
F9_O1["O1 INT_ADD\nB1"]
F9_O2["O2 LOAD\nB1"]
class F9_O2 loadStoreOperation;
F9_O3["O3 INT_EQUAL\nB1"]
F9_O4["O4 CBRANCH\nB1"]
F9_O5["O5 RETURN\nB2"]
F9_O6["O6 CALL\nB3"]
F9_O7["O7 INT_ADD\nB3"]
F9_O8["O8 LOAD\nB3"]
class F9_O8 loadStoreOperation;
F9_O9["O9 INT_ADD\nB3"]
F9_O10["O10 RETURN\nB3"]
F9_V8 -->|input 0| F9_O1
F9_V9 -->|input 1| F9_O1
F9_V10 -->|input 0| F9_O2
F9_O1 -->|writes u_922100:8 / input 1| F9_O2
F9_O2 -->|writes u_922108:4 / input 0| F9_O3
F9_V11 -->|input 1| F9_O3
F9_V12 -->|input 0| F9_O4
F9_O3 -->|writes u_922110:1 / input 1| F9_O4
F9_V13 -->|input 0| F9_O5
F9_V14 -->|input 0| F9_O6
F9_V1 -->|input 0| F9_O7
F9_V15 -->|input 1| F9_O7
F9_V10 -->|input 0| F9_O8
F9_O7 -->|writes u_922118:8 / input 1| F9_O8
F9_O8 -->|writes u_922120:8 / input 0| F9_O9
F9_V10 -->|input 1| F9_O9
F9_O9 -->|writes u_922128:8| F9_V7
F9_V13 -->|input 0| F9_O10
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x922000 + 0 | INT_ADD | V8, V9 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x922000 + 1 | LOAD | V10, V2 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x922000 + 2 | INT_EQUAL | V3, V11 | V4 | true | exact under CFG |
| O4 | B1 | ram:0x922000 + 3 | CBRANCH | V12, V4 | — | true | exact under CFG |
| O5 | B2 | ram:0x922001 + 0 | RETURN | V13 | — | (true && value:v3[u_922108:4] != 0x3:4) | exact under CFG |
| O6 | B3 | ram:0x922002 + 0 | CALL | V14 | — | (true && value:v3[u_922108:4] == 0x3:4) | exact under CFG |
| O7 | B3 | ram:0x922002 + 1 | INT_ADD | V1, V15 | V5 | (true && value:v3[u_922108:4] == 0x3:4) | exact under CFG |
| O8 | B3 | ram:0x922002 + 2 | LOAD | V10, V5 | V6 | (true && value:v3[u_922108:4] == 0x3:4) | exact under CFG |
| O9 | B3 | ram:0x922002 + 3 | INT_ADD | V6, V10 | V7 | (true && value:v3[u_922108:4] == 0x3:4) | exact under CFG |
| O10 | B3 | ram:0x922002 + 4 | RETURN | V13 | — | (true && value:v3[u_922108:4] == 0x3:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RCX | O6 | — |  | yes |
| V2 | SSA output | u_922100:8 | O1 | — |  | yes |
| V3 | SSA output | u_922108:4 | O2 | — |  | yes |
| V4 | SSA output | u_922110:1 | O3 | — |  | yes |
| V5 | SSA output | u_922118:8 | O7 | — |  | yes |
| V6 | SSA output | u_922120:8 | O8 | — |  | yes |
| V7 | SSA output | u_922128:8 | O9 | — |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x8:8 | — | 0x8 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x3:4 | — | 0x3 |  | yes |
| V12 | constant | 0x922002:8 | — | 0x922002 |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
| V14 | constant | 0x921000:8 | — | 0x921000 |  | yes |
| V15 | constant | 0x20:8 | — | 0x20 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V2 | u_922100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V3 | u_922108:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V4 | u_922110:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| psm_weapon_guarded_caller@ram:9576448/g:10/call:9576450:0 | 0 | O6 | V14 | 0x921000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V2 | V3 | 4 | none observed | no |
| M2 | O8 | LOAD | V5 | V6 | 8 | M1 | yes |

## Function psm_tool_guarded_caller

Entry: ram:0x923000; local graph revision: 11; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void tool_path(MegaDevice *p) {
    if (p->type_0x08 == 4) { inspect_device(p); use(p->charge_0x24 + 1.0f); }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x923000 | 0 | INT_ADD | u_923100:8 | RCX, 0x8:8 |
| ram:0x923000 | 1 | LOAD | u_923108:4 | 0x1:8, u_923100:8 |
| ram:0x923000 | 2 | INT_EQUAL | u_923110:1 | u_923108:4, 0x4:4 |
| ram:0x923000 | 3 | CBRANCH | — | 0x923002:8, u_923110:1 |
| ram:0x923001 | 0 | RETURN | — | 0x0:8 |
| ram:0x923002 | 0 | CALL | — | 0x921000:8 |
| ram:0x923002 | 1 | INT_ADD | u_923118:8 | RCX, 0x24:8 |
| ram:0x923002 | 2 | LOAD | u_923120:4 | 0x1:8, u_923118:8 |
| ram:0x923002 | 3 | FLOAT_ADD | u_923128:4 | u_923120:4, 0x3f800000:4 |
| ram:0x923002 | 4 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F10_ENTRY([function entry])
F10_B1["B1\nram:0x923000 … ram:0x923000\nops=4"]
F10_B2["B2\nram:0x923001 … ram:0x923001\nops=1"]
F10_B3["B3\nram:0x923002 … ram:0x923002\nops=5"]
F10_ENTRY -->|entry e1| F10_B1
F10_B1 -->|e2 taken / in-slot 0| F10_B3
F10_B1 -->|e3 fallthrough / in-slot 0| F10_B2
class F10_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v3[u_923108:4] == 0x4:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v3[u_923108:4] != 0x4:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F10_V1["V1 call effect\nRCX"]
F10_V7["V7 SSA output\nu_923128:4"]
F10_V8["V8 local entry\nRCX"]
class F10_V8 entryPoint;
F10_V9["V9 constant\n0x8:8\n0x8"]
class F10_V9 constantValue;
F10_V10["V10 constant\n0x1:8\n0x1"]
class F10_V10 constantValue;
F10_V11["V11 constant\n0x4:4\n0x4"]
class F10_V11 constantValue;
F10_V12["V12 constant\n0x923002:8\n0x923002"]
class F10_V12 constantValue;
F10_V13["V13 constant\n0x0:8\n0x0"]
class F10_V13 constantValue;
F10_V14["V14 constant\n0x921000:8\n0x921000"]
class F10_V14 constantValue;
F10_V15["V15 constant\n0x24:8\n0x24"]
class F10_V15 constantValue;
F10_V16["V16 constant\n0x3f800000:4\n0x3f800000"]
class F10_V16 constantValue;
F10_O1["O1 INT_ADD\nB1"]
F10_O2["O2 LOAD\nB1"]
class F10_O2 loadStoreOperation;
F10_O3["O3 INT_EQUAL\nB1"]
F10_O4["O4 CBRANCH\nB1"]
F10_O5["O5 RETURN\nB2"]
F10_O6["O6 CALL\nB3"]
F10_O7["O7 INT_ADD\nB3"]
F10_O8["O8 LOAD\nB3"]
class F10_O8 loadStoreOperation;
F10_O9["O9 FLOAT_ADD\nB3"]
F10_O10["O10 RETURN\nB3"]
F10_V8 -->|input 0| F10_O1
F10_V9 -->|input 1| F10_O1
F10_V10 -->|input 0| F10_O2
F10_O1 -->|writes u_923100:8 / input 1| F10_O2
F10_O2 -->|writes u_923108:4 / input 0| F10_O3
F10_V11 -->|input 1| F10_O3
F10_V12 -->|input 0| F10_O4
F10_O3 -->|writes u_923110:1 / input 1| F10_O4
F10_V13 -->|input 0| F10_O5
F10_V14 -->|input 0| F10_O6
F10_V1 -->|input 0| F10_O7
F10_V15 -->|input 1| F10_O7
F10_V10 -->|input 0| F10_O8
F10_O7 -->|writes u_923118:8 / input 1| F10_O8
F10_O8 -->|writes u_923120:4 / input 0| F10_O9
F10_V16 -->|input 1| F10_O9
F10_O9 -->|writes u_923128:4| F10_V7
F10_V13 -->|input 0| F10_O10
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x923000 + 0 | INT_ADD | V8, V9 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x923000 + 1 | LOAD | V10, V2 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x923000 + 2 | INT_EQUAL | V3, V11 | V4 | true | exact under CFG |
| O4 | B1 | ram:0x923000 + 3 | CBRANCH | V12, V4 | — | true | exact under CFG |
| O5 | B2 | ram:0x923001 + 0 | RETURN | V13 | — | (true && value:v3[u_923108:4] != 0x4:4) | exact under CFG |
| O6 | B3 | ram:0x923002 + 0 | CALL | V14 | — | (true && value:v3[u_923108:4] == 0x4:4) | exact under CFG |
| O7 | B3 | ram:0x923002 + 1 | INT_ADD | V1, V15 | V5 | (true && value:v3[u_923108:4] == 0x4:4) | exact under CFG |
| O8 | B3 | ram:0x923002 + 2 | LOAD | V10, V5 | V6 | (true && value:v3[u_923108:4] == 0x4:4) | exact under CFG |
| O9 | B3 | ram:0x923002 + 3 | FLOAT_ADD | V6, V16 | V7 | (true && value:v3[u_923108:4] == 0x4:4) | exact under CFG |
| O10 | B3 | ram:0x923002 + 4 | RETURN | V13 | — | (true && value:v3[u_923108:4] == 0x4:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RCX | O6 | — |  | yes |
| V2 | SSA output | u_923100:8 | O1 | — |  | yes |
| V3 | SSA output | u_923108:4 | O2 | — |  | yes |
| V4 | SSA output | u_923110:1 | O3 | — |  | yes |
| V5 | SSA output | u_923118:8 | O7 | — |  | yes |
| V6 | SSA output | u_923120:4 | O8 | — |  | yes |
| V7 | SSA output | u_923128:4 | O9 | — |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x8:8 | — | 0x8 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x4:4 | — | 0x4 |  | yes |
| V12 | constant | 0x923002:8 | — | 0x923002 |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
| V14 | constant | 0x921000:8 | — | 0x921000 |  | yes |
| V15 | constant | 0x24:8 | — | 0x24 |  | yes |
| V16 | constant | 0x3f800000:4 | — | 0x3f800000 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V2 | u_923100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V3 | u_923108:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V4 | u_923110:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| psm_tool_guarded_caller@ram:9580544/g:11/call:9580546:0 | 0 | O6 | V14 | 0x921000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V2 | V3 | 4 | none observed | no |
| M2 | O8 | LOAD | V5 | V6 | 4 | M1 | yes |

## Function psm_standalone_configuration

Entry: ram:0x924000; local graph revision: 12; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct MegaConfiguration { unsigned int enabled_0x00; unsigned int reserved_04; unsigned long long mask_0x08; };
void configure(MegaConfiguration *p, unsigned long long mask) {
    read(p->enabled_0x00); p->mask_0x08 = mask;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x924000 | 0 | INT_ADD | u_924100:8 | RCX, 0x0:8 |
| ram:0x924000 | 1 | LOAD | u_924108:4 | 0x1:8, u_924100:8 |
| ram:0x924000 | 2 | INT_ADD | u_924110:8 | RCX, 0x8:8 |
| ram:0x924000 | 3 | STORE | — | 0x1:8, u_924110:8, RDX |
| ram:0x924000 | 4 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F11_ENTRY([function entry])
F11_B1["B1\nram:0x924000 … ram:0x924000\nops=5"]
F11_ENTRY -->|entry e1| F11_B1
class F11_ENTRY entryPoint;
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
F11_V2["V2 SSA output\nu_924108:4"]
F11_V4["V4 local entry\nRCX"]
class F11_V4 entryPoint;
F11_V5["V5 constant\n0x0:8\n0x0"]
class F11_V5 constantValue;
F11_V6["V6 constant\n0x1:8\n0x1"]
class F11_V6 constantValue;
F11_V7["V7 constant\n0x8:8\n0x8"]
class F11_V7 constantValue;
F11_V8["V8 local entry\nRDX"]
class F11_V8 entryPoint;
F11_O1["O1 INT_ADD\nB1"]
F11_O2["O2 LOAD\nB1"]
class F11_O2 loadStoreOperation;
F11_O3["O3 INT_ADD\nB1"]
F11_O4["O4 STORE\nB1"]
class F11_O4 loadStoreOperation;
F11_O5["O5 RETURN\nB1"]
F11_V4 -->|input 0| F11_O1
F11_V5 -->|input 1| F11_O1
F11_V6 -->|input 0| F11_O2
F11_O1 -->|writes u_924100:8 / input 1| F11_O2
F11_O2 -->|writes u_924108:4| F11_V2
F11_V4 -->|input 0| F11_O3
F11_V7 -->|input 1| F11_O3
F11_V6 -->|input 0| F11_O4
F11_O3 -->|writes u_924110:8 / input 1| F11_O4
F11_V8 -->|input 2| F11_O4
F11_V5 -->|input 0| F11_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x924000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x924000 + 1 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x924000 + 2 | INT_ADD | V4, V7 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x924000 + 3 | STORE | V6, V3, V8 | — | true | exact under CFG |
| O5 | B1 | ram:0x924000 + 4 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_924100:8 | O1 | — |  | yes |
| V2 | SSA output | u_924108:4 | O2 | — |  | yes |
| V3 | SSA output | u_924110:8 | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x8:8 | — | 0x8 |  | yes |
| V8 | local entry | RDX | — | — |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_924100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 STORE input[1] | V3 | u_924110:8 |
| RDX (register offset 0x10, 8 bytes) | O4 STORE input[2] | V8 | RDX (register offset 0x10, 8 bytes) |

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
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O4 | STORE | V3 | V8 | 8 | M1 | no |

## Function psm_stack_pointer_callee

Entry: ram:0x913000; local graph revision: 13; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct MegaPayload { unsigned char reserved[0x30]; unsigned long long value_0x30; };
unsigned long long inspect_fifth(void *, void *, void *, void *, MegaPayload *p) {
    return p->value_0x30;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x913000 | 0 | INT_ADD | u_913100:8 | RSP, 0x28:8 |
| ram:0x913000 | 1 | LOAD | u_913108:8 | 0x1:8, u_913100:8 |
| ram:0x913000 | 2 | INT_ADD | u_913110:8 | u_913108:8, 0x30:8 |
| ram:0x913000 | 3 | LOAD | u_913118:8 | 0x1:8, u_913110:8 |
| ram:0x913000 | 4 | COPY | RAX | u_913118:8 |
| ram:0x913000 | 5 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F12_ENTRY([function entry])
F12_B1["B1\nram:0x913000 … ram:0x913000\nops=6"]
F12_ENTRY -->|entry e1| F12_B1
class F12_ENTRY entryPoint;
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
F12_V5["V5 SSA output\nRAX"]
F12_V6["V6 local entry\nRSP"]
class F12_V6 entryPoint;
F12_V7["V7 constant\n0x28:8\n0x28"]
class F12_V7 constantValue;
F12_V8["V8 constant\n0x1:8\n0x1"]
class F12_V8 constantValue;
F12_V9["V9 constant\n0x30:8\n0x30"]
class F12_V9 constantValue;
F12_V10["V10 constant\n0x0:8\n0x0"]
class F12_V10 constantValue;
F12_O1["O1 INT_ADD\nB1"]
F12_O2["O2 LOAD\nB1"]
class F12_O2 loadStoreOperation;
F12_O3["O3 INT_ADD\nB1"]
F12_O4["O4 LOAD\nB1"]
class F12_O4 loadStoreOperation;
F12_O5["O5 COPY\nB1"]
F12_O6["O6 RETURN\nB1"]
F12_V6 -->|input 0| F12_O1
F12_V7 -->|input 1| F12_O1
F12_V8 -->|input 0| F12_O2
F12_O1 -->|writes u_913100:8 / input 1| F12_O2
F12_O2 -->|writes u_913108:8 / input 0| F12_O3
F12_V9 -->|input 1| F12_O3
F12_V8 -->|input 0| F12_O4
F12_O3 -->|writes u_913110:8 / input 1| F12_O4
F12_O4 -->|writes u_913118:8 / input 0| F12_O5
F12_O5 -->|writes RAX| F12_V5
F12_V10 -->|input 0| F12_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x913000 + 0 | INT_ADD | V6, V7 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x913000 + 1 | LOAD | V8, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x913000 + 2 | INT_ADD | V2, V9 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x913000 + 3 | LOAD | V8, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x913000 + 4 | COPY | V4 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x913000 + 5 | RETURN | V10 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_913100:8 | O1 | — |  | yes |
| V2 | SSA output | u_913108:8 | O2 | — |  | yes |
| V3 | SSA output | u_913110:8 | O3 | — |  | yes |
| V4 | SSA output | u_913118:8 | O4 | — |  | yes |
| V5 | SSA output | RAX | O5 | — |  | yes |
| V6 | local entry | RSP | — | — |  | yes |
| V7 | constant | 0x28:8 | — | 0x28 |  | yes |
| V8 | constant | 0x1:8 | — | 0x1 |  | yes |
| V9 | constant | 0x30:8 | — | 0x30 |  | yes |
| V10 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_ADD input[0] | V6 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 LOAD input[1] | V1 | u_913100:8 |
| RSP (register offset 0x20, 8 bytes) | O3 INT_ADD input[0] | V2 | u_913108:8 |
| RSP (register offset 0x20, 8 bytes) | O4 LOAD input[1] | V3 | u_913110:8 |
| RSP (register offset 0x20, 8 bytes) | O5 COPY input[0] | V4 | u_913118:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |
| M2 | O4 | LOAD | V3 | V4 | 8 | M1 | no |

## Function psm_stack_pointer_caller

Entry: ram:0x914000; local graph revision: 14; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void pass_fifth(MegaPayload *p) {
    inspect_fifth(nullptr, nullptr, nullptr, nullptr, p);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x914000 | 0 | COPY | u_914108:8 | 0x920000:8 |
| ram:0x914000 | 1 | INT_ADD | u_914100:8 | RSP, 0x20:8 |
| ram:0x914000 | 2 | STORE | — | 0x1:8, u_914100:8, u_914108:8 |
| ram:0x914000 | 3 | CALL | — | 0x913000:8 |
| ram:0x914000 | 4 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F13_ENTRY([function entry])
F13_B1["B1\nram:0x914000 … ram:0x914000\nops=5"]
F13_ENTRY -->|entry e1| F13_B1
class F13_ENTRY entryPoint;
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
F13_V3["V3 constant\n0x920000:8\n0x920000"]
class F13_V3 constantValue;
F13_V4["V4 local entry\nRSP"]
class F13_V4 entryPoint;
F13_V5["V5 constant\n0x20:8\n0x20"]
class F13_V5 constantValue;
F13_V6["V6 constant\n0x1:8\n0x1"]
class F13_V6 constantValue;
F13_V7["V7 constant\n0x913000:8\n0x913000"]
class F13_V7 constantValue;
F13_V8["V8 constant\n0x0:8\n0x0"]
class F13_V8 constantValue;
F13_O1["O1 COPY\nB1"]
F13_O2["O2 INT_ADD\nB1"]
F13_O3["O3 STORE\nB1"]
class F13_O3 loadStoreOperation;
F13_O4["O4 CALL\nB1"]
F13_O5["O5 RETURN\nB1"]
F13_V3 -->|input 0| F13_O1
F13_V4 -->|input 0| F13_O2
F13_V5 -->|input 1| F13_O2
F13_V6 -->|input 0| F13_O3
F13_O2 -->|writes u_914100:8 / input 1| F13_O3
F13_O1 -->|writes u_914108:8 / input 2| F13_O3
F13_V7 -->|input 0| F13_O4
F13_V8 -->|input 0| F13_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x914000 + 0 | COPY | V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x914000 + 1 | INT_ADD | V4, V5 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x914000 + 2 | STORE | V6, V2, V1 | — | true | exact under CFG |
| O4 | B1 | ram:0x914000 + 3 | CALL | V7 | — | true | exact under CFG |
| O5 | B1 | ram:0x914000 + 4 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_914108:8 | O1 | — |  | yes |
| V2 | SSA output | u_914100:8 | O2 | — |  | yes |
| V3 | constant | 0x920000:8 | — | 0x920000 |  | yes |
| V4 | local entry | RSP | — | — |  | yes |
| V5 | constant | 0x20:8 | — | 0x20 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x913000:8 | — | 0x913000 |  | yes |
| V8 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V4 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 STORE input[1] | V2 | u_914100:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| psm_stack_pointer_caller@ram:9519104/g:14/call:9519104:3 | 0 | O4 | V7 | 0x913000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V2 | V1 | 8 | none observed | no |

## Function psm_recursive_A

Entry: ram:0x915000; local graph revision: 15; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned long long recurse(MegaEntity *p) {
    return recurse_next(p);
} // The A -> B -> C -> A machine call component has an explicit stop edge in A.
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x915000 | 0 | INT_ADD | u_915100:8 | RCX, 0x8:8 |
| ram:0x915000 | 1 | LOAD | u_915108:4 | 0x1:8, u_915100:8 |
| ram:0x915000 | 2 | INT_EQUAL | u_915110:1 | u_915108:4, 0x0:4 |
| ram:0x915000 | 3 | CBRANCH | — | 0x915002:8, u_915110:1 |
| ram:0x915001 | 0 | CALL | — | 0x916000:8 |
| ram:0x915001 | 1 | RETURN | — | 0x0:8 |
| ram:0x915002 | 0 | COPY | RAX | 0x0:8 |
| ram:0x915002 | 1 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F14_ENTRY([function entry])
F14_B1["B1\nram:0x915000 … ram:0x915000\nops=4"]
F14_B2["B2\nram:0x915001 … ram:0x915001\nops=2"]
F14_B3["B3\nram:0x915002 … ram:0x915002\nops=2"]
F14_ENTRY -->|entry e1| F14_B1
F14_B1 -->|e2 taken / in-slot 0| F14_B3
F14_B1 -->|e3 fallthrough / in-slot 0| F14_B2
class F14_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_915108:4] == 0x0:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_915108:4] != 0x0:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F14_V4["V4 SSA output\nRAX"]
F14_V5["V5 local entry\nRCX"]
class F14_V5 entryPoint;
F14_V6["V6 constant\n0x8:8\n0x8"]
class F14_V6 constantValue;
F14_V7["V7 constant\n0x1:8\n0x1"]
class F14_V7 constantValue;
F14_V8["V8 constant\n0x0:4\n0x0"]
class F14_V8 constantValue;
F14_V9["V9 constant\n0x915002:8\n0x915002"]
class F14_V9 constantValue;
F14_V10["V10 constant\n0x916000:8\n0x916000"]
class F14_V10 constantValue;
F14_V11["V11 constant\n0x0:8\n0x0"]
class F14_V11 constantValue;
F14_O1["O1 INT_ADD\nB1"]
F14_O2["O2 LOAD\nB1"]
class F14_O2 loadStoreOperation;
F14_O3["O3 INT_EQUAL\nB1"]
F14_O4["O4 CBRANCH\nB1"]
F14_O5["O5 CALL\nB2"]
F14_O6["O6 RETURN\nB2"]
F14_O7["O7 COPY\nB3"]
F14_O8["O8 RETURN\nB3"]
F14_V5 -->|input 0| F14_O1
F14_V6 -->|input 1| F14_O1
F14_V7 -->|input 0| F14_O2
F14_O1 -->|writes u_915100:8 / input 1| F14_O2
F14_O2 -->|writes u_915108:4 / input 0| F14_O3
F14_V8 -->|input 1| F14_O3
F14_V9 -->|input 0| F14_O4
F14_O3 -->|writes u_915110:1 / input 1| F14_O4
F14_V10 -->|input 0| F14_O5
F14_V11 -->|input 0| F14_O6
F14_V11 -->|input 0| F14_O7
F14_O7 -->|writes RAX| F14_V4
F14_V11 -->|input 0| F14_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x915000 + 0 | INT_ADD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x915000 + 1 | LOAD | V7, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x915000 + 2 | INT_EQUAL | V2, V8 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x915000 + 3 | CBRANCH | V9, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x915001 + 0 | CALL | V10 | — | (true && value:v2[u_915108:4] != 0x0:4) | exact under CFG |
| O6 | B2 | ram:0x915001 + 1 | RETURN | V11 | — | (true && value:v2[u_915108:4] != 0x0:4) | exact under CFG |
| O7 | B3 | ram:0x915002 + 0 | COPY | V11 | V4 | (true && value:v2[u_915108:4] == 0x0:4) | exact under CFG |
| O8 | B3 | ram:0x915002 + 1 | RETURN | V11 | — | (true && value:v2[u_915108:4] == 0x0:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_915100:8 | O1 | — |  | yes |
| V2 | SSA output | u_915108:4 | O2 | — |  | yes |
| V3 | SSA output | u_915110:1 | O3 | — |  | yes |
| V4 | SSA output | RAX | O7 | — |  | yes |
| V5 | local entry | RCX | — | — |  | yes |
| V6 | constant | 0x8:8 | — | 0x8 |  | yes |
| V7 | constant | 0x1:8 | — | 0x1 |  | yes |
| V8 | constant | 0x0:4 | — | 0x0 |  | yes |
| V9 | constant | 0x915002:8 | — | 0x915002 |  | yes |
| V10 | constant | 0x916000:8 | — | 0x916000 |  | yes |
| V11 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_915100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_915108:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_915110:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| psm_recursive_A@ram:9523200/g:15/call:9523201:0 | 0 | O5 | V10 | 0x916000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function psm_recursive_B

Entry: ram:0x916000; local graph revision: 16; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned long long recurse(MegaEntity *p) {
    return recurse_next(p);
} // The A -> B -> C -> A machine call component has an explicit stop edge in A.
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x916000 | 0 | INT_ADD | u_916100:8 | RCX, 0x18:8 |
| ram:0x916000 | 1 | LOAD | u_916108:4 | 0x1:8, u_916100:8 |
| ram:0x916000 | 2 | CALL | — | 0x917000:8 |
| ram:0x916000 | 3 | COPY | u_916110:8 | RAX |
| ram:0x916000 | 4 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F15_ENTRY([function entry])
F15_B1["B1\nram:0x916000 … ram:0x916000\nops=5"]
F15_ENTRY -->|entry e1| F15_B1
class F15_ENTRY entryPoint;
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
F15_V1["V1 call effect\nRAX"]
F15_V3["V3 SSA output\nu_916108:4"]
F15_V4["V4 SSA output\nu_916110:8"]
F15_V5["V5 local entry\nRCX"]
class F15_V5 entryPoint;
F15_V6["V6 constant\n0x18:8\n0x18"]
class F15_V6 constantValue;
F15_V7["V7 constant\n0x1:8\n0x1"]
class F15_V7 constantValue;
F15_V8["V8 constant\n0x917000:8\n0x917000"]
class F15_V8 constantValue;
F15_V9["V9 constant\n0x0:8\n0x0"]
class F15_V9 constantValue;
F15_O1["O1 INT_ADD\nB1"]
F15_O2["O2 LOAD\nB1"]
class F15_O2 loadStoreOperation;
F15_O3["O3 CALL\nB1"]
F15_O4["O4 COPY\nB1"]
F15_O5["O5 RETURN\nB1"]
F15_V5 -->|input 0| F15_O1
F15_V6 -->|input 1| F15_O1
F15_V7 -->|input 0| F15_O2
F15_O1 -->|writes u_916100:8 / input 1| F15_O2
F15_O2 -->|writes u_916108:4| F15_V3
F15_V8 -->|input 0| F15_O3
F15_V1 -->|input 0| F15_O4
F15_O4 -->|writes u_916110:8| F15_V4
F15_V9 -->|input 0| F15_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x916000 + 0 | INT_ADD | V5, V6 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x916000 + 1 | LOAD | V7, V2 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x916000 + 2 | CALL | V8 | — | true | exact under CFG |
| O4 | B1 | ram:0x916000 + 3 | COPY | V1 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x916000 + 4 | RETURN | V9 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O3 | — |  | yes |
| V2 | SSA output | u_916100:8 | O1 | — |  | yes |
| V3 | SSA output | u_916108:4 | O2 | — |  | yes |
| V4 | SSA output | u_916110:8 | O4 | — |  | yes |
| V5 | local entry | RCX | — | — |  | yes |
| V6 | constant | 0x18:8 | — | 0x18 |  | yes |
| V7 | constant | 0x1:8 | — | 0x1 |  | yes |
| V8 | constant | 0x917000:8 | — | 0x917000 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V2 | u_916100:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| psm_recursive_B@ram:9527296/g:16/call:9527296:2 | 0 | O3 | V8 | 0x917000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V2 | V3 | 4 | none observed | no |

## Function psm_recursive_C

Entry: ram:0x917000; local graph revision: 17; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned long long recurse(MegaEntity *p) {
    return recurse_next(p);
} // The A -> B -> C -> A machine call component has an explicit stop edge in A.
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x917000 | 0 | INT_ADD | u_917100:8 | RCX, 0x20:8 |
| ram:0x917000 | 1 | LOAD | u_917108:4 | 0x1:8, u_917100:8 |
| ram:0x917000 | 2 | CALL | — | 0x915000:8 |
| ram:0x917000 | 3 | COPY | u_917110:8 | RAX |
| ram:0x917000 | 4 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F16_ENTRY([function entry])
F16_B1["B1\nram:0x917000 … ram:0x917000\nops=5"]
F16_ENTRY -->|entry e1| F16_B1
class F16_ENTRY entryPoint;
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
F16_V1["V1 call effect\nRAX"]
F16_V3["V3 SSA output\nu_917108:4"]
F16_V4["V4 SSA output\nu_917110:8"]
F16_V5["V5 local entry\nRCX"]
class F16_V5 entryPoint;
F16_V6["V6 constant\n0x20:8\n0x20"]
class F16_V6 constantValue;
F16_V7["V7 constant\n0x1:8\n0x1"]
class F16_V7 constantValue;
F16_V8["V8 constant\n0x915000:8\n0x915000"]
class F16_V8 constantValue;
F16_V9["V9 constant\n0x0:8\n0x0"]
class F16_V9 constantValue;
F16_O1["O1 INT_ADD\nB1"]
F16_O2["O2 LOAD\nB1"]
class F16_O2 loadStoreOperation;
F16_O3["O3 CALL\nB1"]
F16_O4["O4 COPY\nB1"]
F16_O5["O5 RETURN\nB1"]
F16_V5 -->|input 0| F16_O1
F16_V6 -->|input 1| F16_O1
F16_V7 -->|input 0| F16_O2
F16_O1 -->|writes u_917100:8 / input 1| F16_O2
F16_O2 -->|writes u_917108:4| F16_V3
F16_V8 -->|input 0| F16_O3
F16_V1 -->|input 0| F16_O4
F16_O4 -->|writes u_917110:8| F16_V4
F16_V9 -->|input 0| F16_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x917000 + 0 | INT_ADD | V5, V6 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x917000 + 1 | LOAD | V7, V2 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x917000 + 2 | CALL | V8 | — | true | exact under CFG |
| O4 | B1 | ram:0x917000 + 3 | COPY | V1 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x917000 + 4 | RETURN | V9 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O3 | — |  | yes |
| V2 | SSA output | u_917100:8 | O1 | — |  | yes |
| V3 | SSA output | u_917108:4 | O2 | — |  | yes |
| V4 | SSA output | u_917110:8 | O4 | — |  | yes |
| V5 | local entry | RCX | — | — |  | yes |
| V6 | constant | 0x20:8 | — | 0x20 |  | yes |
| V7 | constant | 0x1:8 | — | 0x1 |  | yes |
| V8 | constant | 0x915000:8 | — | 0x915000 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V2 | u_917100:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| psm_recursive_C@ram:9531392/g:17/call:9531392:2 | 0 | O3 | V8 | 0x915000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V2 | V3 | 4 | none observed | no |

## Function psm_packed_lane_transform

Entry: ram:0x918000; local graph revision: 18; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct MegaVector { float lane_0; float lane_1; float lane_2; float lane_3; };
void transform(MegaVector *p) {
    MegaVector value = load_16_bytes(p + 0x60);
    value.lane_1 *= 2.0f;
    store_16_bytes(p + 0x70, value);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x918000 | 0 | INT_ADD | u_918100:8 | RCX, 0x60:8 |
| ram:0x918000 | 1 | LOAD | XMM0_vector | 0x1:8, u_918100:8 |
| ram:0x918000 | 2 | SUBPIECE | u_918110:4 | XMM0_vector, 0x4:4 |
| ram:0x918000 | 3 | FLOAT_MULT | u_918114:4 | u_918110:4, 0x40000000:4 |
| ram:0x918000 | 4 | INSERT | register:0x108:16 | XMM0_vector, u_918114:4, 0x20:4, 0x20:4 |
| ram:0x918000 | 5 | INT_ADD | u_918120:8 | RCX, 0x70:8 |
| ram:0x918000 | 6 | STORE | — | 0x1:8, u_918120:8, register:0x108:16 |
| ram:0x918000 | 7 | COPY | register:0x0:4 | u_918114:4 |
| ram:0x918000 | 8 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F17_ENTRY([function entry])
F17_B1["B1\nram:0x918000 … ram:0x918000\nops=9"]
F17_ENTRY -->|entry e1| F17_B1
class F17_ENTRY entryPoint;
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
F17_V7["V7 SSA output\nregister:0x0:4"]
F17_V8["V8 local entry\nRCX"]
class F17_V8 entryPoint;
F17_V9["V9 constant\n0x60:8\n0x60"]
class F17_V9 constantValue;
F17_V10["V10 constant\n0x1:8\n0x1"]
class F17_V10 constantValue;
F17_V11["V11 constant\n0x4:4\n0x4"]
class F17_V11 constantValue;
F17_V12["V12 constant\n0x40000000:4\n0x40000000"]
class F17_V12 constantValue;
F17_V13["V13 constant\n0x20:4\n0x20"]
class F17_V13 constantValue;
F17_V14["V14 constant\n0x70:8\n0x70"]
class F17_V14 constantValue;
F17_V15["V15 constant\n0x0:8\n0x0"]
class F17_V15 constantValue;
F17_O1["O1 INT_ADD\nB1"]
F17_O2["O2 LOAD\nB1"]
class F17_O2 loadStoreOperation;
F17_O3["O3 SUBPIECE\nB1"]
F17_O4["O4 FLOAT_MULT\nB1"]
F17_O5["O5 INSERT\nB1"]
F17_O6["O6 INT_ADD\nB1"]
F17_O7["O7 STORE\nB1"]
class F17_O7 loadStoreOperation;
F17_O8["O8 COPY\nB1"]
F17_O9["O9 RETURN\nB1"]
F17_V8 -->|input 0| F17_O1
F17_V9 -->|input 1| F17_O1
F17_V10 -->|input 0| F17_O2
F17_O1 -->|writes u_918100:8 / input 1| F17_O2
F17_O2 -->|writes XMM0_vector / input 0| F17_O3
F17_V11 -->|input 1| F17_O3
F17_O3 -->|writes u_918110:4 / input 0| F17_O4
F17_V12 -->|input 1| F17_O4
F17_O2 -->|writes XMM0_vector / input 0| F17_O5
F17_O4 -->|writes u_918114:4 / input 1| F17_O5
F17_V13 -->|input 2| F17_O5
F17_V13 -->|input 3| F17_O5
F17_V8 -->|input 0| F17_O6
F17_V14 -->|input 1| F17_O6
F17_V10 -->|input 0| F17_O7
F17_O6 -->|writes u_918120:8 / input 1| F17_O7
F17_O5 -->|writes register:0x108:16 / input 2| F17_O7
F17_O4 -->|writes u_918114:4 / input 0| F17_O8
F17_O8 -->|writes register:0x0:4| F17_V7
F17_V15 -->|input 0| F17_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x918000 + 0 | INT_ADD | V8, V9 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x918000 + 1 | LOAD | V10, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x918000 + 2 | SUBPIECE | V2, V11 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x918000 + 3 | FLOAT_MULT | V3, V12 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x918000 + 4 | INSERT | V2, V4, V13, V13 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x918000 + 5 | INT_ADD | V8, V14 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x918000 + 6 | STORE | V10, V6, V5 | — | true | exact under CFG |
| O8 | B1 | ram:0x918000 + 7 | COPY | V4 | V7 | true | exact under CFG |
| O9 | B1 | ram:0x918000 + 8 | RETURN | V15 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_918100:8 | O1 | — |  | yes |
| V2 | SSA output | XMM0_vector | O2 | — |  | yes |
| V3 | SSA output | u_918110:4 | O3 | — |  | yes |
| V4 | SSA output | u_918114:4 | O4 | — |  | yes |
| V5 | SSA output | register:0x108:16 | O5 | — |  | yes |
| V6 | SSA output | u_918120:8 | O6 | — |  | yes |
| V7 | SSA output | register:0x0:4 | O8 | — |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x60:8 | — | 0x60 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x4:4 | — | 0x4 |  | yes |
| V12 | constant | 0x40000000:4 | — | 0x40000000 |  | yes |
| V13 | constant | 0x20:4 | — | 0x20 |  | yes |
| V14 | constant | 0x70:8 | — | 0x70 |  | yes |
| V15 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_918100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 SUBPIECE input[0] | V2 | XMM0_vector (register offset 0x100, 16 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 FLOAT_MULT input[0] | V3 | u_918110:4 |
| RCX (register offset 0x8, 8 bytes) | O5 INSERT input[0] | V2 | XMM0_vector (register offset 0x100, 16 bytes) |
| RCX (register offset 0x8, 8 bytes) | O5 INSERT input[1] | V4 | u_918114:4 |
| RCX (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O7 STORE input[1] | V6 | u_918120:8 |
| RCX (register offset 0x8, 8 bytes) | O7 STORE input[2] | V5 | unnamed register slice (register offset 0x108, 16 bytes) |
| RCX (register offset 0x8, 8 bytes) | O8 COPY input[0] | V4 | u_918114:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| XMM0 (register offset 0x100, 4 bytes) | proven no | 4 adjacent byte-level facts |
| XMM0_vector (register offset 0x100, 16 bytes) | proven no | Exact tracked range |
| XMM0_Qa slice at byte +4 (register offset 0x104, 4 bytes) | proven no | 4 adjacent byte-level facts |
| XMM1 (register offset 0x108, 4 bytes) | proven no | 4 adjacent byte-level facts |
| unnamed register slice (register offset 0x108, 16 bytes) | proven no | Exact tracked range |
| XMM1_Qa slice at byte +4 (register offset 0x10c, 4 bytes) | proven no | 4 adjacent byte-level facts |
| XMM2_Qa (register offset 0x110, 8 bytes) | proven no | 8 adjacent byte-level facts |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 16 | none observed | no |
| M2 | O7 | STORE | V6 | V5 | 16 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: psm_shared_object_reader / V15 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **15**; nodes: **13**; edges: **12**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["psm_adjusted_object_relay / V1 SSA output<br/>u_91b100:8<br/>def O1"])
F2_V2(["psm_adjusted_object_relay / V2 SSA output<br/>RCX<br/>def O2"])
F2_V3(["psm_adjusted_object_relay / V3 local entry<br/>RCX"])
class F2_V3 entryPoint;
F2_V4(["psm_adjusted_object_relay / V4 constant<br/>0x10:8<br/>0x10"])
class F2_V4 constantValue;
F2_O1["psm_adjusted_object_relay / O1 INT_ADD<br/>ram:0x91b000<br/>writes u_91b100:8<br/>inputs RCX, 0x10:8"]
F2_O2["psm_adjusted_object_relay / O2 COPY<br/>ram:0x91b000<br/>writes RCX<br/>inputs u_91b100:8"]
F7_V8(["psm_ped_adjusted_relay_caller / V8 local entry<br/>RCX"])
class F7_V8 entryPoint;
F4_V8(["psm_ped_guarded_caller / V8 local entry<br/>RCX"])
class F4_V8 entryPoint;
F0_V15(("psm_shared_object_reader / V15 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F0_V15 entryPointOrigin;
F1_V2(["psm_shared_object_relay / V2 local entry<br/>RCX"])
class F1_V2 entryPoint;
F5_V2(["psm_unknown_guard_caller / V2 local entry<br/>RCX"])
class F5_V2 entryPoint;
F3_V8(["psm_vehicle_guarded_caller / V8 local entry<br/>RCX"])
class F3_V8 entryPoint;
F6_V8(["psm_vehicle_relay_guarded_caller / V8 local entry<br/>RCX"])
class F6_V8 entryPoint;
F2_O2 -->|value / def-use / must| F2_V1
F0_V15 -.->|call input / may| F2_V2
F2_O1 -->|value / def-use / must| F2_V3
F2_O1 -->|value / def-use / must| F2_V4
F2_V1 -->|value / def-use / must| F2_O1
F2_V2 -->|value / def-use / must| F2_O2
F2_V3 -.->|call input / may / value:v3&#91;u_91d108:4&#93; == 0x2:4| F7_V8
F0_V15 -.->|call input / may / value:v3&#91;u_912108:4&#93; == 0x2:4| F4_V8
F0_V15 -.->|call input / may| F1_V2
F0_V15 -.->|call input / may| F5_V2
F0_V15 -.->|call input / may / value:v3&#91;u_911108:4&#93; == 0x1:4| F3_V8
F1_V2 -.->|call input / may / value:v3&#91;u_91c108:4&#93; == 0x1:4| F6_V8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V15_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V15_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **69**; nodes: **27**; edges: **26**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["psm_shared_object_reader / V1 SSA output<br/>u_910140:8<br/>def O1"])
F0_V2(["psm_shared_object_reader / V2 SSA output<br/>u_910148:8<br/>def O2"])
F0_V3(["psm_shared_object_reader / V3 SSA output<br/>u_910100:8<br/>def O3"])
F0_V4(["psm_shared_object_reader / V4 SSA output<br/>u_910108:8<br/>def O4"])
F0_V5(["psm_shared_object_reader / V5 SSA output<br/>u_910110:8<br/>def O5"])
F0_V6(["psm_shared_object_reader / V6 SSA output<br/>u_910118:4<br/>def O6"])
F0_V7(["psm_shared_object_reader / V7 SSA output<br/>u_910120:8<br/>def O7"])
F0_V9(["psm_shared_object_reader / V9 SSA output<br/>u_910130:8<br/>def O9"])
F0_V10(["psm_shared_object_reader / V10 SSA output<br/>u_910138:4<br/>def O10"])
F0_V11(["psm_shared_object_reader / V11 SSA output<br/>u_910150:8<br/>def O11"])
F0_V12(["psm_shared_object_reader / V12 SSA output<br/>u_910158:8<br/>def O12"])
F0_V13(["psm_shared_object_reader / V13 SSA output<br/>u_910160:4<br/>def O13"])
F0_V14(["psm_shared_object_reader / V14 SSA output<br/>RAX<br/>def O14"])
F0_V15(("psm_shared_object_reader / V15 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F0_V15 entryPointOrigin;
F0_O1["psm_shared_object_reader / O1 INT_ADD<br/>ram:0x910000<br/>writes u_910140:8<br/>inputs RCX, 0x18:8"]
F0_O2["psm_shared_object_reader / O2 LOAD<br/>ram:0x910000<br/>writes u_910148:8<br/>inputs 0x1:8, u_910140:8"]
class F0_O2 loadStoreOperation;
F0_O3["psm_shared_object_reader / O3 INT_ADD<br/>ram:0x910000<br/>writes u_910100:8<br/>inputs RCX, 0x10:8"]
F0_O4["psm_shared_object_reader / O4 LOAD<br/>ram:0x910000<br/>writes u_910108:8<br/>inputs 0x1:8, u_910100:8"]
class F0_O4 loadStoreOperation;
F0_O5["psm_shared_object_reader / O5 INT_ADD<br/>ram:0x910000<br/>writes u_910110:8<br/>inputs u_910108:8, 0x20:8"]
F0_O6["psm_shared_object_reader / O6 LOAD<br/>ram:0x910000<br/>writes u_910118:4<br/>inputs 0x1:8, u_910110:8"]
class F0_O6 loadStoreOperation;
F0_O7["psm_shared_object_reader / O7 INT_ADD<br/>ram:0x910000<br/>writes u_910120:8<br/>inputs RCX, 0x40:8"]
F0_O9["psm_shared_object_reader / O9 INT_ADD<br/>ram:0x910000<br/>writes u_910130:8<br/>inputs u_910120:8, u_910128:8"]
F0_O10["psm_shared_object_reader / O10 LOAD<br/>ram:0x910000<br/>writes u_910138:4<br/>inputs 0x1:8, u_910130:8"]
class F0_O10 loadStoreOperation;
F0_O11["psm_shared_object_reader / O11 INT_ADD<br/>ram:0x910000<br/>writes u_910150:8<br/>inputs RCX, 0x30:8"]
F0_O12["psm_shared_object_reader / O12 INT_ADD<br/>ram:0x910000<br/>writes u_910158:8<br/>inputs u_910150:8, 0x8:8"]
F0_O13["psm_shared_object_reader / O13 LOAD<br/>ram:0x910000<br/>writes u_910160:4<br/>inputs 0x1:8, u_910158:8"]
class F0_O13 loadStoreOperation;
F0_O14["psm_shared_object_reader / O14 COPY<br/>ram:0x910000<br/>writes RAX<br/>inputs u_910148:8"]
F0_V1 -->|address / must| F0_O2
F0_V2 -->|value / def-use / must| F0_O14
F0_V3 -->|address / must| F0_O4
F0_V4 -->|value / def-use / must| F0_O5
F0_V5 -->|address / must| F0_O6
F0_V7 -->|value / def-use / must| F0_O9
F0_V9 -->|address / must| F0_O10
F0_V11 -->|value / def-use / must| F0_O12
F0_V12 -->|address / must| F0_O13
F0_V15 -->|value / def-use / must| F0_O1
F0_V15 -->|value / def-use / must| F0_O3
F0_V15 -->|value / def-use / must| F0_O7
F0_V15 -->|value / def-use / must| F0_O11
F0_O1 -->|value / def-use / must| F0_V1
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
F0_O4 -->|value / def-use / must| F0_V4
F0_O5 -->|value / def-use / must| F0_V5
F0_O6 -->|value / def-use / must| F0_V6
F0_O7 -->|value / def-use / must| F0_V7
F0_O9 -->|value / def-use / must| F0_V9
F0_O10 -->|value / def-use / must| F0_V10
F0_O11 -->|value / def-use / must| F0_V11
F0_O12 -->|value / def-use / must| F0_V12
F0_O13 -->|value / def-use / must| F0_V13
F0_O14 -->|value / def-use / must| F0_V14
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: psm_packed_lane_transform / V2 / XMM0_vector / selected bits [32,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N0(["psm_packed_lane_transform / V2 SSA output<br/>XMM0_vector<br/>def O2<br/>selected bits [32,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_FRONTIER0(["External or unresolved source frontier"])
VF0_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: psm_packed_lane_transform / V2 SSA output<br/>XMM0_vector<br/>def O2<br/>selected bits: [32,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;32,64&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by psm_packed_lane_transform / O2 LOAD<br/>ram:0x918000<br/>writes XMM0_vector<br/>inputs 0x1:8, u_918100:8| VF0_B_FRONTIER0
VF0_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF0_B_STOP0
class VF0_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_B_FRONTIER0 flowFrontier;
class VF0_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **5**; transitions: **5**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N5(["psm_packed_lane_transform / O7 STORE<br/>ram:0x918000<br/>inputs 0x1:8, u_918120:8, register:0x108:16<br/>selected bits [32,64&#41;"])
VF0_F_N1(["psm_packed_lane_transform / V2 SSA output<br/>XMM0_vector<br/>def O2<br/>selected bits [32,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_F_N0(["psm_packed_lane_transform / V3 SSA output<br/>u_918110:4<br/>def O3<br/>selected bits [0,32&#41;"])
VF0_F_N2(["psm_packed_lane_transform / V4 SSA output<br/>u_918114:4<br/>def O4<br/>selected bits [0,32&#41;"])
VF0_F_N3(["psm_packed_lane_transform / V5 SSA output<br/>register:0x108:16<br/>def O5<br/>selected bits [32,64&#41;"])
VF0_F_N4(["psm_packed_lane_transform / V7 SSA output<br/>register:0x0:4<br/>def O8<br/>selected bits [0,32&#41;"])
VF0_F_N1 -->|extract/compose / source bits &#91;32,64&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x4 / witnessed by psm_packed_lane_transform / O3 SUBPIECE<br/>ram:0x918000<br/>writes u_918110:4<br/>inputs XMM0_vector, 0x4:4| VF0_F_N0
VF0_F_N0 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / FLOAT_MULT / role payload / FLOAT_MULT computes result bits from the selected input / conservative support / witnessed by psm_packed_lane_transform / O4 FLOAT_MULT<br/>ram:0x918000<br/>writes u_918114:4<br/>inputs u_918110:4, 0x40000000:4| VF0_F_N2
VF0_F_N2 -->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;32,64&#41; / INSERT / role payload / INSERT composes the selected source bits into the destination interval / witnessed by psm_packed_lane_transform / O5 INSERT<br/>ram:0x918000<br/>writes register:0x108:16<br/>inputs XMM0_vector, u_918114:4, 0x20:4, 0x20:4| VF0_F_N3
VF0_F_N2 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / COPY / role payload / COPY / witnessed by psm_packed_lane_transform / O8 COPY<br/>ram:0x918000<br/>writes register:0x0:4<br/>inputs u_918114:4| VF0_F_N4
VF0_F_N3 -->|exact identity / source bits &#91;32,64&#41; to destination bits &#91;32,64&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by psm_packed_lane_transform / O7 STORE<br/>ram:0x918000<br/>inputs 0x1:8, u_918120:8, register:0x108:16| VF0_F_N5
class VF0_F_N1 valueFlowOrigin;
class VF0_F_N5 loadStoreOperation;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

