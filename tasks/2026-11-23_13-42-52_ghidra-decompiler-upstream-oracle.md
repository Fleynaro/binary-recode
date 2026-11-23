# Ghidra Native Decompiler Upstream Oracle Investigation

## Task Statement

Read-only, planning-only investigation of how Ghidra's Java core actually uses its native decompiler. Identify the upstream revision where possible and provide stable repository-relative source paths, line ranges, and entry points. Trace `DecompInterface`, registration, `DecompileCallback`, and the command/protocol path. Establish protocol/query contracts for instruction p-code, bytes/availability and valid zero bytes, mapped symbols/data and scope, type IDs/names, functions/prototypes, external references/thunks, comments/strings/constant pool/injections/registers/userops/tracked context, cache/reset/cancellation/options, address spaces/overlays, and results/high p-code. Distinguish eagerly serialized data from on-demand callbacks; map core Java consumers to authorities; note nuances, missing results, and actionable upstream oracle comparison controls. Return a compact citeable table and priority pitfalls. Do not design the local architecture, modify code or the service plan, build, use UI, or perform exploit work. The assigned worktree is the current worktree; the inspected Ghidra checkout is located through `GHIDRA_SOURCE_DIR`. Post material findings to the parent early when decisions depend on them.

## Execution Timeline

- 2026-11-23 13:42:52Z — Began source-only investigation and created this report before research.
- 2026-11-23 — Identified checkout revision; traced Java lifecycle, duplex pipe protocol, callback implementations, native-side pull/caches, result decoding, and representative consumers. Sent high-value contract findings to the parent during investigation.
- 2026-11-23 — Consolidated the citation table and priority oracle pitfalls; no implementation or plan files changed.

## Implementation Details

- Read-only source checkout reports `Ghidra_12.1.3_build-1148-g2b2c3797a2-dirty`, `HEAD 2b2c3797a2ce265edfe93b01cd313edd28983d75`. The overall checkout is marked dirty; the parent confirmed `git status --short` is empty for the inspected Decompiler, Processors, and SoftwareModeling paths and tracked changes are outside those inspected paths. Citations reflect the audited files at that revision. GitHub/source citations can pin this commit.
- Main lifecycle/protocol files: `Ghidra/Features/Decompiler/src/main/java/ghidra/app/decompiler/DecompInterface.java`; `DecompileProcess.java`; `DecompileCallback.java`; `DecompileResults.java`; native counterparts `Ghidra/Features/Decompiler/src/decompile/cpp/ghidra_process.cc`, `ghidra_arch.cc`, `ghidra_translate.cc`, plus focused native adapters below.
- Findings and stable source anchors:

| Contract / behavior | Java authority and anchor | Native/query counterpart and anchor | Ground-truth nuance |
|---|---|---|---|
| Register/open, then decompile | `DecompInterface.java:258-348,373-416,769-833`; `DecompileProcess.java:478-507` | `ghidra_process.cc:156-204,277-328`; `ghidra_arch.cc:260-273` | Registration eagerly sends processor/compiler spec XML, translator/address-space XML and core types, then options/actions. `decompileAt` sends only the entry address. Program memory, instructions, listing, symbols and comments are not bulk-uploaded. The process can callback even during `registerProgram` (`DecompileProcess.java:484-500`). |
| Actual wire/protocol | `DecompileProcess.java:54-64,230-264,318-463,545-609` | `ghidra_process.cc:107-153,457-499`; `ghidra_arch.hh:61-80` | Binary pipe uses four-byte burst markers (`command 2/3`, command response `6/7`, query `4/5`, response `8/9`, string `14/15`, exception `10/11`, bytes `12/13`). During a command response, Java services native-initiated callbacks, so this is duplex request/response, not a single XML request followed by a result. Query payloads are packed XML-like encoding. |
| Instruction bytes and available-vs-zero | `DecompileCallback.java:145-183`; transport `DecompileProcess.java:881-899` | `loadimage_ghidra.cc:20-41`; `ghidra_arch.cc:717-760` | Java obtains exactly requested bytes from `Program.getMemory`; unavailable/invalid/register/no-address yields null, encoded as no byte frame. Native interprets absent frame as `DataUnavailError`. An all-zero mapped range is a real byte frame and must not be treated as unavailable/false. Do not infer zero-fill for holes. |
| Per-instruction p-code and missing code | `DecompileCallback.java:207-244,258-276,362-421` | `ghidra_translate.cc:120-155`; `ghidra_arch.cc:534-552` | Callback reads `Listing.getInstructionAt`, otherwise pseudo-disassembles a bounded 64-byte block using base context at the current function entry; conflicts/zero-byte runs/external blocks can fail. P-code comes from instruction prototype plus context and overrides. `<unimpl offset>` is distinct from absent/failed p-code; native turns no p-code into bad data, unimplemented op into `UnimplError`. |
| Mapped code/data/scope and holes | `DecompileCallback.java:642-675,877-935,970-1003,1063-1112` | `database_ghidra.cc:64-94,101-173,176-210,234-306` | Lookup order is external pointer reference, containing function, register (defer to register query), containing data, then global primary label; else hole. A mapped function is returned at entry or a small (max 8-byte) entry offcut; interior/offcut/out-of-body queries may return holes with read-only/volatile metadata. Default untyped dynamic data may deliberately become a hole. Native scope only queries marked discovery spaces and negative-caches hole extents; it does not ask Java for every address. |
| Function models/prototypes/local symbols | `DecompileCallback.java:651-660,892-935`; `HighFunction.java:147-162,247-294,429-480`; `PcodeDataTypeManager.java:1116-1182` | `database_ghidra.cc:291-306`; `ghidra_process.cc:286-328` | Function descriptions are on-demand mapped-symbol answers built from `Function`, locals, prototype, calling convention/extrapop and overrides. Decompile output eagerly returns the analyzed function model (`fd->encode`: prototype, local DB, AST/high-variable list, jump tables/overrides as selected). `DecompileResults` decodes that to `HighFunction`; no separate instruction-by-instruction “high p-code” RPC is the result contract. |
| External references and thunks | `DecompileCallback.java:683-729,1005-1022,1052-1060`; `HighFunctionSymbol.java:27-79` | `database_ghidra.cc:275-353` | External pointer references are recognized only from defined pointer data's primary reference. `getExternalRef` resolves a destination function if present; otherwise emits a shell external symbol (not a fabricated real address); comments explicitly state no bytes/code-unit lookup occurs at the synthetic anchor. Thunk namespace may inherit target namespace only when thunk is globally scoped; GUI navigation can separately follow thunks (`DecompilerController.java:324-330`). |
| Types and IDs/names | `PcodeDataTypeManager.java:173-205,213-248,1116-1182,1274-1292`; `DecompileCallback.java:732-747` | `typegrp_ghidra.cc:20-36`; `ghidra_arch.cc:669-690` | Core/builtin types are registered up front; non-core descriptions are pulled by native on cache miss. Query contains type name and ID. Positive program datatype IDs resolve by ID only in `findBaseType`; name fallback is not performed when a positive ID is stale. ID 0/name queries follow different built-in/non-DB paths. Preserve both name and identity; do not replace ID with name-only matching. |
| Comments | `DecompileCallback.java:185-205,548-640`; `DecompileProcess.java:858-867` | `comment_ghidra.cc:20-49,70-81`; `ghidra_arch.cc:692-715` | Native requests comments for a function only when enabled printer flags require them, then Java returns selected EOL/PRE/POST/PLATE comments over the function body (header plate comment handled separately). The cache is per native architecture and explicitly cleared between functions (`comment_ghidra.hh:26-40`; `FlushNative` below). |
| Strings | `DecompileCallback.java:1114-1206`; `DecompileProcess.java:901-930` | `string_ghidra.cc:20-50`; `ghidra_arch.cc:762-816` | Java recognizes existing string data (including byte offcuts) or decodes memory with requested character type; unknown type coerces to terminated narrow/UTF-16/UTF-32 by element size. Invalid/replacement-character strings return null. Valid empty string is a non-null zero-length value; wire record includes encoded length and terminator. Results are UTF-8, bounded/truncatable. |
| Constant pool | `DecompileCallback.java:343-360`; `DecompileProcess.java:784-799` | `cpool_ghidra.cc:20-55`; `ghidra_arch.cc:877-899` | Constant pool records are lazily queried by the opaque reference vector and cached natively; they are not part of registration. |
| Injections/fixups | `DecompileCallback.java:278-341`; `DecompileProcess.java:772-782` | `inject_ghidra.cc:33-60,100-138`; `ghidra_arch.cc:818-899` | Distinct commands for call-fixup, callother-fixup, call-mechanism, executable p-code. Non-executable payloads require an instruction at base, derive next address/fallthrough, and use the primary call reference; executable payload uses dummy length 4. Null payload result is allowed and lets native handling exit gracefully. |
| Registers, userops, tracked context | `DecompileCallback.java:749-804,1024-1049`; `DecompileProcess.java:718-759` | `ghidra_translate.cc:80-115`; `ghidra_arch.cc:461-532` | Register descriptions/names resolve through `Language`; an overlapping register-name query can return a containing register, while exact-name behavior is checked native-side. Userop names are requested sequentially until empty. Tracked values come from `ProgramContext` at the queried address and skip processor-context registers. |
| Address spaces/overlays | `DecompInterface.java:84-127,891-904,269-286`; `DecompileCallback.java:152-159,652-655` | `ghidra_translate.cc:158-175`; `ghidra_arch.hh:82-105` | Translator XML defines address spaces/register translation. Overlay addresses use special encoders/decoders, switched per function; unsupported translation can throw. `Address.NO_ADDRESS` has no physical bytes/pcode mapping. Preserve space identity/offset and overlays, not just flat numeric offsets. |
| Cache, reset, cancellation, options | `DecompInterface.java:258-348,661-725,769-861`; `DecompileProcess.java:565-609`; UI invalidation `DecompilerProgramListener.java:59-83` | `ghidra_process.cc:255-275,361-448`; `Decompiler.java:46-100` | A process persists per program and replays cached options/action on respawn. Default payload cap is 50 MiB (`DecompileProcess.java:80`), overridden by options; timeout 0 means unlimited. Cancellation kills/disposes process via listener, timeout also disposes; next use re-registers. `decompileFunction` flushes native state after success; `flushNative` clears symbols/scopes, non-core types, comments, strings and cpool. `resetDecompiler` is needed for invalidated architecture view (e.g. overlay/memory-block/spec changes); listener resets for added/removed memory blocks or restore/spec extensions. |
| Returned results and consumers | `DecompileResults.java:26-50,99-209,211-260`; `HighFunction.java:247-314`; `DecompileRunnable.java:92-171`; `Decompiler.java:46-85` | `ghidra_process.cc:286-328` | Normal UI path locates containing or undefined function, calls the persistent `DecompInterface`, then exposes C markup and/or `HighFunction`. Completion is not synonymous with an empty error string: warnings may accompany successful output; `decompileCompleted` requires a decoded high function or parameter measures. The same interface is used by FlatDecompilerAPI and analysis/parameter-ID commands; this is the upstream oracle for batch controls. |

### Core Java data authorities by query

| Native question | Java authority |
|---|---|
| bytes | `Program.getMemory()` (`DecompileCallback.java:152-183`) |
| instruction p-code | `Program.getListing()` → `Instruction.getPrototype().getPcodePacked`, context and `InstructionPcodeOverride` (`:214-244`) |
| mapped data/function/label and namespace | Listing, Function, SymbolTable, Data, ReferenceManager (`:651-675,1063-1112`) |
| type definition | `PcodeDataTypeManager` wrapping Program datatype manager (`:732-747`; manager lines above) |
| external ref | defined pointer's primary `ExternalReference`, external location/symbol, destination Listing function (`:683-729,1052-1112`) |
| comments | Listing comment APIs and function body (`:194-205,548-640`) |
| strings | Listing `Data`/`StringDataInstance`, `Program.getMemory`, requested datatype (`:1144-1205`) |
| constant pool/injection | `CompilerSpec.getPcodeInjectLibrary()`; `ConstantPool` and `InjectPayload` (`:290-359`) |
| register/userop | `Language` (`:755-804`) |
| tracked context | `Program.getProgramContext()` (`:785-794,1036-1049`) |

### Actionable upstream-oracle comparison controls

1. Pin fixtures to the reported Ghidra commit/tag and same language/compiler spec; compare both successful result status and warnings, not only rendered C text.
2. Exercise mapped memory with a real all-zero block versus an unmapped/hole range; assert present bytes versus data-unavailable behavior separately.
3. Compare defined-instruction p-code, pseudo-disassembly where listing instructions are absent, conflicting/zero-byte runs, and explicit `<unimpl>` cases; preserve instruction context and overrides.
4. Probe symbols at function entry, 1–8-byte entry offcuts, later body offsets, interior defined data, default untyped data, global label/no memory, and holes with read-only/volatile attributes.
5. Vary positive/stale type IDs, ID 0 name lookup, nested pointer/array/struct/function types, and external refs with resolved, unresolved, and thunk destinations.
6. Test comments with each enabled flag, existing string data/offcuts and raw-memory string inference including empty/invalid/truncated encodings, constant-pool IDs, all injection categories, userops, register aliases, and tracked values across context ranges.
7. Compare base and overlay addresses; mutate memory/spec/overlay then verify reset behavior; cancel and timeout separately and assert process restart/re-registration; vary options/max payload and test payload-cap boundary.
8. For high results compare `HighFunction` prototype/local map/AST/high variables/jump tables and markup tokens independently; test `toggleSyntaxTree(false)` and `toggleCCode(false)` so missing optional outputs are not misclassified as incomplete decompilation.

### Priority pitfalls

- **P0 — absent bytes are not zero bytes:** protocol uses frame presence to report availability; all-zero mapped bytes are valid.
- **P0 — preserve address-space semantics:** overlays and non-default spaces use explicit translator/address encoding; address-only flattening breaks callbacks.
- **P0 — p-code query failure is distinct from unimplemented:** native uses different error categories; pseudo-disassembly is bounded and context-sensitive.
- **P1 — native symbols are demand-loaded and negative-cached:** function/data scope lookups are not a Java-side eager symbol dump; hole extent/properties affect later queries.
- **P1 — function callbacks have offcut and external special cases:** only small entry offcuts carry a function, external references may be shells anchored at a synthetic non-byte address, and thunk namespace rules are not blanket thunk canonicalization.
- **P1 — type names do not rescue stale positive IDs:** Java lookup selects ID for positive IDs; identity is part of contract.
- **P1 — strings have three states:** null/invalid, valid empty, valid nonempty; transport carries truncation and UTF-8 transformation.
- **P1 — reset, flush, timeout, cancel differ:** flush clears analysis-side caches but retains architecture/process; reset restarts; timeout/cancel dispose and trigger later re-registration.
- **P2 — output toggles affect result availability:** tree and C markup are independently controlled; warnings can coexist with a completed HighFunction.

- No local implementation, architecture recommendation, or service-plan modification was made.

## Problems and Resolutions

- No code or plan blockers. The Ghidra checkout has a dirty marker, but the parent confirmed the inspected source paths have no reported changes and tracked changes are outside them. Revision identity is pinned with the exact commit and `describe` tag.

## Validation

- Read-only source inspection only. Running `git rev-parse HEAD` and `git describe --tags --always --dirty` from `GHIDRA_SOURCE_DIR` returned `2b2c3797a2ce265edfe93b01cd313edd28983d75` and `Ghidra_12.1.3_build-1148-g2b2c3797a2-dirty`.
- Inspected source using repository-file reads/globs/content search, including Java process/interface/callback/result/types and native process/architecture/scope/type/comment/string/cpool/translate adapters. No build, tests, UI, binary execution, exploit work, or project/service-plan changes were performed (as required).
- Parent received early material findings via shared board post `board_a9cb9b44-5c06-45e0-b7d5-d5675d90e225`.

## Performance and Process Reflection

- Approximate wall-clock duration: 6 minutes 22 seconds from 13:42:52Z through 13:49:14Z, estimated from the task start and final board timestamp. Research/source reading was the substantive work; report drafting and parent coordination took a small fraction. No edit/build/test durations apply beyond writing this report; no test/build commands were run because they were not authorized or relevant.
- Used parallel file discovery/reads and targeted content searches rather than scanning/building the repository. No retries, setup delays, worktree conflicts, or duplicate work were encountered. One non-code issue is the source checkout dirty marker noted above.
- Similar source audits can be faster by starting from `DecompileProcess` dispatch plus native adapter calls, then reading only invoked Java authorities; bulk grep across the whole feature produced irrelevant script matches and was narrowed promptly.

## Final Outcome

- Completed the requested read-only upstream trace, citeable contract matrix, eager-versus-on-demand distinction, Java authority mapping, core consumer path, revision identification, and oracle fixture controls/pitfalls. No service design was proposed and no local code or service-plan files were changed.
- Residual limitation: this is a source trace, not a runtime oracle execution; validate edge-case expectations with focused oracle fixtures where needed.
