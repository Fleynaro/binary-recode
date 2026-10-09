# Runtime Analysis

Runtime analysis owns registration, dependency ordering, trigger coalescing, cancellation context, and analyzer execution. Feature algorithms remain service implementations.

- [`analyzer_registry.cppm`](analyzer_registry.cppm) rejects duplicate IDs, validates prerequisites, and topologically orders analyzers by priority.
- [`trigger_coalescer.cppm`](trigger_coalescer.cppm) removes duplicate event triggers while retaining ordered envelopes.
- [`analysis_scheduler.cppm`](analysis_scheduler.cppm) runs only triggered analyzers against revision-stamped immutable snapshots, rejects stale result revisions/cancellation/failure, and returns ordinary commands plus typed hypothesis proposals for the project commit lane.
- [`read_set_currentness.cppm`](read_set_currentness.cppm) recomputes subject and function-candidate tokens through bounded pages, checks exact hypothesis references, resolves exact function-entry/instruction-address model rows, fingerprints complete model collections, re-runs StructField queries from canonical target/scope/context/budget keys, traverses SameType components from canonical source/scope/context/budget keys, fingerprints exact CallTarget sets from canonical subject/scope keys, and validates artifact/decoder inputs from the pinned analysis providers. Whole-collection model tokens cover functions, instructions, data objects, symbols, regions, types, and generated type-file bindings. StructField membership partitions use the enumeration-only token; evidence-sensitive partitions use the proof/support read-set token; SameType partitions hash every reachable occurrence and complete ordered proof route; CallTarget partitions include immutable identity and grounded eligibility while ignoring redundant recipes for an already eligible candidate. Artifact tokens bind a stable resource key to its verified SHA-256 and parser metadata; decoder tokens bind language/compiler selection to the loaded compiled-SLA and adapter fingerprint. Every CallTarget page retains the exact scope filter. Incomplete or over-budget queries fail closed.

The project coordinator captures `IProjectQuery::pinned_snapshot()` before
scheduler execution. Its model rows and hypothesis registry share the exact
revision in `AnalysisSnapshot`; a mismatch with the project lifecycle revision
fails closed before any analyzer runs. The session releases its commit lane
while dependency-aware native analyzers run and reacquires it before examining
the current project state. The legacy compatibility adapter also runs outside
the lane against its pinned hypothesis view; because it has no typed read-set
declarations, any intervening project revision change rejects its combined
output and requires a full caller retry.

`AnalyzerRegistry` captures each analyzer's descriptor at registration and returns that immutable snapshot with the implementation in scheduler order. `AnalyzerResult` can carry typed immutable hypothesis and producer-set events plus an `AnalyzerReadSet` of exact hypothesis IDs and typed partition tokens. For completed producer sets, the scheduler requires at least one complete partition, canonicalizes and hashes unique IDs and partition entries itself, then checks that the event carries that digest and the captured descriptor's producer namespace/version. The scheduler retains each output read set in its report. Before publication, the project coordinator validates exact hypothesis references and supported project-query partitions against a fresh pinned query, then checks artifact and decoder tokens against the same immutable providers supplied to the analyzer. StructField membership and evidence-sensitive tokens have separate contracts; SameType tokens cover complete traversals and all grounded routes. Artifact identity requires a full source SHA-256; custom decoder providers without a stable configuration fingerprint fail closed. The project session releases its commit lane around native scheduler work, checks outputs against the current pinned query, and retries relevant stale input up to two times. Validated scheduler output and legacy results publish through one commit batch.

`AnalyzerInput` owns each analyzer's pinned snapshot, shared trigger batch,
scope, complete declared partition tokens, and bounded pages for whole-model
collections. A versioned WorkKey binds the analyzer identity/semantics, exact
scope, project, and declared input fingerprint; trigger payloads and global
revision do not affect work identity because they only schedule the analysis.
A bounded 256-entry in-memory cache reuses only opted-in pure read-only results with no
diagnostics, outputs, prerequisites, or unkeyed reads. It does not cache
mutations or typed proposals. Partial and budget-incomplete analyzer results
contribute a warning diagnostic but no commands, affected entities, or
hypothesis events. This prevents an incomplete producer run from retiring a
prior completed set. Concurrent runs with the same WorkKey also share one
in-flight execution, but only for descriptors that explicitly opt into this
pure read-only contract. Followers reuse only a complete output-free result;
failure, cancellation, diagnostics, or output releases the key so another run
can execute independently. The active-key table is capped at 256 entries,
matching the runtime's bounded-work policy. Output-producing analyzers are not
coalesced. Monotonic partial deltas are not enabled yet.

The coordinator validates exact hypothesis references and supported partition tokens against one fresh pinned project query before publication. If a complete declared partition changed during unlocked native analysis, it retries against a fresh query and full committed event history up to two times; non-currentness errors fail closed. The software-model projection supports exact function-entry and instruction-address rows, including negative reads for rows that were absent, and whole-collection reads for functions, instructions, data objects, symbols, regions, types, and type-file bindings. Exact-row tokens are bounded to 256 KiB; collection reads use stable 64-row provider pages and reject malformed or changing page metadata, empty/duplicate/out-of-order identities, more than 4,096 rows, 256 KiB per row, or 16 MiB total. Map-backed pages copy only requested rows. Function-body overlays use a bounded registry-work estimate and a temporary compact entry index; they scan and resolve bounded candidates to compute the exact total, but copy only requested page rows. Overly complex overlays fail closed. StructField membership and proof-sensitive reads plus complete SameType component reads are also recomputed through the pinned hypothesis query. Artifact partitions compare the stable resource identity, verified SHA-256, byte size and format metadata; decoder partitions compare the exact language/compiler pair and the loaded SLA fingerprint. A production project with a missing artifact digest or decoder fingerprint rejects these reads. Listing events now materialize direct flow references, while legacy data/scalar reference producers and durable/incremental output reuse remain open; retries currently rerun the complete native scheduler pass rather than only the stale work item.

The scheduler does not write projections or event history directly.

[`ProjectSession`](../project/project_session.cppm) builds a project-scoped trigger index from the captured analyzer registry and subscribes only after recovery and compatibility migration finish. Matching post-commit envelopes enter a count- and payload-bounded mailbox. One background worker drains native-only delta batches, retries stale declared inputs through the coordinator, and stops at quiescence or after eight waves; run-state events do not retrigger analyzers unless a registered descriptor explicitly names them. Worker submission uses the bounded deferred lane so commit callbacks never wait for the primary queue. Failed waves retain their causes for a later matching commit or manual run, while saturation beyond both bounded lanes is reported and retained.

Promoted legacy profiles can add enabled PDB and caller-configured data archive files to their typed artifact read set. File bytes are hashed with a bounded streaming buffer; managed locations are runtime-only and are rechecked before commit. `LegacyAnalysisAdapter` gives its consumers a private staged copy whose digest matches the snapshot and deletes the copy on every exit path. Installed/default FID databases and other analyzer model/configuration files are not yet captured.
