# Aggressive Instruction Finder

Ports the opt-in generic and ARM aggressive finders from
[`AggressiveInstructionFinderAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/prototype/analysis/AggressiveInstructionFinderAnalyzer.java)
and [`ArmAggressiveInstructionFinderAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/prototype/analysis/ArmAggressiveInstructionFinderAnalyzer.java).

The implementation hashes masked bytes from the first two instructions of
known functions, scanning only the residual undefined executable address set.
After it disassembles a bounded candidate batch, one follow-up is authorized by
that batch's code events; unrelated analyzer events do not restart the scan.
The native implementation materializes up to 128 candidates per callback so the
manager can coalesce code changes before rerunning dependent analyzers. The
bound yields regularly so function-start frequencies can refresh between waves.
Known-start frequencies refresh when the function count grows by more than ten
percent, matching Ghidra's cache rule. A known function contributes its second
signature instruction only when that instruction already exists in Listing;
otherwise its frequency key contains only the first instruction. Candidate
scanning still decodes two raw instructions, so bytes beyond an undisassembled
known-function entry cannot inflate a candidate's frequency. Candidate pseudo-flow is bounded to
4000 instructions; unreadable or all-zero 8-byte entry prefixes, data overlap,
references into the middle of a pseudo-instruction, and short non-informative
routines are rejected. Calls add mapped-flow evidence
and continue through the caller's fallthrough without including the callee in
the candidate body, matching Ghidra's pseudo-flow walker. Accepted candidates
are disassembled and bookmarked. ARM filler and duplicate-instruction guards
are retained for non-x86 provider instructions.

The residual byte scan uses monotonic cursors over the ordered instruction and
data ranges. When an address is already defined, the cursor jumps to the end of
the covering interval instead of iterating its bytes one by one; logical scan
counters still include those addresses. For an undefined byte, AIF passes the
cursor's membership result into signature lookup, avoiding a second ordered-map
search for the same instruction address. Look-ahead addresses still check the
Listing because their definition state has not been proven. The instruction
cursor is repositioned when candidate disassembly inserts new code during the
same scan; region starts and later callbacks also reseek so mutations from
other analyzers remain visible.

Progress reports cumulative executable-address coverage separately from the
current callback's scan bytes and successful instruction-shape starts. It also
records fresh shape decodes, look-ahead cache hits, and pseudo-flow proofs so a
large run can distinguish byte scanning from actual candidate validation.

Undefined-byte signature checks use Sleigh's shape-only decode API. It resolves
the same constructor and instruction mask as a full decode without formatting
assembly text, emitting p-code, or building operand objects; full flow proof
still uses ordinary decode where control-flow facts are required. Sleigh tests
compare shape fields against full decoding for representative immediate,
memory, register, and call instructions.

Large residual scan windows prefetch up to 16 KiB of undefined starts with up
to four private Sleigh runtimes. Workers only read PE bytes and produce masked
signature keys. The main analysis thread consumes those keys in address order,
rechecks current Listing ownership, and remains the only thread that proves or
disassembles candidates. Small windows and private-runtime setup failures use
the original serial decode path. A serial-versus-parallel fixture compares
every instruction address/byte and AIF bookmark; GTA5 timing and aggregate
result parity are recorded in the active task report.

The 128-candidate continuation bound reduces callback fan-out for analyzers
listening to AIF code changes. The matched GTA5 benchmark verifies the final
functions and string results against the same Ghidra oracle; local tests verify
the bounded continuation and exact fixture bookmarks.

Implementation: [`src/aggressive_instruction_finder.cppm`](src/aggressive_instruction_finder.cppm)
Build/tests: [`CMakeLists.txt`](CMakeLists.txt)
Build wrapper: [`build.bat`](build.bat)
Focused tests: [`tests/aggressive_instruction_finder_tests.cppm`](tests/aggressive_instruction_finder_tests.cppm)
Fixture evidence: [`tests/data/`](tests/data/)
Shared parent APIs: [`../shared/`](../shared/)
Port evidence: [`GHIDRA_PORT.md`](GHIDRA_PORT.md)
