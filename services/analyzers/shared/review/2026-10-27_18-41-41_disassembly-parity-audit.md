# Shared Disassembly and Listing Parity Audit

## Scope

- **Date:** 2026-10-27 UTC
- **Reviewer:** Kilo Code
- **Reviewed source:** `C:\RE\wt\analyzer-oracle-min\re\services\analyzers\shared\src`, primarily [`../src/analyzer_context.cppm`](../src/analyzer_context.cppm) and [`../src/analyzer_types.cppm`](../src/analyzer_types.cppm).
- **Oracle:** Ghidra 12.3 `Disassembler.java`, `DisassembleCommand.java`, `InstructionDB.java`, `CodeManager.java`, `DisassemblerQueue.java`, and `ReferenceDBManager.java` under `C:\Users\Fleynaro\Desktop\GTA-5-Android\ghidra`.
- **Reviewed commit/diff:** The specified analyzer-oracle worktree source as read during this audit. No Git revision was selected; no source was edited.
- **Assumptions:** The comparison concerns analyzer-owned listing/reference state, not telemetry wrappers. Behaviors conditioned on execute-memory restrictions or a language's non-default alignment/delay-slot metadata are explicitly conditional. The Reference model's synthetic fall-through entries are treated as reference records when compared with Ghidra's `ReferenceManager`.
- **Inspected tests:** None. This was a read-only source audit confined to the requested analyzer `shared/src` plus Ghidra oracle source; regression cases below are recommendations, not executed tests.
- **Not inspected:** Decoder/Sleigh runtime implementation and language declarations, feature-specific analyzers outside `shared/src`, function body/thunk semantics assigned to another auditor, telemetry-only wrappers, and test sources/build outputs.

## Findings

### HIGH — DIS-001: Default disassembly ceiling stops at 100,000 instructions per context

- [ ] Unresolved: the native default cap permanently prevents further code insertion once reached.
- **Evidence:** `AnalysisOptions::maximum_disassembly_instructions` defaults to `100000` (`../src/analyzer_types.cppm:682`). `disassemble_flow` immediately returns when `total_disassembled_` reaches the limit (`../src/analyzer_context.cppm:3476-3479`), and its work loop also stops at that same context-lifetime total (`:3565-3568`). The budget is cumulative; a later seed cannot make progress after it is consumed.
- **Oracle:** Ghidra's `Disassembler` limits an individual instruction set (`Disassembler.java:726-728`) and continues consuming queued instruction sets (`:605-655`). `DisassembleCommand` continues processing its start ranges and any remaining seeds (`DisassembleCommand.java:217-310`). Its instruction-set batching limit does not impose this 100,000-instruction total ceiling.
- **Actual vs. expected:** A default native context cannot newly decode more than 100,000 instructions across all seeds, while the corresponding Ghidra command can continue in bounded batches. Reaching the cap leaves later work unprocessed even though repeated `disassemble_flow` calls return zero.
- **Impact:** A larger executable can remain materially undisassembled by default. This is especially significant against the project's 10-million-instruction planning baseline. The cap may be an intentional workload policy, but it is not Ghidra's listing contract and should not silently present a partial listing as complete.
- **Reproduction:** Set or retain the default option; submit enough independent mapped instruction seeds to exceed the cap; then submit a later valid seed. The final seed cannot add an instruction once the cumulative counter reaches 100,000.
- **Root cause:** The resource limit is enforced as a permanent context-lifetime admission limit rather than a bounded batch budget with continuation.
- **Minimal recommendation:** In `AnalysisContext`, make the work budget resumable across flow batches and preserve unfinished targets for a later pass. If a hard total cap is an intentional product policy, expose/report partial completion explicitly and document the divergence instead of implying Ghidra-equivalent full listing.
- **Regression recommendation:** Use a small configured cap in a focused test; verify that the first batch returns with pending work and a subsequent batch can decode the next valid seed without re-decoding completed instructions. Also cover explicit reporting when an opt-in hard total cap is exhausted.
- **Regression risk:** Resuming must not mark partially expanded instructions complete or reorder deferred call targets ahead of branch/fall-through work. The current code already rolls back provisional expansion marks on incomplete traversal (`:3622-3638`); retain that invariant.

### MEDIUM — DIS-002: Flow-reference creation is incorrectly gated by decode eligibility

- [ ] Unresolved: valid mapped flow references can be lost when the target is not decode-eligible.
- **Evidence:** `define_instruction` resolves a concrete flow target, then only adds its flow relation in the `target && can_disassemble(*target)` branch (`../src/analyzer_context.cppm:3767-3787`). `can_disassemble` means mapped-and-executable when `restrict_disassembly_to_execute_memory` is enabled (`:3402-3407`). A matching structured operand reference is skipped earlier (`:3743-3746`).
- **Oracle:** `CodeManager.addReferencesForInstruction` obtains prototype flow addresses and adds each memory flow reference (`CodeManager.java:2621-2622`, `:2670-2687`). Execute/initialized-memory restrictions are enforced while traversing/disassembling blocks, not by deleting the reference from the instruction (`Disassembler.java:914-917`, `:948-950`).
- **Actual vs. expected:** With execute-memory restriction enabled, a direct call/jump to an address mapped in a non-executable PE region can have no native flow reference at all. Ghidra retains the flow reference while declining to disassemble the destination. The same loss occurs when the target's operand-derived flow reference was skipped by target equality.
- **Impact:** Cross-reference, call-target, and downstream reference-driven analysis cannot observe a valid mapped destination merely because it is not eligible for code decoding.
- **Reproduction:** Decode a direct flow instruction whose target lies in a mapped non-executable region with execute-only restriction enabled. Compare the source's outgoing references; Ghidra retains the flow edge, while native rejects the target in `can_disassemble` before adding it.
- **Root cause:** The code reuses a traversal-permission predicate as a reference-validity predicate.
- **Minimal recommendation:** In `define_instruction`, create a Ghidra-like flow relation whenever the decoded destination is a representable memory address; keep `can_disassemble` solely on worklist admission. Preserve the deliberate IAT/external-symbol special case separately.
- **Regression recommendation:** Add a mapped non-executable destination fixture. Assert that the source relation exists, the target instruction is not decoded under execute-only restriction, and disabling that restriction permits traversal without duplicating the relation.
- **Regression risk:** Avoid turning non-executable data/IAT destinations into decode work; relation retention and target admission must remain separate decisions.

### MEDIUM — DIS-003: Operand-associated flow references lose their operand identity

- [ ] Unresolved: matching flow references lose the originating operand index.
- **Evidence:** For an instruction operand whose resolved address equals the concrete flow target, the native operand loop skips it (`../src/analyzer_context.cppm:3743-3746`). The subsequently added control-flow `Reference` is constructed with `operand_index = std::nullopt` (`:3781`).
- **Oracle:** Ghidra examines operand representation addresses first and calls `getOperandMemoryReferenceType`; when an operand flow address matches the prototype flow target, it adds that reference with the actual `opIndex` and removes that target from the later mnemonic-flow pass (`CodeManager.java:2624-2645`, `:2775-2786`). Only flow addresses not consumed by an operand are added as mnemonic references (`:2670-2687`).
- **Actual vs. expected:** When Sleigh exposes a direct branch/call destination as a structured memory/address operand, the native flow edge is mnemonic-scoped, whereas Ghidra's is operand-scoped.
- **Impact:** Operand-address lookup and per-operand cross-reference behavior differ; consumers cannot associate the native flow with the destination operand even though the decoded operand identified it.
- **Reproduction:** Decode a direct branch or call whose structured operand address is the same mapped address as `flow.target`; compare the outgoing reference's operand index with Ghidra's `Reference.getOperandIndex()`.
- **Root cause:** Native discards the matching operand relation and reconstructs an unscoped flow edge instead of carrying the matched operand index into the flow reference.
- **Minimal recommendation:** Resolve and retain the matching flow operand index during operand-reference classification; use it for the flow edge, and fall back to mnemonic scope only when no operand represents that flow target.
- **Regression recommendation:** Cover a direct operand-target branch and call, asserting operand index, kind, and that there is one Ghidra-equivalent flow relation. Include a non-operand flow target to preserve mnemonic fallback.
- **Regression risk:** Multiple operands may encode the same destination; match Ghidra's first/ordered operand behavior and avoid creating duplicate edges.

### MEDIUM — DIS-004: Reference identity and replacement do not follow `ReferenceManagerDB`

- [ ] Unresolved: native permits same-location multi-kind relations where Ghidra canonicalizes/retypes the reference.
- **Evidence:** Native duplicate identity includes `(source, target, kind, operand_index, stack_offset)` (`../src/analyzer_context.cppm:95-99`, `:4813-4855`). Ghidra looks up an existing relation by `(from, to, opIndex)` and combines compatible reference types, replacing incompatible types while preserving primary state (`ReferenceDBManager.java:351-380`; type combination at `:300-348`).
- **Concrete case:** Native `define_instruction` adds a call relation with no operand index and separately adds an explicit fall-through relation whenever the call has fall-through (`../src/analyzer_context.cppm:3781-3793`). For a `CALL` whose target is its next instruction, both records have the same source, destination, and absent operand index; their different kinds make them distinct native identities. Ghidra stores the flow relation through `CodeManager.addReferencesForInstruction` (`CodeManager.java:2670-2687`) and exposes ordinary fall-through through `InstructionDB.getDefaultFallThrough`/`getFallThrough` (`InstructionDB.java:258-273`), not as a second default reference.
- **Actual vs. expected:** The native reference vector can retain multiple kinds for a source/destination/operand tuple where Ghidra's manager has one relation with a selected/combined type. It also represents default call fall-through both in `Reference::fallthrough` and as a separate `ReferenceKind::fallthrough` relation in the concrete case above.
- **Impact:** Reference counts, type selection, primary operand/reference behavior, and graph consumers can differ. A `CALL next` sequence (a valid instruction idiom) is a direct reproducer for the duplicate projection.
- **Root cause:** Native uses a richer multi-kind edge identity and models implicit fall-through inside the same canonical reference collection; Ghidra's `ReferenceManager` canonicalizes by location/operand and resolves types.
- **Minimal recommendation:** Keep synthetic CFG/fall-through edges outside the canonical Ghidra-reference identity, or define a normalization/replacement step that keys Ghidra-compatible references by source/destination/operand and applies type precedence. Keep any intentional multi-edge analysis graph as a separate relation layer.
- **Regression recommendation:** Add same-tuple relations with differing flow/data kinds and assert Ghidra-equivalent replacement/type precedence. Add direct `CALL next` and verify the canonical reference view has one flow reference while caller continuation remains represented in instruction/CFG semantics.
- **Regression risk:** Existing flow repair and CFG code consumes explicit fall-through records. Separate its derived-edge representation before changing canonical reference storage so no continuation path is lost.

### MEDIUM — DIS-005: Flow traversal omits Ghidra's instruction-alignment gate

- [ ] Unresolved: non-align-1 languages can follow invalid unaligned flow destinations.
- **Evidence:** The native `disassemble` and `disassemble_flow` paths check mapping/executability and byte/code-unit overlap but do not query an instruction alignment or reject an unaligned flow destination (`../src/analyzer_context.cppm:3402-3457`, `:3593-3610`).
- **Oracle:** Ghidra sets `instAlignment` from the language (`Disassembler.java:288-290`) and checks each flow destination modulo that alignment before queueing it; an unaligned target records a `FLOW_ALIGNMENT` instruction error and is not followed (`Disassembler.java:1295-1317`).
- **Actual vs. expected:** For a language with instruction alignment greater than one, a mapped direct flow target at a non-aligned offset can enter the native worklist and be decoded if the decoder accepts it. Ghidra rejects that traversal and reports the alignment conflict. This does not affect align-1 languages.
- **Impact:** The native listing may contain instructions reached from invalid control-flow boundaries and omit Ghidra's diagnostic.
- **Root cause:** Flow traversal has no access to or check for the selected language's instruction-alignment contract.
- **Minimal recommendation:** Make the selected instruction alignment available to `AnalysisContext` and gate flow-target worklist insertion with the same modulo rule; preserve the flow reference itself, since Ghidra records prototype references independently of successful traversal.
- **Regression recommendation:** With a test language/context having alignment greater than one, emit an otherwise valid direct flow to an unaligned mapped address; assert no target instruction is defined and a flow-alignment diagnostic is retained. Keep an align-1 case as control.
- **Regression risk:** Do not apply the check to arbitrary analyzer-supplied data addresses or x86 align-1 code; scope it to decoded flow destinations.

### MEDIUM — DIS-006: The shared path does not materialize delay-slot instruction groups

- [ ] Unresolved: selected delay-slot languages have no corresponding group decode/commit path in the shared context.
- **Evidence:** Native `disassemble(address)` decodes one `sleigh_runtime::Instruction` and calls `define_instruction` for that one record (`../src/analyzer_context.cppm:3422-3457`); `define_instruction` indexes one instruction extent and its own references (`:3651-3800`). There is no delay-slot parse, instruction tag, group extent, or group insertion path in the audited module.
- **Oracle:** Ghidra reads prototype delay-slot byte count, parses each subsequent slot instruction in delay context, detects nested slots, and adds the instructions to the same block (`Disassembler.java:1244-1271`, `:1340-1412`). `CodeManager.addInstructions` validates the complete delay-slot group and inserts its slots in reverse order (`CodeManager.java:450-529`). It also repairs/skips conflicting delay-slot code units (`:329-358`).
- **Actual vs. expected:** For a selected language/prototype with nonzero delay-slot bytes, the shared path has no implementation corresponding to Ghidra's required group parsing and insertion. The audit did not inspect the decoder's language declarations, so this finding is conditional on such a language being selected; no claim is made that every PE language has delay slots.
- **Impact:** A control transfer can be represented without its architectural delay-slot instructions and their grouped listing/conflict semantics.
- **Root cause:** Delay-slot metadata and scheduling are not consumed in the shared analyzer listing path.
- **Minimal recommendation:** Either add a delay-slot-aware decode result and group-level commit in `AnalysisContext`, including the whole-group overlap/memory checks, or explicitly reject delay-slot languages at analyzer-context construction until supported.
- **Regression recommendation:** Use a delay-slot SLA with a transfer plus one or more slots; compare committed addresses, slot tags, total group bounds, flow continuation, and overlap rejection with Ghidra. Add a nested-slot/missing-bytes case.
- **Regression risk:** Group insertion must preserve flow context across slots and must not allow a branch target into a slot to silently overwrite unrelated listing state.

### LOW — DIS-007: Overlap rejection drops Ghidra's conflict outcome

- [ ] Unresolved: overlap/prototype conflicts have no structured native outcome.
- **Evidence:** `disassemble` returns `false` when the candidate start is occupied/offcut or its decoded interval intersects a neighbor (`../src/analyzer_context.cppm:3422-3457`). The flow loop places an undecodable/rejected address in a local set and continues without publishing a code-conflict record (`:3554-3583`).
- **Oracle:** Ghidra records code-unit/offcut and inconsistent-prototype conflicts on `InstructionBlock` (`Disassembler.java:919-932`, `:1028-1065`; `CodeManager.java:360-385`). `DisassemblerQueue.instructionSetAddedToProgram` forwards conflicts to the error handler (`DisassemblerQueue.java:208-218`), and `Disassembler.markInstructionError` retains configured diagnostics/bookmarks (`Disassembler.java:1446-1495`).
- **Actual vs. expected:** Both implementations avoid committing conflicting code, but the native shared path exposes only a boolean rejection and loses the conflict class/source/context evidence that Ghidra carries. Ghidra bookmark emission is itself conditional on its bad-instruction marking option.
- **Impact:** Callers cannot distinguish ordinary decode failure from an instruction overlap or conflicting prototype, and there is no equivalent conflict diagnostic for downstream analysis/UI.
- **Root cause:** The decode/define API reports insertion success only and has no structured conflict result.
- **Minimal recommendation:** Return or emit a bounded conflict category and involved address/source from the local disassembly path; keep diagnostic persistence opt-in if the project does not want Ghidra bookmarks.
- **Regression recommendation:** Test an offcut flow target and a newly decoded instruction spanning a later existing instruction. Verify rejection remains non-destructive and the structured outcome identifies the conflict.
- **Regression risk:** Preserve the current no-overwrite behavior; adding diagnostics must not make flow traversal replace existing instructions.

## Verified Strengths

- Normal disassembly rejects predecessor offcuts and decoded extents overlapping a later instruction using ordered-neighbor checks, with exact interval fallback after permissive overlapping insertion (`../src/analyzer_context.cppm:3422-3457`).
- Instruction definition rejects existing data overlap before insertion (`../src/analyzer_context.cppm:3657-3673`).
- Direct calls are deferred in sorted target order until branch/fall-through work drains, matching Ghidra's separate ordered call-seed treatment (`../src/analyzer_context.cppm:3486-3490`, `:3531-3534`, `:3593-3604`; `DisassemblerQueue.java:227-245`).
- Imported IAT destinations intentionally avoid local byte traversal so external symbol resolution can supply richer call relations (`../src/analyzer_context.cppm:3771-3775`). This is not reported as a discrepancy.
- When call flow is represented, the native call relation stores its continuation address (`../src/analyzer_context.cppm:3781-3784`), allowing consumers to recover return-site information even though native also emits a separate synthetic fall-through record.

## Severity Summary

- **Critical:** No findings.
- **High:** DIS-001.
- **Medium:** DIS-002, DIS-003, DIS-004, DIS-005, DIS-006.
- **Low:** DIS-007.

## Validation

- Manually compared source branches at the cited locations in the specified analyzer worktree and Ghidra 12.3 tree.
- No build, test, static-analysis, RPC, or CLI command was run, as required by the user.
- All regression cases in findings are recommendations and remain unverified.

## Areas Not Inspected and Residual Risks

- Whether selected PE machine/SLA combinations expose delay-slot or instruction-alignment requirements must be checked against decoder/language source in a separately scoped audit.
- The worklist's external-seed scheduling, analyzer-specific reference producers, and function-body use of synthetic fall-through relations can alter downstream effects; these were not audited beyond the shared-context boundary.
- Reference primary-state parity is not represented by an explicit field in the shared `Reference` record (`../src/analyzer_types.cppm:267-285`); UI/API impact requires a consumer-level audit.
- No runtime reproduction or test established the listed source-level cases.

## Unresolved Questions

- Is the 100,000 instruction limit an intentional product completeness policy, or only a processing-batch bound that should permit continuation?
- Does the current supported PE/Sleigh language set include any delay-slot language or alignment greater than one?
- Should synthetic CFG fall-through edges share storage with canonical `ReferenceManager` relations, or be exposed through a separate graph API?
