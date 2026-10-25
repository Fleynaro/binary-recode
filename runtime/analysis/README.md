# Runtime Analysis

Runtime analysis owns analyzer registration, dependency ordering, trigger coalescing, cancellation context, and execution. Feature algorithms remain service implementations.

- [`analyzer_registry.cppm`](analyzer_registry.cppm) rejects duplicate IDs, validates prerequisites, and orders analyzers by priority and stable ID.
- [`trigger_coalescer.cppm`](trigger_coalescer.cppm) removes duplicate event triggers while retaining ordered envelopes.
- [`analysis_scheduler.cppm`](analysis_scheduler.cppm) invokes triggered analyzers against immutable, revision-stamped inputs, rejects stale revisions/cancellation/failure, and returns validated analyzer results to the project commit lane.
- [`read_set_currentness.cppm`](read_set_currentness.cppm) checks typed project-model rows, whole-collection fingerprints, artifact bytes, and decoder configuration against bounded pinned queries. Malformed, changing, or over-budget reads fail closed.

The project coordinator captures an immutable project query before scheduler execution and checks the captured revision before publication. The coordinator releases the commit lane while native analysis runs, reacquires it to inspect current project state, and retries stale work from fresh inputs. Validated results publish through one event batch.

`AnalyzerRegistry` captures each descriptor at registration and returns it with the implementation in scheduler order. Runtime owns scheduling and publication; analyzers read their inputs through project/provider contracts and do not write directly to the event log or SQLite.
