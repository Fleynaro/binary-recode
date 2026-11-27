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
- [`PseudoDisassembler.java`](../../../../Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java),
  [`PseudoInstruction.java`](../../../../Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoInstruction.java),
  and [`RepeatInstructionByteTracker.java`](../../../../Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/RepeatInstructionByteTracker.java)
  define pseudo-flow decoding and the consecutive repeated-byte limit. [`SleighDebugLogger.java`](../../../../Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/plugin/processors/sleigh/SleighDebugLogger.java)
  defines the instruction-mask behavior used for repeated-start keys.

## Transferred Behavior

- The Java minimum of twenty known functions is enforced before candidate scanning.
- Known start keys use the first Listing instruction and add the next sequential instruction only when it already
  exists in Listing, after applying the Sleigh instruction mask. If the next Listing instruction is absent, Ghidra
  stores a one-instruction key. Candidate scanning still decodes two instructions from raw memory, so that partial
  function key cannot grant a candidate the four-occurrence threshold. A candidate key must occur at least four times
  before pseudo-disassembly is attempted. `DoesNotCountUndisassembledFollowingBytesInFunctionStartFrequency` covers
  four CALL entries whose following NOP exists in memory but not Listing.
- Candidate scanning is limited to executable mapped regions and addresses that are undefined in the native listing.
- Pseudo-flow rejects unreadable eight-byte entry prefixes and entries whose first eight bytes are all zero, matching
  `PseudoDisassembler.checkValidSubroutine` before it attempts pseudo-flow. It also rejects decode failures, unmapped
  non-call flow targets, ARM filler instructions, bodies of at most two instructions, bodies that intersect defined
  data, and references into a body byte that is not a pseudo-instruction start. The latter matches
  `PseudoDisassembler.checkPseudoBody()`'s offcut-reference guard and reuses the native reference-destination index.
  More than four consecutive instructions whose individual bytes are each all equal are rejected. A variable-byte
  instruction resets Ghidra's repeat counter; reusing a mnemonic or effective operand later in the body does not reject
  the candidate. The proof follows mapped terminal jump targets when validating the body, while a terminal return's
  synthetic register/stack target is ignored. A mapped call contributes useful-flow evidence, but only its fallthrough
  is followed: the call destination's instructions do not belong to the candidate pseudo-body.
- Ghidra's pseudo-flow callback skips terminal flow types before inspecting their destinations for `addsInfo`.
  Mapped nonterminal calls always add evidence. Mapped nonterminal jumps add evidence only when the listing already
  contains an instruction at their destination. If this evidence is absent, the two-instruction start key must occur
  at least 50 times, matching Java's `startCount < 50` gate. Terminal jumps can therefore be followed during body
  validation without satisfying the weak-flow evidence threshold.
- Direct and indirect calls are not enqueued as candidate-body successors. The local fixture uses a mapped call to an
  eight-NOP callee: Java accepts the caller based on its own fallthrough, while the former native proof traversed the
  callee and tripped the repeated-byte guard. The native proof now mirrors the Java call/fallthrough boundary.
- Accepted candidates are disassembled through `AnalysisContext` and receive the exact
  `Aggressive Instruction Finder` / `Found code` bookmark.
- **Native scheduler optimization, behavior difference under evaluation:** Java schedules one residual pass after each
  candidate. The native analyzer batches up to 128 discoveries per callback and then lets the manager process their
  accumulated code events. This reduces repeated scheduler fan-out, but changes when dependent analyzers can add
  functions or data between AIF discoveries. The local fixture confirms two independent candidates are both found in
  one native callback and by Ghidra. Full eight-analyzer GTA5 runs with this bound retained aggregate function/string
  oracle results and entity totals; the functions oracle does not attribute each accepted function to AIF alone, so
  per-analyzer discovery precision remains unmeasured.
- **Runtime optimization, behavior preserved:** known function starts borrow their cached instruction records
  instead of decoding them again. Undefined candidate bytes still go through the decoder.
- **Runtime optimization, behavior preserved:** an invocation-local ring caches masked-byte look-ahead signatures.
  Each entry retains its address, so collisions become cache misses and cannot change the chosen key. Aggregate
  hit/decode counters are attached to the analyzer span; the ring is discarded after each invocation so later listing
  changes cannot reuse stale shapes.
- **Runtime optimization, behavior preserved:** the body/data check retains decoded instruction extents and queries
  the ordered, non-overlapping data map by range intersection instead of decoding instructions again and scanning
  every data object for each instruction byte.
- **Runtime optimization, behavior preserved:** residual byte scanning advances monotonic cursors through the ordered
  instruction and data interval maps. It reseeks at region starts and callback resumes, and refreshes code intervals
  after candidate disassembly inserts instructions during the same scan. When an address is already defined, the
  scanner jumps to the end of its covering interval while preserving logical address counters. A fixture with a long
  defined-data gap verifies that the following undefined candidate is still discovered.
- **Runtime optimization, behavior preserved:** after the cursor confirms that a scan address has no listing
  instruction, the start-signature lookup skips its redundant `instructions().find(address)` call. The two-instruction
  look-ahead still checks the Listing because its address was not covered by the cursor decision.
- **Runtime optimization, behavior preserved:** undefined-byte start signatures use `Decoder::decode_shape()` to
  resolve instruction length and the same constructor-fixed bit mask as a full decode, without formatting assembly,
  emitting p-code, or materializing operand objects. The Sleigh regression compares shape bytes, lengths, and masks
  against full decodes for representative register, immediate, relative-call, and RIP-relative constructors.
  Pseudo-flow proof still performs full decode because it needs flow and fallthrough facts.
- **Parallel scan optimization, behavior preserved by fixture:** large residual windows snapshot undefined addresses and
  compute their signature keys concurrently with up to four isolated Sleigh translators. Results are consumed in the
  original ascending address order, and the main thread rechecks Listing ownership before candidate validation. Pseudo-
  flow proof, disassembly, bookmarks, and scheduler events remain serial. Sparse windows use the shared serial decoder;
  a private-runtime setup failure also falls back to that path. `ParallelShapeScanMatchesSerialFixtureResults` compares
  the complete instruction address/byte listing and candidate bookmarks for both paths. In one uncached GTA5 run,
  AIF callback time was 118.190 seconds versus 169.563 seconds in the earlier baseline (30.3% lower), with identical
  aggregate entity counts. The entire run was slower because several earlier analyzers also took longer; this sample
  does not establish an overall-analysis speedup. Detailed timings are in
  [`the analyzer cache/AIF task report`](../../../tasks/2026-10-20_10-09-46_analyzer_invocation_cache.md).

## Differences and Risks

- The native provider does not expose ARM `TMode` register context or processor identity. ARM-specific filler handling
  remains available, while ARM/Thumb mode trials and `ClearFlowAndRepairCmd` error-bookmark cleanup remain pending.
  The base pseudo-flow mirrors Ghidra's four-instruction repeated-byte run limit; repeated semantic identities elsewhere
  in the flow body do not accumulate toward that limit.
- Java caches known-start hashes until the function count grows by more than ten percent and schedules one-time work
  over the remaining undefined address set. The native port retains the same frequency refresh threshold and an
  executable-address cursor; only code events emitted by its last discovery batch authorize the next residual pass.
  Unrelated code/data events cannot restart the scan from the beginning. The 128-candidate batch is an intentional
  native scheduling deviation; dependent analyzer mutations are not observed between candidates inside one batch.
  This can change candidate ordering or results. GTA5 runs retain identical full-profile oracle totals, but the oracle
  does not identify which analyzer introduced each function, so exact AIF-only attribution remains a limitation. The
  first pre-batching 50-minute attempt timed out at 22,141 callbacks after scanning 26,950,965 of 52,504,576 executable
  addresses (about 51%); it did not complete AIF or final reconciliation.
- The generic Java analyzer disassembles a candidate without creating a function. The native analyzer deliberately
  preserves that effect.

## Verification

The focused native tests cover minimum function count, positive discovery through a mapped call whose callee has eight
consecutive NOPs, exact Ghidra Listing bytes, acceptance of five non-consecutive repeated load identities, rejection
of an all-zero eight-byte candidate prefix, rejection of a mapped terminal jump as weak-flow evidence, rejection of a
weak return-only candidate, rejection of a candidate whose pseudo-flow intersects defined data, rejection of a
candidate with a reference into an instruction interior, a two-candidate batch, and skipping a defined interval before
a valid candidate. The PyGhidra
fixture reports independently record selected candidate addresses, exact Listing changes, and AIF bookmarks. They also
include the exact masked two-instruction keys and signed integer values used by Ghidra, which makes start-frequency
alias hypotheses inspectable. PyGhidra generation through
[`scripts/run_ghidra_python.bat`](../../../scripts/run_ghidra_python.bat) reports `Found code` bookmarks at
`0x1400013d0` and `0x140001490` when both targets are selected; both fixture analyses leave the function count
unchanged, matching Java's disassembly-only behavior. The optional
`--inject-offcut-reference` fixture mode adds a real Ghidra data reference from `seed_00` to byte 1 of the candidate's
first instruction; the candidate remains undefined and unbookmarked, validating the native offcut-reference guard
against Ghidra 12.3. The tests do not read generated Markdown at runtime.
