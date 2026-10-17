# Ghidra Port Evidence

This document records the native port of **Aggressive Instruction Finder** and its ARM variant.

The native implementation is [`src/aggressive_instruction_finder.cppm`](src/aggressive_instruction_finder.cppm),
built by [`CMakeLists.txt`](CMakeLists.txt) and [`build.bat`](build.bat). Focused regression coverage is in
[`tests/aggressive_instruction_finder_tests.cppm`](tests/aggressive_instruction_finder_tests.cppm), with a native
and PyGhidra fixture under [`tests/data/`](tests/data/README.md). Shared analyzer contracts are documented in
[`../shared/README.md`](../shared/README.md).

## Original Sources

- [`AggressiveInstructionFinderAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/prototype/analysis/AggressiveInstructionFinderAnalyzer.java)
  defines the twenty-function guard, masked two-instruction frequency map, executable-block restriction,
  pseudo-subroutine validation, 4000-instruction bound, body/data check, disassembly, bookmark, and repeated
  one-time pass.
- [`ArmAggressiveInstructionFinderAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/prototype/analysis/ArmAggressiveInstructionFinderAnalyzer.java)
  defines ARM/Thumb mode trials, filler-instruction rejection, duplicate-flow protection, valid terminator checks,
  body-distance checks, and repair behavior.
- [`PseudoDisassembler.java`](../../../../Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java)
  and [`SleighDebugLogger.java`](../../../../Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/plugin/processors/sleigh/SleighDebugLogger.java)
  define the original pseudo-flow and instruction-mask behavior used by the analyzers.

## Transferred Behavior

- The Java minimum of twenty known functions is enforced before candidate scanning.
- Known start keys concatenate the first two instructions' bytes after applying the Sleigh instruction mask. A
  candidate key must occur at least four times before pseudo-disassembly is attempted.
- Candidate scanning is limited to executable mapped regions and addresses that are undefined in the native listing.
- Pseudo-flow rejects decode failures, unmapped flow targets, ARM filler instructions, repeated ARM loops, bodies of
  at most two instructions, and bodies that intersect defined data. The proof follows mapped terminal jump targets
  when validating the body, while a terminal return's synthetic register/stack target is ignored.
- Ghidra's pseudo-flow callback skips terminal flow types before inspecting their destinations for `addsInfo`.
  Mapped nonterminal calls always add evidence. Mapped nonterminal jumps add evidence only when the listing already
  contains an instruction at their destination. If this evidence is absent, the two-instruction start key must occur
  at least 50 times, matching Java's `startCount < 50` gate. Terminal jumps can therefore be followed during body
  validation without satisfying the weak-flow evidence threshold.
- Accepted candidates are disassembled through `AnalysisContext` and receive the exact
  `Aggressive Instruction Finder` / `Found code` bookmark.
- **Runtime optimization, behavior preserved:** known function starts borrow their cached instruction records
  instead of decoding them again. Undefined candidate bytes still go through the decoder.
- **Runtime optimization, behavior preserved:** an invocation-local ring caches masked-byte look-ahead signatures.
  Each entry retains its address, so collisions become cache misses and cannot change the chosen key. Aggregate
  hit/decode counters are attached to the analyzer span; the ring is discarded after each invocation so later listing
  changes cannot reuse stale shapes.
- **Runtime optimization, behavior preserved:** the body/data check retains decoded instruction extents and queries
  the ordered, non-overlapping data map by range intersection instead of decoding instructions again and scanning
  every data object for each instruction byte.

## Differences and Risks

- The native provider does not expose ARM `TMode` register context or processor identity. ARM-specific filler and
  duplicate safeguards are preserved for non-x86 decoded instructions, but ARM/Thumb mode trials and
  `ClearFlowAndRepairCmd` error-bookmark cleanup remain pending.
- Java caches known-start hashes until the function count grows by more than ten percent and schedules one-time work
  over the remaining undefined address set. The native port now retains the same frequency refresh threshold and an
  executable-address cursor; only code events emitted by its last candidate disassembly authorize the next residual
  pass. Unrelated code/data events cannot restart the scan from the beginning. This correction is covered by focused
  tests, but its full GTA5 oracle effect remains pending. The preceding 50-minute GTA5 attempt timed out before final
  reconciliation, with 355 AIF callbacks, 354 materialized candidates, and no new function events after 09:32:56 UTC.
  The summary recorded 145,427 exact functions, 23,127 missing/pending functions, 54 unexpected functions, 8 body
  mismatches, and 2 no-return mismatches; these are incomplete-run counters, not final correctness results.
- The generic Java analyzer disassembles a candidate without creating a function. The native analyzer deliberately
  preserves that effect.

## Verification

The focused native tests cover minimum function count, positive discovery through a mapped call, rejection of a mapped
terminal jump as weak-flow evidence, rejection of a weak return-only candidate, and rejection of a candidate whose
pseudo-flow intersects defined data. PyGhidra generation through
[`scripts/run_ghidra_python.bat`](../../../scripts/run_ghidra_python.bat) reports one `Found code` bookmark at
`0x1400013d0`; the fixture remains at 25 functions before and after AIF, matching the Java analyzer's disassembly-only
behavior. The tests do not read generated Markdown at runtime.
