# Independent Port Integration Validation

The [parent module](../README.md) uses integration-level source and contract validation, followed by matched Java/native analyzer runs. Individual analyzer unit tests remain deferred; the shared JavaHashSet dependency has focused unit coverage because JDK tree-bin traversal is a runtime prerequisite for the first PE entry-point callback.

[CMakeLists.txt](CMakeLists.txt) builds the optional [CLI](cli/README.md). The shared [JavaHashSet tests](../shared/tests/JavaHashSetTests.cppm) verify JDK 19 collision order, split/untreeify, iterator removal, and explicit unsupported ties. The CLI contract modes remain focused dependency/telemetry checks; the separate real-run mode consumes PE/Sleigh services directly, invokes the translated AutoAnalysisManager and exports native entities. The Java oracle remains a differential input only and is never used to seed native results. Real-run reports label omitted categories/fields and unfinished queue work rather than treating absent records as empty equivalence. Individual analyzer unit tests remain deferred.

Use [the focused wrapper](../build.bat), [port evidence](../GHIDRA_PORT.md) and [plan](../PLAN.md) for build, oracle and acceptance requirements. Generated JSON, traces and reports belong under `build/analyzers_new`, never in the source tree.
