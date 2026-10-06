# Project Tests

[`project_tests.cppm`](project_tests.cppm) is the focused facade integration test. It opens `test_analyzers_integration.exe`, loads/decodes it through services, runs the scheduler, routes a rename command through the commit lane, and requests decompilation.

Its hypothesis lifecycle scenario exercises facade publication, pre-commit validation atomicity, revision-pinned eligibility, exact support withdrawal, and durable replay after closing and reopening the project.

The native graph scenario publishes a constructed candidate merge graph and a captured CBRANCH condition through the facade. It checks exact High CFG ownership, DFG-to-CFG digest binding, MULTIEQUAL predecessor slots, condition-to-DFG ownership, graph-contained condition observations, active support, and supported status, then reopens the project and verifies byte-identical CFG/DFG/condition payload replay. It pins the pre-publication snapshot and compares the complete ownership, polarity-evidence, and replay report against [`reports/candidate-high-pcode-graph-replay.md`](reports/candidate-high-pcode-graph-replay.md).

The direct-call publication scenario seeds two supported body candidates at the same target entry without decompiling either one. It checks raw/High constant corroboration produces both exact call-target propositions, DFG ownership paging exposes them, forged target values fail atomically, unchanged publication does not advance revision, and close/reopen restores the same supported payloads. The fixture keeps computed and indirect target resolution outside this initial rule.

That scenario then publishes one callee DFG after its call-target proposition exists. The publisher revisits the target body's indexed recipe dependents, reports the incomplete ABI pair, and emits no argument endpoint because the synthetic project has no convention profile. This checks late discovery and the conservative unknown path; the separate ABI endpoint scenario verifies exact positive bindings, owner validation, atomic rejection of a forged SSA use, and durable replay.

[`ProjectRuntimeTest.LateCalleeGraphPublicationCreatesTheExactAbiEndpoint`](project_tests.cppm) loads the Windows x64 profile, then publishes exact synthetic caller and callee High/Low graphs in caller-first order. The caller retains an RCX call-argument row while the target DFG is absent; publishing the callee's RCX entry-use graph revisits the stored direct target and atomically emits one endpoint. The test checks exact call/body/DFG identities, eligibility, and byte-identical supported replay without seeding a source prototype or SameType relation.

The same late-publication regression includes a call-return endpoint: its caller CALL output and the callee RETURN operand both use the profile's exact RAX slot, while the RETURN target remains operand zero. It verifies the persisted row names the exact raw RETURN site, High RETURN operation/input/value, caller CALL output/value, shared storage, and graph owners; after project reopen it remains eligible and byte-identical. A structurally valid record with a changed return value is rejected before append and does not advance the project revision. The core return tests also cover incomplete profiles/output, empty RETURN evidence, competing profile slots, canonical encoding, graph re-derivation, and all-or-nothing budgets. This proves ABI endpoint ownership only; matched invocation context and source return-type inference remain pending.

`ProjectRuntimeTest.NativeF10CallEndpointsUseNoPrototypeGraphsAndExposeTheFieldObservation` runs an independently built no-PDB/no-CRT PE through the native decompiler and project publisher. The graph pages show a direct caller-to-callee relation, an RCX argument endpoint, a four-byte LOAD at callee offset `+0x20`, and an RAX return endpoint without seeded per-candidate prototypes or type relations. The pinned `IHypothesisQuery` access page preserves DFG-local operation/value identities, access width, and evidence completeness through project reopen. When the complete RCX pointer-width slot is used unscaled as an address base, publication adds a callsite-context-only pointee SameType relation using payload schema v2; legacy v1 SameType rows remain readable. It also emits one field candidate at `+0x20`, width four and unknown type, on the stable pointee subject. The unified `struct_fields` query returns that candidate with its remaining support by endpoint, and a callee NodeRef enumerates separate candidates for multiple caller contexts without merging them; a mismatched context sees no field. The test also verifies exact support, candidate eligibility, deterministic IDs, forged context/offset/recipe rejection before durable append, and replay of the field and support. The complete generated explanation is checked against [`reports/f10-struct-field-hypothesis.md`](reports/f10-struct-field-hypothesis.md). This single native case does not establish a source type, member name, object identity, runtime invocation, or complete layout. [`CMakeLists.txt`](CMakeLists.txt) builds the fixture from [`../../../services/analyzers/tests/data/hypothesis_f10_fixture.cpp`](../../../services/analyzers/tests/data/hypothesis_f10_fixture.cpp) into the build tree using [`../../../services/analyzers/tests/data/build_hypothesis_f10_fixture.bat`](../../../services/analyzers/tests/data/build_hypothesis_f10_fixture.bat), so clean checkouts do not depend on an untracked binary.

`ProjectRuntimeTest.RealExecutableCompletesNativePipeline` also verifies that the compatibility `decompile(FunctionKey)` adapter selects the one eligible body hypothesis whose exact range matches the function snapshot and returns CFG/DFG hypothesis IDs from that same native decompilation completion. It avoids a second decompiler request for graph extraction. Parallel batch jobs can race to publish their graph bundles; unpinned publication validates the batch against the latest projection under the project commit lane, while stale explicitly pinned publication still reports a conflict.

The deterministic candidate-publisher scenario sends overlapping same-entry
proposals through the production event codec and exact-entry candidate queries,
checks independent producer recipes and stable IDs, and exercises owner closure
when candidate support is withdrawn.

The user-selection scenario seeds two body candidates with conflicting user
preferences, a second unselected ambiguous entry, and a third entry with one
supported candidate but no legacy function row. An explicit selection withdraws
the old preference assertions and cuts only function-body authority to
hypotheses. It checks that all selected compatibility read methods use the
supported long body, unique candidate-only reads resolve, and ambiguous entries
remain holes. After the cut, `CreateFunction`, rename, and signature edits write
metadata-only events plus body/name hypotheses; history assertions reject any
whole-snapshot `FunctionStateChanged` event. A command requesting an instruction
without retained exact bytes fails without advancing revision or appending an
event. Reopen preserves selection, candidates, metadata, and holes. The
pre-selection query remains pinned to its conflict result. The test renders and
compares the complete before/after/delta/authority Markdown report against the
reviewed baseline in
[`reports/function-selection-rename.md`](reports/function-selection-rename.md).

The real-executable project integration case verifies that graph publication uses the active Sleigh translator to recognize exact raw register storage even when PE metadata omits processor spaces. It also decompiles the eligible body
hypothesis that exactly matches the compatibility function extent, verifies its
identity/revision and instruction-start evidence, and confirms that the ordinary
function decompile remains unpinned. Before decompilation, it explicitly selects
that candidate to cut body authority and runs the production legacy analyzer
again. The test checks that candidate support and the selected body remain
stable, then audits the exact event-log revision interval to ensure the
post-cut analyzer appended its run markers and body-free metadata without any
whole-function `FunctionStateChanged` snapshot.

[`project_migration_tests.cppm`](project_migration_tests.cppm) covers the current
legacy-function shadow import through real event-log replay. Its MIG-01 case
seeds three body/name/prototype revisions, exact listing bytes, and current
return/parameter descriptors. It verifies only the latest interpretation is
imported, checks signature and ABI fields, verifies mandatory body/type
references, inspects the entity/type manifest, and proves replay stability. The
v1 reducer-upgrade case preserves body/name IDs while importing the current
type/prototype closure. MIG-09 starts from a v2 prototype, verifies that reducer
v4 withdraws only its own superseded support, then changes and removes a
DataType row. The test proves the updated prototype closure replaces prior
imports, removed direct references remain explicit and unresolved, and reopen
does not duplicate the migration. MIG-02 covers missing instruction bytes and
retry after a later listing event.

MIG-10 covers recursive descriptor reachability through structure fields and
pointer element types, including a cycle, a missing child, a later descriptor
repair, and withdrawal of importer support when a current signature stops
reaching old descriptor nodes. A separate user derivation proves the cleanup
preserves independent support.

The second MIG-02 variant seeds equivalent functions, listings, and referenced
types in forward and reverse event order. It compares complete migration event
payloads, manifest mappings, candidate IDs, and body-owned names.
Reviewed traces are [`reports/legacy-current-function-migration.md`](reports/legacy-current-function-migration.md),
[`reports/legacy-prototype-reducer-upgrade.md`](reports/legacy-prototype-reducer-upgrade.md),
[`reports/legacy-type-refresh-migration.md`](reports/legacy-type-refresh-migration.md), and
[`reports/legacy-function-migration-resume.md`](reports/legacy-function-migration-resume.md),
[`reports/legacy-migration-order-determinism.md`](reports/legacy-migration-order-determinism.md), and
[`reports/legacy-recursive-type-closure.md`](reports/legacy-recursive-type-closure.md).
These tests validate shadow migration only; they do not assert that hypotheses
are the sole function writer, that SameType/field relations are inferred, or
that a hypothesis-backed prototype resolver is complete.

`ProjectRuntimeTest.NativeF10CallEndpointsUseNoPrototypeGraphsAndExposeTheFieldObservation` extends the source-built no-PDB PE path from endpoint-rooted LOAD/STORE evidence through a `StructFieldHypothesis.v1` proposal. It checks offset `0x20`, width four, unknown type, exact endpoint call context, access-specific premises, candidate visibility, support eligibility, and deterministic IDs. Forged offsets and support recipes are required to fail before append without changing revision, and reopening must restore the exact candidate and recipe. This fixture proves one call-scoped field candidate from native evidence; it does not cover arrays, nested fields, bit slices, or selected layout rendering.

The F10 field test performs one volatile read/write at `+0x18` and two volatile reads plus one write at `+0x20`; each fixed field keeps operation-specific recipes. It withdraws one `+0x20` recipe activation, checks the candidate remains eligible through the other two, verifies the old pinned snapshot still sees its original support, and then checks reopen restores all recipes with exactly one inactive. Endpoint and callee-NodeRef `struct_fields` calls verify native query behavior across repeated callsites without joining their caller contexts. The reviewed full report in [`reports/f10-struct-field-hypothesis.md`](reports/f10-struct-field-hypothesis.md) records the complete result.

`ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField` uses a second exported function that is deliberately not called in the fixture. Its formal pointer directly reaches a LOAD and STORE at `+0x18`; graph completion must still publish an unconditional `StructFieldHypothesis` with two DFG-backed recipes. The test requires both the exact ABI `NodeRef` and stable pointee `TypeOccurrenceRef` to return that field, and proves neither recipe cites a call endpoint. Its complete oracle is [`reports/f01-function-entry-field.md`](reports/f01-function-entry-field.md).

The `decompile(FunctionKey)` compatibility path is also tested against the native pipeline: when one eligible body candidate has the same exact ranges as the selected compatibility function, the request uses the existing candidate completion hook so CFG/DFG hypotheses are published from that one completed decompilation. If several candidates have exact ranges, a uniquely selected body preference disambiguates them; unresolved ambiguity retains the legacy path. Graph-publication failures are returned as non-fatal diagnostics while valid C output remains usable; source-tree integration coverage asserts that `recode/functions` and the reported function files exist. Unpinned publication validates the derived batch against the latest project snapshot, so unrelated commits do not require another native decompilation.
