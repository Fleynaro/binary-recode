# Task Statement

Design a detailed English Markdown implementation plan for a production-oriented analysis service under `services/class-recovery` that consumes the existing isolated, interprocedurally traversable Global DFG. The service must derive a compact, durable semantic layer that supports recovery of ordinary scalar and pointer types, structures, packed fields, arrays, class hierarchies, and semantic tags across an entire program. It must discover its own starting points, collect field and value-flow evidence, track relevant guards, discriminators, constructor writes, virtual tables and calls, preserve alternatives at joins and call boundaries, and repeatedly derive new facts and call targets until analysis stabilizes. It must handle nested pointer fields, base and derived layout boundaries, transparent bit-range value flow, recursion and cycles, globals and other storage, and scale to roughly 200,000 function graphs with source graphs evictable from memory. Stable process-independent node references, compact deduplicated storage, provenance, and a node-to-semantic-result query are required. Full index rebuilds are acceptable. The design may propose targeted Global DFG extensions and must specify strong unit, integration, stress, reporting, and observability coverage. The attached `RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md` is a mandatory test-fixture specification for the future implementation. This task requests analysis and a plan only, not implementation.

# Execution Timeline

- 2026-10-16 02:36 UTC: Identified the active Global DFG worktree, confirmed a clean status, located the 90 KB attached fixture plan, and created this report before detailed investigation.
- 2026-10-16 02:40-02:46 UTC: Read the mandatory fixture families and mutation/scale gates, inspected the Global DFG contracts, resident graph inventory, transparent value-flow implementation boundary, current class-recovery example, and Core condition/type/field vocabulary. Verified that the imported attachment has the same SHA-256 digest as the supplied document.
- 2026-10-16 02:47 UTC: Selected a Program Semantic Model with separate value identity, type constraints, contextual views, and semantic-tag propagation. Identified required typed-guard, analysis-overlay, stable-reference, memory-version, and graph-eviction extensions. Consulted primary research and LLVM documentation for design background.
- 2026-10-16 03:03 UTC: Completed the main design draft with 22 sections, 13 implementation milestones, all 41 S1/S2/S3 cases, M0-M21 outcomes, L1-L11 scale lanes, and 17 additional model-specific integration tests.
- 2026-10-16 03:08 UTC: Added navigation and planning-directory documentation. The first documentation validator passed local links/anchors, fenced blocks, mandatory case/milestone coverage and the supplied attachment digest.
- 2026-10-16 03:10 UTC: Reviewed subtle soundness cases: legacy nominated families versus automatic discovery, constructor/discriminator correlations, value/operation ID collisions, growing may-target sets invalidating must guarantees, generic helper polymorphism, and graph eviction versus function removal.
- 2026-10-16 03:16 UTC: Final documentation validation passed all 40 local links/anchors, fenced blocks, whitespace checks, mandatory matrices and attachment integrity. Confirmed that Git contains only the new planning documents and this execution report; no tracked source changes were introduced.

# Implementation Details

- Created [the Program Semantic Model design](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) for a standalone services/class-recovery service. It specifies automatic discovery, contextual value/type/object/tag relations, inference rules, finite fixed points, recursive matched boundary summaries, symbolic memory and bit-range fields, virtual dispatch feedback, compact persistence and query APIs.
- Added a current-code gap map for stable identities, all-graph-pinning inventory, mutable global target overlays, rendered guard strings, recursive value/memory precision, machine-data capabilities, result frontiers and exception/ABI limits.
- Added explicit Core contract/module ownership and adaptation guidance for the existing condition, SameType, field, aggregate and type-descriptor vocabulary. Proposed source files are clearly planned; no placeholder production service was created.
- Preserved [the supplied stress specification](../todo/class-recovery/RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md) byte-for-byte and documented its precedence against the user's full-rebuild decision. Added [directory navigation](../todo/class-recovery/README.md).
- Specified independent positive/negative oracles, raw-versus-summary differential checks, two reports per scenario, typed uncertainty, real Mermaid parser validation, telemetry and explanation queries.
- Inspected the current baseline report: 11 layouts, 47 accesses and 20/20 oracle fields remain, while the current visited-state counter is 134 rather than the attachment's historical 82. The plan requires explicit baseline reconciliation and does not force source grouping from old nominated candidates.

# Problems and Resolutions

- The attachment requests live incremental retraction and affected-only semantic recomputation, while the user explicitly accepts whole-model rebuilds. The plan preserves all mutation outcomes and source-graph reuse checks but defers live PSM incremental maintenance.
- The attachment's canonical mini-fixtures contain illustrative MULTIEQUAL/post-call placeholders. The plan requires actual Low P-code and decoded CFG inputs, with PHIs/effects created by the real builder rather than injected oracle SSA.
- One unconditional group relation cannot safely represent bit identity, runtime objects, source types and semantic tags. The plan separates those relations while exposing self-contained contextual group views.
- Existing stable-looking graph handles contain process-allocated revisions; the program inventory also pins shared graph bodies. Durable reference catalogs, paged metadata and graph leases are required before the scale/eviction requirements can be claimed.
- A constructor-like identity helper or shared code/table shape is not automatically proof of a common original source type. Legacy tests remain unchanged, while the new service must preserve appropriate MAY interpretations and obtain extra machine evidence for stronger equality.
- Initial large read batches exceeded output budgets. Subsequent fixture reads were split into bounded sections; no source or environment command failed. No runtime session was needed for this documentation-only architecture investigation.

# Validation

| Command/check | Result | Duration/count |
|---|---|---|
| Get-FileHash -Algorithm SHA256 on the supplied document and repository copy | Identical digest FF41BFD729D9013E1FF8344E6E75A2E2B0A1085C97C97A0B67C9679F43960588 | One comparison; each short read under 1 s |
| python build/documentation_checks/semantic_plan_check.py | First run passed: 3 documents, 36 local links/anchors, balanced fences, S1=16/S2=11/S3=14, M0-M21, L1-L11, G01-G10, P0-P12, source attachment digest | 0.326 s |
| python build/documentation_checks/semantic_plan_check.py | Final run passed after the remaining report edits: 3 documents, 40 local links/anchors, balanced fences, no trailing whitespace, all mandatory matrices and unchanged attachment digest | 0.291 s; 2 runs total |
| git status --short; git diff --check; git diff --stat | Only the new task report and planning directory are untracked; no tracked source diff or whitespace error | One final inspection; 0.320 s combined |
| Manual architecture and requirement cross-check | Covered discovery without candidates, context joins, memory epochs, packed flow, dynamic targets, nested types, tag policy, source eviction and full rebuild semantics | Completed during source/document review |
| Build/test/format/tidy | Intentionally not run: this task adds planning Markdown only | 0 runs |

The [documentation validator](../build/documentation_checks/semantic_plan_check.py) is a build-tree utility, not a product test or tracked implementation. It directly checks the new untracked Markdown, which git diff --check does not inspect. The supplied fixture is checked for byte identity rather than reformatted. The final report update changes text only and adds no new links or fenced blocks.

# Performance and Process Reflection

- The task began at 02:36:28 UTC; elapsed time through the final validation/review at 03:16:16 UTC was 39 minutes 48 seconds. Source/specification investigation and primary-reference reading took an estimated 13 minutes; drafting and reviewing the design about 23 minutes; documentation checks/report maintenance about 4 minutes. These activity estimates are based on the recorded milestones, not profiler measurements.
- Approximately 19 short repository inspection commands preceded final validation, plus five final document/status inspections and two validator runs, and two primary-source web calls. Independent reads were batched, and the long supplied document was read in bounded chunks after output truncation. Both validator runs together took 0.617 s; the other shell checks generally completed in 0.1-0.5 s. Builds, test waits and environment setup consumed no time; no command failed.
- No agents were delegated and no extra worktree, rebase, file conflict or duplicate source change occurred. Roughly one minute was lost to re-reading truncated output. A smaller initial read budget and a fixture-outline-first pass would improve the same workflow.
- Broader validation is intentionally skipped because no runtime behavior is changed. The plan defines the focused and release validation required for the future implementation rather than claiming those features/tests already exist.

# Final Outcome

- Delivered a complete implementation plan, imported mandatory fixture specification and directory navigation. The design recommends an immutable Program Semantic Model with contextual group views and evidence/constraint solving, rather than one global unconditional type union.
- All implementation milestones remain future work. No production source, runtime integration, existing test fixture or golden report was modified in this planning task. Documentation validation and the final source-diff review passed. No commit was requested or created.
