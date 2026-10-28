# Function Start Search

Ports the `FunctionStartPreFuncAnalyzer`, `FunctionStartAnalyzer`,
`FunctionStartFuncAnalyzer`, `FunctionStartPostAnalyzer`, and
`FunctionStartDataPostAnalyzer` chain from
`Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/`.

## Contract

- Required state: executable bytes, decoded validation instructions, and existing functions when a delayed rule requires them.
- Consumes: memory, code, function, and data events depending on phase.
- Produces: delayed candidates, decoded code, functions, and pattern bookmarks.
- Priorities: `199`, `402`, `498`, and `898`.
- Consumers: function body, stack, and later analyses.

Candidates are retained in `AnalysisContext::potential_function_starts()` like
Ghidra's property map. The pre-function and ordinary Function Start Search
phases run separate searches and add their matches to that shared candidate
state; an early match never suppresses the ordinary scan. PE corpus selection
follows the loader's Windows compiler specification: AMD64 uses
`x86-64win_patterns.xml` and has no Windows pre-pattern corpus, while i386 uses
the corresponding `x86win` files. This mirrors
[`prepatternconstraints.xml`](data/patterns/prepatternconstraints.xml) and
[`patternconstraints.xml`](data/patterns/patternconstraints.xml). When
`AnalysisOptions::pattern_root` is configured, each phase loads masked
hexadecimal/binary patterns, marked patternpairs, and action attributes from
the bundled [`data/patterns/`](data/patterns/) XML corpus and validates each
match through Sleigh. Pair parsing enforces Ghidra's `totalbits` and `postbits`
fixed-bit thresholds, honors complete byte/nibble/bit masks, XML pattern marks,
and `<align>` post-rules. Search windows are derived from the current memory
callback address set, include bounded pattern look-behind/look-ahead, and never
cross an executable PE memory-region boundary. Without a pattern directory the
analyzer reports that it cannot analyze rather than inventing filler-boundary
functions. Candidates are restricted to executable memory, rejected when
already functions, and materialized through the same flow-based function
creation path. Pattern indexes are retained in bookmark comments. The compiled
provider profiles currently limit execution to architectures for which an SLA
is available.
When a valid pattern mark starts a decoded instruction whose extent would cross
an existing Listing instruction, the analyzer preserves Ghidra's one-byte
function boundary without publishing the overlapping instruction.

Golden evidence: [`tests/data/`](tests/data/).

Port behavior and known compatibility limits are documented in
[`GHIDRA_PORT.md`](GHIDRA_PORT.md).
