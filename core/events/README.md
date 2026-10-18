# Core Events

The event modules define persistent state-change payloads and the append-only envelope schema. `EventHistorySummary` is the projection-facing row contract for readable project history; runtime derives its description from committed event facts without changing authoritative payloads.

- [`event.cppm`](event.cppm) owns drafts, committed envelopes, batches, deterministic fields, and checksums.
- [`project_events.cppm`](project_events.cppm), [`memory_events.cppm`](memory_events.cppm), [`data_object_events.cppm`](data_object_events.cppm), [`code_events.cppm`](code_events.cppm), [`reference_events.cppm`](reference_events.cppm), [`function_events.cppm`](function_events.cppm), [`symbol_events.cppm`](symbol_events.cppm), [`type_events.cppm`](type_events.cppm), and [`analysis_events.cppm`](analysis_events.cppm) create typed project-state event drafts.
- `AnalyzerReferenceSetStateChanged` replaces one complete analyzer-owned reference set for a specific resource. An empty complete set explicitly clears that producer/resource scope; incomplete runs do not publish a replacement. Schema v2 persists reference origin, location subtype, offset, shift, and register/external location name while the decoder retains schema-v1 replay compatibility.
- Function events retain complete current function facts, normalized body ranges, basic-block topology, ABI signatures, and committed variable edits. Data-object events retain each typed range candidate independently, distinguish unknown/unavailable/empty/present facts, and record explicit selection or tombstone removal. Reference events preserve the full typed `Reference` row and its producer provenance for replay.
- [`events.cppm`](events.cppm) is the aggregate import used by runtime persistence and projection code.

Events carry enough value data to rebuild projections without invoking services. Binary physical framing is implemented in [`../../runtime/event_store`](../../runtime/event_store).
