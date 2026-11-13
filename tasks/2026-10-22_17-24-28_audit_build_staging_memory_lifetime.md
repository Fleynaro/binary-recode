# Task Execution Report: Audit Remaining Build Staging Lifetimes

## Task Statement

Continue the Class Recovery PSM implementation after checkpoint `9d9bd80d`. Inspect large build-local identity,
projection, and lookup staging that remains live after its last consumer. Select the next demonstrably safe candidate,
release or transfer it only when downstream analysis no longer needs the staging representation, and preserve semantic
behavior. Add bounded lifecycle telemetry and focused regression coverage for any change, synchronize module and test
documentation, validate the affected Class Recovery tests, commit a checkpoint, and continue the larger PSM goal.

## Execution Timeline

- 2026-10-22 17:24:28 UTC - Started from clean checkpoint `9d9bd80d`; began a new staging-lifetime audit.
- 2026-10-22 17:27 UTC - Confirmed the initial inventory descriptors are used to lease/project graph bodies and later only `{FunctionKey, graph_version}` are compared during source-stability validation. Also found that the final validation reread retained its full descriptor vector until function exit.
- 2026-10-22 17:31 UTC - Replaced initial descriptors with compact exact revision rows after projection, and released the separately reread descriptor vector immediately after comparison. Added lifecycle spans/logs, regression assertions, and synchronized service/test documentation.
- 2026-10-22 17:33 UTC - Checked all inventory field references and ran `git diff --check`; focused/full validation is pending.
- 2026-10-22 17:38 UTC - Rebuilt the service and tests, then passed the focused module-relative inventory regression and the complete Class Recovery CTest suite.
- 2026-10-22 17:41 UTC - Reviewed final source/test/documentation diffs and verified the source stability comparison still checks every ordered function identity and graph revision.

## Implementation Details

The builder used each initial `GlobalDfgFunctionInventoryEntry` to lease one exact graph revision, materialize its
`FunctionWork` projection, and obtain first-pass metadata counts. The only later use of the initial inventory rows was
an ordered source-stability check comparing `FunctionKey` and `graph_version`. After that exact comparison, the fresh
inventory reread also had no consumer but remained in scope through model publication. The implementation now moves
only `{FunctionKey, graph_version}` into a compact revision guard and frees the rich initial row vector, then frees the
fresh descriptor vector immediately after validation. Spans and required logs report row parity, vector-capacity
estimates, continuation-key row counts, and empty released vectors. The module-relative identity regression exercises
both lifetimes and checks the telemetry values.

Implementation references: [Class Recovery service](../services/class-recovery/src/class_recovery_service.cppm),
[identity regression](../services/class-recovery/tests/class_recovery_tests.cppm),
[source module guide](../services/class-recovery/src/README.md), [test guide](../services/class-recovery/tests/README.md),
and [service guide](../services/class-recovery/README.md).

## Problems and Resolutions

No implementation or validation failures were encountered. `git diff --check` passed; its only output was Git's
configured LF-to-CRLF working-copy notice. The telemetry capacity figures intentionally describe descriptor-vector
buffers only and exclude nested string allocations; the lifecycle still frees those unneeded continuation-key
strings, but the measured byte estimate does not claim to include allocator/string storage.

## Validation

Validation completed:

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryIdentityTest.ModuleRelativeFunctionAnchorSurvivesLoadBaseRelocation` — run twice; the first implementation passed in 226.4 seconds (2/2 CTest tests), and the final implementation including release of the validation reread passed in 114.0 seconds (2/2 CTest tests).
- `.\build.bat class_recovery --test` — run twice; the intermediate version passed in approximately 38.1 seconds (CTest total 37.53 seconds), and the final version passed in approximately 30.2 seconds (CTest total 29.24 seconds). Both runs passed the Class Recovery executable and Mermaid validation.
- `git diff --check` — passed; only configured line-ending notices were emitted.
- Manual source audit confirmed no later consumer reads the original rich descriptor rows or the validation reread after their release points. The exact final mutation check remains an ordered comparison of every `FunctionKey` and `graph_version`, plus the same source revision/count metadata.

## Performance and Process Reflection

Elapsed wall time from report creation at 17:24:28 UTC to final review at 17:41 UTC was about 17 minutes 30 seconds.
Active investigation/editing is estimated at about 10 minutes; build/test command time was about 6 minutes 49 seconds
across two focused and two complete feature runs. The first focused build after the module edit rebuilt the full class
recovery test module graph and took 226.4 seconds; the final focused build also recompiled the test modules and took
114.0 seconds. Both complete suite runs were incremental and took about 38.1 and 30.2 seconds. There were no code,
test, or tool retries; no worktree conflicts, rebases, parallel work, or blocked files. `git diff --check` was run once.
The workflow was efficient after the exact downstream inventory consumers were enumerated; on a similar pass, inspect
both the initial inventory and validation reread at the same time to avoid discovering the second lifetime after the
first full validation cycle.

## Final Outcome

The initial paged inventory now retains only exact source-revision guard rows after graph projection, and the final
validation reread is destroyed immediately after its ordered comparison. Lifecycle spans/logs and a regression protect
both release boundaries, while the build's mutation detection remains exact. Focused and full Class Recovery tests
pass. This checkpoint is ready to commit; the broader PSM implementation goal remains active and the next audit should
start from the remaining high-residency build-local structures.
