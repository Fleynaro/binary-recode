# Native no-prototype F10 structure-field candidate

The source-built PE passes from a direct RCX argument endpoint through a retained callee graph to two volatile reads and one write at the same exact fixed displacement. No source prototype, field declaration, or member type is seeded.

## Before

- Supported pointee interpretation: exact to this call endpoint.
- Exact endpoint-rooted memory: two LOADs and one STORE at one fixed byte displacement.
- Field candidate: absent until endpoint and address-use evidence are both available.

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

## Independent support withdrawal

| Scenario | Expected and observed result |
|---|---|
| Withdraw one access recipe activation | candidate remains eligible: yes |
| Remaining active access recipes | 2 |

## Unified scoped field lookup

| Target | Expected and observed result |
|---|---|
| `type/fields(endpoint)` | same field, remaining live support: yes |
| `type/fields(NodeRef)` | caller contexts retained as separate fields: yes |
| Different caller context | field excluded: yes |

## Rejection and replay delta

| Scenario | Expected and observed result |
|---|---|
| Forged offset `0x21` | rejected before append: yes |
| Recipe missing the pointee witness | rejected before append: yes |
| Project revision after both rejections | unchanged: yes |
| Reopened field payload and remaining independent support | restored: yes |

The field record remains a type-unknown proposal. This case does not establish an object identity, complete structure extent, source member name, or selected layout.
