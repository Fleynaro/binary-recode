// Module purpose: This module pins caller-prepared object paths once and reads exact register/memory values at stops.
// Its invocation-local address map prevents later register clobbers from changing which target memory is observed.
export module recode.service.test_snapshots.state_capture;

import std;
import recode.core;
import recode.core.contracts.debugger;
import recode.service.test_snapshots.schema_binder;

export namespace recode::services::test_snapshots {
namespace core = recode::core;

/// Owns one schema object's resolved address and normalized layout view.
struct BoundSnapshotObject {
    /// Concrete address used only during the current recording invocation.
    core::Address base;
    /// Exact extent of this schema-local view.
    std::uint64_t view_size{};
    /// Stable allocation identity shared by exact and interior aliases.
    std::string canonical_id;
    /// Offset of this view from its canonical allocation base.
    std::uint64_t canonical_offset{};
    /// True when an optional schema object resolved to null.
    bool absent{};
};

/// Retains register values and object addresses captured at one dynamic schema entry.
struct BoundSnapshotSchema {
    /// Schema key used by bound-object paths.
    std::string schema_id;
    /// Concrete object views saved at this entry.
    std::unordered_map<std::string, BoundSnapshotObject> objects;
    /// Exact raw values captured for this schema's register and stack bindings.
    std::unordered_map<std::string, std::vector<core::Byte>> raw_bindings;
};

/// Retains one runtime-instantiated schema for memory whose root appeared at a later call boundary.
struct ActiveTargetSupplementalSchema {
    /// Invocation-unique schema recipe with cell/object IDs scoped to this observed call.
    core::SnapshotCaptureSchema schema;
    /// Concrete object addresses pinned from the call's ABI result register.
    BoundSnapshotSchema bound;
};

/// Records a canonical allocation base that moved backward to include an overlapping later view.
struct SnapshotObjectRebase {
    /// Canonical object identity whose serialized coordinate origin moved.
    std::string object_id;
    /// Bytes to add to prior cell offsets and normalized object references.
    std::uint64_t added_prefix_bytes{};
};

/// Collects invocation-local bindings and exact-read state shared by boundary captures.
struct SnapshotCaptureEnvironment {
    /// Address space supplied by the provider's first target-entry stop.
    core::AddressSpaceId address_space;
    /// Dynamic schemas available to later bound-object roots.
    std::unordered_map<std::string, BoundSnapshotSchema> schemas;
    /// Post-call target-memory views that remain tracked until the target returns.
    std::vector<ActiveTargetSupplementalSchema> active_target_schemas;
    /// Coordinate shifts awaiting application to previously captured snapshot values.
    std::vector<SnapshotObjectRebase> pending_object_rebases;
    /// Canonical allocation sizes serialized in the record.
    std::vector<core::SchemaSnapshotObject> objects;
    /// Concrete canonical allocation bases used only to normalize pointers.
    std::vector<std::pair<core::Address, std::string>> object_bases;
    /// Address-free schema aliases in first-observation order.
    std::vector<core::SchemaSnapshotAlias> aliases;
    /// Bytes transferred across all exact memory reads in this invocation.
    std::uint64_t bytes_read{};
    /// Identical reads shared among schemas at one stopped boundary.
    std::map<std::tuple<std::string, std::uint64_t, std::size_t>, std::vector<core::Byte>> read_cache;
};

/// Decodes up to eight raw bytes using the declared target byte order.
/// @param bytes Exact bytes of one integer, count, or pointer.
/// @param order Byte order declared by the target ABI.
/// @return Unsigned value represented by the supplied bytes.
/// @errors Returns invalid_argument for unknown byte order or widths outside one through eight bytes.
[[nodiscard]] core::Result<std::uint64_t> decode_unsigned(std::span<const core::Byte> bytes,
                                                          core::debugger::ByteOrder order) {
    if (bytes.empty() || bytes.size() > sizeof(std::uint64_t) || order == core::debugger::ByteOrder::unknown)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "A pointer or count needs one to eight bytes and known byte order."));
    std::uint64_t value{};
    if (order == core::debugger::ByteOrder::little) {
        for (std::size_t index = 0; index < bytes.size(); ++index)
            value |= static_cast<std::uint64_t>(bytes[index]) << (index * 8U);
    } else {
        for (const auto byte : bytes)
            value = (value << 8U) | byte;
    }
    return value;
}

/// Encodes exact bytes as deterministic lowercase hexadecimal.
/// @param bytes Byte sequence to preserve without numeric or floating-point conversion.
/// @return Two lowercase hexadecimal digits for each byte.
[[nodiscard]] std::string encode_hex(std::span<const core::Byte> bytes) {
    constexpr std::string_view digits{"0123456789abcdef"};
    std::string result;
    result.reserve(bytes.size() * 2U);
    for (const auto byte : bytes) {
        result.push_back(digits[byte >> 4U]);
        result.push_back(digits[byte & 0x0fU]);
    }
    return result;
}

/// Reads one exact range, checking the requested, transferred, and returned byte counts.
/// @param session Debugger session stopped under an exclusive snapshot lease.
/// @param address First address in the selected target process.
/// @param size Exact requested byte count; zero is handled without a provider call.
/// @param environment Per-invocation exact-read cache and transfer budget.
/// @param maximum_bytes Maximum total bytes allowed by the recording request.
/// @return Owned bytes matching the exact requested range.
/// @errors Returns the provider error or resource_unavailable for a short read or exhausted budget.
[[nodiscard]] core::Result<std::vector<core::Byte>>
read_exact(core::contracts::IBaseDebugSession& session, core::Address address, std::size_t size,
           SnapshotCaptureEnvironment& environment, std::uint64_t maximum_bytes) {
    if (size == 0U)
        return std::vector<core::Byte>{};
    const auto key = std::tuple{address.space.name(), address.offset, size};
    if (const auto cached = environment.read_cache.find(key); cached != environment.read_cache.end())
        return cached->second;
    if (environment.bytes_read > maximum_bytes || size > maximum_bytes - environment.bytes_read)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Snapshot memory reads exceed the configured byte budget."));
    const auto read = session.read_memory(address, size);
    if (!read)
        return std::unexpected(read.error());
    if (read->start != address || read->requested_size != size || read->transferred_size != size ||
        read->bytes.size() != size || !read->complete())
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 std::format("Debugger returned an incomplete snapshot memory read in space '{}' at 0x{:X} (requested {}, transferred {}, returned {}).",
                                                             address.space.name(), address.offset, size,
                                                             read->transferred_size, read->bytes.size()),
                                                 "Reduce the schema's bounded memory extent or choose an address range fully readable at this boundary."));
    environment.bytes_read += size;
    environment.read_cache.emplace(key, read->bytes.values());
    return read->bytes.values();
}

/// Reads a declared byte slice from one named register.
/// @param session Debugger session at the current coherent stop.
/// @param name Register name supplied by the ABI schema.
/// @param offset First byte within the returned register value.
/// @param width Exact number of bytes to return.
/// @param thread Thread that owns the selected stop.
/// @return The requested register bytes in provider order.
/// @errors Returns provider errors or invalid_argument for an out-of-range slice.
[[nodiscard]] core::Result<std::vector<core::Byte>>
read_register_slice(core::contracts::IBaseDebugSession& session, std::string_view name, std::uint32_t offset,
                    std::uint32_t width, std::optional<core::debugger::ThreadId> thread) {
    const auto value = session.read_register(name, thread);
    if (!value)
        return std::unexpected(value.error());
    const auto& bytes = value->raw_value.values();
    if (offset > bytes.size() || width > bytes.size() - offset)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Capture schema register slice exceeds the reported value width."));
    return std::vector<core::Byte>{bytes.begin() + offset, bytes.begin() + offset + width};
}

/// Captures all declared scalar bindings before binding objects that may use their values.
/// @param session Debugger session stopped at the schema's observation phase.
/// @param schema Register and stack binding declarations.
/// @param abi Pointer width, byte order, and stack-pointer register.
/// @param thread Thread owning the selected invocation.
/// @param environment Invocation address space, cache, and read budget.
/// @param maximum_bytes Request-level exact-read ceiling.
/// @return Raw binding bytes indexed by schema-local identity.
/// @errors Returns provider errors, short reads, or invalid stack arithmetic.
[[nodiscard]] core::Result<std::unordered_map<std::string, std::vector<core::Byte>>>
capture_raw_bindings(core::contracts::IBaseDebugSession& session, const core::SnapshotCaptureSchema& schema,
                     const core::SnapshotAbiSchema& abi, std::optional<core::debugger::ThreadId> thread,
                     SnapshotCaptureEnvironment& environment, std::uint64_t maximum_bytes) {
    std::unordered_map<std::string, std::vector<core::Byte>> bindings;
    for (const auto& binding : schema.bindings) {
        if (!binding.stack_pointer_offset) {
            auto bytes = read_register_slice(session, binding.register_name, binding.register_byte_offset,
                                             binding.width, thread);
            if (!bytes)
                return std::unexpected(bytes.error());
            bindings.emplace(binding.binding_id, std::move(*bytes));
            continue;
        }
        auto stack = read_register_slice(session, abi.stack_pointer_register, 0U, abi.pointer_bytes, thread);
        if (!stack)
            return std::unexpected(stack.error());
        const auto stack_pointer = decode_unsigned(*stack, abi.byte_order);
        if (!stack_pointer)
            return std::unexpected(stack_pointer.error());
        core::Address address{environment.address_space, *stack_pointer};
        const auto displacement = *binding.stack_pointer_offset;
        auto adjusted = displacement >= 0
                            ? address.add(static_cast<std::uint64_t>(displacement))
                            : address.subtract(static_cast<std::uint64_t>(-(displacement + 1)) + 1U);
        if (!adjusted)
            return std::unexpected(adjusted.error());
        auto bytes = read_exact(session, *adjusted, binding.width, environment, maximum_bytes);
        if (!bytes)
            return std::unexpected(bytes.error());
        bindings.emplace(binding.binding_id, std::move(*bytes));
    }
    return bindings;
}

/// Resolves one root and its explicit add/dereference steps.
/// @param session Debugger session used for symbol reads and pointer loads.
/// @param expression Producer-supplied address route.
/// @param abi Explicit pointer size and byte order.
/// @param thread Thread that owns the stopped boundary.
/// @param environment Previously bound objects and target address space.
/// @param maximum_bytes Request-level read ceiling.
/// @return Concrete address retained only in the transient bound plan.
/// @errors Returns provider errors or invalid_argument/resource_unavailable for invalid routes.
[[nodiscard]] core::Result<core::Address>
resolve_snapshot_expression(core::contracts::IBaseDebugSession& session,
                            const core::SnapshotAddressExpression& expression, const core::SnapshotAbiSchema& abi,
                            std::optional<core::debugger::ThreadId> thread,
                            SnapshotCaptureEnvironment& environment, std::uint64_t maximum_bytes) {
    core::Address address{environment.address_space, 0U};
    const auto& root = expression.root;
    if (root.kind == core::SnapshotAddressRootKind::register_value) {
        auto bytes = read_register_slice(session, root.register_name, 0U, abi.pointer_bytes, thread);
        if (!bytes)
            return std::unexpected(bytes.error());
        auto value = decode_unsigned(*bytes, abi.byte_order);
        if (!value)
            return std::unexpected(value.error());
        address.offset = *value;
    } else if (root.kind == core::SnapshotAddressRootKind::module_symbol) {
        auto resolved = resolve_snapshot_address(session,
            core::SnapshotAddressSelector{root.module, root.symbol, root.relative_address});
        if (!resolved)
            return std::unexpected(resolved.error());
        address = *resolved;
    } else {
        const auto schema = environment.schemas.find(root.schema_id);
        if (schema == environment.schemas.end())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Bound-object root references a schema not entered in this invocation."));
        const auto object = schema->second.objects.find(root.object_id);
        if (object == schema->second.objects.end() || object->second.absent)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Bound-object root references an absent or unknown object."));
        address = object->second.base;
    }
    for (const auto& step : expression.steps) {
        if (step.kind == core::SnapshotAddressStepKind::add_offset) {
            auto adjusted = step.offset >= 0
                                ? address.add(static_cast<std::uint64_t>(step.offset))
                                : address.subtract(static_cast<std::uint64_t>(-(step.offset + 1)) + 1U);
            if (!adjusted)
                return std::unexpected(adjusted.error());
            address = *adjusted;
        } else {
            auto bytes = read_exact(session, address, abi.pointer_bytes, environment, maximum_bytes);
            if (!bytes)
                return std::unexpected(bytes.error());
            auto pointer = decode_unsigned(*bytes, abi.byte_order);
            if (!pointer)
                return std::unexpected(pointer.error());
            if (*pointer == 0U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Address route attempts to dereference a null pointer."));
            address.offset = *pointer;
        }
    }
    return address;
}

/// Computes an object's bounded byte extent from its declared count rule.
/// @param object Object recipe with fixed or counted extent.
/// @param bindings Raw scalar values captured at this boundary.
/// @param abi Explicit count byte order.
/// @param limits Request array limits.
/// @return Exact object byte size.
/// @errors Returns invalid_argument for a missing count or arithmetic overflow, resource_unavailable for excess count.
[[nodiscard]] core::Result<std::uint64_t>
snapshot_object_extent(const core::SnapshotObjectSchema& object,
                       const std::unordered_map<std::string, std::vector<core::Byte>>& bindings,
                       const core::SnapshotAbiSchema& abi, const core::SnapshotRecorderLimits& limits) {
    if (object.extent_kind == core::SnapshotExtentKind::fixed)
        return object.fixed_bytes;
    std::uint64_t count{};
    if (object.extent_kind == core::SnapshotExtentKind::configured_window) {
        count = std::min(limits.default_array_elements, object.maximum_elements);
    } else {
        const auto raw = bindings.find(object.count_binding_id);
        if (raw == bindings.end())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Object count binding was not captured."));
        auto decoded = decode_unsigned(raw->second, abi.byte_order);
        if (!decoded)
            return std::unexpected(decoded.error());
        count = *decoded;
        if (count > object.maximum_elements)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Object element count exceeds its declared maximum."));
    }
    if (count > std::numeric_limits<std::uint64_t>::max() / object.element_stride)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Object extent multiplication overflows."));
    return count * object.element_stride;
}

/// Registers one physical view as an exact alias, interior alias, or new allocation.
/// @param schema_id Stable schema that declared this view.
/// @param local_id Schema-local object key.
/// @param base Concrete address of the view.
/// @param size Exact view extent.
/// @param alignment Required alignment from the schema.
/// @param environment Canonical object ranges and aliases for this invocation.
/// @return Bound object view with address-free identity and relative offset.
/// @errors Returns invalid_argument for misalignment or ambiguous partial overlaps.
[[nodiscard]] core::Result<BoundSnapshotObject>
register_snapshot_object(std::string_view schema_id, std::string_view local_id, core::Address base,
                         std::uint64_t size, std::uint32_t alignment,
                         SnapshotCaptureEnvironment& environment) {
    if (alignment != 0U && base.offset % alignment != 0U)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Object base violates its declared alignment."));
    BoundSnapshotObject view{.base = base, .view_size = size};
    for (std::size_t index = 0; index < environment.objects.size(); ++index) {
        const auto& known = environment.objects[index];
        const auto known_base = environment.object_bases[index].first;
        if (known_base.space != base.space || size == 0U || known.byte_size == 0U)
            continue;
        if (size > std::numeric_limits<std::uint64_t>::max() - base.offset ||
            known.byte_size > std::numeric_limits<std::uint64_t>::max() - known_base.offset)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Object range end overflows its address space."));
        const auto view_end = base.offset + size;
        const auto known_end = known_base.offset + known.byte_size;
        if (base.offset == known_base.offset && view_end <= known_end) {
            view.canonical_id = known.object_id;
        } else if (base.offset >= known_base.offset && view_end <= known_end) {
            view.canonical_id = known.object_id;
            view.canonical_offset = base.offset - known_base.offset;
        } else if (base.offset >= known_base.offset && base.offset < known_end) {
            // A later pointer may describe a view that begins inside a previously captured allocation and extends
            // beyond its original recipe. Extend the same allocation identity so aliases do not become overlapping
            // serialized objects; the new view retains its positive offset from the existing canonical base.
            view.canonical_id = known.object_id;
            view.canonical_offset = base.offset - known_base.offset;
            environment.objects[index].byte_size = view_end - known_base.offset;
        } else if (base.offset < known_base.offset && view_end > known_base.offset) {
            // A later callee view can expose the prefix of an object first seen through an interior target pointer.
            // Move the canonical origin backward and shift recorded aliases; the recorder rebases prior snapshots
            // before diffing so a shared allocation still has one stable identity.
            const auto added_prefix = known_base.offset - base.offset;
            const auto merged_end = std::max(view_end, known_end);
            environment.object_bases[index].first = base;
            environment.objects[index].byte_size = merged_end - base.offset;
            for (auto& alias : environment.aliases) {
                if (alias.object_id == known.object_id) {
                    if (alias.object_offset > std::numeric_limits<std::uint64_t>::max() - added_prefix)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::invalid_argument,
                            "Existing object alias offset overflows during canonical base expansion."));
                    alias.object_offset += added_prefix;
                }
            }
            environment.pending_object_rebases.push_back(
                SnapshotObjectRebase{known.object_id, added_prefix});
            view.canonical_id = known.object_id;
            view.canonical_offset = 0U;
        } else if (base.offset < known_end && known_base.offset < view_end) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     std::format(
                                                         "Partially overlapping objects need a shared declared root: '{}' overlaps '{}'.",
                                                         local_id, known.object_id)));
        }
        if (!view.canonical_id.empty())
            break;
    }
    if (view.canonical_id.empty()) {
        view.canonical_id = std::string{local_id};
        if (std::ranges::any_of(environment.objects, [&](const auto& object) {
                return object.object_id == view.canonical_id;
            }))
            view.canonical_id = std::string{schema_id} + "/" + std::string{local_id};
        // JSON snapshots require a positive alignment; one represents schemas that deliberately impose no alignment.
        environment.objects.push_back(core::SchemaSnapshotObject{view.canonical_id, size, std::max(1U, alignment)});
        environment.object_bases.emplace_back(base, view.canonical_id);
    }
    view.absent = size == 0U && base.offset == 0U;
    const auto alias_key = std::string{schema_id} + "." + std::string{local_id};
    if (std::ranges::none_of(environment.aliases, [&](const auto& alias) {
            return alias.alias_key == alias_key;
        }))
        environment.aliases.push_back(core::SchemaSnapshotAlias{alias_key, view.canonical_id, view.canonical_offset});
    return view;
}

/// Binds every object at ENTER and retains raw argument values for later count/path recipes.
/// @param session Debugger session stopped at the selected schema boundary.
/// @param schema Prepared object and binding declarations.
/// @param abi Explicit ABI pointer, count, and stack facts.
/// @param thread Thread owning the current stop.
/// @param limits Bounded request limits.
/// @param environment Invocation-local address and object state.
/// @return Bound schema that can be reread after register values change.
/// @errors Returns provider failures or invalid path, extent, null, and alignment diagnostics.
[[nodiscard]] core::Result<BoundSnapshotSchema>
bind_snapshot_schema(core::contracts::IBaseDebugSession& session, const core::SnapshotCaptureSchema& schema,
                     const core::SnapshotAbiSchema& abi, std::optional<core::debugger::ThreadId> thread,
                     const core::SnapshotRecorderLimits& limits, SnapshotCaptureEnvironment& environment) {
    auto raw = capture_raw_bindings(session, schema, abi, thread, environment, limits.maximum_memory_bytes);
    if (!raw)
        return std::unexpected(raw.error());
    BoundSnapshotSchema bound{.schema_id = schema.schema_id, .raw_bindings = std::move(*raw)};
    for (const auto& object : schema.objects) {
        auto base = resolve_snapshot_expression(session, object.base, abi, thread, environment,
                                                limits.maximum_memory_bytes);
        if (!base)
            return std::unexpected(base.error());
        core::Result<std::uint64_t> extent = std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument, "Snapshot object extent could not be resolved."));
        if (object.base.root.kind == core::SnapshotAddressRootKind::bound_object &&
            object.base.steps.empty()) {
            // LEAVE views inherit the exact entry allocation size so a bounded input array is never reread past its
            // captured count after the function has changed or clobbered the count register.
            const auto source_schema = environment.schemas.find(object.base.root.schema_id);
            if (source_schema == environment.schemas.end())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Bound-object extent references a schema not entered in this invocation."));
            const auto source_object = source_schema->second.objects.find(object.base.root.object_id);
            if (source_object == source_schema->second.objects.end() || source_object->second.absent)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Bound-object extent references an absent or unknown object."));
            extent = source_object->second.view_size;
        } else {
            extent = snapshot_object_extent(object, bound.raw_bindings, abi, limits);
        }
        if (!extent)
            return std::unexpected(extent.error());
        if (*extent > limits.maximum_memory_bytes)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Declared object extent exceeds the request memory limit."));
        if (base->offset == 0U && *extent != 0U) {
            if (object.on_null == core::SnapshotNullPolicy::error)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "A required schema object resolved to null."));
            bound.objects.emplace(object.object_id, BoundSnapshotObject{.base = *base, .absent = true});
            continue;
        }
        auto view = register_snapshot_object(schema.schema_id, object.object_id, *base, *extent, object.alignment,
                                             environment);
        if (!view)
            return std::unexpected(view.error());
        bound.objects.emplace(object.object_id, std::move(*view));
    }
    return bound;
}

/// Normalizes an explicitly typed pointer without serializing its loaded address.
/// @param session Debugger session used to locate code-pointer modules.
/// @param bytes Exact pointer bytes.
/// @param encoding Data or code pointer encoding from the schema.
/// @param abi Explicit pointer byte order.
/// @param environment Schema-declared object ranges.
/// @return Null or a stable normalized reference.
/// @errors Returns resource_mismatch for a typed pointer outside every declared object or loaded module. Unknown
/// ABI values using `address_or_bytes` retain their original bytes when no stable reference can be established.
[[nodiscard]] core::Result<core::SchemaSnapshotValue>
normalize_schema_value(core::contracts::IBaseDebugSession& session, std::span<const core::Byte> bytes,
                       core::SnapshotCellEncoding encoding, const core::SnapshotAbiSchema& abi,
                       const SnapshotCaptureEnvironment& environment) {
    if (encoding == core::SnapshotCellEncoding::bytes)
        return core::SchemaSnapshotValue{.kind = core::SchemaSnapshotValueKind::bytes, .bytes = encode_hex(bytes)};
    auto pointer = decode_unsigned(bytes, abi.byte_order);
    if (!pointer)
        return std::unexpected(pointer.error());
    const bool address_or_bytes = encoding == core::SnapshotCellEncoding::address_or_bytes;
    if (*pointer == 0U && address_or_bytes)
        return core::SchemaSnapshotValue{.kind = core::SchemaSnapshotValueKind::bytes, .bytes = encode_hex(bytes)};
    if (*pointer == 0U)
        return core::SchemaSnapshotValue{.kind = core::SchemaSnapshotValueKind::null_pointer};
    const core::Address address{environment.address_space, *pointer};
    if (encoding == core::SnapshotCellEncoding::data_pointer || address_or_bytes) {
        for (const auto& [base, identity] : environment.object_bases) {
            if (base.space != address.space || address.offset < base.offset)
                continue;
            const auto offset = address.offset - base.offset;
            const auto object = std::ranges::find_if(environment.objects, [&](const auto& item) {
                return item.object_id == identity;
            });
            if (object != environment.objects.end() && offset <= object->byte_size)
                return core::SchemaSnapshotValue{.kind = core::SchemaSnapshotValueKind::object_reference,
                                                 .object_id = identity, .object_offset = offset};
        }
        if (encoding == core::SnapshotCellEncoding::data_pointer)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "Data pointer is outside every schema-declared object."));
    }
    // Module membership alone does not make an address a code pointer. `address_or_bytes` is used when
    // decompiler analysis cannot distinguish data pointers from integer-like addresses; preserve those bytes
    // unless a schema explicitly declares the value as a code pointer.
    if (address_or_bytes)
        return core::SchemaSnapshotValue{.kind = core::SchemaSnapshotValueKind::bytes, .bytes = encode_hex(bytes)};
    const auto modules = session.modules();
    if (!modules)
        return std::unexpected(modules.error());
    if (modules) {
        for (const auto& module : *modules) {
            if (module.base.space == address.space && address.offset >= module.base.offset &&
                address.offset - module.base.offset < module.size)
                return core::SchemaSnapshotValue{
                    .kind = core::SchemaSnapshotValueKind::function_reference,
                    .function = core::SnapshotAddressSelector{module.name, {}, address.offset - module.base.offset}};
        }
    }
    return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                             "Code pointer is outside every loaded module."));
}

/// Reads all declared cells through their saved object bases and optionally emits entry-bound bindings.
/// @param session Debugger session at the desired boundary.
/// @param schema Schema whose memory cell layout is being observed.
/// @param bound Object addresses and raw values saved at that schema's ENTER boundary.
/// @param abi Explicit pointer and count interpretation.
/// @param thread Thread owning the current stop.
/// @param limits Array and memory ceilings.
/// @param environment Invocation alias registry and current-stop read cache.
/// @param include_bindings Whether the saved register/stack values belong in this boundary record.
/// @return Boundary values and the subset of cell IDs that this schema permits a mock to write.
/// @errors Returns provider errors or invalid cell bounds, counts, and pointer identities.
[[nodiscard]] core::Result<core::SchemaSnapshotBoundaryState>
capture_bound_schema(core::contracts::IBaseDebugSession& session, const core::SnapshotCaptureSchema& schema,
                     const BoundSnapshotSchema& bound, const core::SnapshotAbiSchema& abi,
                     std::optional<core::debugger::ThreadId> thread, const core::SnapshotRecorderLimits& limits,
                     SnapshotCaptureEnvironment& environment, bool include_bindings) {
    core::SchemaSnapshotBoundaryState state;
    if (include_bindings) {
        for (const auto& binding : schema.bindings) {
            const auto raw = bound.raw_bindings.find(binding.binding_id);
            if (raw == bound.raw_bindings.end())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Saved schema binding is missing."));
            auto value = normalize_schema_value(session, raw->second, binding.encoding, abi, environment);
            if (!value)
                return std::unexpected(value.error());
            state.bindings.push_back(core::SchemaSnapshotBinding{binding.binding_id, binding.role, binding.type_id,
                                                                  binding.argument_index, std::move(*value)});
        }
    }
    for (const auto& cell : schema.cells) {
        const auto object = bound.objects.find(cell.object_id);
        if (object == bound.objects.end())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Capture cell references an object that was not bound."));
        const auto stride = cell.stride == 0U ? cell.element_width : cell.stride;
        std::uint64_t count{};
        if (cell.count_kind == core::SnapshotCountKind::fixed)
            count = cell.fixed_count;
        else if (cell.count_kind == core::SnapshotCountKind::configured)
            count = std::min(limits.default_array_elements,
                             cell.maximum_count == 0U ? limits.default_array_elements : cell.maximum_count);
        else {
            const auto raw = bound.raw_bindings.find(cell.count_binding_id);
            if (raw == bound.raw_bindings.end())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Capture cell count binding is missing at this boundary."));
            auto decoded = decode_unsigned(raw->second, abi.byte_order);
            if (!decoded)
                return std::unexpected(decoded.error());
            count = *decoded;
        }
        const auto maximum = cell.maximum_count == 0U ? limits.default_array_elements : cell.maximum_count;
        if (count > maximum)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Capture cell count exceeds its configured maximum."));
        const auto declared_object = std::ranges::find(schema.objects, cell.object_id,
                                                       &core::SnapshotObjectSchema::object_id);
        const bool inherits_entry_extent = declared_object != schema.objects.end() &&
                                           declared_object->base.root.kind ==
                                               core::SnapshotAddressRootKind::bound_object &&
                                           declared_object->base.steps.empty() &&
                                           cell.count_kind == core::SnapshotCountKind::configured;
        std::uint64_t required{};
        if (count != 0U) {
            const auto last_element_offset = count - 1U;
            if (last_element_offset > std::numeric_limits<std::uint64_t>::max() / stride)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Capture cell extent arithmetic overflows."));
            const auto last_start = last_element_offset * stride;
            if (cell.offset > std::numeric_limits<std::uint64_t>::max() - last_start ||
                cell.offset + last_start > std::numeric_limits<std::uint64_t>::max() - cell.element_width)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Capture cell extent arithmetic overflows."));
            required = cell.offset + last_start + cell.element_width;
            if (required > object->second.view_size && inherits_entry_extent) {
                // Output schemas may retain the configured array recipe, but only the exact ENTER-bound view is
                // eligible for a later read; clamp the visible element count to that saved extent.
                const auto available_bytes = cell.offset >= object->second.view_size
                                                 ? 0U
                                                 : object->second.view_size - cell.offset;
                const auto bounded_count = available_bytes < cell.element_width
                                               ? 0U
                                               : 1U + (available_bytes - cell.element_width) / stride;
                count = std::min<std::uint64_t>(count, bounded_count);
                required = 0U;
                if (count != 0U) {
                    const auto bounded_last = count - 1U;
                    if (bounded_last > std::numeric_limits<std::uint64_t>::max() / stride)
                        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                                 "Capture cell extent arithmetic overflows."));
                    required = cell.offset + bounded_last * stride + cell.element_width;
                }
            }
            if (required > object->second.view_size)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Capture cell extends beyond its declared object."));
        }
        const auto canonical_base = std::ranges::find_if(environment.object_bases, [&](const auto& candidate) {
            return candidate.second == object->second.canonical_id;
        });
        if (canonical_base == environment.object_bases.end() || object->second.base.offset < canonical_base->first.offset)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "Captured object no longer belongs to its canonical allocation base."));
        core::SchemaSnapshotCell captured{.cell_id = cell.cell_id,
                                          .object_id = object->second.canonical_id,
                                          .offset = object->second.base.offset - canonical_base->first.offset + cell.offset,
                                          .element_width = cell.element_width,
                                          .stride = stride,
                                          .read = cell.read,
                                          .write = cell.write,
                                          .encoding = cell.encoding};
        if (cell.write)
            state.write_cells.push_back(cell.cell_id);
        if (!object->second.absent && count != 0U && stride == cell.element_width) {
            if (count > std::numeric_limits<std::size_t>::max() / cell.element_width)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Packed capture array size overflows the host size type."));
            auto first = object->second.base.add(cell.offset);
            if (!first)
                return std::unexpected(first.error());
            auto packed = read_exact(session, *first, static_cast<std::size_t>(count * cell.element_width),
                                     environment, limits.maximum_memory_bytes);
            if (!packed) {
                auto error = packed.error();
                // Several schema phases can read at one stop; name the cell that owned the failed range so a
                // malformed inferred route is distinguishable from a neighboring valid array capture.
                error.message = std::format("Schema '{}' cell '{}' failed: {}", schema.schema_id, cell.cell_id,
                                            error.message);
                return std::unexpected(std::move(error));
            }
            for (std::uint64_t index = 0; index < count; ++index) {
                const auto begin = packed->begin() + static_cast<std::size_t>(index * cell.element_width);
                auto value = normalize_schema_value(session, {begin, cell.element_width}, cell.encoding, abi,
                                                    environment);
                if (!value)
                    return std::unexpected(value.error());
                captured.values.push_back(std::move(*value));
            }
        } else if (!object->second.absent) {
            for (std::uint64_t index = 0; index < count; ++index) {
                auto address = object->second.base.add(cell.offset + index * stride);
                if (!address)
                    return std::unexpected(address.error());
                auto bytes = read_exact(session, *address, cell.element_width, environment,
                                        limits.maximum_memory_bytes);
                if (!bytes) {
                    auto error = bytes.error();
                    error.message = std::format("Schema '{}' cell '{}' failed: {}", schema.schema_id, cell.cell_id,
                                                error.message);
                    return std::unexpected(std::move(error));
                }
                auto value = normalize_schema_value(session, *bytes, cell.encoding, abi, environment);
                if (!value)
                    return std::unexpected(value.error());
                captured.values.push_back(std::move(*value));
            }
        }
        state.cells.push_back(std::move(captured));
    }
    std::ranges::sort(state.bindings, {}, &core::SchemaSnapshotBinding::binding_id);
    std::ranges::sort(state.cells, {}, &core::SchemaSnapshotCell::cell_id);
    std::ranges::sort(state.write_cells);
    return state;
}

/// Returns canonical object descriptors sorted by stable object identity.
/// @param environment Invocation state after all schema boundaries have been bound.
/// @return Object metadata without any process address.
[[nodiscard]] std::vector<core::SchemaSnapshotObject>
snapshot_objects(const SnapshotCaptureEnvironment& environment) {
    auto result = environment.objects;
    std::ranges::sort(result, {}, &core::SchemaSnapshotObject::object_id);
    return result;
}

/// Returns address-free aliases sorted by their stable schema view keys.
/// @param environment Invocation state after all schema boundaries have been bound.
/// @return Alias mappings to canonical object IDs and offsets.
[[nodiscard]] std::vector<core::SchemaSnapshotAlias>
snapshot_aliases(const SnapshotCaptureEnvironment& environment) {
    auto result = environment.aliases;
    std::ranges::sort(result, {}, &core::SchemaSnapshotAlias::alias_key);
    return result;
}

} // namespace recode::services::test_snapshots
