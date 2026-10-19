# Shared Ghidra Analysis Dependencies

The [parent analyzer port](../README.md) owns these independent C++23 modules. They do not use the existing analyzer context or project database. See [port evidence](GHIDRA_PORT.md) for exact transferred behavior and limitations.

- [AnalysisPriority](src/AnalysisPriority.cppm): all Java priority constructors and methods, singleton identity and defined Java int overflow.
- [AnalyzerType](src/AnalyzerType.cppm): all six trigger categories, original display descriptions and distinct function/signature/modifier identities.
- [PriorityQueue](src/PriorityQueue.cppm): ordered priority buckets with original FIFO/LIFO end semantics and null results represented as `std::optional`.
- [SourceType](src/SourceType.cppm): all original source values, fixed serialized IDs, equal AI/ANALYSIS precedence and invalid-ID diagnostics.
- [JavaHashSet](src/JavaHashSet.cppm): Java HashMap list/tree-bin traversal, comparable-key red-black ordering, resize split/untreeify, and iterator removal semantics; unsupported equal-hash non-comparable ties fail explicitly.
- [Source directory](src/README.md) documents file-level responsibilities and navigation.
- [Reference types](src/ReferenceTypes.cppm): all 33 Java singletons and the [RefType](src/RefType.cppm), [FlowType](src/FlowType.cppm) and [DataRefType](src/DataRefType.cppm) classes. Interface partitions resolve the circular singleton/subclass dependency while keeping each primary class's complete implementation in its own `.cppm`.

[CMakeLists.txt](CMakeLists.txt) adds these module interfaces to `ReCode::AnalyzersNewShared`, defined by the [parent CMake file](../CMakeLists.txt). The only production dependency is `ReCode::Std`, providing the repository's MSVC C++23 standard-library module. The [build wrapper](../build.bat) invokes the focused root mode. Focused tree-bin behavior is covered by [JavaHashSet tests](tests/JavaHashSetTests.cppm); analyzer-level integration validation remains described in the [test guide](../tests/README.md).
