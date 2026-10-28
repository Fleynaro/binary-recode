# Task: Explain migration and projected models for strings, bookmarks, and data

## Task Statement

Explain how the current migration handles strings and bookmarks, including whether each is stored in a separate SQLite projection table and which event types represent them. Describe the current model for `Data`: whether it exists as an entity or whether the project currently has only symbols and data types. Assess the proposed representation of strings as symbols that have an address and data type but may have no name, and recommend a suitable model based on the existing architecture.

## Execution Timeline

- 2026-10-28 16:49:22 UTC — Started repository investigation and created this report.
- 2026-10-28 16:49–16:51 UTC — Traced GZF source rows through the extractor, project migration importer, canonical event reducers, and SQLite projection schema.
- 2026-10-28 16:51 UTC — Completed the read-only investigation and recorded findings below.

## Implementation Details

Investigation only. No product source or behavior was changed. The current path is:

- GZF `Data` rows are emitted as `defined_data`; rows identified as string data also produce a separate migration-stream entity with kind `string`, decoded text (when saved bytes permit), type identity, address, and byte length. `Bookmarks*` source tables produce migration entities of kind `bookmark`.
- The migration stream is an intermediate provider contract, not itself the durable project event log. `ProjectSession` promotes a decoded `string` entity into a `DataObject` and queues `DataObjectStateChanged` (aggregate `data_object`). If string bytes are unavailable or the resulting value is empty, no typed-data event is queued. The original `defined_data` migration family has no canonical promotion in this import path.
- Typed data is projected into SQLite `data_objects`; string-valued rows also maintain the external-content trigram FTS index `data_object_string_search_fts`. There is no separate `strings` table.
- The backend intercepts migrated `bookmark` stream entries into `listing_state_.bookmarks` and exposes them through the Listing RPC. They do not become event-log records or SQLite projection rows. The ordinary bookmark create/update/delete RPCs also mutate this backend state array.
- `DataObject` is already the domain entity for an address range with optional type/value facts, display text, selection, and provenance. `Symbol` is a distinct named identity model and currently carries a string name field. This supports representing strings as typed data objects, with an optional associated symbol only when there is a meaningful name.

Relevant sources: [GZF extractor](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm), [project migration importer](../runtime/project/project_session.cppm), [backend bookmark handoff](../runtime/rpc/backend_service.cppm), [DataObject model](../core/domain/data_object.cppm), [symbol model](../core/domain/symbol.cppm), [typed-data events](../core/events/data_object_events.cppm), [SQLite schema](../runtime/storage/sqlite_projection_store.cppm), and [event/projection documentation](../runtime/storage/EVENTS_AND_SQLITE_PROJECTION.md).

## Problems and Resolutions

- The initial whole-repository search used broad terms such as `Data` and `string`, producing a very large, truncated result with unrelated decompiler matches. Narrowed searches to migration, event, projection, and domain sources.
- One batched `rg` command included a nonexistent `runtime/contracts` path and returned an OS path error for that subquery. The contracts of interest were under `core/contracts`; the relevant conclusions were verified directly in the implementation and SQLite documentation.
- The migration entity names resemble durable entity names, so it was necessary to trace their consumers rather than infer persistence from the progress-family count. Following the importer showed that `string` is promoted but `bookmark` is retained by a separate backend path.

## Validation

- Read-only source inspection using `rg -n` searches and focused PowerShell `Get-Content` slices across the files linked above. Confirmed the string extraction and promotion branches, the bookmark retention and Listing state assignment, event definitions, and the `data_objects`/FTS DDL.
- No build or tests were run: this was an investigation and explanation task, with no code behavior changes to validate.
- The broad initial `rg` search was run once; after its output was truncated it was replaced with narrow searches. No expensive validation command was repeated.

## Performance and Process Reflection

- Total elapsed wall-clock time: approximately 1 minute 50 seconds, measured from the UTC clock at task start and near completion.
- Investigation and synthesis took approximately 1 minute 40 seconds; report creation/update and command overhead took approximately 10 seconds. Individual source-inspection commands generally returned in 0.3–0.6 seconds; the broad initial search took 3.5 seconds and produced excessive output.
- Build/test durations and invocation counts: not applicable; no build or test command was run.
- Time lost to retries/setup: approximately 3 seconds of extra search effort due to the initial broad query and the invalid `runtime/contracts` path. Both were corrected by narrowing the source scope and using the actual core contract location.
- No parallel agents or worktrees were used. A similar investigation would be faster if the first search targeted migration extractor, project session, event reducer, and SQLite schema immediately, avoiding repository-wide generic `Data`/`string` terms.

## Final Outcome

- Confirmed that strings are represented by `DataObject` snapshots and live in `data_objects` with a `string_value` flag plus a dedicated FTS search index, not in a separate strings table.
- Confirmed that the durable event for a promoted string is `DataObjectStateChanged`; `DataObjectRemoved` is the matching typed-data removal event. The temporary migration entity kind `string` is not itself a durable event.
- Confirmed that migrated bookmarks are exposed through backend-owned Listing state and currently have no canonical bookmark event or SQLite table.
- Confirmed that the project has a distinct `DataObject` domain model in addition to `Symbol` and `DataTypeDescriptor`. Recommend keeping string content/range/type in `DataObject`; use a symbol only if a named address identity exists, rather than creating anonymous symbols for string values.
- No implementation changes or follow-up code were requested.
