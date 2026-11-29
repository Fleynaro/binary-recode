# PE Loader Service

The PE service adapts its checked value parser in [`src/pe_loader.cppm`](src/pe_loader.cppm) to core contracts.

SectionAlignment-rounded extents are used to detect section overlap, while the mapped section extent remains bounded
by the declared `SizeOfImage`. This accepts binaries whose final section content ends exactly at `SizeOfImage` even
when unused alignment padding would extend beyond it; no bytes outside the declared image become readable.

`LoadedPeImage::read_memory_window` provides a checked `MemoryWindow` over up to the requested number of bytes in one
mapped region. It can return a shorter window at a region boundary and optionally enforces execute permission. PE
loader-backed windows borrow the parser's mapped image without copying; runtime projects may bind an external
`MemoryReadHandler`, in which case each bounded window owns the bytes returned by the authoritative project memory
provider. The handler can release the parser's duplicate mapped-image buffer after PE metadata has been decoded.
`read_memory` follows the same provider selection while returning an owned byte vector.
`set_memory_region_catalog` lets project-backed analysis replace the PE mapper's region list with the validated,
bounded SQLite snapshot. Mapped/executable checks and read-window boundaries then follow project permissions and can
cover mapped regions outside the PE `SizeOfImage` extent, while PE headers and section records remain available as
format metadata.

`PeLoader::load_file` reads files smaller than 16 MiB into owned storage and uses a read-only operating-system file
mapping for larger inputs. The mapped source remains valid for the returned image lifetime and avoids allocating a
second whole-file heap buffer while preserving the `file_bytes()` view. The mapping holds a read handle until the image
is destroyed; project loading maps a digest-verified cache file, and callers should treat mapped input files as
immutable while the image is open.

`PeLoader::read_preferred_image_base_file` reads only the fixed DOS header, COFF header, and optional-header prefix at
bounded offsets. It reports the PE32 or PE32+ `ImageBase` without mapping the executable or allocating image-sized
storage, so metadata consumers such as GZF projects with a retained primary PE can convert stored virtual addresses
to RVAs during project open. NT-header offsets beyond 16 MiB are rejected. Header-reader coverage is in
[`tests/pe_loader_tests.cpp`](tests/pe_loader_tests.cpp).

The loaded image retains the public header/section order and builds a separate address-sorted region index. Point
lookups, executable permission checks, and mapped byte reads use binary search instead of rescanning every section.
PE validation rejects overlapping virtual regions before this index is built, so the index returns the same owning
region for every non-empty range while preserving original first-match behavior for zero-length boundary queries.

- [`pe_loader_service.cppm`](pe_loader_service.cppm) exposes `PeLoaderService`, `PeImage`, generic memory regions, architecture facts, and serializable PE details.
- Named exports are classified as functions when their target is executable, or when they are forwarders; targets in non-executable sections become data symbols so search and project consumers can preserve exported globals.
- Canonical x86 Sleigh language IDs are selected from the COFF machine enum, while `PeLoadResult.details.machine` remains a human-readable display label; this keeps downstream decoders and ABI profile selection independent of presentation wording.
- `PeLoadResult` now retains canonical imported/exported [`Symbol`](../../core/domain/symbol.cppm) values and [`Relocation`](../../core/domain/relocation.cppm) values in addition to parser-specific detail strings.
- `PeLoadResult.artifact` carries the exact SHA-256 and byte size of the parsed source. Caller-supplied values are checked against those bytes; omitted values are filled so project analysis can scope persisted results to the actual binary.
- Project ingestion compares the fact parse with the separately retained memory-image parse before committing either view, rejecting a file replacement between the two opens.
- The service does not create functions, mutate symbols, write SQLite, or write `events.log`; project ingestion emits events through the runtime coordinator.
- The legacy analyzer adapter binds mapped PE reads to `ProjectMemoryProvider` for analysis runs and releases the parser's duplicate mapped-image buffer. The raw PE mapping remains available for PE file identity and format metadata; runtime address reads use the SQLite-projected memory object.
- Runtime telemetry records bounded parse/load/open-image spans with image, region, import, export, and relocation counts; binary paths and bytes are not emitted as attributes.
- `LoadedPeImage::exception_functions()` preserves AMD64 `UNW_FLAG_CHAININFO` parent tuples. Chained rows are identified as body fragments so the shared analyzer seeds only their root function and can extend its provider boundary through linked cold blocks; ARM packed unwind rows remain separate metadata.
- `LoadedPeImage::source_path()` preserves a normalized path only for `PeLoader::load_file()`. PDB Universal uses its directory to resolve a safe adjacent CodeView artifact; byte-span loads have no synthetic source path.
- `PeImage::content_fingerprint()` exposes the verified input-byte digest together with bounded loader/mapping metadata for artifact-partition currentness; it does not expose image bytes through telemetry.
- Parser and architecture-metadata coverage live in [`tests`](tests); service tests cover canonical language selection, code/data export classification, exact source-identity capture, and rejection of mismatched caller metadata.
