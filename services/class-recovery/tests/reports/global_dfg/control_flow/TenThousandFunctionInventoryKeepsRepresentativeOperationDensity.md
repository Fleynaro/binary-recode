# Global DFG Integration Report: TenThousandFunctionInventoryKeepsRepresentativeOperationDensity

Ten thousand independent functions each contain fifty ordered Low P-code operations: forty-five register copies, two address calculations, one four-byte field LOAD, one four-byte field STORE, and one RETURN. This provides two memory accesses per function at four percent of operation rows. Reports show the first, middle, and last functions; complete function, operation, access, and field totals are asserted against the full model.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["dense_function_0<br/>ram:0x50000000"])
CALL_F1(["dense_function_5000<br/>ram:0x50138800"])
CALL_F2(["dense_function_9999<br/>ram:0x50270f00"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-6218e01a7a052b5c3876df1c2bfb2e44ddcc7bfc55e3b2ec9cdc50d47492ce5e` (epoch 1) pinned to Global DFG target revision 40. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| dense_function_0 | none | no | none |
| dense_function_5000 | none | no | none |
| dense_function_9999 | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| dense_function_0 | function override | `psm-l11-density-receiver.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes) | none | 0 bytes | entry RSP + `0x0`, alignment 8 bytes | none |
| dense_function_5000 | function override | `psm-l11-density-receiver.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes) | none | 0 bytes | entry RSP + `0x0`, alignment 8 bytes | none |
| dense_function_9999 | function override | `psm-l11-density-receiver.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes) | none | 0 bytes | entry RSP + `0x0`, alignment 8 bytes | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| dense_function_0 | ram:0x50000000 | 1 | 50 | 53 | 0 | 2 | yes |
| dense_function_5000 | ram:0x50138800 | 1 | 50 | 53 | 0 | 2 | yes |
| dense_function_9999 | ram:0x50270f00 | 1 | 50 | 53 | 0 | 2 | yes |

## Query observations

No interprocedural query was required for this report.


## Function dense_function_0

Entry: ram:0x50000000; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
// Machine-only source intent: read p->field_0x20, write 0x40 to p->field_0x28, then return p.
// Forty-five redundant register copies preserve the fixture's 50-operation body density.
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x50000000 | 0 | COPY | RAX | RCX |
| ram:0x50000001 | 0 | INT_ADD | u_50000100:8 | RCX, 0x20:8 |
| ram:0x50000002 | 0 | LOAD | u_50000108:4 | 0x1:8, u_50000100:8 |
| ram:0x50000003 | 0 | INT_ADD | u_50000110:8 | RCX, 0x28:8 |
| ram:0x50000004 | 0 | STORE | — | 0x1:8, u_50000110:8, 0x40:4 |
| ram:0x50000005 | 0 | COPY | RAX | RAX |
| ram:0x50000006 | 0 | COPY | RAX | RAX |
| ram:0x50000007 | 0 | COPY | RAX | RAX |
| ram:0x50000008 | 0 | COPY | RAX | RAX |
| ram:0x50000009 | 0 | COPY | RAX | RAX |
| ram:0x5000000a | 0 | COPY | RAX | RAX |
| ram:0x5000000b | 0 | COPY | RAX | RAX |
| ram:0x5000000c | 0 | COPY | RAX | RAX |
| ram:0x5000000d | 0 | COPY | RAX | RAX |
| ram:0x5000000e | 0 | COPY | RAX | RAX |
| ram:0x5000000f | 0 | COPY | RAX | RAX |
| ram:0x50000010 | 0 | COPY | RAX | RAX |
| ram:0x50000011 | 0 | COPY | RAX | RAX |
| ram:0x50000012 | 0 | COPY | RAX | RAX |
| ram:0x50000013 | 0 | COPY | RAX | RAX |
| ram:0x50000014 | 0 | COPY | RAX | RAX |
| ram:0x50000015 | 0 | COPY | RAX | RAX |
| ram:0x50000016 | 0 | COPY | RAX | RAX |
| ram:0x50000017 | 0 | COPY | RAX | RAX |
| ram:0x50000018 | 0 | COPY | RAX | RAX |
| ram:0x50000019 | 0 | COPY | RAX | RAX |
| ram:0x5000001a | 0 | COPY | RAX | RAX |
| ram:0x5000001b | 0 | COPY | RAX | RAX |
| ram:0x5000001c | 0 | COPY | RAX | RAX |
| ram:0x5000001d | 0 | COPY | RAX | RAX |
| ram:0x5000001e | 0 | COPY | RAX | RAX |
| ram:0x5000001f | 0 | COPY | RAX | RAX |
| ram:0x50000020 | 0 | COPY | RAX | RAX |
| ram:0x50000021 | 0 | COPY | RAX | RAX |
| ram:0x50000022 | 0 | COPY | RAX | RAX |
| ram:0x50000023 | 0 | COPY | RAX | RAX |
| ram:0x50000024 | 0 | COPY | RAX | RAX |
| ram:0x50000025 | 0 | COPY | RAX | RAX |
| ram:0x50000026 | 0 | COPY | RAX | RAX |
| ram:0x50000027 | 0 | COPY | RAX | RAX |
| ram:0x50000028 | 0 | COPY | RAX | RAX |
| ram:0x50000029 | 0 | COPY | RAX | RAX |
| ram:0x5000002a | 0 | COPY | RAX | RAX |
| ram:0x5000002b | 0 | COPY | RAX | RAX |
| ram:0x5000002c | 0 | COPY | RAX | RAX |
| ram:0x5000002d | 0 | COPY | RAX | RAX |
| ram:0x5000002e | 0 | COPY | RAX | RAX |
| ram:0x5000002f | 0 | COPY | RAX | RAX |
| ram:0x50000030 | 0 | COPY | RAX | RAX |
| ram:0x50000031 | 0 | RETURN | — | RAX |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x50000000 … ram:0x50000031\nops=50"]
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
F0_V3["V3 SSA output\nu_50000108:4"]
F0_V49["V49 local entry\nRCX"]
class F0_V49 entryPoint;
F0_V50["V50 constant\n0x20:8\n0x20"]
class F0_V50 constantValue;
F0_V51["V51 constant\n0x1:8\n0x1"]
class F0_V51 constantValue;
F0_V52["V52 constant\n0x28:8\n0x28"]
class F0_V52 constantValue;
F0_V53["V53 constant\n0x40:4\n0x40"]
class F0_V53 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 LOAD\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 INT_ADD\nB1"]
F0_O5["O5 STORE\nB1"]
class F0_O5 loadStoreOperation;
F0_O6["O6 COPY\nB1"]
F0_O7["O7 COPY\nB1"]
F0_O8["O8 COPY\nB1"]
F0_O9["O9 COPY\nB1"]
F0_O10["O10 COPY\nB1"]
F0_O11["O11 COPY\nB1"]
F0_O12["O12 COPY\nB1"]
F0_O13["O13 COPY\nB1"]
F0_O14["O14 COPY\nB1"]
F0_O15["O15 COPY\nB1"]
F0_O16["O16 COPY\nB1"]
F0_O17["O17 COPY\nB1"]
F0_O18["O18 COPY\nB1"]
F0_O19["O19 COPY\nB1"]
F0_O20["O20 COPY\nB1"]
F0_O21["O21 COPY\nB1"]
F0_O22["O22 COPY\nB1"]
F0_O23["O23 COPY\nB1"]
F0_O24["O24 COPY\nB1"]
F0_O25["O25 COPY\nB1"]
F0_O26["O26 COPY\nB1"]
F0_O27["O27 COPY\nB1"]
F0_O28["O28 COPY\nB1"]
F0_O29["O29 COPY\nB1"]
F0_O30["O30 COPY\nB1"]
F0_O31["O31 COPY\nB1"]
F0_O32["O32 COPY\nB1"]
F0_O33["O33 COPY\nB1"]
F0_O34["O34 COPY\nB1"]
F0_O35["O35 COPY\nB1"]
F0_O36["O36 COPY\nB1"]
F0_O37["O37 COPY\nB1"]
F0_O38["O38 COPY\nB1"]
F0_O39["O39 COPY\nB1"]
F0_O40["O40 COPY\nB1"]
F0_O41["O41 COPY\nB1"]
F0_O42["O42 COPY\nB1"]
F0_O43["O43 COPY\nB1"]
F0_O44["O44 COPY\nB1"]
F0_O45["O45 COPY\nB1"]
F0_O46["O46 COPY\nB1"]
F0_O47["O47 COPY\nB1"]
F0_O48["O48 COPY\nB1"]
F0_O49["O49 COPY\nB1"]
F0_O50["O50 RETURN\nB1"]
F0_V49 -->|input 0| F0_O1
F0_V49 -->|input 0| F0_O2
F0_V50 -->|input 1| F0_O2
F0_V51 -->|input 0| F0_O3
F0_O2 -->|writes u_50000100:8 / input 1| F0_O3
F0_O3 -->|writes u_50000108:4| F0_V3
F0_V49 -->|input 0| F0_O4
F0_V52 -->|input 1| F0_O4
F0_V51 -->|input 0| F0_O5
F0_O4 -->|writes u_50000110:8 / input 1| F0_O5
F0_V53 -->|input 2| F0_O5
F0_O1 -->|writes RAX / input 0| F0_O6
F0_O6 -->|writes RAX / input 0| F0_O7
F0_O7 -->|writes RAX / input 0| F0_O8
F0_O8 -->|writes RAX / input 0| F0_O9
F0_O9 -->|writes RAX / input 0| F0_O10
F0_O10 -->|writes RAX / input 0| F0_O11
F0_O11 -->|writes RAX / input 0| F0_O12
F0_O12 -->|writes RAX / input 0| F0_O13
F0_O13 -->|writes RAX / input 0| F0_O14
F0_O14 -->|writes RAX / input 0| F0_O15
F0_O15 -->|writes RAX / input 0| F0_O16
F0_O16 -->|writes RAX / input 0| F0_O17
F0_O17 -->|writes RAX / input 0| F0_O18
F0_O18 -->|writes RAX / input 0| F0_O19
F0_O19 -->|writes RAX / input 0| F0_O20
F0_O20 -->|writes RAX / input 0| F0_O21
F0_O21 -->|writes RAX / input 0| F0_O22
F0_O22 -->|writes RAX / input 0| F0_O23
F0_O23 -->|writes RAX / input 0| F0_O24
F0_O24 -->|writes RAX / input 0| F0_O25
F0_O25 -->|writes RAX / input 0| F0_O26
F0_O26 -->|writes RAX / input 0| F0_O27
F0_O27 -->|writes RAX / input 0| F0_O28
F0_O28 -->|writes RAX / input 0| F0_O29
F0_O29 -->|writes RAX / input 0| F0_O30
F0_O30 -->|writes RAX / input 0| F0_O31
F0_O31 -->|writes RAX / input 0| F0_O32
F0_O32 -->|writes RAX / input 0| F0_O33
F0_O33 -->|writes RAX / input 0| F0_O34
F0_O34 -->|writes RAX / input 0| F0_O35
F0_O35 -->|writes RAX / input 0| F0_O36
F0_O36 -->|writes RAX / input 0| F0_O37
F0_O37 -->|writes RAX / input 0| F0_O38
F0_O38 -->|writes RAX / input 0| F0_O39
F0_O39 -->|writes RAX / input 0| F0_O40
F0_O40 -->|writes RAX / input 0| F0_O41
F0_O41 -->|writes RAX / input 0| F0_O42
F0_O42 -->|writes RAX / input 0| F0_O43
F0_O43 -->|writes RAX / input 0| F0_O44
F0_O44 -->|writes RAX / input 0| F0_O45
F0_O45 -->|writes RAX / input 0| F0_O46
F0_O46 -->|writes RAX / input 0| F0_O47
F0_O47 -->|writes RAX / input 0| F0_O48
F0_O48 -->|writes RAX / input 0| F0_O49
F0_O49 -->|writes RAX / input 0| F0_O50
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x50000000 + 0 | COPY | V49 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x50000001 + 0 | INT_ADD | V49, V50 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x50000002 + 0 | LOAD | V51, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x50000003 + 0 | INT_ADD | V49, V52 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x50000004 + 0 | STORE | V51, V4, V53 | — | true | exact under CFG |
| O6 | B1 | ram:0x50000005 + 0 | COPY | V1 | V5 | true | exact under CFG |
| O7 | B1 | ram:0x50000006 + 0 | COPY | V5 | V6 | true | exact under CFG |
| O8 | B1 | ram:0x50000007 + 0 | COPY | V6 | V7 | true | exact under CFG |
| O9 | B1 | ram:0x50000008 + 0 | COPY | V7 | V8 | true | exact under CFG |
| O10 | B1 | ram:0x50000009 + 0 | COPY | V8 | V9 | true | exact under CFG |
| O11 | B1 | ram:0x5000000a + 0 | COPY | V9 | V10 | true | exact under CFG |
| O12 | B1 | ram:0x5000000b + 0 | COPY | V10 | V11 | true | exact under CFG |
| O13 | B1 | ram:0x5000000c + 0 | COPY | V11 | V12 | true | exact under CFG |
| O14 | B1 | ram:0x5000000d + 0 | COPY | V12 | V13 | true | exact under CFG |
| O15 | B1 | ram:0x5000000e + 0 | COPY | V13 | V14 | true | exact under CFG |
| O16 | B1 | ram:0x5000000f + 0 | COPY | V14 | V15 | true | exact under CFG |
| O17 | B1 | ram:0x50000010 + 0 | COPY | V15 | V16 | true | exact under CFG |
| O18 | B1 | ram:0x50000011 + 0 | COPY | V16 | V17 | true | exact under CFG |
| O19 | B1 | ram:0x50000012 + 0 | COPY | V17 | V18 | true | exact under CFG |
| O20 | B1 | ram:0x50000013 + 0 | COPY | V18 | V19 | true | exact under CFG |
| O21 | B1 | ram:0x50000014 + 0 | COPY | V19 | V20 | true | exact under CFG |
| O22 | B1 | ram:0x50000015 + 0 | COPY | V20 | V21 | true | exact under CFG |
| O23 | B1 | ram:0x50000016 + 0 | COPY | V21 | V22 | true | exact under CFG |
| O24 | B1 | ram:0x50000017 + 0 | COPY | V22 | V23 | true | exact under CFG |
| O25 | B1 | ram:0x50000018 + 0 | COPY | V23 | V24 | true | exact under CFG |
| O26 | B1 | ram:0x50000019 + 0 | COPY | V24 | V25 | true | exact under CFG |
| O27 | B1 | ram:0x5000001a + 0 | COPY | V25 | V26 | true | exact under CFG |
| O28 | B1 | ram:0x5000001b + 0 | COPY | V26 | V27 | true | exact under CFG |
| O29 | B1 | ram:0x5000001c + 0 | COPY | V27 | V28 | true | exact under CFG |
| O30 | B1 | ram:0x5000001d + 0 | COPY | V28 | V29 | true | exact under CFG |
| O31 | B1 | ram:0x5000001e + 0 | COPY | V29 | V30 | true | exact under CFG |
| O32 | B1 | ram:0x5000001f + 0 | COPY | V30 | V31 | true | exact under CFG |
| O33 | B1 | ram:0x50000020 + 0 | COPY | V31 | V32 | true | exact under CFG |
| O34 | B1 | ram:0x50000021 + 0 | COPY | V32 | V33 | true | exact under CFG |
| O35 | B1 | ram:0x50000022 + 0 | COPY | V33 | V34 | true | exact under CFG |
| O36 | B1 | ram:0x50000023 + 0 | COPY | V34 | V35 | true | exact under CFG |
| O37 | B1 | ram:0x50000024 + 0 | COPY | V35 | V36 | true | exact under CFG |
| O38 | B1 | ram:0x50000025 + 0 | COPY | V36 | V37 | true | exact under CFG |
| O39 | B1 | ram:0x50000026 + 0 | COPY | V37 | V38 | true | exact under CFG |
| O40 | B1 | ram:0x50000027 + 0 | COPY | V38 | V39 | true | exact under CFG |
| O41 | B1 | ram:0x50000028 + 0 | COPY | V39 | V40 | true | exact under CFG |
| O42 | B1 | ram:0x50000029 + 0 | COPY | V40 | V41 | true | exact under CFG |
| O43 | B1 | ram:0x5000002a + 0 | COPY | V41 | V42 | true | exact under CFG |
| O44 | B1 | ram:0x5000002b + 0 | COPY | V42 | V43 | true | exact under CFG |
| O45 | B1 | ram:0x5000002c + 0 | COPY | V43 | V44 | true | exact under CFG |
| O46 | B1 | ram:0x5000002d + 0 | COPY | V44 | V45 | true | exact under CFG |
| O47 | B1 | ram:0x5000002e + 0 | COPY | V45 | V46 | true | exact under CFG |
| O48 | B1 | ram:0x5000002f + 0 | COPY | V46 | V47 | true | exact under CFG |
| O49 | B1 | ram:0x50000030 + 0 | COPY | V47 | V48 | true | exact under CFG |
| O50 | B1 | ram:0x50000031 + 0 | RETURN | V48 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | SSA output | u_50000100:8 | O2 | — |  | yes |
| V3 | SSA output | u_50000108:4 | O3 | — |  | yes |
| V4 | SSA output | u_50000110:8 | O4 | — |  | yes |
| V5 | SSA output | RAX | O6 | — |  | yes |
| V6 | SSA output | RAX | O7 | — |  | yes |
| V7 | SSA output | RAX | O8 | — |  | yes |
| V8 | SSA output | RAX | O9 | — |  | yes |
| V9 | SSA output | RAX | O10 | — |  | yes |
| V10 | SSA output | RAX | O11 | — |  | yes |
| V11 | SSA output | RAX | O12 | — |  | yes |
| V12 | SSA output | RAX | O13 | — |  | yes |
| V13 | SSA output | RAX | O14 | — |  | yes |
| V14 | SSA output | RAX | O15 | — |  | yes |
| V15 | SSA output | RAX | O16 | — |  | yes |
| V16 | SSA output | RAX | O17 | — |  | yes |
| V17 | SSA output | RAX | O18 | — |  | yes |
| V18 | SSA output | RAX | O19 | — |  | yes |
| V19 | SSA output | RAX | O20 | — |  | yes |
| V20 | SSA output | RAX | O21 | — |  | yes |
| V21 | SSA output | RAX | O22 | — |  | yes |
| V22 | SSA output | RAX | O23 | — |  | yes |
| V23 | SSA output | RAX | O24 | — |  | yes |
| V24 | SSA output | RAX | O25 | — |  | yes |
| V25 | SSA output | RAX | O26 | — |  | yes |
| V26 | SSA output | RAX | O27 | — |  | yes |
| V27 | SSA output | RAX | O28 | — |  | yes |
| V28 | SSA output | RAX | O29 | — |  | yes |
| V29 | SSA output | RAX | O30 | — |  | yes |
| V30 | SSA output | RAX | O31 | — |  | yes |
| V31 | SSA output | RAX | O32 | — |  | yes |
| V32 | SSA output | RAX | O33 | — |  | yes |
| V33 | SSA output | RAX | O34 | — |  | yes |
| V34 | SSA output | RAX | O35 | — |  | yes |
| V35 | SSA output | RAX | O36 | — |  | yes |
| V36 | SSA output | RAX | O37 | — |  | yes |
| V37 | SSA output | RAX | O38 | — |  | yes |
| V38 | SSA output | RAX | O39 | — |  | yes |
| V39 | SSA output | RAX | O40 | — |  | yes |
| V40 | SSA output | RAX | O41 | — |  | yes |
| V41 | SSA output | RAX | O42 | — |  | yes |
| V42 | SSA output | RAX | O43 | — |  | yes |
| V43 | SSA output | RAX | O44 | — |  | yes |
| V44 | SSA output | RAX | O45 | — |  | yes |
| V45 | SSA output | RAX | O46 | — |  | yes |
| V46 | SSA output | RAX | O47 | — |  | yes |
| V47 | SSA output | RAX | O48 | — |  | yes |
| V48 | SSA output | RAX | O49 | — |  | yes |
| V49 | local entry | RCX | — | — |  | yes |
| V50 | constant | 0x20:8 | — | 0x20 |  | yes |
| V51 | constant | 0x1:8 | — | 0x1 |  | yes |
| V52 | constant | 0x28:8 | — | 0x28 |  | yes |
| V53 | constant | 0x40:4 | — | 0x40 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V49 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 INT_ADD input[0] | V49 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O3 LOAD input[1] | V2 | u_50000100:8 |
| RCX (register offset 0x8, 8 bytes) | O4 INT_ADD input[0] | V49 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O5 STORE input[1] | V4 | u_50000110:8 |
| RCX (register offset 0x8, 8 bytes) | O6 COPY input[0] | V1 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O7 COPY input[0] | V5 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O8 COPY input[0] | V6 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O9 COPY input[0] | V7 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 COPY input[0] | V8 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O11 COPY input[0] | V9 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O12 COPY input[0] | V10 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O13 COPY input[0] | V11 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O14 COPY input[0] | V12 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O15 COPY input[0] | V13 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O16 COPY input[0] | V14 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O17 COPY input[0] | V15 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O18 COPY input[0] | V16 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O19 COPY input[0] | V17 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O20 COPY input[0] | V18 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O21 COPY input[0] | V19 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O22 COPY input[0] | V20 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O23 COPY input[0] | V21 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O24 COPY input[0] | V22 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O25 COPY input[0] | V23 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O26 COPY input[0] | V24 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O27 COPY input[0] | V25 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O28 COPY input[0] | V26 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O29 COPY input[0] | V27 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O30 COPY input[0] | V28 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O31 COPY input[0] | V29 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O32 COPY input[0] | V30 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O33 COPY input[0] | V31 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O34 COPY input[0] | V32 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O35 COPY input[0] | V33 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O36 COPY input[0] | V34 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O37 COPY input[0] | V35 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O38 COPY input[0] | V36 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O39 COPY input[0] | V37 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O40 COPY input[0] | V38 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O41 COPY input[0] | V39 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O42 COPY input[0] | V40 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O43 COPY input[0] | V41 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O44 COPY input[0] | V42 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O45 COPY input[0] | V43 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O46 COPY input[0] | V44 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O47 COPY input[0] | V45 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O48 COPY input[0] | V46 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O49 COPY input[0] | V47 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O50 RETURN input[0] | V48 | RAX (register offset 0x0, 8 bytes) |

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
| M1 | O3 | LOAD | V2 | V3 | 4 | none observed | no |
| M2 | O5 | STORE | V4 | V53 | 4 | M1 | no |

## Function dense_function_5000

Entry: ram:0x50138800; local graph revision: 5001; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
// Machine-only source intent: read p->field_0x20, write 0x40 to p->field_0x28, then return p.
// Forty-five redundant register copies preserve the fixture's 50-operation body density.
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x50138800 | 0 | COPY | RAX | RCX |
| ram:0x50138801 | 0 | INT_ADD | u_50138900:8 | RCX, 0x20:8 |
| ram:0x50138802 | 0 | LOAD | u_50138908:4 | 0x1:8, u_50138900:8 |
| ram:0x50138803 | 0 | INT_ADD | u_50138910:8 | RCX, 0x28:8 |
| ram:0x50138804 | 0 | STORE | — | 0x1:8, u_50138910:8, 0x40:4 |
| ram:0x50138805 | 0 | COPY | RAX | RAX |
| ram:0x50138806 | 0 | COPY | RAX | RAX |
| ram:0x50138807 | 0 | COPY | RAX | RAX |
| ram:0x50138808 | 0 | COPY | RAX | RAX |
| ram:0x50138809 | 0 | COPY | RAX | RAX |
| ram:0x5013880a | 0 | COPY | RAX | RAX |
| ram:0x5013880b | 0 | COPY | RAX | RAX |
| ram:0x5013880c | 0 | COPY | RAX | RAX |
| ram:0x5013880d | 0 | COPY | RAX | RAX |
| ram:0x5013880e | 0 | COPY | RAX | RAX |
| ram:0x5013880f | 0 | COPY | RAX | RAX |
| ram:0x50138810 | 0 | COPY | RAX | RAX |
| ram:0x50138811 | 0 | COPY | RAX | RAX |
| ram:0x50138812 | 0 | COPY | RAX | RAX |
| ram:0x50138813 | 0 | COPY | RAX | RAX |
| ram:0x50138814 | 0 | COPY | RAX | RAX |
| ram:0x50138815 | 0 | COPY | RAX | RAX |
| ram:0x50138816 | 0 | COPY | RAX | RAX |
| ram:0x50138817 | 0 | COPY | RAX | RAX |
| ram:0x50138818 | 0 | COPY | RAX | RAX |
| ram:0x50138819 | 0 | COPY | RAX | RAX |
| ram:0x5013881a | 0 | COPY | RAX | RAX |
| ram:0x5013881b | 0 | COPY | RAX | RAX |
| ram:0x5013881c | 0 | COPY | RAX | RAX |
| ram:0x5013881d | 0 | COPY | RAX | RAX |
| ram:0x5013881e | 0 | COPY | RAX | RAX |
| ram:0x5013881f | 0 | COPY | RAX | RAX |
| ram:0x50138820 | 0 | COPY | RAX | RAX |
| ram:0x50138821 | 0 | COPY | RAX | RAX |
| ram:0x50138822 | 0 | COPY | RAX | RAX |
| ram:0x50138823 | 0 | COPY | RAX | RAX |
| ram:0x50138824 | 0 | COPY | RAX | RAX |
| ram:0x50138825 | 0 | COPY | RAX | RAX |
| ram:0x50138826 | 0 | COPY | RAX | RAX |
| ram:0x50138827 | 0 | COPY | RAX | RAX |
| ram:0x50138828 | 0 | COPY | RAX | RAX |
| ram:0x50138829 | 0 | COPY | RAX | RAX |
| ram:0x5013882a | 0 | COPY | RAX | RAX |
| ram:0x5013882b | 0 | COPY | RAX | RAX |
| ram:0x5013882c | 0 | COPY | RAX | RAX |
| ram:0x5013882d | 0 | COPY | RAX | RAX |
| ram:0x5013882e | 0 | COPY | RAX | RAX |
| ram:0x5013882f | 0 | COPY | RAX | RAX |
| ram:0x50138830 | 0 | COPY | RAX | RAX |
| ram:0x50138831 | 0 | RETURN | — | RAX |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x50138800 … ram:0x50138831\nops=50"]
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
F1_V3["V3 SSA output\nu_50138908:4"]
F1_V49["V49 local entry\nRCX"]
class F1_V49 entryPoint;
F1_V50["V50 constant\n0x20:8\n0x20"]
class F1_V50 constantValue;
F1_V51["V51 constant\n0x1:8\n0x1"]
class F1_V51 constantValue;
F1_V52["V52 constant\n0x28:8\n0x28"]
class F1_V52 constantValue;
F1_V53["V53 constant\n0x40:4\n0x40"]
class F1_V53 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 INT_ADD\nB1"]
F1_O3["O3 LOAD\nB1"]
class F1_O3 loadStoreOperation;
F1_O4["O4 INT_ADD\nB1"]
F1_O5["O5 STORE\nB1"]
class F1_O5 loadStoreOperation;
F1_O6["O6 COPY\nB1"]
F1_O7["O7 COPY\nB1"]
F1_O8["O8 COPY\nB1"]
F1_O9["O9 COPY\nB1"]
F1_O10["O10 COPY\nB1"]
F1_O11["O11 COPY\nB1"]
F1_O12["O12 COPY\nB1"]
F1_O13["O13 COPY\nB1"]
F1_O14["O14 COPY\nB1"]
F1_O15["O15 COPY\nB1"]
F1_O16["O16 COPY\nB1"]
F1_O17["O17 COPY\nB1"]
F1_O18["O18 COPY\nB1"]
F1_O19["O19 COPY\nB1"]
F1_O20["O20 COPY\nB1"]
F1_O21["O21 COPY\nB1"]
F1_O22["O22 COPY\nB1"]
F1_O23["O23 COPY\nB1"]
F1_O24["O24 COPY\nB1"]
F1_O25["O25 COPY\nB1"]
F1_O26["O26 COPY\nB1"]
F1_O27["O27 COPY\nB1"]
F1_O28["O28 COPY\nB1"]
F1_O29["O29 COPY\nB1"]
F1_O30["O30 COPY\nB1"]
F1_O31["O31 COPY\nB1"]
F1_O32["O32 COPY\nB1"]
F1_O33["O33 COPY\nB1"]
F1_O34["O34 COPY\nB1"]
F1_O35["O35 COPY\nB1"]
F1_O36["O36 COPY\nB1"]
F1_O37["O37 COPY\nB1"]
F1_O38["O38 COPY\nB1"]
F1_O39["O39 COPY\nB1"]
F1_O40["O40 COPY\nB1"]
F1_O41["O41 COPY\nB1"]
F1_O42["O42 COPY\nB1"]
F1_O43["O43 COPY\nB1"]
F1_O44["O44 COPY\nB1"]
F1_O45["O45 COPY\nB1"]
F1_O46["O46 COPY\nB1"]
F1_O47["O47 COPY\nB1"]
F1_O48["O48 COPY\nB1"]
F1_O49["O49 COPY\nB1"]
F1_O50["O50 RETURN\nB1"]
F1_V49 -->|input 0| F1_O1
F1_V49 -->|input 0| F1_O2
F1_V50 -->|input 1| F1_O2
F1_V51 -->|input 0| F1_O3
F1_O2 -->|writes u_50138900:8 / input 1| F1_O3
F1_O3 -->|writes u_50138908:4| F1_V3
F1_V49 -->|input 0| F1_O4
F1_V52 -->|input 1| F1_O4
F1_V51 -->|input 0| F1_O5
F1_O4 -->|writes u_50138910:8 / input 1| F1_O5
F1_V53 -->|input 2| F1_O5
F1_O1 -->|writes RAX / input 0| F1_O6
F1_O6 -->|writes RAX / input 0| F1_O7
F1_O7 -->|writes RAX / input 0| F1_O8
F1_O8 -->|writes RAX / input 0| F1_O9
F1_O9 -->|writes RAX / input 0| F1_O10
F1_O10 -->|writes RAX / input 0| F1_O11
F1_O11 -->|writes RAX / input 0| F1_O12
F1_O12 -->|writes RAX / input 0| F1_O13
F1_O13 -->|writes RAX / input 0| F1_O14
F1_O14 -->|writes RAX / input 0| F1_O15
F1_O15 -->|writes RAX / input 0| F1_O16
F1_O16 -->|writes RAX / input 0| F1_O17
F1_O17 -->|writes RAX / input 0| F1_O18
F1_O18 -->|writes RAX / input 0| F1_O19
F1_O19 -->|writes RAX / input 0| F1_O20
F1_O20 -->|writes RAX / input 0| F1_O21
F1_O21 -->|writes RAX / input 0| F1_O22
F1_O22 -->|writes RAX / input 0| F1_O23
F1_O23 -->|writes RAX / input 0| F1_O24
F1_O24 -->|writes RAX / input 0| F1_O25
F1_O25 -->|writes RAX / input 0| F1_O26
F1_O26 -->|writes RAX / input 0| F1_O27
F1_O27 -->|writes RAX / input 0| F1_O28
F1_O28 -->|writes RAX / input 0| F1_O29
F1_O29 -->|writes RAX / input 0| F1_O30
F1_O30 -->|writes RAX / input 0| F1_O31
F1_O31 -->|writes RAX / input 0| F1_O32
F1_O32 -->|writes RAX / input 0| F1_O33
F1_O33 -->|writes RAX / input 0| F1_O34
F1_O34 -->|writes RAX / input 0| F1_O35
F1_O35 -->|writes RAX / input 0| F1_O36
F1_O36 -->|writes RAX / input 0| F1_O37
F1_O37 -->|writes RAX / input 0| F1_O38
F1_O38 -->|writes RAX / input 0| F1_O39
F1_O39 -->|writes RAX / input 0| F1_O40
F1_O40 -->|writes RAX / input 0| F1_O41
F1_O41 -->|writes RAX / input 0| F1_O42
F1_O42 -->|writes RAX / input 0| F1_O43
F1_O43 -->|writes RAX / input 0| F1_O44
F1_O44 -->|writes RAX / input 0| F1_O45
F1_O45 -->|writes RAX / input 0| F1_O46
F1_O46 -->|writes RAX / input 0| F1_O47
F1_O47 -->|writes RAX / input 0| F1_O48
F1_O48 -->|writes RAX / input 0| F1_O49
F1_O49 -->|writes RAX / input 0| F1_O50
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x50138800 + 0 | COPY | V49 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x50138801 + 0 | INT_ADD | V49, V50 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x50138802 + 0 | LOAD | V51, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x50138803 + 0 | INT_ADD | V49, V52 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x50138804 + 0 | STORE | V51, V4, V53 | — | true | exact under CFG |
| O6 | B1 | ram:0x50138805 + 0 | COPY | V1 | V5 | true | exact under CFG |
| O7 | B1 | ram:0x50138806 + 0 | COPY | V5 | V6 | true | exact under CFG |
| O8 | B1 | ram:0x50138807 + 0 | COPY | V6 | V7 | true | exact under CFG |
| O9 | B1 | ram:0x50138808 + 0 | COPY | V7 | V8 | true | exact under CFG |
| O10 | B1 | ram:0x50138809 + 0 | COPY | V8 | V9 | true | exact under CFG |
| O11 | B1 | ram:0x5013880a + 0 | COPY | V9 | V10 | true | exact under CFG |
| O12 | B1 | ram:0x5013880b + 0 | COPY | V10 | V11 | true | exact under CFG |
| O13 | B1 | ram:0x5013880c + 0 | COPY | V11 | V12 | true | exact under CFG |
| O14 | B1 | ram:0x5013880d + 0 | COPY | V12 | V13 | true | exact under CFG |
| O15 | B1 | ram:0x5013880e + 0 | COPY | V13 | V14 | true | exact under CFG |
| O16 | B1 | ram:0x5013880f + 0 | COPY | V14 | V15 | true | exact under CFG |
| O17 | B1 | ram:0x50138810 + 0 | COPY | V15 | V16 | true | exact under CFG |
| O18 | B1 | ram:0x50138811 + 0 | COPY | V16 | V17 | true | exact under CFG |
| O19 | B1 | ram:0x50138812 + 0 | COPY | V17 | V18 | true | exact under CFG |
| O20 | B1 | ram:0x50138813 + 0 | COPY | V18 | V19 | true | exact under CFG |
| O21 | B1 | ram:0x50138814 + 0 | COPY | V19 | V20 | true | exact under CFG |
| O22 | B1 | ram:0x50138815 + 0 | COPY | V20 | V21 | true | exact under CFG |
| O23 | B1 | ram:0x50138816 + 0 | COPY | V21 | V22 | true | exact under CFG |
| O24 | B1 | ram:0x50138817 + 0 | COPY | V22 | V23 | true | exact under CFG |
| O25 | B1 | ram:0x50138818 + 0 | COPY | V23 | V24 | true | exact under CFG |
| O26 | B1 | ram:0x50138819 + 0 | COPY | V24 | V25 | true | exact under CFG |
| O27 | B1 | ram:0x5013881a + 0 | COPY | V25 | V26 | true | exact under CFG |
| O28 | B1 | ram:0x5013881b + 0 | COPY | V26 | V27 | true | exact under CFG |
| O29 | B1 | ram:0x5013881c + 0 | COPY | V27 | V28 | true | exact under CFG |
| O30 | B1 | ram:0x5013881d + 0 | COPY | V28 | V29 | true | exact under CFG |
| O31 | B1 | ram:0x5013881e + 0 | COPY | V29 | V30 | true | exact under CFG |
| O32 | B1 | ram:0x5013881f + 0 | COPY | V30 | V31 | true | exact under CFG |
| O33 | B1 | ram:0x50138820 + 0 | COPY | V31 | V32 | true | exact under CFG |
| O34 | B1 | ram:0x50138821 + 0 | COPY | V32 | V33 | true | exact under CFG |
| O35 | B1 | ram:0x50138822 + 0 | COPY | V33 | V34 | true | exact under CFG |
| O36 | B1 | ram:0x50138823 + 0 | COPY | V34 | V35 | true | exact under CFG |
| O37 | B1 | ram:0x50138824 + 0 | COPY | V35 | V36 | true | exact under CFG |
| O38 | B1 | ram:0x50138825 + 0 | COPY | V36 | V37 | true | exact under CFG |
| O39 | B1 | ram:0x50138826 + 0 | COPY | V37 | V38 | true | exact under CFG |
| O40 | B1 | ram:0x50138827 + 0 | COPY | V38 | V39 | true | exact under CFG |
| O41 | B1 | ram:0x50138828 + 0 | COPY | V39 | V40 | true | exact under CFG |
| O42 | B1 | ram:0x50138829 + 0 | COPY | V40 | V41 | true | exact under CFG |
| O43 | B1 | ram:0x5013882a + 0 | COPY | V41 | V42 | true | exact under CFG |
| O44 | B1 | ram:0x5013882b + 0 | COPY | V42 | V43 | true | exact under CFG |
| O45 | B1 | ram:0x5013882c + 0 | COPY | V43 | V44 | true | exact under CFG |
| O46 | B1 | ram:0x5013882d + 0 | COPY | V44 | V45 | true | exact under CFG |
| O47 | B1 | ram:0x5013882e + 0 | COPY | V45 | V46 | true | exact under CFG |
| O48 | B1 | ram:0x5013882f + 0 | COPY | V46 | V47 | true | exact under CFG |
| O49 | B1 | ram:0x50138830 + 0 | COPY | V47 | V48 | true | exact under CFG |
| O50 | B1 | ram:0x50138831 + 0 | RETURN | V48 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | SSA output | u_50138900:8 | O2 | — |  | yes |
| V3 | SSA output | u_50138908:4 | O3 | — |  | yes |
| V4 | SSA output | u_50138910:8 | O4 | — |  | yes |
| V5 | SSA output | RAX | O6 | — |  | yes |
| V6 | SSA output | RAX | O7 | — |  | yes |
| V7 | SSA output | RAX | O8 | — |  | yes |
| V8 | SSA output | RAX | O9 | — |  | yes |
| V9 | SSA output | RAX | O10 | — |  | yes |
| V10 | SSA output | RAX | O11 | — |  | yes |
| V11 | SSA output | RAX | O12 | — |  | yes |
| V12 | SSA output | RAX | O13 | — |  | yes |
| V13 | SSA output | RAX | O14 | — |  | yes |
| V14 | SSA output | RAX | O15 | — |  | yes |
| V15 | SSA output | RAX | O16 | — |  | yes |
| V16 | SSA output | RAX | O17 | — |  | yes |
| V17 | SSA output | RAX | O18 | — |  | yes |
| V18 | SSA output | RAX | O19 | — |  | yes |
| V19 | SSA output | RAX | O20 | — |  | yes |
| V20 | SSA output | RAX | O21 | — |  | yes |
| V21 | SSA output | RAX | O22 | — |  | yes |
| V22 | SSA output | RAX | O23 | — |  | yes |
| V23 | SSA output | RAX | O24 | — |  | yes |
| V24 | SSA output | RAX | O25 | — |  | yes |
| V25 | SSA output | RAX | O26 | — |  | yes |
| V26 | SSA output | RAX | O27 | — |  | yes |
| V27 | SSA output | RAX | O28 | — |  | yes |
| V28 | SSA output | RAX | O29 | — |  | yes |
| V29 | SSA output | RAX | O30 | — |  | yes |
| V30 | SSA output | RAX | O31 | — |  | yes |
| V31 | SSA output | RAX | O32 | — |  | yes |
| V32 | SSA output | RAX | O33 | — |  | yes |
| V33 | SSA output | RAX | O34 | — |  | yes |
| V34 | SSA output | RAX | O35 | — |  | yes |
| V35 | SSA output | RAX | O36 | — |  | yes |
| V36 | SSA output | RAX | O37 | — |  | yes |
| V37 | SSA output | RAX | O38 | — |  | yes |
| V38 | SSA output | RAX | O39 | — |  | yes |
| V39 | SSA output | RAX | O40 | — |  | yes |
| V40 | SSA output | RAX | O41 | — |  | yes |
| V41 | SSA output | RAX | O42 | — |  | yes |
| V42 | SSA output | RAX | O43 | — |  | yes |
| V43 | SSA output | RAX | O44 | — |  | yes |
| V44 | SSA output | RAX | O45 | — |  | yes |
| V45 | SSA output | RAX | O46 | — |  | yes |
| V46 | SSA output | RAX | O47 | — |  | yes |
| V47 | SSA output | RAX | O48 | — |  | yes |
| V48 | SSA output | RAX | O49 | — |  | yes |
| V49 | local entry | RCX | — | — |  | yes |
| V50 | constant | 0x20:8 | — | 0x20 |  | yes |
| V51 | constant | 0x1:8 | — | 0x1 |  | yes |
| V52 | constant | 0x28:8 | — | 0x28 |  | yes |
| V53 | constant | 0x40:4 | — | 0x40 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V49 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 INT_ADD input[0] | V49 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O3 LOAD input[1] | V2 | u_50138900:8 |
| RCX (register offset 0x8, 8 bytes) | O4 INT_ADD input[0] | V49 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O5 STORE input[1] | V4 | u_50138910:8 |
| RCX (register offset 0x8, 8 bytes) | O6 COPY input[0] | V1 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O7 COPY input[0] | V5 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O8 COPY input[0] | V6 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O9 COPY input[0] | V7 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 COPY input[0] | V8 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O11 COPY input[0] | V9 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O12 COPY input[0] | V10 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O13 COPY input[0] | V11 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O14 COPY input[0] | V12 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O15 COPY input[0] | V13 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O16 COPY input[0] | V14 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O17 COPY input[0] | V15 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O18 COPY input[0] | V16 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O19 COPY input[0] | V17 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O20 COPY input[0] | V18 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O21 COPY input[0] | V19 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O22 COPY input[0] | V20 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O23 COPY input[0] | V21 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O24 COPY input[0] | V22 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O25 COPY input[0] | V23 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O26 COPY input[0] | V24 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O27 COPY input[0] | V25 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O28 COPY input[0] | V26 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O29 COPY input[0] | V27 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O30 COPY input[0] | V28 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O31 COPY input[0] | V29 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O32 COPY input[0] | V30 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O33 COPY input[0] | V31 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O34 COPY input[0] | V32 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O35 COPY input[0] | V33 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O36 COPY input[0] | V34 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O37 COPY input[0] | V35 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O38 COPY input[0] | V36 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O39 COPY input[0] | V37 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O40 COPY input[0] | V38 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O41 COPY input[0] | V39 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O42 COPY input[0] | V40 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O43 COPY input[0] | V41 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O44 COPY input[0] | V42 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O45 COPY input[0] | V43 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O46 COPY input[0] | V44 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O47 COPY input[0] | V45 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O48 COPY input[0] | V46 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O49 COPY input[0] | V47 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O50 RETURN input[0] | V48 | RAX (register offset 0x0, 8 bytes) |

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
| M1 | O3 | LOAD | V2 | V3 | 4 | none observed | no |
| M2 | O5 | STORE | V4 | V53 | 4 | M1 | no |

## Function dense_function_9999

Entry: ram:0x50270f00; local graph revision: 10000; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
// Machine-only source intent: read p->field_0x20, write 0x40 to p->field_0x28, then return p.
// Forty-five redundant register copies preserve the fixture's 50-operation body density.
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x50270f00 | 0 | COPY | RAX | RCX |
| ram:0x50270f01 | 0 | INT_ADD | u_50271000:8 | RCX, 0x20:8 |
| ram:0x50270f02 | 0 | LOAD | u_50271008:4 | 0x1:8, u_50271000:8 |
| ram:0x50270f03 | 0 | INT_ADD | u_50271010:8 | RCX, 0x28:8 |
| ram:0x50270f04 | 0 | STORE | — | 0x1:8, u_50271010:8, 0x40:4 |
| ram:0x50270f05 | 0 | COPY | RAX | RAX |
| ram:0x50270f06 | 0 | COPY | RAX | RAX |
| ram:0x50270f07 | 0 | COPY | RAX | RAX |
| ram:0x50270f08 | 0 | COPY | RAX | RAX |
| ram:0x50270f09 | 0 | COPY | RAX | RAX |
| ram:0x50270f0a | 0 | COPY | RAX | RAX |
| ram:0x50270f0b | 0 | COPY | RAX | RAX |
| ram:0x50270f0c | 0 | COPY | RAX | RAX |
| ram:0x50270f0d | 0 | COPY | RAX | RAX |
| ram:0x50270f0e | 0 | COPY | RAX | RAX |
| ram:0x50270f0f | 0 | COPY | RAX | RAX |
| ram:0x50270f10 | 0 | COPY | RAX | RAX |
| ram:0x50270f11 | 0 | COPY | RAX | RAX |
| ram:0x50270f12 | 0 | COPY | RAX | RAX |
| ram:0x50270f13 | 0 | COPY | RAX | RAX |
| ram:0x50270f14 | 0 | COPY | RAX | RAX |
| ram:0x50270f15 | 0 | COPY | RAX | RAX |
| ram:0x50270f16 | 0 | COPY | RAX | RAX |
| ram:0x50270f17 | 0 | COPY | RAX | RAX |
| ram:0x50270f18 | 0 | COPY | RAX | RAX |
| ram:0x50270f19 | 0 | COPY | RAX | RAX |
| ram:0x50270f1a | 0 | COPY | RAX | RAX |
| ram:0x50270f1b | 0 | COPY | RAX | RAX |
| ram:0x50270f1c | 0 | COPY | RAX | RAX |
| ram:0x50270f1d | 0 | COPY | RAX | RAX |
| ram:0x50270f1e | 0 | COPY | RAX | RAX |
| ram:0x50270f1f | 0 | COPY | RAX | RAX |
| ram:0x50270f20 | 0 | COPY | RAX | RAX |
| ram:0x50270f21 | 0 | COPY | RAX | RAX |
| ram:0x50270f22 | 0 | COPY | RAX | RAX |
| ram:0x50270f23 | 0 | COPY | RAX | RAX |
| ram:0x50270f24 | 0 | COPY | RAX | RAX |
| ram:0x50270f25 | 0 | COPY | RAX | RAX |
| ram:0x50270f26 | 0 | COPY | RAX | RAX |
| ram:0x50270f27 | 0 | COPY | RAX | RAX |
| ram:0x50270f28 | 0 | COPY | RAX | RAX |
| ram:0x50270f29 | 0 | COPY | RAX | RAX |
| ram:0x50270f2a | 0 | COPY | RAX | RAX |
| ram:0x50270f2b | 0 | COPY | RAX | RAX |
| ram:0x50270f2c | 0 | COPY | RAX | RAX |
| ram:0x50270f2d | 0 | COPY | RAX | RAX |
| ram:0x50270f2e | 0 | COPY | RAX | RAX |
| ram:0x50270f2f | 0 | COPY | RAX | RAX |
| ram:0x50270f30 | 0 | COPY | RAX | RAX |
| ram:0x50270f31 | 0 | RETURN | — | RAX |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x50270f00 … ram:0x50270f31\nops=50"]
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
F2_V3["V3 SSA output\nu_50271008:4"]
F2_V49["V49 local entry\nRCX"]
class F2_V49 entryPoint;
F2_V50["V50 constant\n0x20:8\n0x20"]
class F2_V50 constantValue;
F2_V51["V51 constant\n0x1:8\n0x1"]
class F2_V51 constantValue;
F2_V52["V52 constant\n0x28:8\n0x28"]
class F2_V52 constantValue;
F2_V53["V53 constant\n0x40:4\n0x40"]
class F2_V53 constantValue;
F2_O1["O1 COPY\nB1"]
F2_O2["O2 INT_ADD\nB1"]
F2_O3["O3 LOAD\nB1"]
class F2_O3 loadStoreOperation;
F2_O4["O4 INT_ADD\nB1"]
F2_O5["O5 STORE\nB1"]
class F2_O5 loadStoreOperation;
F2_O6["O6 COPY\nB1"]
F2_O7["O7 COPY\nB1"]
F2_O8["O8 COPY\nB1"]
F2_O9["O9 COPY\nB1"]
F2_O10["O10 COPY\nB1"]
F2_O11["O11 COPY\nB1"]
F2_O12["O12 COPY\nB1"]
F2_O13["O13 COPY\nB1"]
F2_O14["O14 COPY\nB1"]
F2_O15["O15 COPY\nB1"]
F2_O16["O16 COPY\nB1"]
F2_O17["O17 COPY\nB1"]
F2_O18["O18 COPY\nB1"]
F2_O19["O19 COPY\nB1"]
F2_O20["O20 COPY\nB1"]
F2_O21["O21 COPY\nB1"]
F2_O22["O22 COPY\nB1"]
F2_O23["O23 COPY\nB1"]
F2_O24["O24 COPY\nB1"]
F2_O25["O25 COPY\nB1"]
F2_O26["O26 COPY\nB1"]
F2_O27["O27 COPY\nB1"]
F2_O28["O28 COPY\nB1"]
F2_O29["O29 COPY\nB1"]
F2_O30["O30 COPY\nB1"]
F2_O31["O31 COPY\nB1"]
F2_O32["O32 COPY\nB1"]
F2_O33["O33 COPY\nB1"]
F2_O34["O34 COPY\nB1"]
F2_O35["O35 COPY\nB1"]
F2_O36["O36 COPY\nB1"]
F2_O37["O37 COPY\nB1"]
F2_O38["O38 COPY\nB1"]
F2_O39["O39 COPY\nB1"]
F2_O40["O40 COPY\nB1"]
F2_O41["O41 COPY\nB1"]
F2_O42["O42 COPY\nB1"]
F2_O43["O43 COPY\nB1"]
F2_O44["O44 COPY\nB1"]
F2_O45["O45 COPY\nB1"]
F2_O46["O46 COPY\nB1"]
F2_O47["O47 COPY\nB1"]
F2_O48["O48 COPY\nB1"]
F2_O49["O49 COPY\nB1"]
F2_O50["O50 RETURN\nB1"]
F2_V49 -->|input 0| F2_O1
F2_V49 -->|input 0| F2_O2
F2_V50 -->|input 1| F2_O2
F2_V51 -->|input 0| F2_O3
F2_O2 -->|writes u_50271000:8 / input 1| F2_O3
F2_O3 -->|writes u_50271008:4| F2_V3
F2_V49 -->|input 0| F2_O4
F2_V52 -->|input 1| F2_O4
F2_V51 -->|input 0| F2_O5
F2_O4 -->|writes u_50271010:8 / input 1| F2_O5
F2_V53 -->|input 2| F2_O5
F2_O1 -->|writes RAX / input 0| F2_O6
F2_O6 -->|writes RAX / input 0| F2_O7
F2_O7 -->|writes RAX / input 0| F2_O8
F2_O8 -->|writes RAX / input 0| F2_O9
F2_O9 -->|writes RAX / input 0| F2_O10
F2_O10 -->|writes RAX / input 0| F2_O11
F2_O11 -->|writes RAX / input 0| F2_O12
F2_O12 -->|writes RAX / input 0| F2_O13
F2_O13 -->|writes RAX / input 0| F2_O14
F2_O14 -->|writes RAX / input 0| F2_O15
F2_O15 -->|writes RAX / input 0| F2_O16
F2_O16 -->|writes RAX / input 0| F2_O17
F2_O17 -->|writes RAX / input 0| F2_O18
F2_O18 -->|writes RAX / input 0| F2_O19
F2_O19 -->|writes RAX / input 0| F2_O20
F2_O20 -->|writes RAX / input 0| F2_O21
F2_O21 -->|writes RAX / input 0| F2_O22
F2_O22 -->|writes RAX / input 0| F2_O23
F2_O23 -->|writes RAX / input 0| F2_O24
F2_O24 -->|writes RAX / input 0| F2_O25
F2_O25 -->|writes RAX / input 0| F2_O26
F2_O26 -->|writes RAX / input 0| F2_O27
F2_O27 -->|writes RAX / input 0| F2_O28
F2_O28 -->|writes RAX / input 0| F2_O29
F2_O29 -->|writes RAX / input 0| F2_O30
F2_O30 -->|writes RAX / input 0| F2_O31
F2_O31 -->|writes RAX / input 0| F2_O32
F2_O32 -->|writes RAX / input 0| F2_O33
F2_O33 -->|writes RAX / input 0| F2_O34
F2_O34 -->|writes RAX / input 0| F2_O35
F2_O35 -->|writes RAX / input 0| F2_O36
F2_O36 -->|writes RAX / input 0| F2_O37
F2_O37 -->|writes RAX / input 0| F2_O38
F2_O38 -->|writes RAX / input 0| F2_O39
F2_O39 -->|writes RAX / input 0| F2_O40
F2_O40 -->|writes RAX / input 0| F2_O41
F2_O41 -->|writes RAX / input 0| F2_O42
F2_O42 -->|writes RAX / input 0| F2_O43
F2_O43 -->|writes RAX / input 0| F2_O44
F2_O44 -->|writes RAX / input 0| F2_O45
F2_O45 -->|writes RAX / input 0| F2_O46
F2_O46 -->|writes RAX / input 0| F2_O47
F2_O47 -->|writes RAX / input 0| F2_O48
F2_O48 -->|writes RAX / input 0| F2_O49
F2_O49 -->|writes RAX / input 0| F2_O50
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x50270f00 + 0 | COPY | V49 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x50270f01 + 0 | INT_ADD | V49, V50 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x50270f02 + 0 | LOAD | V51, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x50270f03 + 0 | INT_ADD | V49, V52 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x50270f04 + 0 | STORE | V51, V4, V53 | — | true | exact under CFG |
| O6 | B1 | ram:0x50270f05 + 0 | COPY | V1 | V5 | true | exact under CFG |
| O7 | B1 | ram:0x50270f06 + 0 | COPY | V5 | V6 | true | exact under CFG |
| O8 | B1 | ram:0x50270f07 + 0 | COPY | V6 | V7 | true | exact under CFG |
| O9 | B1 | ram:0x50270f08 + 0 | COPY | V7 | V8 | true | exact under CFG |
| O10 | B1 | ram:0x50270f09 + 0 | COPY | V8 | V9 | true | exact under CFG |
| O11 | B1 | ram:0x50270f0a + 0 | COPY | V9 | V10 | true | exact under CFG |
| O12 | B1 | ram:0x50270f0b + 0 | COPY | V10 | V11 | true | exact under CFG |
| O13 | B1 | ram:0x50270f0c + 0 | COPY | V11 | V12 | true | exact under CFG |
| O14 | B1 | ram:0x50270f0d + 0 | COPY | V12 | V13 | true | exact under CFG |
| O15 | B1 | ram:0x50270f0e + 0 | COPY | V13 | V14 | true | exact under CFG |
| O16 | B1 | ram:0x50270f0f + 0 | COPY | V14 | V15 | true | exact under CFG |
| O17 | B1 | ram:0x50270f10 + 0 | COPY | V15 | V16 | true | exact under CFG |
| O18 | B1 | ram:0x50270f11 + 0 | COPY | V16 | V17 | true | exact under CFG |
| O19 | B1 | ram:0x50270f12 + 0 | COPY | V17 | V18 | true | exact under CFG |
| O20 | B1 | ram:0x50270f13 + 0 | COPY | V18 | V19 | true | exact under CFG |
| O21 | B1 | ram:0x50270f14 + 0 | COPY | V19 | V20 | true | exact under CFG |
| O22 | B1 | ram:0x50270f15 + 0 | COPY | V20 | V21 | true | exact under CFG |
| O23 | B1 | ram:0x50270f16 + 0 | COPY | V21 | V22 | true | exact under CFG |
| O24 | B1 | ram:0x50270f17 + 0 | COPY | V22 | V23 | true | exact under CFG |
| O25 | B1 | ram:0x50270f18 + 0 | COPY | V23 | V24 | true | exact under CFG |
| O26 | B1 | ram:0x50270f19 + 0 | COPY | V24 | V25 | true | exact under CFG |
| O27 | B1 | ram:0x50270f1a + 0 | COPY | V25 | V26 | true | exact under CFG |
| O28 | B1 | ram:0x50270f1b + 0 | COPY | V26 | V27 | true | exact under CFG |
| O29 | B1 | ram:0x50270f1c + 0 | COPY | V27 | V28 | true | exact under CFG |
| O30 | B1 | ram:0x50270f1d + 0 | COPY | V28 | V29 | true | exact under CFG |
| O31 | B1 | ram:0x50270f1e + 0 | COPY | V29 | V30 | true | exact under CFG |
| O32 | B1 | ram:0x50270f1f + 0 | COPY | V30 | V31 | true | exact under CFG |
| O33 | B1 | ram:0x50270f20 + 0 | COPY | V31 | V32 | true | exact under CFG |
| O34 | B1 | ram:0x50270f21 + 0 | COPY | V32 | V33 | true | exact under CFG |
| O35 | B1 | ram:0x50270f22 + 0 | COPY | V33 | V34 | true | exact under CFG |
| O36 | B1 | ram:0x50270f23 + 0 | COPY | V34 | V35 | true | exact under CFG |
| O37 | B1 | ram:0x50270f24 + 0 | COPY | V35 | V36 | true | exact under CFG |
| O38 | B1 | ram:0x50270f25 + 0 | COPY | V36 | V37 | true | exact under CFG |
| O39 | B1 | ram:0x50270f26 + 0 | COPY | V37 | V38 | true | exact under CFG |
| O40 | B1 | ram:0x50270f27 + 0 | COPY | V38 | V39 | true | exact under CFG |
| O41 | B1 | ram:0x50270f28 + 0 | COPY | V39 | V40 | true | exact under CFG |
| O42 | B1 | ram:0x50270f29 + 0 | COPY | V40 | V41 | true | exact under CFG |
| O43 | B1 | ram:0x50270f2a + 0 | COPY | V41 | V42 | true | exact under CFG |
| O44 | B1 | ram:0x50270f2b + 0 | COPY | V42 | V43 | true | exact under CFG |
| O45 | B1 | ram:0x50270f2c + 0 | COPY | V43 | V44 | true | exact under CFG |
| O46 | B1 | ram:0x50270f2d + 0 | COPY | V44 | V45 | true | exact under CFG |
| O47 | B1 | ram:0x50270f2e + 0 | COPY | V45 | V46 | true | exact under CFG |
| O48 | B1 | ram:0x50270f2f + 0 | COPY | V46 | V47 | true | exact under CFG |
| O49 | B1 | ram:0x50270f30 + 0 | COPY | V47 | V48 | true | exact under CFG |
| O50 | B1 | ram:0x50270f31 + 0 | RETURN | V48 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | SSA output | u_50271000:8 | O2 | — |  | yes |
| V3 | SSA output | u_50271008:4 | O3 | — |  | yes |
| V4 | SSA output | u_50271010:8 | O4 | — |  | yes |
| V5 | SSA output | RAX | O6 | — |  | yes |
| V6 | SSA output | RAX | O7 | — |  | yes |
| V7 | SSA output | RAX | O8 | — |  | yes |
| V8 | SSA output | RAX | O9 | — |  | yes |
| V9 | SSA output | RAX | O10 | — |  | yes |
| V10 | SSA output | RAX | O11 | — |  | yes |
| V11 | SSA output | RAX | O12 | — |  | yes |
| V12 | SSA output | RAX | O13 | — |  | yes |
| V13 | SSA output | RAX | O14 | — |  | yes |
| V14 | SSA output | RAX | O15 | — |  | yes |
| V15 | SSA output | RAX | O16 | — |  | yes |
| V16 | SSA output | RAX | O17 | — |  | yes |
| V17 | SSA output | RAX | O18 | — |  | yes |
| V18 | SSA output | RAX | O19 | — |  | yes |
| V19 | SSA output | RAX | O20 | — |  | yes |
| V20 | SSA output | RAX | O21 | — |  | yes |
| V21 | SSA output | RAX | O22 | — |  | yes |
| V22 | SSA output | RAX | O23 | — |  | yes |
| V23 | SSA output | RAX | O24 | — |  | yes |
| V24 | SSA output | RAX | O25 | — |  | yes |
| V25 | SSA output | RAX | O26 | — |  | yes |
| V26 | SSA output | RAX | O27 | — |  | yes |
| V27 | SSA output | RAX | O28 | — |  | yes |
| V28 | SSA output | RAX | O29 | — |  | yes |
| V29 | SSA output | RAX | O30 | — |  | yes |
| V30 | SSA output | RAX | O31 | — |  | yes |
| V31 | SSA output | RAX | O32 | — |  | yes |
| V32 | SSA output | RAX | O33 | — |  | yes |
| V33 | SSA output | RAX | O34 | — |  | yes |
| V34 | SSA output | RAX | O35 | — |  | yes |
| V35 | SSA output | RAX | O36 | — |  | yes |
| V36 | SSA output | RAX | O37 | — |  | yes |
| V37 | SSA output | RAX | O38 | — |  | yes |
| V38 | SSA output | RAX | O39 | — |  | yes |
| V39 | SSA output | RAX | O40 | — |  | yes |
| V40 | SSA output | RAX | O41 | — |  | yes |
| V41 | SSA output | RAX | O42 | — |  | yes |
| V42 | SSA output | RAX | O43 | — |  | yes |
| V43 | SSA output | RAX | O44 | — |  | yes |
| V44 | SSA output | RAX | O45 | — |  | yes |
| V45 | SSA output | RAX | O46 | — |  | yes |
| V46 | SSA output | RAX | O47 | — |  | yes |
| V47 | SSA output | RAX | O48 | — |  | yes |
| V48 | SSA output | RAX | O49 | — |  | yes |
| V49 | local entry | RCX | — | — |  | yes |
| V50 | constant | 0x20:8 | — | 0x20 |  | yes |
| V51 | constant | 0x1:8 | — | 0x1 |  | yes |
| V52 | constant | 0x28:8 | — | 0x28 |  | yes |
| V53 | constant | 0x40:4 | — | 0x40 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V49 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 INT_ADD input[0] | V49 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O3 LOAD input[1] | V2 | u_50271000:8 |
| RCX (register offset 0x8, 8 bytes) | O4 INT_ADD input[0] | V49 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O5 STORE input[1] | V4 | u_50271010:8 |
| RCX (register offset 0x8, 8 bytes) | O6 COPY input[0] | V1 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O7 COPY input[0] | V5 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O8 COPY input[0] | V6 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O9 COPY input[0] | V7 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 COPY input[0] | V8 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O11 COPY input[0] | V9 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O12 COPY input[0] | V10 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O13 COPY input[0] | V11 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O14 COPY input[0] | V12 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O15 COPY input[0] | V13 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O16 COPY input[0] | V14 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O17 COPY input[0] | V15 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O18 COPY input[0] | V16 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O19 COPY input[0] | V17 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O20 COPY input[0] | V18 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O21 COPY input[0] | V19 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O22 COPY input[0] | V20 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O23 COPY input[0] | V21 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O24 COPY input[0] | V22 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O25 COPY input[0] | V23 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O26 COPY input[0] | V24 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O27 COPY input[0] | V25 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O28 COPY input[0] | V26 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O29 COPY input[0] | V27 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O30 COPY input[0] | V28 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O31 COPY input[0] | V29 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O32 COPY input[0] | V30 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O33 COPY input[0] | V31 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O34 COPY input[0] | V32 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O35 COPY input[0] | V33 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O36 COPY input[0] | V34 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O37 COPY input[0] | V35 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O38 COPY input[0] | V36 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O39 COPY input[0] | V37 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O40 COPY input[0] | V38 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O41 COPY input[0] | V39 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O42 COPY input[0] | V40 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O43 COPY input[0] | V41 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O44 COPY input[0] | V42 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O45 COPY input[0] | V43 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O46 COPY input[0] | V44 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O47 COPY input[0] | V45 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O48 COPY input[0] | V46 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O49 COPY input[0] | V47 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O50 RETURN input[0] | V48 | RAX (register offset 0x0, 8 bytes) |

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
| M1 | O3 | LOAD | V2 | V3 | 4 | none observed | no |
| M2 | O5 | STORE | V4 | V53 | 4 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: dense_function_0 / V1 SSA output / RAX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **4**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("dense_function_0 / V1 SSA output<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V49(["dense_function_0 / V49 local entry<br/>RCX"])
class F0_V49 entryPoint;
F0_O1["dense_function_0 / O1 COPY<br/>ram:0x50000000<br/>writes RAX<br/>inputs RCX"]
F0_O1 -->|value / def-use / must| F0_V49
F0_V1 -->|value / def-use / must| F0_O1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **90**; nodes: **90**; edges: **89**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("dense_function_0 / V1 SSA output<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V5(["dense_function_0 / V5 SSA output<br/>RAX<br/>def O6"])
F0_V6(["dense_function_0 / V6 SSA output<br/>RAX<br/>def O7"])
F0_V7(["dense_function_0 / V7 SSA output<br/>RAX<br/>def O8"])
F0_V8(["dense_function_0 / V8 SSA output<br/>RAX<br/>def O9"])
F0_V9(["dense_function_0 / V9 SSA output<br/>RAX<br/>def O10"])
F0_V10(["dense_function_0 / V10 SSA output<br/>RAX<br/>def O11"])
F0_V11(["dense_function_0 / V11 SSA output<br/>RAX<br/>def O12"])
F0_V12(["dense_function_0 / V12 SSA output<br/>RAX<br/>def O13"])
F0_V13(["dense_function_0 / V13 SSA output<br/>RAX<br/>def O14"])
F0_V14(["dense_function_0 / V14 SSA output<br/>RAX<br/>def O15"])
F0_V15(["dense_function_0 / V15 SSA output<br/>RAX<br/>def O16"])
F0_V16(["dense_function_0 / V16 SSA output<br/>RAX<br/>def O17"])
F0_V17(["dense_function_0 / V17 SSA output<br/>RAX<br/>def O18"])
F0_V18(["dense_function_0 / V18 SSA output<br/>RAX<br/>def O19"])
F0_V19(["dense_function_0 / V19 SSA output<br/>RAX<br/>def O20"])
F0_V20(["dense_function_0 / V20 SSA output<br/>RAX<br/>def O21"])
F0_V21(["dense_function_0 / V21 SSA output<br/>RAX<br/>def O22"])
F0_V22(["dense_function_0 / V22 SSA output<br/>RAX<br/>def O23"])
F0_V23(["dense_function_0 / V23 SSA output<br/>RAX<br/>def O24"])
F0_V24(["dense_function_0 / V24 SSA output<br/>RAX<br/>def O25"])
F0_V25(["dense_function_0 / V25 SSA output<br/>RAX<br/>def O26"])
F0_V26(["dense_function_0 / V26 SSA output<br/>RAX<br/>def O27"])
F0_V27(["dense_function_0 / V27 SSA output<br/>RAX<br/>def O28"])
F0_V28(["dense_function_0 / V28 SSA output<br/>RAX<br/>def O29"])
F0_V29(["dense_function_0 / V29 SSA output<br/>RAX<br/>def O30"])
F0_V30(["dense_function_0 / V30 SSA output<br/>RAX<br/>def O31"])
F0_V31(["dense_function_0 / V31 SSA output<br/>RAX<br/>def O32"])
F0_V32(["dense_function_0 / V32 SSA output<br/>RAX<br/>def O33"])
F0_V33(["dense_function_0 / V33 SSA output<br/>RAX<br/>def O34"])
F0_V34(["dense_function_0 / V34 SSA output<br/>RAX<br/>def O35"])
F0_V35(["dense_function_0 / V35 SSA output<br/>RAX<br/>def O36"])
F0_V36(["dense_function_0 / V36 SSA output<br/>RAX<br/>def O37"])
F0_V37(["dense_function_0 / V37 SSA output<br/>RAX<br/>def O38"])
F0_V38(["dense_function_0 / V38 SSA output<br/>RAX<br/>def O39"])
F0_V39(["dense_function_0 / V39 SSA output<br/>RAX<br/>def O40"])
F0_V40(["dense_function_0 / V40 SSA output<br/>RAX<br/>def O41"])
F0_V41(["dense_function_0 / V41 SSA output<br/>RAX<br/>def O42"])
F0_V42(["dense_function_0 / V42 SSA output<br/>RAX<br/>def O43"])
F0_V43(["dense_function_0 / V43 SSA output<br/>RAX<br/>def O44"])
F0_V44(["dense_function_0 / V44 SSA output<br/>RAX<br/>def O45"])
F0_V45(["dense_function_0 / V45 SSA output<br/>RAX<br/>def O46"])
F0_V46(["dense_function_0 / V46 SSA output<br/>RAX<br/>def O47"])
F0_V47(["dense_function_0 / V47 SSA output<br/>RAX<br/>def O48"])
F0_V48(["dense_function_0 / V48 SSA output<br/>RAX<br/>def O49"])
F0_O6["dense_function_0 / O6 COPY<br/>ram:0x50000005<br/>writes RAX<br/>inputs RAX"]
F0_O7["dense_function_0 / O7 COPY<br/>ram:0x50000006<br/>writes RAX<br/>inputs RAX"]
F0_O8["dense_function_0 / O8 COPY<br/>ram:0x50000007<br/>writes RAX<br/>inputs RAX"]
F0_O9["dense_function_0 / O9 COPY<br/>ram:0x50000008<br/>writes RAX<br/>inputs RAX"]
F0_O10["dense_function_0 / O10 COPY<br/>ram:0x50000009<br/>writes RAX<br/>inputs RAX"]
F0_O11["dense_function_0 / O11 COPY<br/>ram:0x5000000a<br/>writes RAX<br/>inputs RAX"]
F0_O12["dense_function_0 / O12 COPY<br/>ram:0x5000000b<br/>writes RAX<br/>inputs RAX"]
F0_O13["dense_function_0 / O13 COPY<br/>ram:0x5000000c<br/>writes RAX<br/>inputs RAX"]
F0_O14["dense_function_0 / O14 COPY<br/>ram:0x5000000d<br/>writes RAX<br/>inputs RAX"]
F0_O15["dense_function_0 / O15 COPY<br/>ram:0x5000000e<br/>writes RAX<br/>inputs RAX"]
F0_O16["dense_function_0 / O16 COPY<br/>ram:0x5000000f<br/>writes RAX<br/>inputs RAX"]
F0_O17["dense_function_0 / O17 COPY<br/>ram:0x50000010<br/>writes RAX<br/>inputs RAX"]
F0_O18["dense_function_0 / O18 COPY<br/>ram:0x50000011<br/>writes RAX<br/>inputs RAX"]
F0_O19["dense_function_0 / O19 COPY<br/>ram:0x50000012<br/>writes RAX<br/>inputs RAX"]
F0_O20["dense_function_0 / O20 COPY<br/>ram:0x50000013<br/>writes RAX<br/>inputs RAX"]
F0_O21["dense_function_0 / O21 COPY<br/>ram:0x50000014<br/>writes RAX<br/>inputs RAX"]
F0_O22["dense_function_0 / O22 COPY<br/>ram:0x50000015<br/>writes RAX<br/>inputs RAX"]
F0_O23["dense_function_0 / O23 COPY<br/>ram:0x50000016<br/>writes RAX<br/>inputs RAX"]
F0_O24["dense_function_0 / O24 COPY<br/>ram:0x50000017<br/>writes RAX<br/>inputs RAX"]
F0_O25["dense_function_0 / O25 COPY<br/>ram:0x50000018<br/>writes RAX<br/>inputs RAX"]
F0_O26["dense_function_0 / O26 COPY<br/>ram:0x50000019<br/>writes RAX<br/>inputs RAX"]
F0_O27["dense_function_0 / O27 COPY<br/>ram:0x5000001a<br/>writes RAX<br/>inputs RAX"]
F0_O28["dense_function_0 / O28 COPY<br/>ram:0x5000001b<br/>writes RAX<br/>inputs RAX"]
F0_O29["dense_function_0 / O29 COPY<br/>ram:0x5000001c<br/>writes RAX<br/>inputs RAX"]
F0_O30["dense_function_0 / O30 COPY<br/>ram:0x5000001d<br/>writes RAX<br/>inputs RAX"]
F0_O31["dense_function_0 / O31 COPY<br/>ram:0x5000001e<br/>writes RAX<br/>inputs RAX"]
F0_O32["dense_function_0 / O32 COPY<br/>ram:0x5000001f<br/>writes RAX<br/>inputs RAX"]
F0_O33["dense_function_0 / O33 COPY<br/>ram:0x50000020<br/>writes RAX<br/>inputs RAX"]
F0_O34["dense_function_0 / O34 COPY<br/>ram:0x50000021<br/>writes RAX<br/>inputs RAX"]
F0_O35["dense_function_0 / O35 COPY<br/>ram:0x50000022<br/>writes RAX<br/>inputs RAX"]
F0_O36["dense_function_0 / O36 COPY<br/>ram:0x50000023<br/>writes RAX<br/>inputs RAX"]
F0_O37["dense_function_0 / O37 COPY<br/>ram:0x50000024<br/>writes RAX<br/>inputs RAX"]
F0_O38["dense_function_0 / O38 COPY<br/>ram:0x50000025<br/>writes RAX<br/>inputs RAX"]
F0_O39["dense_function_0 / O39 COPY<br/>ram:0x50000026<br/>writes RAX<br/>inputs RAX"]
F0_O40["dense_function_0 / O40 COPY<br/>ram:0x50000027<br/>writes RAX<br/>inputs RAX"]
F0_O41["dense_function_0 / O41 COPY<br/>ram:0x50000028<br/>writes RAX<br/>inputs RAX"]
F0_O42["dense_function_0 / O42 COPY<br/>ram:0x50000029<br/>writes RAX<br/>inputs RAX"]
F0_O43["dense_function_0 / O43 COPY<br/>ram:0x5000002a<br/>writes RAX<br/>inputs RAX"]
F0_O44["dense_function_0 / O44 COPY<br/>ram:0x5000002b<br/>writes RAX<br/>inputs RAX"]
F0_O45["dense_function_0 / O45 COPY<br/>ram:0x5000002c<br/>writes RAX<br/>inputs RAX"]
F0_O46["dense_function_0 / O46 COPY<br/>ram:0x5000002d<br/>writes RAX<br/>inputs RAX"]
F0_O47["dense_function_0 / O47 COPY<br/>ram:0x5000002e<br/>writes RAX<br/>inputs RAX"]
F0_O48["dense_function_0 / O48 COPY<br/>ram:0x5000002f<br/>writes RAX<br/>inputs RAX"]
F0_O49["dense_function_0 / O49 COPY<br/>ram:0x50000030<br/>writes RAX<br/>inputs RAX"]
F0_O50["dense_function_0 / O50 RETURN<br/>ram:0x50000031<br/>inputs RAX"]
F0_V1 -->|value / def-use / must| F0_O6
F0_V5 -->|value / def-use / must| F0_O7
F0_V6 -->|value / def-use / must| F0_O8
F0_V7 -->|value / def-use / must| F0_O9
F0_V8 -->|value / def-use / must| F0_O10
F0_V9 -->|value / def-use / must| F0_O11
F0_V10 -->|value / def-use / must| F0_O12
F0_V11 -->|value / def-use / must| F0_O13
F0_V12 -->|value / def-use / must| F0_O14
F0_V13 -->|value / def-use / must| F0_O15
F0_V14 -->|value / def-use / must| F0_O16
F0_V15 -->|value / def-use / must| F0_O17
F0_V16 -->|value / def-use / must| F0_O18
F0_V17 -->|value / def-use / must| F0_O19
F0_V18 -->|value / def-use / must| F0_O20
F0_V19 -->|value / def-use / must| F0_O21
F0_V20 -->|value / def-use / must| F0_O22
F0_V21 -->|value / def-use / must| F0_O23
F0_V22 -->|value / def-use / must| F0_O24
F0_V23 -->|value / def-use / must| F0_O25
F0_V24 -->|value / def-use / must| F0_O26
F0_V25 -->|value / def-use / must| F0_O27
F0_V26 -->|value / def-use / must| F0_O28
F0_V27 -->|value / def-use / must| F0_O29
F0_V28 -->|value / def-use / must| F0_O30
F0_V29 -->|value / def-use / must| F0_O31
F0_V30 -->|value / def-use / must| F0_O32
F0_V31 -->|value / def-use / must| F0_O33
F0_V32 -->|value / def-use / must| F0_O34
F0_V33 -->|value / def-use / must| F0_O35
F0_V34 -->|value / def-use / must| F0_O36
F0_V35 -->|value / def-use / must| F0_O37
F0_V36 -->|value / def-use / must| F0_O38
F0_V37 -->|value / def-use / must| F0_O39
F0_V38 -->|value / def-use / must| F0_O40
F0_V39 -->|value / def-use / must| F0_O41
F0_V40 -->|value / def-use / must| F0_O42
F0_V41 -->|value / def-use / must| F0_O43
F0_V42 -->|value / def-use / must| F0_O44
F0_V43 -->|value / def-use / must| F0_O45
F0_V44 -->|value / def-use / must| F0_O46
F0_V45 -->|value / def-use / must| F0_O47
F0_V46 -->|value / def-use / must| F0_O48
F0_V47 -->|value / def-use / must| F0_O49
F0_V48 -->|value / def-use / must| F0_O50
F0_O6 -->|value / def-use / must| F0_V5
F0_O7 -->|value / def-use / must| F0_V6
F0_O8 -->|value / def-use / must| F0_V7
F0_O9 -->|value / def-use / must| F0_V8
F0_O10 -->|value / def-use / must| F0_V9
F0_O11 -->|value / def-use / must| F0_V10
F0_O12 -->|value / def-use / must| F0_V11
F0_O13 -->|value / def-use / must| F0_V12
F0_O14 -->|value / def-use / must| F0_V13
F0_O15 -->|value / def-use / must| F0_V14
F0_O16 -->|value / def-use / must| F0_V15
F0_O17 -->|value / def-use / must| F0_V16
F0_O18 -->|value / def-use / must| F0_V17
F0_O19 -->|value / def-use / must| F0_V18
F0_O20 -->|value / def-use / must| F0_V19
F0_O21 -->|value / def-use / must| F0_V20
F0_O22 -->|value / def-use / must| F0_V21
F0_O23 -->|value / def-use / must| F0_V22
F0_O24 -->|value / def-use / must| F0_V23
F0_O25 -->|value / def-use / must| F0_V24
F0_O26 -->|value / def-use / must| F0_V25
F0_O27 -->|value / def-use / must| F0_V26
F0_O28 -->|value / def-use / must| F0_V27
F0_O29 -->|value / def-use / must| F0_V28
F0_O30 -->|value / def-use / must| F0_V29
F0_O31 -->|value / def-use / must| F0_V30
F0_O32 -->|value / def-use / must| F0_V31
F0_O33 -->|value / def-use / must| F0_V32
F0_O34 -->|value / def-use / must| F0_V33
F0_O35 -->|value / def-use / must| F0_V34
F0_O36 -->|value / def-use / must| F0_V35
F0_O37 -->|value / def-use / must| F0_V36
F0_O38 -->|value / def-use / must| F0_V37
F0_O39 -->|value / def-use / must| F0_V38
F0_O40 -->|value / def-use / must| F0_V39
F0_O41 -->|value / def-use / must| F0_V40
F0_O42 -->|value / def-use / must| F0_V41
F0_O43 -->|value / def-use / must| F0_V42
F0_O44 -->|value / def-use / must| F0_V43
F0_O45 -->|value / def-use / must| F0_V44
F0_O46 -->|value / def-use / must| F0_V45
F0_O47 -->|value / def-use / must| F0_V46
F0_O48 -->|value / def-use / must| F0_V47
F0_O49 -->|value / def-use / must| F0_V48
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

