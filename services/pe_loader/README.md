# PE Loader Service

The PE service adapts its checked value parser in [`src/pe_loader.cppm`](src/pe_loader.cppm) to core contracts.

- [`pe_loader_service.cppm`](pe_loader_service.cppm) exposes `PeLoaderService`, `PeImage`, generic memory regions, architecture facts, and serializable PE details.
- Named exports are classified as functions when their target is executable, or when they are forwarders; targets in non-executable sections become data symbols so search and project consumers can preserve exported globals.
- Canonical x86 Sleigh language IDs are selected from the COFF machine enum, while `PeLoadResult.details.machine` remains a human-readable display label; this keeps downstream decoders and ABI profile selection independent of presentation wording.
- `PeLoadResult` now retains canonical imported/exported [`Symbol`](../../core/domain/symbol.cppm) values and [`Relocation`](../../core/domain/relocation.cppm) values in addition to parser-specific detail strings.
- PE base-relocation output omits `IMAGE_REL_BASED_ABSOLUTE` block-alignment entries, reports the encoded width for architecture-independent `HIGH`, `LOW`, `HIGHADJ`, `HIGHLOW`, and `DIR64` fixups, and uses width zero for machine-specific forms whose span is not modeled. `HIGHADJ` consumes its following signed word as an addend rather than as a second fixup. The original PE parser still retains its decoded entry and paired addend.
- `PeLoadResult.artifact` carries the exact SHA-256 and byte size of the parsed source. Caller-supplied values are checked against those bytes; omitted values are filled so project analysis can scope durable hypotheses to the actual binary.
- Project ingestion compares the fact parse with the separately retained memory-image parse before committing either view, rejecting a file replacement between the two opens.
- The service does not create functions, mutate symbols, write SQLite, or write `events.log`; project ingestion emits events through the runtime coordinator.
- Runtime telemetry records bounded parse/load/open-image spans with image, region, import, export, and relocation counts, including padding and unknown-width totals; binary paths and bytes are not emitted as attributes.
- `LoadedPeImage::exception_functions()` preserves AMD64 `UNW_FLAG_CHAININFO` parent tuples. Chained rows are identified as body fragments so the shared analyzer seeds only their root function and can extend its provider boundary through linked cold blocks; ARM packed unwind rows remain separate metadata.
- `PeImage::content_fingerprint()` exposes the verified input-byte digest together with bounded loader/mapping metadata for artifact-partition currentness; it does not expose image bytes through telemetry.
- Parser and architecture-metadata coverage live in [`tests`](tests); service tests cover canonical language selection, code/data export classification, exact source-identity capture, rejection of mismatched caller metadata, and effective relocation-width materialization. Synthetic parser regressions cover signed `HIGHADJ` pairing and a missing adjustment word.
