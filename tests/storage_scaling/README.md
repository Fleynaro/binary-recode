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
  replay, validates instruction and function totals through bounded `IProjectQuery` pages, samples indexed exact-name
  function searches and exact-address queries, and writes JSON measurements under the build tree. It releases each
  page before fetching the next, including at the 10M-instruction scale. SQLite `dbstat` provides per-table/index page
  bytes. The runner exits non-zero when any integrity, page-shape, search, or count check fails.
- [`event_dedup_benchmark.cpp`](event_dedup_benchmark.cpp) measures the production event log at explicit 100K/1M
  sizes, including recovery and exact duplicate retries. Its comparison mode benchmarks an all-RAM hash-to-ordinal
  index against a SQLite composite primary-key index with a 4,096-key recent cache. It reports lower-bound RAM object
  bytes and SQLite file bytes, and writes a separate JSON report under the build tree. The comparison database is an
  isolated prototype; it is not used as append authority.
- [`projection_apply_benchmark.cpp`](projection_apply_benchmark.cpp) compares batch staging against populated model
  size while concurrent checkpoint reads observe only complete revision boundaries. It records sampled working-set,
  apply-time, and checkpoint-latency measurements as build-tree JSON.
- [`instruction_chunk_benchmark.cpp`](instruction_chunk_benchmark.cpp) compares delta-coded and fixed-width starts in
  array-of-structures and structure-of-arrays layouts, then measures raw, LZ4, and Zstandard packs for a
  maximum-capacity 16,384-record synthetic scope and instructions decoded from the benchmark executable's real PE image.
- [`listing_chunk_import_benchmark.cpp`](listing_chunk_import_benchmark.cpp) streams synthetic instructions through the
  production object publisher and versioned event factory, reopens the event log, and checks every exact-address chunk
  lookup against a byte-for-byte canonical instruction snapshot oracle. It accepts 1M and 10M records without
  retaining a whole-program draft or instruction collection.
- [`projection_recovery_benchmark.cpp`](projection_recovery_benchmark.cpp) creates up to one million small committed
  events, measures cold SQLite projection creation and warm verified-checkpoint recovery through the production
  coordinator, validates read/persist counts, and records storage and Windows working-set measurements.
- [`CMakeLists.txt`](CMakeLists.txt) builds the fixture library, standalone benchmark, and CTest fixture suite.

The projection apply measurement populates a large symbol model, then changes a bounded number of existing rows while
a concurrent reader checks that revisions never expose a partial batch. A 1 ms process working-set sampler captures
transient staging; JSON output stays under the build tree. Build the focused storage_scaling target, then run the
executable with --rows=100000 --changes=1024 and repeat with --rows=1000000 --changes=1024 to compare touched-row cost
with a full-model-sized population.

## Build, dependencies, and tests

The parent test directory is [`../CMakeLists.txt`](../CMakeLists.txt), which is included from the root
[`../../CMakeLists.txt`](../../CMakeLists.txt). The fixture depends on `ReCode::Core`; the event, projection, and
instruction-chunk benchmarks link `ReCode::Runtime` and Windows `Psapi`. The instruction-chunk benchmark also links
`ReCode::PeLoader` and `ReCode::SleighRuntime` to decode a real executable slice. Fixture tests use the project's
GoogleTest dependency. Build configuration and vcpkg dependencies are inherited from the repository root and
[`../../build.bat`](../../build.bat);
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

For bounded query-provider scale checks, `--instructions=0 --functions=200000 --queries=1000` pages through the full
function collection and samples exact indexed name searches across it. The separate listing-chunk import benchmark
accepts `--instructions=10000000` and traverses all active instruction candidates in pages capped at 512 rows, without
constructing a binary-wide instruction vector.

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

The historical T04 comparison below predates the runtime's mmap-enabled default and used mmap off for the default
case. It remains a single-run record of the earlier storage baseline, not evidence for the current mmap default. A new
comparison should explicitly run with `--sqlite-mmap-bytes=0` and `--sqlite-mmap-bytes=9223372036854775807` on the
same build and dataset. That comparison used 10K instructions for the tuning sweep and 100K for the larger path; the
10K values are single runs, so small timing differences are not stable enough to select a default:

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

### Instruction-chunk layout and codec benchmark

The instruction-chunk runner uses the active fixed 16 KiB logical address scope and 64 KiB independently decodable
object segments. It first compares delta-varint versus bounded 32-bit offsets and AoS versus SoA for record starts and
lengths; those layout figures intentionally exclude chunk identity, masks, context intervals, and extension metadata.
It then measures the complete canonical version-two chunk through the production object store with raw, LZ4, and
Zstandard codecs. Each codec case checks publication, full integrity verification, 64 deterministic random 64-byte
range reads, one complete sequential reconstruction, and a one-record scope replacement that republishes a new
immutable object. JSON records encode and scan times, update and write time, random p50/p95, stored and
filesystem-allocated bytes, segment counts, and process working-set snapshots. Working-set values are
process-wide observations, so use them to compare runs of the same executable rather than as isolated per-codec
allocation totals.

```powershell
..\..\build.bat storage_scaling
..\..\build\tests\storage_scaling\recode_instruction_chunk_benchmark.exe
```

The executable synthesizes 16,384 boundaries with context intervals, sparse masks, variable lengths,
and tagged flow facts. Its second workload loads its own PE image, decodes one executable slice with the compiled
x86-64 Sleigh specification, and records the resulting boundaries. Results are emitted under
`build/test-reports/storage-scaling/instruction-chunks-*/instruction-chunk-benchmark.json`. This is an opt-in
measurement, not a production codec-selection or format-layout switch.

### Bounded durable listing import

Run the production `ListingChunkPublished` object/event path at one or ten million synthetic boundaries:

```powershell
..\..\build.bat storage_scaling
..\..\build\tests\storage_scaling\recode_listing_chunk_import_benchmark.exe --instructions=1000000
..\..\build\tests\storage_scaling\recode_listing_chunk_import_benchmark.exe --instructions=10000000
```

The runner retains one aligned scope at a time and places instructions one byte apart to exercise maximum boundary
density. It writes each object before appending its event, then reopens the log and checks every record lookup and exact
canonical snapshot. It also rebuilds the production SQLite projection, pins one query revision, and uses
`IProjectQuery::for_each_listing_instruction_batch` to traverse every active Listing record in batches capped at 512
rows while checking exact sorted 64-bit addresses. This is the same chunk-streaming contract used by undefined-function
coverage; it uses the persistent active-scope index and remains usable while the optional positional Listing rank index
is still being backfilled. The report under
`build/test-reports/storage-scaling/listing-chunk-import-*/listing-chunk-import.json` records instruction count,
chunk-event count, object bytes, exact compatibility query count, lazy traversal count, maximum page rows, and elapsed
time. The traversal retains one active scope group in the query cache and does not collect the whole-program
instruction stream in memory. It then commits one replacement against the first candidate and verifies that exactly one
sparse overlay row appears while the immutable chunk row count stays constant. The report includes that commit duration
and the before/after row counts, allowing a ten-million-instruction run to verify edit work stays scoped to one chunk
and one overlay. T11 measurements also record history/FTS row counts, history table/index page bytes from `dbstat`, and
selected-event detail lookup time; history and FTS rows must scale with chunk publications plus explicit user edits,
not with the number of contained instructions.

### Cold and warm projection recovery

Measure the production projection checkpoint path at up to one million small events:

```powershell
..\..\build.bat storage_scaling
..\..\build\tests\storage_scaling\recode_projection_recovery_benchmark.exe --events=1000000
```

The cold pass starts with no `projection.sqlite` and must rebuild and persist every event. The warm pass reopens the
same active event history and database, must validate the checkpoint, and must persist zero events. Both passes still
read the full event stream to reconstruct the in-memory `SoftwareModelProjection`; the warm measurement therefore
covers SQLite checkpoint reuse and full RAM restoration, not the query-provider cutover. The JSON report records both
project-open durations, recovery strategies, memory-model read counts, SQLite persist counts, log/database bytes,
current working set after each pass, and process peak working set. Generated project files are removed; only the report
under `build/test-reports/storage-scaling/` remains.

The following T07 table is a historical baseline from the former 256 KiB, version-one format. It is retained for
comparison only; the active runner now measures version-two scopes capped at 16,384 records. Except for the first
scope-relative address, the delta and length fields used one byte each in these workloads; the 32-bit layouts use
eight bytes per row.

| Dataset | Instructions | Delta AoS / SoA | Fixed AoS / SoA |
| --- | ---: | ---: | ---: |
| Synthetic | 100,001 | 200,002 B | 800,008 B |
| Real PE slice | 153,734 | 307,469 B | 1,229,872 B |

The same run measured complete chunks with 64 KiB object segments. These are single-run timings and filesystem
allocation sizes from this build; use the emitted JSON for every field and repeat runs before choosing production
defaults.

| Dataset | Codec | Stored / allocated bytes | Write / update ms | Random 64 B p95 | Sequential read ms |
| --- | --- | ---: | ---: | ---: | ---: |
| Synthetic | Raw | 1,009,679 / 1,011,712 | 14.96 / 68.97 | 226.4 µs | 1.10 |
| Synthetic | LZ4 | 8,128 / 8,192 | 8.94 / 60.49 | 174.9 µs | 0.60 |
| Synthetic | Zstandard | 5,338 / 8,192 | 9.74 / 62.36 | 184.5 µs | 0.70 |
| Real PE slice | Raw | 1,713,315 / 1,716,224 | 23.20 / 89.81 | 195.6 µs | 1.83 |
| Real PE slice | LZ4 | 203,216 / 204,800 | 17.68 / 89.57 | 201.3 µs | 1.69 |
| Real PE slice | Zstandard | 102,759 / 106,496 | 20.23 / 96.14 | 285.6 µs | 2.18 |

## Navigation

- Parent test module: [`../README.md`](../README.md).
- Backend integration and PE oracle: [`../integration/README.md`](../integration/README.md).
- Replay tests: [`../replay/README.md`](../replay/README.md).
- Runtime persistence tests: [`../../runtime/tests/README.md`](../../runtime/tests/README.md).
- Storage behavior inventory: [`../../runtime/storage/EVENTS_AND_SQLITE_PROJECTION.md`](../../runtime/storage/EVENTS_AND_SQLITE_PROJECTION.md).
