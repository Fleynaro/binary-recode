# Core Events

The event modules define persistent state-change payload construction and the append-only envelope schema.

`EventHistorySummary` is the projection-facing row contract for readable project history. Its `description` is derived by the runtime history presenter from the envelope and decoded event facts; it is not appended to authoritative event payloads.

- [`event.cppm`](event.cppm) owns drafts, committed envelopes, batches, deterministic fields, and checksums.
- [`project_events.cppm`](project_events.cppm), [`memory_events.cppm`](memory_events.cppm), [`code_events.cppm`](code_events.cppm), [`function_events.cppm`](function_events.cppm), [`symbol_events.cppm`](symbol_events.cppm), [`type_events.cppm`](type_events.cppm), [`analysis_events.cppm`](analysis_events.cppm), and [`hypothesis_events.cppm`](hypothesis_events.cppm) create typed state-event drafts. [`reference_events.cppm`](reference_events.cppm) defines the bounded complete analyzer-reference-set contract, with its codec implementation in [`reference_events_impl.cpp`](reference_events_impl.cpp).
- `AnalyzerReferenceSetStateChanged` records a complete resource/analyzer-owned replacement and a fingerprint of its exact inputs. Rows carry stable identities and provenance; an empty complete set is an explicit withdrawal. Failed, partial, or caller-selected legacy profiles do not publish this event.
- Hypothesis event payloads use a bounded little-endian length-prefixed format for immutable propositions, sufficient derivation recipes, support activation, and support withdrawal. Decoding checks the envelope type/schema, component lengths and counts, canonical identities, and trailing bytes before a runtime projection can apply the record. Function-body event factories also validate the versioned subject, bounded typed payload, and exact subject/payload entry match before a draft can be appended.
- `SemanticAuthorityChanged` records a one-way resource/kind cut to hypothesis authority. The runtime projection applies it in the same atomic batch as the selecting user preference; legacy authority remains the default for every uncut kind.
- Function events encode `no_return` independently of a complete signature,
  preserve normalized function body regions, instruction starts and basic-block ranges, instruction membership,
  kinds, predecessor/successor edges, and retain the complete editable
  `FunctionSignature` (calling convention, compiler-spec identity,
  function/parameter comments, parameters, flags, and split storage pieces).
  CFG topology participates in the stable snapshot idempotency key so a changed
   graph is not mistaken for an already persisted function state.
  The legacy maximum-end field remains for older readers, while indexed body
  ranges retain discontiguous hot/cold code and padding gaps through replay.
- `FunctionMetadataStateChanged` carries name, no-return, and prototype fields
  while explicitly omitting body ranges, instruction starts, and basic blocks.
  It lets compatibility metadata remain writable after function-body authority
  moves to hypotheses without making a metadata edit a competing body claim.
- `SymbolStateChanged` schema v3 persists address space, external identity,
  symbol kind, primary status, provenance, source priority, and superseded ID so
  reopened projects retain the distinctions used by import and PDB consumers; v3
  also carries an optional canonical data type for typed global symbols. The
  projection still reads v1 and v2 rows; v1 omitted classification, so legacy
  `import-` and `pdb-` identities restore their known import/data roles.
- [`events.cppm`](events.cppm) is the aggregate import used by runtime persistence and projection code.

Events contain enough value data to rebuild projections without invoking services. The binary physical framing is implemented in [`../../runtime/event_store`](../../runtime/event_store).
