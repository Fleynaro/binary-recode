# Function Start Search: Selected Direct Run Path

Implementation update: 2026-10-19 17:02 UTC. The direct source path is now implemented inside this analyzer's existing dependency folder. This document records what the code supports and the exact remaining runtime/build limits; it does not claim whole-corpus equivalence.

## Selected resource evidence

For language `x86:LE:64:default` and compiler `windows`, the original [pattern constraints](../ghidra-source/Ghidra/Processors/x86/data/patterns/patternconstraints.xml) select [x86-64win_patterns.xml](../ghidra-source/Ghidra/Processors/x86/data/patterns/x86-64win_patterns.xml). The [existing bundled copy](../../analyzers/function_start_search/data/patterns/x86-64win_patterns.xml) is byte-identical: SHA-256 `3575cec06d44001c6eb373bd5a1dafd60607ef03b2e6e2f06a2e7c1458c59f79`.

| Selected XML content | Count | Required runtime behavior |
|---|---:|---|
| `pattern` / `data` / `funcstart` | 23 each | Ditted sequence, mark parsing, definite-start action |
| `align` | 1 | Original integer alignment mask |
| `validcode="function"` | 1 | PreFunctionMatch breadcrumb and function-event companion |
| `patternpairs`, `possiblefuncstart`, `codeboundary`, `setcontext` | 0 each | Source implementations exist; not entered by this selected file |
| `section`, `after` attributes | 0 each | Java regex and predecessor constraints are not entered by this selected file |

These counts were read from the original XML with PowerShell's XML DOM. They establish selected-file usage, not analyzer entity parity. The CLI must verify the actual language/compiler/input/configuration before applying this profile.

## Proven direct calls

The original [FunctionStartAnalyzer.java](../ghidra-source/Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java) calls `Patterns.getPatternDecisionTree` and `Patterns.hasPatternFiles` from `canAnalyze`, then `Patterns.findPatternFiles`, `Pattern.readPatterns`, and `BulkPatternSearcher` from `initialize`. Its `added` method constructs `MemoryBytePatternSearcher`, whose [original search method](../ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/MemoryBytePatternSearcher.java) directly constructs [ProgramMemorySearcher](../ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ProgramMemorySearcher.java).

The required matching path is therefore:

1. Select the same pattern files in the same module/constraint order.
2. Parse ordered `pattern/data/align/funcstart` elements with the current source-derived parser/action classes.
3. Build the original `BulkPatternSearcher` finite-state machine. This dependency boundary compiled in the root agent's focused build.
4. Search initialized memory by original memory-block order and 4096-byte chunks. Preserve triple-buffer rotation, pre-sequence lookbehind, post-sequence completion, mark-start filtering and range boundaries. Do not match across separate memory blocks.
5. Apply original pre-match/action/post-match callbacks, protect code locations, and schedule disassembly/function creation through the original manager APIs.
6. Revisit the function-constrained security-cookie pattern through `FunctionStartFuncAnalyzer` and its `PreFunctionMatch` property map.

## Existing C++ facilities reviewed

The [existing analyzer source](../../analyzers/function_start_search/src/function_start_search.cppm) contains useful resource bytes and low-level masked-byte concepts, but its parser/selector is coupled to the old `AnalysisContext` and is not a source-equivalent replacement. Concrete differences include accepting `0X`, padding odd-length hex, recursive filename-based selection instead of source constraint decisions, different attribute parsing order, and different pattern-pair expansion. Reusing that algorithm wholesale would hide the very divergence this port is intended to diagnose.

Reuse the existing vcpkg `pugixml` transport and byte-identical resource corpus where the contract matches. The fresh source-derived byte-pattern/action classes stay independent of old analysis algorithms. No duplicate package or broad application resource framework is needed.

## Implemented local path

- [`Patterns.cppm`](dependencies/src/Patterns.cppm) selects one extracted processor module tree (`GHIDRA_INSTALL_DIR` preferred, `GHIDRA_SOURCE_DIR` fallback), loads its actual pattern constraint XML, and resolves selected file decisions using that tree's module order. Install/source copies are not merged because the original decision tree rejects duplicate `patternfile` properties.
- [`ProgramDecisionTree.cppm`](dependencies/src/ProgramDecisionTree.cppm) evaluates actual language wildcard and compiler constraints and preserves nested decision fallback/order. Executable-format constraints are also recognized.
- [`MemoryBytePatternSearcher.cppm`](dependencies/src/MemoryBytePatternSearcher.cppm) searches only initialized/permitted ranges with same-block overlap and bounded chunks using the original bulk matcher, then applies pattern post-rules and ordered actions.
- The dependency CMake registers the primary `analyzers_new.byte_patterns` module and the folder CMake adds the dependency target sources. This expanded graph has not yet been built because build ownership remains with root.

No general `generic.constraint`, Ghidra Application, or ClassSearcher framework was added. JAR resources, processor-resource discovery outside extracted processor module directories, dynamically registered constraint types other than `language`, `compiler`, and `executable_format`, SAX validation/DTD/deprecated modes, Java locale/number formatting, and a complete Java regex engine remain explicitly unsupported. Existing partial files must not be described as a complete framework port.

## Current native limitations

[Dependency port evidence](dependencies/GHIDRA_PORT.md) records actual supported versus pending behavior and exact unhandled resource layouts. Native analyzer compilation and execution remain unverified pending root-owned build/runtime integration. The parser uses a native XML tokenizer and still requires differential token/attribute/mark/action validation; a successful build is insufficient. Existing regex compatibility is literal-only and rejects metacharacters. These limitations cannot satisfy a general all-platform equivalence claim, even though the selected Windows corpus does not enter them.
