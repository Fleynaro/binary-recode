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

### Immutable object codec and inline-size benchmark

The same executable has an opt-in benchmark for the generalized object store. It runs raw, LZ4 block, and Zstandard
segment codecs on structured and high-entropy data from 512 bytes through 4 MiB, checking write, verify, range-read,
and same-content reuse results. It also inserts the same unique payloads into a SQLite BLOB table and publishes each
payload as a raw object pack. `dbstat` reports the table's allocated page bytes, and the Windows file-allocation
measurement includes the per-pack cluster rounding that `file_size` alone misses. The sample count is 64 through 64
KiB and 4 at 1 and 4 MiB; each SQLite sample has an equivalent object pack.

```powershell
..\..\build.bat storage_scaling
..\..\build\tests\storage_scaling\recode_storage_scale_benchmark.exe --object-store-benchmark=true --output-dir=..\..\build\test-reports\storage-scaling
```

One run on the current Windows filesystem measured the following inline-table page bytes and raw-pack allocation
bytes. The recommendation is to keep domain payloads up to 1 MiB inline when both choices are available; at the next
tested size (4 MiB), the raw packs used fewer allocated bytes. This is a size-policy recommendation based on equal
payload samples, not a claim about write latency or a production switch. The existing event payload path remains at
its established 1 MiB externalization boundary, and `ObjectStore` does not force a caller to use either layout.

| Payload size | Samples | SQLite table pages | Raw pack file bytes, structured / high entropy | Raw pack allocated bytes |
| ---: | ---: | ---: | ---: | ---: |
| 512 B | 64 | 45,056 | 42,752 / 42,880 | 262,144 |
| 4 KiB | 64 | 299,008 | 272,192 / 272,320 | 524,288 |
| 16 KiB | 64 | 1,085,440 | 1,058,688 / 1,058,816 | 1,310,720 |
| 64 KiB | 64 | 4,231,168 | 4,204,416 / 4,204,544 | 4,456,448 |
| 1 MiB | 4 | 4,206,592 | 4,196,864 / 4,196,872 | 4,210,688 |
| 4 MiB | 4 | 16,797,696 | 16,785,920 / 16,785,928 | 16,793,600 |

The stored-byte comparison alone makes packs look smaller even at 512 bytes, but their separate files consume at least
one filesystem allocation unit each. Measuring allocated bytes changes the decision: SQLite uses fewer bytes through
1 MiB, while raw packs become slightly smaller at 4 MiB. This crossover depends on the target filesystem and SQLite
page size. The raw pack header/index overhead is 138 bytes for structured data and 140 bytes for high-entropy data
through 64 KiB; per-segment index entries increase that metadata for larger objects. The codec matrix also shows that
compression is workload dependent: structured payloads shrink substantially, while high-entropy payloads may grow.
Use the emitted `object-store-benchmark.json` for the full 36-case codec results and inline-size comparisons.

### SQLite write-path tuning

The listing benchmark accepts isolated writer settings so the same event workload can measure WAL page size, cache
budget, mmap limit, temp-store mode, and durability mode without changing the production defaults. Settings are applied
to fresh projection databases and read back from the writer after ingestion. `--sqlite-page-size` only changes a new
database; the runner creates a fresh project for every run. `--sqlite-synchronous` accepts only `full` or `extra`, so
the comparison never turns off FULL-or-stronger commit durability.

```powershell
..\..\build\tests\storage_scaling\recode_storage_scale_benchmark.exe --seed=20261017 --instructions=100000 --functions=0 --batch-size=64 --timeout-seconds=600
..\..\build\tests\storage_scaling\recode_storage_scale_benchmark.exe --seed=20261017 --instructions=100000 --functions=0 --sqlite-cache-kib=4096 --timeout-seconds=600
..\..\build\tests\storage_scaling\recode_storage_scale_benchmark.exe --seed=20261017 --instructions=100000 --functions=0 --sqlite-mmap-bytes=67108864 --timeout-seconds=600
..\..\build\tests\storage_scaling\recode_storage_scale_benchmark.exe --seed=20261017 --instructions=100000 --functions=0 --sqlite-temp-store=memory --timeout-seconds=600
..\..\build\tests\storage_scaling\recode_storage_scale_benchmark.exe --seed=20261017 --instructions=100000 --functions=0 --sqlite-page-size=8192 --timeout-seconds=600
..\..\build\tests\storage_scaling\recode_storage_scale_benchmark.exe --seed=20261017 --instructions=100000 --functions=0 --sqlite-synchronous=extra --timeout-seconds=600
```

The generated JSON includes the live `sqlite_settings`, committed batch count, cached statement executions,
preparations and reuse hits, parameter count/bytes, accumulated SQL duration, slow/failure counts, cached-statement
span count, transaction-control span count, separate event-log/database/WAL file sizes, the writer WAL size sampled
after ingestion, and per-table/index page sizes. Compare ingestion and replay time along with those counters and
database/WAL sizes; a faster isolated run is not sufficient to change production settings.

One T04 comparison on the same Windows x64 build used 10K instructions for the tuning sweep and 100K for the larger
production path. The 10K values below are single runs, so small timing differences are not stable enough to select a
new default:

| Writer setting | Ingest (ms) | Replay (ms) | Query p95 (µs) | Project files (bytes) |
| --- | ---: | ---: | ---: | ---: |
| WAL, 4 KiB, 2 MiB cache, mmap off, temp default, FULL | 1,549.6 | 644.6 | 1.1 | 58,200,765 |
| Cache 512 KiB | 1,714.3 | 757.5 | 2.0 | 58,200,765 |
| Cache 4 MiB | 1,601.2 | 641.4 | 1.5 | 58,200,765 |
| Mmap 64 MiB | 2,043.5 | 891.2 | 1.2 | 58,200,765 |
| Temp store in memory | 1,576.7 | 661.3 | 1.6 | 58,200,765 |
| Page size 8 KiB | 1,508.3 | 598.3 | 1.4 | 66,110,653 |
| Synchronous EXTRA | 1,598.5 | 693.7 | 1.3 | 58,200,765 |

Every 10K variant used the same 71,413 cached statement executions, 9 preparations, and 71,404 cache hits. A 100K
default run completed with 100,001 events in 17,931 ms ingestion and 7,909 ms replay; a repeat measured 20,994 ms
and 10,260 ms. Both retained 4 KiB pages, `cache_size=-2000`, mmap off, temp default, and FULL (`synchronous=2`).
The repeat recorded a 5,743,312-byte writer WAL after ingestion, 13,048,104 bytes across final WAL files, and
442,781,696 bytes across the two database files. A separate 100K 8 KiB-page run measured 17,747 ms ingestion and
7,395 ms replay with 512,195,349 total project-file bytes, and 3.3 µs query p95 versus 2.4 µs for the first 4 KiB
run. The final 100K default run after the writer checks measured 17,909.8 ms ingestion and 7,880.62 ms replay; it
recorded 714,069 SQL calls, 9 preparations, 714,060 cache hits, a 5,755,672-byte writer WAL after ingestion,
13,056,344 bytes across final WAL files, and 442,544,128 bytes across the two database files. The separate 10K
final-default run measured 1,545.58 ms ingestion, 638.554 ms replay, and 1.2 µs query p95. The small one-run page
size advantage came with no consistent 10K result and a query-latency tradeoff, so production retains the 4 KiB page
size and existing cache, mmap, temp-store, and FULL synchronous settings. The T04 statement and transaction changes,
rather than a PRAGMA weakened for speed, account for the substantial improvement over the T03 baseline.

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
