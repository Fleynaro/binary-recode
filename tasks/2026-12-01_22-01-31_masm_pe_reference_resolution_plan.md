# MASM Shared Reference Resolver — Plan and Execution Report

## Task Statement

Prepare and carefully review a Markdown plan for fixing MASM PE-section references and unifying reference resolution between function-code and PE-section generation. The intended implementation must:

- Replace unnamed references that currently appear as misleading `void*` type comments and raw one-byte data, including the example at `0x14000C368`, with an address-based reference expression using `OFFSET` or `IMAGEREL` as appropriate.
- Keep a reference comment even when its destination has no symbol or display name; use `Reference: <address>` for that case instead of `void* (1 bytes)`.
- Reuse the existing VA/RVA and stored-field encoding detection rather than inventing a second rule for choosing `OFFSET` versus `IMAGEREL`.
- Unify the reference-resolution policy used by function MASM and PE-section MASM in a small shared module or similarly narrow common component. It should resolve exact functions/globals, safe global-plus-offset cases, mapped-section fallbacks, and validated local jump tables where applicable.
- Preserve the original section layout and neighboring bytes. A resolved 8-byte pointer must consume eight bytes (or a resolved 4-byte RVA must consume four), with `CHECK_OFFSET` advancing by the same width. For the supplied example, the candidate pointer at `0x14000C368` occupies through `0x14000C36F`; the C string beginning at `0x14000C370` must remain intact.
- After implementation, run the relevant profile/generation workflow and inspect the resulting `rdata.asm` around the example.
- Keep the implementation minimal and ensure the result supports the broader goal of assembling materialized MASM into a working `.exe`.

This turn is limited to creating and reviewing the plan; it does not change generator code or run the profile. The profile and artifact inspection are explicit validation steps in the proposed implementation work.

The user attached a screenshot of `rdata.asm` around `0x14000C351`–`0x14000C378`. It shows a named function reference at `0x14000C360`, then `; void* (1 bytes)` and `DB 0B0h` at `0x14000C368`, seven following raw bytes, and the `Player` C string at `0x14000C370`. The request identifies the byte at `0x14000C368` as an address reference that should be emitted as a relocation expression rather than a one-byte DB.

## Proposed Plan

### 1. Preserve the existing evidence and encoding rules

Keep project-state queries in runtime capture and keep the shared resolver database-free. It should consume the bounded reference facts already captured for a function or section. A numeric value is relocatable only when the captured reference identifies that exact target; comments or address-looking numbers alone do not authorize a rewrite.

For data slots, continue using `data_sections::match_reference_field_encoding` to prove the stored bytes and width. A proven full-width VA becomes `DQ OFFSET ...`; a proven 32-bit RVA becomes `DD IMAGEREL ...`. Do not infer the form from the C++ type comment or from a byte-sized `DataObjectRoot`. For instruction operands, preserve the current operand-specific logic: only use `IMAGEREL` for a proven image-relative displacement, and retain the current `__ImageBase` handling.

### 2. Extract a small common resolver

Add a focused MASM reference resolver in the existing `services/source_materialization/src/masm` module family (candidate file: `reference_resolver.cppm`). Register it in `services/source_materialization/CMakeLists.txt` and document it in `services/source_materialization/src/masm/README.md`.

The resolver should accept the exact target plus bounded candidate facts, then return a compact resolution result: target identity/expression, display annotation, addend, and resolution kind. The supported outcomes should cover:

1. Exact generated function/global or import identity.
2. An interior address expressed as a containing generated global plus a verified byte addend. Require matching address space and a known extent containing the target; do not attach an arbitrary nearest symbol.
3. A mapped-section anchor plus offset when the captured section proves the target is mapped and the anchor is emitted.
4. A local instruction label or validated local data label, including an already-detected jump table emitted into the current function companion.
5. An unresolved address result that retains `Reference: 0x...` and a diagnostic instead of inventing a symbol or silently claiming compile-ready output.

Move or share only the overlapping target-classification and owner/addend decisions now split between `ResolvedReference`/owner helpers and `plan_data_section_reference_overlays`. Keep section byte streaming, typed-data layout, runtime queries, switch-table candidate discovery, and instruction parsing in their current owners unless inspection shows a minimal dependency requires otherwise. The resolver consumes a validated jump-table candidate; it must not grow into a new disassembler or control-flow engine.

### 3. Integrate both existing consumers

- **Function companions:** adapt reference attachment and operand rendering to consume the shared resolution result. Preserve local branch labels, external declarations, current memory-operand parsing, and the existing verified jump-table selection and emission path. Emit the same target identity and addend that the PE-section path would choose for equivalent evidence.
- **PE sections:** adapt `plan_data_section_reference_overlays` to use the same target classification and fallback order, while keeping its existing byte/width proof. Before emitting typed-root comments, check whether a proven relocation owns that root or overlaps it. Suppress the `void* (1 bytes)` comment at the relocation start and all typed-root annotations inside the field; emit the `Reference:` comment and relocation as the sole representation of those bytes. Let the relocation own its entire 4- or 8-byte field and advance the section cursor by that width. When only an address is known, annotate it as `Reference: 0x...` rather than labeling raw bytes as a one-byte `void*` reference.

Prefer the least invasive extraction that makes the policy genuinely shared. Avoid duplicating a second resolver beside the existing one or broadening this into a general address-analysis framework.

### 4. Add focused regression coverage

Extend MASM service tests for the common resolver and both consumers. Cover exact symbols, interior-global addends, mapped-section fallback, address-only references, VA versus RVA encoding, a validated local jump table, ambiguous or out-of-range candidates, and unchanged behavior for already-named references.

Add a PE-section regression fixture matching the supplied boundary case: an 8-byte address field starts at offset `0x368`, a one-byte typed root/comment begins inside it, and the next string begins at `0x370`. Assert that the output contains one 8-byte relocation and the correct `Reference:` comment; it must not contain `; void* (1 bytes)` or `DB 0B0h` for the start of that resolved field; `CHECK_OFFSET` must end at `0x370`; and the string and all bytes outside the field remain unchanged. Add the corresponding four-byte RVA case to prove `DD IMAGEREL` and a four-byte advance.

### 5. Validate generated artifacts and compileability

After implementation, run the focused source-materialization MASM tests/build, then the relevant project profile and MASM generation workflow. Inspect `rdata.asm` at `0x14000C360`–`0x14000C378`, checking the emitted operator, full field width, `Reference:` annotation, `CHECK_OFFSET`, following string, and diagnostics/compile-ready status. Assemble the affected MASM output with the declared MSVC toolchain and, where the available project setup permits, link the materialized objects with their companion sources to an `.exe`. Report any unresolved dependency rather than claiming the generated output was validated.

### Acceptance Criteria

- The resolver policy is shared by function and PE-section MASM paths, with bounded candidate inputs and no project-wide scan or per-reference unbounded lookup.
- `OFFSET` versus `IMAGEREL` follows the proven VA/RVA representation and existing MASM rules.
- The supplied pointer is emitted as one full-width symbolic relocation when its target can be resolved; its comment says `Reference: ...`, never `void* (1 bytes)`, and its bytes are not emitted as a one-byte `DB`.
- The following string and section offsets remain correct, and unresolved cases remain explicit in diagnostics.
- Existing named references and verified local jump-table behavior remain intact.
- The relevant profile output is inspected, and the affected MASM is assembled; executable linking is performed where the current project fixture supports it.

### Scope Guard

Do not change project data formats, add database migrations, or add a new RPC contract for this work. Do not guess targets from comments, adjacent symbols, or numeric ranges. Do not run broad analysis or materialize unbounded project state inside the resolver. The current turn writes only this plan and its required execution report.

## Execution Timeline

- 2026-12-01 22:01:31 UTC — Started this planning and repository-inspection task; initialized this report before investigation.
- 2026-12-01 — Inspected the existing MASM function renderer, PE-section renderer/planner, runtime capture paths, tests, module CMake registration, and prior MASM address-relocation planning notes.
- 2026-12-01 — Drafted and rechecked the plan against the existing VA/RVA byte proof, global extent rules, local jump-table path, and the requested C368–C370 section boundary.

## Implementation Details

- This turn changes only this Markdown execution report/plan.
- Relevant implementation paths reviewed:
  - [MASM function renderer](../services/source_materialization/src/masm/masm_materialization.cppm), which currently owns `ResolvedReference`, target-owner helpers, local-label and jump-table output, and operand substitutions.
  - [PE data-section renderer](../services/source_materialization/src/masm/data_section_materialization.cppm), which renders `Reference:` relocation records and streams raw bytes around typed roots.
  - [Function-reference capture](../runtime/rpc/backend_source_rpc_masm.cppm) and [PE-section capture](../runtime/rpc/backend_source_rpc_masm_data_sections.cppm), which supply bounded project facts.
  - [MASM module README](../services/source_materialization/src/masm/README.md), [MASM tests README](../services/source_materialization/tests/masm/README.md), and [source-materialization CMake configuration](../services/source_materialization/CMakeLists.txt).
  - Existing [reference-driven MASM relocation plan](masm_reference_driven_address_relocation_plan.md) and [MASM data-section rendering review](../services/source_materialization/review/2026-11-25_11-51-55_masm-dataobject-rendering.md).

## Problems and Resolutions

- An initial repository-wide `rg` search for generic `OFFSET`/`MASM` terms produced more than 3 MB of matching output and was truncated. Narrowed subsequent searches to the MASM service, runtime capture files, tests, and CMake configuration.
- One exploratory search named a non-existent `integration_tests` directory and exited with code 1. The repository uses `tests/integration`; follow-up inspection used existing paths. This did not affect repository contents.
- The exact cause of the one-byte output at `0x14000C368` is not proven by the screenshot alone. The plan therefore requires tracing the captured reference and field-byte encoding in the regression/profile run before selecting the narrow code change.

## Validation

- Repository inspection only; no build, test, profile, MASM assembly, or executable link was run because this turn was explicitly limited to preparing the plan.
- Rechecked the drafted plan against the existing field-encoding proof, global-owner extent behavior, function-reference expression handling, local jump-table support, and data-section cursor advancement.
- Plan validation commands included targeted `rg` searches and bounded `Get-Content` inspection of the files listed above. Their outputs were used as source evidence; no code was modified.

## Performance and Process Reflection

- Total wall-clock duration at final reconciliation: 9 minutes 17 seconds (2026-12-01 22:01:31–2026-12-01 22:10:48 UTC). Estimated split: about 4 minutes investigating and 5 minutes 17 seconds drafting/reviewing; the split is estimated from the intervals around the inspection, draft, and reread steps.
- No build or test commands were run; each was run zero times. No project profile was run because implementation is deferred to the next task step.
- Repository inspection used 16 `rg` invocations (including file-list filters) and bounded reads of the renderer, runtime capture, CMake, README, test, and prior-plan files. One overly broad search generated truncated output; narrowing the scope improved subsequent feedback. One path typo caused a single failed search (about 0.36 seconds) and was corrected immediately.
- No parallel agents or worktrees were used. A similar plan can be completed faster by beginning with `rg --files services/source_materialization/src/masm runtime/rpc` and limiting follow-up searches to those files.

## Final Outcome

- Plan and execution report completed after manual rereading and a final check that typed-root comments inside a symbolic relocation are suppressed.
- No implementation or profile validation is claimed in this planning turn. The implementation and validation work described above remains the next step.



