# Candidate Selection, Authority Cut, and Rename

## Scenario and contract

Case `CAND-USER-01` covers two overlapping body alternatives at one resource entry. Two active user preferences create an explicit conflict. One command selects the long body, withdraws the old preference tags atomically, and cuts only function-body authority to hypotheses. Later CreateFunction commands publish body alternatives as supported hypotheses and update only legacy-owned metadata. They cannot replace the selected body; a proposal without exact bytes is rejected before history advances, and adding a second candidate at an unpinned entry creates a query hole. Both the body choice and user rename survive event replay, while function-name authority remains legacy. Losing support retains the old short preference as unsupported history.

Allowed: one selected body with a candidate-owned name, or an explicit conflict before selection. Forbidden: silently choosing either pre-selection pin, deleting the losing candidate, or attaching the rename to the other body.

## Inputs and assumptions

- Resource: `cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc`.
- Entry: `ram:0x2000`.
- Body claims use validated half-open byte ranges and exact decoder-byte evidence.
- `short_name`, `long_name`, and both body records are discovered evidence; preference records and `user_selected_name` are explicit user assertions.
- A second entry has two supported body candidates and no preference, so the selected compatibility read must return a hole for that entry after the cut.
- A third entry has one supported body and no preference, so its unique candidate resolves automatically.
- The first explicit body selection records `function_body=hypothesis`; name, prototype, and data-type authority stay `legacy`.
- No source prototype, CFG, DFG, or type assertion is seeded by this scenario.

## Snapshot ledger

| Snapshot | Revision delta from BEFORE | Selection result |
|---|---:|---|
| BEFORE | 0 | Two conflicting candidate IDs; no selection. |
| AFTER selection | 6 | Long body selected; short preference is unsupported. |
| AFTER rename | 10 | User name is supported by the selected long body. |
| AFTER post-cut writers | 25 | Metadata changes and body candidates commit; selected long body remains unchanged. |
| REPLAY | 26 | Same selection, support state, and name owner. |

## BEFORE: conflicting preferences

- Selected candidate: `None`.
- Conflicting candidates: `hyp-sha256-v1-3884c68fa9598556b3d8a0cefb8a3f24`, `hyp-sha256-v1-a0c8650868ea783ecb9c8b748bed00ac`.

### Body alternatives

| Body hypothesis | Half-open body range | Eligibility |
|---|---|---|
| `hyp-sha256-v1-3884c68fa9598556b3d8a0cefb8a3f24` | [0x2000, 0x2010) | eligible |
| `hyp-sha256-v1-a0c8650868ea783ecb9c8b748bed00ac` | [0x2000, 0x2018) | eligible |

### Active selection preferences

| Preference hypothesis | Candidate body | Eligibility | Active recipe / activation |
|---|---|---|---|
| `hyp-sha256-v1-03397750f81766da2c0099ce7ca51369` | `hyp-sha256-v1-3884c68fa9598556b3d8a0cefb8a3f24` | eligible | `drv-sha256-v1-46578860ac4497dbcd59faeecdf69215` / `seed-selection:short` |
| `hyp-sha256-v1-33b0ba7b9229d3c010c2b3b1227b9123` | `hyp-sha256-v1-a0c8650868ea783ecb9c8b748bed00ac` | eligible | `drv-sha256-v1-f1f108a661a195a2cd25f4c58a275976` / `seed-selection:long` |

## AFTER: selected and renamed

- Selected candidate: `hyp-sha256-v1-a0c8650868ea783ecb9c8b748bed00ac`.
- Explicit conflicts: `0`.
- Compatibility function name: `user_selected_name`.
- Compatibility body contains `ram:0x2010`: `true`.

### Supported selection preference

| Preference hypothesis | Candidate body | Eligibility | Active recipe / activation |
|---|---|---|---|
| `hyp-sha256-v1-33b0ba7b9229d3c010c2b3b1227b9123` | `hyp-sha256-v1-a0c8650868ea783ecb9c8b748bed00ac` | eligible | `drv-sha256-v1-751a3e37f388c9608808bb0e88d44cca` / `user-function-selection:v1:select-long-candidate` |

### Withdrawn preference recipes and activation tags

| Prior recipe | Current active tags |
|---|---|
| `drv-sha256-v1-46578860ac4497dbcd59faeecdf69215` | None |
| `drv-sha256-v1-f1f108a661a195a2cd25f4c58a275976` | None |

Retired activation tags: `seed-selection:long`, `seed-selection:short`

### Name alternatives and exact body owners

| Name hypothesis | Name | Body owner | Eligibility |
|---|---|---|---|
| `hyp-sha256-v1-49c09f6637b7509760237d7cef1d2763` | `long_name` | `hyp-sha256-v1-a0c8650868ea783ecb9c8b748bed00ac` | eligible |
| `hyp-sha256-v1-c7b3634c61c3617b462a3cec186e18d3` | `short_name` | `hyp-sha256-v1-3884c68fa9598556b3d8a0cefb8a3f24` | eligible |
| `hyp-sha256-v1-da912115d004caf1347f18cca9fd57f6` | `user_selected_name` | `hyp-sha256-v1-a0c8650868ea783ecb9c8b748bed00ac` | eligible |

## Per-kind authority and legacy writer check

| View | Name | Body range |
|---|---|---|
| CreateFunction input | `legacy_post_cut_name` | [0x2000, 0x2014) |
| Durable function event | `metadata only` | no body range serialized |
| Selected read after write | `legacy_post_cut_name` | [0x2000, 0x2018) |
| Replayed selected read | `legacy_post_cut_name` | [0x2000, 0x2018) |
| Post-cut event types | `DerivationRecorded`, `FunctionMetadataStateChanged`, `HypothesisRecorded`, `HypothesisSupportActivated` | body alternatives use hypothesis events |

The unpinned entry `ram:0x3000` remains unresolved with supported candidates `hyp-sha256-v1-33cae5c05d46d886531d21ed8e03c9bb` and `hyp-sha256-v1-41fc79f128ed965b39c162f8023f3beb`; `function_at` returns no selected value both before and after reopen. The unique entry `ram:0x4000` initially resolves its sole candidate `hyp-sha256-v1-fbb9d630e2402308e0eae1ca34dd1db6` without a preference; the post-cut command adds `hyp-sha256-v1-0c895cea6d20f8874618f2c6dbe449be`, so the compatibility query returns a hole instead of choosing either body.

The body adapter resolves the explicit long-body preference from the same captured registry epoch used for eligibility checks. `function_containing` and `functions` return that same body. The legacy event continues to own the name and unswitched prototype/type kinds. An ambiguous candidate set or unsupported selected body produces no selected function value.

## DELTA

| Fact | BEFORE | AFTER |
|---|---|---|
| Body choice | conflict with two supported pins | one long body selected |
| Short body | supported | still supported as an alternative |
| Old short preference | supported | retained but unsupported |
| Long preference proposition | supported by fixture pin | same immutable proposition supported by the user selection recipe |
| Compatibility body | short interval | selected long interval |
| Body authority | legacy | hypothesis |
| Name authority | legacy | legacy |
| Post-cut CreateFunction body | absent | new supported body hypothesis; no FunctionStateChanged event |
| Post-cut legacy metadata | not yet applied | FunctionMetadataStateChanged preserves the body partition |
| Incomplete post-cut body evidence | not attempted | rejected without revision advance or event append |
| User rename hypothesis | absent | supported and owned by the long body |

The command retires old activation tags, not immutable preference or body records. The query captured before the command continues to report its original conflict.

## Hypothesis and support graph

~~~mermaid
flowchart LR
  B1["short body"] --> P1["short preference"]
  B2["long body"] --> P2["long preference"]
  B2 --> N2["user_selected_name"]
  P1 -. withdrawn activation .-> H["selection conflict BEFORE"]
  P2 --> S["selected long body AFTER"]
  N2 --> S
~~~

| Hypothesis | Kind | Subject / owner contract | State after replay |
|---|---|---|---|
| `hyp-sha256-v1-3884c68fa9598556b3d8a0cefb8a3f24` | FunctionBodyHypothesis.v1 | `ram:0x2000`; short half-open range | supported alternative |
| `hyp-sha256-v1-a0c8650868ea783ecb9c8b748bed00ac` | FunctionBodyHypothesis.v1 | `ram:0x2000`; long half-open range | selected, supported |
| `hyp-sha256-v1-ee230140330a44101fb7bcf5e87f4563` | FunctionBodyHypothesis.v1 | `ram:0x2000`; user-proposed half-open range | supported alternative |
| `hyp-sha256-v1-0c895cea6d20f8874618f2c6dbe449be` | FunctionBodyHypothesis.v1 | `ram:0x4000`; user-proposed half-open range | supported alternative |
| `hyp-sha256-v1-03397750f81766da2c0099ce7ca51369` | FunctionSelectionPreference.v1 | requires short body | unsupported history |
| `hyp-sha256-v1-33b0ba7b9229d3c010c2b3b1227b9123` | FunctionSelectionPreference.v1 | requires long body | selected and supported |
| `hyp-sha256-v1-da912115d004caf1347f18cca9fd57f6` | FunctionNameHypothesis.v1 | requires long body | supported |

## Semantics not exercised

- Low P-Code, CFG, High CFG, and DFG: Not applicable; this case validates candidate lifecycle commands, not semantic graph inference.
- Memory observations, Boolean conditions, type relationships, fields, layouts, and tags: Not applicable; no memory or type inference is requested.
- Branch merge, RPC serialization, and frontend rendering: Not applicable to this project-facade test.
- Candidate-specific decompilation: Pending a later integration case; this report does not claim it.

## Replay outcome

The reopened query returns the long candidate, keeps the short and post-cut bodies as supported history, marks the short preference unsupported, and retains `user_selected_name` as a supported long-body-owned hypothesis. The current compatibility name comes from the later legacy name event because name authority has not been cut. The pre-command pinned query still shows the original conflict.

- Replayed selection ID: `hyp-sha256-v1-a0c8650868ea783ecb9c8b748bed00ac`.
- Replayed selected candidate: `hyp-sha256-v1-a0c8650868ea783ecb9c8b748bed00ac`.
