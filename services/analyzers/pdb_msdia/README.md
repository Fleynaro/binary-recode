# PDB MSDIA

This module is a real Windows Microsoft DIA provider boundary. On Windows it
initializes COM, decodes supported RSDS/NB10 identities from the loaded PE,
uses `IDiaDataSource::loadAndValidateDataFromPdb` to verify the selected PDB's
GUID or signature and age before opening an `IDiaSession`, and enumerates
function/data symbols. A missing or mismatched CodeView identity fails before
symbol enumeration. On non-Windows it returns an explicit platform error and
never falls back to a fake reader or a function-name list.

- [`src/pdb_msdia.cppm`](src/pdb_msdia.cppm) contains the declaration and implementation.
- [`tests/pdb_msdia_tests.cppm`](tests/pdb_msdia_tests.cppm) checks provider symbols and platform behavior.
- [`tests/data/`](tests/data/) contains the real fixture and report.
- [`GHIDRA_PORT.md`](GHIDRA_PORT.md) records the original Ghidra behavior, the stricter native identity gate, and remaining port gaps.
- [`CMakeLists.txt`](CMakeLists.txt) locates `dia2.h`/`diaguids.lib` through the selected Visual Studio generator, `VSINSTALLDIR`, or `vswhere`, resolves the Windows SDK COM libraries even when CMake Tools selects LLVM's resource compiler, links COM, and defines CTest.
- [`build.bat`](build.bat) selects the focused build from `build.bat`.
- [`../pdb_universal/README.md`](../pdb_universal/README.md) documents the independent raw reader.
- [`../../pe_loader/README.md`](../../pe_loader/README.md) documents the mapped-image dependency.
- [`../README.md`](../README.md) documents analyzer-family integration.
