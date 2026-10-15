// Module purpose: This module owns the provider-independent snapshot boundary state machine. It validates prepared
// schemas, pins target memory at entry, records ordered caller/callee deltas, and returns a portable record only after
// the selected activation has returned normally.
export module recode.service.test_snapshots.snapshot_recorder;

import std;
import recode.core;
import recode.observability.telemetry;
import recode.service.test_snapshots.schema_binder;
import recode.service.test_snapshots.state_capture;
import recode.service.test_snapshots.state_delta;
import recode.service.test_snapshots.snapshot_json;

export namespace recode::services::test_snapshots {
namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;

namespace recorder_detail {

/// Holds one call site's resolved addresses for the duration of the recording.
struct ResolvedCallSite {
    /// Caller-prepared static site identity and mode.
    const core::SnapshotCallSiteSchema* schema{};
    /// Concrete instruction address retained only in this invocation.
    core::Address instruction;
    /// Concrete continuation where the provider must stop after Step Over.
    core::Address continuation;
};

/// Finds one schema by stable ID in the immutable request.
/// @param request Recording request containing all target and callee schemas.
/// @param schema_id Stable schema key requested by the boundary state machine.
/// @return A borrowed schema valid for the entire synchronous recording call.
/// @errors Returns invalid_argument when a validated schema unexpectedly disappears.
[[nodiscard]] core::Result<const core::SnapshotCaptureSchema*>
find_schema(const core::SnapshotRecordingRequest& request, std::string_view schema_id) {
    const auto schema = std::ranges::find(request.schemas, schema_id, &core::SnapshotCaptureSchema::schema_id);
    if (schema == request.schemas.end())
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Validated snapshot schema is missing from the request."));
    return std::addressof(*schema);
}

/// Finds a callee schema by the stable key referenced by a mock call site.
/// @param request Recording request with caller-supplied callee descriptors.
/// @param callee_key Key selected by the current static call site.
/// @return A borrowed callee descriptor.
/// @errors Returns invalid_argument when the validated callee descriptor is missing.
[[nodiscard]] core::Result<const core::SnapshotCalleeSchema*>
find_callee(const core::SnapshotRecordingRequest& request, std::string_view callee_key) {
    const auto callee = std::ranges::find(request.callees, callee_key, &core::SnapshotCalleeSchema::callee_key);
    if (callee == request.callees.end())
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Validated mock callee is missing from the request."));
    return std::addressof(*callee);
}

/// Produces a stable fingerprint from the target selector, ABI, prepared schemas, bounds, and site manifest.
/// @param request Recording request whose semantic inputs must invalidate stale goldens.
/// @return Fixed-width hexadecimal fingerprint independent of loaded addresses and host paths.
[[nodiscard]] std::string request_fingerprint(const core::SnapshotRecordingRequest& request) {
    const auto selector_key = [](const core::SnapshotAddressSelector& selector) {
        return selector.module + "!" +
               (selector.symbol.empty() ? "rva:" + std::to_string(selector.relative_address.value_or(0U))
                                        : "symbol:" + selector.symbol);
    };
    std::vector<std::string> components{
        request.target_key, selector_key(request.target), request.abi.architecture, request.abi.calling_convention,
        std::to_string(request.abi.pointer_bytes), std::to_string(static_cast<unsigned>(request.abi.byte_order)),
        std::to_string(static_cast<unsigned>(request.coverage)),
        std::to_string(static_cast<unsigned>(request.concurrency)),
        std::to_string(request.limits.default_array_elements)};
    std::vector<std::pair<std::string, std::string>> schema_facts;
    for (const auto& schema : request.schemas)
        schema_facts.emplace_back(schema.schema_id, schema.fingerprint);
    std::ranges::sort(schema_facts);
    for (const auto& [schema_id, fingerprint] : schema_facts)
        components.push_back(schema_id + ":" + fingerprint);
    std::vector<std::string> site_facts;
    for (const auto& site : request.call_sites)
        site_facts.push_back(site.site_key + ":" + site.callee_key + ":" +
                             std::to_string(static_cast<unsigned>(site.mode)) + ":" +
                             selector_key(site.instruction) + ":" + selector_key(site.continuation) + ":" +
                             site.post_call_schema_id);
    std::ranges::sort(site_facts);
    components.insert(components.end(), site_facts.begin(), site_facts.end());
    std::vector<std::string> callee_facts;
    for (const auto& callee : request.callees)
        callee_facts.push_back(callee.callee_key + ":" + selector_key(callee.identity) + ":" +
                               callee.enter_schema_id + ":" + callee.leave_schema_id);
    std::ranges::sort(callee_facts);
    components.insert(components.end(), callee_facts.begin(), callee_facts.end());
    std::vector<std::string> return_facts;
    for (const auto& selector : request.return_sites)
        return_facts.push_back(selector_key(selector));
    std::ranges::sort(return_facts);
    components.insert(components.end(), return_facts.begin(), return_facts.end());
    std::uint64_t hash = 14695981039346656037ULL;
    for (const auto& component : components) {
        for (const auto byte : component) {
            hash ^= static_cast<unsigned char>(byte);
            hash *= 1099511628211ULL;
        }
        hash ^= 0xffU;
        hash *= 1099511628211ULL;
    }
    std::ostringstream output;
    output << std::hex << std::nouppercase << std::setw(16) << std::setfill('0') << hash;
    return output.str();
}

/// Checks that a provider stop still belongs to the invocation's selected thread and frame.
/// @param stop New execution stop returned by the provider.
/// @param owner Initial target-entry stop whose dynamic activation owns the recording.
/// @return Empty success for the same session, thread, and activation.
/// @errors Returns conflict when provider execution switched sessions, threads, or target frames.
[[nodiscard]] core::Result<void>
validate_owner_stop(const core::SnapshotExecutionStop& stop, const core::SnapshotExecutionStop& owner) {
    if (stop.token.session_identity != owner.token.session_identity ||
        stop.token.thread != owner.token.thread ||
        stop.token.activation_identity != owner.token.activation_identity)
        return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                 "Debugger stop no longer belongs to the selected target activation."));
    return {};
}

/// Reads one full target memory checkpoint through the entry-pinned object map.
/// @param session Debugger session at the requested stop.
/// @param schema Target ENTER schema that defines all tracked memory cells.
/// @param bound Target object addresses saved at function entry.
/// @param request Original ABI and resource limits.
/// @param environment Invocation alias registry, cache, and exact-read budget.
/// @return Full tracked-memory state at this boundary with no volatile argument rereads.
/// @errors Returns the exact-read or memory-layout diagnostic from the schema reader.
[[nodiscard]] core::Result<core::SchemaSnapshotBoundaryState>
capture_target_memory(core::contracts::IBaseDebugSession& session, const core::SnapshotCaptureSchema& schema,
                      const BoundSnapshotSchema& bound, const core::SnapshotRecordingRequest& request,
                      SnapshotCaptureEnvironment& environment) {
    auto state = capture_bound_schema(session, schema, bound, request.abi, request.thread, request.limits,
                                      environment, false);
    if (!state)
        return std::unexpected(state.error());
    for (const auto& supplemental : environment.active_target_schemas) {
        auto additional = capture_bound_schema(session, supplemental.schema, supplemental.bound, request.abi,
                                               request.thread, request.limits, environment, false);
        if (!additional)
            return std::unexpected(additional.error());
        state->cells.insert(state->cells.end(), additional->cells.begin(), additional->cells.end());
        state->write_cells.insert(state->write_cells.end(), additional->write_cells.begin(),
                                  additional->write_cells.end());
    }
    std::ranges::sort(state->cells, {}, &core::SchemaSnapshotCell::cell_id);
    std::ranges::sort(state->write_cells);
    return state;
}

/// Clones a post-call capture template so repeated execution of one static CALL gets unique object and cell IDs.
/// @param source Prepared schema referenced by one call-site descriptor.
/// @param ordinal Zero-based observed CALL ordinal used to make the schema instance stable within the record.
/// @return Owned schema instance whose address roots are unchanged but whose local identities cannot collide.
[[nodiscard]] core::SnapshotCaptureSchema
instantiate_post_call_schema(const core::SnapshotCaptureSchema& source, std::uint32_t ordinal) {
    auto result = source;
    const std::string suffix = ".instance." + std::to_string(ordinal);
    const auto template_id = source.schema_id;
    result.schema_id += suffix;
    std::unordered_map<std::string, std::string> object_ids;
    for (auto& object : result.objects) {
        const auto original_id = object.object_id;
        object.object_id += suffix;
        object_ids.emplace(original_id, object.object_id);
        if (object.base.root.kind == core::SnapshotAddressRootKind::bound_object &&
            object.base.root.schema_id == template_id)
            object.base.root.schema_id = result.schema_id;
    }
    std::unordered_map<std::string, std::string> binding_ids;
    for (auto& binding : result.bindings) {
        const auto original_id = binding.binding_id;
        binding.binding_id += suffix;
        binding_ids.emplace(original_id, binding.binding_id);
    }
    for (auto& object : result.objects)
        if (const auto count = binding_ids.find(object.count_binding_id); count != binding_ids.end())
            object.count_binding_id = count->second;
    for (auto& cell : result.cells) {
        cell.cell_id += suffix;
        if (const auto object = object_ids.find(cell.object_id); object != object_ids.end())
            cell.object_id = object->second;
        if (const auto count = binding_ids.find(cell.count_binding_id); count != binding_ids.end())
            cell.count_binding_id = count->second;
    }
    result.fingerprint += suffix;
    return result;
}

/// Adds memory first observed after a call to the prior state as its activation baseline before diffing the effect.
/// @param before Caller state captured before the CALL instruction.
/// @param after Caller state captured after return, including any newly activated post-call objects.
/// @return A full state with new cells initialized to their first observable values.
[[nodiscard]] core::SchemaSnapshotBoundaryState
extend_effect_baseline(const core::SchemaSnapshotBoundaryState& before,
                       const core::SchemaSnapshotBoundaryState& after) {
    auto result = before;
    for (const auto& cell : after.cells) {
        if (std::ranges::find(result.cells, cell.cell_id, &core::SchemaSnapshotCell::cell_id) != result.cells.end())
            continue;
        result.cells.push_back(cell);
        if (cell.write)
            result.write_cells.push_back(cell.cell_id);
    }
    std::ranges::sort(result.cells, {}, &core::SchemaSnapshotCell::cell_id);
    std::ranges::sort(result.write_cells);
    return result;
}

/// Shifts one normalized pointer when a newly discovered view moves its canonical object origin backward.
/// @param value Snapshot value that may reference the rebased object.
/// @param object_id Canonical allocation whose origin changed.
/// @param amount Positive byte distance added before the old origin.
/// @return Empty success when the reference is unchanged or safely shifted.
/// @errors Returns invalid_argument if the normalized reference offset would overflow.
[[nodiscard]] core::Result<void> rebase_value(core::SchemaSnapshotValue& value, std::string_view object_id,
                                              std::uint64_t amount) {
    if (value.kind != core::SchemaSnapshotValueKind::object_reference || value.object_id != object_id)
        return {};
    if (value.object_offset > std::numeric_limits<std::uint64_t>::max() - amount)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Object reference offset overflows during canonical rebasing."));
    value.object_offset += amount;
    return {};
}

/// Rebases one captured cell's logical offset and any pointer elements it contains.
/// @param cell Snapshot cell to update in place.
/// @param object_id Canonical allocation whose origin changed.
/// @param amount Positive byte distance added before the old origin.
/// @return Empty success after the cell and nested object references remain representable.
/// @errors Returns invalid_argument when a cell or pointer offset overflows.
[[nodiscard]] core::Result<void> rebase_cell(core::SchemaSnapshotCell& cell, std::string_view object_id,
                                             std::uint64_t amount) {
    if (cell.object_id == object_id) {
        if (cell.offset > std::numeric_limits<std::uint64_t>::max() - amount)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Cell offset overflows during canonical rebasing."));
        cell.offset += amount;
    }
    for (auto& value : cell.values) {
        auto shifted = rebase_value(value, object_id, amount);
        if (!shifted)
            return shifted;
    }
    return {};
}

/// Rebases a boundary's cells and bindings after an overlapping schema reveals an earlier allocation origin.
/// @param state Boundary state whose cell coordinates or pointer references may name the moved object.
/// @param object_id Canonical allocation whose origin changed.
/// @param amount Positive byte distance added before the old origin.
/// @return Empty success when every affected value remains representable.
/// @errors Returns invalid_argument if a cell or pointer offset overflows.
[[nodiscard]] core::Result<void> rebase_boundary(core::SchemaSnapshotBoundaryState& state,
                                                 std::string_view object_id, std::uint64_t amount) {
    for (auto& cell : state.cells) {
        auto shifted = rebase_cell(cell, object_id, amount);
        if (!shifted)
            return shifted;
    }
    for (auto& binding : state.bindings) {
        auto shifted = rebase_value(binding.value, object_id, amount);
        if (!shifted)
            return shifted;
    }
    return {};
}

/// Rebases a patch value whose normalized pointer references the expanded canonical object.
/// @param patches Mutable patch list serialized against the current object coordinates.
/// @param object_id Canonical allocation whose origin changed.
/// @param amount Positive byte distance added before the old origin.
/// @return Empty success after every pointer value remains representable.
/// @errors Returns invalid_argument when a normalized pointer offset overflows.
[[nodiscard]] core::Result<void> rebase_patches(std::span<core::SchemaSnapshotPatch> patches,
                                                std::string_view object_id, std::uint64_t amount) {
    for (auto& patch : patches) {
        auto shifted = rebase_value(patch.value, object_id, amount);
        if (!shifted)
            return shifted;
    }
    return {};
}

/// Applies every pending allocation-origin shift to prior cells, pointers, and the current pre-call state.
/// @param snapshot Mutable record containing all previously persisted boundary values.
/// @param previous_state Last caller checkpoint retained by the delta state machine.
/// @param environment Invocation address map containing pending object-base revisions.
/// @param current_state Optional caller state captured immediately before the schema that revealed an alias.
/// @return Empty success when all logical offsets match the updated canonical allocation map.
/// @errors Returns invalid_argument if any rebase exceeds portable offset bounds.
[[nodiscard]] core::Result<void> apply_pending_object_rebases(
    core::SchemaFunctionSnapshot& snapshot, core::SchemaSnapshotBoundaryState& previous_state,
    SnapshotCaptureEnvironment& environment, core::SchemaSnapshotBoundaryState* current_state = nullptr) {
    for (const auto& rebase : environment.pending_object_rebases) {
        const auto shift_cells = [&](std::vector<core::SchemaSnapshotCell>& cells) -> core::Result<void> {
            for (auto& cell : cells) {
                auto shifted = rebase_cell(cell, rebase.object_id, rebase.added_prefix_bytes);
                if (!shifted)
                    return shifted;
            }
            return {};
        };
        auto shifted = shift_cells(snapshot.layout);
        if (!shifted)
            return shifted;
        shifted = shift_cells(snapshot.base);
        if (!shifted)
            return shifted;
        shifted = rebase_boundary(previous_state, rebase.object_id, rebase.added_prefix_bytes);
        if (!shifted)
            return shifted;
        if (current_state != nullptr) {
            shifted = rebase_boundary(*current_state, rebase.object_id, rebase.added_prefix_bytes);
            if (!shifted)
                return shifted;
        }
        for (auto& binding : snapshot.arguments) {
            shifted = rebase_value(binding.value, rebase.object_id, rebase.added_prefix_bytes);
            if (!shifted)
                return shifted;
        }
        for (auto& call : snapshot.calls) {
            shifted = rebase_patches(call.caller_delta, rebase.object_id, rebase.added_prefix_bytes);
            if (!shifted)
                return shifted;
            shifted = rebase_boundary(call.callee_enter, rebase.object_id, rebase.added_prefix_bytes);
            if (!shifted)
                return shifted;
            shifted = rebase_boundary(call.callee_leave, rebase.object_id, rebase.added_prefix_bytes);
            if (!shifted)
                return shifted;
            shifted = rebase_patches(call.effect, rebase.object_id, rebase.added_prefix_bytes);
            if (!shifted)
                return shifted;
        }
        for (auto& post_call : snapshot.post_calls) {
            shifted = rebase_boundary(post_call.state, rebase.object_id, rebase.added_prefix_bytes);
            if (!shifted)
                return shifted;
        }
        shifted = rebase_patches(snapshot.final_delta, rebase.object_id, rebase.added_prefix_bytes);
        if (!shifted)
            return shifted;
        shifted = rebase_boundary(snapshot.leave, rebase.object_id, rebase.added_prefix_bytes);
        if (!shifted)
            return shifted;
    }
    environment.pending_object_rebases.clear();
    return {};
}

} // namespace recorder_detail

/// Implements one synchronous schema-driven snapshot operation against any debugger session with the optional facet.
class SchemaFunctionSnapshotRecorder final : public core::contracts::ITestSnapshotRecorder {
public:
    /// Records a complete target activation using only caller-prepared boundary and capture metadata.
    /// @param session Debugger session used for module, symbol, register, and exact memory reads.
    /// @param request Target/callee ENTER/LEAVE schemas, explicit CALL/RET sites, ABI facts, and resource limits.
    /// @return Complete portable record after the provider confirms normal return of the selected activation.
    /// @errors Returns unsupported without the optional execution facet and typed validation/provider errors otherwise.
    [[nodiscard]] core::Result<core::SchemaFunctionSnapshot>
    record(core::contracts::IBaseDebugSession& session, const core::SnapshotRecordingRequest& request) override {
        telemetry::Span span{"test_snapshot.record", request.operation_id, telemetry::SpanKind::internal, "debugger"};
        span.attribute("recode.test_snapshot.schema_count", static_cast<std::int64_t>(request.schemas.size()));
        span.attribute("recode.test_snapshot.call_site_count", static_cast<std::int64_t>(request.call_sites.size()));
        const auto fail = [&](core::Error error, std::string_view stage)
            -> core::Result<core::SchemaFunctionSnapshot> {
            span.attribute("recode.test_snapshot.failure_stage", stage);
            span.fail(error, stage);
            telemetry::log_diagnostic(telemetry::Severity::error, "test_snapshot", stage, error);
            return std::unexpected(std::move(error));
        };

        const auto valid = validate_snapshot_request(request);
        if (!valid)
            return fail(valid.error(), "validate_request");
        auto* execution = session.snapshot_execution_control();
        if (execution == nullptr)
            return fail(core::Error::make(core::DiagnosticCode::unsupported,
                                          "Debugger session does not expose snapshot execution control.",
                                          "Use a provider that implements the optional debugger snapshot facet."),
                        "execution_capability");

        std::vector<recorder_detail::ResolvedCallSite> call_sites;
        call_sites.reserve(request.call_sites.size());
        for (const auto& site : request.call_sites) {
            auto instruction = resolve_snapshot_address(session, site.instruction);
            if (!instruction)
                return fail(instruction.error(), "resolve_call_site");
            auto continuation = resolve_snapshot_address(session, site.continuation);
            if (!continuation)
                return fail(continuation.error(), "resolve_call_continuation");
            call_sites.push_back(recorder_detail::ResolvedCallSite{std::addressof(site), *instruction, *continuation});
        }
        // Resolve callee identities through the same module abstraction as targets so imported symbols work without
        // adding provider-specific Kernel32 or same-image special cases to the recorder.
        for (const auto& callee : request.callees) {
            auto identity = resolve_snapshot_address(session, callee.identity);
            if (!identity)
                return fail(identity.error(), "resolve_callee_identity");
        }
        std::ranges::sort(call_sites, [](const auto& left, const auto& right) {
            return std::tie(left.instruction.space.name(), left.instruction.offset) <
                   std::tie(right.instruction.space.name(), right.instruction.offset);
        });
        for (std::size_t index = 1U; index < call_sites.size(); ++index)
            if (call_sites[index - 1U].instruction == call_sites[index].instruction)
                return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                              "Two supplied call-site keys resolve to the same instruction address."),
                            "resolve_call_site");

        std::vector<core::Address> call_addresses;
        for (const auto& site : call_sites)
            call_addresses.push_back(site.instruction);
        std::vector<core::Address> return_addresses;
        for (const auto& selector : request.return_sites) {
            auto address = resolve_snapshot_address(session, selector);
            if (!address)
                return fail(address.error(), "resolve_return_site");
            if (std::ranges::find(return_addresses, *address) != return_addresses.end())
                return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                              "Two supplied RET selectors resolve to the same address."),
                            "resolve_return_site");
            return_addresses.push_back(*address);
        }
        std::ranges::sort(return_addresses, [](const auto& left, const auto& right) {
            return std::tie(left.space.name(), left.offset) < std::tie(right.space.name(), right.offset);
        });
        auto target_entry = resolve_snapshot_address(session, request.target);
        if (!target_entry)
            return fail(target_entry.error(), "resolve_target");

        auto lease = execution->acquire_snapshot_lease(request.thread);
        if (!lease)
            return fail(lease.error(), "acquire_execution_lease");
        auto stop = execution->start_snapshot_function(*target_entry, request.thread);
        if (!stop)
            return fail(stop.error(), "target_entry");
        if (stop->kind != core::SnapshotExecutionBoundaryKind::target_entry ||
            stop->instruction != *target_entry ||
            (request.thread && stop->token.thread != *request.thread) ||
            stop->token.session_identity.empty() || stop->token.activation_identity.empty())
            return fail(core::Error::make(core::DiagnosticCode::conflict,
                                          "Provider did not stop at the requested target entry activation."),
                        "target_entry");
        const auto owner = *stop;
        SnapshotCaptureEnvironment environment{.address_space = stop->instruction.space};
        const auto enter_result = recorder_detail::find_schema(request, request.enter_schema_id);
        if (!enter_result)
            return fail(enter_result.error(), "bind_target_entry");
        const auto& target_enter = **enter_result;
        auto target_bound = bind_snapshot_schema(session, target_enter, request.abi, request.thread, request.limits,
                                                 environment);
        if (!target_bound)
            return fail(target_bound.error(), "bind_target_entry");
        // All entry objects are bound before the first serialized cell exists, so any shared-root range expansion
        // discovered among those declarations is already reflected in the initial state coordinates.
        environment.pending_object_rebases.clear();
        auto base_state = capture_bound_schema(session, target_enter, *target_bound, request.abi, request.thread,
                                               request.limits, environment, true);
        if (!base_state)
            return fail(base_state.error(), "capture_base");
        environment.schemas.insert_or_assign(request.enter_schema_id, *target_bound);
        auto previous_state = *base_state;

        core::SchemaFunctionSnapshot snapshot;
        snapshot.target_key = request.target_key;
        snapshot.schema_id = request.enter_schema_id;
        snapshot.schema_fingerprint = recorder_detail::request_fingerprint(request);
        snapshot.abi = request.abi;
        snapshot.coverage = request.coverage;
        snapshot.concurrency = request.concurrency;
        snapshot.base = base_state->cells;
        snapshot.layout = base_state->cells;
        for (const auto& binding : base_state->bindings)
            if (binding.role == "argument")
                snapshot.arguments.push_back(binding);
        std::ranges::sort(snapshot.arguments, [](const auto& left, const auto& right) {
            const auto left_index = left.argument_index.value_or(std::numeric_limits<std::uint32_t>::max());
            const auto right_index = right.argument_index.value_or(std::numeric_limits<std::uint32_t>::max());
            return std::tie(left_index, left.binding_id) < std::tie(right_index, right.binding_id);
        });
        const bool has_configured_window =
            std::ranges::any_of(request.schemas, [](const auto& schema) {
                return std::ranges::any_of(schema.objects, [](const auto& object) {
                           return object.extent_kind == core::SnapshotExtentKind::configured_window;
                       }) ||
                       std::ranges::any_of(schema.cells, [](const auto& cell) {
                           return cell.count_kind == core::SnapshotCountKind::configured;
                       });
            });
        if (has_configured_window)
            snapshot.coverage = core::SnapshotCoverage::bounded_window;

        std::uint32_t observed_calls{};
        /// Captures call-result memory at its first valid boundary and adds that view to later caller checkpoints.
        /// @param site Static call descriptor whose result route may need one post-call capture.
        /// @param ordinal Zero-based observed CALL ordinal used to instantiate unique memory identities.
        /// @return Empty success when the site has no result-rooted memory, otherwise the captured state is retained.
        /// @errors Returns missing-schema, provider, memory, or configured object-limit diagnostics.
        const auto capture_post_call = [&](const core::SnapshotCallSiteSchema& site, std::uint32_t ordinal,
                                           core::SchemaSnapshotBoundaryState& before_call) -> core::Result<void> {
            if (site.post_call_schema_id.empty())
                return {};
            auto template_result = recorder_detail::find_schema(request, site.post_call_schema_id);
            if (!template_result)
                return std::unexpected(template_result.error());
            auto instance = recorder_detail::instantiate_post_call_schema(**template_result, ordinal);
            auto bound = bind_snapshot_schema(session, instance, request.abi, request.thread, request.limits,
                                              environment);
            if (!bound)
                return std::unexpected(bound.error());
            auto rebased = recorder_detail::apply_pending_object_rebases(snapshot, previous_state, environment,
                                                                         std::addressof(before_call));
            if (!rebased)
                return rebased;
            if (environment.objects.size() > request.limits.maximum_objects) {
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Observed post-call objects exceed the configured snapshot object limit."));
            }
            auto state = capture_bound_schema(session, instance, *bound, request.abi, request.thread,
                                              request.limits, environment, true);
            if (!state)
                return std::unexpected(state.error());
            for (const auto& cell : state->cells) {
                if (std::ranges::find(snapshot.layout, cell.cell_id,
                                      &core::SchemaSnapshotCell::cell_id) != snapshot.layout.end())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::conflict,
                        "A post-call memory schema generated a duplicate invocation cell identity."));
                snapshot.layout.push_back(cell);
                snapshot.base.push_back(cell);
                previous_state.cells.push_back(cell);
            }
            previous_state.write_cells.insert(previous_state.write_cells.end(), state->write_cells.begin(),
                                              state->write_cells.end());
            std::ranges::sort(snapshot.layout, {}, &core::SchemaSnapshotCell::cell_id);
            std::ranges::sort(snapshot.base, {}, &core::SchemaSnapshotCell::cell_id);
            std::ranges::sort(previous_state.cells, {}, &core::SchemaSnapshotCell::cell_id);
            std::ranges::sort(previous_state.write_cells);
            environment.schemas.insert_or_assign(instance.schema_id, *bound);
            snapshot.post_calls.push_back(core::SchemaSnapshotPostCall{
                ordinal, site.site_key, site.post_call_schema_id, instance.schema_id, *state});
            environment.active_target_schemas.push_back(
                ActiveTargetSupplementalSchema{std::move(instance), std::move(*bound)});
            return {};
        };

        /// Completes a target that stopped at its RET or already returned through a recorded tail call.
        /// @param return_stop Provider stop at a target RET or the selected activation's completed tail transfer.
        /// @param frame_already_completed True when Step Over observed the tail callee consume the target frame.
        /// @return Validated portable snapshot after final memory and ABI output capture.
        /// @errors Returns provider, schema, owner-frame, or snapshot-integrity diagnostics.
        const auto finish_record = [&](const core::SnapshotExecutionStop& return_stop,
                                       bool frame_already_completed) -> core::Result<core::SchemaFunctionSnapshot> {
            auto final_state = recorder_detail::capture_target_memory(session, target_enter, *target_bound, request,
                                                                      environment);
            if (!final_state)
                return fail(final_state.error(), "capture_final_state");
            auto final_delta = diff_snapshot_cells(previous_state.cells, final_state->cells);
            if (!final_delta)
                return fail(final_delta.error(), "diff_final_state");
            snapshot.final_delta = std::move(*final_delta);
            auto leave_schema_result = recorder_detail::find_schema(request, request.leave_schema_id);
            if (!leave_schema_result)
                return fail(leave_schema_result.error(), "capture_target_leave");
            const auto& leave_schema = **leave_schema_result;
            auto leave_bound = bind_snapshot_schema(session, leave_schema, request.abi, request.thread,
                                                    request.limits, environment);
            if (!leave_bound)
                return fail(leave_bound.error(), "capture_target_leave");
            auto leave_state = capture_bound_schema(session, leave_schema, *leave_bound, request.abi, request.thread,
                                                    request.limits, environment, true);
            if (!leave_state)
                return fail(leave_state.error(), "capture_target_leave");
            snapshot.leave = std::move(*leave_state);
            if (frame_already_completed) {
                if (return_stop.kind != core::SnapshotExecutionBoundaryKind::frame_complete)
                    return fail(core::Error::make(core::DiagnosticCode::conflict,
                                                  "Provider did not confirm the tail-completed target frame."),
                                "finish_tail_frame");
            } else {
                const auto completed = execution->finish_snapshot_function(return_stop.token, return_stop.instruction);
                if (!completed)
                    return fail(completed.error(), "finish_target_frame");
                const auto owner_valid = recorder_detail::validate_owner_stop(*completed, owner);
                if (!owner_valid)
                    return fail(owner_valid.error(), "validate_completion_owner");
                if (completed->kind != core::SnapshotExecutionBoundaryKind::frame_complete)
                    return fail(core::Error::make(core::DiagnosticCode::conflict,
                                                  "Provider did not confirm normal completion of the selected target frame."),
                                "finish_target_frame");
            }
            snapshot.objects = snapshot_objects(environment);
            snapshot.aliases = snapshot_aliases(environment);
            const auto serialized = serialize_schema_function_snapshot(snapshot);
            if (!serialized)
                return fail(serialized.error(), "validate_record");
            span.attribute("recode.test_snapshot.observed_call_count",
                           static_cast<std::int64_t>(observed_calls));
            span.attribute("recode.test_snapshot.mock_count", static_cast<std::int64_t>(snapshot.calls.size()));
            span.attribute("recode.test_snapshot.memory_bytes_read",
                           static_cast<std::int64_t>(environment.bytes_read));
            span.result("created");
            telemetry::log(telemetry::Severity::info, "test_snapshot",
                           "Provider-independent function snapshot recorded",
                           std::array{telemetry::Field{"recode.test_snapshot.observed_call_count",
                                                       static_cast<std::int64_t>(observed_calls)},
                                      telemetry::Field{"recode.test_snapshot.mock_count",
                                                       static_cast<std::int64_t>(snapshot.calls.size())},
                                      telemetry::Field{"recode.test_snapshot.memory_bytes_read",
                                                       static_cast<std::int64_t>(environment.bytes_read)},
                                      telemetry::Field{"recode.test_snapshot.schema_coverage",
                                                       snapshot.coverage == core::SnapshotCoverage::bounded_window
                                                           ? std::string{"bounded_window"}
                                                           : std::string{"declared_complete"}}});
            return std::move(snapshot);
        };

        for (;;) {
            environment.read_cache.clear();
            auto next = execution->continue_snapshot_function(stop->token, call_addresses, return_addresses);
            if (!next)
                return fail(next.error(), "continue_to_boundary");
            auto owner_valid = recorder_detail::validate_owner_stop(*next, owner);
            if (!owner_valid)
                return fail(owner_valid.error(), "validate_boundary_owner");
            if (next->kind == core::SnapshotExecutionBoundaryKind::call_instruction) {
                if (++observed_calls > request.limits.maximum_calls)
                    return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                  "Runtime call count exceeds the configured invocation limit."),
                                "call_limit");
                const auto site = std::ranges::find(call_sites, next->instruction,
                                                    &recorder_detail::ResolvedCallSite::instruction);
                if (site == call_sites.end())
                    return fail(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                  "Provider stopped at a CALL that was not supplied in the request."),
                                "call_site");
                auto pre_state = recorder_detail::capture_target_memory(session, target_enter, *target_bound, request,
                                                                        environment);
                if (!pre_state)
                    return fail(pre_state.error(), "capture_caller_pre_state");
                auto caller_delta = diff_snapshot_cells(previous_state.cells, pre_state->cells);
                if (!caller_delta)
                    return fail(caller_delta.error(), "diff_caller_pre_state");

                const core::SnapshotCalleeSchema* callee{};
                const core::SnapshotCaptureSchema* callee_leave_schema{};
                std::optional<core::SchemaSnapshotBoundaryState> callee_enter;
                if (site->schema->mode == core::SnapshotCallMode::mock) {
                    auto callee_result = recorder_detail::find_callee(request, site->schema->callee_key);
                    if (!callee_result)
                        return fail(callee_result.error(), "bind_callee");
                    callee = *callee_result;
                    auto enter_schema_result = recorder_detail::find_schema(request, callee->enter_schema_id);
                    auto leave_schema_result = recorder_detail::find_schema(request, callee->leave_schema_id);
                    if (!enter_schema_result || !leave_schema_result)
                        return fail(!enter_schema_result ? enter_schema_result.error() : leave_schema_result.error(),
                                    "bind_callee");
                    const auto& enter_schema = **enter_schema_result;
                    callee_leave_schema = *leave_schema_result;
                    auto enter_bound = bind_snapshot_schema(session, enter_schema, request.abi, request.thread,
                                                             request.limits, environment);
                    if (!enter_bound)
                        return fail(enter_bound.error(), "capture_callee_enter");
                    const auto rebased = recorder_detail::apply_pending_object_rebases(
                        snapshot, previous_state, environment, std::addressof(*pre_state));
                    if (!rebased)
                        return fail(rebased.error(), "rebase_caller_state");
                    auto enter_state = capture_bound_schema(session, enter_schema, *enter_bound, request.abi,
                                                            request.thread, request.limits, environment, true);
                    if (!enter_state)
                        return fail(enter_state.error(), "capture_callee_enter");
                    environment.schemas.insert_or_assign(callee->enter_schema_id, *enter_bound);
                    callee_enter = std::move(*enter_state);
                }

                const auto post_stop = execution->step_over_snapshot_call(next->token, site->instruction,
                                                                          site->continuation);
                if (!post_stop)
                    return fail(post_stop.error(), "step_over_call");
                owner_valid = recorder_detail::validate_owner_stop(*post_stop, owner);
                if (!owner_valid)
                    return fail(owner_valid.error(), "validate_call_return_owner");
                // A CALL result register only has its declared meaning at the exact continuation; pin every
                // result-rooted memory view now, before later target instructions or calls overwrite that register.
                environment.read_cache.clear();
                const auto post_call_state = capture_post_call(*site->schema, observed_calls - 1U, *pre_state);
                if (!post_call_state)
                    return fail(post_call_state.error(), "capture_call_result_memory");
                if (post_stop->kind == core::SnapshotExecutionBoundaryKind::frame_complete) {
                    // A tail callee has already returned from the target activation; preserve a known callee's
                    // boundary record before sharing the same final-state path as an ordinary target RET.
                    if (site->schema->mode == core::SnapshotCallMode::mock) {
                        if (callee == nullptr || callee_leave_schema == nullptr || !callee_enter)
                            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                          "Tail-call boundary lacks its prepared callee schemas."),
                                        "bind_tail_callee");
                        auto callee_leave_bound = bind_snapshot_schema(session, *callee_leave_schema, request.abi,
                                                                       request.thread, request.limits, environment);
                        if (!callee_leave_bound)
                            return fail(callee_leave_bound.error(), "capture_tail_callee_leave");
                        auto callee_leave = capture_bound_schema(session, *callee_leave_schema, *callee_leave_bound,
                                                                 request.abi, request.thread, request.limits,
                                                                 environment, true);
                        if (!callee_leave)
                            return fail(callee_leave.error(), "capture_tail_callee_leave");
                        environment.schemas.insert_or_assign(callee->leave_schema_id, *callee_leave_bound);
                        auto after_state = recorder_detail::capture_target_memory(
                            session, target_enter, *target_bound, request, environment);
                        if (!after_state)
                            return fail(after_state.error(), "capture_tail_effect");
                        const auto effect_baseline = recorder_detail::extend_effect_baseline(*pre_state, *after_state);
                        auto effect = diff_snapshot_cells(effect_baseline.cells, after_state->cells);
                        if (!effect)
                            return fail(effect.error(), "diff_tail_effect");
                        core::SchemaSnapshotCall call;
                        call.ordinal = static_cast<std::uint32_t>(snapshot.calls.size());
                        call.site_key = site->schema->site_key;
                        call.callee_key = callee->callee_key;
                        call.caller_delta = std::move(*caller_delta);
                        call.callee_enter = std::move(*callee_enter);
                        call.callee_leave = std::move(*callee_leave);
                        call.effect = std::move(*effect);
                        snapshot.calls.push_back(std::move(call));
                        previous_state = std::move(*after_state);
                    }
                    return finish_record(*post_stop, true);
                }
                if (post_stop->kind != core::SnapshotExecutionBoundaryKind::call_return ||
                    post_stop->instruction != site->continuation)
                    return fail(core::Error::make(core::DiagnosticCode::conflict,
                                                  "Provider did not stop at the exact supplied call continuation."),
                                "validate_call_return");
                if (site->schema->mode == core::SnapshotCallMode::passthrough) {
                    auto after_state = recorder_detail::capture_target_memory(session, target_enter, *target_bound,
                                                                              request, environment);
                    if (!after_state)
                        return fail(after_state.error(), "capture_passthrough_effect");
                    // Validate the returned state now, but retain the last serialized checkpoint so unrecorded
                    // passthrough writes remain visible in the next mock caller delta or final target delta.
                    auto passthrough_delta = diff_snapshot_cells(previous_state.cells, after_state->cells);
                    if (!passthrough_delta)
                        return fail(passthrough_delta.error(), "validate_passthrough_effect");
                    stop = *post_stop;
                    continue;
                }

                if (callee == nullptr || callee_leave_schema == nullptr || !callee_enter)
                    return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                  "Mock call boundary lacks its prepared callee schemas."),
                                "bind_callee");
                // Output paths reuse their pre-call object addresses even if the callee clobbered volatile registers.
                auto callee_leave_bound = bind_snapshot_schema(session, *callee_leave_schema, request.abi,
                                                               request.thread, request.limits, environment);
                if (!callee_leave_bound)
                    return fail(callee_leave_bound.error(), "capture_callee_leave");
                auto callee_leave = capture_bound_schema(session, *callee_leave_schema, *callee_leave_bound,
                                                         request.abi, request.thread, request.limits, environment,
                                                         true);
                if (!callee_leave)
                    return fail(callee_leave.error(), "capture_callee_leave");
                environment.schemas.insert_or_assign(callee->leave_schema_id, *callee_leave_bound);
                auto after_state = recorder_detail::capture_target_memory(session, target_enter, *target_bound,
                                                                          request, environment);
                if (!after_state)
                    return fail(after_state.error(), "capture_caller_effect");
                const auto effect_baseline = recorder_detail::extend_effect_baseline(*pre_state, *after_state);
                auto effect = diff_snapshot_cells(effect_baseline.cells, after_state->cells);
                if (!effect)
                    return fail(effect.error(), "diff_callee_effect");
                core::SchemaSnapshotCall call;
                call.ordinal = static_cast<std::uint32_t>(snapshot.calls.size());
                call.site_key = site->schema->site_key;
                call.callee_key = callee->callee_key;
                call.caller_delta = std::move(*caller_delta);
                call.callee_enter = std::move(*callee_enter);
                call.callee_leave = std::move(*callee_leave);
                call.effect = std::move(*effect);
                snapshot.calls.push_back(std::move(call));
                previous_state = std::move(*after_state);
                stop = *post_stop;
                continue;
            }
            if (next->kind != core::SnapshotExecutionBoundaryKind::target_return ||
                std::ranges::find(return_addresses, next->instruction) == return_addresses.end())
                return fail(core::Error::make(core::DiagnosticCode::conflict,
                                              "Provider stopped outside the supplied target CALL/RET boundaries."),
                            "validate_target_return");

            return finish_record(*next, false);
        }
    }
};

} // namespace recode::services::test_snapshots
