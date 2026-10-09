# Aggregate Analyzer Fixture

The files in this directory build one normal Windows x64 PE that resembles a
small non-graphical game engine. It intentionally combines the positive and
negative inputs from the focused analyzer fixtures instead of concatenating
their sources.

## Contents

- [`test_analyzers_integration.cpp`](test_analyzers_integration.cpp) defines the
  Entity, Vehicle, Ped, Player, Asset, TextureAsset, and ScriptAsset hierarchies;
  recursive/mutually recursive functions; switches; callbacks; imports; media;
  strings; tables; globals; stack locals; dead code; filler boundaries; and an
  exported packet-control function that reads and writes packed bitfields.
- [`test_analyzers_integration_bitfield.h`](test_analyzers_integration_bitfield.h)
  declares the four-field packet-control structure and mutator signature; the
  body in [`test_analyzers_integration.cpp`](test_analyzers_integration.cpp)
  replaces the prior unused-code control so the executable's function count
  remains stable.
- [`test_analyzers_integration.rc`](test_analyzers_integration.rc) creates real
  Windows string-table, dialog, and menu resources.
- [`resource.h`](resource.h) defines resource identifiers used by the source.
- [`build.bat`](build.bat) invokes MSVC, the Windows resource compiler, and the
  linker to produce two deterministic variants from the same source. The
  compact `_core` variant keeps the original no-CRT image shape for broad
  analyzer, project, and architecture integration runs. The universal variant
  opts in to snapshot targets and links `/MT` plus explicit static CRT support
  libraries with `/NODEFAULTLIB`, `/OPT:REF`, `/OPT:NOICF`, and `/DEBUG:FULL`;
  exported roots remain available while unused CRT routines are discarded.
  Its custom `fixture_entry` bypasses CRT startup while reaching MSVC's
  statically linked `qsort` implementation.
- `test_analyzers_integration_core.exe/.pdb` and
  `test_analyzers_integration.exe/.pdb` are generated analysis inputs, not
  runtime report data. The `.run` trace is paired only with the universal image.
- [`hypothesis_f10_fixture.cpp`](hypothesis_f10_fixture.cpp) and
  [`build_hypothesis_f10_fixture.bat`](build_hypothesis_f10_fixture.bat) define
  a separate no-PDB, no-CRT hypothesis PE fixture with F01/F03/F04/F05/F10
  exports. The caller forwards a pointer to a `noinline` callee, the callee
  reads its 32-bit field at `+0x20`, and the result returns through the normal
  x64 integer ABI. A volatile
  module-local result witness keeps the optimized caller as a native CALL
  instead of allowing tail-call conversion. The independent binary prevents
  changes to this file from perturbing the broad analyzer integration image
  and its existing address-sensitive goldens. The project-test CMake target
  invokes the build script into the build tree, so a clean checkout never
  needs a checked-in generated executable or PDB.

The same fixture also exports an uncalled `hypothesis_f10_union_fields` body
that performs volatile four-byte and eight-byte reads at the shared
`param_1 + 0x50` address. The RPC integration uses both resulting field
propositions to verify that an explicitly selected partial aggregate can record
one caller-declared union slot through the production endpoint while an
ungrouped request remains rejected.

The uncalled F04 `hypothesis_f04_phi_entry_field` export chooses between two
pointer parameters, then reads the same four-byte field at `+0x20` after their
native High-SSA `MULTIEQUAL`. A volatile pointer witness makes the first ABI
input visible to raw Low-Pcode evidence without changing the selected-pointer
semantics. The project and RPC tests verify that the merge remains two
independent, exact branch-guarded fields on distinct ABI-slot subjects; the
fixture does not assert that the two pointers alias or share a source type.

The fixture has no graphics, network, randomness, templates, or third-party
dependencies. Its snapshot scenarios execute `GetTickCount`, so that API's
captured value is intentionally trace-specific. The separate F10 hypothesis
fixture remains a no-PDB, no-CRT binary.

Snapshot-recorder coverage in the universal image includes imported Kernel32 calls with scalar
results (`GetTickCount`, `GetCurrentProcessId`) and a pointer output
(`GetSystemTimeAsFileTime`), statically linked `qsort` mutations through a
caller-owned array, and nested loops and conditionals that combine direct
helper calls with three distinct function-pointer callbacks. A direct helper
also writes an exported module global that its caller never reloads, exercising
output-only callee effects.
It also includes a global linked-node pointer retarget between two captured
objects. A separate global pointer keeps the replacement node reachable in the
entry graph, so snapshots can compare the normalized entry and final edges. A
Kernel32 `LocalAlloc` case creates two fresh bounded mock-return objects, links
the first node to the second, publishes the root through a module global, and
reads the child payload by traversing the new link. The snapshot compares both
payloads and the normalized final pointer edges.
The paired `.run` trace must be regenerated whenever this executable changes.

F10 multi-support update (2026-10-05): the dedicated callee reads its `+0x20` member twice through a volatile pointer, compelling MSVC to retain two separate four-byte loads in the optimized PE. The project integration test uses those exact operations to check independent field recipes and withdrawable support; the fixture is still never executed and remains no-PDB/no-CRT.
