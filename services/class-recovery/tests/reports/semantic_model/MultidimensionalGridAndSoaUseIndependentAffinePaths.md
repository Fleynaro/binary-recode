# MultidimensionalGridAndSoaUseIndependentAffinePaths

A bounded 16-byte AoS record uses an exact zero-extended shift; a wrapping 32-bit shift remains opaque; and a separate 20-byte record uses an exact strength-reduced shift/add/multiply chain. A two-dimensional grid retains independent row and column strides, while three bounded SOA lanes remain separate owners.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `s1-11-aos-grid-soa-strength-reduced-v3` |
| Global DFG target epoch | 5 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 5 / 72 / 103 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 15 / 3 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 172 / 18 / 148 / 7 |
| Source instructions / exact encodings / observed bytes | 17 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `struct_of_arrays_reader` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `wrapped_shift_reader` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `two_dimensional_grid_reader` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `strength_reduced_stride_reader` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `particle_batch_reader` | 0 / 5 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `struct_of_arrays_reader` at `ram:0x933100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `wrapped_shift_reader` at `ram:0x932f40` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `two_dimensional_grid_reader` at `ram:0x933000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `strength_reduced_stride_reader` at `ram:0x932f80` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `particle_batch_reader` at `ram:0x932f00` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function particle_batch_reader

Entry: `ram:0x932f00`; graph revision: 1; operations: 19; values: 25.

### Independent source-model oracle

```c
struct Particle {
    float x;
    float y;
    float z;
    unsigned int flags;
};
struct ParticleBatch {
    unsigned int count;
    unsigned int reserved_04;
    unsigned char reserved_08[8];
    Particle elements[];
};
void update_particle(ParticleBatch *batch, unsigned int i) {
    if (i < batch->count && i < 32) {
        (void)batch->elements[i].z;
        batch->elements[i].flags |= 1;
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x932f00 | 0 | INT_ADD | unique:0x933000:8 | register:0x8:8, const:0x0:8 |
| ram:0x932f00 | 1 | LOAD | unique:0x933008:4 | const:0x1:8, unique:0x933000:8 |
| ram:0x932f00 | 2 | INT_LESS | unique:0x933010:1 | register:0x10:4, unique:0x933008:4 |
| ram:0x932f00 | 3 | CBRANCH | - | const:0x932f02:8, unique:0x933010:1 |
| ram:0x932f01 | 0 | RETURN | - | const:0x0:8 |
| ram:0x932f02 | 0 | INT_LESS | unique:0x933018:1 | register:0x10:4, const:0x20:4 |
| ram:0x932f02 | 1 | CBRANCH | - | const:0x932f04:8, unique:0x933018:1 |
| ram:0x932f03 | 0 | RETURN | - | const:0x0:8 |
| ram:0x932f04 | 0 | INT_ZEXT | unique:0x933100:8 | register:0x10:4 |
| ram:0x932f04 | 1 | INT_LEFT | unique:0x933108:8 | unique:0x933100:8, const:0x4:8 |
| ram:0x932f04 | 2 | INT_ADD | unique:0x933110:8 | register:0x8:8, const:0x10:8 |
| ram:0x932f04 | 3 | INT_ADD | unique:0x933118:8 | unique:0x933110:8, unique:0x933108:8 |
| ram:0x932f04 | 4 | INT_ADD | unique:0x933120:8 | unique:0x933118:8, const:0x8:8 |
| ram:0x932f04 | 5 | LOAD | unique:0x933128:4 | const:0x1:8, unique:0x933120:8 |
| ram:0x932f04 | 6 | INT_ADD | unique:0x933130:8 | unique:0x933118:8, const:0xc:8 |
| ram:0x932f04 | 7 | LOAD | unique:0x933138:4 | const:0x1:8, unique:0x933130:8 |
| ram:0x932f04 | 8 | INT_OR | unique:0x933140:4 | unique:0x933138:4, const:0x1:4 |
| ram:0x932f04 | 9 | STORE | - | const:0x1:8, unique:0x933130:8, unique:0x933140:4 |
| ram:0x932f04 | 10 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  B_F0_5["block 5"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_3
  B_F0_1 -->|e3 / guarded| B_F0_2
  B_F0_3 -->|e4 / guarded| B_F0_5
  B_F0_3 -->|e5 / guarded| B_F0_4
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `register:16:4 <u value:v2[unique:9646088:4]` | no |
| 3 | 1 | 2 | `register:16:4 >=u value:v2[unique:9646088:4]` | no |
| 4 | 3 | 5 | `register:16:4 <u const:32:4` | no |
| 5 | 3 | 4 | `register:16:4 >=u const:32:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 0 | no |
| 2 | 14 | 4 bytes | read | unknown | no |
| 3 | 16 | 4 bytes | read | unknown | no |
| 4 | 18 | 4 bytes | write | unknown | no |

## Function wrapped_shift_reader

Entry: `ram:0x932f40`; graph revision: 2; operations: 7; values: 13.

### Independent source-model oracle

```c
void read_after_wrapping_shift(unsigned char *base, unsigned int i) {
    unsigned int wrapped = i << 4;
    (void)*(unsigned int *)(base + 0x10 + (unsigned long long)wrapped + 8);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x932f40 | 0 | INT_LEFT | unique:0x933040:4 | register:0x10:4, const:0x4:4 |
| ram:0x932f40 | 1 | INT_ZEXT | unique:0x933048:8 | unique:0x933040:4 |
| ram:0x932f40 | 2 | INT_ADD | unique:0x933050:8 | register:0x8:8, const:0x10:8 |
| ram:0x932f40 | 3 | INT_ADD | unique:0x933058:8 | unique:0x933050:8, unique:0x933048:8 |
| ram:0x932f40 | 4 | INT_ADD | unique:0x933060:8 | unique:0x933058:8, const:0x8:8 |
| ram:0x932f40 | 5 | LOAD | unique:0x933068:4 | const:0x1:8, unique:0x933060:8 |
| ram:0x932f40 | 6 | RETURN | - | const:0x0:8 |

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
| 1 | 6 | 4 bytes | read | unknown | no |

## Function strength_reduced_stride_reader

Entry: `ram:0x932f80`; graph revision: 3; operations: 14; values: 20.

### Independent source-model oracle

```c
struct StrideTwentyRecord {
    unsigned char prefix[8];
    unsigned int value;
    unsigned char tail[8];
};
struct StrideTwentyBatch {
    unsigned int count;
    unsigned char padding[12];
    StrideTwentyRecord records[];
};
void read_stride_twenty(StrideTwentyBatch *batch, unsigned int i) {
    if (i < batch->count) (void)batch->records[i].value;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x932f80 | 0 | INT_ADD | unique:0x933080:8 | register:0x8:8, const:0x0:8 |
| ram:0x932f80 | 1 | LOAD | unique:0x933088:4 | const:0x1:8, unique:0x933080:8 |
| ram:0x932f80 | 2 | INT_LESS | unique:0x933090:1 | register:0x10:4, unique:0x933088:4 |
| ram:0x932f80 | 3 | CBRANCH | - | const:0x932f82:8, unique:0x933090:1 |
| ram:0x932f81 | 0 | RETURN | - | const:0x0:8 |
| ram:0x932f82 | 0 | INT_ZEXT | unique:0x933180:8 | register:0x10:4 |
| ram:0x932f82 | 1 | INT_LEFT | unique:0x933188:8 | unique:0x933180:8, const:0x2:8 |
| ram:0x932f82 | 2 | INT_ADD | unique:0x933190:8 | unique:0x933188:8, unique:0x933180:8 |
| ram:0x932f82 | 3 | INT_MULT | unique:0x933198:8 | unique:0x933190:8, const:0x4:8 |
| ram:0x932f82 | 4 | INT_ADD | unique:0x9331a0:8 | register:0x8:8, const:0x10:8 |
| ram:0x932f82 | 5 | INT_ADD | unique:0x9331a8:8 | unique:0x9331a0:8, unique:0x933198:8 |
| ram:0x932f82 | 6 | INT_ADD | unique:0x9331b0:8 | unique:0x9331a8:8, const:0x8:8 |
| ram:0x932f82 | 7 | LOAD | unique:0x9331b8:4 | const:0x1:8, unique:0x9331b0:8 |
| ram:0x932f82 | 8 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  B_F2_2["block 2"]
  B_F2_3["block 3"]
  ENTRY_F2 -->|entry e1| B_F2_1
  B_F2_1 -->|e2 / guarded| B_F2_3
  B_F2_1 -->|e3 / guarded| B_F2_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `register:16:4 <u value:v2[unique:9646216:4]` | no |
| 3 | 1 | 2 | `register:16:4 >=u value:v2[unique:9646216:4]` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 0 | no |
| 2 | 13 | 4 bytes | read | unknown | no |

## Function two_dimensional_grid_reader

Entry: `ram:0x933000`; graph revision: 4; operations: 13; values: 20.

### Independent source-model oracle

```c
struct GridParticle { float x; float y; float z; unsigned int flags; };
struct Grid { GridParticle cells[4][8]; };
void read_grid_y(Grid *g, unsigned int row, unsigned int column) { if (row < 4 && column < 8) (void)g->cells[row][column].y; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x933000 | 0 | INT_LESS | unique:0x933130:1 | register:0x10:4, const:0x4:4 |
| ram:0x933000 | 1 | CBRANCH | - | const:0x933003:8, unique:0x933130:1 |
| ram:0x933001 | 0 | RETURN | - | const:0x0:8 |
| ram:0x933003 | 0 | INT_LESS | unique:0x933138:1 | register:0x40:4, const:0x8:4 |
| ram:0x933003 | 1 | CBRANCH | - | const:0x933007:8, unique:0x933138:1 |
| ram:0x933005 | 0 | RETURN | - | const:0x0:8 |
| ram:0x933007 | 0 | INT_MULT | unique:0x933100:8 | register:0x10:4, const:0x80:8 |
| ram:0x933007 | 1 | INT_MULT | unique:0x933108:8 | register:0x40:4, const:0x10:8 |
| ram:0x933007 | 2 | INT_ADD | unique:0x933110:8 | register:0x8:8, unique:0x933100:8 |
| ram:0x933007 | 3 | INT_ADD | unique:0x933118:8 | unique:0x933110:8, unique:0x933108:8 |
| ram:0x933007 | 4 | INT_ADD | unique:0x933120:8 | unique:0x933118:8, const:0x4:8 |
| ram:0x933007 | 5 | LOAD | unique:0x933128:4 | const:0x1:8, unique:0x933120:8 |
| ram:0x933007 | 6 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F3([function entry])
  B_F3_1["block 1"]
  B_F3_2["block 2"]
  B_F3_3["block 3"]
  B_F3_4["block 4"]
  B_F3_5["block 5"]
  ENTRY_F3 -->|entry e1| B_F3_1
  B_F3_1 -->|e2 / guarded| B_F3_3
  B_F3_1 -->|e3 / guarded| B_F3_2
  B_F3_3 -->|e4 / guarded| B_F3_5
  B_F3_3 -->|e5 / guarded| B_F3_4
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `register:16:4 <u const:4:4` | no |
| 3 | 1 | 2 | `register:16:4 >=u const:4:4` | no |
| 4 | 3 | 5 | `register:64:4 <u const:8:4` | no |
| 5 | 3 | 4 | `register:64:4 >=u const:8:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 12 | 4 bytes | read | unknown | no |

## Function struct_of_arrays_reader

Entry: `ram:0x933100`; graph revision: 5; operations: 19; values: 25.

### Independent source-model oracle

```c
struct ParticleSoA {
    unsigned int count;
    unsigned int reserved_04;
    float *xs;
    float *ys;
    float *zs;
};
void read_soa_lanes(ParticleSoA *p, unsigned int i) {
    if (i < p->count) {
        (void)p->xs[i]; (void)p->ys[i]; (void)p->zs[i];
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x933100 | 0 | INT_ADD | unique:0x933208:8 | register:0x8:8, const:0x0:8 |
| ram:0x933100 | 1 | LOAD | unique:0x933210:4 | const:0x1:8, unique:0x933208:8 |
| ram:0x933100 | 2 | INT_LESS | unique:0x933218:1 | register:0x10:4, unique:0x933210:4 |
| ram:0x933100 | 3 | CBRANCH | - | const:0x933102:8, unique:0x933218:1 |
| ram:0x933101 | 0 | RETURN | - | const:0x0:8 |
| ram:0x933102 | 0 | INT_MULT | unique:0x933200:8 | register:0x10:4, const:0x4:8 |
| ram:0x933102 | 1 | INT_ADD | unique:0x933220:8 | register:0x8:8, const:0x8:8 |
| ram:0x933102 | 2 | LOAD | unique:0x933228:8 | const:0x1:8, unique:0x933220:8 |
| ram:0x933102 | 3 | INT_ADD | unique:0x933230:8 | unique:0x933228:8, unique:0x933200:8 |
| ram:0x933102 | 4 | LOAD | unique:0x933238:4 | const:0x1:8, unique:0x933230:8 |
| ram:0x933102 | 5 | INT_ADD | unique:0x933250:8 | register:0x8:8, const:0x10:8 |
| ram:0x933102 | 6 | LOAD | unique:0x933258:8 | const:0x1:8, unique:0x933250:8 |
| ram:0x933102 | 7 | INT_ADD | unique:0x933260:8 | unique:0x933258:8, unique:0x933200:8 |
| ram:0x933102 | 8 | LOAD | unique:0x933268:4 | const:0x1:8, unique:0x933260:8 |
| ram:0x933102 | 9 | INT_ADD | unique:0x933280:8 | register:0x8:8, const:0x18:8 |
| ram:0x933102 | 10 | LOAD | unique:0x933288:8 | const:0x1:8, unique:0x933280:8 |
| ram:0x933102 | 11 | INT_ADD | unique:0x933290:8 | unique:0x933288:8, unique:0x933200:8 |
| ram:0x933102 | 12 | LOAD | unique:0x933298:4 | const:0x1:8, unique:0x933290:8 |
| ram:0x933102 | 13 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F4([function entry])
  B_F4_1["block 1"]
  B_F4_2["block 2"]
  B_F4_3["block 3"]
  ENTRY_F4 -->|entry e1| B_F4_1
  B_F4_1 -->|e2 / guarded| B_F4_3
  B_F4_1 -->|e3 / guarded| B_F4_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `register:16:4 <u value:v2[unique:9646608:4]` | no |
| 3 | 1 | 2 | `register:16:4 >=u value:v2[unique:9646608:4]` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 0 | no |
| 2 | 8 | 8 bytes | read | 8 | no |
| 3 | 10 | 4 bytes | read | unknown | no |
| 4 | 12 | 8 bytes | read | 16 | no |
| 5 | 14 | 4 bytes | read | unknown | no |
| 6 | 16 | 8 bytes | read | 24 | no |
| 7 | 18 | 4 bytes | read | unknown | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 0 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G0 | 8 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C1: (true && register:16:4 <u value:v2[unique:slot1:4]))<br/>data pointer (unspecified width, must, C1: (true && register:16:4 <u value:v2[unique:slot1:4])) | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | machine observation |
| G0 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C1: (true && register:16:4 <u value:v2[unique:slot1:4]))<br/>data pointer (unspecified width, must, C1: (true && register:16:4 <u value:v2[unique:slot1:4])) | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | machine observation |
| G0 | 24 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C1: (true && register:16:4 <u value:v2[unique:slot1:4]))<br/>data pointer (unspecified width, must, C1: (true && register:16:4 <u value:v2[unique:slot1:4])) | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | machine observation |
| G1 | 0 | 4 bytes | whole access | O38 * 4 | read | unknown (no typed use) | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | machine observation |
| G2 | 0 | 4 bytes | whole access | O38 * 4 | read | unknown (no typed use) | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | machine observation |
| G3 | 0 | 4 bytes | whole access | O38 * 4 | read | unknown (no typed use) | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | machine observation |
| G4 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G5 | 4 | 4 bytes | whole access | O85 * 128 + O89 * 16 | read | unknown (no typed use) | `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | must | machine observation |
| G6 | 0 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G6 | 24 | 4 bytes | whole access | O125 * 20 | read | unknown (no typed use) | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | machine observation |
| G7 | 0 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G7 | 24 | 4 bytes | whole access | O166 * 16 | read | unknown (no typed use) | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | machine observation |
| G7 | 28 | 4 bytes | whole access | O166 * 16 | read | integer (32 bits, must) | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | machine observation |
| G7 | 28 | 4 bytes | memory[1,32) | O166 * 16 | read | integer (31 logical bits, 32-bit carrier, must) | `unknown(packed_read_guard)` | must | machine observation |
| G7 | 28 | 4 bytes | whole access | O166 * 16 | write | integer (32 bits, must) | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | machine observation |
| G7 | 28 | 4 bytes | memory[0,1) | O166 * 16 | write | integer (1 logical bits, 32-bit carrier, must) | `unknown(packed_write_guard)` | must | machine observation |
| G7 | 28 | 4 bytes | memory[1,32) | O166 * 16 | write | integer (31 logical bits, 32-bit carrier, must) | `unknown(packed_write_guard)` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 4 | yes | +0x0/4B / R / integer<br>+0x8/8B / R / data pointer<br>+0x10/8B / R / data pointer<br>+0x18/8B / R / data pointer | F0, F1, F3, F5 |
| S1 | G1, G2, G3 | 1 | yes | +0x0/4B strides{4} / R | F2, F4, F6 |
| S2 | G4 | 1 | no | +0x8/4B / R | F7 |
| S3 | G5 | 1 | yes | +0x4/4B strides{16,128} / R | F8 |
| S4 | G6 | 2 | yes | +0x0/4B / R / integer<br>+0x18/4B strides{20} / R | F9, F10 |
| S5 | G7 | 5 | yes | +0x0/4B / R / integer<br>+0x18/4B strides{16} / R<br>+0x1c/4B strides{16} / RW / integer<br>+0x1c/4B memory[0,1) strides{16} / W / integer<br>+0x1c/4B memory[1,32) strides{16} / RW / integer | F11, F12, F13, F14, F15, F16, F17 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |
| G5 | unknown origin | - | - | unknown |
| G6 | unknown origin | - | - | unknown |
| G7 | unknown origin | - | - | unknown |
| G8 | unknown origin | - | - | unknown |
| G9 | unknown origin | - | - | unknown |
| G10 | unknown origin | - | - | unknown |
| G11 | unknown origin | - | - | unknown |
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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (struct_of_arrays_reader / op2)` |
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (struct_of_arrays_reader / op2)` |
| `O19 (struct_of_arrays_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (struct_of_arrays_reader / op2)` |
| `O19 (struct_of_arrays_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (struct_of_arrays_reader / op2)` |
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O7 (struct_of_arrays_reader / op8)` |
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O7 (struct_of_arrays_reader / op8)` |
| `O23 (struct_of_arrays_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O7 (struct_of_arrays_reader / op8)` |
| `O23 (struct_of_arrays_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O7 (struct_of_arrays_reader / op8)` |
| `O24 (struct_of_arrays_reader / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O9 (struct_of_arrays_reader / op10)` |
| `O24 (struct_of_arrays_reader / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O9 (struct_of_arrays_reader / op10)` |
| `O25 (struct_of_arrays_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O9 (struct_of_arrays_reader / op10)` |
| `O25 (struct_of_arrays_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O9 (struct_of_arrays_reader / op10)` |
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O11 (struct_of_arrays_reader / op12)` |
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O11 (struct_of_arrays_reader / op12)` |
| `O27 (struct_of_arrays_reader / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O11 (struct_of_arrays_reader / op12)` |
| `O27 (struct_of_arrays_reader / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O11 (struct_of_arrays_reader / op12)` |
| `O28 (struct_of_arrays_reader / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O13 (struct_of_arrays_reader / op14)` |
| `O28 (struct_of_arrays_reader / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O13 (struct_of_arrays_reader / op14)` |
| `O29 (struct_of_arrays_reader / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O13 (struct_of_arrays_reader / op14)` |
| `O29 (struct_of_arrays_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O13 (struct_of_arrays_reader / op14)` |
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O15 (struct_of_arrays_reader / op16)` |
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O15 (struct_of_arrays_reader / op16)` |
| `O31 (struct_of_arrays_reader / V13)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O15 (struct_of_arrays_reader / op16)` |
| `O31 (struct_of_arrays_reader / V13)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O15 (struct_of_arrays_reader / op16)` |
| `O32 (struct_of_arrays_reader / V14)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O17 (struct_of_arrays_reader / op18)` |
| `O32 (struct_of_arrays_reader / V14)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O17 (struct_of_arrays_reader / op18)` |
| `O33 (struct_of_arrays_reader / V15)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O17 (struct_of_arrays_reader / op18)` |
| `O33 (struct_of_arrays_reader / V15)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O17 (struct_of_arrays_reader / op18)` |
| `O54 (wrapped_shift_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O49 (wrapped_shift_reader / op6)` |
| `O54 (wrapped_shift_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O49 (wrapped_shift_reader / op6)` |
| `O55 (wrapped_shift_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O49 (wrapped_shift_reader / op6)` |
| `O55 (wrapped_shift_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O49 (wrapped_shift_reader / op6)` |
| `O94 (two_dimensional_grid_reader / V18)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | `O75 (two_dimensional_grid_reader / op12)` |
| `O94 (two_dimensional_grid_reader / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | `O75 (two_dimensional_grid_reader / op12)` |
| `O83 (two_dimensional_grid_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | `O75 (two_dimensional_grid_reader / op12)` |
| `O83 (two_dimensional_grid_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | `O75 (two_dimensional_grid_reader / op12)` |
| `O122 (strength_reduced_stride_reader / V12)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O98 (strength_reduced_stride_reader / op2)` |
| `O122 (strength_reduced_stride_reader / V12)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O98 (strength_reduced_stride_reader / op2)` |
| `O111 (strength_reduced_stride_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O98 (strength_reduced_stride_reader / op2)` |
| `O111 (strength_reduced_stride_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O98 (strength_reduced_stride_reader / op2)` |
| `O122 (strength_reduced_stride_reader / V12)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O109 (strength_reduced_stride_reader / op13)` |
| `O122 (strength_reduced_stride_reader / V12)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O109 (strength_reduced_stride_reader / op13)` |
| `O120 (strength_reduced_stride_reader / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O109 (strength_reduced_stride_reader / op13)` |
| `O120 (strength_reduced_stride_reader / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O109 (strength_reduced_stride_reader / op13)` |
| `O163 (particle_batch_reader / V14)` | data pointer | 64 bits | whole value | lower alternative | none | must | C6 / `true` | `O132 (particle_batch_reader / op2)` |
| `O163 (particle_batch_reader / V14)` | data pointer | 64 bits | whole value | upper requirement | none | must | C6 / `true` | `O132 (particle_batch_reader / op2)` |
| `O150 (particle_batch_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C6 / `true` | `O132 (particle_batch_reader / op2)` |
| `O150 (particle_batch_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C6 / `true` | `O132 (particle_batch_reader / op2)` |
| `O163 (particle_batch_reader / V14)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O144 (particle_batch_reader / op14)` |
| `O163 (particle_batch_reader / V14)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O144 (particle_batch_reader / op14)` |
| `O158 (particle_batch_reader / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O144 (particle_batch_reader / op14)` |
| `O158 (particle_batch_reader / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O144 (particle_batch_reader / op14)` |
| `O163 (particle_batch_reader / V14)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O146 (particle_batch_reader / op16)` |
| `O163 (particle_batch_reader / V14)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O146 (particle_batch_reader / op16)` |
| `O160 (particle_batch_reader / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O146 (particle_batch_reader / op16)` |
| `O160 (particle_batch_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O146 (particle_batch_reader / op16)` |
| `O163 (particle_batch_reader / V14)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O148 (particle_batch_reader / op18)` |
| `O163 (particle_batch_reader / V14)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O148 (particle_batch_reader / op18)` |
| `O160 (particle_batch_reader / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O148 (particle_batch_reader / op18)` |
| `O160 (particle_batch_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O148 (particle_batch_reader / op18)` |
| `O21 (struct_of_arrays_reader / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O2 (struct_of_arrays_reader / op3)` |
| `O20 (struct_of_arrays_reader / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O2 (struct_of_arrays_reader / op3)` |
| `O21 (struct_of_arrays_reader / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O3 (struct_of_arrays_reader / op4)` |
| `O77 (two_dimensional_grid_reader / V1)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O64 (two_dimensional_grid_reader / op1)` |
| `O77 (two_dimensional_grid_reader / V1)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O65 (two_dimensional_grid_reader / op2)` |
| `O78 (two_dimensional_grid_reader / V2)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O67 (two_dimensional_grid_reader / op4)` |
| `O78 (two_dimensional_grid_reader / V2)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O68 (two_dimensional_grid_reader / op5)` |
| `O113 (strength_reduced_stride_reader / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O99 (strength_reduced_stride_reader / op3)` |
| `O112 (strength_reduced_stride_reader / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O99 (strength_reduced_stride_reader / op3)` |
| `O113 (strength_reduced_stride_reader / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O100 (strength_reduced_stride_reader / op4)` |
| `O152 (particle_batch_reader / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O133 (particle_batch_reader / op3)` |
| `O151 (particle_batch_reader / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O133 (particle_batch_reader / op3)` |
| `O152 (particle_batch_reader / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O134 (particle_batch_reader / op4)` |
| `O153 (particle_batch_reader / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O136 (particle_batch_reader / op6)` |
| `O153 (particle_batch_reader / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O137 (particle_batch_reader / op7)` |
| `O162 (particle_batch_reader / V13)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O147 (particle_batch_reader / op17)` |
| `O161 (particle_batch_reader / V12)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O147 (particle_batch_reader / op17)` |
| `O19 (struct_of_arrays_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (struct_of_arrays_reader / op2)` |
| `O23 (struct_of_arrays_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O7 (struct_of_arrays_reader / op8)` |
| `O25 (struct_of_arrays_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O9 (struct_of_arrays_reader / op10)` |
| `O27 (struct_of_arrays_reader / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O11 (struct_of_arrays_reader / op12)` |
| `O29 (struct_of_arrays_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O13 (struct_of_arrays_reader / op14)` |
| `O31 (struct_of_arrays_reader / V13)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O15 (struct_of_arrays_reader / op16)` |
| `O33 (struct_of_arrays_reader / V15)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O17 (struct_of_arrays_reader / op18)` |
| `O55 (wrapped_shift_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O49 (wrapped_shift_reader / op6)` |
| `O83 (two_dimensional_grid_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | `O75 (two_dimensional_grid_reader / op12)` |
| `O111 (strength_reduced_stride_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O98 (strength_reduced_stride_reader / op2)` |
| `O120 (strength_reduced_stride_reader / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O109 (strength_reduced_stride_reader / op13)` |
| `O150 (particle_batch_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C6 / `true` | `O132 (particle_batch_reader / op2)` |
| `O158 (particle_batch_reader / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C7 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O144 (particle_batch_reader / op14)` |
| `O160 (particle_batch_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C7 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O146 (particle_batch_reader / op16)` |
| `O160 (particle_batch_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C7 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O148 (particle_batch_reader / op18)` |
| `O82 (two_dimensional_grid_reader / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | `O75 (two_dimensional_grid_reader / op12)` |
| `O118 (strength_reduced_stride_reader / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O109 (strength_reduced_stride_reader / op13)` |
| `O119 (strength_reduced_stride_reader / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O109 (strength_reduced_stride_reader / op13)` |
| `O156 (particle_batch_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O144 (particle_batch_reader / op14)` |
| `O157 (particle_batch_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O144 (particle_batch_reader / op14)` |
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (struct_of_arrays_reader / op2)` |
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O7 (struct_of_arrays_reader / op8)` |
| `O54 (wrapped_shift_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O49 (wrapped_shift_reader / op6)` |
| `O82 (two_dimensional_grid_reader / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | `O75 (two_dimensional_grid_reader / op12)` |
| `O122 (strength_reduced_stride_reader / V12)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O98 (strength_reduced_stride_reader / op2)` |
| `O119 (strength_reduced_stride_reader / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O109 (strength_reduced_stride_reader / op13)` |
| `O163 (particle_batch_reader / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C6 / `true` | `O132 (particle_batch_reader / op2)` |
| `O157 (particle_batch_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C7 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O144 (particle_batch_reader / op14)` |
| `O157 (particle_batch_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C7 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O146 (particle_batch_reader / op16)` |
| `O19 (struct_of_arrays_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O0 (struct_of_arrays_reader / op1)` |
| `O23 (struct_of_arrays_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C10 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O6 (struct_of_arrays_reader / op7)` |
| `O23 (struct_of_arrays_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C11 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O6 (struct_of_arrays_reader / op7)` |
| `O27 (struct_of_arrays_reader / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O10 (struct_of_arrays_reader / op11)` |
| `O27 (struct_of_arrays_reader / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C14 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O10 (struct_of_arrays_reader / op11)` |
| `O31 (struct_of_arrays_reader / V13)` | data pointer | 64 bits | whole value | lower alternative | none | must | C16 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O14 (struct_of_arrays_reader / op15)` |
| `O31 (struct_of_arrays_reader / V13)` | data pointer | 64 bits | whole value | lower alternative | none | must | C17 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O14 (struct_of_arrays_reader / op15)` |
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | upper requirement | none | must | C10 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O6 (struct_of_arrays_reader / op7)` |
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | upper requirement | none | must | C11 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O6 (struct_of_arrays_reader / op7)` |
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O10 (struct_of_arrays_reader / op11)` |
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | upper requirement | none | must | C14 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O10 (struct_of_arrays_reader / op11)` |
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | upper requirement | none | must | C16 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O14 (struct_of_arrays_reader / op15)` |
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | upper requirement | none | must | C17 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O14 (struct_of_arrays_reader / op15)` |
| `O82 (two_dimensional_grid_reader / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C20 / `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | `O74 (two_dimensional_grid_reader / op11)` |
| `O111 (strength_reduced_stride_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O97 (strength_reduced_stride_reader / op1)` |
| `O118 (strength_reduced_stride_reader / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C23 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O106 (strength_reduced_stride_reader / op10)` |
| `O118 (strength_reduced_stride_reader / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C24 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O106 (strength_reduced_stride_reader / op10)` |
| `O119 (strength_reduced_stride_reader / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C26 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O108 (strength_reduced_stride_reader / op12)` |
| `O150 (particle_batch_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O131 (particle_batch_reader / op1)` |
| `O156 (particle_batch_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C29 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O141 (particle_batch_reader / op11)` |
| `O156 (particle_batch_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C30 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O141 (particle_batch_reader / op11)` |
| `O157 (particle_batch_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C32 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O143 (particle_batch_reader / op13)` |
| `O157 (particle_batch_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C34 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O145 (particle_batch_reader / op15)` |
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C10 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O6 (struct_of_arrays_reader / op7)` |
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C11 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O6 (struct_of_arrays_reader / op7)` |
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C13 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O10 (struct_of_arrays_reader / op11)` |
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C14 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O10 (struct_of_arrays_reader / op11)` |
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C16 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O14 (struct_of_arrays_reader / op15)` |
| `O35 (struct_of_arrays_reader / V17)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C17 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O14 (struct_of_arrays_reader / op15)` |
| `O82 (two_dimensional_grid_reader / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C20 / `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | `O74 (two_dimensional_grid_reader / op11)` |
| `O122 (strength_reduced_stride_reader / V12)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O97 (strength_reduced_stride_reader / op1)` |
| `O119 (strength_reduced_stride_reader / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C26 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O108 (strength_reduced_stride_reader / op12)` |
| `O163 (particle_batch_reader / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C7 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O131 (particle_batch_reader / op1)` |
| `O157 (particle_batch_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C32 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O143 (particle_batch_reader / op13)` |
| `O157 (particle_batch_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C34 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O145 (particle_batch_reader / op15)` |
| `O157 (particle_batch_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C34 / `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | `O145 (particle_batch_reader / op15)` |
| `O24 (struct_of_arrays_reader / V6)` | data pointer | unspecified | whole value | lower alternative | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O7 (struct_of_arrays_reader / op8)` |
| `O24 (struct_of_arrays_reader / V6)` | data pointer | unspecified | whole value | upper requirement | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O7 (struct_of_arrays_reader / op8)` |
| `O28 (struct_of_arrays_reader / V10)` | data pointer | unspecified | whole value | lower alternative | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O11 (struct_of_arrays_reader / op12)` |
| `O28 (struct_of_arrays_reader / V10)` | data pointer | unspecified | whole value | upper requirement | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O11 (struct_of_arrays_reader / op12)` |
| `O32 (struct_of_arrays_reader / V14)` | data pointer | unspecified | whole value | lower alternative | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O15 (struct_of_arrays_reader / op16)` |
| `O32 (struct_of_arrays_reader / V14)` | data pointer | unspecified | whole value | upper requirement | none | must | C1 / `(true && register:16:4 <u value:v2[unique:slot1:4])` | `O15 (struct_of_arrays_reader / op16)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e2 | `< unsigned` | O38 (32) | O20 (32) | O2 | may |
| C3 | 0 | yes | F2 | - | B1 | e2 | `< unsigned` | O85 (32) | O86 (32) | O64 | may |
| C3 | 0 | yes | F2 | - | B3 | e4 | `< unsigned` | O89 (32) | O90 (32) | O67 | may |
| C5 | 0 | yes | F3 | - | B1 | e2 | `< unsigned` | O125 (32) | O112 (32) | O99 | may |
| C7 | 0 | yes | F4 | - | B1 | e2 | `< unsigned` | O166 (32) | O151 (32) | O133 | may |
| C7 | 0 | yes | F4 | - | B3 | e4 | `< unsigned` | O166 (32) | O168 (32) | O136 | may |
| C9 | 0 | yes | F0 | - | B1 | e2 | `< unsigned` | O38 (32) | O20 (32) | O2 | may |
| C10 | 0 | yes | F0 | - | B1 | e2 | `< unsigned` | O38 (32) | O20 (32) | O2 | may |
| C11 | 0 | yes | F0 | - | B1 | e2 | `< unsigned` | O38 (32) | O20 (32) | O2 | may |
| C12 | 0 | yes | F0 | - | B1 | e2 | `< unsigned` | O38 (32) | O20 (32) | O2 | may |
| C13 | 0 | yes | F0 | - | B1 | e2 | `< unsigned` | O38 (32) | O20 (32) | O2 | may |
| C14 | 0 | yes | F0 | - | B1 | e2 | `< unsigned` | O38 (32) | O20 (32) | O2 | may |
| C15 | 0 | yes | F0 | - | B1 | e2 | `< unsigned` | O38 (32) | O20 (32) | O2 | may |
| C16 | 0 | yes | F0 | - | B1 | e2 | `< unsigned` | O38 (32) | O20 (32) | O2 | may |
| C17 | 0 | yes | F0 | - | B1 | e2 | `< unsigned` | O38 (32) | O20 (32) | O2 | may |
| C19 | 0 | yes | F2 | - | B1 | e2 | `< unsigned` | O85 (32) | O86 (32) | O64 | may |
| C19 | 0 | yes | F2 | - | B3 | e4 | `< unsigned` | O89 (32) | O90 (32) | O67 | may |
| C20 | 0 | yes | F2 | - | B1 | e2 | `< unsigned` | O85 (32) | O86 (32) | O64 | may |
| C20 | 0 | yes | F2 | - | B3 | e4 | `< unsigned` | O89 (32) | O90 (32) | O67 | may |
| C22 | 0 | yes | F3 | - | B1 | e2 | `< unsigned` | O125 (32) | O112 (32) | O99 | may |
| C23 | 0 | yes | F3 | - | B1 | e2 | `< unsigned` | O125 (32) | O112 (32) | O99 | may |
| C24 | 0 | yes | F3 | - | B1 | e2 | `< unsigned` | O125 (32) | O112 (32) | O99 | may |
| C25 | 0 | yes | F3 | - | B1 | e2 | `< unsigned` | O125 (32) | O112 (32) | O99 | may |
| C26 | 0 | yes | F3 | - | B1 | e2 | `< unsigned` | O125 (32) | O112 (32) | O99 | may |
| C28 | 0 | yes | F4 | - | B1 | e2 | `< unsigned` | O166 (32) | O151 (32) | O133 | may |
| C28 | 0 | yes | F4 | - | B3 | e4 | `< unsigned` | O166 (32) | O168 (32) | O136 | may |
| C29 | 0 | yes | F4 | - | B1 | e2 | `< unsigned` | O166 (32) | O151 (32) | O133 | may |
| C29 | 0 | yes | F4 | - | B3 | e4 | `< unsigned` | O166 (32) | O168 (32) | O136 | may |
| C30 | 0 | yes | F4 | - | B1 | e2 | `< unsigned` | O166 (32) | O151 (32) | O133 | may |
| C30 | 0 | yes | F4 | - | B3 | e4 | `< unsigned` | O166 (32) | O168 (32) | O136 | may |
| C31 | 0 | yes | F4 | - | B1 | e2 | `< unsigned` | O166 (32) | O151 (32) | O133 | may |
| C31 | 0 | yes | F4 | - | B3 | e4 | `< unsigned` | O166 (32) | O168 (32) | O136 | may |
| C32 | 0 | yes | F4 | - | B1 | e2 | `< unsigned` | O166 (32) | O151 (32) | O133 | may |
| C32 | 0 | yes | F4 | - | B3 | e4 | `< unsigned` | O166 (32) | O168 (32) | O136 | may |
| C33 | 0 | yes | F4 | - | B1 | e2 | `< unsigned` | O166 (32) | O151 (32) | O133 | may |
| C33 | 0 | yes | F4 | - | B3 | e4 | `< unsigned` | O166 (32) | O168 (32) | O136 | may |
| C34 | 0 | yes | F4 | - | B1 | e2 | `< unsigned` | O166 (32) | O151 (32) | O133 | may |
| C34 | 0 | yes | F4 | - | B3 | e4 | `< unsigned` | O166 (32) | O168 (32) | O136 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O19["F0 / V1"]
  O20["F0 / V2"]
  O21["F0 / V3"]
  O22["F0 / V4"]
  O23["F0 / V5"]
  O24["F0 / V6"]
  O25["F0 / V7"]
  O26["F0 / V8"]
  O27["F0 / V9"]
  O28["F0 / V10"]
  O29["F0 / V11"]
  O30["F0 / V12"]
  O31["F0 / V13"]
  O32["F0 / V14"]
  O33["F0 / V15"]
  O34["F0 / V16"]
  O35["F0 / V17"]
  O36["F0 / V18"]
  O37["F0 / V19"]
  O38["F0 / V20"]
  O40["F0 / V22"]
  O41["F0 / V23"]
  O42["F0 / V24"]
  O43["F0 / V25"]
  O51["F1 / V1"]
  O52["F1 / V2"]
  O53["F1 / V3"]
  O54["F1 / V4"]
  O55["F1 / V5"]
  O56["F1 / V6"]
  O57["F1 / V7"]
  O58["F1 / V8"]
  O59["F1 / V9"]
  O60["F1 / V10"]
  O61["F1 / V11"]
  O62["F1 / V12"]
  O77["F2 / V1"]
  O78["F2 / V2"]
  O79["F2 / V3"]
  O80["F2 / V4"]
  O81["F2 / V5"]
  O82["F2 / V6"]
  O83["F2 / V7"]
  O84["F2 / V8"]
  O85["F2 / V9"]
  O86["F2 / V10"]
  O89["F2 / V13"]
  O90["F2 / V14"]
  O92["F2 / V16"]
  O93["F2 / V17"]
  O94["F2 / V18"]
  O95["F2 / V19"]
  O96["F2 / V20"]
  O111["F3 / V1"]
  O112["F3 / V2"]
  O113["F3 / V3"]
  O114["F3 / V4"]
  O115["F3 / V5"]
  O116["F3 / V6"]
  O117["F3 / V7"]
  O118["F3 / V8"]
  O119["F3 / V9"]
  O120["F3 / V10"]
  O121["F3 / V11"]
  O122["F3 / V12"]
  O123["F3 / V13"]
  O124["F3 / V14"]
  O125["F3 / V15"]
  O127["F3 / V17"]
  O128["F3 / V18"]
  O129["F3 / V19"]
  O130["F3 / V20"]
  O148["F4 / op18"]
  O150["F4 / V1"]
  O151["F4 / V2"]
  O152["F4 / V3"]
  O153["F4 / V4"]
  O154["F4 / V5"]
  O155["F4 / V6"]
  O156["F4 / V7"]
  O157["F4 / V8"]
  O158["F4 / V9"]
  O159["F4 / V10"]
  O160["F4 / V11"]
  O161["F4 / V12"]
  O162["F4 / V13"]
  O163["F4 / V14"]
  O164["F4 / V15"]
  O165["F4 / V16"]
  O166["F4 / V17"]
  O168["F4 / V19"]
  O170["F4 / V21"]
  O171["F4 / V22"]
  O172["F4 / V23"]
  O173["F4 / V24"]
  O174["F4 / V25"]
  O35 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O19
  O35 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O7| O23
  O35 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O27
  O35 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O31
  O54 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O49| O55
  O82 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c3 / boundary O75| O83
  O122 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c4 / boundary O98| O111
  O122 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O109| O118
  O119 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O109| O120
  O163 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c6 / boundary O132| O150
  O163 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c7 / boundary O144| O156
  O157 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c7 / boundary O144| O158
  O163 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c7 / boundary O146| O156
  O157 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c7 / boundary O146| O160
  O163 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c7 / boundary O148| O156
  O157 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c7 / boundary O148| O160
  O161 -->|exact bits / mask / 1..32 to 1..32 / c- / boundary O147| O162
  O162 -->|exact bits / exact identity / 1..32 to 1..32 / c- / boundary O148| O148
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O19
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O19
  O37 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O20
  O19 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O20
  O38 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O21
  O20 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O21
  O38 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O22
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O22
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O23
  O41 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O23
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O24
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O24
  O24 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O25
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O25
  O37 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O26
  O25 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O26
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O27
  O42 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O27
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O28
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O28
  O28 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O29
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O29
  O37 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O13| O30
  O29 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O13| O30
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O31
  O43 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O31
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O32
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O32
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O33
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O33
  O37 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O17| O34
  O33 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O17| O34
  O57 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O44| O51
  O58 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O44| O51
  O51 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O45| O52
  O59 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O46| O53
  O60 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O46| O53
  O53 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O47| O54
  O52 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O47| O54
  O54 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O48| O55
  O61 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O48| O55
  O62 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O49| O56
  O55 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O49| O56
  O85 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O64| O77
  O86 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O64| O77
  O89 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O67| O78
  O90 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O67| O78
  O85 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O70| O79
  O92 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O70| O79
  O89 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O71| O80
  O93 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O71| O80
  O94 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O72| O81
  O79 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O72| O81
  O81 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O73| O82
  O80 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O73| O82
  O82 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O74| O83
  O95 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O74| O83
  O96 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O75| O84
  O83 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O75| O84
  O122 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O97| O111
  O123 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O97| O111
  O124 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O98| O112
  O111 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O98| O112
  O125 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O99| O113
  O112 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O99| O113
  O125 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O102| O114
  O114 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O103| O115
  O127 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O103| O115
  O115 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O104| O116
  O114 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O104| O116
  O116 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O105| O117
  O128 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O105| O117
  O122 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O106| O118
  O129 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O106| O118
  O118 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O107| O119
  O117 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O107| O119
  O119 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O108| O120
  O130 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O108| O120
  O124 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O109| O121
  O120 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O109| O121
  O163 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O131| O150
  O164 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O131| O150
  O165 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O132| O151
  O150 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O132| O151
  O166 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O133| O152
  O151 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O133| O152
  O166 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O136| O153
  O168 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O136| O153
  O166 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O139| O154
  O154 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O140| O155
  O170 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O140| O155
  O163 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O141| O156
  O171 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O141| O156
  O156 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O142| O157
  O155 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O142| O157
  O157 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O143| O158
  O172 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O143| O158
  O165 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O144| O159
  O158 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O144| O159
  O157 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O145| O160
  O173 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O145| O160
  O165 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O146| O161
  O160 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O146| O161
  O161 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O147| O162
  O174 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O147| O162
  O35 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O7| O23
  O35 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O27
  O35 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O31
  O54 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O49| O55
  O82 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c3 / boundary O75| O83
  O122 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O109| O118
  O119 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O109| O120
  O163 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c7 / boundary O144| O156
  O157 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c7 / boundary O144| O158
  O163 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c7 / boundary O146| O156
  O157 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c7 / boundary O146| O160
  O163 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c7 / boundary O148| O156
  O157 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c7 / boundary O148| O160
  O35 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O19
  O35 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O19
  O35 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c10 / boundary O6| O23
  O35 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c11 / boundary O6| O23
  O35 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c13 / boundary O10| O27
  O35 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c14 / boundary O10| O27
  O35 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c16 / boundary O14| O31
  O35 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c17 / boundary O14| O31
  O54 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O48| O55
  O82 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c20 / boundary O74| O83
  O122 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c4 / boundary O97| O111
  O122 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c5 / boundary O97| O111
  O122 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c23 / boundary O106| O118
  O122 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c24 / boundary O106| O118
  O119 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c26 / boundary O108| O120
  O163 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c6 / boundary O131| O150
  O163 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c7 / boundary O131| O150
  O163 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c29 / boundary O141| O156
  O163 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c30 / boundary O141| O156
  O157 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c32 / boundary O143| O158
  O157 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c34 / boundary O145| O160
  O35 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c10 / boundary O6| O23
  O35 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c11 / boundary O6| O23
  O35 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c13 / boundary O10| O27
  O35 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c14 / boundary O10| O27
  O35 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c16 / boundary O14| O31
  O35 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c17 / boundary O14| O31
  O54 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O48| O55
  O82 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c20 / boundary O74| O83
  O122 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c23 / boundary O106| O118
  O122 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c24 / boundary O106| O118
  O119 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c26 / boundary O108| O120
  O163 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c29 / boundary O141| O156
  O163 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c30 / boundary O141| O156
  O157 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c32 / boundary O143| O158
  O157 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c34 / boundary O145| O160
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +0 bytes | address calculation | O35 | unspecified | O19 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O35 | unspecified | O23 | unspecified | 1 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 7 |
| address expression / delta +16 bytes | address calculation | O35 | unspecified | O27 | unspecified | 1 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 11 |
| address expression / delta +24 bytes | address calculation | O35 | unspecified | O31 | unspecified | 1 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 15 |
| address expression / delta +8 bytes | address calculation | O54 | unspecified | O55 | unspecified | 2 | `true` | must | 49 |
| address expression / delta +4 bytes | address calculation | O82 | unspecified | O83 | unspecified | 3 | `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | must | 75 |
| address expression / delta +0 bytes | address calculation | O122 | unspecified | O111 | unspecified | 4 | `true` | must | 98 |
| address expression / delta +16 bytes | address calculation | O122 | unspecified | O118 | unspecified | 5 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 109 |
| address expression / delta +8 bytes | address calculation | O119 | unspecified | O120 | unspecified | 5 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 109 |
| address expression / delta +0 bytes | address calculation | O163 | unspecified | O150 | unspecified | 6 | `true` | must | 132 |
| address expression / delta +16 bytes | address calculation | O163 | unspecified | O156 | unspecified | 7 | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 144 |
| address expression / delta +8 bytes | address calculation | O157 | unspecified | O158 | unspecified | 7 | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 144 |
| address expression / delta +16 bytes | address calculation | O163 | unspecified | O156 | unspecified | 7 | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 146 |
| address expression / delta +12 bytes | address calculation | O157 | unspecified | O160 | unspecified | 7 | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 146 |
| address expression / delta +16 bytes | address calculation | O163 | unspecified | O156 | unspecified | 7 | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 148 |
| address expression / delta +12 bytes | address calculation | O157 | unspecified | O160 | unspecified | 7 | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 148 |
| exact bits | mask | O161 | [1,32) | O162 | [1,32) | - | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 147 |
| exact bits | exact identity | O162 | [1,32) | O148 | [1,32) | - | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 148 |
| computed dependency | address calculation | O35 | unspecified | O19 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O36 | unspecified | O19 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O37 | unspecified | O20 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O19 | unspecified | O20 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O38 | unspecified | O21 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O20 | unspecified | O21 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O38 | unspecified | O22 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O40 | unspecified | O22 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O35 | unspecified | O23 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O41 | unspecified | O23 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O37 | unspecified | O24 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O23 | unspecified | O24 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O24 | unspecified | O25 | unspecified | - | `true` | may | 8 |
| computed dependency | address calculation | O22 | unspecified | O25 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O37 | unspecified | O26 | unspecified | - | `true` | may | 9 |
| computed dependency | memory load | O25 | unspecified | O26 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O35 | unspecified | O27 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O42 | unspecified | O27 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O37 | unspecified | O28 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O27 | unspecified | O28 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O28 | unspecified | O29 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O22 | unspecified | O29 | unspecified | - | `true` | may | 12 |
| computed dependency | memory load | O37 | unspecified | O30 | unspecified | - | `true` | may | 13 |
| computed dependency | memory load | O29 | unspecified | O30 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O35 | unspecified | O31 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O43 | unspecified | O31 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O37 | unspecified | O32 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O31 | unspecified | O32 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O32 | unspecified | O33 | unspecified | - | `true` | may | 16 |
| computed dependency | address calculation | O22 | unspecified | O33 | unspecified | - | `true` | may | 16 |
| computed dependency | memory load | O37 | unspecified | O34 | unspecified | - | `true` | may | 17 |
| computed dependency | memory load | O33 | unspecified | O34 | unspecified | - | `true` | may | 17 |
| computed dependency | address calculation | O57 | unspecified | O51 | unspecified | - | `true` | may | 44 |
| computed dependency | address calculation | O58 | unspecified | O51 | unspecified | - | `true` | may | 44 |
| computed dependency | address calculation | O51 | unspecified | O52 | unspecified | - | `true` | may | 45 |
| computed dependency | address calculation | O59 | unspecified | O53 | unspecified | - | `true` | may | 46 |
| computed dependency | address calculation | O60 | unspecified | O53 | unspecified | - | `true` | may | 46 |
| computed dependency | address calculation | O53 | unspecified | O54 | unspecified | - | `true` | may | 47 |
| computed dependency | address calculation | O52 | unspecified | O54 | unspecified | - | `true` | may | 47 |
| computed dependency | address calculation | O54 | unspecified | O55 | unspecified | - | `true` | may | 48 |
| computed dependency | address calculation | O61 | unspecified | O55 | unspecified | - | `true` | may | 48 |
| computed dependency | memory load | O62 | unspecified | O56 | unspecified | - | `true` | may | 49 |
| computed dependency | memory load | O55 | unspecified | O56 | unspecified | - | `true` | may | 49 |
| computed dependency | computed | O85 | unspecified | O77 | unspecified | - | `true` | may | 64 |
| computed dependency | computed | O86 | unspecified | O77 | unspecified | - | `true` | may | 64 |
| computed dependency | computed | O89 | unspecified | O78 | unspecified | - | `true` | may | 67 |
| computed dependency | computed | O90 | unspecified | O78 | unspecified | - | `true` | may | 67 |
| computed dependency | address calculation | O85 | unspecified | O79 | unspecified | - | `true` | may | 70 |
| computed dependency | address calculation | O92 | unspecified | O79 | unspecified | - | `true` | may | 70 |
| computed dependency | address calculation | O89 | unspecified | O80 | unspecified | - | `true` | may | 71 |
| computed dependency | address calculation | O93 | unspecified | O80 | unspecified | - | `true` | may | 71 |
| computed dependency | address calculation | O94 | unspecified | O81 | unspecified | - | `true` | may | 72 |
| computed dependency | address calculation | O79 | unspecified | O81 | unspecified | - | `true` | may | 72 |
| computed dependency | address calculation | O81 | unspecified | O82 | unspecified | - | `true` | may | 73 |
| computed dependency | address calculation | O80 | unspecified | O82 | unspecified | - | `true` | may | 73 |
| computed dependency | address calculation | O82 | unspecified | O83 | unspecified | - | `true` | may | 74 |
| computed dependency | address calculation | O95 | unspecified | O83 | unspecified | - | `true` | may | 74 |
| computed dependency | memory load | O96 | unspecified | O84 | unspecified | - | `true` | may | 75 |
| computed dependency | memory load | O83 | unspecified | O84 | unspecified | - | `true` | may | 75 |
| computed dependency | address calculation | O122 | unspecified | O111 | unspecified | - | `true` | may | 97 |
| computed dependency | address calculation | O123 | unspecified | O111 | unspecified | - | `true` | may | 97 |
| computed dependency | memory load | O124 | unspecified | O112 | unspecified | - | `true` | may | 98 |
| computed dependency | memory load | O111 | unspecified | O112 | unspecified | - | `true` | may | 98 |
| computed dependency | computed | O125 | unspecified | O113 | unspecified | - | `true` | may | 99 |
| computed dependency | computed | O112 | unspecified | O113 | unspecified | - | `true` | may | 99 |
| computed dependency | address calculation | O125 | unspecified | O114 | unspecified | - | `true` | may | 102 |
| computed dependency | address calculation | O114 | unspecified | O115 | unspecified | - | `true` | may | 103 |
| computed dependency | address calculation | O127 | unspecified | O115 | unspecified | - | `true` | may | 103 |
| computed dependency | address calculation | O115 | unspecified | O116 | unspecified | - | `true` | may | 104 |
| computed dependency | address calculation | O114 | unspecified | O116 | unspecified | - | `true` | may | 104 |
| computed dependency | address calculation | O116 | unspecified | O117 | unspecified | - | `true` | may | 105 |
| computed dependency | address calculation | O128 | unspecified | O117 | unspecified | - | `true` | may | 105 |
| computed dependency | address calculation | O122 | unspecified | O118 | unspecified | - | `true` | may | 106 |
| computed dependency | address calculation | O129 | unspecified | O118 | unspecified | - | `true` | may | 106 |
| computed dependency | address calculation | O118 | unspecified | O119 | unspecified | - | `true` | may | 107 |
| computed dependency | address calculation | O117 | unspecified | O119 | unspecified | - | `true` | may | 107 |
| computed dependency | address calculation | O119 | unspecified | O120 | unspecified | - | `true` | may | 108 |
| computed dependency | address calculation | O130 | unspecified | O120 | unspecified | - | `true` | may | 108 |
| computed dependency | memory load | O124 | unspecified | O121 | unspecified | - | `true` | may | 109 |
| computed dependency | memory load | O120 | unspecified | O121 | unspecified | - | `true` | may | 109 |
| computed dependency | address calculation | O163 | unspecified | O150 | unspecified | - | `true` | may | 131 |
| computed dependency | address calculation | O164 | unspecified | O150 | unspecified | - | `true` | may | 131 |
| computed dependency | memory load | O165 | unspecified | O151 | unspecified | - | `true` | may | 132 |
| computed dependency | memory load | O150 | unspecified | O151 | unspecified | - | `true` | may | 132 |
| computed dependency | computed | O166 | unspecified | O152 | unspecified | - | `true` | may | 133 |
| computed dependency | computed | O151 | unspecified | O152 | unspecified | - | `true` | may | 133 |
| computed dependency | computed | O166 | unspecified | O153 | unspecified | - | `true` | may | 136 |
| computed dependency | computed | O168 | unspecified | O153 | unspecified | - | `true` | may | 136 |
| computed dependency | address calculation | O166 | unspecified | O154 | unspecified | - | `true` | may | 139 |
| computed dependency | address calculation | O154 | unspecified | O155 | unspecified | - | `true` | may | 140 |
| computed dependency | address calculation | O170 | unspecified | O155 | unspecified | - | `true` | may | 140 |
| computed dependency | address calculation | O163 | unspecified | O156 | unspecified | - | `true` | may | 141 |
| computed dependency | address calculation | O171 | unspecified | O156 | unspecified | - | `true` | may | 141 |
| computed dependency | address calculation | O156 | unspecified | O157 | unspecified | - | `true` | may | 142 |
| computed dependency | address calculation | O155 | unspecified | O157 | unspecified | - | `true` | may | 142 |
| computed dependency | address calculation | O157 | unspecified | O158 | unspecified | - | `true` | may | 143 |
| computed dependency | address calculation | O172 | unspecified | O158 | unspecified | - | `true` | may | 143 |
| computed dependency | memory load | O165 | unspecified | O159 | unspecified | - | `true` | may | 144 |
| computed dependency | memory load | O158 | unspecified | O159 | unspecified | - | `true` | may | 144 |
| computed dependency | address calculation | O157 | unspecified | O160 | unspecified | - | `true` | may | 145 |
| computed dependency | address calculation | O173 | unspecified | O160 | unspecified | - | `true` | may | 145 |
| computed dependency | memory load | O165 | unspecified | O161 | unspecified | - | `true` | may | 146 |
| computed dependency | memory load | O160 | unspecified | O161 | unspecified | - | `true` | may | 146 |
| computed dependency | mask | O161 | unspecified | O162 | unspecified | - | `true` | may | 147 |
| computed dependency | mask | O174 | unspecified | O162 | unspecified | - | `true` | may | 147 |
| subobject / delta +8 bytes | address calculation | O35 | unspecified | O23 | unspecified | 1 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 7 |
| subobject / delta +16 bytes | address calculation | O35 | unspecified | O27 | unspecified | 1 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 11 |
| subobject / delta +24 bytes | address calculation | O35 | unspecified | O31 | unspecified | 1 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 15 |
| subobject / delta +8 bytes | address calculation | O54 | unspecified | O55 | unspecified | 2 | `true` | must | 49 |
| subobject / delta +4 bytes | address calculation | O82 | unspecified | O83 | unspecified | 3 | `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | must | 75 |
| subobject / delta +16 bytes | address calculation | O122 | unspecified | O118 | unspecified | 5 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 109 |
| subobject / delta +8 bytes | address calculation | O119 | unspecified | O120 | unspecified | 5 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 109 |
| subobject / delta +16 bytes | address calculation | O163 | unspecified | O156 | unspecified | 7 | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 144 |
| subobject / delta +8 bytes | address calculation | O157 | unspecified | O158 | unspecified | 7 | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 144 |
| subobject / delta +16 bytes | address calculation | O163 | unspecified | O156 | unspecified | 7 | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 146 |
| subobject / delta +12 bytes | address calculation | O157 | unspecified | O160 | unspecified | 7 | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 146 |
| subobject / delta +16 bytes | address calculation | O163 | unspecified | O156 | unspecified | 7 | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 148 |
| subobject / delta +12 bytes | address calculation | O157 | unspecified | O160 | unspecified | 7 | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 148 |
| address expression / delta +0 bytes | address calculation | O35 | unspecified | O19 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +0 bytes | address calculation | O35 | unspecified | O19 | unspecified | 1 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 0 |
| address expression / delta +8 bytes | address calculation | O35 | unspecified | O23 | unspecified | 10 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 6 |
| address expression / delta +8 bytes | address calculation | O35 | unspecified | O23 | unspecified | 11 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 6 |
| address expression / delta +16 bytes | address calculation | O35 | unspecified | O27 | unspecified | 13 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 10 |
| address expression / delta +16 bytes | address calculation | O35 | unspecified | O27 | unspecified | 14 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 10 |
| address expression / delta +24 bytes | address calculation | O35 | unspecified | O31 | unspecified | 16 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 14 |
| address expression / delta +24 bytes | address calculation | O35 | unspecified | O31 | unspecified | 17 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 14 |
| address expression / delta +8 bytes | address calculation | O54 | unspecified | O55 | unspecified | 2 | `true` | must | 48 |
| address expression / delta +4 bytes | address calculation | O82 | unspecified | O83 | unspecified | 20 | `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | must | 74 |
| address expression / delta +0 bytes | address calculation | O122 | unspecified | O111 | unspecified | 4 | `true` | must | 97 |
| address expression / delta +0 bytes | address calculation | O122 | unspecified | O111 | unspecified | 5 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 97 |
| address expression / delta +16 bytes | address calculation | O122 | unspecified | O118 | unspecified | 23 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 106 |
| address expression / delta +16 bytes | address calculation | O122 | unspecified | O118 | unspecified | 24 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 106 |
| address expression / delta +8 bytes | address calculation | O119 | unspecified | O120 | unspecified | 26 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 108 |
| address expression / delta +0 bytes | address calculation | O163 | unspecified | O150 | unspecified | 6 | `true` | must | 131 |
| address expression / delta +0 bytes | address calculation | O163 | unspecified | O150 | unspecified | 7 | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 131 |
| address expression / delta +16 bytes | address calculation | O163 | unspecified | O156 | unspecified | 29 | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 141 |
| address expression / delta +16 bytes | address calculation | O163 | unspecified | O156 | unspecified | 30 | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 141 |
| address expression / delta +8 bytes | address calculation | O157 | unspecified | O158 | unspecified | 32 | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 143 |
| address expression / delta +12 bytes | address calculation | O157 | unspecified | O160 | unspecified | 34 | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 145 |
| subobject / delta +8 bytes | address calculation | O35 | unspecified | O23 | unspecified | 10 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 6 |
| subobject / delta +8 bytes | address calculation | O35 | unspecified | O23 | unspecified | 11 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 6 |
| subobject / delta +16 bytes | address calculation | O35 | unspecified | O27 | unspecified | 13 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 10 |
| subobject / delta +16 bytes | address calculation | O35 | unspecified | O27 | unspecified | 14 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 10 |
| subobject / delta +24 bytes | address calculation | O35 | unspecified | O31 | unspecified | 16 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 14 |
| subobject / delta +24 bytes | address calculation | O35 | unspecified | O31 | unspecified | 17 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 14 |
| subobject / delta +8 bytes | address calculation | O54 | unspecified | O55 | unspecified | 2 | `true` | must | 48 |
| subobject / delta +4 bytes | address calculation | O82 | unspecified | O83 | unspecified | 20 | `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | must | 74 |
| subobject / delta +16 bytes | address calculation | O122 | unspecified | O118 | unspecified | 23 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 106 |
| subobject / delta +16 bytes | address calculation | O122 | unspecified | O118 | unspecified | 24 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 106 |
| subobject / delta +8 bytes | address calculation | O119 | unspecified | O120 | unspecified | 26 | `(true && register:16:4 <u value:v2[unique:slot1:4])` | must | 108 |
| subobject / delta +16 bytes | address calculation | O163 | unspecified | O156 | unspecified | 29 | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 141 |
| subobject / delta +16 bytes | address calculation | O163 | unspecified | O156 | unspecified | 30 | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 141 |
| subobject / delta +8 bytes | address calculation | O157 | unspecified | O158 | unspecified | 32 | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 143 |
| subobject / delta +12 bytes | address calculation | O157 | unspecified | O160 | unspecified | 34 | `((true && register:16:4 <u value:v2[unique:slot1:4]) && register:16:4 <u const:32:4)` | must | 145 |

## Independent machine oracle

### MUST

- The ParticleBatch count is at +0x00; z is at +0x18 and flags are read and written at +0x1c with stride 16.
- The AoS index is zero-extended before its four-bit left shift, making the 16-byte stride exact.
- The second record stride normalizes `(i << 2) + i`, then `* 4`, to the original index times 20.
- The second affine member is at descriptor-relative +0x18 and remains guarded by the loaded count.
- The grid field is at byte displacement +4 with independent strides 128 and 16.
- The SOA object exposes pointer slots at +8, +16, and +24.
- Three four-byte SOA lane reads use stride 4, one complete i < count route, and distinct candidate owners.

### MAY

- ParticleBatch reads and writes retain both i < count and i < 32 on one complete route.
- The wrapped 32-bit shift remains an opaque pointer view and does not acquire an array stride.
- The strength-reduced 20-byte record read retains one complete `i < count` route.
- Grid row and column bounds remain separate conjunctive unsigned predicates.
- Each SOA lane access retains the descriptor's exact loaded count as its unsigned bound.
- The flags read-modify-write keeps its physical four-byte observation beside any projected bit ranges.

### MUST NOT

- The dynamic element-relative flags offset is reported as a fixed ParticleBatch +0x0c field.
- The runtime count or explicit capacity guard is treated as proof of a concrete allocation extent.
- The wrapped 32-bit shift is normalized as an exact 16-byte stride after zero-extension.
- The computed flags bit-flow projections are declared to be source-level C bitfields.
- The AoS record, grid object, and three SOA backing arrays are merged because their fields have similar shapes.

## Unresolved frontiers

- **opaque_address_root** at `wrapped_shift_reader/O6` / G4 / context C2: The field is anchored at a computed pointer view; its relationship to an earlier object remains unresolved.
- **unmodeled_dependency_relation** at `particle_batch_reader/V12` / context C7 / bits [1,32): Transparent value flow stopped before every packed-field route was resolved.
- **unclassified_local_discriminator_guard** at `struct_of_arrays_reader/V17` / G0: Same-object discriminator and caller-context analysis returned an open frontier.
- **local_store_not_proven_reaching** at `particle_batch_reader/O2` / G7 / context C6: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **field_memory_address_unresolved** at `particle_batch_reader/O14` / G7 / context C7: The ordinary field LOAD lacks an exact normalized address and byte width for reaching-memory lookup.
- **field_memory_address_unresolved** at `particle_batch_reader/O16` / G7 / context C7 / bits [1,32): The ordinary field LOAD lacks an exact normalized address and byte width for reaching-memory lookup.
- **packed_memory_address_unresolved** at `particle_batch_reader/O16` / G7 / context C7 / bits [1,32): The packed LOAD lacks an exact normalized address and byte width for reaching-memory lookup.
