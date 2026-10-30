# OneMillionRepeatedSameShapeLoadsKeepDistinctProvenance

100000 Low-P-code functions each read the exact four-byte field at +0x20 from 10 independent pointer-register inputs. The fixture retains one operation provenance row per raw LOAD and uses three sampled copies to make the local traversal routes readable.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `repeated-shape-loads-one-million-v1` |
| Model identity | `psm-model-sha256-v24-b88de9efb47ea19d64ef1373dbad6ce97894b98c4a117ac2893dfed7adeeebf5` |
| Rule set | `program-semantic-model.rules.v44` |
| Global DFG target epoch | 782 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 100000 / 2400000 / 3600000 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 1000000 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 8300000 / 1000000 / 6000000 / 0 |
| Source instructions / exact encodings / observed bytes | 100000 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |
| Detail rows per section | Up to 16; oversized sections are evenly sampled |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `l7_repeated_load_reader_040750` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_064253` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_065656` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_017602` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_098485` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_023462` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_078492` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_085109` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_088905` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_083758` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_088073` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_008937` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_086087` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_005636` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_032652` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_070755` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

_Showing 16 evenly sampled rows out of 100000; model counts and test assertions cover the complete result._

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `l7_repeated_load_reader_040750` at `ram:0x6009f2e0` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_064253` at `ram:0x600fafd0` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_065656` at `ram:0x60100780` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_017602` at `ram:0x60044c20` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_098485` at `ram:0x60180b50` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_023462` at `ram:0x6005ba60` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_078492` at `ram:0x601329c0` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_085109` at `ram:0x6014c750` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_088905` at `ram:0x6015b490` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_083758` at `ram:0x601472e0` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_088073` at `ram:0x60158090` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_008937` at `ram:0x60022e90` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_086087` at `ram:0x60150470` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_005636` at `ram:0x60016040` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_032652` at `ram:0x6007f8c0` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_070755` at `ram:0x60114630` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |

_Showing 16 evenly sampled rows out of 100000; model counts and test assertions cover the complete result._

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function l7_repeated_load_reader_000000

Entry: `ram:0x60000000`; graph revision: 1; operations: 24; values: 36.

### Independent source-model oracle

```c
// Synthetic ABI fixture: 10 independent pointer register inputs.
// Each input p_i reads one uint32_t at p_i + 0x20; the sample consumers are shown below.
uint32_t first = *(uint32_t*)((char*)p_0 + 0x20);
uint32_t middle = *(uint32_t*)((char*)p_5 + 0x20);
uint32_t final = *(uint32_t*)((char*)p_9 + 0x20);
return 0;
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x60000000 | 0 | INT_ADD | unique:0x60000100:8 | register:0x1000:8, const:0x20:8 |
| ram:0x60000000 | 1 | LOAD | unique:0x60000108:4 | const:0x1:8, unique:0x60000100:8 |
| ram:0x60000000 | 2 | COPY | unique:0x60004000:4 | unique:0x60000108:4 |
| ram:0x60000000 | 3 | INT_ADD | unique:0x60000110:8 | register:0x1008:8, const:0x20:8 |
| ram:0x60000000 | 4 | LOAD | unique:0x60000118:4 | const:0x1:8, unique:0x60000110:8 |
| ram:0x60000000 | 5 | INT_ADD | unique:0x60000120:8 | register:0x1010:8, const:0x20:8 |
| ram:0x60000000 | 6 | LOAD | unique:0x60000128:4 | const:0x1:8, unique:0x60000120:8 |
| ram:0x60000000 | 7 | INT_ADD | unique:0x60000130:8 | register:0x1018:8, const:0x20:8 |
| ram:0x60000000 | 8 | LOAD | unique:0x60000138:4 | const:0x1:8, unique:0x60000130:8 |
| ram:0x60000000 | 9 | INT_ADD | unique:0x60000140:8 | register:0x1020:8, const:0x20:8 |
| ram:0x60000000 | 10 | LOAD | unique:0x60000148:4 | const:0x1:8, unique:0x60000140:8 |
| ram:0x60000000 | 11 | INT_ADD | unique:0x60000150:8 | register:0x1028:8, const:0x20:8 |
| ram:0x60000000 | 12 | LOAD | unique:0x60000158:4 | const:0x1:8, unique:0x60000150:8 |
| ram:0x60000000 | 13 | COPY | unique:0x60004014:4 | unique:0x60000158:4 |
| ram:0x60000000 | 14 | INT_ADD | unique:0x60000160:8 | register:0x1030:8, const:0x20:8 |
| ram:0x60000000 | 15 | LOAD | unique:0x60000168:4 | const:0x1:8, unique:0x60000160:8 |
| ram:0x60000000 | 16 | INT_ADD | unique:0x60000170:8 | register:0x1038:8, const:0x20:8 |
| ram:0x60000000 | 17 | LOAD | unique:0x60000178:4 | const:0x1:8, unique:0x60000170:8 |
| ram:0x60000000 | 18 | INT_ADD | unique:0x60000180:8 | register:0x1040:8, const:0x20:8 |
| ram:0x60000000 | 19 | LOAD | unique:0x60000188:4 | const:0x1:8, unique:0x60000180:8 |
| ram:0x60000000 | 20 | INT_ADD | unique:0x60000190:8 | register:0x1048:8, const:0x20:8 |
| ram:0x60000000 | 21 | LOAD | unique:0x60000198:4 | const:0x1:8, unique:0x60000190:8 |
| ram:0x60000000 | 22 | COPY | unique:0x60004024:4 | unique:0x60000198:4 |
| ram:0x60000000 | 23 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  ENTRY_F0 -->|entry e1| B_F0_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 32 | no |
| 2 | 5 | 4 bytes | read | 32 | no |
| 3 | 7 | 4 bytes | read | 32 | no |
| 4 | 9 | 4 bytes | read | 32 | no |
| 5 | 11 | 4 bytes | read | 32 | no |
| 6 | 13 | 4 bytes | read | 32 | no |
| 7 | 16 | 4 bytes | read | 32 | no |
| 8 | 18 | 4 bytes | read | 32 | no |
| 9 | 20 | 4 bytes | read | 32 | no |
| 10 | 22 | 4 bytes | read | 32 | no |

## Function l7_repeated_load_reader_050000

Entry: `ram:0x600c3500`; graph revision: 50001; operations: 24; values: 36.

### Independent source-model oracle

```c
// Synthetic ABI fixture: 10 independent pointer register inputs.
// Each input p_i reads one uint32_t at p_i + 0x20; the sample consumers are shown below.
uint32_t first = *(uint32_t*)((char*)p_0 + 0x20);
uint32_t middle = *(uint32_t*)((char*)p_5 + 0x20);
uint32_t final = *(uint32_t*)((char*)p_9 + 0x20);
return 0;
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x600c3500 | 0 | INT_ADD | unique:0x600c3600:8 | register:0x1000:8, const:0x20:8 |
| ram:0x600c3500 | 1 | LOAD | unique:0x600c3608:4 | const:0x1:8, unique:0x600c3600:8 |
| ram:0x600c3500 | 2 | COPY | unique:0x600c7500:4 | unique:0x600c3608:4 |
| ram:0x600c3500 | 3 | INT_ADD | unique:0x600c3610:8 | register:0x1008:8, const:0x20:8 |
| ram:0x600c3500 | 4 | LOAD | unique:0x600c3618:4 | const:0x1:8, unique:0x600c3610:8 |
| ram:0x600c3500 | 5 | INT_ADD | unique:0x600c3620:8 | register:0x1010:8, const:0x20:8 |
| ram:0x600c3500 | 6 | LOAD | unique:0x600c3628:4 | const:0x1:8, unique:0x600c3620:8 |
| ram:0x600c3500 | 7 | INT_ADD | unique:0x600c3630:8 | register:0x1018:8, const:0x20:8 |
| ram:0x600c3500 | 8 | LOAD | unique:0x600c3638:4 | const:0x1:8, unique:0x600c3630:8 |
| ram:0x600c3500 | 9 | INT_ADD | unique:0x600c3640:8 | register:0x1020:8, const:0x20:8 |
| ram:0x600c3500 | 10 | LOAD | unique:0x600c3648:4 | const:0x1:8, unique:0x600c3640:8 |
| ram:0x600c3500 | 11 | INT_ADD | unique:0x600c3650:8 | register:0x1028:8, const:0x20:8 |
| ram:0x600c3500 | 12 | LOAD | unique:0x600c3658:4 | const:0x1:8, unique:0x600c3650:8 |
| ram:0x600c3500 | 13 | COPY | unique:0x600c7514:4 | unique:0x600c3658:4 |
| ram:0x600c3500 | 14 | INT_ADD | unique:0x600c3660:8 | register:0x1030:8, const:0x20:8 |
| ram:0x600c3500 | 15 | LOAD | unique:0x600c3668:4 | const:0x1:8, unique:0x600c3660:8 |
| ram:0x600c3500 | 16 | INT_ADD | unique:0x600c3670:8 | register:0x1038:8, const:0x20:8 |
| ram:0x600c3500 | 17 | LOAD | unique:0x600c3678:4 | const:0x1:8, unique:0x600c3670:8 |
| ram:0x600c3500 | 18 | INT_ADD | unique:0x600c3680:8 | register:0x1040:8, const:0x20:8 |
| ram:0x600c3500 | 19 | LOAD | unique:0x600c3688:4 | const:0x1:8, unique:0x600c3680:8 |
| ram:0x600c3500 | 20 | INT_ADD | unique:0x600c3690:8 | register:0x1048:8, const:0x20:8 |
| ram:0x600c3500 | 21 | LOAD | unique:0x600c3698:4 | const:0x1:8, unique:0x600c3690:8 |
| ram:0x600c3500 | 22 | COPY | unique:0x600c7524:4 | unique:0x600c3698:4 |
| ram:0x600c3500 | 23 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 32 | no |
| 2 | 5 | 4 bytes | read | 32 | no |
| 3 | 7 | 4 bytes | read | 32 | no |
| 4 | 9 | 4 bytes | read | 32 | no |
| 5 | 11 | 4 bytes | read | 32 | no |
| 6 | 13 | 4 bytes | read | 32 | no |
| 7 | 16 | 4 bytes | read | 32 | no |
| 8 | 18 | 4 bytes | read | 32 | no |
| 9 | 20 | 4 bytes | read | 32 | no |
| 10 | 22 | 4 bytes | read | 32 | no |

## Function l7_repeated_load_reader_099999

Entry: `ram:0x601869f0`; graph revision: 100000; operations: 24; values: 36.

### Independent source-model oracle

```c
// Synthetic ABI fixture: 10 independent pointer register inputs.
// Each input p_i reads one uint32_t at p_i + 0x20; the sample consumers are shown below.
uint32_t first = *(uint32_t*)((char*)p_0 + 0x20);
uint32_t middle = *(uint32_t*)((char*)p_5 + 0x20);
uint32_t final = *(uint32_t*)((char*)p_9 + 0x20);
return 0;
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x601869f0 | 0 | INT_ADD | unique:0x60186af0:8 | register:0x1000:8, const:0x20:8 |
| ram:0x601869f0 | 1 | LOAD | unique:0x60186af8:4 | const:0x1:8, unique:0x60186af0:8 |
| ram:0x601869f0 | 2 | COPY | unique:0x6018a9f0:4 | unique:0x60186af8:4 |
| ram:0x601869f0 | 3 | INT_ADD | unique:0x60186b00:8 | register:0x1008:8, const:0x20:8 |
| ram:0x601869f0 | 4 | LOAD | unique:0x60186b08:4 | const:0x1:8, unique:0x60186b00:8 |
| ram:0x601869f0 | 5 | INT_ADD | unique:0x60186b10:8 | register:0x1010:8, const:0x20:8 |
| ram:0x601869f0 | 6 | LOAD | unique:0x60186b18:4 | const:0x1:8, unique:0x60186b10:8 |
| ram:0x601869f0 | 7 | INT_ADD | unique:0x60186b20:8 | register:0x1018:8, const:0x20:8 |
| ram:0x601869f0 | 8 | LOAD | unique:0x60186b28:4 | const:0x1:8, unique:0x60186b20:8 |
| ram:0x601869f0 | 9 | INT_ADD | unique:0x60186b30:8 | register:0x1020:8, const:0x20:8 |
| ram:0x601869f0 | 10 | LOAD | unique:0x60186b38:4 | const:0x1:8, unique:0x60186b30:8 |
| ram:0x601869f0 | 11 | INT_ADD | unique:0x60186b40:8 | register:0x1028:8, const:0x20:8 |
| ram:0x601869f0 | 12 | LOAD | unique:0x60186b48:4 | const:0x1:8, unique:0x60186b40:8 |
| ram:0x601869f0 | 13 | COPY | unique:0x6018aa04:4 | unique:0x60186b48:4 |
| ram:0x601869f0 | 14 | INT_ADD | unique:0x60186b50:8 | register:0x1030:8, const:0x20:8 |
| ram:0x601869f0 | 15 | LOAD | unique:0x60186b58:4 | const:0x1:8, unique:0x60186b50:8 |
| ram:0x601869f0 | 16 | INT_ADD | unique:0x60186b60:8 | register:0x1038:8, const:0x20:8 |
| ram:0x601869f0 | 17 | LOAD | unique:0x60186b68:4 | const:0x1:8, unique:0x60186b60:8 |
| ram:0x601869f0 | 18 | INT_ADD | unique:0x60186b70:8 | register:0x1040:8, const:0x20:8 |
| ram:0x601869f0 | 19 | LOAD | unique:0x60186b78:4 | const:0x1:8, unique:0x60186b70:8 |
| ram:0x601869f0 | 20 | INT_ADD | unique:0x60186b80:8 | register:0x1048:8, const:0x20:8 |
| ram:0x601869f0 | 21 | LOAD | unique:0x60186b88:4 | const:0x1:8, unique:0x60186b80:8 |
| ram:0x601869f0 | 22 | COPY | unique:0x6018aa14:4 | unique:0x60186b88:4 |
| ram:0x601869f0 | 23 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 32 | no |
| 2 | 5 | 4 bytes | read | 32 | no |
| 3 | 7 | 4 bytes | read | 32 | no |
| 4 | 9 | 4 bytes | read | 32 | no |
| 5 | 11 | 4 bytes | read | 32 | no |
| 6 | 13 | 4 bytes | read | 32 | no |
| 7 | 16 | 4 bytes | read | 32 | no |
| 8 | 18 | 4 bytes | read | 32 | no |
| 9 | 20 | 4 bytes | read | 32 | no |
| 10 | 22 | 4 bytes | read | 32 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O25 (F0/V2), O26 (F0/V3) |
| 19999 | O399996 (F6666/V13), O399997 (F6666/V14) |
| 39999 | O800005 (F13333/V2), O800006 (F13333/V3) |
| 59999 | O1199985 (F19999/V22), O1199986 (F19999/V23) |
| 79999 | O1599996 (F26666/V13), O1599997 (F26666/V14) |
| 99999 | O2000005 (F33333/V2), O2000006 (F33333/V3) |
| 119999 | O2399985 (F39999/V22), O2399986 (F39999/V23) |
| 139999 | O2799996 (F46666/V13), O2799997 (F46666/V14) |
| 159999 | O3200005 (F53333/V2), O3200006 (F53333/V3) |
| 179999 | O3599985 (F59999/V22), O3599986 (F59999/V23) |
| 199999 | O3999996 (F66666/V13), O3999997 (F66666/V14) |
| 219999 | O4400005 (F73333/V2), O4400006 (F73333/V3) |
| 239999 | O4799985 (F79999/V22), O4799986 (F79999/V23) |
| 259999 | O5199996 (F86666/V13), O5199997 (F86666/V14) |
| 279999 | O5600005 (F93333/V2), O5600006 (F93333/V3) |
| 299999 | O5999985 (F99999/V22), O5999986 (F99999/V23) |

_Showing 16 evenly sampled rows out of 300000; model counts and test assertions cover the complete result._

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O25, O26 | `copy.same-width.bits.v1` |
| 19999 | O399996, O399997 | `copy.same-width.bits.v1` |
| 39999 | O800005, O800006 | `copy.same-width.bits.v1` |
| 59999 | O1199985, O1199986 | `copy.same-width.bits.v1` |
| 79999 | O1599996, O1599997 | `copy.same-width.bits.v1` |
| 99999 | O2000005, O2000006 | `copy.same-width.bits.v1` |
| 119999 | O2399985, O2399986 | `copy.same-width.bits.v1` |
| 139999 | O2799996, O2799997 | `copy.same-width.bits.v1` |
| 159999 | O3200005, O3200006 | `copy.same-width.bits.v1` |
| 179999 | O3599985, O3599986 | `copy.same-width.bits.v1` |
| 199999 | O3999996, O3999997 | `copy.same-width.bits.v1` |
| 219999 | O4400005, O4400006 | `copy.same-width.bits.v1` |
| 239999 | O4799985, O4799986 | `copy.same-width.bits.v1` |
| 259999 | O5199996, O5199997 | `copy.same-width.bits.v1` |
| 279999 | O5600005, O5600006 | `copy.same-width.bits.v1` |
| 299999 | O5999985, O5999986 | `copy.same-width.bits.v1` |

_Showing 16 evenly sampled rows out of 300000; model counts and test assertions cover the complete result._

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G66666 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G133333 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G199999 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G266666 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G333333 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G399999 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G466666 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G533332 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G599999 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G666666 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G733332 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G799999 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G866665 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G933332 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G999999 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

_Showing 16 evenly sampled rows out of 1000000; model counts and test assertions cover the complete result._

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | 1000000 groups; sampled 16: G0, G66666, G133333, G199999, G266666, G333333, G399999, G466666, G533332, G599999, G666666, G733332, G799999, G866665, G933332, G999999, ... | 1 | yes | +0x20/4B / R | 1000000 supporting field rows; sampled 16: F0, F66666, F133333, F199999, F266666, F333333, F399999, F466666, F533332, F599999, F666666, F733332, F799999, F866665, F933332, F999999, ... |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G133333 | unknown origin | - | - | unknown |
| G266666 | unknown origin | - | - | unknown |
| G399999 | unknown origin | - | - | unknown |
| G533333 | unknown origin | - | - | unknown |
| G666666 | unknown origin | - | - | unknown |
| G799999 | unknown origin | - | - | unknown |
| G933332 | unknown origin | - | - | unknown |
| G1066666 | unknown origin | - | - | unknown |
| G1199999 | unknown origin | - | - | unknown |
| G1333332 | unknown origin | - | - | unknown |
| G1466665 | unknown origin | - | - | unknown |
| G1599999 | unknown origin | - | - | unknown |
| G1733332 | unknown origin | - | - | unknown |
| G1866665 | unknown origin | - | - | unknown |
| G1999999 | unknown origin | - | - | unknown |

_Showing 16 evenly sampled rows out of 2000000; model counts and test assertions cover the complete result._

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|
| `O47 (F0 / V24)` | data pointer | 64 bits | lower alternative | none | must | C0 / `true` | `O1 (F0 / op2)` |
| `O599984 (F9999 / V21)` | data pointer | 64 bits | upper requirement | none | must | C9999 / `true` | `O599961 (F9999 / op22)` |
| `O1199984 (F19999 / V21)` | data pointer | 64 bits | upper requirement | none | must | C19999 / `true` | `O1199961 (F19999 / op22)` |
| `O1799984 (F29999 / V21)` | data pointer | 64 bits | upper requirement | none | must | C29999 / `true` | `O1799961 (F29999 / op22)` |
| `O2399984 (F39999 / V21)` | data pointer | 64 bits | upper requirement | none | must | C39999 / `true` | `O2399961 (F39999 / op22)` |
| `O2999984 (F49999 / V21)` | data pointer | 64 bits | upper requirement | none | must | C49999 / `true` | `O2999961 (F49999 / op22)` |
| `O3599984 (F59999 / V21)` | data pointer | 64 bits | upper requirement | none | must | C59999 / `true` | `O3599961 (F59999 / op22)` |
| `O4199984 (F69999 / V21)` | data pointer | 64 bits | upper requirement | none | must | C69999 / `true` | `O4199961 (F69999 / op22)` |
| `O4799984 (F79999 / V21)` | data pointer | 64 bits | upper requirement | none | must | C79999 / `true` | `O4799961 (F79999 / op22)` |
| `O5399984 (F89999 / V21)` | data pointer | 64 bits | upper requirement | none | must | C89999 / `true` | `O5399961 (F89999 / op22)` |
| `O5999984 (F99999 / V21)` | data pointer | 64 bits | upper requirement | none | must | C99999 / `true` | `O5999961 (F99999 / op22)` |
| `O2399984 (F39999 / V21)` | data pointer | 64 bits | upper requirement | read pointee | must | C39999 / `true` | `O2399961 (F39999 / op22)` |
| `O4799984 (F79999 / V21)` | data pointer | 64 bits | upper requirement | read pointee | must | C79999 / `true` | `O4799961 (F79999 / op22)` |
| `O1199998 (F19999 / V35)` | data pointer | 64 bits | upper requirement | read pointee | must | C19999 / `true` | `O1199961 (F19999 / op22)` |
| `O3599998 (F59999 / V35)` | data pointer | 64 bits | upper requirement | read pointee | must | C59999 / `true` | `O3599961 (F59999 / op22)` |
| `O5999998 (F99999 / V35)` | data pointer | 64 bits | upper requirement | read pointee | must | C99999 / `true` | `O5999961 (F99999 / op22)` |

_Showing 16 evenly sampled rows out of 6000000; model counts and test assertions cover the complete result._

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| - | - | - | - | - | - | - | No typed edge atoms | - | - | - | unknown |

_Showing 16 evenly sampled rows out of 1100000; model counts and test assertions cover the complete result._

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

The diagram and following table show 16 evenly sampled relations out of 8300000; all relations remain included in the manifest counts and assertions.

```mermaid
flowchart LR
  O24["F0 / V1"]
  O47["F0 / V24"]
  O148838["F2480 / V15"]
  O148855["F2480 / V32"]
  O920922["F15348 / V19"]
  O920928["F15348 / V25"]
  O1400009["F23333 / V6"]
  O1400031["F23333 / V28"]
  O1693045["F28217 / V2"]
  O1693069["F28217 / V26"]
  O2039984["F33999 / V21"]
  O2039998["F33999 / V35"]
  O2465130["F41085 / V7"]
  O2465149["F41085 / V26"]
  O2679995["F44666 / V12"]
  O2680014["F44666 / V31"]
  O3237213["F53953 / V10"]
  O3237214["F53953 / V11"]
  O3320011["F55333 / V8"]
  O3320032["F55333 / V29"]
  O4009298["F66821 / V15"]
  O4009299["F66821 / V16"]
  O4719995["F78666 / V12"]
  O4720014["F78666 / V31"]
  O4781384["F79689 / V21"]
  O4781388["F79689 / V25"]
  O5360009["F89333 / V6"]
  O5360031["F89333 / V28"]
  O5553507["F92558 / V4"]
  O5553530["F92558 / V27"]
  O5999984["F99999 / V21"]
  O5999998["F99999 / V35"]
  O47 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O24
  O3320032 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c55333 / boundary O3319988| O3320011
  O148855 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O148814| O148838
  O920928 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O920898| O920922
  O1693069 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1693021| O1693045
  O2465149 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2465106| O2465130
  O3237213 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O3237190| O3237214
  O4009298 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4009275| O4009299
  O4781388 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4781360| O4781384
  O5553530 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5553483| O5553507
  O1400031 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c23333 / boundary O1399986| O1400009
  O4720014 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c78666 / boundary O4719972| O4719995
  O2039998 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c33999 / boundary O2039960| O2039984
  O5360031 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c89333 / boundary O5359985| O5360009
  O2680014 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c44666 / boundary O2679971| O2679995
  O5999998 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c99999 / boundary O5999960| O5999984
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O47 | unspecified | O24 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +32 bytes | address calculation | O3320032 | unspecified | O3320011 | unspecified | 55333 | `true` | must | 3319988 |
| computed dependency | address calculation | O148855 | unspecified | O148838 | unspecified | - | `true` | may | 148814 |
| computed dependency | address calculation | O920928 | unspecified | O920922 | unspecified | - | `true` | may | 920898 |
| computed dependency | memory load | O1693069 | unspecified | O1693045 | unspecified | - | `true` | may | 1693021 |
| computed dependency | memory load | O2465149 | unspecified | O2465130 | unspecified | - | `true` | may | 2465106 |
| computed dependency | memory load | O3237213 | unspecified | O3237214 | unspecified | - | `true` | may | 3237190 |
| computed dependency | memory load | O4009298 | unspecified | O4009299 | unspecified | - | `true` | may | 4009275 |
| computed dependency | address calculation | O4781388 | unspecified | O4781384 | unspecified | - | `true` | may | 4781360 |
| computed dependency | address calculation | O5553530 | unspecified | O5553507 | unspecified | - | `true` | may | 5553483 |
| subobject / delta +32 bytes | address calculation | O1400031 | unspecified | O1400009 | unspecified | 23333 | `true` | must | 1399986 |
| subobject / delta +32 bytes | address calculation | O4720014 | unspecified | O4719995 | unspecified | 78666 | `true` | must | 4719972 |
| address expression / delta +32 bytes | address calculation | O2039998 | unspecified | O2039984 | unspecified | 33999 | `true` | must | 2039960 |
| address expression / delta +32 bytes | address calculation | O5360031 | unspecified | O5360009 | unspecified | 89333 | `true` | must | 5359985 |
| subobject / delta +32 bytes | address calculation | O2680014 | unspecified | O2679995 | unspecified | 44666 | `true` | must | 2679971 |
| subobject / delta +32 bytes | address calculation | O5999998 | unspecified | O5999984 | unspecified | 99999 | `true` | must | 5999960 |

## Independent machine oracle

### MUST

- Every raw LOAD maps to one exact +0x20/4-byte field row with a distinct source operation occurrence.
- Every pointer argument owns a separate object group even though all groups share one observed-layout shape.

### MAY

- The one-million case fits the one-million-candidate type-slot index without a budget frontier.
- Three sampled DFG traversals follow their LOAD address inputs and local COPY consumer.

### MUST NOT

- Matching access paths merge object groups or prove SameType.
- A shared shape candidate replaces field-operation provenance.

## Unresolved frontiers

No unresolved frontiers were returned.

## L7: repeated access shape with independent operation provenance

The model contains **1000000** field rows from **100000** functions. All rows use a four-byte read at `+0x20`, yet each row retains its own LOAD occurrence and object group. One observed-layout candidate summarizes the common shape; the sampled routes below remain function-local.

```mermaid
flowchart LR
S["Observed shape #0<br/>read +0x20 / 4 bytes"]
F0["Field row from l7_repeated_load_reader_000000 / object group #478640 / LOAD access #1"] --> G0["Independent object group"]
F1["Field row from l7_repeated_load_reader_050000 / object group #318875 / LOAD access #6"] --> G1["Independent object group"]
F2["Field row from l7_repeated_load_reader_099999 / object group #13339 / LOAD access #10"] --> G2["Independent object group"]
G0 -->|layout candidate only| S
G1 -->|layout candidate only| S
G2 -->|layout candidate only| S
``
