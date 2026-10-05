export module recode.service.sleigh;

import std;
import recode.core;
import recode.runtime.telemetry;
import recode.runtime.workers.pool;
import sleigh_runtime;

export namespace recode::services::sleigh {

namespace core = recode::core;
namespace telemetry = recode::runtime::telemetry;
namespace runtime = recode::runtime;

/// Adapts the stateful Sleigh decoder into a mutex-protected canonical decoder service.
class SleighService final : public core::contracts::IPCodeDecoder {
public:
    /// Loads one compiled SLA and associates it with the shared runtime pool.
    static core::Result<std::shared_ptr<SleighService>> open(std::filesystem::path path,
                                                             std::shared_ptr<runtime::workers::WorkerPool> pool) {
        try {
            return std::shared_ptr<SleighService>(new SleighService(std::move(path), std::move(pool)));
        } catch (const std::exception& error) {
            telemetry::log(telemetry::Severity::error, "sleigh", "Sleigh specification could not be initialized",
                           std::array{telemetry::Field{"recode.error.code", std::string{"resource_unavailable"}}});
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::resource_unavailable, error.what(),
                                  "Verify that the compiled SLA resource exists and matches the language."));
        }
    }

    /// Decodes one bounded instruction while serializing access to native state.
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

    /// Returns the compiled language resource path used for diagnostics and identity.
    [[nodiscard]] const std::filesystem::path& specification_path() const noexcept {
        return specification_path_;
    }

private:
    /// Constructs a decoder after the factory has validated the resource.
    SleighService(std::filesystem::path path, std::shared_ptr<runtime::workers::WorkerPool> pool)
        : specification_path_(std::move(path)),
          decoder_(std::make_unique<sleigh_runtime::Decoder>(specification_path_)), pool_(std::move(pool)) {}

    std::filesystem::path specification_path_;
    std::unique_ptr<sleigh_runtime::Decoder> decoder_;
    std::shared_ptr<runtime::workers::WorkerPool> pool_;
    mutable std::mutex mutex_;
};

} // namespace recode::services::sleigh
