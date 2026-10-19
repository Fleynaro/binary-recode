# Global DFG Integration Report: PackedUnalignedOverlapRetainsByteSpans

A little-endian packed wire view retains each unaligned byte span even when a wide read overlaps them. A masked flags use selects bits [2,5), and a second function reads one eight-byte floating view or two four-byte integer lanes under complete mutually exclusive branch contexts.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["fx_packed_read<br/>ram:0x830000"])
CALL_F1(["fx_union_views<br/>ram:0x831000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-e001f374b3a055b44a1001a415015fe95a6efb8cf91bf9b05b50710b78186cce` (epoch 1) pinned to Global DFG target revision 2. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| fx_packed_read | none | no | none |
| fx_union_views | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| fx_packed_read | ram:0x830000 | 1 | 22 | 28 | 0 | 5 | yes |
| fx_union_views | ram:0x831000 | 3 | 15 | 18 | 0 | 3 | yes |

## Query observations

No interprocedural query was required for this report.


## Function fx_packed_read

Entry: ram:0x830000; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_PackedWire {
    unsigned char opcode;       // +0
    unsigned short size_le;     // +1, unaligned
    unsigned char flags;        // +3
    unsigned int payload_bits;  // +4
};
unsigned long long fx_packed_read(fx_PackedWire *p) {
    unsigned char kind = read8((char *)p + 0);
    unsigned short len = read16_unaligned((char *)p + 1);
    unsigned char state = (read8((char *)p + 3) >> 2) & 7;
    unsigned int payload = read32((char *)p + 4);
    unsigned long long raw = read64((char *)p + 0);
    return raw + kind + len + state + payload;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x830000 | 0 | INT_ADD | u_830100:8 | RCX, 0x0:8 |
| ram:0x830000 | 1 | LOAD | u_830108:1 | 0x1:8, u_830100:8 |
| ram:0x830000 | 2 | INT_ADD | u_830110:8 | RCX, 0x1:8 |
| ram:0x830000 | 3 | LOAD | u_830118:2 | 0x1:8, u_830110:8 |
| ram:0x830000 | 4 | INT_ADD | u_830120:8 | RCX, 0x3:8 |
| ram:0x830000 | 5 | LOAD | u_830128:1 | 0x1:8, u_830120:8 |
| ram:0x830000 | 6 | INT_RIGHT | u_830130:1 | u_830128:1, 0x2:1 |
| ram:0x830000 | 7 | INT_AND | u_830138:1 | u_830130:1, 0x7:1 |
| ram:0x830000 | 8 | INT_ADD | u_830140:8 | RCX, 0x4:8 |
| ram:0x830000 | 9 | LOAD | u_830148:4 | 0x1:8, u_830140:8 |
| ram:0x830000 | 10 | INT_ADD | u_830150:8 | RCX, 0x0:8 |
| ram:0x830000 | 11 | LOAD | u_830158:8 | 0x1:8, u_830150:8 |
| ram:0x830000 | 12 | INT_ZEXT | u_830160:4 | u_830108:1 |
| ram:0x830000 | 13 | INT_ZEXT | u_830168:4 | u_830118:2 |
| ram:0x830000 | 14 | INT_ZEXT | u_830170:4 | u_830138:1 |
| ram:0x830000 | 15 | INT_ADD | u_830178:4 | u_830160:4, u_830168:4 |
| ram:0x830000 | 16 | INT_ADD | u_830180:4 | u_830178:4, u_830170:4 |
| ram:0x830000 | 17 | INT_ADD | u_830188:4 | u_830180:4, u_830148:4 |
| ram:0x830000 | 18 | INT_ZEXT | u_830190:8 | u_830188:4 |
| ram:0x830000 | 19 | INT_ADD | u_830198:8 | u_830158:8, u_830190:8 |
| ram:0x830000 | 20 | COPY | RAX | u_830198:8 |
| ram:0x830000 | 21 | RETURN | — | RAX |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x830000 … ram:0x830000\nops=22"]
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
F0_V22["V22 local entry\nRCX"]
class F0_V22 entryPoint;
F0_V23["V23 constant\n0x0:8\n0x0"]
class F0_V23 constantValue;
F0_V24["V24 constant\n0x1:8\n0x1"]
class F0_V24 constantValue;
F0_V25["V25 constant\n0x3:8\n0x3"]
class F0_V25 constantValue;
F0_V26["V26 constant\n0x2:1\n0x2"]
class F0_V26 constantValue;
F0_V27["V27 constant\n0x7:1\n0x7"]
class F0_V27 constantValue;
F0_V28["V28 constant\n0x4:8\n0x4"]
class F0_V28 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_ADD\nB1"]
F0_O4["O4 LOAD\nB1"]
class F0_O4 loadStoreOperation;
F0_O5["O5 INT_ADD\nB1"]
F0_O6["O6 LOAD\nB1"]
class F0_O6 loadStoreOperation;
F0_O7["O7 INT_RIGHT\nB1"]
F0_O8["O8 INT_AND\nB1"]
F0_O9["O9 INT_ADD\nB1"]
F0_O10["O10 LOAD\nB1"]
class F0_O10 loadStoreOperation;
F0_O11["O11 INT_ADD\nB1"]
F0_O12["O12 LOAD\nB1"]
class F0_O12 loadStoreOperation;
F0_O13["O13 INT_ZEXT\nB1"]
F0_O14["O14 INT_ZEXT\nB1"]
F0_O15["O15 INT_ZEXT\nB1"]
F0_O16["O16 INT_ADD\nB1"]
F0_O17["O17 INT_ADD\nB1"]
F0_O18["O18 INT_ADD\nB1"]
F0_O19["O19 INT_ZEXT\nB1"]
F0_O20["O20 INT_ADD\nB1"]
F0_O21["O21 COPY\nB1"]
F0_O22["O22 RETURN\nB1"]
F0_V22 -->|input 0| F0_O1
F0_V23 -->|input 1| F0_O1
F0_V24 -->|input 0| F0_O2
F0_O1 -->|writes u_830100:8 / input 1| F0_O2
F0_V22 -->|input 0| F0_O3
F0_V24 -->|input 1| F0_O3
F0_V24 -->|input 0| F0_O4
F0_O3 -->|writes u_830110:8 / input 1| F0_O4
F0_V22 -->|input 0| F0_O5
F0_V25 -->|input 1| F0_O5
F0_V24 -->|input 0| F0_O6
F0_O5 -->|writes u_830120:8 / input 1| F0_O6
F0_O6 -->|writes u_830128:1 / input 0| F0_O7
F0_V26 -->|input 1| F0_O7
F0_O7 -->|writes u_830130:1 / input 0| F0_O8
F0_V27 -->|input 1| F0_O8
F0_V22 -->|input 0| F0_O9
F0_V28 -->|input 1| F0_O9
F0_V24 -->|input 0| F0_O10
F0_O9 -->|writes u_830140:8 / input 1| F0_O10
F0_V22 -->|input 0| F0_O11
F0_V23 -->|input 1| F0_O11
F0_V24 -->|input 0| F0_O12
F0_O11 -->|writes u_830150:8 / input 1| F0_O12
F0_O2 -->|writes u_830108:1 / input 0| F0_O13
F0_O4 -->|writes u_830118:2 / input 0| F0_O14
F0_O8 -->|writes u_830138:1 / input 0| F0_O15
F0_O13 -->|writes u_830160:4 / input 0| F0_O16
F0_O14 -->|writes u_830168:4 / input 1| F0_O16
F0_O16 -->|writes u_830178:4 / input 0| F0_O17
F0_O15 -->|writes u_830170:4 / input 1| F0_O17
F0_O17 -->|writes u_830180:4 / input 0| F0_O18
F0_O10 -->|writes u_830148:4 / input 1| F0_O18
F0_O18 -->|writes u_830188:4 / input 0| F0_O19
F0_O12 -->|writes u_830158:8 / input 0| F0_O20
F0_O19 -->|writes u_830190:8 / input 1| F0_O20
F0_O20 -->|writes u_830198:8 / input 0| F0_O21
F0_O21 -->|writes RAX / input 0| F0_O22
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x830000 + 0 | INT_ADD | V22, V23 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x830000 + 1 | LOAD | V24, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x830000 + 2 | INT_ADD | V22, V24 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x830000 + 3 | LOAD | V24, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x830000 + 4 | INT_ADD | V22, V25 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x830000 + 5 | LOAD | V24, V5 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x830000 + 6 | INT_RIGHT | V6, V26 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x830000 + 7 | INT_AND | V7, V27 | V8 | true | exact under CFG |
| O9 | B1 | ram:0x830000 + 8 | INT_ADD | V22, V28 | V9 | true | exact under CFG |
| O10 | B1 | ram:0x830000 + 9 | LOAD | V24, V9 | V10 | true | exact under CFG |
| O11 | B1 | ram:0x830000 + 10 | INT_ADD | V22, V23 | V11 | true | exact under CFG |
| O12 | B1 | ram:0x830000 + 11 | LOAD | V24, V11 | V12 | true | exact under CFG |
| O13 | B1 | ram:0x830000 + 12 | INT_ZEXT | V2 | V13 | true | exact under CFG |
| O14 | B1 | ram:0x830000 + 13 | INT_ZEXT | V4 | V14 | true | exact under CFG |
| O15 | B1 | ram:0x830000 + 14 | INT_ZEXT | V8 | V15 | true | exact under CFG |
| O16 | B1 | ram:0x830000 + 15 | INT_ADD | V13, V14 | V16 | true | exact under CFG |
| O17 | B1 | ram:0x830000 + 16 | INT_ADD | V16, V15 | V17 | true | exact under CFG |
| O18 | B1 | ram:0x830000 + 17 | INT_ADD | V17, V10 | V18 | true | exact under CFG |
| O19 | B1 | ram:0x830000 + 18 | INT_ZEXT | V18 | V19 | true | exact under CFG |
| O20 | B1 | ram:0x830000 + 19 | INT_ADD | V12, V19 | V20 | true | exact under CFG |
| O21 | B1 | ram:0x830000 + 20 | COPY | V20 | V21 | true | exact under CFG |
| O22 | B1 | ram:0x830000 + 21 | RETURN | V21 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_830100:8 | O1 | — |  | yes |
| V2 | SSA output | u_830108:1 | O2 | — |  | yes |
| V3 | SSA output | u_830110:8 | O3 | — |  | yes |
| V4 | SSA output | u_830118:2 | O4 | — |  | yes |
| V5 | SSA output | u_830120:8 | O5 | — |  | yes |
| V6 | SSA output | u_830128:1 | O6 | — |  | yes |
| V7 | SSA output | u_830130:1 | O7 | — |  | yes |
| V8 | SSA output | u_830138:1 | O8 | — |  | yes |
| V9 | SSA output | u_830140:8 | O9 | — |  | yes |
| V10 | SSA output | u_830148:4 | O10 | — |  | yes |
| V11 | SSA output | u_830150:8 | O11 | — |  | yes |
| V12 | SSA output | u_830158:8 | O12 | — |  | yes |
| V13 | SSA output | u_830160:4 | O13 | — |  | yes |
| V14 | SSA output | u_830168:4 | O14 | — |  | yes |
| V15 | SSA output | u_830170:4 | O15 | — |  | yes |
| V16 | SSA output | u_830178:4 | O16 | — |  | yes |
| V17 | SSA output | u_830180:4 | O17 | — |  | yes |
| V18 | SSA output | u_830188:4 | O18 | — |  | yes |
| V19 | SSA output | u_830190:8 | O19 | — |  | yes |
| V20 | SSA output | u_830198:8 | O20 | — |  | yes |
| V21 | SSA output | RAX | O21 | — |  | yes |
| V22 | local entry | RCX | — | — |  | yes |
| V23 | constant | 0x0:8 | — | 0x0 |  | yes |
| V24 | constant | 0x1:8 | — | 0x1 |  | yes |
| V25 | constant | 0x3:8 | — | 0x3 |  | yes |
| V26 | constant | 0x2:1 | — | 0x2 |  | yes |
| V27 | constant | 0x7:1 | — | 0x7 |  | yes |
| V28 | constant | 0x4:8 | — | 0x4 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V22 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_830100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V22 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 LOAD input[1] | V3 | u_830110:8 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_ADD input[0] | V22 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O6 LOAD input[1] | V5 | u_830120:8 |
| RCX (register offset 0x8, 8 bytes) | O7 INT_RIGHT input[0] | V6 | u_830128:1 |
| RCX (register offset 0x8, 8 bytes) | O8 INT_AND input[0] | V7 | u_830130:1 |
| RCX (register offset 0x8, 8 bytes) | O9 INT_ADD input[0] | V22 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 LOAD input[1] | V9 | u_830140:8 |
| RCX (register offset 0x8, 8 bytes) | O11 INT_ADD input[0] | V22 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O12 LOAD input[1] | V11 | u_830150:8 |
| RCX (register offset 0x8, 8 bytes) | O13 INT_ZEXT input[0] | V2 | u_830108:1 |
| RCX (register offset 0x8, 8 bytes) | O14 INT_ZEXT input[0] | V4 | u_830118:2 |
| RCX (register offset 0x8, 8 bytes) | O15 INT_ZEXT input[0] | V8 | u_830138:1 |
| RCX (register offset 0x8, 8 bytes) | O16 INT_ADD input[0] | V13 | u_830160:4 |
| RCX (register offset 0x8, 8 bytes) | O16 INT_ADD input[1] | V14 | u_830168:4 |
| RCX (register offset 0x8, 8 bytes) | O17 INT_ADD input[0] | V16 | u_830178:4 |
| RCX (register offset 0x8, 8 bytes) | O17 INT_ADD input[1] | V15 | u_830170:4 |
| RCX (register offset 0x8, 8 bytes) | O18 INT_ADD input[0] | V17 | u_830180:4 |
| RCX (register offset 0x8, 8 bytes) | O18 INT_ADD input[1] | V10 | u_830148:4 |
| RCX (register offset 0x8, 8 bytes) | O19 INT_ZEXT input[0] | V18 | u_830188:4 |
| RCX (register offset 0x8, 8 bytes) | O20 INT_ADD input[0] | V12 | u_830158:8 |
| RCX (register offset 0x8, 8 bytes) | O20 INT_ADD input[1] | V19 | u_830190:8 |
| RCX (register offset 0x8, 8 bytes) | O21 COPY input[0] | V20 | u_830198:8 |
| RCX (register offset 0x8, 8 bytes) | O22 RETURN input[0] | V21 | RAX (register offset 0x0, 8 bytes) |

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
| M1 | O2 | LOAD | V1 | V2 | 1 | none observed | no |
| M2 | O4 | LOAD | V3 | V4 | 2 | M1 | no |
| M3 | O6 | LOAD | V5 | V6 | 1 | M2 | no |
| M4 | O10 | LOAD | V9 | V10 | 4 | M3 | no |
| M5 | O12 | LOAD | V11 | V12 | 8 | M4 | no |

## Function fx_union_views

Entry: ram:0x831000; local graph revision: 2; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_OverlappedValue { unsigned long long raw; };
unsigned long long fx_union_views(const void *p, bool as_float) {
    if (as_float) {
        double value = read_f64(p);
        return bit_cast<unsigned long long>(value + 0.0);
    } else {
        unsigned int low = read32(p);
        unsigned int high = read32((const char *)p + 4);
        return low + high;
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x831000 | 0 | INT_NOTEQUAL | u_831100:1 | RDX, 0x0:8 |
| ram:0x831000 | 1 | CBRANCH | — | 0x831010:8, u_831100:1 |
| ram:0x831001 | 0 | INT_ADD | u_831108:8 | RCX, 0x0:8 |
| ram:0x831001 | 1 | LOAD | u_831110:4 | 0x1:8, u_831108:8 |
| ram:0x831001 | 2 | INT_ADD | u_831118:8 | RCX, 0x4:8 |
| ram:0x831001 | 3 | LOAD | u_831120:4 | 0x1:8, u_831118:8 |
| ram:0x831001 | 4 | INT_ADD | u_831128:4 | u_831110:4, u_831120:4 |
| ram:0x831001 | 5 | INT_ZEXT | u_831130:8 | u_831128:4 |
| ram:0x831001 | 6 | COPY | RAX | u_831130:8 |
| ram:0x831001 | 7 | RETURN | — | RAX |
| ram:0x831010 | 0 | INT_ADD | u_831138:8 | RCX, 0x0:8 |
| ram:0x831010 | 1 | LOAD | u_831140:8 | 0x1:8, u_831138:8 |
| ram:0x831010 | 2 | FLOAT_ADD | u_831148:8 | u_831140:8, 0x0:8 |
| ram:0x831010 | 3 | COPY | XMM0_Qa | u_831148:8 |
| ram:0x831010 | 4 | RETURN | — | XMM0_Qa |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x831000 … ram:0x831000\nops=2"]
F1_B2["B2\nram:0x831001 … ram:0x831001\nops=8"]
F1_B3["B3\nram:0x831010 … ram:0x831010\nops=5"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 taken / in-slot 0| F1_B3
F1_B1 -->|e3 fallthrough / in-slot 0| F1_B2
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | RDX != 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | RDX == 0x0:8 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V13["V13 local entry\nRDX"]
class F1_V13 entryPoint;
F1_V14["V14 constant\n0x0:8\n0x0"]
class F1_V14 constantValue;
F1_V15["V15 constant\n0x831010:8\n0x831010"]
class F1_V15 constantValue;
F1_V16["V16 local entry\nRCX"]
class F1_V16 entryPoint;
F1_V17["V17 constant\n0x1:8\n0x1"]
class F1_V17 constantValue;
F1_V18["V18 constant\n0x4:8\n0x4"]
class F1_V18 constantValue;
F1_O1["O1 INT_NOTEQUAL\nB1"]
F1_O2["O2 CBRANCH\nB1"]
F1_O3["O3 INT_ADD\nB2"]
F1_O4["O4 LOAD\nB2"]
class F1_O4 loadStoreOperation;
F1_O5["O5 INT_ADD\nB2"]
F1_O6["O6 LOAD\nB2"]
class F1_O6 loadStoreOperation;
F1_O7["O7 INT_ADD\nB2"]
F1_O8["O8 INT_ZEXT\nB2"]
F1_O9["O9 COPY\nB2"]
F1_O10["O10 RETURN\nB2"]
F1_O11["O11 INT_ADD\nB3"]
F1_O12["O12 LOAD\nB3"]
class F1_O12 loadStoreOperation;
F1_O13["O13 FLOAT_ADD\nB3"]
F1_O14["O14 COPY\nB3"]
F1_O15["O15 RETURN\nB3"]
F1_V13 -->|input 0| F1_O1
F1_V14 -->|input 1| F1_O1
F1_V15 -->|input 0| F1_O2
F1_O1 -->|writes u_831100:1 / input 1| F1_O2
F1_V16 -->|input 0| F1_O3
F1_V14 -->|input 1| F1_O3
F1_V17 -->|input 0| F1_O4
F1_O3 -->|writes u_831108:8 / input 1| F1_O4
F1_V16 -->|input 0| F1_O5
F1_V18 -->|input 1| F1_O5
F1_V17 -->|input 0| F1_O6
F1_O5 -->|writes u_831118:8 / input 1| F1_O6
F1_O4 -->|writes u_831110:4 / input 0| F1_O7
F1_O6 -->|writes u_831120:4 / input 1| F1_O7
F1_O7 -->|writes u_831128:4 / input 0| F1_O8
F1_O8 -->|writes u_831130:8 / input 0| F1_O9
F1_O9 -->|writes RAX / input 0| F1_O10
F1_V16 -->|input 0| F1_O11
F1_V14 -->|input 1| F1_O11
F1_V17 -->|input 0| F1_O12
F1_O11 -->|writes u_831138:8 / input 1| F1_O12
F1_O12 -->|writes u_831140:8 / input 0| F1_O13
F1_V14 -->|input 1| F1_O13
F1_O13 -->|writes u_831148:8 / input 0| F1_O14
F1_O14 -->|writes XMM0_Qa / input 0| F1_O15
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x831000 + 0 | INT_NOTEQUAL | V13, V14 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x831000 + 1 | CBRANCH | V15, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x831001 + 0 | INT_ADD | V16, V14 | V2 | (true && RDX == 0x0:8) | exact under CFG |
| O4 | B2 | ram:0x831001 + 1 | LOAD | V17, V2 | V3 | (true && RDX == 0x0:8) | exact under CFG |
| O5 | B2 | ram:0x831001 + 2 | INT_ADD | V16, V18 | V4 | (true && RDX == 0x0:8) | exact under CFG |
| O6 | B2 | ram:0x831001 + 3 | LOAD | V17, V4 | V5 | (true && RDX == 0x0:8) | exact under CFG |
| O7 | B2 | ram:0x831001 + 4 | INT_ADD | V3, V5 | V6 | (true && RDX == 0x0:8) | exact under CFG |
| O8 | B2 | ram:0x831001 + 5 | INT_ZEXT | V6 | V7 | (true && RDX == 0x0:8) | exact under CFG |
| O9 | B2 | ram:0x831001 + 6 | COPY | V7 | V8 | (true && RDX == 0x0:8) | exact under CFG |
| O10 | B2 | ram:0x831001 + 7 | RETURN | V8 | — | (true && RDX == 0x0:8) | exact under CFG |
| O11 | B3 | ram:0x831010 + 0 | INT_ADD | V16, V14 | V9 | (true && RDX != 0x0:8) | exact under CFG |
| O12 | B3 | ram:0x831010 + 1 | LOAD | V17, V9 | V10 | (true && RDX != 0x0:8) | exact under CFG |
| O13 | B3 | ram:0x831010 + 2 | FLOAT_ADD | V10, V14 | V11 | (true && RDX != 0x0:8) | exact under CFG |
| O14 | B3 | ram:0x831010 + 3 | COPY | V11 | V12 | (true && RDX != 0x0:8) | exact under CFG |
| O15 | B3 | ram:0x831010 + 4 | RETURN | V12 | — | (true && RDX != 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_831100:1 | O1 | — |  | yes |
| V2 | SSA output | u_831108:8 | O3 | — |  | yes |
| V3 | SSA output | u_831110:4 | O4 | — |  | yes |
| V4 | SSA output | u_831118:8 | O5 | — |  | yes |
| V5 | SSA output | u_831120:4 | O6 | — |  | yes |
| V6 | SSA output | u_831128:4 | O7 | — |  | yes |
| V7 | SSA output | u_831130:8 | O8 | — |  | yes |
| V8 | SSA output | RAX | O9 | — |  | yes |
| V9 | SSA output | u_831138:8 | O11 | — |  | yes |
| V10 | SSA output | u_831140:8 | O12 | — |  | yes |
| V11 | SSA output | u_831148:8 | O13 | — |  | yes |
| V12 | SSA output | XMM0_Qa | O14 | — |  | yes |
| V13 | local entry | RDX | — | — |  | yes |
| V14 | constant | 0x0:8 | — | 0x0 |  | yes |
| V15 | constant | 0x831010:8 | — | 0x831010 |  | yes |
| V16 | local entry | RCX | — | — |  | yes |
| V17 | constant | 0x1:8 | — | 0x1 |  | yes |
| V18 | constant | 0x4:8 | — | 0x4 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RDX (register offset 0x10, 8 bytes) | O1 INT_NOTEQUAL input[0] | V13 | RDX (register offset 0x10, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O2 CBRANCH input[1] | V1 | u_831100:1 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V16 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 LOAD input[1] | V2 | u_831108:8 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_ADD input[0] | V16 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O6 LOAD input[1] | V4 | u_831118:8 |
| RCX (register offset 0x8, 8 bytes) | O7 INT_ADD input[0] | V3 | u_831110:4 |
| RCX (register offset 0x8, 8 bytes) | O7 INT_ADD input[1] | V5 | u_831120:4 |
| RCX (register offset 0x8, 8 bytes) | O8 INT_ZEXT input[0] | V6 | u_831128:4 |
| RCX (register offset 0x8, 8 bytes) | O9 COPY input[0] | V7 | u_831130:8 |
| RCX (register offset 0x8, 8 bytes) | O10 RETURN input[0] | V8 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O11 INT_ADD input[0] | V16 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O12 LOAD input[1] | V9 | u_831138:8 |
| RCX (register offset 0x8, 8 bytes) | O13 FLOAT_ADD input[0] | V10 | u_831140:8 |
| RCX (register offset 0x8, 8 bytes) | O14 COPY input[0] | V11 | u_831148:8 |
| RCX (register offset 0x8, 8 bytes) | O15 RETURN input[0] | V12 | XMM0_Qa (register offset 0x100, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |
| XMM0 (register offset 0x100, 4 bytes) | proven no | 4 adjacent byte-level facts |
| XMM0_Qa (register offset 0x100, 8 bytes) | proven no | Exact tracked range |
| XMM0_Qa slice at byte +4 (register offset 0x104, 4 bytes) | proven no | 4 adjacent byte-level facts |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O4 | LOAD | V2 | V3 | 4 | none observed | no |
| M2 | O6 | LOAD | V4 | V5 | 4 | M1 | no |
| M3 | O12 | LOAD | V9 | V10 | 8 | M2 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: fx_packed_read / V21 SSA output / RAX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **50**; nodes: **49**; edges: **58**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["fx_packed_read / V1 SSA output<br/>u_830100:8<br/>def O1"])
F0_V2(["fx_packed_read / V2 SSA output<br/>u_830108:1<br/>def O2"])
F0_V3(["fx_packed_read / V3 SSA output<br/>u_830110:8<br/>def O3"])
F0_V4(["fx_packed_read / V4 SSA output<br/>u_830118:2<br/>def O4"])
F0_V5(["fx_packed_read / V5 SSA output<br/>u_830120:8<br/>def O5"])
F0_V6(["fx_packed_read / V6 SSA output<br/>u_830128:1<br/>def O6"])
F0_V7(["fx_packed_read / V7 SSA output<br/>u_830130:1<br/>def O7"])
F0_V8(["fx_packed_read / V8 SSA output<br/>u_830138:1<br/>def O8"])
F0_V9(["fx_packed_read / V9 SSA output<br/>u_830140:8<br/>def O9"])
F0_V10(["fx_packed_read / V10 SSA output<br/>u_830148:4<br/>def O10"])
F0_V11(["fx_packed_read / V11 SSA output<br/>u_830150:8<br/>def O11"])
F0_V12(["fx_packed_read / V12 SSA output<br/>u_830158:8<br/>def O12"])
F0_V13(["fx_packed_read / V13 SSA output<br/>u_830160:4<br/>def O13"])
F0_V14(["fx_packed_read / V14 SSA output<br/>u_830168:4<br/>def O14"])
F0_V15(["fx_packed_read / V15 SSA output<br/>u_830170:4<br/>def O15"])
F0_V16(["fx_packed_read / V16 SSA output<br/>u_830178:4<br/>def O16"])
F0_V17(["fx_packed_read / V17 SSA output<br/>u_830180:4<br/>def O17"])
F0_V18(["fx_packed_read / V18 SSA output<br/>u_830188:4<br/>def O18"])
F0_V19(["fx_packed_read / V19 SSA output<br/>u_830190:8<br/>def O19"])
F0_V20(["fx_packed_read / V20 SSA output<br/>u_830198:8<br/>def O20"])
F0_V21(("fx_packed_read / V21 SSA output<br/>RAX<br/>def O21<br/>[TRAVERSAL ORIGIN]"))
class F0_V21 traversalOrigin;
F0_V22(["fx_packed_read / V22 local entry<br/>RCX"])
class F0_V22 entryPoint;
F0_V23(["fx_packed_read / V23 constant<br/>0x0:8<br/>0x0"])
class F0_V23 constantValue;
F0_V24(["fx_packed_read / V24 constant<br/>0x1:8<br/>0x1"])
class F0_V24 constantValue;
F0_V25(["fx_packed_read / V25 constant<br/>0x3:8<br/>0x3"])
class F0_V25 constantValue;
F0_V26(["fx_packed_read / V26 constant<br/>0x2:1<br/>0x2"])
class F0_V26 constantValue;
F0_V27(["fx_packed_read / V27 constant<br/>0x7:1<br/>0x7"])
class F0_V27 constantValue;
F0_V28(["fx_packed_read / V28 constant<br/>0x4:8<br/>0x4"])
class F0_V28 constantValue;
F0_O1["fx_packed_read / O1 INT_ADD<br/>ram:0x830000<br/>writes u_830100:8<br/>inputs RCX, 0x0:8"]
F0_O2["fx_packed_read / O2 LOAD<br/>ram:0x830000<br/>writes u_830108:1<br/>inputs 0x1:8, u_830100:8"]
class F0_O2 loadStoreOperation;
F0_O3["fx_packed_read / O3 INT_ADD<br/>ram:0x830000<br/>writes u_830110:8<br/>inputs RCX, 0x1:8"]
F0_O4["fx_packed_read / O4 LOAD<br/>ram:0x830000<br/>writes u_830118:2<br/>inputs 0x1:8, u_830110:8"]
class F0_O4 loadStoreOperation;
F0_O5["fx_packed_read / O5 INT_ADD<br/>ram:0x830000<br/>writes u_830120:8<br/>inputs RCX, 0x3:8"]
F0_O6["fx_packed_read / O6 LOAD<br/>ram:0x830000<br/>writes u_830128:1<br/>inputs 0x1:8, u_830120:8"]
class F0_O6 loadStoreOperation;
F0_O7["fx_packed_read / O7 INT_RIGHT<br/>ram:0x830000<br/>writes u_830130:1<br/>inputs u_830128:1, 0x2:1"]
F0_O8["fx_packed_read / O8 INT_AND<br/>ram:0x830000<br/>writes u_830138:1<br/>inputs u_830130:1, 0x7:1"]
F0_O9["fx_packed_read / O9 INT_ADD<br/>ram:0x830000<br/>writes u_830140:8<br/>inputs RCX, 0x4:8"]
F0_O10["fx_packed_read / O10 LOAD<br/>ram:0x830000<br/>writes u_830148:4<br/>inputs 0x1:8, u_830140:8"]
class F0_O10 loadStoreOperation;
F0_O11["fx_packed_read / O11 INT_ADD<br/>ram:0x830000<br/>writes u_830150:8<br/>inputs RCX, 0x0:8"]
F0_O12["fx_packed_read / O12 LOAD<br/>ram:0x830000<br/>writes u_830158:8<br/>inputs 0x1:8, u_830150:8"]
class F0_O12 loadStoreOperation;
F0_O13["fx_packed_read / O13 INT_ZEXT<br/>ram:0x830000<br/>writes u_830160:4<br/>inputs u_830108:1"]
F0_O14["fx_packed_read / O14 INT_ZEXT<br/>ram:0x830000<br/>writes u_830168:4<br/>inputs u_830118:2"]
F0_O15["fx_packed_read / O15 INT_ZEXT<br/>ram:0x830000<br/>writes u_830170:4<br/>inputs u_830138:1"]
F0_O16["fx_packed_read / O16 INT_ADD<br/>ram:0x830000<br/>writes u_830178:4<br/>inputs u_830160:4, u_830168:4"]
F0_O17["fx_packed_read / O17 INT_ADD<br/>ram:0x830000<br/>writes u_830180:4<br/>inputs u_830178:4, u_830170:4"]
F0_O18["fx_packed_read / O18 INT_ADD<br/>ram:0x830000<br/>writes u_830188:4<br/>inputs u_830180:4, u_830148:4"]
F0_O19["fx_packed_read / O19 INT_ZEXT<br/>ram:0x830000<br/>writes u_830190:8<br/>inputs u_830188:4"]
F0_O20["fx_packed_read / O20 INT_ADD<br/>ram:0x830000<br/>writes u_830198:8<br/>inputs u_830158:8, u_830190:8"]
F0_O21["fx_packed_read / O21 COPY<br/>ram:0x830000<br/>writes RAX<br/>inputs u_830198:8"]
F0_O2 -->|address / must| F0_V1
F0_O13 -->|value / def-use / must| F0_V2
F0_O4 -->|address / must| F0_V3
F0_O14 -->|value / def-use / must| F0_V4
F0_O6 -->|address / must| F0_V5
F0_O7 -->|value / def-use / must| F0_V6
F0_O8 -->|value / def-use / must| F0_V7
F0_O15 -->|value / def-use / must| F0_V8
F0_O10 -->|address / must| F0_V9
F0_O18 -->|value / def-use / must| F0_V10
F0_O12 -->|address / must| F0_V11
F0_O20 -->|value / def-use / must| F0_V12
F0_O16 -->|value / def-use / must| F0_V13
F0_O16 -->|value / def-use / must| F0_V14
F0_O17 -->|value / def-use / must| F0_V15
F0_O17 -->|value / def-use / must| F0_V16
F0_O18 -->|value / def-use / must| F0_V17
F0_O19 -->|value / def-use / must| F0_V18
F0_O20 -->|value / def-use / must| F0_V19
F0_O21 -->|value / def-use / must| F0_V20
F0_O1 -->|value / def-use / must| F0_V22
F0_O3 -->|value / def-use / must| F0_V22
F0_O5 -->|value / def-use / must| F0_V22
F0_O9 -->|value / def-use / must| F0_V22
F0_O11 -->|value / def-use / must| F0_V22
F0_O1 -->|value / def-use / must| F0_V23
F0_O11 -->|value / def-use / must| F0_V23
F0_O2 -->|value / def-use / must| F0_V24
F0_O3 -->|value / def-use / must| F0_V24
F0_O4 -->|value / def-use / must| F0_V24
F0_O6 -->|value / def-use / must| F0_V24
F0_O10 -->|value / def-use / must| F0_V24
F0_O12 -->|value / def-use / must| F0_V24
F0_O5 -->|value / def-use / must| F0_V25
F0_O7 -->|value / def-use / must| F0_V26
F0_O8 -->|value / def-use / must| F0_V27
F0_O9 -->|value / def-use / must| F0_V28
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
F0_V3 -->|value / def-use / must| F0_O3
F0_V4 -->|value / def-use / must| F0_O4
F0_V5 -->|value / def-use / must| F0_O5
F0_V6 -->|value / def-use / must| F0_O6
F0_V7 -->|value / def-use / must| F0_O7
F0_V8 -->|value / def-use / must| F0_O8
F0_V9 -->|value / def-use / must| F0_O9
F0_V10 -->|value / def-use / must| F0_O10
F0_V11 -->|value / def-use / must| F0_O11
F0_V12 -->|value / def-use / must| F0_O12
F0_V13 -->|value / def-use / must| F0_O13
F0_V14 -->|value / def-use / must| F0_O14
F0_V15 -->|value / def-use / must| F0_O15
F0_V16 -->|value / def-use / must| F0_O16
F0_V17 -->|value / def-use / must| F0_O17
F0_V18 -->|value / def-use / must| F0_O18
F0_V19 -->|value / def-use / must| F0_O19
F0_V20 -->|value / def-use / must| F0_O20
F0_V21 -->|value / def-use / must| F0_O21
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V21_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V21_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **2**; nodes: **2**; edges: **1**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V21(("fx_packed_read / V21 SSA output<br/>RAX<br/>def O21<br/>[TRAVERSAL ORIGIN]"))
class F0_V21 traversalOrigin;
F0_O22["fx_packed_read / O22 RETURN<br/>ram:0x830000<br/>inputs RAX"]
F0_V21 -->|value / def-use / must| F0_O22
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: fx_packed_read / V6 / u_830128:1 / selected bits [0,8)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N0(["fx_packed_read / V6 SSA output<br/>u_830128:1<br/>def O6<br/>selected bits [0,8&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_FRONTIER0(["External or unresolved source frontier"])
VF0_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: fx_packed_read / V6 SSA output<br/>u_830128:1<br/>def O6<br/>selected bits: [0,8&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,8&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by fx_packed_read / O6 LOAD<br/>ram:0x830000<br/>writes u_830128:1<br/>inputs 0x1:8, u_830120:8| VF0_B_FRONTIER0
VF0_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF0_B_STOP0
class VF0_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_B_FRONTIER0 flowFrontier;
class VF0_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **9**; transitions: **8**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N4(["fx_packed_read / V15 SSA output<br/>u_830170:4<br/>def O15<br/>selected bits [0,3&#41;"])
VF0_F_N5(["fx_packed_read / V17 SSA output<br/>u_830180:4<br/>def O17<br/>selected bits [0,32&#41;"])
VF0_F_N6(["fx_packed_read / V18 SSA output<br/>u_830188:4<br/>def O18<br/>selected bits [0,32&#41;"])
VF0_F_N7(["fx_packed_read / V19 SSA output<br/>u_830190:8<br/>def O19<br/>selected bits [0,32&#41;"])
VF0_F_N8(["fx_packed_read / V20 SSA output<br/>u_830198:8<br/>def O20<br/>selected bits [0,64&#41;"])
VF0_F_N9(["fx_packed_read / V21 SSA output<br/>RAX<br/>def O21<br/>selected bits [0,64&#41;"])
VF0_F_N1(["fx_packed_read / V6 SSA output<br/>u_830128:1<br/>def O6<br/>selected bits [2,8&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_F_N3(["fx_packed_read / V7 SSA output<br/>u_830130:1<br/>def O7<br/>selected bits [0,3&#41;"])
VF0_F_N0(["fx_packed_read / V7 SSA output<br/>u_830130:1<br/>def O7<br/>selected bits [0,6&#41;"])
VF0_F_N2(["fx_packed_read / V8 SSA output<br/>u_830138:1<br/>def O8<br/>selected bits [0,3&#41;"])
VF0_F_N1 -->|extract/compose / source bits &#91;2,8&#41; to destination bits &#91;0,6&#41; / INT_RIGHT / role payload / INT_RIGHT selects the source bit positions / witnessed by fx_packed_read / O7 INT_RIGHT<br/>ram:0x830000<br/>writes u_830130:1<br/>inputs u_830128:1, 0x2:1| VF0_F_N0
VF0_F_N3 -->|exact identity / source bits &#91;0,3&#41; to destination bits &#91;0,3&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by fx_packed_read / O8 INT_AND<br/>ram:0x830000<br/>writes u_830138:1<br/>inputs u_830130:1, 0x7:1| VF0_F_N2
VF0_F_N2 -->|exact identity / source bits &#91;0,3&#41; to destination bits &#91;0,3&#41; / INT_ZEXT / role payload / INT_ZEXT preserves low bits / witnessed by fx_packed_read / O15 INT_ZEXT<br/>ram:0x830000<br/>writes u_830170:4<br/>inputs u_830138:1| VF0_F_N4
VF0_F_N4 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,3&#41; to destination bits &#91;0,32&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by fx_packed_read / O17 INT_ADD<br/>ram:0x830000<br/>writes u_830180:4<br/>inputs u_830178:4, u_830170:4| VF0_F_N5
VF0_F_N5 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by fx_packed_read / O18 INT_ADD<br/>ram:0x830000<br/>writes u_830188:4<br/>inputs u_830180:4, u_830148:4| VF0_F_N6
VF0_F_N6 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ZEXT / role payload / INT_ZEXT preserves low bits / witnessed by fx_packed_read / O19 INT_ZEXT<br/>ram:0x830000<br/>writes u_830190:8<br/>inputs u_830188:4| VF0_F_N7
VF0_F_N7 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by fx_packed_read / O20 INT_ADD<br/>ram:0x830000<br/>writes u_830198:8<br/>inputs u_830158:8, u_830190:8| VF0_F_N8
VF0_F_N8 -->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / witnessed by fx_packed_read / O21 COPY<br/>ram:0x830000<br/>writes RAX<br/>inputs u_830198:8| VF0_F_N9
class VF0_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 2: fx_packed_read / V8 / u_830138:1 / selected bits [0,3)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **3**; transitions: **3**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N1(["fx_packed_read / V6 SSA output<br/>u_830128:1<br/>def O6<br/>selected bits [2,5&#41;"])
VF1_B_N0(["fx_packed_read / V7 SSA output<br/>u_830130:1<br/>def O7<br/>selected bits [0,3&#41;"])
VF1_B_N2(["fx_packed_read / V8 SSA output<br/>u_830138:1<br/>def O8<br/>selected bits [0,3&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_B_FRONTIER2(["External or unresolved source frontier"])
VF1_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: fx_packed_read / V8 SSA output<br/>u_830138:1<br/>def O8<br/>selected bits: [0,3&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF1_B_N0 -->|extract/compose / source bits &#91;2,5&#41; to destination bits &#91;0,3&#41; / INT_RIGHT / role payload / INT_RIGHT selects the source bit positions / witnessed by fx_packed_read / O7 INT_RIGHT<br/>ram:0x830000<br/>writes u_830130:1<br/>inputs u_830128:1, 0x2:1| VF1_B_N1
VF1_B_N2 -->|exact identity / source bits &#91;0,3&#41; to destination bits &#91;0,3&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by fx_packed_read / O8 INT_AND<br/>ram:0x830000<br/>writes u_830138:1<br/>inputs u_830130:1, 0x7:1| VF1_B_N0
VF1_B_N1 -.->|unresolved dependency / source bits none to destination bits &#91;2,5&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by fx_packed_read / O6 LOAD<br/>ram:0x830000<br/>writes u_830128:1<br/>inputs 0x1:8, u_830120:8| VF1_B_FRONTIER2
VF1_B_N2 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF1_B_STOP0
class VF1_B_N2 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_B_FRONTIER2 flowFrontier;
class VF1_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **7**; transitions: **6**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N0(["fx_packed_read / V15 SSA output<br/>u_830170:4<br/>def O15<br/>selected bits [0,3&#41;"])
VF1_F_N2(["fx_packed_read / V17 SSA output<br/>u_830180:4<br/>def O17<br/>selected bits [0,32&#41;"])
VF1_F_N3(["fx_packed_read / V18 SSA output<br/>u_830188:4<br/>def O18<br/>selected bits [0,32&#41;"])
VF1_F_N4(["fx_packed_read / V19 SSA output<br/>u_830190:8<br/>def O19<br/>selected bits [0,32&#41;"])
VF1_F_N5(["fx_packed_read / V20 SSA output<br/>u_830198:8<br/>def O20<br/>selected bits [0,64&#41;"])
VF1_F_N6(["fx_packed_read / V21 SSA output<br/>RAX<br/>def O21<br/>selected bits [0,64&#41;"])
VF1_F_N1(["fx_packed_read / V8 SSA output<br/>u_830138:1<br/>def O8<br/>selected bits [0,3&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_F_N1 -->|exact identity / source bits &#91;0,3&#41; to destination bits &#91;0,3&#41; / INT_ZEXT / role payload / INT_ZEXT preserves low bits / witnessed by fx_packed_read / O15 INT_ZEXT<br/>ram:0x830000<br/>writes u_830170:4<br/>inputs u_830138:1| VF1_F_N0
VF1_F_N0 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,3&#41; to destination bits &#91;0,32&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by fx_packed_read / O17 INT_ADD<br/>ram:0x830000<br/>writes u_830180:4<br/>inputs u_830178:4, u_830170:4| VF1_F_N2
VF1_F_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by fx_packed_read / O18 INT_ADD<br/>ram:0x830000<br/>writes u_830188:4<br/>inputs u_830180:4, u_830148:4| VF1_F_N3
VF1_F_N3 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ZEXT / role payload / INT_ZEXT preserves low bits / witnessed by fx_packed_read / O19 INT_ZEXT<br/>ram:0x830000<br/>writes u_830190:8<br/>inputs u_830188:4| VF1_F_N4
VF1_F_N4 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by fx_packed_read / O20 INT_ADD<br/>ram:0x830000<br/>writes u_830198:8<br/>inputs u_830158:8, u_830190:8| VF1_F_N5
VF1_F_N5 -->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / witnessed by fx_packed_read / O21 COPY<br/>ram:0x830000<br/>writes RAX<br/>inputs u_830198:8| VF1_F_N6
class VF1_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 3: fx_union_views / V10 / u_831140:8 / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_B_N0(["fx_union_views / V10 SSA output<br/>u_831140:8<br/>def O12<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_B_FRONTIER0(["External or unresolved source frontier"])
VF2_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: fx_union_views / V10 SSA output<br/>u_831140:8<br/>def O12<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF2_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by fx_union_views / O12 LOAD<br/>ram:0x831010<br/>writes u_831140:8<br/>inputs 0x1:8, u_831138:8| VF2_B_FRONTIER0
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
VF2_F_N1(["fx_union_views / V10 SSA output<br/>u_831140:8<br/>def O12<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_F_N0(["fx_union_views / V11 SSA output<br/>u_831148:8<br/>def O13<br/>selected bits [0,64&#41;"])
VF2_F_N2(["fx_union_views / V12 SSA output<br/>XMM0_Qa<br/>def O14<br/>selected bits [0,64&#41;"])
VF2_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / FLOAT_ADD / role payload / FLOAT_ADD computes result bits from the selected input / conservative support / guard &#40;true &amp;&amp; register:16:8 != 0x0:8&#41; / witnessed by fx_union_views / O13 FLOAT_ADD<br/>ram:0x831010<br/>writes u_831148:8<br/>inputs u_831140:8, 0x0:8| VF2_F_N0
VF2_F_N0 -->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / guard &#40;true &amp;&amp; register:16:8 != 0x0:8&#41; / witnessed by fx_union_views / O14 COPY<br/>ram:0x831010<br/>writes XMM0_Qa<br/>inputs u_831148:8| VF2_F_N2
class VF2_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 4: fx_union_views / V3 / u_831110:4 / selected bits [0,32)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF3_B_N0(["fx_union_views / V3 SSA output<br/>u_831110:4<br/>def O4<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF3_B_FRONTIER0(["External or unresolved source frontier"])
VF3_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: fx_union_views / V3 SSA output<br/>u_831110:4<br/>def O4<br/>selected bits: [0,32&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF3_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,32&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by fx_union_views / O4 LOAD<br/>ram:0x831001<br/>writes u_831110:4<br/>inputs 0x1:8, u_831108:8| VF3_B_FRONTIER0
VF3_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF3_B_STOP0
class VF3_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF3_B_FRONTIER0 flowFrontier;
class VF3_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **4**; transitions: **3**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF3_F_N1(["fx_union_views / V3 SSA output<br/>u_831110:4<br/>def O4<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF3_F_N0(["fx_union_views / V6 SSA output<br/>u_831128:4<br/>def O7<br/>selected bits [0,32&#41;"])
VF3_F_N2(["fx_union_views / V7 SSA output<br/>u_831130:8<br/>def O8<br/>selected bits [0,32&#41;"])
VF3_F_N3(["fx_union_views / V8 SSA output<br/>RAX<br/>def O9<br/>selected bits [0,32&#41;"])
VF3_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / guard &#40;true &amp;&amp; register:16:8 == 0x0:8&#41; / witnessed by fx_union_views / O7 INT_ADD<br/>ram:0x831001<br/>writes u_831128:4<br/>inputs u_831110:4, u_831120:4| VF3_F_N0
VF3_F_N0 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ZEXT / role payload / INT_ZEXT preserves low bits / guard &#40;true &amp;&amp; register:16:8 == 0x0:8&#41; / witnessed by fx_union_views / O8 INT_ZEXT<br/>ram:0x831001<br/>writes u_831130:8<br/>inputs u_831128:4| VF3_F_N2
VF3_F_N2 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / COPY / role payload / COPY / guard &#40;true &amp;&amp; register:16:8 == 0x0:8&#41; / witnessed by fx_union_views / O9 COPY<br/>ram:0x831001<br/>writes RAX<br/>inputs u_831130:8| VF3_F_N3
class VF3_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 5: fx_union_views / V5 / u_831120:4 / selected bits [0,32)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF4_B_N0(["fx_union_views / V5 SSA output<br/>u_831120:4<br/>def O6<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF4_B_FRONTIER0(["External or unresolved source frontier"])
VF4_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: fx_union_views / V5 SSA output<br/>u_831120:4<br/>def O6<br/>selected bits: [0,32&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF4_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,32&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by fx_union_views / O6 LOAD<br/>ram:0x831001<br/>writes u_831120:4<br/>inputs 0x1:8, u_831118:8| VF4_B_FRONTIER0
VF4_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF4_B_STOP0
class VF4_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF4_B_FRONTIER0 flowFrontier;
class VF4_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **4**; transitions: **3**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF4_F_N1(["fx_union_views / V5 SSA output<br/>u_831120:4<br/>def O6<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF4_F_N0(["fx_union_views / V6 SSA output<br/>u_831128:4<br/>def O7<br/>selected bits [0,32&#41;"])
VF4_F_N2(["fx_union_views / V7 SSA output<br/>u_831130:8<br/>def O8<br/>selected bits [0,32&#41;"])
VF4_F_N3(["fx_union_views / V8 SSA output<br/>RAX<br/>def O9<br/>selected bits [0,32&#41;"])
VF4_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / guard &#40;true &amp;&amp; register:16:8 == 0x0:8&#41; / witnessed by fx_union_views / O7 INT_ADD<br/>ram:0x831001<br/>writes u_831128:4<br/>inputs u_831110:4, u_831120:4| VF4_F_N0
VF4_F_N0 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ZEXT / role payload / INT_ZEXT preserves low bits / guard &#40;true &amp;&amp; register:16:8 == 0x0:8&#41; / witnessed by fx_union_views / O8 INT_ZEXT<br/>ram:0x831001<br/>writes u_831130:8<br/>inputs u_831128:4| VF4_F_N2
VF4_F_N2 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / COPY / role payload / COPY / guard &#40;true &amp;&amp; register:16:8 == 0x0:8&#41; / witnessed by fx_union_views / O9 COPY<br/>ram:0x831001<br/>writes RAX<br/>inputs u_831130:8| VF4_F_N3
class VF4_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

