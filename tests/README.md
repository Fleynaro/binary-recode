# Architecture Tests

These tests exercise the complete runtime architecture rather than isolated legacy features.

- [`integration`](integration/README.md) runs the native facade against the analyzer executable fixture.
- [`replay`](replay/README.md) validates append-only recovery, projection rebuild, and durable checkpoint behavior.
- [`storage_scaling`](storage_scaling/README.md) provides deterministic scale fixtures and an opt-in baseline runner.
- [`ghidra_analysis_oracle`](ghidra_analysis_oracle/README.md) exports per-function p-code and decompiled C from the all-analyzers integration executable.

Focused core, runtime, service, and project tests remain next to their implementation modules.

## Markdown report snapshots

Report-producing tests use the shared [`report_snapshots.cppm`](report_snapshots.cppm) module. Generated reports are
written under the build tree, while reviewed baselines stay in the owning test's `reports/` directory. The helper
normalizes platform line endings and compares the complete Markdown text.

`RECODE_TEST_SNAPSHOT_MODE` is a CMake cache setting with two values:

- `VERIFY` (default) compares against an existing baseline. If the baseline does not exist, the first run writes it
  and passes so a new report test can establish its initial snapshot. Obsolete direct-child Markdown reports fail
  verification and are preserved for review.
- `REWRITE` replaces the checked-in baseline with the current report and removes obsolete direct-child Markdown reports
  from the synchronized snapshot directory. Review the resulting diff and rerun in verify mode after accepting an
  intentional update.

Set the mode directly with CMake:

```powershell
cmake -S . -B build -DBUILD_TESTING=ON -DRECODE_TEST_SNAPSHOT_MODE=REWRITE
```

`build.bat` exposes the same setting: `build.bat integration --test --snapshot-mode=rewrite`. The wrapper defaults to
`verify` and reconfigures its CMake cache when the selected mode differs; choose `--snapshot-mode=verify` after a
rewrite run to return to comparison mode. The mode applies to snapshot tests in the decompiler, runtime, RPC, project, and
architecture integration targets. Tests that only write diagnostic artifacts without a checked-in baseline are not
treated as snapshots.
