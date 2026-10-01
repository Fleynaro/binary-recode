# Software Model Projection

This package separates immutable project queries from event reduction while
keeping the event-backed rows and synchronization owned by the parent
[`SoftwareModelProjection`](../software_model_projection.cppm).

## Modules and navigation

- [`query.cppm`](query.cppm) implements the read-only `IProjectQuery` copy and
  range operations over a borrowed `QueryContext`. It owns no canonical rows;
  every method takes the projection's shared lock before accessing its values.
- Parent projection package: [`../README.md`](../README.md).
- Parent runtime build and C++ module file set:
  [`../../CMakeLists.txt`](../../CMakeLists.txt).
- Owning runtime tests:
  [`../../tests/runtime_tests.cppm`](../../tests/runtime_tests.cppm), with
  event replay coverage and project query assertions.
- Event definitions and serialized payload decoding:
  [`../../../core/events/`](../../../core/events/) and
  [`../../../runtime/event_store/event_codec.cppm`](../../event_store/event_codec.cppm).
- Build workflow: [`../../../build.bat`](../../../build.bat), using its
  `runtime` mode for this module and its tests.

## Ownership and dependencies

`QueryContext` borrows a shared mutex, the current revision, and const
references to reducer-owned maps. The caller must keep the projection alive for
the full query call. `SoftwareModelProjection` continues to own event ordering,
batch rollback, replay, and every mutation; the query module only returns
immutable copies. Both source modules use the project's `ReCode::Core` API and
the C++ standard library; the package adds no external dependency.

## Validation

Run `build.bat runtime --test` from the repository root after query or reducer
changes. The runtime suite checks event replay, idempotency, and projection
queries through the same API used by `ProjectSession`.
