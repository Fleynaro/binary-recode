# PSM P1: Loader-to-Image Identity Evidence

## Task Statement

Continue the user-authorized implementation of the Program Semantic Model (PSM) and class-recovery service described in [the PSM design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). The completed service is intended to consume the whole-program Global DFG and produce a deterministic, compact, provenance-backed semantic index for recovering classes, ordinary types, and semantic tags. It must aggregate field and bit-range observations, guards and discriminator contexts, call/return flow, nested pointer relationships, and virtual-call evidence; derive conclusions iteratively; preserve stable identities and provenance; remain scalable to the documented large-binary baseline; and include focused unit, integration, persistence, telemetry, and stress tests. The acceptance fixture and additional requirements are recorded in [the class-recovery stress fixture plan](../todo/class-recovery/RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md).

For this increment, inspect the remaining P1 gate and the PE loader, source-manifest, and Global DFG identity boundaries. Implement the next production-aligned regression for identity evidence from a supported loader, document it, and run focused validation. Do not treat this increment as completion of the PSM plan: prove loader ingestion and relocation coverage across supported paths/forms, and stable Low P-code identity outside currently modeled mapped regions, before closing P1.

## Execution Timeline

- 2026-10-25 23:29:11 UTC — Started the P1 source audit. The preceding PE relocation correction is recorded in [P1 image identity coverage](2026-10-25_23-22-29_psm_p1_image_identity_coverage.md).
- Audited loader implementations and identity entry points. The repository currently has one `IPELoader` implementation, `PeLoaderService`; runtime binary ingestion uses `PrimaryBinaryLoader`, while PSM build accepts a caller-provided source manifest.
- Added an isolated integration target using a real PE loader result and two independent Global DFG generations at different image bases.
- Corrected test compilation and telemetry assertions after three failed iterations; the focused filtered test then passed.
- 2026-10-25 23:36:00 UTC — Re-ran the focused target without a GoogleTest filter; CTest passed 1/1. Ran scoped `git diff --check` (exit 0; only line-ending warnings).
- 2026-10-25 23:37:49 UTC — Re-read the exact P1 gate and runtime loader boundary. Confirmed the test proves only manifest-based ASLR invariance, not production loader-to-PSM ingestion; checked the final task report for trailing whitespace.

## Implementation Details

- Added [class_recovery_loader_identity_integration_tests.cppm](../services/class-recovery/tests/class_recovery_loader_identity_integration_tests.cppm). It invokes the real `PeLoaderService` on the checked-in PE fixture, takes its SHA-256 artifact digest, architecture, preferred base, image size, and entry RVA, and constructs a complete one-module source manifest. It then builds equivalent one-function Low P-code graphs in independent Global DFG services at the preferred and relocated bases and checks stable PSM model, function, and node anchors plus the expected module-relative entry.
- The test also checks the PE materialization span outcome and bounded Class Recovery span attributes for a single complete module mapping.
- The P1 checklist has one remaining unchecked item: prove image identities through supported loader ingestion and relocation forms, and stable Low P-code identity outside the mapped-region inventory. `PrimaryBinaryLoader` invokes the PE loader for runtime project loading, but there is no PSM ingestion call there; runtime registration is also explicitly outside the first service scope. Therefore the new test is evidence for the contract-level mapped-image identity path, not closure of the loader-ingestion part of P1.
- Registered the separate executable and CTest entry in [tests/CMakeLists.txt](../services/class-recovery/tests/CMakeLists.txt), documented it in [tests/README.md](../services/class-recovery/tests/README.md), and added a focused `class_recovery_loader_identity` mode to [build.bat](../build.bat). The dedicated target avoids recompiling or running the large aggregate PSM test executable for this narrow check.
- This increment adds regression evidence, not a production loader-to-PSM adapter. The source manifest is assembled by a test helper because current PSM build callers supply that manifest explicitly. The test relocates the manifest and graph entry to exercise base-independent identities; it does not apply PE relocation fixups to the image or validate every relocation equation.

## Problems and Resolutions

- First focused build failed after about 45.6 seconds: the test lacked the Global DFG contract module import and used a nonexistent captured-span `result` field. Added the import and checked the actual `outcome` field.
- The next run failed telemetry assertions because capture stores normalized result categories and can omit late attributes under its bounded record size. Changed the assertions to inspect the emitted PE result and the bounded module-mapping attributes actually guaranteed by the Class Recovery span.
- A subsequent run failed because the test expected `class_recovery.build` to expose `recode.result=complete`. That result was not guaranteed in the captured span. The test now validates the span's module count and explicit complete-mapping attribute instead of asserting an absent outcome.
- The later filtered run passed. One subsequent command's detailed output was lost to tool-output truncation, so the target was run again without a filter and its result captured: pass, 1/1.
- Remaining P1 limitation: automatic production ingestion from every supported loader and machine-specific relocation handling are not proven. Stable identity for code outside the currently modeled mapped-image inventory also remains open. The audit found only PE as an `IPELoader` implementation today, but that does not prove all future or alternate ingestion paths.

## Validation

- `.\build.bat class_recovery_loader_identity --test --gtest_filter=ClassRecoveryLoaderIdentityIntegration.*` — passed, 1 CTest target; the GoogleTest case passed. This was run after correcting the telemetry expectations.
- `.\build.bat class_recovery_loader_identity --test` — final captured run passed, 1/1 CTest target, test time 0.05 s, total CTest time 0.07 s, wrapper wall time 2.036 s; Ninja reported no rebuild work.
- `git diff --check -- services/class-recovery/tests/class_recovery_loader_identity_integration_tests.cppm services/class-recovery/tests/CMakeLists.txt services/class-recovery/tests/README.md build.bat tasks/2026-10-25_23-29-11_psm_p1_loader_identity_bridge.md` — exit 0. Git printed only expected LF-to-CRLF working-copy warnings for the CMake and README files.
- The focused build/test command was invoked six times in this increment: three iterations failed during compilation or assertions, one filtered run passed, one run had output truncated before its result could be recorded, and the final unfiltered run passed. The three failed command durations were approximately 45.6 s, 11.49 s, and 8.3 s. The unfiltered captured run took 2.036 s. No full PSM suite, PE suite, or whole-project build was run; they are outside this loader identity regression's narrow scope.

## Performance and Process Reflection

- Total elapsed wall time from task start at 23:29:11 UTC through final report/check at 23:37:49 UTC: 8 min 38 s; the final test itself ran at 23:36:00 UTC.
- Individual investigation and editing intervals were not instrumented. Based on the command timestamps and work sequence, source review took about 2 minutes, implementation/build registration about 2 minutes 40 seconds, validation and retries at least 67 seconds plus the two runs whose full durations were not retained, and final inspection/reporting about 1 minute. These are estimates, not profiler measurements.
- Six focused build/test invocations were needed. Three avoidable retries came from test wiring and assumptions about telemetry capture; checking the telemetry capture contract before writing span assertions would have removed at least two iterations. A first compile-only target build followed by assertions could also have shortened feedback.
- No parallel agents, worktree conflicts, rebases, or duplicated edits occurred. The isolated test target and narrow build mode kept the final check under three seconds once compiled.

## Final Outcome

- Added and registered a real-PE-loader-backed identity regression that passes for equivalent module/function content at two load bases, with telemetry coverage for the loader and source mapping.
- P1 and the overall PSM objective remain incomplete. Next work must establish a production-aligned loader-to-PSM ingestion path, cover all supported relocation forms and machine semantics, and define/test stable Low P-code identities for unmapped code before this gate can be marked complete.
