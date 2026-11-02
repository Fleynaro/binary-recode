# Global DFG Integration Report: ScalarGuardRebasesAcrossCallOnlyRelay

A guarded reader requires both an object discriminator and a scalar ABI selector. One caller passes the guarded selector unchanged through a call-only relay, another overwrites it, and a third extracts byte one and zero-extends it back to the ABI width. Exact copy, equality-safe affine +1, 32-bit wrapping +8, and same-width selector - 1 routes may create MAY field type constraints. A reversed constant - selector expression and partial extraction remain unsupported; the model retains an aggregate frontier for unresolved guarded projection. All arithmetic values remain computed and carry operation provenance.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["scalar_guarded_payload_reader<br/>ram:0x847100"])
CALL_F1(["scalar_guarded_payload_relay<br/>ram:0x847200"])
CALL_F2(["scalar_guard_matching_caller<br/>ram:0x847300"])
CALL_F3(["scalar_guard_changed_actual_caller<br/>ram:0x847400"])
CALL_F4(["scalar_guard_computed_actual_caller<br/>ram:0x847500"])
CALL_F5(["scalar_guard_affine_actual_caller<br/>ram:0x847600"])
CALL_F6(["scalar_guard_wrapping_affine_actual_caller<br/>ram:0x847700"])
CALL_F7(["scalar_guard_subtractive_affine_actual_caller<br/>ram:0x847800"])
CALL_F8(["scalar_guard_reversed_affine_actual_caller<br/>ram:0x847900"])
CALL_F1 -->|O1 at ram:0x847200 / direct| CALL_F0
CALL_F2 -->|O13 at ram:0x847307 / direct| CALL_F1
CALL_F3 -->|O13 at ram:0x847407 / direct| CALL_F1
CALL_F4 -->|O15 at ram:0x847509 / direct| CALL_F1
CALL_F5 -->|O14 at ram:0x847608 / direct| CALL_F1
CALL_F6 -->|O14 at ram:0x847708 / direct| CALL_F1
CALL_F7 -->|O14 at ram:0x847808 / direct| CALL_F1
CALL_F8 -->|O14 at ram:0x847908 / direct| CALL_F1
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
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-18b4a9560e7a10baf486f4a5752a44d971a582301c725e569f28884c90a640e4` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| scalar_guarded_payload_reader | none | no | none |
| scalar_guarded_payload_relay | none | no | none |
| scalar_guard_matching_caller | none | no | none |
| scalar_guard_changed_actual_caller | none | no | none |
| scalar_guard_computed_actual_caller | none | no | none |
| scalar_guard_affine_actual_caller | none | no | none |
| scalar_guard_wrapping_affine_actual_caller | none | no | none |
| scalar_guard_subtractive_affine_actual_caller | none | no | none |
| scalar_guard_reversed_affine_actual_caller | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| scalar_guarded_payload_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| scalar_guarded_payload_relay | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| scalar_guard_matching_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| scalar_guard_changed_actual_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| scalar_guard_computed_actual_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| scalar_guard_affine_actual_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| scalar_guard_wrapping_affine_actual_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| scalar_guard_subtractive_affine_actual_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| scalar_guard_reversed_affine_actual_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| scalar_guarded_payload_reader | ram:0x847100 | 5 | 11 | 16 | 0 | 2 | yes |
| scalar_guarded_payload_relay | ram:0x847200 | 2 | 2 | 2 | 1 | 0 | yes |
| scalar_guard_matching_caller | ram:0x847300 | 6 | 14 | 18 | 1 | 2 | yes |
| scalar_guard_changed_actual_caller | ram:0x847400 | 6 | 14 | 19 | 1 | 2 | yes |
| scalar_guard_computed_actual_caller | ram:0x847500 | 6 | 16 | 20 | 1 | 2 | yes |
| scalar_guard_affine_actual_caller | ram:0x847600 | 6 | 15 | 19 | 1 | 2 | yes |
| scalar_guard_wrapping_affine_actual_caller | ram:0x847700 | 6 | 15 | 20 | 1 | 2 | yes |
| scalar_guard_subtractive_affine_actual_caller | ram:0x847800 | 6 | 15 | 19 | 1 | 2 | yes |
| scalar_guard_reversed_affine_actual_caller | ram:0x847900 | 6 | 15 | 19 | 1 | 2 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0 | scalar_guarded_payload_reader | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0 | scalar_guarded_payload_reader | `register:0x10:4` | No direct callee LOAD supplied | local entry (`register:0x10:4`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |

## Function scalar_guarded_payload_reader

Entry: ram:0x847100; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int read_payload(Object *object, unsigned int selector) {
    if (object->tag != 1) return 0;
    if (selector != 7) return 0;
    return object->payload;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x847100 | 0 | INT_ADD | u_847200:8 | RCX, 0x8:8 |
| ram:0x847100 | 1 | LOAD | u_847208:4 | 0x1:8, u_847200:8 |
| ram:0x847100 | 2 | INT_EQUAL | u_847210:1 | u_847208:4, 0x1:4 |
| ram:0x847100 | 3 | CBRANCH | — | 0x847102:8, u_847210:1 |
| ram:0x847101 | 0 | RETURN | — | 0x0:4 |
| ram:0x847102 | 0 | INT_EQUAL | u_847218:1 | register:0x10:4, 0x7:4 |
| ram:0x847102 | 1 | CBRANCH | — | 0x847104:8, u_847218:1 |
| ram:0x847103 | 0 | RETURN | — | 0x0:4 |
| ram:0x847104 | 0 | INT_ADD | u_847220:8 | RCX, 0x10:8 |
| ram:0x847104 | 1 | LOAD | u_847228:4 | 0x1:8, u_847220:8 |
| ram:0x847104 | 2 | RETURN | — | u_847228:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x847100 … ram:0x847100\nops=4"]
F0_B2["B2\nram:0x847101 … ram:0x847101\nops=1"]
F0_B3["B3\nram:0x847102 … ram:0x847102\nops=2"]
F0_B4["B4\nram:0x847103 … ram:0x847103\nops=1"]
F0_B5["B5\nram:0x847104 … ram:0x847104\nops=3"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B3
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B3 -->|e4 taken / in-slot 0| F0_B5
F0_B3 -->|e5 fallthrough / in-slot 0| F0_B4
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_847208:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_847208:4] != 0x1:4 | no |
| e4 | B3 | 0 | B5 | 0 | taken | register:16:4 == 0x7:4 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | register:16:4 != 0x7:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V7["V7 local entry\nRCX"]
class F0_V7 entryPoint;
F0_V8["V8 constant\n0x8:8\n0x8"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x1:8\n0x1"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x1:4\n0x1"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x847102:8\n0x847102"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x0:4\n0x0"]
class F0_V12 constantValue;
F0_V13["V13 local entry\nregister:0x10:4"]
class F0_V13 entryPoint;
F0_V14["V14 constant\n0x7:4\n0x7"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x847104:8\n0x847104"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x10:8\n0x10"]
class F0_V16 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_EQUAL\nB1"]
F0_O4["O4 CBRANCH\nB1"]
F0_O5["O5 RETURN\nB2"]
F0_O6["O6 INT_EQUAL\nB3"]
F0_O7["O7 CBRANCH\nB3"]
F0_O8["O8 RETURN\nB4"]
F0_O9["O9 INT_ADD\nB5"]
F0_O10["O10 LOAD\nB5"]
class F0_O10 loadStoreOperation;
F0_O11["O11 RETURN\nB5"]
F0_V7 -->|input 0| F0_O1
F0_V8 -->|input 1| F0_O1
F0_V9 -->|input 0| F0_O2
F0_O1 -->|writes u_847200:8 / input 1| F0_O2
F0_O2 -->|writes u_847208:4 / input 0| F0_O3
F0_V10 -->|input 1| F0_O3
F0_V11 -->|input 0| F0_O4
F0_O3 -->|writes u_847210:1 / input 1| F0_O4
F0_V12 -->|input 0| F0_O5
F0_V13 -->|input 0| F0_O6
F0_V14 -->|input 1| F0_O6
F0_V15 -->|input 0| F0_O7
F0_O6 -->|writes u_847218:1 / input 1| F0_O7
F0_V12 -->|input 0| F0_O8
F0_V7 -->|input 0| F0_O9
F0_V16 -->|input 1| F0_O9
F0_V9 -->|input 0| F0_O10
F0_O9 -->|writes u_847220:8 / input 1| F0_O10
F0_O10 -->|writes u_847228:4 / input 0| F0_O11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x847100 + 0 | INT_ADD | V7, V8 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x847100 + 1 | LOAD | V9, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x847100 + 2 | INT_EQUAL | V2, V10 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x847100 + 3 | CBRANCH | V11, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x847101 + 0 | RETURN | V12 | — | (true && value:v2[u_847208:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x847102 + 0 | INT_EQUAL | V13, V14 | V4 | (true && value:v2[u_847208:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x847102 + 1 | CBRANCH | V15, V4 | — | (true && value:v2[u_847208:4] == 0x1:4) | exact under CFG |
| O8 | B4 | ram:0x847103 + 0 | RETURN | V12 | — | ((true && value:v2[u_847208:4] == 0x1:4) && register:16:4 != 0x7:4) | exact under CFG |
| O9 | B5 | ram:0x847104 + 0 | INT_ADD | V7, V16 | V5 | ((true && value:v2[u_847208:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
| O10 | B5 | ram:0x847104 + 1 | LOAD | V9, V5 | V6 | ((true && value:v2[u_847208:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
| O11 | B5 | ram:0x847104 + 2 | RETURN | V6 | — | ((true && value:v2[u_847208:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_847200:8 | O1 | — |  | yes |
| V2 | SSA output | u_847208:4 | O2 | — |  | yes |
| V3 | SSA output | u_847210:1 | O3 | — |  | yes |
| V4 | SSA output | u_847218:1 | O6 | — |  | yes |
| V5 | SSA output | u_847220:8 | O9 | — |  | yes |
| V6 | SSA output | u_847228:4 | O10 | — |  | yes |
| V7 | local entry | RCX | — | — |  | yes |
| V8 | constant | 0x8:8 | — | 0x8 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x1:4 | — | 0x1 |  | yes |
| V11 | constant | 0x847102:8 | — | 0x847102 |  | yes |
| V12 | constant | 0x0:4 | — | 0x0 |  | yes |
| V13 | local entry | register:0x10:4 | — | — |  | yes |
| V14 | constant | 0x7:4 | — | 0x7 |  | yes |
| V15 | constant | 0x847104:8 | — | 0x847104 |  | yes |
| V16 | constant | 0x10:8 | — | 0x10 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_847200:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_847208:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_847210:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O6 INT_EQUAL input[0] | V13 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O7 CBRANCH input[1] | V4 | u_847218:1 |
| RCX (register offset 0x8, 8 bytes) | O9 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 LOAD input[1] | V5 | u_847220:8 |
| RCX (register offset 0x8, 8 bytes) | O11 RETURN input[0] | V6 | u_847228:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | may read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O10 | LOAD | V5 | V6 | 4 | M1 | no |

## Function scalar_guarded_payload_relay

Entry: ram:0x847200; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int payload_relay(Object *object, unsigned int selector) {
    return read_payload(object, selector);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x847200 | 0 | CALL | — | 0x847100:8 |
| ram:0x847201 | 0 | RETURN | — | 0x0:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x847200 … ram:0x847200\nops=1"]
F1_B2["B2\nram:0x847201 … ram:0x847201\nops=1"]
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
F1_V1["V1 constant\n0x847100:8\n0x847100"]
class F1_V1 constantValue;
F1_V2["V2 constant\n0x0:4\n0x0"]
class F1_V2 constantValue;
F1_O1["O1 CALL\nB1"]
F1_O2["O2 RETURN\nB2"]
F1_V1 -->|input 0| F1_O1
F1_V2 -->|input 0| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x847200 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x847201 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x847100:8 | — | 0x847100 |  | yes |
| V2 | constant | 0x0:4 | — | 0x0 |  | yes |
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
| scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0 | 0 | O1 | V1 | 0x847100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function scalar_guard_matching_caller

Entry: ram:0x847300; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void matching_caller(Object *object, unsigned int selector) {
    if (object->tag == 1 && selector == 7) {
        object->payload = selector + 1;
        /* full-width register self-copy creates a new Low P-code value */
        selector = selector;
        payload_relay(object, selector);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x847300 | 0 | INT_ADD | u_847400:8 | RCX, 0x8:8 |
| ram:0x847300 | 1 | LOAD | u_847408:4 | 0x1:8, u_847400:8 |
| ram:0x847300 | 2 | INT_EQUAL | u_847410:1 | u_847408:4, 0x1:4 |
| ram:0x847300 | 3 | CBRANCH | — | 0x847302:8, u_847410:1 |
| ram:0x847301 | 0 | RETURN | — | 0x0:4 |
| ram:0x847302 | 0 | INT_EQUAL | u_847418:1 | register:0x10:4, 0x7:4 |
| ram:0x847302 | 1 | CBRANCH | — | 0x847304:8, u_847418:1 |
| ram:0x847303 | 0 | RETURN | — | 0x0:4 |
| ram:0x847304 | 0 | INT_ADD | u_847428:4 | register:0x10:4, 0x1:4 |
| ram:0x847305 | 0 | INT_ADD | u_847420:8 | RCX, 0x10:8 |
| ram:0x847305 | 1 | STORE | — | 0x1:8, u_847420:8, u_847428:4 |
| ram:0x847306 | 0 | COPY | register:0x10:4 | register:0x10:4 |
| ram:0x847307 | 0 | CALL | — | 0x847200:8 |
| ram:0x847308 | 0 | RETURN | — | 0x0:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x847300 … ram:0x847300\nops=4"]
F2_B2["B2\nram:0x847301 … ram:0x847301\nops=1"]
F2_B3["B3\nram:0x847302 … ram:0x847302\nops=2"]
F2_B4["B4\nram:0x847303 … ram:0x847303\nops=1"]
F2_B5["B5\nram:0x847304 … ram:0x847307\nops=5"]
F2_B6["B6\nram:0x847308 … ram:0x847308\nops=1"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 taken / in-slot 0| F2_B3
F2_B1 -->|e3 fallthrough / in-slot 0| F2_B2
F2_B3 -->|e4 taken / in-slot 0| F2_B5
F2_B3 -->|e5 fallthrough / in-slot 0| F2_B4
F2_B5 -->|e6 unconditional / in-slot 0| F2_B6
class F2_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_847408:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_847408:4] != 0x1:4 | no |
| e4 | B3 | 0 | B5 | 0 | taken | register:16:4 == 0x7:4 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | register:16:4 != 0x7:4 | no |
| e6 | B5 | 0 | B6 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F2_V7["V7 SSA output\nregister:0x10:4"]
F2_V8["V8 local entry\nRCX"]
class F2_V8 entryPoint;
F2_V9["V9 constant\n0x8:8\n0x8"]
class F2_V9 constantValue;
F2_V10["V10 constant\n0x1:8\n0x1"]
class F2_V10 constantValue;
F2_V11["V11 constant\n0x1:4\n0x1"]
class F2_V11 constantValue;
F2_V12["V12 constant\n0x847302:8\n0x847302"]
class F2_V12 constantValue;
F2_V13["V13 constant\n0x0:4\n0x0"]
class F2_V13 constantValue;
F2_V14["V14 local entry\nregister:0x10:4"]
class F2_V14 entryPoint;
F2_V15["V15 constant\n0x7:4\n0x7"]
class F2_V15 constantValue;
F2_V16["V16 constant\n0x847304:8\n0x847304"]
class F2_V16 constantValue;
F2_V17["V17 constant\n0x10:8\n0x10"]
class F2_V17 constantValue;
F2_V18["V18 constant\n0x847200:8\n0x847200"]
class F2_V18 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 INT_EQUAL\nB1"]
F2_O4["O4 CBRANCH\nB1"]
F2_O5["O5 RETURN\nB2"]
F2_O6["O6 INT_EQUAL\nB3"]
F2_O7["O7 CBRANCH\nB3"]
F2_O8["O8 RETURN\nB4"]
F2_O9["O9 INT_ADD\nB5"]
F2_O10["O10 INT_ADD\nB5"]
F2_O11["O11 STORE\nB5"]
class F2_O11 loadStoreOperation;
F2_O12["O12 COPY\nB5"]
F2_O13["O13 CALL\nB5"]
F2_O14["O14 RETURN\nB6"]
F2_V8 -->|input 0| F2_O1
F2_V9 -->|input 1| F2_O1
F2_V10 -->|input 0| F2_O2
F2_O1 -->|writes u_847400:8 / input 1| F2_O2
F2_O2 -->|writes u_847408:4 / input 0| F2_O3
F2_V11 -->|input 1| F2_O3
F2_V12 -->|input 0| F2_O4
F2_O3 -->|writes u_847410:1 / input 1| F2_O4
F2_V13 -->|input 0| F2_O5
F2_V14 -->|input 0| F2_O6
F2_V15 -->|input 1| F2_O6
F2_V16 -->|input 0| F2_O7
F2_O6 -->|writes u_847418:1 / input 1| F2_O7
F2_V13 -->|input 0| F2_O8
F2_V14 -->|input 0| F2_O9
F2_V11 -->|input 1| F2_O9
F2_V8 -->|input 0| F2_O10
F2_V17 -->|input 1| F2_O10
F2_V10 -->|input 0| F2_O11
F2_O10 -->|writes u_847420:8 / input 1| F2_O11
F2_O9 -->|writes u_847428:4 / input 2| F2_O11
F2_V14 -->|input 0| F2_O12
F2_O12 -->|writes register:0x10:4| F2_V7
F2_V18 -->|input 0| F2_O13
F2_V13 -->|input 0| F2_O14
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x847300 + 0 | INT_ADD | V8, V9 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x847300 + 1 | LOAD | V10, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x847300 + 2 | INT_EQUAL | V2, V11 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x847300 + 3 | CBRANCH | V12, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x847301 + 0 | RETURN | V13 | — | (true && value:v2[u_847408:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x847302 + 0 | INT_EQUAL | V14, V15 | V4 | (true && value:v2[u_847408:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x847302 + 1 | CBRANCH | V16, V4 | — | (true && value:v2[u_847408:4] == 0x1:4) | exact under CFG |
| O8 | B4 | ram:0x847303 + 0 | RETURN | V13 | — | ((true && value:v2[u_847408:4] == 0x1:4) && register:16:4 != 0x7:4) | exact under CFG |
| O9 | B5 | ram:0x847304 + 0 | INT_ADD | V14, V11 | V5 | ((true && value:v2[u_847408:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
| O10 | B5 | ram:0x847305 + 0 | INT_ADD | V8, V17 | V6 | ((true && value:v2[u_847408:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
| O11 | B5 | ram:0x847305 + 1 | STORE | V10, V6, V5 | — | ((true && value:v2[u_847408:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
| O12 | B5 | ram:0x847306 + 0 | COPY | V14 | V7 | ((true && value:v2[u_847408:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
| O13 | B5 | ram:0x847307 + 0 | CALL | V18 | — | ((true && value:v2[u_847408:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
| O14 | B6 | ram:0x847308 + 0 | RETURN | V13 | — | ((true && value:v2[u_847408:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_847400:8 | O1 | — |  | yes |
| V2 | SSA output | u_847408:4 | O2 | — |  | yes |
| V3 | SSA output | u_847410:1 | O3 | — |  | yes |
| V4 | SSA output | u_847418:1 | O6 | — |  | yes |
| V5 | SSA output | u_847428:4 | O9 | — |  | yes |
| V6 | SSA output | u_847420:8 | O10 | — |  | yes |
| V7 | SSA output | register:0x10:4 | O12 | — |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x8:8 | — | 0x8 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x1:4 | — | 0x1 |  | yes |
| V12 | constant | 0x847302:8 | — | 0x847302 |  | yes |
| V13 | constant | 0x0:4 | — | 0x0 |  | yes |
| V14 | local entry | register:0x10:4 | — | — |  | yes |
| V15 | constant | 0x7:4 | — | 0x7 |  | yes |
| V16 | constant | 0x847304:8 | — | 0x847304 |  | yes |
| V17 | constant | 0x10:8 | — | 0x10 |  | yes |
| V18 | constant | 0x847200:8 | — | 0x847200 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_847400:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_847408:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_847410:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O6 INT_EQUAL input[0] | V14 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O7 CBRANCH input[1] | V4 | u_847418:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O9 INT_ADD input[0] | V14 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O11 STORE input[1] | V6 | u_847420:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O11 STORE input[2] | V5 | u_847428:4 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O12 COPY input[0] | V14 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | may read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| scalar_guard_matching_caller@ram:8680192/g:3/call:8680199:0 | 0 | O13 | V18 | 0x847200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O11 | STORE | V6 | V5 | 4 | M1 | no |

## Function scalar_guard_changed_actual_caller

Entry: ram:0x847400; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void changed_actual_caller(Object *object, unsigned int selector) {
    if (object->tag == 1 && selector == 7) {
        object->payload = selector + 1;
        selector = 8;
        payload_relay(object, selector);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x847400 | 0 | INT_ADD | u_847500:8 | RCX, 0x8:8 |
| ram:0x847400 | 1 | LOAD | u_847508:4 | 0x1:8, u_847500:8 |
| ram:0x847400 | 2 | INT_EQUAL | u_847510:1 | u_847508:4, 0x1:4 |
| ram:0x847400 | 3 | CBRANCH | — | 0x847402:8, u_847510:1 |
| ram:0x847401 | 0 | RETURN | — | 0x0:4 |
| ram:0x847402 | 0 | INT_EQUAL | u_847518:1 | register:0x10:4, 0x7:4 |
| ram:0x847402 | 1 | CBRANCH | — | 0x847404:8, u_847518:1 |
| ram:0x847403 | 0 | RETURN | — | 0x0:4 |
| ram:0x847404 | 0 | INT_ADD | u_847528:4 | register:0x10:4, 0x1:4 |
| ram:0x847405 | 0 | INT_ADD | u_847520:8 | RCX, 0x10:8 |
| ram:0x847405 | 1 | STORE | — | 0x1:8, u_847520:8, u_847528:4 |
| ram:0x847406 | 0 | COPY | register:0x10:4 | 0x9:4 |
| ram:0x847407 | 0 | CALL | — | 0x847200:8 |
| ram:0x847408 | 0 | RETURN | — | 0x0:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0x847400 … ram:0x847400\nops=4"]
F3_B2["B2\nram:0x847401 … ram:0x847401\nops=1"]
F3_B3["B3\nram:0x847402 … ram:0x847402\nops=2"]
F3_B4["B4\nram:0x847403 … ram:0x847403\nops=1"]
F3_B5["B5\nram:0x847404 … ram:0x847407\nops=5"]
F3_B6["B6\nram:0x847408 … ram:0x847408\nops=1"]
F3_ENTRY -->|entry e1| F3_B1
F3_B1 -->|e2 taken / in-slot 0| F3_B3
F3_B1 -->|e3 fallthrough / in-slot 0| F3_B2
F3_B3 -->|e4 taken / in-slot 0| F3_B5
F3_B3 -->|e5 fallthrough / in-slot 0| F3_B4
F3_B5 -->|e6 unconditional / in-slot 0| F3_B6
class F3_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_847508:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_847508:4] != 0x1:4 | no |
| e4 | B3 | 0 | B5 | 0 | taken | register:16:4 == 0x7:4 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | register:16:4 != 0x7:4 | no |
| e6 | B5 | 0 | B6 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F3_V7["V7 SSA output\nregister:0x10:4"]
F3_V8["V8 local entry\nRCX"]
class F3_V8 entryPoint;
F3_V9["V9 constant\n0x8:8\n0x8"]
class F3_V9 constantValue;
F3_V10["V10 constant\n0x1:8\n0x1"]
class F3_V10 constantValue;
F3_V11["V11 constant\n0x1:4\n0x1"]
class F3_V11 constantValue;
F3_V12["V12 constant\n0x847402:8\n0x847402"]
class F3_V12 constantValue;
F3_V13["V13 constant\n0x0:4\n0x0"]
class F3_V13 constantValue;
F3_V14["V14 local entry\nregister:0x10:4"]
class F3_V14 entryPoint;
F3_V15["V15 constant\n0x7:4\n0x7"]
class F3_V15 constantValue;
F3_V16["V16 constant\n0x847404:8\n0x847404"]
class F3_V16 constantValue;
F3_V17["V17 constant\n0x10:8\n0x10"]
class F3_V17 constantValue;
F3_V18["V18 constant\n0x9:4\n0x9"]
class F3_V18 constantValue;
F3_V19["V19 constant\n0x847200:8\n0x847200"]
class F3_V19 constantValue;
F3_O1["O1 INT_ADD\nB1"]
F3_O2["O2 LOAD\nB1"]
class F3_O2 loadStoreOperation;
F3_O3["O3 INT_EQUAL\nB1"]
F3_O4["O4 CBRANCH\nB1"]
F3_O5["O5 RETURN\nB2"]
F3_O6["O6 INT_EQUAL\nB3"]
F3_O7["O7 CBRANCH\nB3"]
F3_O8["O8 RETURN\nB4"]
F3_O9["O9 INT_ADD\nB5"]
F3_O10["O10 INT_ADD\nB5"]
F3_O11["O11 STORE\nB5"]
class F3_O11 loadStoreOperation;
F3_O12["O12 COPY\nB5"]
F3_O13["O13 CALL\nB5"]
F3_O14["O14 RETURN\nB6"]
F3_V8 -->|input 0| F3_O1
F3_V9 -->|input 1| F3_O1
F3_V10 -->|input 0| F3_O2
F3_O1 -->|writes u_847500:8 / input 1| F3_O2
F3_O2 -->|writes u_847508:4 / input 0| F3_O3
F3_V11 -->|input 1| F3_O3
F3_V12 -->|input 0| F3_O4
F3_O3 -->|writes u_847510:1 / input 1| F3_O4
F3_V13 -->|input 0| F3_O5
F3_V14 -->|input 0| F3_O6
F3_V15 -->|input 1| F3_O6
F3_V16 -->|input 0| F3_O7
F3_O6 -->|writes u_847518:1 / input 1| F3_O7
F3_V13 -->|input 0| F3_O8
F3_V14 -->|input 0| F3_O9
F3_V11 -->|input 1| F3_O9
F3_V8 -->|input 0| F3_O10
F3_V17 -->|input 1| F3_O10
F3_V10 -->|input 0| F3_O11
F3_O10 -->|writes u_847520:8 / input 1| F3_O11
F3_O9 -->|writes u_847528:4 / input 2| F3_O11
F3_V18 -->|input 0| F3_O12
F3_O12 -->|writes register:0x10:4| F3_V7
F3_V19 -->|input 0| F3_O13
F3_V13 -->|input 0| F3_O14
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x847400 + 0 | INT_ADD | V8, V9 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x847400 + 1 | LOAD | V10, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x847400 + 2 | INT_EQUAL | V2, V11 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x847400 + 3 | CBRANCH | V12, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x847401 + 0 | RETURN | V13 | — | (true && value:v2[u_847508:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x847402 + 0 | INT_EQUAL | V14, V15 | V4 | (true && value:v2[u_847508:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x847402 + 1 | CBRANCH | V16, V4 | — | (true && value:v2[u_847508:4] == 0x1:4) | exact under CFG |
| O8 | B4 | ram:0x847403 + 0 | RETURN | V13 | — | ((true && value:v2[u_847508:4] == 0x1:4) && register:16:4 != 0x7:4) | exact under CFG |
| O9 | B5 | ram:0x847404 + 0 | INT_ADD | V14, V11 | V5 | ((true && value:v2[u_847508:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
| O10 | B5 | ram:0x847405 + 0 | INT_ADD | V8, V17 | V6 | ((true && value:v2[u_847508:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
| O11 | B5 | ram:0x847405 + 1 | STORE | V10, V6, V5 | — | ((true && value:v2[u_847508:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
| O12 | B5 | ram:0x847406 + 0 | COPY | V18 | V7 | ((true && value:v2[u_847508:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
| O13 | B5 | ram:0x847407 + 0 | CALL | V19 | — | ((true && value:v2[u_847508:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
| O14 | B6 | ram:0x847408 + 0 | RETURN | V13 | — | ((true && value:v2[u_847508:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_847500:8 | O1 | — |  | yes |
| V2 | SSA output | u_847508:4 | O2 | — |  | yes |
| V3 | SSA output | u_847510:1 | O3 | — |  | yes |
| V4 | SSA output | u_847518:1 | O6 | — |  | yes |
| V5 | SSA output | u_847528:4 | O9 | — |  | yes |
| V6 | SSA output | u_847520:8 | O10 | — |  | yes |
| V7 | SSA output | register:0x10:4 | O12 | — |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x8:8 | — | 0x8 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x1:4 | — | 0x1 |  | yes |
| V12 | constant | 0x847402:8 | — | 0x847402 |  | yes |
| V13 | constant | 0x0:4 | — | 0x0 |  | yes |
| V14 | local entry | register:0x10:4 | — | — |  | yes |
| V15 | constant | 0x7:4 | — | 0x7 |  | yes |
| V16 | constant | 0x847404:8 | — | 0x847404 |  | yes |
| V17 | constant | 0x10:8 | — | 0x10 |  | yes |
| V18 | constant | 0x9:4 | — | 0x9 |  | yes |
| V19 | constant | 0x847200:8 | — | 0x847200 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_847500:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_847508:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_847510:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O6 INT_EQUAL input[0] | V14 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O7 CBRANCH input[1] | V4 | u_847518:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O9 INT_ADD input[0] | V14 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O11 STORE input[1] | V6 | u_847520:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O11 STORE input[2] | V5 | u_847528:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | may read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| scalar_guard_changed_actual_caller@ram:8680448/g:4/call:8680455:0 | 0 | O13 | V19 | 0x847200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O11 | STORE | V6 | V5 | 4 | M1 | no |

## Function scalar_guard_computed_actual_caller

Entry: ram:0x847500; local graph revision: 5; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void computed_actual_caller(Object *object, unsigned int selector) {
    if (object->tag == 1 && selector == 7) {
        object->payload = selector + 1;
        unsigned int selector_copy = selector;
        /* Low P-code extracts byte one, then zero-extends it back to the ABI width. */
        payload_relay(object, (unsigned int)(unsigned char)(selector_copy >> 8U));
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x847500 | 0 | INT_ADD | u_847600:8 | RCX, 0x8:8 |
| ram:0x847500 | 1 | LOAD | u_847608:4 | 0x1:8, u_847600:8 |
| ram:0x847500 | 2 | INT_EQUAL | u_847610:1 | u_847608:4, 0x1:4 |
| ram:0x847500 | 3 | CBRANCH | — | 0x847502:8, u_847610:1 |
| ram:0x847501 | 0 | RETURN | — | 0x0:4 |
| ram:0x847502 | 0 | INT_EQUAL | u_847618:1 | register:0x10:4, 0x7:4 |
| ram:0x847502 | 1 | CBRANCH | — | 0x847504:8, u_847618:1 |
| ram:0x847503 | 0 | RETURN | — | 0x0:4 |
| ram:0x847504 | 0 | INT_ADD | u_847628:4 | register:0x10:4, 0x1:4 |
| ram:0x847505 | 0 | INT_ADD | u_847620:8 | RCX, 0x10:8 |
| ram:0x847505 | 1 | STORE | — | 0x1:8, u_847620:8, u_847628:4 |
| ram:0x847506 | 0 | COPY | u_847634:4 | register:0x10:4 |
| ram:0x847507 | 0 | SUBPIECE | u_847630:1 | u_847634:4, 0x1:4 |
| ram:0x847508 | 0 | INT_ZEXT | register:0x10:4 | u_847630:1 |
| ram:0x847509 | 0 | CALL | — | 0x847200:8 |
| ram:0x84750a | 0 | RETURN | — | 0x0:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F4_ENTRY([function entry])
F4_B1["B1\nram:0x847500 … ram:0x847500\nops=4"]
F4_B2["B2\nram:0x847501 … ram:0x847501\nops=1"]
F4_B3["B3\nram:0x847502 … ram:0x847502\nops=2"]
F4_B4["B4\nram:0x847503 … ram:0x847503\nops=1"]
F4_B5["B5\nram:0x847504 … ram:0x847509\nops=7"]
F4_B6["B6\nram:0x84750a … ram:0x84750a\nops=1"]
F4_ENTRY -->|entry e1| F4_B1
F4_B1 -->|e2 taken / in-slot 0| F4_B3
F4_B1 -->|e3 fallthrough / in-slot 0| F4_B2
F4_B3 -->|e4 taken / in-slot 0| F4_B5
F4_B3 -->|e5 fallthrough / in-slot 0| F4_B4
F4_B5 -->|e6 unconditional / in-slot 0| F4_B6
class F4_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_847608:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_847608:4] != 0x1:4 | no |
| e4 | B3 | 0 | B5 | 0 | taken | register:16:4 == 0x7:4 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | register:16:4 != 0x7:4 | no |
| e6 | B5 | 0 | B6 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F4_V9["V9 SSA output\nregister:0x10:4"]
F4_V10["V10 local entry\nRCX"]
class F4_V10 entryPoint;
F4_V11["V11 constant\n0x8:8\n0x8"]
class F4_V11 constantValue;
F4_V12["V12 constant\n0x1:8\n0x1"]
class F4_V12 constantValue;
F4_V13["V13 constant\n0x1:4\n0x1"]
class F4_V13 constantValue;
F4_V14["V14 constant\n0x847502:8\n0x847502"]
class F4_V14 constantValue;
F4_V15["V15 constant\n0x0:4\n0x0"]
class F4_V15 constantValue;
F4_V16["V16 local entry\nregister:0x10:4"]
class F4_V16 entryPoint;
F4_V17["V17 constant\n0x7:4\n0x7"]
class F4_V17 constantValue;
F4_V18["V18 constant\n0x847504:8\n0x847504"]
class F4_V18 constantValue;
F4_V19["V19 constant\n0x10:8\n0x10"]
class F4_V19 constantValue;
F4_V20["V20 constant\n0x847200:8\n0x847200"]
class F4_V20 constantValue;
F4_O1["O1 INT_ADD\nB1"]
F4_O2["O2 LOAD\nB1"]
class F4_O2 loadStoreOperation;
F4_O3["O3 INT_EQUAL\nB1"]
F4_O4["O4 CBRANCH\nB1"]
F4_O5["O5 RETURN\nB2"]
F4_O6["O6 INT_EQUAL\nB3"]
F4_O7["O7 CBRANCH\nB3"]
F4_O8["O8 RETURN\nB4"]
F4_O9["O9 INT_ADD\nB5"]
F4_O10["O10 INT_ADD\nB5"]
F4_O11["O11 STORE\nB5"]
class F4_O11 loadStoreOperation;
F4_O12["O12 COPY\nB5"]
F4_O13["O13 SUBPIECE\nB5"]
F4_O14["O14 INT_ZEXT\nB5"]
F4_O15["O15 CALL\nB5"]
F4_O16["O16 RETURN\nB6"]
F4_V10 -->|input 0| F4_O1
F4_V11 -->|input 1| F4_O1
F4_V12 -->|input 0| F4_O2
F4_O1 -->|writes u_847600:8 / input 1| F4_O2
F4_O2 -->|writes u_847608:4 / input 0| F4_O3
F4_V13 -->|input 1| F4_O3
F4_V14 -->|input 0| F4_O4
F4_O3 -->|writes u_847610:1 / input 1| F4_O4
F4_V15 -->|input 0| F4_O5
F4_V16 -->|input 0| F4_O6
F4_V17 -->|input 1| F4_O6
F4_V18 -->|input 0| F4_O7
F4_O6 -->|writes u_847618:1 / input 1| F4_O7
F4_V15 -->|input 0| F4_O8
F4_V16 -->|input 0| F4_O9
F4_V13 -->|input 1| F4_O9
F4_V10 -->|input 0| F4_O10
F4_V19 -->|input 1| F4_O10
F4_V12 -->|input 0| F4_O11
F4_O10 -->|writes u_847620:8 / input 1| F4_O11
F4_O9 -->|writes u_847628:4 / input 2| F4_O11
F4_V16 -->|input 0| F4_O12
F4_O12 -->|writes u_847634:4 / input 0| F4_O13
F4_V13 -->|input 1| F4_O13
F4_O13 -->|writes u_847630:1 / input 0| F4_O14
F4_O14 -->|writes register:0x10:4| F4_V9
F4_V20 -->|input 0| F4_O15
F4_V15 -->|input 0| F4_O16
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x847500 + 0 | INT_ADD | V10, V11 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x847500 + 1 | LOAD | V12, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x847500 + 2 | INT_EQUAL | V2, V13 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x847500 + 3 | CBRANCH | V14, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x847501 + 0 | RETURN | V15 | — | (true && value:v2[u_847608:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x847502 + 0 | INT_EQUAL | V16, V17 | V4 | (true && value:v2[u_847608:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x847502 + 1 | CBRANCH | V18, V4 | — | (true && value:v2[u_847608:4] == 0x1:4) | exact under CFG |
| O8 | B4 | ram:0x847503 + 0 | RETURN | V15 | — | ((true && value:v2[u_847608:4] == 0x1:4) && register:16:4 != 0x7:4) | exact under CFG |
| O9 | B5 | ram:0x847504 + 0 | INT_ADD | V16, V13 | V5 | ((true && value:v2[u_847608:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
| O10 | B5 | ram:0x847505 + 0 | INT_ADD | V10, V19 | V6 | ((true && value:v2[u_847608:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
| O11 | B5 | ram:0x847505 + 1 | STORE | V12, V6, V5 | — | ((true && value:v2[u_847608:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
| O12 | B5 | ram:0x847506 + 0 | COPY | V16 | V7 | ((true && value:v2[u_847608:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
| O13 | B5 | ram:0x847507 + 0 | SUBPIECE | V7, V13 | V8 | ((true && value:v2[u_847608:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
| O14 | B5 | ram:0x847508 + 0 | INT_ZEXT | V8 | V9 | ((true && value:v2[u_847608:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
| O15 | B5 | ram:0x847509 + 0 | CALL | V20 | — | ((true && value:v2[u_847608:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
| O16 | B6 | ram:0x84750a + 0 | RETURN | V15 | — | ((true && value:v2[u_847608:4] == 0x1:4) && register:16:4 == 0x7:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_847600:8 | O1 | — |  | yes |
| V2 | SSA output | u_847608:4 | O2 | — |  | yes |
| V3 | SSA output | u_847610:1 | O3 | — |  | yes |
| V4 | SSA output | u_847618:1 | O6 | — |  | yes |
| V5 | SSA output | u_847628:4 | O9 | — |  | yes |
| V6 | SSA output | u_847620:8 | O10 | — |  | yes |
| V7 | SSA output | u_847634:4 | O12 | — |  | yes |
| V8 | SSA output | u_847630:1 | O13 | — |  | yes |
| V9 | SSA output | register:0x10:4 | O14 | — |  | yes |
| V10 | local entry | RCX | — | — |  | yes |
| V11 | constant | 0x8:8 | — | 0x8 |  | yes |
| V12 | constant | 0x1:8 | — | 0x1 |  | yes |
| V13 | constant | 0x1:4 | — | 0x1 |  | yes |
| V14 | constant | 0x847502:8 | — | 0x847502 |  | yes |
| V15 | constant | 0x0:4 | — | 0x0 |  | yes |
| V16 | local entry | register:0x10:4 | — | — |  | yes |
| V17 | constant | 0x7:4 | — | 0x7 |  | yes |
| V18 | constant | 0x847504:8 | — | 0x847504 |  | yes |
| V19 | constant | 0x10:8 | — | 0x10 |  | yes |
| V20 | constant | 0x847200:8 | — | 0x847200 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V10 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_847600:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_847608:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_847610:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O6 INT_EQUAL input[0] | V16 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O7 CBRANCH input[1] | V4 | u_847618:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O9 INT_ADD input[0] | V16 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 INT_ADD input[0] | V10 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O11 STORE input[1] | V6 | u_847620:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O11 STORE input[2] | V5 | u_847628:4 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O12 COPY input[0] | V16 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O13 SUBPIECE input[0] | V7 | u_847634:4 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O14 INT_ZEXT input[0] | V8 | u_847630:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | may read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| scalar_guard_computed_actual_caller@ram:8680704/g:5/call:8680713:0 | 0 | O15 | V20 | 0x847200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O11 | STORE | V6 | V5 | 4 | M1 | no |

## Function scalar_guard_affine_actual_caller

Entry: ram:0x847600; local graph revision: 6; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void affine_actual_caller(Object *object, unsigned int selector) {
    if (object->tag == 1 && selector == 6) {
        object->payload = selector + 1;
        /* The call-only relay forwards this full-width INT_ADD result to the reader. */
        payload_relay(object, selector + 1);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x847600 | 0 | INT_ADD | u_847700:8 | RCX, 0x8:8 |
| ram:0x847600 | 1 | LOAD | u_847708:4 | 0x1:8, u_847700:8 |
| ram:0x847600 | 2 | INT_EQUAL | u_847710:1 | u_847708:4, 0x1:4 |
| ram:0x847600 | 3 | CBRANCH | — | 0x847602:8, u_847710:1 |
| ram:0x847601 | 0 | RETURN | — | 0x0:4 |
| ram:0x847602 | 0 | INT_EQUAL | u_847718:1 | register:0x10:4, 0x6:4 |
| ram:0x847602 | 1 | CBRANCH | — | 0x847604:8, u_847718:1 |
| ram:0x847603 | 0 | RETURN | — | 0x0:4 |
| ram:0x847604 | 0 | INT_ADD | u_847728:4 | register:0x10:4, 0x1:4 |
| ram:0x847605 | 0 | INT_ADD | u_847720:8 | RCX, 0x10:8 |
| ram:0x847605 | 1 | STORE | — | 0x1:8, u_847720:8, u_847728:4 |
| ram:0x847606 | 0 | COPY | u_84773c:4 | register:0x10:4 |
| ram:0x847607 | 0 | INT_ADD | register:0x10:4 | u_84773c:4, 0x1:4 |
| ram:0x847608 | 0 | CALL | — | 0x847200:8 |
| ram:0x847609 | 0 | RETURN | — | 0x0:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F5_ENTRY([function entry])
F5_B1["B1\nram:0x847600 … ram:0x847600\nops=4"]
F5_B2["B2\nram:0x847601 … ram:0x847601\nops=1"]
F5_B3["B3\nram:0x847602 … ram:0x847602\nops=2"]
F5_B4["B4\nram:0x847603 … ram:0x847603\nops=1"]
F5_B5["B5\nram:0x847604 … ram:0x847608\nops=6"]
F5_B6["B6\nram:0x847609 … ram:0x847609\nops=1"]
F5_ENTRY -->|entry e1| F5_B1
F5_B1 -->|e2 taken / in-slot 0| F5_B3
F5_B1 -->|e3 fallthrough / in-slot 0| F5_B2
F5_B3 -->|e4 taken / in-slot 0| F5_B5
F5_B3 -->|e5 fallthrough / in-slot 0| F5_B4
F5_B5 -->|e6 unconditional / in-slot 0| F5_B6
class F5_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_847708:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_847708:4] != 0x1:4 | no |
| e4 | B3 | 0 | B5 | 0 | taken | register:16:4 == 0x6:4 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | register:16:4 != 0x6:4 | no |
| e6 | B5 | 0 | B6 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F5_V8["V8 SSA output\nregister:0x10:4"]
F5_V9["V9 local entry\nRCX"]
class F5_V9 entryPoint;
F5_V10["V10 constant\n0x8:8\n0x8"]
class F5_V10 constantValue;
F5_V11["V11 constant\n0x1:8\n0x1"]
class F5_V11 constantValue;
F5_V12["V12 constant\n0x1:4\n0x1"]
class F5_V12 constantValue;
F5_V13["V13 constant\n0x847602:8\n0x847602"]
class F5_V13 constantValue;
F5_V14["V14 constant\n0x0:4\n0x0"]
class F5_V14 constantValue;
F5_V15["V15 local entry\nregister:0x10:4"]
class F5_V15 entryPoint;
F5_V16["V16 constant\n0x6:4\n0x6"]
class F5_V16 constantValue;
F5_V17["V17 constant\n0x847604:8\n0x847604"]
class F5_V17 constantValue;
F5_V18["V18 constant\n0x10:8\n0x10"]
class F5_V18 constantValue;
F5_V19["V19 constant\n0x847200:8\n0x847200"]
class F5_V19 constantValue;
F5_O1["O1 INT_ADD\nB1"]
F5_O2["O2 LOAD\nB1"]
class F5_O2 loadStoreOperation;
F5_O3["O3 INT_EQUAL\nB1"]
F5_O4["O4 CBRANCH\nB1"]
F5_O5["O5 RETURN\nB2"]
F5_O6["O6 INT_EQUAL\nB3"]
F5_O7["O7 CBRANCH\nB3"]
F5_O8["O8 RETURN\nB4"]
F5_O9["O9 INT_ADD\nB5"]
F5_O10["O10 INT_ADD\nB5"]
F5_O11["O11 STORE\nB5"]
class F5_O11 loadStoreOperation;
F5_O12["O12 COPY\nB5"]
F5_O13["O13 INT_ADD\nB5"]
F5_O14["O14 CALL\nB5"]
F5_O15["O15 RETURN\nB6"]
F5_V9 -->|input 0| F5_O1
F5_V10 -->|input 1| F5_O1
F5_V11 -->|input 0| F5_O2
F5_O1 -->|writes u_847700:8 / input 1| F5_O2
F5_O2 -->|writes u_847708:4 / input 0| F5_O3
F5_V12 -->|input 1| F5_O3
F5_V13 -->|input 0| F5_O4
F5_O3 -->|writes u_847710:1 / input 1| F5_O4
F5_V14 -->|input 0| F5_O5
F5_V15 -->|input 0| F5_O6
F5_V16 -->|input 1| F5_O6
F5_V17 -->|input 0| F5_O7
F5_O6 -->|writes u_847718:1 / input 1| F5_O7
F5_V14 -->|input 0| F5_O8
F5_V15 -->|input 0| F5_O9
F5_V12 -->|input 1| F5_O9
F5_V9 -->|input 0| F5_O10
F5_V18 -->|input 1| F5_O10
F5_V11 -->|input 0| F5_O11
F5_O10 -->|writes u_847720:8 / input 1| F5_O11
F5_O9 -->|writes u_847728:4 / input 2| F5_O11
F5_V15 -->|input 0| F5_O12
F5_O12 -->|writes u_84773c:4 / input 0| F5_O13
F5_V12 -->|input 1| F5_O13
F5_O13 -->|writes register:0x10:4| F5_V8
F5_V19 -->|input 0| F5_O14
F5_V14 -->|input 0| F5_O15
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x847600 + 0 | INT_ADD | V9, V10 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x847600 + 1 | LOAD | V11, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x847600 + 2 | INT_EQUAL | V2, V12 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x847600 + 3 | CBRANCH | V13, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x847601 + 0 | RETURN | V14 | — | (true && value:v2[u_847708:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x847602 + 0 | INT_EQUAL | V15, V16 | V4 | (true && value:v2[u_847708:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x847602 + 1 | CBRANCH | V17, V4 | — | (true && value:v2[u_847708:4] == 0x1:4) | exact under CFG |
| O8 | B4 | ram:0x847603 + 0 | RETURN | V14 | — | ((true && value:v2[u_847708:4] == 0x1:4) && register:16:4 != 0x6:4) | exact under CFG |
| O9 | B5 | ram:0x847604 + 0 | INT_ADD | V15, V12 | V5 | ((true && value:v2[u_847708:4] == 0x1:4) && register:16:4 == 0x6:4) | exact under CFG |
| O10 | B5 | ram:0x847605 + 0 | INT_ADD | V9, V18 | V6 | ((true && value:v2[u_847708:4] == 0x1:4) && register:16:4 == 0x6:4) | exact under CFG |
| O11 | B5 | ram:0x847605 + 1 | STORE | V11, V6, V5 | — | ((true && value:v2[u_847708:4] == 0x1:4) && register:16:4 == 0x6:4) | exact under CFG |
| O12 | B5 | ram:0x847606 + 0 | COPY | V15 | V7 | ((true && value:v2[u_847708:4] == 0x1:4) && register:16:4 == 0x6:4) | exact under CFG |
| O13 | B5 | ram:0x847607 + 0 | INT_ADD | V7, V12 | V8 | ((true && value:v2[u_847708:4] == 0x1:4) && register:16:4 == 0x6:4) | exact under CFG |
| O14 | B5 | ram:0x847608 + 0 | CALL | V19 | — | ((true && value:v2[u_847708:4] == 0x1:4) && register:16:4 == 0x6:4) | exact under CFG |
| O15 | B6 | ram:0x847609 + 0 | RETURN | V14 | — | ((true && value:v2[u_847708:4] == 0x1:4) && register:16:4 == 0x6:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_847700:8 | O1 | — |  | yes |
| V2 | SSA output | u_847708:4 | O2 | — |  | yes |
| V3 | SSA output | u_847710:1 | O3 | — |  | yes |
| V4 | SSA output | u_847718:1 | O6 | — |  | yes |
| V5 | SSA output | u_847728:4 | O9 | — |  | yes |
| V6 | SSA output | u_847720:8 | O10 | — |  | yes |
| V7 | SSA output | u_84773c:4 | O12 | — |  | yes |
| V8 | SSA output | register:0x10:4 | O13 | — |  | yes |
| V9 | local entry | RCX | — | — |  | yes |
| V10 | constant | 0x8:8 | — | 0x8 |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
| V12 | constant | 0x1:4 | — | 0x1 |  | yes |
| V13 | constant | 0x847602:8 | — | 0x847602 |  | yes |
| V14 | constant | 0x0:4 | — | 0x0 |  | yes |
| V15 | local entry | register:0x10:4 | — | — |  | yes |
| V16 | constant | 0x6:4 | — | 0x6 |  | yes |
| V17 | constant | 0x847604:8 | — | 0x847604 |  | yes |
| V18 | constant | 0x10:8 | — | 0x10 |  | yes |
| V19 | constant | 0x847200:8 | — | 0x847200 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_847700:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_847708:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_847710:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O6 INT_EQUAL input[0] | V15 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O7 CBRANCH input[1] | V4 | u_847718:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O9 INT_ADD input[0] | V15 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 INT_ADD input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O11 STORE input[1] | V6 | u_847720:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O11 STORE input[2] | V5 | u_847728:4 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O12 COPY input[0] | V15 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O13 INT_ADD input[0] | V7 | u_84773c:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | may read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| scalar_guard_affine_actual_caller@ram:8680960/g:6/call:8680968:0 | 0 | O14 | V19 | 0x847200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O11 | STORE | V6 | V5 | 4 | M1 | no |

## Function scalar_guard_wrapping_affine_actual_caller

Entry: ram:0x847700; local graph revision: 7; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void wrapping_affine_actual_caller(Object *object, uint32_t selector) {
    if (object->tag == 1 && selector == UINT32_MAX) {
        object->payload = selector + 1;
        /* The 32-bit call actual wraps: UINT32_MAX + 8 == 7. */
        payload_relay(object, selector + 8);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x847700 | 0 | INT_ADD | u_847800:8 | RCX, 0x8:8 |
| ram:0x847700 | 1 | LOAD | u_847808:4 | 0x1:8, u_847800:8 |
| ram:0x847700 | 2 | INT_EQUAL | u_847810:1 | u_847808:4, 0x1:4 |
| ram:0x847700 | 3 | CBRANCH | — | 0x847702:8, u_847810:1 |
| ram:0x847701 | 0 | RETURN | — | 0x0:4 |
| ram:0x847702 | 0 | INT_EQUAL | u_847818:1 | register:0x10:4, 0xffffffff:4 |
| ram:0x847702 | 1 | CBRANCH | — | 0x847704:8, u_847818:1 |
| ram:0x847703 | 0 | RETURN | — | 0x0:4 |
| ram:0x847704 | 0 | INT_ADD | u_847828:4 | register:0x10:4, 0x1:4 |
| ram:0x847705 | 0 | INT_ADD | u_847820:8 | RCX, 0x10:8 |
| ram:0x847705 | 1 | STORE | — | 0x1:8, u_847820:8, u_847828:4 |
| ram:0x847706 | 0 | COPY | u_84783c:4 | register:0x10:4 |
| ram:0x847707 | 0 | INT_ADD | register:0x10:4 | u_84783c:4, 0x8:4 |
| ram:0x847708 | 0 | CALL | — | 0x847200:8 |
| ram:0x847709 | 0 | RETURN | — | 0x0:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F6_ENTRY([function entry])
F6_B1["B1\nram:0x847700 … ram:0x847700\nops=4"]
F6_B2["B2\nram:0x847701 … ram:0x847701\nops=1"]
F6_B3["B3\nram:0x847702 … ram:0x847702\nops=2"]
F6_B4["B4\nram:0x847703 … ram:0x847703\nops=1"]
F6_B5["B5\nram:0x847704 … ram:0x847708\nops=6"]
F6_B6["B6\nram:0x847709 … ram:0x847709\nops=1"]
F6_ENTRY -->|entry e1| F6_B1
F6_B1 -->|e2 taken / in-slot 0| F6_B3
F6_B1 -->|e3 fallthrough / in-slot 0| F6_B2
F6_B3 -->|e4 taken / in-slot 0| F6_B5
F6_B3 -->|e5 fallthrough / in-slot 0| F6_B4
F6_B5 -->|e6 unconditional / in-slot 0| F6_B6
class F6_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_847808:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_847808:4] != 0x1:4 | no |
| e4 | B3 | 0 | B5 | 0 | taken | register:16:4 == 0xffffffff:4 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | register:16:4 != 0xffffffff:4 | no |
| e6 | B5 | 0 | B6 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F6_V8["V8 SSA output\nregister:0x10:4"]
F6_V9["V9 local entry\nRCX"]
class F6_V9 entryPoint;
F6_V10["V10 constant\n0x8:8\n0x8"]
class F6_V10 constantValue;
F6_V11["V11 constant\n0x1:8\n0x1"]
class F6_V11 constantValue;
F6_V12["V12 constant\n0x1:4\n0x1"]
class F6_V12 constantValue;
F6_V13["V13 constant\n0x847702:8\n0x847702"]
class F6_V13 constantValue;
F6_V14["V14 constant\n0x0:4\n0x0"]
class F6_V14 constantValue;
F6_V15["V15 local entry\nregister:0x10:4"]
class F6_V15 entryPoint;
F6_V16["V16 constant\n0xffffffff:4\n0xffffffff"]
class F6_V16 constantValue;
F6_V17["V17 constant\n0x847704:8\n0x847704"]
class F6_V17 constantValue;
F6_V18["V18 constant\n0x10:8\n0x10"]
class F6_V18 constantValue;
F6_V19["V19 constant\n0x8:4\n0x8"]
class F6_V19 constantValue;
F6_V20["V20 constant\n0x847200:8\n0x847200"]
class F6_V20 constantValue;
F6_O1["O1 INT_ADD\nB1"]
F6_O2["O2 LOAD\nB1"]
class F6_O2 loadStoreOperation;
F6_O3["O3 INT_EQUAL\nB1"]
F6_O4["O4 CBRANCH\nB1"]
F6_O5["O5 RETURN\nB2"]
F6_O6["O6 INT_EQUAL\nB3"]
F6_O7["O7 CBRANCH\nB3"]
F6_O8["O8 RETURN\nB4"]
F6_O9["O9 INT_ADD\nB5"]
F6_O10["O10 INT_ADD\nB5"]
F6_O11["O11 STORE\nB5"]
class F6_O11 loadStoreOperation;
F6_O12["O12 COPY\nB5"]
F6_O13["O13 INT_ADD\nB5"]
F6_O14["O14 CALL\nB5"]
F6_O15["O15 RETURN\nB6"]
F6_V9 -->|input 0| F6_O1
F6_V10 -->|input 1| F6_O1
F6_V11 -->|input 0| F6_O2
F6_O1 -->|writes u_847800:8 / input 1| F6_O2
F6_O2 -->|writes u_847808:4 / input 0| F6_O3
F6_V12 -->|input 1| F6_O3
F6_V13 -->|input 0| F6_O4
F6_O3 -->|writes u_847810:1 / input 1| F6_O4
F6_V14 -->|input 0| F6_O5
F6_V15 -->|input 0| F6_O6
F6_V16 -->|input 1| F6_O6
F6_V17 -->|input 0| F6_O7
F6_O6 -->|writes u_847818:1 / input 1| F6_O7
F6_V14 -->|input 0| F6_O8
F6_V15 -->|input 0| F6_O9
F6_V12 -->|input 1| F6_O9
F6_V9 -->|input 0| F6_O10
F6_V18 -->|input 1| F6_O10
F6_V11 -->|input 0| F6_O11
F6_O10 -->|writes u_847820:8 / input 1| F6_O11
F6_O9 -->|writes u_847828:4 / input 2| F6_O11
F6_V15 -->|input 0| F6_O12
F6_O12 -->|writes u_84783c:4 / input 0| F6_O13
F6_V19 -->|input 1| F6_O13
F6_O13 -->|writes register:0x10:4| F6_V8
F6_V20 -->|input 0| F6_O14
F6_V14 -->|input 0| F6_O15
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x847700 + 0 | INT_ADD | V9, V10 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x847700 + 1 | LOAD | V11, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x847700 + 2 | INT_EQUAL | V2, V12 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x847700 + 3 | CBRANCH | V13, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x847701 + 0 | RETURN | V14 | — | (true && value:v2[u_847808:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x847702 + 0 | INT_EQUAL | V15, V16 | V4 | (true && value:v2[u_847808:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x847702 + 1 | CBRANCH | V17, V4 | — | (true && value:v2[u_847808:4] == 0x1:4) | exact under CFG |
| O8 | B4 | ram:0x847703 + 0 | RETURN | V14 | — | ((true && value:v2[u_847808:4] == 0x1:4) && register:16:4 != 0xffffffff:4) | exact under CFG |
| O9 | B5 | ram:0x847704 + 0 | INT_ADD | V15, V12 | V5 | ((true && value:v2[u_847808:4] == 0x1:4) && register:16:4 == 0xffffffff:4) | exact under CFG |
| O10 | B5 | ram:0x847705 + 0 | INT_ADD | V9, V18 | V6 | ((true && value:v2[u_847808:4] == 0x1:4) && register:16:4 == 0xffffffff:4) | exact under CFG |
| O11 | B5 | ram:0x847705 + 1 | STORE | V11, V6, V5 | — | ((true && value:v2[u_847808:4] == 0x1:4) && register:16:4 == 0xffffffff:4) | exact under CFG |
| O12 | B5 | ram:0x847706 + 0 | COPY | V15 | V7 | ((true && value:v2[u_847808:4] == 0x1:4) && register:16:4 == 0xffffffff:4) | exact under CFG |
| O13 | B5 | ram:0x847707 + 0 | INT_ADD | V7, V19 | V8 | ((true && value:v2[u_847808:4] == 0x1:4) && register:16:4 == 0xffffffff:4) | exact under CFG |
| O14 | B5 | ram:0x847708 + 0 | CALL | V20 | — | ((true && value:v2[u_847808:4] == 0x1:4) && register:16:4 == 0xffffffff:4) | exact under CFG |
| O15 | B6 | ram:0x847709 + 0 | RETURN | V14 | — | ((true && value:v2[u_847808:4] == 0x1:4) && register:16:4 == 0xffffffff:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_847800:8 | O1 | — |  | yes |
| V2 | SSA output | u_847808:4 | O2 | — |  | yes |
| V3 | SSA output | u_847810:1 | O3 | — |  | yes |
| V4 | SSA output | u_847818:1 | O6 | — |  | yes |
| V5 | SSA output | u_847828:4 | O9 | — |  | yes |
| V6 | SSA output | u_847820:8 | O10 | — |  | yes |
| V7 | SSA output | u_84783c:4 | O12 | — |  | yes |
| V8 | SSA output | register:0x10:4 | O13 | — |  | yes |
| V9 | local entry | RCX | — | — |  | yes |
| V10 | constant | 0x8:8 | — | 0x8 |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
| V12 | constant | 0x1:4 | — | 0x1 |  | yes |
| V13 | constant | 0x847702:8 | — | 0x847702 |  | yes |
| V14 | constant | 0x0:4 | — | 0x0 |  | yes |
| V15 | local entry | register:0x10:4 | — | — |  | yes |
| V16 | constant | 0xffffffff:4 | — | 0xffffffff |  | yes |
| V17 | constant | 0x847704:8 | — | 0x847704 |  | yes |
| V18 | constant | 0x10:8 | — | 0x10 |  | yes |
| V19 | constant | 0x8:4 | — | 0x8 |  | yes |
| V20 | constant | 0x847200:8 | — | 0x847200 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_847800:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_847808:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_847810:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O6 INT_EQUAL input[0] | V15 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O7 CBRANCH input[1] | V4 | u_847818:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O9 INT_ADD input[0] | V15 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 INT_ADD input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O11 STORE input[1] | V6 | u_847820:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O11 STORE input[2] | V5 | u_847828:4 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O12 COPY input[0] | V15 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O13 INT_ADD input[0] | V7 | u_84783c:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | may read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| scalar_guard_wrapping_affine_actual_caller@ram:8681216/g:7/call:8681224:0 | 0 | O14 | V20 | 0x847200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O11 | STORE | V6 | V5 | 4 | M1 | no |

## Function scalar_guard_subtractive_affine_actual_caller

Entry: ram:0x847800; local graph revision: 8; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void subtractive_affine_actual_caller(Object *object, uint32_t selector) {
    if (object->tag == 1 && selector == 8) {
        object->payload = selector + 1;
        payload_relay(object, selector - 1);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x847800 | 0 | INT_ADD | u_847900:8 | RCX, 0x8:8 |
| ram:0x847800 | 1 | LOAD | u_847908:4 | 0x1:8, u_847900:8 |
| ram:0x847800 | 2 | INT_EQUAL | u_847910:1 | u_847908:4, 0x1:4 |
| ram:0x847800 | 3 | CBRANCH | — | 0x847802:8, u_847910:1 |
| ram:0x847801 | 0 | RETURN | — | 0x0:4 |
| ram:0x847802 | 0 | INT_EQUAL | u_847918:1 | register:0x10:4, 0x8:4 |
| ram:0x847802 | 1 | CBRANCH | — | 0x847804:8, u_847918:1 |
| ram:0x847803 | 0 | RETURN | — | 0x0:4 |
| ram:0x847804 | 0 | INT_ADD | u_847928:4 | register:0x10:4, 0x1:4 |
| ram:0x847805 | 0 | INT_ADD | u_847920:8 | RCX, 0x10:8 |
| ram:0x847805 | 1 | STORE | — | 0x1:8, u_847920:8, u_847928:4 |
| ram:0x847806 | 0 | COPY | u_84793c:4 | register:0x10:4 |
| ram:0x847807 | 0 | INT_SUB | register:0x10:4 | u_84793c:4, 0x1:4 |
| ram:0x847808 | 0 | CALL | — | 0x847200:8 |
| ram:0x847809 | 0 | RETURN | — | 0x0:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F7_ENTRY([function entry])
F7_B1["B1\nram:0x847800 … ram:0x847800\nops=4"]
F7_B2["B2\nram:0x847801 … ram:0x847801\nops=1"]
F7_B3["B3\nram:0x847802 … ram:0x847802\nops=2"]
F7_B4["B4\nram:0x847803 … ram:0x847803\nops=1"]
F7_B5["B5\nram:0x847804 … ram:0x847808\nops=6"]
F7_B6["B6\nram:0x847809 … ram:0x847809\nops=1"]
F7_ENTRY -->|entry e1| F7_B1
F7_B1 -->|e2 taken / in-slot 0| F7_B3
F7_B1 -->|e3 fallthrough / in-slot 0| F7_B2
F7_B3 -->|e4 taken / in-slot 0| F7_B5
F7_B3 -->|e5 fallthrough / in-slot 0| F7_B4
F7_B5 -->|e6 unconditional / in-slot 0| F7_B6
class F7_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_847908:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_847908:4] != 0x1:4 | no |
| e4 | B3 | 0 | B5 | 0 | taken | register:16:4 == 0x8:4 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | register:16:4 != 0x8:4 | no |
| e6 | B5 | 0 | B6 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F7_V8["V8 SSA output\nregister:0x10:4"]
F7_V9["V9 local entry\nRCX"]
class F7_V9 entryPoint;
F7_V10["V10 constant\n0x8:8\n0x8"]
class F7_V10 constantValue;
F7_V11["V11 constant\n0x1:8\n0x1"]
class F7_V11 constantValue;
F7_V12["V12 constant\n0x1:4\n0x1"]
class F7_V12 constantValue;
F7_V13["V13 constant\n0x847802:8\n0x847802"]
class F7_V13 constantValue;
F7_V14["V14 constant\n0x0:4\n0x0"]
class F7_V14 constantValue;
F7_V15["V15 local entry\nregister:0x10:4"]
class F7_V15 entryPoint;
F7_V16["V16 constant\n0x8:4\n0x8"]
class F7_V16 constantValue;
F7_V17["V17 constant\n0x847804:8\n0x847804"]
class F7_V17 constantValue;
F7_V18["V18 constant\n0x10:8\n0x10"]
class F7_V18 constantValue;
F7_V19["V19 constant\n0x847200:8\n0x847200"]
class F7_V19 constantValue;
F7_O1["O1 INT_ADD\nB1"]
F7_O2["O2 LOAD\nB1"]
class F7_O2 loadStoreOperation;
F7_O3["O3 INT_EQUAL\nB1"]
F7_O4["O4 CBRANCH\nB1"]
F7_O5["O5 RETURN\nB2"]
F7_O6["O6 INT_EQUAL\nB3"]
F7_O7["O7 CBRANCH\nB3"]
F7_O8["O8 RETURN\nB4"]
F7_O9["O9 INT_ADD\nB5"]
F7_O10["O10 INT_ADD\nB5"]
F7_O11["O11 STORE\nB5"]
class F7_O11 loadStoreOperation;
F7_O12["O12 COPY\nB5"]
F7_O13["O13 INT_SUB\nB5"]
F7_O14["O14 CALL\nB5"]
F7_O15["O15 RETURN\nB6"]
F7_V9 -->|input 0| F7_O1
F7_V10 -->|input 1| F7_O1
F7_V11 -->|input 0| F7_O2
F7_O1 -->|writes u_847900:8 / input 1| F7_O2
F7_O2 -->|writes u_847908:4 / input 0| F7_O3
F7_V12 -->|input 1| F7_O3
F7_V13 -->|input 0| F7_O4
F7_O3 -->|writes u_847910:1 / input 1| F7_O4
F7_V14 -->|input 0| F7_O5
F7_V15 -->|input 0| F7_O6
F7_V16 -->|input 1| F7_O6
F7_V17 -->|input 0| F7_O7
F7_O6 -->|writes u_847918:1 / input 1| F7_O7
F7_V14 -->|input 0| F7_O8
F7_V15 -->|input 0| F7_O9
F7_V12 -->|input 1| F7_O9
F7_V9 -->|input 0| F7_O10
F7_V18 -->|input 1| F7_O10
F7_V11 -->|input 0| F7_O11
F7_O10 -->|writes u_847920:8 / input 1| F7_O11
F7_O9 -->|writes u_847928:4 / input 2| F7_O11
F7_V15 -->|input 0| F7_O12
F7_O12 -->|writes u_84793c:4 / input 0| F7_O13
F7_V12 -->|input 1| F7_O13
F7_O13 -->|writes register:0x10:4| F7_V8
F7_V19 -->|input 0| F7_O14
F7_V14 -->|input 0| F7_O15
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x847800 + 0 | INT_ADD | V9, V10 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x847800 + 1 | LOAD | V11, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x847800 + 2 | INT_EQUAL | V2, V12 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x847800 + 3 | CBRANCH | V13, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x847801 + 0 | RETURN | V14 | — | (true && value:v2[u_847908:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x847802 + 0 | INT_EQUAL | V15, V16 | V4 | (true && value:v2[u_847908:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x847802 + 1 | CBRANCH | V17, V4 | — | (true && value:v2[u_847908:4] == 0x1:4) | exact under CFG |
| O8 | B4 | ram:0x847803 + 0 | RETURN | V14 | — | ((true && value:v2[u_847908:4] == 0x1:4) && register:16:4 != 0x8:4) | exact under CFG |
| O9 | B5 | ram:0x847804 + 0 | INT_ADD | V15, V12 | V5 | ((true && value:v2[u_847908:4] == 0x1:4) && register:16:4 == 0x8:4) | exact under CFG |
| O10 | B5 | ram:0x847805 + 0 | INT_ADD | V9, V18 | V6 | ((true && value:v2[u_847908:4] == 0x1:4) && register:16:4 == 0x8:4) | exact under CFG |
| O11 | B5 | ram:0x847805 + 1 | STORE | V11, V6, V5 | — | ((true && value:v2[u_847908:4] == 0x1:4) && register:16:4 == 0x8:4) | exact under CFG |
| O12 | B5 | ram:0x847806 + 0 | COPY | V15 | V7 | ((true && value:v2[u_847908:4] == 0x1:4) && register:16:4 == 0x8:4) | exact under CFG |
| O13 | B5 | ram:0x847807 + 0 | INT_SUB | V7, V12 | V8 | ((true && value:v2[u_847908:4] == 0x1:4) && register:16:4 == 0x8:4) | exact under CFG |
| O14 | B5 | ram:0x847808 + 0 | CALL | V19 | — | ((true && value:v2[u_847908:4] == 0x1:4) && register:16:4 == 0x8:4) | exact under CFG |
| O15 | B6 | ram:0x847809 + 0 | RETURN | V14 | — | ((true && value:v2[u_847908:4] == 0x1:4) && register:16:4 == 0x8:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_847900:8 | O1 | — |  | yes |
| V2 | SSA output | u_847908:4 | O2 | — |  | yes |
| V3 | SSA output | u_847910:1 | O3 | — |  | yes |
| V4 | SSA output | u_847918:1 | O6 | — |  | yes |
| V5 | SSA output | u_847928:4 | O9 | — |  | yes |
| V6 | SSA output | u_847920:8 | O10 | — |  | yes |
| V7 | SSA output | u_84793c:4 | O12 | — |  | yes |
| V8 | SSA output | register:0x10:4 | O13 | — |  | yes |
| V9 | local entry | RCX | — | — |  | yes |
| V10 | constant | 0x8:8 | — | 0x8 |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
| V12 | constant | 0x1:4 | — | 0x1 |  | yes |
| V13 | constant | 0x847802:8 | — | 0x847802 |  | yes |
| V14 | constant | 0x0:4 | — | 0x0 |  | yes |
| V15 | local entry | register:0x10:4 | — | — |  | yes |
| V16 | constant | 0x8:4 | — | 0x8 |  | yes |
| V17 | constant | 0x847804:8 | — | 0x847804 |  | yes |
| V18 | constant | 0x10:8 | — | 0x10 |  | yes |
| V19 | constant | 0x847200:8 | — | 0x847200 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_847900:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_847908:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_847910:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O6 INT_EQUAL input[0] | V15 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O7 CBRANCH input[1] | V4 | u_847918:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O9 INT_ADD input[0] | V15 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 INT_ADD input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O11 STORE input[1] | V6 | u_847920:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O11 STORE input[2] | V5 | u_847928:4 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O12 COPY input[0] | V15 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O13 INT_SUB input[0] | V7 | u_84793c:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | may read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| scalar_guard_subtractive_affine_actual_caller@ram:8681472/g:8/call:8681480:0 | 0 | O14 | V19 | 0x847200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O11 | STORE | V6 | V5 | 4 | M1 | no |

## Function scalar_guard_reversed_affine_actual_caller

Entry: ram:0x847900; local graph revision: 9; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void reversed_affine_actual_caller(Object *object, uint32_t selector) {
    if (object->tag == 1 && selector == 0xfffffffau) {
        object->payload = selector + 1;
        /* This also evaluates to 7 modulo 2^32, but is outside x - constant support. */
        payload_relay(object, 1u - selector);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x847900 | 0 | INT_ADD | u_847a00:8 | RCX, 0x8:8 |
| ram:0x847900 | 1 | LOAD | u_847a08:4 | 0x1:8, u_847a00:8 |
| ram:0x847900 | 2 | INT_EQUAL | u_847a10:1 | u_847a08:4, 0x1:4 |
| ram:0x847900 | 3 | CBRANCH | — | 0x847902:8, u_847a10:1 |
| ram:0x847901 | 0 | RETURN | — | 0x0:4 |
| ram:0x847902 | 0 | INT_EQUAL | u_847a18:1 | register:0x10:4, 0xfffffffa:4 |
| ram:0x847902 | 1 | CBRANCH | — | 0x847904:8, u_847a18:1 |
| ram:0x847903 | 0 | RETURN | — | 0x0:4 |
| ram:0x847904 | 0 | INT_ADD | u_847a28:4 | register:0x10:4, 0x1:4 |
| ram:0x847905 | 0 | INT_ADD | u_847a20:8 | RCX, 0x10:8 |
| ram:0x847905 | 1 | STORE | — | 0x1:8, u_847a20:8, u_847a28:4 |
| ram:0x847906 | 0 | COPY | u_847a3c:4 | register:0x10:4 |
| ram:0x847907 | 0 | INT_SUB | register:0x10:4 | 0x1:4, u_847a3c:4 |
| ram:0x847908 | 0 | CALL | — | 0x847200:8 |
| ram:0x847909 | 0 | RETURN | — | 0x0:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F8_ENTRY([function entry])
F8_B1["B1\nram:0x847900 … ram:0x847900\nops=4"]
F8_B2["B2\nram:0x847901 … ram:0x847901\nops=1"]
F8_B3["B3\nram:0x847902 … ram:0x847902\nops=2"]
F8_B4["B4\nram:0x847903 … ram:0x847903\nops=1"]
F8_B5["B5\nram:0x847904 … ram:0x847908\nops=6"]
F8_B6["B6\nram:0x847909 … ram:0x847909\nops=1"]
F8_ENTRY -->|entry e1| F8_B1
F8_B1 -->|e2 taken / in-slot 0| F8_B3
F8_B1 -->|e3 fallthrough / in-slot 0| F8_B2
F8_B3 -->|e4 taken / in-slot 0| F8_B5
F8_B3 -->|e5 fallthrough / in-slot 0| F8_B4
F8_B5 -->|e6 unconditional / in-slot 0| F8_B6
class F8_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_847a08:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_847a08:4] != 0x1:4 | no |
| e4 | B3 | 0 | B5 | 0 | taken | register:16:4 == 0xfffffffa:4 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | register:16:4 != 0xfffffffa:4 | no |
| e6 | B5 | 0 | B6 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F8_V8["V8 SSA output\nregister:0x10:4"]
F8_V9["V9 local entry\nRCX"]
class F8_V9 entryPoint;
F8_V10["V10 constant\n0x8:8\n0x8"]
class F8_V10 constantValue;
F8_V11["V11 constant\n0x1:8\n0x1"]
class F8_V11 constantValue;
F8_V12["V12 constant\n0x1:4\n0x1"]
class F8_V12 constantValue;
F8_V13["V13 constant\n0x847902:8\n0x847902"]
class F8_V13 constantValue;
F8_V14["V14 constant\n0x0:4\n0x0"]
class F8_V14 constantValue;
F8_V15["V15 local entry\nregister:0x10:4"]
class F8_V15 entryPoint;
F8_V16["V16 constant\n0xfffffffa:4\n0xfffffffa"]
class F8_V16 constantValue;
F8_V17["V17 constant\n0x847904:8\n0x847904"]
class F8_V17 constantValue;
F8_V18["V18 constant\n0x10:8\n0x10"]
class F8_V18 constantValue;
F8_V19["V19 constant\n0x847200:8\n0x847200"]
class F8_V19 constantValue;
F8_O1["O1 INT_ADD\nB1"]
F8_O2["O2 LOAD\nB1"]
class F8_O2 loadStoreOperation;
F8_O3["O3 INT_EQUAL\nB1"]
F8_O4["O4 CBRANCH\nB1"]
F8_O5["O5 RETURN\nB2"]
F8_O6["O6 INT_EQUAL\nB3"]
F8_O7["O7 CBRANCH\nB3"]
F8_O8["O8 RETURN\nB4"]
F8_O9["O9 INT_ADD\nB5"]
F8_O10["O10 INT_ADD\nB5"]
F8_O11["O11 STORE\nB5"]
class F8_O11 loadStoreOperation;
F8_O12["O12 COPY\nB5"]
F8_O13["O13 INT_SUB\nB5"]
F8_O14["O14 CALL\nB5"]
F8_O15["O15 RETURN\nB6"]
F8_V9 -->|input 0| F8_O1
F8_V10 -->|input 1| F8_O1
F8_V11 -->|input 0| F8_O2
F8_O1 -->|writes u_847a00:8 / input 1| F8_O2
F8_O2 -->|writes u_847a08:4 / input 0| F8_O3
F8_V12 -->|input 1| F8_O3
F8_V13 -->|input 0| F8_O4
F8_O3 -->|writes u_847a10:1 / input 1| F8_O4
F8_V14 -->|input 0| F8_O5
F8_V15 -->|input 0| F8_O6
F8_V16 -->|input 1| F8_O6
F8_V17 -->|input 0| F8_O7
F8_O6 -->|writes u_847a18:1 / input 1| F8_O7
F8_V14 -->|input 0| F8_O8
F8_V15 -->|input 0| F8_O9
F8_V12 -->|input 1| F8_O9
F8_V9 -->|input 0| F8_O10
F8_V18 -->|input 1| F8_O10
F8_V11 -->|input 0| F8_O11
F8_O10 -->|writes u_847a20:8 / input 1| F8_O11
F8_O9 -->|writes u_847a28:4 / input 2| F8_O11
F8_V15 -->|input 0| F8_O12
F8_V12 -->|input 0| F8_O13
F8_O12 -->|writes u_847a3c:4 / input 1| F8_O13
F8_O13 -->|writes register:0x10:4| F8_V8
F8_V19 -->|input 0| F8_O14
F8_V14 -->|input 0| F8_O15
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x847900 + 0 | INT_ADD | V9, V10 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x847900 + 1 | LOAD | V11, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x847900 + 2 | INT_EQUAL | V2, V12 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x847900 + 3 | CBRANCH | V13, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x847901 + 0 | RETURN | V14 | — | (true && value:v2[u_847a08:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x847902 + 0 | INT_EQUAL | V15, V16 | V4 | (true && value:v2[u_847a08:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x847902 + 1 | CBRANCH | V17, V4 | — | (true && value:v2[u_847a08:4] == 0x1:4) | exact under CFG |
| O8 | B4 | ram:0x847903 + 0 | RETURN | V14 | — | ((true && value:v2[u_847a08:4] == 0x1:4) && register:16:4 != 0xfffffffa:4) | exact under CFG |
| O9 | B5 | ram:0x847904 + 0 | INT_ADD | V15, V12 | V5 | ((true && value:v2[u_847a08:4] == 0x1:4) && register:16:4 == 0xfffffffa:4) | exact under CFG |
| O10 | B5 | ram:0x847905 + 0 | INT_ADD | V9, V18 | V6 | ((true && value:v2[u_847a08:4] == 0x1:4) && register:16:4 == 0xfffffffa:4) | exact under CFG |
| O11 | B5 | ram:0x847905 + 1 | STORE | V11, V6, V5 | — | ((true && value:v2[u_847a08:4] == 0x1:4) && register:16:4 == 0xfffffffa:4) | exact under CFG |
| O12 | B5 | ram:0x847906 + 0 | COPY | V15 | V7 | ((true && value:v2[u_847a08:4] == 0x1:4) && register:16:4 == 0xfffffffa:4) | exact under CFG |
| O13 | B5 | ram:0x847907 + 0 | INT_SUB | V12, V7 | V8 | ((true && value:v2[u_847a08:4] == 0x1:4) && register:16:4 == 0xfffffffa:4) | exact under CFG |
| O14 | B5 | ram:0x847908 + 0 | CALL | V19 | — | ((true && value:v2[u_847a08:4] == 0x1:4) && register:16:4 == 0xfffffffa:4) | exact under CFG |
| O15 | B6 | ram:0x847909 + 0 | RETURN | V14 | — | ((true && value:v2[u_847a08:4] == 0x1:4) && register:16:4 == 0xfffffffa:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_847a00:8 | O1 | — |  | yes |
| V2 | SSA output | u_847a08:4 | O2 | — |  | yes |
| V3 | SSA output | u_847a10:1 | O3 | — |  | yes |
| V4 | SSA output | u_847a18:1 | O6 | — |  | yes |
| V5 | SSA output | u_847a28:4 | O9 | — |  | yes |
| V6 | SSA output | u_847a20:8 | O10 | — |  | yes |
| V7 | SSA output | u_847a3c:4 | O12 | — |  | yes |
| V8 | SSA output | register:0x10:4 | O13 | — |  | yes |
| V9 | local entry | RCX | — | — |  | yes |
| V10 | constant | 0x8:8 | — | 0x8 |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
| V12 | constant | 0x1:4 | — | 0x1 |  | yes |
| V13 | constant | 0x847902:8 | — | 0x847902 |  | yes |
| V14 | constant | 0x0:4 | — | 0x0 |  | yes |
| V15 | local entry | register:0x10:4 | — | — |  | yes |
| V16 | constant | 0xfffffffa:4 | — | 0xfffffffa |  | yes |
| V17 | constant | 0x847904:8 | — | 0x847904 |  | yes |
| V18 | constant | 0x10:8 | — | 0x10 |  | yes |
| V19 | constant | 0x847200:8 | — | 0x847200 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_847a00:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_847a08:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_847a10:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O6 INT_EQUAL input[0] | V15 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O7 CBRANCH input[1] | V4 | u_847a18:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O9 INT_ADD input[0] | V15 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 INT_ADD input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O11 STORE input[1] | V6 | u_847a20:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O11 STORE input[2] | V5 | u_847a28:4 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O12 COPY input[0] | V15 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O13 INT_SUB input[1] | V7 | u_847a3c:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | may read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| scalar_guard_reversed_affine_actual_caller@ram:8681728/g:9/call:8681736:0 | 0 | O14 | V19 | 0x847200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O11 | STORE | V6 | V5 | 4 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: scalar_guarded_payload_reader / V13 local entry / register:0x10:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **47**; nodes: **40**; edges: **39**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F5_V7(["scalar_guard_affine_actual_caller / V7 SSA output<br/>u_84773c:4<br/>def O12"])
F5_V8(["scalar_guard_affine_actual_caller / V8 SSA output<br/>register:0x10:4<br/>def O13"])
F5_V12(["scalar_guard_affine_actual_caller / V12 constant<br/>0x1:4<br/>0x1"])
class F5_V12 constantValue;
F5_V15(["scalar_guard_affine_actual_caller / V15 local entry<br/>register:0x10:4"])
class F5_V15 entryPoint;
F5_O12["scalar_guard_affine_actual_caller / O12 COPY<br/>ram:0x847606<br/>writes u_84773c:4<br/>inputs register:0x10:4"]
F5_O13["scalar_guard_affine_actual_caller / O13 INT_ADD<br/>ram:0x847607<br/>writes register:0x10:4<br/>inputs u_84773c:4, 0x1:4"]
F3_V7(["scalar_guard_changed_actual_caller / V7 SSA output<br/>register:0x10:4<br/>def O12"])
F3_V18(["scalar_guard_changed_actual_caller / V18 constant<br/>0x9:4<br/>0x9"])
class F3_V18 constantValue;
F3_O12["scalar_guard_changed_actual_caller / O12 COPY<br/>ram:0x847406<br/>writes register:0x10:4<br/>inputs 0x9:4"]
F4_V7(["scalar_guard_computed_actual_caller / V7 SSA output<br/>u_847634:4<br/>def O12"])
F4_V8(["scalar_guard_computed_actual_caller / V8 SSA output<br/>u_847630:1<br/>def O13"])
F4_V9(["scalar_guard_computed_actual_caller / V9 SSA output<br/>register:0x10:4<br/>def O14"])
F4_V13(["scalar_guard_computed_actual_caller / V13 constant<br/>0x1:4<br/>0x1"])
class F4_V13 constantValue;
F4_V16(["scalar_guard_computed_actual_caller / V16 local entry<br/>register:0x10:4"])
class F4_V16 entryPoint;
F4_O12["scalar_guard_computed_actual_caller / O12 COPY<br/>ram:0x847506<br/>writes u_847634:4<br/>inputs register:0x10:4"]
F4_O13["scalar_guard_computed_actual_caller / O13 SUBPIECE<br/>ram:0x847507<br/>writes u_847630:1<br/>inputs u_847634:4, 0x1:4"]
F4_O14["scalar_guard_computed_actual_caller / O14 INT_ZEXT<br/>ram:0x847508<br/>writes register:0x10:4<br/>inputs u_847630:1"]
F2_V7(["scalar_guard_matching_caller / V7 SSA output<br/>register:0x10:4<br/>def O12"])
F2_V14(["scalar_guard_matching_caller / V14 local entry<br/>register:0x10:4"])
class F2_V14 entryPoint;
F2_O12["scalar_guard_matching_caller / O12 COPY<br/>ram:0x847306<br/>writes register:0x10:4<br/>inputs register:0x10:4"]
F8_V7(["scalar_guard_reversed_affine_actual_caller / V7 SSA output<br/>u_847a3c:4<br/>def O12"])
F8_V8(["scalar_guard_reversed_affine_actual_caller / V8 SSA output<br/>register:0x10:4<br/>def O13"])
F8_V12(["scalar_guard_reversed_affine_actual_caller / V12 constant<br/>0x1:4<br/>0x1"])
class F8_V12 constantValue;
F8_V15(["scalar_guard_reversed_affine_actual_caller / V15 local entry<br/>register:0x10:4"])
class F8_V15 entryPoint;
F8_O12["scalar_guard_reversed_affine_actual_caller / O12 COPY<br/>ram:0x847906<br/>writes u_847a3c:4<br/>inputs register:0x10:4"]
F8_O13["scalar_guard_reversed_affine_actual_caller / O13 INT_SUB<br/>ram:0x847907<br/>writes register:0x10:4<br/>inputs 0x1:4, u_847a3c:4"]
F7_V7(["scalar_guard_subtractive_affine_actual_caller / V7 SSA output<br/>u_84793c:4<br/>def O12"])
F7_V8(["scalar_guard_subtractive_affine_actual_caller / V8 SSA output<br/>register:0x10:4<br/>def O13"])
F7_V12(["scalar_guard_subtractive_affine_actual_caller / V12 constant<br/>0x1:4<br/>0x1"])
class F7_V12 constantValue;
F7_V15(["scalar_guard_subtractive_affine_actual_caller / V15 local entry<br/>register:0x10:4"])
class F7_V15 entryPoint;
F7_O12["scalar_guard_subtractive_affine_actual_caller / O12 COPY<br/>ram:0x847806<br/>writes u_84793c:4<br/>inputs register:0x10:4"]
F7_O13["scalar_guard_subtractive_affine_actual_caller / O13 INT_SUB<br/>ram:0x847807<br/>writes register:0x10:4<br/>inputs u_84793c:4, 0x1:4"]
F6_V7(["scalar_guard_wrapping_affine_actual_caller / V7 SSA output<br/>u_84783c:4<br/>def O12"])
F6_V8(["scalar_guard_wrapping_affine_actual_caller / V8 SSA output<br/>register:0x10:4<br/>def O13"])
F6_V15(["scalar_guard_wrapping_affine_actual_caller / V15 local entry<br/>register:0x10:4"])
class F6_V15 entryPoint;
F6_V19(["scalar_guard_wrapping_affine_actual_caller / V19 constant<br/>0x8:4<br/>0x8"])
class F6_V19 constantValue;
F6_O12["scalar_guard_wrapping_affine_actual_caller / O12 COPY<br/>ram:0x847706<br/>writes u_84783c:4<br/>inputs register:0x10:4"]
F6_O13["scalar_guard_wrapping_affine_actual_caller / O13 INT_ADD<br/>ram:0x847707<br/>writes register:0x10:4<br/>inputs u_84783c:4, 0x8:4"]
F0_V13(("scalar_guarded_payload_reader / V13 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F0_V13 entryPointOrigin;
F1_O1["scalar_guarded_payload_relay / O1 CALL<br/>ram:0x847200<br/>inputs 0x847100:8"]
F5_O13 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41;| F5_V7
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41;| F5_V8
F5_O13 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41;| F5_V12
F5_O12 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41;| F5_V15
F5_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41;| F5_O12
F5_V8 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41;| F5_O13
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41;| F3_V7
F3_O12 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41;| F3_V18
F3_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847508:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41;| F3_O12
F4_O13 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41;| F4_V7
F4_O14 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41;| F4_V8
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41;| F4_V9
F4_O13 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41;| F4_V13
F4_O12 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41;| F4_V16
F4_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41;| F4_O12
F4_V8 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41;| F4_O13
F4_V9 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41;| F4_O14
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41;| F2_V7
F2_O12 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41;| F2_V14
F2_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41;| F2_O12
F8_O13 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41;| F8_V7
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41;| F8_V8
F8_O13 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41;| F8_V12
F8_O12 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41;| F8_V15
F8_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41;| F8_O12
F8_V8 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41;| F8_O13
F7_O13 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41;| F7_V7
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41;| F7_V8
F7_O13 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41;| F7_V12
F7_O12 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41;| F7_V15
F7_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41;| F7_O12
F7_V8 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41;| F7_O13
F6_O13 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41;| F6_V7
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41;| F6_V8
F6_O12 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41;| F6_V15
F6_O13 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41;| F6_V19
F6_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41;| F6_O12
F6_V8 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41;| F6_O13
F0_V13 -.->|call input / may| F1_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V13_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V13_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(["scalar_guarded_payload_reader / V4 SSA output<br/>u_847218:1<br/>def O6"])
F0_V13(("scalar_guarded_payload_reader / V13 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F0_V13 entryPointOrigin;
F0_O6["scalar_guarded_payload_reader / O6 INT_EQUAL<br/>ram:0x847102<br/>writes u_847218:1<br/>inputs register:0x10:4, 0x7:4"]
F0_O7["scalar_guarded_payload_reader / O7 CBRANCH<br/>ram:0x847102<br/>inputs 0x847104:8, u_847218:1"]
F0_V4 -->|control / must| F0_O7
F0_V13 -->|value / def-use / must| F0_O6
F0_O6 -->|value / def-use / must| F0_V4
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: scalar_guard_matching_caller / V14 local entry / register:0x10:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V14(("scalar_guard_matching_caller / V14 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F2_V14 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V14_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V14_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **32**; nodes: **27**; edges: **26**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V4(["scalar_guard_matching_caller / V4 SSA output<br/>u_847418:1<br/>def O6"])
F2_V5(["scalar_guard_matching_caller / V5 SSA output<br/>u_847428:4<br/>def O9"])
F2_V7(["scalar_guard_matching_caller / V7 SSA output<br/>register:0x10:4<br/>def O12"])
F2_V14(("scalar_guard_matching_caller / V14 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F2_V14 entryPointOrigin;
F2_O6["scalar_guard_matching_caller / O6 INT_EQUAL<br/>ram:0x847302<br/>writes u_847418:1<br/>inputs register:0x10:4, 0x7:4"]
F2_O7["scalar_guard_matching_caller / O7 CBRANCH<br/>ram:0x847302<br/>inputs 0x847304:8, u_847418:1"]
F2_O9["scalar_guard_matching_caller / O9 INT_ADD<br/>ram:0x847304<br/>writes u_847428:4<br/>inputs register:0x10:4, 0x1:4"]
F2_O11["scalar_guard_matching_caller / O11 STORE<br/>ram:0x847305<br/>inputs 0x1:8, u_847420:8, u_847428:4"]
class F2_O11 loadStoreOperation;
F2_O12["scalar_guard_matching_caller / O12 COPY<br/>ram:0x847306<br/>writes register:0x10:4<br/>inputs register:0x10:4"]
F0_V1(["scalar_guarded_payload_reader / V1 SSA output<br/>u_847200:8<br/>def O1"])
F0_V2(["scalar_guarded_payload_reader / V2 SSA output<br/>u_847208:4<br/>def O2"])
F0_V3(["scalar_guarded_payload_reader / V3 SSA output<br/>u_847210:1<br/>def O3"])
F0_V4(["scalar_guarded_payload_reader / V4 SSA output<br/>u_847218:1<br/>def O6"])
F0_V5(["scalar_guarded_payload_reader / V5 SSA output<br/>u_847220:8<br/>def O9"])
F0_V6(["scalar_guarded_payload_reader / V6 SSA output<br/>u_847228:4<br/>def O10"])
F0_V7(["scalar_guarded_payload_reader / V7 local entry<br/>RCX"])
class F0_V7 entryPoint;
F0_V13(["scalar_guarded_payload_reader / V13 local entry<br/>register:0x10:4"])
class F0_V13 entryPoint;
F0_O1["scalar_guarded_payload_reader / O1 INT_ADD<br/>ram:0x847100<br/>writes u_847200:8<br/>inputs RCX, 0x8:8"]
F0_O2["scalar_guarded_payload_reader / O2 LOAD<br/>ram:0x847100<br/>writes u_847208:4<br/>inputs 0x1:8, u_847200:8"]
class F0_O2 loadStoreOperation;
F0_O3["scalar_guarded_payload_reader / O3 INT_EQUAL<br/>ram:0x847100<br/>writes u_847210:1<br/>inputs u_847208:4, 0x1:4"]
F0_O4["scalar_guarded_payload_reader / O4 CBRANCH<br/>ram:0x847100<br/>inputs 0x847102:8, u_847210:1"]
F0_O6["scalar_guarded_payload_reader / O6 INT_EQUAL<br/>ram:0x847102<br/>writes u_847218:1<br/>inputs register:0x10:4, 0x7:4"]
F0_O7["scalar_guarded_payload_reader / O7 CBRANCH<br/>ram:0x847102<br/>inputs 0x847104:8, u_847218:1"]
F0_O9["scalar_guarded_payload_reader / O9 INT_ADD<br/>ram:0x847104<br/>writes u_847220:8<br/>inputs RCX, 0x10:8"]
F0_O10["scalar_guarded_payload_reader / O10 LOAD<br/>ram:0x847104<br/>writes u_847228:4<br/>inputs 0x1:8, u_847220:8"]
class F0_O10 loadStoreOperation;
F0_O11["scalar_guarded_payload_reader / O11 RETURN<br/>ram:0x847104<br/>inputs u_847228:4"]
F1_O1["scalar_guarded_payload_relay / O1 CALL<br/>ram:0x847200<br/>inputs 0x847100:8"]
F2_V4 -->|control / must| F2_O7
F2_V5 -->|value / def-use / must| F2_O11
F2_V7 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_matching_caller@ram:8680192/g:3/call:8680199:0| F1_O1
F2_V14 -->|value / def-use / must| F2_O6
F2_V14 -->|value / def-use / must| F2_O9
F2_V14 -->|value / def-use / must| F2_O12
F2_O6 -->|value / def-use / must| F2_V4
F2_O9 -->|value / def-use / must| F2_V5
F2_O12 -->|value / def-use / must| F2_V7
F0_V1 -->|address / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_matching_caller@ram:8680192/g:3/call:8680199:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O2
F0_V2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_matching_caller@ram:8680192/g:3/call:8680199:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O3
F0_V3 -->|control / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_matching_caller@ram:8680192/g:3/call:8680199:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O4
F0_V4 -->|control / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_matching_caller@ram:8680192/g:3/call:8680199:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O7
F0_V5 -->|address / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_matching_caller@ram:8680192/g:3/call:8680199:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O10
F0_V6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_matching_caller@ram:8680192/g:3/call:8680199:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O11
F0_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_matching_caller@ram:8680192/g:3/call:8680199:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O1
F0_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_matching_caller@ram:8680192/g:3/call:8680199:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O9
F0_V13 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_matching_caller@ram:8680192/g:3/call:8680199:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O6
F0_O1 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_matching_caller@ram:8680192/g:3/call:8680199:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V1
F0_O2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_matching_caller@ram:8680192/g:3/call:8680199:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V2
F0_O3 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_matching_caller@ram:8680192/g:3/call:8680199:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V3
F0_O6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_matching_caller@ram:8680192/g:3/call:8680199:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V4
F0_O9 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_matching_caller@ram:8680192/g:3/call:8680199:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V5
F0_O10 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_matching_caller@ram:8680192/g:3/call:8680199:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V6
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_matching_caller@ram:8680192/g:3/call:8680199:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V7
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847408:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_matching_caller@ram:8680192/g:3/call:8680199:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V13
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 3: scalar_guard_changed_actual_caller / V14 local entry / register:0x10:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V14(("scalar_guard_changed_actual_caller / V14 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F3_V14 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F3_V14_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F3_V14_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **11**; nodes: **7**; edges: **6**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V4(["scalar_guard_changed_actual_caller / V4 SSA output<br/>u_847518:1<br/>def O6"])
F3_V5(["scalar_guard_changed_actual_caller / V5 SSA output<br/>u_847528:4<br/>def O9"])
F3_V14(("scalar_guard_changed_actual_caller / V14 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F3_V14 entryPointOrigin;
F3_O6["scalar_guard_changed_actual_caller / O6 INT_EQUAL<br/>ram:0x847402<br/>writes u_847518:1<br/>inputs register:0x10:4, 0x7:4"]
F3_O7["scalar_guard_changed_actual_caller / O7 CBRANCH<br/>ram:0x847402<br/>inputs 0x847404:8, u_847518:1"]
F3_O9["scalar_guard_changed_actual_caller / O9 INT_ADD<br/>ram:0x847404<br/>writes u_847528:4<br/>inputs register:0x10:4, 0x1:4"]
F3_O11["scalar_guard_changed_actual_caller / O11 STORE<br/>ram:0x847405<br/>inputs 0x1:8, u_847520:8, u_847528:4"]
class F3_O11 loadStoreOperation;
F3_V4 -->|control / must| F3_O7
F3_V5 -->|value / def-use / must| F3_O11
F3_V14 -->|value / def-use / must| F3_O6
F3_V14 -->|value / def-use / must| F3_O9
F3_O6 -->|value / def-use / must| F3_V4
F3_O9 -->|value / def-use / must| F3_V5
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 4: scalar_guard_computed_actual_caller / V16 local entry / register:0x10:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F4_V16(("scalar_guard_computed_actual_caller / V16 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F4_V16 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F4_V16_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F4_V16_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **36**; nodes: **31**; edges: **30**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F4_V4(["scalar_guard_computed_actual_caller / V4 SSA output<br/>u_847618:1<br/>def O6"])
F4_V5(["scalar_guard_computed_actual_caller / V5 SSA output<br/>u_847628:4<br/>def O9"])
F4_V7(["scalar_guard_computed_actual_caller / V7 SSA output<br/>u_847634:4<br/>def O12"])
F4_V8(["scalar_guard_computed_actual_caller / V8 SSA output<br/>u_847630:1<br/>def O13"])
F4_V9(["scalar_guard_computed_actual_caller / V9 SSA output<br/>register:0x10:4<br/>def O14"])
F4_V16(("scalar_guard_computed_actual_caller / V16 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F4_V16 entryPointOrigin;
F4_O6["scalar_guard_computed_actual_caller / O6 INT_EQUAL<br/>ram:0x847502<br/>writes u_847618:1<br/>inputs register:0x10:4, 0x7:4"]
F4_O7["scalar_guard_computed_actual_caller / O7 CBRANCH<br/>ram:0x847502<br/>inputs 0x847504:8, u_847618:1"]
F4_O9["scalar_guard_computed_actual_caller / O9 INT_ADD<br/>ram:0x847504<br/>writes u_847628:4<br/>inputs register:0x10:4, 0x1:4"]
F4_O11["scalar_guard_computed_actual_caller / O11 STORE<br/>ram:0x847505<br/>inputs 0x1:8, u_847620:8, u_847628:4"]
class F4_O11 loadStoreOperation;
F4_O12["scalar_guard_computed_actual_caller / O12 COPY<br/>ram:0x847506<br/>writes u_847634:4<br/>inputs register:0x10:4"]
F4_O13["scalar_guard_computed_actual_caller / O13 SUBPIECE<br/>ram:0x847507<br/>writes u_847630:1<br/>inputs u_847634:4, 0x1:4"]
F4_O14["scalar_guard_computed_actual_caller / O14 INT_ZEXT<br/>ram:0x847508<br/>writes register:0x10:4<br/>inputs u_847630:1"]
F0_V1(["scalar_guarded_payload_reader / V1 SSA output<br/>u_847200:8<br/>def O1"])
F0_V2(["scalar_guarded_payload_reader / V2 SSA output<br/>u_847208:4<br/>def O2"])
F0_V3(["scalar_guarded_payload_reader / V3 SSA output<br/>u_847210:1<br/>def O3"])
F0_V4(["scalar_guarded_payload_reader / V4 SSA output<br/>u_847218:1<br/>def O6"])
F0_V5(["scalar_guarded_payload_reader / V5 SSA output<br/>u_847220:8<br/>def O9"])
F0_V6(["scalar_guarded_payload_reader / V6 SSA output<br/>u_847228:4<br/>def O10"])
F0_V7(["scalar_guarded_payload_reader / V7 local entry<br/>RCX"])
class F0_V7 entryPoint;
F0_V13(["scalar_guarded_payload_reader / V13 local entry<br/>register:0x10:4"])
class F0_V13 entryPoint;
F0_O1["scalar_guarded_payload_reader / O1 INT_ADD<br/>ram:0x847100<br/>writes u_847200:8<br/>inputs RCX, 0x8:8"]
F0_O2["scalar_guarded_payload_reader / O2 LOAD<br/>ram:0x847100<br/>writes u_847208:4<br/>inputs 0x1:8, u_847200:8"]
class F0_O2 loadStoreOperation;
F0_O3["scalar_guarded_payload_reader / O3 INT_EQUAL<br/>ram:0x847100<br/>writes u_847210:1<br/>inputs u_847208:4, 0x1:4"]
F0_O4["scalar_guarded_payload_reader / O4 CBRANCH<br/>ram:0x847100<br/>inputs 0x847102:8, u_847210:1"]
F0_O6["scalar_guarded_payload_reader / O6 INT_EQUAL<br/>ram:0x847102<br/>writes u_847218:1<br/>inputs register:0x10:4, 0x7:4"]
F0_O7["scalar_guarded_payload_reader / O7 CBRANCH<br/>ram:0x847102<br/>inputs 0x847104:8, u_847218:1"]
F0_O9["scalar_guarded_payload_reader / O9 INT_ADD<br/>ram:0x847104<br/>writes u_847220:8<br/>inputs RCX, 0x10:8"]
F0_O10["scalar_guarded_payload_reader / O10 LOAD<br/>ram:0x847104<br/>writes u_847228:4<br/>inputs 0x1:8, u_847220:8"]
class F0_O10 loadStoreOperation;
F0_O11["scalar_guarded_payload_reader / O11 RETURN<br/>ram:0x847104<br/>inputs u_847228:4"]
F1_O1["scalar_guarded_payload_relay / O1 CALL<br/>ram:0x847200<br/>inputs 0x847100:8"]
F4_V4 -->|control / must| F4_O7
F4_V5 -->|value / def-use / must| F4_O11
F4_V7 -->|value / def-use / must| F4_O13
F4_V8 -->|value / def-use / must| F4_O14
F4_V9 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_computed_actual_caller@ram:8680704/g:5/call:8680713:0| F1_O1
F4_V16 -->|value / def-use / must| F4_O6
F4_V16 -->|value / def-use / must| F4_O9
F4_V16 -->|value / def-use / must| F4_O12
F4_O6 -->|value / def-use / must| F4_V4
F4_O9 -->|value / def-use / must| F4_V5
F4_O12 -->|value / def-use / must| F4_V7
F4_O13 -->|value / def-use / must| F4_V8
F4_O14 -->|value / def-use / must| F4_V9
F0_V1 -->|address / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_computed_actual_caller@ram:8680704/g:5/call:8680713:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O2
F0_V2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_computed_actual_caller@ram:8680704/g:5/call:8680713:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O3
F0_V3 -->|control / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_computed_actual_caller@ram:8680704/g:5/call:8680713:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O4
F0_V4 -->|control / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_computed_actual_caller@ram:8680704/g:5/call:8680713:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O7
F0_V5 -->|address / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_computed_actual_caller@ram:8680704/g:5/call:8680713:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O10
F0_V6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_computed_actual_caller@ram:8680704/g:5/call:8680713:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O11
F0_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_computed_actual_caller@ram:8680704/g:5/call:8680713:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O1
F0_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_computed_actual_caller@ram:8680704/g:5/call:8680713:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O9
F0_V13 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_computed_actual_caller@ram:8680704/g:5/call:8680713:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O6
F0_O1 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_computed_actual_caller@ram:8680704/g:5/call:8680713:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V1
F0_O2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_computed_actual_caller@ram:8680704/g:5/call:8680713:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V2
F0_O3 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_computed_actual_caller@ram:8680704/g:5/call:8680713:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V3
F0_O6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_computed_actual_caller@ram:8680704/g:5/call:8680713:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V4
F0_O9 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_computed_actual_caller@ram:8680704/g:5/call:8680713:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V5
F0_O10 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_computed_actual_caller@ram:8680704/g:5/call:8680713:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V6
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_computed_actual_caller@ram:8680704/g:5/call:8680713:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V7
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847608:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x7:4&#41; / call chain scalar_guard_computed_actual_caller@ram:8680704/g:5/call:8680713:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V13
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 5: scalar_guard_affine_actual_caller / V15 local entry / register:0x10:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F5_V15(("scalar_guard_affine_actual_caller / V15 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F5_V15 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F5_V15_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F5_V15_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **34**; nodes: **29**; edges: **28**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F5_V4(["scalar_guard_affine_actual_caller / V4 SSA output<br/>u_847718:1<br/>def O6"])
F5_V5(["scalar_guard_affine_actual_caller / V5 SSA output<br/>u_847728:4<br/>def O9"])
F5_V7(["scalar_guard_affine_actual_caller / V7 SSA output<br/>u_84773c:4<br/>def O12"])
F5_V8(["scalar_guard_affine_actual_caller / V8 SSA output<br/>register:0x10:4<br/>def O13"])
F5_V15(("scalar_guard_affine_actual_caller / V15 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F5_V15 entryPointOrigin;
F5_O6["scalar_guard_affine_actual_caller / O6 INT_EQUAL<br/>ram:0x847602<br/>writes u_847718:1<br/>inputs register:0x10:4, 0x6:4"]
F5_O7["scalar_guard_affine_actual_caller / O7 CBRANCH<br/>ram:0x847602<br/>inputs 0x847604:8, u_847718:1"]
F5_O9["scalar_guard_affine_actual_caller / O9 INT_ADD<br/>ram:0x847604<br/>writes u_847728:4<br/>inputs register:0x10:4, 0x1:4"]
F5_O11["scalar_guard_affine_actual_caller / O11 STORE<br/>ram:0x847605<br/>inputs 0x1:8, u_847720:8, u_847728:4"]
class F5_O11 loadStoreOperation;
F5_O12["scalar_guard_affine_actual_caller / O12 COPY<br/>ram:0x847606<br/>writes u_84773c:4<br/>inputs register:0x10:4"]
F5_O13["scalar_guard_affine_actual_caller / O13 INT_ADD<br/>ram:0x847607<br/>writes register:0x10:4<br/>inputs u_84773c:4, 0x1:4"]
F0_V1(["scalar_guarded_payload_reader / V1 SSA output<br/>u_847200:8<br/>def O1"])
F0_V2(["scalar_guarded_payload_reader / V2 SSA output<br/>u_847208:4<br/>def O2"])
F0_V3(["scalar_guarded_payload_reader / V3 SSA output<br/>u_847210:1<br/>def O3"])
F0_V4(["scalar_guarded_payload_reader / V4 SSA output<br/>u_847218:1<br/>def O6"])
F0_V5(["scalar_guarded_payload_reader / V5 SSA output<br/>u_847220:8<br/>def O9"])
F0_V6(["scalar_guarded_payload_reader / V6 SSA output<br/>u_847228:4<br/>def O10"])
F0_V7(["scalar_guarded_payload_reader / V7 local entry<br/>RCX"])
class F0_V7 entryPoint;
F0_V13(["scalar_guarded_payload_reader / V13 local entry<br/>register:0x10:4"])
class F0_V13 entryPoint;
F0_O1["scalar_guarded_payload_reader / O1 INT_ADD<br/>ram:0x847100<br/>writes u_847200:8<br/>inputs RCX, 0x8:8"]
F0_O2["scalar_guarded_payload_reader / O2 LOAD<br/>ram:0x847100<br/>writes u_847208:4<br/>inputs 0x1:8, u_847200:8"]
class F0_O2 loadStoreOperation;
F0_O3["scalar_guarded_payload_reader / O3 INT_EQUAL<br/>ram:0x847100<br/>writes u_847210:1<br/>inputs u_847208:4, 0x1:4"]
F0_O4["scalar_guarded_payload_reader / O4 CBRANCH<br/>ram:0x847100<br/>inputs 0x847102:8, u_847210:1"]
F0_O6["scalar_guarded_payload_reader / O6 INT_EQUAL<br/>ram:0x847102<br/>writes u_847218:1<br/>inputs register:0x10:4, 0x7:4"]
F0_O7["scalar_guarded_payload_reader / O7 CBRANCH<br/>ram:0x847102<br/>inputs 0x847104:8, u_847218:1"]
F0_O9["scalar_guarded_payload_reader / O9 INT_ADD<br/>ram:0x847104<br/>writes u_847220:8<br/>inputs RCX, 0x10:8"]
F0_O10["scalar_guarded_payload_reader / O10 LOAD<br/>ram:0x847104<br/>writes u_847228:4<br/>inputs 0x1:8, u_847220:8"]
class F0_O10 loadStoreOperation;
F0_O11["scalar_guarded_payload_reader / O11 RETURN<br/>ram:0x847104<br/>inputs u_847228:4"]
F1_O1["scalar_guarded_payload_relay / O1 CALL<br/>ram:0x847200<br/>inputs 0x847100:8"]
F5_V4 -->|control / must| F5_O7
F5_V5 -->|value / def-use / must| F5_O11
F5_V7 -->|value / def-use / must| F5_O13
F5_V8 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41; / call chain scalar_guard_affine_actual_caller@ram:8680960/g:6/call:8680968:0| F1_O1
F5_V15 -->|value / def-use / must| F5_O6
F5_V15 -->|value / def-use / must| F5_O9
F5_V15 -->|value / def-use / must| F5_O12
F5_O6 -->|value / def-use / must| F5_V4
F5_O9 -->|value / def-use / must| F5_V5
F5_O12 -->|value / def-use / must| F5_V7
F5_O13 -->|value / def-use / must| F5_V8
F0_V1 -->|address / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41; / call chain scalar_guard_affine_actual_caller@ram:8680960/g:6/call:8680968:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O2
F0_V2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41; / call chain scalar_guard_affine_actual_caller@ram:8680960/g:6/call:8680968:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O3
F0_V3 -->|control / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41; / call chain scalar_guard_affine_actual_caller@ram:8680960/g:6/call:8680968:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O4
F0_V4 -->|control / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41; / call chain scalar_guard_affine_actual_caller@ram:8680960/g:6/call:8680968:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O7
F0_V5 -->|address / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41; / call chain scalar_guard_affine_actual_caller@ram:8680960/g:6/call:8680968:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O10
F0_V6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41; / call chain scalar_guard_affine_actual_caller@ram:8680960/g:6/call:8680968:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O11
F0_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41; / call chain scalar_guard_affine_actual_caller@ram:8680960/g:6/call:8680968:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O1
F0_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41; / call chain scalar_guard_affine_actual_caller@ram:8680960/g:6/call:8680968:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O9
F0_V13 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41; / call chain scalar_guard_affine_actual_caller@ram:8680960/g:6/call:8680968:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O6
F0_O1 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41; / call chain scalar_guard_affine_actual_caller@ram:8680960/g:6/call:8680968:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V1
F0_O2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41; / call chain scalar_guard_affine_actual_caller@ram:8680960/g:6/call:8680968:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V2
F0_O3 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41; / call chain scalar_guard_affine_actual_caller@ram:8680960/g:6/call:8680968:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V3
F0_O6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41; / call chain scalar_guard_affine_actual_caller@ram:8680960/g:6/call:8680968:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V4
F0_O9 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41; / call chain scalar_guard_affine_actual_caller@ram:8680960/g:6/call:8680968:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V5
F0_O10 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41; / call chain scalar_guard_affine_actual_caller@ram:8680960/g:6/call:8680968:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V6
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41; / call chain scalar_guard_affine_actual_caller@ram:8680960/g:6/call:8680968:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V7
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847708:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x6:4&#41; / call chain scalar_guard_affine_actual_caller@ram:8680960/g:6/call:8680968:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V13
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 6: scalar_guard_wrapping_affine_actual_caller / V15 local entry / register:0x10:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F6_V15(("scalar_guard_wrapping_affine_actual_caller / V15 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F6_V15 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F6_V15_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F6_V15_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **34**; nodes: **29**; edges: **28**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F6_V4(["scalar_guard_wrapping_affine_actual_caller / V4 SSA output<br/>u_847818:1<br/>def O6"])
F6_V5(["scalar_guard_wrapping_affine_actual_caller / V5 SSA output<br/>u_847828:4<br/>def O9"])
F6_V7(["scalar_guard_wrapping_affine_actual_caller / V7 SSA output<br/>u_84783c:4<br/>def O12"])
F6_V8(["scalar_guard_wrapping_affine_actual_caller / V8 SSA output<br/>register:0x10:4<br/>def O13"])
F6_V15(("scalar_guard_wrapping_affine_actual_caller / V15 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F6_V15 entryPointOrigin;
F6_O6["scalar_guard_wrapping_affine_actual_caller / O6 INT_EQUAL<br/>ram:0x847702<br/>writes u_847818:1<br/>inputs register:0x10:4, 0xffffffff:4"]
F6_O7["scalar_guard_wrapping_affine_actual_caller / O7 CBRANCH<br/>ram:0x847702<br/>inputs 0x847704:8, u_847818:1"]
F6_O9["scalar_guard_wrapping_affine_actual_caller / O9 INT_ADD<br/>ram:0x847704<br/>writes u_847828:4<br/>inputs register:0x10:4, 0x1:4"]
F6_O11["scalar_guard_wrapping_affine_actual_caller / O11 STORE<br/>ram:0x847705<br/>inputs 0x1:8, u_847820:8, u_847828:4"]
class F6_O11 loadStoreOperation;
F6_O12["scalar_guard_wrapping_affine_actual_caller / O12 COPY<br/>ram:0x847706<br/>writes u_84783c:4<br/>inputs register:0x10:4"]
F6_O13["scalar_guard_wrapping_affine_actual_caller / O13 INT_ADD<br/>ram:0x847707<br/>writes register:0x10:4<br/>inputs u_84783c:4, 0x8:4"]
F0_V1(["scalar_guarded_payload_reader / V1 SSA output<br/>u_847200:8<br/>def O1"])
F0_V2(["scalar_guarded_payload_reader / V2 SSA output<br/>u_847208:4<br/>def O2"])
F0_V3(["scalar_guarded_payload_reader / V3 SSA output<br/>u_847210:1<br/>def O3"])
F0_V4(["scalar_guarded_payload_reader / V4 SSA output<br/>u_847218:1<br/>def O6"])
F0_V5(["scalar_guarded_payload_reader / V5 SSA output<br/>u_847220:8<br/>def O9"])
F0_V6(["scalar_guarded_payload_reader / V6 SSA output<br/>u_847228:4<br/>def O10"])
F0_V7(["scalar_guarded_payload_reader / V7 local entry<br/>RCX"])
class F0_V7 entryPoint;
F0_V13(["scalar_guarded_payload_reader / V13 local entry<br/>register:0x10:4"])
class F0_V13 entryPoint;
F0_O1["scalar_guarded_payload_reader / O1 INT_ADD<br/>ram:0x847100<br/>writes u_847200:8<br/>inputs RCX, 0x8:8"]
F0_O2["scalar_guarded_payload_reader / O2 LOAD<br/>ram:0x847100<br/>writes u_847208:4<br/>inputs 0x1:8, u_847200:8"]
class F0_O2 loadStoreOperation;
F0_O3["scalar_guarded_payload_reader / O3 INT_EQUAL<br/>ram:0x847100<br/>writes u_847210:1<br/>inputs u_847208:4, 0x1:4"]
F0_O4["scalar_guarded_payload_reader / O4 CBRANCH<br/>ram:0x847100<br/>inputs 0x847102:8, u_847210:1"]
F0_O6["scalar_guarded_payload_reader / O6 INT_EQUAL<br/>ram:0x847102<br/>writes u_847218:1<br/>inputs register:0x10:4, 0x7:4"]
F0_O7["scalar_guarded_payload_reader / O7 CBRANCH<br/>ram:0x847102<br/>inputs 0x847104:8, u_847218:1"]
F0_O9["scalar_guarded_payload_reader / O9 INT_ADD<br/>ram:0x847104<br/>writes u_847220:8<br/>inputs RCX, 0x10:8"]
F0_O10["scalar_guarded_payload_reader / O10 LOAD<br/>ram:0x847104<br/>writes u_847228:4<br/>inputs 0x1:8, u_847220:8"]
class F0_O10 loadStoreOperation;
F0_O11["scalar_guarded_payload_reader / O11 RETURN<br/>ram:0x847104<br/>inputs u_847228:4"]
F1_O1["scalar_guarded_payload_relay / O1 CALL<br/>ram:0x847200<br/>inputs 0x847100:8"]
F6_V4 -->|control / must| F6_O7
F6_V5 -->|value / def-use / must| F6_O11
F6_V7 -->|value / def-use / must| F6_O13
F6_V8 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41; / call chain scalar_guard_wrapping_affine_actual_caller@ram:8681216/g:7/call:8681224:0| F1_O1
F6_V15 -->|value / def-use / must| F6_O6
F6_V15 -->|value / def-use / must| F6_O9
F6_V15 -->|value / def-use / must| F6_O12
F6_O6 -->|value / def-use / must| F6_V4
F6_O9 -->|value / def-use / must| F6_V5
F6_O12 -->|value / def-use / must| F6_V7
F6_O13 -->|value / def-use / must| F6_V8
F0_V1 -->|address / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41; / call chain scalar_guard_wrapping_affine_actual_caller@ram:8681216/g:7/call:8681224:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O2
F0_V2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41; / call chain scalar_guard_wrapping_affine_actual_caller@ram:8681216/g:7/call:8681224:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O3
F0_V3 -->|control / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41; / call chain scalar_guard_wrapping_affine_actual_caller@ram:8681216/g:7/call:8681224:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O4
F0_V4 -->|control / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41; / call chain scalar_guard_wrapping_affine_actual_caller@ram:8681216/g:7/call:8681224:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O7
F0_V5 -->|address / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41; / call chain scalar_guard_wrapping_affine_actual_caller@ram:8681216/g:7/call:8681224:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O10
F0_V6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41; / call chain scalar_guard_wrapping_affine_actual_caller@ram:8681216/g:7/call:8681224:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O11
F0_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41; / call chain scalar_guard_wrapping_affine_actual_caller@ram:8681216/g:7/call:8681224:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O1
F0_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41; / call chain scalar_guard_wrapping_affine_actual_caller@ram:8681216/g:7/call:8681224:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O9
F0_V13 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41; / call chain scalar_guard_wrapping_affine_actual_caller@ram:8681216/g:7/call:8681224:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O6
F0_O1 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41; / call chain scalar_guard_wrapping_affine_actual_caller@ram:8681216/g:7/call:8681224:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V1
F0_O2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41; / call chain scalar_guard_wrapping_affine_actual_caller@ram:8681216/g:7/call:8681224:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V2
F0_O3 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41; / call chain scalar_guard_wrapping_affine_actual_caller@ram:8681216/g:7/call:8681224:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V3
F0_O6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41; / call chain scalar_guard_wrapping_affine_actual_caller@ram:8681216/g:7/call:8681224:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V4
F0_O9 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41; / call chain scalar_guard_wrapping_affine_actual_caller@ram:8681216/g:7/call:8681224:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V5
F0_O10 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41; / call chain scalar_guard_wrapping_affine_actual_caller@ram:8681216/g:7/call:8681224:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V6
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41; / call chain scalar_guard_wrapping_affine_actual_caller@ram:8681216/g:7/call:8681224:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V7
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847808:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xffffffff:4&#41; / call chain scalar_guard_wrapping_affine_actual_caller@ram:8681216/g:7/call:8681224:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V13
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 7: scalar_guard_subtractive_affine_actual_caller / V15 local entry / register:0x10:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F7_V15(("scalar_guard_subtractive_affine_actual_caller / V15 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F7_V15 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F7_V15_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F7_V15_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **34**; nodes: **29**; edges: **28**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F7_V4(["scalar_guard_subtractive_affine_actual_caller / V4 SSA output<br/>u_847918:1<br/>def O6"])
F7_V5(["scalar_guard_subtractive_affine_actual_caller / V5 SSA output<br/>u_847928:4<br/>def O9"])
F7_V7(["scalar_guard_subtractive_affine_actual_caller / V7 SSA output<br/>u_84793c:4<br/>def O12"])
F7_V8(["scalar_guard_subtractive_affine_actual_caller / V8 SSA output<br/>register:0x10:4<br/>def O13"])
F7_V15(("scalar_guard_subtractive_affine_actual_caller / V15 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F7_V15 entryPointOrigin;
F7_O6["scalar_guard_subtractive_affine_actual_caller / O6 INT_EQUAL<br/>ram:0x847802<br/>writes u_847918:1<br/>inputs register:0x10:4, 0x8:4"]
F7_O7["scalar_guard_subtractive_affine_actual_caller / O7 CBRANCH<br/>ram:0x847802<br/>inputs 0x847804:8, u_847918:1"]
F7_O9["scalar_guard_subtractive_affine_actual_caller / O9 INT_ADD<br/>ram:0x847804<br/>writes u_847928:4<br/>inputs register:0x10:4, 0x1:4"]
F7_O11["scalar_guard_subtractive_affine_actual_caller / O11 STORE<br/>ram:0x847805<br/>inputs 0x1:8, u_847920:8, u_847928:4"]
class F7_O11 loadStoreOperation;
F7_O12["scalar_guard_subtractive_affine_actual_caller / O12 COPY<br/>ram:0x847806<br/>writes u_84793c:4<br/>inputs register:0x10:4"]
F7_O13["scalar_guard_subtractive_affine_actual_caller / O13 INT_SUB<br/>ram:0x847807<br/>writes register:0x10:4<br/>inputs u_84793c:4, 0x1:4"]
F0_V1(["scalar_guarded_payload_reader / V1 SSA output<br/>u_847200:8<br/>def O1"])
F0_V2(["scalar_guarded_payload_reader / V2 SSA output<br/>u_847208:4<br/>def O2"])
F0_V3(["scalar_guarded_payload_reader / V3 SSA output<br/>u_847210:1<br/>def O3"])
F0_V4(["scalar_guarded_payload_reader / V4 SSA output<br/>u_847218:1<br/>def O6"])
F0_V5(["scalar_guarded_payload_reader / V5 SSA output<br/>u_847220:8<br/>def O9"])
F0_V6(["scalar_guarded_payload_reader / V6 SSA output<br/>u_847228:4<br/>def O10"])
F0_V7(["scalar_guarded_payload_reader / V7 local entry<br/>RCX"])
class F0_V7 entryPoint;
F0_V13(["scalar_guarded_payload_reader / V13 local entry<br/>register:0x10:4"])
class F0_V13 entryPoint;
F0_O1["scalar_guarded_payload_reader / O1 INT_ADD<br/>ram:0x847100<br/>writes u_847200:8<br/>inputs RCX, 0x8:8"]
F0_O2["scalar_guarded_payload_reader / O2 LOAD<br/>ram:0x847100<br/>writes u_847208:4<br/>inputs 0x1:8, u_847200:8"]
class F0_O2 loadStoreOperation;
F0_O3["scalar_guarded_payload_reader / O3 INT_EQUAL<br/>ram:0x847100<br/>writes u_847210:1<br/>inputs u_847208:4, 0x1:4"]
F0_O4["scalar_guarded_payload_reader / O4 CBRANCH<br/>ram:0x847100<br/>inputs 0x847102:8, u_847210:1"]
F0_O6["scalar_guarded_payload_reader / O6 INT_EQUAL<br/>ram:0x847102<br/>writes u_847218:1<br/>inputs register:0x10:4, 0x7:4"]
F0_O7["scalar_guarded_payload_reader / O7 CBRANCH<br/>ram:0x847102<br/>inputs 0x847104:8, u_847218:1"]
F0_O9["scalar_guarded_payload_reader / O9 INT_ADD<br/>ram:0x847104<br/>writes u_847220:8<br/>inputs RCX, 0x10:8"]
F0_O10["scalar_guarded_payload_reader / O10 LOAD<br/>ram:0x847104<br/>writes u_847228:4<br/>inputs 0x1:8, u_847220:8"]
class F0_O10 loadStoreOperation;
F0_O11["scalar_guarded_payload_reader / O11 RETURN<br/>ram:0x847104<br/>inputs u_847228:4"]
F1_O1["scalar_guarded_payload_relay / O1 CALL<br/>ram:0x847200<br/>inputs 0x847100:8"]
F7_V4 -->|control / must| F7_O7
F7_V5 -->|value / def-use / must| F7_O11
F7_V7 -->|value / def-use / must| F7_O13
F7_V8 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41; / call chain scalar_guard_subtractive_affine_actual_caller@ram:8681472/g:8/call:8681480:0| F1_O1
F7_V15 -->|value / def-use / must| F7_O6
F7_V15 -->|value / def-use / must| F7_O9
F7_V15 -->|value / def-use / must| F7_O12
F7_O6 -->|value / def-use / must| F7_V4
F7_O9 -->|value / def-use / must| F7_V5
F7_O12 -->|value / def-use / must| F7_V7
F7_O13 -->|value / def-use / must| F7_V8
F0_V1 -->|address / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41; / call chain scalar_guard_subtractive_affine_actual_caller@ram:8681472/g:8/call:8681480:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O2
F0_V2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41; / call chain scalar_guard_subtractive_affine_actual_caller@ram:8681472/g:8/call:8681480:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O3
F0_V3 -->|control / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41; / call chain scalar_guard_subtractive_affine_actual_caller@ram:8681472/g:8/call:8681480:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O4
F0_V4 -->|control / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41; / call chain scalar_guard_subtractive_affine_actual_caller@ram:8681472/g:8/call:8681480:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O7
F0_V5 -->|address / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41; / call chain scalar_guard_subtractive_affine_actual_caller@ram:8681472/g:8/call:8681480:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O10
F0_V6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41; / call chain scalar_guard_subtractive_affine_actual_caller@ram:8681472/g:8/call:8681480:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O11
F0_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41; / call chain scalar_guard_subtractive_affine_actual_caller@ram:8681472/g:8/call:8681480:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O1
F0_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41; / call chain scalar_guard_subtractive_affine_actual_caller@ram:8681472/g:8/call:8681480:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O9
F0_V13 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41; / call chain scalar_guard_subtractive_affine_actual_caller@ram:8681472/g:8/call:8681480:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O6
F0_O1 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41; / call chain scalar_guard_subtractive_affine_actual_caller@ram:8681472/g:8/call:8681480:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V1
F0_O2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41; / call chain scalar_guard_subtractive_affine_actual_caller@ram:8681472/g:8/call:8681480:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V2
F0_O3 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41; / call chain scalar_guard_subtractive_affine_actual_caller@ram:8681472/g:8/call:8681480:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V3
F0_O6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41; / call chain scalar_guard_subtractive_affine_actual_caller@ram:8681472/g:8/call:8681480:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V4
F0_O9 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41; / call chain scalar_guard_subtractive_affine_actual_caller@ram:8681472/g:8/call:8681480:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V5
F0_O10 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41; / call chain scalar_guard_subtractive_affine_actual_caller@ram:8681472/g:8/call:8681480:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V6
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41; / call chain scalar_guard_subtractive_affine_actual_caller@ram:8681472/g:8/call:8681480:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V7
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847908:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0x8:4&#41; / call chain scalar_guard_subtractive_affine_actual_caller@ram:8681472/g:8/call:8681480:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V13
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 8: scalar_guard_reversed_affine_actual_caller / V15 local entry / register:0x10:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F8_V15(("scalar_guard_reversed_affine_actual_caller / V15 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F8_V15 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F8_V15_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F8_V15_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **34**; nodes: **29**; edges: **28**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F8_V4(["scalar_guard_reversed_affine_actual_caller / V4 SSA output<br/>u_847a18:1<br/>def O6"])
F8_V5(["scalar_guard_reversed_affine_actual_caller / V5 SSA output<br/>u_847a28:4<br/>def O9"])
F8_V7(["scalar_guard_reversed_affine_actual_caller / V7 SSA output<br/>u_847a3c:4<br/>def O12"])
F8_V8(["scalar_guard_reversed_affine_actual_caller / V8 SSA output<br/>register:0x10:4<br/>def O13"])
F8_V15(("scalar_guard_reversed_affine_actual_caller / V15 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F8_V15 entryPointOrigin;
F8_O6["scalar_guard_reversed_affine_actual_caller / O6 INT_EQUAL<br/>ram:0x847902<br/>writes u_847a18:1<br/>inputs register:0x10:4, 0xfffffffa:4"]
F8_O7["scalar_guard_reversed_affine_actual_caller / O7 CBRANCH<br/>ram:0x847902<br/>inputs 0x847904:8, u_847a18:1"]
F8_O9["scalar_guard_reversed_affine_actual_caller / O9 INT_ADD<br/>ram:0x847904<br/>writes u_847a28:4<br/>inputs register:0x10:4, 0x1:4"]
F8_O11["scalar_guard_reversed_affine_actual_caller / O11 STORE<br/>ram:0x847905<br/>inputs 0x1:8, u_847a20:8, u_847a28:4"]
class F8_O11 loadStoreOperation;
F8_O12["scalar_guard_reversed_affine_actual_caller / O12 COPY<br/>ram:0x847906<br/>writes u_847a3c:4<br/>inputs register:0x10:4"]
F8_O13["scalar_guard_reversed_affine_actual_caller / O13 INT_SUB<br/>ram:0x847907<br/>writes register:0x10:4<br/>inputs 0x1:4, u_847a3c:4"]
F0_V1(["scalar_guarded_payload_reader / V1 SSA output<br/>u_847200:8<br/>def O1"])
F0_V2(["scalar_guarded_payload_reader / V2 SSA output<br/>u_847208:4<br/>def O2"])
F0_V3(["scalar_guarded_payload_reader / V3 SSA output<br/>u_847210:1<br/>def O3"])
F0_V4(["scalar_guarded_payload_reader / V4 SSA output<br/>u_847218:1<br/>def O6"])
F0_V5(["scalar_guarded_payload_reader / V5 SSA output<br/>u_847220:8<br/>def O9"])
F0_V6(["scalar_guarded_payload_reader / V6 SSA output<br/>u_847228:4<br/>def O10"])
F0_V7(["scalar_guarded_payload_reader / V7 local entry<br/>RCX"])
class F0_V7 entryPoint;
F0_V13(["scalar_guarded_payload_reader / V13 local entry<br/>register:0x10:4"])
class F0_V13 entryPoint;
F0_O1["scalar_guarded_payload_reader / O1 INT_ADD<br/>ram:0x847100<br/>writes u_847200:8<br/>inputs RCX, 0x8:8"]
F0_O2["scalar_guarded_payload_reader / O2 LOAD<br/>ram:0x847100<br/>writes u_847208:4<br/>inputs 0x1:8, u_847200:8"]
class F0_O2 loadStoreOperation;
F0_O3["scalar_guarded_payload_reader / O3 INT_EQUAL<br/>ram:0x847100<br/>writes u_847210:1<br/>inputs u_847208:4, 0x1:4"]
F0_O4["scalar_guarded_payload_reader / O4 CBRANCH<br/>ram:0x847100<br/>inputs 0x847102:8, u_847210:1"]
F0_O6["scalar_guarded_payload_reader / O6 INT_EQUAL<br/>ram:0x847102<br/>writes u_847218:1<br/>inputs register:0x10:4, 0x7:4"]
F0_O7["scalar_guarded_payload_reader / O7 CBRANCH<br/>ram:0x847102<br/>inputs 0x847104:8, u_847218:1"]
F0_O9["scalar_guarded_payload_reader / O9 INT_ADD<br/>ram:0x847104<br/>writes u_847220:8<br/>inputs RCX, 0x10:8"]
F0_O10["scalar_guarded_payload_reader / O10 LOAD<br/>ram:0x847104<br/>writes u_847228:4<br/>inputs 0x1:8, u_847220:8"]
class F0_O10 loadStoreOperation;
F0_O11["scalar_guarded_payload_reader / O11 RETURN<br/>ram:0x847104<br/>inputs u_847228:4"]
F1_O1["scalar_guarded_payload_relay / O1 CALL<br/>ram:0x847200<br/>inputs 0x847100:8"]
F8_V4 -->|control / must| F8_O7
F8_V5 -->|value / def-use / must| F8_O11
F8_V7 -->|value / def-use / must| F8_O13
F8_V8 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41; / call chain scalar_guard_reversed_affine_actual_caller@ram:8681728/g:9/call:8681736:0| F1_O1
F8_V15 -->|value / def-use / must| F8_O6
F8_V15 -->|value / def-use / must| F8_O9
F8_V15 -->|value / def-use / must| F8_O12
F8_O6 -->|value / def-use / must| F8_V4
F8_O9 -->|value / def-use / must| F8_V5
F8_O12 -->|value / def-use / must| F8_V7
F8_O13 -->|value / def-use / must| F8_V8
F0_V1 -->|address / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41; / call chain scalar_guard_reversed_affine_actual_caller@ram:8681728/g:9/call:8681736:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O2
F0_V2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41; / call chain scalar_guard_reversed_affine_actual_caller@ram:8681728/g:9/call:8681736:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O3
F0_V3 -->|control / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41; / call chain scalar_guard_reversed_affine_actual_caller@ram:8681728/g:9/call:8681736:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O4
F0_V4 -->|control / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41; / call chain scalar_guard_reversed_affine_actual_caller@ram:8681728/g:9/call:8681736:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O7
F0_V5 -->|address / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41; / call chain scalar_guard_reversed_affine_actual_caller@ram:8681728/g:9/call:8681736:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O10
F0_V6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41; / call chain scalar_guard_reversed_affine_actual_caller@ram:8681728/g:9/call:8681736:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O11
F0_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41; / call chain scalar_guard_reversed_affine_actual_caller@ram:8681728/g:9/call:8681736:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O1
F0_V7 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41; / call chain scalar_guard_reversed_affine_actual_caller@ram:8681728/g:9/call:8681736:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O9
F0_V13 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41; / call chain scalar_guard_reversed_affine_actual_caller@ram:8681728/g:9/call:8681736:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_O6
F0_O1 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41; / call chain scalar_guard_reversed_affine_actual_caller@ram:8681728/g:9/call:8681736:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V1
F0_O2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41; / call chain scalar_guard_reversed_affine_actual_caller@ram:8681728/g:9/call:8681736:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V2
F0_O3 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41; / call chain scalar_guard_reversed_affine_actual_caller@ram:8681728/g:9/call:8681736:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V3
F0_O6 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41; / call chain scalar_guard_reversed_affine_actual_caller@ram:8681728/g:9/call:8681736:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V4
F0_O9 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41; / call chain scalar_guard_reversed_affine_actual_caller@ram:8681728/g:9/call:8681736:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V5
F0_O10 -->|value / def-use / must / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41; / call chain scalar_guard_reversed_affine_actual_caller@ram:8681728/g:9/call:8681736:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V6
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41; / call chain scalar_guard_reversed_affine_actual_caller@ram:8681728/g:9/call:8681736:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V7
F1_O1 -.->|call input / may / &#40;&#40;true &amp;&amp; value:v2&#91;u_847a08:4&#93; == 0x1:4&#41; &amp;&amp; register:16:4 == 0xfffffffa:4&#41; / call chain scalar_guard_reversed_affine_actual_caller@ram:8681728/g:9/call:8681736:0 -&gt; scalar_guarded_payload_relay@ram:8679936/g:2/call:8679936:0| F0_V13
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

