# Function Start Search

**Implementation status: analyzer actions and phase companions have native bodies; pattern-corpus discovery, language/compiler constraint selection, XML pattern parsing, bulk matching, and bounded initialized-memory search are implemented. Compilation in the activated shared graph and runtime equivalence remain unverified.**

Preserve pattern actions, context changes, protected locations, phase subclasses and delayed possible-function creation.

Pattern resources use `GHIDRA_INSTALL_DIR` first and `GHIDRA_SOURCE_DIR` only as a fallback. They are alternative Application module layouts, not additive trees; merging both copies would duplicate `patternfile` properties and violate Ghidra's decision-node overwrite invariant. The decision loader supports the shipped `language`, `compiler`, and `executable_format` constraints and preserves module order. Missing constraint resources or any parse failure abort loading with the resource basename and parser cause; a partial tree is never treated as a valid no-match result. Search runs the existing bulk state machine over initialized memory in bounded chunks, retaining same-block lookbehind/lookahead, action ordering, and post-rules.

Constraint registration, Program decision selection, and resolved pattern-resource basenames emit bounded `analyzer.function_start.*` spans. Telemetry records language/compiler IDs, counts, result categories, and filenames only; it never records absolute resource paths.

Known unsupported cases include JAR-backed resources, pattern modules outside discovered `Ghidra/Processors/*/data/patterns` directories, unimplemented decision constraint tags, and section expressions outside the literal-only Java-regex compatibility subset. The full source XML platform behavior (DTD/validation and deprecated locale modes) is not claimed. Remaining analyzer compile/runtime integration depends on shared scheduler, pseudo-disassembly, and Program runtime work owned outside this folder. See [port evidence](GHIDRA_PORT.md), [dependency port evidence](dependencies/GHIDRA_PORT.md), [source navigation](src/README.md), and the [local CMake source list](CMakeLists.txt).

