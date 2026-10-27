# Function ID

This analyzer uses the existing [`../../function_id/`](../../function_id/) parser, hasher, and
scoring implementation. [`src/function_id.cppm`](src/function_id.cppm) only adapts native function
bodies and PE relocations to that public API; it does not duplicate FID storage or hashing.
The analyzer indexes PE relocation intervals once per pass and reports periodic function/instruction progress while
hashing, so operand relocation checks do not scan the full image table for each function.
After its initial full pass, it uses function lifecycle events to reconsider affected entries and their direct call
neighbors, because FID scores include caller/callee hashes. It reuses body hashes and a cached database answer only
when the function body and relation-family signatures are unchanged. Option, database, context, or incomplete-event
changes invalidate that coverage and force a full pass; cached matches are reapplied through the normal name-priority
and symbol APIs. The default minimum body size is four instructions, matching Ghidra's short-hash floor.

[`tests/function_id_analyzer_tests.cppm`](tests/function_id_analyzer_tests.cppm) queries the genuine
packed fixture in [`tests/data/`](tests/data/). [`CMakeLists.txt`](CMakeLists.txt) defines the local
library and test target, and [`GHIDRA_PORT.md`](GHIDRA_PORT.md) records the option/state mapping.
External and thunk functions are excluded from matching. Imported and user-defined function names
retain priority over a Function ID analysis match. By default, any trusted symbol at the exact entry also suppresses
new FID aliases and bookmarks, matching Ghidra's `Always Apply FID Labels=false`; the option can explicitly enable
the Ghidra override behavior. When multiple best-score names remain distinct after stripping leading underscores,
the analyzer now suppresses all FID mutations below Ghidra's default 30-point multiple-name threshold. For this gate,
native also strips balanced template arguments from MSVC-decorated names as a bounded approximation of Ghidra's
demangled-name deduplication. A Ghidra 12.3 fixture confirms a 25.4-point ambiguous match produces no labels or
bookmark. Common-base and full demangler-based name handling are not fully ported yet; see
[`GHIDRA_PORT.md`](GHIDRA_PORT.md).
