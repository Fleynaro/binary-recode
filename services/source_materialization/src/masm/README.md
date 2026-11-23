# MASM Materialization Modules

This directory contains the database-free MSVC MASM companion renderer. Runtime captures only definition members from one `.cpp` file, reads their instructions through bounded Listing pages, resolves references from indexed project queries, and supplies exact initialized bytes for globals. The renderer emits a deterministic, independently assemblable `.asm` file with no `INCLUDE` directives.

## Files and navigation

- [`masm_materialization.cppm`](masm_materialization.cppm) validates bounded function/global inputs, emits `PUBLIC` and `EXTERN` declarations using supplied MSVC decorated names, writes captured instruction/global bytes as MASM `DB` directives, creates deterministic instruction labels, and returns diagnostics and readiness.
- [`msvc_name_mangler.cppm`](msvc_name_mangler.cppm) derives ordinary MSVC x64 free-function, public non-static method, and external global names from the exact emitted C++ spelling and supported canonical type descriptors. Unknown types and ABI forms fail closed.
- Parent C++ renderer: [`../cpp/README.md`](../cpp/README.md).
- Parent implementation tree: [`../README.md`](../README.md).
- Service target: [`../../CMakeLists.txt`](../../CMakeLists.txt).
- Unit tests: [`../../tests/masm/README.md`](../../tests/masm/README.md).
- Core domain and contracts: [`../../../../core/domain`](../../../../core/domain/domain.cppm) and [`../../../../core/contracts`](../../../../core/contracts/core_contracts.cppm).

## Current compileability scope

The renderer preserves captured bytes as `DB` directives by default. It rewrites only supported direct calls, bracketed global references, and branches whose target is inside the captured function; other instructions keep their original bytes. This keeps uncertain forms assemblable without guessing operands. Successful assembly/linking is compileability evidence only and makes no runtime-equivalence claim. Missing MSVC decorated identities and incomplete instruction/global snapshots produce explicit errors or readiness diagnostics rather than invented identities or bytes.

## Dependencies and build

The module uses C++23 and depends on the shared core `Address` and diagnostic types. It has no SQLite, RPC, file I/O, project lifecycle, or native compiler dependency. The parent CMake target registers the module and focused GTest coverage. Runtime owns query limits, cancellation, stale-result fencing, and read-only filesystem publication.
