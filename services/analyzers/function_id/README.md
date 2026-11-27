# Function ID

This analyzer uses the existing [`../../function_id/`](../../function_id/) parser, hasher, and
scoring implementation. [`src/function_id.cppm`](src/function_id.cppm) only adapts native function
bodies and PE relocations to that public API; it does not duplicate FID storage or hashing.
The analyzer indexes PE relocation intervals once per pass and reports periodic function/instruction progress while
hashing, so operand relocation checks do not scan the full image table for each function.
It runs once on the initial loaded-memory/external event, after earlier priority-799 work has drained, matching
Ghidra's BYTE_ANALYZER and `setSupportsOneTimeAnalysis()` contract. It scans the then-current function inventory;
later name/symbol/function events do not re-enter the analyzer. It reuses body hashes and cached database answers only
within that invocation when function body and relation-family signatures are unchanged. The shared one-time state
survives repeated manager analysis-loop entries and phase-cache restoration. The default minimum body size is four
instructions, matching Ghidra's short-hash floor.

[`tests/function_id_analyzer_tests.cppm`](tests/function_id_analyzer_tests.cppm) queries the genuine
packed fixture in [`tests/data/`](tests/data/). [`CMakeLists.txt`](CMakeLists.txt) defines the local
library and test target, and [`GHIDRA_PORT.md`](GHIDRA_PORT.md) records the option/state mapping.
External and thunk functions are excluded from matching. Imported and user-defined function names
retain priority over a Function ID analysis match. By default, any trusted symbol at the exact entry also suppresses
new FID aliases and bookmarks, matching Ghidra's `Always Apply FID Labels=false`; the option can explicitly enable
the Ghidra override behavior. For tied names, exact and leading-underscore-equivalent raw names follow the same
ordered-set choices as Ghidra's corresponding `MatchNameAnalysis` stages. The analyzer suppresses all FID mutations
below Ghidra's default 30-point multiple-name threshold when those stages still find multiple names; it does not
choose the first candidate as the function name or primary symbol when distinct names remain. The 25.4-point Ghidra
12.3 fixture assertion remains unchanged. Because the analyzer does not link a program demangler, demangled-name
convergence, global duplicate-name filtering, conflict-label cleanup, and Ghidra's conflict bookmark/application state
remain incomplete rather than approximated. Cancellation is checked during body assembly and call-family traversal
and around each database query, but the lower-level database identify operation is not interruptible. Source-language
filter changes now invalidate cached answers across the program. See [`GHIDRA_PORT.md`](GHIDRA_PORT.md) for these
boundaries and remaining differences.
