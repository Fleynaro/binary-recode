# Packed-Structure Class-Recovery Report

The analyzer receives only Low P-code and public Global DFG queries. The byte access below remains a two-byte storage unit; recovered members are half-open value-bit intervals from exact transparent read routes, numbered from the least-significant bit. Source names come only from the independent oracle.

## Recovery summary

| Measure | Result |
|---|---:|
| Recovered layout | recovered:family-packed-flags |
| Physical access evidence | 2 |
| Logical bit-field evidence | 6 |
| Transparent value-flow queries | 4 |
| Semantic transitions examined | 42 |
| Byte-layout recovery incomplete | no |
| Packed-field value flow partial | yes |

Packed-field value-flow reasons: `packed_value_flow:unmodeled_dependency_relation`, `packed_value_flow:unresolved_memory_content_range`, `packed_value_flow_incomplete`. Partial traversals retain exact reads and any store routes returned below.

## Independent packed-layout oracle

This declaration documents the fixture's expected layout; it is never parsed by recovery.

```cpp
struct PackedFlags {
    unsigned short enabled : 3;
    unsigned short mode : 7;
    unsigned short generation : 6;
};

struct PackedFlagsOwner {
    unsigned char reserved_prefix[0x20];
    PackedFlags flags; // one 16-bit storage unit
};
```

## Physical storage and recovered logical members

The Low P-code reads and writes the complete 16-bit container at object offset `0x20`. Transparent flow selects three adjacent fields inside that same container: the seven-bit member begins at bit 3 and crosses the byte boundary, while the six-bit generation member occupies the high bits. A write count means a full-width container STORE physically covered the bit interval; the route separately shows whether the selected field was copied or computed.

| Object byte offset | Container bytes | Recovered field | Container bits | Reads | Writes | Oracle member | Result |
|---:|---:|---|---:|---:|---:|---|---|
| 0x20 | 2 bytes | `field_bits_0_3` | `[0,3)` | 1 | 1 | enabled | MATCH |
| 0x20 | 2 bytes | `field_bits_3_10` | `[3,10)` | 1 | 1 | mode | MATCH |
| 0x20 | 2 bytes | `field_bits_10_16` | `[10,16)` | 1 | 1 | generation | MATCH |

## Transparent value-flow routes

Read edges below use only exact payload mappings to establish field boundaries. Solid arrows show exact mappings; dotted arrows show computed, conservative, or unresolved dependencies. Container-write routes explain how updated bits reach the STORE but never turn computed support into an exact copy. P-code operations appear as witnesses.

### Field at object +0x20 bits `[0,3)`

#### Read extraction

Physical access: **2 bytes** from `packed_flags_update`, memory access `O1`. Value-flow origin: `V2`; transitions: 2.

```mermaid
flowchart LR
N0["loaded container / 16 bits"]
N1["V3 / unique:0x60030:2"]
N2["V18 / register:0x0:2"]
N0 -->|exact identity / &#91;0,3&#41; to &#91;0,3&#41; / INT_AND / exact mapping / guard true| N1
N1 -->|exact identity / &#91;0,3&#41; to &#91;0,3&#41; / COPY / exact mapping / guard true| N2
```

#### Container STORE coverage

Physical access: **2 bytes** from `packed_flags_update`, memory access `O2`. Value-flow origin: `V16`; transitions: 4.

```mermaid
flowchart LR
N0["V2 / unique:0x60018:2"]
N1["V14 / unique:0x6003c:2"]
N2["V15 / unique:0x60052:2"]
N3["stored container / 16 bits"]
N0 -->|exact identity / &#91;0,3&#41; to &#91;0,3&#41; / INT_AND / exact mapping / guard true| N1
N1 -->|exact identity / &#91;0,3&#41; to &#91;0,3&#41; / INT_OR / exact mapping / guard true| N2
N2 -->|exact identity / &#91;0,3&#41; to &#91;0,3&#41; / INT_OR / exact mapping / guard true| N3
```

### Field at object +0x20 bits `[3,10)`

#### Read extraction

Physical access: **2 bytes** from `packed_flags_update`, memory access `O1`. Value-flow origin: `V2`; transitions: 2.

```mermaid
flowchart LR
N0["loaded container / 16 bits"]
N1["V4 / unique:0x60032:2"]
N2["V5 / unique:0x60034:2"]
N0 -->|extract or compose / &#91;3,16&#41; to &#91;0,13&#41; / INT_RIGHT / exact mapping / guard true| N1
N1 -->|exact identity / &#91;0,7&#41; to &#91;0,7&#41; / INT_AND / exact mapping / guard true| N2
```

#### Container STORE coverage

Physical access: **2 bytes** from `packed_flags_update`, memory access `O2`. Value-flow origin: `V16`; transitions: 9.

```mermaid
flowchart LR
N0["V2 / unique:0x60018:2"]
N1["V4 / unique:0x60032:2"]
N2["V5 / unique:0x60034:2"]
N3["V6 / unique:0x60036:2"]
N4["V7 / unique:0x60038:2"]
N5["V8 / unique:0x6003a:2"]
N6["V15 / unique:0x60052:2"]
N7["stored container / 16 bits"]
N8["V25 / const:0x1:2"]
N0 -->|extract or compose / &#91;3,10&#41; to &#91;0,7&#41; / INT_RIGHT / exact mapping / guard true| N1
N1 -->|exact identity / &#91;0,7&#41; to &#91;0,7&#41; / INT_AND / exact mapping / guard true| N2
N2 -.->|computed dependency / &#91;0,7&#41; to &#91;0,7&#41; / INT_ADD / conservative support / guard true| N3
N3 -->|exact identity / &#91;0,7&#41; to &#91;0,7&#41; / INT_AND / exact mapping / guard true| N4
N4 -->|extract or compose / &#91;0,7&#41; to &#91;3,10&#41; / INT_LEFT / exact mapping / guard true| N5
N5 -->|exact identity / &#91;3,10&#41; to &#91;3,10&#41; / INT_OR / exact mapping / guard true| N6
N6 -->|exact identity / &#91;3,10&#41; to &#91;3,10&#41; / INT_OR / exact mapping / guard true| N7
N8 -.->|computed dependency / &#91;0,7&#41; to &#91;0,7&#41; / INT_ADD / conservative support / guard true| N3
```

### Field at object +0x20 bits `[10,16)`

#### Read extraction

Physical access: **2 bytes** from `packed_flags_update`, memory access `O1`. Value-flow origin: `V2`; transitions: 2.

```mermaid
flowchart LR
N0["loaded container / 16 bits"]
N1["V9 / unique:0x60040:2"]
N2["V10 / unique:0x60042:2"]
N0 -->|extract or compose / &#91;10,16&#41; to &#91;0,6&#41; / INT_RIGHT / exact mapping / guard true| N1
N1 -->|exact identity / &#91;0,6&#41; to &#91;0,6&#41; / INT_AND / exact mapping / guard true| N2
```

#### Container STORE coverage

Physical access: **2 bytes** from `packed_flags_update`, memory access `O2`. Value-flow origin: `V16`; transitions: 8.

```mermaid
flowchart LR
N0["V2 / unique:0x60018:2"]
N1["V9 / unique:0x60040:2"]
N2["V10 / unique:0x60042:2"]
N3["V11 / unique:0x60044:2"]
N4["V12 / unique:0x60046:2"]
N5["V13 / unique:0x60050:2"]
N6["stored container / 16 bits"]
N7["V25 / const:0x1:2"]
N0 -->|extract or compose / &#91;10,16&#41; to &#91;0,6&#41; / INT_RIGHT / exact mapping / guard true| N1
N1 -->|exact identity / &#91;0,6&#41; to &#91;0,6&#41; / INT_AND / exact mapping / guard true| N2
N2 -.->|computed dependency / &#91;0,6&#41; to &#91;0,6&#41; / INT_ADD / conservative support / guard true| N3
N3 -->|exact identity / &#91;0,6&#41; to &#91;0,6&#41; / INT_AND / exact mapping / guard true| N4
N4 -->|extract or compose / &#91;0,6&#41; to &#91;10,16&#41; / INT_LEFT / exact mapping / guard true| N5
N5 -->|exact identity / &#91;10,16&#41; to &#91;10,16&#41; / INT_OR / exact mapping / guard true| N6
N7 -.->|computed dependency / &#91;0,6&#41; to &#91;0,6&#41; / INT_ADD / conservative support / guard true| N3
```

