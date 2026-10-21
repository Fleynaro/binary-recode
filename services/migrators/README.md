# Project Migrators

This service family converts project files and directories from external analysis tools into the provider-neutral entity stream declared by [`../../../core/contracts/migration.cppm`](../../../core/contracts/migration.cppm). Each source-specific implementation validates its format before reading and leaves project persistence to runtime.

- [`ghidra/`](ghidra/README.md) contains the Ghidra source adapters.
- [`CMakeLists.txt`](CMakeLists.txt) wires migrator libraries and focused tests into the services build.

Future migrators should add a provider-specific directory, a module `README.md`, and focused format tests while implementing the shared contract without changing its source-application-neutral types.
