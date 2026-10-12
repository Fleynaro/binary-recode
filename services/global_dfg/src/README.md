# Global DFG Source Modules

The source modules implement a Low P-code-only function graph builder and a read/write-locked project-local service.

- [global_dfg_builder.cppm](global_dfg_builder.cppm) validates and orders the function input, constructs basic blocks
  and exact edge occurrences, snapshots operations, places sparse entries, edge-indexed PHIs and explicitly profiled
  partial-register compositions lazily, marks demanded call effects, and indexes memory facts and local guards.
- [global_dfg_service.cppm](global_dfg_service.cppm) publishes immutable local graphs, stores versioned call-target
  sets, maintains reverse caller indexes, and implements register, stack, memory, summary, slice, context, and
  discriminator queries. Global slices preserve storage/call/guard context and return typed guarded dependency edges.
- The public value/interface contract is [../../../core/contracts/global_dfg.cppm](../../../core/contracts/global_dfg.cppm).
- Parent configuration is [../CMakeLists.txt](../CMakeLists.txt); the source files are exported through the
  recode_global_dfg CMake module file set.
- Dependencies are the core domain/contracts, runtime telemetry API, and the project standard module target. No direct
  decompiler link, Ghidra native pointer, or external package is used.
- Focused tests and report generation are in [../tests/README.md](../tests/README.md).

Both modules begin with an in-file purpose comment and keep their public and private declarations documented near the
code that owns each behavior.
