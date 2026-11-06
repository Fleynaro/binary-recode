# Investigation: Bitfield Materialization Produces Unions

## Task Statement

Investigate why the bitfield structure in `services/analyzers/tests/data/test_analyzers_integration_bitfield.h` appears with unexpected `UNION` members in the materialized `composite_data_types.h`. Identify the stage that loses the bitfield layout and explain why the renderer then emits unions. The user explicitly requested investigation only and prohibited code changes.

The user attached a screenshot of a generated `PacketControlFlags` declaration in a Ghidra composite-types header. It shows three one-byte arrays (`enabled`, `mode`, `retry_count`) at offset 0 inside an anonymous `union`, followed by `payload_class[1]` at offset 1 and two synthetic trailing-padding bytes. The visible type ID is `ghidra.type.72057594037928002`.

## Execution Timeline

- 2026-11-06 10:03:17 UTC — Started the investigation and recorded the read-only scope.
- 10:04 UTC — Confirmed the fixture declares four `unsigned int` bitfields of widths 1, 3, 4, and 8, with a four-byte size assertion.
- 10:06 UTC — Discovered the original `C:\RE\re` RPC process had exited; selected the remaining live migration session and queried the screenshot type read-only.
- 10:08 UTC — Matched the RPC field metadata and generated header to the screenshot, then traced the metadata through the GZF extractor and materializer.
- 10:11 UTC — Compared the Ghidra database bitfield ID encoding with the four live field type IDs; decoded widths and bit offsets match the fixture.
- 2026-11-06 10:14:41 UTC — Completed the investigation and made the final report update. No project code was changed.

## Implementation Details

- No code was changed. The only task artifact is this required investigation report.
- The source fixture in [`test_analyzers_integration_bitfield.h`](../services/analyzers/tests/data/test_analyzers_integration_bitfield.h) declares `enabled:1`, `mode:3`, `retry_count:4`, and `payload_class:8`.
- The fresh-project analyzer fixture separately seeds a correct ReCode descriptor under ID `type.packet_control_flags` in [`analyzer_test_fixture.cppm`](../runtime/rpc/analyzer_test_fixture.cppm): all four fields use a four-byte storage type and carry bit ranges `(offset,size) = (0,1), (1,3), (4,4), (8,8)`. The screenshot instead shows the imported GZF identity `ghidra.type.72057594037928002`, in `types/ghidra/_root/composite_data_types.h`; these are distinct descriptors despite the matching name.
- The GZF importer drops the information in [`gzf_entity_extractor.cppm`](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm). `build_data_type_model` writes `bit_offset = 0` and `bit_size = 0` for every component at line 6862. Its `canonical_type_identity` probes ordinary datatype tables but does not recognize Ghidra's encoded-only `BITFIELD` IDs, so it synthesizes `ghidra.type.<raw-id>` references with no corresponding descriptor.
- Ghidra source confirms `DataTypeManagerDB.BITFIELD` is table ID 9 and is encoding-only. Its original `BitFieldDBDataType.java` encodes the base datatype, bit offset, and bit size directly into the type ID. The four live field IDs decode to table 9 and `(bit offset, bit size)` values `(0,1)`, `(1,3)`, `(4,4)`, and `(0,8)`. The component byte offsets place the last field at byte 1, matching the fixture layout.
- In [`text_builder.cppm`](../services/source_materialization/src/text_builder.cppm), a field is classified as a bitfield only when `bit_size != 0` (line 786). With imported bit sizes zero, the first three fields are treated as ordinary one-byte members. Since they all occupy `[0,1)`, the overlap branch emits one anonymous union alternative per field (lines 792–817). Their unresolved field-type descriptors trigger the byte-array fallback, producing exactly the screenshot's `[1]` members. `payload_class` remains at offset 1; the declared four-byte aggregate size then leaves two trailing bytes.
- The renderer also has a separate intentional byte-storage overlay for correctly described bitfields. That does not explain the screenshot's three mutually exclusive ordinary-field alternatives; those result from the GZF metadata loss above.

## Problems and Resolutions

- **Initial working directory was one level too high.** The first repository searches ran from the parent of the repository root, so project paths were not found. The report created there was moved into the current worktree's `tasks/` directory and the empty misplaced directory was removed. No project code was touched.
- **Live session changed during discovery.** The first `C:\RE\re` backend exited before its type query. A fresh discovery found the live migration backend in the `gta5-migration` worktree; its project was open and the type query succeeded.
- **RPC invocation attempts.** `rpc-agent.bat --help` failed because the script requires a mode; the documented `discover` command was used. An initial PowerShell call included `{}` in a way that failed the argument-count check, and an encoded query omitted the `h` in `ghidra`; both were corrected. Querying a field's synthetic `ghidra.type.648518348327354369` identity returned `Unknown data type`, confirming the unresolved-reference symptom.
- **Source-search syntax/path attempts.** One GZF `rg` pattern was malformed and one Ghidra path assumed the database classes lived under `Features/Base`; both searches were corrected. A PowerShell formatting expression used for ID decoding also had a parser error and was rerun successfully. These were tooling/search issues, not code failures.
- The original GZF component row payload was not independently dumped from the archive. The responsible importer code hardcodes zero bit metadata, and the live RPC metadata plus Ghidra's encoded type-ID layout independently establish that this loses the source bit ranges.

## Validation

- Read [`test_analyzers_integration_bitfield.h`](../services/analyzers/tests/data/test_analyzers_integration_bitfield.h), the fixture seed, the GZF type-model builder, and the materialized type renderer.
- Ran `runtime\rpc\rpc-agent.bat discover`; one live migration session remained. Read-only `project/status` confirmed an open, analyzed integration-fixture project. Read-only `type/get` for `ghidra.type.72057594037928002` returned `sourceArchive: ghidra.gzf`, the generated composite-header binding, and fields with the following metadata: first three fields at offset 0/length 1 with zero bit ranges; `payload_class` at offset 1/length 1 with zero bit ranges.
- Read the generated header from that project's returned type-file path. Its `PacketControlFlags` block matches the screenshot exactly: three one-byte array alternatives in an anonymous union, one byte field at offset 1, and two bytes of trailing synthetic padding.
- Read original Ghidra `DataTypeComponentDB.java`, `DataTypeManagerDB.java`, and `BitFieldDBDataType.java`. Their implementation marks bitfield components through the special table ID and encodes bit offset and size in the bitfield datatype ID.
- Decoded the four field type IDs returned by RPC: IDs `648518348327354369`, `648518348327354627`, `648518348327355396`, and `648518348327354376` encode widths 1, 3, 4, and 8 and bit offsets 0, 1, 4, and 0. This agrees with the source fixture when combined with the component byte offsets.
- No build or tests were run: this was an investigation-only request, and the user explicitly prohibited code changes. Existing dirty project files were left untouched.

## Performance and Process Reflection

- Total wall-clock duration: **11 minutes 24 seconds** (10:03:17–10:14:41 UTC).
- Estimated time: about 8 minutes 35 seconds investigating and 2 minutes 49 seconds creating/updating the report; 0 minutes editing project code, building/testing, or waiting on long-running operations.
- Focused source searches, file reads, and bounded read-only RPC queries were sufficient. The Ghidra source scan took about 3.1 seconds. No full build or broad test suite was run because no implementation changed and the user asked only for diagnosis.
- Several short retries were caused by the wrong initial working directory, RPC wrapper argument handling, a mistyped encoded type ID, a malformed search pattern/path, and PowerShell expression syntax. They added roughly one minute; none indicated a product-code failure.
- No agents, parallel worktrees, rebases, or code conflicts were involved. The repository already contained unrelated dirty files; they were not modified. Starting in the correct repository root and invoking the PowerShell RPC script with correctly encoded parameters would make similar investigations faster.

## Final Outcome

The unexpected union is produced by the overlap renderer after the GZF importer erases the bitfield layout. Ghidra's source type IDs still encode the original bit widths and offsets, but the importer treats those special IDs as unresolved ordinary type references and sets every component's bit range to zero. The renderer consequently sees three ordinary one-byte fields sharing offset 0 and emits the three-branch union shown in the screenshot.

No project code or generated project data was modified. The issue remains unfixed pending a separate implementation request. The investigation report is the only file added for this task.
