# Plan: Debug Symbols for Runtime Patch Tests

## Task Statement

Fix standard C++ debugging of generated runtime patch tests so source breakpoints bind and are hit. The debugger now launches the test executable, but the user's breakpoint does not stop execution. The Debug Console reports that `ReCodePatchSnapshotTests.exe` was built without symbols, then runs `FUN_140001000.MatchesRecordedExecutions` successfully and exits with code 0. Ensure the focused test build produces usable debug symbols and that the launch configuration can locate and load them. Add focused regression coverage, update relevant documentation, and validate the change.

## Investigation and Design

1. Trace the generated CMake configure/build workflow used by both focused Run Tests and Debug Tests commands.
2. Check the selected CMake build type, MSVC debug-information flags, generated PDB locations, and the `cppvsdbg` launch configuration's symbol options.
3. Choose the smallest change that ensures test executable and sources are built with matching symbols, and explicitly point `cppvsdbg` at their output directory without changing ordinary user builds unnecessarily.
4. Add focused tests for the build preset/flags, PDB artifacts, and debugger symbol path; update the extension documentation and execution report.
5. Run the narrow unit tests, extension build/typecheck, and the generated-project CMake integration test that inspects the executable's PDB artifacts.

## Plan Review

- [x] Inspected the generated configure/build/test presets and confirmed the test build explicitly selects the `Release` configuration.
- [x] Inspected `ReCodePatchSnapshotTests` and confirmed it currently has no target-level `/Zi`, `/DEBUG`, or adjacent PDB output settings, while the DLL target has those settings separately.
- [x] Inspected the SDK copy migration contract and confirmed changing a managed SDK file requires a `VERSION` bump for clean existing copies to receive it.
- [x] Kept the fix scoped to the standalone test executable, preserving the existing Release/vcpkg workflow and unrelated DLL behavior.
- [x] Selected regression checks that build the generated project and assert the test linker/compiler PDBs are beside the executable.

Review outcome: approved for implementation. Keep the current Release preset so the test flow continues using the already configured vcpkg triplet and does not require a separate Debug dependency build. Give only `ReCodePatchSnapshotTests` MSVC line/debug information, disable optimization/inlining for stable source breakpoints, enable full linker PDB output, and place both PDB artifacts beside the executable. Bump the managed SDK minor version so safely tracked SDK copies can migrate the changed CMake fragment. Validate the actual output through the focused generated-project build test.

### Plan Amendment Review

After validating the CMake output, the debugger launch config was found to omit an explicit symbol search path. Microsoft's VS Code C++ debugger documentation exposes `symbolSearchPath` for `.pdb` locations. The plan is amended to set it to the launched executable's directory and assert that value in the existing config test. This is a narrow follow-through on the reviewed symbol-location requirement; it does not change the build design. Approved before this launch-config edit.
