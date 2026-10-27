# Shared Function Body Fixtures

These PE fixtures belong to the shared `AnalysisContext` infrastructure rather
than to an individual analyzer.

- [`test_function_body.cpp`](test_function_body.cpp) contains straight-line,
  loop/switch, call, and data cases. [`build.bat`](build.bat) builds its PE and
  [`run_ghidra.py`](run_ghidra.py) produces the compact manual oracle.
- [`test_body_ranges.asm`](test_body_ranges.asm) and
  [`test_body_ranges_cold.asm`](test_body_ranges_cold.asm) contain a direct jump
  from a function covered by `.pdata` into an executable code subsection beyond
  that row, a second provider function whose tail-jump begins immediately after
  its row, and a call-discovered wrapper with no unwind row. The wrapper stores
  ECX through a RIP-relative global reference before its tail jump, matching the
  six-byte fall-through boundary in GTA5 function `0x140351514`. The latter cases
  distinguish provider seeding from flow-based discovery and protect the exact
  body shape missing from the initial fixture. The fixture also includes two
  provider-backed functions where one jumps into the other's cold block inside
  its unwind row, plus a pair that reaches the same cold block beyond both rows
  to exercise body-overlap reconciliation without an exact-entry edge. A
  provider-backed one-jump root and two unseeded destinations form a nested
  thunk chain for late body repair through a recursive target-creation path.
  A second unexported provider root reaches a thunk and an ordinary target
  whose tail-jump reaches a lower-address cold `RET`. This isolates whether
  late placeholder repair snapshots flow before creating the target and keeps
  the shared return with the wrapper, as in the matched Ghidra oracle.
  A call-discovered wrapper also jumps to a target initially owned by a later
  provider-backed function; Ghidra removes that target from the owner's body
  before resolving the wrapper as a thunk. This protects the ordering between
  overlap carving and thunk target creation. The exported
  `body_byte_register_thunk` wrapper uses `mov dl, 1; jmp body_root`; Ghidra
  ignores its unused one-byte register write during thunk recognition. The
  `body_compare_register_wrapper` case uses `cmp ecx, 0x5f; jmp body_root` and
  must remain ordinary because ECX is read without a prior definition; the
  `body_indirect_data_jump_wrapper` case uses `jmp qword ptr [slot]` and must
  remain ordinary when the selected analyzers do not resolve the RAM slot as a
  flow destination. `body_import_thunk` jumps through a real `GetCurrentProcess`
  IAT slot and must be recognized as an external thunk. `body_memory_arithmetic_thunk`
  performs `and [global], 0` before its tail jump and must remain a thunk because
  Ghidra permits arithmetic p-code outputs to RAM while rejecting `STORE` and
  `COPY` into memory. The fixture retains a separate memory-store wrapper to
  protect the rejected-store rule. `body_near_local_branch_wrapper` has a byte
  register write followed by a short jump to a local `RET`; this must remain an
  ordinary function because Ghidra follows short local branches while examining
  multi-instruction thunks, while a direct jump as the first instruction still
  uses Ghidra's single-flow thunk shortcut. `body_overlap_candidate_caller`
  calls a byte immediately before `body_overlap_owner`; its five-byte MOV
  overlaps the later function entry, so Ghidra preserves a one-byte empty
  function body for the call target and leaves the owner intact.
  The exported `body_nonexec_caller` directly calls a valid `RET` byte in
  initialized, non-executable `.data` memory to pin Ghidra's direct-flow
  disassembly behavior separately from executable-only entry seeding.
  The exported `body_known_noreturn_provider_tail` places an `INT3` at the
  end of a `.pdata` row after an imported `ExitProcess` call, checking whether
  a later flow refresh changes the already-created provider body.
  [`build_body_ranges.bat`](build_body_ranges.bat) creates the deterministic
  `test_body_ranges.exe` used to reproduce these provider, thunk, and call-flow cases.
- [`test_body_repair_order.asm`](test_body_repair_order.asm) contains two called
  provider functions with a shared return block located below both entries.
  Fifteen provider entries, including one-byte filler rows, make Ghidra's
  `HashSet` resize to 32 buckets; its hash iteration repairs the higher function
  first, so it owns the shared
  block. The fixture exposes the difference from address-sorted native repair.
  [`build_body_repair_order.bat`](build_body_repair_order.bat) creates the PE.

Build the first fixture with `build.bat`, the provider-bound fixture with
`build_body_ranges.bat`, or the repair-order fixture with
`build_body_repair_order.bat`. Generate a complete Ghidra report for the provider fixture from
the repository root with:

```bat
scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --input services\analyzers\shared\tests\data\test_body_ranges.exe --output-dir build\analyzer_cli_results\body_ranges_oracle --exclude-analyzers "Aggressive Instruction Finder,Decompiler Switch Analysis" --max-functions 0
```

Native body tests load these PE files through
[`analyzer_test_support.cppm`](../test_support/analyzer_test_support.cppm), so
the decoder and loaded memory use the same fixture bytes that Ghidra analyzes.
