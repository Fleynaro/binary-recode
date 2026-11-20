# Fix GZF Synthetic Composite Namespaces

## Task Statement

Investigate why the running `dev:extension:migration` output still places the single `TYPEDESC` helper in a nested namespace after the prefix-vote correction. Determine which source records created `tag::TYPEDESC`, correct namespace inference and generated-header grouping, and add regression coverage. Prefix support must come from independent types, functions, globals, and namespaces; structure fields must not vote. Keep the existing migration profile undisturbed while working in the isolated `prefix-namespaces` worktree.

The user attached a screenshot from the running migration. It shows `types/ghidra/tag/TYPEDESC/TYPEDESC.h`, a `tag::TYPEDESC` scope containing `TYPEDESC_u_0`, the owning `TYPEDESC` structure in `tag`, and a notification that generated-definition navigation could not be resolved. The user asked to fix the remaining namespace issue if the previous change had not worked.

## Execution Timeline

- 2026-11-16 20:17:55 UTC - Started this follow-up in `C:\RE\wt\prefix-namespaces\re`; confirmed the user's profile was already running and left it untouched.
- 20:18-20:30 UTC - Confirmed that the screenshot's project came from the checked-in GZF integration fixture. Read the migrated projection and traced `tag::TYPEDESC` to Ghidra category metadata rather than a prefix-frequency vote.
- 20:30-20:44 UTC - Added the first owner/category matching attempt and a fixture assertion. The test failed, showing the raw names still contained the inferred prefix (`tagTYPEDESC`, `tagTYPEDESC_u_0`). Revised the matching logic to work on raw names and require the actual owner-component relationship.
- 20:44-20:54 UTC - Added the indexed owner scan and generated-type namespace override. The focused GZF fixture passed.
- 20:54-21:03 UTC - Changed retained overrides from namespace strings to category IDs to keep the new in-memory state small. Rebuilt and ran the full GZF migration test suite successfully.
- 21:03-21:08 UTC - Reverted an overbroad `clang-format` rewrite, restored the repository's existing formatting, reran the migration suite, checked the diff, and completed this report.

## Implementation Details

- In [gzf_entity_extractor.cppm](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm), added a temporary SQLite owner index over composite datatype names and category IDs. It is built in one streaming scan of `Composite Data Types` and uses an indexed owner-name lookup.
- A nested composite candidate must have a generated trailing `_u_N`, `_s_N`, or `_e_N` marker, live in a category whose leaf matches its owner name, and be referenced by a component of that owner. Ambiguous matches across owner categories are left unchanged. Trailing-underscore aliases are indexed for Ghidra's type-name disambiguation.
- Confirmed helpers use the owning type's category ID during prefix evidence collection, final group counting, and datatype model generation. The synthetic Ghidra category therefore does not contribute a false namespace node. The type itself remains an entity and its name still participates in prefix inference.
- The retained override map stores only numeric type/category IDs. Its size is bounded by the existing 131,072-entry datatype grouping prepass cap; no project-wide strings or entity objects are added to RAM. Namespace paths are resolved through the existing bounded category cache.
- Added a regression in [gzf_migrator_tests.cppm](../services/migrators/ghidra/gzf/tests/gzf_migrator_tests.cppm). It checks the fixture's raw `tagTYPEDESC` / `tagTYPEDESC_u_0` names and owner-component link, then verifies both materialized types share namespace `tag` and the union header path no longer contains a `TYPEDESC` directory.

## Problems and Resolutions

- The first hypothesis focused only on frequency evidence. The screenshot's category was supplied directly by Ghidra, so frequency counting alone could not remove it. Resolution: identify Ghidra-generated composite members from the owner relationship and apply the owner category consistently before output grouping.
- The first filtered fixture run took about 50 seconds and failed because the initial implementation expected an underscore-suffixed owner and could not match the generated type. A second run took 27.8 seconds and failed on a test expectation that omitted the raw `tag` prefix. A diagnostic run took 26.1 seconds and printed the source rows: owner ID `...28245` is `tagTYPEDESC`, child ID `...28246` is `tagTYPEDESC_u_0`, and category IDs differ. Resolution: parse the generated suffix from the raw child name, find owners by the raw name prefix, then confirm the component reference.
- The repository build directory initially had `BUILD_TESTING=OFF`, so direct CMake invocation did not expose the migration test target. Resolution: use the repository's `build.bat migration --test` wrapper, which reconfigures the test target.
- The installed `clang-format` version rewrote thousands of unrelated lines in both touched files. Those formatting-only changes were reverted, the implementation was reapplied, and the focused/full migration suites passed afterward. No broad formatting change remains.
- A Python `zipfile` probe was unsuitable for the GZF archive because it uses Ghidra's serialized container format. A PowerShell diagnostic also used Unix `head`, which is unavailable there. Neither affected source data; subsequent fixture and SQLite checks used the repository APIs and PowerShell-native commands.

## Validation

- `cmake --build build --target ghidra_gzf_migrator_tests --parallel 4` - failed in 0.3 seconds because the cached build had testing disabled and the target was absent; this was an environment/configuration issue, not a compiler failure.
- `build.bat migration --gtest_filter=GzfArchiveReaderTest.ExtractsNativeProgramEntitiesAndProgress` - failed in 0.4 seconds because the wrapper requires `--test` before accepting a GoogleTest filter.
- `build.bat migration --test --gtest_filter=GzfArchiveReaderTest.ExtractsNativeProgramEntitiesAndProgress` - three investigation runs failed as described above; the final run passed in about 52 seconds including configure/build and a 4-5 second test.
- `build.bat migration --test` - full GZF migration suite passed after the category-ID memory refinement (about 17 seconds including wrapper setup; test binary about 9 seconds), and passed again after the final source cleanup (about 47 seconds including rebuilding; test binary about 4 seconds).
- `git diff --check` - passed after the final edits.
- A Python `zipfile` probe (under one second) could not inspect the GZF archive because it is not a ZIP container; the first PowerShell SQLite one-liner also failed because of shell quoting. A separate `rg ... | head` diagnostic failed in PowerShell because `head` is unavailable. Follow-up reads used a PowerShell here-string for Python and native PowerShell selection.
- The active VS Code migration profile was not restarted or manipulated. This backend-only change is validated through the real GZF migration fixture; a fresh profile migration using the rebuilt backend is required for an already-open project to display new generated headers.
- Full backend tests were not run: the correction is confined to GZF extraction and generated type grouping, and the complete GZF migration suite exercises the changed path.

## Performance and Process Reflection

- Total wall-clock duration was about 50 minutes from the task start to the final validation/report update. Investigation took about 20 minutes, implementation/reapplication about 17 minutes, and build/test waiting about 8 minutes; these phase estimates are based on tool timestamps.
- The focused GZF fixture was run several times because its failures exposed two incorrect assumptions about raw GZF names. The final focused build/test took about 52 seconds; the complete GZF suite was run twice after the final design change, completing in about 17 seconds and 47 seconds (the latter included rebuilding).
- The owner index adds one streaming pass over composite datatype records and one indexed owner-name lookup only for generated-name candidates. Component checks use the existing `(table_name,parent_id,row_id)` SQLite index. RAM growth is bounded by the existing 131,072 datatype cap and numeric IDs; namespace text remains in the bounded category cache. Temporary index storage is removed with the extraction-scoped SQLite database.
- Tooling/setup and retries cost about four minutes in aggregate: enabling the test target through the build wrapper, investigating the raw GZF naming, and recovering from the incompatible whole-file formatter. The formatter command itself took about 2 seconds but caused thousands of unrelated line changes, which were reverted. A repository-pinned formatter version or a narrower formatter invocation on inserted snippets would avoid that rework.
- No worktree conflicts, parallel edits, or duplicated implementation work occurred.

## Final Outcome

Confirmed and fixed the remaining GZF `TYPEDESC` namespace placement. The confirmed generated union now inherits the owning composite's category in inference, materialization, and header grouping. The regression and full GZF migration test suite pass. The user's currently running migration profile remains untouched and still needs a fresh migration with the rebuilt backend to show the change. The separate generated-definition navigation notification visible in the screenshot was not addressed by this namespace correction.
