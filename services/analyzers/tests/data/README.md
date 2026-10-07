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
  linker with `/NODEFAULTLIB`, `/OPT:NOREF`, `/OPT:NOICF`, and `/DEBUG:FULL`.
- `test_analyzers_integration.exe` and its PDB are generated inputs, not runtime
  report data.
- [`hypothesis_f10_fixture.cpp`](hypothesis_f10_fixture.cpp) and
  [`build_hypothesis_f10_fixture.bat`](build_hypothesis_f10_fixture.bat) define
  a separate no-PDB, no-CRT caller/callee PE fixture. The caller forwards a
  pointer to a `noinline` callee, the callee reads its 32-bit field at `+0x20`,
  and the result returns through the normal x64 integer ABI. A volatile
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

The fixture has no graphics, network, timing, randomness, templates, or
third-party dependencies. `GetTickCount` is retained only as an imported API
reference; the test never executes the fixture.

F10 multi-support update (2026-10-05): the dedicated callee reads its `+0x20` member twice through a volatile pointer, compelling MSVC to retain two separate four-byte loads in the optimized PE. The project integration test uses those exact operations to check independent field recipes and withdrawable support; the fixture is still never executed and remains no-PDB/no-CRT.
