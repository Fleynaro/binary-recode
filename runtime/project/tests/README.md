# Project Tests

[`CMakeLists.txt`](CMakeLists.txt) builds `recode_project_tests` and stages reproducible PE fixtures for production pipeline cases. Run the complete backend suite through the root [`../../../build.bat`](../../../build.bat) wrapper with `all --test`.

- [`project_tests.cppm`](project_tests.cppm) exercises project publication, revision checks, onboarding, event-triggered analysis, replay, direct `FunctionSnapshot` persistence, native decompilation, PDB namespace-header layout, shared underscore/case-boundary namespace inference, class-scope preservation without member-multiplied prefix evidence, and private function-signature localization.
- [`input_manifest_tests.cppm`](input_manifest_tests.cppm) verifies legacy-path capture, portable restore, content-change rejection, object corruption detection, PE section mapping identity, and copied-project portability.
- [`analysis_coordinator_retry_tests.cppm`](analysis_coordinator_retry_tests.cppm) verifies stale native results are rerun after concurrent project changes and failed/cancelled runs close their lifecycle markers.
- [`software_model_reference_tests.cppm`](software_model_reference_tests.cppm) covers function projection and deterministic listing/analyzer reference materialization.
