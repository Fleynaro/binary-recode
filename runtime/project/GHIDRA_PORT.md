# Ghidra Port Evidence

Project lifecycle and analysis behavior use Ghidra's `Program`, `DomainFile`,
`ProgramManager`, `AutoAnalysisManager`, and loader initialization as behavioral
reference points. The C++ runtime is an independent implementation; this
refactor changes ownership boundaries and does not claim full equivalence with
those Java APIs.

## Current C++ ownership

- [`loading/primary_binary_loader.cppm`](loading/primary_binary_loader.cppm)
  loads and maps the primary PE, initializes Sleigh, decodes entry/export seeds,
  and drafts the initial canonical memory, symbol, listing, and function facts.
- [`analysis/legacy_analysis_adapter.cppm`](analysis/legacy_analysis_adapter.cppm)
  owns the compatibility analyzer profile and optional translation of legacy
  analyzer facts into canonical event drafts. It does not commit them.
- [`analysis/analysis_coordinator.cppm`](analysis/analysis_coordinator.cppm)
  sequences the native and legacy passes, durable run markers, result merging,
  and session commit callbacks.
- [`project_session.cppm`](project_session.cppm) retains project lifecycle,
  locking, service ownership, and the authoritative event commit lane.
- [`../event_store/`](../event_store/README.md) stores replayable events;
  [`../projections/`](../projections/README.md) applies them to the query model;
  [`../storage/`](../storage/README.md) persists its rebuildable projection.
- The public C++ facade is [`../api/project_facade.cppm`](../api/project_facade.cppm),
  and its project composition is registered in [`CMakeLists.txt`](CMakeLists.txt).
- Lifecycle, loading, legacy profile, promotion, and replay coverage lives in
  [`tests/project_tests.cppm`](tests/project_tests.cppm) and
  [`../tests/runtime_tests.cppm`](../tests/runtime_tests.cppm).

## Preserved boundaries

The project session intentionally does not expose Java database handles or PE
parser ownership. Input loading emits replayable memory/listing/function state
events, while revisions and resource identities provide deterministic reopen
behavior. Loader and analysis collaborators receive borrowed state and return
event drafts/results; the session still serializes commits and retains the
append, projection-apply, persistence, and publication order. The legacy
pipeline remains a compatibility implementation alongside the native
scheduler. Its conversion is optional and is not represented as equivalent to
Ghidra's full analysis database or decompiler behavior.
