# MIG-08 - Legacy prototype reducer upgrade

## 1. Scenario and contract

A project already contains one complete body/name-only v1 shadow migration manifest while its current legacy function row includes a signature and two current DataType descriptors. The v4 reducer must notice the version change without a new source row, preserve the exact existing body/name candidates, import the current type and prototype closure, and commit the upgraded manifest atomically. A second reopen must be a no-op.

## 2. Inputs

The source snapshot is `legacy-prototype-upgrade-function` at `ram:0x3200`, body `[0x3200, 0x3202)`, with exact bytes `48 89`, name `upgraded_name`, signature revision 4, and present descriptors for both signature type IDs. The seeded v1 migration contains the same current body/name candidate IDs but no prototype or type mappings.

## 3. Snapshot ledger

| Step | Revision | State |
|---|---:|---|
| Seeded source and v1 import | 11 | One eligible body/name; prototype omitted by old reducer |
| Reducer upgrade | 21 | Same body/name IDs plus current type/prototype closure and v4 manifest |
| Reopen | 21 | Same prototype ID; no new events |

## 4. Decoded CFG and matching High CFG

Not applicable; migration does not run a decompiler.

## 5. DFG

Not applicable; no data-flow graph is produced.

## 6. Memory observations

Not applicable; the fixture has no memory operations.

## 7. Conditions and occurrences

Not applicable; no conditions are inferred.

## 8. Hypotheses and support graph

| Hypothesis | ID | Required owner |
|---|---|---|
| Existing body | `hyp-sha256-v1-dfe6a572acdcad62bdada878c7d3f528` | None |
| Existing name | `hyp-sha256-v1-1625b71275b56f6368efd4b21658d830` | current body |
| Imported prototype | `hyp-sha256-v1-91d087c8738d6b78b9b47b259e09807c` | current body plus both type hypotheses |
| Return type | `hyp-sha256-v1-5123849e5f4d8d08ee847ad2ef460a34` | exact descriptor |
| Parameter type | `hyp-sha256-v1-c5c998b4a1edd72720b19b16139a10cb` | exact descriptor |

The upgrade adds two descriptor records and their support, one prototype record and its body-premise recipe and activation, and a new manifest. It appends no body or name record.

## 9. Type relationships

Not applicable; exact type identities are linked without inferring relationships.

## 10. Recovered fields, layouts, prototypes, and tags

The current function prototype is imported as a body-owned hypothesis with direct resolved type references. Recursive type relations, field/layout inference, and prototype resolution remain pending.

## 11. Resolution and selected outputs

The legacy compatibility view is unchanged; no authority cut is claimed.

## 12. Query transcript

One body candidate, one body-owned name, one eligible prototype, and two eligible type descriptors are visible after upgrade.

## 13. BEFORE / AFTER / DELTA

| State | Body | Name | Prototype | Types | Reducer |
|---|---|---|---|---|---|
| Before | existing | existing | absent | absent | v1 |
| After | same ID | same ID | revision 4 | 2 current IDs | v4 |
| Reopen | same ID | same ID | same ID | same IDs | v4, stable head |

## 14. Invariant and oracle results

| Invariant | Expected | Observed |
|---|---|---|
| Existing candidates rewritten | no | no new body/name events |
| Prototype closure | body plus exact current type IDs | exact |
| Migration event delta | 10 | six type events, three prototype events, and manifest |
| Repeated open | no duplicate manifest | stable revision |
