# Reimplementation guide

## Task Statement

Study the entire Binary ReCode project, its architecture, entities, features, and behavior. Create one detailed English Markdown document in docs on main, with many Mermaid diagrams. Describe the system at sufficient depth for agents to reconstruct it in another language using the text alone, without a line-by-line transcription.

## Execution Timeline

- Started by reading the repository rules and locating the main revision through GitHub.
- 20:15 UTC · Checked out the pinned main revision with a depth-one Git fetch. Inventoried 185 README files across 4,400 tracked paths. Compared registry and storage constants against the architecture and persistence guides and divided service research into three independent sections.
- 20:25 UTC · Drafted lifecycle, event and service chapters. Derived the logical dictionaries from core declarations, the SQL definitions, the Python wire schema and direct RPC metadata. Cross-checked queue budgets, read gates and type deletion against their handlers.
- 20:28 UTC · Parsed the first assembled guide and reviewed its links, table syntax, diagrams and wire examples. Calculated a synthetic frame, snapshot fingerprint and independent PE export map.
- 20:33 UTC · Added exact nested payload keys, build and telemetry guidance, conformance vectors and a stepwise implementation order. Distinguished the core PE from the other integration image.
- 20:36 UTC · Expanded the record map for project queries, source generation, debugger, replay and event data. Rechecked all method names, active event versions, table columns, digests, Markdown and Mermaid. Verified that the uploaded document blob matches the local Git hash.

## Implementation Details

[REIMPLEMENTATION_SPEC.md](../docs/REIMPLEMENTATION_SPEC.md) describes behavior at [494d7177](https://github.com/Fleynaro/binary-recode/tree/494d71774e462b731121abb3412d4d7468e793b9). The first chapters establish ownership, identity, change and recovery. The service chapters follow real data through analysis, decompilation, materialization, RPC, debugging, trace recording, replay and emulation. The final chapters give portable checks and logical field maps. They distinguish the current implementation, test expectations and performance requirements.

The main references include the [core model](../core/domain), [event registry](../core/events/schema_registry.cppm), [project session](../runtime/project/project_session.cppm), [projection store](../runtime/storage/sqlite_projection_store.cppm), [service implementations](../services), [method catalog](../runtime/rpc/protocol/methods.cppm), [wire schema](../runtime/rpc/python/schema/rpc_contract.json) and [integration tests](../tests/integration/end_to_end_tests.cppm). Temporary generators outside the checkout reduced transcription errors in the large dictionaries. The requested document is self-contained and has no generator dependency.

## Problems and Resolutions

- Some overviews describe earlier layouts or plans. Used current producers, dispatch handlers, reducers, schema constants and test assertions to resolve differences. Identified optional capabilities and unsupported paths explicitly.
- The first schema inspection expected a name key where the schema uses `method`. The client also supplies a built-in arbitrary JSON type outside the record definitions. Read the tested schema shape, expanded aliases and mapped the built-in separately. Reviewed pointer fields, nested discriminators, empty records, aligned counters and multiline variants missed by a simple declaration scan.
- An exploratory search used an invalid pattern and a presumed oracle report subdirectory was absent. Located the actual sources and test fixtures through tracked paths.
- Mermaid parsing needed DOM support. Used an in-memory DOM. The first Markdown checker assumed every table cell had a line map. Added handling for missing maps and repeated the check after each substantial assembly.

## Validation

All document checks used the repository root as working directory. The commands below identify disposable review helpers, which were kept outside the repository.

- `git ls-files` and `git ls-files '*README.md'` established the inventory. Reviewed code and test paths by subsystem. The architecture skill had no separate validation executable.
- `python ../notes/vectors.py` computed a 217-byte event frame, its checksum, history and branch identities, checked the snapshot fingerprint and read the integration PE export addresses. `objdump -d -Mintel --start-address=0x140001360 --stop-address=0x140001390 services/analyzers/tests/data/test_analyzers_integration_core.exe` confirmed instruction boundaries, branch destinations and RIP-relative loads. These were independent byte checks.
- `python ../notes/assemble.py` produced the single guide. `node ../notes/validate.mjs` used Markdown parsing, GitHub-style heading slugs, path resolution, JSON parsing and Mermaid 11 syntax parsing. The final pass found 134 headings, 276 links, 32 tables, 35 diagrams and five JSON examples with zero errors. External URLs were excluded from local path checks. No browser rendering was performed.
- `python ../notes/check.py` matched the 27 current event names and versions, 136 wire methods, five notifications, 338 reachable client record names and three input hashes. It executed the relevant table definitions in memory and checked 655 column names across 87 tables. It counted 436 native record entries. These checks cover structure and selected values. They cannot prove semantic equivalence of a future port.
- `git diff --cached --check` and `git diff --cached --stat` checked whitespace and the two-file change scope. No production code, tests, fixtures or build settings changed. No Windows build or GTest invocation was warranted for this documentation-only change.

## Performance and Process Reflection

About 27 minutes elapsed from 20:10 UTC through preparation for publication. Estimated critical-path time was about 12 minutes investigating, 14 minutes writing and reviewing, and one minute in setup, checks and waits. Three parallel investigations overlapped with that work. There were no worktree conflicts, rebases or blocked files. Build and native test time was zero.

Git discovery and the shallow fetch took about 6 and 14 seconds respectively. The two temporary parser setup steps took about 24 seconds combined. The Markdown checker ran four times, including one failed development pass of about 2 seconds, a successful draft pass of about 1.6 seconds and successful expanded and final passes of 2.8 and 1.9 seconds. The final registry and SQL cross-check ran once in 0.2 seconds. The small byte-vector helper ran twice for calculation and review, under one second each. No expensive build was repeated. Reusing a schema-aware field extractor and a DOM-ready Markdown checker would avoid most setup and retry overhead in a future refresh.

## Final Outcome

One English reference in [docs](../docs/REIMPLEMENTATION_SPEC.md) and this required execution record. The external editor is covered at its backend boundary. External engines, language resources and bit-for-bit compiler or decompiler equivalence require independent resources and differential testing.
