# Decompiler Partition Definition Research

## Task Statement
Research only, without editing source or build files, and work strictly in the isolated backend checkout at `the isolated backend worktree`; do not inspect the main checkout. Inspect every current `services/decompiler/src/*.cppm` file and the decompiler CMake source sets. The monolithic interface has been split into 14 partitions, and `cpool.cppm` was removed after its methods were placed in `interface_datatypes.cppm`. Quantify out-of-class member-definition candidates in the 14 interface partitions and remaining implementation units, identify the largest affected owners/classes, and compare each definition's owning `.cppm` with its class declaration's `.cppm`. Recommend small method groups that can still be safely inlined into the same class/module unit, and identify concrete import/SCC dependencies that make other co-location risky or cycle-forming. Do not change source or build files and do not run builds. Create and maintain this English execution report under the isolated checkout's `tasks/` directory, using the actual UTC start timestamp and a descriptive task slug, and include every required report section. This is read-only research apart from this report.

## Execution Timeline
- 2026-09-23 14:21:22 UTC: Started scoped inspection in the isolated backend checkout; verified that `tasks/` exists and created this report before investigation.
- Read the decompiler CMake source sets and inventoried all `services/decompiler/src/*.cppm` paths. Confirmed 14 named interface partitions, 63 private implementation units, six other public module sources, and two frontend module sources.
- Scanned source signatures, imports, and class bodies, then re-ran counts using `git grep --no-index` after discovering that ordinary tracked-file search omits the untracked partition files in this already-dirty checkout.
- Compared candidate owner names to class/struct body locations, inspected high-count owner groups, and traced five concrete reverse-import/SCC hazards and same-partition candidates.
- 2026-09-23 14:31:45 UTC: Finalized and verified this report. No source or build file was changed, and no build was run.

## Implementation Details
- **Scope and checkout state:** All inspection was confined to `the isolated backend worktree`. The checkout already had staged, unstaged, and untracked partition work, including removal of `cpool.cppm`; those existing changes were not altered. The main checkout was not inspected. The only file created or edited for this task is this execution report.
- **CMake inventory:** [`services/decompiler/CMakeLists.txt`](../services/decompiler/CMakeLists.txt) lists 20 engine public module sources (primary module, 14 partitions, and five other module sources), 63 engine private implementation units, a two-source frontend, a separate four-source service module file set, and the CLI module. `cpool.cppm` is absent from the current source sets. Counts below cover the requested 85 `src/*.cppm` files, not the service subdirectory or CLI source.

### Counts

The matcher found **3,957 explicit-return out-of-class member-definition signature candidates** and **288 constructor candidates** across the 85 current `src/*.cppm` files. These are signature-line counts, not claims that all matches should be moved. The CMake implementation set accounts for 3,694 explicit-return signatures plus 264 constructor candidates (3,958 total). The 14 interface partitions contain 153 explicit-return signatures plus 10 constructors (163 total). The remaining six public module files and two frontend files account for 110 explicit-return signatures plus 14 constructors (124 total).

| Interface partition | Explicit-return method candidates | Constructor candidates |
|---|---:|---:|
| [`interface_foundation.cppm`](../services/decompiler/src/interface_foundation.cppm) | 0 | 0 |
| [`interface_serialization.cppm`](../services/decompiler/src/interface_serialization.cppm) | 7 | 0 |
| [`interface_address.cppm`](../services/decompiler/src/interface_address.cppm) | 53 | 3 |
| [`interface_pcode.cppm`](../services/decompiler/src/interface_pcode.cppm) | 37 | 2 |
| [`interface_memory.cppm`](../services/decompiler/src/interface_memory.cppm) | 14 | 2 |
| [`interface_datatypes.cppm`](../services/decompiler/src/interface_datatypes.cppm) | 6 | 1 |
| [`interface_rendering.cppm`](../services/decompiler/src/interface_rendering.cppm) | 1 | 0 |
| [`interface_dataflow.cppm`](../services/decompiler/src/interface_dataflow.cppm) | 10 | 2 |
| [`interface_prototypes.cppm`](../services/decompiler/src/interface_prototypes.cppm) | 5 | 0 |
| [`interface_analysis.cppm`](../services/decompiler/src/interface_analysis.cppm) | 7 | 0 |
| [`interface_blocks.cppm`](../services/decompiler/src/interface_blocks.cppm) | 8 | 0 |
| [`interface_printing.cppm`](../services/decompiler/src/interface_printing.cppm) | 1 | 0 |
| [`interface_runtime.cppm`](../services/decompiler/src/interface_runtime.cppm) | 4 | 0 |
| [`interface_actions.cppm`](../services/decompiler/src/interface_actions.cppm) | 0 | 0 |
| **Total** | **153** | **10** |

**Definition-file versus class-declaration-file alignment:** owner matching against class/struct bodies classified the 3,957 explicit-return signatures as 266 in the same `.cppm` as their class body, 3,690 in a different `.cppm`, and one unresolved. The 288 constructor candidates classified as 19 same-file, 264 different-file, and five unresolved or ambiguous. Thus the matcher-level combined comparison is 285 same-file, 3,954 different-file, and six unresolved/ambiguous. Every one of the 153 explicit-return candidates in the 14 interface partitions maps to a class body in its own partition. “Different file” means a different source unit; most implementation units are still implementation units of the primary `recode.decompiler` named module, not separate named modules.

Largest owners with their declaration/definition placement:

| Owner class | Candidate methods | Declaration `.cppm` | Main definition `.cppm` locations | Placement comparison |
|---|---:|---|---|---|
| `Funcdata` | 182 | [`interface_runtime.cppm:2628`](../services/decompiler/src/interface_runtime.cppm#L2628) | `funcdata.cppm` (45), `funcdata_block.cppm` (28), `funcdata_op.cppm` (50), `funcdata_varnode.cppm` (59) | All four differ from declaration file |
| `PrintC` | 106 | [`interface_printing.cppm:65`](../services/decompiler/src/interface_printing.cppm#L65) | `printc.cppm` (106) | Different file |
| `TypeFactory` | 76 | [`interface_datatypes.cppm:1158`](../services/decompiler/src/interface_datatypes.cppm#L1158) | `type.cppm` (76) | Different file |
| `BlockGraph` | 61 | [`interface_blocks.cppm:550`](../services/decompiler/src/interface_blocks.cppm#L550) | `block.cppm` (60), `block_switch.cppm` (1) | Both differ from declaration file |
| `Architecture` | 54 | [`interface_runtime.cppm:1956`](../services/decompiler/src/interface_runtime.cppm#L1956) | `architecture.cppm` (54) | Different file |
| `Varnode` | 51 | [`interface_dataflow.cppm:1899`](../services/decompiler/src/interface_dataflow.cppm#L1899) | `varnode.cppm` (50), `interface_dataflow.cppm` (1) | Mixed: 50 different, one same |
| `FlowBlock` | 49 | [`interface_blocks.cppm:91`](../services/decompiler/src/interface_blocks.cppm#L91) | `block.cppm` (41), `interface_blocks.cppm` (8) | Mixed: 41 different, eight same |
| `Scope` | 44 | [`interface_dataflow.cppm:3577`](../services/decompiler/src/interface_dataflow.cppm#L3577) | `database.cppm` (44) | Different file |
| `FuncProto` | 43 | [`interface_prototypes.cppm:2312`](../services/decompiler/src/interface_prototypes.cppm#L2312) | `fspec.cppm` (43) | Different file |
| `FuncCallSpecs` | 33 | [`interface_prototypes.cppm:2735`](../services/decompiler/src/interface_prototypes.cppm#L2735) | `fspec.cppm` (33) | Different file |
| `Datatype` | 34 | [`interface_datatypes.cppm:157`](../services/decompiler/src/interface_datatypes.cppm#L157) | `type.cppm` (29), `interface_datatypes.cppm` (5) | Mixed: 29 different, five same |
| `PrintLanguage` | 26 | [`interface_rendering.cppm:2032`](../services/decompiler/src/interface_rendering.cppm#L2032) | `printlanguage.cppm` (26) | Different file |
| `JumpTable` | 25 | [`interface_analysis.cppm:1580`](../services/decompiler/src/interface_analysis.cppm#L1580) | `jumptable.cppm` (25) | Different file |
| `PcodeOp` | 22 | [`interface_dataflow.cppm:1185`](../services/decompiler/src/interface_dataflow.cppm#L1185) | `op.cppm` (22) | Different file |
| `Symbol` | 16 | [`interface_dataflow.cppm:3197`](../services/decompiler/src/interface_dataflow.cppm#L3197) | `database.cppm` (16) | Different file |

By source-unit candidate count in the 63-unit CMake implementation set, the largest units are `ruleaction.cppm` (341), `type.cppm` (244), `fspec.cppm` (220), `block.cppm` (200), `database.cppm` (157), `typeop.cppm` (156), `coreaction.cppm` (130), `jumptable.cppm` (127), `printc.cppm` (109), `double.cppm` (107), and `subflow.cppm` (97). These counts use the explicit-return signature matcher and exclude constructor candidates.

### Safe Inlining Candidates

Small, dependency-local groups that can be considered for in-class bodies in the declaration partition without adding a reverse import include:

- `TypeFactory::setDisplayFormat` is a one-call delegation at [`type.cppm:4187-4191`](../services/decompiler/src/type.cppm#L4187); its declaration is at [`interface_datatypes.cppm:1243-1245`](../services/decompiler/src/interface_datatypes.cppm#L1243). `Datatype` is already defined earlier in that partition, so this does not require importing a later partition.
- `ParameterSymbol::isHiddenReturn` and `ParameterSymbol::isNameUndefined` are one-call delegations at [`fspec.cppm:3056-3065`](../services/decompiler/src/fspec.cppm#L3056), declared at [`interface_prototypes.cppm:2239-2240`](../services/decompiler/src/interface_prototypes.cppm#L2239). `interface_prototypes.cppm` already imports `:dataflow`, where `Symbol` is defined.
- `FuncCallSpecs::getInputBytesConsumed` and `setInputBytesConsumed` only bounds-check/read or grow/update the owned `inputConsume` vector ([`fspec.cppm:5895-5923`](../services/decompiler/src/fspec.cppm#L5895), declarations at [`interface_prototypes.cppm:2864-2865`](../services/decompiler/src/interface_prototypes.cppm#L2864)). These bodies need no complete `Funcdata` type and therefore do not require the runtime partition.
- `PrintC::doEmitWideCharPrefix` returns a constant at [`printc.cppm:1541-1543`](../services/decompiler/src/printc.cppm#L1541); its declaration is [`interface_printing.cppm:176`](../services/decompiler/src/interface_printing.cppm#L176). The method itself needs no runtime-layer type.
- `Symbol::isNameUndefined` is a short string predicate at [`database.cppm:293-299`](../services/decompiler/src/database.cppm#L293), with `Symbol` declared in [`interface_dataflow.cppm:3197`](../services/decompiler/src/interface_dataflow.cppm#L3197). It needs no later partition import.
- `JumpTable::isOverride` is a small pointer check/delegation at [`jumptable.cppm:2544-2549`](../services/decompiler/src/jumptable.cppm#L2544). `JumpModel` is complete earlier in the same analysis partition, so this is local to the existing dependency layer.

Many other trivial helpers are already inline in their owning interface partition. In particular, `AddrSpace`/`Address` accessors and comparisons are in [`interface_address.cppm:269-555`](../services/decompiler/src/interface_address.cppm#L269); `OpBehavior`, `VarnodeData`, `PcodeOpRaw`, `AddrSpaceManager`, and `Translate` helpers are in [`interface_pcode.cppm:185-1526`](../services/decompiler/src/interface_pcode.cppm#L185); and constant-pool behavior is already class-body code in [`interface_datatypes.cppm:1635-1822`](../services/decompiler/src/interface_datatypes.cppm#L1635). These need no file relocation. `cpool.cppm` is not in the CMake source set.

Do not treat the eight `FlowBlock` definitions at [`interface_blocks.cppm:1199-1281`](../services/decompiler/src/interface_blocks.cppm#L1199) as ordinary optimization candidates: several are placeholder bodies (`emit` is empty, `preferComplement` returns false, and split/flow methods return null/defaults). Moving them into class braces would not address the separate implementation placement or establish correct behavior. Likewise, `SymbolEntry::getAllFlags` and `isAddrTied` are in the dataflow partition after the complete `Symbol` class; moving their bodies into the earlier `SymbolEntry` class would require reordering or a complete type at that declaration point.

### Import and SCC Risks

The interface partitions have a layered import order, from `foundation` through `actions`; each later partition imports earlier layers. The primary module re-exports those partitions at [`ghidra_decompiler.cppm:3-16`](../services/decompiler/src/ghidra_decompiler.cppm#L3). Co-location that adds a reverse import can therefore turn the currently acyclic partition graph into an SCC:

- **Datatype/prototype cycle:** `TypeFactory::setPrototype` is declared in [`interface_datatypes.cppm:1245`](../services/decompiler/src/interface_datatypes.cppm#L1245), while `FuncProto` is only forward-declared there at line 1074. Its implementation is in [`type.cppm:4242`](../services/decompiler/src/type.cppm#L4242) and needs the prototype definition. Adding `import :prototypes` to the datatype partition would close a cycle because [`interface_prototypes.cppm:4-11`](../services/decompiler/src/interface_prototypes.cppm#L4) already imports `:datatypes`.
- **Prototype/runtime cycle:** many `FuncCallSpecs` bodies in `fspec.cppm` use complete `Funcdata` (for example [`fspec.cppm:4860`](../services/decompiler/src/fspec.cppm#L4860)); `Funcdata` is only forward-declared in the prototype partition and defined in [`interface_runtime.cppm:2628`](../services/decompiler/src/interface_runtime.cppm#L2628). Importing `:runtime` into prototypes would cycle because runtime imports `:prototypes` at [`interface_runtime.cppm:12`](../services/decompiler/src/interface_runtime.cppm#L12). Keep only data-only accessors such as the input-consumption pair as inline candidates.
- **Printing/runtime cycle:** `PrintC` is declared in [`interface_printing.cppm:65`](../services/decompiler/src/interface_printing.cppm#L65), while implementation methods such as `PrintC::docFunction` use complete `Funcdata` ([`printc.cppm:2720`](../services/decompiler/src/printc.cppm#L2720)). Inlining those bodies into the printing partition would require runtime; runtime already imports printing at [`interface_runtime.cppm:15`](../services/decompiler/src/interface_runtime.cppm#L15).
- **Analysis/runtime cycle:** `JumpTable` is declared in [`interface_analysis.cppm:1580`](../services/decompiler/src/interface_analysis.cppm#L1580); recovery definitions such as [`jumptable.cppm:2348`](../services/decompiler/src/jumptable.cppm#L2348) operate on complete `Funcdata`. Importing runtime into analysis would cycle because runtime imports `:analysis` at [`interface_runtime.cppm:13`](../services/decompiler/src/interface_runtime.cppm#L13).
- **Block-switch/primary-module cycle:** `BlockGraph::newBlockSwitch` is deliberately defined in [`block_switch.cppm:84-101`](../services/decompiler/src/block_switch.cppm#L84), whose separate named module imports `recode.decompiler` at line 5. The primary module re-exports `:blocks` at [`ghidra_decompiler.cppm:13`](../services/decompiler/src/ghidra_decompiler.cppm#L13). If `interface_blocks.cppm` imported the block-switch module to inline the method needing complete `BlockSwitch`, the path `:blocks -> recode.decompiler.block_switch -> recode.decompiler -> :blocks` would form an SCC. The source comment explicitly records the incomplete-type reason for keeping that definition there.

## Problems and Resolutions
- `rg` was not available as a shell command; the first `rg` invocation failed before searching. Used `git grep --no-index` for read-only counting instead.
- A first broad Grep pattern using a negative lookahead failed because its regex engine does not support look-around. Replaced it with an explicit return-type signature pattern and separately counted constructors.
- Initial tracked-only `git grep` omitted untracked interface partitions, producing an undercount (117 method signatures). `git status --short -- services/decompiler/src tasks` exposed the dirty/untracked refactor state. Re-ran all counts with `git grep --no-index` over the current worktree; final counts include staged, unstaged, and untracked `.cppm` files.
- These were search/tooling limitations, not source or build failures. No source changes were made to resolve them.

## Validation
- Read [`services/decompiler/CMakeLists.txt`](../services/decompiler/CMakeLists.txt), all 14 partition import declarations, the primary module re-export list, owner/class declaration ranges, and targeted implementations for the largest owners and SCC examples. Full-path `git grep --no-index` searches covered every current `services/decompiler/src/*.cppm` file, including files not yet tracked.
- Main explicit-return pattern, run as `git grep --no-index -c -E '<pattern>' -- 'services/decompiler/src/*.cppm'`:

  ```regex
  ^[[:space:]]*(inline[[:space:]]+|virtual[[:space:]]+|constexpr[[:space:]]+|static[[:space:]]+)*(const[[:space:]]+)?(void|bool|char|short|int[0-9]*|uint[0-9]*|intb|uintb|intm|uintm|intp|uintp|float|double|long|string|hashword|[A-Z][A-Za-z0-9_]*)([[:space:]]*[*&]+)?[[:space:]]+[A-Za-z_][A-Za-z0-9_]*::[~A-Za-z_][A-Za-z0-9_]*[[:space:]]*\(
  ```

- Constructor pattern, run separately as `git grep --no-index -c -P '<pattern>' -- 'services/decompiler/src/*.cppm'`:

  ```regex
  ^[\t ]*(?:inline\s+)?(?:[A-Za-z_]\w*::)*(?<owner>[A-Z]\w*)::\k<owner>\s*\(
  ```

- Declaration mapping matched class/struct body lines with `^[\t ]*(?:export[\t ]+)?(?:class|struct)[\t ]+([A-Za-z_]\w*)[\t ]*(?:final[\t ]*)?(?:[:{])`, then compared the terminal owner name and definition path. Ambiguous/missing owner-body cases are counted unresolved rather than assumed to align.
- Limitations: the explicit-return expression intentionally captures common one-token return types and a single qualified owner form. It misses or may undercount overloaded operators, destructors, conversion operators, lower-case constructor class names, multi-token/template return types, and signatures whose return type is split onto an earlier line. Constructor matching is limited to uppercase class names. Therefore counts are repeatable candidate lower bounds, not a complete C++ parser result. Owner alignment is source-file based; it does not imply separate named C++ modules.
- Builds run: 0. Tests run: 0. Builds and tests were intentionally skipped per request. CMake was inspected but not configured or executed.
- Read-only check: no source or build file was written. The only task-authored change is this report.

## Performance and Process Reflection
- Wall-clock duration: 10 minutes 23 seconds, from 2026-09-23 14:21:22 UTC to 2026-09-23 14:31:45 UTC.
- Time allocation estimate: about 6 minutes 45 seconds inspecting CMake/source signatures/imports and owner locations; about 1 minute 20 seconds classifying counts/SCCs; about 2 minutes 10 seconds creating/updating this report; about 8 seconds in failed search attempts/recovery. Tool invocations do not expose exact durations, so phase allocations are estimates and sum to the measured wall time.
- Build/test time: 0 minutes; each build command run 0 times and each test command run 0 times by instruction.
- Validation strategy was focused and static: full-path signature/import searches plus targeted reads of declarations and bodies. No broad parser, build, or test was run because that would violate the read-only/no-build scope.
- Tooling/setup loss: `rg` unavailable and the unsupported lookahead each cost an estimated few seconds to replace. The more material undercount came from tracked-only Git search excluding untracked partitions; one status check identified this and the full counts were rerun with `--no-index`. No parallel-agent/worktree conflicts or duplicated implementation work occurred.
- A future run could be faster by starting with `git grep --no-index` in dirty multi-agent checkouts and using a small purpose-built parser (without editing files) for owner mapping; builds would remain unnecessary for a source-placement-only question.

## Final Outcome
- Completed a read-only inventory of all 85 `services/decompiler/src/*.cppm` files and the engine/frontend/service/CLI source sets in the decompiler CMake file. Confirmed 14 interface partitions and 63 private implementation units; `cpool.cppm` is absent and its `ConstantPool` implementation is in `interface_datatypes.cppm`.
- Quantified 163 interface-partition candidates and 3,958 candidates in the 63 CMake private implementation units using explicit-return signatures plus constructor signatures. The largest affected owners and per-file placement are listed above; 3,954 of the 4,245 total matched definitions are in a different `.cppm` than their class body, with six unresolved/ambiguous under the stated mapper.
- Identified small local methods that are good candidates for optional in-class relocation, and five concrete import cycles that make larger owner groups unsafe to move indiscriminately.
- No source or build files were changed; no builds or tests were run. Residual limitation: signature and owner counts are regex-based lower bounds, not AST-derived totals. No follow-up implementation was performed.

## Follow-up: 2026-09-23 Current-State Refresh

**Task statement:** Continue the prior read-only `Audit remaining method placement` research in `the isolated backend worktree` only. Do not inspect the main checkout, edit source/tests/CMake, or run builds. Refresh the documented regex scan over every current `services/decompiler/src/*.cppm`; classify same-file, cross-file, and unresolved member-definition candidates; update CMake private-unit, owner, and cycle counts; and append this dated follow-up while retaining this report's original filename and start timestamp. Record exact patterns and limitations and precise evidence for recommended exceptions. Make no other file changes.

**Scope and observed CMake structure:** Follow-up began at 2026-09-23 17:19:23 UTC. Inspection remained inside the isolated checkout. The current [`services/decompiler/CMakeLists.txt`](../services/decompiler/CMakeLists.txt) has 18 engine public module sources (primary facade, 12 interface partitions, and five other module sources), **26 private implementation units**, and two frontend module sources under `src/`. The separate service module set and CLI source are not part of the requested `src/*.cppm` count. The primary facade [`ghidra_decompiler.cppm`](../services/decompiler/src/ghidra_decompiler.cppm) is 28 physical lines in this checkout and re-exports 12 partitions.

### Refreshed Counts

Scanning the current 46 `src/*.cppm` source-set entries found **3,949 explicit-return member-definition signature candidates** and **288 constructor candidates**, or 4,237 total matcher candidates. Of these, the 12 partitions contain 2,173 explicit-return signatures and 80 constructors; the 26 private implementation units contain 1,666 signatures and 194 constructors; the six other engine-public module files plus two frontend files contain 110 signatures and 14 constructors.

| Current interface partition | Explicit-return signatures | Constructor signatures |
|---|---:|---:|
| [`interface_foundation.cppm`](../services/decompiler/src/interface_foundation.cppm) | 0 | 0 |
| [`interface_serialization.cppm`](../services/decompiler/src/interface_serialization.cppm) | 17 | 1 |
| [`interface_address.cppm`](../services/decompiler/src/interface_address.cppm) | 53 | 3 |
| [`interface_pcode.cppm`](../services/decompiler/src/interface_pcode.cppm) | 213 | 9 |
| [`interface_memory.cppm`](../services/decompiler/src/interface_memory.cppm) | 39 | 6 |
| [`interface_datatypes.cppm`](../services/decompiler/src/interface_datatypes.cppm) | 6 | 1 |
| [`interface_rendering.cppm`](../services/decompiler/src/interface_rendering.cppm) | 1 | 0 |
| [`interface_dataflow.cppm`](../services/decompiler/src/interface_dataflow.cppm) | 74 | 7 |
| [`interface_prototypes.cppm`](../services/decompiler/src/interface_prototypes.cppm) | 5 | 0 |
| [`interface_analysis.cppm`](../services/decompiler/src/interface_analysis.cppm) | 50 | 4 |
| [`interface_runtime.cppm`](../services/decompiler/src/interface_runtime.cppm) | 915 | 26 |
| [`interface_actions.cppm`](../services/decompiler/src/interface_actions.cppm) | 800 | 23 |
| **Total** | **2,173** | **80** |

The owner-to-class-body mapping classifies explicit-return signatures as follows: 2,171 same `.cppm`, two cross-`.cppm`, and none unresolved within the 12 partitions; zero same-file, 1,666 cross-file, and none unresolved in the 26 private units; 108 same-file, one cross-file, and one unresolved in the remaining source units. Overall this is **2,279 same-file, 1,669 cross-file, and one unresolved** explicit-return signature.

For constructors the corresponding totals are 80 same-file / zero cross-file / zero unresolved in interface partitions; zero / 194 / zero in private units; and nine / zero / five in remaining sources. Overall this is **89 same-file, 194 cross-file, and five unresolved** constructors. Combined: **2,368 same-file, 1,863 cross-file, and six unresolved**. All 1,860 candidates in the private CMake implementation set are cross-file relative to their uniquely mapped class body. The two cross-file definitions in interface partitions are `ActionDatabase::buildDefaultGroups` and `ActionDatabase::universalAction`, defined in `interface_actions.cppm` at lines 34383 and 34443 while their class body remains in `interface_runtime.cppm`. The one other cross-file method is `BlockGraph::newBlockSwitch` in the separate `block_switch.cppm` module, while `BlockGraph` is declared in `interface_runtime.cppm`. The unresolved method and five unresolved constructors are frontend candidates whose owner is `Decompiler` or `SleighPcodeProvider` in `decompiler_impl.cppm` (method line 2206; constructor lines 2118, 2126, 2174, 2186, and 2200); this source/body declaration form was not uniquely mapped by the class-body expression.

Largest remaining owners among the 26 CMake private units (explicit-return candidates only):

| Owner | Count | Declaration `.cppm` | Definition `.cppm` |
|---|---:|---|---|
| `TypeFactory` | 75 | `interface_datatypes.cppm` | `type.cppm` |
| `Varnode` | 50 | `interface_dataflow.cppm` | `varnode.cppm` |
| `EmitPrettyPrint` | 49 | `interface_rendering.cppm` | `prettyprint.cppm` |
| `ScopeInternal` | 44 | `interface_dataflow.cppm` | `database.cppm` |
| `Merge` | 44 | `interface_prototypes.cppm` | `merge.cppm` |
| `Scope` | 44 | `interface_dataflow.cppm` | `database.cppm` |
| `FuncProto` | 43 | `interface_prototypes.cppm` | `fspec.cppm` |
| `FuncCallSpecs` | 31 | `interface_prototypes.cppm` | `fspec.cppm` |
| `ParamListStandard` | 31 | `interface_prototypes.cppm` | `fspec.cppm` |
| `EmitMarkup` | 30 | `interface_rendering.cppm` | `prettyprint.cppm` |
| `Datatype` | 29 | `interface_datatypes.cppm` | `type.cppm` |
| `PackedDecode` | 28 | `interface_serialization.cppm` | `marshal.cppm` |
| `JumpBasic` | 27 | `interface_analysis.cppm` | `jumptable.cppm` |
| `PrintLanguage` | 26 | `interface_rendering.cppm` | `printlanguage.cppm` |
| `DynamicHash` | 25 | `interface_dataflow.cppm` | `dynamic.cppm` |
| `TypeStruct` | 24 | `interface_datatypes.cppm` | `type.cppm` |
| `JumpTable` | 24 | `interface_analysis.cppm` | `jumptable.cppm` |
| `XmlDecode` | 24 | `interface_serialization.cppm` | `marshal.cppm` |
| `Database` | 24 | `interface_dataflow.cppm` | `database.cppm` |
| `ScopeLocal` | 23 | `interface_dataflow.cppm` | `varmap.cppm` |
| `PcodeOp` | 22 | `interface_dataflow.cppm` | `op.cppm` |
| `CollapseStructure` | 22 | `interface_actions.cppm` | `blockaction.cppm` |

The busiest remaining private units by explicit-return candidate count are `type.cppm` (243), `fspec.cppm` (216), `typeop.cppm` (156), `database.cppm` (156), `jumptable.cppm` (126), `prettyprint.cppm` (84), `marshal.cppm` (74), `varnode.cppm` (70), `blockaction.cppm` (65), and `modelrules.cppm` (61). The 37-unit reduction from the prior 63 private units is reflected in the current CMake list; counts above are current-worktree scans, not arithmetic projections from the previous report.

### Current Exceptions and Safe Residuals

- **Keep the two switch emitters in the sibling-dependent PrintC unit:** `PrintC` is declared in [`interface_runtime.cppm:3192`](../services/decompiler/src/interface_runtime.cppm#L3192), with `emitSwitchCase` and `emitBlockSwitch` declared at lines 3315 and 3420. Their remaining bodies are [`printc.cppm:29-60`](../services/decompiler/src/printc.cppm#L29) and [`printc.cppm:64-104`](../services/decompiler/src/printc.cppm#L64). They dereference `BlockSwitch` (`getCaseBlock`, `getLabel`, `getNumCaseBlocks`, etc.). `printc.cppm:3` imports `recode.decompiler.block_switch`; that separate named module imports the primary `recode.decompiler` module, while the primary facade re-exports `:runtime`. Adding the sibling import to the runtime partition to inline these two bodies would close `:runtime -> recode.decompiler.block_switch -> recode.decompiler -> :runtime`.
- **The other two remaining `PrintC` methods are not sibling-dependent:** `genericFunctionName` ([`printc.cppm:110-118`](../services/decompiler/src/printc.cppm#L110)) uses only `Address::printRaw`; `genericTypeName` ([`printc.cppm:124-149`](../services/decompiler/src/printc.cppm#L124)) switches on `Datatype::getMetatype()` and size. The runtime partition already imports `:address`, `:datatypes`, and `std`. These are concrete candidates to move alongside their `PrintC` declarations, leaving only the two switch emitters in `printc.cppm`.
- **Keep the switch-structuring body in the blockaction sibling-dependent unit:** [`blockaction.cppm:3`](../services/decompiler/src/blockaction.cppm#L3) imports `recode.decompiler.block_switch`. The corresponding `CollapseStructure::ruleBlockSwitch` declaration is [`interface_actions.cppm:2461`](../services/decompiler/src/interface_actions.cppm#L2461); its body at [`blockaction.cppm:1770-1857`](../services/decompiler/src/blockaction.cppm#L1770) calls `graph.newBlockSwitch(...)` at line 1855. That member is declared at [`interface_runtime.cppm:633`](../services/decompiler/src/interface_runtime.cppm#L633) but is implemented in `block_switch.cppm:88`, where a complete `BlockSwitch` is available. Moving the method/unit into `interface_actions` while retaining this provider dependency would create `:actions -> recode.decompiler.block_switch -> recode.decompiler -> :actions`, because `interface_actions.cppm:14` imports runtime and the primary facade exports actions. The source has no explicit `BlockSwitch` type spelling in this method, so the direct import and `newBlockSwitch` call are the precise evidence; no build was run to test whether that import can be narrowed further.
- **Keep `ActionDatabase::universalAction` in the later actions partition:** its definition is [`interface_actions.cppm:34443`](../services/decompiler/src/interface_actions.cppm#L34443), while the class body is [`interface_runtime.cppm:1612`](../services/decompiler/src/interface_runtime.cppm#L1612). It constructs later-partition types such as `ActionStart` (actions line 3466), `ActionConstbase` (line 3729), and `ActionPrototypeTypes` (line 4205). Moving it backward into runtime would require importing actions and create the reverse `:runtime <-> :actions` cycle; actions already imports runtime at line 14. By contrast, `ActionDatabase::buildDefaultGroups` at actions line 34383 only declares group-name arrays and calls `setGroup`; no later action subtype is used, so that one is a plausible candidate to move beside the runtime declaration without a reverse import.
- **Keep `TypeCode` prototype/architecture bodies in `type.cppm`:** [`TypeCode::setPrototype(TypeFactory*, const FuncProto*)`](../services/decompiler/src/type.cppm#L3354) constructs a `FuncProto` and invokes `proto->copy(*fp)` at lines 3364-3365; `TypeCode::decodePrototype` at [`type.cppm:3561-3574`](../services/decompiler/src/type.cppm#L3561) calls `FuncProto` and `Architecture` methods. The datatype partition only forward-declares `FuncProto` at [`interface_datatypes.cppm:1070`](../services/decompiler/src/interface_datatypes.cppm#L1070); prototypes imports datatypes at [`interface_prototypes.cppm:9`](../services/decompiler/src/interface_prototypes.cppm#L9), and runtime depends on still-later layers. Importing prototypes/runtime into datatypes to inline these actual bodies would form reverse cycles. Distinguish this from `TypeFactory::setPrototype` at `type.cppm:4231`: that wrapper delegates to `TypeCode` and does not itself dereference `FuncProto`, so it is not by itself the cycle evidence.
- **Keep FuncCallSpecs bodies that operate on complete Funcdata out of prototypes:** [`FuncCallSpecs::createPlaceholder`](../services/decompiler/src/fspec.cppm#L4848) invokes `data.opStackLoad` and `data.opInsertInput` at lines 4852-4853. `Funcdata` is forward-declared in the prototype partition; runtime imports prototypes at [`interface_runtime.cppm:12`](../services/decompiler/src/interface_runtime.cppm#L12). Importing runtime into prototypes to inline these bodies would cycle. The remaining private owner count is 31 explicit-return candidates.
- **Keep JumpTable recovery bodies out of analysis:** [`JumpTable::recoverModel`](../services/decompiler/src/jumptable.cppm#L2348) dereferences `Funcdata` at lines 2351-2354. The class is declared in `interface_analysis.cppm`; runtime imports analysis at [`interface_runtime.cppm:13`](../services/decompiler/src/interface_runtime.cppm#L13). Importing runtime into analysis for this body would close the analysis/runtime cycle. `JumpTable` and `JumpBasic` account for 24 and 27 remaining private candidates respectively.
- **A safe small cross-file candidate:** [`Scope::restrictScope`](../services/decompiler/src/database.cppm#L1128) only assigns `fd = f`; it does not dereference `Funcdata`. `Scope` is declared in `interface_dataflow.cppm`, which already has the necessary pointer declaration. This one-body move does not require a runtime import or create the dataflow/runtime cycle.
- **Two more local candidates:** `TypeFactory::setPrototype` at [`type.cppm:4231-4241`](../services/decompiler/src/type.cppm#L4231) passes the incomplete `FuncProto*` to a `TypeCode` method declared in the same datatype partition; unlike `TypeCode::setPrototype`, this wrapper never constructs or dereferences `FuncProto`. It can be considered for co-location in `interface_datatypes.cppm` without importing prototypes. The `PrintC::genericFunctionName` and `genericTypeName` candidates described above similarly use only already-imported `Address`/`Datatype` and standard stream APIs.

The action/rule bodies, `Funcdata`/runtime bodies, block/control-flow bodies, Java/string bodies, low-level p-code/memory/serialization bodies, and already-safe PrintC bodies now live in the 12 public partitions as observed in the scan. This materially reduces cross-file candidates but leaves very large interface units (`interface_runtime.cppm` has 915 signatures; `interface_actions.cppm` has 800), so module-interface size and BMI/build-time impact remain unmeasured because builds are prohibited.

### Follow-up Search and Validation

All searches ran read-only from the isolated checkout with `git grep --no-index` so that untracked and staged worktree files are included. The exact explicit-return signature expression was:

```regex
^[[:space:]]*(inline[[:space:]]+|virtual[[:space:]]+|constexpr[[:space:]]+|static[[:space:]]+)*(const[[:space:]]+)?(void|bool|char|short|int[0-9]*|uint[0-9]*|intb|uintb|intm|uintm|intp|uintp|float|double|long|string|hashword|[A-Z][A-Za-z0-9_]*)([[:space:]]*[*&]+)?[[:space:]]+[A-Za-z_][A-Za-z0-9_]*::[~A-Za-z_][A-Za-z0-9_]*[[:space:]]*\(
```

It was run as `git grep --no-index -c -E '<pattern>' -- 'services/decompiler/src/*.cppm'`. The separate constructor expression was:

```regex
^[\t ]*(?:inline\s+)?(?:[A-Za-z_]\w*::)*(?<owner>[A-Z]\w*)::\k<owner>\s*\(
```

It was run as `git grep --no-index -c -P '<pattern>' -- 'services/decompiler/src/*.cppm'`. Class mapping again used `^[\t ]*(?:export[\t ]+)?(?:class|struct)[\t ]+([A-Za-z_]\w*)[\t ]*(?:final[\t ]*)?(?:[:{])`, terminal owner-name matching, and definition/declaration source paths. The partition import scan used `^\s*import\s+:[A-Za-z_][A-Za-z0-9_]*\s*;`; module-sibling cases were also inspected with direct import/call-site searches.

Limitations remain those of the initial scan: this is a regex lower bound, not an AST parse. It omits overload operators, destructors, conversion operators, many template/multi-token return types, and signatures whose return type is on a preceding line. The constructor pattern only recognizes uppercase class names. Owner mapping uses the terminal class name and the scanned class/struct-body expression; the one method and five frontend constructors above are unresolved instead of guessed. Same-file/cross-file counts compare physical `.cppm` paths, not whether the C++ named module is the same.

- CMake/source inventory and current interface imports were read; current source counts cover 46 `src/*.cppm` entries. No main-checkout paths were inspected.
- Builds run: 0. Tests run: 0. Source, tests, and CMake edits: 0. This report is the only file edited in the follow-up.
- Tooling issue: one report read used an offset beyond the historical report length and returned an out-of-range error; it was immediately corrected by reading the actual tail. No search or source validation failure occurred. Tool-call durations are not exposed, so individual search times are not exact.

### Follow-up Process and Outcome

- Follow-up wall time: 8 minutes 37 seconds from the user-message start at 2026-09-23 17:19:23 UTC to 2026-09-23 17:28:00 UTC. Investigation/accounting took an estimated 6 minutes 35 seconds, report updates about 1 minute 57 seconds, and the offset retry under five seconds. Tool calls do not expose exact per-command duration. No build/test waiting occurred.
- Validation was focused on current CMake sets, whole-path regex counts, module imports, top owner groups, and targeted SCC body evidence. No build or test command was run, as requested. No parallel-agent or worktree conflict was introduced by this follow-up.
- This appendix supersedes the historical 14-partition/63-private-unit counts above for current-state decisions; those earlier values and the original report filename/start timestamp are retained as the prior scan record. Current residual risk is concentrated in 26 private units (1,860 matcher candidates), three import-boundary families (datatype/prototype/runtime, prototype/runtime, analysis/runtime), the separate block-switch named module, and unresolved frontend owner mapping. No source/test/build/CMake changes were made.

## Final Follow-up: 2026-09-23 Ownership-Complete Refresh

**Task statement:** Continue this same read-only audit in `the isolated backend worktree` only. Do not inspect the main checkout; do not edit source, tests, or CMake; do not run builds or tests. Re-scan every current `services/decompiler/src/*.cppm` and CMake source set with the documented patterns; verify owner/source alignment and six unresolved frontend candidates; identify current cycle-constrained exceptions and residual safe members; record final counts and validation still needed. Preserve this report's filename and initial task timestamp. No new report is required.

**Scope and source-set snapshot:** Follow-up started at 2026-09-23 17:54:19 UTC. The current [`services/decompiler/CMakeLists.txt`](../services/decompiler/CMakeLists.txt) lists 18 engine public module sources (primary plus 12 partitions and five sibling modules), **26 private implementation units**, and two frontend sources: 46 `src/*.cppm` entries in all. Four service module files and the CLI are separate CMake source entries outside the requested `src/*.cppm` scan. The primary facade [`ghidra_decompiler.cppm`](../services/decompiler/src/ghidra_decompiler.cppm) continues to re-export the 12 partitions. Broad signature/constructor counts used `git grep --no-index` so staged and untracked files in the isolated worktree were included; targeted reads and test-content searches stayed in the same checkout.

### Final Counts and Placement

The documented expressions match **3,944 explicit-return out-of-class member-definition signature candidates** and **288 constructor candidates**, for **4,232 total matcher candidates** across the current source set. Breakdown:

| Source-set group | Explicit-return signatures | Constructors | Total |
|---|---:|---:|---:|
| 12 interface partitions | 2,172 | 80 | 2,252 |
| 26 private implementation units | 1,662 | 194 | 1,856 |
| Six other engine-public modules plus two frontend files | 110 | 14 | 124 |
| **All current `src/*.cppm`** | **3,944** | **288** | **4,232** |

Current partition counts (constructors are shown separately because the method expression does not match constructor syntax):

| Interface partition | Method signatures | Constructors |
|---|---:|---:|
| [`interface_foundation.cppm`](../services/decompiler/src/interface_foundation.cppm) | 0 | 0 |
| [`interface_serialization.cppm`](../services/decompiler/src/interface_serialization.cppm) | 17 | 1 |
| [`interface_address.cppm`](../services/decompiler/src/interface_address.cppm) | 53 | 3 |
| [`interface_pcode.cppm`](../services/decompiler/src/interface_pcode.cppm) | 213 | 9 |
| [`interface_memory.cppm`](../services/decompiler/src/interface_memory.cppm) | 39 | 6 |
| [`interface_datatypes.cppm`](../services/decompiler/src/interface_datatypes.cppm) | 6 | 1 |
| [`interface_rendering.cppm`](../services/decompiler/src/interface_rendering.cppm) | 1 | 0 |
| [`interface_dataflow.cppm`](../services/decompiler/src/interface_dataflow.cppm) | 74 | 7 |
| [`interface_prototypes.cppm`](../services/decompiler/src/interface_prototypes.cppm) | 5 | 0 |
| [`interface_analysis.cppm`](../services/decompiler/src/interface_analysis.cppm) | 50 | 4 |
| [`interface_runtime.cppm`](../services/decompiler/src/interface_runtime.cppm) | 915 | 26 |
| [`interface_actions.cppm`](../services/decompiler/src/interface_actions.cppm) | 799 | 23 |
| **Total** | **2,172** | **80** |

For explicit-return signatures, owner/class-body comparison gives **2,279 same-file, 1,664 cross-file, and one unresolved**. Partition details are 2,171 same-file and one cross-file; the single partition cross-file definition is `ActionDatabase::universalAction`, whose declaration is in `interface_runtime.cppm` and definition is in the later `interface_actions.cppm`. The 26 private units have zero same-file and 1,662 cross-file candidates. The other sources have 108 same-file, one cross-file (`BlockGraph::newBlockSwitch` in `block_switch.cppm`), and one unresolved.

For constructors, owner/body comparison gives **89 same-file, 194 cross-file, and five unresolved**: the 12 partitions have 80 same-file; the private units have 194 cross-file; the remaining sources have nine same-file and five unresolved. Combined placement is **2,368 same-file, 1,858 cross-file, and six unresolved**. Those six remain the frontend `Decompiler` method at `decompiler_impl.cppm:2206`, three `Decompiler` constructors at lines 2174, 2186, and 2200, and two `SleighPcodeProvider` constructors at lines 2118 and 2126. The mapper still cannot match these owner names to a unique class/struct body using the documented body-line expression; they are reported unresolved, not guessed.

The private implementation units' largest remaining owners are:

| Owner | Method candidates | Declaration `.cppm` | Definition `.cppm` |
|---|---:|---|---|
| `TypeFactory` | 74 | `interface_datatypes.cppm` | `type.cppm` |
| `Varnode` | 50 | `interface_dataflow.cppm` | `varnode.cppm` |
| `EmitPrettyPrint` | 49 | `interface_rendering.cppm` | `prettyprint.cppm` |
| `ScopeInternal` | 44 | `interface_dataflow.cppm` | `database.cppm` |
| `Merge` | 44 | `interface_prototypes.cppm` | `merge.cppm` |
| `FuncProto` | 43 | `interface_prototypes.cppm` | `fspec.cppm` |
| `Scope` | 43 | `interface_dataflow.cppm` | `database.cppm` |
| `ParamListStandard` | 31 | `interface_prototypes.cppm` | `fspec.cppm` |
| `FuncCallSpecs` | 31 | `interface_prototypes.cppm` | `fspec.cppm` |
| `EmitMarkup` | 30 | `interface_rendering.cppm` | `prettyprint.cppm` |
| `Datatype` | 29 | `interface_datatypes.cppm` | `type.cppm` |
| `PackedDecode` | 28 | `interface_serialization.cppm` | `marshal.cppm` |
| `JumpBasic` | 27 | `interface_analysis.cppm` | `jumptable.cppm` |
| `PrintLanguage` | 26 | `interface_rendering.cppm` | `printlanguage.cppm` |
| `DynamicHash` | 25 | `interface_dataflow.cppm` | `dynamic.cppm` |
| `TypeStruct` | 24 | `interface_datatypes.cppm` | `type.cppm` |
| `JumpTable` | 24 | `interface_analysis.cppm` | `jumptable.cppm` |
| `XmlDecode` | 24 | `interface_serialization.cppm` | `marshal.cppm` |
| `Database` | 24 | `interface_dataflow.cppm` | `database.cppm` |
| `ScopeLocal` | 23 | `interface_dataflow.cppm` | `varmap.cppm` |
| `PcodeOp` | 22 | `interface_dataflow.cppm` | `op.cppm` |
| `CollapseStructure` | 22 | `interface_actions.cppm` | `blockaction.cppm` |
| `ValueSetSolver` | 16 | `interface_analysis.cppm` | `rangeutil.cppm` |

Largest private source units by signature count remain `type.cppm` (243), `fspec.cppm` (216), `typeop.cppm` (156), `database.cppm` (156), `jumptable.cppm` (126), `prettyprint.cppm` (84), `marshal.cppm` (74), `varnode.cppm` (70), `blockaction.cppm` (65), and `modelrules.cppm` (61). These are explicit-return signatures only; constructor counts are excluded.

### Residual Cycles and Exceptions

- **BlockSwitch sibling cycle:** Only the two `PrintC` methods `emitSwitchCase` and `emitBlockSwitch` remain in `printc.cppm` among the four prior PrintC methods; the generic-name methods are now in-class in `interface_runtime.cppm` (the source scan shows them at lines 3404 and 3412). The two remaining bodies still dereference `BlockSwitch`; `printc.cppm:3` imports the sibling module. That module defines `BlockSwitch` and imports primary `recode.decompiler` (`block_switch.cppm:3, 8, 88`), while the primary exports runtime. Importing the sibling into runtime would create `:runtime -> recode.decompiler.block_switch -> recode.decompiler -> :runtime`.
- **Block-action sibling dependency:** `blockaction.cppm:3` imports `recode.decompiler.block_switch`. `CollapseStructure::ruleBlockSwitch` at `blockaction.cppm:1770-1857` calls `graph.newBlockSwitch` at line 1855; its declaration is `interface_runtime.cppm:633` and its implementation is `block_switch.cppm:88`, where the complete `BlockSwitch` is constructed. Moving this body into `interface_actions` while retaining that provider edge would create `:actions -> recode.decompiler.block_switch -> recode.decompiler -> :actions`. The regex finds 65 explicit-return candidates in `blockaction.cppm`, but only this call site establishes the direct sibling relationship; it is not evidence that every other body in the unit is individually cycle-blocked.
- **Datatype/prototype/runtime boundary:** `TypeCode::setPrototype(TypeFactory*, const FuncProto*)` (`type.cppm:3354`) allocates/copies `FuncProto`; `TypeCode::decodePrototype` (`type.cppm:3561`) also uses `FuncProto` and `Architecture`. `interface_datatypes.cppm:1070` only forward-declares `FuncProto`; `interface_prototypes.cppm:9` imports datatypes. Importing prototypes into datatypes would cycle. The runtime layer is later still. The earlier `TypeFactory::setPrototype` wrapper is now in-class; it is not the body that forces this dependency.
- **Prototype/runtime boundary:** `FuncCallSpecs::createPlaceholder` in `fspec.cppm:4848-4856` calls `Funcdata::opStackLoad` and `opInsertInput`; importing runtime into prototypes would cycle because runtime imports prototypes at line 12. `FuncCallSpecs` still has 31 explicit-return candidates in the private unit.
- **Analysis/runtime boundary:** `JumpTable::recoverModel` in `jumptable.cppm:2348-2378` calls through `Funcdata`; importing runtime into analysis would cycle because runtime imports analysis at line 13. `JumpTable` has 24 remaining candidates.
- **Runtime/actions direction:** `ActionDatabase::universalAction` remains the sole cross-partition member definition. It is defined in actions (line 34384) and instantiates action subclasses declared later in that partition, so moving it back into runtime would require the reverse `:runtime -> :actions` edge; actions already imports runtime. `buildDefaultGroups` is now in-class as reported.
- **ValueSetSolver is cycle-constrained:** after the scan, the coordinator inspected the current solver bodies and found complete `FlowBlock` uses in `ValueSetSolver::applyConstraints` (`rangeutil.cppm:177-253`) and `generateConstraints` (`rangeutil.cppm:325-383`), including `FlowBlock::getIn` traversal. The complete block hierarchy is owned by `interface_runtime.cppm`, which imports `:analysis` at line 13. Importing runtime into analysis would therefore create the reverse `:analysis <-> :runtime` cycle. The CircleRange, ValueSet, ValueSetRead, and Widener bodies were moved into `interface_analysis.cppm`; the remaining 16 solver methods stay private for this concrete dependency reason.
- **No additional small safe members identified:** the cited 13 in-class moves are absent from the out-of-class signature matcher as expected. The 10 CPool methods reported as in-class likewise do not appear as qualified out-of-class signatures; the `ConstantPool`/`ConstantPoolInternal` class bodies are at `interface_datatypes.cppm:1646-1824`. The two PrintC switch emitters, the block-action switch path, prototype/runtime and analysis/runtime algorithms, and the datatype/prototype bodies are the concrete exceptions above.

### Test Coverage Still Needed

The user reports `build.bat decompiler` passed 7/7 tests. This follow-up did not independently verify that result and did not execute builds/tests. The current CMake registers six test executables in [`tests/CMakeLists.txt`](../services/decompiler/tests/CMakeLists.txt) plus `decompiler_cli_help` in the parent CMake, consistent with seven CTest entries.

- Direct coverage is present for the in-class `ConstantPool` path: `native_type_tests.cppm:695` has `NativeType.ConstantPoolXmlRoundTrip`. The registered CircleRange test exercises range operations in `native_circlerange_tests.cppm`; its introductory comment at lines 12-14 still attributes CircleRange implementation to `rangeutil.cppm`, although ownership is now `interface_analysis.cppm`.
- No direct `ValueSetSolver` test reference was found in the test sources. Add focused tests for constraint generation, partition/SCC construction, and widening/solve behavior; the CircleRange vectors alone do not validate the solver that remains in `rangeutil.cppm`.
- No direct `BlockSwitch`, `CollapseStructure::ruleBlockSwitch`, or PrintC switch-emitter reference was found in the test sources. Add a behavior test covering case labels/default handling and a CFG that triggers switch structuring, including the special infinite-loop/switch exit case described near `blockaction.cppm:1701-1703`.
- No direct `TypeCode` test reference was found in `native_type_tests.cppm` or the test-source identifier scan. Although `native_funcproto_tests.cppm` is registered separately, direct coverage of `TypeCode`'s allocate/copy/decode path was not established. Add a TypeCode prototype round-trip/flag test to exercise the remaining type-cycle exception.
- `ActionDatabase::universalAction` has no direct named assertion found in the test sources. The integration suite may exercise it indirectly; a focused group-membership/registration assertion would make this dependency-sensitive placement regression observable.
- The user-reported focused 7/7 result does not replace the broader `build.bat all` integration check. That full integration validation remains outstanding and was intentionally not run under this read-only instruction.

### Final Scan Commands and Limitations

The final scan repeated the report's exact explicit-return expression with `git grep --no-index -c -E '<pattern>' -- 'services/decompiler/src/*.cppm'`:

```regex
^[[:space:]]*(inline[[:space:]]+|virtual[[:space:]]+|constexpr[[:space:]]+|static[[:space:]]+)*(const[[:space:]]+)?(void|bool|char|short|int[0-9]*|uint[0-9]*|intb|uintb|intm|uintm|intp|uintp|float|double|long|string|hashword|[A-Z][A-Za-z0-9_]*)([[:space:]]*[*&]+)?[[:space:]]+[A-Za-z_][A-Za-z0-9_]*::[~A-Za-z_][A-Za-z0-9_]*[[:space:]]*\(
```

Constructor counts repeated `git grep --no-index -c -P '<pattern>' -- 'services/decompiler/src/*.cppm'` with:

```regex
^[\t ]*(?:inline\s+)?(?:[A-Za-z_]\w*::)*(?<owner>[A-Z]\w*)::\k<owner>\s*\(
```

Owner-body matching repeated `^[\t ]*(?:export[\t ]+)?(?:class|struct)[\t ]+([A-Za-z_]\w*)[\t ]*(?:final[\t ]*)?(?:[:{])` and compared the terminal owner with the unique class/struct body path. Import inspection used `^\s*import\s+:[A-Za-z_][A-Za-z0-9_]*\s*;` plus direct searches for the separate `recode.decompiler.block_switch` import and its call sites. Counts remain regex lower bounds: operators, destructors/conversions, many template or multi-token return types, prior-line return types, and lowercase constructor names are omitted. Six frontend owner/body matches remain unresolved rather than inferred. Physical `.cppm` alignment is not the same as named-module identity.

No source, test, or CMake file was edited; the existing report is the only file changed. No build/test was run by this agent. The reported focused 7/7 result is user-supplied evidence. No parallel worktree or integration conflict was introduced.

### Follow-up Reflection and Outcome

- Follow-up started 2026-09-23 17:54:19 UTC and completed 2026-09-23 17:58:46 UTC. Investigation was limited to CMake/source/test text scans and targeted reads. No build/test waiting occurred.
- Current count is 4,232 matcher candidates, with 2,368 same-file, 1,858 cross-file, and six unresolved. The 26 private units account for 1,856 candidates; the remaining cross-file pressure is concentrated in the `block_switch` sibling boundary, `TypeCode`/`FuncProto`, `FuncCallSpecs`/`Funcdata`, and `JumpTable`/`Funcdata` dependencies. `ValueSetSolver` is a large private implementation unit but not a demonstrated import SCC.
- This final appendix supersedes the prior current-state scan for counts and owner placement. The original task-start timestamp and report filename remain unchanged. Full `build.bat all` and direct tests for solver, TypeCode prototype copying, switch printing/structuring, and universal action registration remain separate validation items; none were run here.
- Final follow-up wall time: 4 minutes 27 seconds, from 2026-09-23 17:54:19 UTC to 2026-09-23 17:58:46 UTC. Estimated investigation/counting time was 3 minutes 20 seconds, report updates about 1 minute 2 seconds, and the report-patch retry about five seconds; per-command durations are not exposed. Builds/tests ran zero times.

### Coordinator Verification Addendum

- After the audit, the parent inlined the remaining cycle-free candidates: `ActionDatabase::buildDefaultGroups`, `Scope::restrictScope`, `TypeFactory::setPrototype`, and `PrintC::genericFunctionName`/`genericTypeName`. Thus five explicit-return candidates from the scan are now class-body definitions: the updated lower-bound inventory is 3,939 explicit-return signatures plus 288 constructors (4,227 combined), with 2,368 same-file, 1,853 cross-file, and six unresolved matches. No further signature search was run in this addendum; this adjustment is from those five verified source edits.
- The parent independently validated `build.bat decompiler` (7/7) and `build.bat all` (56/56; 280.428 seconds, CTest 207.31 seconds). The direct-test gaps above remain: no dedicated ValueSetSolver, TypeCode prototype-copy, switch-emitter/structuring, or universal-action-registration test was added; the full integration suite passed.
- One initial report patch failed to match a long context hunk after the appended section changed surrounding text. Retried with the exact current line; no file other than this report was touched. No scan, build, or test command failed.
