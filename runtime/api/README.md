# Native API

For source-file status, the facade exposes both a strict indexed batch lookup for reverse-dependency pages and an optional-record variant for bounded source-tree inventory checks. Both select only requested typed identities through SQLite; the optional form skips identities with no persisted publication snapshot.

[`project_facade.cppm`](project_facade.cppm) is the C++23 project facade intended to keep RPC and command callers independent of session composition. It forwards project lifecycle, analysis, indexed data, and callback registration to [`../project/project_session.cppm`](../project/project_session.cppm). Its generated-source callbacks let the backend publish managed files through the source service; the MASM companion callback is queued as each C++ file publication completes, so its linkage rows are committed before MASM reads them while other files in the bounded page continue rendering. The facade is assembled by [`api.cppm`](api.cppm) and is built as part of the runtime backend configured from [`../../CMakeLists.txt`](../../CMakeLists.txt) and [`../../build.bat`](../../build.bat). The stable native API is intended to support future Python, JavaScript, or Go bindings; those bindings are out of scope here.

Materialization reads and refreshes enter through core-typed facade methods. `source_dependent_functions` validates a bounded `SourceEntityDependency`, translates it to the indexed dependency key, and returns a core page with cursor, revision, and coverage; source RPC and backend state do not import the runtime dependency enum for reverse-function reads. `enqueue_source_materialization_refresh_plan` similarly validates bounded service seeds, translates dependency kinds, and admits direct functions, dependencies, and physical files through the durable queue. RPC remains responsible for caller authorization, cache invalidation callbacks, queue priority, restart policy, and overlay revision. `complete_materialized_source_file_publication` also owns stale prior-path cleanup and direct include refresh after optional companion publication finishes.

For generated artifacts that are not indexed C++ source snapshots, RPC creates
`ProjectGeneratedArtifactProvider` with the active project root. The provider
accepts only relative paths under `recode/` and owns path containment plus atomic
or streaming publication and removal. This is used for MASM companions and
standalone data-section files; the generated C++ source file index provider
continues to coordinate indexed source snapshots with SQLite generations.
