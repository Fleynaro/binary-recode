# Runtime Projections

Projections own current query views and the ordered event-reduction boundary. `SoftwareModelProjection` keeps reducer-owned project entities behind one shared lock and creates immutable query snapshots at a single revision.

- [`software_model_projection.cppm`](software_model_projection.cppm) reduces memory, instruction, function, symbol, reference, data-type, and generated type-file events. Replaying the same event history rebuilds the same current model.
- [`reference_index.cppm`](reference_index.cppm) owns active references with monotonic replay order and address indexes in both directions. It also indexes analyzer ownership so complete scoped replacements remove only their own rows.
- [`GHIDRA_PORT.md`](GHIDRA_PORT.md) records the Ghidra source comparison, transferred reference behavior, intentional event/projection differences, known gaps, and follow-up work.
- [`software_model/README.md`](software_model/README.md) describes query copies, bounded content fingerprints, and reference materialization.
- Project event application stages all row changes before publication; a rejected event batch leaves the previous visible model intact.
- Direct listing call/jump references are rebuilt from listing events; ordinary sequential flow stays implicit and is not stored in the reference index. Complete analyzer reference sets replace only their matching producer/resource scope. Source and target queries share the same indexed rows, so RPC XREFs and flow arrows use one projection.

The project commit coordinator lives in [`../project`](../project/README.md); storage interfaces are defined under [`../storage`](../storage/README.md). Module and dependency registration is in [`CMakeLists.txt`](CMakeLists.txt).
