// Module purpose: This test module verifies that canonical function signatures and exact import-tail evidence are
// projected into native decompiler providers without losing ABI storage order or call-target identity.
module;

#include <gtest/gtest.h>

export module recode.service.decompiler.tests.provider;

import std;
import recode.core;
import recode.core.contracts.memory_provider;
import recode.core.contracts.pcode_decoder;
import recode.observability.telemetry;
import recode.runtime.workers.pool;
import recode.service.decompiler;

namespace recode::services::decompiler::tests {

namespace telemetry = recode::observability::telemetry;

/// Supplies unused provider contracts so service setup can reach a deliberately invalid architecture snapshot.
class SetupFailurePcodeDecoder final : public core::contracts::IPCodeDecoder {
public:
    /// Returns one stable identity for the fixture decoder.
    [[nodiscard]] core::Result<std::string> configuration_fingerprint() const override {
        return std::string{"setup-failure-decoder-v1"};
    }

    /// Rejects instruction decoding because the architecture constructor must fail before this contract is consulted.
    [[nodiscard]] core::Result<core::DecodedInstruction>
    decode(const core::contracts::DecodeRequest& request) const override {
        static_cast<void>(request);
        return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                 "Setup-failure decoder must not be called"));
    }

    /// Returns a ready empty batch because queued decoding is outside this synchronous setup test.
    [[nodiscard]] core::contracts::Task<core::Result<core::contracts::DecodeBatchResult>>
    decode_batch(const core::contracts::DecodeBatchRequest& request,
                 core::contracts::OperationContext context) const override {
        static_cast<void>(request);
        static_cast<void>(context);
        auto promise = std::make_shared<std::promise<core::Result<core::contracts::DecodeBatchResult>>>();
        auto future = promise->get_future().share();
        promise->set_value(core::contracts::DecodeBatchResult{});
        return {std::move(future), std::make_shared<core::contracts::OperationControl>()};
    }
};

/// Supplies a mapped-memory contract that remains unused until native architecture initialization succeeds.
class SetupFailureMemoryProvider final : public core::contracts::IMemoryProvider {
public:
    /// Returns a resource error to make any premature read visible to the owning test.
    [[nodiscard]] core::Result<core::Bytes> read(core::Address address, std::size_t size) const override {
        static_cast<void>(address);
        static_cast<void>(size);
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Setup-failure memory must not be read"));
    }

    /// Returns no mapped region because architecture initialization stops before memory discovery.
    [[nodiscard]] std::optional<core::MemoryRegion> region_at(core::Address address) const override {
        static_cast<void>(address);
        return std::nullopt;
    }

    /// Returns an empty map because no native load image should be constructed for this failure.
    [[nodiscard]] std::vector<core::MemoryRegion> regions() const override {
        return {};
    }
};

/// Supplies deterministic instruction bytes so the service can finish native analysis before publication testing.
class CompletionTestMemoryProvider final : public core::contracts::IMemoryProvider {
public:
    /// Returns a bounded NOP-filled window for a synthetic provider decoder.
    /// @param address Starting address requested by the service.
    /// @param size Number of bytes requested by the native adapter.
    /// @return Owned instruction bytes with the requested length.
    [[nodiscard]] core::Result<core::Bytes> read(core::Address address, std::size_t size) const override {
        static_cast<void>(address);
        return core::Bytes{std::vector<std::uint8_t>(size, 0x90U)};
    }

    /// Returns no mapped region because the synthetic function uses p-code supplied by its decoder.
    /// @param address Address whose region metadata is requested.
    /// @return No region metadata for this isolated service contract test.
    [[nodiscard]] std::optional<core::MemoryRegion> region_at(core::Address address) const override {
        static_cast<void>(address);
        return std::nullopt;
    }

    /// Returns no mapped-region inventory because no project image is materialized.
    /// @return Empty immutable memory-region inventory.
    [[nodiscard]] std::vector<core::MemoryRegion> regions() const override {
        return {};
    }
};

/// Coordinates a deterministic cancellation after native work starts but before it reaches publication.
class CompletionCancellationGate final {
public:
    /// Creates waitable signals for the first native memory read and the test's release decision.
    CompletionCancellationGate()
        : read_started_future_(read_started_promise_.get_future().share()),
          release_future_(release_promise_.get_future().share()) {}

    /// Announces the first read without allowing repeated provider reads to signal the promise twice.
    void signal_read_started() {
        if (!read_started_.exchange(true, std::memory_order_acq_rel))
            read_started_promise_.set_value();
    }

    /// Waits for native execution to reach the blocked provider read.
    /// @param timeout Maximum test time allowed for native setup to reach memory access.
    /// @return True when the provider has entered its first read before the timeout.
    [[nodiscard]] bool wait_for_read(std::chrono::milliseconds timeout) const {
        return read_started_future_.wait_for(timeout) == std::future_status::ready;
    }

    /// Keeps provider bytes unavailable until the test has requested cancellation.
    void wait_for_release() const {
        release_future_.wait();
    }

    /// Releases the blocked native read after the test has changed the operation state.
    void release() {
        if (!released_.exchange(true, std::memory_order_acq_rel))
            release_promise_.set_value();
    }

private:
    /// Resolves after the service's worker reaches the gated memory provider.
    std::promise<void> read_started_promise_;
    /// Shared read-start signal observed by the deterministic test thread.
    std::shared_future<void> read_started_future_;
    /// Resolves after the test requests cancellation and lets native work continue to its boundary.
    std::promise<void> release_promise_;
    /// Shared release signal observed by the worker thread.
    std::shared_future<void> release_future_;
    /// Prevents duplicate read-start promise resolution.
    std::atomic_bool read_started_{};
    /// Prevents duplicate release promise resolution.
    std::atomic_bool released_{};
};

/// Blocks the first native memory read at a controlled point so cancellation can be observed at publication.
class GatedCompletionMemoryProvider final : public core::contracts::IMemoryProvider {
public:
    /// Shares the synchronization gate with the test that owns operation cancellation.
    /// @param gate Read-start and release signals for this service request.
    explicit GatedCompletionMemoryProvider(std::shared_ptr<CompletionCancellationGate> gate) : gate_(std::move(gate)) {}

    /// Announces the native read, waits for cancellation, then returns deterministic instruction bytes.
    /// @param address Starting address requested by the service.
    /// @param size Number of bytes requested by the native adapter.
    /// @return Owned NOP-filled bytes with the requested length.
    [[nodiscard]] core::Result<core::Bytes> read(core::Address address, std::size_t size) const override {
        static_cast<void>(address);
        gate_->signal_read_started();
        gate_->wait_for_release();
        return core::Bytes{std::vector<std::uint8_t>(size, 0x90U)};
    }

    /// Returns no mapped region because the synthetic function uses p-code supplied by its decoder.
    /// @param address Address whose region metadata is requested.
    /// @return No region metadata for this isolated service contract test.
    [[nodiscard]] std::optional<core::MemoryRegion> region_at(core::Address address) const override {
        static_cast<void>(address);
        return std::nullopt;
    }

    /// Returns no mapped-region inventory because no project image is materialized.
    /// @return Empty immutable memory-region inventory.
    [[nodiscard]] std::vector<core::MemoryRegion> regions() const override {
        return {};
    }

private:
    /// Synchronization point shared with the operation that can cancel this request.
    std::shared_ptr<CompletionCancellationGate> gate_;
};

/// Returns one synthetic native RETURN operation to drive the service through successful C publication.
class CompletionTestPcodeDecoder final : public core::contracts::IPCodeDecoder {
public:
    /// Identifies the fixture's stable semantics for request diagnostics.
    /// @return Versioned decoder fixture identity.
    [[nodiscard]] core::Result<std::string> configuration_fingerprint() const override {
        return std::string{"completion-test-pcode-v1"};
    }

    /// Decodes one instruction as a minimal return so the completion handler receives a complete native result.
    /// @param request Bounded address, bytes, and processor context supplied by the service.
    /// @return One instruction containing a single RETURN operation.
    [[nodiscard]] core::Result<core::DecodedInstruction>
    decode(const core::contracts::DecodeRequest& request) const override {
        core::DecodedInstruction instruction;
        instruction.address = request.address.offset;
        instruction.length = 1U;
        instruction.bytes = request.bytes.values();
        instruction.mnemonic = "ret";
        instruction.assembly = "ret";
        instruction.pcode.emplace_back(core::PcodeOpcode::return_op, std::nullopt,
                                       std::vector<core::StorageLocation>{core::StorageLocation{"const", 0, 8}});
        return instruction;
    }

    /// Returns an empty completed batch because this service path requests one instruction at a time.
    /// @param request Batch whose decoding is not needed by this fixture.
    /// @param context Operation context that would own an asynchronous batch decode.
    /// @return A completed empty batch result.
    [[nodiscard]] core::contracts::Task<core::Result<core::contracts::DecodeBatchResult>>
    decode_batch(const core::contracts::DecodeBatchRequest& request,
                 core::contracts::OperationContext context) const override {
        static_cast<void>(request);
        static_cast<void>(context);
        auto promise = std::make_shared<std::promise<core::Result<core::contracts::DecodeBatchResult>>>();
        auto future = promise->get_future().share();
        promise->set_value(core::contracts::DecodeBatchResult{});
        return {std::move(future), std::make_shared<core::contracts::OperationControl>()};
    }
};

/// Falls back to a failed listing when invalid provider architecture metadata aborts native initialization.
TEST(DecompilerServiceProvider, ArchitectureInitializationFailureHasFallbackOutcomeAndError) {
    telemetry::DiagnosticCaptureScope diagnostics;
    telemetry::SpanCaptureScope spans;
    core::contracts::DecompileRequest request;
    request.function.key.entity = core::EntityId{"invalid-provider-architecture"};
    request.function.key.entry = core::Address{core::AddressSpaceId{"ram"}, 0x2000U};
    request.function.name = "invalid_provider_architecture";
    request.providers.pcode = std::make_shared<SetupFailurePcodeDecoder>();
    request.providers.memory = std::make_shared<SetupFailureMemoryProvider>();
    auto architecture = std::make_shared<core::ArchitectureDescription>();
    architecture->pointer_size = 0;
    architecture->registers.push_back(
        core::RegisterDescriptor{"RSP", core::StorageLocation{"register", 0, 8}});
    request.providers.architecture = std::move(architecture);
    DecompilerService service({}, nullptr, nullptr, nullptr);

    const auto result = service.decompile_now(request);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->status, core::DecompilationStatus::failed);
    EXPECT_FALSE(result->c_source.empty());
    const auto error_count = std::ranges::count_if(diagnostics.logs(), [](const auto& log) {
        return log.component == "decompiler" && log.severity == telemetry::Severity::error &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   const auto* code = std::get_if<std::string>(&field.value);
                   return field.key == "recode.diagnostic.code" && code != nullptr &&
                          *code == "native_decompilation_failed_with_fallback";
               });
    });
    EXPECT_EQ(error_count, 1);
    const auto request_span = std::ranges::find(spans.spans(), "decompiler.request", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(request_span, spans.spans().end());
    EXPECT_EQ(request_span->outcome, "partial");
    const auto result_category =
        std::ranges::find(request_span->attributes, "recode.result", &telemetry::Field::key);
    ASSERT_NE(result_category, request_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&result_category->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&result_category->value), "fallback");
    const auto initialize_span =
        std::ranges::find(spans.spans(), "decompiler.architecture.initialize", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(initialize_span, spans.spans().end());
    EXPECT_EQ(initialize_span->outcome, "error");
}

/// Reports a missing memory provider as one typed ERROR and marks the owning synchronous request span as failed.
TEST(DecompilerServiceProvider, MissingMemoryProviderHasSingleRequiredErrorAndFailedSpan) {
    telemetry::DiagnosticCaptureScope diagnostics;
    telemetry::SpanCaptureScope spans;
    core::contracts::DecompileRequest request;
    request.function.key.entity = core::EntityId{"missing-memory-provider"};
    request.function.key.entry = core::Address{core::AddressSpaceId{"ram"}, 0x1000U};
    request.function.name = "missing_memory_provider";
    DecompilerService service({}, nullptr, nullptr, nullptr);

    const auto result = service.decompile_now(request);

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, core::DiagnosticCode::resource_unavailable);
    EXPECT_EQ(result.error().message, "Decompiler requires an IMemoryProvider contract");
    const auto error_count = std::ranges::count_if(diagnostics.logs(), [](const auto& log) {
        return log.component == "decompiler" && log.severity == telemetry::Severity::error &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   const auto* code = std::get_if<std::string>(&field.value);
                   return field.key == "recode.diagnostic.code" && code != nullptr &&
                          *code == "memory_provider_unavailable";
               });
    });
    EXPECT_EQ(error_count, 1);
    const auto request_span = std::ranges::find(spans.spans(), "decompiler.request", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(request_span, spans.spans().end());
    EXPECT_EQ(request_span->outcome, "error");
}

/// Separates a rejected publication callback from successful native analysis and records one owning ERROR span.
TEST(DecompilerServiceProvider, CompletionHandlerRejectionHasRequiredErrorAndFailedCompletionSpan) {
    telemetry::DiagnosticCaptureScope diagnostics;
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x2400U;
    const core::Address function_address{core::AddressSpaceId{"ram"}, entry};
    core::contracts::DecompileRequest request;
    request.function.key.entity = core::EntityId{"completion-handler-rejection"};
    request.function.key.entry = function_address;
    request.function.name = "completion_handler_rejection";
    request.function.body.add(core::AddressRange{function_address, function_address});
    request.function.instruction_starts.push_back(entry);
    request.providers.pcode = std::make_shared<CompletionTestPcodeDecoder>();
    request.providers.memory = std::make_shared<CompletionTestMemoryProvider>();
    auto pool = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{1U, 4U});
    DecompilerService service({}, nullptr, nullptr, std::move(pool));
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{core::ProjectId{"completion-test-project"}, core::Revision{},
                                              operation->cancellation(), operation,
                                              core::OperationId{"completion-test-operation"}};

    const auto completion_called = std::make_shared<std::atomic_bool>(false);
    const auto task = service.decompile(
        std::move(request), std::move(context),
        [completion_called](core::Decompilation& result) -> core::Result<void> {
            static_cast<void>(result);
            completion_called->store(true, std::memory_order_release);
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Synthetic completion publication rejection"));
        });
    const auto result = task.get();

    ASSERT_TRUE(completion_called->load(std::memory_order_acquire))
        << (result ? (result->diagnostics.empty() ? result->c_source : result->diagnostics.front().message)
                   : result.error().message);

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, core::DiagnosticCode::resource_unavailable);
    const auto rejected_publication_errors = std::ranges::count_if(diagnostics.logs(), [](const auto& log) {
        return log.component == "decompiler" && log.severity == telemetry::Severity::error &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   const auto* code = std::get_if<std::string>(&field.value);
                   return field.key == "recode.diagnostic.code" && code != nullptr &&
                          *code == "completion_publication_failed";
               });
    });
    EXPECT_EQ(rejected_publication_errors, 1);
    const auto completion_span =
        std::ranges::find(spans.spans(), "decompiler.completion", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(completion_span, spans.spans().end());
    EXPECT_EQ(completion_span->outcome, "error");
    const auto publication_result =
        std::ranges::find(completion_span->attributes, "recode.decompiler.publication_result", &telemetry::Field::key);
    ASSERT_NE(publication_result, completion_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&publication_result->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&publication_result->value), "rejected");
}

/// Distinguishes cancellation at publication from native failure after analysis has produced a complete result.
TEST(DecompilerServiceProvider, CancellationBeforeCompletionPublicationHasCancelledSpanAndNoCallback) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x2500U;
    const core::Address function_address{core::AddressSpaceId{"ram"}, entry};
    core::contracts::DecompileRequest request;
    request.function.key.entity = core::EntityId{"completion-cancellation"};
    request.function.key.entry = function_address;
    request.function.name = "completion_cancellation";
    request.function.body.add(core::AddressRange{function_address, function_address});
    request.function.instruction_starts.push_back(entry);
    request.providers.pcode = std::make_shared<CompletionTestPcodeDecoder>();
    const auto gate = std::make_shared<CompletionCancellationGate>();
    request.providers.memory = std::make_shared<GatedCompletionMemoryProvider>(gate);
    auto pool = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{1U, 4U});
    DecompilerService service({}, nullptr, nullptr, std::move(pool));
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{core::ProjectId{"completion-test-project"}, core::Revision{},
                                              operation->cancellation(), operation,
                                              core::OperationId{"completion-cancel-operation"}};
    const auto completion_called = std::make_shared<std::atomic_bool>(false);
    const auto task = service.decompile(
        std::move(request), std::move(context), [completion_called](core::Decompilation& result) {
            static_cast<void>(result);
            completion_called->store(true, std::memory_order_release);
            return core::Result<void>{};
        });

    const bool native_read_started = gate->wait_for_read(std::chrono::seconds{5});
    if (!native_read_started) {
        // Always release the worker before failing so a broken fixture cannot strand a pool thread.
        gate->release();
        ADD_FAILURE() << "Native decompilation did not reach the gated memory read within five seconds";
    } else {
        task.cancel();
        gate->release();
    }
    const auto result = task.get();

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, core::DiagnosticCode::cancelled);
    EXPECT_FALSE(completion_called->load(std::memory_order_acquire));
    const auto completion_span =
        std::ranges::find(spans.spans(), "decompiler.completion", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(completion_span, spans.spans().end());
    EXPECT_EQ(completion_span->outcome, "cancelled");
}

/// Prefers primary user names, retains secondary semantic names, and accepts named exports marked as defaults.
TEST(DecompilerServiceSymbolProvider, PreservesPrimaryNamedProjectDataSymbols) {
    const core::AddressSpaceId ram{"ram"};
    const core::Address global_address{ram, 0x140017ab4U};
    const core::Address secondary_address{ram, global_address.offset + 8U};

    core::Symbol pdb_global;
    pdb_global.id = core::EntityId{"pdb-engine-state"};
    pdb_global.address = global_address;
    pdb_global.name = "engine_state";
    pdb_global.kind = core::SymbolKind::data;
    pdb_global.primary = false;
    pdb_global.source = core::SymbolSource::pdb;
    pdb_global.source_priority = 3;

    core::Symbol user_global = pdb_global;
    user_global.id = core::EntityId{"user-engine-state"};
    user_global.name = "renamed_engine_state";
    user_global.primary = true;
    user_global.source = core::SymbolSource::user;
    user_global.source_priority = 4;

    core::Symbol generated_default = pdb_global;
    generated_default.id = core::EntityId{"default-engine-state"};
    generated_default.name = "DAT_140017ab4";
    generated_default.source = core::SymbolSource::default_name;
    generated_default.source_priority = 1;

    core::Symbol non_primary = pdb_global;
    non_primary.id = core::EntityId{"secondary-engine-state"};
    non_primary.name = "secondary_engine_state";
    non_primary.primary = false;
    non_primary.source_priority = 3;

    core::Symbol secondary_fallback = pdb_global;
    secondary_fallback.id = core::EntityId{"secondary-fallback-global"};
    secondary_fallback.address = secondary_address;
    secondary_fallback.name = "secondary_fallback_global";

    core::Symbol secondary_default = secondary_fallback;
    secondary_default.id = core::EntityId{"default-fallback-global"};
    secondary_default.name = "DAT_140017abc";
    secondary_default.primary = true;
    secondary_default.source = core::SymbolSource::default_name;
    secondary_default.source_priority = 1;

    core::Symbol named_export = pdb_global;
    named_export.id = core::EntityId{"export-26"};
    named_export.address = core::Address{ram, global_address.offset + 0x10U};
    named_export.name = "engine_state_export";
    named_export.primary = true;
    named_export.source = core::SymbolSource::default_name;
    named_export.source_priority = 1;

    core::Symbol function_symbol = pdb_global;
    function_symbol.id = core::EntityId{"function-at-global-address"};
    function_symbol.name = "unrelated_function";
    function_symbol.kind = core::SymbolKind::function;
    function_symbol.source_priority = 5;

    core::Symbol foreign_space = pdb_global;
    foreign_space.id = core::EntityId{"foreign-engine-state"};
    foreign_space.address = core::Address{core::AddressSpaceId{"overlay"}, global_address.offset};
    foreign_space.name = "foreign_engine_state";
    foreign_space.source_priority = 5;

    core::DataObject data_object;
    data_object.id = core::EntityId{"engine-state-storage"};
    data_object.range = core::AddressRange{global_address, core::Address{ram, global_address.offset + 3U}};
    core::DataObject secondary_data_object;
    secondary_data_object.id = core::EntityId{"secondary-global-storage"};
    secondary_data_object.range = core::AddressRange{secondary_address,
                                                    core::Address{ram, secondary_address.offset + 3U}};
    const std::array symbols{pdb_global, user_global, generated_default, non_primary, secondary_fallback,
                             secondary_default, named_export, function_symbol, foreign_space};
    const std::array data_objects{data_object, secondary_data_object};
    const std::array<core::DataTypeDescriptor, 0> data_types{};

    const auto descriptions = project_data_symbol_descriptions(symbols, data_types, data_objects, ram);

    ASSERT_EQ(descriptions.size(), 3U);
    EXPECT_EQ(descriptions.front().address, global_address.offset);
    EXPECT_EQ(descriptions.front().space, "ram");
    EXPECT_EQ(descriptions.front().kind, recode::decompiler::SymbolKind::data);
    EXPECT_EQ(descriptions.front().name, "renamed_engine_state");
    EXPECT_EQ(descriptions.front().size, 4U);
    EXPECT_TRUE(descriptions.front().type_name.empty());
    EXPECT_EQ(descriptions[1].address, secondary_address.offset);
    EXPECT_EQ(descriptions[1].name, "secondary_fallback_global");
    EXPECT_EQ(descriptions[2].address, named_export.address->offset);
    EXPECT_EQ(descriptions[2].name, "engine_state_export");
}

/// Preserves all ABI inputs represented by a root signature and records a separate miss without a project query.
TEST(DecompilerServicePrototypeProvider, PreservesRootSignatureStorageAndBehaviorFlags) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"prototype-provider-root"}, core::Address{code_space, 0x1000U}};
    root.name = "aggregate_call";
    root.no_return = true;

    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"Pair"};
    signature.return_storage = {core::StorageLocation{"register", 0x10U, 8U},
                                core::StorageLocation{"register", 0U, 8U}};
    signature.calling_convention = core::CallingConvention{"windows-x64", "x64-test"};
    signature.no_return = true;
    signature.inline_hint = true;
    signature.variadic = true;

    core::FunctionParameter split_parameter;
    split_parameter.name = "split_value";
    split_parameter.type = core::DataTypeId{"Pair"};
    split_parameter.storage = {core::StorageLocation{"register", 0x20U, 8U}, core::StorageLocation{"stack", 0x28U, 8U}};
    split_parameter.ordinal = 0U;
    signature.parameters.push_back(split_parameter);

    core::FunctionParameter scalar_parameter;
    scalar_parameter.name = "count";
    scalar_parameter.type = core::DataTypeId{"uint32_t"};
    scalar_parameter.storage = {core::StorageLocation{"register", 0x30U, 4U}};
    scalar_parameter.ordinal = 1U;
    scalar_parameter.indirect = true;
    signature.parameters.push_back(scalar_parameter);
    root.signature = signature;

    QueryPrototypeProvider provider{nullptr, code_space, root};
    const auto projected = provider.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(projected);
    EXPECT_EQ(projected->calling_convention, "windows-x64");
    EXPECT_EQ(projected->return_type, "Pair");
    EXPECT_FALSE(projected->return_storage);
    EXPECT_EQ(projected->return_storage_pieces,
              (std::vector<recode::decompiler::Storage>{{"register", 0x10U, 8U}, {"register", 0U, 8U}}));
    ASSERT_EQ(projected->parameters.size(), 2U);
    EXPECT_EQ(projected->parameters[0].storage_pieces,
              (std::vector<recode::decompiler::Storage>{{"register", 0x20U, 8U}, {"stack", 0x28U, 8U}}));
    EXPECT_EQ(projected->parameters[1].storage, (recode::decompiler::Storage{"register", 0x30U, 4U}));
    EXPECT_TRUE(projected->parameters[1].indirect_storage);
    EXPECT_TRUE(projected->no_return);
    EXPECT_TRUE(projected->inline_function);
    EXPECT_TRUE(projected->variadic);

    EXPECT_FALSE(provider.prototype_at(0x2000U));
    const auto captured = provider.captured_prototype_assumptions();
    ASSERT_TRUE(captured);
    ASSERT_EQ(captured->size(), 2U);
    EXPECT_EQ((*captured)[0].function_address, root.key.entry);
    ASSERT_TRUE((*captured)[0].prototype);
    EXPECT_EQ((*captured)[0].prototype->parameters[0].storage_pieces, signature.parameters[0].storage);
    EXPECT_FALSE((*captured)[1].prototype);
    EXPECT_EQ((*captured)[1].function_address.offset, 0x2000U);
}

/// Associates the Ghidra Windows CFG fixup only with the exact named dispatcher function in an enabled request.
TEST(DecompilerServicePrototypeProvider, AppliesGuardDispatchFixupToExactWindowsTarget) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"guard-dispatch-root"}, core::Address{code_space, 0x1000U}};
    root.name = "_guard_dispatch_icall";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"void_t"};
    signature.calling_convention = core::CallingConvention{"__cdecl", "windows"};
    root.signature = signature;

    const auto architecture = recode::decompiler::make_x86_64_architecture();
    QueryPrototypeProvider enabled{nullptr, code_space, root, {}, architecture, {}, true};
    const auto target_prototype = enabled.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(target_prototype);
    EXPECT_EQ(target_prototype->call_fixup, std::optional<std::string>{"guard_dispatch_icall"});

    root.name = "guard_dispatch_lookalike";
    QueryPrototypeProvider lookalike{nullptr, code_space, root, {}, architecture, {}, true};
    const auto lookalike_prototype = lookalike.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(lookalike_prototype);
    EXPECT_FALSE(lookalike_prototype->call_fixup);

    root.name = "_guard_dispatch_icall";
    QueryPrototypeProvider disabled{nullptr, code_space, root, {}, architecture, {}, false};
    const auto disabled_prototype = disabled.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(disabled_prototype);
    EXPECT_FALSE(disabled_prototype->call_fixup);
}

/// Resolves the CFG call-fixup identity from an exact code function symbol when its function snapshot is default-named.
TEST(DecompilerServicePrototypeProvider, FindsGuardDispatchEntryByExactFunctionSymbol) {
    const core::AddressSpaceId code_space{"ram"};
    const core::AddressSpaceId foreign_space{"other"};
    core::Symbol exact_target;
    exact_target.address = core::Address{code_space, 0xB3E0U};
    exact_target.name = "_guard_dispatch_icall";
    exact_target.kind = core::SymbolKind::function;
    core::Symbol wrong_name = exact_target;
    wrong_name.address = core::Address{code_space, 0xB400U};
    wrong_name.name = "_guard_dispatch_icall_nop";
    core::Symbol wrong_kind = exact_target;
    wrong_kind.address = core::Address{code_space, 0xB420U};
    wrong_kind.kind = core::SymbolKind::data;
    core::Symbol wrong_space = exact_target;
    wrong_space.address = core::Address{foreign_space, 0xB3E0U};
    const std::array symbols{exact_target, wrong_name, wrong_kind, wrong_space};

    const auto entries = guard_dispatch_function_entries(symbols, code_space);

    EXPECT_EQ(entries, (std::set<std::uint64_t>{0xB3E0U}));
}

/// Keeps call-fixup metadata available without a signature and leaves forwarded arguments unconstrained.
TEST(DecompilerServicePrototypeProvider, BuildsVariadicFixupOnlyPrototypeForMissingDispatcherSnapshot) {
    const auto prototype = make_guard_dispatch_fixup_only_prototype(true, true);
    ASSERT_TRUE(prototype);
    EXPECT_EQ(prototype->call_fixup, std::optional<std::string>{"guard_dispatch_icall"});
    EXPECT_TRUE(prototype->variadic);
    EXPECT_TRUE(prototype->parameters.empty());

    EXPECT_FALSE(make_guard_dispatch_fixup_only_prototype(false, true));
    EXPECT_FALSE(make_guard_dispatch_fixup_only_prototype(true, false));
}

/// Builds the x86-64 Windows `call [RAX]` payload and rejects incomplete or mismatched processor contracts.
TEST(DecompilerServicePrototypeProvider, BuildsGuardDispatchPcodeOnlyForWindowsX64Rax) {
    core::ArchitectureDescription source_architecture;
    source_architecture.language_id = "x86:LE:64:default";
    source_architecture.compiler_spec_id = "windows";
    source_architecture.pointer_size = 8U;
    auto native_architecture = recode::decompiler::make_x86_64_architecture();

    const auto fixup = make_guard_dispatch_call_fixup(&source_architecture, native_architecture);
    ASSERT_TRUE(fixup);
    EXPECT_EQ(fixup->name, "guard_dispatch_icall");
    ASSERT_EQ(fixup->operations.size(), 1U);
    EXPECT_EQ(fixup->operations.front().opcode, std::to_underlying(core::PcodeOpcode::call_ind));
    ASSERT_EQ(fixup->operations.front().inputs.size(), 1U);
    const auto rax = std::ranges::find(native_architecture.registers, "RAX",
                                       &recode::decompiler::RegisterDescription::name);
    ASSERT_NE(rax, native_architecture.registers.end());
    EXPECT_EQ(fixup->operations.front().inputs.front().storage, rax->location);

    source_architecture.compiler_spec_id = "gcc";
    EXPECT_FALSE(make_guard_dispatch_call_fixup(&source_architecture, native_architecture));
    source_architecture.compiler_spec_id = "windows";
    source_architecture.language_id = "x86:LE:32:default";
    EXPECT_FALSE(make_guard_dispatch_call_fixup(&source_architecture, native_architecture));
    source_architecture.language_id = "x86:LE:64:default";
    native_architecture.registers.erase(
        std::ranges::find(native_architecture.registers, "RAX", &recode::decompiler::RegisterDescription::name));
    EXPECT_FALSE(make_guard_dispatch_call_fixup(&source_architecture, native_architecture));
}

/// Recovers scalar float register slots from the Windows x64 positional ABI when the PDB signature omits storage.
TEST(DecompilerServicePrototypeProvider, InfersWindowsX64FloatParameterStorage) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::string_view float_id{"type.test.float"};
    constexpr std::string_view integer_id{"type.test.uint32"};
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor float_type;
    float_type.id = float_id;
    float_type.name = "float";
    float_type.kind = core::DataTypeKind::floating_point;
    float_type.size = 4U;
    types->by_id.emplace(float_type.id, float_type);
    core::DataTypeDescriptor integer_type;
    integer_type.id = integer_id;
    integer_type.name = "uint32_t";
    integer_type.kind = core::DataTypeKind::unsigned_integer;
    integer_type.size = 4U;
    types->by_id.emplace(integer_type.id, integer_type);

    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"windows-float-prototype"}, core::Address{code_space, 0x3000U}};
    root.name = "combine_float";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{std::string{float_id}};
    signature.calling_convention = core::CallingConvention{"__cdecl", "windows"};
    signature.parameters = {
        core::FunctionParameter{"left", core::DataTypeId{std::string{float_id}}, {}, 0U},
        core::FunctionParameter{"right", core::DataTypeId{std::string{float_id}}, {}, 1U},
        core::FunctionParameter{"count", core::DataTypeId{std::string{integer_id}}, {}, 2U},
    };
    root.signature = signature;

    QueryPrototypeProvider provider{nullptr, code_space, root, {}, recode::decompiler::make_x86_64_architecture(),
                                    types};
    const auto projected = provider.prototype_at(root.key.entry.offset);

    ASSERT_TRUE(projected);
    ASSERT_EQ(projected->parameters.size(), 3U);
    EXPECT_EQ(projected->parameters[0].storage, (recode::decompiler::Storage{"register", 0x1200U, 4U}));
    EXPECT_EQ(projected->parameters[1].storage, (recode::decompiler::Storage{"register", 0x1240U, 4U}));
    EXPECT_FALSE(projected->parameters[2].storage);
    EXPECT_EQ(provider.inferred_float_parameter_storage_count(), 2U);
}

/// Uses the native scalar floating identity so PDB spellings do not introduce redundant casts in arithmetic output.
TEST(DecompilerServiceTypeProvider, MapsFloatingTypesToNativeScalarIdentity) {
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor float_type;
    float_type.id = "type.test.source_float";
    float_type.name = "float";
    float_type.kind = core::DataTypeKind::floating_point;
    float_type.size = 4U;
    types->by_id.emplace(float_type.id, float_type);

    QueryTypeProvider provider{types};
    const auto projected = provider.type_named(float_type.id);

    ASSERT_TRUE(projected);
    EXPECT_EQ(projected->name, "float4");
    EXPECT_EQ(projected->kind, recode::decompiler::TypeKind::floating_point);
    EXPECT_EQ(projected->size, 4U);
}

/// Prevents flattened PDB union alternatives from invalidating prototypes that merely point at the containing type.
TEST(DecompilerServiceTypeProvider, KeepsOverlappingPdbAggregateOpaqueForNativeLayout) {
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor context_type;
    context_type.id = "type.test.context";
    context_type.name = "_CONTEXT";
    context_type.kind = core::DataTypeKind::structure;
    context_type.size = 32U;
    context_type.alignment = 8U;
    context_type.source_archive = "PDB Universal";
    context_type.fields = {{"context.legacy", "Legacy", "type.uint8", 0U, 16U},
                           {"context.vector", "Vector", "type.uint8", 0U, 16U},
                           {"context.tail", "Tail", "type.uint8", 16U, 8U}};
    types->by_id.emplace(context_type.id, context_type);

    QueryTypeProvider provider{types};
    const auto projected = provider.type_named(context_type.id);

    ASSERT_TRUE(projected);
    EXPECT_EQ(projected->name, "_CONTEXT");
    EXPECT_EQ(projected->kind, recode::decompiler::TypeKind::structure);
    EXPECT_EQ(projected->size, 32U);
    EXPECT_TRUE(projected->explicit_layout);
    EXPECT_TRUE(projected->fields.empty());
    EXPECT_TRUE(projected->bitfields.empty());
}

/// Retains declared CodeView field offsets and aggregate size for a PDB structure with reduced tail alignment.
TEST(DecompilerServiceTypeProvider, PreservesPdbStructureOffsetsAndDeclaredSize) {
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor record;
    record.id = "type.test.pdb_tail_record";
    record.name = "PdbTailRecord";
    record.kind = core::DataTypeKind::structure;
    record.size = 12U;
    record.alignment = 4U;
    record.source_archive = "PDB Universal";
    record.fields = {{"type.test.pdb_tail_record.field.wide", "wide_value", "type.int8", 0U, 8U},
                     {"type.test.pdb_tail_record.field.tail", "tail_value", "type.int4", 8U, 4U}};
    types->by_id.emplace(record.id, record);

    QueryTypeProvider provider{types};
    const auto projected = provider.type_named(record.id);

    ASSERT_TRUE(projected);
    EXPECT_EQ(projected->size, 12U);
    EXPECT_EQ(projected->alignment, 4U);
    EXPECT_TRUE(projected->explicit_layout);
    ASSERT_EQ(projected->fields.size(), 2U);
    EXPECT_EQ(projected->fields[1].offset, 8U);
}

/// Preserves fixed Windows API argument and return contracts for IAT calls without project function snapshots.
TEST(DecompilerServicePrototypeProvider, BuildsFixedWindowsApiPrototypesForImportedCalls) {
    const auto load_string = imported_windows_api_prototype("LoadStringW");
    ASSERT_TRUE(load_string);
    EXPECT_EQ(load_string->return_type, "type.int4");
    ASSERT_EQ(load_string->parameters.size(), 4U);
    EXPECT_EQ(load_string->parameters[3].name, "cchBufferMax");
    EXPECT_EQ(load_string->parameters[3].type_name, "type.int4");

    const auto get_filetime = imported_windows_api_prototype("GetSystemTimeAsFileTime");
    ASSERT_TRUE(get_filetime);
    EXPECT_EQ(get_filetime->return_type, "type.void");
    ASSERT_EQ(get_filetime->parameters.size(), 1U);
    EXPECT_EQ(get_filetime->parameters.front().name, "lpSystemTimeAsFileTime");

    const auto local_alloc = imported_windows_api_prototype("LocalAlloc");
    ASSERT_TRUE(local_alloc);
    EXPECT_EQ(local_alloc->return_type, "type.pdb.primitive.void_pointer");
    ASSERT_EQ(local_alloc->parameters.size(), 2U);
    EXPECT_EQ(local_alloc->parameters[1].name, "uBytes");
    EXPECT_EQ(local_alloc->parameters[1].type_name, "type.uint8");

    const auto virtual_unwind = imported_windows_api_prototype("RtlVirtualUnwind");
    ASSERT_TRUE(virtual_unwind);
    ASSERT_EQ(virtual_unwind->parameters.size(), 8U);
    EXPECT_EQ(virtual_unwind->parameters[7].name, "ContextPointers");

    const auto write_file = imported_windows_api_prototype("WriteFile");
    ASSERT_TRUE(write_file);
    ASSERT_EQ(write_file->parameters.size(), 5U);
    EXPECT_EQ(write_file->parameters[4].name, "lpOverlapped");
    EXPECT_EQ(imported_windows_api_prototype("CloseHandle")->parameters.size(), 1U);
    const auto multi_byte = imported_windows_api_prototype("MultiByteToWideChar");
    ASSERT_TRUE(multi_byte);
    ASSERT_EQ(multi_byte->parameters.size(), 6U);
    EXPECT_EQ(multi_byte->parameters[5].name, "cchWideChar");
    const auto wide_byte = imported_windows_api_prototype("WideCharToMultiByte");
    ASSERT_TRUE(wide_byte);
    ASSERT_EQ(wide_byte->parameters.size(), 8U);
    EXPECT_EQ(wide_byte->parameters[7].name, "lpUsedDefaultChar");
    EXPECT_FALSE(imported_windows_api_prototype("UnknownImport"));
}

/// Keeps import recovery restricted to an unconditional indirect jump through an exact imported IAT slot.
TEST(DecompilerServicePrototypeProvider, IdentifiesOnlyExactImportedIndirectTailJumps) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t call_site = 0x140003C8CU;
    constexpr std::uint64_t iat_slot = 0x14000C0D8U;

    core::DecodedInstruction jump;
    jump.address = call_site;
    // Durable listing snapshots can omit both fields even though provider decoding still yields exact BRANCHIND.
    jump.flow.kind = core::FlowKind::none;
    jump.pcode.push_back(core::PcodeOp{core::PcodeOpcode::branch_ind, std::nullopt,
                                       {core::StorageLocation{"ram", iat_slot, 8U}}});

    core::Symbol import;
    import.address = core::Address{code_space, iat_slot};
    import.name = "FlsGetValue";
    import.kind = core::SymbolKind::external;
    import.source = core::SymbolSource::import;

    const std::array<core::DecodedInstruction, 1> instructions{jump};
    const std::array<core::Symbol, 1> imports{import};
    const auto targets = identify_imported_tail_calls(instructions, imports, code_space);
    ASSERT_EQ(targets.size(), 1U);
    EXPECT_EQ(targets.front().call_address, call_site);
    ASSERT_TRUE(targets.front().imported_symbol.address);
    EXPECT_EQ(targets.front().imported_symbol.address->offset, iat_slot);
    EXPECT_EQ(targets.front().imported_symbol.name, "FlsGetValue");

    // Real project listings store the full assembly operands in mnemonic, so only the first token identifies JMP.
    auto formatted_jump = jump;
    formatted_jump.mnemonic = "JMP qword ptr [0x14000C0D8]";
    formatted_jump.flow.kind = core::FlowKind::indirect_branch;
    const auto formatted_targets = identify_imported_tail_calls(std::array{formatted_jump}, imports, code_space);
    ASSERT_EQ(formatted_targets.size(), 1U);
    EXPECT_EQ(formatted_targets.front().imported_symbol.name, "FlsGetValue");

    auto non_import = import;
    non_import.source = core::SymbolSource::analysis;
    EXPECT_TRUE(identify_imported_tail_calls(instructions, std::array{non_import}, code_space).empty());

    auto indirect_call = jump;
    indirect_call.mnemonic = "CALL";
    indirect_call.flow.kind = core::FlowKind::indirect_call;
    indirect_call.pcode.front().opcode = core::PcodeOpcode::call_ind;
    EXPECT_TRUE(identify_imported_tail_calls(std::array{indirect_call}, imports, code_space).empty());

    auto conditional_jump = jump;
    conditional_jump.mnemonic = "JNE";
    conditional_jump.flow.kind = core::FlowKind::conditional_branch;
    conditional_jump.pcode.front().opcode = core::PcodeOpcode::cbranch;
    EXPECT_TRUE(identify_imported_tail_calls(std::array{conditional_jump}, imports, code_space).empty());

    auto other_space_jump = jump;
    other_space_jump.pcode.front().inputs.front().space = core::AddressSpaceId{"other"};
    EXPECT_TRUE(identify_imported_tail_calls(std::array{other_space_jump}, imports, code_space).empty());
}

/// Identifies imported BRANCHIND calls inside larger functions without borrowing their enclosing function signature.
TEST(DecompilerServicePrototypeProvider, IdentifiesImportedBranchCallsInMultiInstructionBodies) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t call_site = 0x140004F25U;
    constexpr std::uint64_t iat_slot = 0x14000C130U;

    core::Instruction jump;
    jump.key.address = core::Address{code_space, call_site};
    jump.mnemonic = "JMP qword ptr [0x14000C130]";
    jump.flow.kind = core::FlowKind::indirect_branch;
    const std::array<const core::Instruction*, 1> instructions{&jump};

    core::DecodedInstruction decoded_jump;
    decoded_jump.address = call_site;
    decoded_jump.mnemonic = jump.mnemonic;
    decoded_jump.flow.kind = core::FlowKind::indirect_branch;
    decoded_jump.pcode.push_back(core::PcodeOp{core::PcodeOpcode::branch_ind, std::nullopt,
                                               {core::StorageLocation{code_space, iat_slot, 8U}}});

    core::Symbol import;
    import.address = core::Address{code_space, iat_slot};
    import.name = "MultiByteToWideChar";
    import.kind = core::SymbolKind::external;
    import.source = core::SymbolSource::import;
    const std::array<core::Symbol, 1> imports{import};

    // Persisted listings may not retain p-code, so exercise the same explicit decode callback used by the provider.
    const auto decode = [&](const core::Instruction& instruction) -> const core::DecodedInstruction* {
        EXPECT_EQ(instruction.key.address.offset, call_site);
        return &decoded_jump;
    };
    const auto targets = identify_imported_branch_calls(instructions, imports, code_space, decode);
    ASSERT_EQ(targets.size(), 1U);
    EXPECT_EQ(targets.front().call_address, call_site);
    EXPECT_EQ(targets.front().imported_symbol.name, "MultiByteToWideChar");

    auto computed_target = decoded_jump;
    computed_target.pcode.front().inputs.front().space = core::AddressSpaceId{"unique"};
    const auto decode_computed_target = [&](const core::Instruction&) { return &computed_target; };
    EXPECT_TRUE(identify_imported_branch_calls(instructions, imports, code_space, decode_computed_target).empty());

    auto conditional_jump = decoded_jump;
    conditional_jump.flow.kind = core::FlowKind::conditional_branch;
    const auto decode_conditional_jump = [&](const core::Instruction&) { return &conditional_jump; };
    EXPECT_TRUE(identify_imported_branch_calls(instructions, imports, code_space, decode_conditional_jump).empty());
}

/// Names a CALLIND only when its pointer is copied from an exact imported slot and honors its persisted no-return edge.
TEST(DecompilerServicePrototypeProvider, IdentifiesImportedIndirectCallsAndNoReturnReferences) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t call_site = 0x14000189AU;
    constexpr std::uint64_t iat_slot = 0x14000C028U;
    const core::StorageLocation target_value{"unique", 0x75000U, 8U};

    core::DecodedInstruction call;
    call.address = call_site;
    call.mnemonic = "CALL";
    call.flow.kind = core::FlowKind::indirect_call;
    call.pcode.push_back(core::PcodeOp{core::PcodeOpcode::copy, target_value,
                                       {core::StorageLocation{code_space, iat_slot, 8U}}});
    call.pcode.push_back(core::PcodeOp{core::PcodeOpcode::call_ind, std::nullopt, {target_value}});

    core::Symbol import;
    import.address = core::Address{code_space, iat_slot};
    import.name = "ExitProcess";
    import.kind = core::SymbolKind::external;
    import.source = core::SymbolSource::import;

    const std::array<core::Symbol, 1> imports{import};
    const auto target = identify_imported_indirect_call(call, imports, code_space);
    ASSERT_TRUE(target);
    EXPECT_EQ(target->call_address, call_site);
    ASSERT_TRUE(target->imported_symbol.address);
    EXPECT_EQ(target->imported_symbol.address->offset, iat_slot);
    EXPECT_EQ(target->imported_symbol.name, "ExitProcess");

    core::Reference no_return_reference;
    no_return_reference.source = core::Address{code_space, call_site};
    no_return_reference.target = core::Address{code_space, iat_slot};
    no_return_reference.kind = core::ReferenceKind::computed_call;
    no_return_reference.flow_override =
        core::FlowOverride{core::Address{code_space, call_site}, "call_return", core::Address{code_space, iat_slot}};
    const std::array<core::Reference, 1> no_return_references{no_return_reference};
    EXPECT_TRUE(imported_call_is_non_returning(no_return_references, call_site, iat_slot, code_space, false,
                                               std::nullopt));

    auto returning_reference = no_return_reference;
    returning_reference.flow_override.reset();
    EXPECT_FALSE(imported_call_is_non_returning(std::array{returning_reference}, call_site, iat_slot, code_space, false,
                                                std::nullopt));
    auto wrong_target_reference = no_return_reference;
    wrong_target_reference.target = core::Address{code_space, iat_slot + 8U};
    EXPECT_FALSE(imported_call_is_non_returning(std::array{wrong_target_reference}, call_site, iat_slot, code_space,
                                                false, std::nullopt));
    EXPECT_TRUE(imported_call_is_non_returning(std::span<const core::Reference>{}, call_site, iat_slot, code_space, true,
                                               call_site));
    EXPECT_FALSE(imported_call_is_non_returning(std::span<const core::Reference>{}, call_site, iat_slot, code_space, true,
                                                call_site + 1U));
    EXPECT_FALSE(imported_call_is_non_returning(std::span<const core::Reference>{}, call_site, iat_slot, code_space, false,
                                                call_site));

    auto non_import = import;
    non_import.source = core::SymbolSource::analysis;
    EXPECT_FALSE(identify_imported_indirect_call(call, std::array{non_import}, code_space));
    auto register_indirect_call = call;
    register_indirect_call.pcode.front().inputs.front().space = core::AddressSpaceId{"register"};
    EXPECT_FALSE(identify_imported_indirect_call(register_indirect_call, imports, code_space));
}

/// Uses exact function-entry evidence when flow kind is missing while rejecting indirect and unresolved targets.
TEST(DecompilerServiceSymbolProvider, NamesDirectCalleesWithoutAcceptingIndirectOrUnresolvedTargets) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t named_target = 0x140001290U;
    constexpr std::uint64_t unnamed_target = 0x1400012A0U;
    constexpr std::uint64_t unrelated_space_target = 0x1400012B0U;

    core::FunctionSnapshot named_function;
    named_function.key.entry = core::Address{code_space, named_target};
    named_function.name = "invoke_callback";
    named_function.namespace_name = "engine";
    core::FunctionSnapshot unnamed_function;
    unnamed_function.key.entry = core::Address{code_space, unnamed_target};

    std::array<core::Instruction, 6> instructions{};
    instructions[0].flow.kind = core::FlowKind::none;
    instructions[0].flow.target = named_function.key.entry;
    instructions[1].flow.kind = core::FlowKind::conditional_call;
    instructions[1].flow.target = named_function.key.entry;
    instructions[2].flow.kind = core::FlowKind::indirect_call;
    instructions[2].flow.target = named_function.key.entry;
    instructions[3].flow.kind = core::FlowKind::call;
    instructions[3].flow.target = core::Address{core::AddressSpaceId{"other"}, unrelated_space_target};
    instructions[4].flow.kind = core::FlowKind::call;
    instructions[4].flow.target = unnamed_function.key.entry;
    instructions[5].mnemonic = "JMP";
    instructions[5].flow.kind = core::FlowKind::indirect_branch;
    std::array<const core::Instruction*, 6> instruction_pointers{};
    for (std::size_t index = 0; index < instructions.size(); ++index)
        instruction_pointers[index] = std::addressof(instructions[index]);

    std::size_t lookup_count{};
    const auto symbols = direct_callee_symbol_descriptions(
        std::span<const core::Instruction* const>{instruction_pointers}, code_space,
        [&](core::Address target) -> std::optional<core::FunctionSnapshot> {
            ++lookup_count;
            if (target.offset == named_target)
                return named_function;
            if (target.offset == unnamed_target)
                return unnamed_function;
            return std::nullopt;
        },
        [](const core::Instruction&) -> const core::DecodedInstruction* { return nullptr; },
        [](core::Address) -> std::optional<recode::decompiler::SymbolDescription> { return std::nullopt; });

    EXPECT_EQ(lookup_count, 3U);
    ASSERT_EQ(symbols.size(), 1U);
    EXPECT_EQ(symbols.front().address, named_target);
    EXPECT_EQ(symbols.front().name, "invoke_callback");
    EXPECT_EQ(symbols.front().namespace_name, "engine");
    EXPECT_EQ(symbols.front().space, "ram");
    EXPECT_EQ(symbols.front().kind, recode::decompiler::SymbolKind::function);
}

/// Recovers a direct call symbol from Sleigh P-code when the persisted listing flow omitted its target.
TEST(DecompilerServiceSymbolProvider, NamesDirectCalleesFromDecodedCallPcodeWhenListingTargetIsMissing) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t instruction_address = 0x140001C98U;
    constexpr std::uint64_t named_target = 0x140001290U;

    core::FunctionSnapshot named_function;
    named_function.key.entry = core::Address{code_space, named_target};
    named_function.name = "invoke_callback";

    core::Instruction call_instruction;
    call_instruction.key.address = core::Address{code_space, instruction_address};
    call_instruction.mnemonic = "CALL";
    call_instruction.flow.kind = core::FlowKind::none;
    std::array<const core::Instruction*, 1> instruction_pointers{std::addressof(call_instruction)};

    core::DecodedInstruction decoded_call;
    decoded_call.address = instruction_address;
    decoded_call.mnemonic = "CALL";
    decoded_call.pcode.push_back(core::PcodeOp{
        core::PcodeOpcode::call, std::nullopt, {core::StorageLocation{"const", named_target, 8U}}});

    std::size_t decoded_instruction_count{};
    const auto symbols = direct_callee_symbol_descriptions(
        std::span<const core::Instruction* const>{instruction_pointers}, code_space,
        [&](core::Address target) -> std::optional<core::FunctionSnapshot> {
            return target == named_function.key.entry ? std::optional{named_function} : std::nullopt;
        },
        [&](const core::Instruction& instruction) -> const core::DecodedInstruction* {
            ++decoded_instruction_count;
            return instruction.key.address.offset == instruction_address ? std::addressof(decoded_call) : nullptr;
        },
        [](core::Address) -> std::optional<recode::decompiler::SymbolDescription> { return std::nullopt; });

    EXPECT_EQ(decoded_instruction_count, 1U);
    ASSERT_EQ(symbols.size(), 1U);
    EXPECT_EQ(symbols.front().address, named_target);
    EXPECT_EQ(symbols.front().name, "invoke_callback");
}

/// Names a direct tail transfer from the pinned symbol snapshot when its target has no named function row.
TEST(DecompilerServiceSymbolProvider, NamesDirectTargetsFromExactProjectFunctionSymbols) {
    const core::AddressSpaceId code_space{"ram"};
    const core::AddressSpaceId foreign_space{"other"};
    constexpr std::uint64_t dispatcher_entry = 0x14000B3E0U;
    core::Instruction tail_jump;
    tail_jump.key.address = core::Address{code_space, 0x140003C7CU};
    tail_jump.mnemonic = "JMP";
    tail_jump.flow.kind = core::FlowKind::branch;
    tail_jump.flow.target = core::Address{code_space, dispatcher_entry};
    const std::array<const core::Instruction*, 1> instruction_pointers{std::addressof(tail_jump)};
    core::Symbol dispatcher;
    dispatcher.address = core::Address{code_space, dispatcher_entry};
    dispatcher.name = "_guard_dispatch_icall";
    dispatcher.kind = core::SymbolKind::function;
    dispatcher.primary = true;
    core::Symbol foreign_dispatcher = dispatcher;
    foreign_dispatcher.address = core::Address{foreign_space, dispatcher_entry};
    core::Symbol data_alias = dispatcher;
    data_alias.kind = core::SymbolKind::data;
    const std::array project_symbols{dispatcher, foreign_dispatcher, data_alias};

    const auto symbols = direct_callee_symbol_descriptions(
        instruction_pointers, code_space,
        [](core::Address) -> std::optional<core::FunctionSnapshot> { return std::nullopt; },
        [](const core::Instruction&) -> const core::DecodedInstruction* { return nullptr; },
        [&](core::Address target) { return project_function_symbol_description(project_symbols, target); });

    ASSERT_EQ(symbols.size(), 1U);
    EXPECT_EQ(symbols.front().address, dispatcher_entry);
    EXPECT_EQ(symbols.front().name, "_guard_dispatch_icall");
    EXPECT_EQ(symbols.front().space, "ram");
    EXPECT_EQ(symbols.front().kind, recode::decompiler::SymbolKind::function);
}

/// Recovers a direct JMP target from Sleigh BRANCH p-code and durable identity when listing flow is incomplete.
TEST(DecompilerServiceSymbolProvider, NamesDirectTailTargetsFromRawFunctionIdentity) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t dispatcher_entry = 0x14000B3E0U;
    core::FunctionSnapshot raw_dispatcher;
    raw_dispatcher.key.entry = core::Address{code_space, dispatcher_entry};
    raw_dispatcher.name = "_guard_dispatch_icall";
    core::Instruction tail_jump;
    tail_jump.key.address = core::Address{code_space, 0x140003C7CU};
    tail_jump.mnemonic = "JMP";
    tail_jump.flow.kind = core::FlowKind::branch;
    const std::array<const core::Instruction*, 1> instruction_pointers{std::addressof(tail_jump)};
    core::DecodedInstruction decoded_jump;
    decoded_jump.address = tail_jump.key.address.offset;
    decoded_jump.mnemonic = "JMP";
    decoded_jump.pcode.push_back(
        core::PcodeOp{core::PcodeOpcode::branch, std::nullopt,
                      {core::StorageLocation{code_space.name(), dispatcher_entry, 8U}}});
    std::size_t decode_count{};

    const auto symbols = direct_callee_symbol_descriptions(
        instruction_pointers, code_space,
        [](core::Address) -> std::optional<core::FunctionSnapshot> { return std::nullopt; },
        [&](const core::Instruction& instruction) -> const core::DecodedInstruction* {
            ++decode_count;
            return instruction.key.address == tail_jump.key.address ? std::addressof(decoded_jump) : nullptr;
        },
        [&](core::Address target) {
            return project_function_identity_symbol_description(std::optional{raw_dispatcher}, target);
        });

    EXPECT_EQ(decode_count, 1U);
    ASSERT_EQ(symbols.size(), 1U);
    EXPECT_EQ(symbols.front().address, dispatcher_entry);
    EXPECT_EQ(symbols.front().name, "_guard_dispatch_icall");
    EXPECT_EQ(symbols.front().space, "ram");
    EXPECT_EQ(symbols.front().kind, recode::decompiler::SymbolKind::function);
}

/// Keeps conditional jumps out of call-return rewriting even when a conditional target is another function entry.
TEST(DecompilerServiceFlowProvider, RewritesOnlyUnconditionalDirectBranchesAsTailCalls) {
    EXPECT_TRUE(can_apply_direct_tail_call_override(core::FlowKind::branch));

    // A conditional target may coincide with a known function, but the fallthrough path means it remains Jcc.
    EXPECT_FALSE(can_apply_direct_tail_call_override(core::FlowKind::conditional_branch));
    EXPECT_FALSE(can_apply_direct_tail_call_override(core::FlowKind::conditional_call));
    EXPECT_FALSE(can_apply_direct_tail_call_override(core::FlowKind::call));
    EXPECT_FALSE(can_apply_direct_tail_call_override(core::FlowKind::indirect_branch));
    EXPECT_FALSE(can_apply_direct_tail_call_override(core::FlowKind::indirect_call));
    EXPECT_FALSE(can_apply_direct_tail_call_override(core::FlowKind::return_op));
    EXPECT_FALSE(can_apply_direct_tail_call_override(core::FlowKind::none));
}

/// Allows CALL_RETURN only when every exact computed-jump edge names a compatible returning function outside the root.
TEST(DecompilerServiceFlowProvider, RequiresCompleteCompatibleIndirectTailTargets) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t root_entry = 0x140001290U;
    constexpr std::uint64_t branch_address = 0x1400012A2U;
    const std::array<std::uint64_t, 3> target_addresses{0x1400010E0U, 0x1400010F0U, 0x140001100U};

    core::FunctionSnapshot root;
    root.key.entry = core::Address{code_space, root_entry};
    root.body.add(core::AddressRange{core::Address{code_space, root_entry},
                                     core::Address{code_space, branch_address}});
    root.signature = core::FunctionSignature{};
    root.signature->return_type = core::DataTypeId{"type.test.uint"};

    core::Instruction branch;
    branch.key.address = core::Address{code_space, branch_address};
    branch.mnemonic = "JMP RAX";
    branch.flow.kind = core::FlowKind::indirect_branch;

    std::vector<core::Reference> references;
    std::vector<core::FunctionSnapshot> target_functions;
    for (const std::uint64_t target_address : target_addresses) {
        core::Reference reference;
        reference.source = branch.key.address;
        reference.target = core::Address{code_space, target_address};
        reference.kind = core::ReferenceKind::computed_jump;
        references.push_back(std::move(reference));

        core::FunctionSnapshot target;
        target.key.entry = core::Address{code_space, target_address};
        target.body.add(core::AddressRange{target.key.entry,
                                           core::Address{code_space, target_address + 2U}});
        target.signature = core::FunctionSignature{};
        target.signature->return_type = root.signature->return_type;
        target_functions.push_back(std::move(target));
    }

    EXPECT_TRUE(has_compatible_indirect_tail_targets(root, branch, references, target_functions, code_space));

    // An analyzer that missed any destination must not turn only a subset into a call-return edge.
    target_functions.pop_back();
    EXPECT_FALSE(has_compatible_indirect_tail_targets(root, branch, references, target_functions, code_space));
    target_functions.push_back(core::FunctionSnapshot{});
    target_functions.back().key.entry = core::Address{code_space, target_addresses.back()};
    target_functions.back().body.add(core::AddressRange{target_functions.back().key.entry,
                                                        core::Address{code_space, target_addresses.back() + 2U}});
    target_functions.back().signature = core::FunctionSignature{};
    target_functions.back().signature->return_type = core::DataTypeId{"type.test.pointer"};
    EXPECT_FALSE(has_compatible_indirect_tail_targets(root, branch, references, target_functions, code_space));

    // A branch that remains inside its function is a local switch edge, not a tail transfer.
    auto local_branch_references = references;
    local_branch_references.front().target = root.key.entry;
    EXPECT_FALSE(has_compatible_indirect_tail_targets(root, branch, local_branch_references, target_functions,
                                                      code_space));

    auto non_returning_root = root;
    non_returning_root.no_return = true;
    EXPECT_FALSE(has_compatible_indirect_tail_targets(non_returning_root, branch, references, target_functions,
                                                      code_space));
    auto non_indirect_branch = branch;
    non_indirect_branch.flow.kind = core::FlowKind::branch;
    EXPECT_FALSE(has_compatible_indirect_tail_targets(root, non_indirect_branch, references, target_functions,
                                                      code_space));
}

/// Recovers an exact bounded function-pointer table only when its mask and loaded pointer reach one indirect jump.
TEST(DecompilerServiceFlowProvider, IdentifiesMaskedIndexedFunctionPointerTables) {
    constexpr std::uint64_t table_base = 0x140013A00U;
    constexpr std::uint64_t branch_address = 0x1400012A2U;
    const core::StorageLocation table_base_register{"register", 0x08U, 8U};
    const core::StorageLocation selector_register{"register", 0x00U, 4U};
    const core::StorageLocation scaled_selector{"unique", 0x100U, 8U};
    const core::StorageLocation indexed_address{"unique", 0x108U, 8U};
    const core::StorageLocation loaded_target{"unique", 0x110U, 8U};

    core::DecodedInstruction table_base_instruction;
    table_base_instruction.address = 0x140001292U;
    table_base_instruction.mnemonic = "LEA";
    table_base_instruction.assembly = "LEA RCX,[callback_table]";
    table_base_instruction.pcode.push_back(core::PcodeOp{core::PcodeOpcode::copy, table_base_register,
                                                         {core::StorageLocation{"const", table_base, 8U}}});

    core::DecodedInstruction selector_mask_instruction;
    selector_mask_instruction.address = 0x140001299U;
    selector_mask_instruction.mnemonic = "AND EAX,0x3";
    selector_mask_instruction.pcode.push_back(core::PcodeOp{
        core::PcodeOpcode::int_and, selector_register,
        {selector_register, core::StorageLocation{"const", 3U, 4U}}});

    core::DecodedInstruction indexed_load_instruction;
    indexed_load_instruction.address = 0x14000129CU;
    indexed_load_instruction.mnemonic = "MOV RAX,[RCX+RAX*8]";
    indexed_load_instruction.pcode.push_back(core::PcodeOp{core::PcodeOpcode::int_mult, scaled_selector,
                                                           {selector_register, core::StorageLocation{"const", 8U, 8U}}});
    indexed_load_instruction.pcode.push_back(core::PcodeOp{core::PcodeOpcode::int_add, indexed_address,
                                                           {table_base_register, scaled_selector}});
    indexed_load_instruction.pcode.push_back(core::PcodeOp{core::PcodeOpcode::load, loaded_target, {indexed_address},
                                                           core::AddressSpaceId{"ram"}});
    indexed_load_instruction.pcode.push_back(core::PcodeOp{core::PcodeOpcode::copy,
                                                           core::StorageLocation{"register", 0x00U, 8U},
                                                           {loaded_target}});

    core::DecodedInstruction indirect_jump;
    indirect_jump.address = branch_address;
    indirect_jump.mnemonic = "JMP RAX";
    indirect_jump.pcode.push_back(core::PcodeOp{core::PcodeOpcode::branch_ind, std::nullopt,
                                                {core::StorageLocation{"register", 0x00U, 8U}}});

    const std::array instructions{table_base_instruction, selector_mask_instruction, indexed_load_instruction,
                                  indirect_jump};
    const auto table = identify_indexed_function_pointer_table(instructions);

    ASSERT_TRUE(table);
    EXPECT_EQ(table->base_address, table_base);
    EXPECT_EQ(table->entry_count, 4U);
    EXPECT_EQ(table->branch_address, branch_address);
    EXPECT_EQ(table->branch_mnemonic, "JMP RAX");

    auto unrelated_mask = selector_mask_instruction;
    unrelated_mask.pcode.front().output = core::StorageLocation{"register", 0x20U, 4U};
    const std::array missing_selector_dependency{table_base_instruction, unrelated_mask, indexed_load_instruction,
                                                 indirect_jump};
    EXPECT_FALSE(identify_indexed_function_pointer_table(missing_selector_dependency));

    // Stored low-p-code snapshots can omit flow metadata, but an ordinary BRANCH is still not an indirect jump.
    auto ordinary_branch = indirect_jump;
    ordinary_branch.pcode.front().opcode = core::PcodeOpcode::branch;
    const std::array direct_branch{table_base_instruction, selector_mask_instruction, indexed_load_instruction,
                                   ordinary_branch};
    EXPECT_FALSE(identify_indexed_function_pointer_table(direct_branch));
}

/// Keeps statically addressed indirect-branch operands dynamic so read-only folding cannot turn pointer cells into constants.
TEST(DecompilerServiceMemoryProvider, IdentifiesIndirectBranchStorageSlots) {
    const core::AddressSpaceId code_space{"ram"};
    core::Instruction first_jump;
    first_jump.flow.kind = core::FlowKind::indirect_branch;
    first_jump.flow.indirect_target = core::StorageLocation{"ram", 0x14000C1E8U, 8U};
    core::Instruction duplicate_jump;
    duplicate_jump.flow.kind = core::FlowKind::indirect_branch;
    duplicate_jump.flow.indirect_target = core::StorageLocation{"ram", 0x14000C170U, 8U};
    core::Instruction repeated_jump;
    repeated_jump.flow.kind = core::FlowKind::indirect_branch;
    repeated_jump.flow.indirect_target = core::StorageLocation{"ram", 0x14000C1E8U, 8U};
    core::Instruction direct_branch;
    direct_branch.flow.kind = core::FlowKind::branch;
    direct_branch.flow.indirect_target = core::StorageLocation{"ram", 0x14000C100U, 8U};
    core::Instruction register_jump;
    register_jump.flow.kind = core::FlowKind::indirect_branch;
    register_jump.flow.indirect_target = core::StorageLocation{"register", 0x80U, 8U};
    core::Instruction unresolved_jump;
    unresolved_jump.flow.kind = core::FlowKind::indirect_branch;
    core::Instruction pcode_only_jump;
    pcode_only_jump.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::branch_ind, std::nullopt, {core::StorageLocation{"ram", 0x14000C1A0U, 8U}}});
    core::Instruction persisted_jump;
    persisted_jump.flow.kind = core::FlowKind::indirect_branch;
    core::DecodedInstruction decoded_jump;
    decoded_jump.flow.kind = core::FlowKind::indirect_branch;
    decoded_jump.flow.target = core::StorageLocation{"ram", 0x14000C1B0U, 8U};
    decoded_jump.pcode.push_back(
        core::PcodeOp{core::PcodeOpcode::branch_ind, std::nullopt, {core::StorageLocation{"ram", 0x14000C1B0U, 8U}}});
    const auto redecoded_jump = core::materialize_decoded_instruction(
        decoded_jump, core::Address{code_space, 0x140008A4FU});

    const std::array instructions{first_jump, duplicate_jump, repeated_jump, direct_branch, register_jump,
                                  unresolved_jump, pcode_only_jump, persisted_jump, redecoded_jump};
    EXPECT_EQ(identify_indirect_branch_storage_slots(instructions, code_space),
              (std::vector<std::uint64_t>{0x14000C170U, 0x14000C1A0U, 0x14000C1B0U, 0x14000C1E8U}));
}

} // namespace recode::services::decompiler::tests
