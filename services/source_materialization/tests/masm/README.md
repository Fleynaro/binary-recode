# MASM Renderer Tests

This directory contains unit tests for the pure MASM materialization service. Tests provide bounded instruction, reference, and copied read-only-data snapshots directly; they do not open projects, query SQLite, invoke RPC, write generated files, or start the migration profile.

## Navigation and build

- [`masm_materialization_tests.cppm`](masm_materialization_tests.cppm) checks deterministic `.asm` paths, function declarations, C++ global references without MASM definitions, undecorated QWORD IAT references for indirect DLL calls, local branch labels, bounded read-only data blobs with local labels, empty compilable companions for global-only `.cpp` files, image-relative local-data operands, `INCLUDE` absence, MSVC mangling samples, and rejection of incomplete inputs.
- [`data_section_materialization_tests.cppm`](data_section_materialization_tests.cppm) checks full-section byte preservation, labels for current globals, anonymous typed DataObject roots without invented labels, escaped C/Unicode string comments with separate byte extents, symbolic pointer/RVA relocations, retained import-slot bytes with English comments, overlap diagnostics, deterministic output, tab-indented nested structures and arrays without storage movement, 20,000-label throughput, bounded 64 KiB streaming reads, buffered sink writes, repeated-byte `DUP` compaction, and output limits. The performance coverage asserts bounded shapes, not wall-clock thresholds.
- The renderer is documented in [`../../src/masm/README.md`](../../src/masm/README.md).
- The GTest target and test registration live in [`../../CMakeLists.txt`](../../CMakeLists.txt).
- Run the focused target with `build.bat source_materialization --test` from the repository root.
