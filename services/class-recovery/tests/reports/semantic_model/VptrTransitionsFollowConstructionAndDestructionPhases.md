# VptrTransitionsFollowConstructionAndDestructionPhases

The same object address receives base and derived vptr stores, dispatches the derived and base destructor slots in order, crosses an unresolved deallocation call, and is then reused with a Ped vptr. The report shows each call's current reaching STORE and the new lifetime's separate field view.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `ordered-vptr-lifetimes-v1` |
| Model identity | `psm-model-sha256-v12-b12e764fc20c12639b8c0ce8529306e026a4d5a795b666fa5a3021c2a7288015` |
| Rule set | `program-semantic-model.rules.v14` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 6 / 52 / 65 |
| Memory accesses / transparent queries | 20 / 10 |
| Current memory-state facts | 0 |
| Call input / return queries | 4 / 0 |
| Relations / fields / type uses / frontiers | 143 / 20 / 91 / 16 |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Machine-image fixture inputs

These bytes and relocation formulas were installed in the shared Global DFG image snapshot. They are machine evidence used by checked LOAD evaluation; the source sketch does not provide their values.

| Fixture owner | Start | Size | Bytes | Permissions | Byte order |
|---|---|---:|---|---|---|
| construct_destroy_reuse_image | `ram:0x840000` | 64 | `00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000` | writable, non-executable | little-endian |
| construct_destroy_reuse_image | `ram:0x880000` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |
| construct_destroy_reuse_image | `ram:0x880100` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |
| construct_destroy_reuse_image | `ram:0x880200` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |
| construct_destroy_reuse_image | `ram:0x880300` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |

| Fixture owner | Relocation place | Width | Formula | Target | Addend |
|---|---|---:|---|---|---:|
| construct_destroy_reuse_image | `ram:0x840000` | 8 bytes | absolute | `ram:0x880000` | 0 |
| construct_destroy_reuse_image | `ram:0x880008` | 8 bytes | absolute | `ram:0xd51000` | 0 |
| construct_destroy_reuse_image | `ram:0x880100` | 8 bytes | absolute | `ram:0xd51100` | 0 |
| construct_destroy_reuse_image | `ram:0x880108` | 8 bytes | absolute | `ram:0xd51000` | 0 |
| construct_destroy_reuse_image | `ram:0x880200` | 8 bytes | absolute | `ram:0xd51200` | 0 |
| construct_destroy_reuse_image | `ram:0x880208` | 8 bytes | absolute | `ram:0xd51300` | 0 |
| construct_destroy_reuse_image | `ram:0x880300` | 8 bytes | absolute | `ram:0xd51100` | 0 |
| construct_destroy_reuse_image | `ram:0x880308` | 8 bytes | absolute | `ram:0xd51400` | 0 |

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F5/O10 | vehicle_virtual_query | `ram:0xd51300` | 4 | yes | yes |
| F5/O16 | vehicle_virtual_destructor | `ram:0xd51200` | 4 | yes | no |
| F5/O22 | entity_virtual_destructor | `ram:0xd51100` | 4 | yes | no |
| F5/O31 | ped_virtual_query | `ram:0xd51400` | 4 | yes | no |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Resolution |
|---|---|---|---:|---:|---|---|---|
| F5/O8 | F5/O10 | `ram:0x880208` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | absolute relocation |
| F5/O14 | F5/O16 | `ram:0x880200` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | absolute relocation |
| F5/O20 | F5/O22 | `ram:0x880100` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | absolute relocation |
| F5/O29 | F5/O31 | `ram:0x880308` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | absolute relocation |

```mermaid
flowchart LR
  STATIC_CALL_0(["CALLIND F5/O10"])
  STATIC_FLOW_0_56["construct_destroy_reuse_image/O2 / STORE"]
  STATIC_FLOW_0_60["construct_destroy_reuse_image/O6 / LOAD"]
  STATIC_FLOW_0_56 -.->|reaching STORE to LOAD / may| STATIC_FLOW_0_60
  STATIC_FLOW_0_60["construct_destroy_reuse_image/O6 / LOAD"]
  STATIC_FLOW_0_61["construct_destroy_reuse_image/O7 / INT_ADD"]
  STATIC_FLOW_0_60 -->|SSA dependency / must| STATIC_FLOW_0_61
  STATIC_FLOW_0_61["construct_destroy_reuse_image/O7 / INT_ADD"]
  STATIC_FLOW_0_62["construct_destroy_reuse_image/O8 / LOAD"]
  STATIC_FLOW_0_61 -->|SSA dependency / must| STATIC_FLOW_0_62
  STATIC_FLOW_0_62["construct_destroy_reuse_image/O8 / LOAD"]
  STATIC_FLOW_0_64["construct_destroy_reuse_image/O10 / CALLIND"]
  STATIC_FLOW_0_62 -->|indirect target / must| STATIC_FLOW_0_64
  STATIC_READ_0_0["ram:0x880208 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_0 -->|image bytes consumed by LOAD| STATIC_FLOW_0_62
  STATIC_TARGET_0_0(["ram:0xd51300"])
  STATIC_READ_0_0 --> STATIC_TARGET_0_0
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
  STATIC_CALL_1(["CALLIND F5/O16"])
  STATIC_FLOW_1_65["construct_destroy_reuse_image/O11 / STORE"]
  STATIC_FLOW_1_66["construct_destroy_reuse_image/O12 / LOAD"]
  STATIC_FLOW_1_65 -.->|reaching STORE to LOAD / may| STATIC_FLOW_1_66
  STATIC_FLOW_1_66["construct_destroy_reuse_image/O12 / LOAD"]
  STATIC_FLOW_1_67["construct_destroy_reuse_image/O13 / INT_ADD"]
  STATIC_FLOW_1_66 -->|SSA dependency / must| STATIC_FLOW_1_67
  STATIC_FLOW_1_67["construct_destroy_reuse_image/O13 / INT_ADD"]
  STATIC_FLOW_1_68["construct_destroy_reuse_image/O14 / LOAD"]
  STATIC_FLOW_1_67 -->|SSA dependency / must| STATIC_FLOW_1_68
  STATIC_FLOW_1_68["construct_destroy_reuse_image/O14 / LOAD"]
  STATIC_FLOW_1_70["construct_destroy_reuse_image/O16 / CALLIND"]
  STATIC_FLOW_1_68 -.->|indirect target / may| STATIC_FLOW_1_70
  STATIC_READ_1_0["ram:0x880200 / 8 byte(s) / absolute relocation"]
  STATIC_READ_1_0 -->|image bytes consumed by LOAD| STATIC_FLOW_1_68
  STATIC_TARGET_1_0(["ram:0xd51200"])
  STATIC_READ_1_0 --> STATIC_TARGET_1_0
  STATIC_TARGET_1_0 --> STATIC_CALL_1
  STATIC_UNKNOWN_1(["residual unknown target"])
  STATIC_CALL_1 -.-> STATIC_UNKNOWN_1
  STATIC_CALL_2(["CALLIND F5/O22"])
  STATIC_FLOW_2_71["construct_destroy_reuse_image/O17 / STORE"]
  STATIC_FLOW_2_72["construct_destroy_reuse_image/O18 / LOAD"]
  STATIC_FLOW_2_71 -.->|reaching STORE to LOAD / may| STATIC_FLOW_2_72
  STATIC_FLOW_2_72["construct_destroy_reuse_image/O18 / LOAD"]
  STATIC_FLOW_2_73["construct_destroy_reuse_image/O19 / INT_ADD"]
  STATIC_FLOW_2_72 -->|SSA dependency / must| STATIC_FLOW_2_73
  STATIC_FLOW_2_73["construct_destroy_reuse_image/O19 / INT_ADD"]
  STATIC_FLOW_2_74["construct_destroy_reuse_image/O20 / LOAD"]
  STATIC_FLOW_2_73 -->|SSA dependency / must| STATIC_FLOW_2_74
  STATIC_FLOW_2_74["construct_destroy_reuse_image/O20 / LOAD"]
  STATIC_FLOW_2_76["construct_destroy_reuse_image/O22 / CALLIND"]
  STATIC_FLOW_2_74 -.->|indirect target / may| STATIC_FLOW_2_76
  STATIC_READ_2_0["ram:0x880100 / 8 byte(s) / absolute relocation"]
  STATIC_READ_2_0 -->|image bytes consumed by LOAD| STATIC_FLOW_2_74
  STATIC_TARGET_2_0(["ram:0xd51100"])
  STATIC_READ_2_0 --> STATIC_TARGET_2_0
  STATIC_TARGET_2_0 --> STATIC_CALL_2
  STATIC_UNKNOWN_2(["residual unknown target"])
  STATIC_CALL_2 -.-> STATIC_UNKNOWN_2
  STATIC_CALL_3(["CALLIND F5/O31"])
  STATIC_FLOW_3_78["construct_destroy_reuse_image/O24 / STORE"]
  STATIC_FLOW_3_81["construct_destroy_reuse_image/O27 / LOAD"]
  STATIC_FLOW_3_78 -.->|reaching STORE to LOAD / may| STATIC_FLOW_3_81
  STATIC_FLOW_3_81["construct_destroy_reuse_image/O27 / LOAD"]
  STATIC_FLOW_3_82["construct_destroy_reuse_image/O28 / INT_ADD"]
  STATIC_FLOW_3_81 -->|SSA dependency / must| STATIC_FLOW_3_82
  STATIC_FLOW_3_82["construct_destroy_reuse_image/O28 / INT_ADD"]
  STATIC_FLOW_3_83["construct_destroy_reuse_image/O29 / LOAD"]
  STATIC_FLOW_3_82 -->|SSA dependency / must| STATIC_FLOW_3_83
  STATIC_FLOW_3_83["construct_destroy_reuse_image/O29 / LOAD"]
  STATIC_FLOW_3_85["construct_destroy_reuse_image/O31 / CALLIND"]
  STATIC_FLOW_3_83 -.->|indirect target / may| STATIC_FLOW_3_85
  STATIC_READ_3_0["ram:0x880308 / 8 byte(s) / absolute relocation"]
  STATIC_READ_3_0 -->|image bytes consumed by LOAD| STATIC_FLOW_3_83
  STATIC_TARGET_3_0(["ram:0xd51400"])
  STATIC_READ_3_0 --> STATIC_TARGET_3_0
  STATIC_TARGET_3_0 --> STATIC_CALL_3
  STATIC_UNKNOWN_3(["residual unknown target"])
  STATIC_CALL_3 -.-> STATIC_UNKNOWN_3
```

## Function construct_destroy_reuse_image

Entry: `ram:0xd50000`; graph revision: 1; operations: 32; values: 30.

### Independent source-model oracle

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

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd50000 | 0 | STORE | - | const:0x1:8, const:0x840000:8, const:0x880100:8 |
| ram:0xd50001 | 0 | STORE | - | const:0x1:8, const:0x840000:8, const:0x880200:8 |
| ram:0xd50002 | 0 | COPY | unique:0xd502f0:8 | const:0x840000:8 |
| ram:0xd50003 | 0 | INT_ADD | unique:0xd50300:8 | unique:0xd502f0:8, const:0x20:8 |
| ram:0xd50004 | 0 | LOAD | unique:0xd50308:4 | const:0x1:8, unique:0xd50300:8 |
| ram:0xd50005 | 0 | LOAD | unique:0xd50100:8 | const:0x1:8, const:0x840000:8 |
| ram:0xd50006 | 0 | INT_ADD | unique:0xd50108:8 | unique:0xd50100:8, const:0x8:8 |
| ram:0xd50007 | 0 | LOAD | unique:0xd50110:8 | const:0x1:8, unique:0xd50108:8 |
| ram:0xd50008 | 0 | COPY | register:0x8:8 | const:0x840000:8 |
| ram:0xd50009 | 0 | CALLIND | - | unique:0xd50110:8 |
| ram:0xd5000a | 0 | STORE | - | const:0x1:8, const:0x840000:8, const:0x880200:8 |
| ram:0xd5000b | 0 | LOAD | unique:0xd50120:8 | const:0x1:8, const:0x840000:8 |
| ram:0xd5000c | 0 | INT_ADD | unique:0xd50128:8 | unique:0xd50120:8, const:0x0:8 |
| ram:0xd5000d | 0 | LOAD | unique:0xd50130:8 | const:0x1:8, unique:0xd50128:8 |
| ram:0xd5000e | 0 | COPY | register:0x8:8 | const:0x840000:8 |
| ram:0xd5000f | 0 | CALLIND | - | unique:0xd50130:8 |
| ram:0xd50010 | 0 | STORE | - | const:0x1:8, const:0x840000:8, const:0x880100:8 |
| ram:0xd50011 | 0 | LOAD | unique:0xd50140:8 | const:0x1:8, const:0x840000:8 |
| ram:0xd50012 | 0 | INT_ADD | unique:0xd50148:8 | unique:0xd50140:8, const:0x0:8 |
| ram:0xd50013 | 0 | LOAD | unique:0xd50150:8 | const:0x1:8, unique:0xd50148:8 |
| ram:0xd50014 | 0 | COPY | register:0x8:8 | const:0x840000:8 |
| ram:0xd50015 | 0 | CALLIND | - | unique:0xd50150:8 |
| ram:0xd50016 | 0 | CALL | - | const:0xf00000:8, const:0x840000:8 |
| ram:0xd50017 | 0 | STORE | - | const:0x1:8, const:0x840000:8, const:0x880300:8 |
| ram:0xd50018 | 0 | INT_ADD | unique:0xd50310:8 | unique:0xd502f0:8, const:0x20:8 |
| ram:0xd50019 | 0 | LOAD | unique:0xd50318:4 | const:0x1:8, unique:0xd50310:8 |
| ram:0xd5001a | 0 | LOAD | unique:0xd50160:8 | const:0x1:8, const:0x840000:8 |
| ram:0xd5001b | 0 | INT_ADD | unique:0xd50168:8 | unique:0xd50160:8, const:0x8:8 |
| ram:0xd5001c | 0 | LOAD | unique:0xd50170:8 | const:0x1:8, unique:0xd50168:8 |
| ram:0xd5001d | 0 | COPY | register:0x8:8 | const:0x840000:8 |
| ram:0xd5001e | 0 | CALLIND | - | unique:0xd50170:8 |
| ram:0xd5001f | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  B_F0_5["block 5"]
  B_F0_6["block 6"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / unconditional| B_F0_2
  B_F0_2 -->|e3 / unconditional| B_F0_3
  B_F0_3 -->|e4 / unconditional| B_F0_4
  B_F0_4 -->|e5 / unconditional| B_F0_5
  B_F0_5 -->|e6 / unconditional| B_F0_6
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |
| 3 | 2 | 3 | `true` | no |
| 4 | 3 | 4 | `true` | no |
| 5 | 4 | 5 | `true` | no |
| 6 | 5 | 6 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 1 | 8 bytes | write | 0 | no |
| 2 | 2 | 8 bytes | write | 0 | no |
| 3 | 5 | 4 bytes | read | 32 | no |
| 4 | 6 | 8 bytes | read | 0 | no |
| 5 | 8 | 8 bytes | read | 8 | no |
| 6 | 11 | 8 bytes | write | 0 | yes |
| 7 | 12 | 8 bytes | read | 0 | yes |
| 8 | 14 | 8 bytes | read | 0 | yes |
| 9 | 17 | 8 bytes | write | 0 | yes |
| 10 | 18 | 8 bytes | read | 0 | yes |
| 11 | 20 | 8 bytes | read | 0 | yes |
| 12 | 24 | 8 bytes | write | 0 | yes |
| 13 | 26 | 4 bytes | read | 32 | yes |
| 14 | 27 | 8 bytes | read | 0 | yes |
| 15 | 29 | 8 bytes | read | 8 | yes |

## Function stale_image_virtual_method

Entry: `ram:0xd51000`; graph revision: 2; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned stale_image_virtual_method(EntityImage *p) { return p->value; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd51000 | 0 | INT_ADD | unique:0xd51100:8 | register:0x8:8, const:0x18:8 |
| ram:0xd51001 | 0 | LOAD | unique:0xd51108:4 | const:0x1:8, unique:0xd51100:8 |
| ram:0xd51002 | 0 | COPY | register:0x0:4 | unique:0xd51108:4 |
| ram:0xd51003 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F1([function entry])
  B_F1_1["block 1"]
  ENTRY_F1 -->|entry e1| B_F1_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 24 | no |

## Function entity_virtual_destructor

Entry: `ram:0xd51100`; graph revision: 3; operations: 4; values: 7.

### Independent source-model oracle

```c
void entity_virtual_destructor(EntityImage *p) { (void)p->value; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd51100 | 0 | INT_ADD | unique:0xd51200:8 | register:0x8:8, const:0x10:8 |
| ram:0xd51101 | 0 | LOAD | unique:0xd51208:4 | const:0x1:8, unique:0xd51200:8 |
| ram:0xd51102 | 0 | COPY | register:0x0:4 | unique:0xd51208:4 |
| ram:0xd51103 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  ENTRY_F2 -->|entry e1| B_F2_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 16 | no |

## Function vehicle_virtual_destructor

Entry: `ram:0xd51200`; graph revision: 4; operations: 4; values: 7.

### Independent source-model oracle

```c
void vehicle_virtual_destructor(VehicleImage *p) { (void)p->vehicle_value; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd51200 | 0 | INT_ADD | unique:0xd51300:8 | register:0x8:8, const:0x28:8 |
| ram:0xd51201 | 0 | LOAD | unique:0xd51308:4 | const:0x1:8, unique:0xd51300:8 |
| ram:0xd51202 | 0 | COPY | register:0x0:4 | unique:0xd51308:4 |
| ram:0xd51203 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F3([function entry])
  B_F3_1["block 1"]
  ENTRY_F3 -->|entry e1| B_F3_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 40 | no |

## Function vehicle_virtual_query

Entry: `ram:0xd51300`; graph revision: 5; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned vehicle_virtual_query(VehicleImage *p) { return p->vehicle_value; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd51300 | 0 | INT_ADD | unique:0xd51400:8 | register:0x8:8, const:0x20:8 |
| ram:0xd51301 | 0 | LOAD | unique:0xd51408:4 | const:0x1:8, unique:0xd51400:8 |
| ram:0xd51302 | 0 | COPY | register:0x0:4 | unique:0xd51408:4 |
| ram:0xd51303 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F4([function entry])
  B_F4_1["block 1"]
  ENTRY_F4 -->|entry e1| B_F4_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 32 | no |

## Function ped_virtual_query

Entry: `ram:0xd51400`; graph revision: 6; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned ped_virtual_query(PedImage *p) { return p->ped_value; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd51400 | 0 | INT_ADD | unique:0xd51500:8 | register:0x8:8, const:0x18:8 |
| ram:0xd51401 | 0 | LOAD | unique:0xd51508:4 | const:0x1:8, unique:0xd51500:8 |
| ram:0xd51402 | 0 | COPY | register:0x0:4 | unique:0xd51508:4 |
| ram:0xd51403 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F5([function entry])
  B_F5_1["block 1"]
  ENTRY_F5 -->|entry e1| B_F5_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 24 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O5 (F0/V2), O6 (F0/V3) |
| 1 | O16 (F1/V2), O17 (F1/V3) |
| 2 | O27 (F2/V2), O28 (F2/V3) |
| 3 | O38 (F3/V2), O39 (F3/V3) |
| 4 | O49 (F4/V2), O50 (F4/V3) |
| 5 | O87 (F5/V1), O93 (F5/V7), O97 (F5/V11), O101 (F5/V15), O107 (F5/V21), O109 (F5/V23) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O5, O6 | `copy.same-width.bits.v1` |
| 1 | O16, O17 | `copy.same-width.bits.v1` |
| 2 | O27, O28 | `copy.same-width.bits.v1` |
| 3 | O38, O39 | `copy.same-width.bits.v1` |
| 4 | O49, O50 | `copy.same-width.bits.v1` |
| 5 | O87, O93, O97, O101, O107, O109 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Logical bits | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 40 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 24 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G3 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G4 | 24 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G5 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C5: true)<br/>data pointer (unspecified width, must, C5: true) | `true` | must | machine observation |
| G5 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G5 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G5 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G6 | 8 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G7 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C5: true)<br/>data pointer (unspecified width, must, C5: true) | `true` | must | machine observation |
| G7 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G8 | 0 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G9 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C5: true)<br/>data pointer (unspecified width, must, C5: true) | `true` | must | machine observation |
| G9 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G10 | 0 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G11 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C5: true)<br/>data pointer (unspecified width, must, C5: true) | `true` | must | machine observation |
| G11 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G11 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G12 | 8 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x28/4B / R | F0 |
| S1 | G1 | 1 | yes | +0x20/4B / R | F1 |
| S2 | G2, G4 | 1 | yes | +0x18/4B / R | F2, F4 |
| S3 | G3 | 1 | yes | +0x10/4B / R | F3 |
| S4 | G5, G11 | 2 | no | +0x0/8B / RW / data pointer<br>+0x20/4B / R | F5, F6, F7, F8, F16, F17, F18 |
| S5 | G6, G12 | 1 | yes | +0x8/8B / R / code pointer | F9, F19 |
| S6 | G7, G9 | 1 | no | +0x0/8B / RW / data pointer | F10, F11, F13, F14 |
| S7 | G8, G10 | 1 | yes | +0x0/8B / R / code pointer | F12, F15 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |
| G5 | absolute addressed storage | ram:0x840000 | - | must |
| G6 | unknown origin | - | - | unknown |
| G7 | absolute addressed storage | ram:0x840000 | - | must |
| G8 | unknown origin | - | - | unknown |
| G9 | absolute addressed storage | ram:0x840000 | - | must |
| G10 | unknown origin | - | - | unknown |
| G11 | absolute addressed storage | ram:0x840000 | - | must |
| G12 | unknown origin | - | - | unknown |
| G13 | unknown origin | - | - | unknown |
| G14 | unknown origin | - | - | unknown |
| G15 | unknown origin | - | - | unknown |
| G16 | unknown origin | - | - | unknown |
| G17 | unknown origin | - | - | unknown |
| G18 | unknown origin | - | - | unknown |
| G19 | unknown origin | - | - | unknown |
| G20 | unknown origin | - | - | unknown |
| G21 | unknown origin | - | - | unknown |
| G22 | unknown origin | - | - | unknown |
| G23 | unknown origin | - | - | unknown |
| G24 | unknown origin | - | - | unknown |
| G25 | unknown origin | - | - | unknown |
| G26 | unknown origin | - | - | unknown |
| G27 | unknown origin | - | - | unknown |
| G28 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path agreed on the current value, while each alternative still preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation use. Pointer rows constrain the address value; they do not claim a pointee type. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|
| `O7 (vehicle_virtual_destructor / V4)` | data pointer | 64 bits | must | C0 / `true` | `O1 (vehicle_virtual_destructor / op2)` |
| `O4 (vehicle_virtual_destructor / V1)` | data pointer | 64 bits | must | C0 / `true` | `O1 (vehicle_virtual_destructor / op2)` |
| `O18 (vehicle_virtual_query / V4)` | data pointer | 64 bits | must | C1 / `true` | `O12 (vehicle_virtual_query / op2)` |
| `O15 (vehicle_virtual_query / V1)` | data pointer | 64 bits | must | C1 / `true` | `O12 (vehicle_virtual_query / op2)` |
| `O29 (ped_virtual_query / V4)` | data pointer | 64 bits | must | C2 / `true` | `O23 (ped_virtual_query / op2)` |
| `O26 (ped_virtual_query / V1)` | data pointer | 64 bits | must | C2 / `true` | `O23 (ped_virtual_query / op2)` |
| `O40 (entity_virtual_destructor / V4)` | data pointer | 64 bits | must | C3 / `true` | `O34 (entity_virtual_destructor / op2)` |
| `O37 (entity_virtual_destructor / V1)` | data pointer | 64 bits | must | C3 / `true` | `O34 (entity_virtual_destructor / op2)` |
| `O51 (stale_image_virtual_method / V4)` | data pointer | 64 bits | must | C4 / `true` | `O45 (stale_image_virtual_method / op2)` |
| `O48 (stale_image_virtual_method / V1)` | data pointer | 64 bits | must | C4 / `true` | `O45 (stale_image_virtual_method / op2)` |
| `O88 (construct_destroy_reuse_image / V2)` | data pointer | 64 bits | must | C5 / `true` | `O59 (construct_destroy_reuse_image / op5)` |
| `O90 (construct_destroy_reuse_image / V4)` | data pointer | 64 bits | must | C5 / `true` | `O62 (construct_destroy_reuse_image / op8)` |
| `O91 (construct_destroy_reuse_image / V5)` | data pointer | 64 bits | must | C5 / `true` | `O62 (construct_destroy_reuse_image / op8)` |
| `O94 (construct_destroy_reuse_image / V8)` | data pointer | 64 bits | must | C5 / `true` | `O68 (construct_destroy_reuse_image / op14)` |
| `O95 (construct_destroy_reuse_image / V9)` | data pointer | 64 bits | must | C5 / `true` | `O68 (construct_destroy_reuse_image / op14)` |
| `O98 (construct_destroy_reuse_image / V12)` | data pointer | 64 bits | must | C5 / `true` | `O74 (construct_destroy_reuse_image / op20)` |
| `O99 (construct_destroy_reuse_image / V13)` | data pointer | 64 bits | must | C5 / `true` | `O74 (construct_destroy_reuse_image / op20)` |
| `O102 (construct_destroy_reuse_image / V16)` | data pointer | 64 bits | must | C5 / `true` | `O80 (construct_destroy_reuse_image / op26)` |
| `O104 (construct_destroy_reuse_image / V18)` | data pointer | 64 bits | must | C5 / `true` | `O83 (construct_destroy_reuse_image / op29)` |
| `O105 (construct_destroy_reuse_image / V19)` | data pointer | 64 bits | must | C5 / `true` | `O83 (construct_destroy_reuse_image / op29)` |
| `O92 (construct_destroy_reuse_image / V6)` | code pointer | unspecified | must | - | `O64 (construct_destroy_reuse_image / op10)` |
| `O96 (construct_destroy_reuse_image / V10)` | code pointer | unspecified | must | - | `O70 (construct_destroy_reuse_image / op16)` |
| `O100 (construct_destroy_reuse_image / V14)` | code pointer | unspecified | must | - | `O76 (construct_destroy_reuse_image / op22)` |
| `O115 (construct_destroy_reuse_image / V29)` | code pointer | unspecified | must | - | `O77 (construct_destroy_reuse_image / op23)` |
| `O106 (construct_destroy_reuse_image / V20)` | code pointer | unspecified | must | - | `O85 (construct_destroy_reuse_image / op31)` |
| `O97 (construct_destroy_reuse_image / V11)` | data pointer | 64 bits | may | C7 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=16) && (true)` | `O70 (construct_destroy_reuse_image / op16)` |
| `O93 (construct_destroy_reuse_image / V7)` | data pointer | 64 bits | may | C6 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=10) && (true)` | `O64 (construct_destroy_reuse_image / op10)` |
| `O107 (construct_destroy_reuse_image / V21)` | data pointer | 64 bits | may | C9 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=31) && (true)` | `O85 (construct_destroy_reuse_image / op31)` |
| `O101 (construct_destroy_reuse_image / V15)` | data pointer | 64 bits | may | C8 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=22) && (true)` | `O76 (construct_destroy_reuse_image / op22)` |
| `O87 (construct_destroy_reuse_image / V1)` | data pointer | 64 bits | must | C5 / `true` | `O59 (construct_destroy_reuse_image / op5)` |
| `O109 (construct_destroy_reuse_image / V23)` | data pointer | 64 bits | may | C7 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=16) && (true)` | `O69 (construct_destroy_reuse_image / op15)` |
| `O7 (vehicle_virtual_destructor / V4)` | data pointer | 64 bits | may | C7 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=16) && (true)` | `O70 (construct_destroy_reuse_image / op16)` |
| `O109 (construct_destroy_reuse_image / V23)` | data pointer | 64 bits | may | C6 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=10) && (true)` | `O63 (construct_destroy_reuse_image / op9)` |
| `O18 (vehicle_virtual_query / V4)` | data pointer | 64 bits | may | C6 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=10) && (true)` | `O64 (construct_destroy_reuse_image / op10)` |
| `O109 (construct_destroy_reuse_image / V23)` | data pointer | 64 bits | may | C9 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=31) && (true)` | `O84 (construct_destroy_reuse_image / op30)` |
| `O29 (ped_virtual_query / V4)` | data pointer | 64 bits | may | C9 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=31) && (true)` | `O85 (construct_destroy_reuse_image / op31)` |
| `O109 (construct_destroy_reuse_image / V23)` | data pointer | 64 bits | may | C8 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=22) && (true)` | `O75 (construct_destroy_reuse_image / op21)` |
| `O40 (entity_virtual_destructor / V4)` | data pointer | 64 bits | may | C8 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=22) && (true)` | `O76 (construct_destroy_reuse_image / op22)` |
| `O109 (construct_destroy_reuse_image / V23)` | data pointer | 64 bits | must | C5 / `true` | `O57 (construct_destroy_reuse_image / op3)` |
| `O87 (construct_destroy_reuse_image / V1)` | data pointer | 64 bits | may | C7 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=16) && (true)` | `O57 (construct_destroy_reuse_image / op3)` |
| `O93 (construct_destroy_reuse_image / V7)` | data pointer | 64 bits | may | C7 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=16) && (true)` | `O63 (construct_destroy_reuse_image / op9)` |
| `O101 (construct_destroy_reuse_image / V15)` | data pointer | 64 bits | may | C7 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=16) && (true)` | `O75 (construct_destroy_reuse_image / op21)` |
| `O107 (construct_destroy_reuse_image / V21)` | data pointer | 64 bits | may | C7 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=16) && (true)` | `O84 (construct_destroy_reuse_image / op30)` |
| `O4 (vehicle_virtual_destructor / V1)` | data pointer | 64 bits | may | C0 / `true` | `O1 (vehicle_virtual_destructor / op2)` |
| `O87 (construct_destroy_reuse_image / V1)` | data pointer | 64 bits | may | C6 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=10) && (true)` | `O57 (construct_destroy_reuse_image / op3)` |
| `O97 (construct_destroy_reuse_image / V11)` | data pointer | 64 bits | may | C6 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=10) && (true)` | `O69 (construct_destroy_reuse_image / op15)` |
| `O101 (construct_destroy_reuse_image / V15)` | data pointer | 64 bits | may | C6 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=10) && (true)` | `O75 (construct_destroy_reuse_image / op21)` |
| `O107 (construct_destroy_reuse_image / V21)` | data pointer | 64 bits | may | C6 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=10) && (true)` | `O84 (construct_destroy_reuse_image / op30)` |
| `O15 (vehicle_virtual_query / V1)` | data pointer | 64 bits | may | C1 / `true` | `O12 (vehicle_virtual_query / op2)` |
| `O87 (construct_destroy_reuse_image / V1)` | data pointer | 64 bits | may | C9 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=31) && (true)` | `O57 (construct_destroy_reuse_image / op3)` |
| `O93 (construct_destroy_reuse_image / V7)` | data pointer | 64 bits | may | C9 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=31) && (true)` | `O63 (construct_destroy_reuse_image / op9)` |
| `O97 (construct_destroy_reuse_image / V11)` | data pointer | 64 bits | may | C9 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=31) && (true)` | `O69 (construct_destroy_reuse_image / op15)` |
| `O101 (construct_destroy_reuse_image / V15)` | data pointer | 64 bits | may | C9 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=31) && (true)` | `O75 (construct_destroy_reuse_image / op21)` |
| `O26 (ped_virtual_query / V1)` | data pointer | 64 bits | may | C2 / `true` | `O23 (ped_virtual_query / op2)` |
| `O87 (construct_destroy_reuse_image / V1)` | data pointer | 64 bits | may | C8 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=22) && (true)` | `O57 (construct_destroy_reuse_image / op3)` |
| `O93 (construct_destroy_reuse_image / V7)` | data pointer | 64 bits | may | C8 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=22) && (true)` | `O63 (construct_destroy_reuse_image / op9)` |
| `O97 (construct_destroy_reuse_image / V11)` | data pointer | 64 bits | may | C8 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=22) && (true)` | `O69 (construct_destroy_reuse_image / op15)` |
| `O107 (construct_destroy_reuse_image / V21)` | data pointer | 64 bits | may | C8 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=22) && (true)` | `O84 (construct_destroy_reuse_image / op30)` |
| `O37 (entity_virtual_destructor / V1)` | data pointer | 64 bits | may | C3 / `true` | `O34 (entity_virtual_destructor / op2)` |
| `O93 (construct_destroy_reuse_image / V7)` | data pointer | 64 bits | must | C5 / `true` | `O63 (construct_destroy_reuse_image / op9)` |
| `O97 (construct_destroy_reuse_image / V11)` | data pointer | 64 bits | must | C5 / `true` | `O69 (construct_destroy_reuse_image / op15)` |
| `O101 (construct_destroy_reuse_image / V15)` | data pointer | 64 bits | must | C5 / `true` | `O75 (construct_destroy_reuse_image / op21)` |
| `O107 (construct_destroy_reuse_image / V21)` | data pointer | 64 bits | must | C5 / `true` | `O84 (construct_destroy_reuse_image / op30)` |
| `O88 (construct_destroy_reuse_image / V2)` | data pointer | 64 bits | may | C5 / `true` | `O59 (construct_destroy_reuse_image / op5)` |
| `O102 (construct_destroy_reuse_image / V16)` | data pointer | 64 bits | may | C5 / `true` | `O80 (construct_destroy_reuse_image / op26)` |
| `O7 (vehicle_virtual_destructor / V4)` | data pointer | 64 bits | may | C0 / `true` | `O1 (vehicle_virtual_destructor / op2)` |
| `O18 (vehicle_virtual_query / V4)` | data pointer | 64 bits | may | C1 / `true` | `O12 (vehicle_virtual_query / op2)` |
| `O29 (ped_virtual_query / V4)` | data pointer | 64 bits | may | C2 / `true` | `O23 (ped_virtual_query / op2)` |
| `O40 (entity_virtual_destructor / V4)` | data pointer | 64 bits | may | C3 / `true` | `O34 (entity_virtual_destructor / op2)` |
| `O87 (construct_destroy_reuse_image / V1)` | data pointer | 64 bits | may | C5 / `true` | `O59 (construct_destroy_reuse_image / op5)` |
| `O109 (construct_destroy_reuse_image / V23)` | data pointer | 64 bits | may | C5 / `true` | `O57 (construct_destroy_reuse_image / op3)` |
| `O93 (construct_destroy_reuse_image / V7)` | data pointer | 64 bits | may | C5 / `true` | `O63 (construct_destroy_reuse_image / op9)` |
| `O97 (construct_destroy_reuse_image / V11)` | data pointer | 64 bits | may | C5 / `true` | `O69 (construct_destroy_reuse_image / op15)` |
| `O101 (construct_destroy_reuse_image / V15)` | data pointer | 64 bits | may | C5 / `true` | `O75 (construct_destroy_reuse_image / op21)` |
| `O107 (construct_destroy_reuse_image / V21)` | data pointer | 64 bits | may | C5 / `true` | `O84 (construct_destroy_reuse_image / op30)` |
| `O4 (vehicle_virtual_destructor / V1)` | data pointer | 64 bits | may | C7 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=16) && (true)` | `O0 (vehicle_virtual_destructor / op1)` |
| `O15 (vehicle_virtual_query / V1)` | data pointer | 64 bits | may | C6 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=10) && (true)` | `O11 (vehicle_virtual_query / op1)` |
| `O26 (ped_virtual_query / V1)` | data pointer | 64 bits | may | C9 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=31) && (true)` | `O22 (ped_virtual_query / op1)` |
| `O37 (entity_virtual_destructor / V1)` | data pointer | 64 bits | may | C8 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=22) && (true)` | `O33 (entity_virtual_destructor / op1)` |
| `O88 (construct_destroy_reuse_image / V2)` | data pointer | 64 bits | may | C6 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=10) && (true)` | `O58 (construct_destroy_reuse_image / op4)` |
| `O88 (construct_destroy_reuse_image / V2)` | data pointer | 64 bits | may | C7 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=16) && (true)` | `O58 (construct_destroy_reuse_image / op4)` |
| `O88 (construct_destroy_reuse_image / V2)` | data pointer | 64 bits | may | C8 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=22) && (true)` | `O58 (construct_destroy_reuse_image / op4)` |
| `O88 (construct_destroy_reuse_image / V2)` | data pointer | 64 bits | may | C9 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=31) && (true)` | `O58 (construct_destroy_reuse_image / op4)` |
| `O102 (construct_destroy_reuse_image / V16)` | data pointer | 64 bits | may | C6 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=10) && (true)` | `O79 (construct_destroy_reuse_image / op25)` |
| `O102 (construct_destroy_reuse_image / V16)` | data pointer | 64 bits | may | C7 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=16) && (true)` | `O79 (construct_destroy_reuse_image / op25)` |
| `O102 (construct_destroy_reuse_image / V16)` | data pointer | 64 bits | may | C8 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=22) && (true)` | `O79 (construct_destroy_reuse_image / op25)` |
| `O102 (construct_destroy_reuse_image / V16)` | data pointer | 64 bits | may | C9 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=31) && (true)` | `O79 (construct_destroy_reuse_image / op25)` |
| `O90 (construct_destroy_reuse_image / V4)` | data pointer | unspecified | must | C5 / `true` | `O60 (construct_destroy_reuse_image / op6)` |
| `O94 (construct_destroy_reuse_image / V8)` | data pointer | unspecified | must | C5 / `true` | `O66 (construct_destroy_reuse_image / op12)` |
| `O98 (construct_destroy_reuse_image / V12)` | data pointer | unspecified | must | C5 / `true` | `O72 (construct_destroy_reuse_image / op18)` |
| `O104 (construct_destroy_reuse_image / V18)` | data pointer | unspecified | must | C5 / `true` | `O81 (construct_destroy_reuse_image / op27)` |

## Invocation-context field views

Each row keeps the callee's local observation and shows a caller-relative field row only when an exact, unguarded constant address adjustment can be composed through that callsite; certainty never exceeds the call binding. Guarded, computed, or ambiguous routes remain unprojected.

| Callee field observation | Caller field view | Call binding | Invocation context |
|---|---|---|---|
| vehicle_virtual_destructor O2 / G0 +0x28 / 4 bytes | — | construct_destroy_reuse_image O11 -> vehicle_virtual_destructor O4 | C7 / construct_destroy_reuse_image / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=16) && (true)` |
| vehicle_virtual_query O2 / G1 +0x20 / 4 bytes | — | construct_destroy_reuse_image O7 -> vehicle_virtual_query O4 | C6 / construct_destroy_reuse_image / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=10) && (true)` |
| ped_virtual_query O2 / G2 +0x18 / 4 bytes | — | construct_destroy_reuse_image O21 -> ped_virtual_query O4 | C9 / construct_destroy_reuse_image / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=31) && (true)` |
| entity_virtual_destructor O2 / G3 +0x10 / 4 bytes | — | construct_destroy_reuse_image O15 -> entity_virtual_destructor O4 | C8 / construct_destroy_reuse_image / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=22) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C6 | 0 | yes | F5 | O18 | - | - | No typed atoms | - | - | - | - |
| C7 | 0 | yes | F5 | O7 | - | - | No typed atoms | - | - | - | - |
| C8 | 0 | yes | F5 | O40 | - | - | No typed atoms | - | - | - | - |
| C9 | 0 | yes | F5 | O29 | - | - | No typed atoms | - | - | - | - |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O4["F0 / V1"]
  O5["F0 / V2"]
  O6["F0 / V3"]
  O7["F0 / V4"]
  O8["F0 / V5"]
  O9["F0 / V6"]
  O15["F1 / V1"]
  O16["F1 / V2"]
  O17["F1 / V3"]
  O18["F1 / V4"]
  O19["F1 / V5"]
  O20["F1 / V6"]
  O26["F2 / V1"]
  O27["F2 / V2"]
  O28["F2 / V3"]
  O29["F2 / V4"]
  O30["F2 / V5"]
  O31["F2 / V6"]
  O37["F3 / V1"]
  O38["F3 / V2"]
  O39["F3 / V3"]
  O40["F3 / V4"]
  O41["F3 / V5"]
  O42["F3 / V6"]
  O48["F4 / V1"]
  O49["F4 / V2"]
  O50["F4 / V3"]
  O51["F4 / V4"]
  O52["F4 / V5"]
  O53["F4 / V6"]
  O87["F5 / V1"]
  O88["F5 / V2"]
  O89["F5 / V3"]
  O90["F5 / V4"]
  O91["F5 / V5"]
  O92["F5 / V6"]
  O93["F5 / V7"]
  O94["F5 / V8"]
  O95["F5 / V9"]
  O96["F5 / V10"]
  O97["F5 / V11"]
  O98["F5 / V12"]
  O99["F5 / V13"]
  O100["F5 / V14"]
  O101["F5 / V15"]
  O102["F5 / V16"]
  O103["F5 / V17"]
  O104["F5 / V18"]
  O105["F5 / V19"]
  O106["F5 / V20"]
  O107["F5 / V21"]
  O108["F5 / V22"]
  O109["F5 / V23"]
  O112["F5 / V26"]
  O113["F5 / V27"]
  O114["F5 / V28"]
  O7 -->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O18 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O15
  O29 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O26
  O40 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O34| O37
  O51 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O45| O48
  O87 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O59| O88
  O90 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O62| O91
  O94 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c5 / boundary O68| O95
  O98 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c5 / boundary O74| O99
  O87 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O80| O102
  O104 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O83| O105
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O9 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O4 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O5 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O2| O6
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O15
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O15
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O16
  O15 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O16
  O16 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O13| O17
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O26
  O30 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O26
  O31 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O23| O27
  O26 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O23| O27
  O27 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O24| O28
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O33| O37
  O41 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O33| O37
  O42 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O34| O38
  O37 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O34| O38
  O38 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O35| O39
  O51 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O44| O48
  O52 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O44| O48
  O53 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O45| O49
  O48 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O45| O49
  O49 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O46| O50
  O109 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O57| O87
  O87 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O58| O88
  O112 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O58| O88
  O108 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O59| O89
  O88 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O59| O89
  O108 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O60| O90
  O109 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O60| O90
  O90 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O61| O91
  O113 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O61| O91
  O108 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O62| O92
  O91 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O62| O92
  O109 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O63| O93
  O108 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O66| O94
  O109 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O66| O94
  O94 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O67| O95
  O114 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O67| O95
  O108 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O68| O96
  O95 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O68| O96
  O109 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O69| O97
  O108 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O72| O98
  O109 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O72| O98
  O98 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O73| O99
  O114 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O73| O99
  O108 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O74| O100
  O99 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O74| O100
  O109 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O75| O101
  O87 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O79| O102
  O112 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O79| O102
  O108 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O80| O103
  O102 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O80| O103
  O108 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O81| O104
  O109 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O81| O104
  O104 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O82| O105
  O113 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O82| O105
  O108 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O83| O106
  O105 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O83| O106
  O109 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O84| O107
  O93 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6 / boundary O64| O18
  O93 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6 / boundary O64| O18
  O97 -.->|call argument / call argument transfer / 0..64 to 0..64 / c7 / boundary O70| O7
  O97 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c7 / boundary O70| O7
  O101 -.->|call argument / call argument transfer / 0..64 to 0..64 / c8 / boundary O76| O40
  O101 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c8 / boundary O76| O40
  O107 -.->|call argument / call argument transfer / 0..64 to 0..64 / c9 / boundary O85| O29
  O107 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c9 / boundary O85| O29
  O109 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O57| O87
  O109 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O63| O93
  O109 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O69| O97
  O109 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O75| O101
  O109 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O84| O107
  O93 -.->|same object / call argument transfer / 0..64 to 0..64 / c6 / boundary O64| O18
  O97 -.->|same object / call argument transfer / 0..64 to 0..64 / c7 / boundary O70| O7
  O101 -.->|same object / call argument transfer / 0..64 to 0..64 / c8 / boundary O76| O40
  O107 -.->|same object / call argument transfer / 0..64 to 0..64 / c9 / boundary O85| O29
  O7 -->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O18 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O15
  O29 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O26
  O40 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O34| O37
  O51 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O45| O48
  O87 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O59| O88
  O90 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O62| O91
  O87 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O80| O102
  O104 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O83| O105
  O7 -->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O7 -.->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c7 / boundary O0| O4
  O18 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O15
  O18 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c6 / boundary O11| O15
  O29 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O22| O26
  O29 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c9 / boundary O22| O26
  O40 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O33| O37
  O40 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c8 / boundary O33| O37
  O51 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O44| O48
  O87 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O58| O88
  O87 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c6 / boundary O58| O88
  O87 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c7 / boundary O58| O88
  O87 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c8 / boundary O58| O88
  O87 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c9 / boundary O58| O88
  O90 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O61| O91
  O94 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c5 / boundary O67| O95
  O98 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c5 / boundary O73| O99
  O87 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O79| O102
  O87 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c6 / boundary O79| O102
  O87 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c7 / boundary O79| O102
  O87 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c8 / boundary O79| O102
  O87 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c9 / boundary O79| O102
  O104 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O82| O105
  O7 -->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O7 -.->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c7 / boundary O0| O4
  O18 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O15
  O18 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c6 / boundary O11| O15
  O29 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O22| O26
  O29 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c9 / boundary O22| O26
  O40 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O33| O37
  O40 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c8 / boundary O33| O37
  O51 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O44| O48
  O87 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O58| O88
  O87 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c6 / boundary O58| O88
  O87 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c7 / boundary O58| O88
  O87 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c8 / boundary O58| O88
  O87 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c9 / boundary O58| O88
  O90 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O61| O91
  O87 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O79| O102
  O87 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c6 / boundary O79| O102
  O87 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c7 / boundary O79| O102
  O87 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c8 / boundary O79| O102
  O87 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c9 / boundary O79| O102
  O104 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O82| O105
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +40 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +32 bytes | address calculation | O18 | unspecified | O15 | unspecified | 1 | `true` | must | 12 |
| address expression / delta +24 bytes | address calculation | O29 | unspecified | O26 | unspecified | 2 | `true` | must | 23 |
| address expression / delta +16 bytes | address calculation | O40 | unspecified | O37 | unspecified | 3 | `true` | must | 34 |
| address expression / delta +24 bytes | address calculation | O51 | unspecified | O48 | unspecified | 4 | `true` | must | 45 |
| address expression / delta +32 bytes | address calculation | O87 | unspecified | O88 | unspecified | 5 | `true` | must | 59 |
| address expression / delta +8 bytes | address calculation | O90 | unspecified | O91 | unspecified | 5 | `true` | must | 62 |
| address expression / delta +0 bytes | address calculation | O94 | unspecified | O95 | unspecified | 5 | `true` | must | 68 |
| address expression / delta +0 bytes | address calculation | O98 | unspecified | O99 | unspecified | 5 | `true` | must | 74 |
| address expression / delta +32 bytes | address calculation | O87 | unspecified | O102 | unspecified | 5 | `true` | must | 80 |
| address expression / delta +8 bytes | address calculation | O104 | unspecified | O105 | unspecified | 5 | `true` | must | 83 |
| computed dependency | address calculation | O7 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O8 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O9 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O4 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| exact bits | exact identity | O5 | [0,32) | O6 | [0,32) | - | `true` | must | 2 |
| computed dependency | address calculation | O18 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O19 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O20 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| computed dependency | memory load | O15 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| exact bits | exact identity | O16 | [0,32) | O17 | [0,32) | - | `true` | must | 13 |
| computed dependency | address calculation | O29 | unspecified | O26 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O30 | unspecified | O26 | unspecified | - | `true` | may | 22 |
| computed dependency | memory load | O31 | unspecified | O27 | unspecified | - | `true` | may | 23 |
| computed dependency | memory load | O26 | unspecified | O27 | unspecified | - | `true` | may | 23 |
| exact bits | exact identity | O27 | [0,32) | O28 | [0,32) | - | `true` | must | 24 |
| computed dependency | address calculation | O40 | unspecified | O37 | unspecified | - | `true` | may | 33 |
| computed dependency | address calculation | O41 | unspecified | O37 | unspecified | - | `true` | may | 33 |
| computed dependency | memory load | O42 | unspecified | O38 | unspecified | - | `true` | may | 34 |
| computed dependency | memory load | O37 | unspecified | O38 | unspecified | - | `true` | may | 34 |
| exact bits | exact identity | O38 | [0,32) | O39 | [0,32) | - | `true` | must | 35 |
| computed dependency | address calculation | O51 | unspecified | O48 | unspecified | - | `true` | may | 44 |
| computed dependency | address calculation | O52 | unspecified | O48 | unspecified | - | `true` | may | 44 |
| computed dependency | memory load | O53 | unspecified | O49 | unspecified | - | `true` | may | 45 |
| computed dependency | memory load | O48 | unspecified | O49 | unspecified | - | `true` | may | 45 |
| exact bits | exact identity | O49 | [0,32) | O50 | [0,32) | - | `true` | must | 46 |
| exact bits | exact identity | O109 | [0,64) | O87 | [0,64) | - | `true` | must | 57 |
| computed dependency | address calculation | O87 | unspecified | O88 | unspecified | - | `true` | may | 58 |
| computed dependency | address calculation | O112 | unspecified | O88 | unspecified | - | `true` | may | 58 |
| computed dependency | memory load | O108 | unspecified | O89 | unspecified | - | `true` | may | 59 |
| computed dependency | memory load | O88 | unspecified | O89 | unspecified | - | `true` | may | 59 |
| computed dependency | address calculation | O108 | unspecified | O90 | unspecified | - | `true` | may | 60 |
| computed dependency | address calculation | O109 | unspecified | O90 | unspecified | - | `true` | may | 60 |
| computed dependency | address calculation | O90 | unspecified | O91 | unspecified | - | `true` | may | 61 |
| computed dependency | address calculation | O113 | unspecified | O91 | unspecified | - | `true` | may | 61 |
| computed dependency | address calculation | O108 | unspecified | O92 | unspecified | - | `true` | may | 62 |
| computed dependency | address calculation | O91 | unspecified | O92 | unspecified | - | `true` | may | 62 |
| exact bits | exact identity | O109 | [0,64) | O93 | [0,64) | - | `true` | must | 63 |
| computed dependency | address calculation | O108 | unspecified | O94 | unspecified | - | `true` | may | 66 |
| computed dependency | address calculation | O109 | unspecified | O94 | unspecified | - | `true` | may | 66 |
| computed dependency | address calculation | O94 | unspecified | O95 | unspecified | - | `true` | may | 67 |
| computed dependency | address calculation | O114 | unspecified | O95 | unspecified | - | `true` | may | 67 |
| computed dependency | address calculation | O108 | unspecified | O96 | unspecified | - | `true` | may | 68 |
| computed dependency | address calculation | O95 | unspecified | O96 | unspecified | - | `true` | may | 68 |
| exact bits | exact identity | O109 | [0,64) | O97 | [0,64) | - | `true` | must | 69 |
| computed dependency | address calculation | O108 | unspecified | O98 | unspecified | - | `true` | may | 72 |
| computed dependency | address calculation | O109 | unspecified | O98 | unspecified | - | `true` | may | 72 |
| computed dependency | address calculation | O98 | unspecified | O99 | unspecified | - | `true` | may | 73 |
| computed dependency | address calculation | O114 | unspecified | O99 | unspecified | - | `true` | may | 73 |
| computed dependency | address calculation | O108 | unspecified | O100 | unspecified | - | `true` | may | 74 |
| computed dependency | address calculation | O99 | unspecified | O100 | unspecified | - | `true` | may | 74 |
| exact bits | exact identity | O109 | [0,64) | O101 | [0,64) | - | `true` | must | 75 |
| computed dependency | address calculation | O87 | unspecified | O102 | unspecified | - | `true` | may | 79 |
| computed dependency | address calculation | O112 | unspecified | O102 | unspecified | - | `true` | may | 79 |
| computed dependency | memory load | O108 | unspecified | O103 | unspecified | - | `true` | may | 80 |
| computed dependency | memory load | O102 | unspecified | O103 | unspecified | - | `true` | may | 80 |
| computed dependency | address calculation | O108 | unspecified | O104 | unspecified | - | `true` | may | 81 |
| computed dependency | address calculation | O109 | unspecified | O104 | unspecified | - | `true` | may | 81 |
| computed dependency | address calculation | O104 | unspecified | O105 | unspecified | - | `true` | may | 82 |
| computed dependency | address calculation | O113 | unspecified | O105 | unspecified | - | `true` | may | 82 |
| computed dependency | address calculation | O108 | unspecified | O106 | unspecified | - | `true` | may | 83 |
| computed dependency | address calculation | O105 | unspecified | O106 | unspecified | - | `true` | may | 83 |
| exact bits | exact identity | O109 | [0,64) | O107 | [0,64) | - | `true` | must | 84 |
| call argument | call argument transfer | O93 | [0,64) | O18 | [0,64) | 6 | `true` | may | 64 |
| exact bits | call argument transfer | O93 | [0,64) | O18 | [0,64) | 6 | `true` | may | 64 |
| call argument | call argument transfer | O97 | [0,64) | O7 | [0,64) | 7 | `true` | may | 70 |
| exact bits | call argument transfer | O97 | [0,64) | O7 | [0,64) | 7 | `true` | may | 70 |
| call argument | call argument transfer | O101 | [0,64) | O40 | [0,64) | 8 | `true` | may | 76 |
| exact bits | call argument transfer | O101 | [0,64) | O40 | [0,64) | 8 | `true` | may | 76 |
| call argument | call argument transfer | O107 | [0,64) | O29 | [0,64) | 9 | `true` | may | 85 |
| exact bits | call argument transfer | O107 | [0,64) | O29 | [0,64) | 9 | `true` | may | 85 |
| same object | exact identity | O109 | [0,64) | O87 | [0,64) | - | `true` | must | 57 |
| same object | exact identity | O109 | [0,64) | O93 | [0,64) | - | `true` | must | 63 |
| same object | exact identity | O109 | [0,64) | O97 | [0,64) | - | `true` | must | 69 |
| same object | exact identity | O109 | [0,64) | O101 | [0,64) | - | `true` | must | 75 |
| same object | exact identity | O109 | [0,64) | O107 | [0,64) | - | `true` | must | 84 |
| same object | call argument transfer | O93 | [0,64) | O18 | [0,64) | 6 | `true` | may | 64 |
| same object | call argument transfer | O97 | [0,64) | O7 | [0,64) | 7 | `true` | may | 70 |
| same object | call argument transfer | O101 | [0,64) | O40 | [0,64) | 8 | `true` | may | 76 |
| same object | call argument transfer | O107 | [0,64) | O29 | [0,64) | 9 | `true` | may | 85 |
| subobject / delta +40 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +32 bytes | address calculation | O18 | unspecified | O15 | unspecified | 1 | `true` | must | 12 |
| subobject / delta +24 bytes | address calculation | O29 | unspecified | O26 | unspecified | 2 | `true` | must | 23 |
| subobject / delta +16 bytes | address calculation | O40 | unspecified | O37 | unspecified | 3 | `true` | must | 34 |
| subobject / delta +24 bytes | address calculation | O51 | unspecified | O48 | unspecified | 4 | `true` | must | 45 |
| subobject / delta +32 bytes | address calculation | O87 | unspecified | O88 | unspecified | 5 | `true` | must | 59 |
| subobject / delta +8 bytes | address calculation | O90 | unspecified | O91 | unspecified | 5 | `true` | must | 62 |
| subobject / delta +32 bytes | address calculation | O87 | unspecified | O102 | unspecified | 5 | `true` | must | 80 |
| subobject / delta +8 bytes | address calculation | O104 | unspecified | O105 | unspecified | 5 | `true` | must | 83 |
| address expression / delta +40 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +40 bytes | address calculation | O7 | unspecified | O4 | unspecified | 7 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=16) && (true)` | may | 0 |
| address expression / delta +32 bytes | address calculation | O18 | unspecified | O15 | unspecified | 1 | `true` | must | 11 |
| address expression / delta +32 bytes | address calculation | O18 | unspecified | O15 | unspecified | 6 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=10) && (true)` | may | 11 |
| address expression / delta +24 bytes | address calculation | O29 | unspecified | O26 | unspecified | 2 | `true` | must | 22 |
| address expression / delta +24 bytes | address calculation | O29 | unspecified | O26 | unspecified | 9 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=31) && (true)` | may | 22 |
| address expression / delta +16 bytes | address calculation | O40 | unspecified | O37 | unspecified | 3 | `true` | must | 33 |
| address expression / delta +16 bytes | address calculation | O40 | unspecified | O37 | unspecified | 8 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=22) && (true)` | may | 33 |
| address expression / delta +24 bytes | address calculation | O51 | unspecified | O48 | unspecified | 4 | `true` | must | 44 |
| address expression / delta +32 bytes | address calculation | O87 | unspecified | O88 | unspecified | 5 | `true` | must | 58 |
| address expression / delta +32 bytes | address calculation | O87 | unspecified | O88 | unspecified | 6 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=10) && (true)` | may | 58 |
| address expression / delta +32 bytes | address calculation | O87 | unspecified | O88 | unspecified | 7 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=16) && (true)` | may | 58 |
| address expression / delta +32 bytes | address calculation | O87 | unspecified | O88 | unspecified | 8 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=22) && (true)` | may | 58 |
| address expression / delta +32 bytes | address calculation | O87 | unspecified | O88 | unspecified | 9 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=31) && (true)` | may | 58 |
| address expression / delta +8 bytes | address calculation | O90 | unspecified | O91 | unspecified | 5 | `true` | must | 61 |
| address expression / delta +0 bytes | address calculation | O94 | unspecified | O95 | unspecified | 5 | `true` | must | 67 |
| address expression / delta +0 bytes | address calculation | O98 | unspecified | O99 | unspecified | 5 | `true` | must | 73 |
| address expression / delta +32 bytes | address calculation | O87 | unspecified | O102 | unspecified | 5 | `true` | must | 79 |
| address expression / delta +32 bytes | address calculation | O87 | unspecified | O102 | unspecified | 6 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=10) && (true)` | may | 79 |
| address expression / delta +32 bytes | address calculation | O87 | unspecified | O102 | unspecified | 7 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=16) && (true)` | may | 79 |
| address expression / delta +32 bytes | address calculation | O87 | unspecified | O102 | unspecified | 8 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=22) && (true)` | may | 79 |
| address expression / delta +32 bytes | address calculation | O87 | unspecified | O102 | unspecified | 9 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=31) && (true)` | may | 79 |
| address expression / delta +8 bytes | address calculation | O104 | unspecified | O105 | unspecified | 5 | `true` | must | 82 |
| subobject / delta +40 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +40 bytes | address calculation | O7 | unspecified | O4 | unspecified | 7 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=16) && (true)` | may | 0 |
| subobject / delta +32 bytes | address calculation | O18 | unspecified | O15 | unspecified | 1 | `true` | must | 11 |
| subobject / delta +32 bytes | address calculation | O18 | unspecified | O15 | unspecified | 6 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=10) && (true)` | may | 11 |
| subobject / delta +24 bytes | address calculation | O29 | unspecified | O26 | unspecified | 2 | `true` | must | 22 |
| subobject / delta +24 bytes | address calculation | O29 | unspecified | O26 | unspecified | 9 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=31) && (true)` | may | 22 |
| subobject / delta +16 bytes | address calculation | O40 | unspecified | O37 | unspecified | 3 | `true` | must | 33 |
| subobject / delta +16 bytes | address calculation | O40 | unspecified | O37 | unspecified | 8 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=22) && (true)` | may | 33 |
| subobject / delta +24 bytes | address calculation | O51 | unspecified | O48 | unspecified | 4 | `true` | must | 44 |
| subobject / delta +32 bytes | address calculation | O87 | unspecified | O88 | unspecified | 5 | `true` | must | 58 |
| subobject / delta +32 bytes | address calculation | O87 | unspecified | O88 | unspecified | 6 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=10) && (true)` | may | 58 |
| subobject / delta +32 bytes | address calculation | O87 | unspecified | O88 | unspecified | 7 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=16) && (true)` | may | 58 |
| subobject / delta +32 bytes | address calculation | O87 | unspecified | O88 | unspecified | 8 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=22) && (true)` | may | 58 |
| subobject / delta +32 bytes | address calculation | O87 | unspecified | O88 | unspecified | 9 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=31) && (true)` | may | 58 |
| subobject / delta +8 bytes | address calculation | O90 | unspecified | O91 | unspecified | 5 | `true` | must | 61 |
| subobject / delta +32 bytes | address calculation | O87 | unspecified | O102 | unspecified | 5 | `true` | must | 79 |
| subobject / delta +32 bytes | address calculation | O87 | unspecified | O102 | unspecified | 6 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=10) && (true)` | may | 79 |
| subobject / delta +32 bytes | address calculation | O87 | unspecified | O102 | unspecified | 7 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=16) && (true)` | may | 79 |
| subobject / delta +32 bytes | address calculation | O87 | unspecified | O102 | unspecified | 8 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=22) && (true)` | may | 79 |
| subobject / delta +32 bytes | address calculation | O87 | unspecified | O102 | unspecified | 9 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=31) && (true)` | may | 79 |
| subobject / delta +8 bytes | address calculation | O104 | unspecified | O105 | unspecified | 5 | `true` | must | 82 |

## Independent machine oracle

### MUST

- The four CALLIND sites resolve respectively to Vehicle query, Vehicle destructor, Entity destructor, and Ped query using the current vptr STORE and its table relocation.
- The Vehicle and Ped field reads at the same numeric address remain in distinct object groups after the unresolved deallocation boundary.
- Each target fact retains the exact reaching vptr STORE, vptr LOAD, and immutable function-slot relocation.

### MAY

- The deallocator is external and unresolved, so the model records a possible lifetime boundary and retains residual unknown dispatch alternatives.
- Slot zero is a destructor candidate because it resolves to the supplied destructor bodies; the model does not prove a universal ABI rule or a closed-world target set.

### MUST NOT

- The initial mutable-image vptr target is never retained after the first explicit STORE.
- The pre-deallocation and reused-object field observations are not asserted to describe one live object.

## Unresolved frontiers

- **object_lifetime_may_have_changed** at `construct_destroy_reuse_image/O11` / G7 / context C5: An unresolved call separates repeated accesses to the same root. The later address may refer to a new lifetime, so prior object identity and vptr state are not carried forward.
- **object_lifetime_may_have_changed** at `construct_destroy_reuse_image/O17` / G9 / context C5: An unresolved call separates repeated accesses to the same root. The later address may refer to a new lifetime, so prior object identity and vptr state are not carried forward.
- **object_lifetime_may_have_changed** at `construct_destroy_reuse_image/O24` / G11 / context C5: An unresolved call separates repeated accesses to the same root. The later address may refer to a new lifetime, so prior object identity and vptr state are not carried forward.
- **unknown_store_aliases** at `construct_destroy_reuse_image/O1` / context C5: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **unknown_store_aliases** at `construct_destroy_reuse_image/O2` / context C5: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **unknown_store_aliases** at `construct_destroy_reuse_image/O11` / context C5: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **unknown_store_aliases** at `construct_destroy_reuse_image/O17` / context C5: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **unknown_store_aliases** at `construct_destroy_reuse_image/O24` / context C5: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **static_dispatch_runtime_memory_incomplete** at `construct_destroy_reuse_image/O16` / context C7: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **static_dispatch_runtime_memory_incomplete** at `construct_destroy_reuse_image/O22` / context C8: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **static_dispatch_runtime_memory_incomplete** at `construct_destroy_reuse_image/O31` / context C9: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **call_target_residual_unknown** at `construct_destroy_reuse_image/O10` / context C6: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_residual_unknown** at `construct_destroy_reuse_image/O16` / context C7: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_residual_unknown** at `construct_destroy_reuse_image/O22` / context C8: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_unresolved** at `construct_destroy_reuse_image/O23`: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_residual_unknown** at `construct_destroy_reuse_image/O31` / context C9: The call has an unresolved target alternative; known targets remain indexed separately.
