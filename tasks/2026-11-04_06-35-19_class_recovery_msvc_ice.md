# Task Statement

Remove the reproducible MSVC C1001 compiler failure in `services/class-recovery/tests/class_recovery_snapshot_codec_tests.cppm` so the complete Class Recovery test target can build and its full suite can be validated. Keep all test coverage enabled, identify the smallest construct triggering the compiler failure, and make a behavior-preserving test-only refactor if possible. Preserve unrelated worktree changes; do not stage or commit.

# Execution Timeline

- 2026-11-04 06:35:19 UTC — Started this blocker-removal milestone after completing the focused interprocedural guard-projection regression. The previous focused build temporarily omitted this test module because MSVC raised C1001 while compiling it.
- Investigation, reproduction, and fix: pending.

# Implementation Details

Pending.

# Problems and Resolutions

Pending.

# Validation

Pending.

# Performance and Process Reflection

Task start: 2026-11-04 06:35:19 UTC. Record total duration, investigation/edit/build/test time, exact command counts and durations, failed attempts, and environment/tooling delays before completion.

# Final Outcome

Pending.
