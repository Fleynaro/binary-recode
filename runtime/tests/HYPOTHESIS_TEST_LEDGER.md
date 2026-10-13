# Retained Hypothesis Test Ledger

This ledger lists active regression coverage for the retained hypothesis kinds
and the generic event-backed support model. Graph-derived producers and query
surfaces removed from the project are not part of this inventory.

| Area | Active coverage | Source |
|---|---|---|
| Generic identity and support | Stable identity, duplicate proposals, owner and premise separation, alternate derivations, activation withdrawal, replay, snapshot stability, and durable failure recovery. | [`runtime_tests.cppm`](runtime_tests.cppm), [`hypothesis_durability_tests.cppm`](hypothesis_durability_tests.cppm), [`hypothesis_report_contract_tests.cppm`](hypothesis_report_contract_tests.cppm) |
| CallTarget | Typed payload and ownership rules, exact scoped candidate partitions, and scope-preserving currentness paging. | [`../../core/tests/call_target_tests.cppm`](../../core/tests/call_target_tests.cppm), [`runtime_tests.cppm`](runtime_tests.cppm), [`call_target_currentness_tests.cppm`](call_target_currentness_tests.cppm) |
| StructField | Scalar payload round-trip, stable identity, required-owner validation, malformed payload rejection, and storage-history summaries. | [`../../core/tests/struct_field_tests.cppm`](../../core/tests/struct_field_tests.cppm), [`../../core/tests/struct_field_record_tests.cpp`](../../core/tests/struct_field_record_tests.cpp), [`../../core/tests/event_codec_tests.cppm`](../../core/tests/event_codec_tests.cppm) |
| TypeAggregate | Exact supported field membership, overlap validation, completeness identity, independent support, and explicit materialization constraints. | [`../../core/tests/type_aggregate_tests.cppm`](../../core/tests/type_aggregate_tests.cppm), [`../../core/tests/type_aggregate_materializer_tests.cppm`](../../core/tests/type_aggregate_materializer_tests.cppm), [`runtime_tests.cppm`](runtime_tests.cppm), [`../project/tests/project_tests.cppm`](../project/tests/project_tests.cppm) |
| RPC and frontend | Retained hypothesis listing and generic provenance graph presentation, with DTO, contract, and component coverage. | [`../rpc/tests/backend_service_integration_tests.cppm`](../rpc/tests/backend_service_integration_tests.cppm), [`../../../re-vscode/contracts/src/index.ts`](../../../re-vscode/contracts/src/index.ts), [`../../../re-vscode/webview/src/components/HypothesisListViewer.tsx`](../../../re-vscode/webview/src/components/HypothesisListViewer.tsx), [`../../../re-vscode/webview/src/components/HypothesisGraphViewer.tsx`](../../../re-vscode/webview/src/components/HypothesisGraphViewer.tsx) |

Project-level retained-kind coverage is registered in
[`../project/tests/project_tests.cppm`](../project/tests/project_tests.cppm).
The test ledger intentionally describes executable current coverage rather
than historical implementation phases.
