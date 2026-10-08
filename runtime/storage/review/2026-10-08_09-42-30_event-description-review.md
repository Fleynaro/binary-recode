# Event Description Review

## Scope and Review Metadata

- Start: 2026-10-08 09:42:30 UTC. Review date: 2026-10-08.
- Reviewer: Codex.
- Backend: commit `46f16c0154a1510288c58959cd27828bc3fbf369`, reviewed against its parent `9e330c6`.
- Frontend: commit `a597ad61d0a208a2c31b1718bc95551a5924bd7c`, reviewed against its parent `fcc8d14`.
- Worktree branches: `re/events-state-description` and `re-vscode/events-state-description`.
- Scope: description generation, the source event schemas, history migration/replay, list/detail RPC delivery, native/mock consistency, frontend presentation, and existing relevant coverage.
- Assumption: the original requirement means explaining which project facts changed, with verified details, rather than simply describing the category and resulting top-level properties of an event.
- User evidence: the supplied example is `Stored data type "PacketControlFlags" as a structure occupying 4 bytes in the project type registry.` No actual before/after descriptor for that type was supplied. Field names and values used below are explicitly illustrative.
- This is a review. No implementation fix or new test was applied.

## Assessment

**The implementation is a useful delivery mechanism, but it does not extract the maximum available detail.** Most native descriptions summarize one resulting state or explain generic event semantics. They do not identify the concrete mutation that produced that state.

`TypeStateChanged` is a complete snapshot of one type graph node, including every field, enum member, and optional signature. Referenced types are identities; this is not a recursive snapshot of the entire type graph. A change to one structure field can therefore produce another full type snapshot. That representation supports precise historical comparison: the complete prior and new descriptors can be compared without replacing the durable event format with field-level patch events.

Two improvements are available within the existing architecture:

1. Describe more facts already in the current payload: field count and layout, enum members/values, array count, signature flags, and memory extent. This improves specificity even when no previous state is known.
2. Compare the preceding state of the same entity with the new event, then describe actual additions, removals, renames, type changes, layout changes, and comment changes. This directly addresses the original request.

Further detail for hypothesis/support events requires retaining typed candidate facts and resolving their historical evidence context. Some desired analysis-run detail is genuinely unavailable in its present event payload; see the capability matrix below.

## Findings

### Critical

No critical findings were identified in the inspected scope. No new event-log corruption, payload compatibility break, or SQL column-order defect was found by source inspection. Native behavioral verification remains limited by the unrelated test compilation blocker documented below.

### High

- [ ] **ED-H01 — Snapshot descriptions omit the actual change, including structure-field edits.**

  **Evidence:** [type description](../sqlite_projection_store.cppm#L985) reads only `name`, `kind`, and `size`. [Type serialization](../../../core/events/type_events.cppm#L55) records `field_count`, each field's stable ID/name/type/offset/length/bit layout/comment, enum values, alignment, and signature details. [Type upsert](../../project/project_session.cppm#L4533) records a full descriptor. [History persistence](../sqlite_projection_store.cppm#L160) passes only the current event and its fields to the presenter. [Function metadata descriptions](../sqlite_projection_store.cppm#L964) similarly omit return type, parameter names/types/storage, and relevant flags.

  **Expected versus actual:** For an illustrative rename of a fixed-ID field from `reserved` to `control`, with the type name/kind/size unchanged, the description should identify that rename. The current presenter returns exactly the same sentence for both snapshots. Changes to field type, bit size, offset, or comment have the same problem. Symbol renames and metadata-only function edits also lack a concrete before/after explanation.

  **Impact:** The central user requirement remains only partially fulfilled. A long event list can contain repeated descriptions that hide the user's actual edit. This is a high product/acceptance gap, not evidence of state corruption.

  **Reproduction:** Record two `TypeStateChanged` events for the same type ID, changing only `field.0.name` while preserving its ID and all top-level properties. The equality of the generated descriptions follows directly from the three fields read by the branch; no native runtime reproduction was completed in this review.

  **Root cause:** The presenter is stateless and has no prior-state input. It also ignores most decoded current-state facts. Avoiding invented old values is correct, but it does not require ignoring predecessor events that are already recorded.

  **Recommended fix:** Derive a semantic change set from the event and its historical predecessor. Match child records by stable IDs, use deterministic ordering, exclude automatic revision increments from user-facing changes, and distinguish first-known state, recreation after removal, equivalent state, and unavailable prior facts. Render that change set into `description`. For example, with verified inputs: `Renamed field "reserved" to "control" in structure "PacketControlFlags"; the field remains at byte offset 0 and the structure remains 4 bytes.`

  **Regression risks and validation:** Never compare a historical event with the latest mutable project state. Test field rename/type/layout/comment changes, child reordering, creation, deletion/recreation, legacy schema 1, identical state with a new revision, event retry, reopen/replay, and list/detail equality. Preserve the distinction between an ID reference and the descriptor it referred to at the event sequence.

### Medium

- [ ] **ED-M01 — Typed hypothesis meaning is discarded before description generation.**

  **Evidence:** [Hypothesis history decoding](../sqlite_projection_store.cppm#L712) retains kind, subject, scope, and reference counts, but does not present `HypothesisIdentity.payload_key`. [Candidate/support descriptions](../sqlite_projection_store.cppm#L1013) use generic kind/recipe text, and support activation/withdrawal descriptions contain no candidate-specific facts. Existing codecs expose [function-body ranges and instruction counts](../../../core/domain/function_candidates.cppm#L35), [structure-field offset/width/type uncertainty](../../../core/domain/struct_field.cppm#L27), and other typed proposition details. [Event validation](../../../core/events/hypothesis_events.cppm#L245) already dispatches several of those typed payloads.

  **Expected versus actual:** A body candidate can be described as a body interpretation containing a verified instruction/range count; a structure-field candidate can identify its byte offset, storage width, and known/unknown field type. Currently the event may say only that a candidate of `StructFieldHypothesis.v1` was recorded. Distinct support activations receive the same prose.

  **Impact/reproduction:** Record two valid structure-field candidates at different offsets, or two different function-body candidates. Their meaning-bearing payloads differ while the description remains generic. This makes the hypothesis-driven lifting workflow particularly difficult to explain through its event log.

  **Root cause:** The description layer receives a lossy list of generic envelope facts rather than a typed presentation context. Support events contain references that are never resolved by the presenter.

  **Recommended fix:** Add bounded presenters for registered candidate kinds. Resolve derivation/conclusion/activation references at the event's sequence where needed. Describe recorded evidence and support effects separately from selected/eligible state. A candidate event alone must not claim that a function was selected or a structure declaration changed. A withdrawal must not claim the conclusion disappeared if other support remains.

  **Regression risks and validation:** Unsupported kinds/schemas must keep the honest fallback. Cover malformed/unknown typed payloads, conditional candidates, missing historical references, alternative support, and immutable replay results. Bound aggregate traversal and avoid per-instruction detail dumping.

- [ ] **ED-M02 — An existing migration event is treated as an unknown opaque event.**

  **Evidence:** [The known field-codec registry](../sqlite_projection_store.cppm#L655) omits `LegacyFunctionStateMigrationManifestRecorded`; the title/description registry also omits it. [Its writer](../../project/project_session.cppm#L5099) records import status, mapping counts, unresolved-reference count, withdrawn-support count, and skipped count. [The live projection](../../projections/software_model_projection.cppm#L1832) explicitly consumes this event.

  **Expected versus actual:** A migration manifest should explain the recorded import outcome and counts. Instead, it uses the fallback saying its precise effect is not described; selected-event decoding reports an opaque payload even though the writer uses the known field codec.

  **Impact/reproduction:** Open a project whose legacy functions require shadow import, then inspect the emitted migration manifest. Its useful result details are already present but unavailable to this presenter.

  **Root cause:** Event presentation registration covers 18 named event kinds but does not cover this existing project event. This omission predates the new field registry change; it remains a completeness gap in the reviewed solution.

  **Recommended fix:** Register its supported schema and render the manifest's recorded outcome. Use `Recorded the migration outcome` wording for the manifest itself; candidate/support events in the batch performed the evidence changes. Retain the unknown fallback for genuinely unrecognized events.

  **Regression risks and validation:** Verify complete/partial imports, unresolved references, skipped functions, zero counts, and replay. Do not imply that a shadow import itself cuts semantic authority; the payload explicitly distinguishes `shadow` from `hypothesis`.

- [ ] **ED-M03 — The new native description contract has no focused regression coverage.**

  **Evidence:** The backend commit changes no native test. [The existing history integration test](../../rpc/tests/backend_service_integration_tests.cppm#L1750) verifies titles, paging, search, and detail metadata, but never asserts `description`. A search through the native test directories found no event-description assertions. [Mock history tests](../../../../re-vscode/backend-mock/tests/model_test.cpp#L265) likewise do not assert the new field. The frontend commit changes only the fixture's DTO field.

  **Expected versus actual:** Coverage should verify nonempty descriptions in both RPC responses, equality between list/detail, truthful kind-specific content, old-schema column migration, and reopen/replay backfill. Compilation/typechecking alone does not establish any of these contracts.

  **Impact/reproduction:** Removing or emptying the native JSON `description` field would not be detected by the inspected history test. A backfill or text-semantic regression could also pass that test.

  **Root cause:** Implementation validation stopped at compile/typecheck in the original task. The test fixture was made type-compatible without validating the new behavior.

  **Recommended fix:** Add focused contract and semantic tests, prioritizing the field-edit collision in ED-H01 and migration/replay. Keep exact prose goldens narrow and intentional; test important facts and truthful effects rather than mirroring every branch.

  **Regression risks and validation:** Tests that merely check the field exists cannot detect shallow or inaccurate prose. Restore the unrelated native test build first or provide an appropriately scoped owning test target. No new tests were added during this review.

- [ ] **ED-M04 — The existing EventsLogViewer test suite now fails.**

  **Evidence:** [EventRow](../../../../re-vscode/webview/src/components/EventsLogViewer.tsx#L516) now joins title, summary, description, and time with `. `. [The test](../../../../re-vscode/webview/tests/eventsLogViewer.test.tsx#L125) still expects `/Rename symbol: player → hero/`, with a colon. The focused test command executed in this review: **2 passed, 1 failed**, at line 125.

  **Expected versus actual:** The filter/pagination test should reach and verify its behavior under the current accessible label. It instead times out before exercising its assertions.

  **Impact/root cause:** The modified accessibility presentation and the existing selector were not updated together. This is a test-contract regression; the observed failure does not demonstrate broken search/pagination logic.

  **Recommended fix:** Deliberately choose the accessible-name contract and update the component/test accordingly. Add an assertion that the full description remains available to assistive technology and appears in the selected-event explanation.

  **Reproduction and validation:** Run `pnpm --filter @recode/webview test -- tests/eventsLogViewer.test.tsx`. Rerun that file after the authorized fix. No fix was applied here.

### Low

- [ ] **ED-L01 — Search does not include the newly displayed description.**

  **Evidence:** [Persistence](../sqlite_projection_store.cppm#L164) constructs `search_text` independently of `description`. [The readable-field allowlist](../sqlite_projection_store.cppm#L755) omits nested field names and permission flags. [The mock search](../../../../re-vscode/backend-mock/src/model.cpp#L4228) also omits its generated description. Native replay updates `event_history.search_text`, but the existing FTS row is only inserted when absent.

  **Expected versus actual:** A phrase visibly present in an explanation, such as `no read, write, or execute permission`, cannot necessarily be found by event search. Future field-specific descriptions would be similarly difficult to search.

  **Impact/reproduction:** Record a named memory region with all permission flags false and search for `permission`; the generated word is absent from that event's indexed facts unless unrelated payload text contains it. This is a usability improvement opportunity, not a presently documented API guarantee that all description text is searchable.

  **Root cause/recommended fix:** Extend the bounded readable search projection with selected semantic change facts or description text. Refresh existing FTS rows or version/rebuild the index; updating only `event_history.search_text` does not update the already-existing FTS row.

  **Regression risks and validation:** Preserve literal substring semantics, bounded index size, and opaque-ID exclusions. Verify searches against old backfilled projects as well as newly recorded events; no full-history per-query payload scan should be introduced.

## Available Detail by Event Family

| Event family | Available now but omitted or underused | Additional historical/context work | Genuine limit |
|---|---|---|---|
| `ProjectCreated`, `ProjectInputsChanged` | Input name/format/size are mostly used; identity changes can be distinguished | Compare prior input identity; resolve a readable artifact label | Creation event contains only project identity, not the user's complete project configuration |
| `MemoryStateChanged` | Region extent/byte count and permissions | Identify a resized mapping or a permission transition | Event describes project memory metadata, not a verified operating-system protection change |
| `ListingStateChanged` | Flow kind, fallthrough/terminal facts, Pcode operation count | Identify a changed decode/flow interpretation | Avoid raw-byte dumping and claiming downstream generated source was refreshed by this event |
| `FunctionStateChanged`, `FunctionMetadataStateChanged` | Termination flags, return type, parameter names/types, calling convention and storage | Rename/prototype/body differences; merge the correct body and metadata partitions | Referenced type names require resolution at the relevant historical sequence |
| `SymbolStateChanged` | Namespace and source priority; current label is used | Previous name/namespace and create-versus-update | A snapshot does not encode the command intent independently |
| `TypeStateChanged` | All fields, enum members, alignment, array elements, typedef/pointer targets, signature and comments | Stable-ID child differences; type-name resolution; deletion/recreation boundaries | Legacy schema 1 lacks the detailed child descriptor |
| `TypeFileStateChanged`, `TypeRemoved`, `TypeFileRemoved` | File path/type count for an upsert | Member additions/removals, old readable type/file name for removal | Removal payloads contain only IDs; names must come from history |
| `AnalysisRunStateChanged` | Status is used | Prior lifecycle status and any safely linked run context | Payload contains only run ID/status; selected analyzer list, totals, failures, and detailed outcome are not recorded here |
| `HypothesisRecorded`, `DerivationRecorded` | Typed candidate meaning, recipe/scope and premise counts | Resolve target and named premise context | Candidate recording alone does not establish support, eligibility, or selection |
| Support activation/withdrawal and producer publication | Producer/version/scope/count are partly used | Which candidate, support counts before/after, retained/new/withdrawn output counts | Eligibility depends on full proof/required-reference state; other supports may retain the conclusion |
| `SemanticAuthorityChanged` | Semantic kind/authority are used | Readable affected resource and prior authority | Do not claim a chosen concrete interpretation merely because reads now use hypothesis authority |
| Migration manifest | Import outcome/counts, skipped reasons and shadow/cut distinctions | Link the manifest to its migration batch | It records an outcome rather than independently performing all candidate mutations |
| Unknown future event/schema | Safe humanized kind and category | Only add a presenter after understanding the owning schema | A precise effect cannot be inferred safely from opaque bytes |

## Recommended Backend Design

Keep `description` as derived presentation metadata. The durable snapshot events can remain the authoritative recovery contract. Introduce an event-presentation context that combines supported typed current facts with a historical predecessor or a bounded historical reference resolver, then render the verified change set into prose.

For type snapshots, compare the preceding applicable event for `(project, type ID)` using an exclusive sequence bound. Include removals in the lineage. Prefer stable child IDs over array positions so a reorder is not presented as many renames. Resolve referenced type names from the state valid at the event sequence, and mark missing/legacy facts explicitly. A first snapshot can still explain its layout without pretending a before-state exists.

**Replay constraint:** [Coordinator rebuild](../../projections/projection_coordinator.cppm#L131) first rebuilds the in-memory projection and then persists every historical event into the existing SQLite database. The current `data_types` table can therefore already contain the final state when an early event is reprocessed. Comparing directly with that table would produce incorrect historical descriptions. An exclusive historical predecessor query joining `event_history` and `projection_events`, or a reset rolling context replayed in global order, avoids this trap. Retry of an already-recorded event must find the same predecessor and yield the same description.

Generate and persist explanations during event projection/backfill, keeping list pages cheap. Do not scan all prior payloads on every `events/list` or resolve labels from the latest open-project state during `events/get`. The existing target/sequence history index provides a starting point for bounded predecessor lookup, but partition-sensitive events and removal handling need explicit design. Benchmark before claiming the additional context work is cheap.

Use a bounded list of concrete changes, deterministic ordering, and an explicit count for omitted changes. Preserve valid UTF-8, normalize multiline user comments appropriately, and avoid exposing opaque IDs or raw binary content in the prominent prose. More sentences about generic event semantics alone would not solve ED-H01.

## Verified Strengths and Areas Without Findings

- [x] The added field is derived from recorded events; authoritative event envelopes/payloads are not rewritten.
- [x] The SQLite migration checks for the new column, and queries/insertions use explicit column names. The changed list/detail row sizes and indexes were inspected and are consistent.
- [x] Startup replay reaches `persist` for every event. The upsert refreshes the derived description for old history rows; this route is supported by the inspected source, although a migration runtime case was not executed here.
- [x] Native list/detail responses share the same [summary serializer](../../rpc/service/events.cppm#L266), which includes `description`. The required TypeScript field and mock JSON responses are aligned.
- [x] Descriptions are bounded and use ordinary text rendering. The inspected frontend renders a short preview and a full inspector explanation; React text rendering does not interpret the prose as HTML.
- [x] Unknown events get a cautious fallback. Candidate/support wording generally avoids claiming automatic selection or inevitable loss of eligibility.
- [x] Existing RPC spans/logs cover history reads; a pure text presenter does not require artificial per-event telemetry. No new telemetry boundary or secret-bearing logging was identified.
- [x] No additional high-severity storage/RPC correctness findings were established in the inspected changes. The observed native test build errors are in unchanged snapshot-test code.

## Validation

| Command | Runs | Result | Duration |
|---|---:|---|---:|
| `scripts/show_project_paths.bat` | 1 | Confirmed the paired worktree paths | 0.07 s |
| `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectEventHistorySearchesAndPagesTheFullSnapshot` | 1 | Build failed before executing the selected test | Approximately 117 s |
| `build.bat rpc` | 1 | Production RPC/backend build passed, exit 0 | Approximately 101 s |
| `pnpm --filter @recode/webview test -- tests/eventsLogViewer.test.tsx` | 1 | 3 cases: 2 passed, 1 failed (ED-M04) | 3.68 s command / 2.67 s Vitest |
| `pnpm run typecheck` | 1 | Contracts build, webview and extension typechecks passed | 10.54 s |
| `git diff --check` plus worktree status | 1 per repository | No source changes or tracked whitespace defects; only the new reports in backend status | 0.28 / 0.27 s |
| Read-only PowerShell Markdown reference/whitespace validator | 1 | 31 relative targets and source-line bounds passed; no trailing whitespace | 0.15 s |

Native build commands were invoked with PowerShell's current-directory prefix: `.\build.bat`. Their durations are estimates from the build log creation and last-write UTC timestamps. Logs are retained locally at [focused native test build](../../../build/event-description-review-build.log) and [production compile](../../../build/event-description-review-compile.log); ignored build artifacts are not committed.

The native test build's first reported compiler error is `C2065: function_name: undeclared identifier` at [backend_service_snapshot_tests.cppm](../../rpc/tests/backend_service_snapshot_tests.cppm#L983). Subsequent path construction/copy diagnostics and helper-call errors follow. That file is absent from the reviewed event-description commit diff. This is a baseline code compilation blocker, not an event-description test failure. No unrelated fix was applied, and the selected native integration case did not run.

Source validation covered all 18 explicit native description branches, the unknown fallback, migration/backfill flow, the relevant event factories and projection effects, list/detail serialization, frontend preview/inspector/accessibility changes, mock description generation, and the existing relevant history tests. Source-level reproduction arguments are distinguished above from executed tests.

Full-project builds/tests, a live RPC session, E2E layout inspection, fault-injection migration cases, and performance profiling were not run. This is an investigation/report task with no feature changes; broader checks would not validate the missing semantic detail and the focused native test target already has a baseline compile blocker. Format/tidy/lint tools were not run.

## Unresolved Questions and Residual Risks

- The actual old/new `PacketControlFlags` fields were not inspected. Proposed field-specific prose is illustrative; the available user example establishes only name, kind, and byte size.
- A description policy must choose how many field changes appear before a bounded omission count, and how much detail belongs in the timeline versus inspector. This affects presentation, not whether verified diffs can be generated.
- Historical type-name resolution, schema evolution, repeated commits, removals, and merged body/metadata partitions need explicit tests before implementing richer descriptions.
- Contextual support/eligibility explanations can require substantial graph work; a candidate-specific factual explanation should be implemented before promising exhaustive effective-state diffs.
- The reviewed native migration/backfill path was inspected but not executed in a dedicated old-database test. Passing production compilation does not prove that runtime case.
- The unrelated native test build blocker and ED-M04 prevent reporting a completely green validation result.

## Review Outcome

Open findings: **0 critical, 1 high, 4 medium, 1 low**. The existing implementation is a partial solution to the original descriptive requirement. More detailed and specific explanations are feasible, including actual structure-field changes, without requiring finer-grained durable events. The strongest improvement is a deterministic backend change presenter using supported typed payloads and historical context. Findings remain open; no fixes were authorized or applied during the review.
