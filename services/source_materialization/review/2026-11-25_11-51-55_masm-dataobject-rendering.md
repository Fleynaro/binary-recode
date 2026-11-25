# MASM DataObject Rendering Review

## Scope and Metadata

- **Review date:** 2026-11-25 (UTC)
- **Reviewer:** Codex
- **Worktree:** `C:\RE\wt\masm-dataobject-rendering-20261125\re`
- **Reviewed base commit:** `fefe59d46c5f52c104773fb8639885c408fa9f18`
- **Reviewed change:** the staged DataObject/string MASM implementation diff from that base (10 implementation/test/documentation files; the prior task execution report was also staged).
- **Assumptions:** the user's acceptance target is to preserve original section bytes and offsets while making anonymous typed roots and strings readable in MASM in line with Listing. MASM comments do not affect output bytes, but should still use accurate text and encoding labels.

## Findings

### Medium

- [ ] **MASM-STR-01 — String comments use stored text instead of Listing's byte renderer.**
  - **Source:** [DataObject capture](../../../runtime/rpc/backend_source_rpc_masm_data_sections.cppm#L169), [string-kind inference](../../../runtime/rpc/backend_source_rpc_masm_data_sections.cppm#L526), [MASM comment emission](../src/masm/data_section_materialization.cppm#L696), [Listing string formatting](../../../runtime/rpc/backend_service.cppm#L4792) and [Listing value selection](../../../runtime/rpc/backend_service.cppm#L5923).
  - **Evidence / reproduction:** the final migration `rdata.asm` contains a C-string root at `0x14000C2F4` with original bytes `C3 A9 C3 A0 C3 B1 00`. The DataObject's stored value is the Latin-1-looking codepoint sequence `U+00C3 U+00A9 U+00C3 U+00A0 U+00C3 U+00B1`; MASM emits those characters in its comment (`Ã©Ã Ã±`). Listing formats the original bytes through `runtime_data_value(..., "string", ...)`, which escapes non-ASCII bytes as `\xc3\xa9\xc3\xa0\xc3\xb1`. The byte directives and section offsets are still correct, but the annotation does not match Listing and is misleading for non-ASCII byte strings.
  - **Expected / actual:** expected a readable string annotation derived using the same byte/encoding rules as Listing; actual text is copied from `DataObject.value` (or `display`) and merely escaped for comment syntax.
  - **Impact:** comments can display mojibake or differ from the value shown by Listing. Because only comments differ, this does not alter the emitted bytes or section layout.
  - **Root cause:** MASM capture stores the persisted display/value text at lines 164–170, while Listing reconstructs its value from memory bytes and distinguishes `string_data`, `unicode_string`, and `null_terminated_string` at lines 5923–5928. The MASM path only carries a generic string flag plus a Unicode flag inferred from the type name.
  - **Recommended fix:** render the annotation from the same bounded original byte span used for the `DB` block, using a shared string decoder/escape policy that handles C and UTF-16 strings and preserves Listing's distinction between generic string data and known terminated strings. Add a regression using non-ASCII narrow bytes whose stored DataObject value differs from the Listing byte escape, plus a generic string type.
  - **Regression risk:** changing comment formatting could affect truncation and UTF-8 handling, but should not change assembler directives. Keep original byte count and address assertions in the regression.
  - **Validation:** confirmed against the generated migration artifact and the corresponding Listing formatter implementation; no tests were rerun during this review.

### Low

- [ ] **MASM-DOC-01 — New declarations and tests omit required explanatory documentation.**
  - **Source:** [DataObjectRoot and LayoutRoot](../src/masm/data_section_materialization.cppm#L80), [comment truncation helper](../../../runtime/rpc/backend_source_rpc_masm_data_sections.cppm#L19), [anonymous-root test](../tests/masm/data_section_materialization_tests.cppm#L153), and [string test](../tests/masm/data_section_materialization_tests.cppm#L206).
  - **Evidence / reproduction:** the new `DataObjectRoot` member fields and local `LayoutRoot` fields have no individual field comments; `truncate_masm_comment_text` has no function documentation or parameter contract; the two added GoogleTests have no scenario comments. In the string test, the final type assignment and `const auto output` declaration share one source line, obscuring the test setup/act boundary.
  - **Impact:** no runtime behavior change, but the touched code does not meet the root `AGENTS.md` rules requiring documented fields/helpers/tests and clear non-obvious behavior.
  - **Root cause:** implementation focused on behavior and artifact validation but did not finish the required documentation review.
  - **Recommended fix:** add concise English contracts for fields/helper and a scenario comment for each test; split the concatenated test statements onto separate lines.
  - **Regression risk:** none beyond accidental edits while formatting/documenting.
  - **Validation:** source inspection only; no formatting tool was run, in accordance with repository rules.

## Verified Strengths and Areas Without Findings

- **Critical:** no findings.
- **High:** no findings.
- **Section-specific branching:** no `.pdata`, `.rdata`, `.rsrc`, or section-name-specific renderer branch was introduced. `Headers` becomes eligible by removing the old `region.headers` exclusion from the common data-like-region predicate; it then uses the same section task, capture, layout walker, and byte renderer as other readable non-executable regions. The `SectionKind` branch only chooses read-only versus writable MASM segment attributes.
- **DataObject/List­ing root selection:** production queries selected root addresses with a bounded cursor page, then hydrates those exact roots through the same `data_objects_starting_at(..., true)` query used by Listing. This reuses Listing's precedence and selected-fact semantics rather than inventing a MASM-only root resolver.
- **Anonymous typed roots:** the existing recursive structure/union/array layout renderer is reused. The final `Headers.asm` has `; struct IMAGE_DOS_HEADER (128 bytes)` and nested field/array comments without a synthetic `PUBLIC` or named `LABEL`; original bytes remain represented by `DB` directives.
- **String roots are DataObjects:** the final projection reports 778 selected `string_value=1` DataObjects, and the eight generated section artifacts contain 778 string comments (318 labeled C and 460 labeled Unicode). The exact count match confirms root capture is covering the selected string DataObjects in this migration fixture. The byte/value presentation discrepancy is documented in `MASM-STR-01`.
- **SQLite query access path:** `EXPLAIN QUERY PLAN` for the new selected-address range query reports `SEARCH data_objects USING COVERING INDEX data_objects_selected_by_start (space=? AND start_key>? AND start_key<?)`. The production path is selective and page-bounded. The in-memory fallback in `software_model_projection.cppm` does scan its in-memory map; its comment scopes it to deterministic test/fallback providers, while production project sessions use the SQLite-backed projection.
- **Byte/offset preservation:** inspected C and Unicode examples in final `rdata.asm`; the `DB` bytes match their stored region bytes, and `CHECK_OFFSET` remains at the end of each typed/string extent.

## Validation Performed

- Read the repository root and applicable `runtime/storage/AGENTS.md` and `runtime/rpc/AGENTS.md` instructions.
- Inspected the full staged diff for the query contract, SQLite query, software-model projection, section scheduler, capture task, renderer, tests, and module README.
- Searched the changed section-selection and renderer files for section-name/private `.pdata`/`.rdata`/`.rsrc` branches. None were found; the only section attribute branch selects generic read-only or writable permissions.
- Ran `EXPLAIN QUERY PLAN` against the final migration projection using the new address-page query; it uses the intended covering partial index.
- Inspected the final migration artifacts from `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-oEhpTa`, including `Headers.asm` and C/Unicode examples in `rdata.asm`; compared string count with the SQLite projection.
- `git diff --cached --check` passed with only the existing README line-ending notice. No unit, integration, build, MASM assembly, or full large-binary benchmark commands were run specifically for this review. The implementation task's earlier [execution report](../../../tasks/2026-11-25_03-44-52_masm_dataobject_string_layout.md) records its focused tests and profile runs.

## Performance and Residual Risks

- The SQLite production path is keyset-paged at 512 addresses and the query plan uses the selected-start covering index. Capturing a complete section remains proportional to the selected DataObjects in that section, as expected for a whole-section artifact.
- The RPC capture retains section roots up to a cap of 131,072 and truncates stored text to 512 bytes plus up to 192 bytes of display text per object. The conservative text payload ceiling is about 88 MiB before vector/string/type/layout metadata. Exceeding the object cap fails that section task instead of emitting a partial artifact.
- The migration fixture is small relative to the repository's large-binary planning baseline. There is no measured large-project latency or peak-RSS result for this new path; the query plan was checked, but the full capture/materialization memory bound has not been measured. Treat that as a validation gap before relying on the cap for large binaries.
- The actual MASM assembler/linker was not invoked in this review. This review verified generated bytes/comments and source structure only.

## Areas Not Inspected

- No frontend files were changed or reviewed.
- No large synthetic projection or planning-baseline binary was created for performance measurement.
- No MASM assembler/linker run or executable runtime test was performed.
- No full repository build or test suite was run as part of review.

## Outcome

The implementation uses the intended common section path and represents selected strings as DataObjects; anonymous typed roots reuse the existing recursive layout renderer. The implementation is not fully presentation-equivalent to Listing for non-ASCII narrow strings because the MASM comment uses persisted text rather than the Listing byte decoder (`MASM-STR-01`). The new declarations/tests also need the documentation cleanup required by `AGENTS.md` (`MASM-DOC-01`). Large-project peak memory and timing remain unmeasured.
