// Module purpose: Keep narrow service-call wrappers out of the larger integration-test bodies. This reduces
// translation-unit compiler pressure without changing the service contract or test semantics.
export module recode.service.class_recovery.service_call_test_helpers;

import std;
import recode.core.diagnostics;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;

export namespace recode::services::class_recovery::tests {

using recode::core::Result;
using recode::core::contracts::IClassRecoveryService;
using recode::core::contracts::IGlobalDataFlowService;
using recode::core::contracts::ISemanticSnapshotStore;
using recode::core::contracts::ProgramSemanticModel;
using recode::core::contracts::SemanticSnapshotPublication;

/// Runs the common default whole-program build boundary from a small helper body.
/// @param service Class Recovery API used by the owning integration test.
/// @param global_dfg Global DFG source containing the fixture's Low P-code graphs.
/// @param program_identity Stable test-local identity used for deterministic model construction.
/// @return Exact result returned by the public service API, including its diagnostic on failure.
[[nodiscard]] Result<std::shared_ptr<const ProgramSemanticModel>> build_semantic_model_for_test(
    IClassRecoveryService& service, IGlobalDataFlowService& global_dfg, std::string_view program_identity) {
    return service.build(global_dfg, program_identity);
}

/// Runs the build-and-publish API from a narrow helper rather than a large end-to-end assertion body.
/// @param service Class Recovery API used by the owning integration test.
/// @param global_dfg Global DFG source containing the fixture's Low P-code graphs.
/// @param program_identity Stable test-local identity used for deterministic snapshot construction.
/// @param snapshot_store Durable store supplied by the test fixture.
/// @return Exact compact publication metadata or the service's typed failure.
[[nodiscard]] Result<SemanticSnapshotPublication> build_and_publish_semantic_snapshot_for_test(
    IClassRecoveryService& service, IGlobalDataFlowService& global_dfg, std::string_view program_identity,
    ISemanticSnapshotStore& snapshot_store) {
    return service.build_and_publish_snapshot(global_dfg, program_identity, snapshot_store);
}

} // namespace recode::services::class_recovery::tests
