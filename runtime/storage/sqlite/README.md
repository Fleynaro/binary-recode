# SQLite Statement Module

This package contains the move-only prepared-statement owner used by the SQLite
projection implementation.

## Navigation

- [`statement.cppm`](statement.cppm) owns prepare/bind/step/finalize behavior.
- Parent package: [`runtime/storage`](../README.md).
- Connection owner: [`../sqlite_connection.cppm`](../sqlite_connection.cppm).
- Projection store: [`../sqlite_projection_store.cppm`](../sqlite_projection_store.cppm).
- Owning module file set: [`../../CMakeLists.txt`](../../CMakeLists.txt).
- Runtime tests: [`../../tests/runtime_tests.cppm`](../../tests/runtime_tests.cppm).

## Ownership and dependencies

`SqliteStatement` uniquely owns one `sqlite3_stmt*` and borrows its open SQLite
connection. The connection must outlive the statement. Binding and stepping
return checked `core::Result` values; callers explicitly finish successful and
failed operations when they need to observe SQLite's finalization result. The
destructor remains a safety net for early returns. The native SQLite API stays
inside the module's global fragment and does not enter the public module
signature.

## Build and tests

`SqliteStatement` supports checked text, signed 64-bit integer, and BLOB binds.
Its `reset_for_reuse()` contract resets execution and clears old parameter
values together, so a cached execution cannot accidentally inherit a prior
row's bindings. Empty BLOBs remain distinct from SQL NULL.

`SqliteConnection` owns the bounded prepared-statement cache and is responsible
for releasing it before connection close and after direct schema or PRAGMA
changes. Stable reducer writes use that cache without producing one trace span
per row; `SqliteProjectionStore::persist_batch` records aggregate SQL metrics on
the transaction span instead. Statements still borrow the connection, so the
connection must outlive all statements it owns.

The source is registered in the runtime target's `CXX_MODULES` file set. From
the repository root, run `build.bat runtime --test` to compile the module and
run its typed-binding, cache invalidation, projection rollback, and event-replay
tests.
