// Module purpose: This module is the backend JSON boundary for portable function-test snapshots. It serializes the
// core-owned versioned model in deterministic field and array order while preserving normalized roots, object identity,
// and semantic provenance without making original trace addresses replay keys.
module;

#include <nlohmann/json.hpp>

export module recode.service.debugger.win_ttd.analysis.trace_test_snapshot_json;

import std;
import recode.core;

export namespace recode::services::debugger::win_ttd::analysis {

namespace core = recode::core;
namespace json_detail {

using Json = nlohmann::ordered_json;

/// Converts a byte-order enum to its stable schema-v1 string.
/// @param order Portable byte-order value selected by the snapshot ABI.
/// @return Stable JSON token, or "unknown" for an invalid enum value.
[[nodiscard]] inline std::string_view byte_order_name(core::SnapshotByteOrder order) {
    switch (order) {
        case core::SnapshotByteOrder::little_endian:
            return "little_endian";
        case core::SnapshotByteOrder::big_endian:
            return "big_endian";
    }
    return "unknown";
}

/// Converts a root-kind enum to its stable schema-v1 string.
/// @param kind Portable memory-root selector stored in a canonical path.
/// @return Stable JSON token, or "unknown" for an invalid enum value.
[[nodiscard]] inline std::string_view root_kind_name(core::SnapshotRootKind kind) {
    switch (kind) {
        case core::SnapshotRootKind::function_argument:
            return "function_argument";
        case core::SnapshotRootKind::this_pointer:
            return "this_pointer";
        case core::SnapshotRootKind::module_global:
            return "module_global";
        case core::SnapshotRootKind::thread_local_storage:
            return "thread_local_storage";
        case core::SnapshotRootKind::mock_argument:
            return "mock_argument";
        case core::SnapshotRootKind::mock_return:
            return "mock_return";
    }
    return "unknown";
}

/// Converts a path-step enum to its stable schema-v1 string.
/// @param kind Portable field, array, or pointer traversal selector.
/// @return Stable JSON token, or "unknown" for an invalid enum value.
[[nodiscard]] inline std::string_view path_step_kind_name(core::SnapshotPathStepKind kind) {
    switch (kind) {
        case core::SnapshotPathStepKind::field_offset:
            return "field_offset";
        case core::SnapshotPathStepKind::array_index:
            return "array_index";
        case core::SnapshotPathStepKind::pointer_dereference:
            return "pointer_dereference";
    }
    return "unknown";
}

/// Converts a value-kind enum to its stable schema-v1 string.
/// @param kind Portable scalar, null, object-pointer, or opaque-byte value kind.
/// @return Stable JSON token, or "unknown" for an invalid enum value.
[[nodiscard]] inline std::string_view value_kind_name(core::SnapshotValueKind kind) {
    switch (kind) {
        case core::SnapshotValueKind::scalar:
            return "scalar";
        case core::SnapshotValueKind::null_pointer:
            return "null_pointer";
        case core::SnapshotValueKind::object_pointer:
            return "object_pointer";
        case core::SnapshotValueKind::opaque_bytes:
            return "opaque_bytes";
        case core::SnapshotValueKind::function_pointer:
            return "function_pointer";
    }
    return "unknown";
}

/// Converts a completion enum to its stable schema-v1 string.
/// @param kind Portable normal, supported-exception, or unsupported completion classification.
/// @return Stable JSON token, or "unknown" for an invalid enum value.
[[nodiscard]] inline std::string_view completion_kind_name(core::SnapshotCompletionKind kind) {
    switch (kind) {
        case core::SnapshotCompletionKind::normal_return:
            return "normal_return";
        case core::SnapshotCompletionKind::supported_exception:
            return "supported_exception";
        case core::SnapshotCompletionKind::unsupported_termination:
            return "unsupported_termination";
    }
    return "unknown";
}

/// Converts a stable diagnostic enum to its schema-v1 integer value.
/// @param code Diagnostic category that must remain stable in persisted schema-v1 snapshots.
/// @return The serialized 16-bit diagnostic code.
[[nodiscard]] inline std::uint16_t diagnostic_code_value(core::SnapshotDiagnosticCode code) {
    return static_cast<std::uint16_t>(code);
}

/// Encodes one module-relative function identity without a loaded base address.
/// @param identity Stable module basename and image-relative function entry.
/// @return JSON object containing only the portable module/RVA identity.
[[nodiscard]] inline Json function_identity_json(const core::SnapshotFunctionIdentity& identity) {
    return Json{{"module", identity.module}, {"relativeEntry", identity.relative_entry}};
}

/// Encodes an opaque trace position as sequence and step fields.
/// @param position Opaque TTD position retained for diagnostics and deterministic ordering.
/// @return JSON object with sequence and step fields.
[[nodiscard]] inline Json position_json(const core::SnapshotPosition& position) {
    return Json{{"sequence", position.sequence}, {"step", position.step}};
}

/// Encodes each possible root selector in a fixed order to keep files deterministic.
/// @param root Stable function argument, module global, TLS, or mock argument identity.
/// @return JSON object containing the selector fields needed to reconstruct the root.
[[nodiscard]] inline Json memory_root_json(const core::SnapshotMemoryRoot& root) {
    return Json{{"kind", root_kind_name(root.kind)},
                {"argumentIndex", root.argument_index},
                {"module", root.module},
                {"relativeAddress", root.relative_address},
                {"threadLocalKey", root.thread_local_key},
                {"callOrdinal", root.call_ordinal},
                {"callArgumentIndex", root.call_argument_index}};
}

/// Encodes one path traversal and preserves signed field offsets.
/// @param step Field, array, or pointer traversal step with its signed displacement or index metadata.
/// @return JSON object representing one ordered path step.
[[nodiscard]] inline Json path_step_json(const core::SnapshotPathStep& step) {
    return Json{{"kind", path_step_kind_name(step.kind)},
                {"displacement", step.displacement},
                {"index", step.index},
                {"elementSize", step.element_size}};
}

/// Encodes a canonical memory path without a process-specific address.
/// @param path Stable root, traversal steps, and terminal byte offset.
/// @return Deterministic JSON object for the normalized memory path.
[[nodiscard]] inline Json memory_path_json(const core::SnapshotMemoryPath& path) {
    Json steps = Json::array();
    for (const auto& step : path.steps)
        steps.push_back(path_step_json(step));
    return Json{{"root", memory_root_json(path.root)}, {"steps", std::move(steps)}, {"byteOffset", path.byte_offset}};
}

/// Encodes an object reference used to preserve pointer identity and aliases.
/// @param reference Snapshot-local object ID and interior byte offset.
/// @return JSON object-pointer identity with no replay-time trace address.
[[nodiscard]] inline Json object_reference_json(const core::SnapshotObjectReference& reference) {
    return Json{{"objectId", reference.object_id}, {"offset", reference.offset}};
}

/// Encodes one value using canonical bytes or a normalized object or executable identity.
/// @param value Portable value kind, type fingerprint, canonical bytes, and optional stable identity.
/// @return JSON object preserving value representation without a source-process address.
[[nodiscard]] inline Json value_json(const core::SnapshotValue& value) {
    Json object = nullptr;
    if (value.object)
        object = object_reference_json(*value.object);
    Json function_target = nullptr;
    if (value.function_target)
        function_target = function_identity_json(*value.function_target);
    return Json{{"kind", value_kind_name(value.kind)},
                {"typeFingerprint", value.type_fingerprint},
                {"bytes", value.bytes},
                {"object", std::move(object)},
                {"functionTarget", std::move(function_target)}};
}

/// Encodes a memory range attached to an input, output, or mock boundary.
/// @param value Canonical path and exact bytes associated with one semantic boundary.
/// @return JSON object containing the normalized path and byte array.
[[nodiscard]] inline Json memory_value_json(const core::SnapshotMemoryValue& value) {
    return Json{{"path", memory_path_json(value.path)}, {"bytes", value.bytes}};
}

/// Encodes an allocation and all normalized aliases that resolve to it.
/// @param object Snapshot-local allocation size, alignment, object ID, and stable root aliases.
/// @return JSON object describing the arena allocation without persisting its process address.
[[nodiscard]] inline Json object_json(const core::SnapshotObject& object) {
    Json aliases = Json::array();
    for (const auto& alias : object.aliases)
        aliases.push_back(memory_path_json(alias));
    return Json{{"objectId", object.object_id},
                {"byteSize", object.byte_size},
                {"alignment", object.alignment},
                {"aliases", std::move(aliases)}};
}

/// Encodes a pointer edge, using JSON null for an explicitly observed null pointer.
/// @param edge Source allocation/offset and optional target allocation identity.
/// @return JSON object describing a pointer fixup or an explicit null edge.
[[nodiscard]] inline Json pointer_edge_json(const core::SnapshotPointerEdge& edge) {
    Json target = nullptr;
    if (edge.target)
        target = object_reference_json(*edge.target);
    return Json{
        {"sourceObjectId", edge.source_object_id}, {"sourceOffset", edge.source_offset}, {"target", std::move(target)}};
}

/// Encodes one function-pointer slot and its stable executable destination.
/// @param reference Object slot and module-relative target captured from one observed indirect call.
/// @return JSON object that the SDK uses to patch the slot to a runtime trampoline.
[[nodiscard]] inline Json function_pointer_json(const core::SnapshotFunctionPointer& reference) {
    return Json{{"sourceObjectId", reference.source_object_id},
                {"sourceOffset", reference.source_offset},
                {"target", function_identity_json(reference.target)}};
}

/// Encodes a structured unsupported or non-hermetic diagnostic.
/// @param diagnostic Stable category, bounded user-facing reason, and remediation guidance.
/// @return JSON object safe to persist without raw trace payloads.
[[nodiscard]] inline Json diagnostic_json(const core::SnapshotDiagnostic& diagnostic) {
    return Json{{"code", diagnostic_code_value(diagnostic.code)},
                {"message", diagnostic.message},
                {"remediation", diagnostic.remediation}};
}

/// Encodes one expected callee, preserving call order separately from callee repetition count.
/// @param call Stable callee identity, ordinal, argument-validation policy, result, completion, and caller effects.
/// @return JSON object representing one invocation-local mock expectation.
[[nodiscard]] inline Json mock_call_json(const core::SnapshotMockCall& call) {
    Json arguments = Json::array();
    for (const auto& argument : call.arguments)
        arguments.push_back(value_json(argument));
    Json argument_verification = Json::array();
    for (const auto verified : call.argument_verification)
        argument_verification.push_back(verified);
    Json effects = Json::array();
    for (const auto& effect : call.effects)
        effects.push_back(memory_value_json(effect));
    Json pointer_effects = Json::array();
    for (const auto& edge : call.pointer_effects)
        pointer_effects.push_back(pointer_edge_json(edge));
    Json result = nullptr;
    if (call.result)
        result = value_json(*call.result);
    Json callsite = nullptr;
    if (call.diagnostic_callsite_address)
        callsite = *call.diagnostic_callsite_address;
    return Json{{"callee", function_identity_json(call.callee)},
                {"callOrdinal", call.call_ordinal},
                {"calleeOccurrence", call.callee_occurrence},
                {"diagnosticCallsiteAddress", std::move(callsite)},
                {"arguments", std::move(arguments)},
                {"argumentVerification", std::move(argument_verification)},
                {"verifyArguments", call.verify_arguments},
                {"result", std::move(result)},
                {"completion", completion_kind_name(call.completion)},
                {"exceptionType", call.exception_type},
                {"effects", std::move(effects)},
                {"pointerEffects", std::move(pointer_effects)}};
}

/// Encodes a complete one-invocation record using the stable schema-v1 field order.
/// @param snapshot Validated portable invocation whose fields already use stable memory identities.
/// @return Ordered JSON value ready for deterministic text serialization.
[[nodiscard]] inline Json snapshot_json(const core::FunctionTestSnapshot& snapshot) {
    Json arguments = Json::array();
    for (const auto& argument : snapshot.arguments)
        arguments.push_back(value_json(argument));
    Json objects = Json::array();
    for (const auto& object : snapshot.objects)
        objects.push_back(object_json(object));
    Json pointer_edges = Json::array();
    for (const auto& edge : snapshot.pointer_edges)
        pointer_edges.push_back(pointer_edge_json(edge));
    Json expected_pointer_edges = Json::array();
    for (const auto& edge : snapshot.expected_pointer_edges)
        expected_pointer_edges.push_back(pointer_edge_json(edge));
    Json function_pointers = Json::array();
    for (const auto& reference : snapshot.function_pointers)
        function_pointers.push_back(function_pointer_json(reference));
    Json inputs = Json::array();
    for (const auto& input : snapshot.inputs)
        inputs.push_back(memory_value_json(input));
    Json mock_calls = Json::array();
    for (const auto& call : snapshot.mock_calls)
        mock_calls.push_back(mock_call_json(call));
    Json outputs = Json::array();
    for (const auto& output : snapshot.expected_outputs)
        outputs.push_back(memory_value_json(output));
    Json diagnostics = Json::array();
    for (const auto& diagnostic : snapshot.diagnostics)
        diagnostics.push_back(diagnostic_json(diagnostic));
    Json expected_return = nullptr;
    if (snapshot.expected_return)
        expected_return = value_json(*snapshot.expected_return);
    return Json{{"schemaVersion", Json{{"major", snapshot.schema_major}, {"minor", snapshot.schema_minor}}},
                {"traceIdentity", snapshot.trace_identity},
                {"targetFunction", function_identity_json(snapshot.target)},
                {"abi", Json{{"architecture", snapshot.architecture},
                             {"pointerWidth", snapshot.pointer_width},
                             {"byteOrder", byte_order_name(snapshot.byte_order)},
                             {"callingConvention", snapshot.calling_convention},
                             {"prototypeFingerprint", snapshot.prototype_fingerprint}}},
                {"invocation", Json{{"index", snapshot.invocation_index},
                                    {"threadIdentity", snapshot.thread_identity},
                                    {"entryPosition", position_json(snapshot.entry_position)},
                                    {"completionPosition", position_json(snapshot.completion_position)},
                                    {"completion", completion_kind_name(snapshot.completion)},
                                    {"hermetic", snapshot.hermetic},
                                    {"exceptionType", snapshot.exception_type}}},
                {"arguments", std::move(arguments)},
                {"objects", std::move(objects)},
                {"pointerEdges", std::move(pointer_edges)},
                {"expectedPointerEdges", std::move(expected_pointer_edges)},
                {"functionPointers", std::move(function_pointers)},
                {"inputs", std::move(inputs)},
                {"mockCalls", std::move(mock_calls)},
                {"expectedOutputs", std::move(outputs)},
                {"expectedReturn", std::move(expected_return)},
                {"diagnostics", std::move(diagnostics)}};
}

} // namespace json_detail

/// Serializes one portable invocation after enforcing core snapshot invariants.
/// @param snapshot Invocation value to validate and encode as readable deterministic JSON.
/// @return UTF-8 JSON text with a trailing newline, or a validation error.
[[nodiscard]] inline core::Result<std::string>
serialize_function_test_snapshot(const core::FunctionTestSnapshot& snapshot) {
    if (const auto valid = core::validate_function_test_snapshot(snapshot); !valid)
        return std::unexpected(valid.error());
    try {
        return json_detail::snapshot_json(snapshot).dump(2) + "\n";
    } catch (const std::exception&) {
        // Serialization exceptions can include input details, so the returned error remains bounded and generic.
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Function snapshot JSON serialization failed.",
                                                 "Inspect the snapshot schema and regenerate the invocation."));
    }
}

} // namespace recode::services::debugger::win_ttd::analysis
