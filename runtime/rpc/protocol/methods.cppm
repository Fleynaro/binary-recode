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
    /// Whether this read-only handler uses request snapshots or separately synchronized bounded state and may run
    /// alongside other reads. Handlers with unguarded shared caches or external state remain exclusive.
    bool parallel_read{};
};

/// Returns the stable metadata inventory for directly dispatched backend methods.
[[nodiscard]] std::span<const MethodMetadata> method_metadata() noexcept {
    static constexpr std::array methods{
        MethodMetadata{"notifications/next"},
        MethodMetadata{"analysis/catalog", false, false, true},
        MethodMetadata{"analysis/start", true},
        MethodMetadata{"cfg/get"},
        MethodMetadata{"debug/attach"},
        MethodMetadata{"debug/launch"},
        MethodMetadata{"debug/pcodeSnapshot/launch"},
        MethodMetadata{"decompiler/get"},
        MethodMetadata{"events/facets", false, false, true},
        MethodMetadata{"events/get", false, false, true},
        MethodMetadata{"events/list", false, false, true},
        MethodMetadata{"function/dependencies"},
        MethodMetadata{"function/dependents", false, false, true},
        MethodMetadata{"source/dependents", false, false, true},
        MethodMetadata{"function/get"},
        MethodMetadata{"function/prototype/search"},
        MethodMetadata{"function/prototype/set", true, true},
        MethodMetadata{"function/reports/generate"},
        MethodMetadata{"function/resolveAddress", false, false, true},
        MethodMetadata{"highPcode/get"},
        MethodMetadata{"instruction/delete", true},
        MethodMetadata{"instruction/override", true, true},
        MethodMetadata{"instructions/get"},
        MethodMetadata{"listing/bookmark/create", true},
        MethodMetadata{"listing/bookmark/delete", true},
        MethodMetadata{"listing/bookmark/get", false, false, true},
        MethodMetadata{"listing/bookmark/update", true},
        MethodMetadata{"listing/bookmarks", false, false, true},
        MethodMetadata{"listing/breakpoint/set", true},
        MethodMetadata{"listing/breakpoints", false, false, true},
        MethodMetadata{"listing/data/setType", true},
        MethodMetadata{"listing/edges", false, false, true},
        MethodMetadata{"listing/info", false, false, true},
        MethodMetadata{"listing/range", false, false, true},
        MethodMetadata{"listing/resolvePosition", false, false, true},
        MethodMetadata{"listing/resolvePositions", false, false, true},
        MethodMetadata{"listing/settings/get", false, false, true},
        MethodMetadata{"listing/settings/set", true},
        MethodMetadata{"listing/xrefs", false, false, true},
        MethodMetadata{"pcodeSnapshot/test"},
        MethodMetadata{"project/close", true},
        MethodMetadata{"project/create", true},
        MethodMetadata{"project/migrationFormats", false, false, true},
        MethodMetadata{"project/migrate", true},
        MethodMetadata{"project/status", false, false, true},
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
        MethodMetadata{"taskQueue/enqueueSourceFilePage", true},
        MethodMetadata{"taskQueue/control", true},
        MethodMetadata{"taskQueue/list", false, false, true},
        MethodMetadata{"taskQueue/runs", false, false, true},
        MethodMetadata{"taskQueue/startDecompileAll", true},
        MethodMetadata{"taskQueue/regenerateAllSources", true},
        MethodMetadata{"taskQueue/regenerateAllFunctionAssembly", true, true},
        MethodMetadata{"taskQueue/status", false, false, true},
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

/// Returns whether a catalogued read can share dispatch gates with other safe reads.
/// Write/source-change metadata takes precedence so a catalog mistake cannot admit a mutation to shared dispatch.
/// @param name Name used to identify, display, or resolve this value.
[[nodiscard]] bool is_parallel_read_method(std::string_view name) noexcept {
    const auto* metadata = find_method(name);
    return metadata != nullptr && metadata->parallel_read && !metadata->writes_state &&
           !metadata->changes_generated_source;
}

} // namespace recode::runtime::rpc::protocol
