# Decompiler Link Collision Remediation

## Task Statement

Explain why the newly merged fastcall tests could not be considered verified in the main checkout, retry the validation, and remove the underlying cause so the tests are freshly compiled and run.

## Execution Timeline

- 2026-10-07 20:06:56 UTC — Started by inspecting the conflicting linker symbol and the Sleigh/Decompiler target graph.
- 2026-10-07 20:08 UTC — Confirmed that the Sleigh port and native decompiler independently defined `ghidra::AddrSpace` and related legacy symbols in separate static libraries.
- 2026-10-07 20:08 UTC — Isolated Sleigh's internal ported classes under `sleigh_runtime::ghidra`, updated its adapter and port documentation, then built the focused decompiler mode.
- 2026-10-07 20:09 UTC — Fresh links of `recode_decompiler.exe` and `decompiler_tests.exe` succeeded; the focused GoogleTest filter passed.
- 2026-10-07 20:09 UTC — Ran the Sleigh formatter and read-only tidy wrapper. The tidy wrapper skipped module consumers because clang-tidy cannot parse MSVC `.ifc` files.
- 2026-10-07 20:10 UTC — Rebuilt and reran the focused decompiler mode after formatting; all selected CTest entries passed. Reviewed the resulting diff and checked for whitespace errors.

## Implementation Details

- The verification gap came from a link-time ODR/name collision. The Sleigh parser and native decompiler each port their own Ghidra address-space model, both defining legacy symbols in global namespace `ghidra`. When a decompiler executable needed object files from both static libraries, MSVC rejected the conflicting weak external for `AddrSpace`'s virtual destructor with LNK1227. The failed link left an older test executable on disk, so a subsequent test invocation could pass without containing the new fastcall tests.
- Moved Sleigh's internal legacy declarations and definitions into `sleigh_runtime::ghidra` throughout [`services/sleigh/src`](../services/sleigh/src) and updated the internal bridge in [`sleigh_runtime_adapter.cppm`](../services/sleigh/sleigh_runtime_adapter.cppm). Public decoder values remain the owning `recode::core` types; this change isolates the internal implementation symbols while allowing both libraries to link into one executable.
- Documented the namespace boundary in [`services/sleigh/README.md`](../services/sleigh/README.md) and [`services/sleigh/GHIDRA_PORT.md`](../services/sleigh/GHIDRA_PORT.md).
- The existing new fastcall cases in [`services/decompiler/tests/decompiler_integration_tests.cppm`](../services/decompiler/tests/decompiler_integration_tests.cppm) were retained and verified in the freshly linked executable. No additional behavior test was needed for a namespace-only linker fix; successful linking of the decompiler integration test executable is the regression check for the collision.

## Problems and Resolutions

- **LNK1227 duplicate weak external for `ghidra::AddrSpace`:** Sleigh and Decompiler maintained separate native Ghidra-derived type implementations with identical qualified names. Renaming just the one destructor would have left other duplicate types and symbols exposed, so the entire Sleigh legacy implementation namespace was isolated. Fresh links of the combined executables now succeed.
- **Stale test binary could mask the failed build:** the older executable did not list the new mixed-argument and aggregate fastcall tests. The remediation forced a fresh relink and verified the case list and focused test output from the rebuilt executable.
- **Tidy could not inspect C++ module consumers:** the repository wrapper reported all 54 module consumers skipped because clang-tidy does not consume the generated MSVC `.ifc` files. This is an existing tooling limitation; formatting and MSVC compilation succeeded.

## Validation

- `cmd /c build.bat decompiler --test --gtest_filter=DecompilerExamples.X64Fastcall*:DecompilerExamples.X64WindowsCallingConventionsAreKnown:DecompilerExamples.X64WindowsWcharWidthMatchesCompilerSpecification` — completed in about 33.2 seconds on the first post-change build. It rebuilt the Sleigh module objects and freshly linked the decompiler CLI and test executable. All 6 selected CTest targets passed.
- `build\services\decompiler\tests\decompiler_tests.exe --gtest_list_tests` — confirmed that the rebuilt binary lists `X64FastcallAssignsMixedPositionedArgumentsAndFifthStackSlot`, `X64FastcallAndThiscallUseDifferentSmallAggregateRules`, and `X64WindowsWcharWidthMatchesCompilerSpecification`.
- Focused GoogleTest run with `GTEST_FILTER=DecompilerExamples.X64Fastcall*:DecompilerExamples.X64FastcallAndThiscallUseDifferentSmallAggregateRules:DecompilerExamples.X64WindowsWcharWidthMatchesCompilerSpecification:DecompilerExamples.X64WindowsCallingConventionsAreKnown` — 5 tests passed, including the new mixed-position/fifth-stack-slot case.
- `cmd /c format.bat sleigh` — passed in about 2.2 seconds; formatted 54 files, with substantive changes limited to the touched Sleigh adapter/module sources.
- `cmd /c tidy.bat sleigh --check` — wrapper returned success in about 1.6 seconds but processed 0 files and skipped 54 module consumers because MSVC `.ifc` modules are unsupported by this clang-tidy path.
- Repeated the focused build/test command after formatting — completed in about 10.8 seconds; the fresh CLI and test binary linked successfully and all 6 selected CTest targets passed.
- `git diff --check` - passed; Git emitted only a line-ending normalization warning for the updated Sleigh README.
- RPC tests and the full backend test suite were not run; this retry was scoped to making and verifying the fastcall/decompiler tests in the main checkout.

## Performance and Process Reflection

- Total wall-clock time was about 3 minutes 27 seconds, from the recorded UTC start to final review.
- Estimated time: about 1 minute 40 seconds investigating the target graph and duplicate type ownership; about 25 seconds applying the namespace and documentation edits; about 44 seconds building and waiting for compiler/linker/test completion; about 4 seconds running format/tidy; and about 34 seconds on diff and final verification work. These are approximate task-phase estimates; command durations above are measured from tool output.
- The initial post-change build required recompiling 107 Ninja steps and took about 33 seconds. The second build took about 11 seconds because the compiled targets were already current apart from the formatted adapter. Focused testing was used to keep feedback fast; a full backend pass was unnecessary for the link namespace change and was not requested in this retry.
- No parallel agents, worktree conflicts, rebases, or blocked files occurred. Work stayed in the current main checkout and preserved the user's staged merge content.
- A similar collision would be faster to diagnose if the two static libraries' namespace ownership were documented before they are first combined into one binary; no extra build infrastructure was needed here.

## Final Outcome

The linker collision is resolved by isolating Sleigh's Ghidra-derived internal implementation namespace. The main checkout freshly compiled and linked the decompiler CLI and test executable, and the selected fastcall/wchar cases passed. The full backend suite, RPC tests, and clang-tidy analysis of module consumers remain unverified in this task because they were outside the focused retry or blocked by the current clang-tidy/MSVC-module limitation.
