# MASM Absolute-Address Case Inventory ? Execution Report

## Task Statement

Launch the `dev:extension:migration` profile, decompile all functions, search every generated `.asm` file for `[1400`, analyze the 28 reported absolute-address `LEA` instructions, group them by global-variable and jump-table addressing patterns, and write a detailed English Markdown report with representative assembly excerpts and explanations. Do not enumerate all 28 individually; the report must provide grouped examples to inform a new assembly adaptation algorithm that avoids adding/removing instructions where possible.

## Execution Timeline

- 2026-11-23 23:27:59 UTC ? Started the task and created this execution report in the active paired worktree.
- 2026-11-23 23:28 UTC ? Located the paired frontend worktree with `cmd /c scripts\\show_project_paths.bat`; it reported backend `C:\\RE\\wt\\masm-compileability-base\\re` and frontend `C:\\RE\\wt\\masm-compileability-base\\re-vscode`.
- 2026-11-23 23:29 UTC ? Checked available space (15.5 GB free), then ran `pnpm run dev:extension:migration` from the frontend checkout. Frontend and backend builds completed, and the isolated Extension Development Host launched in migration mode.
- 2026-11-23 23:33 UTC ? Confirmed the GZF migration had produced a project with 356 indexed functions. Called the local authenticated `taskQueue/startDecompileAll` RPC; it created project task 603.
- 2026-11-23 23:34 UTC ? Queue status reported task 603 completed, 355/355 missing function artifacts processed, zero pending/running/retry/failed tasks, and 356 eligible functions with zero pending artifacts.
- 2026-11-23 23:35 UTC ? Searched all 355 generated `.asm` files under the migrated project's `recode` tree for `[1400`; found 28 matching lines and inspected representative symbol/global context.
- 2026-11-23 23:40 UTC ? Classified the matches into image-base-relative table/global addressing, interior addresses within named globals, and direct absolute pointers to data/metadata objects. Wrote this grouped report.

## Implementation Details

The migration project generated 355 MASM companions. A case-insensitive recursive scan of every `.asm` beneath the project's `recode` tree found exactly 28 lines containing `[1400`. Project-wide decompilation status reported 356 eligible functions and no pending artifacts after task 603 completed; the coordinator processed 355 missing artifacts because one eligible artifact was already current.

The 28 matches group into three address forms:

### 1. Image-base register plus an RVA displacement: jump tables and global arrays

Fifteen of the 28 instructions load the preferred image base, for example:

```asm
L_ram_1400011e8:
LEA RDX, [140000000h]

L_ram_1400011ef:
; switchD::n_1400011f9::switchdataD_140001234
MOV ECX, dword ptr [RDX + RAX*4h + 1234h]

L_ram_1400011f6:
ADD RCX, RDX
...
JMP RCX
```

Here `RDX` is an image-base register. The indexed `DWORD` load selects one four-byte entry from a table at image RVA `0x1234`; the following `ADD RCX,RDX` turns the loaded image-relative entry into an address before the indirect jump. This is the clearest jump-table case in the sample.

The same register shape also addresses data rather than a switch table. For example, `FUN_14000A1BC` contains:

```asm
LEA R11, [140000000h]
; __pioinfo
MOV R8, qword ptr [R11 + R13*8h + 185B0h]
```

The comment and neighboring symbol/reference facts identify `__pioinfo`; the fixed displacement `0x185B0` is the global's image RVA, and `R13*8` selects an element. Another instance accesses `module_handles_2` using `[R15 + RSI*8h + 17F30h]`. These are image-base-relative global-array/table accesses, not jump dispatch. The following instructions and reference ownership distinguish them from the switch case.

This group also contains image-base setup instructions whose later uses are separated from the `LEA` by many instructions, as in `FUN_140005458`, `FUN_140005C80`, `FUN_140006A70`, `FUN_1400088CC`, and `FUN_140009030`. A resolver therefore has to follow the base register's uses; the `LEA` alone does not reveal whether the target use is a table, a global, or arithmetic.

### 2. Absolute address into the interior of a named global

`FUN_1400040F4` has two direct addresses into the storage occupied by `acrt::initial_multibyte_data`:

```asm
; acrt::initial_multibyte_data
LEA R9, [?initial_multibyte_data@acrt@@3Umultibyte_data@crt@@A]
...
LEA RAX, [1400171F8h]
...
LEA RAX, [1400172F9h]
SUB RBX, RAX
```

The C++/MASM artifacts already know the global's decorated identity, but these two instructions use absolute addresses instead of that symbol. The second address is then used in pointer arithmetic. This is a distinct case from an image-base anchor: the `LEA` names an interior byte/field address directly, so the relevant relationship is `global + offset`. The exact offsets should be derived from the global address and verified storage extent; the decompiler's nearby symbol comment is useful evidence but is not enough by itself.

Two absolute `LEA`s to `140013A00h` are annotated `_rdataCastGuardVftablesA` in `FUN_140001290` and `FUN_140001720`. They likewise represent a direct address of a named read-only data object, rather than a base-register-plus-displacement expression.

### 3. Direct absolute pointers to data/metadata objects without an inline symbol operand

The remaining direct addresses include targets used as object pointers or as companion values near already-resolved symbols:

```asm
; _TI2_AVbad_exception_std
LEA RDX, [1400153E8h]
LEA RCX, [RBP + -8h]
```

```asm
LEA RDX, [140017A30h]
; __std_type_info_compare
CALL ?__std_type_info_compare@@YAHPEAU__std_type_info_data_@@0@Z
```

```asm
LEA RCX, [140018030h]
MOV qword ptr [RCX + RAX*1h], 2h
```

These show three uses of the same syntax: a pointer to exception/type metadata, an argument pointer passed to a known function, and a base pointer used for indexed writes. They should not be guessed to be jump tables merely because the address is absolute. Database references, nearby annotations, data ownership, and subsequent register uses determine whether the target is a global, a field, a metadata object, or an unnamed data range.

Several other matches occur alongside string globals. For example, `FUN_140003C30`, `FUN_140003CB0`, and `FUN_140003DA4` load a named `s_*` string through a decorated symbol and also load a nearby absolute address into another argument register (`14000D31C`, `14000D2E8`, `14000D300`). `FUN_140008A1C` and `FUN_140008A64` have the same shape for `140010F08`/`140010F20`. The evidence shows paired arguments in API/helper setup, but the exact owner of each raw address is not established by the inline assembly alone. Keep them in the direct-data-pointer group until references or symbol extents identify the object; do not label them switch tables.

`FUN_140009708` contains `LEA RSI, [140017828h]` near direct references to `_iob` and `__pioinfo`. Its context indicates another data address involved in stream-handle logic, but its exact ownership should be established from the address/reference database rather than inferred solely from proximity to `_iob`.

## Addressing Patterns and Implications

| Pattern | Typical form | Evidence in this migration | Key distinction |
|---|---|---|---|
| Image-base anchor for switch table | `LEA base,[imagebase]`; indexed load with table RVA; add base; indirect jump | `FUN_1400011E0`, table at `0x140001234` | Table entry feeds a computed control-flow target |
| Image-base anchor for global array/table | `LEA base,[imagebase]`; `[base + index*scale + global_RVA]` | `__pioinfo` and `module_handles_2` | Load/store accesses data; no indirect jump dispatch |
| Direct interior address within named global | `LEA reg,[absolute_field_address]` | `acrt::initial_multibyte_data` at `0x1400171F8` and `0x1400172F9` | Address falls inside a known global's storage; relationship is symbol plus byte offset |
| Direct pointer to named/identified metadata | `LEA reg,[absolute_address]` | `_rdataCastGuardVftablesA`, exception/type metadata | No base register; resolve the exact target through symbol/reference facts |
| Direct pointer with unclear owner | `LEA reg,[absolute_address]`, followed by call/array use | paired helper/API arguments and `0x140018030` indexed writes | Subsequent use classifies the role, but exact data owner remains a database question |

The instruction text alone does not establish symbol ownership. In the useful cases, the materialized `.asm` already contains a decorated symbol for a nearby object or an explanatory reference comment; that is evidence to correlate against, not permission to rewrite by nearest-name guess. The address base, use chain, access scale/width, and control-flow use together separate these cases.

## Problems and Resolutions

- The first direct `cmd` invocation using `scripts/show_project_paths.bat` failed because CMD did not recognize the slash-style path; rerunning it as `cmd /c scripts\\show_project_paths.bat` succeeded in under one second.
- An initial broad repository search included directories that do not exist in the selected checkout and produced noisy output. Later searches were narrowed to the migration workspace and relevant MASM/global artifacts.
- The first status-wait script required `projectDecompilationTask` to become `null`, but the completed coordinator remains present with `status: completed`. It was stopped after 35 seconds; its output already showed 355/355 complete and an idle queue. A subsequent single status query confirmed completion with zero pending, running, retry, cancelled, or failed tasks. No decompilation work was lost or repeated.
- Some raw absolute data pointers have no clear symbol identity in their local assembly excerpt. They are reported as unresolved-owner examples rather than assigned speculative names.

## Validation

- `pnpm run dev:extension:migration` ? completed successfully. It built the frontend and backend, staged the extension, and launched the migration Extension Development Host. The profile installed/confirmed `blindtiger.masm` v0.0.5.
- `taskQueue/status` before decompilation ? migration indexed 356 functions; 355 artifacts were pending.
- `taskQueue/startDecompileAll` ? returned task ID 603.
- `taskQueue/status` after decompilation ? task 603 `completed`, progress 355/355, eligible functions 356, pending artifacts 0, queue pending/running/retry/failed 0.
- A Python recursive scan of every `.asm` under the migrated project's `recode` directory found 355 files and exactly 28 case-insensitive `[1400` matches. The scan printed context around every match; the report groups them instead of listing all 28 individually.
- No tests were added or run. No materialized-source compile/link was requested for this inventory task.

## Performance and Process Reflection

Wall-clock elapsed time was approximately 13 minutes 40 seconds, from 23:27:59 to 23:41:39 UTC. Approximately 2 minutes went to paired-worktree/profile setup, 3 minutes to profile compilation and launch, 1 minute to migration/decompilation status and queue start, 3 minutes to scanning/classification, and 1 minute to report writing; the remaining time was reasoning and tool overhead. The full backend rebuild took about 2 minutes 40 seconds after a frontend build of about 2 seconds; decompilation completed before the first status-wait script's initial query returned. That script then ran unnecessarily for 35 seconds because its terminal-state condition was wrong. No repeated builds or test suites were run. The recursive scan covered 355 bounded-size assembly companions and completed in under one second. No agents or parallel worktrees were used. A future inventory can save time by inspecting the `status: completed` terminal state explicitly and using the generated-symbol index to resolve uncertain raw-pointer ownership in one batched lookup.

## Final Outcome

The requested migration profile launched, all missing function artifacts were decompiled, and the 355 generated `.asm` files contained 28 `[1400` matches. The examples group into image-base-relative switch/global-array accesses, direct interior addresses into known globals, and direct absolute pointers to metadata or other data whose owner must be resolved from project references. The report does not propose an adaptation algorithm and does not claim runtime equivalence; it provides evidence for designing the simpler algorithm requested.
