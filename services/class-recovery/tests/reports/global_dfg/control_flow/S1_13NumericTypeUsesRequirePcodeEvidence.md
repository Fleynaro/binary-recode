# Global DFG Integration Report: S1_13NumericTypeUsesRequirePcodeEvidence

Scalar type candidates come from typed Low P-code uses. Signed and unsigned comparisons keep one integer-bit candidate, a loaded payload becomes a pointer only where a guarded downstream access dereferences it, and a 128-bit memory container exposes only the scalar lanes actually consumed. A separate exact XMM0 vector return supplies vector-value evidence without implying a homogeneous vec4 layout.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["fx_numeric_uses<br/>ram:0x832000"])
CALL_F1(["fx_numeric_simd<br/>ram:0x833000"])
CALL_F2(["fx_vector_source<br/>ram:0x834000"])
CALL_F1 -->|O3 at ram:0x833000 / direct| CALL_F2
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-7ae793427c683553875ff6d1362d78014ff5e34645e4c1a82571cbea39a48b3c` (epoch 1) pinned to Global DFG target revision 3. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| fx_numeric_uses | none | no | none |
| fx_numeric_simd | none | no | none |
| fx_vector_source | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| fx_numeric_simd | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| fx_vector_source | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| fx_numeric_uses | ram:0x832000 | 3 | 20 | 29 | 0 | 5 | yes |
| fx_numeric_simd | ram:0x833000 | 1 | 9 | 16 | 1 | 1 | yes |
| fx_vector_source | ram:0x834000 | 1 | 8 | 14 | 0 | 1 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| fx_numeric_simd@ram:8597504/g:3/call:8597504:2 | fx_vector_source | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |

## Function fx_numeric_uses

Entry: ram:0x832000; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct NumericRecord { unsigned int raw_flags; float mass; double velocity; unsigned long long payload; };
void fx_numeric_uses(NumericRecord *p) {
    unsigned int flags = p->raw_flags;
    float mass = p->mass * 9.81f;
    double adjusted = p->velocity + 1.5;
    unsigned long long bits_plus_one = bit_cast<unsigned long long>(adjusted) + 1;
    (void)((int)flags < 0); (void)(flags < 7);
    if (p->payload != 0) { unsigned int child = *(unsigned int *)(p->payload + 4) + 1; (void)child; }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x832000 | 0 | INT_ADD | u_832100:8 | RCX, 0x0:8 |
| ram:0x832000 | 1 | LOAD | u_832108:4 | 0x1:8, u_832100:8 |
| ram:0x832000 | 2 | INT_ADD | u_832110:8 | RCX, 0x4:8 |
| ram:0x832000 | 3 | LOAD | u_832118:4 | 0x1:8, u_832110:8 |
| ram:0x832000 | 4 | INT_ADD | u_832120:8 | RCX, 0x8:8 |
| ram:0x832000 | 5 | LOAD | u_832128:8 | 0x1:8, u_832120:8 |
| ram:0x832000 | 6 | INT_ADD | u_832130:8 | RCX, 0x10:8 |
| ram:0x832000 | 7 | LOAD | u_832138:8 | 0x1:8, u_832130:8 |
| ram:0x832000 | 8 | FLOAT_MULT | u_832140:4 | u_832118:4, 0x411cf5c3:4 |
| ram:0x832000 | 9 | FLOAT_ADD | u_832148:8 | u_832128:8, 0x3ff8000000000000:8 |
| ram:0x832000 | 10 | INT_ADD | u_832150:8 | u_832148:8, 0x1:8 |
| ram:0x832000 | 11 | INT_SLESS | u_832158:1 | u_832108:4, 0x0:4 |
| ram:0x832000 | 12 | INT_LESS | u_832160:1 | u_832108:4, 0x7:4 |
| ram:0x832000 | 13 | INT_NOTEQUAL | u_832168:1 | u_832138:8, 0x0:8 |
| ram:0x832000 | 14 | CBRANCH | — | 0x832002:8, u_832168:1 |
| ram:0x832001 | 0 | RETURN | — | 0x0:4 |
| ram:0x832002 | 0 | INT_ADD | u_832170:8 | u_832138:8, 0x4:8 |
| ram:0x832002 | 1 | LOAD | u_832178:4 | 0x1:8, u_832170:8 |
| ram:0x832002 | 2 | INT_ADD | u_832180:4 | u_832178:4, 0x1:4 |
| ram:0x832002 | 3 | RETURN | — | 0x0:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x832000 … ram:0x832000\nops=15"]
F0_B2["B2\nram:0x832001 … ram:0x832001\nops=1"]
F0_B3["B3\nram:0x832002 … ram:0x832002\nops=4"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B3
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v8[u_832138:8] != 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v8[u_832138:8] == 0x0:8 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V9["V9 SSA output\nu_832140:4"]
F0_V11["V11 SSA output\nu_832150:8"]
F0_V12["V12 SSA output\nu_832158:1"]
F0_V13["V13 SSA output\nu_832160:1"]
F0_V17["V17 SSA output\nu_832180:4"]
F0_V18["V18 local entry\nRCX"]
class F0_V18 entryPoint;
F0_V19["V19 constant\n0x0:8\n0x0"]
class F0_V19 constantValue;
F0_V20["V20 constant\n0x1:8\n0x1"]
class F0_V20 constantValue;
F0_V21["V21 constant\n0x4:8\n0x4"]
class F0_V21 constantValue;
F0_V22["V22 constant\n0x8:8\n0x8"]
class F0_V22 constantValue;
F0_V23["V23 constant\n0x10:8\n0x10"]
class F0_V23 constantValue;
F0_V24["V24 constant\n0x411cf5c3:4\n0x411cf5c3"]
class F0_V24 constantValue;
F0_V25["V25 constant\n0x3ff8000000000000:8\n0x3ff8000000000000"]
class F0_V25 constantValue;
F0_V26["V26 constant\n0x0:4\n0x0"]
class F0_V26 constantValue;
F0_V27["V27 constant\n0x7:4\n0x7"]
class F0_V27 constantValue;
F0_V28["V28 constant\n0x832002:8\n0x832002"]
class F0_V28 constantValue;
F0_V29["V29 constant\n0x1:4\n0x1"]
class F0_V29 constantValue;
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
F0_O8["O8 LOAD\nB1"]
class F0_O8 loadStoreOperation;
F0_O9["O9 FLOAT_MULT\nB1"]
F0_O10["O10 FLOAT_ADD\nB1"]
F0_O11["O11 INT_ADD\nB1"]
F0_O12["O12 INT_SLESS\nB1"]
F0_O13["O13 INT_LESS\nB1"]
F0_O14["O14 INT_NOTEQUAL\nB1"]
F0_O15["O15 CBRANCH\nB1"]
F0_O16["O16 RETURN\nB2"]
F0_O17["O17 INT_ADD\nB3"]
F0_O18["O18 LOAD\nB3"]
class F0_O18 loadStoreOperation;
F0_O19["O19 INT_ADD\nB3"]
F0_O20["O20 RETURN\nB3"]
F0_V18 -->|input 0| F0_O1
F0_V19 -->|input 1| F0_O1
F0_V20 -->|input 0| F0_O2
F0_O1 -->|writes u_832100:8 / input 1| F0_O2
F0_V18 -->|input 0| F0_O3
F0_V21 -->|input 1| F0_O3
F0_V20 -->|input 0| F0_O4
F0_O3 -->|writes u_832110:8 / input 1| F0_O4
F0_V18 -->|input 0| F0_O5
F0_V22 -->|input 1| F0_O5
F0_V20 -->|input 0| F0_O6
F0_O5 -->|writes u_832120:8 / input 1| F0_O6
F0_V18 -->|input 0| F0_O7
F0_V23 -->|input 1| F0_O7
F0_V20 -->|input 0| F0_O8
F0_O7 -->|writes u_832130:8 / input 1| F0_O8
F0_O4 -->|writes u_832118:4 / input 0| F0_O9
F0_V24 -->|input 1| F0_O9
F0_O9 -->|writes u_832140:4| F0_V9
F0_O6 -->|writes u_832128:8 / input 0| F0_O10
F0_V25 -->|input 1| F0_O10
F0_O10 -->|writes u_832148:8 / input 0| F0_O11
F0_V20 -->|input 1| F0_O11
F0_O11 -->|writes u_832150:8| F0_V11
F0_O2 -->|writes u_832108:4 / input 0| F0_O12
F0_V26 -->|input 1| F0_O12
F0_O12 -->|writes u_832158:1| F0_V12
F0_O2 -->|writes u_832108:4 / input 0| F0_O13
F0_V27 -->|input 1| F0_O13
F0_O13 -->|writes u_832160:1| F0_V13
F0_O8 -->|writes u_832138:8 / input 0| F0_O14
F0_V19 -->|input 1| F0_O14
F0_V28 -->|input 0| F0_O15
F0_O14 -->|writes u_832168:1 / input 1| F0_O15
F0_V26 -->|input 0| F0_O16
F0_O8 -->|writes u_832138:8 / input 0| F0_O17
F0_V21 -->|input 1| F0_O17
F0_V20 -->|input 0| F0_O18
F0_O17 -->|writes u_832170:8 / input 1| F0_O18
F0_O18 -->|writes u_832178:4 / input 0| F0_O19
F0_V29 -->|input 1| F0_O19
F0_O19 -->|writes u_832180:4| F0_V17
F0_V26 -->|input 0| F0_O20
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x832000 + 0 | INT_ADD | V18, V19 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x832000 + 1 | LOAD | V20, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x832000 + 2 | INT_ADD | V18, V21 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x832000 + 3 | LOAD | V20, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x832000 + 4 | INT_ADD | V18, V22 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x832000 + 5 | LOAD | V20, V5 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x832000 + 6 | INT_ADD | V18, V23 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x832000 + 7 | LOAD | V20, V7 | V8 | true | exact under CFG |
| O9 | B1 | ram:0x832000 + 8 | FLOAT_MULT | V4, V24 | V9 | true | exact under CFG |
| O10 | B1 | ram:0x832000 + 9 | FLOAT_ADD | V6, V25 | V10 | true | exact under CFG |
| O11 | B1 | ram:0x832000 + 10 | INT_ADD | V10, V20 | V11 | true | exact under CFG |
| O12 | B1 | ram:0x832000 + 11 | INT_SLESS | V2, V26 | V12 | true | exact under CFG |
| O13 | B1 | ram:0x832000 + 12 | INT_LESS | V2, V27 | V13 | true | exact under CFG |
| O14 | B1 | ram:0x832000 + 13 | INT_NOTEQUAL | V8, V19 | V14 | true | exact under CFG |
| O15 | B1 | ram:0x832000 + 14 | CBRANCH | V28, V14 | — | true | exact under CFG |
| O16 | B2 | ram:0x832001 + 0 | RETURN | V26 | — | (true && value:v8[u_832138:8] == 0x0:8) | exact under CFG |
| O17 | B3 | ram:0x832002 + 0 | INT_ADD | V8, V21 | V15 | (true && value:v8[u_832138:8] != 0x0:8) | exact under CFG |
| O18 | B3 | ram:0x832002 + 1 | LOAD | V20, V15 | V16 | (true && value:v8[u_832138:8] != 0x0:8) | exact under CFG |
| O19 | B3 | ram:0x832002 + 2 | INT_ADD | V16, V29 | V17 | (true && value:v8[u_832138:8] != 0x0:8) | exact under CFG |
| O20 | B3 | ram:0x832002 + 3 | RETURN | V26 | — | (true && value:v8[u_832138:8] != 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_832100:8 | O1 | — |  | yes |
| V2 | SSA output | u_832108:4 | O2 | — |  | yes |
| V3 | SSA output | u_832110:8 | O3 | — |  | yes |
| V4 | SSA output | u_832118:4 | O4 | — |  | yes |
| V5 | SSA output | u_832120:8 | O5 | — |  | yes |
| V6 | SSA output | u_832128:8 | O6 | — |  | yes |
| V7 | SSA output | u_832130:8 | O7 | — |  | yes |
| V8 | SSA output | u_832138:8 | O8 | — |  | yes |
| V9 | SSA output | u_832140:4 | O9 | — |  | yes |
| V10 | SSA output | u_832148:8 | O10 | — |  | yes |
| V11 | SSA output | u_832150:8 | O11 | — |  | yes |
| V12 | SSA output | u_832158:1 | O12 | — |  | yes |
| V13 | SSA output | u_832160:1 | O13 | — |  | yes |
| V14 | SSA output | u_832168:1 | O14 | — |  | yes |
| V15 | SSA output | u_832170:8 | O17 | — |  | yes |
| V16 | SSA output | u_832178:4 | O18 | — |  | yes |
| V17 | SSA output | u_832180:4 | O19 | — |  | yes |
| V18 | local entry | RCX | — | — |  | yes |
| V19 | constant | 0x0:8 | — | 0x0 |  | yes |
| V20 | constant | 0x1:8 | — | 0x1 |  | yes |
| V21 | constant | 0x4:8 | — | 0x4 |  | yes |
| V22 | constant | 0x8:8 | — | 0x8 |  | yes |
| V23 | constant | 0x10:8 | — | 0x10 |  | yes |
| V24 | constant | 0x411cf5c3:4 | — | 0x411cf5c3 |  | yes |
| V25 | constant | 0x3ff8000000000000:8 | — | 0x3ff8000000000000 |  | yes |
| V26 | constant | 0x0:4 | — | 0x0 |  | yes |
| V27 | constant | 0x7:4 | — | 0x7 |  | yes |
| V28 | constant | 0x832002:8 | — | 0x832002 |  | yes |
| V29 | constant | 0x1:4 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V18 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_832100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V18 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 LOAD input[1] | V3 | u_832110:8 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_ADD input[0] | V18 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O6 LOAD input[1] | V5 | u_832120:8 |
| RCX (register offset 0x8, 8 bytes) | O7 INT_ADD input[0] | V18 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O8 LOAD input[1] | V7 | u_832130:8 |
| RCX (register offset 0x8, 8 bytes) | O9 FLOAT_MULT input[0] | V4 | u_832118:4 |
| RCX (register offset 0x8, 8 bytes) | O10 FLOAT_ADD input[0] | V6 | u_832128:8 |
| RCX (register offset 0x8, 8 bytes) | O11 INT_ADD input[0] | V10 | u_832148:8 |
| RCX (register offset 0x8, 8 bytes) | O12 INT_SLESS input[0] | V2 | u_832108:4 |
| RCX (register offset 0x8, 8 bytes) | O13 INT_LESS input[0] | V2 | u_832108:4 |
| RCX (register offset 0x8, 8 bytes) | O14 INT_NOTEQUAL input[0] | V8 | u_832138:8 |
| RCX (register offset 0x8, 8 bytes) | O15 CBRANCH input[1] | V14 | u_832168:1 |
| RCX (register offset 0x8, 8 bytes) | O17 INT_ADD input[0] | V8 | u_832138:8 |
| RCX (register offset 0x8, 8 bytes) | O18 LOAD input[1] | V15 | u_832170:8 |
| RCX (register offset 0x8, 8 bytes) | O19 INT_ADD input[0] | V16 | u_832178:4 |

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
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O4 | LOAD | V3 | V4 | 4 | M1 | no |
| M3 | O6 | LOAD | V5 | V6 | 8 | M2 | no |
| M4 | O8 | LOAD | V7 | V8 | 8 | M3 | no |
| M5 | O18 | LOAD | V15 | V16 | 4 | M4 | no |

## Function fx_numeric_simd

Entry: ram:0x833000; local graph revision: 3; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void fx_numeric_simd(unsigned char *p) {
    unsigned __int128 opaque = load128(p + 0x30); (void)opaque;
    unsigned __int128 returned = fx_vector_source(p);
    float lane0 = bit_cast<float>((unsigned int)returned) * 2.0f;
    unsigned int lane1 = (unsigned int)(returned >> 32) + 1;
    observe(lane0, lane1);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x833000 | 0 | INT_ADD | u_833138:8 | RCX, 0x30:8 |
| ram:0x833000 | 1 | LOAD | u_833140:16 | 0x1:8, u_833138:8 |
| ram:0x833000 | 2 | CALL | — | 0x834000:8 |
| ram:0x833000 | 3 | COPY | u_833108:16 | XMM0_vector |
| ram:0x833000 | 4 | SUBPIECE | u_833118:4 | u_833108:16, 0x0:4 |
| ram:0x833000 | 5 | SUBPIECE | u_833120:4 | u_833108:16, 0x4:4 |
| ram:0x833000 | 6 | FLOAT_MULT | u_833128:4 | u_833118:4, 0x40000000:4 |
| ram:0x833000 | 7 | INT_ADD | u_833130:4 | u_833120:4, 0x1:4 |
| ram:0x833000 | 8 | RETURN | — | 0x0:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x833000 … ram:0x833000\nops=9"]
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
F1_V1["V1 call effect\nXMM0_vector"]
F1_V3["V3 SSA output\nu_833140:16"]
F1_V7["V7 SSA output\nu_833128:4"]
F1_V8["V8 SSA output\nu_833130:4"]
F1_V9["V9 local entry\nRCX"]
class F1_V9 entryPoint;
F1_V10["V10 constant\n0x30:8\n0x30"]
class F1_V10 constantValue;
F1_V11["V11 constant\n0x1:8\n0x1"]
class F1_V11 constantValue;
F1_V12["V12 constant\n0x834000:8\n0x834000"]
class F1_V12 constantValue;
F1_V13["V13 constant\n0x0:4\n0x0"]
class F1_V13 constantValue;
F1_V14["V14 constant\n0x4:4\n0x4"]
class F1_V14 constantValue;
F1_V15["V15 constant\n0x40000000:4\n0x40000000"]
class F1_V15 constantValue;
F1_V16["V16 constant\n0x1:4\n0x1"]
class F1_V16 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 CALL\nB1"]
F1_O4["O4 COPY\nB1"]
F1_O5["O5 SUBPIECE\nB1"]
F1_O6["O6 SUBPIECE\nB1"]
F1_O7["O7 FLOAT_MULT\nB1"]
F1_O8["O8 INT_ADD\nB1"]
F1_O9["O9 RETURN\nB1"]
F1_V9 -->|input 0| F1_O1
F1_V10 -->|input 1| F1_O1
F1_V11 -->|input 0| F1_O2
F1_O1 -->|writes u_833138:8 / input 1| F1_O2
F1_O2 -->|writes u_833140:16| F1_V3
F1_V12 -->|input 0| F1_O3
F1_V1 -->|input 0| F1_O4
F1_O4 -->|writes u_833108:16 / input 0| F1_O5
F1_V13 -->|input 1| F1_O5
F1_O4 -->|writes u_833108:16 / input 0| F1_O6
F1_V14 -->|input 1| F1_O6
F1_O5 -->|writes u_833118:4 / input 0| F1_O7
F1_V15 -->|input 1| F1_O7
F1_O7 -->|writes u_833128:4| F1_V7
F1_O6 -->|writes u_833120:4 / input 0| F1_O8
F1_V16 -->|input 1| F1_O8
F1_O8 -->|writes u_833130:4| F1_V8
F1_V13 -->|input 0| F1_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x833000 + 0 | INT_ADD | V9, V10 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x833000 + 1 | LOAD | V11, V2 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x833000 + 2 | CALL | V12 | — | true | exact under CFG |
| O4 | B1 | ram:0x833000 + 3 | COPY | V1 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x833000 + 4 | SUBPIECE | V4, V13 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x833000 + 5 | SUBPIECE | V4, V14 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x833000 + 6 | FLOAT_MULT | V5, V15 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x833000 + 7 | INT_ADD | V6, V16 | V8 | true | exact under CFG |
| O9 | B1 | ram:0x833000 + 8 | RETURN | V13 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | XMM0_vector | O3 | — |  | yes |
| V2 | SSA output | u_833138:8 | O1 | — |  | yes |
| V3 | SSA output | u_833140:16 | O2 | — |  | yes |
| V4 | SSA output | u_833108:16 | O4 | — |  | yes |
| V5 | SSA output | u_833118:4 | O5 | — |  | yes |
| V6 | SSA output | u_833120:4 | O6 | — |  | yes |
| V7 | SSA output | u_833128:4 | O7 | — |  | yes |
| V8 | SSA output | u_833130:4 | O8 | — |  | yes |
| V9 | local entry | RCX | — | — |  | yes |
| V10 | constant | 0x30:8 | — | 0x30 |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
| V12 | constant | 0x834000:8 | — | 0x834000 |  | yes |
| V13 | constant | 0x0:4 | — | 0x0 |  | yes |
| V14 | constant | 0x4:4 | — | 0x4 |  | yes |
| V15 | constant | 0x40000000:4 | — | 0x40000000 |  | yes |
| V16 | constant | 0x1:4 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V2 | u_833138:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| XMM0 (register offset 0x100, 4 bytes) | unknown | 4 adjacent byte-level facts |
| XMM0_vector (register offset 0x100, 16 bytes) | unknown | Exact tracked range |
| XMM0_Qa slice at byte +4 (register offset 0x104, 4 bytes) | unknown | 4 adjacent byte-level facts |
| XMM1 (register offset 0x108, 4 bytes) | unknown | 4 adjacent byte-level facts |
| XMM1_Qa slice at byte +4 (register offset 0x10c, 4 bytes) | unknown | 4 adjacent byte-level facts |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| fx_numeric_simd@ram:8597504/g:3/call:8597504:2 | 0 | O3 | V12 | 0x834000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V2 | V3 | 16 | none observed | no |

## Function fx_vector_source

Entry: ram:0x834000; local graph revision: 2; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
vector_bits_128 fx_vector_source(unsigned char *p) {
    vector_bits_128 raw = load128(p + 0x20);
    float lane0 = bit_cast<float>((unsigned int)raw) * 2.0f;
    unsigned int lane1 = (unsigned int)(raw >> 32) + 1;
    observe(lane0, lane1);
    return raw;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x834000 | 0 | INT_ADD | u_834100:8 | RCX, 0x20:8 |
| ram:0x834000 | 1 | LOAD | u_834108:16 | 0x1:8, u_834100:8 |
| ram:0x834000 | 2 | SUBPIECE | u_834118:4 | u_834108:16, 0x0:4 |
| ram:0x834000 | 3 | SUBPIECE | u_834120:4 | u_834108:16, 0x4:4 |
| ram:0x834000 | 4 | FLOAT_MULT | u_834128:4 | u_834118:4, 0x40000000:4 |
| ram:0x834000 | 5 | INT_ADD | u_834130:4 | u_834120:4, 0x1:4 |
| ram:0x834000 | 6 | COPY | XMM0_vector | u_834108:16 |
| ram:0x834000 | 7 | RETURN | — | 0x0:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x834000 … ram:0x834000\nops=8"]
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
F2_V5["V5 SSA output\nu_834128:4"]
F2_V6["V6 SSA output\nu_834130:4"]
F2_V7["V7 SSA output\nXMM0_vector"]
F2_V8["V8 local entry\nRCX"]
class F2_V8 entryPoint;
F2_V9["V9 constant\n0x20:8\n0x20"]
class F2_V9 constantValue;
F2_V10["V10 constant\n0x1:8\n0x1"]
class F2_V10 constantValue;
F2_V11["V11 constant\n0x0:4\n0x0"]
class F2_V11 constantValue;
F2_V12["V12 constant\n0x4:4\n0x4"]
class F2_V12 constantValue;
F2_V13["V13 constant\n0x40000000:4\n0x40000000"]
class F2_V13 constantValue;
F2_V14["V14 constant\n0x1:4\n0x1"]
class F2_V14 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 SUBPIECE\nB1"]
F2_O4["O4 SUBPIECE\nB1"]
F2_O5["O5 FLOAT_MULT\nB1"]
F2_O6["O6 INT_ADD\nB1"]
F2_O7["O7 COPY\nB1"]
F2_O8["O8 RETURN\nB1"]
F2_V8 -->|input 0| F2_O1
F2_V9 -->|input 1| F2_O1
F2_V10 -->|input 0| F2_O2
F2_O1 -->|writes u_834100:8 / input 1| F2_O2
F2_O2 -->|writes u_834108:16 / input 0| F2_O3
F2_V11 -->|input 1| F2_O3
F2_O2 -->|writes u_834108:16 / input 0| F2_O4
F2_V12 -->|input 1| F2_O4
F2_O3 -->|writes u_834118:4 / input 0| F2_O5
F2_V13 -->|input 1| F2_O5
F2_O5 -->|writes u_834128:4| F2_V5
F2_O4 -->|writes u_834120:4 / input 0| F2_O6
F2_V14 -->|input 1| F2_O6
F2_O6 -->|writes u_834130:4| F2_V6
F2_O2 -->|writes u_834108:16 / input 0| F2_O7
F2_O7 -->|writes XMM0_vector| F2_V7
F2_V11 -->|input 0| F2_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x834000 + 0 | INT_ADD | V8, V9 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x834000 + 1 | LOAD | V10, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x834000 + 2 | SUBPIECE | V2, V11 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x834000 + 3 | SUBPIECE | V2, V12 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x834000 + 4 | FLOAT_MULT | V3, V13 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x834000 + 5 | INT_ADD | V4, V14 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x834000 + 6 | COPY | V2 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x834000 + 7 | RETURN | V11 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_834100:8 | O1 | — |  | yes |
| V2 | SSA output | u_834108:16 | O2 | — |  | yes |
| V3 | SSA output | u_834118:4 | O3 | — |  | yes |
| V4 | SSA output | u_834120:4 | O4 | — |  | yes |
| V5 | SSA output | u_834128:4 | O5 | — |  | yes |
| V6 | SSA output | u_834130:4 | O6 | — |  | yes |
| V7 | SSA output | XMM0_vector | O7 | — |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x20:8 | — | 0x20 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x0:4 | — | 0x0 |  | yes |
| V12 | constant | 0x4:4 | — | 0x4 |  | yes |
| V13 | constant | 0x40000000:4 | — | 0x40000000 |  | yes |
| V14 | constant | 0x1:4 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_834100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 SUBPIECE input[0] | V2 | u_834108:16 |
| RCX (register offset 0x8, 8 bytes) | O4 SUBPIECE input[0] | V2 | u_834108:16 |
| RCX (register offset 0x8, 8 bytes) | O5 FLOAT_MULT input[0] | V3 | u_834118:4 |
| RCX (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V4 | u_834120:4 |
| RCX (register offset 0x8, 8 bytes) | O7 COPY input[0] | V2 | u_834108:16 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| XMM0 (register offset 0x100, 4 bytes) | proven no | 4 adjacent byte-level facts |
| XMM0_vector (register offset 0x100, 16 bytes) | proven no | Exact tracked range |
| XMM0_Qa slice at byte +4 (register offset 0x104, 4 bytes) | proven no | 4 adjacent byte-level facts |
| XMM1 (register offset 0x108, 4 bytes) | proven no | 4 adjacent byte-level facts |
| XMM1_Qa slice at byte +4 (register offset 0x10c, 4 bytes) | proven no | 4 adjacent byte-level facts |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 16 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: fx_vector_source / V8 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **3**; nodes: **2**; edges: **1**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V9(["fx_numeric_simd / V9 local entry<br/>RCX"])
class F1_V9 entryPoint;
F2_V8(("fx_vector_source / V8 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F2_V8 entryPointOrigin;
F2_V8 -.->|call input / may| F1_V9
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V8_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V8_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **26**; nodes: **26**; edges: **25**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["fx_numeric_simd / V1 call effect<br/>XMM0_vector<br/>def O3"])
F1_V4(["fx_numeric_simd / V4 SSA output<br/>u_833108:16<br/>def O4"])
F1_V5(["fx_numeric_simd / V5 SSA output<br/>u_833118:4<br/>def O5"])
F1_V6(["fx_numeric_simd / V6 SSA output<br/>u_833120:4<br/>def O6"])
F1_V7(["fx_numeric_simd / V7 SSA output<br/>u_833128:4<br/>def O7"])
F1_V8(["fx_numeric_simd / V8 SSA output<br/>u_833130:4<br/>def O8"])
F1_O4["fx_numeric_simd / O4 COPY<br/>ram:0x833000<br/>writes u_833108:16<br/>inputs XMM0_vector"]
F1_O5["fx_numeric_simd / O5 SUBPIECE<br/>ram:0x833000<br/>writes u_833118:4<br/>inputs u_833108:16, 0x0:4"]
F1_O6["fx_numeric_simd / O6 SUBPIECE<br/>ram:0x833000<br/>writes u_833120:4<br/>inputs u_833108:16, 0x4:4"]
F1_O7["fx_numeric_simd / O7 FLOAT_MULT<br/>ram:0x833000<br/>writes u_833128:4<br/>inputs u_833118:4, 0x40000000:4"]
F1_O8["fx_numeric_simd / O8 INT_ADD<br/>ram:0x833000<br/>writes u_833130:4<br/>inputs u_833120:4, 0x1:4"]
F2_V1(["fx_vector_source / V1 SSA output<br/>u_834100:8<br/>def O1"])
F2_V2(["fx_vector_source / V2 SSA output<br/>u_834108:16<br/>def O2"])
F2_V3(["fx_vector_source / V3 SSA output<br/>u_834118:4<br/>def O3"])
F2_V4(["fx_vector_source / V4 SSA output<br/>u_834120:4<br/>def O4"])
F2_V5(["fx_vector_source / V5 SSA output<br/>u_834128:4<br/>def O5"])
F2_V6(["fx_vector_source / V6 SSA output<br/>u_834130:4<br/>def O6"])
F2_V7(["fx_vector_source / V7 SSA output<br/>XMM0_vector<br/>def O7"])
F2_V8(("fx_vector_source / V8 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F2_V8 entryPointOrigin;
F2_O1["fx_vector_source / O1 INT_ADD<br/>ram:0x834000<br/>writes u_834100:8<br/>inputs RCX, 0x20:8"]
F2_O2["fx_vector_source / O2 LOAD<br/>ram:0x834000<br/>writes u_834108:16<br/>inputs 0x1:8, u_834100:8"]
class F2_O2 loadStoreOperation;
F2_O3["fx_vector_source / O3 SUBPIECE<br/>ram:0x834000<br/>writes u_834118:4<br/>inputs u_834108:16, 0x0:4"]
F2_O4["fx_vector_source / O4 SUBPIECE<br/>ram:0x834000<br/>writes u_834120:4<br/>inputs u_834108:16, 0x4:4"]
F2_O5["fx_vector_source / O5 FLOAT_MULT<br/>ram:0x834000<br/>writes u_834128:4<br/>inputs u_834118:4, 0x40000000:4"]
F2_O6["fx_vector_source / O6 INT_ADD<br/>ram:0x834000<br/>writes u_834130:4<br/>inputs u_834120:4, 0x1:4"]
F2_O7["fx_vector_source / O7 COPY<br/>ram:0x834000<br/>writes XMM0_vector<br/>inputs u_834108:16"]
F1_V1 -->|value / def-use / must| F1_O4
F1_V4 -->|value / def-use / must| F1_O5
F1_V4 -->|value / def-use / must| F1_O6
F1_V5 -->|value / def-use / must| F1_O7
F1_V6 -->|value / def-use / must| F1_O8
F1_O4 -->|value / def-use / must| F1_V4
F1_O5 -->|value / def-use / must| F1_V5
F1_O6 -->|value / def-use / must| F1_V6
F1_O7 -->|value / def-use / must| F1_V7
F1_O8 -->|value / def-use / must| F1_V8
F2_V1 -->|address / must| F2_O2
F2_V2 -->|value / def-use / must| F2_O3
F2_V2 -->|value / def-use / must| F2_O4
F2_V2 -->|value / def-use / must| F2_O7
F2_V3 -->|value / def-use / must| F2_O5
F2_V4 -->|value / def-use / must| F2_O6
F2_V7 -.->|call effect / return state / may| F1_V1
F2_V8 -->|value / def-use / must| F2_O1
F2_O1 -->|value / def-use / must| F2_V1
F2_O2 -->|value / def-use / must| F2_V2
F2_O3 -->|value / def-use / must| F2_V3
F2_O4 -->|value / def-use / must| F2_V4
F2_O5 -->|value / def-use / must| F2_V5
F2_O6 -->|value / def-use / must| F2_V6
F2_O7 -->|value / def-use / must| F2_V7
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: fx_numeric_uses / V2 / u_832108:4 / selected bits [0,32)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N0(["fx_numeric_uses / V2 SSA output<br/>u_832108:4<br/>def O2<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_FRONTIER0(["External or unresolved source frontier"])
VF0_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: fx_numeric_uses / V2 SSA output<br/>u_832108:4<br/>def O2<br/>selected bits: [0,32&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,32&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by fx_numeric_uses / O2 LOAD<br/>ram:0x832000<br/>writes u_832108:4<br/>inputs 0x1:8, u_832100:8| VF0_B_FRONTIER0
VF0_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF0_B_STOP0
class VF0_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_B_FRONTIER0 flowFrontier;
class VF0_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **partial**; reason: `unsupported_value_transfer`; visited states: **3**; transitions: **2**; structured frontiers: **2**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N4(["fx_numeric_uses / O12 INT_SLESS<br/>ram:0x832000<br/>writes u_832158:1<br/>inputs u_832108:4, 0x0:4<br/>selected bits [0,8&#41;"])
VF0_F_N6(["fx_numeric_uses / O13 INT_LESS<br/>ram:0x832000<br/>writes u_832160:1<br/>inputs u_832108:4, 0x7:4<br/>selected bits [0,8&#41;"])
VF0_F_N0(["fx_numeric_uses / V12 SSA output<br/>u_832158:1<br/>def O12<br/>selected bits [0,8&#41;"])
VF0_F_N2(["fx_numeric_uses / V13 SSA output<br/>u_832160:1<br/>def O13<br/>selected bits [0,8&#41;"])
VF0_F_N1(["fx_numeric_uses / V2 SSA output<br/>u_832108:4<br/>def O2<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_F_STOP0(["Traversal frontier<br/>reason: unsupported_value_transfer<br/>node: fx_numeric_uses / O12 INT_SLESS<br/>ram:0x832000<br/>writes u_832158:1<br/>inputs u_832108:4, 0x0:4<br/>selected bits: [0,8&#41;<br/>certainty: unknown"])
VF0_F_STOP1(["Traversal frontier<br/>reason: unsupported_value_transfer<br/>node: fx_numeric_uses / O13 INT_LESS<br/>ram:0x832000<br/>writes u_832160:1<br/>inputs u_832108:4, 0x7:4<br/>selected bits: [0,8&#41;<br/>certainty: unknown"])
VF0_F_N1 -.->|unresolved dependency / source bits &#91;0,32&#41; to destination bits &#91;0,8&#41; / INT_SLESS / role payload / No reviewed bit-transfer model for INT_SLESS / mapping unresolved / witnessed by fx_numeric_uses / O12 INT_SLESS<br/>ram:0x832000<br/>writes u_832158:1<br/>inputs u_832108:4, 0x0:4| VF0_F_N0
VF0_F_N1 -.->|unresolved dependency / source bits &#91;0,32&#41; to destination bits &#91;0,8&#41; / INT_LESS / role payload / No reviewed bit-transfer model for INT_LESS / mapping unresolved / witnessed by fx_numeric_uses / O13 INT_LESS<br/>ram:0x832000<br/>writes u_832160:1<br/>inputs u_832108:4, 0x7:4| VF0_F_N2
VF0_F_N4 -.->|incomplete frontier / unsupported_value_transfer / unknown| VF0_F_STOP0
VF0_F_N6 -.->|incomplete frontier / unsupported_value_transfer / unknown| VF0_F_STOP1
class VF0_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_F_STOP0 flowFrontier;
class VF0_F_STOP1 flowFrontier;
```

#### Value-flow selection 2: fx_numeric_uses / V4 / u_832118:4 / selected bits [0,32)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N0(["fx_numeric_uses / V4 SSA output<br/>u_832118:4<br/>def O4<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_B_FRONTIER0(["External or unresolved source frontier"])
VF1_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: fx_numeric_uses / V4 SSA output<br/>u_832118:4<br/>def O4<br/>selected bits: [0,32&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF1_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,32&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by fx_numeric_uses / O4 LOAD<br/>ram:0x832000<br/>writes u_832118:4<br/>inputs 0x1:8, u_832110:8| VF1_B_FRONTIER0
VF1_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF1_B_STOP0
class VF1_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_B_FRONTIER0 flowFrontier;
class VF1_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **2**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N1(["fx_numeric_uses / V4 SSA output<br/>u_832118:4<br/>def O4<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_F_N0(["fx_numeric_uses / V9 SSA output<br/>u_832140:4<br/>def O9<br/>selected bits [0,32&#41;"])
VF1_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / FLOAT_MULT / role payload / FLOAT_MULT computes result bits from the selected input / conservative support / witnessed by fx_numeric_uses / O9 FLOAT_MULT<br/>ram:0x832000<br/>writes u_832140:4<br/>inputs u_832118:4, 0x411cf5c3:4| VF1_F_N0
class VF1_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 3: fx_numeric_uses / V6 / u_832128:8 / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_B_N0(["fx_numeric_uses / V6 SSA output<br/>u_832128:8<br/>def O6<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_B_FRONTIER0(["External or unresolved source frontier"])
VF2_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: fx_numeric_uses / V6 SSA output<br/>u_832128:8<br/>def O6<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF2_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by fx_numeric_uses / O6 LOAD<br/>ram:0x832000<br/>writes u_832128:8<br/>inputs 0x1:8, u_832120:8| VF2_B_FRONTIER0
VF2_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF2_B_STOP0
class VF2_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF2_B_FRONTIER0 flowFrontier;
class VF2_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **3**; transitions: **2**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_F_N0(["fx_numeric_uses / V10 SSA output<br/>u_832148:8<br/>def O10<br/>selected bits [0,64&#41;"])
VF2_F_N2(["fx_numeric_uses / V11 SSA output<br/>u_832150:8<br/>def O11<br/>selected bits [0,64&#41;"])
VF2_F_N1(["fx_numeric_uses / V6 SSA output<br/>u_832128:8<br/>def O6<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / FLOAT_ADD / role payload / FLOAT_ADD computes result bits from the selected input / conservative support / witnessed by fx_numeric_uses / O10 FLOAT_ADD<br/>ram:0x832000<br/>writes u_832148:8<br/>inputs u_832128:8, 0x3ff8000000000000:8| VF2_F_N0
VF2_F_N0 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by fx_numeric_uses / O11 INT_ADD<br/>ram:0x832000<br/>writes u_832150:8<br/>inputs u_832148:8, 0x1:8| VF2_F_N2
class VF2_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 4: fx_numeric_uses / V8 / u_832138:8 / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF3_B_N0(["fx_numeric_uses / V8 SSA output<br/>u_832138:8<br/>def O8<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF3_B_FRONTIER0(["External or unresolved source frontier"])
VF3_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: fx_numeric_uses / V8 SSA output<br/>u_832138:8<br/>def O8<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF3_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by fx_numeric_uses / O8 LOAD<br/>ram:0x832000<br/>writes u_832138:8<br/>inputs 0x1:8, u_832130:8| VF3_B_FRONTIER0
VF3_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF3_B_STOP0
class VF3_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF3_B_FRONTIER0 flowFrontier;
class VF3_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **partial**; reason: `unsupported_value_transfer`; visited states: **3**; transitions: **2**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF3_F_N4(["fx_numeric_uses / O14 INT_NOTEQUAL<br/>ram:0x832000<br/>writes u_832168:1<br/>inputs u_832138:8, 0x0:8<br/>selected bits [0,8&#41;"])
VF3_F_N0(["fx_numeric_uses / V14 SSA output<br/>u_832168:1<br/>def O14<br/>selected bits [0,8&#41;"])
VF3_F_N2(["fx_numeric_uses / V15 SSA output<br/>u_832170:8<br/>def O17<br/>selected bits [0,64&#41;"])
VF3_F_N1(["fx_numeric_uses / V8 SSA output<br/>u_832138:8<br/>def O8<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF3_F_STOP0(["Traversal frontier<br/>reason: unsupported_value_transfer<br/>node: fx_numeric_uses / O14 INT_NOTEQUAL<br/>ram:0x832000<br/>writes u_832168:1<br/>inputs u_832138:8, 0x0:8<br/>selected bits: [0,8&#41;<br/>certainty: unknown"])
VF3_F_N1 -.->|unresolved dependency / source bits &#91;0,64&#41; to destination bits &#91;0,8&#41; / INT_NOTEQUAL / role payload / No reviewed bit-transfer model for INT_NOTEQUAL / mapping unresolved / witnessed by fx_numeric_uses / O14 INT_NOTEQUAL<br/>ram:0x832000<br/>writes u_832168:1<br/>inputs u_832138:8, 0x0:8| VF3_F_N0
VF3_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / guard &#40;true &amp;&amp; value:v8&#91;u_832138:8&#93; != 0x0:8&#41; / witnessed by fx_numeric_uses / O17 INT_ADD<br/>ram:0x832002<br/>writes u_832170:8<br/>inputs u_832138:8, 0x4:8| VF3_F_N2
VF3_F_N4 -.->|incomplete frontier / unsupported_value_transfer / unknown| VF3_F_STOP0
class VF3_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF3_F_STOP0 flowFrontier;
```

#### Value-flow selection 5: fx_numeric_uses / V16 / u_832178:4 / selected bits [0,32)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF4_B_N0(["fx_numeric_uses / V16 SSA output<br/>u_832178:4<br/>def O18<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF4_B_FRONTIER0(["External or unresolved source frontier"])
VF4_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: fx_numeric_uses / V16 SSA output<br/>u_832178:4<br/>def O18<br/>selected bits: [0,32&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF4_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,32&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by fx_numeric_uses / O18 LOAD<br/>ram:0x832002<br/>writes u_832178:4<br/>inputs 0x1:8, u_832170:8| VF4_B_FRONTIER0
VF4_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF4_B_STOP0
class VF4_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF4_B_FRONTIER0 flowFrontier;
class VF4_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **2**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF4_F_N1(["fx_numeric_uses / V16 SSA output<br/>u_832178:4<br/>def O18<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF4_F_N0(["fx_numeric_uses / V17 SSA output<br/>u_832180:4<br/>def O19<br/>selected bits [0,32&#41;"])
VF4_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / guard &#40;true &amp;&amp; value:v8&#91;u_832138:8&#93; != 0x0:8&#41; / witnessed by fx_numeric_uses / O19 INT_ADD<br/>ram:0x832002<br/>writes u_832180:4<br/>inputs u_832178:4, 0x1:4| VF4_F_N0
class VF4_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 6: fx_vector_source / V2 / u_834108:16 / selected bits [0,128)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF5_B_N0(["fx_vector_source / V2 SSA output<br/>u_834108:16<br/>def O2<br/>selected bits [0,128&#41;<br/>[TRAVERSAL ORIGIN]"])
VF5_B_FRONTIER0(["External or unresolved source frontier"])
VF5_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: fx_vector_source / V2 SSA output<br/>u_834108:16<br/>def O2<br/>selected bits: [0,128&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF5_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,128&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by fx_vector_source / O2 LOAD<br/>ram:0x834000<br/>writes u_834108:16<br/>inputs 0x1:8, u_834100:8| VF5_B_FRONTIER0
VF5_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF5_B_STOP0
class VF5_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF5_B_FRONTIER0 flowFrontier;
class VF5_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **12**; transitions: **11**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF5_F_N1(["fx_numeric_simd / V1 call effect<br/>XMM0_vector<br/>def O3<br/>selected bits [0,128&#41;"])
VF5_F_N0(["fx_numeric_simd / V4 SSA output<br/>u_833108:16<br/>def O4<br/>selected bits [0,128&#41;"])
VF5_F_N3(["fx_numeric_simd / V4 SSA output<br/>u_833108:16<br/>def O4<br/>selected bits [0,32&#41;"])
VF5_F_N5(["fx_numeric_simd / V4 SSA output<br/>u_833108:16<br/>def O4<br/>selected bits [32,64&#41;"])
VF5_F_N2(["fx_numeric_simd / V5 SSA output<br/>u_833118:4<br/>def O5<br/>selected bits [0,32&#41;"])
VF5_F_N4(["fx_numeric_simd / V6 SSA output<br/>u_833120:4<br/>def O6<br/>selected bits [0,32&#41;"])
VF5_F_N6(["fx_numeric_simd / V7 SSA output<br/>u_833128:4<br/>def O7<br/>selected bits [0,32&#41;"])
VF5_F_N7(["fx_numeric_simd / V8 SSA output<br/>u_833130:4<br/>def O8<br/>selected bits [0,32&#41;"])
VF5_F_N13(["fx_vector_source / V2 SSA output<br/>u_834108:16<br/>def O2<br/>selected bits [0,128&#41;<br/>[TRAVERSAL ORIGIN]"])
VF5_F_N9(["fx_vector_source / V2 SSA output<br/>u_834108:16<br/>def O2<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF5_F_N11(["fx_vector_source / V2 SSA output<br/>u_834108:16<br/>def O2<br/>selected bits [32,64&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF5_F_N8(["fx_vector_source / V3 SSA output<br/>u_834118:4<br/>def O3<br/>selected bits [0,32&#41;"])
VF5_F_N10(["fx_vector_source / V4 SSA output<br/>u_834120:4<br/>def O4<br/>selected bits [0,32&#41;"])
VF5_F_N14(["fx_vector_source / V5 SSA output<br/>u_834128:4<br/>def O5<br/>selected bits [0,32&#41;"])
VF5_F_N15(["fx_vector_source / V6 SSA output<br/>u_834130:4<br/>def O6<br/>selected bits [0,32&#41;"])
VF5_F_N12(["fx_vector_source / V7 SSA output<br/>XMM0_vector<br/>def O7<br/>selected bits [0,128&#41;"])
VF5_F_N1 -.->|exact identity / source bits &#91;0,128&#41; to destination bits &#91;0,128&#41; / COPY / role payload / COPY / may / calls fx_numeric_simd@ram:8597504/g:3/call:8597504:2 / witnessed by fx_numeric_simd / O4 COPY<br/>ram:0x833000<br/>writes u_833108:16<br/>inputs XMM0_vector| VF5_F_N0
VF5_F_N3 -.->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x0 / may / calls fx_numeric_simd@ram:8597504/g:3/call:8597504:2 / witnessed by fx_numeric_simd / O5 SUBPIECE<br/>ram:0x833000<br/>writes u_833118:4<br/>inputs u_833108:16, 0x0:4| VF5_F_N2
VF5_F_N5 -.->|extract/compose / source bits &#91;32,64&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x4 / may / calls fx_numeric_simd@ram:8597504/g:3/call:8597504:2 / witnessed by fx_numeric_simd / O6 SUBPIECE<br/>ram:0x833000<br/>writes u_833120:4<br/>inputs u_833108:16, 0x4:4| VF5_F_N4
VF5_F_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / FLOAT_MULT / role payload / FLOAT_MULT computes result bits from the selected input / conservative support / may / calls fx_numeric_simd@ram:8597504/g:3/call:8597504:2 / witnessed by fx_numeric_simd / O7 FLOAT_MULT<br/>ram:0x833000<br/>writes u_833128:4<br/>inputs u_833118:4, 0x40000000:4| VF5_F_N6
VF5_F_N4 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / may / calls fx_numeric_simd@ram:8597504/g:3/call:8597504:2 / witnessed by fx_numeric_simd / O8 INT_ADD<br/>ram:0x833000<br/>writes u_833130:4<br/>inputs u_833120:4, 0x1:4| VF5_F_N7
VF5_F_N9 -->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x0 / witnessed by fx_vector_source / O3 SUBPIECE<br/>ram:0x834000<br/>writes u_834118:4<br/>inputs u_834108:16, 0x0:4| VF5_F_N8
VF5_F_N11 -->|extract/compose / source bits &#91;32,64&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x4 / witnessed by fx_vector_source / O4 SUBPIECE<br/>ram:0x834000<br/>writes u_834120:4<br/>inputs u_834108:16, 0x4:4| VF5_F_N10
VF5_F_N13 -->|exact identity / source bits &#91;0,128&#41; to destination bits &#91;0,128&#41; / COPY / role payload / COPY / witnessed by fx_vector_source / O7 COPY<br/>ram:0x834000<br/>writes XMM0_vector<br/>inputs u_834108:16| VF5_F_N12
VF5_F_N8 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / FLOAT_MULT / role payload / FLOAT_MULT computes result bits from the selected input / conservative support / witnessed by fx_vector_source / O5 FLOAT_MULT<br/>ram:0x834000<br/>writes u_834128:4<br/>inputs u_834118:4, 0x40000000:4| VF5_F_N14
VF5_F_N10 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by fx_vector_source / O6 INT_ADD<br/>ram:0x834000<br/>writes u_834130:4<br/>inputs u_834120:4, 0x1:4| VF5_F_N15
VF5_F_N12 -.->|exact identity / source bits &#91;0,128&#41; to destination bits &#91;0,128&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / calls fx_numeric_simd@ram:8597504/g:3/call:8597504:2 / witnessed by fx_numeric_simd / O3 CALL<br/>ram:0x833000<br/>inputs 0x834000:8| VF5_F_N1
class VF5_F_N11 valueFlowOrigin;
class VF5_F_N13 valueFlowOrigin;
class VF5_F_N9 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 7: fx_numeric_simd / V3 / u_833140:16 / selected bits [0,128)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF6_B_N0(["fx_numeric_simd / V3 SSA output<br/>u_833140:16<br/>def O2<br/>selected bits [0,128&#41;<br/>[TRAVERSAL ORIGIN]"])
VF6_B_FRONTIER0(["External or unresolved source frontier"])
VF6_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: fx_numeric_simd / V3 SSA output<br/>u_833140:16<br/>def O2<br/>selected bits: [0,128&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF6_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,128&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by fx_numeric_simd / O2 LOAD<br/>ram:0x833000<br/>writes u_833140:16<br/>inputs 0x1:8, u_833138:8| VF6_B_FRONTIER0
VF6_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF6_B_STOP0
class VF6_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF6_B_FRONTIER0 flowFrontier;
class VF6_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **1**; transitions: **0**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF6_F_N0(["fx_numeric_simd / V3 SSA output<br/>u_833140:16<br/>def O2<br/>selected bits [0,128&#41;<br/>[TRAVERSAL ORIGIN]"])
class VF6_F_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 8: fx_vector_source / V7 / XMM0_vector / selected bits [0,128)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **2**; transitions: **2**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF7_B_N1(["fx_vector_source / V2 SSA output<br/>u_834108:16<br/>def O2<br/>selected bits [0,128&#41;"])
VF7_B_N0(["fx_vector_source / V7 SSA output<br/>XMM0_vector<br/>def O7<br/>selected bits [0,128&#41;<br/>[TRAVERSAL ORIGIN]"])
VF7_B_FRONTIER1(["External or unresolved source frontier"])
VF7_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: fx_vector_source / V7 SSA output<br/>XMM0_vector<br/>def O7<br/>selected bits: [0,128&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF7_B_N0 -->|exact identity / source bits &#91;0,128&#41; to destination bits &#91;0,128&#41; / COPY / role payload / COPY / witnessed by fx_vector_source / O7 COPY<br/>ram:0x834000<br/>writes XMM0_vector<br/>inputs u_834108:16| VF7_B_N1
VF7_B_N1 -.->|unresolved dependency / source bits none to destination bits &#91;0,128&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by fx_vector_source / O2 LOAD<br/>ram:0x834000<br/>writes u_834108:16<br/>inputs 0x1:8, u_834100:8| VF7_B_FRONTIER1
VF7_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF7_B_STOP0
class VF7_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF7_B_FRONTIER1 flowFrontier;
class VF7_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **7**; transitions: **6**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF7_F_N1(["fx_numeric_simd / V1 call effect<br/>XMM0_vector<br/>def O3<br/>selected bits [0,128&#41;"])
VF7_F_N0(["fx_numeric_simd / V4 SSA output<br/>u_833108:16<br/>def O4<br/>selected bits [0,128&#41;"])
VF7_F_N3(["fx_numeric_simd / V4 SSA output<br/>u_833108:16<br/>def O4<br/>selected bits [0,32&#41;"])
VF7_F_N5(["fx_numeric_simd / V4 SSA output<br/>u_833108:16<br/>def O4<br/>selected bits [32,64&#41;"])
VF7_F_N2(["fx_numeric_simd / V5 SSA output<br/>u_833118:4<br/>def O5<br/>selected bits [0,32&#41;"])
VF7_F_N4(["fx_numeric_simd / V6 SSA output<br/>u_833120:4<br/>def O6<br/>selected bits [0,32&#41;"])
VF7_F_N6(["fx_numeric_simd / V7 SSA output<br/>u_833128:4<br/>def O7<br/>selected bits [0,32&#41;"])
VF7_F_N7(["fx_numeric_simd / V8 SSA output<br/>u_833130:4<br/>def O8<br/>selected bits [0,32&#41;"])
VF7_F_N8(["fx_vector_source / V7 SSA output<br/>XMM0_vector<br/>def O7<br/>selected bits [0,128&#41;<br/>[TRAVERSAL ORIGIN]"])
VF7_F_N1 -.->|exact identity / source bits &#91;0,128&#41; to destination bits &#91;0,128&#41; / COPY / role payload / COPY / may / calls fx_numeric_simd@ram:8597504/g:3/call:8597504:2 / witnessed by fx_numeric_simd / O4 COPY<br/>ram:0x833000<br/>writes u_833108:16<br/>inputs XMM0_vector| VF7_F_N0
VF7_F_N3 -.->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x0 / may / calls fx_numeric_simd@ram:8597504/g:3/call:8597504:2 / witnessed by fx_numeric_simd / O5 SUBPIECE<br/>ram:0x833000<br/>writes u_833118:4<br/>inputs u_833108:16, 0x0:4| VF7_F_N2
VF7_F_N5 -.->|extract/compose / source bits &#91;32,64&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x4 / may / calls fx_numeric_simd@ram:8597504/g:3/call:8597504:2 / witnessed by fx_numeric_simd / O6 SUBPIECE<br/>ram:0x833000<br/>writes u_833120:4<br/>inputs u_833108:16, 0x4:4| VF7_F_N4
VF7_F_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / FLOAT_MULT / role payload / FLOAT_MULT computes result bits from the selected input / conservative support / may / calls fx_numeric_simd@ram:8597504/g:3/call:8597504:2 / witnessed by fx_numeric_simd / O7 FLOAT_MULT<br/>ram:0x833000<br/>writes u_833128:4<br/>inputs u_833118:4, 0x40000000:4| VF7_F_N6
VF7_F_N4 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / may / calls fx_numeric_simd@ram:8597504/g:3/call:8597504:2 / witnessed by fx_numeric_simd / O8 INT_ADD<br/>ram:0x833000<br/>writes u_833130:4<br/>inputs u_833120:4, 0x1:4| VF7_F_N7
VF7_F_N8 -.->|exact identity / source bits &#91;0,128&#41; to destination bits &#91;0,128&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / calls fx_numeric_simd@ram:8597504/g:3/call:8597504:2 / witnessed by fx_numeric_simd / O3 CALL<br/>ram:0x833000<br/>inputs 0x834000:8| VF7_F_N1
class VF7_F_N8 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 9: fx_numeric_simd / V4 / u_833108:16 / selected bits [0,128)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **4**; transitions: **4**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF8_B_N1(["fx_numeric_simd / V1 call effect<br/>XMM0_vector<br/>def O3<br/>selected bits [0,128&#41;"])
VF8_B_N0(["fx_numeric_simd / V4 SSA output<br/>u_833108:16<br/>def O4<br/>selected bits [0,128&#41;<br/>[TRAVERSAL ORIGIN]"])
VF8_B_N3(["fx_vector_source / V2 SSA output<br/>u_834108:16<br/>def O2<br/>selected bits [0,128&#41;"])
VF8_B_N2(["fx_vector_source / V7 SSA output<br/>XMM0_vector<br/>def O7<br/>selected bits [0,128&#41;"])
VF8_B_FRONTIER3(["External or unresolved source frontier"])
VF8_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: fx_numeric_simd / V4 SSA output<br/>u_833108:16<br/>def O4<br/>selected bits: [0,128&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF8_B_N0 -->|exact identity / source bits &#91;0,128&#41; to destination bits &#91;0,128&#41; / COPY / role payload / COPY / witnessed by fx_numeric_simd / O4 COPY<br/>ram:0x833000<br/>writes u_833108:16<br/>inputs XMM0_vector| VF8_B_N1
VF8_B_N2 -.->|exact identity / source bits &#91;0,128&#41; to destination bits &#91;0,128&#41; / COPY / role payload / COPY / may / guard target&#40;fx_vector_source@ram:8601600&#41; / calls fx_numeric_simd@ram:8597504/g:3/call:8597504:2 / witnessed by fx_vector_source / O7 COPY<br/>ram:0x834000<br/>writes XMM0_vector<br/>inputs u_834108:16| VF8_B_N3
VF8_B_N1 -.->|exact identity / source bits &#91;0,128&#41; to destination bits &#91;0,128&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / guard target&#40;fx_vector_source@ram:8601600&#41; / calls fx_numeric_simd@ram:8597504/g:3/call:8597504:2 / witnessed by fx_numeric_simd / O3 CALL<br/>ram:0x833000<br/>inputs 0x834000:8| VF8_B_N2
VF8_B_N3 -.->|unresolved dependency / source bits none to destination bits &#91;0,128&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / guard target&#40;fx_vector_source@ram:8601600&#41; / calls fx_numeric_simd@ram:8597504/g:3/call:8597504:2 / witnessed by fx_vector_source / O2 LOAD<br/>ram:0x834000<br/>writes u_834108:16<br/>inputs 0x1:8, u_834100:8| VF8_B_FRONTIER3
VF8_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF8_B_STOP0
class VF8_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF8_B_FRONTIER3 flowFrontier;
class VF8_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **5**; transitions: **4**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF8_F_N1(["fx_numeric_simd / V4 SSA output<br/>u_833108:16<br/>def O4<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF8_F_N3(["fx_numeric_simd / V4 SSA output<br/>u_833108:16<br/>def O4<br/>selected bits [32,64&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF8_F_N0(["fx_numeric_simd / V5 SSA output<br/>u_833118:4<br/>def O5<br/>selected bits [0,32&#41;"])
VF8_F_N2(["fx_numeric_simd / V6 SSA output<br/>u_833120:4<br/>def O6<br/>selected bits [0,32&#41;"])
VF8_F_N4(["fx_numeric_simd / V7 SSA output<br/>u_833128:4<br/>def O7<br/>selected bits [0,32&#41;"])
VF8_F_N5(["fx_numeric_simd / V8 SSA output<br/>u_833130:4<br/>def O8<br/>selected bits [0,32&#41;"])
VF8_F_N1 -->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x0 / witnessed by fx_numeric_simd / O5 SUBPIECE<br/>ram:0x833000<br/>writes u_833118:4<br/>inputs u_833108:16, 0x0:4| VF8_F_N0
VF8_F_N3 -->|extract/compose / source bits &#91;32,64&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x4 / witnessed by fx_numeric_simd / O6 SUBPIECE<br/>ram:0x833000<br/>writes u_833120:4<br/>inputs u_833108:16, 0x4:4| VF8_F_N2
VF8_F_N0 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / FLOAT_MULT / role payload / FLOAT_MULT computes result bits from the selected input / conservative support / witnessed by fx_numeric_simd / O7 FLOAT_MULT<br/>ram:0x833000<br/>writes u_833128:4<br/>inputs u_833118:4, 0x40000000:4| VF8_F_N4
VF8_F_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by fx_numeric_simd / O8 INT_ADD<br/>ram:0x833000<br/>writes u_833130:4<br/>inputs u_833120:4, 0x1:4| VF8_F_N5
class VF8_F_N1 valueFlowOrigin;
class VF8_F_N3 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 10: fx_numeric_simd / V5 / u_833118:4 / selected bits [0,32)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **5**; transitions: **5**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF9_B_N1(["fx_numeric_simd / V1 call effect<br/>XMM0_vector<br/>def O3<br/>selected bits [0,32&#41;"])
VF9_B_N0(["fx_numeric_simd / V4 SSA output<br/>u_833108:16<br/>def O4<br/>selected bits [0,32&#41;"])
VF9_B_N2(["fx_numeric_simd / V5 SSA output<br/>u_833118:4<br/>def O5<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF9_B_N4(["fx_vector_source / V2 SSA output<br/>u_834108:16<br/>def O2<br/>selected bits [0,32&#41;"])
VF9_B_N3(["fx_vector_source / V7 SSA output<br/>XMM0_vector<br/>def O7<br/>selected bits [0,32&#41;"])
VF9_B_FRONTIER4(["External or unresolved source frontier"])
VF9_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: fx_numeric_simd / V5 SSA output<br/>u_833118:4<br/>def O5<br/>selected bits: [0,32&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF9_B_N0 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / COPY / role payload / COPY / witnessed by fx_numeric_simd / O4 COPY<br/>ram:0x833000<br/>writes u_833108:16<br/>inputs XMM0_vector| VF9_B_N1
VF9_B_N2 -->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x0 / witnessed by fx_numeric_simd / O5 SUBPIECE<br/>ram:0x833000<br/>writes u_833118:4<br/>inputs u_833108:16, 0x0:4| VF9_B_N0
VF9_B_N3 -.->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / COPY / role payload / COPY / may / guard target&#40;fx_vector_source@ram:8601600&#41; / calls fx_numeric_simd@ram:8597504/g:3/call:8597504:2 / witnessed by fx_vector_source / O7 COPY<br/>ram:0x834000<br/>writes XMM0_vector<br/>inputs u_834108:16| VF9_B_N4
VF9_B_N1 -.->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / guard target&#40;fx_vector_source@ram:8601600&#41; / calls fx_numeric_simd@ram:8597504/g:3/call:8597504:2 / witnessed by fx_numeric_simd / O3 CALL<br/>ram:0x833000<br/>inputs 0x834000:8| VF9_B_N3
VF9_B_N4 -.->|unresolved dependency / source bits none to destination bits &#91;0,32&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / guard target&#40;fx_vector_source@ram:8601600&#41; / calls fx_numeric_simd@ram:8597504/g:3/call:8597504:2 / witnessed by fx_vector_source / O2 LOAD<br/>ram:0x834000<br/>writes u_834108:16<br/>inputs 0x1:8, u_834100:8| VF9_B_FRONTIER4
VF9_B_N2 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF9_B_STOP0
class VF9_B_N2 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF9_B_FRONTIER4 flowFrontier;
class VF9_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **2**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF9_F_N1(["fx_numeric_simd / V5 SSA output<br/>u_833118:4<br/>def O5<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF9_F_N0(["fx_numeric_simd / V7 SSA output<br/>u_833128:4<br/>def O7<br/>selected bits [0,32&#41;"])
VF9_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / FLOAT_MULT / role payload / FLOAT_MULT computes result bits from the selected input / conservative support / witnessed by fx_numeric_simd / O7 FLOAT_MULT<br/>ram:0x833000<br/>writes u_833128:4<br/>inputs u_833118:4, 0x40000000:4| VF9_F_N0
class VF9_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 11: fx_numeric_simd / V6 / u_833120:4 / selected bits [0,32)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **5**; transitions: **5**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF10_B_N1(["fx_numeric_simd / V1 call effect<br/>XMM0_vector<br/>def O3<br/>selected bits [32,64&#41;"])
VF10_B_N0(["fx_numeric_simd / V4 SSA output<br/>u_833108:16<br/>def O4<br/>selected bits [32,64&#41;"])
VF10_B_N2(["fx_numeric_simd / V6 SSA output<br/>u_833120:4<br/>def O6<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF10_B_N4(["fx_vector_source / V2 SSA output<br/>u_834108:16<br/>def O2<br/>selected bits [32,64&#41;"])
VF10_B_N3(["fx_vector_source / V7 SSA output<br/>XMM0_vector<br/>def O7<br/>selected bits [32,64&#41;"])
VF10_B_FRONTIER4(["External or unresolved source frontier"])
VF10_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: fx_numeric_simd / V6 SSA output<br/>u_833120:4<br/>def O6<br/>selected bits: [0,32&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF10_B_N0 -->|exact identity / source bits &#91;32,64&#41; to destination bits &#91;32,64&#41; / COPY / role payload / COPY / witnessed by fx_numeric_simd / O4 COPY<br/>ram:0x833000<br/>writes u_833108:16<br/>inputs XMM0_vector| VF10_B_N1
VF10_B_N2 -->|extract/compose / source bits &#91;32,64&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x4 / witnessed by fx_numeric_simd / O6 SUBPIECE<br/>ram:0x833000<br/>writes u_833120:4<br/>inputs u_833108:16, 0x4:4| VF10_B_N0
VF10_B_N3 -.->|exact identity / source bits &#91;32,64&#41; to destination bits &#91;32,64&#41; / COPY / role payload / COPY / may / guard target&#40;fx_vector_source@ram:8601600&#41; / calls fx_numeric_simd@ram:8597504/g:3/call:8597504:2 / witnessed by fx_vector_source / O7 COPY<br/>ram:0x834000<br/>writes XMM0_vector<br/>inputs u_834108:16| VF10_B_N4
VF10_B_N1 -.->|exact identity / source bits &#91;32,64&#41; to destination bits &#91;32,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / guard target&#40;fx_vector_source@ram:8601600&#41; / calls fx_numeric_simd@ram:8597504/g:3/call:8597504:2 / witnessed by fx_numeric_simd / O3 CALL<br/>ram:0x833000<br/>inputs 0x834000:8| VF10_B_N3
VF10_B_N4 -.->|unresolved dependency / source bits none to destination bits &#91;32,64&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / guard target&#40;fx_vector_source@ram:8601600&#41; / calls fx_numeric_simd@ram:8597504/g:3/call:8597504:2 / witnessed by fx_vector_source / O2 LOAD<br/>ram:0x834000<br/>writes u_834108:16<br/>inputs 0x1:8, u_834100:8| VF10_B_FRONTIER4
VF10_B_N2 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF10_B_STOP0
class VF10_B_N2 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF10_B_FRONTIER4 flowFrontier;
class VF10_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **2**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF10_F_N1(["fx_numeric_simd / V6 SSA output<br/>u_833120:4<br/>def O6<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF10_F_N0(["fx_numeric_simd / V8 SSA output<br/>u_833130:4<br/>def O8<br/>selected bits [0,32&#41;"])
VF10_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by fx_numeric_simd / O8 INT_ADD<br/>ram:0x833000<br/>writes u_833130:4<br/>inputs u_833120:4, 0x1:4| VF10_F_N0
class VF10_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

