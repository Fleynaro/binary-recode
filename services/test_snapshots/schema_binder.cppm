// Module purpose: This module validates precomputed capture metadata and resolves stable module selectors. It fails before
// execution when IDs, paths, widths, call descriptions, or image selectors are incomplete or ambiguous.
export module recode.service.test_snapshots.schema_binder;

import std;
import recode.core;
import recode.core.contracts.debugger;

export namespace recode::services::test_snapshots {
namespace core = recode::core;

/// Compares module basenames with the case-insensitive spelling used by Windows image loaders.
/// @param left First basename supplied by a module snapshot or request.
/// @param right Second basename supplied by a module snapshot or request.
/// @return True when both names contain the same ASCII case-insensitive characters.
[[nodiscard]] inline bool module_name_equal(std::string_view left, std::string_view right) {
    if (left.size() != right.size())
        return false;
    return std::ranges::equal(left, right, [](char a, char b) {
        return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
    });
}

/// Validates request references and bounds before acquiring execution control.
/// @param request Complete caller-prepared schemas and target/call/return selectors.
/// @return Empty success when all keys and schema invariants are valid.
/// @errors Returns invalid_argument when a schema is incomplete or exceeds configured limits.
[[nodiscard]] core::Result<void> validate_snapshot_request(const core::SnapshotRecordingRequest& request) {
    if (request.target_key.empty() || request.enter_schema_id.empty() || request.leave_schema_id.empty() ||
        request.target.module.empty() ||
        (request.target.symbol.empty() == !request.target.relative_address.has_value()))
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Target identity, selector, and ENTER/LEAVE schema IDs are required."));
    if (request.abi.architecture.empty() || request.abi.calling_convention.empty() ||
        (request.abi.pointer_bytes != 4U && request.abi.pointer_bytes != 8U) ||
        request.abi.byte_order == core::debugger::ByteOrder::unknown)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Snapshot ABI requires architecture, convention, pointer width, and byte order."));
    if (request.return_sites.empty() || request.limits.default_array_elements == 0U ||
        request.limits.maximum_memory_bytes == 0U || request.limits.maximum_objects == 0U ||
        request.limits.maximum_calls == 0U || request.limits.maximum_path_steps == 0U ||
        request.call_sites.size() > request.limits.maximum_calls)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Return sites and positive bounded recorder limits are required."));
    std::unordered_map<std::string, const core::SnapshotCaptureSchema*> schemas;
    std::size_t object_count{};
    for (const auto& schema : request.schemas) {
        if (schema.schema_id.empty() || schema.fingerprint.empty() ||
            !schemas.emplace(schema.schema_id, std::addressof(schema)).second)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Capture schema IDs and fingerprints must be nonempty and unique."));
        object_count += schema.objects.size();
        if (object_count > request.limits.maximum_objects)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Capture schema object count exceeds its configured ceiling."));
        std::unordered_set<std::string> object_ids;
        for (const auto& object : schema.objects) {
            if (object.object_id.empty() || !object_ids.insert(object.object_id).second ||
                object.element_stride == 0U || object.maximum_elements == 0U ||
                (object.extent_kind == core::SnapshotExtentKind::fixed && object.fixed_bytes == 0U) ||
                (object.alignment != 0U && (object.alignment & (object.alignment - 1U)) != 0U) ||
                object.base.steps.size() > request.limits.maximum_path_steps)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Object IDs, extents, alignments, and address paths must be valid."));
            if (object.extent_kind == core::SnapshotExtentKind::count_binding &&
                std::ranges::none_of(schema.bindings, [&](const auto& binding) {
                    return binding.binding_id == object.count_binding_id;
                }))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Object extent references a missing count binding."));
        }
        std::unordered_set<std::string> binding_ids;
        for (const auto& binding : schema.bindings) {
            const bool unique_id = !binding.binding_id.empty() && binding_ids.insert(binding.binding_id).second;
            const bool has_exactly_one_storage = binding.stack_pointer_offset.has_value() !=
                                                  !binding.register_name.empty();
            const bool valid_width = binding.width != 0U && binding.width <= 64U &&
                                     (binding.encoding == core::SnapshotCellEncoding::bytes ||
                                      binding.width == request.abi.pointer_bytes);
            if (!unique_id || !has_exactly_one_storage || !valid_width)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         std::format("Binding '{}' in schema '{}' is invalid (width {}, register '{}', stack offset {}, encoding {}).",
                                                                     binding.binding_id, schema.schema_id,
                                                                     binding.width, binding.register_name,
                                                                     binding.stack_pointer_offset
                                                                         ? std::to_string(*binding.stack_pointer_offset)
                                                                         : std::string{"none"},
                                                                     std::to_underlying(binding.encoding)),
                                                         "Check that each binding has a unique ID, one register or stack location, and a width compatible with its encoding."));
        }
        std::unordered_set<std::string> cell_ids;
        for (const auto& cell : schema.cells) {
            if (cell.cell_id.empty() || !cell_ids.insert(cell.cell_id).second ||
                !object_ids.contains(cell.object_id) || cell.element_width == 0U || (!cell.read && !cell.write) ||
                cell.encoding == core::SnapshotCellEncoding::address_or_bytes ||
                (cell.encoding != core::SnapshotCellEncoding::bytes &&
                 cell.element_width != request.abi.pointer_bytes) ||
                (cell.count_kind == core::SnapshotCountKind::binding && cell.count_binding_id.empty()))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Cells need unique IDs, a declared object, nonzero width, access, and valid pointer size."));
            const auto stride = cell.stride == 0U ? cell.element_width : cell.stride;
            if (stride < cell.element_width)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Cell stride cannot be smaller than its element width."));
            if (cell.count_kind == core::SnapshotCountKind::binding &&
                !binding_ids.contains(cell.count_binding_id))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Cell count references a missing binding."));
        }
    }
    const auto enter = schemas.find(request.enter_schema_id);
    const auto leave = schemas.find(request.leave_schema_id);
    if (enter == schemas.end() || leave == schemas.end() ||
        enter->second->phase != core::SnapshotObservationPhase::target_enter ||
        leave->second->phase != core::SnapshotObservationPhase::target_leave)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Target ENTER/LEAVE schemas must exist and have their matching phases."));

    std::unordered_map<std::string, const core::SnapshotCalleeSchema*> callees;
    for (const auto& callee : request.callees) {
        if (callee.callee_key.empty() || !callees.emplace(callee.callee_key, std::addressof(callee)).second ||
            callee.identity.module.empty() ||
            (callee.identity.symbol.empty() == !callee.identity.relative_address.has_value()) ||
            !schemas.contains(callee.enter_schema_id) || !schemas.contains(callee.leave_schema_id) ||
            schemas.at(callee.enter_schema_id)->phase != core::SnapshotObservationPhase::before_call ||
            schemas.at(callee.leave_schema_id)->phase != core::SnapshotObservationPhase::after_call)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Callee keys must be unique and reference correctly phased schemas."));
    }
    std::unordered_set<std::string> sites;
    for (const auto& site : request.call_sites) {
        if (site.site_key.empty() || !sites.insert(site.site_key).second || site.instruction.module.empty() ||
            site.continuation.module.empty() ||
            (site.mode == core::SnapshotCallMode::mock && !callees.contains(site.callee_key)) ||
            (!site.post_call_schema_id.empty() &&
             (!schemas.contains(site.post_call_schema_id) ||
              schemas.at(site.post_call_schema_id)->phase != core::SnapshotObservationPhase::after_call)))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Call sites need unique selectors, valid mock schemas, and matching post-call schemas."));
    }
    for (const auto& site : request.return_sites)
        if (site.module.empty() || (site.symbol.empty() == !site.relative_address.has_value()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Each target RET needs a module-qualified symbol or RVA selector."));
    return {};
}

/// Resolves a module-qualified selector without serializing the resulting process address.
/// @param session Debugger session used for module enumeration and symbol lookup.
/// @param selector Caller-supplied module basename plus symbol or image-relative address.
/// @return The concrete address to store in an invocation-local bound plan.
/// @errors Returns invalid_argument for malformed selectors, resource_mismatch for missing modules or symbols, or provider errors.
[[nodiscard]] core::Result<core::Address> resolve_snapshot_address(core::contracts::IBaseDebugSession& session,
                                                                   const core::SnapshotAddressSelector& selector) {
    if (selector.module.empty() || (selector.symbol.empty() == !selector.relative_address.has_value()))
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Address selector must name a module and exactly one of symbol or RVA."));
    const auto modules = session.modules();
    if (!modules)
        return std::unexpected(modules.error());
    if (!selector.symbol.empty()) {
        const auto address = session.resolve_symbol(selector.symbol);
        if (!address)
            return std::unexpected(address.error());
        const auto owner = std::ranges::find_if(*modules, [&](const auto& module) {
            return module_name_equal(module.name, selector.module) && address->space == module.base.space &&
                   address->offset >= module.base.offset && address->offset - module.base.offset < module.size;
        });
        if (owner == modules->end())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "Resolved symbol is not inside the selected module."));
        return *address;
    }
    const auto module = std::ranges::find_if(*modules, [&](const auto& item) {
        return module_name_equal(item.name, selector.module);
    });
    if (module == modules->end())
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                 "Selected module is not loaded."));
    if (*selector.relative_address >= module->size)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Module-relative selector falls outside the loaded image."));
    return module->base.add(*selector.relative_address);
}

} // namespace recode::services::test_snapshots
