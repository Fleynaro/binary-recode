# Native no-prototype F10 structure-field candidate

The source-built PE has a function-entry counter update at `+0x18`, a caller-side counter read at `+0x18`, plus a call-context field with two volatile reads and one write at `+0x20`. No source prototype, field declaration, or member type is seeded.

## Before

- Supported pointee interpretation: exact to this call endpoint.
- Exact endpoint-rooted memory: two LOADs and one STORE at fixed byte displacement `+0x20`.
- Function-entry field: derived from the exact formal ABI slot and entry-block memory access.
- Call-context field: absent until endpoint and pointer-use evidence are both available.

## After

| Property | Derived result |
|---|---|
| Stable nominated subject | endpoint pointee |
| Byte offset | `0x20` |
| Storage width | 4 bytes |
| Member type | unknown |
| Applicability | exact endpoint call context |
| Distinct exact LOAD/STORE operations retained | 3 |
| Independent access-specific recipes | 3 |
| Required support premises (endpoint, callee DFG, pointee SameType) | yes |
| Candidate eligible | yes |
| Candidate and recipe IDs stable on rerun | yes |

## Direct function-entry field

| Property | Derived result |
|---|---|
| Unconditional field at the function's ABI pointer input | yes |
| Direct entry byte displacement | `0x18` |
| Independent entry DFG recipes for the fixed byte range | 2 |

## Independent support withdrawal

| Scenario | Expected and observed result |
|---|---|
| Withdraw one access recipe activation | candidate remains eligible: yes |
| Remaining active access recipes | 2 |

## Unified scoped field lookup

| Target | Expected and observed result |
|---|---|
| `type/fields(endpoint)` | same field, remaining live support: yes |
| `type/fields(NodeRef)` | distinct supported field propositions retained: yes |
| Caller entry → callee field | both exact SameType proofs retained: yes |
| Different caller context | field excluded: yes |

## Rejection and replay delta

| Scenario | Expected and observed result |
|---|---|
| Forged offset `0x21` | rejected before append: yes |
| Recipe missing the pointee witness | rejected before append: yes |
| Rejected field and recipe identities | absent from durable history: yes |
| Reopened field payload and remaining independent support | restored: yes |

The field record remains a type-unknown proposal. This case does not establish an object identity, complete structure extent, source member name, or selected layout.
