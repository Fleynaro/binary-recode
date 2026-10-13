// Module purpose: This module adapts the shared Sleigh runtime to the project decoder contract, serializes native
// access, and binds analyzer currentness to the exact compiled language rules plus this adapter's semantic version.
export module recode.service.sleigh;

import std;
import recode.core;
import recode.observability.telemetry;
import recode.runtime.workers.pool;
import sleigh_runtime;

export namespace recode::services::sleigh {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;
namespace runtime = recode::runtime;

/// Adapts the shared stateful Sleigh decoder into the canonical project decoder contract.
/// One service owns a decoder handle and worker-pool reference; the mutex protects native mutable parser state, while
/// the configuration fingerprint remains fixed to the immutable runtime selected at construction.
class SleighService final : public core::contracts::IPCodeDecoder {
public:
    /// Loads one compiled SLA and associates its immutable runtime with the shared worker pool.
    /// @param path Compiled specification selected by the project's language/compiler configuration.
    /// @param pool Shared worker pool that owns queued batch decoding work.
    /// @return Initialized decoder service or a resource diagnostic when the file or native runtime is unavailable.
    static core::Result<std::shared_ptr<SleighService>> open(std::filesystem::path path,
                                                             std::shared_ptr<runtime::workers::WorkerPool> pool) {
        try {
            auto decoder = std::make_unique<sleigh_runtime::Decoder>(path);
            const auto loaded_specification = decoder->specification_fingerprint();
            if (loaded_specification.empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Loaded Sleigh runtime did not expose its compiled specification identity"));
            const auto configuration_fingerprint =
                "sleigh-decoder-config-sha256-v1-" +
                core::hypothesis_digest_hex("sleigh-service-adapter.v1\n" + loaded_specification);
            return std::shared_ptr<SleighService>(new SleighService(std::move(path), std::move(decoder),
                                                                    std::move(pool), configuration_fingerprint));
        } catch (const std::exception& error) {
            telemetry::log(telemetry::Severity::error, "sleigh", "Sleigh specification could not be initialized",
                           std::array{telemetry::Field{"recode.error.code", std::string{"resource_unavailable"}}});
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::resource_unavailable, error.what(),
                                  "Verify that the compiled SLA resource exists and matches the language."));
        }
    }

    /// Returns the loaded language/compiler rule identity without exposing a machine-local resource path.
    /// @return Stable versioned fingerprint of the compiled SLA bytes and this service's decoding contract.
    [[nodiscard]] core::Result<std::string> configuration_fingerprint() const override {
        return configuration_fingerprint_;
    }

    /// Returns the exact compiled-SLA content identity selected by the loaded translator.
    /// @return Versioned SHA-256 fingerprint for the bytes actually parsed by this decoder runtime.
    [[nodiscard]] std::string specification_fingerprint() const {
        return decoder_ ? decoder_->specification_fingerprint() : std::string{};
    }

    /// Returns the loaded SLA's user-op table for consumers that render persisted CALLOTHER selectors.
    /// @return Names indexed by the numeric CALLOTHER selector in the loaded language.
    [[nodiscard]] std::vector<std::string> user_operation_names() const override {
        std::scoped_lock lock(mutex_);
        return decoder_ ? decoder_->user_operation_names() : std::vector<std::string>{};
    }

    /// Decodes one bounded instruction while serializing access to the shared native state.
    /// @param request Address, exact instruction bytes, and processor context for one decode.
    /// @return Canonical decoded instruction, or a diagnostic when native decoding fails.
    [[nodiscard]] core::Result<core::DecodedInstruction>
    decode(const core::contracts::DecodeRequest& request) const override {
        std::scoped_lock lock(mutex_);
        try {
            sleigh_runtime::ProcessorContext context;
            for (const auto& [name, value] : request.context.values)
                context.values.push_back({name, value});
            auto decoded = decoder_->decode(request.address.offset, request.bytes.view(), context);
            if (!decoded)
                return std::unexpected(core::Error::make(core::DiagnosticCode::parse_failure, decoded.error().message));
            return *decoded;
        } catch (const std::exception& error) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::parse_failure,
                                                     std::string("Sleigh decode threw: ") + error.what()));
        } catch (...) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::parse_failure,
                                                     "Sleigh decode threw an unknown native exception"));
        }
    }

    /// Resolves an exact processor storage range to its Sleigh register symbol.
    /// @param space_name Exact native address-space name from the loaded SLA.
    /// @param offset Starting byte offset within that space.
    /// @param size Number of bytes in the queried storage range.
    /// @return Canonical register name, or an empty string when the range is unsupported.
    [[nodiscard]] std::string register_name(std::string_view space_name, std::uint64_t offset,
                                            std::uint32_t size) const {
        std::scoped_lock lock(mutex_);
        return decoder_->register_name(space_name, offset, size);
    }

    /// Resolves a named register through the loaded SLA and returns canonical core storage.
    /// @param name Exact processor register name declared by the loaded language.
    /// @return Register byte storage, or no value when the name is unsupported by this SLA.
    [[nodiscard]] std::optional<core::StorageLocation> register_storage(std::string_view name) const {
        std::scoped_lock lock(mutex_);
        return decoder_->register_storage(name);
    }

    /// Queues deterministic address-ordered decoding through the shared worker pool.
    /// @param request Ordered instruction requests and their provider context.
    /// @param context Project and operation identity whose cancellation governs the queued batch.
    /// @return Worker task for the sorted decoded batch; queue rejection is reported as an exception to the caller.
    [[nodiscard]] core::contracts::Task<core::Result<core::contracts::DecodeBatchResult>>
    decode_batch(const core::contracts::DecodeBatchRequest& request,
                 core::contracts::OperationContext context) const override {
        telemetry::Span span{"sleigh.decode_batch", context.operation_id, telemetry::SpanKind::internal, "sleigh"};
        span.attribute("recode.sleigh.request_count", static_cast<std::int64_t>(request.requests.size()));
        const auto captured_context = telemetry::capture_context(context.operation_id);
        auto submitted = pool_->submit(
            context.project, core::contracts::WorkPriority::analysis,
            [this, request](core::contracts::CancellationToken token) {
                telemetry::Span batch_span{"sleigh.decode_batch.execute", telemetry::current_operation_id(),
                                           telemetry::SpanKind::internal, "sleigh"};
                batch_span.attribute("recode.sleigh.request_count", static_cast<std::int64_t>(request.requests.size()));
                core::contracts::DecodeBatchResult result;
                result.instructions.reserve(request.requests.size());
                for (const auto& item : request.requests) {
                    if (token.stop_requested()) {
                        batch_span.result("cancelled");
                        return core::Result<core::contracts::DecodeBatchResult>{std::unexpected(
                            core::Error::make(core::DiagnosticCode::cancelled, "Sleigh batch decode was cancelled"))};
                    }
                    auto decoded = decode(item);
                    if (!decoded) {
                        batch_span.fail("Sleigh instruction decoding failed");
                        telemetry::log(
                            telemetry::Severity::error, "sleigh", "Sleigh batch decode failed",
                            std::array{
                                telemetry::Field{"recode.sleigh.address", std::to_string(item.address.offset)},
                                telemetry::Field{"recode.error.code", std::string{"instruction_decode_failed"}}});
                        return core::Result<core::contracts::DecodeBatchResult>{std::unexpected(decoded.error())};
                    }
                    result.instructions.push_back(std::move(*decoded));
                }
                std::ranges::sort(result.instructions, {}, [](const auto& instruction) { return instruction.address; });
                batch_span.attribute("recode.sleigh.decoded_count",
                                     static_cast<std::int64_t>(result.instructions.size()));
                batch_span.result("ok");
                return core::Result<core::contracts::DecodeBatchResult>{std::move(result)};
            },
            captured_context);
        if (!submitted) {
            span.fail("Sleigh worker queue rejected the decode batch");
            throw std::runtime_error(submitted.error().message);
        }
        span.result("queued");
        return std::move(*submitted);
    }

    /// Returns the compiled language resource path used for diagnostics.
    /// @return Path supplied to this service's loaded decoder.
    [[nodiscard]] const std::filesystem::path& specification_path() const noexcept {
        return specification_path_;
    }

private:
    /// Constructs a decoder around the already initialized immutable native runtime.
    /// @param path Compiled language resource path supplied by the project configuration.
    /// @param decoder Owning handle to the compiled translator whose loaded bytes define the fingerprint.
    /// @param pool Shared worker pool used to schedule batch decode jobs.
    /// @param configuration_fingerprint Versioned identity from the loaded SLA bytes and adapter semantics.
    SleighService(std::filesystem::path path, std::unique_ptr<sleigh_runtime::Decoder> decoder,
                  std::shared_ptr<runtime::workers::WorkerPool> pool, std::string configuration_fingerprint)
        : specification_path_(std::move(path)), decoder_(std::move(decoder)), pool_(std::move(pool)),
          configuration_fingerprint_(std::move(configuration_fingerprint)) {}

    /// Original path retained for diagnostics without participating in semantic identity.
    std::filesystem::path specification_path_;
    /// Owns the decoder runtime whose exact SLA digest is used by the configuration identity.
    std::unique_ptr<sleigh_runtime::Decoder> decoder_;
    /// Pool that executes queued decode batches; callers retain shared ownership of its lifetime.
    std::shared_ptr<runtime::workers::WorkerPool> pool_;
    /// Loaded-SLA digest framed with the service adapter version for analyzer currentness.
    std::string configuration_fingerprint_;
    /// Protects all access to the native translator's mutable decode state.
    mutable std::mutex mutex_;
};

} // namespace recode::services::sleigh
