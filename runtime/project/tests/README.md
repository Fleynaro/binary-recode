# Project Tests

[`CMakeLists.txt`](CMakeLists.txt) builds `recode_project_tests` and the reproducible no-PDB native fixture used by
selected production pipeline cases. Run the complete backend suite through the root [`../../../build.bat`](../../../build.bat)
wrapper with `all --test`.

- [`project_tests.cppm`](project_tests.cppm) exercises project publication, exact revision checks, candidate selection,
  producer-set replacement, onboarding, event-triggered analysis, replay, and real native decompilation.
- [`project_migration_tests.cppm`](project_migration_tests.cppm) checks legacy function and type import, reducer
  upgrades, recursive descriptor closure, repair, and deterministic replay.
- [`analysis_coordinator_retry_tests.cppm`](analysis_coordinator_retry_tests.cppm) verifies stale native results are
  rerun after concurrent project changes and that failed/cancelled runs close their lifecycle markers.
- [`software_model_reference_tests.cppm`](software_model_reference_tests.cppm) covers function projection and
  deterministic listing/analyzer reference materialization.

Project hypotheses remain event-backed and revision-pinned. These tests exercise the supported generic lifecycle and
retained kinds; graph-dependent producers are not invoked because durable graph-hypothesis records are no longer part of
the project model.
