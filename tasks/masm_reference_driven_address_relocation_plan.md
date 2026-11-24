# Reference-Driven MASM Address Relocation Plan

## 1. Goal and Scope

Implement the first compileability-focused address relocation support in the existing MASM materialization pipeline. Generated `.asm` companions should preserve the current decoded instruction stream while replacing only reference-proven address operands with names or image-relative expressions that MASM and the MSVC x64 linker can resolve.

The plan is based on the grouped evidence in [the absolute-address case inventory](2026-11-23_23-27-59_masm_absolute_address_case_inventory.md) and the user's attached relocation proposal. It treats all cases in that inventory as required examples.

The initial scope is deliberately narrow:

- Keep every decoded instruction, its order, mnemonic, operand count, register selection, index, scale, and width. Do not insert, delete, reorder, or emulate instructions.
- Continue the current reference-driven substitution path in the existing MASM renderer and source RPC. Do not add a separate assembly-analysis subsystem, general-purpose address IR, CFG/SSA engine, or new instruction decoder.
- Use references attached to an instruction as the evidence that an operand's number is an address. Do not reinterpret arbitrary numbers as addresses because they resemble a VA, RVA, or fall within a PE range.
- Use the exact MSVC C++ linker name already resolved for a global or function. Do not add `extern "C"` or invent display-name aliases.
- Prefer `__ImageBase` for a proven image-base anchor and `IMAGEREL` for proven image-relative references such as global displacements and jump-table entries.
- Emit data records for relocated jump tables where needed. Such records do not add machine instructions to the function.
- Optimize for MASM assembly and EXE linking. Runtime equivalence is not an acceptance criterion for this foundation milestone.

## 2. Repository Evidence and Current Integration Point

The inventory records 355 generated `.asm` files and 28 `[1400` matches from the migration sample. The examples fall into image-base anchors, image-base-relative global accesses, direct addresses into globals, direct pointers to named metadata, and direct pointers whose exact global owner is not evident from local assembly alone.

The current shared renderer is [masm_materialization.cppm](../services/source_materialization/src/masm/masm_materialization.cppm). It accepts bounded instruction/global snapshots, uses `Instruction.references`, and currently replaces exact address literals with local labels or decorated function/global names. The backend gathers references and their targets in [backend_source_rpc_masm.cppm](../runtime/rpc/backend_source_rpc_masm.cppm). Extend those existing contracts and paths rather than introducing a parallel pipeline.

The principal change is to make the current substitution capable of representing an address expression, not just replacing one complete numeric literal with a symbol. The backend should resolve the existing reference to a symbol owner/addend or a local label; the renderer should patch only the matching operand span and collect the declarations/data records required by that patch.

## 3. Invariants and Address-Evidence Rules

### 3.1 A reference is required

A numeric token is eligible only when an existing reference from that instruction identifies the same target address or the corresponding fixed address component of a proven image-base expression. Comments such as `; __pioinfo` and `; switchD::...` help explain the evidence, but comments alone never authorize a rewrite.

For example:

- `LEA RAX, [1400171F8h]` may be rewritten only if that instruction has a reference whose target is exactly `0x1400171F8`.
- `LEA R8, [140000000h]` may be rewritten as an image-base anchor only if its reference resolves to the PE preferred image base.
- `[R8 + R13*8h + 185B0h]` may use a global name only if `R8` is proven to hold the new image base and an instruction reference identifies the static target `preferred_image_base + 0x185B0` (the dynamic index is not part of the static reference target).
- A constant with no matching reference remains a constant. If the untouched operand cannot be assembled, emit a compileability diagnostic rather than guessing.

Do not infer address meaning from numeric range, apparent alignment, a nearby comment, nearby symbols, or the fact that some other instruction references a similar value.

### 3.2 Symbol ownership and interior addends

Resolve the exact target address in the same address space as the reference. Prefer an exact global start. For an interior address, use the closest preceding global start only when its known, non-overflowing storage extent contains the target:

`owner.start <= target < owner.start + owner.size`

The rendered addend is `target - owner.start`. This supports a global's start, a structure field, and an array element without creating a fake symbol per field or element.

Keep this lookup bounded. Batch the unique referenced targets for a materialized source file, then use the existing indexed symbol/global projection to find exact or immediately preceding candidates and their extents. Do not load all globals into RAM. If the nearest candidate does not contain the target, has unknown/zero size, belongs to another address space, or conflicts with an overlapping/aliased candidate, do not walk an unbounded history of earlier symbols. Mark the owner unresolved and use the proven-image fallback below when valid.

For aliases at the same start address, select a canonical linker identity only when the existing symbol/reference data establishes the alias relationship and the storage extent agrees. Otherwise treat the owner as ambiguous. The renderer must use the owner's exact MSVC decorated `link_name`; `display_name` is for comments only.

### 3.3 Proven-image fallback

When a reference proves a direct address is inside the original PE image but no global owner can be established, an optional compileability fallback is to render the target as `__ImageBase + RVA`, where `RVA = referenced_VA - original_preferred_image_base` from project metadata. This is allowed only for the exact referenced address and a verified image-backed address range. It is not a guessed symbol and does not claim that the new executable preserves the old section layout or runtime meaning.

For an image-base register already proven in the current function, an existing in-range RVA displacement may remain a numeric RVA when no symbol owner is known. It is already relocatable with respect to the current `ImageBase` register and does not encode the old preferred VA. Prefer `IMAGEREL symbol` whenever a global or table label is known.

If neither a named owner nor a valid image-relative form exists, leave the instruction untouched and make the artifact not compile-ready if that operand is not accepted by MASM. Never fall back to `DB` for an instruction.

## 4. Minimal Pipeline Changes

### 4.1 Reference resolver in the current backend flow

For each source artifact, keep the existing bounded capture of functions, instructions, and references. Extend the existing resolver to attach the minimal additional facts needed for expression substitution:

- exact reference target address and address space;
- resolved exact linker symbol name when known;
- containing global's start and storage size when an interior address is proven;
- computed non-negative byte addend;
- whether the instruction reference is to a local branch label, a direct data address, an image-base anchor, or a table-entry target;
- for a proven table, its table start and ordered target labels, with the source slot address for each entry.

This is metadata on the existing resolved reference/input path, not a new address-analysis IR. Reuse `ResolvedReference`, `Instruction.references`, `Input.globals`, current symbol-name resolution, and the existing per-source materialization lifecycle wherever possible. A small optional owner/addend/table descriptor is preferable to a generic `AddressKind` framework.

Batch candidate-owner lookups for unique reference targets. Query only needed symbol fields and ranges, backed by the existing address index. Keep query cost proportional to referenced targets, not the total symbol count. If the current schema does not expose indexed predecessor/extent lookup, add the smallest query API/index that supports it and measure its plan; do not build a project-wide in-memory interval map at project open.

### 4.2 Existing renderer: exact operand-span substitutions

Extend the current renderer's address replacement helper so it can patch a complete address operand or only the fixed displacement in a supported memory operand. It must use token/operand boundaries; a substring match must not replace digits inside another literal, a symbol, or a comment.

For the first milestone, support only the forms present in the inventory:

1. `LEA reg, [absolute_va]` for image base or a direct symbol/interior address.
2. Explicit memory operands with a proven image-base register, optional index and scale, and a fixed displacement, such as `[R8 + R13*8h + 185B0h]`.
3. Existing direct memory-address references where the exact target can be replaced by a symbol expression without changing the instruction.
4. `DD IMAGEREL local_label` records for proven image-relative jump-table entries.

Preserve every non-target operand character where practical, and always preserve the instruction's mnemonic, width qualifiers, registers, scale, and instruction boundary. If the current textual form cannot be parsed with confidence, do not partially rewrite it; emit a diagnostic and keep the original line.

### 4.3 Tiny image-base register fact in the existing render walk

The global-array example needs one small fact: a register loaded with the referenced image base can be recognized at a later instruction. Track this inside the existing per-function instruction emission walk; do not create a separate analysis module.

- Set `register -> ImageBase` only for a `LEA register, [preferred_image_base]` whose own instruction reference proves that exact base.
- Preserve the fact through ordinary instructions that do not write that register.
- Kill the fact when the register is written by any unrecognized instruction, at an unknown/ambiguous control-flow join, or across a call unless the implementation can prove preservation under the target ABI. A conservative kill is preferred to a speculative rewrite.
- Use existing branch references and instruction boundaries to avoid carrying a sequential fact into a label that is an alternate control-flow entry. Do not implement general data-flow or SSA.
- Keep the tracker limited to the registers in the current function. Release it when the function is rendered.

The inventory's ImageBase anchors are followed by ordinary instructions and global accesses; the conservative straight-line rule covers these without building a project-wide or per-function CFG subsystem.

## 5. Rendering Rules

### 5.1 Image-base anchor

Input:

```asm
L_ram_14000a352:
LEA R8, [140000000h]
```

When the instruction's own reference proves that the literal is the original preferred image base, render:

```asm
EXTERN __ImageBase:BYTE

L_ram_14000a352:
LEA R8, [__ImageBase]
```

Emit the `EXTERN` once per file and only when used. Preserve case with the renderer's existing `OPTION CASEMAP:NONE`. The target must remain an external linker-provided image-base symbol; do not materialize it as a local data object.

### 5.2 Exact global start and interior field/element

For an exact global start, use the global's MSVC linker name. For a referenced interior address, use the owner plus a byte addend:

```asm
; reference proves 0x1400171F8 belongs to acrt::initial_multibyte_data
LEA RAX, [?initial_multibyte_data@acrt@@3Umultibyte_data@crt@@A + 1F8h]
```

The inventory's `0x1400171F8` and `0x1400172F9` are two offsets into `acrt::initial_multibyte_data`. The resolver must compute each addend from the owner's exact start and verify containment. The plan's additional field example, `0x1400171F8` within a `g_state` object beginning at `0x140017000` with size `0x400`, follows the same rule and produces `g_state + 1F8h`.

Do not infer a field's type, name, or layout. The global definition must still provide at least the original storage extent when the goal is to preserve that object's addressable range. If it does not, compileability can still be achieved with a named relocation, but runtime equivalence is not claimed.

For a reference-proven direct absolute pointer with no known owner, use the `__ImageBase + RVA` fallback only when the address belongs to the image and the expression assembles in the original instruction form. Keep the original instruction mnemonic and operands otherwise.

### 5.3 Image-base-relative global arrays

Inventory example:

```asm
LEA R8, [140000000h]
...
; __pioinfo
MOV RAX, qword ptr [R8 + R13*8h + 185B0h]
```

When the instruction reference resolves the static target to `__pioinfo`, emit:

```asm
LEA R8, [__ImageBase]
...
MOV RAX, qword ptr [R8 + R13*8h + IMAGEREL __pioinfo]
```

If the referenced address lies inside the global rather than at its start, use `IMAGEREL __pioinfo + addend` in the displacement. Preserve the dynamic index, scale, and access width. The same rule applies to `module_handles_2` and any other indexed global access in the inventory; the reference target and owner decide whether an absolute displacement denotes a global or something else.

Do not transform an unrelated numeric index, mask, or constant just because its value resembles an RVA. The exact reference to the static address component and the proven ImageBase register fact are both required.

### 5.4 Jump-table relocation

Inventory example:

```asm
LEA RDX, [140000000h]
; switchD::n_1400011f9::switchdataD_140001234
MOV ECX, dword ptr [RDX + RAX*4h + 1234h]
ADD RCX, RDX
JMP RCX
```

The current case has eight four-byte entries, with `CMP ECX, 7` and references/labels for `caseD_0` through `caseD_7`. Confirm each entry slot and its target from existing reference rows; use the code-address-to-label mapping already used by the renderer. Do not reconstruct entries from comments alone or use only the number of unique destinations, since duplicate destinations, gaps, and default entries must retain their slot order.

Emit one private table in the MASM read-only data section (the chosen directive must be verified to produce `.rdata` in the object file):

```asm
.const
_recode_jt_140001234 LABEL DWORD
    DD IMAGEREL L_ram_1400011f9_case_0
    DD IMAGEREL L_ram_1400011f9_case_1
    DD IMAGEREL L_ram_1400011f9_case_2
    DD IMAGEREL L_ram_1400011f9_case_3
    DD IMAGEREL L_ram_1400011f9_case_4
    DD IMAGEREL L_ram_1400011f9_case_5
    DD IMAGEREL L_ram_1400011f9_case_6
    DD IMAGEREL L_ram_1400011f9_case_7
.code
```

Names above illustrate the intent; implementation must reuse actual label names returned by the existing label map. In the existing load instruction, replace only the fixed table displacement:

```asm
MOV ECX, dword ptr [RDX + RAX*4h + IMAGEREL _recode_jt_140001234]
```

Keep `ADD RCX,RDX` and `JMP RCX` byte-for-byte as instruction lines. The four-byte table entry is an RVA because the code adds the image base after loading it. This encoding is valid only when the existing references and use pattern establish that interpretation. If a table uses signed table-relative offsets or absolute VA entries, do not emit `DD IMAGEREL` by assumption; either add a separately proven same-width encoding later or report it unresolved.

Collect entries by a bounded range query over the table's referenced slots (or equivalent existing reference rows), sorted by source slot address. Validate that each slot has exactly one supported target, that entry width is four bytes, that the entire table range is known, and that every target is a label in the same generated translation unit. Deduplicate the emitted table only when the same source range and ordered targets are proven. A missing, ambiguous, cross-file, or unsupported entry prevents this table rewrite; never invent a label. Emit a single file-level `END`, not one `END` per table.

### 5.5 Other direct data and metadata pointers from the inventory

Apply the same reference-first owner resolution to all remaining groups; do not create special cases based solely on comments or proximity.

| Inventory evidence | Required treatment |
|---|---|
| `140013A00h`, annotated `_rdataCastGuardVftablesA` | Resolve an exact or containing global from the instruction reference; use its decorated symbol and addend. If no owner is proven but the reference is image-backed, use `__ImageBase + RVA`. |
| `1400153E8h`, annotated `_TI2_AVbad_exception_std` | Treat as a direct metadata pointer. Use the exact referenced global owner or the proven-image fallback; keep the original `LEA` and following instructions. |
| `140017A30h`, passed around `__std_type_info_compare` | Resolve the LEA's target independently of the nearby function call. Do not infer ownership from the call target. |
| `140018030h`, then used as `[RCX + RAX]` for indexed writes | Treat the LEA as a direct data-base pointer; resolve its referenced object/addend and leave the later indexed write unchanged. |
| `14000D31C`, `14000D2E8`, `14000D300` paired with string-global arguments; `140010F08` and `140010F20` in similar helper/API setup | Resolve each instruction reference separately. A nearby string global does not prove that the companion address belongs to the same object. Use a named owner, then proven-image RVA fallback. |
| `140017828h` near `_iob` and `__pioinfo` | Resolve only from the exact address's reference and global extent. Proximity to `_iob` or `__pioinfo` is not sufficient. |
| `module_handles_2` and other indexed data access using ImageBase plus index and RVA | Use the same image-base fact and `IMAGEREL owner [+ addend]` displacement as `__pioinfo`; do not classify it as a switch unless table references and indirect branch use prove a jump table. |

This matrix covers the remaining inventory cases while preserving one implementation rule: reference target, symbol extent, and operand form determine the rendering.

## 6. MASM/COFF and Linker Constraints

`IMAGEREL expression` produces an image-relative offset/RVA and is available for COFF object output according to the [MASM operator reference](https://learn.microsoft.com/en-us/cpp/assembler/masm/operator-imagerel?view=msvc-170). The PE/COFF specification defines x64 `IMAGE_REL_AMD64_ADDR32NB` as a 32-bit address without the image base (an RVA) ([PE format](https://learn.microsoft.com/en-us/windows/win32/debug/pe-format)). These facts support the intended table and displacement model, but they do not prove every exact MASM operand grammar used above. A mandatory assembler fixture must verify the exact syntax before implementation relies on it.

The fixture must assemble and link all of these exact forms with the project's pinned MSVC toolchain:

```asm
EXTERN __ImageBase:BYTE
EXTERN ?global@@...:BYTE

.code
LEA R8, [__ImageBase]
LEA R9, [__ImageBase + 171F8h]
LEA RAX, [?g_state@@3HA + 1F8h]
MOV R10, QWORD PTR [?g_state@@3HA]
MOV RAX, QWORD PTR [R8 + R13*8 + IMAGEREL ?g_state@@3HA]

.const
_recode_jt LABEL DWORD
    DD IMAGEREL local_case_0
    DD IMAGEREL local_case_1
.code
```

Replace the illustrative decorated spelling above with a valid MSVC C++ linker name generated by the pinned compiler, then define that symbol from a separate fixture object so the link validates an actual external. Inspect assembler and linker diagnostics plus the generated COFF relocations/section names. In particular, verify: `LEA` to `__ImageBase` and `__ImageBase + RVA` use supported relocations; direct external `LEA` and memory operands preserve their intended address form; the `IMAGEREL` expression is accepted in an indexed memory displacement; decorated external data references preserve case and name; `DD IMAGEREL local_label` links across `.code` and read-only data; and `.const` emits the intended `.rdata` section. If any exact form fails, adjust the operand spelling or section directive while preserving the instruction stream. Do not declare support based only on the MASM operator's documented meaning.

`ml64.exe` assembles x64 MASM files into object files that are then linked with C++ objects, as described in [MASM for x64](https://learn.microsoft.com/en-us/cpp/assembler/masm/masm-for-x64-ml64-exe?view=msvc-170). `EXTERN` is the mechanism to declare unresolved symbols in MASM ([EXTERN directive](https://learn.microsoft.com/en-us/cpp/assembler/masm/extern-masm?view=msvc-170)). Microsoft documentation also demonstrates the linker-provided `__ImageBase` symbol as the current module base ([QueryOptionalDelayLoadedAPI example](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi2/nf-libloaderapi2-queryoptionaldelayloadedapi)).

Use the current external-declaration emitter and exact MSVC decorated names. Declare `__ImageBase` once per file only when an emitted expression uses it. Do not generate C++ declarations or `extern "C"` wrappers. Keep each `.asm` file independently assemblable and do not add `INCLUDE` directives.

## 7. Compileability and Diagnostics Contract

For every instruction targeted by a rewrite, the materializer must record that the original instruction count and sequence were preserved. A successful address rewrite must not silently hide an unresolved owner or an unsupported MASM expression.

Diagnostics should distinguish at least:

- no reference for an address-looking numeric token (leave unchanged; no inference);
- reference target does not match the parsed operand's static address;
- no containing global/extent or ambiguous overlapping owner;
- ImageBase register not proven at this instruction;
- jump table has missing/ambiguous entry references, unsupported width/encoding, or a target without a local label;
- required MASM relocation syntax fails the toolchain fixture;
- unresolved absolute operand remains and makes the artifact not compile-ready.

Keep diagnostic comments before the corresponding instruction block using the current output formatting convention. Use readable symbol names in comments where useful, but use decorated `link_name` in the actual assembler expression. The output's `compile_ready` flag must remain false if an unresolved operand is known to be rejected by the supported MASM toolchain.

## 8. Test and Acceptance Plan

### 8.1 Unit tests

Extend the existing MASM materialization tests in [masm_materialization_tests.cppm](../services/source_materialization/tests/masm/masm_materialization_tests.cppm) for deterministic operand substitution:

- referenced ImageBase `LEA` becomes `LEA reg,[__ImageBase]`; the same literal without a reference is untouched;
- exact global address uses the decorated linker name;
- interior targets from the two `acrt::initial_multibyte_data` references preserve the original `LEA` and calculate byte addends from an explicit fixture owner address; separately verify the user's `g_state` example resolves to `g_state + 1F8h`;
- direct global reads/writes preserve `MOV`/other mnemonic, access width, and the exact memory semantics;
- ImageBase-plus-index global access rewrites only the fixed displacement to `IMAGEREL symbol [+ addend]`, preserving base/index/scale;
- table entries emit ordered `DD IMAGEREL L_case_n` data records, and only the table-load displacement changes;
- duplicate destinations, default slots, aliases, overflow, zero-size objects, missing references, mismatched targets, and unknown register facts are either handled deterministically or rejected with a diagnostic;
- the number and order of emitted machine-instruction lines equal the captured instruction stream.

### 8.2 Integration tests

Add focused integration coverage for backend reference/symbol resolution and generated output:

- batch-resolve references against exact globals and nearest-predecessor global extents without scanning unrelated project globals;
- verify that a target in a symbol interior resolves to `owner + addend`, while a target outside its nearest candidate uses only a reference-proven image fallback or remains unresolved;
- verify the switch table's entry references are read as a bounded address range and map to existing local labels;
- rename a global and regenerate its `.cpp` companion; the `.asm` uses the updated decorated symbol and no stale prior spelling;
- confirm a reference-free numeric constant is not rewritten and cannot create an `EXTERN`.

### 8.3 MASM toolchain fixture

Before enabling each form, assemble and link the exact fixture from Section 6 with `ml64.exe` and the same x64 linker configuration used by the project. This fixture is a compileability gate, not a runtime equivalence test. Keep it as a gtest integration test only if the repository test harness can invoke the pinned toolchain deterministically; otherwise document it as a dedicated build/integration validation command and still run it during implementation.

### 8.4 Manual migration end-to-end gate

Retain the previously requested manual E2E acceptance gate for `dev:extension:migration`. This is a hand-run workflow, not a gtest:

1. Launch `pnpm run dev:extension:migration` and decompile all functions so current `.asm` companions are regenerated.
2. Configure `materialized_sources.json.in` to include all required `.h` files, non-function `.cpp` files, and function `.asm` companions. Exclude the decompiled `recode/functions/*.cpp` function definitions to avoid compiling the failed C++ reconstructions alongside their MASM replacements; retain headers where they provide declarations.
3. Compile/link the configured materialized sources into the migration EXE.
4. Fix every MASM/C++ compile or linker error found in this configured build and repeat until the EXE links cleanly.
5. Record the generated-source list and exact build result. Do not claim runtime equivalence; this gate proves compilation/linking only.

Keep unit/integration checks in gtest and do not automate this manual migration E2E inside gtest.

## 9. Phased Implementation Sequence

1. **Toolchain proof:** Add a tiny hand-authored ML64 fixture for `__ImageBase`, symbol-plus-addend `LEA`, `IMAGEREL` indexed displacement, and `DD IMAGEREL` local case entries. Confirm COFF relocations and `.rdata` output. Resolve syntax uncertainties before editing the renderer.
2. **Reference metadata:** Extend the current backend resolver with bounded exact/predecessor owner lookup and per-reference owner/addend information. Add indexed, batched query coverage where the current projection lacks a needed access pattern. Keep current reference IDs and label mapping authoritative.
3. **Operand replacement:** Extend the existing MASM renderer to patch supported operand spans, collect only actually used externals, render `__ImageBase` once if needed, and preserve instruction boundaries/order. Add unit cases for exact globals and interior addresses.
4. **ImageBase-relative accesses:** Add the minimal per-function register fact to the existing instruction walk; resolve indexed memory operands from their exact reference targets and rewrite fixed displacements to `IMAGEREL` symbols. Exercise `__pioinfo`, `module_handles_2`, and stale/ambiguous fact fallback.
5. **Jump-table data:** Resolve each proven four-byte table slot to an existing local label, emit a relocated `.rdata` table, and rewrite only the existing table load displacement. Do not modify `ADD`/indirect branch instructions. Test the eight-entry inventory switch and preserve the entry order exactly.
6. **Remaining direct pointers:** Apply exact owner/addend or proven-image fallback to `_rdataCastGuardVftablesA`, exception/type metadata, helper/API argument pointers, indexed-write bases, and the `_iob`-adjacent sample. Do not add proximity-based symbol guesses.
7. **End-to-end compileability:** Regenerate companions, run focused gtests/integration checks, then run the manual migration-profile source-selection and EXE compile/link gate. Keep runtime behavior outside this milestone.

## 10. Performance and Resource Budget

The new work is per materialized source file and its captured references. It must not build a global symbol interval map or scan every function/instruction/reference when opening a project.

At the repository's large-binary planning baseline (about 200,000 functions, 10 million instructions, and 500,000 references):

- Materialization work should be `O(I + R log G)` for the instructions/references in the current source artifact and indexed symbol lookups for the distinct referenced targets; it must not be `O(all project instructions)` per artifact.
- Batch reference-owner queries in bounded chunks and select only addresses, extents, kinds, and link names. Avoid one SQLite round trip per instruction/reference and avoid loading unrelated globals.
- The ImageBase fact map is bounded to the small GPR set in the current function, not all project functions. It is discarded after rendering that function.
- The jump-table record is bounded by the table's proven referenced byte range and configured output limits. Reject unreasonable or incomplete ranges instead of retaining them in a project-wide cache.
- No persistent data rewrite is required for the first version unless an index is needed to support the bounded owner query. If an index/schema change is needed, document its read/write cost and verify the query plan.
- Keep any affected user-facing RPC within the project latency contract: target average server time below one second and a hard maximum of three seconds. If bounded source generation or follow-on work cannot meet that ceiling, return through the existing asynchronous task mechanism rather than holding the RPC open.

Measure resolver time and peak memory over representative migration-profile artifacts, including a file with many references and one with the eight-entry table. Compare the batched indexed lookup against the existing materialization path. No optimization should exchange unbounded RAM for speed.

## 11. Risks and Explicitly Deferred Work

- Exact `IMAGEREL` grammar in an indexed memory operand and exact cross-section table relocations must be established by `ml64`/linker fixture results; documentation of the operator's meaning alone is insufficient.
- A global symbol plus interior addend can compile even when the generated global layout is wrong. This plan validates symbol ownership/extent, but does not reconstruct every C++ field layout or promise runtime equivalence.
- The `__ImageBase + RVA` fallback compiles a proven address relative to the new image base but does not preserve the original executable's section layout or unknown object contents.
- If an ImageBase register's value cannot be proven through a straight-line section of instructions, the renderer should decline that rewrite rather than add instructions or introduce general dataflow analysis.
- A jump table whose references do not expose exact entry-to-label mapping, whose entries use another encoding, or whose targets lie outside the generated translation unit remains unsupported in this milestone.
- Register unwind metadata, calling-convention correctness, missing C++ declarations, and runtime equivalence remain separate concerns. They must not be silently represented as solved by successful assembly/linking.

## 12. Implementation Definition of Done

The foundation is ready when:

- all grouped examples in the inventory have an explicit deterministic path: a named symbol/addend, a reference-proven `__ImageBase + RVA` fallback, a proven `IMAGEREL` displacement/table, or a compileability diagnostic;
- no unreferenced numeric token is treated as an address;
- the current instruction stream is unchanged except for the proven operand text; no instruction is added, deleted, reordered, or replaced;
- the eight-entry switch table is emitted from ordered references with `DD IMAGEREL` entries, and its existing indexed load points to that table through a verified `IMAGEREL` expression;
- MASM assembles and the linker resolves the toolchain fixture and the manual migration E2E source selection with zero compile/link errors;
- focused unit and integration tests cover exact global, interior global, ImageBase, indexed global, jump-table, negative-evidence, and regeneration cases;
- performance/resource checks confirm bounded indexed work and no project-wide transient index;
- the generated EXE is described as compile/link validated only, with runtime equivalence explicitly unclaimed.

