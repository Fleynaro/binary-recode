# P1: Low P-code Identity Outside Mapped Image Ranges

## Task Statement

Continue the active Program Semantic Model implementation described in [the design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). Audit the remaining P1 identity requirement for Low P-code addresses without a source module mapping. Preserve rebasing-stable identities where provider evidence supports them; where no stable source coordinate exists, retain an explicit absolute fallback and never invent a correspondence from a body hash alone. Add focused regression coverage for both mapped and unmapped cases, keep snapshot compatibility and collision verification intact, update the plan with any remaining upstream evidence requirement, and run focused build/test validation. The overall PSM goal remains active until all plan gates pass.

## Execution Timeline

- 2026-10-26 00:13:45 UTC — Created this execution report before starting the identity-coverage audit.
- 2026-10-26 00:15 UTC — Confirmed mapped function identity is module+RVA and unmapped operation identity uses function-relative coordinates only inside its owner; function anchors without a mapping remain exact absolute-address identities.
- 2026-10-26 00:16 UTC — Extended the existing source-body identity fixture with an otherwise identical, rebased unmapped build. The first test run exposed one over-strong assertion: function body content ID is correctly address-independent even though its absolute function anchor changes.
- 2026-10-26 00:22 UTC — Removed that invalid body-content assertion; the focused identity regression then passed. Updated the P1 plan note to state why durable cross-base identity requires an independently supplied source coordinate. `git diff --check` passed with only the repository's expected LF-to-CRLF normalization warnings; the targeted trailing-whitespace scan found none.

## Implementation Details

No hashing algorithm can soundly recover a function's source coordinate when both the module mapping and any independent provider mapping are absent. The service keeps a v1 absolute function anchor and does not make the stable function-body digest act as an instance ID. The test now contrasts the existing mapped rebase case with two unmapped builds: source body content remains equal, while absolute function anchors and full stable node references differ.

## Problems and Resolutions

The first regression run failed because the new test expected `function_content_id` to change with the absolute function address. That expectation was wrong: content identity describes the unchanged Low P-code/source body and remains stable. Removed only that assertion; the distinct function anchor and full node reference still prove that an unmapped node cannot be mistaken for its rebased counterpart. Stable identity outside current module maps remains an upstream source-evidence requirement, not something safely inferable by this service.

## Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryIdentityTest.CapturesMappedSourceBodyBytesAndCoverage` — first run compiled successfully but failed the added assertion on `function_content_id`; total elapsed time approximately 130.4 seconds, with one CTest executable passing and the filtered class-recovery test failing.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryIdentityTest.CapturesMappedSourceBodyBytesAndCoverage` — second run passed both CTest executables, including the filtered class-recovery identity test and loader-identity regression. Total elapsed time approximately 123.8 seconds; the identity test completed in 0.18 seconds. The corrected assertion verifies address-independent body identity and address-dependent absolute fallback references.
- `git diff --check -- services/class-recovery/tests/class_recovery_tests.cppm todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` — passed with only expected Git LF-to-CRLF normalization warnings. The targeted trailing-whitespace scan on the changed test and this report found none.

## Performance and Process Reflection

Task start: 2026-10-26 00:13:45 UTC; final update: 2026-10-26 00:22:43 UTC; elapsed wall time 8 minutes 58 seconds. Estimated allocation: 2.5 minutes reviewing the identity path and plan, 1.5 minutes editing test/docs, 4 minutes 14 seconds across two focused build/test runs, and roughly 40 seconds for final checks and reporting. The two expensive runs were necessary because the first caught a mistaken test expectation; the second still recompiled 22 dependent test targets. No agents or cross-worktree conflicts were involved. A full suite was not run because this increment only changes one identity regression and the target rebuild itself took over four minutes total.

## Final Outcome

The identity audit and fail-closed regression are complete. Mapped identities remain stable across rebase; unmapped references intentionally remain address-qualified and therefore change when their address changes. P1 is not closed: stable cross-base identities outside module maps still require source-coordinate evidence from an upstream loader/provider, and the overall PSM objective remains active.
