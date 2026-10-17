# Aggressive Instruction Finder

Ports the opt-in generic and ARM aggressive finders from
[`AggressiveInstructionFinderAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/prototype/analysis/AggressiveInstructionFinderAnalyzer.java)
and [`ArmAggressiveInstructionFinderAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/prototype/analysis/ArmAggressiveInstructionFinderAnalyzer.java).

The implementation hashes masked bytes from the first two instructions of
known functions, scanning only the residual undefined executable address set.
After it disassembles a candidate, one follow-up is authorized by that
disassembly's code event; unrelated analyzer events do not restart the scan.
Known-start frequencies refresh when the function count grows by more than ten
percent, matching Ghidra's cache rule. Candidate pseudo-flow is bounded to
4000 instructions, data overlap and short non-informative routines are
rejected, and accepted candidates are disassembled and bookmarked. ARM filler
and duplicate-instruction guards are retained for non-x86 provider
instructions.

Implementation: [`src/aggressive_instruction_finder.cppm`](src/aggressive_instruction_finder.cppm)
Build/tests: [`CMakeLists.txt`](CMakeLists.txt)
Build wrapper: [`build.bat`](build.bat)
Focused tests: [`tests/aggressive_instruction_finder_tests.cppm`](tests/aggressive_instruction_finder_tests.cppm)
Fixture evidence: [`tests/data/`](tests/data/)
Shared parent APIs: [`../shared/`](../shared/)
Port evidence: [`GHIDRA_PORT.md`](GHIDRA_PORT.md)
