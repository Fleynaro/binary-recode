# Global DFG Integration Report: OneMillionRepeatedSameShapeLoadsKeepDistinctProvenance

100000 Low-P-code functions each read the exact four-byte field at +0x20 from 10 independent pointer-register inputs. The fixture retains one operation provenance row per raw LOAD and uses three sampled copies to make the local traversal routes readable.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["l7_repeated_load_reader_000000<br/>ram:0x60000000"])
CALL_F1(["l7_repeated_load_reader_050000<br/>ram:0x600c3500"])
CALL_F2(["l7_repeated_load_reader_099999<br/>ram:0x601869f0"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-b88de9efb47ea19d64ef1373dbad6ce97894b98c4a117ac2893dfed7adeeebf5` (epoch 1) pinned to Global DFG target revision 782. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| l7_repeated_load_reader_000000 | none | no | none |
| l7_repeated_load_reader_050000 | none | no | none |
| l7_repeated_load_reader_099999 | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| l7_repeated_load_reader_000000 | function override | `psm-repeated-loads-10-register-arguments.v1` | #0 integer/pointer: unnamed register slice (register offset 0x1000, 8 bytes)<br/>#1 integer/pointer: unnamed register slice (register offset 0x1008, 8 bytes)<br/>#2 integer/pointer: unnamed register slice (register offset 0x1010, 8 bytes)<br/>#3 integer/pointer: unnamed register slice (register offset 0x1018, 8 bytes)<br/>#4 integer/pointer: unnamed register slice (register offset 0x1020, 8 bytes)<br/>#5 integer/pointer: unnamed register slice (register offset 0x1028, 8 bytes)<br/>#6 integer/pointer: unnamed register slice (register offset 0x1030, 8 bytes)<br/>#7 integer/pointer: unnamed register slice (register offset 0x1038, 8 bytes)<br/>#8 integer/pointer: unnamed register slice (register offset 0x1040, 8 bytes)<br/>#9 integer/pointer: unnamed register slice (register offset 0x1048, 8 bytes) | none | 0 bytes | entry RSP + `0x0`, alignment 8 bytes | none |
| l7_repeated_load_reader_050000 | function override | `psm-repeated-loads-10-register-arguments.v1` | #0 integer/pointer: unnamed register slice (register offset 0x1000, 8 bytes)<br/>#1 integer/pointer: unnamed register slice (register offset 0x1008, 8 bytes)<br/>#2 integer/pointer: unnamed register slice (register offset 0x1010, 8 bytes)<br/>#3 integer/pointer: unnamed register slice (register offset 0x1018, 8 bytes)<br/>#4 integer/pointer: unnamed register slice (register offset 0x1020, 8 bytes)<br/>#5 integer/pointer: unnamed register slice (register offset 0x1028, 8 bytes)<br/>#6 integer/pointer: unnamed register slice (register offset 0x1030, 8 bytes)<br/>#7 integer/pointer: unnamed register slice (register offset 0x1038, 8 bytes)<br/>#8 integer/pointer: unnamed register slice (register offset 0x1040, 8 bytes)<br/>#9 integer/pointer: unnamed register slice (register offset 0x1048, 8 bytes) | none | 0 bytes | entry RSP + `0x0`, alignment 8 bytes | none |
| l7_repeated_load_reader_099999 | function override | `psm-repeated-loads-10-register-arguments.v1` | #0 integer/pointer: unnamed register slice (register offset 0x1000, 8 bytes)<br/>#1 integer/pointer: unnamed register slice (register offset 0x1008, 8 bytes)<br/>#2 integer/pointer: unnamed register slice (register offset 0x1010, 8 bytes)<br/>#3 integer/pointer: unnamed register slice (register offset 0x1018, 8 bytes)<br/>#4 integer/pointer: unnamed register slice (register offset 0x1020, 8 bytes)<br/>#5 integer/pointer: unnamed register slice (register offset 0x1028, 8 bytes)<br/>#6 integer/pointer: unnamed register slice (register offset 0x1030, 8 bytes)<br/>#7 integer/pointer: unnamed register slice (register offset 0x1038, 8 bytes)<br/>#8 integer/pointer: unnamed register slice (register offset 0x1040, 8 bytes)<br/>#9 integer/pointer: unnamed register slice (register offset 0x1048, 8 bytes) | none | 0 bytes | entry RSP + `0x0`, alignment 8 bytes | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| l7_repeated_load_reader_000000 | ram:0x60000000 | 1 | 24 | 36 | 0 | 10 | yes |
| l7_repeated_load_reader_050000 | ram:0x600c3500 | 1 | 24 | 36 | 0 | 10 | yes |
| l7_repeated_load_reader_099999 | ram:0x601869f0 | 1 | 24 | 36 | 0 | 10 | yes |

## Query observations

- The Mermaid summary relates each sampled field row to its own object group, then to the shared layout candidate. This candidate denotes shape compatibility only.
- The complete 24-operation local graphs exceed the 16-operation Mermaid limit. Their complete Low P-code, operation, and SSA tables remain in the raw report; six bounded traversal diagrams show the selected routes.

## Function l7_repeated_load_reader_000000

Entry: ram:0x60000000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
// Synthetic ABI fixture: 10 independent pointer register inputs.
// Each input p_i reads one uint32_t at p_i + 0x20; the sample consumers are shown below.
uint32_t first = *(uint32_t*)((char*)p_0 + 0x20);
uint32_t middle = *(uint32_t*)((char*)p_5 + 0x20);
uint32_t final = *(uint32_t*)((char*)p_9 + 0x20);
return 0;
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x60000000 | 0 | INT_ADD | u_60000100:8 | register:0x1000:8, 0x20:8 |
| ram:0x60000000 | 1 | LOAD | u_60000108:4 | 0x1:8, u_60000100:8 |
| ram:0x60000000 | 2 | COPY | u_60004000:4 | u_60000108:4 |
| ram:0x60000000 | 3 | INT_ADD | u_60000110:8 | register:0x1008:8, 0x20:8 |
| ram:0x60000000 | 4 | LOAD | u_60000118:4 | 0x1:8, u_60000110:8 |
| ram:0x60000000 | 5 | INT_ADD | u_60000120:8 | register:0x1010:8, 0x20:8 |
| ram:0x60000000 | 6 | LOAD | u_60000128:4 | 0x1:8, u_60000120:8 |
| ram:0x60000000 | 7 | INT_ADD | u_60000130:8 | register:0x1018:8, 0x20:8 |
| ram:0x60000000 | 8 | LOAD | u_60000138:4 | 0x1:8, u_60000130:8 |
| ram:0x60000000 | 9 | INT_ADD | u_60000140:8 | register:0x1020:8, 0x20:8 |
| ram:0x60000000 | 10 | LOAD | u_60000148:4 | 0x1:8, u_60000140:8 |
| ram:0x60000000 | 11 | INT_ADD | u_60000150:8 | register:0x1028:8, 0x20:8 |
| ram:0x60000000 | 12 | LOAD | u_60000158:4 | 0x1:8, u_60000150:8 |
| ram:0x60000000 | 13 | COPY | u_60004014:4 | u_60000158:4 |
| ram:0x60000000 | 14 | INT_ADD | u_60000160:8 | register:0x1030:8, 0x20:8 |
| ram:0x60000000 | 15 | LOAD | u_60000168:4 | 0x1:8, u_60000160:8 |
| ram:0x60000000 | 16 | INT_ADD | u_60000170:8 | register:0x1038:8, 0x20:8 |
| ram:0x60000000 | 17 | LOAD | u_60000178:4 | 0x1:8, u_60000170:8 |
| ram:0x60000000 | 18 | INT_ADD | u_60000180:8 | register:0x1040:8, 0x20:8 |
| ram:0x60000000 | 19 | LOAD | u_60000188:4 | 0x1:8, u_60000180:8 |
| ram:0x60000000 | 20 | INT_ADD | u_60000190:8 | register:0x1048:8, 0x20:8 |
| ram:0x60000000 | 21 | LOAD | u_60000198:4 | 0x1:8, u_60000190:8 |
| ram:0x60000000 | 22 | COPY | u_60004024:4 | u_60000198:4 |
| ram:0x60000000 | 23 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x60000000 … ram:0x60000000\nops=24"]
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

The local graph has 24 operations, above this report's Mermaid diagram limit of 16. The full P-code, operation, and SSA tables remain below; selected bounded traversal diagrams at the end show representative dependency paths.

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x60000000 + 0 | INT_ADD | V24, V25 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x60000000 + 1 | LOAD | V26, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x60000000 + 2 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x60000000 + 3 | INT_ADD | V27, V25 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x60000000 + 4 | LOAD | V26, V4 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x60000000 + 5 | INT_ADD | V28, V25 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x60000000 + 6 | LOAD | V26, V6 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x60000000 + 7 | INT_ADD | V29, V25 | V8 | true | exact under CFG |
| O9 | B1 | ram:0x60000000 + 8 | LOAD | V26, V8 | V9 | true | exact under CFG |
| O10 | B1 | ram:0x60000000 + 9 | INT_ADD | V30, V25 | V10 | true | exact under CFG |
| O11 | B1 | ram:0x60000000 + 10 | LOAD | V26, V10 | V11 | true | exact under CFG |
| O12 | B1 | ram:0x60000000 + 11 | INT_ADD | V31, V25 | V12 | true | exact under CFG |
| O13 | B1 | ram:0x60000000 + 12 | LOAD | V26, V12 | V13 | true | exact under CFG |
| O14 | B1 | ram:0x60000000 + 13 | COPY | V13 | V14 | true | exact under CFG |
| O15 | B1 | ram:0x60000000 + 14 | INT_ADD | V32, V25 | V15 | true | exact under CFG |
| O16 | B1 | ram:0x60000000 + 15 | LOAD | V26, V15 | V16 | true | exact under CFG |
| O17 | B1 | ram:0x60000000 + 16 | INT_ADD | V33, V25 | V17 | true | exact under CFG |
| O18 | B1 | ram:0x60000000 + 17 | LOAD | V26, V17 | V18 | true | exact under CFG |
| O19 | B1 | ram:0x60000000 + 18 | INT_ADD | V34, V25 | V19 | true | exact under CFG |
| O20 | B1 | ram:0x60000000 + 19 | LOAD | V26, V19 | V20 | true | exact under CFG |
| O21 | B1 | ram:0x60000000 + 20 | INT_ADD | V35, V25 | V21 | true | exact under CFG |
| O22 | B1 | ram:0x60000000 + 21 | LOAD | V26, V21 | V22 | true | exact under CFG |
| O23 | B1 | ram:0x60000000 + 22 | COPY | V22 | V23 | true | exact under CFG |
| O24 | B1 | ram:0x60000000 + 23 | RETURN | V36 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_60000100:8 | O1 | — |  | yes |
| V2 | SSA output | u_60000108:4 | O2 | — |  | yes |
| V3 | SSA output | u_60004000:4 | O3 | — |  | yes |
| V4 | SSA output | u_60000110:8 | O4 | — |  | yes |
| V5 | SSA output | u_60000118:4 | O5 | — |  | yes |
| V6 | SSA output | u_60000120:8 | O6 | — |  | yes |
| V7 | SSA output | u_60000128:4 | O7 | — |  | yes |
| V8 | SSA output | u_60000130:8 | O8 | — |  | yes |
| V9 | SSA output | u_60000138:4 | O9 | — |  | yes |
| V10 | SSA output | u_60000140:8 | O10 | — |  | yes |
| V11 | SSA output | u_60000148:4 | O11 | — |  | yes |
| V12 | SSA output | u_60000150:8 | O12 | — |  | yes |
| V13 | SSA output | u_60000158:4 | O13 | — |  | yes |
| V14 | SSA output | u_60004014:4 | O14 | — |  | yes |
| V15 | SSA output | u_60000160:8 | O15 | — |  | yes |
| V16 | SSA output | u_60000168:4 | O16 | — |  | yes |
| V17 | SSA output | u_60000170:8 | O17 | — |  | yes |
| V18 | SSA output | u_60000178:4 | O18 | — |  | yes |
| V19 | SSA output | u_60000180:8 | O19 | — |  | yes |
| V20 | SSA output | u_60000188:4 | O20 | — |  | yes |
| V21 | SSA output | u_60000190:8 | O21 | — |  | yes |
| V22 | SSA output | u_60000198:4 | O22 | — |  | yes |
| V23 | SSA output | u_60004024:4 | O23 | — |  | yes |
| V24 | local entry | register:0x1000:8 | — | — |  | yes |
| V25 | constant | 0x20:8 | — | 0x20 |  | yes |
| V26 | constant | 0x1:8 | — | 0x1 |  | yes |
| V27 | local entry | register:0x1008:8 | — | — |  | yes |
| V28 | local entry | register:0x1010:8 | — | — |  | yes |
| V29 | local entry | register:0x1018:8 | — | — |  | yes |
| V30 | local entry | register:0x1020:8 | — | — |  | yes |
| V31 | local entry | register:0x1028:8 | — | — |  | yes |
| V32 | local entry | register:0x1030:8 | — | — |  | yes |
| V33 | local entry | register:0x1038:8 | — | — |  | yes |
| V34 | local entry | register:0x1040:8 | — | — |  | yes |
| V35 | local entry | register:0x1048:8 | — | — |  | yes |
| V36 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| unnamed register slice (register offset 0x1000, 8 bytes) | O1 INT_ADD input[0] | V24 | unnamed register slice (register offset 0x1000, 8 bytes) |
| unnamed register slice (register offset 0x1000, 8 bytes) | O2 LOAD input[1] | V1 | u_60000100:8 |
| unnamed register slice (register offset 0x1000, 8 bytes) | O3 COPY input[0] | V2 | u_60000108:4 |
| unnamed register slice (register offset 0x1008, 8 bytes) | O4 INT_ADD input[0] | V27 | unnamed register slice (register offset 0x1008, 8 bytes) |
| unnamed register slice (register offset 0x1008, 8 bytes) | O5 LOAD input[1] | V4 | u_60000110:8 |
| unnamed register slice (register offset 0x1010, 8 bytes) | O6 INT_ADD input[0] | V28 | unnamed register slice (register offset 0x1010, 8 bytes) |
| unnamed register slice (register offset 0x1010, 8 bytes) | O7 LOAD input[1] | V6 | u_60000120:8 |
| unnamed register slice (register offset 0x1018, 8 bytes) | O8 INT_ADD input[0] | V29 | unnamed register slice (register offset 0x1018, 8 bytes) |
| unnamed register slice (register offset 0x1018, 8 bytes) | O9 LOAD input[1] | V8 | u_60000130:8 |
| unnamed register slice (register offset 0x1020, 8 bytes) | O10 INT_ADD input[0] | V30 | unnamed register slice (register offset 0x1020, 8 bytes) |
| unnamed register slice (register offset 0x1020, 8 bytes) | O11 LOAD input[1] | V10 | u_60000140:8 |
| unnamed register slice (register offset 0x1028, 8 bytes) | O12 INT_ADD input[0] | V31 | unnamed register slice (register offset 0x1028, 8 bytes) |
| unnamed register slice (register offset 0x1028, 8 bytes) | O13 LOAD input[1] | V12 | u_60000150:8 |
| unnamed register slice (register offset 0x1028, 8 bytes) | O14 COPY input[0] | V13 | u_60000158:4 |
| unnamed register slice (register offset 0x1030, 8 bytes) | O15 INT_ADD input[0] | V32 | unnamed register slice (register offset 0x1030, 8 bytes) |
| unnamed register slice (register offset 0x1030, 8 bytes) | O16 LOAD input[1] | V15 | u_60000160:8 |
| unnamed register slice (register offset 0x1038, 8 bytes) | O17 INT_ADD input[0] | V33 | unnamed register slice (register offset 0x1038, 8 bytes) |
| unnamed register slice (register offset 0x1038, 8 bytes) | O18 LOAD input[1] | V17 | u_60000170:8 |
| unnamed register slice (register offset 0x1040, 8 bytes) | O19 INT_ADD input[0] | V34 | unnamed register slice (register offset 0x1040, 8 bytes) |
| unnamed register slice (register offset 0x1040, 8 bytes) | O20 LOAD input[1] | V19 | u_60000180:8 |
| unnamed register slice (register offset 0x1048, 8 bytes) | O21 INT_ADD input[0] | V35 | unnamed register slice (register offset 0x1048, 8 bytes) |
| unnamed register slice (register offset 0x1048, 8 bytes) | O22 LOAD input[1] | V21 | u_60000190:8 |
| unnamed register slice (register offset 0x1048, 8 bytes) | O23 COPY input[0] | V22 | u_60000198:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| unnamed register slice (register offset 0x1000, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1000, 80 bytes) | must read | 80 adjacent byte-level facts |
| unnamed register slice (register offset 0x1008, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1010, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1018, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1020, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1028, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1030, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1038, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1040, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1048, 8 bytes) | must read | Exact tracked range |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O5 | LOAD | V4 | V5 | 4 | M1 | no |
| M3 | O7 | LOAD | V6 | V7 | 4 | M2 | no |
| M4 | O9 | LOAD | V8 | V9 | 4 | M3 | no |
| M5 | O11 | LOAD | V10 | V11 | 4 | M4 | no |
| M6 | O13 | LOAD | V12 | V13 | 4 | M5 | no |
| M7 | O16 | LOAD | V15 | V16 | 4 | M6 | no |
| M8 | O18 | LOAD | V17 | V18 | 4 | M7 | no |
| M9 | O20 | LOAD | V19 | V20 | 4 | M8 | no |
| M10 | O22 | LOAD | V21 | V22 | 4 | M9 | no |

## Function l7_repeated_load_reader_050000

Entry: ram:0x600c3500; local graph revision: 50001; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
// Synthetic ABI fixture: 10 independent pointer register inputs.
// Each input p_i reads one uint32_t at p_i + 0x20; the sample consumers are shown below.
uint32_t first = *(uint32_t*)((char*)p_0 + 0x20);
uint32_t middle = *(uint32_t*)((char*)p_5 + 0x20);
uint32_t final = *(uint32_t*)((char*)p_9 + 0x20);
return 0;
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x600c3500 | 0 | INT_ADD | u_600c3600:8 | register:0x1000:8, 0x20:8 |
| ram:0x600c3500 | 1 | LOAD | u_600c3608:4 | 0x1:8, u_600c3600:8 |
| ram:0x600c3500 | 2 | COPY | u_600c7500:4 | u_600c3608:4 |
| ram:0x600c3500 | 3 | INT_ADD | u_600c3610:8 | register:0x1008:8, 0x20:8 |
| ram:0x600c3500 | 4 | LOAD | u_600c3618:4 | 0x1:8, u_600c3610:8 |
| ram:0x600c3500 | 5 | INT_ADD | u_600c3620:8 | register:0x1010:8, 0x20:8 |
| ram:0x600c3500 | 6 | LOAD | u_600c3628:4 | 0x1:8, u_600c3620:8 |
| ram:0x600c3500 | 7 | INT_ADD | u_600c3630:8 | register:0x1018:8, 0x20:8 |
| ram:0x600c3500 | 8 | LOAD | u_600c3638:4 | 0x1:8, u_600c3630:8 |
| ram:0x600c3500 | 9 | INT_ADD | u_600c3640:8 | register:0x1020:8, 0x20:8 |
| ram:0x600c3500 | 10 | LOAD | u_600c3648:4 | 0x1:8, u_600c3640:8 |
| ram:0x600c3500 | 11 | INT_ADD | u_600c3650:8 | register:0x1028:8, 0x20:8 |
| ram:0x600c3500 | 12 | LOAD | u_600c3658:4 | 0x1:8, u_600c3650:8 |
| ram:0x600c3500 | 13 | COPY | u_600c7514:4 | u_600c3658:4 |
| ram:0x600c3500 | 14 | INT_ADD | u_600c3660:8 | register:0x1030:8, 0x20:8 |
| ram:0x600c3500 | 15 | LOAD | u_600c3668:4 | 0x1:8, u_600c3660:8 |
| ram:0x600c3500 | 16 | INT_ADD | u_600c3670:8 | register:0x1038:8, 0x20:8 |
| ram:0x600c3500 | 17 | LOAD | u_600c3678:4 | 0x1:8, u_600c3670:8 |
| ram:0x600c3500 | 18 | INT_ADD | u_600c3680:8 | register:0x1040:8, 0x20:8 |
| ram:0x600c3500 | 19 | LOAD | u_600c3688:4 | 0x1:8, u_600c3680:8 |
| ram:0x600c3500 | 20 | INT_ADD | u_600c3690:8 | register:0x1048:8, 0x20:8 |
| ram:0x600c3500 | 21 | LOAD | u_600c3698:4 | 0x1:8, u_600c3690:8 |
| ram:0x600c3500 | 22 | COPY | u_600c7524:4 | u_600c3698:4 |
| ram:0x600c3500 | 23 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x600c3500 … ram:0x600c3500\nops=24"]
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

The local graph has 24 operations, above this report's Mermaid diagram limit of 16. The full P-code, operation, and SSA tables remain below; selected bounded traversal diagrams at the end show representative dependency paths.

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x600c3500 + 0 | INT_ADD | V24, V25 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x600c3500 + 1 | LOAD | V26, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x600c3500 + 2 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x600c3500 + 3 | INT_ADD | V27, V25 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x600c3500 + 4 | LOAD | V26, V4 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x600c3500 + 5 | INT_ADD | V28, V25 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x600c3500 + 6 | LOAD | V26, V6 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x600c3500 + 7 | INT_ADD | V29, V25 | V8 | true | exact under CFG |
| O9 | B1 | ram:0x600c3500 + 8 | LOAD | V26, V8 | V9 | true | exact under CFG |
| O10 | B1 | ram:0x600c3500 + 9 | INT_ADD | V30, V25 | V10 | true | exact under CFG |
| O11 | B1 | ram:0x600c3500 + 10 | LOAD | V26, V10 | V11 | true | exact under CFG |
| O12 | B1 | ram:0x600c3500 + 11 | INT_ADD | V31, V25 | V12 | true | exact under CFG |
| O13 | B1 | ram:0x600c3500 + 12 | LOAD | V26, V12 | V13 | true | exact under CFG |
| O14 | B1 | ram:0x600c3500 + 13 | COPY | V13 | V14 | true | exact under CFG |
| O15 | B1 | ram:0x600c3500 + 14 | INT_ADD | V32, V25 | V15 | true | exact under CFG |
| O16 | B1 | ram:0x600c3500 + 15 | LOAD | V26, V15 | V16 | true | exact under CFG |
| O17 | B1 | ram:0x600c3500 + 16 | INT_ADD | V33, V25 | V17 | true | exact under CFG |
| O18 | B1 | ram:0x600c3500 + 17 | LOAD | V26, V17 | V18 | true | exact under CFG |
| O19 | B1 | ram:0x600c3500 + 18 | INT_ADD | V34, V25 | V19 | true | exact under CFG |
| O20 | B1 | ram:0x600c3500 + 19 | LOAD | V26, V19 | V20 | true | exact under CFG |
| O21 | B1 | ram:0x600c3500 + 20 | INT_ADD | V35, V25 | V21 | true | exact under CFG |
| O22 | B1 | ram:0x600c3500 + 21 | LOAD | V26, V21 | V22 | true | exact under CFG |
| O23 | B1 | ram:0x600c3500 + 22 | COPY | V22 | V23 | true | exact under CFG |
| O24 | B1 | ram:0x600c3500 + 23 | RETURN | V36 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_600c3600:8 | O1 | — |  | yes |
| V2 | SSA output | u_600c3608:4 | O2 | — |  | yes |
| V3 | SSA output | u_600c7500:4 | O3 | — |  | yes |
| V4 | SSA output | u_600c3610:8 | O4 | — |  | yes |
| V5 | SSA output | u_600c3618:4 | O5 | — |  | yes |
| V6 | SSA output | u_600c3620:8 | O6 | — |  | yes |
| V7 | SSA output | u_600c3628:4 | O7 | — |  | yes |
| V8 | SSA output | u_600c3630:8 | O8 | — |  | yes |
| V9 | SSA output | u_600c3638:4 | O9 | — |  | yes |
| V10 | SSA output | u_600c3640:8 | O10 | — |  | yes |
| V11 | SSA output | u_600c3648:4 | O11 | — |  | yes |
| V12 | SSA output | u_600c3650:8 | O12 | — |  | yes |
| V13 | SSA output | u_600c3658:4 | O13 | — |  | yes |
| V14 | SSA output | u_600c7514:4 | O14 | — |  | yes |
| V15 | SSA output | u_600c3660:8 | O15 | — |  | yes |
| V16 | SSA output | u_600c3668:4 | O16 | — |  | yes |
| V17 | SSA output | u_600c3670:8 | O17 | — |  | yes |
| V18 | SSA output | u_600c3678:4 | O18 | — |  | yes |
| V19 | SSA output | u_600c3680:8 | O19 | — |  | yes |
| V20 | SSA output | u_600c3688:4 | O20 | — |  | yes |
| V21 | SSA output | u_600c3690:8 | O21 | — |  | yes |
| V22 | SSA output | u_600c3698:4 | O22 | — |  | yes |
| V23 | SSA output | u_600c7524:4 | O23 | — |  | yes |
| V24 | local entry | register:0x1000:8 | — | — |  | yes |
| V25 | constant | 0x20:8 | — | 0x20 |  | yes |
| V26 | constant | 0x1:8 | — | 0x1 |  | yes |
| V27 | local entry | register:0x1008:8 | — | — |  | yes |
| V28 | local entry | register:0x1010:8 | — | — |  | yes |
| V29 | local entry | register:0x1018:8 | — | — |  | yes |
| V30 | local entry | register:0x1020:8 | — | — |  | yes |
| V31 | local entry | register:0x1028:8 | — | — |  | yes |
| V32 | local entry | register:0x1030:8 | — | — |  | yes |
| V33 | local entry | register:0x1038:8 | — | — |  | yes |
| V34 | local entry | register:0x1040:8 | — | — |  | yes |
| V35 | local entry | register:0x1048:8 | — | — |  | yes |
| V36 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| unnamed register slice (register offset 0x1000, 8 bytes) | O1 INT_ADD input[0] | V24 | unnamed register slice (register offset 0x1000, 8 bytes) |
| unnamed register slice (register offset 0x1000, 8 bytes) | O2 LOAD input[1] | V1 | u_600c3600:8 |
| unnamed register slice (register offset 0x1000, 8 bytes) | O3 COPY input[0] | V2 | u_600c3608:4 |
| unnamed register slice (register offset 0x1008, 8 bytes) | O4 INT_ADD input[0] | V27 | unnamed register slice (register offset 0x1008, 8 bytes) |
| unnamed register slice (register offset 0x1008, 8 bytes) | O5 LOAD input[1] | V4 | u_600c3610:8 |
| unnamed register slice (register offset 0x1010, 8 bytes) | O6 INT_ADD input[0] | V28 | unnamed register slice (register offset 0x1010, 8 bytes) |
| unnamed register slice (register offset 0x1010, 8 bytes) | O7 LOAD input[1] | V6 | u_600c3620:8 |
| unnamed register slice (register offset 0x1018, 8 bytes) | O8 INT_ADD input[0] | V29 | unnamed register slice (register offset 0x1018, 8 bytes) |
| unnamed register slice (register offset 0x1018, 8 bytes) | O9 LOAD input[1] | V8 | u_600c3630:8 |
| unnamed register slice (register offset 0x1020, 8 bytes) | O10 INT_ADD input[0] | V30 | unnamed register slice (register offset 0x1020, 8 bytes) |
| unnamed register slice (register offset 0x1020, 8 bytes) | O11 LOAD input[1] | V10 | u_600c3640:8 |
| unnamed register slice (register offset 0x1028, 8 bytes) | O12 INT_ADD input[0] | V31 | unnamed register slice (register offset 0x1028, 8 bytes) |
| unnamed register slice (register offset 0x1028, 8 bytes) | O13 LOAD input[1] | V12 | u_600c3650:8 |
| unnamed register slice (register offset 0x1028, 8 bytes) | O14 COPY input[0] | V13 | u_600c3658:4 |
| unnamed register slice (register offset 0x1030, 8 bytes) | O15 INT_ADD input[0] | V32 | unnamed register slice (register offset 0x1030, 8 bytes) |
| unnamed register slice (register offset 0x1030, 8 bytes) | O16 LOAD input[1] | V15 | u_600c3660:8 |
| unnamed register slice (register offset 0x1038, 8 bytes) | O17 INT_ADD input[0] | V33 | unnamed register slice (register offset 0x1038, 8 bytes) |
| unnamed register slice (register offset 0x1038, 8 bytes) | O18 LOAD input[1] | V17 | u_600c3670:8 |
| unnamed register slice (register offset 0x1040, 8 bytes) | O19 INT_ADD input[0] | V34 | unnamed register slice (register offset 0x1040, 8 bytes) |
| unnamed register slice (register offset 0x1040, 8 bytes) | O20 LOAD input[1] | V19 | u_600c3680:8 |
| unnamed register slice (register offset 0x1048, 8 bytes) | O21 INT_ADD input[0] | V35 | unnamed register slice (register offset 0x1048, 8 bytes) |
| unnamed register slice (register offset 0x1048, 8 bytes) | O22 LOAD input[1] | V21 | u_600c3690:8 |
| unnamed register slice (register offset 0x1048, 8 bytes) | O23 COPY input[0] | V22 | u_600c3698:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| unnamed register slice (register offset 0x1000, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1000, 80 bytes) | must read | 80 adjacent byte-level facts |
| unnamed register slice (register offset 0x1008, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1010, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1018, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1020, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1028, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1030, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1038, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1040, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1048, 8 bytes) | must read | Exact tracked range |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O5 | LOAD | V4 | V5 | 4 | M1 | no |
| M3 | O7 | LOAD | V6 | V7 | 4 | M2 | no |
| M4 | O9 | LOAD | V8 | V9 | 4 | M3 | no |
| M5 | O11 | LOAD | V10 | V11 | 4 | M4 | no |
| M6 | O13 | LOAD | V12 | V13 | 4 | M5 | no |
| M7 | O16 | LOAD | V15 | V16 | 4 | M6 | no |
| M8 | O18 | LOAD | V17 | V18 | 4 | M7 | no |
| M9 | O20 | LOAD | V19 | V20 | 4 | M8 | no |
| M10 | O22 | LOAD | V21 | V22 | 4 | M9 | no |

## Function l7_repeated_load_reader_099999

Entry: ram:0x601869f0; local graph revision: 100000; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
// Synthetic ABI fixture: 10 independent pointer register inputs.
// Each input p_i reads one uint32_t at p_i + 0x20; the sample consumers are shown below.
uint32_t first = *(uint32_t*)((char*)p_0 + 0x20);
uint32_t middle = *(uint32_t*)((char*)p_5 + 0x20);
uint32_t final = *(uint32_t*)((char*)p_9 + 0x20);
return 0;
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x601869f0 | 0 | INT_ADD | u_60186af0:8 | register:0x1000:8, 0x20:8 |
| ram:0x601869f0 | 1 | LOAD | u_60186af8:4 | 0x1:8, u_60186af0:8 |
| ram:0x601869f0 | 2 | COPY | u_6018a9f0:4 | u_60186af8:4 |
| ram:0x601869f0 | 3 | INT_ADD | u_60186b00:8 | register:0x1008:8, 0x20:8 |
| ram:0x601869f0 | 4 | LOAD | u_60186b08:4 | 0x1:8, u_60186b00:8 |
| ram:0x601869f0 | 5 | INT_ADD | u_60186b10:8 | register:0x1010:8, 0x20:8 |
| ram:0x601869f0 | 6 | LOAD | u_60186b18:4 | 0x1:8, u_60186b10:8 |
| ram:0x601869f0 | 7 | INT_ADD | u_60186b20:8 | register:0x1018:8, 0x20:8 |
| ram:0x601869f0 | 8 | LOAD | u_60186b28:4 | 0x1:8, u_60186b20:8 |
| ram:0x601869f0 | 9 | INT_ADD | u_60186b30:8 | register:0x1020:8, 0x20:8 |
| ram:0x601869f0 | 10 | LOAD | u_60186b38:4 | 0x1:8, u_60186b30:8 |
| ram:0x601869f0 | 11 | INT_ADD | u_60186b40:8 | register:0x1028:8, 0x20:8 |
| ram:0x601869f0 | 12 | LOAD | u_60186b48:4 | 0x1:8, u_60186b40:8 |
| ram:0x601869f0 | 13 | COPY | u_6018aa04:4 | u_60186b48:4 |
| ram:0x601869f0 | 14 | INT_ADD | u_60186b50:8 | register:0x1030:8, 0x20:8 |
| ram:0x601869f0 | 15 | LOAD | u_60186b58:4 | 0x1:8, u_60186b50:8 |
| ram:0x601869f0 | 16 | INT_ADD | u_60186b60:8 | register:0x1038:8, 0x20:8 |
| ram:0x601869f0 | 17 | LOAD | u_60186b68:4 | 0x1:8, u_60186b60:8 |
| ram:0x601869f0 | 18 | INT_ADD | u_60186b70:8 | register:0x1040:8, 0x20:8 |
| ram:0x601869f0 | 19 | LOAD | u_60186b78:4 | 0x1:8, u_60186b70:8 |
| ram:0x601869f0 | 20 | INT_ADD | u_60186b80:8 | register:0x1048:8, 0x20:8 |
| ram:0x601869f0 | 21 | LOAD | u_60186b88:4 | 0x1:8, u_60186b80:8 |
| ram:0x601869f0 | 22 | COPY | u_6018aa14:4 | u_60186b88:4 |
| ram:0x601869f0 | 23 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x601869f0 … ram:0x601869f0\nops=24"]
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

The local graph has 24 operations, above this report's Mermaid diagram limit of 16. The full P-code, operation, and SSA tables remain below; selected bounded traversal diagrams at the end show representative dependency paths.

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x601869f0 + 0 | INT_ADD | V24, V25 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x601869f0 + 1 | LOAD | V26, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x601869f0 + 2 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x601869f0 + 3 | INT_ADD | V27, V25 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x601869f0 + 4 | LOAD | V26, V4 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x601869f0 + 5 | INT_ADD | V28, V25 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x601869f0 + 6 | LOAD | V26, V6 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x601869f0 + 7 | INT_ADD | V29, V25 | V8 | true | exact under CFG |
| O9 | B1 | ram:0x601869f0 + 8 | LOAD | V26, V8 | V9 | true | exact under CFG |
| O10 | B1 | ram:0x601869f0 + 9 | INT_ADD | V30, V25 | V10 | true | exact under CFG |
| O11 | B1 | ram:0x601869f0 + 10 | LOAD | V26, V10 | V11 | true | exact under CFG |
| O12 | B1 | ram:0x601869f0 + 11 | INT_ADD | V31, V25 | V12 | true | exact under CFG |
| O13 | B1 | ram:0x601869f0 + 12 | LOAD | V26, V12 | V13 | true | exact under CFG |
| O14 | B1 | ram:0x601869f0 + 13 | COPY | V13 | V14 | true | exact under CFG |
| O15 | B1 | ram:0x601869f0 + 14 | INT_ADD | V32, V25 | V15 | true | exact under CFG |
| O16 | B1 | ram:0x601869f0 + 15 | LOAD | V26, V15 | V16 | true | exact under CFG |
| O17 | B1 | ram:0x601869f0 + 16 | INT_ADD | V33, V25 | V17 | true | exact under CFG |
| O18 | B1 | ram:0x601869f0 + 17 | LOAD | V26, V17 | V18 | true | exact under CFG |
| O19 | B1 | ram:0x601869f0 + 18 | INT_ADD | V34, V25 | V19 | true | exact under CFG |
| O20 | B1 | ram:0x601869f0 + 19 | LOAD | V26, V19 | V20 | true | exact under CFG |
| O21 | B1 | ram:0x601869f0 + 20 | INT_ADD | V35, V25 | V21 | true | exact under CFG |
| O22 | B1 | ram:0x601869f0 + 21 | LOAD | V26, V21 | V22 | true | exact under CFG |
| O23 | B1 | ram:0x601869f0 + 22 | COPY | V22 | V23 | true | exact under CFG |
| O24 | B1 | ram:0x601869f0 + 23 | RETURN | V36 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_60186af0:8 | O1 | — |  | yes |
| V2 | SSA output | u_60186af8:4 | O2 | — |  | yes |
| V3 | SSA output | u_6018a9f0:4 | O3 | — |  | yes |
| V4 | SSA output | u_60186b00:8 | O4 | — |  | yes |
| V5 | SSA output | u_60186b08:4 | O5 | — |  | yes |
| V6 | SSA output | u_60186b10:8 | O6 | — |  | yes |
| V7 | SSA output | u_60186b18:4 | O7 | — |  | yes |
| V8 | SSA output | u_60186b20:8 | O8 | — |  | yes |
| V9 | SSA output | u_60186b28:4 | O9 | — |  | yes |
| V10 | SSA output | u_60186b30:8 | O10 | — |  | yes |
| V11 | SSA output | u_60186b38:4 | O11 | — |  | yes |
| V12 | SSA output | u_60186b40:8 | O12 | — |  | yes |
| V13 | SSA output | u_60186b48:4 | O13 | — |  | yes |
| V14 | SSA output | u_6018aa04:4 | O14 | — |  | yes |
| V15 | SSA output | u_60186b50:8 | O15 | — |  | yes |
| V16 | SSA output | u_60186b58:4 | O16 | — |  | yes |
| V17 | SSA output | u_60186b60:8 | O17 | — |  | yes |
| V18 | SSA output | u_60186b68:4 | O18 | — |  | yes |
| V19 | SSA output | u_60186b70:8 | O19 | — |  | yes |
| V20 | SSA output | u_60186b78:4 | O20 | — |  | yes |
| V21 | SSA output | u_60186b80:8 | O21 | — |  | yes |
| V22 | SSA output | u_60186b88:4 | O22 | — |  | yes |
| V23 | SSA output | u_6018aa14:4 | O23 | — |  | yes |
| V24 | local entry | register:0x1000:8 | — | — |  | yes |
| V25 | constant | 0x20:8 | — | 0x20 |  | yes |
| V26 | constant | 0x1:8 | — | 0x1 |  | yes |
| V27 | local entry | register:0x1008:8 | — | — |  | yes |
| V28 | local entry | register:0x1010:8 | — | — |  | yes |
| V29 | local entry | register:0x1018:8 | — | — |  | yes |
| V30 | local entry | register:0x1020:8 | — | — |  | yes |
| V31 | local entry | register:0x1028:8 | — | — |  | yes |
| V32 | local entry | register:0x1030:8 | — | — |  | yes |
| V33 | local entry | register:0x1038:8 | — | — |  | yes |
| V34 | local entry | register:0x1040:8 | — | — |  | yes |
| V35 | local entry | register:0x1048:8 | — | — |  | yes |
| V36 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| unnamed register slice (register offset 0x1000, 8 bytes) | O1 INT_ADD input[0] | V24 | unnamed register slice (register offset 0x1000, 8 bytes) |
| unnamed register slice (register offset 0x1000, 8 bytes) | O2 LOAD input[1] | V1 | u_60186af0:8 |
| unnamed register slice (register offset 0x1000, 8 bytes) | O3 COPY input[0] | V2 | u_60186af8:4 |
| unnamed register slice (register offset 0x1008, 8 bytes) | O4 INT_ADD input[0] | V27 | unnamed register slice (register offset 0x1008, 8 bytes) |
| unnamed register slice (register offset 0x1008, 8 bytes) | O5 LOAD input[1] | V4 | u_60186b00:8 |
| unnamed register slice (register offset 0x1010, 8 bytes) | O6 INT_ADD input[0] | V28 | unnamed register slice (register offset 0x1010, 8 bytes) |
| unnamed register slice (register offset 0x1010, 8 bytes) | O7 LOAD input[1] | V6 | u_60186b10:8 |
| unnamed register slice (register offset 0x1018, 8 bytes) | O8 INT_ADD input[0] | V29 | unnamed register slice (register offset 0x1018, 8 bytes) |
| unnamed register slice (register offset 0x1018, 8 bytes) | O9 LOAD input[1] | V8 | u_60186b20:8 |
| unnamed register slice (register offset 0x1020, 8 bytes) | O10 INT_ADD input[0] | V30 | unnamed register slice (register offset 0x1020, 8 bytes) |
| unnamed register slice (register offset 0x1020, 8 bytes) | O11 LOAD input[1] | V10 | u_60186b30:8 |
| unnamed register slice (register offset 0x1028, 8 bytes) | O12 INT_ADD input[0] | V31 | unnamed register slice (register offset 0x1028, 8 bytes) |
| unnamed register slice (register offset 0x1028, 8 bytes) | O13 LOAD input[1] | V12 | u_60186b40:8 |
| unnamed register slice (register offset 0x1028, 8 bytes) | O14 COPY input[0] | V13 | u_60186b48:4 |
| unnamed register slice (register offset 0x1030, 8 bytes) | O15 INT_ADD input[0] | V32 | unnamed register slice (register offset 0x1030, 8 bytes) |
| unnamed register slice (register offset 0x1030, 8 bytes) | O16 LOAD input[1] | V15 | u_60186b50:8 |
| unnamed register slice (register offset 0x1038, 8 bytes) | O17 INT_ADD input[0] | V33 | unnamed register slice (register offset 0x1038, 8 bytes) |
| unnamed register slice (register offset 0x1038, 8 bytes) | O18 LOAD input[1] | V17 | u_60186b60:8 |
| unnamed register slice (register offset 0x1040, 8 bytes) | O19 INT_ADD input[0] | V34 | unnamed register slice (register offset 0x1040, 8 bytes) |
| unnamed register slice (register offset 0x1040, 8 bytes) | O20 LOAD input[1] | V19 | u_60186b70:8 |
| unnamed register slice (register offset 0x1048, 8 bytes) | O21 INT_ADD input[0] | V35 | unnamed register slice (register offset 0x1048, 8 bytes) |
| unnamed register slice (register offset 0x1048, 8 bytes) | O22 LOAD input[1] | V21 | u_60186b80:8 |
| unnamed register slice (register offset 0x1048, 8 bytes) | O23 COPY input[0] | V22 | u_60186b88:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| unnamed register slice (register offset 0x1000, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1000, 80 bytes) | must read | 80 adjacent byte-level facts |
| unnamed register slice (register offset 0x1008, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1010, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1018, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1020, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1028, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1030, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1038, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1040, 8 bytes) | must read | Exact tracked range |
| unnamed register slice (register offset 0x1048, 8 bytes) | must read | Exact tracked range |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O5 | LOAD | V4 | V5 | 4 | M1 | no |
| M3 | O7 | LOAD | V6 | V7 | 4 | M2 | no |
| M4 | O9 | LOAD | V8 | V9 | 4 | M3 | no |
| M5 | O11 | LOAD | V10 | V11 | 4 | M4 | no |
| M6 | O13 | LOAD | V12 | V13 | 4 | M5 | no |
| M7 | O16 | LOAD | V15 | V16 | 4 | M6 | no |
| M8 | O18 | LOAD | V17 | V18 | 4 | M7 | no |
| M9 | O20 | LOAD | V19 | V20 | 4 | M8 | no |
| M10 | O22 | LOAD | V21 | V22 | 4 | M9 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: l7_repeated_load_reader_000000 / V2 SSA output / u_60000108:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["l7_repeated_load_reader_000000 / V1 SSA output<br/>u_60000100:8<br/>def O1"])
F0_V2(("l7_repeated_load_reader_000000 / V2 SSA output<br/>u_60000108:4<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V24(["l7_repeated_load_reader_000000 / V24 local entry<br/>register:0x1000:8"])
class F0_V24 entryPoint;
F0_V25(["l7_repeated_load_reader_000000 / V25 constant<br/>0x20:8<br/>0x20"])
class F0_V25 constantValue;
F0_V26(["l7_repeated_load_reader_000000 / V26 constant<br/>0x1:8<br/>0x1"])
class F0_V26 constantValue;
F0_O1["l7_repeated_load_reader_000000 / O1 INT_ADD<br/>ram:0x60000000<br/>writes u_60000100:8<br/>inputs register:0x1000:8, 0x20:8"]
F0_O2["l7_repeated_load_reader_000000 / O2 LOAD<br/>ram:0x60000000<br/>writes u_60000108:4<br/>inputs 0x1:8, u_60000100:8"]
class F0_O2 loadStoreOperation;
F0_O2 -->|address / must| F0_V1
F0_O1 -->|value / def-use / must| F0_V24
F0_O1 -->|value / def-use / must| F0_V25
F0_O2 -->|value / def-use / must| F0_V26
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

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("l7_repeated_load_reader_000000 / V2 SSA output<br/>u_60000108:4<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V3(["l7_repeated_load_reader_000000 / V3 SSA output<br/>u_60004000:4<br/>def O3"])
F0_O3["l7_repeated_load_reader_000000 / O3 COPY<br/>ram:0x60000000<br/>writes u_60004000:4<br/>inputs u_60000108:4"]
F0_V2 -->|value / def-use / must| F0_O3
F0_O3 -->|value / def-use / must| F0_V3
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: l7_repeated_load_reader_050000 / V13 SSA output / u_600c3658:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V12(["l7_repeated_load_reader_050000 / V12 SSA output<br/>u_600c3650:8<br/>def O12"])
F1_V13(("l7_repeated_load_reader_050000 / V13 SSA output<br/>u_600c3658:4<br/>def O13<br/>[TRAVERSAL ORIGIN]"))
class F1_V13 traversalOrigin;
F1_V25(["l7_repeated_load_reader_050000 / V25 constant<br/>0x20:8<br/>0x20"])
class F1_V25 constantValue;
F1_V26(["l7_repeated_load_reader_050000 / V26 constant<br/>0x1:8<br/>0x1"])
class F1_V26 constantValue;
F1_V31(["l7_repeated_load_reader_050000 / V31 local entry<br/>register:0x1028:8"])
class F1_V31 entryPoint;
F1_O12["l7_repeated_load_reader_050000 / O12 INT_ADD<br/>ram:0x600c3500<br/>writes u_600c3650:8<br/>inputs register:0x1028:8, 0x20:8"]
F1_O13["l7_repeated_load_reader_050000 / O13 LOAD<br/>ram:0x600c3500<br/>writes u_600c3658:4<br/>inputs 0x1:8, u_600c3650:8"]
class F1_O13 loadStoreOperation;
F1_O13 -->|address / must| F1_V12
F1_O12 -->|value / def-use / must| F1_V25
F1_O13 -->|value / def-use / must| F1_V26
F1_O12 -->|value / def-use / must| F1_V31
F1_V12 -->|value / def-use / must| F1_O12
F1_V13 -->|value / def-use / must| F1_O13
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V13_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V13_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V13(("l7_repeated_load_reader_050000 / V13 SSA output<br/>u_600c3658:4<br/>def O13<br/>[TRAVERSAL ORIGIN]"))
class F1_V13 traversalOrigin;
F1_V14(["l7_repeated_load_reader_050000 / V14 SSA output<br/>u_600c7514:4<br/>def O14"])
F1_O14["l7_repeated_load_reader_050000 / O14 COPY<br/>ram:0x600c3500<br/>writes u_600c7514:4<br/>inputs u_600c3658:4"]
F1_V13 -->|value / def-use / must| F1_O14
F1_O14 -->|value / def-use / must| F1_V14
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 3: l7_repeated_load_reader_099999 / V22 SSA output / u_60186b88:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V21(["l7_repeated_load_reader_099999 / V21 SSA output<br/>u_60186b80:8<br/>def O21"])
F2_V22(("l7_repeated_load_reader_099999 / V22 SSA output<br/>u_60186b88:4<br/>def O22<br/>[TRAVERSAL ORIGIN]"))
class F2_V22 traversalOrigin;
F2_V25(["l7_repeated_load_reader_099999 / V25 constant<br/>0x20:8<br/>0x20"])
class F2_V25 constantValue;
F2_V26(["l7_repeated_load_reader_099999 / V26 constant<br/>0x1:8<br/>0x1"])
class F2_V26 constantValue;
F2_V35(["l7_repeated_load_reader_099999 / V35 local entry<br/>register:0x1048:8"])
class F2_V35 entryPoint;
F2_O21["l7_repeated_load_reader_099999 / O21 INT_ADD<br/>ram:0x601869f0<br/>writes u_60186b80:8<br/>inputs register:0x1048:8, 0x20:8"]
F2_O22["l7_repeated_load_reader_099999 / O22 LOAD<br/>ram:0x601869f0<br/>writes u_60186b88:4<br/>inputs 0x1:8, u_60186b80:8"]
class F2_O22 loadStoreOperation;
F2_O22 -->|address / must| F2_V21
F2_O21 -->|value / def-use / must| F2_V25
F2_O22 -->|value / def-use / must| F2_V26
F2_O21 -->|value / def-use / must| F2_V35
F2_V21 -->|value / def-use / must| F2_O21
F2_V22 -->|value / def-use / must| F2_O22
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V22_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V22_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V22(("l7_repeated_load_reader_099999 / V22 SSA output<br/>u_60186b88:4<br/>def O22<br/>[TRAVERSAL ORIGIN]"))
class F2_V22 traversalOrigin;
F2_V23(["l7_repeated_load_reader_099999 / V23 SSA output<br/>u_6018aa14:4<br/>def O23"])
F2_O23["l7_repeated_load_reader_099999 / O23 COPY<br/>ram:0x601869f0<br/>writes u_6018aa14:4<br/>inputs u_60186b88:4"]
F2_V22 -->|value / def-use / must| F2_O23
F2_O23 -->|value / def-use / must| F2_V23
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

