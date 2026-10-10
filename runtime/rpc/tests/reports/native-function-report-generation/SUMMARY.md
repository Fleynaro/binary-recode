# Native function report generation

## Input and analysis

- Executable: `services/analyzers/tests/data/test_analyzers_integration.exe`
- Architecture: `x86-64`
- Image base: `0x140001000`
- Image end: `0x140017AC0`
- Backend version: `recode-cpp23/1.0`
- Analysis status: `completed`
- Local functions in project: `340`
- Reports generated: `10`
- Function order: entry address ascending
- Explicit per-analyzer settings: none; analyzer catalog defaults apply
- `pdb-msdia` was omitted because it requires machine-registered DIA COM and has dedicated tests.

## Selected analyzers

- `aggressive-instruction-finder` - Aggressive Instruction Finder
  - `minimumFunctions` default: `20`
- `apply-data-archives` - Apply Data Archives
  - `archivePaths` default: `""`
  - `applySourceLanguageArchives` default: `true`
- `ascii-strings` - ASCII Strings
  - `minimumLength` default: `5`
  - `alignment` default: `"1"`
  - `requireNullTermination` default: `true`
  - `searchAccessibleMemory` default: `true`
  - `allowMiddleReferences` default: `true`
  - `allowExistingSubstrings` default: `true`
  - `endAlignment` default: `4`
  - `forceModelReload` default: `false`
  - `modelFile` default: `"StringModel.sng"`
  - `createOneTime` default: `true`
- `call-convention-id` - Call Convention ID
  - `decompilerTimeoutMs` default: `30000`
- `call-fixup-installer` - Call-Fixup Installer
- `constant-propagation` - Constant Propagation
- `condense-filler-bytes` - Condense Filler Bytes
  - `minimumLength` default: `1`
  - `autoDetect` default: `true`
  - `fillerByte` default: `0`
- `create-address-tables` - Create Address Tables
  - `minimumEntries` default: `2`
  - `alignment` default: `4`
  - `autoLabel` default: `false`
  - `relocationGuide` default: `true`
  - `pointerAlignment` default: `1`
  - `minimumPointerAddress` default: `4132`
  - `maximumDistance` default: `16777215`
  - `allowOffcuts` default: `false`
- `data-reference` - Data Reference
- `decompiler-parameter-id` - Decompiler Parameter ID
  - `decompilerTimeoutMs` default: `30000`
- `decompiler-switch-analysis` - Decompiler Switch Analysis
  - `decompilerTimeoutMs` default: `30000`
- `demangler-microsoft` - Microsoft Demangler
  - `applyFunctionSignatures` default: `true`
  - `applyNamespaces` default: `true`
- `disassemble-entry-points` - Disassemble Entry Points
  - `respectExecuteFlag` default: `true`
  - `maximumInstructions` default: `100000`
- `embedded-media` - Embedded Media
- `external-entry-references` - External Entry References
- `function-id` - Function ID
  - `databasePaths` default: `""`
  - `minimumInstructions` default: `10`
  - `maximumMatches` default: `3`
- `function-start-search` - Function Start Search
  - `afterCode` default: `false`
  - `afterData` default: `false`
  - `patternRoot` default: `""`
- `non-returning-functions` - Non-Returning Functions
  - `knownFunctions` default: `true`
  - `discoveredFunctions` default: `true`
  - `callSiteThreshold` default: `3`
  - `noReturnNamesFile` default: `""`
- `pdb-universal` - PDB Universal
  - `pdbPath` default: `""`
  - `functionRvas` default: `""`
- `reference` - Reference
- `scalar-operand-references` - Scalar Operand References
- `shared-return-calls` - Shared Return Calls
  - `contiguousOnly` default: `true`
  - `allowConditionalJumps` default: `false`
- `stack` - Stack
  - `createParameters` default: `false`
- `subroutine-references` - Subroutine References
- `variadic-function-signature-override` - Variadic Function Signature Override
- `windows-pe-x86-propagate-external-parameters` - Windows PE x86 External Parameters
- `windows-resource-reference` - Windows Resource Reference
- `x86-constant-reference` - x86 Constant Reference

## Generated functions

| # | Name | Entry address | Original instructions | P-code operations | Report |
| ---: | --- | --- | ---: | ---: | --- |
| 1 | `filler_engine_a` | `0x140001000` | 4 | 16 | [`FUN_140001000.md`](FUN_140001000.md) |
| 2 | `filler_engine_b` | `0x140001020` | 4 | 16 | [`FUN_140001020.md`](FUN_140001020.md) |
| 3 | `filler_engine_c` | `0x140001040` | 4 | 16 | [`FUN_140001040.md`](FUN_140001040.md) |
| 4 | `filler_engine_d` | `0x140001060` | 4 | 16 | [`FUN_140001060.md`](FUN_140001060.md) |
| 5 | `add` | `0x140001070` | 4 | 10 | [`FUN_140001070.md`](FUN_140001070.md) |
| 6 | `scale` | `0x140001090` | 4 | 10 | [`FUN_140001090.md`](FUN_140001090.md) |
| 7 | `combine` | `0x1400010B0` | 3 | 16 | [`FUN_1400010B0.md`](FUN_1400010B0.md) |
| 8 | `combine` | `0x1400010C0` | 4 | 6 | [`FUN_1400010C0.md`](FUN_1400010C0.md) |
| 9 | `callback_add` | `0x1400010E0` | 2 | 6 | [`FUN_1400010E0.md`](FUN_1400010E0.md) |
| 10 | `callback_rotate` | `0x1400010F0` | 3 | 29 | [`FUN_1400010F0.md`](FUN_1400010F0.md) |

- Original instructions across these reports: `36`
- P-code operations across these reports: `141`
- Call-relationship links to functions outside this ten-report sample are marked as not included.
- Native call rows include resolved local direct calls; unresolved indirect calls are omitted.
- The function Markdown is generated by the native backend and is intended for direct comparison with the corresponding PyGhidra oracle files.
