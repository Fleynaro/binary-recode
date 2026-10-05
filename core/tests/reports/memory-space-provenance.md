# High P-Code Memory Selector Provenance

The native memory-space selector is stored separately from ordered operation inputs. An omitted field in an older v1 operation remains unknown.

| Operation | Opcode | Memory space | Ordered input values |
|---:|---|---|---|
| 77 | LOAD | `ram` | 9, 8 |
| 78 | STORE | `ram` | 9, 8, 10 |
| 77 | LOAD | unknown (field absent) | preserved |
| 78 | STORE | unknown (field absent) | preserved |

Address expression, alias classification, access range, and reaching STORE are not inferred by this payload field.
