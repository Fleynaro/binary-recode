# OneThousandRepeatedSameShapeLoadsKeepDistinctProvenance

100 Low-P-code functions each read the exact four-byte field at +0x20 from 10 independent pointer-register inputs. The fixture retains one operation provenance row per raw LOAD and uses three sampled copies to make the local traversal routes readable.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `repeated-shape-loads-one-thousand-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 100 / 2400 / 3600 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 1000 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 8300 / 1000 / 6000 / 0 |
| Source instructions / exact encodings / observed bytes | 100 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |
| Detail rows per section | Up to 16; oversized sections are evenly sampled |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `l7_repeated_load_reader_000023` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_000019` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_000097` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_000099` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_000048` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_000027` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_000034` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_000058` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_000013` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_000081` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_000079` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_000035` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_000066` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_000073` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_000025` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l7_repeated_load_reader_000067` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

_Showing 16 evenly sampled rows out of 100; model counts and test assertions cover the complete result._

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `l7_repeated_load_reader_000023` at `ram:0x60000170` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_000019` at `ram:0x60000130` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_000097` at `ram:0x60000610` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_000099` at `ram:0x60000630` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_000048` at `ram:0x60000300` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_000027` at `ram:0x600001b0` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_000034` at `ram:0x60000220` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_000058` at `ram:0x600003a0` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_000013` at `ram:0x600000d0` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_000081` at `ram:0x60000510` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_000079` at `ram:0x600004f0` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_000035` at `ram:0x60000230` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_000066` at `ram:0x60000420` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_000073` at `ram:0x60000490` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_000025` at `ram:0x60000190` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |
| `l7_repeated_load_reader_000067` at `ram:0x60000430` | unknown | psm-repeated-loads-10-register-arguments.v1 (psm-synthetic-test)<br/>arguments: 0:integer/pointer@register:0x1000:8, 1:integer/pointer@register:0x1008:8, 2:integer/pointer@register:0x1010:8, 3:integer/pointer@register:0x1018:8, 4:integer/pointer@register:0x1020:8, 5:integer/pointer@register:0x1028:8, 6:integer/pointer@register:0x1030:8, 7:integer/pointer@register:0x1038:8, 8:integer/pointer@register:0x1040:8, 9:integer/pointer@register:0x1048:8<br/>returns: none<br/>preserved: none<br/>shadow: 0 B; first stack argument: +0 B; alignment: 8 B; variadic FP mirror: no | unknown |

_Showing 16 evenly sampled rows out of 100; model counts and test assertions cover the complete result._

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

## Function l7_repeated_load_reader_000050

Entry: `ram:0x60000320`; graph revision: 51; operations: 24; values: 36.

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
| ram:0x60000320 | 0 | INT_ADD | unique:0x60000420:8 | register:0x1000:8, const:0x20:8 |
| ram:0x60000320 | 1 | LOAD | unique:0x60000428:4 | const:0x1:8, unique:0x60000420:8 |
| ram:0x60000320 | 2 | COPY | unique:0x60004320:4 | unique:0x60000428:4 |
| ram:0x60000320 | 3 | INT_ADD | unique:0x60000430:8 | register:0x1008:8, const:0x20:8 |
| ram:0x60000320 | 4 | LOAD | unique:0x60000438:4 | const:0x1:8, unique:0x60000430:8 |
| ram:0x60000320 | 5 | INT_ADD | unique:0x60000440:8 | register:0x1010:8, const:0x20:8 |
| ram:0x60000320 | 6 | LOAD | unique:0x60000448:4 | const:0x1:8, unique:0x60000440:8 |
| ram:0x60000320 | 7 | INT_ADD | unique:0x60000450:8 | register:0x1018:8, const:0x20:8 |
| ram:0x60000320 | 8 | LOAD | unique:0x60000458:4 | const:0x1:8, unique:0x60000450:8 |
| ram:0x60000320 | 9 | INT_ADD | unique:0x60000460:8 | register:0x1020:8, const:0x20:8 |
| ram:0x60000320 | 10 | LOAD | unique:0x60000468:4 | const:0x1:8, unique:0x60000460:8 |
| ram:0x60000320 | 11 | INT_ADD | unique:0x60000470:8 | register:0x1028:8, const:0x20:8 |
| ram:0x60000320 | 12 | LOAD | unique:0x60000478:4 | const:0x1:8, unique:0x60000470:8 |
| ram:0x60000320 | 13 | COPY | unique:0x60004334:4 | unique:0x60000478:4 |
| ram:0x60000320 | 14 | INT_ADD | unique:0x60000480:8 | register:0x1030:8, const:0x20:8 |
| ram:0x60000320 | 15 | LOAD | unique:0x60000488:4 | const:0x1:8, unique:0x60000480:8 |
| ram:0x60000320 | 16 | INT_ADD | unique:0x60000490:8 | register:0x1038:8, const:0x20:8 |
| ram:0x60000320 | 17 | LOAD | unique:0x60000498:4 | const:0x1:8, unique:0x60000490:8 |
| ram:0x60000320 | 18 | INT_ADD | unique:0x600004a0:8 | register:0x1040:8, const:0x20:8 |
| ram:0x60000320 | 19 | LOAD | unique:0x600004a8:4 | const:0x1:8, unique:0x600004a0:8 |
| ram:0x60000320 | 20 | INT_ADD | unique:0x600004b0:8 | register:0x1048:8, const:0x20:8 |
| ram:0x60000320 | 21 | LOAD | unique:0x600004b8:4 | const:0x1:8, unique:0x600004b0:8 |
| ram:0x60000320 | 22 | COPY | unique:0x60004344:4 | unique:0x600004b8:4 |
| ram:0x60000320 | 23 | RETURN | - | const:0x0:8 |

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

## Function l7_repeated_load_reader_000099

Entry: `ram:0x60000630`; graph revision: 100; operations: 24; values: 36.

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
| ram:0x60000630 | 0 | INT_ADD | unique:0x60000730:8 | register:0x1000:8, const:0x20:8 |
| ram:0x60000630 | 1 | LOAD | unique:0x60000738:4 | const:0x1:8, unique:0x60000730:8 |
| ram:0x60000630 | 2 | COPY | unique:0x60004630:4 | unique:0x60000738:4 |
| ram:0x60000630 | 3 | INT_ADD | unique:0x60000740:8 | register:0x1008:8, const:0x20:8 |
| ram:0x60000630 | 4 | LOAD | unique:0x60000748:4 | const:0x1:8, unique:0x60000740:8 |
| ram:0x60000630 | 5 | INT_ADD | unique:0x60000750:8 | register:0x1010:8, const:0x20:8 |
| ram:0x60000630 | 6 | LOAD | unique:0x60000758:4 | const:0x1:8, unique:0x60000750:8 |
| ram:0x60000630 | 7 | INT_ADD | unique:0x60000760:8 | register:0x1018:8, const:0x20:8 |
| ram:0x60000630 | 8 | LOAD | unique:0x60000768:4 | const:0x1:8, unique:0x60000760:8 |
| ram:0x60000630 | 9 | INT_ADD | unique:0x60000770:8 | register:0x1020:8, const:0x20:8 |
| ram:0x60000630 | 10 | LOAD | unique:0x60000778:4 | const:0x1:8, unique:0x60000770:8 |
| ram:0x60000630 | 11 | INT_ADD | unique:0x60000780:8 | register:0x1028:8, const:0x20:8 |
| ram:0x60000630 | 12 | LOAD | unique:0x60000788:4 | const:0x1:8, unique:0x60000780:8 |
| ram:0x60000630 | 13 | COPY | unique:0x60004644:4 | unique:0x60000788:4 |
| ram:0x60000630 | 14 | INT_ADD | unique:0x60000790:8 | register:0x1030:8, const:0x20:8 |
| ram:0x60000630 | 15 | LOAD | unique:0x60000798:4 | const:0x1:8, unique:0x60000790:8 |
| ram:0x60000630 | 16 | INT_ADD | unique:0x600007a0:8 | register:0x1038:8, const:0x20:8 |
| ram:0x60000630 | 17 | LOAD | unique:0x600007a8:4 | const:0x1:8, unique:0x600007a0:8 |
| ram:0x60000630 | 18 | INT_ADD | unique:0x600007b0:8 | register:0x1040:8, const:0x20:8 |
| ram:0x60000630 | 19 | LOAD | unique:0x600007b8:4 | const:0x1:8, unique:0x600007b0:8 |
| ram:0x60000630 | 20 | INT_ADD | unique:0x600007c0:8 | register:0x1048:8, const:0x20:8 |
| ram:0x60000630 | 21 | LOAD | unique:0x600007c8:4 | const:0x1:8, unique:0x600007c0:8 |
| ram:0x60000630 | 22 | COPY | unique:0x60004654:4 | unique:0x600007c8:4 |
| ram:0x60000630 | 23 | RETURN | - | const:0x0:8 |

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
| 19 | O396 (F6/V13), O397 (F6/V14) |
| 39 | O805 (F13/V2), O806 (F13/V3) |
| 59 | O1185 (F19/V22), O1186 (F19/V23) |
| 79 | O1596 (F26/V13), O1597 (F26/V14) |
| 99 | O2005 (F33/V2), O2006 (F33/V3) |
| 119 | O2385 (F39/V22), O2386 (F39/V23) |
| 139 | O2796 (F46/V13), O2797 (F46/V14) |
| 159 | O3205 (F53/V2), O3206 (F53/V3) |
| 179 | O3585 (F59/V22), O3586 (F59/V23) |
| 199 | O3996 (F66/V13), O3997 (F66/V14) |
| 219 | O4405 (F73/V2), O4406 (F73/V3) |
| 239 | O4785 (F79/V22), O4786 (F79/V23) |
| 259 | O5196 (F86/V13), O5197 (F86/V14) |
| 279 | O5605 (F93/V2), O5606 (F93/V3) |
| 299 | O5985 (F99/V22), O5986 (F99/V23) |

_Showing 16 evenly sampled rows out of 300; model counts and test assertions cover the complete result._

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O25, O26 | `copy.same-width.bits.v1` |
| 19 | O396, O397 | `copy.same-width.bits.v1` |
| 39 | O805, O806 | `copy.same-width.bits.v1` |
| 59 | O1185, O1186 | `copy.same-width.bits.v1` |
| 79 | O1596, O1597 | `copy.same-width.bits.v1` |
| 99 | O2005, O2006 | `copy.same-width.bits.v1` |
| 119 | O2385, O2386 | `copy.same-width.bits.v1` |
| 139 | O2796, O2797 | `copy.same-width.bits.v1` |
| 159 | O3205, O3206 | `copy.same-width.bits.v1` |
| 179 | O3585, O3586 | `copy.same-width.bits.v1` |
| 199 | O3996, O3997 | `copy.same-width.bits.v1` |
| 219 | O4405, O4406 | `copy.same-width.bits.v1` |
| 239 | O4785, O4786 | `copy.same-width.bits.v1` |
| 259 | O5196, O5197 | `copy.same-width.bits.v1` |
| 279 | O5605, O5606 | `copy.same-width.bits.v1` |
| 299 | O5985, O5986 | `copy.same-width.bits.v1` |

_Showing 16 evenly sampled rows out of 300; model counts and test assertions cover the complete result._

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G66 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G133 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G199 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G266 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G333 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G399 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G466 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G532 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G599 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G666 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G732 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G799 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G865 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G932 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G999 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

_Showing 16 evenly sampled rows out of 1000; model counts and test assertions cover the complete result._

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | 1000 groups; sampled 16: G0, G66, G133, G199, G266, G333, G399, G466, G532, G599, G666, G732, G799, G865, G932, G999, ... | 1 | yes | +0x20/4B / R | 1000 supporting field rows; sampled 16: F0, F66, F133, F199, F266, F333, F399, F466, F532, F599, F666, F732, F799, F865, F932, F999, ... |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G133 | unknown origin | - | - | unknown |
| G266 | unknown origin | - | - | unknown |
| G399 | unknown origin | - | - | unknown |
| G533 | unknown origin | - | - | unknown |
| G666 | unknown origin | - | - | unknown |
| G799 | unknown origin | - | - | unknown |
| G932 | unknown origin | - | - | unknown |
| G1066 | unknown origin | - | - | unknown |
| G1199 | unknown origin | - | - | unknown |
| G1332 | unknown origin | - | - | unknown |
| G1465 | unknown origin | - | - | unknown |
| G1599 | unknown origin | - | - | unknown |
| G1732 | unknown origin | - | - | unknown |
| G1865 | unknown origin | - | - | unknown |
| G1999 | unknown origin | - | - | unknown |

_Showing 16 evenly sampled rows out of 2000; model counts and test assertions cover the complete result._

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O47 (F0 / V24)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (F0 / op2)` |
| `O584 (F9 / V21)` | data pointer | 64 bits | whole value | upper requirement | none | must | C9 / `true` | `O561 (F9 / op22)` |
| `O1184 (l7_repeated_load_reader_000099 / V21)` | data pointer | 64 bits | whole value | upper requirement | none | must | C19 / `true` | `O1161 (l7_repeated_load_reader_000099 / op22)` |
| `O1784 (F29 / V21)` | data pointer | 64 bits | whole value | upper requirement | none | must | C29 / `true` | `O1761 (F29 / op22)` |
| `O2384 (F39 / V21)` | data pointer | 64 bits | whole value | upper requirement | none | must | C39 / `true` | `O2361 (F39 / op22)` |
| `O2984 (l7_repeated_load_reader_000000 / V21)` | data pointer | 64 bits | whole value | upper requirement | none | must | C49 / `true` | `O2961 (l7_repeated_load_reader_000000 / op22)` |
| `O3584 (F59 / V21)` | data pointer | 64 bits | whole value | upper requirement | none | must | C59 / `true` | `O3561 (F59 / op22)` |
| `O4184 (F69 / V21)` | data pointer | 64 bits | whole value | upper requirement | none | must | C69 / `true` | `O4161 (F69 / op22)` |
| `O4784 (F79 / V21)` | data pointer | 64 bits | whole value | upper requirement | none | must | C79 / `true` | `O4761 (F79 / op22)` |
| `O5384 (F89 / V21)` | data pointer | 64 bits | whole value | upper requirement | none | must | C89 / `true` | `O5361 (F89 / op22)` |
| `O5984 (F99 / V21)` | data pointer | 64 bits | whole value | upper requirement | none | must | C99 / `true` | `O5961 (F99 / op22)` |
| `O2384 (F39 / V21)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C39 / `true` | `O2361 (F39 / op22)` |
| `O4784 (F79 / V21)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C79 / `true` | `O4761 (F79 / op22)` |
| `O1198 (l7_repeated_load_reader_000099 / V35)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C19 / `true` | `O1161 (l7_repeated_load_reader_000099 / op22)` |
| `O3598 (F59 / V35)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C59 / `true` | `O3561 (F59 / op22)` |
| `O5998 (F99 / V35)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C99 / `true` | `O5961 (F99 / op22)` |

_Showing 16 evenly sampled rows out of 6000; model counts and test assertions cover the complete result._

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| - | - | - | - | - | - | - | No typed edge atoms | - | - | - | unknown |

_Showing 16 evenly sampled rows out of 1100; model counts and test assertions cover the complete result._

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

The diagram and following table show 16 evenly sampled relations out of 8300; all relations remain included in the manifest counts and assertions.

```mermaid
flowchart LR
  O24["F0 / V1"]
  O47["F0 / V24"]
  O153["F2 / V10"]
  O154["F2 / V11"]
  O931["F15 / V8"]
  O948["F15 / V25"]
  O1409["F23 / V6"]
  O1431["F23 / V28"]
  O1709["F28 / V6"]
  O1731["F28 / V28"]
  O2024["F33 / V21"]
  O2038["F33 / V35"]
  O2484["F41 / V1"]
  O2485["F41 / V2"]
  O2675["F44 / V12"]
  O2694["F44 / V31"]
  O3225["F53 / V22"]
  O3229["F53 / V26"]
  O3331["F55 / V8"]
  O3352["F55 / V29"]
  O4002["F66 / V19"]
  O4017["F66 / V34"]
  O4715["F78 / V12"]
  O4734["F78 / V31"]
  O4778["F79 / V15"]
  O4779["F79 / V16"]
  O5369["F89 / V6"]
  O5391["F89 / V28"]
  O5556["F92 / V13"]
  O5569["F92 / V26"]
  O5984["F99 / V21"]
  O5998["F99 / V35"]
  O47 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O24
  O3352 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c55 / boundary O3308| O3331
  O153 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O130| O154
  O948 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O907| O931
  O1731 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1685| O1709
  O2484 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2461| O2485
  O3229 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O3201| O3225
  O4017 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3978| O4002
  O4778 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4755| O4779
  O5569 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O5532| O5556
  O1431 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c23 / boundary O1386| O1409
  O4734 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c78 / boundary O4692| O4715
  O2038 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c33 / boundary O2000| O2024
  O5391 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c89 / boundary O5345| O5369
  O2694 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c44 / boundary O2651| O2675
  O5998 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c99 / boundary O5960| O5984
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O47 | unspecified | O24 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +32 bytes | address calculation | O3352 | unspecified | O3331 | unspecified | 55 | `true` | must | 3308 |
| computed dependency | memory load | O153 | unspecified | O154 | unspecified | - | `true` | may | 130 |
| computed dependency | address calculation | O948 | unspecified | O931 | unspecified | - | `true` | may | 907 |
| computed dependency | address calculation | O1731 | unspecified | O1709 | unspecified | - | `true` | may | 1685 |
| computed dependency | memory load | O2484 | unspecified | O2485 | unspecified | - | `true` | may | 2461 |
| computed dependency | memory load | O3229 | unspecified | O3225 | unspecified | - | `true` | may | 3201 |
| computed dependency | address calculation | O4017 | unspecified | O4002 | unspecified | - | `true` | may | 3978 |
| computed dependency | memory load | O4778 | unspecified | O4779 | unspecified | - | `true` | may | 4755 |
| computed dependency | memory load | O5569 | unspecified | O5556 | unspecified | - | `true` | may | 5532 |
| subobject / delta +32 bytes | address calculation | O1431 | unspecified | O1409 | unspecified | 23 | `true` | must | 1386 |
| subobject / delta +32 bytes | address calculation | O4734 | unspecified | O4715 | unspecified | 78 | `true` | must | 4692 |
| address expression / delta +32 bytes | address calculation | O2038 | unspecified | O2024 | unspecified | 33 | `true` | must | 2000 |
| address expression / delta +32 bytes | address calculation | O5391 | unspecified | O5369 | unspecified | 89 | `true` | must | 5345 |
| subobject / delta +32 bytes | address calculation | O2694 | unspecified | O2675 | unspecified | 44 | `true` | must | 2651 |
| subobject / delta +32 bytes | address calculation | O5998 | unspecified | O5984 | unspecified | 99 | `true` | must | 5960 |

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

The model contains **1000** field rows from **100** functions. All rows use a four-byte read at `+0x20`, yet each row retains its own LOAD occurrence and object group. One observed-layout candidate summarizes the common shape; the sampled routes below remain function-local.

```mermaid
flowchart LR
S["Observed shape #0<br/>read +0x20 / 4 bytes"]
F0["Field row from l7_repeated_load_reader_000000 / object group #490 / LOAD access #1"] --> G0["Independent object group"]
F1["Field row from l7_repeated_load_reader_000050 / object group #845 / LOAD access #6"] --> G1["Independent object group"]
F2["Field row from l7_repeated_load_reader_000099 / object group #199 / LOAD access #10"] --> G2["Independent object group"]
G0 -->|layout candidate only| S
G1 -->|layout candidate only| S
G2 -->|layout candidate only| S
``
