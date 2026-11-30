# Aggregate Analyzer Fixture

The files in this directory build two Windows x64 PE fixtures used by analyzer, project, architecture, and RPC integration tests. The compact fixture retains a no-CRT image shape for broad analysis coverage; the universal fixture includes snapshot-recorder scenarios and is paired with a captured trace.

## Contents

- [`test_analyzers_integration.cpp`](test_analyzers_integration.cpp) defines representative types, recursive functions, switches, callbacks, imports, resources, strings, tables, globals, stack locals, dead code, and packet-control bitfield accesses. It also defines `exception_throwing_fixture` and `exception_handling_fixture`; the handler calls the thrower, which throws for negative values, and exercises typed `catch` plus a catch-all handler. The universal fixture entry passes its current `engine_state` to the handler so both functions remain reachable in generated function reports.
- [`test_analyzers_integration_bitfield.h`](test_analyzers_integration_bitfield.h) declares the packet-control structure and mutator signature used by the fixture.
- [`test_analyzers_integration.rc`](test_analyzers_integration.rc) creates Windows string-table, dialog, and menu resources; [`resource.h`](resource.h) defines their identifiers.
- [`build.bat`](build.bat) invokes MSVC, the resource compiler, and the linker to produce the compact `_core` and universal variants. It compiles the exception helpers separately with C++ exception handling enabled and links them into the universal executable.
- The checked-in integration `.exe`, `.pdb`, and `.run` files are analysis inputs. Regenerate the `.run` trace when the universal executable changes.

The universal image exercises imported Kernel32 calls with scalar and pointer outputs, statically linked `qsort` mutations through a caller-owned array, nested loops and conditionals, helper calls, and distinct function-pointer callbacks. Other scenarios modify an exported global through a callee, retarget global linked-node pointers, and traverse bounded mock-return objects. The compact image is used where tests need a small native fixture without snapshot-runtime dependencies.
