# Prototype Interactions and Search

## Task Statement

Correct the function-prototype editing workflow in the existing paired backend/frontend worktree:

1. Move `ReCode: Edit Prototype` to the top group of the context menu alongside Rename Symbol and Change Data Type.
2. Restore individual parameter name/type editing with F2 and context-menu actions in generated `.cpp` files. Keep `.h` interactions working and make them consistent with `.cpp`: function parameters, types, return types, and other signature elements must remain individually interactive so the user can edit a specific symbol under the cursor. Editing a prototype must not disable precise parameter/type edits.
3. Replace the `Apply existing prototype` plain select with a searchable selector. Search must include both function-signature types and other functions, use bounded backend queries rather than downloading the whole function list, and reject arbitrary values because the control only selects an existing item.

## Execution Timeline

- 2026-09-25 20:51:54: Began follow-up; recorded the three requested corrections and continued in the existing paired worktree.
- About 5 minutes in: Traced the editor menu groups and both source-map paths. The `.cpp` mapper omitted parameter-name entries, and the `.h` mapper omitted the prototype edit target/range.
- About 15 minutes in: Moved the native menu action ahead of Rename/Change Type, added exact parameter-name maps in both file types, and kept the broad prototype target behind precise token maps.
- About 25 minutes in: Replaced the client-side template arrays with a debounced backend search RPC returning a ranked page of at most 25 selector options; backend cap is 50.
- Final validation: frontend types/tests/builds passed; final focused backend RPC tests for `.cpp`/`.h` parameter/return mappings, bounded prototype search, and ordinary prototype replacement passed 3/3.

## Implementation Details

- Moved `recode.editFunctionPrototype` to editor-context group `navigation@0`, before Rename Symbol (`navigation@1`) and Change Type (`navigation@2`). Function-name tokens remain both renameable and prototype-editable.
- Added exact parameter-name entries in `.cpp` source maps, matching the `.h` path. Added prototype-name and declaration fallback entries to `.h`; in both file types exact parameter-name/type/return-type entries are inserted first, so cursor/F2 actions are not shadowed by the broad prototype range.
- Added `function/prototype/search`, a case-insensitive backend search across functions and function-signature types. It ranks exact/prefix/name-substring matches, enforces a two-character minimum, caps results at 50, accepts a requested page limit, and returns `hasMore` rather than sending full catalogs.
- Replaced the plain select with a debounced search combobox that requests 25 results, excludes the current function, applies only a clicked server result, and shows a refinement hint when additional results exist. Free-form query text is never treated as a prototype ID.
- Updated contracts, both RPC response validators, operation notification metadata, API documentation, and focused tests in the paired worktree.
- Work remains isolated to `C:\RE\wt\prototype-editor`.

## Problems and Resolutions

- The previous task has uncommitted changes in this paired worktree. Those are the baseline for this follow-up and will be preserved.
- Initial typecheck caught the missing read-only `function/prototype/search` entry in the exhaustive operation-notification map; added the explicit `null` classification and the final typecheck passed.
- An initial UI assertion expected the shared signature editor never to call `types/get`; that expectation was invalid because the existing return/parameter TypePicker uses that API independently. Removed that assertion and instead verified the prototype selector itself issues the bounded search request and cannot import unmatched text. All focused UI tests then passed.
- A tracked `build.bat rpc` run compiled and linked the new backend and RPC test sources and started CTest, but its terminal result was no longer retained when queried. Ran the three changed backend integration tests directly from that newly built executable; all passed. No backend code failure remains known.

## Validation

- `pnpm typecheck`: passed after the operation-notification map update.
- Focused webview tests (`functionPrototypeEditor`, `dataTypeEditor`, and `codeDataListing`): 45/45 passed in 48.89 seconds. Coverage includes searching/applying both type and function prototypes, rejecting unmatched text, changing a return type, editing parameters, and context-menu routing.
- `pnpm --filter recode-vscode test`: 8/8 passed; protocol and operation-notification coverage remains green.
- `pnpm build:webview`: passed; Vite emitted the existing 500 kB chunk-size advisory (bundle 545.61 kB).
- `pnpm build:extension`: passed.
- Focused C++ RPC tests: `GeneratedSourceMapsResolveFunctionsAndTypes`, `FunctionPrototypeSearchIsBackendFilteredAndBounded`, and `OrdinaryFunctionPrototypeCanBeReplacedAndRestored` passed (3/3, 42.77 seconds), validating parameter-name/type/return-type resolution in both `.cpp` and `.h`, bounded type/function search, and existing prototype persistence.
- `build.bat rpc` compiled and linked the backend plus updated RPC test object and entered CTest. Its tracked process summary was unavailable after exit; the exact three changed integration scenarios were rerun from the resulting executable and all passed.
- `format.bat rpc`: formatted the affected C++ module; `tidy.bat runtime --check` completed but analyzed 0 files and skipped 103 module consumers because clang-tidy cannot parse the current MSVC `.ifc` format.
- ESLint passed with 0 errors; the first invocation included `extension/package.json`, which ESLint reported as ignored because it has no matching configuration. JSON formatting is covered by Prettier.
- Prettier check passed for all touched frontend/contracts/docs; `git diff --check` passed in both repositories.
- Manual VS Code GUI interaction was not performed.

## Performance and Process Reflection

- Total duration is estimated at 45-50 minutes from the supplied 20:51:54 start and tool chronology; no wall-clock timer was running.
- Worktree/report setup took under 1 minute; investigation about 8 minutes; implementation about 18 minutes; builds/tests/static checks and waiting about 18-23 minutes. The split is approximate.
- Final focused RPC integration tests took 42.77 seconds (an earlier two-test pass took 39.90 seconds); UI regression tests took 48.89 seconds; extension tests took 1.27 seconds; Vite build took 577 ms. Typecheck, extension build, lint, Prettier, and tidy durations were not captured separately.
- No retries required backend code changes. One UI test assertion was corrected after identifying a shared TypePicker request; one exhaustive read/write map entry was added after typecheck. The RPC wrapper's process summary was unavailable, so focused tests were run against the compiled executable.
- No parallel-agent, worktree, or rebase conflicts occurred. The existing paired worktree/build cache avoided dependency installation and a fresh CMake configure.

## Final Outcome

All three requested corrections are implemented. Focused UI/extension/C++ tests, TypeScript typecheck, production builds, formatting, and whitespace checks pass. Remaining validation limitations are that clang-tidy skipped module consumers and VS Code GUI interactions were not manually exercised. No requirements have been intentionally omitted.
