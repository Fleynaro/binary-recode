# Native uncalled function-entry field

The exported function is not called anywhere in the fixture. Its exact entry DFG nevertheless proves a fixed-width field through the formal pointer parameter; no caller prototype or ABI argument endpoint is required.

| Property | Derived result |
|---|---|
| Function | `hypothesis_f01_entry_field` |
| ABI input | ordinal 0, complete pointer-width storage |
| Byte offset | `0x18` |
| Access width | 4 bytes; member type unknown |
| Exact LOAD sites | 1 |
| Exact STORE sites | 1 |
| Independent active proof recipes | 2 |
| `type/fields(subject)` | field returned: yes |
| `type/fields(NodeRef)` | field returned: yes |
| Argument call endpoints required | no |

The field remains a scoped hypothesis with exact DFG provenance; it does not establish an aggregate layout, member name, signedness, or path-dependent access outside the entry block.
