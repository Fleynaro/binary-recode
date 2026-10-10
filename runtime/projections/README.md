# Runtime Projections

Projection code materializes current query state from committed event envelopes.

`SoftwareModelProjection::pinned_snapshot()` copies its query-visible rows and
an independent hypothesis-registry epoch under one shared lock. Every read
through the returned query stays at that revision after later commits.

- [`software_model_projection.cppm`](software_model_projection.cppm) provides immutable-copy queries for memory, instructions, selected functions, symbols, references, canonical data types, generated type-file bindings, and pinned hypothesis query snapshots. Direct calls, direct jumps, and fallthrough references are deterministic query materializations of each `ListingStateChanged` instruction and are rebuilt from the same event during replay; replacing a listing retires only the flow-reference rows generated for that source. A successful complete legacy profile publishes one bounded `AnalyzerReferenceSetStateChanged` event for its analyzer-owned data/scalar/stack/external rows; the reducer replaces only the matching producer/resource scope, so listing edges and independent scopes survive, and partial selected profiles cannot claim a complete replacement. Reference rows include access direction in their query fingerprint. The hypothesis query uses canonical resource/space/entry subjects to enumerate every body and name candidate at an exact entry while retaining `function_at` and `function_containing` as the current selected compatibility view; it also exposes stable filtered subject summaries and paged owner, conclusion-recipe, and reverse-evidence relations. Function events replay normalized body regions and instruction starts, then the full basic-block graph (ranges, owned instructions, kinds, and predecessor/successor IDs), along with no-return facts and complete function prototypes, including function and parameter comments. Historical events without indexed body regions retain their contiguous maximum-end interpretation. Hypothesis events replay into a copy-on-write registry staged before the surrounding event batch publishes; event batches are applied in global-sequence order because idempotent retries may mix earlier envelopes with newly appended ones. A rejected batch leaves the prior registry epoch visible. `preview_hypothesis_events` clones that registry to evaluate a prospective support closure without appending history, which lets `ProjectSession` stage complete-layout invalidation in the same eventual commit. Older function events without CFG fields remain readable. Type children are replayed from complete versioned snapshots and removed from bindings when their parent type is deleted.
- Symbol replay accepts both `SymbolStateChanged` v1 and v2. V2 restores the complete symbol classification and external identity; v1 import and PDB IDs infer only their stable legacy provenance so decompiler providers do not silently lose named external targets when an existing project is reopened.
- Replay also retains the latest legacy-function migration manifest and the last FunctionStateChanged/FunctionMetadataStateChanged/ListingStateChanged sequence as projection checkpoints. `ProjectSession` uses them to avoid rescanning the event history or duplicating unchanged partial manifests; this state is rebuilt from the same durable event stream.
- After a resource cuts `function_body` authority to hypotheses, candidate-backed compatibility reads can synthesize a metadata shell when no legacy function row exists. Metadata-only function events may create or update that shell, but never overwrite body ranges, instruction starts, or blocks owned by the selected candidate view.
- [`analysis_projection.cppm`](analysis_projection.cppm) tracks analysis-run status.
- [`diagnostics_projection.cppm`](diagnostics_projection.cppm) keeps bounded diagnostics.
- [`projection_coordinator.cppm`](projection_coordinator.cppm) is the sole append/apply/checkpoint/publication commit path.
- [`software_model/`](software_model/README.md) contains the separate
  read-only query collaborator for the event-backed software model view,
  bounded whole-collection and scoped instruction/reference pages, and exact
  row/range fingerprints used by analyzer currentness. Non-empty reference
  queries cover listing-derived flow and successfully completed legacy
  data/scalar reference sets. Selected partial runs intentionally leave the
  latest complete analyzer-owned set unchanged; native scheduler-owned
  reference producers remain future work.

No projection invokes an analyzer or regenerates missing events. SQLite persistence is supplied by [`../storage`](../storage/README.md), while history is owned by [`../event_store`](../event_store/README.md).
