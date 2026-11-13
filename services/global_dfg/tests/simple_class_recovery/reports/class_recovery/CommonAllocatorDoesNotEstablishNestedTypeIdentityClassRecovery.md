# Class recovery boundary: CommonAllocatorDoesNotEstablishNestedTypeIdentityClassRecovery

## Independent source-model oracle

This sketch explains the fixture; it is not parsed by the analyzer.

```c
struct SmallChild {
    unsigned char reserved[0x20];
    unsigned int field_0x20;
    unsigned char reserved_0x24[0x0c];
    unsigned int field_0x30;
};
struct LargeChild {
    unsigned char reserved[0x20];
    unsigned long long field_0x20;
    unsigned char reserved_0x28[0x08];
    unsigned int field_0x30;
};
struct SmallParent {
    unsigned char reserved[0x10];
    SmallChild *child;
};
struct LargeParent {
    unsigned char reserved[0x10];
    LargeChild *child;
};
void *opaque_raw_allocator(size_t byte_count);
```

## Recovered layouts

| Type identity | Contributing families | Field offset | Width | Reads | Writes | Pointer target |
|---|---|---:|---:|---:|---:|---|
| recovered:family-large-parent | family-large-parent | 0x10 | 8 | 1 | 1 | recovered:nested-pointer-target:2 |
| recovered:family-small-parent | family-small-parent | 0x10 | 8 | 1 | 1 | recovered:nested-pointer-target:1 |
| recovered:nested-pointer-target:1 | family-small-parent | 0x20 | 4 | 1 | 0 | - |
| recovered:nested-pointer-target:1 | family-small-parent | 0x30 | 4 | 1 | 0 | - |
| recovered:nested-pointer-target:2 | family-large-parent | 0x20 | 8 | 1 | 0 | - |
| recovered:nested-pointer-target:2 | family-large-parent | 0x30 | 4 | 1 | 0 | - |

## Field evidence

| Function | Field offset | Width | Access | Pointer chain | Discriminator values | Context incomplete |
|---|---:|---:|---|---|---|---|
| large_allocation_parent | 0x10 | 8 | write | root object | none | no |
| large_allocation_parent | 0x10 | 8 | read | root object | none | no |
| large_allocation_parent | 0x20 | 8 | read | 0x10 | none | no |
| large_allocation_parent | 0x30 | 4 | read | 0x10 | none | no |
| small_allocation_parent | 0x10 | 8 | write | root object | none | no |
| small_allocation_parent | 0x10 | 8 | read | root object | none | no |
| small_allocation_parent | 0x20 | 4 | read | 0x10 | none | no |
| small_allocation_parent | 0x30 | 4 | read | 0x10 | none | no |

## Recovery status

- Incomplete: **no**
- Visited states: **20**
- Target snapshot revision: **3**
- Incomplete reasons: **none**

## Boundary conclusion

The common allocator receives size requests 0x30 and 0x40, but neither its shared target nor those arguments establish pointee identity. Preserve both observed widths at +0x20 in separate layouts.

```mermaid
flowchart LR
T0["recovered:family-large-parent\n1 observed fields"]
T0 -->|offset 0x10| T3
T1["recovered:family-small-parent\n1 observed fields"]
T1 -->|offset 0x10| T2
T2["recovered:nested-pointer-target:1\n2 observed fields"]
T3["recovered:nested-pointer-target:2\n2 observed fields"]
```
