// Module purpose: This module catalogs RPC methods and metadata so dispatch can apply write-completion and
// generated-source invalidation behavior consistently.
export module recode.runtime.rpc.protocol.methods;

import std;

export namespace recode::runtime::rpc::protocol {

/// Describes one directly dispatched RPC method and its post-success side effects.
struct MethodMetadata final {
    /// Name used to identify, display, or resolve this value.
    std::string_view name;
    /// Whether invoking this method changes persisted project state.
    bool writes_state{};
    /// Whether invoking this method may change generated source files.
    bool changes_generated_source{};
    /// Whether this read-only handler uses immutable snapshots and may run alongside other reads.
    bool parallel_read{};
};

/// Returns the stable metadata inventory for directly dispatched backend methods.
[[nodiscard]] std::span<const MethodMetadata> method_metadata() noexcept {
    static constexpr std::array methods{
        MethodMetadata{"notifications/next"},
        MethodMetadata{"analysis/catalog"},
        MethodMetadata{"analysis/start", true},
        MethodMetadata{"cfg/get"},
        MethodMetadata{"debug/attach"},
        MethodMetadata{"debug/launch"},
        MethodMetadata{"debug/pcodeSnapshot/launch"},
        MethodMetadata{"decompiler/get"},
        MethodMetadata{"events/facets"},
        MethodMetadata{"events/get"},
        MethodMetadata{"events/list"},
        MethodMetadata{"function/dependencies"},
        MethodMetadata{"function/dependents"},
        MethodMetadata{"source/dependents"},
        MethodMetadata{"function/get"},
        MethodMetadata{"function/prototype/search"},
        MethodMetadata{"function/prototype/set", true, true},
        MethodMetadata{"function/reports/generate"},
        MethodMetadata{"function/resolveAddress"},
        MethodMetadata{"highPcode/get"},
        MethodMetadata{"instruction/delete", true},
        MethodMetadata{"instruction/override", true, true},
        MethodMetadata{"instructions/get"},
        MethodMetadata{"listing/bookmark/create", true},
        MethodMetadata{"listing/bookmark/delete", true},
        MethodMetadata{"listing/bookmark/get"},
        MethodMetadata{"listing/bookmark/update", true},
        MethodMetadata{"listing/bookmarks"},
        MethodMetadata{"listing/breakpoint/set", true},
        MethodMetadata{"listing/breakpoints"},
        MethodMetadata{"listing/data/setType", true},
        MethodMetadata{"listing/edges"},
        MethodMetadata{"listing/info"},
        MethodMetadata{"listing/range"},
        MethodMetadata{"listing/resolvePosition"},
        MethodMetadata{"listing/resolvePositions"},
        MethodMetadata{"listing/settings/get"},
        MethodMetadata{"listing/settings/set", true},
        MethodMetadata{"listing/xrefs"},
        MethodMetadata{"pcodeSnapshot/test"},
        MethodMetadata{"project/close", true},
        MethodMetadata{"project/create", true},
        MethodMetadata{"project/migrationFormats"},
        MethodMetadata{"project/migrate", true},
        MethodMetadata{"project/status"},
        MethodMetadata{"programAnalysis/build", true},
        MethodMetadata{"programAnalysis/status", false, false, true},
        MethodMetadata{"programAnalysis/dfg/functions", false, false, true},
        MethodMetadata{"programAnalysis/dfg/functionForId", false, false, true},
        MethodMetadata{"programAnalysis/dfg/functionSummary", false, false, true},
        MethodMetadata{"programAnalysis/dfg/functionPage", false, false, true},
        MethodMetadata{"programAnalysis/dfg/valueFlowPage", false, false, true},
        MethodMetadata{"programAnalysis/dfg/valueFlowReleaseCursor"},
        MethodMetadata{"programSemantics/functionGroups", false, false, true},
        MethodMetadata{"programSemantics/nodeViews", false, false, true},
        MethodMetadata{"programSemantics/groupFields", false, false, true},
        MethodMetadata{"programSemantics/fieldEvidence", false, false, true},
        MethodMetadata{"programSemantics/groupRelations", false, false, true},
        MethodMetadata{"programSemantics/relations", false, false, true},
        MethodMetadata{"programSemantics/proofs", false, false, true},
        MethodMetadata{"programSemantics/explain", false, false, true},
        MethodMetadata{"programSemantics/group", false, false, true},
        MethodMetadata{"programSemantics/context", false, false, true},
        MethodMetadata{"programSemantics/frontiers", false, false, true},
        MethodMetadata{"programSemantics/dispatch", false, false, true},
        MethodMetadata{"programSemantics/tags", false, false, true},
        MethodMetadata{"runtimePatch/createTests", true},
        MethodMetadata{"runtimePatch/editFunction", true},
        MethodMetadata{"search/delete", true},
        MethodMetadata{"search/global"},
        MethodMetadata{"source/map", false, false, true},
        MethodMetadata{"source/refreshEntity", true, true},
        MethodMetadata{"source/renameSymbol", true, true},
        MethodMetadata{"source/renameNamespace", true, true},
        MethodMetadata{"source/resolveAddress", false, false, true},
        MethodMetadata{"source/resolveSymbol", false, false, true},
        MethodMetadata{"source/file/get", false, false, true},
        MethodMetadata{"source/file/layout/set", true, true},
        MethodMetadata{"source/file/search", false, false, true},
        MethodMetadata{"source/entity/location/set", true, true},
        MethodMetadata{"source/collectStructureMethods", true, true},
        MethodMetadata{"global/get", false, false, true},
        MethodMetadata{"source/setBitFieldSize", true, true},
        MethodMetadata{"source/setComment", true, true},
        MethodMetadata{"source/setEnumValue", true, true},
        MethodMetadata{"source/setSymbolType", true, true},
        MethodMetadata{"source/tree"},
        MethodMetadata{"source/tree/status"},
        MethodMetadata{"symbol/references"},
        MethodMetadata{"traceAnalysis/collect"},
        MethodMetadata{"traceAnalysis/executePlan"},
        MethodMetadata{"traceAnalysis/task"},
        MethodMetadata{"traceRecorder/processes"},
        MethodMetadata{"traceRecorder/providers"},
        MethodMetadata{"traceRecorder/start"},
        MethodMetadata{"traceRecorder/status"},
        MethodMetadata{"traceRecorder/stop"},
        MethodMetadata{"traceRecorder/targets"},
        MethodMetadata{"traceRecorder/validate"},
        MethodMetadata{"traceTestSnapshot/create", true},
        MethodMetadata{"traceTestSnapshot/createAll", true},
        MethodMetadata{"taskQueue/enqueueFunctions", true},
        MethodMetadata{"taskQueue/control", true},
        MethodMetadata{"taskQueue/list"},
        MethodMetadata{"taskQueue/runs"},
        MethodMetadata{"taskQueue/startDecompileAll", true},
        MethodMetadata{"taskQueue/status"},
        MethodMetadata{"type/create", true, true},
        MethodMetadata{"type/delete", true, true},
        MethodMetadata{"type/get", false, false, true},
        MethodMetadata{"type/impact", false, false, true},
        MethodMetadata{"type/update", true, true},
        MethodMetadata{"types/get", false, false, true},
        MethodMetadata{"types/reports/generate"},
        MethodMetadata{"workspace/initialize", true},
        MethodMetadata{"workspace/load"},
    };
    return methods;
}

/// Looks up a directly dispatched method; prefix-routed debugger methods are handled separately.
/// @param name Name to resolve, look up, or assign.
[[nodiscard]] const MethodMetadata* find_method(std::string_view name) noexcept {
    const auto methods = method_metadata();
    const auto found = std::ranges::find(methods, name, &MethodMetadata::name);
    return found == methods.end() ? nullptr : std::addressof(*found);
}

/// Returns whether a directly dispatched method commits backend state.
/// @param name Name to resolve, look up, or assign.
[[nodiscard]] bool is_write_method(std::string_view name) noexcept {
    const auto* metadata = find_method(name);
    return metadata != nullptr && metadata->writes_state;
}

/// Returns whether a successful write invalidates generated source documents.
/// @param name Name to resolve, look up, or assign.
[[nodiscard]] bool is_source_change_method(std::string_view name) noexcept {
    const auto* metadata = find_method(name);
    return metadata != nullptr && metadata->changes_generated_source;
}

} // namespace recode::runtime::rpc::protocol
