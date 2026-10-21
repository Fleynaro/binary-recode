# Ghidra Migrators

This directory contains adapters that read supported Ghidra source formats and emit the common migration entities from [`../../../../core/contracts/migration.cppm`](../../../../core/contracts/migration.cppm).

- [`gzf/`](gzf/README.md) validates and reads one packed Ghidra Program database natively through C++ modules.
- [`CMakeLists.txt`](CMakeLists.txt) includes the GZF service and its validation targets.

The adapters preserve Ghidra as a source implementation detail; the shared contract and project event model do not depend on it.
