# MASM Materialization Modules

This directory contains the database-free MSVC MASM companion renderer. Runtime captures function definitions from one `.cpp` file, reads their instructions through bounded Listing pages, resolves references from indexed project queries, and supplies bounded bytes for private read-only data copies. C++ global definitions remain in their `.cpp` files; the renderer emits a deterministic, independently assemblable `.asm` file with no `INCLUDE` directives.

## Files and navigation

- [`masm_materialization.cppm`](masm_materialization.cppm) validates bounded function and private read-only data inputs, translates decoded listing mnemonics and operands into real MASM instructions, replaces resolved address operands with decorated symbols or local labels, and emits function `PUBLIC` plus needed function/global `EXTERN` declarations. It does not define C++ globals in MASM; global-only `.cpp` files still receive an empty compilable `.asm` companion.
- [`msvc_name_mangler.cppm`](msvc_name_mangler.cppm) derives ordinary MSVC x64 free-function, public non-static method, and external global names from the exact emitted C++ spelling and supported canonical type descriptors. Runtime uses a valid synthetic MSVC-shaped name only when an opaque recovered function ABI cannot be encoded, and marks local reference stubs private.
- Parent C++ renderer: [`../cpp/README.md`](../cpp/README.md).
- Parent implementation tree: [`../README.md`](../README.md).
- Service target: [`../../CMakeLists.txt`](../../CMakeLists.txt).
- Unit tests: [`../../tests/masm/README.md`](../../tests/masm/README.md).
- Core domain and contracts: [`../../../../core/domain`](../../../../core/domain/domain.cppm) and [`../../../../core/contracts`](../../../../core/contracts/core_contracts.cppm).

## Current compileability scope

Function bodies are rendered from decoded Listing text, never from instruction-byte `DB` fallbacks. Direct calls, generated C++ global references, and in-body branches use resolved linker symbols or local labels; a C++ global referenced from an instruction remains an `EXTERN` dependency when its definition is in C++. MASM companions do not emit C++ global definitions or initializer storage. When an address-backed instruction reference lands in initialized, read-only `.rdata` at an exact data/label symbol that lacks a generated C++ definition, runtime copies a bounded byte range into the companion's read-only `.rdata` COFF section and the operand uses a private local label. Read-only copies are capped at 64 KiB per range and 16 MiB per companion; they preserve source bytes but do not reconstruct relocations inside the copied data or promise runtime equivalence. Interior addresses with no exact read-only data/label symbol may still use the nearest generated C++ global and an addend. A preceding generated global is not borrowed when an exact unmaterialized label identifies another constant immediately after it. Indirect operands retain their memory form. Only actual external symbols rendered into operands get `EXTERN`; local copied data and reference annotations must not introduce undefined COFF names. Long MSVC names are mapped to stable short identifiers between MASM objects without linker alias directives; emitting the exact C++ ABI name past the assembler's identifier limit remains unsupported. `0x` constants are converted to MASM hexadecimal literals. If one Listing mnemonic is unavailable, the renderer emits a diagnostic `NOP` at that boundary so the file remains assemblable; this is explicitly non-equivalent. `DB` is used only for copied private `.rdata` bytes. Successful assembly/linking is compileability evidence only and makes no runtime-equivalence claim.

## Dependencies and build

The module uses C++23 and depends on the shared core `Address` and diagnostic types. It has no SQLite, RPC, file I/O, project lifecycle, or native compiler dependency. The parent CMake target registers the module and focused GTest coverage. Runtime owns query limits, cancellation, stale-result fencing, and read-only filesystem publication.
