# Storage Scaling Fixtures and Baseline Runner

This directory owns a deterministic synthetic event generator, its fast correctness tests, and a standalone backend
storage benchmark. The workload creates `ListingStateChanged` events across four address spaces, direct calls with
repeatable hot and cold targets, and optional `FunctionStateChanged` events. It requests each event by ordinal, so the
runner builds bounded batches instead of retaining a full generated workload in memory.

## Contents

- [`fixture_generator.cppm`](fixture_generator.cppm) exports `StorageScaleFixture`, which makes stable listing and
  function event drafts and computes expected call-reference counters.
- [`windows_metrics.cppm`](windows_metrics.cppm) contains the small Win32/PSAPI boundary for process working-set and
  host memory measurements, keeping those headers out of the benchmark translation unit.
- [`fixture_tests.cppm`](fixture_tests.cppm) checks same-seed payload stability, seed sensitivity, address-space
  variation, and expected event/reference counters.
- [`benchmark_main.cpp`](benchmark_main.cpp) commits through `ProjectionCoordinator`, measures log reopen and fresh
  replay, validates projected row/reference totals, samples exact-address queries, and writes JSON measurements under
  the build tree. SQLite `dbstat` provides per-table/index page bytes. The runner exits non-zero when any integrity or
  count check fails.
- [`event_dedup_benchmark.cpp`](event_dedup_benchmark.cpp) measures the production event log at explicit 100K/1M
  sizes, including recovery and exact duplicate retries. Its comparison mode benchmarks an all-RAM hash-to-ordinal
  index against a SQLite composite primary-key index with a 4,096-key recent cache. It reports lower-bound RAM object
  bytes and SQLite file bytes, and writes a separate JSON report under the build tree. The comparison database is an
  isolated prototype; it is not used as append authority.
- [`projection_apply_benchmark.cpp`](projection_apply_benchmark.cpp) compares batch staging against populated model
  size while concurrent checkpoint reads observe only complete revision boundaries. It records sampled working-set,
  apply-time, and checkpoint-latency measurements as build-tree JSON.
- [`CMakeLists.txt`](CMakeLists.txt) builds the fixture library, standalone benchmark, and CTest fixture suite.

The projection apply measurement populates a large symbol model, then changes a bounded number of existing rows while
a concurrent reader checks that revisions never expose a partial batch. A 1 ms process working-set sampler captures
transient staging; JSON output stays under the build tree. Build the focused storage_scaling target, then run the
executable with --rows=100000 --changes=1024 and repeat with --rows=1000000 --changes=1024 to compare touched-row cost
with a full-model-sized population.

## Build, dependencies, and tests

The parent test directory is [`../CMakeLists.txt`](../CMakeLists.txt), which is included from the root
[`../../CMakeLists.txt`](../../CMakeLists.txt). The fixture depends on `ReCode::Core`; the benchmark also links
`ReCode::Runtime` and Windows `Psapi`; fixture tests use the project's GoogleTest dependency. Build configuration and
vcpkg dependencies are inherited from the repository root and [`../../build.bat`](../../build.bat);
[`build.bat`](build.bat) selects the focused benchmark and fixture-test targets.

The deterministic generator checks run as part of the backend test suite:

```powershell
..\..\build.bat storage_scaling --test
```

The benchmark is deliberately not registered with CTest. Run it explicitly after building the `all` mode:

```powershell
..\..\build\tests\storage_scaling\recode_storage_scale_benchmark.exe --seed=20261016 --instructions=10000
..\..\build\tests\storage_scaling\recode_storage_scale_benchmark.exe --seed=20261016 --instructions=100000 --functions=10000 --timeout-seconds=1800
```

The runner also accepts 1,000,000 instructions and 10,000,000 instructions with 200,000 functions. Those stress sizes
are intentionally opt-in and should use a timeout sized for the current implementation; they do not affect normal
correctness-test duration. Each completed run retains its generated project and `metrics.json` under
`build/test-reports/storage-scaling/` for inspection. Measurements describe the current source revision and hardware;
they do not claim any roadmap target has been met.

The dedicated event-deduplication measurement is also intentionally outside CTest. Run the production append and
recovery workload at 100K and 1M events, then compare the two index layouts at 100K:

```powershell
..\..\build.bat storage_scaling
..\..\build\tests\storage_scaling\recode_event_dedup_benchmark.exe --mode=append --events=100000
..\..\build\tests\storage_scaling\recode_event_dedup_benchmark.exe --mode=append --events=1000000
..\..\build\tests\storage_scaling\recode_event_dedup_benchmark.exe --mode=compare --events=100000
```

Use `--mode=all` to run both measurements for one size. The SQLite comparison rebuilds a fresh table from generated
keys and samples both recent-cache hits and older indexed lookups; it does not prove the recovery, repair, or
transaction protocol needed for a production durable index. The RAM byte estimate is a lower bound that excludes
allocator node overhead, while the SQLite measurement is the actual database file size after close.

## Navigation

- Parent test module: [`../README.md`](../README.md).
- Backend integration and PE oracle: [`../integration/README.md`](../integration/README.md).
- Replay tests: [`../replay/README.md`](../replay/README.md).
- Runtime persistence tests: [`../../runtime/tests/README.md`](../../runtime/tests/README.md).
- Storage behavior inventory: [`../../runtime/storage/EVENTS_AND_SQLITE_PROJECTION.md`](../../runtime/storage/EVENTS_AND_SQLITE_PROJECTION.md).
