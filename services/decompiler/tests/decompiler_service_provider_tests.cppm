// Module purpose: This test module verifies that canonical function signatures are projected into the native
// decompiler prototype provider without losing storage-piece order or prototype behavior flags.
module;

#include <gtest/gtest.h>

export module recode.service.decompiler.tests.provider;

import std;
import recode.core;
import recode.core.contracts.memory_provider;
import recode.core.contracts.pcode_decoder;
import recode.runtime.telemetry;
import recode.runtime.workers.pool;
import recode.service.decompiler;

namespace recode::services::decompiler::tests {

namespace telemetry = recode::runtime::telemetry;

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

} // namespace recode::services::decompiler::tests
