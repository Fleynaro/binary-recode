# PE Loader Service

The PE service adapts its checked value parser in [`src/pe_loader.cppm`](src/pe_loader.cppm) to core contracts.

- [`pe_loader_service.cppm`](pe_loader_service.cppm) exposes `PeLoaderService`, `PeImage`, generic memory regions, architecture facts, and serializable PE details.
- Named exports are classified as functions when their target is executable, or when they are forwarders; targets in non-executable sections become data symbols so search and project consumers can preserve exported globals.
- Canonical x86 Sleigh language IDs are selected from the COFF machine enum, while `PeLoadResult.details.machine` remains a human-readable display label; this keeps downstream decoders and ABI profile selection independent of presentation wording.
- `PeLoadResult` now retains canonical imported/exported [`Symbol`](../../core/domain/symbol.cppm) values and [`Relocation`](../../core/domain/relocation.cppm) values in addition to parser-specific detail strings.
- The service does not create functions, mutate symbols, write SQLite, or write `events.log`; project ingestion emits events through the runtime coordinator.
- Runtime telemetry records bounded parse/load/open-image spans with image, region, import, export, and relocation counts; binary paths and bytes are not emitted as attributes.
- Parser and architecture-metadata coverage live in [`tests`](tests); service tests cover canonical language selection and code/data export classification.
