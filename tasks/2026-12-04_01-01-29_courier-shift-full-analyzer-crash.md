# Courier Shift Full Analyzer Run Crash

## Task Statement

Diagnose and fix the backend access violation observed while running Courier Shift with the complete default analyzer set. Validate the fix by running the complete profile in a fresh project directory and confirming the analyzer task finishes successfully without backend errors.

## Execution Timeline

- 2026-12-04 01:01 UTC: Started investigation and created this report.
- 2026-12-04 01:05–01:10 UTC: Queried the prior full run's task payload, process exit (`0xC0000005`), and analyzer logs. A standalone `Data Reference` rerun completed successfully in about 123 seconds, so that callback alone does not reproduce the crash.
- 2026-12-04 01:11 UTC: Attached CDB to the prior backend reproduction. CDB caught a first-chance access violation in native `ghidra::Funcdata::encodeHigh`'s inlined red-black-tree iterator increment, but the prior noninteractive debugger command exited before capturing a stack.
- 2026-12-04 01:13 UTC: Attached CDB interactively to a live Courier Shift backend and queued a full default analyzer run (task 7379, analysis `op_c5e9967bdb8ec24ee0c0dfd4e3c7873e`) so the next AV can be captured with its stack. This backend is running build revision `9902c64d05aa` from a separate existing worktree; the target project is `courier-shift-ramcache-rerun-20261204-0103`.
- 2026-12-04 01:26–01:36 UTC: Confirmed that the diagnostic host had a large unrelated source-generation/MASM-companion retry backlog (thousands of queue rows, 65 process threads, and about 2.37 GiB RSS). The analysis task I had queued there remained running without analyzer progress, so I stopped that task through `taskQueue/control` and detached CDB. This host is excluded from acceptance evidence.
- 2026-12-04 01:37 UTC onward: Launched a new isolated Courier Shift migration into `C:\RE\projects\courier-shift-crash-fix-20261204-0125` using the current checkout's `build\undefined-function-verification-msvc\recode-backend.exe`. At the latest checkpoint, migration was still writing events/projection data (about 31 MB event log and 115 MB projection) and had not yet answered the status RPC; analysis has not been submitted to this clean project yet.

## Implementation Details

- The faulting instruction dereferences an invalid node while advancing a `std::set<Varnode*>` iterator in a `Funcdata` tree. It occurs in native decompiler graph traversal/serialization, not directly in the `Data Reference` callback.
- The current `DecompilerService::decompile_now` constructs a request-local `Decompiler` and its `Architecture`/`Funcdata`; further investigation must identify whether a native mutation invalidates a tree iterator, or if work is accidentally sharing a graph.
- The latest analyzer optimization commit (`628112de2`) changes analyzer-side flow decoding and Listing scans but not the native decompiler implementation. Its `decode_flow` path is serialized by the decoder runtime mutex and uses a bounded per-context cache; causality is not established.

## Problems and Resolutions

- The previous full default analyzer run exited with Windows access-violation code `3221225477`. A CDB attach caught the AV but the first debugger session closed before its stack was collected. A second interactive debugger session is attached for a controlled reproduction.
- The first controlled re-run was invalid for acceptance because its process/project came from a different worktree and had a large pre-existing generation backlog. Its user-initiated test run was explicitly stopped; no code was changed based on that contaminated run.
- An initial attempted rerun on an older live worktree rejected `data-referenced-function-discovery` as an unsupported analyzer ID. Queried that backend's catalog and retried with its full supported default set; no project data was changed by the rejected request.
- The live backend belongs to a different worktree/build revision than the current checkout. It is being used only to capture an independent stack; final implementation and acceptance validation must use this task worktree's built backend.

## Validation

- Passed: `data-reference` alone, task 1028, completed in about 123 seconds with no error.
- Stopped / excluded: full default supported analyzer set on the unrelated backlog-heavy host, task 7379. It had no analyzer progress before cancellation.
- In progress: fresh isolated migration using the current checkout's backend build.
- Pending: capture the full AV stack, root-cause fix/regression coverage, and fresh-folder full analysis against the current worktree.

## Performance and Process Reflection

- Wall-clock duration: in progress (about 35 minutes through the latest checkpoint). Investigation has taken about 27 minutes, editing 0 minutes, build 0 minutes, and explicit migration/debugger waits about 8 minutes. The first attempted full run was cancelled after it proved to be on a different worktree with a large unrelated task backlog; it is recorded as a failed diagnostic setup, not a code or acceptance failure.

## Final Outcome

- Pending.
