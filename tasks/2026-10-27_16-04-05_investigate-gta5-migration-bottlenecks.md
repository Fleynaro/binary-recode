# GTA5 GZF Migration Bottleneck Investigation

## Task Statement

Stop the currently running GTA5 migration. Investigate the full migration path in Grafana and repository source code, from GZF archive reading and entity extraction through normalization, canonical event-log writes, SQLite projection, and project publication/opening. Identify as many potential bottlenecks as the available evidence supports. Correlate logs and spans with source code, record measured findings and clearly labeled hypotheses, and produce a detailed English Markdown report with relative source links. Do not present an unverified cause as a measured fact. The user additionally requested that every hypothesis be written into the report.

This is a diagnostic task. Do not resume the migration or make application code changes.

## Migration Pipeline and Transformations

This section describes the pipeline implemented in the inspected source and what the interrupted run actually reached. Archive extraction finishing does not mean that the project event history and SQLite projection are ready.

### 1. Validate and open the source archive

The RPC migration handler validates the selected source format and destination, creates the project storage layout, opens the GZF reader, and starts migration progress reporting. The GZF reader traverses archive database tables and records through streaming callbacks. It does not first expand the whole archive into a single in-memory object graph. It can dispatch bounded record batches to worker threads; source indexes and per-entity transforms still consume time and memory.

Relevant code: [GZF project migrator](../services/migrators/ghidra/gzf/gzf_project_migrator.cppm#L30), [GZF database reader](../services/migrators/ghidra/gzf/gzf_database_reader.cppm#L75), [backend migration RPC](../runtime/rpc/backend_service.cppm#L2489).

### 2. Index source records and resolve relationships

The extractor scans source tables and builds lookup structures used to associate records across tables. Examples include record-to-address or record-to-symbol lookups, function body/range ownership, parameter ownership, and reference counts. Some derived structures are temporarily kept in memory because later transforms need cross-record resolution; they are not the persistent project model.

A streaming GZF reader does not imply zero memory use or one pass with no repeated source work. Reference counting and source indexing can traverse source rows independently of later entity emission.

Relevant code: [GZF entity extractor](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm#L731), [source record index](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm#L2820).

### 3. Extract and transform Ghidra records into normalized migration records

The extractor reads source families and converts Ghidra-specific records into ReCode migration records. Transformations include resolving source record IDs to addresses and names, normalizing address spaces and ranges, mapping function metadata and parameters, converting data types and components, resolving references, forming listing instruction/chunk data, and mapping strings, comments, bookmarks, source locations, relocations, memory, and other records where a canonical mapping exists.

| Family | Observed volume or timing | Purpose and transformation |
|---|---:|---|
| Program, address spaces, memory regions/blocks and saved bytes | Small relative to instruction volume | Establish program metadata and addressable memory; normalize bytes and ranges. |
| Instructions and listing chunks | 6,382,139 rows; 15 workers; about 74.0 seconds | Convert Ghidra code units into normalized listing records, including addresses, byte lengths, mnemonic/operand/p-code fields when available, and publication chunks. |
| Functions | 169,884; 12 workers; about 240.9 seconds | Resolve names, entries, body ranges, flags and signatures; associate symbols and parameters. Transform is much more expensive than emitting snapshot records. |
| Symbols | 673,522; about 38.4 seconds | Resolve names, namespaces, addresses, and symbol roles. |
| FROM references | 2,950,980 rows; about 35.7 seconds in extraction | Resolve source/target addresses and reference kinds. A separate earlier source-index/reference-count pass also processed 2,950,980 rows. |
| TO references | 835,722; about 3.6 seconds | Extract reverse-direction reference records. |
| Relocations | 191,954; about 6.3 seconds | Convert relocation address/type/target information. |
| Composite types and components | 14,130 composites; 139,193 components; about 3.1 seconds each | Convert aggregate type definitions and their fields/components. |
| Function definitions and parameters | 27,933 definitions; about 4.2 seconds; roughly 34,000 parameters | Resolve signature type references and parameter ownership/order. |
| Comments and comment history | 61,039 current comments; 91,112 history records | Normalize comments and history entries. |
| Bookmarks | 33,921 total; Bookmarks 4 contained 33,896; about 1.5 seconds | Normalize type, address, and description. |
| Strings | 25,090 strings from 441,477 candidate data rows; count pass about 2.1 seconds | Identify string-bearing data and normalize contents/address. |
| Type-file/header records | 206 headers from 82,201 datatype rows; preflight about 1.1 seconds | Associate types with Ghidra header/source-file groupings. |
| Other Ghidra records | 1,224,986 aggregate family records; about 309.4 seconds in the recorded family metric | Combined family metric, not one table or standalone elapsed stage; do not add to overlapping durations. |
| Reference storage | 3,985,688 raw rows; about 64.8 seconds in the recorded family metric | Aggregate reference-family metric that overlaps indexing and extraction. |

These metrics came from different spans/stage counters and often overlap. They are not additive estimates of total runtime. Mapping status is not uniform: the port documentation calls out only a subset of families as having direct canonical mappings. Extraction or snapshot serialization does not prove that a family becomes searchable or persists as a first-class entity. See [GZF port status and mapping notes](../services/migrators/ghidra/gzf/GHIDRA_PORT.md#L6) and [entity-kind mapping](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm#L4907).

### 4. Write a normalized temporary snapshot

Extraction writes normalized records to a temporary newline-delimited JSON snapshot. This run produced 16,524,698 records and 8,524,046,333 bytes (8.524 GB decimal, about 7.94 GiB). It completed at 15:50:47.269 UTC, about 8 minutes 10.8 seconds after migration start.

This is a disk-backed handoff, not the final event history. It bounds RAM compared with retaining the entire normalized dataset, but causes a large write followed by a later read and JSON parse. It is also a significant temporary disk-space requirement.

Relevant code: [snapshot initialization and output](../runtime/rpc/backend_service.cppm#L2537), [project-session snapshot importer](../runtime/project/project_session.cppm#L2016).

### 5. Read snapshot records and form canonical event batches

The project session reads bounded batches: at most 8,192 records or 16 MiB per read batch, with up to 16 workers. It parses JSON records and maps supported records into canonical event types. Event batches are separately bounded at up to 16,384 events or 32 MiB. The source reader, snapshot record batch, and canonical event batch therefore have distinct bounds and transform costs.

Unsupported or partially mapped families can still consume archive scan time, transform time, snapshot disk, snapshot read bandwidth, and JSON parse time before being skipped or reduced. This is a potential correctness/performance issue, not evidence that all extracted records are persisted.

Relevant code: [snapshot line parse and batch limits](../runtime/project/project_session.cppm#L600), [batch promotion and dispatch](../runtime/project/project_session.cppm#L2406), [direct family mapping](../services/migrators/ghidra/gzf/GHIDRA_PORT.md#L6).

### 6. Append canonical events to events.log

The projection coordinator first appends each canonical batch to the authoritative event history. The event log is the durable history source; SQLite is the queryable projection. At stop, events.log was 56,528,575 bytes.

Relevant code: [projection coordinator](../runtime/projections/projection_coordinator.cppm#L335), [event persistence path](../runtime/storage/sqlite_projection_store.cppm#L1095).

### 7. Persist each batch into SQLite

After event append, the coordinator projects the batch into SQLite canonical tables. The migration project uses DELETE journal mode rather than WAL. The inspected connection uses durable FULL synchronization by default; no migration-specific synchronous OFF setting was found. The project projection cache is configured at 256 MiB. Some worker/source SQLite connections have separate smaller cache settings, so their budgets add to the process's overall memory use.

Projection includes event dispatch, SQL preparation/execution, index maintenance, reference projection, listing chunk materialization, cleanup, and transaction commit. One inspected listing path parses instruction JSON and derives flow-reference projection while chunk events are persisted.

Relevant code: [migration journal configuration](../runtime/rpc/backend_service.cppm#L1960), [SQLite synchronization policy](../runtime/storage/sqlite_connection.cppm#L342), [batch persistence](../runtime/storage/sqlite_projection_store.cppm#L1095), [listing-chunk projection](../runtime/storage/sqlite_projection_store.cppm#L3630), [reference projection](../runtime/storage/reference_projection.cppm#L619).

### 8. Apply the batch to the software model and publish progress

After the SQLite call, the software model applies the batch, then the coordinator publishes revision/progress notifications. Append-to-publish time can include SQLite persistence, model application, synchronization/gates, and notification. A SQLite slow-stage warning is useful evidence but does not prove that the entire interval is SQLite execution time.

Relevant code: [coordinator stage order](../runtime/projections/projection_coordinator.cppm#L335), [software-model batch apply](../runtime/projections/software_model_projection.cppm#L84), [chunk model load and validation](../runtime/projections/software_model_projection.cppm#L3720).

### 9. Post-import initialization, function queue, and project open

Only after import/projection does the migration handler continue into model refresh, automatic function task admission, and source-tree initialization. RECODE_AUTO_FUNCTION_GENERATION_LIMIT=500 should admit up to 500 automatic function tasks; explicitly requested functions use the durable queue. The inspected refresh path pages functions and PE metadata instead of rebuilding the previous full instruction-to-function RAM index. This interrupted run did not reach a verified completed migration/open stage, so it gives no timings for refresh, source tree, queue seeding, first listing, or first interactive function decompilation.

Relevant code: [post-import sequence](../runtime/rpc/backend_service.cppm#L2785), [bounded refresh path](../runtime/rpc/backend_service_refresh.cppm#L7), [source-tree handler](../runtime/rpc/service/backend_source_rpc.cppm#L1474), [tree query](../runtime/rpc/service/source/tree.cppm#L160).

## Execution Timeline

All times are UTC. Migration started at 15:42:36.468. The observation cap was 20 minutes. The task-owned Extension Development Host (PID 56720) and backend (PID 36596) were stopped at approximately 16:03:01, about 20 minutes 24.5 seconds after migration start. Both were checked after termination; no other VS Code process was targeted.

- 15:42:36.468: migration began; operation ID op_db7d4aae-fc11-46d0-afd8-6b8cb6f3adba, trace ID 6c198667fe52cc88cce855893e0372dc, backend build revision 2fa4bc8421e1.
- 15:42:38.887: GZF expansion/materialization of the source database image completed. Expanded image: 738,213,888 bytes; expansion took about 2.419 seconds. This is the source DB image, not the 8.52 GB normalized snapshot.
- Early source preparation: 22 source tables and 1,281,567 rows indexed in about 45.48 seconds. A reference-count pass traversed 2,950,980 FROM-reference rows and derived 2,975,777 logical refs in about 31.845 seconds. These passes overlap some source work.
- Preflight: 441,477 candidate data rows checked and 25,090 strings identified in about 2.144 seconds. Type-file preflight examined 82,201 datatype rows and found 206 headers in about 1.098 seconds. Datatype lookup index: 82,201 entries in about 0.982 seconds.
- Extraction ran by family in parallel. Instructions: 6,382,139 rows, 15 workers, about 74.034 seconds wall span (73.876 seconds scan). Functions: 169,884 rows, 12 workers, about 240.870 seconds wall span. Function transform was 240,007.7 ms; emit was 664.4 ms. Function-stage caches: symbol cache 169,884 entries / 119,275,458 bytes; range cache 170,217 / 23,719,602 bytes; parameter-owner index 15,454 / 1,561,915 bytes. These are phase caches, not total process RAM.
- Other extraction counters: symbols 673,522 / 38.363s; FROM refs 2,950,980 / 35.717s; TO refs 835,722 / 3.581s; relocations 191,954 / 6.319s; composites 14,130 / 3.109s; components 139,193 / 3.058s; function definitions 27,933 / 4.216s; parameters roughly 34,000 / 0.821s; current comments 61,039 / 1.406s; comment history 91,112 / 3.142s; bookmarks 33,921, with Bookmarks 4 contributing 33,896 / 1.537s.
- 15:50:47.269: normalized snapshot completed: 16,524,698 records and 8,524,046,333 bytes, roughly 8m10.8s after start.
- 15:50:52.872: first observed data-only batch of 16,384 DataObjectStateChanged events appended. SQLite slow-stage warning at 15:50:53.582, publication at 15:50:53.718: about 0.846s append-to-publish.
- 15:54:09.233: mixed 16,384-event batch appended: 8,706 data objects, 5,779 FunctionStateChanged, 1,899 ListingChunkPublished. SQLite warning at 16:01:19.235; publication at 16:01:42.688. Append-to-publish: about 453.455s. Append-to-warning/end-of-persist boundary: about 430.002s; remaining 23.453s were between warning and publication. This implicates a very slow projection batch but does not isolate SQL, model apply, or the exact breakdown.
- 16:01:43.287: function-only batch of 16,384 appended. Warning at 16:02:47.991 and publication at 16:02:48.352: about 65.065s append-to-publish, about 64.704s to warning boundary.
- 16:02:49.005: another function-only batch of 16,384 appended; no corresponding publish was observed before stop.
- About 16:03:01: task-owned migration process tree stopped at the observation cap.
- At stop: events.log 56,528,575 bytes, event-log revision 65,961, latest published projection revision 49,577. The 16,384 revision gap is consistent with one appended batch pending; no recovery/replay was attempted. SQLite projection size: 911,900,672 bytes.
- At stop: available C: space about 31,094,173,696 bytes. Backend RAM samples were around 716 MB near shutdown and had sampled as high as about 893 MB; these are samples, not a guaranteed peak.
- A temporary snapshot remained after force stop: C:\Users\Fleynaro\AppData\Local\Temp\recode-migration-6112752689740348907.ndjson, 8,524,046,333 bytes. Two attempts to remove that exact file were blocked by automatic command safety policy. No alternate deletion method was used; it remains for manual cleanup.
- Investigation/report task start: 16:04:05 UTC. Report completion: approximately 16:25:36 UTC, about 21m31s wall time including report preparation.

## Implementation Details and Evidence

This was investigation and reporting only. No application code was modified and no migration was resumed.

Durable ordering is append events, persist SQLite projection, apply the software model, then publish. A slow append-to-publish interval is not equivalent to direct SQLite duration. At stop, the event log was at revision 65,961 while the published projection was at 49,577. The destination is incomplete and must not be used as a successful-migration fixture.

The GZF reader streams source records in bounded work. It still performs indexing/preflight passes, builds phase-specific lookup caches, emits a large normalized JSONL intermediate, and later incurs another full read/parse of that intermediate. Streaming accurately describes the reader but does not establish one-pass processing or low total I/O.

Source references:

- [GZF project orchestration](../services/migrators/ghidra/gzf/gzf_project_migrator.cppm#L30)
- [GZF streaming database reader](../services/migrators/ghidra/gzf/gzf_database_reader.cppm#L75)
- [GZF family extraction and transforms](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm#L731)
- [GZF source-record index](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm#L2820)
- [GZF entity-kind mapping](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm#L4907)
- [Snapshot creation and post-import flow](../runtime/rpc/backend_service.cppm#L2537)
- [Snapshot parse and event batch import](../runtime/project/project_session.cppm#L600)
- [Projection coordinator ordering](../runtime/projections/projection_coordinator.cppm#L335)
- [SQLite event batch persistence](../runtime/storage/sqlite_projection_store.cppm#L1095)
- [Listing-chunk event projection](../runtime/storage/sqlite_projection_store.cppm#L3630)
- [Listing chunk orphan cleanup path](../runtime/storage/sqlite_projection_store.cppm#L3683)
- [Per-instruction decode/flow work](../runtime/storage/sqlite_projection_store.cppm#L3702)
- [Reference projection](../runtime/storage/reference_projection.cppm#L619)
- [Software-model batch application](../runtime/projections/software_model_projection.cppm#L84)
- [Software-model chunk load and validation](../runtime/projections/software_model_projection.cppm#L3720)
- [SQLite synchronous policy](../runtime/storage/sqlite_connection.cppm#L342)
- [Refresh model](../runtime/rpc/backend_service_refresh.cppm#L7)
- [Source-tree RPC](../runtime/rpc/service/backend_source_rpc.cppm#L1474) and [tree implementation](../runtime/rpc/service/source/tree.cppm#L160)
- [GZF port coverage and limitations](../services/migrators/ghidra/gzf/GHIDRA_PORT.md#L6)
- [Grafana/Loki/Tempo workflow](../docs/OBSERVABILITY.md#L90)

### Grafana evidence and limitations

Loki queries filtered by operation ID exposed the structured counters and timings summarized above. OBSERVABILITY.md specifies selecting the service stream and then filtering structured metadata; the first query used the wrong service-label form and returned no lines, so it was discarded.

A projection-phase log query returned no entries even though the UI/RPC progressed through projection and SQLite slow-stage warnings were observed. This is an instrumentation/label-coverage gap: phase progress and structured log metadata were not consistently correlated by the query.

A complete Tempo trace retrieval returned about 12,963 spans, dominated by frequent rpc.transport.write progress notifications. A later TraceQL operation query returned no spans, and a subsequent direct retrieval returned an empty object. Conclusions therefore rely on correlated Loki records and directly available span summaries, not a complete causal trace. No root migration completion span exists because this run was terminated.

### SQLite warning statement counts

| Batch | Statement executions | Slow statements over 10 ms |
|---|---:|---:|
| Initial 13-event PE/memory batch | 9,424 | 23 |
| Data-only batch of 16,384 | 173 | 11 |
| Mixed 16,384-event batch | 35,060 | 26 |
| Function-only 16,384-event batch | 742 | 33 |

The connection field maximum_statement_duration_ms is the connection-lifetime maximum (about 90.55 ms in the relevant record), not the maximum duration of that batch. It cannot explain the multi-minute interval by itself. A high statement count is not proof of N+1 behavior without mapping statements to event subtypes.

## Bottleneck Hypotheses

Every item below is a hypothesis unless explicitly marked as directly measured. Confidence describes confidence that the mechanism exists or could contribute, not confidence in a measured share of total runtime.

### H1. Listing chunk projection repeatedly parses instructions and derives flow references

**Confidence:** High that this work exists in the path; medium-high that it contributed materially to the 430-second persistence interval.

**Evidence:** The mixed batch contained 1,899 ListingChunkPublished events. SQLite decodes instruction records and derives flow/reference data in [sqlite_projection_store.cppm](../runtime/storage/sqlite_projection_store.cppm#L3630) and near #L3702. The batch had 35,060 SQL executions and a 430.002-second append-to-warning interval.

**Why it may be costly:** Chunks can contain many instructions; projection may parse each payload, inspect flow, resolve references, and maintain several indexed rows. If chunk JSON is decoded during import, again during SQLite projection, and again during software-model apply, transform work repeats.

**Not proven:** Logs do not break time down by event family or instruction. They do not prove the entire 430 seconds was instruction parsing.

**Verify:** Add bounded timers/counts for chunk decode, instructions visited, flow edges, SQL categories, index maintenance, commit, model apply, and publish. Compare data-only, function-only, and chunk-only fixtures; profile a representative batch.

### H2. Listing-chunk orphan cleanup may rescan too many rows

**Confidence:** Medium.

**Evidence:** Chunk publication includes deletion of rows whose publication ID is not in the active publication set at [sqlite_projection_store.cppm](../runtime/storage/sqlite_projection_store.cppm#L3683).

**Why it may be costly:** If cleanup runs once per chunk/publication and scans the accumulated chunk table, the batch repeats broad work as the project grows.

**Not proven:** No call counts, EXPLAIN QUERY PLAN, affected-row counts, or per-cleanup timings were captured. The SQL may be indexed or called once per batch.

**Verify:** Count calls/affected rows; inspect EXPLAIN QUERY PLAN; test a small publication against a large chunk fixture; scope cleanup to changed publication/scope if semantics permit.

### H3. Software-model application reloads and validates chunks after SQLite processes them

**Confidence:** High that a second chunk-oriented path exists; medium that it explains the 23.453-second tail.

**Evidence:** SoftwareModelProjection applies batches and loads/validates chunks at [software_model_projection.cppm](../runtime/projections/software_model_projection.cppm#L84) and #L3720. Publication followed the SQLite warning boundary by 23.453 seconds.

**Why it may be costly:** Parsing, validation, or materializing chunk state again repeats work.

**Not proven:** The tail can include gates, lock waits, and notification. The warning is not an exact SQLite completion timestamp.

**Verify:** Time persist, model apply, gate waits, and notification separately; count decoded chunk bytes/rows. Consider keeping only bounded model metadata if SQLite is authoritative for listing.

### H4. Function-only batches are expensive despite relatively few SQL executions

**Confidence:** Medium-high that function projection or batch overhead is substantial; low on exact mechanism.

**Evidence:** A 16,384-function batch took about 64.704 seconds to the SQLite warning boundary with 742 SQL executions; another batch began before stop. Source function transform also took about 240 seconds.

**Why it may be costly:** Each function may update function rows, signatures, ranges, search indexes, symbol links, or metadata. Index/FTS writes or per-event object construction may dominate despite a modest statement count.

**Not proven:** No per-function statement, FTS, commit, or CPU profile exists.

**Verify:** Instrument function subtypes and SQL categories; split prepare/step, index/FTS, commit, model apply, notification. Confirm prepared/bulk statements are used in every relevant table.

### H5. The 8.52 GB JSONL snapshot creates substantial extra I/O and conversion

**Confidence:** High that the extra write/read/parse exist; medium-high that they materially affect total runtime.

**Evidence:** 16,524,698 records occupied 8,524,046,333 bytes; importer parses lines before event batching at [project_session.cppm](../runtime/project/project_session.cppm#L600).

**Why it may be costly:** Each normalized entity is serialized, written, read, parsed, then converted to events and SQLite values. Snapshot I/O may contend with source reads and projection writes.

**Not proven:** Disk throughput, JSON CPU, page faults, compression, and per-family bytes were not measured.

**Verify:** Time serialization and parse independently; record bytes/family, CPU, throughput, allocations. Benchmark a bounded binary encoding separately without relaxing streaming limits.

### H6. Some extracted families may lack a complete canonical persistence path

**Confidence:** High that the port notes describe partial mapping; medium-high that unsupported records waste work and risk missing entities.

**Evidence:** [GHIDRA_PORT.md](../services/migrators/ghidra/gzf/GHIDRA_PORT.md#L6) documents partial direct mapping. The extractor reports large aggregate families, while the project importer dispatches supported kinds at [project_session.cppm](../runtime/project/project_session.cppm#L2016).

**Why it may be costly:** Unsupported records may be scanned, normalized, serialized, read, and parsed before being skipped or reduced. Progress can overstate entities actually committed.

**Not proven:** This report does not enumerate every runtime-skipped kind or quantify skipped snapshot bytes. Extraction counts alone do not prove a persistence failure.

**Verify:** Report per family: source rows, extracted rows, snapshot count/bytes, recognized imports, canonical events, projection rows, and skip reason. Add required-family conservation assertions to integration coverage.

### H7. Repeated source-table scans and cross-family staging add extraction I/O

**Confidence:** Medium-high.

**Evidence:** Source indexing processes 22 tables / 1,281,567 rows; reference counting traverses 2,950,980 FROM-ref rows; extraction separately reports FROM refs and other family passes. Index/read code is at [gzf_entity_extractor.cppm](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm#L2820) and #L731.

**Why it may be costly:** Large tables may be revisited for preflight, indexing, relationship counting, and final emission. Multiple passes trade I/O for simpler bounded transforms.

**Not proven:** Passes may share cache pages, use different indexes, or be necessary for forward-reference resolution. Timings overlap and do not reveal exact scan count.

**Verify:** Add per-table cursor counts/bytes, cache hit rates, and pass IDs; map each pass to its consumer. Combine only where memory remains bounded and relationship correctness is preserved.

### H8. Function transformation, not decompression or emission, is a major extraction cost

**Confidence:** High for measured function-transform duration; medium for its share of total time.

**Evidence:** Transform took 240,007.7 ms for 169,884 functions; emit took 664.4 ms. The stage used 12 workers and retained about 145 MB across reported symbol/range/parameter-owner caches.

**Why it may be costly:** Per-function resolution may repeatedly look up symbols, ranges, types, and parameter ownership. Hidden linear searches, repeated object construction, or shared-cache contention could dominate.

**Not proven:** No CPU profile, lookup counts, cache hit rates, contention profile, or scaling curve was captured. Other family work overlaps.

**Verify:** Profile transforms; count lookups/hits/misses; sample slow functions; compare 1/2/4/8/12 workers under fixed input and bounded RAM; inspect nested scans and synchronized maps.

### H9. Durable SQLite sync and rollback-journal commit contribute to projection latency

**Confidence:** Medium that they contribute; low that they alone explain multi-minute batches.

**Evidence:** Project journal mode is DELETE at [backend_service.cppm](../runtime/rpc/backend_service.cppm#L1960); synchronization policy is FULL/EXTRA at [sqlite_connection.cppm](../runtime/storage/sqlite_connection.cppm#L342). No migration-specific synchronous OFF was found.

**Why it may be costly:** FULL sync can force durable flushes; DELETE journal commits and index maintenance can add writes.

**Not proven:** Flush latency, transaction count, commit time, and journal bytes were not measured. The 430-second boundary cannot be attributed to synchronous mode.

**Verify:** Time begin/commit/fsync and bytes written; inspect effective PRAGMAs; benchmark migration-specific durability on a disposable project and verify recovery guarantees before changing settings.

### H10. Project-session locking may serialize import and other work

**Confidence:** High that synchronization exists; low-medium that it caused user-visible delay in this run.

**Evidence:** Import and batch promotion use project-session synchronization in [project_session.cppm](../runtime/project/project_session.cppm#L2016) and #L2406.

**Why it may be costly:** A long-held lock may block RPC reads, progress processing, or background work even when transforms are parallel.

**Not proven:** No lock wait/hold spans or concurrent RPC latency were captured.

**Verify:** Emit lock wait/hold durations with lock name and operation ID. Measure bounded reads during a controlled import; narrow locks only after checking ordering invariants.

### H11. Refresh, source tree, queue setup, or first view may still be slow

**Confidence:** Medium as a follow-up risk; unmeasured in this run.

**Evidence:** These run after import: [backend_service.cppm](../runtime/rpc/backend_service.cppm#L2785), [refresh](../runtime/rpc/backend_service_refresh.cppm#L7), [source tree](../runtime/rpc/service/backend_source_rpc.cppm#L1474).

**Why it may be costly:** Broad source-tree/type enumeration, queue seeding, or initial listing may delay readiness after projection.

**Not proven:** The run stopped before successful projection and post-import work.

**Verify:** In a later completed run, time final append, projection publish, refresh, queue seed, source tree, first bounded listing, and first requested decompilation separately.

### H12. Event idempotency or append tracking may grow in RAM

**Confidence:** Low-medium.

**Evidence:** The coordinator maintains event-log/projection revision ordering; the run reached revision 65,961. RAM samples were 716-893 MB but did not attribute bytes to any index.

**Why it may be costly:** If IDs or hashes are retained process-wide, memory and lookup cost could grow with total events.

**Not proven:** No heap profile or structure-size telemetry demonstrates this.

**Verify:** Report tracking entry count/capacity/bytes over time; determine whether SQLite uniqueness or sequence numbers can satisfy deduplication without an unbounded RAM set.

### H13. Page cache and transform caches can combine into a high RAM budget

**Confidence:** Medium.

**Evidence:** Function caches retained about 145 MB; project projection cache is configured at 256 MiB; source/worker connections have separate limits. Process samples were around 716 MB and up to about 893 MB.

**Why it matters:** JSON buffers, event batches, SQLite cache, decompression buffers, worker caches, and allocator overhead accumulate across concurrent work.

**Not proven:** No phase-aligned process high-water mark or cache attribution exists.

**Verify:** Capture peak working set/private bytes and each cache budget by phase, including worker count and in-flight batch bytes. Confirm caps and eviction/release behavior.

## Problems and Resolutions

- **Grafana query label mismatch:** The first Loki query returned no rows due to the wrong service-label form. The documented structured-metadata workflow was then used; only valid correlated results are included.
- **Trace output volume and inconsistent access:** The full trace was dominated by frequent progress spans. TraceQL returned no results later and a subsequent direct read returned an empty object. Conclusions are limited to returned aggregates and Loki evidence; missing trace coverage is recorded as a tooling/observability limitation.
- **Migration did not finish:** The observation cap was reached. The task-owned process tree was stopped, leaving the event log ahead of published projection. The destination is incomplete.
- **Temporary disk file remains:** Force-stop bypassed normal cleanup. Two attempts to remove the exact 8,524,046,333-byte file were blocked by automatic command safety policy. No alternate deletion method was attempted; manual cleanup is required if the user wants the space back.
- **Progress counters may be ambiguous:** Extraction counters can mean rows read or emitted to snapshot, not canonical events committed or projection rows published. The report keeps stages separate and recommends family-by-family conservation counters.

## Validation

- Stopped and verified exit of task-owned Extension Development Host PID 56720 and backend PID 36596 at about 16:03:01 UTC.
- Correlated operation and trace IDs with Loki and inspected available Tempo summaries. Full Tempo causal coverage was unavailable.
- Inspected the linked reader, extraction, snapshot, event import, SQLite projection, software-model, refresh, and source-tree code.
- Confirmed final event-log/projection sizes and revisions. Event log was ahead by 16,384 revisions, evidence of an incomplete pending batch.
- No builds/tests were run because this task changed no code and is investigation/report only.
- Migration was not restarted. The destination and remaining temporary snapshot were not treated as valid completed artifacts.

## Performance and Process Reflection

- Task start: 2026-10-27 16:04:05 UTC. Report completion: approximately 16:29:59 UTC. Wall time: about 25 minutes 54 seconds.
- Migration observation began at 15:42:36.468 UTC and lasted about 20 minutes 24.5 seconds before the task-owned process tree was stopped. This is observed workload time, not report-authoring time.
- Work covered migration/log correlation, source inspection, trace interpretation, and report writing. Exact activity stopwatch breakdowns were unavailable, so none are fabricated.
- One full Tempo retrieval was attempted and was too verbose; it was not repeated. Targeted queries reduced output but revealed inconsistent trace availability.
- No builds or tests were run; they would not validate this investigation-only report or the interrupted migration.
- No parallel agents, worktrees, rebase, or merge conflicts were involved.
- Temp snapshot cleanup was blocked twice by policy and left 7.94 GiB on disk. The destination remains incomplete because migration was intentionally stopped.
- Faster future investigation: add per-stage spans and per-family source-to-event-to-projection counters before another large run, then query those correlated spans rather than infer batch components from coarse timestamps.

## Final Outcome

The migration was stopped as requested. This report documents the pipeline/entity transformations, measured counters and timings, Grafana evidence limits, source references, and 13 bottleneck hypotheses with confidence, evidence, unknowns, and verification steps.

GTA5 migration did not complete. At stop, the event log was ahead of published SQLite projection by one 16,384-event batch; refresh, queue initialization, project open, and interactive RPC behavior were not validated. The 8.52 GB temporary NDJSON snapshot remains because both deletion attempts were blocked by policy.

No source code, tests, or project behavior were changed.

