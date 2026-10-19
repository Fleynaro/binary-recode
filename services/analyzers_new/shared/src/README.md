# Shared Module Interfaces

This directory contains one primary class per `.cppm` interface. [AnalysisPriority.cppm](AnalysisPriority.cppm) preserves identity-bearing priorities, [PriorityQueue.cppm](PriorityQueue.cppm) preserves bucket and insertion order, and [SourceType.cppm](SourceType.cppm) preserves provenance precedence separately from serialized identity. Every translated method names its original Java file in a documentation comment.

[AnalyzerType.cppm](AnalyzerType.cppm) preserves all six event categories and original display strings. Namespaces mirror the original Java packages: `ghidra::app::services`, `ghidra::util::datastruct`, and `ghidra::program::model::symbol`.

[Msg.cppm](Msg.cppm) provides the selected analyzer warning/error overloads as structured OTel records. GUI dialogs and throwable payloads are not reproduced; exception details are deliberately reduced to a bounded category to keep raw data out of telemetry.

[JavaHashSet.cppm](JavaHashSet.cppm) preserves Java `HashMap` bucket iteration even after treeification. Tree links provide red-black lookup, while a separate `next`/`prev` chain preserves JDK insertion, root-to-front, split, untreeify, and `Iterator.remove(movable=false)` behavior. [Focused tests](../tests/JavaHashSetTests.cppm) use collision traversal results verified on the JAVA_HOME JDK 26 runtime; equal-hash keys without a faithful comparison are rejected rather than ordered by native identity.

[RefType.cppm](RefType.cppm), [FlowType.cppm](FlowType.cppm) and [DataRefType.cppm](DataRefType.cppm) are interface partitions of `analyzers_new.reference_types`. [ReferenceTypes.cppm](ReferenceTypes.cppm) exports them and instantiates all 33 original singleton constants after the subclasses are complete. No class's methods are split across files.

Use the [parent shared README](../README.md), [port evidence](../GHIDRA_PORT.md), [CMake source list](../CMakeLists.txt), [root port build wrapper](../../build.bat), [focused tests](../tests/README.md), and [CLI validation](../../tests/README.md) for dependencies, build and verification. These pure helpers have no runtime telemetry boundary; aggregate analyzer/scheduler callers will own instrumentation.
