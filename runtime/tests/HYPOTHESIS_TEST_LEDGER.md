# Retained Hypothesis Test Ledger

This ledger lists active regression coverage for the retained hypothesis kinds
and the generic event-backed support model. Graph-derived producers and query
surfaces removed from the project are not part of this inventory.

| Area | Active coverage | Source |
|---|---|---|
| Generic identity and support | Stable identity, duplicate proposals, owner and premise separation, alternate derivations, activation withdrawal, replay, snapshot stability, and durable failure recovery. | [`runtime_tests.cppm`](runtime_tests.cppm), [`hypothesis_durability_tests.cppm`](hypothesis_durability_tests.cppm), [`hypothesis_report_contract_tests.cppm`](hypothesis_report_contract_tests.cppm) |
| CallTarget | Typed payload and ownership rules, exact scoped candidate partitions, and scope-preserving currentness paging. | [`../../core/tests/call_target_tests.cppm`](../../core/tests/call_target_tests.cppm), [`runtime_tests.cppm`](runtime_tests.cppm), [`call_target_currentness_tests.cppm`](call_target_currentness_tests.cppm) |
| Retired StructField and TypeAggregate | New durable rows are rejected; legacy records and dependent recipes replay opaquely to preserve event identity, but remain hidden from current queries and support eligibility. Pure domain codecs remain covered as compatibility helpers. | [`../../core/tests/struct_field_tests.cppm`](../../core/tests/struct_field_tests.cppm), [`../../core/tests/type_aggregate_tests.cppm`](../../core/tests/type_aggregate_tests.cppm), [`../../core/tests/event_codec_tests.cppm`](../../core/tests/event_codec_tests.cppm), [`runtime_tests.cppm`](runtime_tests.cppm) |
| RPC and frontend | Retained hypothesis listing and generic provenance graph presentation, with DTO, contract, and component coverage. | [`../rpc/tests/backend_service_integration_tests.cppm`](../rpc/tests/backend_service_integration_tests.cppm), [`../../../re-vscode/contracts/src/index.ts`](../../../re-vscode/contracts/src/index.ts), [`../../../re-vscode/webview/src/components/HypothesisListViewer.tsx`](../../../re-vscode/webview/src/components/HypothesisListViewer.tsx), [`../../../re-vscode/webview/src/components/HypothesisGraphViewer.tsx`](../../../re-vscode/webview/src/components/HypothesisGraphViewer.tsx) |

Project-level retained-kind coverage is registered in
[`../project/tests/project_tests.cppm`](../project/tests/project_tests.cppm).
The test ledger intentionally describes executable current coverage rather
than historical implementation phases.
