# Independent Source-Faithful Analyzer Port

This module is being developed under the [execution plan](PLAN.md) and [oracle-first verification workflow](ORACLE_VERIFICATION_PLAN.md). It is a fresh C++23 translation of selected Ghidra Java analysis behavior and does not import the existing [analyzers](../analyzers/README.md) implementation. **The ten analyzer source directories compile and execute on the core PE fixture; exact source/dependency and end-to-end GTA V equivalence are not established.** See [port status](GHIDRA_PORT.md) before using any part as compatibility evidence.

- [Shared source-level dependencies](shared/README.md): priority identity, source precedence and FIFO priority buckets.
- [Behavioral dependency ledger](DEPENDENCIES.md): the current discovered source lock covers 230 Java files and 4,467 explicit methods; transitive closure, method-by-method status and runtime parity remain open.
- [Source inventory utility](tools/README.md): syntax-tree based method/hash inventory.
- [Validation CLI](tests/README.md): dependency contracts and later analyzer differential integration.
- [Locked Java source inventory](SOURCE_LOCK.json) and [source list](SOURCES.txt): exact original files, signatures, source lines and hashes; the transitive dependency graph remains open.

Build the affected targets from the repository root with `build.bat analyzers_new`, or use the [local wrapper](build.bat). [CMake integration](CMakeLists.txt) uses the repository's C++23 `import std;` target, MSVC, Ninja and vcpkg setup; it adds no new third-party packages. The normal backend still uses its existing analyzer implementation. No per-analyzer unit tests are introduced.

Original source links use an optional ignored `ghidra-source` junction, rooted at `GHIDRA_SOURCE_DIR`. Create it from the repository root when local clickable navigation is useful:

```powershell
New-Item -ItemType Junction -Path services/analyzers_new/ghidra-source -Target $env:GHIDRA_SOURCE_DIR
```

All original paths remain Ghidra-repository-root-relative in method comments and in the source lock even without this junction. [Parent services](../README.md) documents the broader repository boundary. [AnalyzerTelemetry](shared/src/AnalyzerTelemetry.cppm) and selected analyzer call sites now provide bounded stage spans and lifecycle logs; scheduler, mutation, and all-analyzer runtime correlation are still pending. Pure value/container helpers do not emit per-item spans.

The requested analyzer directories contain source/method ledgers with explicit pending implementation status: [Entry Points](disassemble_entry_points/README.md), [Subroutine References](subroutine_references/README.md), [Function Start](function_start_search/README.md), [Address Tables](create_address_tables/README.md), [Reference](reference/README.md), [Data Reference](data_reference/README.md), [Constant Propagation](constant_propagation/README.md), [ASCII Strings](ascii_strings/README.md), [Call-Fixup](call_fixup_installer/README.md), and [Shared Return](shared_return_calls/README.md).
