# Runtime Projections

Projections own current query views and the ordered event-reduction boundary. `SoftwareModelProjection` keeps reducer-owned project entities behind one shared lock and creates immutable query snapshots at a single revision.

- [`software_model_projection.cppm`](software_model_projection.cppm) reduces memory, instruction, function, symbol, reference, data-type, and generated type-file events. Replaying the same event history rebuilds the same current model.
- [`software_model/README.md`](software_model/README.md) describes query copies, bounded content fingerprints, and reference materialization.
- Project event application stages all row changes before publication; a rejected event batch leaves the previous visible model intact.
- Direct listing call/jump/fallthrough references are rebuilt from listing events. Complete analyzer reference sets replace only their matching producer/resource scope.

The project commit coordinator lives in [`../project`](../project/README.md); storage interfaces are defined under [`../storage`](../storage/README.md). Module and dependency registration is in [`CMakeLists.txt`](CMakeLists.txt).
