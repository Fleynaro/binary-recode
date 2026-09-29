export module recode.service.decompiler;

import std;
import recode.core;
import recode.runtime.telemetry;
import recode.runtime.workers.pool;
import decompiler;
import recode.decompiler;

export namespace recode::services::decompiler {

namespace core = recode::core;
namespace telemetry = recode::runtime::telemetry;
namespace runtime = recode::runtime;

/// Supplies the processor mode required by the x86-64 SLA for provider reads.
[[nodiscard]] core::ProcessorContext x86_64_processor_context() {
    return core::ProcessorContext{{{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}}};
}

/// Bridges canonical memory reads to the native decompiler LoadImage contract.
class LegacyMemoryProvider final : public recode::decompiler::MemoryProvider {
public:
    /// Retains a non-owning shared provider for the duration of a decompiler task.
    LegacyMemoryProvider(std::shared_ptr<const core::contracts::IMemoryProvider> memory,
                         core::AddressSpaceId address_space)
        : memory_(std::move(memory)), address_space_(std::move(address_space)) {}

    /// Reads a native ram range through the canonical provider.
    [[nodiscard]] std::expected<std::vector<std::uint8_t>, recode::decompiler::ProviderError>
    read(std::uint64_t address, std::size_t size) const override {
        auto bytes = memory_->read(core::Address{address_space_, address}, size);
        if (!bytes)
            return std::unexpected(recode::decompiler::ProviderError{bytes.error().message});
        return bytes->values();
    }

    /// Promotes canonical volatile ranges into the native memory-provider representation.
    [[nodiscard]] std::vector<recode::decompiler::MemoryRangeDescription> volatile_ranges() const override {
        std::vector<recode::decompiler::MemoryRangeDescription> result;
        for (const auto& range : memory_->volatile_ranges()) {
            if (range.start.space != address_space_)
                continue;
            result.push_back(recode::decompiler::MemoryRangeDescription{range.start.space.name(), range.start.offset,
                                                                        range.end.offset - range.start.offset + 1U});
        }
        return result;
    }

private:
    std::shared_ptr<const core::contracts::IMemoryProvider> memory_;
    core::AddressSpaceId address_space_;
};

/// Adapts the core decoder contract to the native decompiler p-code provider.
class ContractPcodeProvider final : public recode::decompiler::PcodeProvider {
public:
    /// Retains canonical decoder and memory contracts for one native task.
    ContractPcodeProvider(std::shared_ptr<const core::contracts::IPCodeDecoder> decoder,
                          std::shared_ptr<const core::contracts::IMemoryProvider> memory,
                          std::shared_ptr<const core::contracts::IProjectQuery> query,
                          core::AddressSpaceId address_space)
        : decoder_(std::move(decoder)), memory_(std::move(memory)), query_(std::move(query)),
          address_space_(std::move(address_space)) {}

    /// Reuses analyzed p-code and falls back to the shared Sleigh decoder for missing instructions.
    /// `address` is a code-space offset; a provider error is returned when memory access or decoding fails.
    [[nodiscard]] std::expected<recode::decompiler::Instruction, recode::decompiler::ProviderError>
    decode(std::uint64_t address) const override {
        if (query_) {
            if (auto instruction = query_->instruction_at(core::Address{address_space_, address});
                instruction && !instruction->pcode.operations.empty()) {
                core::DecodedInstruction decoded;
                decoded.address = address;
                decoded.length = instruction->length;
                decoded.bytes = instruction->bytes.values();
                decoded.mnemonic = instruction->mnemonic;
                decoded.assembly = instruction->assembly;
                decoded.is_x86 = instruction->architecture == "x86";
                decoded.pcode = instruction->pcode.operations;
                normalize_memory_selectors(decoded);
                return decoded;
            }
        }
        auto bytes = memory_->read(core::Address{address_space_, address}, 16);
        if (!bytes)
            return std::unexpected(recode::decompiler::ProviderError{bytes.error().message});
        core::contracts::DecodeRequest request;
        request.address = core::Address{address_space_, address};
        request.bytes = std::move(*bytes);
        request.context = x86_64_processor_context();
        auto decoded = decoder_->decode(request);
        if (!decoded)
            return std::unexpected(recode::decompiler::ProviderError{decoded.error().message});
        normalize_memory_selectors(*decoded);
        return *decoded;
    }

private:
    /// Removes a selector tied to the shared Sleigh runtime before importing operations into a private architecture.
    static void normalize_memory_selectors(core::DecodedInstruction& decoded) {
        // The Sleigh adapter records LOAD/STORE's legacy address-space selector
        // as a pointer into its own native runtime. That pointer is not valid in
        // the separately constructed decompiler architecture, so retain the
        // canonical space name and let the native adapter create its own selector.
        for (auto& operation : decoded.pcode)
            if (operation.memory_space && !operation.inputs.empty() && operation.inputs.front().space.name() == "const")
                operation.inputs.erase(operation.inputs.begin());
    }

    std::shared_ptr<const core::contracts::IPCodeDecoder> decoder_;
    std::shared_ptr<const core::contracts::IMemoryProvider> memory_;
    std::shared_ptr<const core::contracts::IProjectQuery> query_;
    core::AddressSpaceId address_space_;
};

/// Supplies directly called function bodies while keeping indirect child dispatchers opaque.
class QueryFunctionProvider final : public recode::decompiler::FunctionProvider {
public:
    /// Captures the immutable query and root entry used for bounded function discovery.
    QueryFunctionProvider(std::shared_ptr<const core::contracts::IProjectQuery> query, core::Address root_entry)
        : query_(std::move(query)), root_entry_(root_entry) {}

    /// Returns direct child bodies whose bounded code can be decoded independently.
    [[nodiscard]] std::vector<recode::decompiler::FunctionDescription> functions() const override {
        if (!query_)
            return {};
        const auto root = query_->function_at(root_entry_);
        if (!root)
            return {};
        std::map<core::Address, core::FunctionSnapshot> callees;
        for (const auto& instruction : query_->instructions_in(root->body)) {
            if (!instruction.flow.target || instruction.flow.kind == core::FlowKind::indirect_branch ||
                instruction.flow.kind == core::FlowKind::indirect_call || *instruction.flow.target == root->key.entry)
                continue;
            auto child = query_->function_at(*instruction.flow.target);
            if (!child || child->body.empty())
                continue;
            const auto child_instructions = query_->instructions_in(child->body);
            if (std::ranges::any_of(child_instructions, [](const auto& candidate) {
                    return candidate.flow.kind == core::FlowKind::indirect_branch;
                }))
                continue;
            callees.try_emplace(child->key.entry, std::move(*child));
        }
        std::vector<recode::decompiler::FunctionDescription> result;
        result.reserve(callees.size());
        for (const auto& [unused, function] : callees) {
            static_cast<void>(unused);
            const auto maximum = std::ranges::max_element(function.body.ranges(), {},
                                                          [](const auto& range) { return range.end.offset; });
            if (maximum->end.offset == std::numeric_limits<std::uint64_t>::max())
                continue;
            result.push_back(recode::decompiler::FunctionDescription{function.name, function.key.entry.offset,
                                                                     maximum->end.offset + 1U});
        }
        return result;
    }

private:
    std::shared_ptr<const core::contracts::IProjectQuery> query_;
    core::Address root_entry_;
};

/// Owns one revision's type descriptors and direct lookup indexes, built once and shared read-only by requests.
struct ProjectTypeSnapshot final {
    std::map<std::string, core::DataTypeDescriptor> by_id;
    std::map<std::string, std::string> id_by_name;
};

/// Converts projected canonical data types into the provider descriptions used by native decompilation.
class QueryTypeProvider final : public recode::decompiler::TypeProvider {
public:
    /// Retains the immutable type snapshot shared by every function in the current project revision.
    explicit QueryTypeProvider(std::shared_ptr<const ProjectTypeSnapshot> types) : types_(std::move(types)) {}

    /// Resolves a canonical type ID or source name to native type metadata.
    [[nodiscard]] std::optional<recode::decompiler::TypeDescription> type_named(std::string_view name) const override {
        if (!types_)
            return std::nullopt;
        auto found = types_->by_id.find(std::string{name});
        if (found == types_->by_id.end()) {
            const auto named_id = types_->id_by_name.find(std::string{name});
            if (named_id == types_->id_by_name.end())
                return std::nullopt;
            found = types_->by_id.find(named_id->second);
        }
        if (found == types_->by_id.end())
            return std::nullopt;
        return describe(found->second);
    }

private:
    /// Resolves a canonical type graph to the C++ spelling consumed by the native decompiler.
    /// Wrapper descriptors keep stable IDs for RPC mutations, but their source spelling must remain
    /// structural so generated function declarations do not reference an undeclared `Ptr_*` alias.
    [[nodiscard]] std::string source_name(std::string_view type_id, std::set<std::string>& active) const {
        if (!types_)
            return std::string{type_id};
        const auto found = types_->by_id.find(std::string{type_id});
        if (found == types_->by_id.end())
            return std::string{type_id};
        const auto& type = found->second;
        if (!active.insert(type.id).second)
            return type.name;
        if (type.kind == core::DataTypeKind::pointer) {
            const auto target = source_name(type.element_type, active);
            active.erase(type.id);
            return target + "*";
        }
        if (type.kind == core::DataTypeKind::array) {
            const auto element = source_name(type.element_type, active);
            active.erase(type.id);
            return element + "[" + std::to_string(type.element_count) + "]";
        }
        const auto result = type.name;
        active.erase(type.id);
        return result;
    }

    /// Maps a canonical type kind to the native decompiler kind enum.
    [[nodiscard]] static recode::decompiler::TypeKind type_kind(core::DataTypeKind kind) {
        switch (kind) {
            case core::DataTypeKind::void_type:
                return recode::decompiler::TypeKind::void_type;
            case core::DataTypeKind::boolean:
                return recode::decompiler::TypeKind::boolean;
            case core::DataTypeKind::signed_integer:
                return recode::decompiler::TypeKind::signed_integer;
            case core::DataTypeKind::unsigned_integer:
                return recode::decompiler::TypeKind::unsigned_integer;
            case core::DataTypeKind::floating_point:
                return recode::decompiler::TypeKind::floating_point;
            case core::DataTypeKind::pointer:
                return recode::decompiler::TypeKind::pointer;
            case core::DataTypeKind::array:
                return recode::decompiler::TypeKind::array;
            case core::DataTypeKind::structure:
                return recode::decompiler::TypeKind::structure;
            case core::DataTypeKind::union_type:
                return recode::decompiler::TypeKind::union_type;
            case core::DataTypeKind::typedef_type:
                return recode::decompiler::TypeKind::typedef_type;
            case core::DataTypeKind::enumeration:
                return recode::decompiler::TypeKind::enumeration;
            case core::DataTypeKind::unknown:
                return recode::decompiler::TypeKind::unknown;
            case core::DataTypeKind::function_definition:
                return recode::decompiler::TypeKind::signed_integer;
        }
        return recode::decompiler::TypeKind::signed_integer;
    }

    /// Converts one canonical descriptor while retaining references and source expressions for recursive lookup.
    [[nodiscard]] recode::decompiler::TypeDescription describe(const core::DataTypeDescriptor& source) const {
        recode::decompiler::TypeDescription result;
        std::set<std::string> active;
        result.name = source_name(source.id, active);
        result.size = source.size;
        result.alignment = source.alignment;
        result.kind = type_kind(source.kind);
        result.signed_value = source.signed_value;
        result.element_type = source.element_type;
        result.element_count = source.element_count;
        result.declaration = source.declaration;
        std::uint32_t ordinary_field_count = 0;
        for (const auto& field : source.fields) {
            if (field.bit_size != 0) {
                result.explicit_bitfield_layout = true;
                result.bitfields.push_back({field.name, field.type_id, field.bit_size, ordinary_field_count,
                                            field.offset, field.bit_offset, field.length});
                continue;
            }
            result.fields.push_back({field.name, field.type_id, field.offset});
            ++ordinary_field_count;
        }
        for (const auto& value : source.enum_values)
            result.enum_values.push_back({value.name, value.value});
        return result;
    }

    std::shared_ptr<const ProjectTypeSnapshot> types_;
};

/// Exposes projected function signatures as address-keyed native prototypes.
class QueryPrototypeProvider final : public recode::decompiler::PrototypeProvider {
public:
    /// Captures the immutable project query for one decompilation task.
    QueryPrototypeProvider(std::shared_ptr<const core::contracts::IProjectQuery> query,
                           core::AddressSpaceId address_space)
        : query_(std::move(query)), address_space_(std::move(address_space)) {}

    /// Returns the current projected signature for a function entry.
    [[nodiscard]] std::optional<recode::decompiler::PrototypeDescription>
    prototype_at(std::uint64_t address) const override {
        if (!query_)
            return std::nullopt;
        const auto found = query_->function_at(core::Address{address_space_, address});
        if (!found)
            return std::nullopt;
        recode::decompiler::PrototypeDescription result;
        result.no_return = found->no_return;
        // A non-returning analyzer fact remains useful without a full signature.
        if (!found->signature)
            return result.no_return ? std::optional{std::move(result)} : std::nullopt;
        result.calling_convention =
            found->signature->calling_convention.name.empty() ? "default" : found->signature->calling_convention.name;
        result.return_type = found->signature->return_type.value();
        result.no_return = result.no_return || found->signature->no_return;
        for (const auto& parameter : found->signature->parameters) {
            std::optional<recode::decompiler::Storage> storage;
            if (!parameter.storage.empty()) {
                const auto& location = parameter.storage.front();
                storage = recode::decompiler::Storage{location.space.name(), location.offset, location.size};
            }
            result.parameters.push_back({parameter.name, parameter.type.value(), std::move(storage), {}});
        }
        return result;
    }

private:
    std::shared_ptr<const core::contracts::IProjectQuery> query_;
    core::AddressSpaceId address_space_;
};

/// Marks direct jumps into known function entries as bounded tail calls for native flow analysis.
class QueryFlowProvider final : public recode::decompiler::FlowProvider {
public:
    /// Retains the immutable query and root address used to construct overrides.
    QueryFlowProvider(std::shared_ptr<const core::contracts::IProjectQuery> query, core::AddressSpaceId address_space)
        : query_(std::move(query)), address_space_(std::move(address_space)) {}

    /// Returns CALL_RETURN overrides for direct jump destinations that name known functions.
    [[nodiscard]] std::optional<recode::decompiler::FlowDescription> flow_at(std::uint64_t address) const override {
        if (!query_)
            return std::nullopt;
        const auto root = query_->function_at(core::Address{address_space_, address});
        if (!root)
            return std::nullopt;
        recode::decompiler::FlowDescription description;
        for (const auto& instruction : query_->instructions_in(root->body)) {
            if (instruction.mnemonic.empty() || instruction.mnemonic.front() != 'J' || !instruction.flow.target ||
                instruction.flow.kind == core::FlowKind::indirect_branch ||
                instruction.flow.kind == core::FlowKind::indirect_call || *instruction.flow.target == root->key.entry)
                continue;
            if (query_->function_at(*instruction.flow.target))
                description.flow_overrides.push_back(
                    recode::decompiler::FlowOverrideDescription{instruction.key.address.offset, "callreturn"});
        }
        return description.flow_overrides.empty() ? std::nullopt : std::optional{std::move(description)};
    }

private:
    std::shared_ptr<const core::contracts::IProjectQuery> query_;
    core::AddressSpaceId address_space_;
};

/// Adapts project query/memory values to the native decompiler provider frontend.
class DecompilerService final : public core::contracts::IDecompiler {
public:
    /// Constructs a service with an SLA resource, query provider, memory provider, and shared pool.
    DecompilerService(std::filesystem::path sla_path, std::shared_ptr<const core::contracts::IProjectQuery> query,
                      std::shared_ptr<const core::contracts::IMemoryProvider> memory,
                      std::shared_ptr<runtime::workers::WorkerPool> pool)
        : sla_path_(std::move(sla_path)), query_(std::move(query)), memory_(std::move(memory)), pool_(std::move(pool)) {
    }

    /// Queues one decompilation while capturing only immutable request values.
    [[nodiscard]] core::contracts::Task<core::Result<core::Decompilation>>
    decompile(core::contracts::DecompileRequest request, core::contracts::OperationContext context) override {
        return decompile(std::move(request), std::move(context), core::contracts::WorkPriority::interactive, false);
    }

    /// Queues one decompilation with explicit batch scheduling and bounded-queue behavior.
    [[nodiscard]] core::contracts::Task<core::Result<core::Decompilation>>
    decompile(core::contracts::DecompileRequest request, core::contracts::OperationContext context,
              core::contracts::WorkPriority priority, bool wait_for_capacity) {
        const auto function_id = request.function.key.entity.value();
        const auto function_address = static_cast<std::int64_t>(request.function.key.entry.offset);
        telemetry::Span span{"decompiler.queue", context.operation_id, telemetry::SpanKind::internal, "decompiler"};
        span.attribute("recode.function.id", function_id);
        span.attribute("recode.function.address", function_address);
        const auto captured_context = telemetry::capture_context(context.operation_id);
        auto submitted = pool_->submit(
            context.project, priority,
            // Queued cancellations are useful lifecycle diagnostics; native hot paths stay aggregate-only.
            [this, request = std::move(request), function_id,
             function_address](core::contracts::CancellationToken token) mutable {
                if (token.stop_requested()) {
                    telemetry::log(telemetry::Severity::debug, "decompiler",
                                   "Decompilation cancelled before native analysis",
                                   std::array{telemetry::Field{"recode.function.id", function_id},
                                              telemetry::Field{"recode.function.address", function_address}});
                    return core::Result<core::Decompilation>{std::unexpected(core::Error::make(
                        core::DiagnosticCode::cancelled, "Decompilation was cancelled before native analysis"))};
                }
                return decompile_now(request);
            },
            captured_context, wait_for_capacity);
        if (!submitted) {
            span.fail("Decompiler worker queue rejected the request");
            throw std::runtime_error(submitted.error().message);
        }
        span.result("queued");
        return std::move(*submitted);
    }

    /// Runs the existing native flow/SSA/C printer pipeline synchronously.
    [[nodiscard]] core::Result<core::Decompilation>
    decompile_now(const core::contracts::DecompileRequest& request) override {
        const auto function_id = request.function.key.entity.value();
        const auto function_address = static_cast<std::int64_t>(request.function.key.entry.offset);
        telemetry::Span span{"decompiler.request", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "decompiler"};
        span.attribute("recode.function.id", function_id);
        span.attribute("recode.function.address", function_address);
        // Keep request validation errors useful without logging binary or provider payloads.
        const auto log_failure = [&](std::string_view error_code) {
            telemetry::log(telemetry::Severity::error, "decompiler", "Decompilation could not start",
                           std::array{telemetry::Field{"recode.function.id", function_id},
                                      telemetry::Field{"recode.function.address", function_address},
                                      telemetry::Field{"recode.error.code", std::string{error_code}}});
        };
        // A returned listing fallback is a degraded domain result, distinct from a failed RPC request.
        const auto fallback_after_native_failure = [&](std::string diagnostic, std::string_view failure_stage) {
            auto result = fallback(request, std::move(diagnostic));
            const bool fallback_returned = static_cast<bool>(result);
            span.event("native_decompiler_failed");
            span.attribute("recode.decompiler.failure_stage", failure_stage);
            span.attribute("recode.decompiler.fallback", fallback_returned);
            if (fallback_returned) {
                span.attribute("recode.decompiler.output_status", "failed");
                span.result("fallback");
            } else {
                span.fail("Native decompilation and listing fallback both failed");
            }
            const bool unexpected_native_failure = failure_stage == "exception" || failure_stage == "unknown";
            const auto severity = fallback_returned && !unexpected_native_failure ? telemetry::Severity::warning
                                                                                  : telemetry::Severity::error;
            const std::string_view message =
                fallback_returned ? (unexpected_native_failure
                                         ? "Unexpected native failure; listing fallback returned with failed status"
                                         : "Native decompilation failed; listing fallback returned with failed status")
                                  : "Native decompilation and listing fallback both failed";
            telemetry::log(
                severity, "decompiler", message,
                std::array{telemetry::Field{"recode.function.id", function_id},
                           telemetry::Field{"recode.function.address", function_address},
                           telemetry::Field{"recode.decompiler.failure_stage", std::string{failure_stage}},
                           telemetry::Field{"recode.decompiler.output_status",
                                            fallback_returned ? std::string{"failed"} : std::string{"unavailable"}},
                           telemetry::Field{"recode.result",
                                            fallback_returned ? std::string{"fallback"} : std::string{"error"}},
                           telemetry::Field{"recode.error.code",
                                            fallback_returned ? std::string{"native_decompilation_failed_with_fallback"}
                                                              : std::string{"native_and_listing_fallback_failed"}}});
            return result;
        };

        try {
            const auto provider_memory = request.providers.memory ? request.providers.memory : memory_;
            if (!provider_memory) {
                span.fail("Decompiler memory provider is unavailable");
                log_failure("memory_provider_unavailable");
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Decompiler requires an IMemoryProvider contract"));
            }
            const auto address_space = request.function.key.entry.space;
            auto legacy_memory = std::make_shared<LegacyMemoryProvider>(provider_memory, address_space);
            if (!request.providers.pcode) {
                span.fail("Decompiler p-code provider is unavailable");
                log_failure("pcode_provider_unavailable");
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Decompiler requires an IPCodeDecoder contract"));
            }
            const auto provider_project = request.providers.project ? request.providers.project : query_;
            auto legacy_pcode = std::make_shared<ContractPcodeProvider>(request.providers.pcode, provider_memory,
                                                                        provider_project, address_space);
            const auto architecture =
                request.providers.architecture && !request.providers.architecture->registers.empty()
                    ? make_native_architecture(*request.providers.architecture)
                    : default_native_architecture();
            recode::decompiler::ProviderContext native_context;
            native_context.pcode = legacy_pcode;
            native_context.memory = legacy_memory;
            native_context.types = std::make_shared<QueryTypeProvider>(project_type_snapshot());
            native_context.prototypes = std::make_shared<QueryPrototypeProvider>(provider_project, address_space);
            native_context.functions =
                std::make_shared<QueryFunctionProvider>(provider_project, request.function.key.entry);
            native_context.flow = std::make_shared<QueryFlowProvider>(provider_project, address_space);
            // Each request owns its Architecture and Funcdata; mutable identifier registries use call_once and
            // rendering counters are thread-local, so independent native pipelines need no process-wide lock.
            recode::decompiler::Decompiler native{architecture, std::move(native_context)};
            const auto ranges = request.function.body.ranges();
            if (ranges.empty()) {
                span.fail("Function body is empty");
                log_failure("empty_function_body");
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Cannot decompile a function with an empty body"));
            }
            const auto body_end =
                std::ranges::max_element(ranges, {}, [](const auto& range) { return range.end.offset; });
            if (body_end->end.offset == std::numeric_limits<std::uint64_t>::max()) {
                span.fail("Function body exceeds the native address range");
                log_failure("function_body_address_overflow");
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Function body is too close to the address-space limit"));
            }
            // The native FunctionDescription range is exclusive and is bounded
            // to the decoded function body so neighboring exports are not read.
            const auto native_end = body_end->end.offset + 1U;
            const auto result = native.decompile(recode::decompiler::FunctionDescription{
                request.function.name, request.function.key.entry.offset, native_end, true});
            core::Decompilation decompilation;
            decompilation.function = request.function.key;
            decompilation.read_revision = request.read_revision;
            decompilation.status = core::DecompilationStatus::complete;
            if (request.include_text)
                decompilation.c_source = result.c_source;
            decompilation.high_pcode = result.high_pcode;
            if (request.include_control_flow)
                decompilation.control_flow_text = result.control_flow;
            if (provider_project)
                for (const auto& instruction : provider_project->instructions())
                    if (instruction.key.address.space == request.function.key.entry.space &&
                        instruction.key.address.offset >= request.function.key.entry.offset &&
                        instruction.key.address.offset <= body_end->end.offset)
                        decompilation.raw_instructions.push_back(instruction);
            for (const auto& node : result.clang_nodes) {
                core::DecompilationMarkupNode snapshot;
                snapshot.id = node.id;
                snapshot.element = node.element;
                snapshot.content = node.content;
                snapshot.selectable = node.selectable;
                snapshot.parent_id = node.parent_id;
                snapshot.statement_id = node.statement_id;
                snapshot.varnode_ref = node.varnode_ref;
                snapshot.field_offset = node.field_offset;
                snapshot.primary_operation_ref = node.primary_operation_ref;
                snapshot.operation_refs = node.operation_refs;
                snapshot.originating_addresses = node.originating_addresses;
                decompilation.markup_nodes.push_back(std::move(snapshot));
            }
            for (const auto& varnode : result.varnode_provenance) {
                decompilation.varnode_provenance.push_back(core::DecompilationVarnodeProvenance{
                    varnode.create_index,
                    varnode.space,
                    varnode.offset,
                    varnode.size,
                    varnode.defining_op,
                    varnode.high_variable_name,
                    varnode.clang_node_ids,
                });
            }
            for (const auto& operation : result.pcode_provenance) {
                decompilation.pcode_provenance.push_back(core::DecompilationPcodeOperationProvenance{
                    operation.sequence,
                    operation.opcode,
                    operation.opcode_value,
                    operation.address_space,
                    operation.address,
                    operation.output_varnode,
                    operation.input_varnodes,
                    operation.clang_node_ids,
                });
            }
            for (const auto& instruction : result.instruction_provenance) {
                decompilation.instruction_provenance.push_back(core::DecompilationInstructionProvenance{
                    instruction.address_space,
                    instruction.address,
                    instruction.length,
                    instruction.pcode_operations,
                    instruction.clang_node_ids,
                });
            }
            decompilation.debug_instruction_mappings = result.debug_instruction_mappings;
            span.attribute("recode.decompiler.raw_instruction_count",
                           static_cast<std::int64_t>(decompilation.raw_instructions.size()));
            span.attribute("recode.decompiler.high_pcode_bytes",
                           static_cast<std::int64_t>(decompilation.high_pcode.size()));
            span.attribute("recode.decompiler.markup_node_count",
                           static_cast<std::int64_t>(decompilation.markup_nodes.size()));
            span.attribute("recode.decompiler.pcode_operation_count",
                           static_cast<std::int64_t>(decompilation.pcode_provenance.size()));
            span.attribute("recode.decompiler.output_bytes", static_cast<std::int64_t>(decompilation.c_source.size()));
            span.result("ok");
            telemetry::log(
                telemetry::Severity::debug, "decompiler", "Decompilation completed",
                std::array{telemetry::Field{"recode.function.id", function_id},
                           telemetry::Field{"recode.function.address", function_address},
                           telemetry::Field{"recode.decompiler.raw_instruction_count",
                                            static_cast<std::int64_t>(decompilation.raw_instructions.size())},
                           telemetry::Field{"recode.decompiler.pcode_operation_count",
                                            static_cast<std::int64_t>(decompilation.pcode_provenance.size())},
                           telemetry::Field{"recode.decompiler.output_bytes",
                                            static_cast<std::int64_t>(decompilation.c_source.size())}});
            return decompilation;
        } catch (const ghidra::DecoderError& error) {
            return fallback_after_native_failure(std::string("Native decompiler decoder failure: ") + error.explain,
                                                 "decoder");
        } catch (const ghidra::LowlevelError& error) {
            return fallback_after_native_failure(std::string("Native decompiler failure: ") + error.explain,
                                                 "native_analysis");
        } catch (const std::exception& error) {
            return fallback_after_native_failure(std::string("Native decompiler range recovery used: ") + error.what(),
                                                 "exception");
        } catch (...) {
            return fallback_after_native_failure(
                "Native decompiler range recovery used after an unknown native exception", "unknown");
        }
    }

private:
    /// Builds or reuses the immutable type index matching the current project revision.
    [[nodiscard]] std::shared_ptr<const ProjectTypeSnapshot> project_type_snapshot() const {
        if (!query_)
            return {};
        std::scoped_lock lock(type_snapshot_mutex_);
        for (;;) {
            const auto revision = query_->current_revision().value;
            if (type_snapshot_ && type_snapshot_revision_ == revision)
                return type_snapshot_;
            const auto descriptors = query_->data_types();
            if (query_->current_revision().value != revision)
                continue;
            auto snapshot = std::make_shared<ProjectTypeSnapshot>();
            for (auto type : descriptors) {
                snapshot->id_by_name.try_emplace(type.name, type.id);
                snapshot->by_id.emplace(type.id, std::move(type));
            }
            type_snapshot_revision_ = revision;
            type_snapshot_ = std::move(snapshot);
            return type_snapshot_;
        }
    }

    /// Converts canonical architecture facts into the native frontend description without inventing x86 metadata.
    [[nodiscard]] static recode::decompiler::ArchitectureDescription
    make_native_architecture(const core::ArchitectureDescription& source) {
        recode::decompiler::ArchitectureDescription result;
        result.name = source.architecture_id.empty() ? source.language_id : source.architecture_id;
        result.code_space = source.code_space.name();
        result.data_space = source.data_space.name();
        result.pointer_size = source.pointer_size;
        result.calling_convention = source.calling_conventions.empty() ? "default" : source.calling_conventions.front();
        for (std::size_t index = 0; index < source.spaces.size(); ++index) {
            const auto& space = source.spaces[index];
            result.spaces.push_back(recode::decompiler::SpaceDescription{
                space.id.name(), std::max<std::uint32_t>(1, space.address_bits / 8), space.addressable_unit_size,
                space.big_endian, static_cast<std::int32_t>(index), 0, space.physical});
        }
        for (const auto& register_description : source.registers)
            result.registers.push_back(
                recode::decompiler::RegisterDescription{register_description.name, register_description.storage});
        const auto stack = std::ranges::find_if(result.registers, [](const auto& register_description) {
            return register_description.name == "RSP" || register_description.name == "SP";
        });
        if (stack != result.registers.end())
            result.stack_register = stack->name;
        return result;
    }

    /// Provides the explicit compatibility architecture for callers that have no architecture contract yet.
    [[nodiscard]] static recode::decompiler::ArchitectureDescription default_native_architecture() {
        // Keep the provider's tested native space identifiers and register indexes.
        // A hand-written two-space approximation assigns the RAM id zero and
        // collides with the native processor-space conventions.
        return recode::decompiler::make_x86_64_architecture();
    }

    /// Produces a revision-stamped listing-backed C artifact when native flow discovers an unbounded target.
    /// This preserves a usable decompilation result for loader entry stubs while retaining the native diagnostic.
    [[nodiscard]] core::Result<core::Decompilation> fallback(const core::contracts::DecompileRequest& request,
                                                             std::string diagnostic) const {
        core::Decompilation result;
        result.function = request.function.key;
        result.read_revision = request.read_revision;
        result.status = core::DecompilationStatus::failed;
        result.c_source =
            "void " + (request.function.name.empty() ? std::string("entry") : request.function.name) + "() {\n";
        const auto provider_project = request.providers.project ? request.providers.project : query_;
        if (provider_project) {
            for (const auto& instruction : provider_project->instructions()) {
                const auto ranges = request.function.body.ranges();
                if (ranges.empty() || instruction.key.address.offset < request.function.key.entry.offset ||
                    instruction.key.address.offset > ranges.front().end.offset)
                    continue;
                result.raw_instructions.push_back(instruction);
                result.c_source += "  /* " + instruction.assembly + " */\n";
            }
        }
        result.c_source += "}\n";
        result.diagnostics.push_back(
            core::Diagnostic{core::Severity::warning, core::DiagnosticCode::parse_failure, std::move(diagnostic),
                             std::nullopt, "Refine the function body or provide complete architecture metadata."});
        return result;
    }

    std::filesystem::path sla_path_;
    std::shared_ptr<const core::contracts::IProjectQuery> query_;
    std::shared_ptr<const core::contracts::IMemoryProvider> memory_;
    std::shared_ptr<runtime::workers::WorkerPool> pool_;
    mutable std::mutex type_snapshot_mutex_;
    mutable std::optional<std::uint64_t> type_snapshot_revision_;
    mutable std::shared_ptr<const ProjectTypeSnapshot> type_snapshot_;
};

} // namespace recode::services::decompiler
