# Ghidra Port Evidence

The service preserves behavior from `Ghidra/Features/Base/src/main/java/ghidra/app/util/opinion/PeLoader.java`, `PortableExecutable.java`, `NTHeader.java`, `OptionalHeader.java`, and the PE directory classes. The checked parser/value model remains in [`../../services/pe_loader/src/pe_loader.cppm`](../../services/pe_loader/src/pe_loader.cppm) and is not simplified.

This adapter intentionally separates parser facts from original `Program`/`MemoryBlock` side effects. Function and symbol creation is represented by runtime events and projection commands instead of hidden mutation during parsing.

Named imports/exports and base-relocation entries are promoted into canonical `core::Symbol` and `core::Relocation` values in the `PeLoadResult` contract. Parser-specific ordinal/hint and directory diagnostics remain in the native detail model because those fields have no direct domain equivalent yet.

The service now classifies named PE exports by mapped section permissions: executable targets and forwarded exports are functions, while targets in non-executable sections are data symbols. This preserves exported global variables for downstream search. The mapping is intentionally a loader-level heuristic because PE export records do not carry a function-versus-object discriminator; an unusual function exported from a non-executable section can therefore be classified as data. Coverage uses both the parser fixture and the analyzer integration executable in [`tests`](tests/README.md).
