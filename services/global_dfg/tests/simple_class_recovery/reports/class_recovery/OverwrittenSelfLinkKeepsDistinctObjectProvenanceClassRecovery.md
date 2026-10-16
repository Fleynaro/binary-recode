# Class recovery boundary: OverwrittenSelfLinkKeepsDistinctObjectProvenanceClassRecovery

## Independent source-model oracle

This sketch explains the fixture; it is not parsed by the analyzer.

```c
struct Object {
    unsigned int type;
    unsigned char reserved[0x24];
    Object *link;
};
struct Other {
    unsigned char reserved[0x50];
    unsigned int field_0x50;
};
void overwrite_link_constructor(Object *p);
uint32_t overwrite_link_method(Object *p, Other *q);
```

## Recovered layouts

| Type identity | Contributing families | Field offset | Width | Reads | Writes | Pointer target |
|---|---|---:|---:|---:|---:|---|
| recovered:nested-pointer-target:1 | overwrite-link-family | 0x50 | 4 | 1 | 0 | - |
| recovered:overwrite-link-family | overwrite-link-family | 0x4 | 4 | 1 | 1 | - |
| recovered:overwrite-link-family | overwrite-link-family | 0x28 | 8 | 1 | 3 | recovered:nested-pointer-target:1 |

## Field evidence

| Function | Field offset | Width | Access | Pointer chain | Discriminator values | Context incomplete |
|---|---:|---:|---|---|---|---|
| overwrite_link_constructor | 0x4 | 4 | write | root object | none | no |
| overwrite_link_method | 0x4 | 4 | read | root object | none | no |
| overwrite_link_constructor | 0x28 | 8 | write | root object | 1 | no |
| overwrite_link_method | 0x28 | 8 | write | root object | 1 | no |
| overwrite_link_method | 0x28 | 8 | write | root object | 1 | no |
| overwrite_link_method | 0x28 | 8 | read | root object | 1 | no |
| overwrite_link_method | 0x50 | 4 | read | 0x28 | none | no |

## Recovery status

- Incomplete: **no**
- Visited states: **16**
- Target snapshot revision: **3**
- Incomplete reasons: **none**

## Boundary conclusion

The method's +0x50 read must retain pointer path +0x28 after the link is overwritten by q; treating the constructor's earlier self-link as a permanent identity is incorrect.

```mermaid
flowchart LR
T0["recovered:nested-pointer-target:1\n1 observed fields"]
T1["recovered:overwrite-link-family\n2 observed fields"]
T1 -->|offset 0x28| T0
```
