// Module purpose: This module serializes the compact Program Semantic Model independently of resident Global DFG
// graph bodies. Its versioned deterministic representation preserves dense relation handles and stable provenance,
// validates every cross-table index, and provides bounded cooperative cancellation during model traversal, JSON/CBOR
// parsing, and output. It retains the migration-friendly JSON representation and also emits a compact CBOR table
// container with a checked directory and interned row-map keys; both encoders stage one top-level table at a time.
module;

#include <nlohmann/json.hpp>

export module recode.service.class_recovery.snapshot_codec;

import std;
import recode.core.abi_calling_convention;
import recode.core.address;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.core.diagnostics;
import recode.core.function;
import recode.core.digest;
import recode.core.identifiers;
import recode.core.storage_location;
import recode.observability.telemetry;

export namespace recode::services::class_recovery::detail {

using recode::core::DiagnosticCode;
using recode::core::Error;
using recode::core::Result;
using namespace recode::core::contracts;
namespace telemetry = recode::observability::telemetry;

namespace snapshot_detail {

using Json = nlohmann::json;

/// Marks a cooperative snapshot-codec exit without confusing cancellation with malformed JSON or model data.
struct SnapshotCodecAbort final {};

/// Preserves a paged semantic-row read diagnostic while unwinding the streaming writer.
struct SnapshotRowReadFailure final {
    Error error;
};

/// Polls a caller-owned cancellation probe at table, row, parser-event, and output-byte boundaries.
/// Checkpoints protect large persistence operations from retaining CPU and temporary storage after their owner has
/// abandoned them; callbacks are deliberately invoked only at bounded stage boundaries, never from inner algorithms.
class SnapshotCodecCancellation final {
public:
    /// Creates a polling state for one encode or decode operation.
    /// @param probe Optional caller-owned nonblocking callback; an empty callback disables polling overhead.
    /// @post The callback is borrowed only for this codec operation and is never retained by a snapshot.
    explicit SnapshotCodecCancellation(const std::function<bool()>& probe) : probe_(probe) {}

    /// Selects the bounded stage label attached to the next cancellation diagnostic and codec span.
    /// @param stage Static stage name that identifies the currently active serialization boundary.
    /// @post The view must refer to stable storage for the duration of the codec call.
    void set_stage(std::string_view stage) noexcept { stage_ = stage; }

    /// Checks cancellation at an explicit phase or table boundary.
    /// @return No value; throws SnapshotCodecAbort after recording cancellation or a callback failure.
    /// @errors The caller catches SnapshotCodecAbort and maps the recorded state to a typed diagnostic.
    void checkpoint() {
        if (!probe_)
            return;
        if (probe_calls_ != std::numeric_limits<std::uint64_t>::max())
            ++probe_calls_;
        try {
            if (probe_()) {
                cancelled_ = true;
                throw SnapshotCodecAbort{};
            }
        } catch (const SnapshotCodecAbort&) {
            throw;
        } catch (...) {
            callback_failed_ = true;
            throw SnapshotCodecAbort{};
        }
    }

    /// Polls once per bounded number of visited rows, regardless of table nesting depth.
    /// @return No value; cancellation is propagated through SnapshotCodecAbort to the public codec boundary.
    void observe_row() {
        if (!probe_)
            return;
        if (row_count_ != std::numeric_limits<std::uint64_t>::max())
            ++row_count_;
        if (row_count_ % row_poll_stride == 0U)
            checkpoint();
    }

    /// Polls parser events at a bounded cadence so a large JSON or CBOR document can stop before row decoding.
    /// @return No value; cancellation is propagated through SnapshotCodecAbort to the public codec boundary.
    void observe_parser_event() {
        if (!probe_)
            return;
        if (parser_event_count_ != std::numeric_limits<std::uint64_t>::max())
            ++parser_event_count_;
        if (parser_event_count_ % parser_poll_stride == 0U)
            checkpoint();
    }

    /// Checks output progress without throwing through the iostream boundary.
    /// @param byte_count Newly emitted JSON bytes presented by the serializer.
    /// @return True when serialization may continue; false after cancellation or a throwing probe.
    bool observe_output(std::size_t byte_count) noexcept {
        if (!probe_)
            return true;
        output_bytes_since_poll_ = byte_count > std::numeric_limits<std::size_t>::max() - output_bytes_since_poll_
                                       ? output_poll_stride
                                       : output_bytes_since_poll_ + byte_count;
        if (output_bytes_since_poll_ < output_poll_stride)
            return true;
        output_bytes_since_poll_ = 0U;
        try {
            checkpoint();
            return true;
        } catch (const SnapshotCodecAbort&) {
            return false;
        }
    }

    /// Wraps any immutable range so table starts and bounded row counts become cancellation boundaries.
    /// @tparam Range Input range whose elements are retained by reference for the current loop.
    /// @param range Existing model vector or parsed JSON array; the view never takes ownership of its elements.
    /// @return Lazy range view that preserves element references while polling before and during iteration.
    template <std::ranges::viewable_range Range>
    [[nodiscard]] auto poll_rows(Range&& range) {
        checkpoint();
        return std::views::all(std::forward<Range>(range)) |
               std::views::transform([this](auto&& row) -> decltype(auto) {
                   observe_row();
                   if constexpr (std::is_lvalue_reference_v<decltype(row)>)
                       return std::forward<decltype(row)>(row);
                   else
                       // Generated index views produce values; return them by value rather than a dangling reference
                       // to the transform callback's local parameter.
                       return std::remove_cvref_t<decltype(row)>{std::forward<decltype(row)>(row)};
               });
    }

    /// Returns a sanitized typed error corresponding to the recorded abort reason.
    /// @return cancelled for a requested stop or invalid_argument for a callback that threw.
    [[nodiscard]] Error abort_error() const {
        if (callback_failed_)
            return Error::make(DiagnosticCode::invalid_argument,
                               "Semantic snapshot cancellation callback failed",
                               "Use a nonthrowing, nonblocking cancellation probe and retry the codec operation.");
        return Error::make(DiagnosticCode::cancelled,
                           "Semantic snapshot codec was cancelled during " + std::string{stage_},
                           "Retry the operation with a fresh cancellation state.");
    }

    /// Reports how often the borrowed cancellation probe was invoked.
    /// @return Saturating probe-call count for one codec operation.
    [[nodiscard]] std::uint64_t probe_calls() const noexcept { return probe_calls_; }

    /// Reports how many model or JSON-array rows were observed by wrapped loops.
    /// @return Saturating row count for aggregate codec telemetry.
    [[nodiscard]] std::uint64_t row_count() const noexcept { return row_count_; }

    /// Reports how many parser events were observed by the streaming JSON parser callback.
    /// @return Saturating parse-event count for aggregate codec telemetry.
    [[nodiscard]] std::uint64_t parser_event_count() const noexcept { return parser_event_count_; }

    /// Reports whether a cancellation callback stopped the active operation.
    /// @return True when a cooperative checkpoint observed a requested stop or callback failure.
    [[nodiscard]] bool aborted() const noexcept { return cancelled_ || callback_failed_; }

    /// Returns the active stable stage label for failure diagnostics and spans.
    /// @return Static stage name selected by the caller.
    [[nodiscard]] std::string_view stage() const noexcept { return stage_; }

private:
    /// Maximum row count between cooperative checks while validating or traversing one semantic table.
    static constexpr std::uint64_t row_poll_stride{256U};
    /// Maximum parser callback events between cooperative checks while building the JSON DOM.
    static constexpr std::uint64_t parser_poll_stride{256U};
    /// Maximum JSON output bytes accumulated between cooperative serialization checks.
    static constexpr std::size_t output_poll_stride{64U * 1024U};

    /// Borrowed cancellation callback supplied by the service caller.
    const std::function<bool()>& probe_;
    /// Count of callback invocations, saturating to preserve telemetry arithmetic.
    std::uint64_t probe_calls_{};
    /// Count of model and parsed-array rows visited across nested tables.
    std::uint64_t row_count_{};
    /// Count of JSON parser callback events seen by this operation.
    std::uint64_t parser_event_count_{};
    /// JSON bytes written since the most recent output cancellation check.
    std::size_t output_bytes_since_poll_{};
    /// Whether the caller requested operation cancellation.
    bool cancelled_{};
    /// Whether the callback threw; details are intentionally not copied into diagnostics.
    bool callback_failed_{};
    /// Stable stage name for the latest cooperative boundary.
    std::string_view stage_{"not_started"};
};

/// Polls one range at its table boundary and bounded row intervals without changing element ownership.
/// @tparam Range Lvalue table or temporary view that can be traversed as an input range.
/// @param range Existing semantic vector, parsed JSON array, or generated index view.
/// @param cancellation Operation-local cancellation state shared across nested tables.
/// @return Lazy view over the same rows that invokes the shared bounded polling policy.
template <std::ranges::viewable_range Range>
[[nodiscard]] auto cancellable_rows(Range&& range, SnapshotCodecCancellation& cancellation) {
    return cancellation.poll_rows(std::forward<Range>(range));
}

/// Accumulates compact JSON directly into its final string while checking output limits and cancellation.
/// The stream buffer avoids the additional full-size temporary string produced by `json::dump()` and lets the codec
/// stop the serializer after the current small output chunk instead of materializing an abandoned generation.
void update_compact_snapshot_crc32(std::uint32_t& crc, std::string_view bytes) noexcept;

class CancellableSnapshotOutputBuffer final : public std::streambuf {
public:
    /// Binds one output buffer to the final encoded snapshot and its operation limits.
    /// @param destination String that receives JSON or binary snapshot bytes.
    /// @param cancellation Poller that records user cancellation during output emission.
    /// @param maximum_bytes Hard output bound matching the public snapshot codec contract.
    CancellableSnapshotOutputBuffer(std::string& destination, SnapshotCodecCancellation& cancellation,
                                    std::size_t maximum_bytes)
        : destination_(destination), cancellation_(cancellation), maximum_bytes_(maximum_bytes) {}

    /// Reports whether the bounded destination rejected a serializer write.
    /// @return True when the serialized form would exceed the configured maximum.
    [[nodiscard]] bool exceeded_limit() const noexcept { return exceeded_limit_; }

    /// Reports bytes appended to the final snapshot string without querying or copying its contents.
    /// @return Number of UTF-8 bytes accepted by this operation's bounded destination.
    [[nodiscard]] std::size_t bytes_appended() const noexcept { return bytes_appended_; }

    /// Starts an incremental checksum for the next exact table or directory range.
    /// @return True when no prior checksum range is active.
    bool begin_checksum_range() noexcept {
        if (checksum_active_)
            return false;
        checksum_state_ = 0xffffffffU;
        checksum_active_ = true;
        return true;
    }

    /// Finalizes the active checksum after all range bytes have been emitted.
    /// @return IEEE CRC-32 for the range, or no value when no range was active.
    [[nodiscard]] std::optional<std::uint32_t> finish_checksum_range() noexcept {
        if (!checksum_active_)
            return std::nullopt;
        checksum_active_ = false;
        return ~checksum_state_;
    }

    /// Rewrites an already-emitted header interval without changing the artifact high-water mark.
    /// @param offset Zero-based output byte offset to patch.
    /// @param bytes Replacement bytes that must remain inside the emitted string.
    /// @return True when the entire fixed-width patch was applied.
    bool patch(std::uint64_t offset, std::string_view bytes) noexcept {
        if (offset > destination_.size() || bytes.size() > destination_.size() - static_cast<std::size_t>(offset))
            return false;
        std::copy(bytes.begin(), bytes.end(), destination_.begin() + static_cast<std::ptrdiff_t>(offset));
        return true;
    }

protected:
    /// Appends a contiguous serializer chunk after bounded cancellation and size checks.
    /// @param source Pointer to bytes supplied by nlohmann's compact serializer.
    /// @param count Number of bytes in the source chunk; nonpositive writes append nothing.
    /// @return Number of accepted bytes, or zero to stop iostream serialization.
    std::streamsize xsputn(const char* source, std::streamsize count) override {
        if (count <= 0)
            return 0;
        const auto byte_count = static_cast<std::size_t>(count);
        if (!cancellation_.observe_output(byte_count))
            return 0;
        if (destination_.size() > maximum_bytes_ || byte_count > maximum_bytes_ - destination_.size()) {
            exceeded_limit_ = true;
            return 0;
        }
        destination_.append(source, byte_count);
        if (checksum_active_)
            update_compact_snapshot_crc32(checksum_state_, std::string_view{source, byte_count});
        bytes_appended_ += byte_count;
        return count;
    }

    /// Appends one serializer character when its output adapter cannot batch a byte sequence.
    /// @param character Character or EOF marker emitted by the iostream output adapter.
    /// @return Accepted character or EOF to stop serialization.
    int_type overflow(int_type character) override {
        if (traits_type::eq_int_type(character, traits_type::eof()))
            return traits_type::not_eof(character);
        if (!cancellation_.observe_output(1U))
            return traits_type::eof();
        if (destination_.size() >= maximum_bytes_) {
            exceeded_limit_ = true;
            return traits_type::eof();
        }
        const auto byte = traits_type::to_char_type(character);
        destination_.push_back(byte);
        if (checksum_active_)
            update_compact_snapshot_crc32(checksum_state_, std::string_view{&byte, 1U});
        ++bytes_appended_;
        return character;
    }

private:
    /// Final compact JSON bytes owned by the caller's encode operation.
    std::string& destination_;
    /// Operation-scoped cancellation poller shared with model traversal.
    SnapshotCodecCancellation& cancellation_;
    /// Hard serialized byte limit checked before each append.
    std::size_t maximum_bytes_;
    /// True after an append would have exceeded the serialized-size contract.
    bool exceeded_limit_{};
    /// Exact count of accepted bytes, used for aggregate per-table output telemetry.
    std::size_t bytes_appended_{};
    /// Unfinalized CRC state when one top-level table or the trailing directory is being emitted.
    std::uint32_t checksum_state_{0xffffffffU};
    /// Whether emitted bytes currently contribute to one table/directory checksum.
    bool checksum_active_{};
};

/// Buffers compact snapshot writes in a fixed 64 KiB window before forwarding them to a store-owned file sink.
/// Checksums are updated from emitted bytes, so no table payload needs to be reread or retained in RAM.
class CancellableSnapshotSinkBuffer final : public std::streambuf {
public:
    /// Binds one bounded output stream to the snapshot store's append-and-patch capability.
    /// @param sink Store-owned destination that enforces its own publication lifetime and I/O rules.
    /// @param cancellation Operation-scoped poller used at bounded output intervals.
    /// @param maximum_bytes Codec hard cap for one encoded generation.
    CancellableSnapshotSinkBuffer(ISemanticSnapshotOutput& sink, SnapshotCodecCancellation& cancellation,
                                  std::size_t maximum_bytes)
        : sink_(sink), cancellation_(cancellation), maximum_bytes_(maximum_bytes) {
        setp(pending_.data(), pending_.data() + pending_.size());
    }

    /// Reports whether an attempted append would exceed the codec byte limit.
    /// @return True after the bounded output stream rejected an oversized write.
    [[nodiscard]] bool exceeded_limit() const noexcept { return exceeded_limit_; }

    /// Reports the append high-water mark including bytes still in the fixed buffer.
    /// @return Exact number of snapshot bytes accepted by this codec buffer.
    [[nodiscard]] std::size_t bytes_appended() const noexcept {
        return appended_bytes_ + static_cast<std::size_t>(pptr() - pbase());
    }

    /// Exposes a sanitized backing-sink error after an iostream write or header patch fails.
    /// @return Stored sink diagnostic, or no value when the sink has not failed.
    [[nodiscard]] const std::optional<Error>& output_error() const noexcept { return output_error_; }

    /// Starts a checksum range after flushing all preceding output bytes.
    /// @return True when the previous range is closed and the sink remains writable.
    bool begin_checksum_range() {
        if (checksum_active_ || !flush_pending())
            return false;
        checksum_state_ = 0xffffffffU;
        checksum_active_ = true;
        return true;
    }

    /// Finalizes the active checksum after flushing its last buffered output bytes.
    /// @return IEEE CRC-32 of the exact range, or no value after an output failure/no active range.
    [[nodiscard]] std::optional<std::uint32_t> finish_checksum_range() {
        if (!checksum_active_ || !flush_pending())
            return std::nullopt;
        checksum_active_ = false;
        return ~checksum_state_;
    }

    /// Rewrites a fixed header interval after flushing pending output in order.
    /// @param offset Zero-based byte offset previously accepted by this sink.
    /// @param bytes Replacement bytes that do not extend the current artifact length.
    /// @return True when the backing store rewrote the complete interval.
    bool patch(std::uint64_t offset, std::string_view bytes) {
        if (!flush_pending())
            return false;
        auto patched = sink_.patch(offset, bytes);
        if (!patched) {
            output_error_ = patched.error();
            return false;
        }
        return true;
    }

protected:
    /// Emits a large contiguous serializer range directly after preserving any earlier buffered bytes.
    /// @param source Pointer to the next encoded byte range.
    /// @param count Number of source bytes; nonpositive ranges do not modify the sink.
    /// @return Number of bytes accepted, or zero when cancelled, oversized, or rejected by storage.
    std::streamsize xsputn(const char* source, std::streamsize count) override {
        if (count <= 0)
            return 0;
        if (!flush_pending())
            return 0;
        const auto byte_count = static_cast<std::size_t>(count);
        if (!within_limit(byte_count))
            return 0;
        if (!cancellation_.observe_output(byte_count))
            return 0;
        auto appended = sink_.append(std::string_view{source, byte_count});
        if (!appended) {
            output_error_ = appended.error();
            return 0;
        }
        if (checksum_active_)
            update_compact_snapshot_crc32(checksum_state_, std::string_view{source, byte_count});
        appended_bytes_ += byte_count;
        return count;
    }

    /// Flushes the full fixed window and starts a fresh bounded window for the next character.
    /// @param character Character or EOF marker emitted by the iostream adapter.
    /// @return Accepted character or EOF when the output window cannot be written.
    int_type overflow(int_type character) override {
        if (!flush_pending())
            return traits_type::eof();
        if (traits_type::eq_int_type(character, traits_type::eof()))
            return traits_type::not_eof(character);
        if (!within_limit(1U))
            return traits_type::eof();
        *pptr() = traits_type::to_char_type(character);
        pbump(1);
        return character;
    }

    /// Flushes pending bytes when the caller explicitly flushes its output stream.
    /// @return Zero on success and -1 after cancellation, a byte-limit failure, or a sink error.
    int sync() override { return flush_pending() ? 0 : -1; }

private:
    /// Checks a proposed append against the saturated accepted-byte count and hard codec limit.
    /// @param byte_count Number of additional encoded bytes that will be accepted.
    /// @return True only when the append stays within the configured maximum.
    [[nodiscard]] bool within_limit(std::size_t byte_count) noexcept {
        const auto current = bytes_appended();
        if (current > maximum_bytes_ || byte_count > maximum_bytes_ - current) {
            exceeded_limit_ = true;
            return false;
        }
        return true;
    }

    /// Writes the current fixed buffer as one bounded sink operation and resets its put area.
    /// @return True when all queued bytes were persisted to the sink.
    bool flush_pending() {
        const auto pending_bytes = static_cast<std::size_t>(pptr() - pbase());
        if (pending_bytes == 0U)
            return !output_error_.has_value();
        const std::string_view bytes{pbase(), pending_bytes};
        if (!within_limit(0U) || !cancellation_.observe_output(pending_bytes))
            return false;
        auto appended = sink_.append(bytes);
        if (!appended) {
            output_error_ = appended.error();
            return false;
        }
        if (checksum_active_)
            update_compact_snapshot_crc32(checksum_state_, bytes);
        appended_bytes_ += pending_bytes;
        setp(pending_.data(), pending_.data() + pending_.size());
        return true;
    }

    /// Store-owned byte capability; its lifetime spans this encode and publish operation only.
    ISemanticSnapshotOutput& sink_;
    /// Shared cancellation state for all model rows and emitted bytes.
    SnapshotCodecCancellation& cancellation_;
    /// Hard codec output bound checked before accepting every stream chunk.
    std::size_t maximum_bytes_;
    /// Fixed staging window that bounds codec-owned output memory independently of snapshot size.
    std::array<char, 64U * 1024U> pending_{};
    /// Bytes already accepted by the backing sink, excluding the pending fixed window.
    std::size_t appended_bytes_{};
    /// Unfinalized CRC state for the current top-level table or directory.
    std::uint32_t checksum_state_{0xffffffffU};
    /// Whether emitted bytes currently contribute to one checksummed range.
    bool checksum_active_{};
    /// Sticky serialization failure from the sink, preserved for a typed codec diagnostic.
    std::optional<Error> output_error_;
    /// True after a write exceeds the hard codec cap.
    bool exceeded_limit_{};
};

/// Writes a deterministic JSON object while allowing each large top-level table to be released after emission.
/// The model codec builds at most one table DOM at a time, avoiding a second whole-model JSON tree alongside the
/// semantic model and final output string.
class StreamingJsonObjectWriter final {
public:
    /// Binds one writer to the caller's bounded final-output stream.
    /// @param output Stream backed by the codec's cancellation- and byte-limited string buffer.
    /// @param buffer Destination counter used to measure completed table payload sizes without copying bytes.
    StreamingJsonObjectWriter(std::ostream& output, CancellableSnapshotOutputBuffer& buffer,
                              std::string& destination)
        : output_(output), buffer_(buffer), destination_(destination) {}

    /// Opens the single top-level JSON object owned by this writer.
    /// @return No value; later property writes are appended in their deterministic construction order.
    void begin() {
        output_.put('{');
    }

    /// Streams scalar/header properties currently staged in a small JSON object and releases that object.
    /// @param properties Temporary header or trailing-property map owned by the encoder.
    /// @return No value; all properties are serialized and the source map is cleared before returning.
    void write_properties(Json& properties) {
        if (!properties.is_object())
            throw std::logic_error{"Semantic snapshot JSON header is not an object"};
        for (auto iterator = properties.begin(); iterator != properties.end(); ++iterator)
            write_property(iterator.key(), iterator.value());
        properties.clear();
    }

    /// Starts one top-level array and records its payload boundary for aggregate size telemetry.
    /// @param name Stable schema key for this table; keys are source-controlled ASCII identifiers.
    /// @return No value; exactly one array may be open at a time.
    void begin_array(std::string_view name) {
        if (array_open_)
            throw std::logic_error{"Semantic snapshot table arrays cannot be nested at the top level"};
        begin_property(name);
        output_.put('[');
        array_open_ = true;
        first_array_row_ = true;
        array_payload_start_ = buffer_.bytes_appended();
    }

    /// Serializes one temporary row and drops its JSON representation before the next model row is visited.
    /// @param row Value for one table row; ownership remains with the caller and is released at its scope boundary.
    /// @return No value; row order is preserved exactly as supplied by the immutable model.
    void write_array_row(const Json& row) {
        if (!array_open_)
            throw std::logic_error{"Semantic snapshot array row has no active table"};
        if (!first_array_row_)
            output_.put(',');
        output_ << row;
        first_array_row_ = false;
        if (array_row_count_ != std::numeric_limits<std::uint64_t>::max())
            ++array_row_count_;
    }

    /// Closes one table and updates bounded aggregate counters.
    /// @return No value; table rows have already been serialized in canonical model order.
    void end_array() {
        if (!array_open_)
            throw std::logic_error{"Semantic snapshot table close has no active array"};
        const auto payload_bytes = buffer_.bytes_appended() - array_payload_start_;
        largest_table_payload_bytes_ = std::max(largest_table_payload_bytes_, payload_bytes);
        output_.put(']');
        if (table_count_ != std::numeric_limits<std::uint64_t>::max())
            ++table_count_;
        array_open_ = false;
    }

    /// Writes one non-array property such as the final model statistics object.
    /// @param name Stable schema key for this value; keys are source-controlled ASCII identifiers.
    /// @param value JSON value emitted immediately without retaining another top-level copy.
    /// @return No value; the property is appended to the final destination stream.
    void write_property(std::string_view name, const Json& value) {
        if (array_open_)
            throw std::logic_error{"Semantic snapshot property cannot interrupt an open table"};
        begin_property(name);
        output_ << value;
    }

    /// Closes the top-level object after all arrays and properties have been emitted.
    /// @return No value; no further properties are accepted by this instance.
    void finish() {
        if (array_open_)
            throw std::logic_error{"Semantic snapshot object cannot close with an open table"};
        output_.put('}');
        finished_ = true;
    }

    /// Returns the number of streamed top-level array tables.
    /// @return Aggregate table count suitable for bounded span/log attributes.
    [[nodiscard]] std::uint64_t table_count() const noexcept { return table_count_; }

    /// Returns the total number of streamed model rows across tables.
    /// @return Saturating aggregate row count.
    [[nodiscard]] std::uint64_t array_row_count() const noexcept { return array_row_count_; }

    /// Returns the largest serialized array payload emitted by this model.
    /// @return Largest array payload bytes, excluding its key and delimiters.
    [[nodiscard]] std::size_t largest_table_payload_bytes() const noexcept {
        return largest_table_payload_bytes_;
    }

private:
    /// Emits a trusted schema key and delimiter while preserving deterministic append order.
    /// @param name Source-controlled ASCII JSON key with no quotes or control characters.
    /// @return No value; a comma is emitted after the first property.
    void begin_property(std::string_view name) {
        if (finished_)
            throw std::logic_error{"Semantic snapshot JSON object is already closed"};
        if (!first_property_)
            output_.put(',');
        // All callers use fixed English schema identifiers, so this avoids constructing an escaped key string.
        output_.put('"');
        output_.write(name.data(), static_cast<std::streamsize>(name.size()));
        output_ << "\":";
        first_property_ = false;
    }

    /// Bounded destination stream that owns the only serialized snapshot copy.
    std::ostream& output_;
    /// Output byte counter for per-table payload telemetry.
    CancellableSnapshotOutputBuffer& buffer_;
    /// Final destination kept for the shared generic encoder constructor contract.
    std::string& destination_;
    /// Whether a non-array property has already been written.
    bool first_property_{true};
    /// Whether a top-level array is currently open.
    bool array_open_{};
    /// Whether the currently open array has emitted a row.
    bool first_array_row_{true};
    /// Whether the top-level object has already been closed.
    bool finished_{};
    /// Output byte offset at the opening bracket for the current table.
    std::size_t array_payload_start_{};
    /// Number of top-level semantic tables emitted.
    std::uint64_t table_count_{};
    /// Number of rows emitted across all tables.
    std::uint64_t array_row_count_{};
    /// Largest serialized top-level array payload observed.
    std::size_t largest_table_payload_bytes_{};
};

/// Describes one encoded top-level table without copying its payload into the directory.
struct CompactSnapshotTable final {
    /// Stable schema property identifying the row array.
    std::string name;
    /// Byte offset relative to the CBOR payload start, including the encoded table key.
    std::uint64_t payload_offset{};
    /// Encoded key-plus-array byte length.
    std::uint64_t payload_length{};
    /// CRC-32 over the exact encoded table range.
    std::uint32_t checksum{};
};

/// Fixed bytes and versions that distinguish compact snapshots from the legacy JSON document format.
inline constexpr std::string_view compact_snapshot_magic{"RCPMSNP1"};
/// Fixed marker that begins the checksummed top-level table directory.
inline constexpr std::string_view compact_directory_magic{"RCPTBL02"};
/// Header size reserves payload and directory offsets plus table and directory integrity metadata.
inline constexpr std::size_t compact_snapshot_header_size{48U};
/// Container encoding version; semantic table schema version remains an independent field.
inline constexpr std::uint32_t compact_snapshot_format_version{2U};
/// Current semantic table schema carried by compact binary snapshots.
inline constexpr std::uint32_t compact_snapshot_schema_version{58U};

/// Extends one IEEE CRC-32 state with a contiguous encoded byte range.
/// @param crc Unfinalized checksum state initialized to all one bits.
/// @param bytes Exact encoded bytes in their emitted order.
void update_compact_snapshot_crc32(std::uint32_t& crc, std::string_view bytes) noexcept {
    for (const auto byte : bytes) {
        crc ^= static_cast<std::uint8_t>(byte);
        for (std::uint32_t bit = 0U; bit < 8U; ++bit)
            crc = (crc >> 1U) ^ ((crc & 1U) != 0U ? 0xedb88320U : 0U);
    }
}

/// Returns the deterministic CRC-32 checksum used to detect torn or corrupted table ranges.
/// @param bytes Exact encoded table or directory bytes.
/// @return IEEE CRC-32 value; the content-addressed snapshot store separately authenticates the full artifact.
[[nodiscard]] std::uint32_t compact_snapshot_crc32(std::string_view bytes) noexcept {
    std::uint32_t crc{0xffffffffU};
    update_compact_snapshot_crc32(crc, bytes);
    return ~crc;
}

/// Emits the same model schema as the JSON writer using CBOR arrays, interned short map keys, and a checked directory.
/// The 48-byte header and directory are format-owned; table rows remain source facts and are encoded one at a time.
/// @invariants All section offsets are relative to the payload start, sections never overlap, and every table checksum
///             is computed from the exact bytes emitted for that table. The final content-addressed locator protects
///             the complete container, including the manifest.
template <typename OutputBuffer> class StreamingCompactSnapshotWriter final {
public:
    /// Binds the binary writer to a bounded stream and its final byte buffer.
    /// @param output Stream whose stream buffer enforces cancellation and the codec byte budget.
    /// @param buffer Destination byte counter used for offsets and payload telemetry.
    StreamingCompactSnapshotWriter(std::ostream& output, OutputBuffer& buffer)
        : output_(output), buffer_(buffer) {
        tables_.reserve(32U);
    }

    /// Writes the fixed-width binary header and opens the root CBOR map.
    /// @return No value; top-level properties follow in deterministic codec order.
    void begin() {
        output_.write(compact_snapshot_magic.data(), static_cast<std::streamsize>(compact_snapshot_magic.size()));
        std::array<char, compact_snapshot_header_size - compact_snapshot_magic.size()> reserved{};
        output_.write(reserved.data(), static_cast<std::streamsize>(reserved.size()));
        payload_offset_ = buffer_.bytes_appended();
        output_.put(static_cast<char>(0xbfU)); // Indefinite-length CBOR map.
    }

    /// Streams scalar and nested manifest properties into the root map.
    /// @param properties Small temporary schema object owned by the model encoder.
    /// @return No value; each property is emitted and the source object is cleared before returning.
    void write_properties(Json& properties) {
        if (!properties.is_object())
            throw std::logic_error{"Compact semantic snapshot header is not an object"};
        for (auto iterator = properties.begin(); iterator != properties.end(); ++iterator) {
            write_text(iterator.key());
            write_json_value(iterator.value(), 0U);
        }
        properties.clear();
    }

    /// Opens one named top-level row array and records its beginning offset.
    /// @param name Stable schema key for this table; names are bounded ASCII identifiers.
    /// @return No value; exactly one table may be open at a time.
    void begin_array(std::string_view name) {
        if (array_open_)
            throw std::logic_error{"Compact semantic tables cannot be nested at the root"};
        if (name.empty() || name.size() > std::numeric_limits<std::uint16_t>::max())
            throw std::length_error{"Compact semantic table name exceeds the binary directory limit"};
        array_start_ = buffer_.bytes_appended();
        if (!buffer_.begin_checksum_range())
            throw std::logic_error{"Compact semantic table checksum range is already active"};
        write_text(name);
        output_.put(static_cast<char>(0x9fU)); // Indefinite-length CBOR array.
        active_table_name_.assign(name);
        array_open_ = true;
        first_array_row_ = true;
        table_payload_start_ = buffer_.bytes_appended();
    }

    /// Encodes one temporary table row and releases its JSON representation at the caller's scope boundary.
    /// @param row JSON-shaped row produced from one canonical model record.
    /// @return No value; row order is preserved exactly as supplied by the immutable model.
    void write_array_row(const Json& row) {
        if (!array_open_)
            throw std::logic_error{"Compact semantic row has no active table"};
        write_json_value(row, 0U);
        first_array_row_ = false;
        if (array_row_count_ != std::numeric_limits<std::uint64_t>::max())
            ++array_row_count_;
    }

    /// Closes the current row array and appends its offset, length, and checksum to the directory staging vector.
    /// @return No value; the checksum covers the exact encoded top-level key and array.
    void end_array() {
        if (!array_open_)
            throw std::logic_error{"Compact semantic table close has no active array"};
        output_.put(static_cast<char>(0xffU));
        const auto table_end = buffer_.bytes_appended();
        if (array_start_ > table_end)
            throw std::logic_error{"Compact semantic table range escaped the encoded payload"};
        const auto table_checksum = buffer_.finish_checksum_range();
        if (!table_checksum)
            throw std::logic_error{"Compact semantic table checksum range was not active"};
        const auto relative_offset = array_start_ - payload_offset_;
        tables_.push_back(CompactSnapshotTable{std::move(active_table_name_), relative_offset,
                                               table_end - array_start_, *table_checksum});
        const auto payload_bytes = table_end - table_payload_start_;
        largest_table_payload_bytes_ = std::max(largest_table_payload_bytes_, payload_bytes);
        if (table_count_ != std::numeric_limits<std::uint64_t>::max())
            ++table_count_;
        array_open_ = false;
    }

    /// Writes one named non-array value such as final model statistics.
    /// @param name Stable schema key owned by the model encoder.
    /// @param value Small JSON value encoded immediately as CBOR.
    /// @return No value; no complete root map is retained.
    void write_property(std::string_view name, const Json& value) {
        if (array_open_)
            throw std::logic_error{"Compact semantic property cannot interrupt an open table"};
        write_text(name);
        write_json_value(value, 0U);
    }

    /// Closes the root map, writes the table directory, and patches checked offsets into the fixed header.
    /// @return No value; `finish` may be called once after the final model table.
    void finish() {
        if (array_open_)
            throw std::logic_error{"Compact semantic root cannot close with an open table"};
        output_.put(static_cast<char>(0xffU));
        const auto directory_offset = buffer_.bytes_appended();
        if (!buffer_.begin_checksum_range())
            throw std::logic_error{"Compact semantic directory checksum range is already active"};
        output_.write(compact_directory_magic.data(),
                      static_cast<std::streamsize>(compact_directory_magic.size()));
        write_little_endian<std::uint32_t>(static_cast<std::uint32_t>(tables_.size()));
        write_little_endian<std::uint32_t>(static_cast<std::uint32_t>(compact_key_names_.size()));
        for (const auto& key_name : compact_key_names_) {
            if (key_name.size() > std::numeric_limits<std::uint16_t>::max())
                throw std::length_error{"Compact semantic key name exceeds the binary directory limit"};
            write_little_endian<std::uint16_t>(static_cast<std::uint16_t>(key_name.size()));
            output_.write(key_name.data(), static_cast<std::streamsize>(key_name.size()));
        }
        for (const auto& table : tables_) {
            write_little_endian<std::uint16_t>(static_cast<std::uint16_t>(table.name.size()));
            write_little_endian<std::uint16_t>(0U);
            output_.write(table.name.data(), static_cast<std::streamsize>(table.name.size()));
            write_little_endian<std::uint64_t>(table.payload_offset);
            write_little_endian<std::uint64_t>(table.payload_length);
            write_little_endian<std::uint32_t>(table.checksum);
            write_little_endian<std::uint32_t>(0U);
        }
        const auto directory_checksum = buffer_.finish_checksum_range();
        if (!directory_checksum)
            throw std::logic_error{"Compact semantic directory checksum range was not active"};
        patch_little_endian(8U, compact_snapshot_format_version);
        patch_little_endian(12U, compact_snapshot_schema_version);
        patch_little_endian(16U, static_cast<std::uint64_t>(payload_offset_));
        patch_little_endian(24U, static_cast<std::uint64_t>(directory_offset - payload_offset_));
        patch_little_endian(32U, static_cast<std::uint64_t>(directory_offset));
        patch_little_endian(40U, static_cast<std::uint32_t>(tables_.size()));
        patch_little_endian(44U, *directory_checksum);
        finished_ = true;
    }

    /// Returns how many top-level tables were emitted.
    /// @return Bounded table count for telemetry.
    [[nodiscard]] std::uint64_t table_count() const noexcept { return table_count_; }

    /// Returns how many rows were emitted across all tables.
    /// @return Saturating row count for telemetry.
    [[nodiscard]] std::uint64_t array_row_count() const noexcept { return array_row_count_; }

    /// Returns the largest encoded table payload, excluding its key and array delimiter.
    /// @return Largest table payload byte count.
    [[nodiscard]] std::size_t largest_table_payload_bytes() const noexcept {
        return largest_table_payload_bytes_;
    }

    /// Reports how many repeated object-property names were replaced by short per-generation tokens.
    /// @return Bounded schema-key dictionary entries emitted in the checksummed directory.
    [[nodiscard]] std::size_t compact_key_dictionary_entries() const noexcept { return compact_key_names_.size(); }

private:
    /// Emits one CBOR major-type argument using the shortest integer width.
    /// @param major Major type in the range 0 through 7.
    /// @param argument Unsigned value or payload length.
    /// @return No value; the argument is written in CBOR network byte order.
    void write_argument(std::uint8_t major, std::uint64_t argument) {
        const auto prefix = static_cast<std::uint8_t>(major << 5U);
        if (argument < 24U) {
            output_.put(static_cast<char>(prefix | static_cast<std::uint8_t>(argument)));
        } else if (argument <= 0xffU) {
            output_.put(static_cast<char>(prefix | 24U));
            output_.put(static_cast<char>(argument));
        } else if (argument <= 0xffffU) {
            output_.put(static_cast<char>(prefix | 25U));
            for (int shift = 8; shift >= 0; shift -= 8)
                output_.put(static_cast<char>(argument >> shift));
        } else if (argument <= 0xffffffffU) {
            output_.put(static_cast<char>(prefix | 26U));
            for (int shift = 24; shift >= 0; shift -= 8)
                output_.put(static_cast<char>(argument >> shift));
        } else {
            output_.put(static_cast<char>(prefix | 27U));
            for (int shift = 56; shift >= 0; shift -= 8)
                output_.put(static_cast<char>(argument >> shift));
        }
    }

    /// Validates and emits one UTF-8 CBOR text value without creating a second string copy.
    /// @param value UTF-8 key or semantic string value.
    /// @return No value; malformed text rejects the snapshot instead of producing a nonportable artifact.
    void write_text(std::string_view value) {
        if (!valid_utf8(value))
            throw std::domain_error{"Compact semantic snapshot contains invalid UTF-8 text"};
        write_argument(3U, static_cast<std::uint64_t>(value.size()));
        output_.write(value.data(), static_cast<std::streamsize>(value.size()));
    }

    /// Writes one schema map key through a deterministic short token and records its spelling once.
    /// @param key Original JSON object key from a typed semantic table row.
    /// @return No value; the directory later carries the key spelling needed for decoder reconstruction.
    void write_compact_map_key(std::string_view key) {
        constexpr std::size_t maximum_key_dictionary_entries{4096U};
        constexpr std::size_t maximum_key_name_bytes{256U};
        constexpr std::size_t maximum_key_dictionary_bytes{1024U * 1024U};
        if (key.empty() || key.size() > maximum_key_name_bytes || !valid_utf8(key))
            throw std::domain_error{"Compact semantic snapshot contains an invalid map key"};
        const auto found = compact_key_ids_.find(key);
        std::uint32_t id{};
        if (found != compact_key_ids_.end()) {
            id = found->second;
        } else {
            if (compact_key_names_.size() >= maximum_key_dictionary_entries ||
                compact_key_names_.size() >= std::numeric_limits<std::uint32_t>::max() ||
                key.size() > maximum_key_dictionary_bytes - key_dictionary_payload_bytes_)
                throw std::length_error{"Compact semantic key dictionary exceeds its bounded schema limit"};
            id = static_cast<std::uint32_t>(compact_key_names_.size());
            compact_key_names_.emplace_back(key);
            compact_key_ids_.emplace(compact_key_names_.back(), id);
            key_dictionary_payload_bytes_ += key.size();
        }

        // The @ prefix is reserved for dictionary tokens; original object names stay in the directory.
        std::array<char, 12U> token{};
        std::size_t cursor = token.size();
        do {
            token[--cursor] = static_cast<char>('0' + id % 10U);
            id /= 10U;
        } while (id != 0U);
        token[--cursor] = '@';
        write_text(std::string_view{token.data() + cursor, token.size() - cursor});
    }

    /// Emits one JSON-shaped CBOR value while bounding recursive container depth.
    /// @param value Value produced by one table row or small manifest object.
    /// @param depth Current nested container depth from the top-level row.
    /// @return No value; unsupported or excessive values fail before a snapshot is returned.
    void write_json_value(const Json& value, std::size_t depth) {
        if (depth > maximum_nested_value_depth)
            throw std::length_error{"Compact semantic value exceeds the nested-value depth limit"};
        if (value.is_null()) {
            output_.put(static_cast<char>(0xf6U));
        } else if (value.is_boolean()) {
            output_.put(static_cast<char>(value.get<bool>() ? 0xf5U : 0xf4U));
        } else if (value.is_number_unsigned()) {
            write_argument(0U, value.get<std::uint64_t>());
        } else if (value.is_number_integer()) {
            const auto integer = value.get<std::int64_t>();
            if (integer >= 0)
                write_argument(0U, static_cast<std::uint64_t>(integer));
            else
                write_argument(1U, static_cast<std::uint64_t>(-(integer + 1)));
        } else if (value.is_number_float()) {
            const auto number = value.get<double>();
            if (!std::isfinite(number))
                throw std::domain_error{"Compact semantic snapshot cannot encode a non-finite number"};
            output_.put(static_cast<char>(0xfbU));
            const auto bits = std::bit_cast<std::uint64_t>(number);
            for (int shift = 56; shift >= 0; shift -= 8)
                output_.put(static_cast<char>(bits >> shift));
        } else if (value.is_string()) {
            write_text(value.get_ref<const std::string&>());
        } else if (value.is_array()) {
            write_argument(4U, static_cast<std::uint64_t>(value.size()));
            for (const auto& child : value)
                write_json_value(child, depth + 1U);
        } else if (value.is_object()) {
            write_argument(5U, static_cast<std::uint64_t>(value.size()));
            for (auto iterator = value.begin(); iterator != value.end(); ++iterator) {
                if (array_open_)
                    write_compact_map_key(iterator.key());
                else
                    write_text(iterator.key());
                write_json_value(iterator.value(), depth + 1U);
            }
        } else {
            throw std::domain_error{"Compact semantic snapshot contains an unsupported JSON value"};
        }
    }

    /// Writes a little-endian scalar into the output directory.
    /// @tparam Integer Unsigned fixed-width integer type.
    /// @param value Scalar value to emit.
    /// @return No value; bytes are independent of host endianness.
    template <std::unsigned_integral Integer>
    void write_little_endian(Integer value) {
        for (std::size_t index = 0U; index < sizeof(Integer); ++index)
            output_.put(static_cast<char>(value >> (index * 8U)));
    }

    /// Patches one little-endian fixed-width header field after the table directory is complete.
    /// @tparam Integer Unsigned fixed-width integer type.
    /// @param offset Header byte offset of the field.
    /// @param value Final field value.
    /// @return No value; only the reserved fixed header region is mutated.
    template <std::unsigned_integral Integer>
    void patch_little_endian(std::size_t offset, Integer value) {
        if (finished_ || offset > compact_snapshot_header_size || sizeof(Integer) > compact_snapshot_header_size - offset)
            throw std::logic_error{"Compact snapshot header patch is outside its reserved region"};
        std::array<char, sizeof(Integer)> bytes{};
        for (std::size_t index = 0U; index < sizeof(Integer); ++index)
            bytes[index] = static_cast<char>(value >> (index * 8U));
        if (!buffer_.patch(offset, std::string_view{bytes.data(), bytes.size()}))
            throw std::ios_base::failure{"Compact snapshot header patch failed"};
    }

    /// Returns whether all code points in one text string are valid Unicode scalar encodings.
    /// @param value Candidate UTF-8 byte sequence.
    /// @return True for valid shortest-form UTF-8 excluding surrogate and out-of-range code points.
    [[nodiscard]] static bool valid_utf8(std::string_view value) noexcept {
        std::size_t index{};
        while (index < value.size()) {
            const auto lead = static_cast<std::uint8_t>(value[index]);
            if (lead <= 0x7fU) {
                ++index;
                continue;
            }
            std::size_t continuation_count{};
            std::uint8_t second_min{0x80U};
            std::uint8_t second_max{0xbfU};
            if (lead >= 0xc2U && lead <= 0xdfU) {
                continuation_count = 1U;
            } else if (lead >= 0xe0U && lead <= 0xefU) {
                continuation_count = 2U;
                if (lead == 0xe0U)
                    second_min = 0xa0U;
                else if (lead == 0xedU)
                    second_max = 0x9fU;
            } else if (lead >= 0xf0U && lead <= 0xf4U) {
                continuation_count = 3U;
                if (lead == 0xf0U)
                    second_min = 0x90U;
                else if (lead == 0xf4U)
                    second_max = 0x8fU;
            } else {
                return false;
            }
            if (continuation_count > value.size() - index - 1U)
                return false;
            const auto second = static_cast<std::uint8_t>(value[index + 1U]);
            if (second < second_min || second > second_max)
                return false;
            for (std::size_t offset = 2U; offset <= continuation_count; ++offset) {
                const auto continuation = static_cast<std::uint8_t>(value[index + offset]);
                if (continuation < 0x80U || continuation > 0xbfU)
                    return false;
            }
            index += continuation_count + 1U;
        }
        return true;
    }

    static constexpr std::size_t maximum_nested_value_depth{512U};

    /// Output stream that applies the same cancellation and hard-size checks as JSON encoding.
    std::ostream& output_;
    /// Counter and bound owner for every emitted artifact byte.
    OutputBuffer& buffer_;
    /// Payload base byte offset reserved by the binary header.
    std::size_t payload_offset_{};
    /// Start byte of the table key and its row array.
    std::size_t array_start_{};
    /// Start byte of the row payload after the table key and array marker.
    std::size_t table_payload_start_{};
    /// Name held until its exact table byte range is checksummed.
    std::string active_table_name_;
    /// Directory rows accumulated for the bounded, known set of top-level tables.
    std::vector<CompactSnapshotTable> tables_;
    /// Unique typed-row property names retained once instead of repeated in each CBOR map.
    std::vector<std::string> compact_key_names_;
    /// Deterministic name-to-token lookup bounded by schema vocabulary rather than corpus size.
    std::map<std::string, std::uint32_t, std::less<>> compact_key_ids_;
    /// UTF-8 key bytes held for the directory, capped independently of the serialized model size.
    std::size_t key_dictionary_payload_bytes_{};
    /// Whether a top-level table array is currently open.
    bool array_open_{};
    /// Whether the current table has emitted any rows.
    bool first_array_row_{true};
    /// Whether the fixed map and directory have been completed.
    bool finished_{};
    /// Number of completed top-level tables.
    std::uint64_t table_count_{};
    /// Number of table rows emitted across the model.
    std::uint64_t array_row_count_{};
    /// Largest row-array payload byte count for telemetry.
    std::size_t largest_table_payload_bytes_{};
};

/// Iterates a bounded sequence of zero-based table indexes through the same shared row-polling cadence.
/// @param count Number of valid zero-based indexes in the table.
/// @param cancellation Operation-scoped cancellation state that observes index rows.
/// @return Lazy index view covering `[0, count)` and polling before iteration and every bounded row interval.
[[nodiscard]] auto cancellable_indexes(std::size_t count, SnapshotCodecCancellation& cancellation) {
    return cancellation.poll_rows(std::views::iota(std::size_t{0U}, count));
}

/// Checks the bounded textual envelope used for machine-data content digests.
/// @param value Persisted digest identifier copied from a read fact.
/// @return True only for the current version prefix and a full lowercase SHA-256 hex payload.
[[nodiscard]] bool valid_machine_data_content_id(std::string_view value) {
    constexpr std::string_view prefix{"psm-image-read-sha256-v1-"};
    if (!value.starts_with(prefix) || value.size() != prefix.size() + 64U)
        return false;
    const auto digest = value.substr(prefix.size());
    return std::ranges::all_of(digest, [](char character) {
        return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f');
    });
}

/// Verifies a versioned identity digest against its retained canonical preimage.
/// @param value Persisted digest string including its versioned type prefix.
/// @param prefix Identity category/version prefix expected by the table.
/// @param canonical_material Exact length-framed preimage retained for collision verification.
/// @return True only when the digest suffix exactly matches the stable project SHA-256 implementation.
[[nodiscard]] bool valid_identity_digest(std::string_view value, std::string_view prefix,
                                         std::string_view canonical_material) {
    if (!value.starts_with(prefix) || value.size() != prefix.size() + 64U)
        return false;
    const auto digest = value.substr(prefix.size());
    return std::ranges::all_of(digest, [](char character) {
               return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f');
           }) && recode::core::sha256_digest_hex(canonical_material) == digest;
}

/// Decodes an already canonical identity's SHA-256 suffix into a fixed-width collision-sort key.
/// @param value Versioned identity label whose digest suffix has already passed canonical validation.
/// @param prefix Expected stable identity category prefix.
/// @param digest Output storage for the 32 digest bytes.
/// @return True when the suffix is exactly 64 hexadecimal digits and was decoded successfully.
[[nodiscard]] bool decode_identity_digest(std::string_view value, std::string_view prefix,
                                          std::array<std::uint8_t, 32U>& digest) noexcept {
    if (!value.starts_with(prefix) || value.size() != prefix.size() + digest.size() * 2U)
        return false;
    const auto nibble = [](const char character) noexcept -> std::optional<std::uint8_t> {
        if (character >= '0' && character <= '9')
            return static_cast<std::uint8_t>(character - '0');
        if (character >= 'a' && character <= 'f')
            return static_cast<std::uint8_t>(character - 'a' + 10);
        return std::nullopt;
    };
    const auto suffix = value.substr(prefix.size());
    for (std::size_t index = 0U; index < digest.size(); ++index) {
        const auto high = nibble(suffix[index * 2U]);
        const auto low = nibble(suffix[index * 2U + 1U]);
        if (!high || !low)
            return false;
        digest[index] = static_cast<std::uint8_t>((*high << 4U) | *low);
    }
    return true;
}

/// Checks a versioned digest label whose raw source bytes are intentionally not retained in the semantic snapshot.
/// @param value Persisted digest string including its source-body version prefix.
/// @param prefix Identity category and version expected for this source-body record.
/// @return True only for a full lowercase SHA-256 suffix; byte-level provenance is verified at graph ingestion.
[[nodiscard]] bool valid_digest_label(std::string_view value, std::string_view prefix) {
    if (!value.starts_with(prefix) || value.size() != prefix.size() + 64U)
        return false;
    return std::ranges::all_of(value.substr(prefix.size()), [](char character) {
        return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f');
    });
}

/// Appends one byte-length-framed identity component using the service's canonical encoding.
/// @param destination Canonical identity material under construction.
/// @param value Exact UTF-8 component bytes.
/// @return No value; the byte length prevents concatenation ambiguity.
void append_identity_component(std::string& destination, std::string_view value) {
    destination.append(std::to_string(value.size()));
    destination.push_back(':');
    destination.append(value);
}

/// Appends one invariant decimal integer using the service's canonical identity framing.
/// @param destination Canonical identity material under construction.
/// @param value Unsigned identity fact to encode.
/// @return No value; the decimal representation is length-framed through append_identity_component.
void append_identity_integer(std::string& destination, std::uint64_t value) {
    append_identity_component(destination, std::to_string(value));
}

/// Rebuilds the exact source identity material expected for one persisted function manifest.
/// @param function Function key and provider mapping facts retained by the snapshot.
/// @param source_manifest Canonical image mappings that determine whether this function uses an RVA anchor.
/// @return Exact v1 absolute or v2 module-relative function-anchor preimage.
[[nodiscard]] std::string expected_function_anchor_material(const SemanticFunctionManifest& function, const SemanticProgramSourceManifest& source_manifest) {
    const auto* module = semantic_module_for_address(source_manifest, function.function.entry);
    if (!module) {
        std::string canonical{"recode.class_recovery.function_anchor.v1"};
        append_identity_component(canonical, function.function.entity.value());
        append_identity_component(canonical, function.function.entry.space.name());
        append_identity_integer(canonical, function.function.entry.offset);
        return canonical;
    }
    std::string canonical{"recode.class_recovery.function_anchor.v2"};
    append_identity_integer(canonical, source_manifest.target_architecture_identity.has_value() ? 1U : 0U);
    if (source_manifest.target_architecture_identity)
        append_identity_component(canonical, *source_manifest.target_architecture_identity);
    append_identity_component(canonical, module->module_identity);
    append_identity_component(canonical, module->image_content_id);
    append_identity_component(canonical, function.function.entry.space.name());
    append_identity_integer(canonical, function.function.entry.offset - module->load_base.offset);
    append_identity_component(canonical, function.function.entity.value());
    return canonical;
}

/// Encodes a function key as address-space-qualified bytes rather than display text.
/// @param key Stable project function key retained in the model manifest.
/// @return JSON object with entity, entry-space name, and entry offset.
[[nodiscard]] Json encode_function_key(const recode::core::FunctionKey& key) {
    return Json{{"entity", key.entity.value()}, {"space", key.entry.space.name()}, {"entry", key.entry.offset}};
}

/// Encodes one physical byte range using its address-space identity and exact width.
/// @param storage Machine storage fact captured by the source graph profile.
/// @return JSON object preserving the full byte-addressed range.
[[nodiscard]] Json encode_storage(const recode::core::StorageLocation& storage) {
    return Json{{"space", storage.space.name()}, {"offset", storage.offset}, {"size", storage.size}};
}

/// Decodes a checked physical byte range from one function profile.
/// @param row Storage JSON object with a space name, offset, and byte width.
/// @return Valid nonempty storage, or invalid_argument for malformed or overflowing ranges.
[[nodiscard]] Result<recode::core::StorageLocation> decode_storage(const Json& row) {
    const auto space = row.at("space").get<std::string>();
    const auto offset = row.at("offset").get<std::uint64_t>();
    const auto size = row.at("size").get<std::uint64_t>();
    if (space.empty() || size == 0U || size > std::numeric_limits<std::uint32_t>::max() ||
        size > std::numeric_limits<std::uint64_t>::max() - offset)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Function machine profile contains an invalid storage range"));
    return recode::core::StorageLocation{space, offset, static_cast<std::uint32_t>(size)};
}

/// Encodes a resolved ABI profile as inspectable logical slots and physical storage ranges.
/// @param profile Convention facts retained from the immutable Global DFG graph.
/// @return JSON object containing every argument/return alternative and stack rule.
[[nodiscard]] Json encode_abi_profile(const recode::core::AbiCallingConventionProfile& profile) {
    const auto encode_slots = [](std::span<const recode::core::AbiRegisterSlot> slots) {
        Json encoded = Json::array();
        for (const auto& slot : slots)
            encoded.push_back(Json{{"ordinal", slot.ordinal}, {"value_class", std::to_underlying(slot.value_class)},
                                   {"storage", encode_storage(slot.storage)}});
        return encoded;
    };
    Json preserved = Json::array();
    for (const auto& storage : profile.callee_preserved_registers)
        preserved.push_back(encode_storage(storage));
    return Json{{"id", profile.id}, {"compiler_spec_id", profile.compiler_spec_id},
                {"argument_register_slots", encode_slots(profile.argument_register_slots)},
                {"return_register_slots", encode_slots(profile.return_register_slots)},
                {"callee_preserved_registers", std::move(preserved)},
                {"shadow_space_bytes", profile.shadow_space_bytes},
                {"first_stack_argument_offset_from_entry_sp", profile.first_stack_argument_offset_from_entry_sp},
                {"stack_argument_alignment", profile.stack_argument_alignment},
                {"variadic_float_register_mirror", profile.variadic_float_register_mirror}};
}

/// Decodes and validates all resolved ABI slot alternatives retained by a function manifest.
/// @param row ABI profile JSON object from a schema-v18 function row.
/// @return Valid resolved convention facts, or invalid_argument for an unknown slot class or malformed profile.
[[nodiscard]] Result<recode::core::AbiCallingConventionProfile> decode_abi_profile(const Json& row) {
    recode::core::AbiCallingConventionProfile profile;
    profile.id = row.at("id").get<std::string>();
    profile.compiler_spec_id = row.at("compiler_spec_id").get<std::string>();
    const auto decode_slots = [](const Json& encoded,
                                 std::vector<recode::core::AbiRegisterSlot>& destination) -> Result<void> {
        if (!encoded.is_array() || encoded.size() > recode::core::maximum_abi_register_slots)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Function ABI profile exceeds the slot limit"));
        for (const auto& slot_row : encoded) {
            const auto value_class = slot_row.at("value_class").get<std::uint64_t>();
            if (value_class > std::to_underlying(recode::core::AbiValueClass::vector))
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Function ABI profile contains an unknown value class"));
            auto storage = decode_storage(slot_row.at("storage"));
            if (!storage)
                return std::unexpected(storage.error());
            destination.push_back(recode::core::AbiRegisterSlot{slot_row.at("ordinal").get<std::uint32_t>(),
                                                                static_cast<recode::core::AbiValueClass>(value_class), std::move(*storage)});
        }
        return {};
    };
    if (auto decoded = decode_slots(row.at("argument_register_slots"), profile.argument_register_slots); !decoded)
        return std::unexpected(decoded.error());
    if (auto decoded = decode_slots(row.at("return_register_slots"), profile.return_register_slots); !decoded)
        return std::unexpected(decoded.error());
    const auto& preserved = row.at("callee_preserved_registers");
    if (!preserved.is_array() || preserved.size() > recode::core::maximum_abi_register_slots)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Function ABI profile exceeds the preserved-register limit"));
    for (const auto& encoded : preserved) {
        auto storage = decode_storage(encoded);
        if (!storage)
            return std::unexpected(storage.error());
        profile.callee_preserved_registers.push_back(std::move(*storage));
    }
    profile.shadow_space_bytes = row.at("shadow_space_bytes").get<std::uint32_t>();
    profile.first_stack_argument_offset_from_entry_sp =
        row.at("first_stack_argument_offset_from_entry_sp").get<std::uint32_t>();
    profile.stack_argument_alignment = row.at("stack_argument_alignment").get<std::uint32_t>();
    profile.variadic_float_register_mirror = row.at("variadic_float_register_mirror").get<bool>();
    if (auto valid = recode::core::validate_abi_calling_convention_profile(profile); !valid)
        return std::unexpected(valid.error());
    return profile;
}

/// Encodes the caller/callee machine-state rules required to interpret effects across function boundaries.
/// @param profile Captured call-preservation and register-composition facts.
/// @return JSON object with explicit stack, preserved/volatile, and narrow-register-write rules.
[[nodiscard]] Json encode_effect_profile(const GlobalDfgMachineEffectProfile& profile) {
    Json preserved = Json::array();
    Json volatile_storage = Json::array();
    Json write_rules = Json::array();
    for (const auto& storage : profile.preserved_storage)
        preserved.push_back(encode_storage(storage));
    for (const auto& storage : profile.volatile_storage)
        volatile_storage.push_back(encode_storage(storage));
    for (const auto& rule : profile.register_write_rules)
        write_rules.push_back(Json{{"written_storage", encode_storage(rule.written_storage)},
                                   {"full_storage", encode_storage(rule.full_storage)},
                                   {"mode", std::to_underlying(rule.mode)}});
    return Json{
        {"id", profile.id},
                {"return_address_size", profile.return_address_size ? Json(*profile.return_address_size) : Json(nullptr)},
                {"stack_pointer", profile.stack_pointer ? encode_storage(*profile.stack_pointer) : Json(nullptr)},
                {"preserved_storage", std::move(preserved)}, {"volatile_storage", std::move(volatile_storage)},
                {"register_write_rules", std::move(write_rules)},
                {"convention_is_established", profile.convention_is_established}};
}

/// Decodes a machine-effect profile while rejecting malformed storage and unsupported register-write semantics.
/// @param row Effect profile JSON object from a schema-v18 function row.
/// @return Typed machine-state rules, or invalid_argument for invalid bounds, ranges, or enum values.
[[nodiscard]] Result<GlobalDfgMachineEffectProfile> decode_effect_profile(const Json& row) {
    GlobalDfgMachineEffectProfile profile;
    profile.id = row.at("id").get<std::string>();
    if (profile.id.empty() || profile.id.size() > 256U)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Function effect profile has an invalid identity"));
    if (!row.at("return_address_size").is_null()) {
        const auto size = row.at("return_address_size").get<std::uint32_t>();
        if (size == 0U)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Function effect profile has a zero return-address width"));
        profile.return_address_size = size;
    }
    if (!row.at("stack_pointer").is_null()) {
        auto storage = decode_storage(row.at("stack_pointer"));
        if (!storage)
            return std::unexpected(storage.error());
        profile.stack_pointer = std::move(*storage);
    }
    const auto decode_storage_list = [&](std::string_view key, std::vector<recode::core::StorageLocation>& target) {
        const auto& encoded = row.at(key);
        if (!encoded.is_array() || encoded.size() > 4096U)
            return false;
        for (const auto& item : encoded) {
            auto storage = decode_storage(item);
            if (!storage)
                return false;
            target.push_back(std::move(*storage));
        }
        return true;
    };
    if (!decode_storage_list("preserved_storage", profile.preserved_storage) ||
        !decode_storage_list("volatile_storage", profile.volatile_storage))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Function effect profile contains invalid or excessive storage ranges"));
    const auto& encoded_rules = row.at("register_write_rules");
    if (!encoded_rules.is_array() || encoded_rules.size() > 4096U)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Function effect profile exceeds the register-write-rule limit"));
    for (const auto& item : encoded_rules) {
        const auto mode = item.at("mode").get<std::uint64_t>();
        if (mode > std::to_underlying(GlobalDfgRegisterWriteMode::zero_extend_high_bits))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Function effect profile contains an unknown write mode"));
        auto written = decode_storage(item.at("written_storage"));
        auto full = decode_storage(item.at("full_storage"));
        if (!written || !full)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Function effect profile contains an invalid register-write range"));
        profile.register_write_rules.push_back(GlobalDfgRegisterWriteRule{
            std::move(*written), std::move(*full), static_cast<GlobalDfgRegisterWriteMode>(mode)});
    }
    profile.convention_is_established = row.at("convention_is_established").get<bool>();
    return profile;
}

/// Encodes the deterministic policy controls that governed one semantic-model build.
/// @param policy Value-only policy snapshot; ephemeral callbacks and revision preconditions are never serialized.
/// @return JSON object whose digest can be recomputed to detect edited or truncated policy facts.
[[nodiscard]] Json encode_build_policy_manifest(const SemanticBuildPolicyManifest& policy) {
    Json encoded{{"policy_id", policy.policy_id},
                {"maximum_functions", policy.maximum_functions},
                {"maximum_occurrences", policy.maximum_occurrences},
                {"maximum_field_observations", policy.maximum_field_observations},
                {"maximum_value_flow_queries", policy.maximum_value_flow_queries},
                {"maximum_work_items", policy.maximum_work_items},
                {"maximum_static_dispatch_feedback_rounds", policy.maximum_static_dispatch_feedback_rounds},
                {"maximum_pointer_depth", policy.maximum_pointer_depth},
                {"maximum_pointer_transfer_depth", policy.maximum_pointer_transfer_depth},
                {"maximum_address_expression_depth", policy.maximum_address_expression_depth},
                {"query_maximum_visited_states", policy.query_maximum_visited_states},
                {"query_maximum_call_depth", policy.query_maximum_call_depth},
                {"query_maximum_materialized_call_chain_depth",
                 policy.query_maximum_materialized_call_chain_depth},
                {"query_maximum_alias_candidates", policy.query_maximum_alias_candidates},
                {"query_maximum_pointer_dereference_depth", policy.query_maximum_pointer_dereference_depth},
                {"query_include_unknown_remainders", policy.query_include_unknown_remainders},
                {"query_exit_policy", std::to_underlying(policy.query_exit_policy)},
                {"query_return_resolution_mode", std::to_underlying(policy.query_return_resolution_mode)},
                {"allow_partial_results", policy.allow_partial_results}};
    if (policy.maximum_estimated_graph_projection_bytes != 0U)
        encoded["maximum_estimated_graph_projection_bytes"] =
            policy.maximum_estimated_graph_projection_bytes;
    return encoded;
}

/// Decodes one deterministic build-policy snapshot while rejecting unknown proof and return modes.
/// @param row JSON object containing deterministic build-policy controls; old schema rows omit the projection cap.
/// @return Typed policy manifest, or invalid_argument when an enum value or field type is unsupported.
[[nodiscard]] Result<SemanticBuildPolicyManifest> decode_build_policy_manifest(const Json& row) {
    const auto exit_policy = row.at("query_exit_policy").get<std::uint8_t>();
    const auto return_mode = row.at("query_return_resolution_mode").get<std::uint8_t>();
    if (exit_policy > std::to_underlying(GlobalDfgExitPolicy::all_reachable_paths_including_divergence) ||
        return_mode > std::to_underlying(GlobalDfgReturnResolutionMode::recursive_reference))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic build-policy manifest contains an unknown query mode"));
    SemanticBuildPolicyManifest policy;
    policy.policy_id = row.at("policy_id").get<std::string>();
    policy.maximum_functions = row.at("maximum_functions").get<std::uint64_t>();
    policy.maximum_occurrences = row.at("maximum_occurrences").get<std::uint64_t>();
    if (row.contains("maximum_estimated_graph_projection_bytes"))
        policy.maximum_estimated_graph_projection_bytes =
            row.at("maximum_estimated_graph_projection_bytes").get<std::uint64_t>();
    policy.maximum_field_observations = row.at("maximum_field_observations").get<std::uint64_t>();
    policy.maximum_value_flow_queries = row.at("maximum_value_flow_queries").get<std::uint64_t>();
    policy.maximum_work_items = row.at("maximum_work_items").get<std::uint64_t>();
    policy.maximum_static_dispatch_feedback_rounds =
        row.at("maximum_static_dispatch_feedback_rounds").get<std::uint32_t>();
    policy.maximum_pointer_depth = row.at("maximum_pointer_depth").get<std::uint32_t>();
    policy.maximum_pointer_transfer_depth = row.at("maximum_pointer_transfer_depth").get<std::uint32_t>();
    policy.maximum_address_expression_depth = row.at("maximum_address_expression_depth").get<std::uint32_t>();
    policy.query_maximum_visited_states = row.at("query_maximum_visited_states").get<std::uint64_t>();
    policy.query_maximum_call_depth = row.at("query_maximum_call_depth").get<std::uint64_t>();
    policy.query_maximum_materialized_call_chain_depth =
        row.at("query_maximum_materialized_call_chain_depth").get<std::uint64_t>();
    policy.query_maximum_alias_candidates = row.at("query_maximum_alias_candidates").get<std::uint64_t>();
    policy.query_maximum_pointer_dereference_depth =
        row.at("query_maximum_pointer_dereference_depth").get<std::uint64_t>();
    policy.query_include_unknown_remainders = row.at("query_include_unknown_remainders").get<bool>();
    policy.query_exit_policy = static_cast<GlobalDfgExitPolicy>(exit_policy);
    policy.query_return_resolution_mode = static_cast<GlobalDfgReturnResolutionMode>(return_mode);
    policy.allow_partial_results = row.at("allow_partial_results").get<bool>();
    return policy;
}

/// Encodes one nullable bit interval using explicit half-open coordinates.
/// @param range Optional logical range stored on a packed observation.
/// @return Null when the observation is byte-based, otherwise a begin/end object.
[[nodiscard]] Json encode_bit_range(const std::optional<SemanticBitRange>& range) {
    if (!range)
        return nullptr;
    return Json{{"begin", range->begin_bit}, {"end", range->end_bit}};
}

/// Encodes ordered value-to-memory segments used when one packed field is physically scattered.
/// @tparam MappingRange Any immutable range of canonical value-to-memory mappings, including lazy page-backed views.
/// @param mappings Canonically value-ordered mappings retained by a semantic field or layout slot.
/// @return JSON array with both coordinate ranges for every exact segment.
template <std::ranges::input_range MappingRange>
[[nodiscard]] Json encode_bit_mappings(const MappingRange& mappings) {
    Json encoded = Json::array();
    for (const auto& mapping : mappings)
        encoded.push_back(Json{{"value_bits", encode_bit_range(mapping.value_bits)},
                               {"memory_bits", encode_bit_range(mapping.memory_bits)}});
    return encoded;
}

/// Encodes exact reaching-STORE value bits as mappings into one later memory-access container.
/// @param mappings Canonically source-ordered bit transfers retained on a memory-state alternative.
/// @return JSON array that keeps STORE-value and address-container coordinates distinct.
[[nodiscard]] Json encode_memory_bit_mappings(const std::vector<SemanticMemoryValueBitMapping>& mappings) {
    Json encoded = Json::array();
    for (const auto& mapping : mappings)
        encoded.push_back(Json{{"source_value_bits", encode_bit_range(mapping.source_value_bits)},
                               {"memory_bits", encode_bit_range(mapping.memory_bits)}});
    return encoded;
}

/// Decodes exact STORE-value-to-memory intervals while allowing identity mappings as explicit evidence.
/// @param encoded JSON array from a schema-v35-or-newer memory-state alternative.
/// @return Ordered bit-coordinate pairs; access-width validation is performed with the owning state fact.
/// @errors Returns invalid_argument when an interval is empty or source and memory widths differ.
[[nodiscard]] Result<std::vector<SemanticMemoryValueBitMapping>> decode_memory_bit_mappings(const Json& encoded) {
    if (!encoded.is_array())
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Semantic memory source-bit mappings are not an array"));
    std::vector<SemanticMemoryValueBitMapping> mappings;
    mappings.reserve(encoded.size());
    for (const auto& row : encoded) {
        const auto source_begin = row.at("source_value_bits").at("begin").get<std::uint32_t>();
        const auto source_end = row.at("source_value_bits").at("end").get<std::uint32_t>();
        const auto memory_begin = row.at("memory_bits").at("begin").get<std::uint32_t>();
        const auto memory_end = row.at("memory_bits").at("end").get<std::uint32_t>();
        if (source_begin >= source_end || memory_begin >= memory_end ||
            source_end - source_begin != memory_end - memory_begin)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic memory source-bit mapping is empty or width-changing"));
        mappings.push_back(SemanticMemoryValueBitMapping{SemanticBitRange{source_begin, source_end}, SemanticBitRange{memory_begin, memory_end}});
    }
    return mappings;
}

/// Validates canonical source-to-memory intervals against the queried byte container.
/// @param mappings Exact mappings emitted by the memory-fragment resolver.
/// @param access_width_bytes Number of bytes in the memory-state fact's selected container.
/// @return True when all intervals are ordered, nonoverlapping, equal-width, and in bounds.
[[nodiscard]] bool valid_memory_bit_mappings(const std::vector<SemanticMemoryValueBitMapping>& mappings,
                                             std::uint32_t access_width_bytes) {
    if (mappings.empty())
        return true;
    if (access_width_bytes > std::numeric_limits<std::uint32_t>::max() / 8U ||
        !std::ranges::is_sorted(mappings, [](const auto& left, const auto& right) {
            return std::tie(left.source_value_bits.begin_bit, left.source_value_bits.end_bit,
                            left.memory_bits.begin_bit, left.memory_bits.end_bit) <
                   std::tie(right.source_value_bits.begin_bit, right.source_value_bits.end_bit,
                            right.memory_bits.begin_bit, right.memory_bits.end_bit);
        }))
        return false;
    const auto container_bits = access_width_bytes * 8U;
    std::vector<SemanticBitRange> source_ranges;
    std::vector<SemanticBitRange> memory_ranges;
    source_ranges.reserve(mappings.size());
    memory_ranges.reserve(mappings.size());
    for (const auto& mapping : mappings) {
        if (mapping.source_value_bits.begin_bit >= mapping.source_value_bits.end_bit ||
            mapping.memory_bits.begin_bit >= mapping.memory_bits.end_bit ||
            mapping.source_value_bits.end_bit - mapping.source_value_bits.begin_bit !=
                mapping.memory_bits.end_bit - mapping.memory_bits.begin_bit ||
            mapping.memory_bits.end_bit > container_bits)
            return false;
        source_ranges.push_back(mapping.source_value_bits);
        memory_ranges.push_back(mapping.memory_bits);
    }
    const auto overlaps = [](std::vector<SemanticBitRange>& ranges) {
        std::ranges::sort(ranges, {}, &SemanticBitRange::begin_bit);
        return std::adjacent_find(ranges.begin(), ranges.end(), [](const auto& left, const auto& right) {
            return left.end_bit > right.begin_bit;
        }) != ranges.end();
    };
    return !overlaps(source_ranges) && !overlaps(memory_ranges);
}

/// Decodes coordinate-paired segments without accepting empty or width-changing bit maps.
/// @param encoded JSON array from a schema-v32 field or observed-layout slot.
/// @param owner Human-readable row category included in safe diagnostics.
/// @return Ordered range mappings; global ordering and container bounds are checked by model validation.
/// @errors Returns invalid_argument when the persisted arrays or range coordinates are malformed.
[[nodiscard]] Result<std::vector<SemanticBitRangeMapping>> decode_bit_mappings(const Json& encoded, std::string_view owner) {
    if (!encoded.is_array())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic " + std::string{owner} + " mappings are not an array"));
    std::vector<SemanticBitRangeMapping> mappings;
    mappings.reserve(encoded.size());
    for (const auto& row : encoded) {
        const auto value_begin = row.at("value_bits").at("begin").get<std::uint32_t>();
        const auto value_end = row.at("value_bits").at("end").get<std::uint32_t>();
        const auto memory_begin = row.at("memory_bits").at("begin").get<std::uint32_t>();
        const auto memory_end = row.at("memory_bits").at("end").get<std::uint32_t>();
        if (value_begin >= value_end || memory_begin >= memory_end || value_end - value_begin != memory_end - memory_begin)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                            "Semantic " + std::string{owner} +
                                                   " mapping has empty ranges or mismatched widths"));
        mappings.push_back(SemanticBitRangeMapping{SemanticBitRange{value_begin, value_end}, SemanticBitRange{memory_begin, memory_end}});
    }
    return mappings;
}

/// Checks the canonical shape required for an explicit logical-to-physical bit-coordinate mapping.
/// @param mappings Value-ordered exact source and memory interval pairs; one pair can preserve changed coordinates.
/// @param logical_bits Legacy contiguous physical range, which can coexist with one non-identity coordinate pair.
/// @param access_width_bytes Physical container size in bytes.
/// @return True for no mapping or a canonical, in-bounds mapping consistent with the legacy physical interval.
[[nodiscard]] bool valid_bit_range_mappings(const std::vector<SemanticBitRangeMapping>& mappings,
                                            const std::optional<SemanticBitRange>& logical_bits,
                                            std::uint32_t access_width_bytes) {
    if (mappings.empty())
        return true;
    if (access_width_bytes > std::numeric_limits<std::uint32_t>::max() / 8U)
        return false;
    const auto container_bits = access_width_bytes * 8U;
    if (!std::ranges::is_sorted(mappings, [](const auto& left, const auto& right) {
            return left < right;
        }))
        return false;
    std::vector<SemanticBitRange> physical_ranges;
    physical_ranges.reserve(mappings.size());
    for (std::size_t index = 0U; index < mappings.size(); ++index) {
        const auto& mapping = mappings[index];
        if (mapping.value_bits.begin_bit >= mapping.value_bits.end_bit ||
            mapping.memory_bits.begin_bit >= mapping.memory_bits.end_bit ||
            mapping.value_bits.end_bit - mapping.value_bits.begin_bit !=
                mapping.memory_bits.end_bit - mapping.memory_bits.begin_bit ||
            mapping.memory_bits.end_bit > container_bits ||
            (index > 0U && mappings[index - 1U].value_bits.end_bit != mapping.value_bits.begin_bit))
            return false;
        physical_ranges.push_back(mapping.memory_bits);
    }
    if (mappings.size() == 1U) {
        // The legacy field remains the physical-range API. The paired mapping adds information only when coordinates
        // differ, and it must describe that same contiguous physical interval.
        return logical_bits && mappings.front().value_bits != mappings.front().memory_bits &&
               *logical_bits == mappings.front().memory_bits;
    }
    if (logical_bits)
        return false;
    std::ranges::sort(physical_ranges, {}, &SemanticBitRange::begin_bit);
    return std::adjacent_find(physical_ranges.begin(), physical_ranges.end(), [](const auto& left, const auto& right) {
        return left.end_bit > right.begin_bit;
    }) == physical_ranges.end();
}

/// Streams one semantic model through either deterministic snapshot writer without retaining all table DOMs.
/// @param model Immutable semantic relations and their dense source references.
/// @param cancellation Operation-scoped poller that bounds visits to large semantic tables.
/// @param writer Final-output writer that emits each table row and releases temporary JSON values promptly.
/// @return No value; the complete object is written into the caller's bounded stream.
template <typename Writer>
void encode_model_value(const ProgramSemanticModel& model, SnapshotCodecCancellation& cancellation,
                        Writer& writer) {
    cancellation.set_stage("model_materialization");
    Json data_manifest{{"manifest_version", model.data_manifest.manifest_version},
                       {"snapshot_version", model.data_manifest.snapshot_version},
                       {"global_dfg_content_id", model.data_manifest.global_dfg_content_id},
                       {"content_id", model.data_manifest.content_id},
                       {"relocation_normalized_content_id",
                        model.data_manifest.relocation_normalized_content_id},
                       {"derived_image_set_content_id", model.data_manifest.derived_image_set_content_id
                            ? Json(*model.data_manifest.derived_image_set_content_id) : Json(nullptr)},
                       {"mapped_byte_count", model.data_manifest.mapped_byte_count},
                       {"relocation_inventory_complete", model.data_manifest.relocation_inventory_complete},
                       {"all_modules_fully_covered", model.data_manifest.all_modules_fully_covered},
                       {"regions", Json::array()}, {"relocations", Json::array()}, {"modules", Json::array()}};
    for (const auto& region : cancellable_rows(model.data_manifest.regions, cancellation))
        data_manifest["regions"].push_back(
            Json{{"space", region.absolute_start.space.name()},
                 {"absolute_start", region.absolute_start.offset},
                 {"module_identity", region.module_identity ? Json(*region.module_identity) : Json(nullptr)},
                 {"module_relative_start", region.module_relative_start ? Json(*region.module_relative_start)
                                                                         : Json(nullptr)},
                 {"size_bytes", region.size_bytes}, {"content_id", region.content_id},
                 {"relocation_normalized_content_id", region.relocation_normalized_content_id},
                 {"read_only", region.read_only}, {"executable", region.executable},
                 {"memory_big_endian", region.memory_big_endian ? Json(*region.memory_big_endian) : Json(nullptr)},
                 {"stability", std::to_underlying(region.stability)}});
    for (const auto& relocation : cancellable_rows(model.data_manifest.relocations, cancellation)) {
        const auto encode_address = [](const recode::core::Address& address) {
            return Json{{"space", address.space.name()}, {"offset", address.offset}};
        };
        data_manifest["relocations"].push_back(
            Json{{"place", encode_address(relocation.absolute_place)},
                 {"place_module_identity", relocation.place_module_identity
                                                ? Json(*relocation.place_module_identity) : Json(nullptr)},
                 {"place_module_relative", relocation.place_module_relative
                                                ? Json(*relocation.place_module_relative) : Json(nullptr)},
                 {"width_bytes", relocation.width_bytes},
                 {"target", relocation.absolute_target ? encode_address(*relocation.absolute_target) : Json(nullptr)},
                 {"target_module_identity", relocation.target_module_identity
                                                 ? Json(*relocation.target_module_identity) : Json(nullptr)},
                 {"target_module_relative", relocation.target_module_relative
                                                 ? Json(*relocation.target_module_relative) : Json(nullptr)},
                 {"addend", relocation.addend}, {"kind", std::to_underlying(relocation.kind)}});
    }
    for (const auto& module : cancellable_rows(model.data_manifest.modules, cancellation))
        data_manifest["modules"].push_back(Json{
            {"module_identity", module.module_identity}, {"image_size", module.image_size},
                 {"covered_byte_count", module.covered_byte_count}, {"region_count", module.region_count},
                 {"relocation_count", module.relocation_count},
                 {"complete_image_coverage", module.complete_image_coverage},
                 {"relocation_normalized_content_id", module.relocation_normalized_content_id
                      ? Json(*module.relocation_normalized_content_id) : Json(nullptr)},
                 {"identity_is_module_relative", module.identity_is_module_relative}});

    Json root{{"schema", compact_snapshot_schema_version},
              {"model_id", model.model_id},
              {"memory_state_epoch_identity", model.memory_state_epoch_identity},
              {"program_identity", model.program_identity},
              {"source_manifest",
               Json{{"target_architecture_identity", model.source_manifest.target_architecture_identity
                                                            ? Json(*model.source_manifest.target_architecture_identity)
                                                            : Json(nullptr)},
                    {"image_set_content_id", model.source_manifest.image_set_content_id
                                                  ? Json(*model.source_manifest.image_set_content_id)
                                                  : Json(nullptr)},
                    {"module_mapping_is_complete", model.source_manifest.module_mapping_is_complete},
                    {"modules", Json::array()}}},
              {"complete", model.complete},
              {"target_snapshot_version", model.target_snapshot_version},
              {"machine_data_snapshot_version", model.machine_data_snapshot_version},
              {"pending_dependency_session_identity", model.pending_dependency_session_identity},
              {"pending_dependency_drain_restores_completeness",
               model.pending_dependency_drain_restores_completeness},
              {"pending_use_observation_relation_index", model.pending_use_observation_relation_index
                   ? Json(*model.pending_use_observation_relation_index) : Json(nullptr)},
              {"pending_use_observation_drain_restores_completeness",
               model.pending_use_observation_drain_restores_completeness},
              {"data_manifest", std::move(data_manifest)},
              {"rule_set_version", model.rule_set_version},
              {"build_policy_manifest", model.build_policy_manifest
                                            ? encode_build_policy_manifest(*model.build_policy_manifest)
                                            : Json(nullptr)}};
    auto& source_modules = root["source_manifest"]["modules"];
    for (const auto& module : cancellable_rows(model.source_manifest.modules, cancellation))
        source_modules.push_back(Json{{"identity", module.module_identity},
                                      {"image_content_id", module.image_content_id},
                                      {"space", module.load_base.space.name()},
                                      {"load_base", module.load_base.offset},
                                      {"image_size", module.image_size}});
    writer.write_properties(root);

    writer.begin_array("external_lifetime_effect_contracts");
    for (const auto& contract : cancellable_rows(model.external_lifetime_effect_contracts, cancellation))
        writer.write_array_row(Json{{"id", contract.contract_id},
                                    {"space", contract.target_entry.space.name()},
                                    {"entry", contract.target_entry.offset},
                                    {"may_end_any_object_lifetime", contract.may_end_any_object_lifetime}});
    writer.end_array();

    writer.begin_array("external_memory_no_write_contracts");
    for (const auto& contract : cancellable_rows(model.external_memory_no_write_contracts, cancellation))
        writer.write_array_row(Json{{"id", contract.contract_id},
                                    {"space", contract.target_entry.space.name()},
                                    {"entry", contract.target_entry.offset}});
    writer.end_array();

    writer.begin_array("functions");
    std::size_t function_index{};
    for (const auto& function : cancellable_rows(model.functions, cancellation)) {
        Json source_body_ranges = Json::array();
        const auto range_count = model.source_body_range_count(function_index);
        for (const auto range_index : cancellable_rows(std::views::iota(std::size_t{0U}, range_count), cancellation)) {
            const auto range = model.source_body_range(function_index, range_index);
            source_body_ranges.push_back(
                Json{{"space", std::string{range.address_space}},
                                              {"absolute_start", range.absolute_start},
                                              {"module_identity", range.has_module_identity
                                                   ? Json(std::string{range.module_identity}) : Json(nullptr)},
                                              {"module_relative_start", range.module_relative_start
                                                   ? Json(*range.module_relative_start) : Json(nullptr)},
                                              {"size_bytes", range.size_bytes},
                                              {"instruction_count", range.instruction_count},
                                              {"content_id", std::string{range.content_id}},
                                              {"stability", std::to_underlying(range.stability)}});
        }
        writer.write_array_row(Json{
            {"key", encode_function_key(function.function)},
                                    {"anchor", function.function_anchor},
                                    {"anchor_material", function.function_anchor_material},
                                    {"content", function.function_content_id},
                                    {"source_body_manifest_id", function.source_body_manifest_id},
                                    {"source_body_content_id", function.source_body_content_id
                                         ? Json(*function.source_body_content_id) : Json(nullptr)},
                                    {"source_instruction_count", function.source_instruction_count},
                                    {"source_exact_instruction_count", function.source_exact_instruction_count},
                                    {"source_observed_byte_count", function.source_observed_byte_count},
                                    {"source_body_bytes_complete", function.source_body_bytes_complete},
                                    {"source_body_ranges", std::move(source_body_ranges)},
                                    {"module_identity", function.module_identity
                                                             ? Json(*function.module_identity) : Json(nullptr)},
                                    {"module_relative_entry", function.module_relative_entry
                                                                   ? Json(*function.module_relative_entry)
                                                                   : Json(nullptr)},
                                    {"operations", function.operation_count},
                                    {"values", function.value_count},
                                    {"calling_convention_profile", function.calling_convention_profile
                                         ? encode_abi_profile(*function.calling_convention_profile) : Json(nullptr)},
                                    {"machine_effect_profile", function.machine_effect_profile
                                         ? encode_effect_profile(*function.machine_effect_profile) : Json(nullptr)},
                                    {"memory_big_endian", function.memory_big_endian
                                         ? Json(*function.memory_big_endian) : Json(nullptr)}});
        ++function_index;
    }
    writer.end_array();

    writer.begin_array("node_index");
    for (const auto index : cancellable_indexes(model.occurrences.size(), cancellation)) {
        const auto entry = model.occurrences.view(index);
        writer.write_array_row(Json{{"function", entry.function_index},
                                    {"kind", std::to_underlying(entry.kind)},
                                    {"local_id", entry.local_id},
                                    {"occurrence", entry.occurrence_index},
                                    {"stable_anchor", std::string{entry.stable_anchor}},
                                    {"canonical_identity", std::string{entry.canonical_identity}},
                                    {"stability", std::to_underlying(entry.stability)},
                                    {"exact_group", entry.exact_value_group},
                                    {"semantic_domain", entry.semantic_domain},
                                    {"value_width_bits", entry.value_width_bits}});
    }
    writer.end_array();

    writer.begin_array("implicit_entry_port_address_spaces");
    for (const auto& address_space : model.implicit_entry_port_address_spaces)
        writer.write_array_row(Json(address_space));
    writer.end_array();

    writer.begin_array("implicit_entry_ports");
    for (const auto index : cancellable_indexes(model.implicit_entry_ports.size(), cancellation)) {
        const auto port_result = model.implicit_entry_ports.read(index);
        if (!port_result)
            throw SnapshotRowReadFailure{port_result.error()};
        const auto& port = *port_result;
        writer.write_array_row(Json{{"occurrence", port.occurrence_index},
                                    {"space", port.address_space_index},
                                    {"offset", port.storage_offset},
                                    {"size", port.storage_size}});
    }
    writer.end_array();

    writer.begin_array("cfg_edge_identities");
    for (const auto index : cancellable_indexes(model.cfg_edge_identities.size(), cancellation)) {
        const auto edge = model.cfg_edge_identities.view(index);
        writer.write_array_row(Json{{"function", edge.function_index}, {"local_id", edge.local_id},
                                    {"stable_anchor", std::string{edge.stable_anchor}},
                                    {"canonical_identity", std::string{edge.canonical_identity}},
                                    {"stability", std::to_underlying(edge.stability)}});
    }
    writer.end_array();

    writer.begin_array("global_storage_identities");
    for (const auto index : cancellable_indexes(model.global_storage_identities.size(), cancellation)) {
        const auto storage = model.global_storage_identities.view(index);
        std::vector<std::uint32_t> access_occurrences{storage.access_operation_occurrences.begin(),
                                                      storage.access_operation_occurrences.end()};
        writer.write_array_row(Json{
            {"stable_anchor", storage.stable_anchor},
                                    {"canonical_identity", storage.canonical_identity},
                                    {"memory_space", storage.memory_space},
                                    {"module_identity", storage.module_identity
                                         ? Json(std::string{*storage.module_identity}) : Json(nullptr)},
                                    {"module_relative_start", storage.module_relative_start
                                         ? Json(*storage.module_relative_start) : Json(nullptr)},
                                    {"absolute_start", storage.absolute_start},
                                    {"size_bytes", storage.size_bytes},
                                    {"stability", std::to_underlying(storage.stability)},
                                    {"access_operation_occurrences", std::move(access_occurrences)}});
    }
    writer.end_array();

    writer.begin_array("exact_value_groups");
    for (const auto& group : cancellable_rows(model.exact_value_groups, cancellation)) {
        std::vector<std::uint32_t> members;
        for (const auto member : cancellable_rows(semantic_exact_value_group_members(model, group), cancellation))
            members.push_back(member);
        writer.write_array_row(Json{{"id", group.id}, {"members", std::move(members)}});
    }
    writer.end_array();

    writer.begin_array("semantic_domains");
    for (const auto& domain : cancellable_rows(model.semantic_domains, cancellation)) {
        std::vector<std::uint32_t> members;
        for (const auto member : cancellable_rows(semantic_domain_members(model, domain), cancellation))
            members.push_back(member);
        std::vector<std::string> rules;
        const auto rule_kinds = semantic_domain_rule_kinds(model, domain);
        rules.reserve(rule_kinds.size());
        for (const auto kind : cancellable_rows(rule_kinds, cancellation)) {
            const auto name = semantic_domain_rule_name(kind);
            rules.emplace_back(name);
        }
        writer.write_array_row(Json{{"id", domain.id}, {"members", std::move(members)},
                                    {"rules", std::move(rules)}});
    }
    writer.end_array();

    writer.begin_array("tag_assignments");
    for (const auto index : cancellable_indexes(model.tag_assignments.size(), cancellation)) {
        const auto tag = model.tag_assignments.view(index);
        writer.write_array_row(Json{{"tag", std::string{tag.tag}}, {"domain", tag.semantic_domain},
                                    {"context", tag.context_id},
                                    {"strength", std::to_underlying(tag.strength)}});
    }
    writer.end_array();

    writer.begin_array("object_groups");
    for (const auto& object : cancellable_rows(model.object_groups, cancellation)) {
        Json encoded{{"id", object.id}, {"roots", object.root_occurrences},
                     {"fields", object.field_indexes}, {"related", object.related_object_groups},
                     {"memory_state_facts", object.memory_state_fact_indexes},
                     {"abstract_region", object.abstract_region ? Json(*object.abstract_region) : Json(nullptr)},
                     {"lifetime_epoch", object.lifetime_epoch},
                     {"stack_activation_ambiguous", object.stack_activation_ambiguous},
                     {"incomplete", object.incomplete},
                     {"observed_layout_shape", object.observed_layout_shape
                          ? Json(*object.observed_layout_shape) : Json(nullptr)},
                     {"origin", nullptr}};
        if (object.origin) {
            encoded["origin"] =
                Json{{"kind", std::to_underlying(object.origin->kind)},
                {"address", object.origin->address
                     ? Json{{"space", object.origin->address->space.name()},
                            {"offset", object.origin->address->offset}}
                     : Json(nullptr)},
                {"function_scope", object.origin->function_scope
                     ? Json(*object.origin->function_scope) : Json(nullptr)},
                {"strength", std::to_underlying(object.origin->strength)}};
        }
        writer.write_array_row(encoded);
    }
    writer.end_array();

    writer.begin_array("abstract_regions");
    for (const auto& region : cancellable_rows(model.abstract_regions, cancellation))
        writer.write_array_row(
            Json{{"id", region.id},
                                    {"kind", std::to_underlying(region.kind)},
                                    {"stable_identity", region.stable_identity},
                                    {"address", region.address
                                         ? Json{{"space", region.address->space.name()},
                                                {"offset", region.address->offset}}
                                         : Json(nullptr)},
                                    {"function_scope", region.function_scope
                                         ? Json(*region.function_scope) : Json(nullptr)},
                                    {"lifetime_epoch", region.lifetime_epoch},
                                    {"open_world", region.open_world}});
    writer.end_array();

    writer.begin_array("observed_layout_shapes");
    for (const auto shape_index : cancellable_indexes(model.observed_layout_shapes.size(), cancellation)) {
        const auto shape = model.observed_layout_shapes.view(shape_index);
        Json fields = Json::array();
        for (const auto field_index : cancellable_indexes(shape.fields.size(), cancellation)) {
            const auto field = shape.field(field_index);
            Json strides = Json::array();
            for (const auto stride : cancellable_rows(field.index_strides, cancellation))
                strides.push_back(stride);
            Json value_kinds = Json::array();
            for (const auto kind : cancellable_rows(field.value_kinds, cancellation))
                value_kinds.push_back(std::to_underlying(kind));
            fields.push_back(Json{{"offset", field.byte_offset},
                                  {"width", field.access_width_bytes},
                                  {"bits", encode_bit_range(field.logical_bits)},
                                  {"bit_mappings", encode_bit_mappings(field.bit_mappings)},
                                  {"strides", std::move(strides)},
                                  {"value_kinds", std::move(value_kinds)},
                                  {"read", field.read_observed},
                                  {"write", field.write_observed}});
        }
        Json object_groups = Json::array();
        for (const auto object_group : cancellable_rows(shape.object_groups, cancellation))
            object_groups.push_back(object_group);
        Json support_fields = Json::array();
        for (const auto field_index : cancellable_rows(shape.support_field_indexes, cancellation))
            support_fields.push_back(field_index);
        writer.write_array_row(Json{{"id", shape.id},
                                    {"fields", std::move(fields)},
                                    {"object_groups", std::move(object_groups)},
                                    {"support_fields", std::move(support_fields)},
                                    {"all_member_groups_complete", shape.all_member_groups_complete}});
    }
    writer.end_array();

    writer.begin_array("fields");
    for (const auto& field : cancellable_rows(model.fields.views(), cancellation)) {
        Json terms = Json::array();
        for (const auto& term : cancellable_rows(field.address_terms, cancellation))
            terms.push_back(Json{{"index", term.index_occurrence}, {"stride", term.stride_bytes}});
        writer.write_array_row(
            Json{{"owner", field.owner_group}, {"offset", field.byte_offset},
                                    {"width", field.access_width_bytes},
                                    {"bits", encode_bit_range(field.logical_bits)},
                                    {"bit_mappings", encode_bit_mappings(field.bit_mappings)},
                                    {"array_stride", field.array_stride_bytes
                                         ? Json(*field.array_stride_bytes) : Json(nullptr)},
                                    {"address_terms", std::move(terms)},
                                    {"operation", field.operation_occurrence},
                                    {"content", field.content_occurrence
                                         ? Json(*field.content_occurrence) : Json(nullptr)},
                                    {"guard", std::string{field.guard}},
                                    {"strength", std::to_underlying(field.strength)},
                                    {"context", field.context_id}, {"write", field.is_write},
                                    {"projection_source_field", field.projection_source_field
                                         ? Json(*field.projection_source_field) : Json(nullptr)},
                                    {"projection_call_occurrence", field.projection_call_occurrence
                                         ? Json(*field.projection_call_occurrence) : Json(nullptr)},
                                    {"projection_actual_occurrence", field.projection_actual_occurrence
                                         ? Json(*field.projection_actual_occurrence) : Json(nullptr)},
                                    {"projection_byte_displacement", field.projection_byte_displacement
                                         ? Json(*field.projection_byte_displacement) : Json(nullptr)}});
    }
    writer.end_array();

    writer.begin_array("memory_state_facts");
    for (const auto& fact : cancellable_rows(model.memory_state_facts, cancellation)) {
        Json alternatives = Json::array();
        for (const auto& alternative : cancellable_rows(fact.alternatives, cancellation)) {
            Json sources = Json::array();
            for (const auto& source : cancellable_rows(alternative.sources, cancellation)) {
                Json contexts = Json::array();
                for (const auto context_id : cancellable_rows(source.context_ids, cancellation))
                    contexts.push_back(context_id);
                sources.push_back(
                    Json{{"operation", source.source_operation_occurrence},
                                       {"value", source.value_occurrence},
                                       {"contexts", std::move(contexts)},
                                       {"source_bit_mappings",
                                        encode_memory_bit_mappings(source.source_bit_mappings)}});
            }
            Json invocation_routes = Json::array();
            for (const auto& route : cancellable_rows(alternative.invocation_routes, cancellation))
                invocation_routes.push_back(Json{
                    {"call", route.call_occurrence
                                                       ? Json(*route.call_occurrence) : Json(nullptr)},
                                                  {"guard", route.guard},
                                                  {"caller_context", route.caller_context_id
                                                       ? Json(*route.caller_context_id) : Json(nullptr)},
                                                  {"caller_memory_base", route.caller_memory_base
                                                       ? encode_storage(*route.caller_memory_base) : Json(nullptr)},
                                                  {"caller_memory_offset", route.caller_memory_offset
                                                       ? Json(*route.caller_memory_offset) : Json(nullptr)},
                                                  {"callee_memory_base", route.callee_memory_base
                                                       ? encode_storage(*route.callee_memory_base) : Json(nullptr)},
                                                  {"callee_memory_offset", route.callee_memory_offset
                                                       ? Json(*route.callee_memory_offset) : Json(nullptr)},
                                                  {"bindings", route.argument_relation_indexes},
                                                  {"guard_field_bindings", [&] {
                                                      Json bindings = Json::array();
                                                      for (const auto& binding : cancellable_rows(route.caller_guard_field_bindings, cancellation))
                             bindings.push_back(Json{{"alternative", binding.guard_alternative_index},
                                                              {"predicate", binding.predicate_index},
                                                              {"left", binding.is_left_operand},
                                                              {"field", binding.field_observation_index},
                                                              {"base_root", binding.object_base_root_occurrence},
                                                              {"argument", binding.object_argument_relation_index
                                                                   ? Json(*binding.object_argument_relation_index)
                                                                   : Json(nullptr)}});
                                                      return bindings;
                                                  }()},
                                                  {"complete", route.binding_complete}});
            alternatives.push_back(
                Json{{"sources", std::move(sources)},
                                        {"constant", alternative.constant_value
                                             ? Json(*alternative.constant_value) : Json(nullptr)},
                                        {"guard", alternative.guard},
                                        {"strength", std::to_underlying(alternative.strength)},
                                        {"invocation_routes", std::move(invocation_routes)},
                                        {"invocation_routes_complete", alternative.invocation_routes_complete}});
        }
        writer.write_array_row(Json{{"owner", fact.owner_group},
                                    {"offset", fact.byte_offset},
                                    {"width", fact.access_width_bytes},
                                    {"logical_bits", encode_bit_range(fact.logical_bits)},
                                    {"bit_mappings", encode_bit_mappings(fact.bit_mappings)},
                                    {"access_operation", fact.access_operation_occurrence},
                                    {"context", fact.context_id},
                                    {"alternatives", std::move(alternatives)},
                                    {"complete", fact.complete},
                                    {"strength", std::to_underlying(fact.strength)}});
    }
    writer.end_array();

    writer.begin_array("points_to_facts");
    for (const auto& fact : cancellable_rows(model.points_to_facts, cancellation)) {
        std::vector<std::uint32_t> supports;
        for (const auto support : cancellable_rows(semantic_points_to_supports(model, fact), cancellation))
            supports.push_back(support);
        writer.write_array_row(
            Json{{"pointer", fact.pointer_occurrence},
                                    {"region", fact.region_id},
                                    {"target_group", fact.target_object_group
                                         ? Json(*fact.target_object_group) : Json(nullptr)},
                                    {"context", fact.context_id},
                                    {"supports", std::move(supports)},
                                    {"strength", std::to_underlying(fact.strength)},
                                    {"target_set_open", fact.target_set_open},
                                    {"region_displacement", fact.byte_displacement
                                         ? Json(*fact.byte_displacement) : Json(nullptr)}});
    }
    writer.end_array();

    writer.begin_array("pending_dependencies");
    for (const auto& dependency : cancellable_rows(model.pending_dependencies, cancellation))
        writer.write_array_row(Json{
            {"source_pointer", dependency.source_pointer_occurrence},
                                    {"source_region", dependency.source_region_id},
                                    {"source_target_group", dependency.source_target_object_group
                                         ? Json(*dependency.source_target_object_group) : Json(nullptr)},
                                    {"source_context", dependency.source_context_id},
                                    {"source_strength", std::to_underlying(dependency.source_strength)},
                                    {"source_target_set_open", dependency.source_target_set_open},
                                    {"source_byte_displacement", dependency.source_byte_displacement
                                         ? Json(*dependency.source_byte_displacement) : Json(nullptr)},
                                    {"relation", dependency.relation_index},
                                    {"destination", dependency.destination_occurrence},
                                    {"bit_demand", encode_bit_range(dependency.bit_demand)},
                                    {"role", std::to_underlying(dependency.role)},
                                    {"context", dependency.context_id},
                                    {"memory_epoch_fact", dependency.memory_epoch_fact_index
                                         ? Json(*dependency.memory_epoch_fact_index) : Json(nullptr)},
                                    {"transfer_ordinal", dependency.transfer_ordinal
                                         ? Json(*dependency.transfer_ordinal) : Json(nullptr)}});
    writer.end_array();

    writer.begin_array("escape_facts");
    for (const auto& fact : cancellable_rows(model.escape_facts, cancellation))
        writer.write_array_row(
            Json{{"region", fact.region_id},
                                    {"pointer", fact.pointer_occurrence},
                                    {"sink", std::to_underlying(fact.sink)},
                                    {"boundary", fact.boundary_occurrence
                                         ? Json(*fact.boundary_occurrence) : Json(nullptr)},
                                    {"context", fact.context_id},
                                    {"strength", std::to_underlying(fact.strength)},
                                    {"target_set_open", fact.target_set_open},
                                    {"region_displacement", fact.byte_displacement
                                         ? Json(*fact.byte_displacement) : Json(nullptr)}});
    writer.end_array();

    writer.begin_array("relations");
    for (const auto& relation : cancellable_rows(model.relations.views(), cancellation)) {
        Json supports = Json::array();
        for (const auto support : cancellable_rows(relation.support_occurrences, cancellation))
            supports.push_back(support);
        Json support_bundles = Json::array();
        for (std::size_t bundle_index = 0U; bundle_index < relation.support_bundle_rows.size(); ++bundle_index) {
            Json occurrences = Json::array();
            for (const auto support : cancellable_rows(relation.support_bundle(bundle_index), cancellation))
                occurrences.push_back(support);
            Json premises = Json::array();
            for (const auto premise : cancellable_rows(relation.support_bundle_premises(bundle_index), cancellation))
                premises.push_back(premise);
            support_bundles.push_back(Json{
                {"rule_id", std::to_underlying(relation.support_bundle_rule_id(bundle_index))},
                {"rule_version", relation.support_bundle_rule_version(bundle_index)},
                {"premise_composition",
                 std::to_underlying(relation.support_bundle_premise_composition(bundle_index))},
                {"occurrences", std::move(occurrences)},
                {"premises", std::move(premises)}});
        }
        writer.write_array_row(Json{
            {"kind", std::to_underlying(relation.kind)},
                                    {"source", relation.source_occurrence},
                                    {"destination", relation.destination_occurrence},
                                    {"source_bits", encode_bit_range(relation.source_bits)},
                                    {"destination_bits", encode_bit_range(relation.destination_bits)},
                                    {"boundary", relation.boundary_occurrence
                                                      ? Json(*relation.boundary_occurrence) : Json(nullptr)},
                                    {"context", relation.context_id},
                                    {"supports", std::move(supports)},
                                    {"support_bundles", std::move(support_bundles)},
                                    {"support_bundles_complete", relation.support_bundles_complete},
                                    {"strength", std::to_underlying(relation.strength)},
                                    {"guard", std::string{relation.guard}},
                                    {"transformation", std::to_underlying(relation.transformation)},
                                    {"environment_contract_id", std::string{relation.environment_contract_id}},
                                    {"byte_displacement", relation.byte_displacement
                                         ? Json(*relation.byte_displacement) : Json(nullptr)}});
    }
    writer.end_array();

    writer.begin_array("machine_data_reads");
    for (const auto& read : cancellable_rows(model.machine_data_reads, cancellation))
        writer.write_array_row(Json{
            {"load_occurrence", read.load_occurrence},
            {"space", read.address.space.name()},
            {"address", read.address.offset},
            {"width", read.width_bytes},
            {"mapped_bytes", read.mapped_byte_count},
            {"read_only", read.read_only},
            {"executable", read.executable},
            {"relocation_kind", read.relocation_kind
                                     ? Json(std::to_underlying(*read.relocation_kind))
                                     : Json(nullptr)},
            {"resolution", std::to_underlying(read.resolution)},
            {"image_content_id", read.image_content_id ? Json(*read.image_content_id) : Json(nullptr)}});
    writer.end_array();

    writer.begin_array("indirect_call_targets");
    for (const auto& target : cancellable_rows(model.indirect_call_targets, cancellation)) {
        Json entries = Json::array();
        for (const auto& entry : cancellable_rows(target.candidate_entries, cancellation))
            entries.push_back(Json{{"space", entry.space.name()}, {"offset", entry.offset}});
        Json value_flow_edges = Json::array();
        for (const auto& edge : cancellable_rows(target.value_flow_edges, cancellation))
            value_flow_edges.push_back(Json{{"source", edge.source_occurrence},
                                            {"destination", edge.destination_occurrence},
                                            {"kind", std::to_underlying(edge.kind)},
                                            {"strength", std::to_underlying(edge.strength)}});
        writer.write_array_row(Json{{"call_occurrence", target.call_occurrence},
                                    {"image_reads", target.image_read_indexes},
                                    {"value_flow_edges", std::move(value_flow_edges)},
                                    {"candidate_functions", target.candidate_function_indexes},
                                    {"candidate_entries", std::move(entries)},
                                    {"residual_unknown", target.residual_unknown},
                                    {"expression_complete", target.expression_resolution_complete}});
    }
    writer.end_array();

    writer.begin_array("virtual_table_metadata");
    for (const auto& fact : cancellable_rows(model.virtual_table_metadata, cancellation)) {
        Json reads = Json::array();
        for (const auto& read : cancellable_rows(fact.reads, cancellation))
            reads.push_back(
                Json{{"space", read.address.space.name()}, {"address", read.address.offset},
                                 {"width", read.width_bytes}, {"mapped_bytes", read.mapped_byte_count},
                                 {"read_only", read.read_only}, {"executable", read.executable},
                                 {"relocation_kind", read.relocation_kind
                                      ? Json(std::to_underlying(*read.relocation_kind)) : Json(nullptr)},
                                 {"resolution", std::to_underlying(read.resolution)},
                                 {"image_content_id", read.image_content_id
                                      ? Json(*read.image_content_id) : Json(nullptr)}});
        writer.write_array_row(
            Json{{"call_occurrences", fact.call_occurrences},
                 {"table_address_point_space", fact.table_address_point.space.name()},
                 {"table_address_point", fact.table_address_point.offset},
                 {"metadata_slot_space", fact.metadata_slot.space.name()},
                 {"metadata_slot", fact.metadata_slot.offset},
                 {"metadata_record", fact.metadata_record
                      ? Json{{"space", fact.metadata_record->space.name()}, {"address", fact.metadata_record->offset}}
                      : Json(nullptr)},
                 {"schema", std::to_underlying(fact.schema)},
                 {"resolution", std::to_underlying(fact.resolution)},
                 {"object_offset", fact.object_offset ? Json(*fact.object_offset) : Json(nullptr)},
                 {"encoded_type_name", fact.encoded_type_name ? Json(*fact.encoded_type_name) : Json(nullptr)},
                 {"hierarchy_attributes", fact.hierarchy_attributes
                      ? Json(*fact.hierarchy_attributes) : Json(nullptr)},
                 {"base_class_count", fact.base_class_count ? Json(*fact.base_class_count) : Json(nullptr)},
                 {"unresolved_reason", fact.unresolved_reason}, {"reads", std::move(reads)}});
    }
    writer.end_array();

    writer.begin_array("type_evidence");
    for (const auto& evidence : cancellable_rows(model.type_evidence, cancellation))
        writer.write_array_row(Json{
            {"subject", evidence.subject_occurrence},
                                    {"kind", std::to_underlying(evidence.kind)},
                                    {"width", evidence.bit_width},
                                    {"provenance", evidence.provenance_occurrence},
                                    {"strength", std::to_underlying(evidence.strength)},
                                    {"context", evidence.context_id},
                                    {"bound", std::to_underlying(evidence.bound_kind)},
                                    {"pointer_capability", std::to_underlying(evidence.pointer_capability)},
            {"subject_bits", evidence.has_explicit_subject_bits() ? Json{{"begin", evidence.subject_bits.begin_bit},
                                                                         {"end", evidence.subject_bits.end_bit}}
                                                                  : Json(nullptr)},
            {"logical_view_anchor",
             evidence.has_logical_view_anchor() ? Json(evidence.logical_view_anchor_occurrence) : Json(nullptr)},
            {"logical_view_begin", evidence.logical_view_begin_bit}});
    writer.end_array();

    writer.begin_array("use_observations");
    for (const auto& use : cancellable_rows(model.use_observations, cancellation))
        writer.write_array_row(
            Json{{"subject", use.subject_occurrence},
                                    {"provenance", use.provenance_occurrence},
                                    {"role", std::to_underlying(use.role)},
                                    {"operation_input_ordinal", use.operation_input_ordinal
                                         ? Json(*use.operation_input_ordinal) : Json(nullptr)},
                                    {"abi_argument_ordinal", use.abi_argument_ordinal
                                         ? Json(*use.abi_argument_ordinal) : Json(nullptr)},
                                    {"related", use.related_occurrence
                                         ? Json(*use.related_occurrence) : Json(nullptr)},
                                    {"relation", use.relation_index ? Json(*use.relation_index) : Json(nullptr)},
                                    {"subject_bits", use.subject_bits
                                         ? Json{{"begin", use.subject_bits->begin_bit},
                                                {"end", use.subject_bits->end_bit}} : Json(nullptr)},
                                    {"width", use.bit_width},
                                    {"context", use.context_id},
                                    {"strength", std::to_underlying(use.strength)}});
    writer.end_array();

    writer.begin_array("contexts");
    for (const auto& context : cancellable_rows(model.contexts, cancellation)) {
        const auto encode_predicate = [](const SemanticGuardPredicate& predicate) {
            return Json{
                {"left", predicate.left_occurrence},
                        {"right", predicate.right_occurrence ? Json(*predicate.right_occurrence) : Json(nullptr)},
                        {"branch", predicate.branch_condition_occurrence},
                        {"comparison", predicate.comparison_operation_occurrence
                                           ? Json(*predicate.comparison_operation_occurrence) : Json(nullptr)},
                        {"alternative_group", predicate.alternative_group},
                        {"edge", predicate.controlling_edge},
                        {"operator", std::to_underlying(predicate.predicate)},
                        {"strength", std::to_underlying(predicate.strength)},
                        {"left_width_bits", predicate.left_width_bits},
                        {"right_width_bits", predicate.right_width_bits},
                        {"left_operand_mask", predicate.left_operand_mask
                                                    ? Json(*predicate.left_operand_mask) : Json(nullptr)},
                        {"right_operand_mask", predicate.right_operand_mask
                                                     ? Json(*predicate.right_operand_mask) : Json(nullptr)}};
        };
        Json typed_predicates = Json::array();
        for (const auto& predicate : cancellable_rows(context.typed_predicates, cancellation))
            typed_predicates.push_back(encode_predicate(predicate));
        Json guard_alternatives = Json::array();
        for (const auto& alternative : cancellable_rows(context.guard_alternatives, cancellation)) {
            Json predicates = Json::array();
            for (const auto& predicate : cancellable_rows(alternative.predicates, cancellation))
                predicates.push_back(encode_predicate(predicate));
            guard_alternatives.push_back(
                Json{{"complete", alternative.complete},
                                              {"predicates", std::move(predicates)}});
        }
        writer.write_array_row(
            Json{{"id", context.id},
                                    {"subject", context.subject_occurrence
                                                    ? Json(*context.subject_occurrence) : Json(nullptr)},
                                    {"predicate", context.predicate},
                                    {"strength", std::to_underlying(context.strength)},
                                    {"alternatives", context.alternative_contexts},
                                    {"conjunctive_contexts", context.conjunctive_contexts},
                                    {"function_index", context.function_index},
                                    {"typed_predicates", std::move(typed_predicates)},
                                    {"guard_alternatives", std::move(guard_alternatives)}});
    }
    writer.end_array();

    writer.begin_array("frontiers");
    for (const auto& frontier : cancellable_rows(model.frontiers, cancellation))
        writer.write_array_row(Json{{"reason", frontier.reason},
                                    {"occurrence", frontier.occurrence
                                         ? Json(*frontier.occurrence) : Json(nullptr)},
                                    {"object", frontier.object_group
                                         ? Json(*frontier.object_group) : Json(nullptr)},
                                    {"explanation", frontier.explanation},
                                    {"context", frontier.context_id},
                                    {"bits", encode_bit_range(frontier.bit_range)}});
    writer.end_array();

    const auto& stats = model.statistics;
    writer.write_property("statistics", Json{{"functions", stats.functions_scanned},
                                              {"operations", stats.operations_scanned},
                                              {"values", stats.values_scanned},
                                              {"memory_accesses", stats.memory_accesses_scanned},
                                              {"value_flow_transitions", stats.value_flow_transitions},
                                              {"value_flow_queries", stats.value_flow_queries},
                                              {"call_input_queries", stats.call_input_queries},
                                              {"call_output_queries", stats.call_output_queries},
                                              {"pointer_propagation_depth", stats.pointer_propagation_depth}});
}

/// Reads an optional unsigned handle while rejecting negative, fractional, and out-of-range JSON numbers.
/// @param value JSON value expected to represent a dense model index.
/// @param field Stable field name included in the returned validation diagnostic.
/// @return Checked 32-bit handle or a typed invalid-argument error.
[[nodiscard]] Result<std::optional<std::uint32_t>> optional_handle(const Json& value, std::string_view field) {
    if (value.is_null())
        return std::optional<std::uint32_t>{};
    if (!value.is_number_unsigned() && !value.is_number_integer())
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Semantic snapshot contains a non-integer " + std::string{field} +
                                               " (received " + value.dump() + ")"));
    const auto raw = value.get<std::int64_t>();
    if (raw < 0 || static_cast<std::uint64_t>(raw) > std::numeric_limits<std::uint32_t>::max())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic snapshot contains an out-of-range " + std::string{field}));
    return std::optional<std::uint32_t>{static_cast<std::uint32_t>(raw)};
}

/// Reads an optional unsigned 64-bit bit mask without accepting negative or non-integer JSON values.
/// @param value JSON scalar expected to represent a nullable constant mask.
/// @param field Stable field name included in a validation error.
/// @return Checked mask value or an empty optional when the serialized property is null.
[[nodiscard]] Result<std::optional<std::uint64_t>> optional_unsigned_mask(const Json& value,
                                                                          std::string_view field) {
    if (value.is_null())
        return std::optional<std::uint64_t>{};
    if (!value.is_number_unsigned() && !value.is_number_integer())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic snapshot contains a non-integer " + std::string{field}));
    if (value.is_number_integer() && !value.is_number_unsigned() && value.get<std::int64_t>() < 0)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic snapshot contains a negative " + std::string{field}));
    return std::optional<std::uint64_t>{value.get<std::uint64_t>()};
}

/// Reads an optional signed byte stride without truncating negative or wide affine-address coefficients.
/// @param value JSON value expected to represent a nullable signed stride.
/// @param field Stable field name included in the returned validation diagnostic.
/// @return Checked signed displacement, an empty optional, or a typed invalid-argument error.
[[nodiscard]] Result<std::optional<std::int64_t>> optional_signed_integer(const Json& value,
                                                                          std::string_view field) {
    if (value.is_null())
        return std::optional<std::int64_t>{};
    if (!value.is_number_integer() && !value.is_number_unsigned())
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Semantic snapshot contains a non-integer " + std::string{field} +
                                               " (received " + value.dump() + ")"));
    if (value.is_number_unsigned()) {
        const auto raw = value.get<std::uint64_t>();
        if (raw > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic snapshot contains an out-of-range " + std::string{field}));
        return std::optional<std::int64_t>{static_cast<std::int64_t>(raw)};
    }
    return std::optional<std::int64_t>{value.get<std::int64_t>()};
}

/// Validates all dense handles after decoding so a corrupt model cannot redirect a query to an unrelated row.
/// @param model Parsed model whose cross-table references must be checked.
/// @param cancellation Operation-scoped poller that bounds validation across large semantic tables.
/// @return Success when every generation-local handle resolves inside this model.
[[nodiscard]] Result<void> validate_model_handles(const ProgramSemanticModel& model,
                                                   SnapshotCodecCancellation& cancellation) {
    cancellation.set_stage("model_validation");
    if (!semantic_program_source_manifest_is_valid(model.source_manifest))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic snapshot source manifest is invalid or non-canonical"));
    if (!semantic_program_data_manifest_is_valid(model.data_manifest, model.source_manifest) ||
        (!model.data_manifest.global_dfg_content_id.empty() &&
         model.data_manifest.snapshot_version != model.machine_data_snapshot_version))
        return std::unexpected(Error::make(
            DiagnosticCode::invalid_argument,
            "Semantic snapshot machine-data manifest is invalid, stale, or inconsistent with its source mapping"));
    if (model.external_lifetime_effect_contracts.size() > semantic_external_lifetime_contract_limit)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic snapshot exceeds the external lifetime contract limit"));
    if (model.source_body_ranges.function_count() != 0U &&
        model.source_body_ranges.function_count() != model.functions.size())
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument,
            "Semantic source-body range membership rows do not match the function manifest table"));
    std::map<std::string, std::string, std::less<>> function_material_by_anchor;
    std::size_t function_index{};
    for (const auto& function : cancellable_rows(model.functions, cancellation)) {
        if (function.function_anchor.empty() || function.function_content_id.empty())
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic function manifest has an empty stable identity"));
        if (!function.function_anchor_material.empty()) {
            const auto prefix = function.function_anchor.starts_with("psm-function-sha256-v2-")
                                    ? std::string_view{"psm-function-sha256-v2-"}
                                    : std::string_view{"psm-function-sha256-v1-"};
            if (function.function_anchor_material != expected_function_anchor_material(function, model.source_manifest) ||
                !valid_identity_digest(function.function_anchor, prefix, function.function_anchor_material))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                                                   "Semantic function anchor fails source-map or canonical digest validation"));
            const auto [previous, inserted] =
                function_material_by_anchor.emplace(function.function_anchor, function.function_anchor_material);
            if (!inserted && previous->second != function.function_anchor_material)
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Semantic function anchor digest collision is present in snapshot"));
        }
        const auto* mapped_module = semantic_module_for_address(model.source_manifest, function.function.entry);
        if ((mapped_module &&
             (function.module_identity != mapped_module->module_identity || !function.module_relative_entry ||
              *function.module_relative_entry != function.function.entry.offset - mapped_module->load_base.offset)) ||
            (!mapped_module && (function.module_identity || function.module_relative_entry)) ||
            function.module_identity.has_value() != function.module_relative_entry.has_value())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                "Semantic function module identity does not match its source manifest mapping"));
        if (function.source_body_manifest_id.empty()) {
            if (function.source_body_content_id || function.source_instruction_count != 0U ||
                function.source_exact_instruction_count != 0U || function.source_observed_byte_count != 0U ||
                function.source_body_bytes_complete || model.source_body_range_count(function_index) != 0U)
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                    "A legacy function manifest contains partial schema-v21 source-body fields"));
        } else {
            if (!valid_digest_label(function.source_body_manifest_id,
                                    "gdf-source-body-manifest-sha256-v1-") ||
                function.source_instruction_count == 0U ||
                function.source_exact_instruction_count > function.source_instruction_count ||
                function.source_observed_byte_count < function.source_exact_instruction_count ||
                function.source_body_bytes_complete !=
                    (function.source_exact_instruction_count == function.source_instruction_count) ||
                function.source_body_content_id.has_value() != function.source_body_bytes_complete ||
                (function.source_body_content_id &&
                 !valid_digest_label(*function.source_body_content_id, "gdf-source-body-sha256-v1-")))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                    "Semantic function source-body digest or byte-coverage counts are inconsistent"));

            std::uint64_t covered_instruction_count{};
            std::uint64_t covered_byte_count{};
            std::optional<std::tuple<std::string, std::uint64_t>> previous_range_key;
            const auto range_count = model.source_body_range_count(function_index);
            for (const auto range_index :
                 cancellable_rows(std::views::iota(std::size_t{0U}, range_count), cancellation)) {
                const auto range = model.source_body_range(function_index, range_index);
                const auto range_space = std::string{range.address_space};
                const auto range_key = std::tuple{range_space, range.absolute_start};
                if (range_space.empty() || range.size_bytes == 0U || range.instruction_count == 0U ||
                    range.size_bytes < range.instruction_count ||
                    range.absolute_start > std::numeric_limits<std::uint64_t>::max() - range.size_bytes ||
                    !valid_digest_label(range.content_id, "gdf-source-body-range-sha256-v1-") ||
                    (previous_range_key && *previous_range_key >= range_key) ||
                    range.instruction_count > std::numeric_limits<std::uint64_t>::max() - covered_instruction_count ||
                    range.size_bytes > std::numeric_limits<std::uint64_t>::max() - covered_byte_count)
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument,
                        "Semantic source-body range is invalid, duplicated, or non-canonical"));

                const recode::core::Address range_address{recode::core::AddressSpaceId{range_space},
                                                          range.absolute_start};
                const auto* range_module = semantic_module_for_address(model.source_manifest, range_address);
                const bool fully_mapped = range_module &&
                    range.absolute_start - range_module->load_base.offset <= range_module->image_size &&
                    range.size_bytes <= range_module->image_size -
                        (range.absolute_start - range_module->load_base.offset);
                if (fully_mapped) {
                    const auto rva = range.absolute_start - range_module->load_base.offset;
                    if (!range.has_module_identity || range.module_identity != range_module->module_identity ||
                        range.module_relative_start != rva ||
                        range.stability != SemanticIdentityStability::canonical)
                        return std::unexpected(
                            Error::make(DiagnosticCode::invalid_argument,
                            "Mapped source-body range disagrees with its module-relative coordinates"));
                } else if (range.has_module_identity || range.module_relative_start ||
                           range.stability != SemanticIdentityStability::absolute_fallback) {
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument,
                        "Unmapped source-body range must retain only its explicit absolute fallback"));
                }
                covered_instruction_count += range.instruction_count;
                covered_byte_count += range.size_bytes;
                previous_range_key = range_key;
            }
            if (covered_instruction_count != function.source_exact_instruction_count ||
                covered_byte_count > function.source_observed_byte_count)
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                    "Semantic source-body ranges do not match exact decoded-byte coverage"));
        }
        if (function.calling_convention_profile &&
            !decode_abi_profile(encode_abi_profile(*function.calling_convention_profile)))
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Semantic function manifest has an invalid ABI profile"));
        if (function.machine_effect_profile &&
            !decode_effect_profile(encode_effect_profile(*function.machine_effect_profile)))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic function manifest has an invalid machine effect profile"));
        ++function_index;
    }
    std::optional<std::tuple<std::string, std::uint64_t, std::string>> previous_lifetime_contract;
    std::set<std::string, std::less<>> lifetime_contract_ids;
    std::set<std::pair<std::string, std::uint64_t>> lifetime_contract_targets;
    for (const auto& contract : cancellable_rows(model.external_lifetime_effect_contracts, cancellation)) {
        const auto current = std::tuple{contract.target_entry.space.name(), contract.target_entry.offset,
                                        contract.contract_id};
        if (contract.contract_id.empty() || contract.contract_id.size() > 256U ||
            contract.target_entry.space.name().empty() ||
            (previous_lifetime_contract && *previous_lifetime_contract >= current) ||
            !lifetime_contract_ids.insert(contract.contract_id).second ||
            !lifetime_contract_targets.emplace(contract.target_entry.space.name(), contract.target_entry.offset).second)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                "Semantic snapshot contains duplicate, invalid, or non-canonical lifetime contracts"));
        previous_lifetime_contract = current;
    }
    if (model.external_memory_no_write_contracts.size() >
        semantic_external_memory_no_write_contract_limit)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
            "Semantic snapshot exceeds the external memory no-write contract limit"));
    std::optional<std::tuple<std::string, std::uint64_t, std::string>> previous_memory_no_write_contract;
    std::set<std::string, std::less<>> memory_no_write_contract_ids;
    std::set<std::pair<std::string, std::uint64_t>> memory_no_write_contract_targets;
    for (const auto& contract : cancellable_rows(model.external_memory_no_write_contracts, cancellation)) {
        const auto current = std::tuple{contract.target_entry.space.name(), contract.target_entry.offset,
                                        contract.contract_id};
        if (contract.contract_id.empty() || contract.contract_id.size() > 256U ||
            contract.target_entry.space.name().empty() ||
            (previous_memory_no_write_contract && *previous_memory_no_write_contract >= current) ||
            !memory_no_write_contract_ids.insert(contract.contract_id).second ||
            !memory_no_write_contract_targets.emplace(contract.target_entry.space.name(), contract.target_entry.offset)
                 .second)
            return std::unexpected(Error::make(
                DiagnosticCode::invalid_argument,
                "Semantic snapshot contains duplicate, invalid, or non-canonical memory no-write contracts"));
        previous_memory_no_write_contract = current;
    }
    for (const auto& occurrence : cancellable_rows(model.occurrences, cancellation)) {
        if (occurrence.function_index >= model.functions.size())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Semantic occurrence references a missing function"));
        if (occurrence.exact_value_group != std::numeric_limits<std::uint32_t>::max() &&
            occurrence.exact_value_group >= model.exact_value_groups.size())
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic occurrence references a missing exact-value group"));
        if (occurrence.semantic_domain != std::numeric_limits<std::uint32_t>::max() &&
            occurrence.semantic_domain >= model.semantic_domains.size())
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic occurrence references a missing semantic domain"));
        if (occurrence.value_width_bits != 0U &&
            (!is_semantic_value_node_kind(occurrence.kind) ||
             (model.rule_set_version != "program-semantic-model.rules.v51" &&
              model.rule_set_version != "program-semantic-model.rules.v52")))
            return std::unexpected(Error::make(
                DiagnosticCode::invalid_argument,
                "Durable SSA widths require the v51 or newer semantic rule set and a value occurrence"));
    }
    struct NodeAnchorProbe final {
        /// Fixed-width digest key avoids allocating a tree node and two strings per semantic occurrence.
        std::array<std::uint8_t, 32U> digest{};
        /// Dense row ordinal used to reacquire canonical material only for equal digests.
        std::size_t occurrence_index{};
    };
    telemetry::Span node_anchor_span{"class_recovery.snapshot_codec.validate_node_anchors",
                                     telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                     "class_recovery"};
    node_anchor_span.attribute("class_recovery.snapshot_codec.node_anchor_rows",
                               static_cast<std::int64_t>(model.occurrences.size()));
    std::vector<NodeAnchorProbe> node_anchor_probes;
    node_anchor_probes.reserve(model.occurrences.size());
    for (const auto index : cancellable_indexes(model.occurrences.size(), cancellation)) {
        const auto entry = model.occurrences.view(index);
        if (entry.function_index >= model.functions.size() || entry.occurrence_index >= model.occurrences.size())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Semantic node index contains an out-of-range handle"));
        const auto& occurrence = model.occurrences[entry.occurrence_index];
        if ((entry.kind != SemanticNodeKind::value && entry.kind != SemanticNodeKind::operation &&
             entry.kind != SemanticNodeKind::implicit_entry_port) ||
            occurrence.function_index != entry.function_index || occurrence.kind != entry.kind ||
            occurrence.local_id != entry.local_id)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic node identity directory disagrees with its occurrence row"));
        if (entry.stable_anchor.empty() != entry.canonical_identity.empty())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic node anchor and verification material must be present together"));
        if (!entry.stable_anchor.empty()) {
            std::string expected_node_material{"recode.class_recovery.node_identity.v1"};
            append_identity_component(expected_node_material,
                                      model.functions[entry.function_index].function_anchor);
            append_identity_integer(expected_node_material, std::to_underlying(entry.kind));
            append_identity_component(expected_node_material, entry.canonical_identity);
            const auto expected_node_role = entry.kind == SemanticNodeKind::operation
                                                ? std::string_view{"operation"}
                                            : entry.kind == SemanticNodeKind::implicit_entry_port
                                                ? std::string_view{"implicit-entry-port"}
                                                : std::string_view{"value"};
            if (!entry.canonical_identity.starts_with(expected_node_role) ||
                !valid_identity_digest(entry.stable_anchor, "psm-node-sha256-v1-", expected_node_material) ||
                std::to_underlying(entry.stability) >
                    std::to_underlying(SemanticIdentityStability::absolute_fallback))
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Semantic node anchor fails canonical digest validation"));
            NodeAnchorProbe probe;
            if (!decode_identity_digest(entry.stable_anchor, "psm-node-sha256-v1-", probe.digest))
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Semantic node anchor has a malformed digest suffix"));
            probe.occurrence_index = index;
            node_anchor_probes.push_back(std::move(probe));
        }
        if (index > 0U) {
            const auto previous = model.occurrences.view(index - 1U);
            if (std::tie(previous.function_index, previous.kind, previous.local_id) >=
                std::tie(entry.function_index, entry.kind, entry.local_id))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument, "Semantic node index is not strictly sorted"));
        }
    }
    node_anchor_span.attribute("class_recovery.snapshot_codec.node_anchor_digests",
                               static_cast<std::int64_t>(node_anchor_probes.size()));
    // Sort fixed-width digest keys instead of building an allocating std::map of every anchor and preimage.
    // The prior map retained two strings and a tree node per occurrence, which dominated snapshot validation memory
    // for the whole-program model. Exact row material is reacquired only for equal SHA-256 values.
    cancellation.set_stage("validate_node_anchor_collisions");
    cancellation.checkpoint();
    std::ranges::sort(node_anchor_probes, [](const NodeAnchorProbe& left, const NodeAnchorProbe& right) {
        return std::tie(left.digest, left.occurrence_index) < std::tie(right.digest, right.occurrence_index);
    });
    cancellation.checkpoint();
    for (std::size_t index = 1U; index < node_anchor_probes.size(); ++index) {
        cancellation.observe_row();
        const auto& previous_probe = node_anchor_probes[index - 1U];
        const auto& current_probe = node_anchor_probes[index];
        if (previous_probe.digest != current_probe.digest)
            continue;
        const auto previous = model.occurrences.view(previous_probe.occurrence_index);
        const auto current = model.occurrences.view(current_probe.occurrence_index);
        const bool same_canonical_material =
            model.functions[current.function_index].function_anchor ==
                model.functions[previous.function_index].function_anchor &&
            current.kind == previous.kind && current.canonical_identity == previous.canonical_identity;
        return std::unexpected(Error::make(
            DiagnosticCode::invalid_argument,
            same_canonical_material
                ? "Semantic node identity directory contains a duplicate canonical anchor"
                : "Semantic node identity directory contains a digest collision"));
    }
    std::vector<NodeAnchorProbe>{}.swap(node_anchor_probes);
    node_anchor_span.result("ok");
    const bool uses_implicit_entry_ports = model.rule_set_version == "program-semantic-model.rules.v52" ||
                                           model.rule_set_version == "program-semantic-model.rules.v51" ||
                                           model.rule_set_version == "program-semantic-model.rules.v50" ||
                                           model.rule_set_version == "program-semantic-model.rules.v49" ||
                                           model.rule_set_version == "program-semantic-model.rules.v48" ||
                                          model.rule_set_version == "program-semantic-model.rules.v47" ||
                                          model.rule_set_version == "program-semantic-model.rules.v46" ||
                                          model.rule_set_version == "program-semantic-model.rules.v45" ||
                                          model.rule_set_version == "program-semantic-model.rules.v44" ||
                                          model.rule_set_version == "program-semantic-model.rules.v43" ||
                                          model.rule_set_version == "program-semantic-model.rules.v42" ||
                                          model.rule_set_version == "program-semantic-model.rules.v41" ||
                                          model.rule_set_version == "program-semantic-model.rules.v40" ||
                                          model.rule_set_version == "program-semantic-model.rules.v39" ||
                                          model.rule_set_version == "program-semantic-model.rules.v38" ||
                                          model.rule_set_version == "program-semantic-model.rules.v37";
    if (!uses_implicit_entry_ports &&
        (!model.implicit_entry_ports.empty() || !model.implicit_entry_port_address_spaces.empty()))
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument,
            "Implicit-entry port facts require the semantic rule set that defines symbolic entry ports"));
    for (std::size_t index = 0U; index < model.implicit_entry_port_address_spaces.size(); ++index) {
        const auto& address_space = model.implicit_entry_port_address_spaces[index];
        if (address_space.empty() ||
            (index > 0U && model.implicit_entry_port_address_spaces[index - 1U] >= address_space))
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                "Implicit-entry address-space names must be nonempty, unique, and canonically sorted"));
    }
    std::size_t implicit_entry_port_index{};
    for (std::uint32_t occurrence_index = 0U; occurrence_index < model.occurrences.size(); ++occurrence_index) {
        const auto occurrence = model.occurrences[occurrence_index];
        if (occurrence.kind != SemanticNodeKind::implicit_entry_port)
            continue;
        if (!uses_implicit_entry_ports || implicit_entry_port_index >= model.implicit_entry_ports.size())
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                "A symbolic entry-port occurrence is missing its exact storage fact"));
        const auto port_result = model.implicit_entry_ports.read(implicit_entry_port_index++);
        if (!port_result)
            return std::unexpected(port_result.error());
        const auto& port = *port_result;
        if (port.occurrence_index != occurrence_index || port.storage_size == 0U ||
            port.storage_size > std::numeric_limits<std::uint32_t>::max() ||
            port.address_space_index >= model.implicit_entry_port_address_spaces.size())
            return std::unexpected(Error::make(
                DiagnosticCode::invalid_argument,
                "Implicit-entry storage facts are missing, duplicated, or outside the canonical space table"));
        std::string expected_port_identity{"implicit-entry-port.v1"};
        append_identity_component(expected_port_identity,
                                  model.implicit_entry_port_address_spaces[port.address_space_index]);
        append_identity_integer(expected_port_identity, port.storage_offset);
        append_identity_integer(expected_port_identity, port.storage_size);
        if (occurrence.kind != SemanticNodeKind::implicit_entry_port ||
            occurrence.occurrence_index != occurrence_index || occurrence.canonical_identity != expected_port_identity)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                "Implicit-entry storage fact disagrees with its stable semantic node identity"));
    }
    if (implicit_entry_port_index != model.implicit_entry_ports.size())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
            "Implicit-entry storage table contains an orphan or unordered fact"));
    std::set<std::pair<std::uint32_t, GlobalDfgId>> cfg_edge_keys;
    struct CfgEdgeAnchorProbe final {
        /// Process-local hash used only to group equal stable-anchor strings during this validation pass.
        std::size_t anchor_hash{};
        /// Dense row ordinal used to re-read owning views only when a hash group needs exact comparison.
        std::size_t edge_index{};
    };
    // Keep the collision index to two machine words per edge. Owning every digest as a map key would duplicate
    // page-backed identity text and materially increase snapshot-validation peak memory on large programs.
    std::vector<CfgEdgeAnchorProbe> cfg_edge_anchor_probes;
    cfg_edge_anchor_probes.reserve(model.cfg_edge_identities.size());
    for (const auto edge_index : cancellable_indexes(model.cfg_edge_identities.size(), cancellation)) {
        const auto edge = model.cfg_edge_identities.view(edge_index);
        if (edge.function_index >= model.functions.size() || edge.local_id == 0U ||
            edge.stable_anchor.empty() || edge.canonical_identity.empty() ||
            std::to_underlying(edge.stability) > std::to_underlying(SemanticIdentityStability::absolute_fallback) ||
            !cfg_edge_keys.emplace(edge.function_index, edge.local_id).second ||
            !edge.canonical_identity.starts_with("edge"))
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Semantic CFG edge identity is invalid or duplicated"));
        std::string expected_edge_material{"recode.class_recovery.cfg_edge.v1"};
        append_identity_component(expected_edge_material,
                                  model.functions[edge.function_index].function_anchor);
        append_identity_component(expected_edge_material, edge.canonical_identity);
        if (!valid_identity_digest(edge.stable_anchor, "psm-cfg-edge-sha256-v1-", expected_edge_material))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic CFG edge anchor fails canonical digest validation"));
        cfg_edge_anchor_probes.push_back(
            CfgEdgeAnchorProbe{std::hash<std::string_view>{}(edge.stable_anchor), edge_index});
    }
    // Page-backed text views own their selected strings, so no view-backed string_view may outlive the loop
    // iteration that produced it. Sort compact row handles, then reacquire both owning views for exact comparison.
    cancellation.set_stage("validate_cfg_edge_anchor_collisions");
    cancellation.checkpoint();
    std::ranges::sort(cfg_edge_anchor_probes, [](const CfgEdgeAnchorProbe& left,
                                                const CfgEdgeAnchorProbe& right) {
        return std::tie(left.anchor_hash, left.edge_index) < std::tie(right.anchor_hash, right.edge_index);
    });
    cancellation.checkpoint();
    for (std::size_t group_begin = 0U; group_begin < cfg_edge_anchor_probes.size();) {
        auto group_end = group_begin + 1U;
        while (group_end < cfg_edge_anchor_probes.size() &&
               cfg_edge_anchor_probes[group_end].anchor_hash ==
                   cfg_edge_anchor_probes[group_begin].anchor_hash)
            ++group_end;
        for (auto current_index = group_begin; current_index < group_end; ++current_index) {
            cancellation.observe_row();
            const auto current = model.cfg_edge_identities.view(cfg_edge_anchor_probes[current_index].edge_index);
            for (auto previous_index = group_begin; previous_index < current_index; ++previous_index) {
                cancellation.observe_row();
                const auto previous = model.cfg_edge_identities.view(cfg_edge_anchor_probes[previous_index].edge_index);
                if (current.stable_anchor != previous.stable_anchor)
                    continue;
                const bool same_canonical_material =
                    model.functions[current.function_index].function_anchor ==
                        model.functions[previous.function_index].function_anchor &&
                    current.canonical_identity == previous.canonical_identity;
                return std::unexpected(Error::make(
                    DiagnosticCode::invalid_argument,
                    same_canonical_material
                        ? "Semantic CFG edge directory contains a duplicate canonical anchor"
                        : "Semantic CFG edge directory contains a digest collision"));
            }
        }
        group_begin = group_end;
    }
    std::vector<CfgEdgeAnchorProbe>{}.swap(cfg_edge_anchor_probes);
    std::map<std::string, std::string, std::less<>> global_storage_material_by_anchor;
    std::set<std::string, std::less<>> global_storage_canonical_materials;
    for (const auto storage_index : cancellable_indexes(model.global_storage_identities.size(), cancellation)) {
        const auto storage = model.global_storage_identities.view(storage_index);
        if (storage.memory_space.empty() || storage.size_bytes == 0U ||
            storage.absolute_start > std::numeric_limits<std::uint64_t>::max() - storage.size_bytes ||
            storage.module_identity.has_value() != storage.module_relative_start.has_value() ||
            storage.stable_anchor.empty() || storage.canonical_identity.empty() ||
            std::to_underlying(storage.stability) >
                std::to_underlying(SemanticIdentityStability::absolute_fallback) ||
            !valid_identity_digest(storage.stable_anchor, "psm-global-storage-sha256-v1-",
                                   storage.canonical_identity) ||
            !global_storage_canonical_materials.insert(std::string{storage.canonical_identity}).second)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic global-storage identity is invalid or duplicated"));
        if (storage.module_identity) {
            const auto module = std::ranges::find(model.source_manifest.modules, *storage.module_identity,
                                                  &SemanticModuleImageMapping::module_identity);
            if (module == model.source_manifest.modules.end() ||
                module->load_base.space.name() != storage.memory_space ||
                *storage.module_relative_start > module->image_size ||
                storage.size_bytes > module->image_size - *storage.module_relative_start ||
                module->load_base.offset > std::numeric_limits<std::uint64_t>::max() -
                                               *storage.module_relative_start ||
                storage.absolute_start != module->load_base.offset + *storage.module_relative_start ||
                storage.stability != SemanticIdentityStability::canonical)
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Semantic global-storage range disagrees with its module mapping"));
        } else if (storage.memory_space != "ram" || storage.module_relative_start ||
                   storage.stability != SemanticIdentityStability::absolute_fallback) {
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Unmapped semantic global storage must use an absolute RAM range"));
        }
        std::string expected_storage_material{"recode.class_recovery.global_storage.v1"};
        if (storage.module_identity) {
            const auto module = std::ranges::find(model.source_manifest.modules, *storage.module_identity,
                                                  &SemanticModuleImageMapping::module_identity);
            append_identity_component(expected_storage_material, "module-relative");
            append_identity_component(expected_storage_material, storage.module_identity.value());
            append_identity_component(expected_storage_material, module->image_content_id);
            append_identity_component(expected_storage_material, storage.memory_space);
            append_identity_integer(expected_storage_material, *storage.module_relative_start);
        } else {
            append_identity_component(expected_storage_material, "absolute-ram");
            append_identity_component(expected_storage_material, storage.memory_space);
            append_identity_integer(expected_storage_material, storage.absolute_start);
        }
        append_identity_integer(expected_storage_material, storage.size_bytes);
        if (storage.canonical_identity != expected_storage_material)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic global-storage preimage disagrees with its range fields"));
        for (const auto access_index : cancellable_indexes(storage.access_operation_occurrences.size(), cancellation)) {
            const auto occurrence_index = storage.access_operation_occurrences[access_index];
            if (occurrence_index >= model.occurrences.size() ||
                model.occurrences[occurrence_index].kind != SemanticNodeKind::operation ||
                (access_index > 0U && storage.access_operation_occurrences[access_index - 1U] >= occurrence_index))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                                                   "Semantic global-storage source operations are invalid or unsorted"));
        }
        const auto [previous, inserted] = global_storage_material_by_anchor.emplace(
            std::string{storage.stable_anchor}, std::string{storage.canonical_identity});
        if (!inserted)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                previous->second == storage.canonical_identity
                    ? "Semantic global-storage directory contains a duplicate canonical anchor"
                    : "Semantic global-storage directory contains a digest collision"));
    }
    const auto exact_group_member_count = static_cast<std::uint64_t>(model.exact_value_group_members.size());
    std::uint64_t expected_exact_group_member_offset{};
    for (const auto index : cancellable_indexes(model.exact_value_groups.size(), cancellation)) {
        const auto group_result = model.exact_value_groups.read(index);
        if (!group_result)
            return std::unexpected(group_result.error());
        const auto& group = *group_result;
        if (group.id != index || group.member_offset != expected_exact_group_member_offset ||
            group.member_count < 2U ||
            group.member_offset > exact_group_member_count ||
            group.member_count > exact_group_member_count - group.member_offset)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Exact-value group IDs or member ranges are not canonical"));
        const auto members = semantic_exact_value_group_members(model, group);
        if (!std::ranges::is_sorted(members) || std::ranges::adjacent_find(members) != members.end())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Exact-value group members are not sorted and unique"));
        for (const auto member : cancellable_rows(members, cancellation)) {
            if (member >= model.occurrences.size() ||
                model.occurrences[member].exact_value_group != group.id)
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument, "Exact-value group contains an invalid member"));
        }
        expected_exact_group_member_offset += group.member_count;
    }
    if (expected_exact_group_member_offset != exact_group_member_count)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Exact-value member arena contains unreferenced rows"));
    const auto semantic_domain_member_count = static_cast<std::uint64_t>(model.semantic_domain_members.size());
    const auto semantic_domain_rule_count = static_cast<std::uint64_t>(model.semantic_domain_rules.size());
    std::uint64_t expected_semantic_domain_member_offset{};
    std::uint64_t expected_semantic_domain_rule_offset{};
    for (const auto index : cancellable_indexes(model.semantic_domains.size(), cancellation)) {
        const auto domain_result = model.semantic_domains.read(index);
        if (!domain_result)
            return std::unexpected(domain_result.error());
        const auto& domain = *domain_result;
        if (domain.id != index || domain.member_offset != expected_semantic_domain_member_offset ||
            domain.member_count < 2U || domain.member_offset > semantic_domain_member_count ||
            domain.member_count > semantic_domain_member_count - domain.member_offset ||
            domain.rule_offset != expected_semantic_domain_rule_offset || domain.rule_count == 0U ||
            domain.rule_offset > semantic_domain_rule_count ||
            domain.rule_count > semantic_domain_rule_count - domain.rule_offset)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic-domain IDs or flat member/rule ranges are not canonical"));
        const auto members = semantic_domain_members(model, domain);
        const auto rules = semantic_domain_rule_kinds(model, domain);
        if (!std::ranges::is_sorted(members) || std::ranges::adjacent_find(members) != members.end() ||
            !std::ranges::is_sorted(rules) || std::ranges::adjacent_find(rules) != rules.end() ||
            std::ranges::any_of(rules, [](SemanticDomainRuleKind rule) {
                return semantic_domain_rule_name(rule).empty();
            }))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic-domain members or rule codes are not canonical"));
        for (const auto member : cancellable_rows(members, cancellation)) {
            if (member >= model.occurrences.size() || model.occurrences[member].semantic_domain != domain.id)
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument, "Semantic domain contains an invalid member"));
        }
        expected_semantic_domain_member_offset += domain.member_count;
        expected_semantic_domain_rule_offset += domain.rule_count;
    }
    if (expected_semantic_domain_member_offset != semantic_domain_member_count ||
        expected_semantic_domain_rule_offset != semantic_domain_rule_count)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic-domain member or rule arena contains unreferenced rows"));
    std::set<std::string, std::less<>> abstract_region_identities;
    for (const auto index : cancellable_indexes(model.abstract_regions.size(), cancellation)) {
        const auto region = model.abstract_regions.view(index);
        const bool addressed = region.kind == SemanticAbstractRegionKind::absolute_storage ||
                               region.kind == SemanticAbstractRegionKind::thread_local_template;
        const bool scoped_frame = region.kind == SemanticAbstractRegionKind::stack_frame;
        const bool valid_coordinates =
            (region.kind == SemanticAbstractRegionKind::unknown_external && !region.has_address &&
             !region.function_scope && region.open_world) ||
            (addressed && region.has_address && !region.address_space.empty() &&
             !region.function_scope && region.open_world && region.lifetime_epoch == 0U) ||
            (scoped_frame && !region.has_address && region.function_scope &&
             *region.function_scope < model.functions.size() && !region.open_world);
        if (region.id != index ||
            !valid_digest_label(region.stable_identity, "psm-region-sha256-v1-") || !valid_coordinates ||
            std::to_underlying(region.kind) > std::to_underlying(SemanticAbstractRegionKind::stack_frame) ||
            !abstract_region_identities.emplace(region.stable_identity).second)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Abstract-region identity or origin coordinates are invalid"));
    }
    for (const auto index : cancellable_indexes(model.object_groups.size(), cancellation)) {
        const auto& object = model.object_groups[index];
        if (object.id != index)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Object-group IDs are not dense"));
        for (const auto root : cancellable_rows(object.root_occurrences, cancellation)) {
            if (root >= model.occurrences.size())
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument, "Object group contains an invalid root"));
        }
        for (const auto field : cancellable_rows(object.field_indexes, cancellation)) {
            if (field >= model.fields.size() || model.fields[field].owner_group != object.id)
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument, "Object group contains an invalid field reference"));
        }
        for (const auto state_fact : cancellable_rows(object.memory_state_fact_indexes, cancellation)) {
            if (state_fact >= model.memory_state_facts.size() ||
                model.memory_state_facts[state_fact].owner_group != object.id)
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Object group contains an invalid memory-state fact reference"));
        }
        for (const auto related : cancellable_rows(object.related_object_groups, cancellation)) {
            if (related >= model.object_groups.size())
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument, "Object group contains an invalid related group"));
        }
        if (object.observed_layout_shape && *object.observed_layout_shape >= model.observed_layout_shapes.size())
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Object group references a missing observed-layout shape"));
        if (object.abstract_region && *object.abstract_region >= model.abstract_regions.size())
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Object group references a missing abstract memory region"));
        if (object.origin) {
            const auto& origin = *object.origin;
            const bool addressed = origin.kind == SemanticObjectOriginKind::absolute_storage ||
                                   origin.kind == SemanticObjectOriginKind::thread_local_storage;
            const bool valid_coordinates =
                (addressed && origin.address && !origin.address->space.name().empty() && !origin.function_scope) ||
                (origin.kind == SemanticObjectOriginKind::stack_frame && !origin.address &&
                 origin.function_scope && *origin.function_scope < model.functions.size()) ||
                (origin.kind == SemanticObjectOriginKind::unknown && !origin.address && !origin.function_scope);
            if (!valid_coordinates ||
                std::to_underlying(origin.kind) > std::to_underlying(SemanticObjectOriginKind::stack_frame) ||
                std::to_underlying(origin.strength) > std::to_underlying(SemanticEvidenceStrength::unknown))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument, "Object group contains an invalid storage origin"));
        }
        if (object.stack_activation_ambiguous &&
            (!object.origin || object.origin->kind != SemanticObjectOriginKind::stack_frame))
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                "Recursive activation ambiguity is valid only for a stack-frame object view"));
    }
    const auto points_to_support_count = static_cast<std::uint64_t>(model.points_to_support_occurrences.size());
    std::uint64_t expected_points_to_support_offset{};
    for (const auto& fact : cancellable_rows(model.points_to_facts, cancellation)) {
        if (fact.support_occurrence_offset != expected_points_to_support_offset ||
            fact.support_occurrence_offset > points_to_support_count ||
            fact.support_occurrence_count > points_to_support_count - fact.support_occurrence_offset)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                "Points-to support ranges must form a contiguous, in-bounds canonical arena"));
        const auto supports = semantic_points_to_supports(model, fact);
        if (fact.pointer_occurrence >= model.occurrences.size() ||
            !is_semantic_value_node_kind(model.occurrences[fact.pointer_occurrence].kind) ||
            fact.region_id >= model.abstract_regions.size() ||
            (fact.target_object_group &&
             (*fact.target_object_group >= model.object_groups.size() ||
              model.object_groups[*fact.target_object_group].abstract_region != fact.region_id)) ||
            (fact.context_id != std::numeric_limits<std::uint32_t>::max() &&
             fact.context_id >= model.contexts.size()) ||
            std::to_underlying(fact.strength) > std::to_underlying(SemanticEvidenceStrength::unknown) ||
            fact.support_occurrence_count != supports.size() ||
            !std::ranges::is_sorted(supports) ||
            std::ranges::adjacent_find(supports) != supports.end() ||
            std::ranges::any_of(supports, [&](std::uint32_t support) {
                return support >= model.occurrences.size();
            }) ||
            (model.abstract_regions.view(fact.region_id).kind == SemanticAbstractRegionKind::unknown_external &&
             (!fact.target_set_open || fact.strength == SemanticEvidenceStrength::must)))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Points-to fact has an invalid pointer, target, context, or certainty"));
        expected_points_to_support_offset += fact.support_occurrence_count;
    }
    if (expected_points_to_support_offset != points_to_support_count)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
            "Points-to support arena contains unreferenced trailing provenance rows"));
    if (model.pending_dependencies.empty()) {
        if (!model.pending_dependency_session_identity.empty() ||
            model.pending_dependency_drain_restores_completeness)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                "An empty dependency worklist cannot retain a session or a completion-restoration claim"));
    } else if (model.pending_dependency_session_identity.empty()) {
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument,
            "A pending dependency worklist must retain its pinned query-session identity"));
    }
    if (model.pending_use_observation_relation_index) {
        if (*model.pending_use_observation_relation_index >= model.relations.size() ||
            std::ranges::none_of(model.frontiers, [](const SemanticFrontier& frontier) {
                return frontier.reason == "use_observation_relation_budget";
            }))
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                "Relation-use continuation cursor is outside its source table or has no frontier"));
    } else if (model.pending_use_observation_drain_restores_completeness ||
               std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
                   return frontier.reason == "use_observation_relation_budget";
               })) {
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
            "Relation-use continuation metadata is present without a pending cursor"));
    }
    for (const auto& dependency : cancellable_rows(model.pending_dependencies, cancellation)) {
        if (dependency.source_pointer_occurrence >= model.occurrences.size() ||
            !is_semantic_value_node_kind(model.occurrences[dependency.source_pointer_occurrence].kind) ||
            dependency.source_region_id >= model.abstract_regions.size() ||
            (dependency.source_target_object_group &&
             (*dependency.source_target_object_group >= model.object_groups.size() ||
              model.object_groups[*dependency.source_target_object_group].abstract_region !=
                  dependency.source_region_id)) ||
            (dependency.source_context_id != std::numeric_limits<std::uint32_t>::max() &&
             dependency.source_context_id >= model.contexts.size()) ||
            dependency.relation_index >= model.relations.size() ||
            dependency.destination_occurrence >= model.occurrences.size() ||
            !is_semantic_value_node_kind(model.occurrences[dependency.destination_occurrence].kind) ||
            (dependency.context_id != std::numeric_limits<std::uint32_t>::max() &&
             dependency.context_id >= model.contexts.size()) ||
            (dependency.memory_epoch_fact_index &&
             *dependency.memory_epoch_fact_index >= model.memory_state_facts.size()) ||
            std::to_underlying(dependency.source_strength) >
                std::to_underlying(SemanticEvidenceStrength::unknown) ||
            std::to_underlying(dependency.role) > std::to_underlying(SemanticUseRole::callback_event) ||
            (dependency.bit_demand && dependency.bit_demand->begin_bit >= dependency.bit_demand->end_bit))
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                "Pending dependency contains an invalid source, destination, relation, context, or range"));

        const auto relation = model.relations.view(dependency.relation_index);
        // Restrict resumable rows to the exact relation families and full-width contracts the builder can schedule.
        const bool forward_direction = relation.source_occurrence == dependency.source_pointer_occurrence &&
                                       relation.destination_occurrence == dependency.destination_occurrence;
        const bool reversed_exact_relation = relation.kind == SemanticRelationKind::exact_bits &&
            relation.destination_occurrence == dependency.source_pointer_occurrence &&
            relation.source_occurrence == dependency.destination_occurrence;
        const bool address_adjustment = relation.kind == SemanticRelationKind::address_expression &&
                                        relation.byte_displacement.has_value();
        const bool full_value_inclusion =
            (relation.kind == SemanticRelationKind::exact_bits ||
             relation.kind == SemanticRelationKind::call_argument ||
             relation.kind == SemanticRelationKind::call_return ||
             relation.kind == SemanticRelationKind::memory_value) &&
            relation.source_bits && relation.destination_bits &&
            relation.source_bits->begin_bit == 0U && relation.destination_bits->begin_bit == 0U &&
            relation.source_bits->end_bit != 0U &&
            relation.source_bits->end_bit == relation.destination_bits->end_bit;
        const auto expected_context = dependency.source_context_id == std::numeric_limits<std::uint32_t>::max()
                                          ? relation.context_id : dependency.source_context_id;
        if ((!forward_direction && !reversed_exact_relation) || (!address_adjustment && !full_value_inclusion) ||
            dependency.bit_demand != relation.source_bits || dependency.context_id != expected_context ||
            !std::ranges::any_of(model.points_to_facts, [&](const SemanticPointsToFactRow& fact) {
                return fact.pointer_occurrence == dependency.source_pointer_occurrence &&
                       fact.region_id == dependency.source_region_id &&
                       fact.target_object_group == dependency.source_target_object_group &&
                       fact.context_id == dependency.source_context_id &&
                       fact.strength == dependency.source_strength &&
                       fact.target_set_open == dependency.source_target_set_open &&
                       fact.byte_displacement == dependency.source_byte_displacement;
            }))
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                "Pending dependency does not resolve to its source membership and directed relation"));
        if (dependency.memory_epoch_fact_index) {
            const auto& epoch = model.memory_state_facts[*dependency.memory_epoch_fact_index];
            if (relation.kind != SemanticRelationKind::memory_value || !relation.boundary_occurrence ||
                epoch.access_operation_occurrence != *relation.boundary_occurrence ||
                (dependency.context_id != std::numeric_limits<std::uint32_t>::max() &&
                 epoch.context_id != std::numeric_limits<std::uint32_t>::max() &&
                 epoch.context_id != dependency.context_id))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                    "Pending dependency memory epoch does not match its memory-value relation"));
        }
    }
    for (const auto& fact : cancellable_rows(model.escape_facts, cancellation)) {
        if (fact.region_id >= model.abstract_regions.size() ||
            fact.pointer_occurrence >= model.occurrences.size() ||
            model.occurrences[fact.pointer_occurrence].kind != SemanticNodeKind::value ||
            (fact.boundary_occurrence && *fact.boundary_occurrence >= model.occurrences.size()) ||
            (fact.context_id != std::numeric_limits<std::uint32_t>::max() &&
             fact.context_id >= model.contexts.size()) ||
            std::to_underlying(fact.sink) > std::to_underlying(SemanticEscapeSink::callback_capture) ||
            std::to_underlying(fact.strength) > std::to_underlying(SemanticEvidenceStrength::unknown) ||
            ((fact.sink == SemanticEscapeSink::global_storage ||
              fact.sink == SemanticEscapeSink::thread_local_storage ||
              fact.sink == SemanticEscapeSink::function_return ||
              fact.sink == SemanticEscapeSink::unknown_call_argument) && !fact.boundary_occurrence))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Escape fact has an invalid region, pointer, sink, or context"));
        if (fact.boundary_occurrence &&
            model.occurrences[*fact.boundary_occurrence].kind != SemanticNodeKind::operation)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Escape boundary does not reference an operation occurrence"));
    }
    /// Orders shape fields with the same coordinate tuple used by the producer's canonical slot map.
    /// @param field Descriptor to reduce to its stable byte/bit/stride slot identity.
    /// @return Owning tuple suitable for strict canonical-order validation.
    const auto observed_slot_key = [](const SemanticObservedLayoutField& field) {
        return std::tuple{field.byte_offset, field.access_width_bytes, field.logical_bits.has_value(),
                          field.logical_bits ? field.logical_bits->begin_bit : 0U,
                          field.logical_bits ? field.logical_bits->end_bit : 0U,
                          field.bit_mappings, field.index_strides};
    };
    for (const auto index : cancellable_indexes(model.observed_layout_shapes.size(), cancellation)) {
        const auto shape = model.observed_layout_shapes.view(index);
        if (shape.id != index || shape.fields.empty() || shape.object_groups.empty() ||
            !std::ranges::is_sorted(shape.object_groups) ||
            std::ranges::adjacent_find(shape.object_groups) != shape.object_groups.end() ||
            !std::ranges::is_sorted(shape.support_field_indexes) ||
            std::ranges::adjacent_find(shape.support_field_indexes) != shape.support_field_indexes.end())
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Observed-layout shape identity or membership is not canonical"));
        for (const auto object_group : cancellable_rows(shape.object_groups, cancellation)) {
            if (object_group >= model.object_groups.size() ||
                model.object_groups[object_group].observed_layout_shape != shape.id)
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Observed-layout shape has an invalid object-group member"));
        }
        using ObservedSlotKey = std::tuple<std::int64_t, std::uint32_t, bool, std::uint32_t, std::uint32_t,
                                           std::vector<SemanticBitRangeMapping>, std::vector<std::int64_t>>;
        std::map<ObservedSlotKey, SemanticObservedLayoutField> expected_slots;
        std::vector<std::uint32_t> expected_support_fields;
        bool expected_complete = true;
        // Rebuild the compact signature from source field rows so a snapshot cannot invent unsupported slots.
        for (const auto object_group : cancellable_rows(shape.object_groups, cancellation)) {
            const auto& object = model.object_groups[object_group];
            expected_complete = expected_complete && !object.incomplete;
            for (const auto field_index : cancellable_rows(object.field_indexes, cancellation)) {
                if (field_index >= model.fields.size())
                    return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                       "Observed-layout member references a missing field row"));
                const auto& source = model.fields[field_index];
                std::vector<std::int64_t> strides;
                strides.reserve(source.address_terms.size());
                for (const auto& term : cancellable_rows(source.address_terms, cancellation))
                    strides.push_back(term.stride_bytes);
                std::ranges::sort(strides);
                const bool has_bits = source.logical_bits.has_value();
                const auto begin_bit = has_bits ? source.logical_bits->begin_bit : 0U;
                const auto end_bit = has_bits ? source.logical_bits->end_bit : 0U;
                const ObservedSlotKey key{source.byte_offset, source.access_width_bytes, has_bits,
                                          begin_bit, end_bit, source.bit_mappings, strides};
                auto [slot, inserted] = expected_slots.try_emplace(key);
                auto& descriptor = slot->second;
                if (inserted) {
                    descriptor.byte_offset = source.byte_offset;
                    descriptor.access_width_bytes = source.access_width_bytes;
                    descriptor.logical_bits = source.logical_bits;
                    descriptor.bit_mappings = source.bit_mappings;
                    descriptor.index_strides = std::move(strides);
                }
                descriptor.read_observed = descriptor.read_observed || !source.is_write;
                descriptor.write_observed = descriptor.write_observed || source.is_write;
                if (source.content_occurrence) {
                    for (const auto& evidence : cancellable_rows(model.type_evidence, cancellation))
                        if (evidence.subject_occurrence == *source.content_occurrence &&
                            !evidence.has_explicit_subject_bits())
                            descriptor.value_kinds.push_back(evidence.kind);
                }
                expected_support_fields.push_back(field_index);
            }
        }
        std::ranges::sort(expected_support_fields);
        expected_support_fields.erase(std::unique(expected_support_fields.begin(), expected_support_fields.end()),
                                      expected_support_fields.end());
        std::vector<SemanticObservedLayoutField> expected_descriptors;
        expected_descriptors.reserve(expected_slots.size());
        for (auto& [key, descriptor] : cancellable_rows(expected_slots, cancellation)) {
            static_cast<void>(key);
            std::ranges::sort(descriptor.value_kinds);
            descriptor.value_kinds.erase(std::unique(descriptor.value_kinds.begin(), descriptor.value_kinds.end()),
                                         descriptor.value_kinds.end());
            expected_descriptors.push_back(std::move(descriptor));
        }
        const bool support_fields_match =
            std::ranges::equal(expected_support_fields, shape.support_field_indexes);
        const bool fields_match = expected_descriptors.size() == shape.fields.size() &&
            std::ranges::all_of(cancellable_indexes(shape.fields.size(), cancellation),
                [&](std::size_t field_index) {
                    return expected_descriptors[field_index] == shape.field(field_index).to_value();
                });
        if (!support_fields_match || !fields_match || expected_complete != shape.all_member_groups_complete)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Observed-layout shape does not match its field provenance rows"));
        for (const auto field_index : cancellable_rows(shape.support_field_indexes, cancellation)) {
            if (field_index >= model.fields.size() ||
                !std::ranges::binary_search(shape.object_groups, model.fields[field_index].owner_group))
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Observed-layout shape has unsupported field provenance"));
        }
        for (const auto field_index : cancellable_indexes(shape.fields.size(), cancellation)) {
            const auto field = shape.field(field_index).to_value();
            if (field.access_width_bytes == 0U ||
                (field.logical_bits && field.logical_bits->begin_bit >= field.logical_bits->end_bit) ||
                !valid_bit_range_mappings(field.bit_mappings, field.logical_bits,
                                          field.access_width_bytes) ||
                !std::ranges::is_sorted(field.index_strides) ||
                !std::ranges::is_sorted(field.value_kinds) ||
                std::ranges::adjacent_find(field.value_kinds) != field.value_kinds.end() ||
                std::ranges::any_of(field.value_kinds, [](SemanticTypeKind kind) {
                    return std::to_underlying(kind) > std::to_underlying(SemanticTypeKind::boolean_value);
                }) ||
                (!field.read_observed && !field.write_observed))
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Observed-layout shape contains an invalid field descriptor"));
            if (field_index > 0U &&
                !(observed_slot_key(shape.field(field_index - 1U).to_value()) < observed_slot_key(field)))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                                                   "Observed-layout shape fields are duplicated or not canonically ordered"));
        }
    }
    for (const auto index : cancellable_indexes(model.fields.size(), cancellation)) {
        const auto& field = model.fields[index];
        if (field.owner_group >= model.object_groups.size() ||
            field.operation_occurrence >= model.occurrences.size() ||
            (field.content_occurrence && *field.content_occurrence >= model.occurrences.size()) ||
            (field.logical_bits && field.logical_bits->begin_bit >= field.logical_bits->end_bit) ||
            !valid_bit_range_mappings(field.bit_mappings, field.logical_bits,
                                      field.access_width_bytes) ||
            (field.context_id != std::numeric_limits<std::uint32_t>::max() &&
             field.context_id >= model.contexts.size()))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic field contains an invalid relation handle or range"));
        for (const auto& term : cancellable_rows(field.address_terms, cancellation)) {
            if (term.index_occurrence >= model.occurrences.size())
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument, "Semantic field contains an invalid address index"));
        }
        const bool has_projection_source = field.projection_source_field.has_value();
        const bool has_projection_call = field.projection_call_occurrence.has_value();
        const bool has_projection_actual = field.projection_actual_occurrence.has_value();
        const bool has_projection_displacement = field.projection_byte_displacement.has_value();
        if (has_projection_source || has_projection_call || has_projection_actual || has_projection_displacement) {
            if (!has_projection_source || !has_projection_call || !has_projection_actual ||
                !has_projection_displacement ||
                *field.projection_source_field >= index ||
                *field.projection_call_occurrence >= model.occurrences.size() ||
                *field.projection_actual_occurrence >= model.occurrences.size() ||
                model.occurrences[*field.projection_call_occurrence].kind != SemanticNodeKind::operation) {
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Projected field provenance is incomplete or invalid"));
            }
            const auto& source = model.fields[*field.projection_source_field];
            const auto displacement = *field.projection_byte_displacement;
            const bool overflows = (displacement > 0 && source.byte_offset >
                                        std::numeric_limits<std::int64_t>::max() - displacement) ||
                                   (displacement < 0 && source.byte_offset <
                                        std::numeric_limits<std::int64_t>::min() - displacement);
            const auto caller_function = model.occurrences[*field.projection_call_occurrence].function_index;
            const auto& caller_roots = model.object_groups[field.owner_group].root_occurrences;
            const auto& source_roots = model.object_groups[source.owner_group].root_occurrences;
            const auto projected_context_includes = [&](std::uint32_t actual_context,
                                                        std::uint32_t required_context) {
                constexpr auto no_context = std::numeric_limits<std::uint32_t>::max();
                if (required_context == no_context || actual_context == required_context)
                    return true;
                if (actual_context >= model.contexts.size() || required_context >= model.contexts.size())
                    return false;
                const auto actual_fact = model.contexts.view(actual_context);
                return std::ranges::find(actual_fact.conjunctive_contexts, required_context) !=
                       actual_fact.conjunctive_contexts.end();
            };
            const auto matching_binding = std::ranges::find_if(model.relations, [&](const auto& relation) {
                return relation.kind == SemanticRelationKind::call_argument &&
                       relation.boundary_occurrence == field.projection_call_occurrence &&
                       projected_context_includes(field.context_id, relation.context_id) &&
                       relation.source_occurrence == *field.projection_actual_occurrence &&
                       relation.source_occurrence < model.occurrences.size() &&
                       relation.destination_occurrence < model.occurrences.size() &&
                       std::ranges::any_of(
                           caller_roots,
                           [&](std::uint32_t root) {
                           return model.occurrences[root].function_index == caller_function &&
                                  model.occurrences[relation.source_occurrence].function_index == caller_function;
                       }) &&
                       std::ranges::any_of(
                           source_roots,
                           [&](std::uint32_t root) {
                           return root == relation.destination_occurrence &&
                                  model.occurrences[root].function_index ==
                                      model.occurrences[relation.destination_occurrence].function_index;
                       });
            });
            if (field.operation_occurrence != source.operation_occurrence ||
                field.access_width_bytes != source.access_width_bytes || field.logical_bits != source.logical_bits ||
                field.bit_mappings != source.bit_mappings ||
                field.is_write != source.is_write || overflows ||
                field.byte_offset != source.byte_offset + displacement || matching_binding == model.relations.end() ||
                !projected_context_includes(field.context_id, source.context_id) ||
                field.strength !=
                    static_cast<SemanticEvidenceStrength>(
                        std::max(std::to_underlying(source.strength), std::to_underlying(matching_binding->strength))))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                                                   "Projected field does not match its source observation and call route"));
        }
    }
    for (const auto index : cancellable_indexes(model.memory_state_facts.size(), cancellation)) {
        const auto& fact = model.memory_state_facts[index];
        const bool packed_field_state = fact.logical_bits.has_value() || !fact.bit_mappings.empty();
        const bool valid_context = fact.context_id == std::numeric_limits<std::uint32_t>::max() ||
                                   fact.context_id < model.contexts.size();
        const bool logical_range_in_bounds = !fact.logical_bits ||
            (fact.access_width_bytes <= std::numeric_limits<std::uint32_t>::max() / 8U &&
             fact.logical_bits->begin_bit < fact.logical_bits->end_bit &&
             fact.logical_bits->end_bit <= fact.access_width_bytes * 8U);
        bool has_matching_access_field{};
        if (fact.owner_group < model.object_groups.size()) {
            has_matching_access_field =
                std::ranges::any_of(model.object_groups[fact.owner_group].field_indexes, [&](std::uint32_t field) {
                    if (field >= model.fields.size())
                        return false;
                    const auto& observation = model.fields[field];
                    if (observation.operation_occurrence != fact.access_operation_occurrence)
                        return false;
                    return !packed_field_state ||
                           (observation.byte_offset == fact.byte_offset &&
                            observation.access_width_bytes == fact.access_width_bytes &&
                            observation.logical_bits == fact.logical_bits &&
                            observation.bit_mappings == fact.bit_mappings);
                });
        }
        if (fact.owner_group >= model.object_groups.size() || fact.access_width_bytes == 0U ||
            fact.access_width_bytes > std::numeric_limits<std::uint32_t>::max() / 8U ||
            fact.access_operation_occurrence >= model.occurrences.size() || !valid_context ||
            !logical_range_in_bounds ||
            !valid_bit_range_mappings(fact.bit_mappings, fact.logical_bits, fact.access_width_bytes) ||
            model.occurrences[fact.access_operation_occurrence].kind != SemanticNodeKind::operation ||
            std::to_underlying(fact.strength) > std::to_underlying(SemanticEvidenceStrength::unknown) ||
            fact.alternatives.empty() || !has_matching_access_field)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic memory-state fact has an invalid owner, access, or width"));

        std::optional<std::uint64_t> common_constant;
        bool all_alternatives_constant = true;
        bool all_packed_bits_mapped = true;
        bool all_byte_source_routes_mapped = true;
        std::vector<SemanticBitRange> selected_memory_ranges;
        if (!fact.bit_mappings.empty()) {
            for (const auto& mapping : cancellable_rows(fact.bit_mappings, cancellation))
                selected_memory_ranges.push_back(mapping.memory_bits);
        } else if (fact.logical_bits) {
            selected_memory_ranges.push_back(*fact.logical_bits);
        }
        for (const auto& alternative : cancellable_rows(fact.alternatives, cancellation)) {
            const auto access_function = fact.access_operation_occurrence < model.occurrences.size()
                                             ? model.occurrences[fact.access_operation_occurrence].function_index
                                             : std::numeric_limits<std::uint32_t>::max();
            std::set<std::uint32_t> remote_source_functions;
            bool every_source_has_valid_route = !alternative.sources.empty();
            const bool invocation_route_reaches_source = alternative.invocation_routes_complete &&
                !alternative.invocation_routes.empty() &&
                std::ranges::all_of(alternative.invocation_routes,
                    [&](const SemanticMemoryInvocationRoute& route) {
                        return route.binding_complete && route.call_occurrence &&
                               *route.call_occurrence < model.occurrences.size();
                    }) &&
                model.occurrences[*alternative.invocation_routes.front().call_occurrence].function_index ==
                    access_function &&
                std::ranges::all_of(std::views::iota(std::size_t{0U}, alternative.invocation_routes.size()), [&](std::size_t route_index) {
                    const auto& route = alternative.invocation_routes[route_index];
                    const bool exact_base_binding = route.caller_memory_base && route.callee_memory_base &&
                        route.caller_memory_base->size != 0U &&
                        route.caller_memory_base->size == route.callee_memory_base->size;
                    return exact_base_binding;
                });
            // A memory alternative can combine caller and callee STOREs. Each source stays in its own function and
            // must independently connect to the access through a durable call relation or the shared exact route.
            for (const auto& source : cancellable_rows(alternative.sources, cancellation)) {
                const auto source_function = source.source_operation_occurrence < model.occurrences.size()
                    ? model.occurrences[source.source_operation_occurrence].function_index
                    : std::numeric_limits<std::uint32_t>::max();
                const auto value_function = source.value_occurrence < model.occurrences.size()
                    ? model.occurrences[source.value_occurrence].function_index
                    : std::numeric_limits<std::uint32_t>::max();
                const bool source_handles_valid =
                    source.source_operation_occurrence < model.occurrences.size() &&
                    source.value_occurrence < model.occurrences.size() &&
                    model.occurrences[source.source_operation_occurrence].kind == SemanticNodeKind::operation &&
                    model.occurrences[source.value_occurrence].kind == SemanticNodeKind::value;
                const bool source_contexts_valid = std::ranges::all_of(source.context_ids, [&](std::uint32_t context) {
                    return context < model.contexts.size() &&
                           model.contexts.view(context).function_index == source_function;
                });
                const bool same_function_source = source_function == access_function &&
                                                  value_function == access_function;
                const bool cross_function_source = source_function != access_function &&
                    source_function == value_function &&
                    (invocation_route_reaches_source || std::ranges::any_of(model.relations,
                    [&](const SemanticRelationFact& relation) {
                    if (relation.kind != SemanticRelationKind::call_argument || !relation.boundary_occurrence ||
                        relation.source_occurrence >= model.occurrences.size() ||
                        relation.destination_occurrence >= model.occurrences.size() ||
                        *relation.boundary_occurrence >= model.occurrences.size() ||
                        model.occurrences[relation.source_occurrence].function_index != access_function ||
                        model.occurrences[relation.destination_occurrence].function_index != source_function ||
                        model.occurrences[*relation.boundary_occurrence].function_index != access_function ||
                        model.occurrences[*relation.boundary_occurrence].kind != SemanticNodeKind::operation ||
                        model.occurrences[*relation.boundary_occurrence].local_id >=
                            model.occurrences[fact.access_operation_occurrence].local_id)
                        return false;
                    const auto selected_targets =
                             std::ranges::find(model.indirect_call_targets, *relation.boundary_occurrence,
                        &SemanticIndirectCallTargetFact::call_occurrence);
                    // Direct-call argument relations have no indirect target row. If this is a CALLIND, however,
                    // the source function must be one of the candidates retained for that exact callsite.
                    return selected_targets == model.indirect_call_targets.end() ||
                           std::ranges::find(selected_targets->candidate_function_indexes, source_function) !=
                               selected_targets->candidate_function_indexes.end();
                }));
                every_source_has_valid_route = every_source_has_valid_route && source_handles_valid &&
                    source_contexts_valid && (same_function_source || cross_function_source);
                if (source_function != access_function && source_function < model.functions.size())
                    remote_source_functions.insert(source_function);
                if (!valid_memory_bit_mappings(source.source_bit_mappings, fact.access_width_bytes))
                    return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                       "Semantic memory-state source-bit route is invalid"));
            }
            // A linear invocation route may contain STORE origins in intermediate functions and one terminal writer.
            // Reconstruct that endpoint from route-call owners so valid multi-function compositions survive reload.
            std::set<std::uint32_t> route_caller_functions;
            for (const auto& route : cancellable_rows(alternative.invocation_routes, cancellation))
                if (route.call_occurrence && *route.call_occurrence < model.occurrences.size())
                    route_caller_functions.insert(model.occurrences[*route.call_occurrence].function_index);
            std::set<std::uint32_t> terminal_source_candidates;
            for (const auto source_function : cancellable_rows(remote_source_functions, cancellation))
                if (!route_caller_functions.contains(source_function))
                    terminal_source_candidates.insert(source_function);
            const auto terminal_source_function = terminal_source_candidates.size() == 1U
                ? *terminal_source_candidates.begin()
                : remote_source_functions.size() == 1U ? *remote_source_functions.begin()
                                                       : std::numeric_limits<std::uint32_t>::max();
            const bool remote_sources_follow_route =
                std::ranges::all_of(remote_source_functions, [&](std::uint32_t source_function) {
                    return route_caller_functions.contains(source_function) ||
                           source_function == terminal_source_function;
                });
            if (alternative.guard.empty() || alternative.sources.empty() ||
                std::to_underlying(alternative.strength) >
                    std::to_underlying(SemanticEvidenceStrength::unknown) || !every_source_has_valid_route)
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Semantic memory-state alternative has invalid provenance"));
            const bool same_function_route = remote_source_functions.empty();
            const auto source_function = remote_source_functions.size() == 1U
                ? *remote_source_functions.begin()
                : remote_source_functions.empty() ? access_function : terminal_source_function;
            bool invocation_bindings_valid = true;
            for (const auto route_index : cancellable_indexes(alternative.invocation_routes.size(), cancellation)) {
                const auto& route = alternative.invocation_routes[route_index];
                const bool has_caller_memory_base = route.caller_memory_base.has_value();
                const bool has_callee_memory_base = route.callee_memory_base.has_value();
                const bool has_caller_memory_offset = route.caller_memory_offset.has_value();
                const bool has_callee_memory_offset = route.callee_memory_offset.has_value();
                const bool exact_memory_base_binding = has_caller_memory_base && has_callee_memory_base &&
                    route.caller_memory_base->size != 0U &&
                    route.caller_memory_base->size == route.callee_memory_base->size;
                if (route.guard.empty() ||
                    has_caller_memory_base != has_callee_memory_base ||
                    (has_caller_memory_base && !exact_memory_base_binding) ||
                    has_caller_memory_offset != has_callee_memory_offset ||
                    (has_caller_memory_offset && !exact_memory_base_binding) ||
                    (route.call_occurrence &&
                     (*route.call_occurrence >= model.occurrences.size() ||
                      model.occurrences[*route.call_occurrence].kind != SemanticNodeKind::operation)) ||
                    (route.caller_context_id && !route.call_occurrence) ||
                    route.binding_complete != (route.call_occurrence.has_value() && exact_memory_base_binding)) {
                    invocation_bindings_valid = false;
                    break;
                }
                const auto expected_callee_function = route_index + 1U < alternative.invocation_routes.size()
                    ? (alternative.invocation_routes[route_index + 1U].call_occurrence &&
                               *alternative.invocation_routes[route_index + 1U].call_occurrence <
                                   model.occurrences.size()
                           ? model.occurrences[*alternative.invocation_routes[route_index + 1U].call_occurrence]
                                 .function_index
                           : std::numeric_limits<std::uint32_t>::max())
                    : source_function;
                if (!route.call_occurrence || expected_callee_function >= model.functions.size() ||
                    (route_index == 0U &&
                     model.occurrences[*route.call_occurrence].function_index != access_function)) {
                    if (route.binding_complete) {
                        invocation_bindings_valid = false;
                        break;
                    }
                    continue;
                }
                for (const auto relation_index : cancellable_rows(route.argument_relation_indexes, cancellation)) {
                    if (relation_index >= model.relations.size()) {
                        invocation_bindings_valid = false;
                        break;
                    }
                    const auto relation = model.relations.view(relation_index);
                    if (relation.kind != SemanticRelationKind::call_argument ||
                        relation.boundary_occurrence != route.call_occurrence ||
                        relation.source_occurrence >= model.occurrences.size() ||
                        relation.destination_occurrence >= model.occurrences.size() ||
                        model.occurrences[relation.source_occurrence].function_index !=
                            model.occurrences[*route.call_occurrence].function_index ||
                        model.occurrences[relation.destination_occurrence].function_index !=
                            expected_callee_function) {
                        invocation_bindings_valid = false;
                        break;
                    }
                    if (model.rule_set_version == "program-semantic-model.rules.v52" ||
                        model.rule_set_version == "program-semantic-model.rules.v51" ||
                        model.rule_set_version == "program-semantic-model.rules.v50" ||
                        model.rule_set_version == "program-semantic-model.rules.v49" ||
                        model.rule_set_version == "program-semantic-model.rules.v48" ||
                        model.rule_set_version == "program-semantic-model.rules.v47" ||
                        model.rule_set_version == "program-semantic-model.rules.v46" ||
                        model.rule_set_version == "program-semantic-model.rules.v45" ||
                        model.rule_set_version == "program-semantic-model.rules.v44" ||
                        model.rule_set_version == "program-semantic-model.rules.v43" ||
                        model.rule_set_version == "program-semantic-model.rules.v42" ||
                        model.rule_set_version == "program-semantic-model.rules.v41" ||
                        model.rule_set_version == "program-semantic-model.rules.v40" ||
                        model.rule_set_version == "program-semantic-model.rules.v39" ||
                        model.rule_set_version == "program-semantic-model.rules.v38" ||
                        model.rule_set_version == "program-semantic-model.rules.v37" ||
                        model.rule_set_version == "program-semantic-model.rules.v36" ||
                        model.rule_set_version == "program-semantic-model.rules.v35" ||
                        model.rule_set_version == "program-semantic-model.rules.v34" ||
                        model.rule_set_version == "program-semantic-model.rules.v33" ||
                        model.rule_set_version == "program-semantic-model.rules.v32" ||
                        model.rule_set_version == "program-semantic-model.rules.v31" ||
                        model.rule_set_version == "program-semantic-model.rules.v30" ||
                        model.rule_set_version == "program-semantic-model.rules.v29" ||
                        model.rule_set_version == "program-semantic-model.rules.v28" ||
                        model.rule_set_version == "program-semantic-model.rules.v27" ||
                        model.rule_set_version == "program-semantic-model.rules.v26") {
                        const auto full_width = route.caller_memory_base &&
                            route.caller_memory_base->size <= std::numeric_limits<std::uint64_t>::max() / 8U
                                ? std::optional<std::uint64_t>{route.caller_memory_base->size * 8U}
                                : std::nullopt;
                        if (!full_width || !relation.source_bits || !relation.destination_bits ||
                            relation.source_bits->begin_bit != 0U || relation.destination_bits->begin_bit != 0U ||
                            relation.source_bits->end_bit != *full_width ||
                            relation.destination_bits->end_bit != *full_width ||
                            relation.transformation != SemanticTransformationKind::call_argument ||
                            (relation.strength != SemanticEvidenceStrength::must &&
                             relation.strength != SemanticEvidenceStrength::may)) {
                            invocation_bindings_valid = false;
                            break;
                        }
                    }
                }
                if (route.caller_context_id) {
                    const auto caller_context_id = *route.caller_context_id;
                    const bool context_is_bound_to_this_call = route.call_occurrence &&
                        caller_context_id < model.contexts.size() &&
                        model.contexts.view(caller_context_id).function_index ==
                            model.occurrences[*route.call_occurrence].function_index &&
                        model.occurrences[*route.call_occurrence].function_index < model.functions.size() &&
                        model.contexts.view(caller_context_id).predicate ==
                            "callsite(" +
                                model.functions[model.occurrences[*route.call_occurrence].function_index]
                                    .function_anchor +
                                ",op=" + std::to_string(model.occurrences[*route.call_occurrence].local_id) + ") && (true)";
                    if (!context_is_bound_to_this_call)
                        invocation_bindings_valid = false;
                }
                for (const auto& binding : cancellable_rows(route.caller_guard_field_bindings, cancellation)) {
                    const bool has_scoped_context = route.caller_context_id &&
                        *route.caller_context_id < model.contexts.size();
                    if (!has_scoped_context || binding.field_observation_index >= model.fields.size() ||
                        binding.object_base_root_occurrence >= model.occurrences.size()) {
                        invocation_bindings_valid = false;
                        break;
                    }
                    const auto context = model.contexts.view(*route.caller_context_id);
                    if (binding.guard_alternative_index >= context.guard_routes.size()) {
                        invocation_bindings_valid = false;
                        break;
                    }
                    const auto guard_alternative = context.guard_alternative(binding.guard_alternative_index);
                    if (binding.predicate_index >= guard_alternative.predicates.size()) {
                        invocation_bindings_valid = false;
                        break;
                    }
                    const auto& predicate = guard_alternative.predicates[binding.predicate_index];
                    const auto operand = binding.is_left_operand
                        ? std::optional<std::uint32_t>{predicate.left_occurrence}
                        : predicate.right_occurrence;
                    const auto& field = model.fields[binding.field_observation_index];
                    const auto& base_root = model.occurrences[binding.object_base_root_occurrence];
                    const bool root_belongs_to_route_base = route.caller_memory_base &&
                        route.callee_memory_base && route.caller_memory_offset && route.callee_memory_offset &&
                        base_root.kind == SemanticNodeKind::value &&
                        base_root.function_index == model.occurrences[*route.call_occurrence].function_index;
                    const bool root_belongs_to_field_owner = field.owner_group < model.object_groups.size() &&
                        std::ranges::contains(model.object_groups[field.owner_group].root_occurrences,
                                              binding.object_base_root_occurrence);
                    bool argument_relation_valid = !binding.object_argument_relation_index.has_value();
                    if (binding.object_argument_relation_index) {
                        const auto relation_index = *binding.object_argument_relation_index;
                        if (relation_index < model.relations.size() &&
                            std::ranges::contains(route.argument_relation_indexes, relation_index)) {
                            const auto relation = model.relations.view(relation_index);
                            argument_relation_valid = relation.kind == SemanticRelationKind::call_argument &&
                                relation.boundary_occurrence == route.call_occurrence &&
                                relation.source_occurrence == binding.object_base_root_occurrence &&
                                relation.destination_occurrence < model.occurrences.size() &&
                                model.occurrences[relation.destination_occurrence].function_index ==
                                    expected_callee_function;
                        }
                    }
                    if (!operand || field.is_write || field.content_occurrence != operand ||
                        field.operation_occurrence >= model.occurrences.size() ||
                        model.occurrences[field.operation_occurrence].function_index !=
                            model.occurrences[*route.call_occurrence].function_index ||
                        field.owner_group >= model.object_groups.size() ||
                        !root_belongs_to_route_base || !root_belongs_to_field_owner ||
                        !argument_relation_valid) {
                        invocation_bindings_valid = false;
                        break;
                    }
                }
                if (!invocation_bindings_valid ||
                    (route.binding_complete && route.argument_relation_indexes.empty() &&
                     !exact_memory_base_binding)) {
                    invocation_bindings_valid = false;
                    break;
                }
            }
            if (!invocation_bindings_valid ||
                (alternative.invocation_routes_complete && !remote_sources_follow_route) ||
                (alternative.invocation_routes_complete &&
                 ((alternative.invocation_routes.empty() && source_function != access_function) ||
                  std::ranges::any_of(alternative.invocation_routes,
                                      [](const SemanticMemoryInvocationRoute& route) {
                                          return !route.binding_complete;
                                      }))))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument, "Semantic memory-state invocation route is invalid"));
            std::vector<SemanticBitRange> supplied_memory_ranges;
            for (const auto& source : cancellable_rows(alternative.sources, cancellation))
                for (const auto& mapping : cancellable_rows(source.source_bit_mappings, cancellation))
                    supplied_memory_ranges.push_back(mapping.memory_bits);
            std::ranges::sort(supplied_memory_ranges, [](const SemanticBitRange& left,
                                                         const SemanticBitRange& right) {
                return std::tie(left.begin_bit, left.end_bit) < std::tie(right.begin_bit, right.end_bit);
            });
            auto covered_through = 0U;
            bool non_overlapping_ranges = true;
            for (const auto& supplied : cancellable_rows(supplied_memory_ranges, cancellation)) {
                if (supplied.begin_bit < covered_through) {
                    non_overlapping_ranges = false;
                    break;
                }
                if (supplied.begin_bit > covered_through)
                    break;
                covered_through = supplied.end_bit;
            }
            if (!non_overlapping_ranges)
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument, "Composed memory-state source fragments overlap"));
            if (!packed_field_state) {
                // Whole-byte facts may describe different exact values on separate CFG routes. Require each route to
                // cover the complete memory container instead of requiring all alternatives to collapse to one
                // constant; computed STORE operands stay represented by their actual SSA source occurrence.
                const auto container_bits = static_cast<std::uint32_t>(fact.access_width_bytes * 8U);
                // The fact-level must strength proves that these alternatives exhaust the modeled state; an
                // individual branch/source route may still be MAY when the resolver retains alias uncertainty.
                all_byte_source_routes_mapped = all_byte_source_routes_mapped && covered_through >= container_bits;
            }
            if (packed_field_state) {
                // A selected field interval can cross several STORE fragments (for example, a big-endian word
                // assembled from byte stores). Prove coverage over their union so schema validation accepts complete
                // fragmented routes without requiring one mapping to span the entire field.
                for (const auto& selected : cancellable_rows(selected_memory_ranges, cancellation)) {
                    auto covered_through = selected.begin_bit;
                    for (const auto& supplied : cancellable_rows(supplied_memory_ranges, cancellation)) {
                        if (supplied.end_bit <= covered_through)
                            continue;
                        if (supplied.begin_bit > covered_through)
                            break;
                        covered_through = std::max(covered_through, supplied.end_bit);
                        if (covered_through >= selected.end_bit)
                            break;
                    }
                    if (covered_through < selected.end_bit) {
                        all_packed_bits_mapped = false;
                        break;
                    }
                }
            }
            if (!alternative.constant_value) {
                all_alternatives_constant = false;
                continue;
            }
            if (fact.access_width_bytes < sizeof(std::uint64_t) &&
                *alternative.constant_value >=
                    (std::uint64_t{1U} << (fact.access_width_bytes * 8U)))
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Semantic memory-state constant exceeds its byte width"));
            if (common_constant && *common_constant != *alternative.constant_value)
                all_alternatives_constant = false;
            else
                common_constant = alternative.constant_value;
        }
        const bool complete_packed_state_invalid = packed_field_state &&
            (!all_packed_bits_mapped || fact.strength != SemanticEvidenceStrength::must);
        const bool complete_byte_state_invalid = !packed_field_state &&
            (((!all_alternatives_constant || !common_constant) && !all_byte_source_routes_mapped) ||
             fact.strength != SemanticEvidenceStrength::must);
        if (fact.complete && (complete_packed_state_invalid || complete_byte_state_invalid))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Complete current-state fact does not prove its selected value range"));
        const auto& group_indexes = model.object_groups[fact.owner_group].memory_state_fact_indexes;
        if (std::ranges::count(group_indexes, static_cast<std::uint32_t>(index)) != 1)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic memory-state fact is not indexed exactly once by its owner"));
    }
    for (const auto& relation : cancellable_rows(model.relations.views(), cancellation)) {
        if (relation.source_occurrence >= model.occurrences.size() ||
            relation.destination_occurrence >= model.occurrences.size() ||
            (relation.boundary_occurrence && *relation.boundary_occurrence >= model.occurrences.size()) ||
            (relation.context_id != std::numeric_limits<std::uint32_t>::max() &&
             relation.context_id >= model.contexts.size()) ||
            (relation.source_bits && relation.source_bits->begin_bit >= relation.source_bits->end_bit) ||
            (relation.destination_bits &&
             relation.destination_bits->begin_bit >= relation.destination_bits->end_bit) ||
            relation.environment_contract_id.size() > 256U ||
            std::to_underlying(relation.kind) >
                std::to_underlying(SemanticRelationKind::type_assignability) ||
            std::to_underlying(relation.strength) > std::to_underlying(SemanticEvidenceStrength::unknown) ||
            ((relation.kind == SemanticRelationKind::external_callback_capture ||
              relation.kind == SemanticRelationKind::external_callback_event) &&
             (relation.environment_contract_id.empty() ||
              relation.strength != SemanticEvidenceStrength::hypothesis ||
              relation.transformation != SemanticTransformationKind::exact_identity ||
              !relation.source_bits || !relation.destination_bits || !relation.boundary_occurrence ||
              relation.support_occurrences.size() < 2U ||
              relation.source_bits->end_bit - relation.source_bits->begin_bit !=
                  relation.destination_bits->end_bit - relation.destination_bits->begin_bit)) ||
            ((relation.kind != SemanticRelationKind::external_callback_capture &&
              relation.kind != SemanticRelationKind::external_callback_event) &&
             !relation.environment_contract_id.empty()) ||
            (relation.byte_displacement &&
             ((relation.kind != SemanticRelationKind::address_expression &&
               relation.kind != SemanticRelationKind::subobject) ||
              relation.transformation != SemanticTransformationKind::address_calculation)))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic relation has an invalid endpoint, context, range, or enum"));
        for (const auto support : cancellable_rows(relation.support_occurrences, cancellation)) {
            if (support >= model.occurrences.size())
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Semantic relation contains an invalid support occurrence"));
        }
        std::vector<std::uint32_t> bundled_support_union;
        if (relation.kind == SemanticRelationKind::type_assignability &&
            (!relation.support_bundles_complete || relation.support_bundle_rows.empty()))
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                "Directed type assignability requires complete producer-rule provenance"));
        for (std::size_t bundle_index = 0U; bundle_index < relation.support_bundle_rows.size(); ++bundle_index) {
            const auto bundle = relation.support_bundle(bundle_index);
            const auto rule_id = relation.support_bundle_rule_id(bundle_index);
            const auto rule_version = relation.support_bundle_rule_version(bundle_index);
            const auto premise_composition = relation.support_bundle_premise_composition(bundle_index);
            const bool same_type_field_transport_rule =
                rule_id == SemanticRelationRuleId::same_type_field_slot_type_transport;
            if (std::to_underlying(rule_id) >
                    std::to_underlying(SemanticRelationRuleId::same_type_field_slot_type_transport) ||
                std::to_underlying(premise_composition) >
                    std::to_underlying(SemanticPremiseComposition::all_of) ||
                (relation.kind == SemanticRelationKind::type_assignability &&
                 rule_id != SemanticRelationRuleId::field_slot_type_assignability &&
                 !same_type_field_transport_rule) ||
                (rule_id == SemanticRelationRuleId::field_slot_type_assignability &&
                 relation.kind != SemanticRelationKind::type_assignability) ||
                (same_type_field_transport_rule &&
                 relation.kind != SemanticRelationKind::compatible_type &&
                 relation.kind != SemanticRelationKind::type_assignability) ||
                (same_type_field_transport_rule && model.rule_set_version != "program-semantic-model.rules.v52") ||
                (rule_id == SemanticRelationRuleId::unclassified &&
                 (rule_version != 0U || premise_composition != SemanticPremiseComposition::unknown)) ||
                (rule_id != SemanticRelationRuleId::unclassified && rule_version == 0U) ||
                (premise_composition == SemanticPremiseComposition::unknown &&
                 !relation.support_bundle_premises(bundle_index).empty()) ||
                (premise_composition == SemanticPremiseComposition::all_of &&
                 relation.support_bundle_premises(bundle_index).empty()))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                    "Semantic relation derivation contains an unknown rule or invalid premise contract"));
            if (!std::ranges::is_sorted(bundle) || std::ranges::adjacent_find(bundle) != bundle.end())
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                    "Semantic relation support bundles must use sorted unique occurrence handles"));
            const auto premises = relation.support_bundle_premises(bundle_index);
            if (!std::ranges::is_sorted(premises) || std::ranges::adjacent_find(premises) != premises.end())
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                    "Semantic relation premise handles must be sorted and unique"));
            for (const auto support : cancellable_rows(bundle, cancellation)) {
                if (support >= model.occurrences.size())
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument,
                                                       "Semantic relation bundle contains an invalid support occurrence"));
                bundled_support_union.push_back(support);
            }
            for (const auto premise : cancellable_rows(premises, cancellation)) {
                if (premise >= model.occurrences.size())
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument,
                        "Semantic relation derivation contains an invalid premise occurrence"));
            }
        }
        std::ranges::sort(bundled_support_union);
        bundled_support_union.erase(std::unique(bundled_support_union.begin(), bundled_support_union.end()),
                                    bundled_support_union.end());
        if (relation.support_bundles_complete) {
            if (!std::ranges::is_sorted(relation.support_occurrences) ||
                std::ranges::adjacent_find(relation.support_occurrences) != relation.support_occurrences.end() ||
                !std::ranges::equal(bundled_support_union, relation.support_occurrences))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                    "Complete relation support bundles must exactly cover the canonical support union"));
        } else if (std::ranges::any_of(bundled_support_union, [&](std::uint32_t support) {
                       return std::ranges::find(relation.support_occurrences, support) ==
                              relation.support_occurrences.end();
                   })) {
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                "Known relation support bundles must be contained in the legacy support union"));
        }
    }
    for (const auto& read : cancellable_rows(model.machine_data_reads, cancellation)) {
        if (read.load_occurrence >= model.occurrences.size() ||
            model.occurrences[read.load_occurrence].kind != SemanticNodeKind::operation ||
            read.address.space.empty() || read.width_bytes == 0U || read.width_bytes > 8U ||
            read.mapped_byte_count > read.width_bytes ||
            (read.relocation_kind &&
             std::to_underlying(*read.relocation_kind) >
                 std::to_underlying(GlobalDfgRelocationKind::unknown)) ||
            std::to_underlying(read.resolution) >
                std::to_underlying(SemanticMachineDataReadResolution::relative_to_place_relocation) ||
            (read.image_content_id && !valid_machine_data_content_id(*read.image_content_id)))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Machine-data evidence contains an invalid source, range, or enum"));
        if (read.resolution == SemanticMachineDataReadResolution::read_only_bytes &&
            (read.mapped_byte_count != read.width_bytes || !read.read_only || read.executable ||
             read.relocation_kind))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Raw image bytes lack complete read-only non-executable evidence"));
        if (read.resolution == SemanticMachineDataReadResolution::absolute_relocation &&
            (read.relocation_kind != GlobalDfgRelocationKind::absolute ||
             read.mapped_byte_count != read.width_bytes || !read.read_only || read.executable))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Absolute image evidence has no exact absolute relocation"));
        if (read.resolution == SemanticMachineDataReadResolution::relative_to_place_relocation &&
            (read.relocation_kind != GlobalDfgRelocationKind::relative_to_place ||
             read.mapped_byte_count != read.width_bytes || !read.read_only || read.executable))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Relative image evidence has no exact place-relative relocation"));
    }
    for (const auto& target : cancellable_rows(model.indirect_call_targets, cancellation)) {
        if (target.call_occurrence >= model.occurrences.size() ||
            model.occurrences[target.call_occurrence].kind != SemanticNodeKind::operation)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Indirect-call fact has no valid call-operation occurrence"));
        for (const auto read_index : cancellable_rows(target.image_read_indexes, cancellation)) {
            if (read_index >= model.machine_data_reads.size() ||
                model.occurrences[model.machine_data_reads.load_occurrence_at(read_index)].function_index !=
                    model.occurrences[target.call_occurrence].function_index)
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Indirect-call fact references an invalid or foreign image read"));
        }
        for (const auto& edge : cancellable_rows(target.value_flow_edges, cancellation)) {
            if (edge.source_occurrence >= model.occurrences.size() ||
                edge.destination_occurrence >= model.occurrences.size() ||
                model.occurrences[edge.source_occurrence].kind != SemanticNodeKind::operation ||
                model.occurrences[edge.destination_occurrence].kind != SemanticNodeKind::operation ||
                model.occurrences[edge.source_occurrence].function_index !=
                    model.occurrences[target.call_occurrence].function_index ||
                model.occurrences[edge.destination_occurrence].function_index !=
                    model.occurrences[target.call_occurrence].function_index ||
                std::to_underlying(edge.kind) >
                    std::to_underlying(SemanticIndirectCallFlowKind::target_to_call) ||
                std::to_underlying(edge.strength) >
                    std::to_underlying(SemanticEvidenceStrength::unknown))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                                                   "Indirect-call value-flow edge contains an invalid local occurrence"));
        }
        for (const auto function_index : cancellable_rows(target.candidate_function_indexes, cancellation)) {
            if (function_index >= model.functions.size())
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Indirect-call fact references a missing candidate function"));
            const auto& candidate = model.functions[function_index].function.entry;
            if (std::ranges::none_of(target.candidate_entries, [&](const recode::core::Address& entry) {
                    return entry == candidate;
                }))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                                                   "Candidate function is absent from the target address alternatives"));
        }
    }
    for (const auto& fact : cancellable_rows(model.virtual_table_metadata, cancellation)) {
        if (fact.call_occurrences.empty() || fact.table_address_point.space.empty() ||
            fact.metadata_slot.space != fact.table_address_point.space || fact.table_address_point.offset < 8U ||
            fact.metadata_slot.offset != fact.table_address_point.offset - 8U || fact.reads.empty() ||
            fact.reads.size() > 128U || fact.unresolved_reason.size() > 256U ||
            (fact.encoded_type_name && fact.encoded_type_name->size() > 1024U) ||
            std::to_underlying(fact.schema) >
                std::to_underlying(SemanticVirtualTableMetadataSchema::msvc_complete_object_locator) ||
            std::to_underlying(fact.resolution) >
                std::to_underlying(SemanticVirtualTableMetadataResolution::schema_validated))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Virtual-table metadata contains an invalid address or bound"));
        if (!std::ranges::is_sorted(fact.call_occurrences) ||
            std::ranges::adjacent_find(fact.call_occurrences) != fact.call_occurrences.end())
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Virtual-table metadata call occurrences are not canonical"));
        for (const auto call_occurrence : cancellable_rows(fact.call_occurrences, cancellation)) {
            if (call_occurrence >= model.occurrences.size() ||
                model.occurrences[call_occurrence].kind != SemanticNodeKind::operation)
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Virtual-table metadata references a missing CALLIND occurrence"));
        }
        if (fact.resolution == SemanticVirtualTableMetadataResolution::schema_validated) {
            if (fact.schema == SemanticVirtualTableMetadataSchema::unknown || !fact.metadata_record ||
                !fact.object_offset || !fact.encoded_type_name || !fact.unresolved_reason.empty())
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                    "Schema-validated virtual-table metadata is missing required format evidence"));
            if (fact.schema == SemanticVirtualTableMetadataSchema::itanium_type_info &&
                (fact.hierarchy_attributes || fact.base_class_count))
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                    "Itanium type_info metadata contains MSVC-only hierarchy fields"));
            if (fact.schema == SemanticVirtualTableMetadataSchema::msvc_complete_object_locator &&
                (!fact.hierarchy_attributes || !fact.base_class_count || *fact.base_class_count == 0U))
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                    "MSVC locator metadata is missing its validated hierarchy summary"));
        } else if (fact.schema != SemanticVirtualTableMetadataSchema::unknown ||
                   fact.unresolved_reason.empty() || fact.encoded_type_name || fact.hierarchy_attributes ||
                   fact.base_class_count) {
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                "Unresolved virtual-table metadata must not publish an ABI schema or type name"));
        }
        for (const auto& read : cancellable_rows(fact.reads, cancellation)) {
            if (read.address.space.empty() || read.width_bytes == 0U || read.width_bytes > 4096U ||
                read.mapped_byte_count > read.width_bytes ||
                (read.relocation_kind &&
                 std::to_underlying(*read.relocation_kind) >
                     std::to_underlying(GlobalDfgRelocationKind::unknown)) ||
                std::to_underlying(read.resolution) >
                    std::to_underlying(SemanticMachineDataReadResolution::relative_to_place_relocation) ||
                (read.image_content_id && !valid_machine_data_content_id(*read.image_content_id)))
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Virtual-table metadata read has invalid provenance"));
            if (read.resolution == SemanticMachineDataReadResolution::read_only_bytes &&
                (read.mapped_byte_count != read.width_bytes || !read.read_only || read.executable ||
                 read.relocation_kind))
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                    "Virtual-table raw-byte evidence lacks a complete read-only range"));
            if (read.resolution == SemanticMachineDataReadResolution::absolute_relocation &&
                (read.relocation_kind != GlobalDfgRelocationKind::absolute ||
                 read.mapped_byte_count != read.width_bytes || !read.read_only || read.executable))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                    "Virtual-table pointer evidence lacks a complete absolute relocation"));
            if (fact.resolution == SemanticVirtualTableMetadataResolution::schema_validated &&
                !read.image_content_id)
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                    "Schema-validated metadata read is missing its content digest"));
        }
    }
    for (const auto& evidence : cancellable_rows(model.type_evidence, cancellation)) {
        const auto subject_range_width = evidence.has_explicit_subject_bits()
                                             ? evidence.subject_bits.end_bit - evidence.subject_bits.begin_bit
                                             : evidence.bit_width;
        const auto logical_view_end = static_cast<std::uint64_t>(evidence.logical_view_begin_bit) + subject_range_width;
        if (evidence.subject_occurrence >= model.occurrences.size() ||
            evidence.provenance_occurrence >= model.occurrences.size() ||
            std::to_underlying(evidence.bound_kind) >
                std::to_underlying(SemanticTypeBoundKind::upper_requirement) ||
            std::to_underlying(evidence.pointer_capability) >
                std::to_underlying(SemanticPointerAccessCapability::write_pointee) ||
            (evidence.has_explicit_subject_bits() &&
             (evidence.subject_bits.begin_bit >= evidence.subject_bits.end_bit ||
              (!evidence.has_logical_view_anchor() && evidence.bit_width != 0U &&
               evidence.subject_bits.end_bit - evidence.subject_bits.begin_bit != evidence.bit_width))) ||
            (evidence.has_logical_view_anchor() &&
             (!evidence.has_explicit_subject_bits() || evidence.bit_width == 0U ||
              evidence.logical_view_anchor_occurrence >= model.occurrences.size() ||
              model.occurrences[evidence.logical_view_anchor_occurrence].kind != SemanticNodeKind::value ||
              logical_view_end > evidence.bit_width)) ||
            (!evidence.has_logical_view_anchor() && evidence.logical_view_begin_bit != 0U) ||
            (evidence.pointer_capability != SemanticPointerAccessCapability::none &&
             (evidence.kind != SemanticTypeKind::data_pointer ||
              evidence.bound_kind != SemanticTypeBoundKind::upper_requirement)) ||
            (evidence.context_id != std::numeric_limits<std::uint32_t>::max() &&
             evidence.context_id >= model.contexts.size()))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic type evidence contains an invalid handle or constraint"));
    }
    for (const auto& use : cancellable_rows(model.use_observations, cancellation)) {
        const auto valid_context = use.context_id == std::numeric_limits<std::uint32_t>::max() ||
                                   use.context_id < model.contexts.size();
        const auto valid_relation = !use.relation_index || *use.relation_index < model.relations.size();
        const auto valid_related = !use.related_occurrence ||
                                   *use.related_occurrence < model.occurrences.size();
        const auto valid_bits = !use.subject_bits ||
                                use.subject_bits->begin_bit < use.subject_bits->end_bit;
        if (use.subject_occurrence >= model.occurrences.size() ||
            !is_semantic_value_node_kind(model.occurrences[use.subject_occurrence].kind) ||
            use.provenance_occurrence >= model.occurrences.size() || !valid_context || !valid_relation ||
            !valid_related || !valid_bits ||
            (use.operation_input_ordinal &&
             model.occurrences[use.provenance_occurrence].kind != SemanticNodeKind::operation) ||
            (use.abi_argument_ordinal && use.role != SemanticUseRole::call_argument) ||
            std::to_underlying(use.role) > std::to_underlying(SemanticUseRole::callback_event) ||
            std::to_underlying(use.strength) > std::to_underlying(SemanticEvidenceStrength::unknown))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic use observation contains an invalid source or handle"));
        if (use.relation_index) {
            const auto relation = model.relations.view(*use.relation_index);
            const auto expected_kind = [&]() -> std::optional<SemanticRelationKind> {
                switch (use.role) {
                    case SemanticUseRole::call_argument:
                        return SemanticRelationKind::call_argument;
                    case SemanticUseRole::returned_value:
                        return SemanticRelationKind::call_return;
                    case SemanticUseRole::phi_alternative:
                        return SemanticRelationKind::phi_alternative;
                    case SemanticUseRole::callback_context:
                        return SemanticRelationKind::external_callback_capture;
                    case SemanticUseRole::callback_event:
                        return SemanticRelationKind::external_callback_event;
                    default:
                        return std::nullopt;
                }
            }();
            if (relation.source_occurrence != use.subject_occurrence ||
                relation.destination_occurrence !=
                    use.related_occurrence.value_or(std::numeric_limits<std::uint32_t>::max()) ||
                relation.context_id != use.context_id || relation.strength != use.strength ||
                relation.boundary_occurrence.value_or(relation.destination_occurrence) !=
                    use.provenance_occurrence || relation.source_bits != use.subject_bits ||
                !expected_kind || relation.kind != *expected_kind)
                return std::unexpected(Error::make(
                    DiagnosticCode::invalid_argument,
                    "Semantic use observation disagrees with its supporting relation endpoints or context"));
        }
    }
    for (const auto index : cancellable_indexes(model.contexts.size(), cancellation)) {
        const auto context = model.contexts.view(index);
        if (context.id != index)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Context IDs are not dense"));
        if (context.subject_occurrence && *context.subject_occurrence >= model.occurrences.size())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Context references a missing subject"));
        if (context.function_index != std::numeric_limits<std::uint32_t>::max() &&
            context.function_index >= model.functions.size())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Context references a missing function manifest"));
        const auto valid_guard_atom = [&](const SemanticGuardPredicate& predicate) {
            if (predicate.left_occurrence >= model.occurrences.size() ||
                (predicate.right_occurrence && *predicate.right_occurrence >= model.occurrences.size()) ||
                predicate.branch_condition_occurrence >= model.occurrences.size() ||
                (predicate.comparison_operation_occurrence &&
                 *predicate.comparison_operation_occurrence >= model.occurrences.size()) ||
                std::to_underlying(predicate.predicate) >
                    std::to_underlying(GlobalDfgPredicateOperator::zero) ||
                std::to_underlying(predicate.strength) > std::to_underlying(SemanticEvidenceStrength::unknown))
                return false;
            if (context.function_index == std::numeric_limits<std::uint32_t>::max() ||
                model.occurrences[predicate.left_occurrence].function_index != context.function_index ||
                model.occurrences[predicate.branch_condition_occurrence].function_index != context.function_index ||
                (predicate.right_occurrence &&
                 model.occurrences[*predicate.right_occurrence].function_index != context.function_index) ||
                (predicate.comparison_operation_occurrence &&
                 model.occurrences[*predicate.comparison_operation_occurrence].function_index !=
                     context.function_index))
                return false;
            return true;
        };
        for (const auto& predicate : cancellable_rows(context.typed_predicates, cancellation)) {
            if (!valid_guard_atom(predicate))
                return std::unexpected(Error::make(
                    DiagnosticCode::invalid_argument,
                    std::format("Context {} scoped to function {} contains an invalid or mis-scoped typed guard atom",
                                context.id, context.function_index)));
        }
        for (const auto route_index : cancellable_indexes(context.guard_routes.size(), cancellation)) {
            const auto alternative = context.guard_alternative(route_index);
            for (const auto& predicate : cancellable_rows(alternative.predicates, cancellation)) {
                if (!valid_guard_atom(predicate))
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument,
                        "Context contains an invalid or mis-scoped predicate alternative"));
            }
        }
        for (const auto alternative : cancellable_rows(context.alternative_contexts, cancellation)) {
            if (alternative >= model.contexts.size())
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument, "Context references a missing alternative"));
        }
        for (const auto child : cancellable_rows(context.conjunctive_contexts, cancellation)) {
            if (child >= context.id)
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                    "Conjunctive context references must point to an earlier context row"));
        }
    }
    for (const auto tag_index : cancellable_indexes(model.tag_assignments.size(), cancellation)) {
        const auto tag = model.tag_assignments.view(tag_index);
        if (tag.tag.empty() || tag.semantic_domain >= model.semantic_domains.size() ||
            (tag.context_id != std::numeric_limits<std::uint32_t>::max() &&
             tag.context_id >= model.contexts.size()))
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Semantic tag assignment contains an invalid handle"));
    }
    for (const auto& frontier : cancellable_rows(model.frontiers, cancellation)) {
        if ((frontier.occurrence && *frontier.occurrence >= model.occurrences.size()) ||
            (frontier.object_group && *frontier.object_group >= model.object_groups.size()) ||
            (frontier.context_id != std::numeric_limits<std::uint32_t>::max() &&
             frontier.context_id >= model.contexts.size()) ||
            (frontier.bit_range && frontier.bit_range->begin_bit >= frontier.bit_range->end_bit))
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Semantic frontier contains an invalid handle"));
    }
    return {};
}

/// Names one independently streamed top-level or metadata-owned array in the snapshot schema.
/// The depth value is the JSON depth at which the array itself begins; its direct children are decoded as rows.
constexpr std::array<std::pair<std::string_view, std::string_view>, 32U> snapshot_table_paths{
    {{"external_lifetime_effect_contracts", ""}, {"external_memory_no_write_contracts", ""},
    {"functions", ""}, {"occurrences", ""}, {"node_index", ""},
    {"implicit_entry_port_address_spaces", ""}, {"implicit_entry_ports", ""},
    {"cfg_edge_identities", ""},
    {"global_storage_identities", ""}, {"exact_value_groups", ""}, {"semantic_domains", ""},
    {"tag_assignments", ""}, {"object_groups", ""}, {"abstract_regions", ""},
    {"observed_layout_shapes", ""}, {"fields", ""}, {"memory_state_facts", ""},
    {"points_to_facts", ""}, {"pending_dependencies", ""}, {"escape_facts", ""},
    {"relations", ""}, {"machine_data_reads", ""}, {"indirect_call_targets", ""},
    {"virtual_table_metadata", ""}, {"type_evidence", ""}, {"use_observations", ""},
    {"contexts", ""}, {"frontiers", ""}, {"source_manifest", "modules"},
    {"data_manifest", "regions"}, {"data_manifest", "relocations"}, {"data_manifest", "modules"}}};

/// Root-level scalar/object properties retained while all large fact arrays are discarded or streamed by row.
constexpr std::array<std::string_view, 16U> snapshot_header_properties{
    "schema", "model_id", "memory_state_epoch_identity", "program_identity", "source_manifest", "complete",
    "target_snapshot_version", "machine_data_snapshot_version", "pending_dependency_session_identity",
    "pending_dependency_drain_restores_completeness", "pending_use_observation_relation_index",
    "pending_use_observation_drain_restores_completeness", "data_manifest", "rule_set_version",
    "build_policy_manifest", "statistics"};

/// Rejects one syntactically valid row whose conservative in-memory staging estimate exceeds the bounded decoder.
struct SnapshotDecodeBudgetAbort final {
    /// Sanitized error returned after parser stack unwinding releases the partial row DOM.
    Error error;
};

/// Counters for the streaming decoder's two parser passes and its bounded table-row staging.
struct SnapshotDecodeMetrics final {
    /// Number of recognized fact and metadata arrays present in the input document.
    std::uint64_t tables_seen{};
    /// Exact root-level table names observed during the bounded header pass.
    std::vector<std::string> root_table_names;
    /// Number of rows accepted by the second-pass row decoder.
    std::uint64_t rows_decoded{};
    /// Number of nonempty row batches converted into typed model tables.
    std::uint64_t batches_decoded{};
    /// Number of tables whose rows were split across more than one bounded batch.
    std::uint64_t tables_split_across_batches{};
    /// Largest conservative payload estimate for any single decoded row.
    std::size_t largest_row_estimate_bytes{};
    /// Largest conservative aggregate payload estimate for one decoded batch.
    std::size_t largest_batch_estimate_bytes{};
};

/// Finds one schema-owned array using its root property and optional metadata-object property.
/// @param root_property Root-level JSON property that owns the array directly or through one object.
/// @param nested_property Empty for a root table, or the exact metadata-object member for a nested table.
/// @param array_depth JSON nesting depth where this array begins (one for root tables, two for manifest tables).
/// @return Stable descriptor index when the path is a known table; no value for unknown extension properties.
[[nodiscard]] std::optional<std::size_t> snapshot_table_index(std::string_view root_property,
                                                              std::string_view nested_property,
                                                              int array_depth) noexcept {
    for (std::size_t index = 0U; index < snapshot_table_paths.size(); ++index) {
        const auto& [root, nested] = snapshot_table_paths[index];
        const int expected_depth = nested.empty() ? 1 : 2;
        if (expected_depth == array_depth && root == root_property && nested == nested_property)
            return index;
    }
    return std::nullopt;
}

/// Resolves one canonical `@<decimal>` token used instead of a repeated CBOR object key.
/// @param token Candidate interned-key spelling read from a CBOR map.
/// @return Dictionary ordinal when the complete token uses canonical decimal syntax.
[[nodiscard]] std::optional<std::uint32_t> compact_key_dictionary_index(std::string_view token) noexcept {
    if (token.size() < 2U || token.front() != '@' || (token.size() > 2U && token[1U] == '0'))
        return std::nullopt;
    std::uint64_t value{};
    for (const char character : token.substr(1U)) {
        if (character < '0' || character > '9')
            return std::nullopt;
        const auto digit = static_cast<std::uint64_t>(character - '0');
        if (value > (std::numeric_limits<std::uint32_t>::max() - digit) / 10U)
            return std::nullopt;
        value = value * 10U + digit;
    }
    return static_cast<std::uint32_t>(value);
}

/// Restores original object-key names inside one bounded CBOR row batch before schema decoding.
/// @param value Row or nested JSON value whose compact map keys may still use `@<decimal>` tokens.
/// @param compact_key_names Validated dictionary copied from the compact container directory.
/// @param depth Current nested JSON depth, starting at zero for each table row.
/// @param maximum_depth Decoder nesting limit applied to the entire snapshot.
/// @return True after every token is expanded without creating duplicate keys; false for malformed tokens,
///         missing dictionary entries, duplicate expanded keys, or excess nesting.
/// @sideeffects Rebuilds object maps in place and moves their values into the expanded map.
[[nodiscard]] bool expand_compact_map_keys(Json& value, std::span<const std::string> compact_key_names,
                                           std::size_t depth, std::size_t maximum_depth) {
    if (depth > maximum_depth)
        return false;
    if (value.is_array()) {
        for (auto& child : value)
            if (!expand_compact_map_keys(child, compact_key_names, depth + 1U, maximum_depth))
                return false;
        return true;
    }
    if (!value.is_object())
        return true;

    Json expanded = Json::object();
    for (auto it = value.begin(); it != value.end(); ++it) {
        std::string key = it.key();
        if (key.starts_with('@')) {
            const auto key_index = compact_key_dictionary_index(key);
            if (!key_index || *key_index >= compact_key_names.size())
                return false;
            key = compact_key_names[*key_index];
        }
        Json child = std::move(it.value());
        if (!expand_compact_map_keys(child, compact_key_names, depth + 1U, maximum_depth) || expanded.contains(key))
            return false;
        expanded.emplace(std::move(key), std::move(child));
    }
    value = std::move(expanded);
    return true;
}

/// Parses one callback-filtered document with the public JSON parser or the matching CBOR SAX adapter.
/// @param bytes Exact JSON text or CBOR payload without the outer compact-container manifest.
/// @param callback Callback that retains only the header/row currently required by the caller.
/// @param format Input encoding selected after strict compact-container validation.
/// @return Retained root DOM, or a discarded value when the selected parser rejects the input.
[[nodiscard]] Json parse_callback_document(std::string_view bytes, Json::parser_callback_t callback,
                                          Json::input_format_t format) {
    if (format == Json::input_format_t::json)
        return Json::parse(bytes.begin(), bytes.end(), std::move(callback), true, false);
    if (format != Json::input_format_t::cbor)
        return Json{Json::value_t::discarded};

    Json root{Json::value_t::discarded};
    auto adapter = nlohmann::detail::input_adapter(bytes.begin(), bytes.end());
    using InputAdapter = decltype(adapter);
    nlohmann::detail::json_sax_dom_callback_parser<Json, InputAdapter> sax_parser{root, std::move(callback), true};
    const bool parsed = Json::sax_parse(bytes.begin(), bytes.end(), &sax_parser, format, true, false);
    return parsed ? root : Json{Json::value_t::discarded};
}

/// Retains the validated payload view and the directory names needed to cross-check decoded root arrays.
struct CompactSnapshotView final {
    /// CBOR document body containing the semantic header and table arrays.
    std::string_view payload;
    /// Semantic schema version mirrored by the fixed binary header.
    std::uint32_t schema_version{};
    /// Table names in the checksummed directory, in their canonical encoded order.
    std::vector<std::string> table_names;
    /// Original semantic object keys restored from short per-generation CBOR map tokens.
    std::vector<std::string> compact_key_names;
};

/// Reads one little-endian unsigned value from a checked byte offset.
/// @tparam Integer Unsigned fixed-width result type.
/// @param bytes Input container or directory.
/// @param offset First byte of the value; advanced only on success.
/// @return Value when the complete field lies within the input; no value for truncation.
template <std::unsigned_integral Integer>
[[nodiscard]] std::optional<Integer> read_little_endian(std::string_view bytes, std::size_t& offset) noexcept {
    if (offset > bytes.size() || sizeof(Integer) > bytes.size() - offset)
        return std::nullopt;
    Integer value{};
    for (std::size_t index = 0U; index < sizeof(Integer); ++index)
        value |= static_cast<Integer>(static_cast<std::uint8_t>(bytes[offset + index])) << (index * 8U);
    offset += sizeof(Integer);
    return value;
}

/// Verifies that a directory range begins with the named CBOR text key and an indefinite row array.
/// @param section Exact bytes named by one directory entry.
/// @param expected_name Directory table name to match against the CBOR root key.
/// @return True when the first CBOR item is the exact text key followed by an array marker.
[[nodiscard]] bool compact_section_starts_with_table(std::string_view section,
                                                      std::string_view expected_name) noexcept {
    if (section.empty())
        return false;
    const auto first = static_cast<std::uint8_t>(section[0]);
    if ((first >> 5U) != 3U)
        return false;
    std::uint64_t text_size = first & 0x1fU;
    std::size_t offset{1U};
    const auto additional = first & 0x1fU;
    if (additional == 24U) {
        if (offset >= section.size())
            return false;
        text_size = static_cast<std::uint8_t>(section[offset++]);
    } else if (additional == 25U || additional == 26U || additional == 27U) {
        const std::size_t byte_count = additional == 25U ? 2U : (additional == 26U ? 4U : 8U);
        if (byte_count > section.size() - offset)
            return false;
        text_size = 0U;
        for (std::size_t index = 0U; index < byte_count; ++index)
            text_size = (text_size << 8U) | static_cast<std::uint8_t>(section[offset++]);
    } else if (additional >= 28U) {
        return false;
    }
    if (text_size != expected_name.size() || text_size > section.size() - offset)
        return false;
    if (section.substr(offset, static_cast<std::size_t>(text_size)) != expected_name)
        return false;
    offset += static_cast<std::size_t>(text_size);
    return offset < section.size() && static_cast<std::uint8_t>(section[offset]) == 0x9fU;
}

/// Validates the fixed binary header and every table-directory range before the CBOR parser sees payload bytes.
/// @param encoded_snapshot Candidate complete compact snapshot.
/// @return Checked payload and directory views; no value indicates the bytes are not a compact container.
/// @errors Returns invalid_argument for malformed versions, offsets, overlaps, names, or checksums.
[[nodiscard]] Result<CompactSnapshotView> validate_compact_snapshot(std::string_view encoded_snapshot) {
    const auto invalid = [] {
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Compact semantic snapshot has a malformed table directory"));
    };
    if (!encoded_snapshot.starts_with(compact_snapshot_magic) ||
        encoded_snapshot.size() < compact_snapshot_header_size)
        return invalid();

    std::size_t header_offset{8U};
    const auto format_version = read_little_endian<std::uint32_t>(encoded_snapshot, header_offset);
    const auto schema_version = read_little_endian<std::uint32_t>(encoded_snapshot, header_offset);
    const auto payload_offset = read_little_endian<std::uint64_t>(encoded_snapshot, header_offset);
    const auto payload_length = read_little_endian<std::uint64_t>(encoded_snapshot, header_offset);
    const auto directory_offset = read_little_endian<std::uint64_t>(encoded_snapshot, header_offset);
    const auto table_count = read_little_endian<std::uint32_t>(encoded_snapshot, header_offset);
    const auto directory_checksum = read_little_endian<std::uint32_t>(encoded_snapshot, header_offset);
    if (!format_version || !schema_version || !payload_offset || !payload_length || !directory_offset ||
        !table_count || !directory_checksum || *format_version != compact_snapshot_format_version ||
        (*schema_version != 49U && *schema_version != 50U && *schema_version != 51U && *schema_version != 52U &&
         *schema_version != 53U && *schema_version != 54U && *schema_version != 56U &&
         *schema_version != compact_snapshot_schema_version) ||
        *payload_offset != compact_snapshot_header_size ||
        *payload_length == 0U || *table_count > 256U ||
        *payload_length > std::numeric_limits<std::uint64_t>::max() - *payload_offset ||
        *payload_offset + *payload_length != *directory_offset || *directory_offset > encoded_snapshot.size())
        return invalid();

    const auto directory = encoded_snapshot.substr(static_cast<std::size_t>(*directory_offset));
    if (compact_snapshot_crc32(directory) != *directory_checksum ||
        directory.size() < compact_directory_magic.size() + 2U * sizeof(std::uint32_t) ||
        directory.substr(0U, compact_directory_magic.size()) != compact_directory_magic)
        return invalid();

    std::size_t directory_cursor{compact_directory_magic.size()};
    const auto directory_count = read_little_endian<std::uint32_t>(directory, directory_cursor);
    const auto key_count = read_little_endian<std::uint32_t>(directory, directory_cursor);
    if (!directory_count || !key_count || *directory_count != *table_count || *key_count > 4096U)
        return invalid();
    CompactSnapshotView view;
    view.payload = encoded_snapshot.substr(static_cast<std::size_t>(*payload_offset),
                                           static_cast<std::size_t>(*payload_length));
    view.schema_version = *schema_version;
    view.table_names.reserve(*table_count);
    view.compact_key_names.reserve(*key_count);
    std::size_t key_dictionary_payload_bytes{};
    for (std::uint32_t index = 0U; index < *key_count; ++index) {
        const auto name_size = read_little_endian<std::uint16_t>(directory, directory_cursor);
        constexpr std::size_t maximum_key_name_bytes{256U};
        constexpr std::size_t maximum_key_dictionary_bytes{1024U * 1024U};
        if (!name_size || *name_size == 0U || *name_size > maximum_key_name_bytes ||
            *name_size > maximum_key_dictionary_bytes - key_dictionary_payload_bytes ||
            directory_cursor > directory.size() ||
            *name_size > directory.size() - directory_cursor)
            return invalid();
        key_dictionary_payload_bytes += *name_size;
        const auto name = directory.substr(directory_cursor, *name_size);
        directory_cursor += *name_size;
        if (!std::ranges::all_of(name, [](char character) {
                return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                       (character >= '0' && character <= '9') || character == '_';
            }) || std::ranges::find(view.compact_key_names, name) != view.compact_key_names.end())
            return invalid();
        view.compact_key_names.emplace_back(name);
    }
    std::uint64_t previous_end{};
    for (std::uint32_t index = 0U; index < *table_count; ++index) {
        const auto name_size = read_little_endian<std::uint16_t>(directory, directory_cursor);
        const auto entry_flags = read_little_endian<std::uint16_t>(directory, directory_cursor);
        if (!name_size || !entry_flags || *name_size == 0U || *entry_flags != 0U ||
            directory_cursor > directory.size() || *name_size > directory.size() - directory_cursor)
            return invalid();
        const auto name = directory.substr(directory_cursor, *name_size);
        directory_cursor += *name_size;
        if (!std::ranges::all_of(name, [](char character) {
                return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                       (character >= '0' && character <= '9') || character == '_';
            }))
            return invalid();
        const auto range_offset = read_little_endian<std::uint64_t>(directory, directory_cursor);
        const auto range_length = read_little_endian<std::uint64_t>(directory, directory_cursor);
        const auto range_checksum = read_little_endian<std::uint32_t>(directory, directory_cursor);
        const auto reserved = read_little_endian<std::uint32_t>(directory, directory_cursor);
        if (!range_offset || !range_length || !range_checksum || !reserved || *reserved != 0U ||
            *range_length == 0U || *range_offset < previous_end ||
            *range_offset > view.payload.size() || *range_length > view.payload.size() - *range_offset)
            return invalid();
        const auto section = view.payload.substr(static_cast<std::size_t>(*range_offset),
                                                  static_cast<std::size_t>(*range_length));
        if (compact_snapshot_crc32(section) != *range_checksum ||
            !compact_section_starts_with_table(section, name))
            return invalid();
        if (std::ranges::find(view.table_names, name) != view.table_names.end())
            return invalid();
        view.table_names.emplace_back(name);
        previous_end = *range_offset + *range_length;
    }
    if (directory_cursor != directory.size())
        return invalid();
    return view;
}

/// Determines whether a root property belongs to the supported schema, allowing unknown extensions to be skipped.
/// @param property Candidate direct child key of the snapshot root object.
/// @return True for a known root metadata property or a root-owned semantic fact table.
[[nodiscard]] bool known_snapshot_root_property(std::string_view property) noexcept {
    if (std::ranges::find(snapshot_header_properties, property) != snapshot_header_properties.end())
        return true;
    return snapshot_table_index(property, "", 1).has_value();
}

/// Determines whether a known manifest member is retained or streamed instead of accumulating as an extension DOM.
/// @param root_property Root metadata object currently being parsed.
/// @param nested_property Direct child key inside that metadata object.
/// @return True for a required scalar manifest member or one of its separately streamed arrays.
[[nodiscard]] bool known_manifest_member(std::string_view root_property,
                                         std::string_view nested_property) noexcept {
    if (snapshot_table_index(root_property, nested_property, 2U).has_value())
        return true;
    if (root_property == "source_manifest")
        return nested_property == "target_architecture_identity" || nested_property == "image_set_content_id" ||
               nested_property == "module_mapping_is_complete";
    if (root_property == "data_manifest")
        return nested_property == "manifest_version" || nested_property == "snapshot_version" ||
               nested_property == "global_dfg_content_id" || nested_property == "content_id" ||
               nested_property == "relocation_normalized_content_id" ||
               nested_property == "derived_image_set_content_id" || nested_property == "mapped_byte_count" ||
               nested_property == "relocation_inventory_complete" ||
               nested_property == "all_modules_fully_covered";
    return true;
}

/// Determines whether a small fixed-shape root object keeps one of its expected scalar fields.
/// @param root_property Root metadata object being parsed.
/// @param nested_property Candidate child property inside that object.
/// @return True only for a current schema field consumed by the decoder.
[[nodiscard]] bool known_fixed_object_member(std::string_view root_property,
                                             std::string_view nested_property) noexcept {
    if (root_property == "statistics")
        return nested_property == "functions" || nested_property == "operations" || nested_property == "values" ||
               nested_property == "memory_accesses" || nested_property == "value_flow_transitions" ||
               nested_property == "value_flow_queries" || nested_property == "call_input_queries" ||
               nested_property == "call_output_queries" || nested_property == "pointer_propagation_depth" ||
               nested_property == "fixed_point_rounds";
    if (root_property == "build_policy_manifest")
        return nested_property == "policy_id" || nested_property == "maximum_functions" ||
               nested_property == "maximum_occurrences" ||
               nested_property == "maximum_estimated_graph_projection_bytes" ||
               nested_property == "maximum_field_observations" ||
               nested_property == "maximum_value_flow_queries" || nested_property == "maximum_work_items" ||
               nested_property == "maximum_static_dispatch_feedback_rounds" ||
               nested_property == "maximum_pointer_depth" || nested_property == "maximum_pointer_transfer_depth" ||
               nested_property == "maximum_address_expression_depth" ||
               nested_property == "query_maximum_visited_states" || nested_property == "query_maximum_call_depth" ||
               nested_property == "query_maximum_materialized_call_chain_depth" ||
               nested_property == "query_maximum_alias_candidates" ||
               nested_property == "query_maximum_pointer_dereference_depth" ||
               nested_property == "query_include_unknown_remainders" || nested_property == "query_exit_policy" ||
               nested_property == "query_return_resolution_mode" || nested_property == "allow_partial_results";
    return true;
}

/// Adds a conservative estimate of one JSON event's retained DOM payload without allocating another serialized copy.
/// @param current Saturating estimate accumulated for the active row or batch.
/// @param payload_bytes Length of a string/key payload, or zero for non-string tokens.
/// @return Saturated estimate that includes container-node and allocator slack for each retained event.
[[nodiscard]] std::size_t add_json_payload_estimate(std::size_t current, std::size_t payload_bytes) noexcept {
    constexpr std::size_t node_and_allocator_slack{96U};
    constexpr std::size_t payload_multiplier{2U};
    const auto payload_estimate = payload_bytes > std::numeric_limits<std::size_t>::max() / payload_multiplier
                                      ? std::numeric_limits<std::size_t>::max()
                                      : payload_bytes * payload_multiplier;
    const auto event_estimate = payload_estimate > std::numeric_limits<std::size_t>::max() - node_and_allocator_slack
                                    ? std::numeric_limits<std::size_t>::max()
                                    : payload_estimate + node_and_allocator_slack;
    return event_estimate > std::numeric_limits<std::size_t>::max() - current
               ? std::numeric_limits<std::size_t>::max()
               : current + event_estimate;
}

/// Moves one decoded table from a row-batch model into the generation being assembled.
/// @param destination Whole-program model whose rows remain in serialized table order.
/// @param source Temporary model produced from exactly one bounded JSON row batch.
/// @param table_index Stable table descriptor selected by the parser callback.
/// @return No value; compact external-effect rows are re-encoded into the destination text arena.
void append_decoded_snapshot_table(ProgramSemanticModel& destination, ProgramSemanticModel& source,
                                   std::size_t table_index) {
    const auto append = []<typename Row>(std::vector<Row>& output, std::vector<Row>& input) {
        output.insert(output.end(), std::make_move_iterator(input.begin()), std::make_move_iterator(input.end()));
    };
    switch (table_index) {
    case 0U:
        for (const auto& row : source.external_lifetime_effect_contracts)
            destination.external_lifetime_effect_contracts.push_back(row);
        break;
    case 1U:
        for (const auto& row : source.external_memory_no_write_contracts)
            destination.external_memory_no_write_contracts.push_back(row);
        break;
    case 2U:
        destination.functions.append_from(source.functions);
        destination.source_body_ranges.append_from(source.source_body_ranges);
        break;
    case 3U: break; // Legacy occurrence facts are staged as compact memberships beside the node-index batches.
    case 4U: destination.occurrences.append_from(source.occurrences); break;
    case 5U:
            destination.implicit_entry_port_address_spaces.append_from(source.implicit_entry_port_address_spaces);
            break;
    case 6U: destination.implicit_entry_ports.append_from(source.implicit_entry_ports); break;
    case 7U: destination.cfg_edge_identities.append_from(source.cfg_edge_identities); break;
    case 8U: destination.global_storage_identities.append_from(source.global_storage_identities); break;
    case 9U: append_semantic_exact_value_groups(destination, source); break;
    case 10U: append_semantic_domains(destination, source); break;
    case 11U: destination.tag_assignments.append_from(source.tag_assignments); break;
    case 12U: destination.object_groups.append_from(source.object_groups); break;
    case 13U: destination.abstract_regions.append_from(source.abstract_regions); break;
    case 14U: destination.observed_layout_shapes.append_from(source.observed_layout_shapes); break;
    case 15U: destination.fields.append_from(source.fields); break;
    case 16U: destination.memory_state_facts.append_from(source.memory_state_facts); break;
    case 17U: append_semantic_points_to_facts(destination, source); break;
    case 18U: destination.pending_dependencies.append_from(source.pending_dependencies); break;
    case 19U: destination.escape_facts.append_from(source.escape_facts); break;
    case 20U: destination.relations.append_from(source.relations); break;
    case 21U: destination.machine_data_reads.append_from(source.machine_data_reads); break;
    case 22U: destination.indirect_call_targets.append_from(source.indirect_call_targets); break;
    case 23U: destination.virtual_table_metadata.append_from(source.virtual_table_metadata); break;
    case 24U: destination.type_evidence.append_from(source.type_evidence); break;
    case 25U: destination.use_observations.append_from(source.use_observations); break;
    case 26U: destination.contexts.append_from(source.contexts); break;
    case 27U: destination.frontiers.append_from(source.frontiers); break;
    case 28U: append(destination.source_manifest.modules, source.source_manifest.modules); break;
    case 29U: destination.data_manifest.regions.append_from(source.data_manifest.regions); break;
    case 30U: destination.data_manifest.relocations.append_from(source.data_manifest.relocations); break;
    case 31U: destination.data_manifest.modules.append_from(source.data_manifest.modules); break;
    default: throw std::logic_error("Unknown semantic snapshot table descriptor");
    }
}

/// Decodes the versioned JSON value and reconstructs every value-only table.
/// @param root Parsed JSON object from the deterministic encoder.
/// @param cancellation Operation-scoped poller that bounds row reconstruction and validation.
/// @param validate_handles True for a complete snapshot; false only for one independently decoded table batch.
/// @param streamed_occurrence_memberships Compact legacy membership rows staged while old occurrence arrays stream.
/// @param streamed_legacy_occurrences Full occurrence rows staged only for pre-node-index snapshot migration.
/// @return Model whose row tables retain their serialized order and dense identities.
[[nodiscard]] Result<ProgramSemanticModel> decode_model_value(const Json& root,
                                                               SnapshotCodecCancellation& cancellation,
                                                               bool validate_handles = true,
                                                               SemanticRowTable<std::array<std::uint32_t, 2U>>*
                                                                   streamed_occurrence_memberships = nullptr,
                                                               SemanticRowTable<SemanticOccurrence>*
                                                                   streamed_legacy_occurrences = nullptr) {
    cancellation.set_stage("model_reconstruction");
        if (!root.is_object() || (root.value("schema", 0U) != 2U && root.value("schema", 0U) != 3U &&
                                  root.value("schema", 0U) != 4U && root.value("schema", 0U) != 5U &&
                                  root.value("schema", 0U) != 6U && root.value("schema", 0U) != 7U &&
                                  root.value("schema", 0U) != 8U && root.value("schema", 0U) != 9U &&
                                  root.value("schema", 0U) != 10U && root.value("schema", 0U) != 11U &&
                                  root.value("schema", 0U) != 12U && root.value("schema", 0U) != 13U &&
                                  root.value("schema", 0U) != 14U && root.value("schema", 0U) != 15U &&
                                  root.value("schema", 0U) != 16U && root.value("schema", 0U) != 17U &&
                                  root.value("schema", 0U) != 18U && root.value("schema", 0U) != 19U &&
                                  root.value("schema", 0U) != 20U && root.value("schema", 0U) != 21U &&
                                  root.value("schema", 0U) != 22U && root.value("schema", 0U) != 23U &&
                                  root.value("schema", 0U) != 24U && root.value("schema", 0U) != 25U &&
                                  root.value("schema", 0U) != 26U && root.value("schema", 0U) != 27U &&
                                  root.value("schema", 0U) != 28U && root.value("schema", 0U) != 29U &&
                                  root.value("schema", 0U) != 30U && root.value("schema", 0U) != 31U &&
                                  root.value("schema", 0U) != 32U && root.value("schema", 0U) != 33U &&
                                  root.value("schema", 0U) != 34U && root.value("schema", 0U) != 35U &&
                                  root.value("schema", 0U) != 36U && root.value("schema", 0U) != 37U &&
                                  root.value("schema", 0U) != 38U && root.value("schema", 0U) != 39U &&
                                  root.value("schema", 0U) != 40U && root.value("schema", 0U) != 41U &&
                                  root.value("schema", 0U) != 42U && root.value("schema", 0U) != 43U &&
                                  root.value("schema", 0U) != 44U && root.value("schema", 0U) != 45U &&
                                  root.value("schema", 0U) != 46U && root.value("schema", 0U) != 47U &&
                                  root.value("schema", 0U) != 48U && root.value("schema", 0U) != 49U &&
                                  root.value("schema", 0U) != 50U && root.value("schema", 0U) != 51U &&
                                  root.value("schema", 0U) != 52U &&
                                  root.value("schema", 0U) != 53U &&
                                  root.value("schema", 0U) != 54U &&
                                  root.value("schema", 0U) != 56U &&
                                  root.value("schema", 0U) != compact_snapshot_schema_version))
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Semantic snapshot schema is missing or unsupported"));
    try {
        const auto schema = root.value("schema", 0U);
        ProgramSemanticModel model;
        model.model_id = root.at("model_id").get<std::string>();
        if (schema >= 43U) {
            if (!root.contains("memory_state_epoch_identity") ||
                !root.at("memory_state_epoch_identity").is_string())
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                    "Schema-v43 semantic snapshots require a whole-program memory-state epoch identity"));
            model.memory_state_epoch_identity = root.at("memory_state_epoch_identity").get<std::string>();
            if (model.memory_state_epoch_identity != semantic_memory_state_epoch_identity(model.model_id))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                    "Semantic snapshot memory-state epoch does not match its immutable model generation"));
        } else {
            // Older snapshots had only the content-addressed model ID; lift it into the explicit epoch contract.
            model.memory_state_epoch_identity = semantic_memory_state_epoch_identity(model.model_id);
        }
        if (schema >= 44U) {
            if (!root.contains("pending_use_observation_relation_index") ||
                !root.contains("pending_use_observation_drain_restores_completeness") ||
                (!root.at("pending_use_observation_relation_index").is_null() &&
                 !root.at("pending_use_observation_relation_index").is_number_unsigned()) ||
                !root.at("pending_use_observation_drain_restores_completeness").is_boolean())
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                    "Schema-v44 semantic snapshots require a valid relation-use continuation cursor"));
            if (!root.at("pending_use_observation_relation_index").is_null())
                model.pending_use_observation_relation_index =
                    root.at("pending_use_observation_relation_index").get<std::uint32_t>();
            model.pending_use_observation_drain_restores_completeness =
                root.at("pending_use_observation_drain_restores_completeness").get<bool>();
        }
        model.program_identity = root.at("program_identity").get<std::string>();
        if (schema >= 19U) {
            if (!root.contains("source_manifest") || !root.at("source_manifest").is_object() ||
                !root.at("source_manifest").contains("target_architecture_identity") ||
                !root.at("source_manifest").contains("image_set_content_id") ||
                !root.at("source_manifest").contains("modules") ||
                (schema >= 26U && !root.at("source_manifest").contains("module_mapping_is_complete")))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                    "Schema-v19 semantic snapshots require an explicit source-manifest section"));
            const auto& source = root.at("source_manifest");
            if (!source.at("target_architecture_identity").is_null())
                model.source_manifest.target_architecture_identity =
                    source.at("target_architecture_identity").get<std::string>();
            if (!source.at("image_set_content_id").is_null())
                model.source_manifest.image_set_content_id = source.at("image_set_content_id").get<std::string>();
            if (schema >= 26U)
                model.source_manifest.module_mapping_is_complete =
                    source.at("module_mapping_is_complete").get<bool>();
            for (const auto& row : cancellable_rows(source.at("modules"), cancellation))
                model.source_manifest.modules.push_back(SemanticModuleImageMapping{
                    row.at("identity").get<std::string>(), row.at("image_content_id").get<std::string>(),
                    recode::core::Address{recode::core::AddressSpaceId{row.at("space").get<std::string>()},
                                          row.at("load_base").get<std::uint64_t>()},
                    row.at("image_size").get<std::uint64_t>()});
        }
        model.complete = root.at("complete").get<bool>();
        model.target_snapshot_version = root.at("target_snapshot_version").get<std::uint64_t>();
        if (root.contains("machine_data_snapshot_version"))
            model.machine_data_snapshot_version = root.at("machine_data_snapshot_version").get<std::uint64_t>();
        if (schema >= 22U) {
            if (!root.contains("data_manifest") || !root.at("data_manifest").is_object())
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                    "Schema-v22 semantic snapshots require a digest-only machine-data manifest"));
            const auto& data = root.at("data_manifest");
            model.data_manifest.manifest_version = data.at("manifest_version").get<std::uint32_t>();
            model.data_manifest.snapshot_version = data.at("snapshot_version").get<std::uint64_t>();
            model.data_manifest.global_dfg_content_id = data.at("global_dfg_content_id").get<std::string>();
            model.data_manifest.content_id = data.at("content_id").get<std::string>();
            model.data_manifest.relocation_normalized_content_id =
                data.at("relocation_normalized_content_id").get<std::string>();
            if (schema >= 23U) {
                if (!data.contains("derived_image_set_content_id"))
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument,
                        "Schema-v23 machine-data manifests require a derived image-set identity field"));
                if (!data.at("derived_image_set_content_id").is_null())
                    model.data_manifest.derived_image_set_content_id =
                        data.at("derived_image_set_content_id").get<std::string>();
                // Older snapshots did not record that the provider's module list was exhaustive. Their derived
                // digest described the listed mappings only, so migration withdraws the stronger whole-set claim.
                if (schema < 26U)
                    model.data_manifest.derived_image_set_content_id.reset();
            }
            model.data_manifest.mapped_byte_count = data.at("mapped_byte_count").get<std::uint64_t>();
            if (schema >= 58U) {
                if (!data.contains("relocation_inventory_complete"))
                    return std::unexpected(Error::make(
                        DiagnosticCode::invalid_argument,
                        "Schema-v58 machine-data manifests require relocation inventory completeness"));
                model.data_manifest.relocation_inventory_complete =
                    data.at("relocation_inventory_complete").get<bool>();
            } else if (model.data_manifest.manifest_version >= 4U) {
                return std::unexpected(Error::make(
                    DiagnosticCode::invalid_argument,
                    "Schema-v58 machine-data facts cannot be decoded from an older snapshot"));
            }
            model.data_manifest.all_modules_fully_covered = data.at("all_modules_fully_covered").get<bool>();
            for (const auto& row : cancellable_rows(data.at("regions"), cancellation)) {
                SemanticMachineDataRegionIdentity region;
                region.absolute_start =
                    recode::core::Address{recode::core::AddressSpaceId{row.at("space").get<std::string>()},
                    row.at("absolute_start").get<std::uint64_t>()};
                if (!row.at("module_identity").is_null())
                    region.module_identity = row.at("module_identity").get<std::string>();
                if (!row.at("module_relative_start").is_null())
                    region.module_relative_start = row.at("module_relative_start").get<std::uint64_t>();
                region.size_bytes = row.at("size_bytes").get<std::uint64_t>();
                region.content_id = row.at("content_id").get<std::string>();
                region.relocation_normalized_content_id =
                    row.at("relocation_normalized_content_id").get<std::string>();
                region.read_only = row.at("read_only").get<bool>();
                region.executable = row.at("executable").get<bool>();
                if (!row.at("memory_big_endian").is_null())
                    region.memory_big_endian = row.at("memory_big_endian").get<bool>();
                region.stability = static_cast<SemanticIdentityStability>(row.at("stability").get<std::uint8_t>());
                model.data_manifest.regions.push_back(std::move(region));
            }
            const auto decode_address = [](const Json& row) {
                return recode::core::Address{recode::core::AddressSpaceId{row.at("space").get<std::string>()},
                                             row.at("offset").get<std::uint64_t>()};
            };
            for (const auto& row : cancellable_rows(data.at("relocations"), cancellation)) {
                SemanticMachineDataRelocationIdentity relocation;
                relocation.absolute_place = decode_address(row.at("place"));
                if (!row.at("place_module_identity").is_null())
                    relocation.place_module_identity = row.at("place_module_identity").get<std::string>();
                if (!row.at("place_module_relative").is_null())
                    relocation.place_module_relative = row.at("place_module_relative").get<std::uint64_t>();
                relocation.width_bytes = row.at("width_bytes").get<std::uint8_t>();
                if (!row.at("target").is_null())
                    relocation.absolute_target = decode_address(row.at("target"));
                if (!row.at("target_module_identity").is_null())
                    relocation.target_module_identity = row.at("target_module_identity").get<std::string>();
                if (!row.at("target_module_relative").is_null())
                    relocation.target_module_relative = row.at("target_module_relative").get<std::uint64_t>();
                relocation.addend = row.at("addend").get<std::int64_t>();
                relocation.kind = static_cast<GlobalDfgRelocationKind>(row.at("kind").get<std::uint8_t>());
                model.data_manifest.relocations.push_back(std::move(relocation));
            }
            for (const auto& row : cancellable_rows(data.at("modules"), cancellation)) {
                SemanticModuleDataIdentity module;
                module.module_identity = row.at("module_identity").get<std::string>();
                module.image_size = row.at("image_size").get<std::uint64_t>();
                module.covered_byte_count = row.at("covered_byte_count").get<std::uint64_t>();
                module.region_count = row.at("region_count").get<std::uint64_t>();
                module.relocation_count = row.at("relocation_count").get<std::uint64_t>();
                module.complete_image_coverage = row.at("complete_image_coverage").get<bool>();
                if (!row.at("relocation_normalized_content_id").is_null())
                    module.relocation_normalized_content_id =
                        row.at("relocation_normalized_content_id").get<std::string>();
                module.identity_is_module_relative = row.at("identity_is_module_relative").get<bool>();
                model.data_manifest.modules.push_back(std::move(module));
            }
        }
        model.rule_set_version = root.at("rule_set_version").get<std::string>();
        if (model.model_id.empty() || model.program_identity.empty() || model.rule_set_version.empty())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Semantic snapshot identities must not be empty"));
        if (schema >= 15U) {
            // Earlier generations had no trusted external lifetime input table and therefore migrate it as empty.
            for (const auto& row : cancellable_rows(root.at("external_lifetime_effect_contracts"), cancellation)) {
                model.external_lifetime_effect_contracts.push_back(SemanticExternalLifetimeEffectContract{
                    row.at("id").get<std::string>(),
                    recode::core::Address{recode::core::AddressSpaceId{row.at("space").get<std::string>()},
                                          row.at("entry").get<std::uint64_t>()},
                    row.at("may_end_any_object_lifetime").get<bool>()});
            }
        }
        if (schema >= 45U) {
            if (!root.contains("external_memory_no_write_contracts") ||
                !root.at("external_memory_no_write_contracts").is_array())
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                    "Schema-v45 semantic snapshots require the external memory no-write contract table"));
            for (const auto& row : cancellable_rows(root.at("external_memory_no_write_contracts"), cancellation)) {
                model.external_memory_no_write_contracts.push_back(SemanticExternalMemoryNoWriteContract{
                    row.at("id").get<std::string>(),
                    recode::core::Address{recode::core::AddressSpaceId{row.at("space").get<std::string>()},
                                          row.at("entry").get<std::uint64_t>()}});
            }
        }
        if (schema >= 16U) {
            if (!root.contains("build_policy_manifest"))
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Schema-v16 semantic snapshots require a build-policy field"));
            if (!root.at("build_policy_manifest").is_null()) {
                auto policy = decode_build_policy_manifest(root.at("build_policy_manifest"));
                if (!policy)
                    return std::unexpected(policy.error());
                model.build_policy_manifest = std::move(*policy);
            }
        }

        if (schema >= 28U) {
            if (!root.contains("abstract_regions") || !root.at("abstract_regions").is_array() ||
                !root.contains("points_to_facts") || !root.at("points_to_facts").is_array() ||
                !root.contains("escape_facts") || !root.at("escape_facts").is_array())
                return std::unexpected(Error::make(
                    DiagnosticCode::invalid_argument,
                    "Schema-v28 semantic snapshots require explicit regions, points-to, and escape tables"));
            for (const auto& row : cancellable_rows(root.at("abstract_regions"), cancellation)) {
                const auto kind = row.at("kind").get<std::uint8_t>();
                if (kind > std::to_underlying(SemanticAbstractRegionKind::stack_frame))
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument, "Abstract region has an unknown storage kind"));
                SemanticAbstractRegion region;
                region.id = row.at("id").get<std::uint32_t>();
                region.kind = static_cast<SemanticAbstractRegionKind>(kind);
                region.stable_identity = row.at("stable_identity").get<std::string>();
                if (!row.at("address").is_null()) {
                    const auto& address = row.at("address");
                    region.address =
                        recode::core::Address{recode::core::AddressSpaceId{address.at("space").get<std::string>()},
                        address.at("offset").get<std::uint64_t>()};
                }
                if (!row.at("function_scope").is_null())
                    region.function_scope = row.at("function_scope").get<std::uint32_t>();
                region.lifetime_epoch = row.at("lifetime_epoch").get<std::uint32_t>();
                region.open_world = row.at("open_world").get<bool>();
                model.abstract_regions.push_back(std::move(region));
            }
        }

        SemanticProfileInterner<recode::core::AbiCallingConventionProfile,
                                SemanticAbiCallingConventionProfileHash> abi_profile_interner;
        SemanticProfileInterner<GlobalDfgMachineEffectProfile, SemanticMachineEffectProfileHash>
            effect_profile_interner;
        for (const auto& row : cancellable_rows(root.at("functions"), cancellation)) {
            const auto& key = row.at("key");
            recode::core::FunctionKey function{
                recode::core::EntityId{key.at("entity").get<std::string>()},
                recode::core::Address{recode::core::AddressSpaceId{key.at("space").get<std::string>()},
                                      key.at("entry").get<std::uint64_t>()}};
            SemanticFunctionManifest function_manifest;
            std::vector<SemanticSourceBodyRange> function_ranges;
            function_manifest.function = std::move(function);
            function_manifest.function_anchor = row.at("anchor").get<std::string>();
            function_manifest.function_content_id = row.at("content").get<std::string>();
            if (schema >= 20U) {
                if (!row.contains("anchor_material"))
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument,
                        "Schema-v20 function manifests require anchor collision-verification material"));
                function_manifest.function_anchor_material = row.at("anchor_material").get<std::string>();
            }
            if (schema >= 19U) {
                if (!row.contains("module_identity") || !row.contains("module_relative_entry"))
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument,
                        "Schema-v19 function manifests require explicit module mapping fields"));
                if (!row.at("module_identity").is_null())
                    function_manifest.module_identity = row.at("module_identity").get<std::string>();
                if (!row.at("module_relative_entry").is_null())
                    function_manifest.module_relative_entry = row.at("module_relative_entry").get<std::uint64_t>();
            }
            if (schema >= 21U) {
                if (!row.contains("source_body_manifest_id") || !row.contains("source_body_content_id") ||
                    !row.contains("source_instruction_count") ||
                    !row.contains("source_exact_instruction_count") ||
                    !row.contains("source_observed_byte_count") || !row.contains("source_body_bytes_complete") ||
                    !row.contains("source_body_ranges") || !row.at("source_body_ranges").is_array())
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument,
                        "Schema-v21 function manifests require explicit source-body coverage fields"));
                function_manifest.source_body_manifest_id = row.at("source_body_manifest_id").get<std::string>();
                if (!row.at("source_body_content_id").is_null())
                    function_manifest.source_body_content_id =
                        row.at("source_body_content_id").get<std::string>();
                function_manifest.source_instruction_count = row.at("source_instruction_count").get<std::uint64_t>();
                function_manifest.source_exact_instruction_count =
                    row.at("source_exact_instruction_count").get<std::uint64_t>();
                function_manifest.source_observed_byte_count =
                    row.at("source_observed_byte_count").get<std::uint64_t>();
                function_manifest.source_body_bytes_complete = row.at("source_body_bytes_complete").get<bool>();
                for (const auto& range_row : cancellable_rows(row.at("source_body_ranges"), cancellation)) {
                    const auto stability = range_row.at("stability").get<std::uint8_t>();
                    if (stability > std::to_underlying(SemanticIdentityStability::absolute_fallback))
                        return std::unexpected(
                            Error::make(DiagnosticCode::invalid_argument,
                            "Semantic source-body range has an unknown stability value"));
                    SemanticSourceBodyRange range;
                    range.absolute_start =
                        recode::core::Address{recode::core::AddressSpaceId{range_row.at("space").get<std::string>()},
                        range_row.at("absolute_start").get<std::uint64_t>()};
                    if (!range_row.at("module_identity").is_null())
                        range.module_identity = range_row.at("module_identity").get<std::string>();
                    if (!range_row.at("module_relative_start").is_null())
                        range.module_relative_start = range_row.at("module_relative_start").get<std::uint64_t>();
                    range.size_bytes = range_row.at("size_bytes").get<std::uint64_t>();
                    range.instruction_count = range_row.at("instruction_count").get<std::uint64_t>();
                    range.content_id = range_row.at("content_id").get<std::string>();
                    range.stability = static_cast<SemanticIdentityStability>(stability);
                    function_ranges.push_back(std::move(range));
                }
            }
            function_manifest.operation_count = row.at("operations").get<std::uint64_t>();
            function_manifest.value_count = row.at("values").get<std::uint64_t>();
            if (schema >= 18U) {
                if (!row.contains("calling_convention_profile") || !row.contains("machine_effect_profile") ||
                    !row.contains("memory_big_endian"))
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument,
                        "Schema-v18 function manifests require explicit machine-profile fields"));
                if (!row.at("calling_convention_profile").is_null()) {
                    auto profile = decode_abi_profile(row.at("calling_convention_profile"));
                    if (!profile)
                        return std::unexpected(profile.error());
                    auto interned = abi_profile_interner.intern(std::move(*profile));
                    function_manifest.calling_convention_profile = std::move(interned.value);
                }
                if (!row.at("machine_effect_profile").is_null()) {
                    auto profile = decode_effect_profile(row.at("machine_effect_profile"));
                    if (!profile)
                        return std::unexpected(profile.error());
                    auto interned = effect_profile_interner.intern(std::move(*profile));
                    function_manifest.machine_effect_profile = std::move(interned.value);
                }
                if (!row.at("memory_big_endian").is_null())
                    function_manifest.memory_big_endian = row.at("memory_big_endian").get<bool>();
            }
            model.source_body_ranges.append_function(function_ranges);
            model.functions.push_back(std::move(function_manifest));
        }
        abi_profile_interner.release_index();
        effect_profile_interner.release_index();
        if (schema >= 20U &&
            (!root.contains("node_index") || !root.at("node_index").is_array()))
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                "Schema-v20 and newer snapshots require a canonical node identity directory"));
        if (schema >= 20U && root.contains("node_index")) {
            for (const auto& row : cancellable_rows(root.at("node_index"), cancellation)) {
                const auto kind = row.at("kind").get<std::uint8_t>();
                if (kind > std::to_underlying(SemanticNodeKind::implicit_entry_port))
                    return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                       "Semantic node index contains an unknown node kind"));
                SemanticNodeIndexEntry entry{row.at("function").get<std::uint32_t>(),
                                             static_cast<SemanticNodeKind>(kind),
                    row.at("local_id").get<GlobalDfgId>(), row.at("occurrence").get<std::uint32_t>()};
                if (schema >= 20U) {
                    if (!row.contains("stable_anchor") || !row.contains("canonical_identity") ||
                        !row.contains("stability"))
                        return std::unexpected(
                            Error::make(DiagnosticCode::invalid_argument,
                            "Schema-v20 node-index rows require canonical identity records"));
                    const auto stability = row.at("stability").get<std::uint8_t>();
                    if (stability > std::to_underlying(SemanticIdentityStability::absolute_fallback))
                        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                            "Semantic node identity has an unknown stability value"));
                    entry.stable_anchor = row.at("stable_anchor").get<std::string>();
                    entry.canonical_identity = row.at("canonical_identity").get<std::string>();
                    entry.stability = static_cast<SemanticIdentityStability>(stability);
                }
                if (schema >= 49U && (!row.contains("exact_group") || !row.contains("semantic_domain")))
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument,
                        "Schema-v49 node-index rows require exact-value and semantic-domain membership"));
                if (row.contains("exact_group") && row.contains("semantic_domain")) {
                    // Optional newer membership fields also let a version-downgraded fixture preserve the exact
                    // unified row contents while exercising unrelated legacy migration boundaries.
                    if (!row.at("exact_group").is_number_unsigned() ||
                        !row.at("semantic_domain").is_number_unsigned())
                        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                            "Semantic node membership IDs must be unsigned integers"));
                    entry.exact_value_group = row.at("exact_group").get<std::uint32_t>();
                    entry.semantic_domain = row.at("semantic_domain").get<std::uint32_t>();
                }
                if (schema >= 57U || row.contains("value_width_bits")) {
                    if (!row.contains("value_width_bits") || !row.at("value_width_bits").is_number_unsigned())
                        return std::unexpected(Error::make(
                            DiagnosticCode::invalid_argument,
                            "Schema-v57 node-index rows require a value width in bits"));
                    entry.value_width_bits = row.at("value_width_bits").get<std::uint32_t>();
                    if (!is_semantic_value_node_kind(entry.kind) && entry.value_width_bits != 0U)
                        return std::unexpected(Error::make(
                            DiagnosticCode::invalid_argument,
                            "Non-value semantic nodes cannot carry an SSA storage width"));
                }
                model.occurrences.push_back(std::move(entry));
            }
        }
        if (schema >= 53U) {
            for (const auto& row : cancellable_rows(root.at("implicit_entry_port_address_spaces"), cancellation)) {
                if (!row.is_string() || row.get_ref<const std::string&>().empty())
                    return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                       "Implicit-entry address-space names must be nonempty strings"));
                model.implicit_entry_port_address_spaces.push_back(row.get<std::string>());
            }
            for (const auto& row : cancellable_rows(root.at("implicit_entry_ports"), cancellation)) {
                model.implicit_entry_ports.push_back(SemanticImplicitEntryPortFact{
                    row.at("occurrence").get<std::uint32_t>(), row.at("space").get<std::uint32_t>(),
                    row.at("offset").get<std::uint64_t>(), row.at("size").get<std::uint64_t>()});
            }
        }
        const bool has_identity_directory = !model.occurrences.empty();
        if (has_identity_directory && validate_handles && !model.occurrences.rebuild_occurrence_index())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                "Semantic node identity rows do not map one-to-one to dense occurrence handles"));
        if (schema >= 49U && root.contains("occurrences"))
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                "Schema-v49 snapshots store occurrence facts only in the canonical node-index directory"));
        if (schema < 49U && root.contains("occurrences")) {
            const auto& occurrence_rows = root.at("occurrences");
            if (!occurrence_rows.is_array())
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument, "Legacy semantic occurrence facts must be an array"));
            std::size_t occurrence_ordinal{};
            for (const auto& row : cancellable_rows(occurrence_rows, cancellation)) {
                const auto kind = row.at("kind").get<std::uint8_t>();
                if (kind > std::to_underlying(SemanticNodeKind::implicit_entry_port))
                    return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                       "Semantic snapshot contains an unknown node kind"));
                const auto occurrence = SemanticOccurrence{
                    row.at("function").get<std::uint32_t>(), static_cast<SemanticNodeKind>(kind),
                    row.at("local_id").get<GlobalDfgId>(), row.at("exact_group").get<std::uint32_t>(),
                    row.at("semantic_domain").get<std::uint32_t>()};
                if (validate_handles && has_identity_directory) {
                    if (occurrence_ordinal >= model.occurrences.size())
                        return std::unexpected(
                            Error::make(DiagnosticCode::invalid_argument,
                            "Semantic occurrence facts outnumber the node identity directory"));
                    const auto identity = model.occurrences[occurrence_ordinal];
                    if (identity.occurrence_index != occurrence_ordinal ||
                        identity.function_index != occurrence.function_index || identity.kind != occurrence.kind ||
                        identity.local_id != occurrence.local_id)
                        return std::unexpected(
                            Error::make(DiagnosticCode::invalid_argument,
                            "Semantic occurrence facts disagree with their canonical node identity"));
                    model.occurrences.modify(occurrence_ordinal, [&](SemanticOccurrence& current) {
                        current.exact_value_group = occurrence.exact_value_group;
                        current.semantic_domain = occurrence.semantic_domain;
                    });
                } else if (!validate_handles && streamed_legacy_occurrences && schema < 20U) {
                    streamed_legacy_occurrences->push_back(occurrence);
                } else if (!validate_handles && streamed_occurrence_memberships) {
                    streamed_occurrence_memberships->push_back(
                        {occurrence.exact_value_group, occurrence.semantic_domain});
                } else if (!has_identity_directory) {
                    model.occurrences.push_back(occurrence);
                }
                ++occurrence_ordinal;
            }
            if (validate_handles && has_identity_directory && occurrence_rows.size() != model.occurrences.size())
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                    "Semantic occurrence facts and node identity rows have different counts"));
        }
        if (validate_handles) {
            if (!has_identity_directory && schema < 20U)
                model.occurrences.sort();
            if (!model.occurrences.rebuild_occurrence_index())
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                    "Semantic occurrence identities do not form a dense, one-to-one directory"));
        }
        if (schema >= 20U) {
            if (!root.contains("cfg_edge_identities") || !root.at("cfg_edge_identities").is_array() ||
                !root.contains("global_storage_identities") || !root.at("global_storage_identities").is_array())
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                    "Schema-v20 snapshots require CFG edge and global-storage identity directories"));
            for (const auto& row : cancellable_rows(root.at("cfg_edge_identities"), cancellation)) {
                const auto stability = row.at("stability").get<std::uint8_t>();
                if (stability > std::to_underlying(SemanticIdentityStability::absolute_fallback))
                    return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                       "Semantic CFG edge identity has an unknown stability value"));
                model.cfg_edge_identities.push_back(SemanticCfgEdgeIdentity{
                    row.at("function").get<std::uint32_t>(), row.at("local_id").get<GlobalDfgId>(),
                    row.at("stable_anchor").get<std::string>(), row.at("canonical_identity").get<std::string>(),
                    static_cast<SemanticIdentityStability>(stability)});
            }
            for (const auto& row : cancellable_rows(root.at("global_storage_identities"), cancellation)) {
                SemanticGlobalStorageIdentity storage;
                storage.stable_anchor = row.at("stable_anchor").get<std::string>();
                storage.canonical_identity = row.at("canonical_identity").get<std::string>();
                storage.memory_space = row.at("memory_space").get<std::string>();
                if (!row.at("module_identity").is_null())
                    storage.module_identity = row.at("module_identity").get<std::string>();
                if (!row.at("module_relative_start").is_null())
                    storage.module_relative_start = row.at("module_relative_start").get<std::uint64_t>();
                storage.absolute_start = row.at("absolute_start").get<std::uint64_t>();
                storage.size_bytes = row.at("size_bytes").get<std::uint64_t>();
                const auto stability = row.at("stability").get<std::uint8_t>();
                if (stability > std::to_underlying(SemanticIdentityStability::absolute_fallback))
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument,
                                                       "Semantic global-storage identity has an unknown stability value"));
                storage.stability = static_cast<SemanticIdentityStability>(stability);
                storage.access_operation_occurrences =
                    row.at("access_operation_occurrences").get<std::vector<std::uint32_t>>();
                model.global_storage_identities.push_back(std::move(storage));
            }
        }
        for (const auto& row : cancellable_rows(root.at("exact_value_groups"), cancellation))
            append_semantic_exact_value_group(
                model, SemanticExactValueGroup{row.at("id").get<std::uint32_t>(),
                                               row.at("members").get<std::vector<std::uint32_t>>()});
        for (const auto& row : cancellable_rows(root.at("semantic_domains"), cancellation))
            append_semantic_domain(model, SemanticDomain{row.at("id").get<std::uint32_t>(),
                                                         row.at("members").get<std::vector<std::uint32_t>>(),
                                                         row.at("rules").get<std::vector<std::string>>()});
        for (const auto& row : cancellable_rows(root.at("tag_assignments"), cancellation)) {
            const auto strength = row.at("strength").get<std::uint8_t>();
            if (strength > std::to_underlying(SemanticEvidenceStrength::unknown))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument, "Semantic tag has an unknown evidence strength"));
            model.tag_assignments.push_back(SemanticTagAssignment{
                row.at("tag").get<std::string>(), row.at("domain").get<std::uint32_t>(),
                row.at("context").get<std::uint32_t>(), static_cast<SemanticEvidenceStrength>(strength)});
        }
        for (const auto& row : cancellable_rows(root.at("object_groups"), cancellation)) {
            SemanticObjectGroup object{
                row.at("id").get<std::uint32_t>(), row.at("roots").get<std::vector<std::uint32_t>>(),
                                       row.at("fields").get<std::vector<std::uint32_t>>(),
                                       row.at("related").get<std::vector<std::uint32_t>>(),
                                       row.at("incomplete").get<bool>()};
            if (schema >= 12U) {
                const auto shape = optional_handle(row.at("observed_layout_shape"), "observed-layout shape");
                if (!shape)
                    return std::unexpected(shape.error());
                object.observed_layout_shape = *shape;
            }
            if (schema >= 13U && !row.at("origin").is_null()) {
                const auto& origin_row = row.at("origin");
                const auto kind = origin_row.at("kind").get<std::uint8_t>();
                const auto strength = origin_row.at("strength").get<std::uint8_t>();
                if (kind > std::to_underlying(SemanticObjectOriginKind::stack_frame) ||
                    strength > std::to_underlying(SemanticEvidenceStrength::unknown))
                    return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                       "Semantic object origin has an unknown kind or strength"));
                std::optional<recode::core::Address> address;
                if (!origin_row.at("address").is_null()) {
                    const auto& location = origin_row.at("address");
                    address =
                        recode::core::Address{recode::core::AddressSpaceId{location.at("space").get<std::string>()},
                        location.at("offset").get<std::uint64_t>()};
                }
                std::optional<std::uint32_t> function_scope;
                if (!origin_row.at("function_scope").is_null())
                    function_scope = origin_row.at("function_scope").get<std::uint32_t>();
                const auto origin_kind = static_cast<SemanticObjectOriginKind>(kind);
                const bool addressed_origin = origin_kind == SemanticObjectOriginKind::absolute_storage ||
                                               origin_kind == SemanticObjectOriginKind::thread_local_storage;
                // A streamed object-group batch is decoded before the final function table is cross-validated.
                // Preserve the intrinsic origin shape here, then defer only the function-index bound to the final
                // whole-model validation pass where all function rows are available.
                if ((addressed_origin && (!address || function_scope)) ||
                    (origin_kind == SemanticObjectOriginKind::stack_frame &&
                     (address || !function_scope ||
                      (validate_handles && *function_scope >= model.functions.size()))) ||
                    (origin_kind == SemanticObjectOriginKind::unknown && (address || function_scope)))
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument,
                                                       "Semantic object origin has incompatible scope and location fields"));
                object.origin = SemanticObjectOrigin{origin_kind, std::move(address), function_scope,
                                                    static_cast<SemanticEvidenceStrength>(strength)};
            }
            if (schema >= 14U)
                object.memory_state_fact_indexes =
                    row.at("memory_state_facts").get<std::vector<std::uint32_t>>();
            if (schema >= 28U) {
                const auto region = optional_handle(row.at("abstract_region"), "abstract region");
                if (!region)
                    return std::unexpected(region.error());
                object.abstract_region = *region;
                object.lifetime_epoch = row.at("lifetime_epoch").get<std::uint32_t>();
            }
            if (schema >= 38U)
                object.stack_activation_ambiguous = row.at("stack_activation_ambiguous").get<bool>();
            model.object_groups.push_back(std::move(object));
        }
        for (const auto& row : cancellable_rows(root.at("fields"), cancellation)) {
            std::optional<SemanticBitRange> bits;
            if (!row.at("bits").is_null()) {
                const auto begin = row.at("bits").at("begin").get<std::uint32_t>();
                const auto end = row.at("bits").at("end").get<std::uint32_t>();
                if (begin >= end)
                    return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                       "Semantic field has an empty or reversed bit range"));
                bits = SemanticBitRange{begin, end};
            }
            std::vector<SemanticBitRangeMapping> bit_mappings;
            if (schema >= 32U) {
                auto decoded_mappings = decode_bit_mappings(row.at("bit_mappings"), "field");
                if (!decoded_mappings)
                    return std::unexpected(decoded_mappings.error());
                bit_mappings = std::move(*decoded_mappings);
            }
            std::vector<SemanticAddressIndexTerm> terms;
            for (const auto& term : cancellable_rows(row.at("address_terms"), cancellation))
                terms.push_back(SemanticAddressIndexTerm{term.at("index").get<std::uint32_t>(),
                                                         term.at("stride").get<std::int64_t>()});
            const auto strength = row.at("strength").get<std::uint8_t>();
            if (strength > std::to_underlying(SemanticEvidenceStrength::unknown))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument, "Semantic field has an unknown evidence strength"));
            const auto stride = optional_signed_integer(row.at("array_stride"), "array stride");
            if (!stride)
                return std::unexpected(stride.error());
            const auto content = optional_handle(row.at("content"), "content occurrence");
            if (!content)
                return std::unexpected(content.error());
            const auto projection_source = schema >= 11U
                ? optional_handle(row.at("projection_source_field"), "projected source field")
                : Result<std::optional<std::uint32_t>>{std::optional<std::uint32_t>{}};
            const auto projection_call = schema >= 11U
                ? optional_handle(row.at("projection_call_occurrence"), "field projection call")
                : Result<std::optional<std::uint32_t>>{std::optional<std::uint32_t>{}};
            const auto projection_actual = schema >= 11U
                ? optional_handle(row.at("projection_actual_occurrence"), "field projection actual argument")
                : Result<std::optional<std::uint32_t>>{std::optional<std::uint32_t>{}};
            const auto projection_displacement = schema >= 11U
                ? optional_signed_integer(row.at("projection_byte_displacement"), "field projection displacement")
                : Result<std::optional<std::int64_t>>{std::optional<std::int64_t>{}};
            if (!projection_source)
                return std::unexpected(projection_source.error());
            if (!projection_call)
                return std::unexpected(projection_call.error());
            if (!projection_actual)
                return std::unexpected(projection_actual.error());
            if (!projection_displacement)
                return std::unexpected(projection_displacement.error());
            model.fields.push_back(SemanticFieldObservation{
                row.at("owner").get<std::uint32_t>(), row.at("offset").get<std::int64_t>(),
                row.at("width").get<std::uint32_t>(), bits, std::move(bit_mappings), *stride, std::move(terms),
                row.at("operation").get<std::uint32_t>(), *content, row.at("guard").get<std::string>(),
                static_cast<SemanticEvidenceStrength>(strength), row.at("context").get<std::uint32_t>(),
                row.at("write").get<bool>(),
                *projection_source, *projection_call, *projection_actual, *projection_displacement});
        }
        if (schema >= 14U) {
            for (const auto& row : cancellable_rows(root.at("memory_state_facts"), cancellation)) {
                SemanticMemoryStateFact fact;
                fact.owner_group = row.at("owner").get<std::uint32_t>();
                fact.byte_offset = row.at("offset").get<std::int64_t>();
                fact.access_width_bytes = row.at("width").get<std::uint32_t>();
                if (schema >= 35U) {
                    std::optional<SemanticBitRange> logical_bits;
                    if (!row.at("logical_bits").is_null()) {
                        const auto begin = row.at("logical_bits").at("begin").get<std::uint32_t>();
                        const auto end = row.at("logical_bits").at("end").get<std::uint32_t>();
                        if (begin >= end)
                            return std::unexpected(
                                Error::make(DiagnosticCode::invalid_argument,
                                "Semantic memory-state field bit range is empty or reversed"));
                        logical_bits = SemanticBitRange{begin, end};
                    }
                    const auto bit_mappings = decode_bit_mappings(row.at("bit_mappings"), "memory-state field");
                    if (!bit_mappings)
                        return std::unexpected(bit_mappings.error());
                    fact.logical_bits = logical_bits;
                    fact.bit_mappings = std::move(*bit_mappings);
                }
                fact.access_operation_occurrence = row.at("access_operation").get<std::uint32_t>();
                fact.context_id = row.at("context").get<std::uint32_t>();
                fact.complete = row.at("complete").get<bool>();
                const auto strength = row.at("strength").get<std::uint8_t>();
                if (strength > std::to_underlying(SemanticEvidenceStrength::unknown))
                    return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                       "Semantic memory-state fact has an unknown strength"));
                fact.strength = static_cast<SemanticEvidenceStrength>(strength);
                for (const auto& alternative_row : cancellable_rows(row.at("alternatives"), cancellation)) {
                    const auto alternative_strength = alternative_row.at("strength").get<std::uint8_t>();
                    if (alternative_strength > std::to_underlying(SemanticEvidenceStrength::unknown))
                        return std::unexpected(
                            Error::make(DiagnosticCode::invalid_argument,
                            "Semantic memory-state alternative has an unknown strength"));
                    std::optional<std::uint64_t> constant;
                    if (!alternative_row.at("constant").is_null())
                        constant = alternative_row.at("constant").get<std::uint64_t>();
                    SemanticMemoryStateAlternative alternative;
                    alternative.constant_value = constant;
                    alternative.guard = alternative_row.at("guard").get<std::string>();
                    alternative.strength = static_cast<SemanticEvidenceStrength>(alternative_strength);
                    if (schema >= 40U) {
                        for (const auto& source_row : cancellable_rows(alternative_row.at("sources"), cancellation)) {
                            SemanticMemoryStateSourceFragment source;
                            source.source_operation_occurrence = source_row.at("operation").get<std::uint32_t>();
                            source.value_occurrence = source_row.at("value").get<std::uint32_t>();
                            source.context_ids = source_row.at("contexts").get<std::vector<std::uint32_t>>();
                            auto source_bit_mappings = decode_memory_bit_mappings(source_row.at("source_bit_mappings"));
                            if (!source_bit_mappings)
                                return std::unexpected(source_bit_mappings.error());
                            source.source_bit_mappings = std::move(*source_bit_mappings);
                            alternative.sources.push_back(std::move(source));
                        }
                    } else {
                        // Older schemas stored one STORE per alternative and could not retain typed source contexts
                        // beyond schema 32; lift that row into the fragment representation without inventing data.
                        SemanticMemoryStateSourceFragment source;
                        source.source_operation_occurrence =
                            alternative_row.at("source_operation").get<std::uint32_t>();
                        source.value_occurrence = alternative_row.at("value").get<std::uint32_t>();
                        const auto context_id = schema >= 33U
                            ? alternative_row.at("context").get<std::uint32_t>()
                            : std::numeric_limits<std::uint32_t>::max();
                        if (context_id != std::numeric_limits<std::uint32_t>::max())
                            source.context_ids.push_back(context_id);
                        if (schema >= 35U) {
                            auto source_bit_mappings =
                                decode_memory_bit_mappings(alternative_row.at("source_bit_mappings"));
                            if (!source_bit_mappings)
                                return std::unexpected(source_bit_mappings.error());
                            source.source_bit_mappings = std::move(*source_bit_mappings);
                        }
                        alternative.sources.push_back(std::move(source));
                    }
                    if (schema >= 34U) {
                        for (const auto& route_row : cancellable_rows(alternative_row.at("invocation_routes"), cancellation)) {
                            const auto call_occurrence =
                                optional_handle(route_row.at("call"), "memory-state invocation call occurrence");
                            if (!call_occurrence)
                                return std::unexpected(call_occurrence.error());
                            const auto relation_indexes =
                                route_row.at("bindings").get<std::vector<std::uint32_t>>();
                            std::optional<recode::core::StorageLocation> caller_memory_base;
                            if (!route_row.at("caller_memory_base").is_null()) {
                                auto storage = decode_storage(route_row.at("caller_memory_base"));
                                if (!storage)
                                    return std::unexpected(storage.error());
                                caller_memory_base = std::move(*storage);
                            }
                            std::optional<recode::core::StorageLocation> callee_memory_base;
                            if (!route_row.at("callee_memory_base").is_null()) {
                                auto storage = decode_storage(route_row.at("callee_memory_base"));
                                if (!storage)
                                    return std::unexpected(storage.error());
                                callee_memory_base = std::move(*storage);
                            }
                            std::optional<std::int64_t> caller_memory_offset;
                            std::optional<std::int64_t> callee_memory_offset;
                            if (schema >= 36U) {
                                if (!route_row.at("caller_memory_offset").is_null())
                                    caller_memory_offset = route_row.at("caller_memory_offset").get<std::int64_t>();
                                if (!route_row.at("callee_memory_offset").is_null())
                                    callee_memory_offset = route_row.at("callee_memory_offset").get<std::int64_t>();
                            }
                            SemanticMemoryInvocationRoute route;
                            route.call_occurrence = *call_occurrence;
                            route.guard = route_row.at("guard").get<std::string>();
                            if (schema >= 37U) {
                                const auto caller_context = optional_handle(route_row.at("caller_context"),
                                    "memory-state invocation caller context");
                                if (!caller_context)
                                    return std::unexpected(caller_context.error());
                                route.caller_context_id = *caller_context;
                            }
                            route.caller_memory_base = std::move(caller_memory_base);
                            route.caller_memory_offset = caller_memory_offset;
                            route.callee_memory_base = std::move(callee_memory_base);
                            route.callee_memory_offset = callee_memory_offset;
                            route.argument_relation_indexes = relation_indexes;
                            if (schema >= 39U) {
                                for (const auto& binding_row : cancellable_rows(route_row.at("guard_field_bindings"), cancellation)) {
                                    route.caller_guard_field_bindings.push_back(SemanticMemoryGuardFieldBinding{
                                        binding_row.at("alternative").get<std::uint32_t>(),
                                        binding_row.at("predicate").get<std::uint32_t>(),
                                        binding_row.at("left").get<bool>(),
                                        binding_row.at("field").get<std::uint32_t>(),
                                        binding_row.at("base_root").get<std::uint32_t>(),
                                        binding_row.at("argument").is_null()
                                            ? std::nullopt
                                            : std::optional<std::uint32_t>{
                                                  binding_row.at("argument").get<std::uint32_t>()}});
                                }
                            }
                            route.binding_complete = route_row.at("complete").get<bool>();
                            alternative.invocation_routes.push_back(std::move(route));
                        }
                        alternative.invocation_routes_complete =
                            alternative_row.at("invocation_routes_complete").get<bool>();
                    }
                    fact.alternatives.push_back(std::move(alternative));
                }
                model.memory_state_facts.push_back(std::move(fact));
            }
        }
        if (schema >= 28U) {
            for (const auto& row : cancellable_rows(root.at("points_to_facts"), cancellation)) {
                const auto target_group = optional_handle(row.at("target_group"), "points-to target object group");
                if (!target_group)
                    return std::unexpected(target_group.error());
                const auto strength = row.at("strength").get<std::uint8_t>();
                if (strength > std::to_underlying(SemanticEvidenceStrength::unknown))
                    return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                       "Points-to fact has an unknown evidence strength"));
                append_semantic_points_to_fact(
                    model,
                    SemanticPointsToFact{
                    row.at("pointer").get<std::uint32_t>(), row.at("region").get<std::uint32_t>(),
                    *target_group, row.at("context").get<std::uint32_t>(),
                    row.at("supports").get<std::vector<std::uint32_t>>(),
                    static_cast<SemanticEvidenceStrength>(strength), row.at("target_set_open").get<bool>(),
                    schema >= 29U && !row.at("region_displacement").is_null()
                        ? std::optional<std::int64_t>{row.at("region_displacement").get<std::int64_t>()}
                        : std::nullopt});
            }
            if (schema >= 41U) {
                // Schema 41 is the first format that promises resumability, so missing queue metadata is corruption.
                if (!root.contains("pending_dependencies") || !root.at("pending_dependencies").is_array() ||
                    !root.contains("pending_dependency_session_identity") ||
                    !root.contains("pending_dependency_drain_restores_completeness"))
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument,
                        "Schema-v41 semantic snapshots require an explicit resumable dependency worklist"));
                model.pending_dependency_session_identity =
                    root.at("pending_dependency_session_identity").get<std::string>();
                model.pending_dependency_drain_restores_completeness =
                    root.at("pending_dependency_drain_restores_completeness").get<bool>();
                for (const auto& row : cancellable_rows(root.at("pending_dependencies"), cancellation)) {
                    const auto target_group = optional_handle(row.at("source_target_group"),
                                                             "pending dependency source object group");
                    std::optional<SemanticBitRange> bit_demand;
                    if (!row.at("bit_demand").is_null()) {
                        const auto begin = row.at("bit_demand").at("begin").get<std::uint32_t>();
                        const auto end = row.at("bit_demand").at("end").get<std::uint32_t>();
                        if (begin >= end)
                            return std::unexpected(
                                Error::make(DiagnosticCode::invalid_argument,
                                "Pending dependency contains an empty or reversed bit demand"));
                        bit_demand = SemanticBitRange{begin, end};
                    }
                    const auto memory_epoch = optional_handle(row.at("memory_epoch_fact"),
                                                              "pending dependency memory epoch");
                    const auto strength = row.at("source_strength").get<std::uint8_t>();
                    const auto role = row.at("role").get<std::uint8_t>();
                    if (!target_group || !memory_epoch)
                        return std::unexpected(!target_group ? target_group.error()
                                                             : memory_epoch.error());
                    if (strength > std::to_underlying(SemanticEvidenceStrength::unknown) ||
                        role > std::to_underlying(SemanticUseRole::callback_event))
                        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                           "Pending dependency contains an unknown enum value"));
                    std::optional<std::int64_t> displacement;
                    if (!row.at("source_byte_displacement").is_null())
                        displacement = row.at("source_byte_displacement").get<std::int64_t>();
                    std::optional<std::uint64_t> transfer_ordinal;
                    if (schema >= 42U && !row.contains("transfer_ordinal"))
                        return std::unexpected(
                            Error::make(DiagnosticCode::invalid_argument,
                            "Schema-v42 pending dependency is missing its transfer cursor ordinal"));
                    if (row.contains("transfer_ordinal") && !row.at("transfer_ordinal").is_null())
                        transfer_ordinal = row.at("transfer_ordinal").get<std::uint64_t>();
                    model.pending_dependencies.push_back(SemanticPendingDependency{
                        row.at("source_pointer").get<std::uint32_t>(),
                        row.at("source_region").get<std::uint32_t>(), *target_group,
                        row.at("source_context").get<std::uint32_t>(),
                        static_cast<SemanticEvidenceStrength>(strength),
                        row.at("source_target_set_open").get<bool>(), displacement,
                        row.at("relation").get<std::uint32_t>(),
                        row.at("destination").get<std::uint32_t>(), bit_demand,
                        static_cast<SemanticUseRole>(role), row.at("context").get<std::uint32_t>(),
                        *memory_epoch, transfer_ordinal});
                }
            }
            for (const auto& row : cancellable_rows(root.at("escape_facts"), cancellation)) {
                const auto sink = row.at("sink").get<std::uint8_t>();
                const auto strength = row.at("strength").get<std::uint8_t>();
                if (sink > std::to_underlying(SemanticEscapeSink::callback_capture) ||
                    strength > std::to_underlying(SemanticEvidenceStrength::unknown))
                    return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                       "Escape fact has an unknown sink or evidence strength"));
                const auto boundary = optional_handle(row.at("boundary"), "escape boundary occurrence");
                if (!boundary)
                    return std::unexpected(boundary.error());
                model.escape_facts.push_back(SemanticEscapeFact{
                    row.at("region").get<std::uint32_t>(), row.at("pointer").get<std::uint32_t>(),
                    static_cast<SemanticEscapeSink>(sink), *boundary, row.at("context").get<std::uint32_t>(),
                    static_cast<SemanticEvidenceStrength>(strength), row.at("target_set_open").get<bool>(),
                    schema >= 29U && !row.at("region_displacement").is_null()
                        ? std::optional<std::int64_t>{row.at("region_displacement").get<std::int64_t>()}
                        : std::nullopt});
            }
        }
        if (schema >= 12U) {
            for (const auto& row : cancellable_rows(root.at("observed_layout_shapes"), cancellation)) {
                SemanticObservedLayoutShape shape;
                shape.id = row.at("id").get<std::uint32_t>();
                shape.object_groups = row.at("object_groups").get<std::vector<std::uint32_t>>();
                shape.support_field_indexes = row.at("support_fields").get<std::vector<std::uint32_t>>();
                shape.all_member_groups_complete = row.at("all_member_groups_complete").get<bool>();
                for (const auto& field_row : cancellable_rows(row.at("fields"), cancellation)) {
                    const auto kind_values = field_row.at("value_kinds").get<std::vector<std::uint8_t>>();
                    std::vector<SemanticTypeKind> kinds;
                    kinds.reserve(kind_values.size());
                    for (const auto kind : cancellable_rows(kind_values, cancellation)) {
                        if (kind > std::to_underlying(SemanticTypeKind::boolean_value))
                            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                               "Observed-layout field has an unknown type-use kind"));
                        kinds.push_back(static_cast<SemanticTypeKind>(kind));
                    }
                    std::optional<SemanticBitRange> bits;
                    if (!field_row.at("bits").is_null()) {
                        const auto begin = field_row.at("bits").at("begin").get<std::uint32_t>();
                        const auto end = field_row.at("bits").at("end").get<std::uint32_t>();
                        if (begin >= end)
                            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                               "Observed-layout field has an empty bit range"));
                        bits = SemanticBitRange{begin, end};
                    }
                    std::vector<SemanticBitRangeMapping> bit_mappings;
                    if (schema >= 32U) {
                        auto decoded_mappings = decode_bit_mappings(field_row.at("bit_mappings"),
                                                                    "observed-layout field");
                        if (!decoded_mappings)
                            return std::unexpected(decoded_mappings.error());
                        bit_mappings = std::move(*decoded_mappings);
                    }
                    shape.fields.push_back(SemanticObservedLayoutField{
                        field_row.at("offset").get<std::int64_t>(),
                        field_row.at("width").get<std::uint32_t>(), bits,
                        std::move(bit_mappings),
                        field_row.at("strides").get<std::vector<std::int64_t>>(), std::move(kinds),
                        field_row.at("read").get<bool>(), field_row.at("write").get<bool>()});
                }
                model.observed_layout_shapes.push_back(std::move(shape));
            }
        }
        const auto decode_bit_range = [](const Json& value, std::string_view field)
            -> Result<std::optional<SemanticBitRange>> {
            if (value.is_null())
                return std::optional<SemanticBitRange>{};
            const auto begin = value.at("begin").get<std::uint32_t>();
            const auto end = value.at("end").get<std::uint32_t>();
            if (begin >= end)
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Semantic " + std::string{field} + " range is empty or reversed"));
            return std::optional<SemanticBitRange>{SemanticBitRange{begin, end}};
        };
        for (const auto& row : cancellable_rows(root.at("relations"), cancellation)) {
            const auto kind = row.at("kind").get<std::uint8_t>();
            const auto strength = row.at("strength").get<std::uint8_t>();
            const auto transformation = row.at("transformation").get<std::uint8_t>();
            const auto maximum_relation_kind = schema >= 51U
                ? std::to_underlying(SemanticRelationKind::type_assignability)
                : schema >= 25U
                    ? std::to_underlying(SemanticRelationKind::external_callback_event)
                    : std::to_underlying(SemanticRelationKind::semantic_quantity);
            if (kind > maximum_relation_kind ||
                strength > std::to_underlying(SemanticEvidenceStrength::unknown) ||
                transformation > std::to_underlying(SemanticTransformationKind::unresolved))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument, "Semantic relation contains an unknown enum value"));
            const auto source_bits = decode_bit_range(row.at("source_bits"), "source bit");
            const auto destination_bits = decode_bit_range(row.at("destination_bits"), "destination bit");
            const auto boundary = optional_handle(row.at("boundary"), "relation boundary");
            if (!source_bits)
                return std::unexpected(source_bits.error());
            if (!destination_bits)
                return std::unexpected(destination_bits.error());
            if (!boundary)
                return std::unexpected(boundary.error());
            std::optional<std::int64_t> byte_displacement;
            if (schema >= 10U && !row.at("byte_displacement").is_null())
                byte_displacement = row.at("byte_displacement").get<std::int64_t>();
            std::vector<SemanticRelationSupportBundle> support_bundles;
            bool support_bundles_complete{};
            if (schema >= 46U) {
                if (!row.contains("support_bundles") || !row.at("support_bundles").is_array() ||
                    !row.contains("support_bundles_complete") ||
                    !row.at("support_bundles_complete").is_boolean())
                    return std::unexpected(Error::make(
                        DiagnosticCode::invalid_argument,
                        "Schema-v46+ semantic relations require grouped support provenance and its completeness flag"));
                support_bundles_complete = row.at("support_bundles_complete").get<bool>();
                for (const auto& encoded_bundle : cancellable_rows(row.at("support_bundles"), cancellation)) {
                    if (schema == 46U) {
                        if (!encoded_bundle.is_array())
                            return std::unexpected(
                                Error::make(DiagnosticCode::invalid_argument,
                                "Schema-v46 relation support bundles must be occurrence arrays"));
                        support_bundles.push_back(
                            SemanticRelationSupportBundle{encoded_bundle.get<std::vector<std::uint32_t>>()});
                        continue;
                    }
                    if (!encoded_bundle.is_object() || !encoded_bundle.contains("rule_id") ||
                        !encoded_bundle.contains("rule_version") ||
                        !encoded_bundle.contains("premise_composition") || !encoded_bundle.contains("occurrences") ||
                        !encoded_bundle.at("rule_id").is_number_unsigned() ||
                        !encoded_bundle.at("rule_version").is_number_unsigned() ||
                        !encoded_bundle.at("premise_composition").is_number_unsigned() ||
                        !encoded_bundle.at("occurrences").is_array())
                        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                           "Schema-v47+ relation derivations require rule, version, "
                                                           "composition, and occurrence fields"));
                    if (schema >= 48U &&
                        (!encoded_bundle.contains("premises") || !encoded_bundle.at("premises").is_array()))
                        return std::unexpected(
                            Error::make(DiagnosticCode::invalid_argument,
                            "Schema-v48 relation derivations require explicit premise-occurrence arrays"));
                    const auto rule_id = encoded_bundle.at("rule_id").get<std::uint16_t>();
                    const auto rule_version = encoded_bundle.at("rule_version").get<std::uint16_t>();
                    const auto encoded_premise_composition =
                        encoded_bundle.at("premise_composition").get<std::uint8_t>();
                    // Schema v47 interpreted producer support anchors as logical premises. Preserve its rule identity,
                    // but downgrade that ungrounded composition claim to unknown when migrating the corrected model.
                    const auto premise_composition = schema == 47U
                        ? std::to_underlying(SemanticPremiseComposition::unknown)
                        : encoded_premise_composition;
                    const auto premises = schema >= 48U
                        ? encoded_bundle.at("premises").get<std::vector<std::uint32_t>>()
                        : std::vector<std::uint32_t>{};
                    if ((rule_id == std::to_underlying(SemanticRelationRuleId::field_slot_type_compatibility) &&
                         schema < 50U) ||
                        (rule_id == std::to_underlying(SemanticRelationRuleId::field_slot_type_assignability) &&
                         schema < 51U) ||
                        (rule_id == std::to_underlying(SemanticRelationRuleId::same_type_field_slot_type_transport) &&
                         (schema < 57U || model.rule_set_version != "program-semantic-model.rules.v52")) ||
                        rule_id >
                            std::to_underlying(SemanticRelationRuleId::same_type_field_slot_type_transport) ||
                        encoded_premise_composition >
                            std::to_underlying(SemanticPremiseComposition::all_of) ||
                        premise_composition > std::to_underlying(SemanticPremiseComposition::all_of) ||
                        (rule_id == std::to_underlying(SemanticRelationRuleId::unclassified) &&
                         (rule_version != 0U || premise_composition !=
                                                    std::to_underlying(SemanticPremiseComposition::unknown))) ||
                        (rule_id != std::to_underlying(SemanticRelationRuleId::unclassified) && rule_version == 0U))
                        return std::unexpected(Error::make(
                            DiagnosticCode::invalid_argument,
                            "Semantic relation derivation has an unknown rule or invalid contract version"));
                    support_bundles.push_back(SemanticRelationSupportBundle{
                        encoded_bundle.at("occurrences").get<std::vector<std::uint32_t>>(),
                        static_cast<SemanticRelationRuleId>(rule_id), rule_version,
                        static_cast<SemanticPremiseComposition>(premise_composition), premises});
                }
            }
            model.relations.push_back(SemanticRelationFact{
                static_cast<SemanticRelationKind>(kind), row.at("source").get<std::uint32_t>(),
                row.at("destination").get<std::uint32_t>(), *source_bits, *destination_bits, *boundary,
                row.at("context").get<std::uint32_t>(), row.at("supports").get<std::vector<std::uint32_t>>(),
                static_cast<SemanticEvidenceStrength>(strength), row.at("guard").get<std::string>(),
                static_cast<SemanticTransformationKind>(transformation),
                byte_displacement,
                schema >= 25U ? row.value("environment_contract_id", std::string{}) : std::string{},
                std::move(support_bundles), support_bundles_complete});
        }
        if (schema >= 3U) {
            for (const auto& row : cancellable_rows(root.at("machine_data_reads"), cancellation)) {
                const auto resolution = row.at("resolution").get<std::uint8_t>();
                if (resolution >
                    std::to_underlying(SemanticMachineDataReadResolution::relative_to_place_relocation))
                    return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                       "Machine-data read has an unknown resolution category"));
                std::optional<GlobalDfgRelocationKind> relocation_kind;
                if (!row.at("relocation_kind").is_null()) {
                    const auto raw_kind = row.at("relocation_kind").get<std::uint8_t>();
                    if (raw_kind > std::to_underlying(GlobalDfgRelocationKind::unknown))
                        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                           "Machine-data read has an unknown relocation formula"));
                    relocation_kind = static_cast<GlobalDfgRelocationKind>(raw_kind);
                }
                std::optional<std::string> image_content_id;
                if (schema >= 17U) {
                    if (!row.contains("image_content_id"))
                        return std::unexpected(Error::make(
                            DiagnosticCode::invalid_argument,
                            "Schema-v17-or-newer machine-data reads require an image-content identity field"));
                    if (!row.at("image_content_id").is_null())
                        image_content_id = row.at("image_content_id").get<std::string>();
                    if (resolution != std::to_underlying(SemanticMachineDataReadResolution::unresolved) &&
                        !image_content_id)
                        return std::unexpected(Error::make(
                            DiagnosticCode::invalid_argument,
                            "Resolved schema-v17-or-newer machine-data reads require their source-content identity"));
                }
                model.machine_data_reads.push_back(SemanticMachineDataReadFact{
                    row.at("load_occurrence").get<std::uint32_t>(),
                    recode::core::Address{recode::core::AddressSpaceId{row.at("space").get<std::string>()},
                        row.at("address").get<std::uint64_t>()},
                    row.at("width").get<std::uint32_t>(),
                    row.at("mapped_bytes").get<std::uint32_t>(),
                    row.at("read_only").get<bool>(),
                    row.at("executable").get<bool>(),
                    relocation_kind,
                    static_cast<SemanticMachineDataReadResolution>(resolution),
                    std::move(image_content_id)});
            }
            for (const auto& row : cancellable_rows(root.at("indirect_call_targets"), cancellation)) {
                SemanticIndirectCallTargetFact target;
                target.call_occurrence = row.at("call_occurrence").get<std::uint32_t>();
                target.image_read_indexes = row.at("image_reads").get<std::vector<std::uint32_t>>();
                if (row.contains("value_flow_edges")) {
                    for (const auto& edge_row : cancellable_rows(row.at("value_flow_edges"), cancellation)) {
                        const auto kind = edge_row.at("kind").get<std::uint8_t>();
                        const auto strength = edge_row.at("strength").get<std::uint8_t>();
                        if (kind > std::to_underlying(SemanticIndirectCallFlowKind::target_to_call) ||
                            strength > std::to_underlying(SemanticEvidenceStrength::unknown))
                            return std::unexpected(
                                Error::make(DiagnosticCode::invalid_argument,
                                                               "Indirect-call value-flow edge has an unknown category"));
                        target.value_flow_edges.push_back(SemanticIndirectCallFlowEdge{
                            edge_row.at("source").get<std::uint32_t>(),
                            edge_row.at("destination").get<std::uint32_t>(),
                            static_cast<SemanticIndirectCallFlowKind>(kind),
                            static_cast<SemanticEvidenceStrength>(strength)});
                    }
                }
                target.candidate_function_indexes =
                    row.at("candidate_functions").get<std::vector<std::uint32_t>>();
                for (const auto& entry : cancellable_rows(row.at("candidate_entries"), cancellation))
                    target.candidate_entries.emplace_back(
                        recode::core::AddressSpaceId{entry.at("space").get<std::string>()},
                        entry.at("offset").get<std::uint64_t>());
                target.residual_unknown = row.at("residual_unknown").get<bool>();
                target.expression_resolution_complete = row.at("expression_complete").get<bool>();
                model.indirect_call_targets.push_back(std::move(target));
            }
        }
        if (schema >= 24U) {
            if (!root.contains("virtual_table_metadata") || !root.at("virtual_table_metadata").is_array())
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                    "Schema-v24 semantic snapshots require the virtual-table metadata evidence array"));
            for (const auto& row : cancellable_rows(root.at("virtual_table_metadata"), cancellation)) {
                const auto schema_kind = row.at("schema").get<std::uint8_t>();
                const auto resolution = row.at("resolution").get<std::uint8_t>();
                if (schema_kind > std::to_underlying(SemanticVirtualTableMetadataSchema::msvc_complete_object_locator) ||
                    resolution > std::to_underlying(SemanticVirtualTableMetadataResolution::schema_validated))
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument,
                        "Virtual-table metadata fact contains an unknown schema or resolution category"));
                SemanticVirtualTableMetadataFact fact;
                fact.call_occurrences = row.at("call_occurrences").get<std::vector<std::uint32_t>>();
                fact.table_address_point = recode::core::Address{
                    recode::core::AddressSpaceId{row.at("table_address_point_space").get<std::string>()},
                    row.at("table_address_point").get<std::uint64_t>()};
                fact.metadata_slot = recode::core::Address{
                    recode::core::AddressSpaceId{row.at("metadata_slot_space").get<std::string>()},
                    row.at("metadata_slot").get<std::uint64_t>()};
                if (!row.at("metadata_record").is_null())
                    fact.metadata_record = recode::core::Address{
                        recode::core::AddressSpaceId{row.at("metadata_record").at("space").get<std::string>()},
                        row.at("metadata_record").at("address").get<std::uint64_t>()};
                fact.schema = static_cast<SemanticVirtualTableMetadataSchema>(schema_kind);
                fact.resolution = static_cast<SemanticVirtualTableMetadataResolution>(resolution);
                if (!row.at("object_offset").is_null())
                    fact.object_offset = row.at("object_offset").get<std::int64_t>();
                if (!row.at("encoded_type_name").is_null())
                    fact.encoded_type_name = row.at("encoded_type_name").get<std::string>();
                if (!row.at("hierarchy_attributes").is_null())
                    fact.hierarchy_attributes = row.at("hierarchy_attributes").get<std::uint32_t>();
                if (!row.at("base_class_count").is_null())
                    fact.base_class_count = row.at("base_class_count").get<std::uint32_t>();
                fact.unresolved_reason = row.at("unresolved_reason").get<std::string>();
                for (const auto& read_row : cancellable_rows(row.at("reads"), cancellation)) {
                    const auto read_resolution = read_row.at("resolution").get<std::uint8_t>();
                    if (read_resolution >
                        std::to_underlying(SemanticMachineDataReadResolution::relative_to_place_relocation))
                        return std::unexpected(
                            Error::make(DiagnosticCode::invalid_argument,
                            "Virtual-table metadata read contains an unknown resolution category"));
                    std::optional<GlobalDfgRelocationKind> relocation_kind;
                    if (!read_row.at("relocation_kind").is_null()) {
                        const auto raw_kind = read_row.at("relocation_kind").get<std::uint8_t>();
                        if (raw_kind > std::to_underlying(GlobalDfgRelocationKind::unknown))
                            return std::unexpected(
                                Error::make(DiagnosticCode::invalid_argument,
                                "Virtual-table metadata read contains an unknown relocation formula"));
                        relocation_kind = static_cast<GlobalDfgRelocationKind>(raw_kind);
                    }
                    SemanticVirtualTableMetadataRead read;
                    read.address =
                        recode::core::Address{recode::core::AddressSpaceId{read_row.at("space").get<std::string>()},
                        read_row.at("address").get<std::uint64_t>()};
                    read.width_bytes = read_row.at("width").get<std::uint32_t>();
                    read.mapped_byte_count = read_row.at("mapped_bytes").get<std::uint32_t>();
                    read.read_only = read_row.at("read_only").get<bool>();
                    read.executable = read_row.at("executable").get<bool>();
                    read.relocation_kind = relocation_kind;
                    read.resolution = static_cast<SemanticMachineDataReadResolution>(read_resolution);
                    if (!read_row.at("image_content_id").is_null())
                        read.image_content_id = read_row.at("image_content_id").get<std::string>();
                    fact.reads.push_back(std::move(read));
                }
                model.virtual_table_metadata.push_back(std::move(fact));
            }
        }
        for (const auto& row : cancellable_rows(root.at("type_evidence"), cancellation)) {
            const auto kind = row.at("kind").get<std::uint8_t>();
            const auto strength = row.at("strength").get<std::uint8_t>();
            const auto bound = schema >= 30U
                                   ? row.at("bound").get<std::uint8_t>()
                                   : std::to_underlying(SemanticTypeBoundKind::legacy_symmetric);
            const auto pointer_capability = schema >= 31U
                ? row.at("pointer_capability").get<std::uint8_t>()
                : std::to_underlying(SemanticPointerAccessCapability::none);
            if (kind > std::to_underlying(SemanticTypeKind::boolean_value) ||
                strength > std::to_underlying(SemanticEvidenceStrength::unknown) ||
                bound > std::to_underlying(SemanticTypeBoundKind::upper_requirement) ||
                pointer_capability > std::to_underlying(SemanticPointerAccessCapability::write_pointee) ||
                (pointer_capability != std::to_underlying(SemanticPointerAccessCapability::none) &&
                 (kind != std::to_underlying(SemanticTypeKind::data_pointer) ||
                  bound != std::to_underlying(SemanticTypeBoundKind::upper_requirement))))
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Semantic type evidence contains an unknown enum value"));
            SemanticTypeEvidence evidence{row.at("subject").get<std::uint32_t>(),
                                          static_cast<SemanticTypeKind>(kind),
                row.at("width").get<std::uint32_t>(), row.at("provenance").get<std::uint32_t>(),
                static_cast<SemanticEvidenceStrength>(strength), row.at("context").get<std::uint32_t>(),
                static_cast<SemanticTypeBoundKind>(bound),
                                          static_cast<SemanticPointerAccessCapability>(pointer_capability)};
            if (schema >= 55U && !row.at("subject_bits").is_null()) {
                evidence.subject_bits = SemanticBitRange{row.at("subject_bits").at("begin").get<std::uint32_t>(),
                                                         row.at("subject_bits").at("end").get<std::uint32_t>()};
            }
            if (schema >= 56U) {
                if (!row.at("logical_view_anchor").is_null())
                    evidence.logical_view_anchor_occurrence = row.at("logical_view_anchor").get<std::uint32_t>();
                evidence.logical_view_begin_bit = row.at("logical_view_begin").get<std::uint32_t>();
            }
            model.type_evidence.push_back(std::move(evidence));
        }
        if (schema >= 27U) {
            for (const auto& row : cancellable_rows(root.at("use_observations"), cancellation)) {
                const auto role = row.at("role").get<std::uint8_t>();
                const auto strength = row.at("strength").get<std::uint8_t>();
                if (role > std::to_underlying(SemanticUseRole::callback_event) ||
                    strength > std::to_underlying(SemanticEvidenceStrength::unknown))
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument,
                        "Semantic use observation contains an unknown role or evidence-strength value"));
                const auto optional_u32 = [](const Json& value) -> std::optional<std::uint32_t> {
                    return value.is_null() ? std::nullopt
                                           : std::optional<std::uint32_t>{value.get<std::uint32_t>()};
                };
                std::optional<SemanticBitRange> subject_bits;
                if (!row.at("subject_bits").is_null())
                    subject_bits = SemanticBitRange{row.at("subject_bits").at("begin").get<std::uint32_t>(),
                                                    row.at("subject_bits").at("end").get<std::uint32_t>()};
                model.use_observations.push_back(SemanticUseObservation{
                    row.at("subject").get<std::uint32_t>(), row.at("provenance").get<std::uint32_t>(),
                    static_cast<SemanticUseRole>(role), optional_u32(row.at("operation_input_ordinal")),
                    optional_u32(row.at("abi_argument_ordinal")), optional_u32(row.at("related")),
                    optional_u32(row.at("relation")), subject_bits, row.at("width").get<std::uint32_t>(),
                    row.at("context").get<std::uint32_t>(), static_cast<SemanticEvidenceStrength>(strength)});
            }
        }
        for (const auto& row : cancellable_rows(root.at("contexts"), cancellation)) {
            const auto strength = row.at("strength").get<std::uint8_t>();
            if (strength > std::to_underlying(SemanticEvidenceStrength::unknown))
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Semantic context contains an unknown evidence strength"));
            const auto subject = optional_handle(row.at("subject"), "context subject");
            if (!subject)
                return std::unexpected(subject.error());
            SemanticContextFact context;
            context.id = row.at("id").get<std::uint32_t>();
            context.subject_occurrence = *subject;
            context.predicate = row.at("predicate").get<std::string>();
            context.strength = static_cast<SemanticEvidenceStrength>(strength);
            context.alternative_contexts = row.at("alternatives").get<std::vector<std::uint32_t>>();
            if (schema >= 54U)
                context.conjunctive_contexts =
                    row.value("conjunctive_contexts", std::vector<std::uint32_t>{});
            if (row.contains("function_index"))
                context.function_index = row.at("function_index").get<std::uint32_t>();
            if (row.contains("typed_predicates")) {
                for (const auto& atom : cancellable_rows(row.at("typed_predicates"), cancellation)) {
                    const auto predicate = atom.at("operator").get<std::uint8_t>();
                    const auto predicate_strength = atom.at("strength").get<std::uint8_t>();
                    if (predicate > std::to_underlying(GlobalDfgPredicateOperator::zero) ||
                        predicate_strength > std::to_underlying(SemanticEvidenceStrength::unknown))
                        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                           "Semantic snapshot contains an unknown guard atom enum"));
                    const auto right = optional_handle(atom.at("right"), "guard right operand");
                    const auto comparison = optional_handle(atom.at("comparison"), "guard comparison operation");
                    const auto left_mask = schema >= 9U
                                               ? optional_unsigned_mask(atom.value("left_operand_mask", Json(nullptr)),
                                                                        "guard left operand mask")
                                               : Result<std::optional<std::uint64_t>>{std::optional<std::uint64_t>{}};
                    const auto right_mask = schema >= 9U
                                                ? optional_unsigned_mask(atom.value("right_operand_mask", Json(nullptr)),
                                                                         "guard right operand mask")
                                                : Result<std::optional<std::uint64_t>>{std::optional<std::uint64_t>{}};
                    if (!right)
                        return std::unexpected(right.error());
                    if (!comparison)
                        return std::unexpected(comparison.error());
                    if (!left_mask)
                        return std::unexpected(left_mask.error());
                    if (!right_mask)
                        return std::unexpected(right_mask.error());
                    context.typed_predicates.push_back(SemanticGuardPredicate{
                        atom.at("left").get<std::uint32_t>(), *right,
                        atom.at("branch").get<std::uint32_t>(), *comparison,
                        atom.at("alternative_group").get<GlobalDfgId>(),
                        atom.at("edge").get<GlobalDfgId>(),
                        static_cast<GlobalDfgPredicateOperator>(predicate),
                        static_cast<SemanticEvidenceStrength>(predicate_strength),
                        atom.value("left_width_bits", 0U), atom.value("right_width_bits", 0U),
                        *left_mask, *right_mask});
                }
            }
            if (schema >= 8U && row.contains("guard_alternatives")) {
                for (const auto& route : cancellable_rows(row.at("guard_alternatives"), cancellation)) {
                    SemanticGuardAlternative alternative;
                    alternative.complete = route.at("complete").get<bool>();
                    for (const auto& atom : cancellable_rows(route.at("predicates"), cancellation)) {
                        const auto predicate = atom.at("operator").get<std::uint8_t>();
                        const auto predicate_strength = atom.at("strength").get<std::uint8_t>();
                        if (predicate > std::to_underlying(GlobalDfgPredicateOperator::zero) ||
                            predicate_strength > std::to_underlying(SemanticEvidenceStrength::unknown))
                            return std::unexpected(
                                Error::make(DiagnosticCode::invalid_argument,
                                "Semantic snapshot contains an unknown path predicate enum"));
                        const auto right = optional_handle(atom.at("right"), "path predicate right operand");
                        const auto comparison = optional_handle(atom.at("comparison"),
                                                                "path predicate comparison operation");
                        const auto left_mask = schema >= 9U
                                                   ? optional_unsigned_mask(atom.value("left_operand_mask", Json(nullptr)),
                                                         "path predicate left operand mask")
                                                   : Result<std::optional<std::uint64_t>>{std::optional<std::uint64_t>{}};
                        const auto right_mask = schema >= 9U
                                                    ? optional_unsigned_mask(atom.value("right_operand_mask", Json(nullptr)),
                                                          "path predicate right operand mask")
                                                    : Result<std::optional<std::uint64_t>>{std::optional<std::uint64_t>{}};
                        if (!right)
                            return std::unexpected(right.error());
                        if (!comparison)
                            return std::unexpected(comparison.error());
                        if (!left_mask)
                            return std::unexpected(left_mask.error());
                        if (!right_mask)
                            return std::unexpected(right_mask.error());
                        alternative.predicates.push_back(SemanticGuardPredicate{
                            atom.at("left").get<std::uint32_t>(), *right,
                            atom.at("branch").get<std::uint32_t>(), *comparison,
                            atom.at("alternative_group").get<GlobalDfgId>(),
                            atom.at("edge").get<GlobalDfgId>(),
                            static_cast<GlobalDfgPredicateOperator>(predicate),
                            static_cast<SemanticEvidenceStrength>(predicate_strength),
                            atom.value("left_width_bits", 0U), atom.value("right_width_bits", 0U),
                            *left_mask, *right_mask});
                    }
                    context.guard_alternatives.push_back(std::move(alternative));
                }
            }
            model.contexts.push_back(std::move(context));
        }
        for (const auto& row : cancellable_rows(root.at("frontiers"), cancellation)) {
            const auto occurrence = optional_handle(row.at("occurrence"), "frontier occurrence");
            const auto object = optional_handle(row.at("object"), "frontier object");
            if (!occurrence)
                return std::unexpected(occurrence.error());
            if (!object)
                return std::unexpected(object.error());
            auto context_id = std::numeric_limits<std::uint32_t>::max();
            std::optional<SemanticBitRange> bit_range;
            if (schema >= 6U) {
                context_id = row.at("context").get<std::uint32_t>();
                if (!row.at("bits").is_null()) {
                    const auto begin = row.at("bits").at("begin").get<std::uint32_t>();
                    const auto end = row.at("bits").at("end").get<std::uint32_t>();
                    if (begin >= end)
                        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                            "Semantic frontier has an empty or reversed bit range"));
                    bit_range = SemanticBitRange{begin, end};
                }
            }
            model.frontiers.push_back(SemanticFrontier{row.at("reason").get<std::string>(), *occurrence, *object,
                                                       row.at("explanation").get<std::string>(), context_id,
                                                       bit_range});
        }
        const auto& stats = root.at("statistics");
        // Schema v5 renames a misleading legacy metric to describe the actual pointer-transfer depth.
        const auto pointer_depth = schema >= 5U
                                       ? stats.at("pointer_propagation_depth").get<std::uint64_t>()
                                       : stats.at("fixed_point_rounds").get<std::uint64_t>();
        model.statistics = SemanticModelStatistics{stats.at("functions").get<std::uint64_t>(),
                                                   stats.at("operations").get<std::uint64_t>(),
            stats.at("values").get<std::uint64_t>(), stats.at("memory_accesses").get<std::uint64_t>(),
            stats.at("value_flow_transitions").get<std::uint64_t>(),
            stats.at("value_flow_queries").get<std::uint64_t>(),
            stats.at("call_input_queries").get<std::uint64_t>(),
            stats.at("call_output_queries").get<std::uint64_t>(), pointer_depth};
        if (validate_handles) {
            auto valid = validate_model_handles(model, cancellation);
            if (!valid)
                return std::unexpected(valid.error());
        }
        model.object_groups.compact();
        // The public service rebuilds derived postings once, after it has migrated and refreshed model identity.
        return model;
    } catch (const std::exception& exception) {
        return std::unexpected(Error::make(
            DiagnosticCode::invalid_argument,
            std::format("Semantic snapshot is malformed or contains a value of the wrong type: {}",
                                               exception.what())));
    }
}

/// Streams a snapshot's large arrays into bounded JSON row batches before the final cross-table validation pass.
/// @param encoded_snapshot Exact supported-schema JSON bytes retained by the caller for this decode operation.
/// @param cancellation Operation-local callback poller shared by both syntax passes and typed row conversion.
/// @param metrics Output counters for bounded table staging and parser telemetry.
/// @return Complete value-only semantic model with every dense handle checked after all batches are assembled.
/// @errors Returns invalid_argument for malformed or inconsistent JSON/CBOR, resource_unavailable for a row/depth budget,
///         and cancelled when the caller stops either parser pass or any typed batch conversion.
[[nodiscard]] Result<ProgramSemanticModel> decode_snapshot_tables_streaming(
    std::string_view encoded_snapshot, SnapshotCodecCancellation& cancellation, SnapshotDecodeMetrics& metrics,
    Json::input_format_t input_format = Json::input_format_t::json,
    std::optional<std::uint32_t> expected_container_schema = std::nullopt,
    std::span<const std::string> container_table_names = {},
    std::span<const std::string> compact_key_names = {}) {
    constexpr std::size_t root_table_count{28U};
    constexpr std::size_t maximum_root_properties{root_table_count + snapshot_header_properties.size()};
    constexpr std::size_t maximum_row_estimate_bytes{64U * 1024U * 1024U};
    constexpr std::size_t maximum_batch_estimate_bytes{4U * 1024U * 1024U};
    constexpr std::size_t maximum_batch_rows{8192U};
    constexpr int maximum_snapshot_depth{512};

    const auto root_property_slot = [](std::string_view property) -> std::optional<std::size_t> {
        for (std::size_t index = 0U; index < root_table_count; ++index)
            if (snapshot_table_paths[index].first == property)
                return index;
        for (std::size_t index = 0U; index < snapshot_header_properties.size(); ++index)
            if (snapshot_header_properties[index] == property)
                return root_table_count + index;
        return std::nullopt;
    };
    const auto payload_size = [](const Json& value) -> std::size_t {
        return value.is_string() ? value.get_ref<const std::string&>().size() : 0U;
    };
    const auto budget_error = [] {
        return Error::make(
            DiagnosticCode::resource_unavailable,
                           "Semantic snapshot contains a row that exceeds the bounded decode budget",
                           "Split oversized semantic fact rows at the producer or use a compact table-oriented snapshot format.");
    };
    const auto depth_error = [] {
        return Error::make(DiagnosticCode::resource_unavailable,
                           "Semantic snapshot exceeds the maximum supported nesting depth",
                           "Rebuild the snapshot with bounded nested fact vectors and retry decoding.");
    };

    // The header pass validates complete document syntax while discarding each row's nested payload as it is read.
    // It retains only the small root metadata and empty array containers needed to seed independent row batches.
    cancellation.set_stage(input_format == Json::input_format_t::json ? "json_header_scan" : "cbor_header_scan");
    std::string current_root_property;
    std::string current_nested_property;
    std::optional<std::size_t> active_table;
    int active_array_depth{};
    bool current_root_ignored{};
    bool current_nested_ignored{};
    bool duplicate_known_property{};
    bool unexpected_known_property_type{};
    std::array<bool, maximum_root_properties> seen_root_properties{};
    std::array<bool, snapshot_table_paths.size()> seen_nested_tables{};
    bool row_open{};
    int row_depth{};
    std::size_t row_estimate{};

    Json::parser_callback_t header_callback = [&](int depth, Json::parse_event_t event, Json& parsed) {
        cancellation.observe_parser_event();
        if (depth > maximum_snapshot_depth)
            throw SnapshotDecodeBudgetAbort{depth_error()};
        if (event == Json::parse_event_t::key && depth == 1) {
            current_root_property = parsed.get<std::string>();
            current_nested_property.clear();
            current_root_ignored = false;
            current_nested_ignored = false;
            const auto slot = root_property_slot(current_root_property);
            if (slot && seen_root_properties[*slot]) {
                duplicate_known_property = true;
                current_root_ignored = true;
            } else if (slot) {
                seen_root_properties[*slot] = true;
            } else {
                current_root_ignored = true;
            }
            return !current_root_ignored;
        }
        if (event == Json::parse_event_t::key && depth == 2 &&
            (current_root_property == "source_manifest" || current_root_property == "data_manifest")) {
            current_nested_property = parsed.get<std::string>();
            current_nested_ignored = !known_manifest_member(current_root_property, current_nested_property);
            if (const auto table = snapshot_table_index(current_root_property, current_nested_property, 2);
                table && seen_nested_tables[*table]) {
                duplicate_known_property = true;
                current_nested_ignored = true;
            } else if (table) {
                seen_nested_tables[*table] = true;
            }
            return !current_nested_ignored;
        }
        if (event == Json::parse_event_t::key && depth == 2 &&
            (current_root_property == "statistics" || current_root_property == "build_policy_manifest")) {
            current_nested_property = parsed.get<std::string>();
            current_nested_ignored = !known_fixed_object_member(current_root_property, current_nested_property);
            return !current_nested_ignored;
        }

        if (active_table) {
            const int direct_row_depth = active_array_depth + 1;
            if ((event == Json::parse_event_t::object_start || event == Json::parse_event_t::array_start) &&
                depth == direct_row_depth) {
                row_open = true;
                row_depth = direct_row_depth;
                row_estimate = add_json_payload_estimate(0U, payload_size(parsed));
                return true;
            }
            if (row_open && depth >= row_depth) {
                if ((event == Json::parse_event_t::object_end || event == Json::parse_event_t::array_end) &&
                    depth == row_depth) {
                    metrics.largest_row_estimate_bytes =
                        std::max(metrics.largest_row_estimate_bytes, row_estimate);
                    if (row_estimate > maximum_row_estimate_bytes)
                        throw SnapshotDecodeBudgetAbort{budget_error()};
                    row_open = false;
                    return false;
                }
                if (event == Json::parse_event_t::key || event == Json::parse_event_t::value ||
                    event == Json::parse_event_t::object_start || event == Json::parse_event_t::array_start)
                    row_estimate = add_json_payload_estimate(row_estimate, payload_size(parsed));
                if (row_estimate > maximum_row_estimate_bytes)
                    throw SnapshotDecodeBudgetAbort{budget_error()};
                if (depth > row_depth) {
                    // Retain container skeletons and keys long enough to observe nested payload sizes, but discard
                    // scalar values after estimating them so the header pass never accumulates whole fact rows.
                    return event == Json::parse_event_t::key || event == Json::parse_event_t::object_start ||
                           event == Json::parse_event_t::array_start;
                }
                // Direct row fields stay parseable until the row-end callback so key and scalar payloads are counted.
                return event != Json::parse_event_t::value;
            }
            if (event == Json::parse_event_t::value && depth == direct_row_depth) {
                const auto estimate = add_json_payload_estimate(0U, payload_size(parsed));
                metrics.largest_row_estimate_bytes = std::max(metrics.largest_row_estimate_bytes, estimate);
                if (estimate > maximum_row_estimate_bytes)
                    throw SnapshotDecodeBudgetAbort{budget_error()};
                return false;
            }
            if (event == Json::parse_event_t::array_end && depth == active_array_depth) {
                active_table.reset();
                active_array_depth = 0;
                return true;
            }
        }

        if (current_root_ignored || current_nested_ignored)
            return false;
        if (event == Json::parse_event_t::array_start && depth == 1) {
            if (const auto table = snapshot_table_index(current_root_property, "", 1)) {
                active_table = *table;
                active_array_depth = depth;
                ++metrics.tables_seen;
                metrics.root_table_names.push_back(current_root_property);
                return true;
            }
            if (known_snapshot_root_property(current_root_property))
                unexpected_known_property_type = true;
            return false;
        }
        if (event == Json::parse_event_t::array_start && depth == 2 &&
            (current_root_property == "source_manifest" || current_root_property == "data_manifest")) {
            if (const auto table = snapshot_table_index(current_root_property, current_nested_property, 2)) {
                active_table = *table;
                active_array_depth = depth;
                ++metrics.tables_seen;
                return true;
            }
            if (known_manifest_member(current_root_property, current_nested_property))
                unexpected_known_property_type = true;
            return false;
        }
        if (event == Json::parse_event_t::object_start && depth == 1) {
            const bool object_expected = current_root_property == "source_manifest" ||
                                         current_root_property == "data_manifest" ||
                                         current_root_property == "statistics" ||
                                         current_root_property == "build_policy_manifest";
            if (!object_expected && known_snapshot_root_property(current_root_property))
                unexpected_known_property_type = true;
            return object_expected;
        }
        if (event == Json::parse_event_t::object_start && depth == 2 &&
            (current_root_property == "source_manifest" || current_root_property == "data_manifest")) {
            if (known_manifest_member(current_root_property, current_nested_property))
                unexpected_known_property_type = true;
            return false;
        }
        if (event == Json::parse_event_t::value && depth == 1) {
            if (snapshot_table_index(current_root_property, "", 1)) {
                unexpected_known_property_type = true;
                return false;
            }
            return std::ranges::find(snapshot_header_properties, current_root_property) !=
                   snapshot_header_properties.end();
        }
        if (event == Json::parse_event_t::value && depth == 2 &&
            (current_root_property == "source_manifest" || current_root_property == "data_manifest")) {
            if (snapshot_table_index(current_root_property, current_nested_property, 2)) {
                unexpected_known_property_type = true;
                return false;
            }
            return known_manifest_member(current_root_property, current_nested_property);
        }
        if (event == Json::parse_event_t::object_end && depth == 1)
            return current_root_property == "source_manifest" || current_root_property == "data_manifest" ||
                   current_root_property == "statistics" || current_root_property == "build_policy_manifest";
        if (event == Json::parse_event_t::array_end && depth == 1 && active_table && active_array_depth == depth) {
            active_table.reset();
            active_array_depth = 0;
        }
        return true;
    };

    Json header_root = parse_callback_document(encoded_snapshot, header_callback, input_format);
    if (duplicate_known_property)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Semantic snapshot contains a duplicate schema property"));
    if (unexpected_known_property_type)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic snapshot contains a schema property with the wrong value type"));
    if (!header_root.is_object())
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Semantic snapshot root must be an object"));
    if (expected_container_schema) {
        const auto schema = header_root.find("schema");
        if (schema == header_root.end() || !schema->is_number_unsigned() ||
            schema->get<std::uint32_t>() != *expected_container_schema)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                "Compact snapshot manifest schema does not match its encoded semantic model"));
        auto observed_tables = metrics.root_table_names;
        auto manifest_tables = std::vector<std::string>{container_table_names.begin(), container_table_names.end()};
        std::ranges::sort(observed_tables);
        std::ranges::sort(manifest_tables);
        if (observed_tables != manifest_tables)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                "Compact snapshot table directory does not match its encoded root arrays"));
    }

    cancellation.set_stage("model_reconstruction");
    auto base_model = decode_model_value(header_root, cancellation, false);
    if (!base_model)
        return std::unexpected(base_model.error());
    ProgramSemanticModel model = std::move(*base_model);
    SemanticRowTable<std::array<std::uint32_t, 2U>> legacy_occurrence_memberships;
    SemanticRowTable<SemanticOccurrence> pre_identity_legacy_occurrences;

    // The second pass materializes one row at a time, converts bounded batches with the existing schema decoder,
    // then drops their JSON DOM before advancing to the next batch.
    cancellation.set_stage(input_format == Json::input_format_t::json ? "json_table_stream" : "cbor_table_stream");
    current_root_property.clear();
    current_nested_property.clear();
    active_table.reset();
    active_array_depth = 0;
    row_open = false;
    row_depth = 0;
    row_estimate = 0U;
    std::optional<Error> row_decode_error;
    Json batch_rows = Json::array();
    std::size_t batch_estimate{};
    std::uint64_t active_table_batches{};
    bool legacy_occurrence_table_present{};

    auto flush_batch = [&](std::size_t table) -> bool {
        if (batch_rows.empty() || row_decode_error)
            return !row_decode_error.has_value();
        cancellation.set_stage("model_reconstruction");
        const auto batch_row_count = batch_rows.size();
        if (input_format == Json::input_format_t::cbor) {
            for (auto& row : batch_rows) {
                if (expand_compact_map_keys(row, compact_key_names, 0U,
                                            static_cast<std::size_t>(maximum_snapshot_depth)))
                    continue;
                row_decode_error =
                    Error::make(DiagnosticCode::invalid_argument,
                    "Compact semantic snapshot contains an invalid or duplicate row map-key token");
                batch_rows = Json::array();
                batch_estimate = 0U;
                return false;
            }
        }
        Json batch_root = header_root;
        const auto& [root_property, nested_property] = snapshot_table_paths[table];
        if (nested_property.empty())
            batch_root[std::string{root_property}] = std::move(batch_rows);
        else
            batch_root[std::string{root_property}][std::string{nested_property}] = std::move(batch_rows);
        SemanticRowTable<std::array<std::uint32_t, 2U>> batch_occurrence_memberships;
        SemanticRowTable<SemanticOccurrence> batch_legacy_occurrences;
        const auto schema = header_root.value("schema", 0U);
        auto decoded =
            decode_model_value(batch_root, cancellation, false,
            table == 3U && schema >= 20U && schema < 49U ? &batch_occurrence_memberships : nullptr,
            table == 3U && schema < 20U ? &batch_legacy_occurrences : nullptr);
        if (!decoded) {
            row_decode_error = decoded.error();
            batch_rows = Json::array();
            batch_estimate = 0U;
            return false;
        }
        append_decoded_snapshot_table(model, *decoded, table);
        if (table == 3U) {
            if (schema >= 20U && schema < 49U)
                legacy_occurrence_memberships.append_from(batch_occurrence_memberships);
            else if (schema < 20U)
                pre_identity_legacy_occurrences.append_from(batch_legacy_occurrences);
        }
        ++metrics.batches_decoded;
        ++active_table_batches;
        metrics.rows_decoded += static_cast<std::uint64_t>(batch_row_count);
        metrics.largest_batch_estimate_bytes =
            std::max(metrics.largest_batch_estimate_bytes, batch_estimate);
        batch_rows = Json::array();
        batch_estimate = 0U;
        cancellation.set_stage("json_table_stream");
        return true;
    };

    Json::parser_callback_t table_callback = [&](int depth, Json::parse_event_t event, Json& parsed) {
        cancellation.observe_parser_event();
        if (depth > maximum_snapshot_depth)
            throw SnapshotDecodeBudgetAbort{depth_error()};
        if (event == Json::parse_event_t::key && depth == 1) {
            current_root_property = parsed.get<std::string>();
            current_nested_property.clear();
            return snapshot_table_index(current_root_property, "", 1).has_value() ||
                   current_root_property == "source_manifest" || current_root_property == "data_manifest";
        }
        if (event == Json::parse_event_t::key && depth == 2 &&
            (current_root_property == "source_manifest" || current_root_property == "data_manifest")) {
            current_nested_property = parsed.get<std::string>();
            return snapshot_table_index(current_root_property, current_nested_property, 2).has_value();
        }

        if (active_table) {
            const int direct_row_depth = active_array_depth + 1;
            if ((event == Json::parse_event_t::object_start || event == Json::parse_event_t::array_start) &&
                depth == direct_row_depth) {
                if (row_decode_error)
                    return false;
                row_open = true;
                row_depth = direct_row_depth;
                row_estimate = add_json_payload_estimate(0U, payload_size(parsed));
                return true;
            }
            if (row_open && depth >= row_depth &&
                !((event == Json::parse_event_t::object_end || event == Json::parse_event_t::array_end) &&
                  depth == row_depth)) {
                if (event == Json::parse_event_t::key || event == Json::parse_event_t::value ||
                    event == Json::parse_event_t::object_start || event == Json::parse_event_t::array_start)
                    row_estimate = add_json_payload_estimate(row_estimate, payload_size(parsed));
                if (row_estimate > maximum_row_estimate_bytes)
                    throw SnapshotDecodeBudgetAbort{budget_error()};
                return true;
            }
            if ((event == Json::parse_event_t::object_end || event == Json::parse_event_t::array_end) &&
                depth == direct_row_depth && row_open) {
                metrics.largest_row_estimate_bytes = std::max(metrics.largest_row_estimate_bytes, row_estimate);
                row_open = false;
                if (row_decode_error)
                    return false;
                if (!batch_rows.empty() &&
                    (batch_rows.size() >= maximum_batch_rows ||
                     row_estimate > maximum_batch_estimate_bytes -
                                        std::min(batch_estimate, maximum_batch_estimate_bytes)))
                    static_cast<void>(flush_batch(*active_table));
                if (row_decode_error)
                    return false;
                batch_rows.push_back(std::move(parsed));
                batch_estimate = row_estimate > std::numeric_limits<std::size_t>::max() - batch_estimate
                                     ? std::numeric_limits<std::size_t>::max()
                                     : batch_estimate + row_estimate;
                if (batch_rows.size() >= maximum_batch_rows || batch_estimate >= maximum_batch_estimate_bytes)
                    static_cast<void>(flush_batch(*active_table));
                return false;
            }
            if (event == Json::parse_event_t::value && depth == direct_row_depth) {
                const auto scalar_estimate = add_json_payload_estimate(0U, payload_size(parsed));
                metrics.largest_row_estimate_bytes = std::max(metrics.largest_row_estimate_bytes, scalar_estimate);
                if (row_decode_error)
                    return false;
                if (!batch_rows.empty() &&
                    (batch_rows.size() >= maximum_batch_rows ||
                     scalar_estimate > maximum_batch_estimate_bytes -
                                           std::min(batch_estimate, maximum_batch_estimate_bytes)))
                    static_cast<void>(flush_batch(*active_table));
                if (row_decode_error)
                    return false;
                batch_rows.push_back(std::move(parsed));
                batch_estimate = scalar_estimate > std::numeric_limits<std::size_t>::max() - batch_estimate
                                     ? std::numeric_limits<std::size_t>::max()
                                     : batch_estimate + scalar_estimate;
                if (batch_rows.size() >= maximum_batch_rows || batch_estimate >= maximum_batch_estimate_bytes)
                    static_cast<void>(flush_batch(*active_table));
                return false;
            }
            if ((event == Json::parse_event_t::array_end && depth == active_array_depth) ||
                (event == Json::parse_event_t::object_end && depth == active_array_depth)) {
                static_cast<void>(flush_batch(*active_table));
                if (active_table_batches > 1U)
                    ++metrics.tables_split_across_batches;
                active_table_batches = 0U;
                active_table.reset();
                active_array_depth = 0;
                return true;
            }
        }

        if (event == Json::parse_event_t::array_start && depth == 1) {
            if (const auto table = snapshot_table_index(current_root_property, "", 1)) {
                legacy_occurrence_table_present = legacy_occurrence_table_present || *table == 3U;
                active_table = *table;
                active_array_depth = depth;
                active_table_batches = 0U;
                return true;
            }
            return false;
        }
        if (event == Json::parse_event_t::array_start && depth == 2 &&
            (current_root_property == "source_manifest" || current_root_property == "data_manifest")) {
            if (const auto table = snapshot_table_index(current_root_property, current_nested_property, 2)) {
                active_table = *table;
                active_array_depth = depth;
                active_table_batches = 0U;
                return true;
            }
            return false;
        }
        if (event == Json::parse_event_t::object_start && depth == 1)
            return current_root_property == "source_manifest" || current_root_property == "data_manifest";
        if (event == Json::parse_event_t::value && depth <= 2)
            return false;
        if (event == Json::parse_event_t::object_end && depth == 1)
            return true;
        return true;
    };

    static_cast<void>(parse_callback_document(encoded_snapshot, table_callback, input_format));
    if (row_decode_error)
        return std::unexpected(*row_decode_error);
    const auto schema = header_root.value("schema", 0U);
    if (schema < 20U) {
        for (const auto& occurrence : cancellable_rows(pre_identity_legacy_occurrences, cancellation))
            model.occurrences.push_back(occurrence);
        model.occurrences.sort();
    } else if (schema < 49U && legacy_occurrence_table_present) {
        if (legacy_occurrence_memberships.size() != model.occurrences.size())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                "Legacy occurrence memberships and canonical node rows have different counts"));
    } else if (!legacy_occurrence_memberships.empty() || !pre_identity_legacy_occurrences.empty()) {
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument,
            "Schema-v49 snapshots must not contain a duplicate legacy occurrence table"));
    }
    if (!model.occurrences.rebuild_occurrence_index())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
            "Decoded semantic node rows do not form a dense occurrence directory"));
    if (schema >= 20U && schema < 49U && legacy_occurrence_table_present) {
        for (std::size_t ordinal = 0U; ordinal < legacy_occurrence_memberships.size(); ++ordinal) {
            const auto identity = model.occurrences[ordinal];
            if (identity.occurrence_index != ordinal)
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                    "Legacy node identity rows contain a duplicate or invalid occurrence ordinal"));
            const auto membership = legacy_occurrence_memberships[ordinal];
            model.occurrences.modify(ordinal, [&](SemanticOccurrence& occurrence) {
                occurrence.exact_value_group = membership[0U];
                occurrence.semantic_domain = membership[1U];
            });
        }
    }
    cancellation.set_stage("model_validation");
    auto valid = validate_model_handles(model, cancellation);
    if (!valid)
        return std::unexpected(valid.error());
    model.object_groups.compact();
    return model;
}

} // namespace snapshot_detail

/// Serializes and validates a whole-program semantic model without including binary or graph payloads.
/// @param model Model whose dense tables and source provenance are being persisted.
/// @param is_cancelled Optional nonblocking cancellation probe polled at bounded validation, table, and output steps.
/// @return Deterministic schema-versioned JSON string, or a typed error for cancellation, invalid handles, or limits.
[[nodiscard]] Result<std::string> encode_semantic_snapshot(const ProgramSemanticModel& model, const std::function<bool()>& is_cancelled = {}) {
    telemetry::Span span{"class_recovery.snapshot_codec.encode", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "class_recovery"};
    constexpr std::size_t maximum_snapshot_bytes = 256U * 1024U * 1024U;
    span.attribute("class_recovery.snapshot_codec.cancellation_probe_present", static_cast<bool>(is_cancelled));
    snapshot_detail::SnapshotCodecCancellation cancellation{is_cancelled};
    const auto record_progress = [&] {
        span.attribute("class_recovery.snapshot_codec.cancellation_probe_calls",
                       static_cast<std::int64_t>(cancellation.probe_calls()));
        span.attribute("class_recovery.snapshot_codec.rows_visited",
                       static_cast<std::int64_t>(cancellation.row_count()));
        span.attribute("class_recovery.snapshot_codec.last_stage", cancellation.stage());
    };
    const auto fail = [&](const Error& error, std::string_view stage) -> Result<std::string> {
        record_progress();
        span.fail(error, stage);
        telemetry::log_diagnostic(error.code == DiagnosticCode::cancelled ? telemetry::Severity::info
                                                                          : telemetry::Severity::warning,
                                  "class_recovery", "snapshot_codec_encode", error);
        return std::unexpected(error);
    };
    try {
        cancellation.set_stage("preflight");
        cancellation.checkpoint();
        if (model.program_identity.empty() || model.model_id.empty() || model.rule_set_version.empty())
            return fail(Error::make(DiagnosticCode::invalid_argument,
                                    "Semantic snapshot requires stable model, program, and rule-set identities"),
                        "invalid_identity");
        if (model.memory_state_epoch_identity != semantic_memory_state_epoch_identity(model.model_id))
            return fail(
                Error::make(DiagnosticCode::invalid_argument,
                            "Semantic snapshot memory-state epoch must identify the exact immutable model generation"),
                        "invalid_memory_epoch");
        auto valid = snapshot_detail::validate_model_handles(model, cancellation);
        if (!valid)
            return fail(valid.error(), "model_validation");

        cancellation.set_stage("json_output");
        cancellation.checkpoint();
        std::string encoded;
        snapshot_detail::CancellableSnapshotOutputBuffer buffer{encoded, cancellation, maximum_snapshot_bytes};
        std::ostream output{&buffer};
        output.exceptions(std::ios::badbit | std::ios::failbit);
        snapshot_detail::StreamingJsonObjectWriter writer{output, buffer, encoded};
        try {
            // Each table row is serialized immediately, so completed table DOMs never accumulate beside the model.
            writer.begin();
            snapshot_detail::encode_model_value(model, cancellation, writer);
            writer.finish();
            output.flush();
        } catch (const std::ios_base::failure&) {
            if (buffer.exceeded_limit())
                return fail(Error::make(DiagnosticCode::resource_unavailable,
                                        "Semantic snapshot exceeds the configured serialization limit"),
                            "snapshot_size_limit");
            if (cancellation.aborted())
                throw snapshot_detail::SnapshotCodecAbort{};
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Semantic snapshot JSON output could not be completed"),
                        "json_output_failure");
        }
        cancellation.set_stage("serialization_complete");
        cancellation.checkpoint();
        span.attribute("class_recovery.snapshot_codec.snapshot_bytes", static_cast<std::int64_t>(encoded.size()));
        span.attribute("class_recovery.snapshot_codec.streamed_tables",
                       static_cast<std::int64_t>(writer.table_count()));
        span.attribute("class_recovery.snapshot_codec.streamed_rows",
                       static_cast<std::int64_t>(writer.array_row_count()));
        span.attribute("class_recovery.snapshot_codec.largest_table_payload_bytes",
                       static_cast<std::int64_t>(writer.largest_table_payload_bytes()));
        record_progress();
        span.result("ok");
        telemetry::log(
            telemetry::Severity::debug, "class_recovery",
                       "Encoded semantic snapshot with table-scoped JSON staging",
                       std::array{telemetry::Field{"snapshot_bytes", static_cast<std::int64_t>(encoded.size())},
                                  telemetry::Field{"streamed_tables",
                                                   static_cast<std::int64_t>(writer.table_count())},
                                  telemetry::Field{"streamed_rows",
                                                   static_cast<std::int64_t>(writer.array_row_count())},
                                  telemetry::Field{"largest_table_payload_bytes",
                                                   static_cast<std::int64_t>(writer.largest_table_payload_bytes())}});
        return encoded;
    } catch (const snapshot_detail::SnapshotRowReadFailure& row_failure) {
        return fail(row_failure.error, "implicit_entry_ports_read_failure");
    } catch (const snapshot_detail::SnapshotCodecAbort&) {
        return fail(cancellation.abort_error(), cancellation.stage());
    } catch (const std::exception&) {
        return fail(
            Error::make(DiagnosticCode::invalid_argument, "Semantic model cannot be serialized as strict UTF-8 JSON"),
                    "json_serialization_failure");
    }
}

/// Serializes a semantic model into a versioned CBOR table container for durable compact storage.
/// @param model Model whose dense tables and source provenance are being persisted.
/// @param is_cancelled Optional nonblocking cancellation probe polled during validation, row traversal, and output.
/// @return Binary bytes with a fixed manifest and checksummed top-level table ranges.
/// @errors Returns cancelled, invalid_argument for invalid model facts/UTF-8, or resource_unavailable for limits.
[[nodiscard]] Result<std::string> encode_compact_semantic_snapshot(const ProgramSemanticModel& model, const std::function<bool()>& is_cancelled = {}) {
    telemetry::Span span{"class_recovery.snapshot_codec.encode_compact", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "class_recovery"};
    constexpr std::size_t maximum_snapshot_bytes = 256U * 1024U * 1024U;
    span.attribute("class_recovery.snapshot_codec.snapshot_format", std::string_view{"compact_cbor_tables"});
    span.attribute("class_recovery.snapshot_codec.cancellation_probe_present", static_cast<bool>(is_cancelled));
    snapshot_detail::SnapshotCodecCancellation cancellation{is_cancelled};
    const auto record_progress = [&] {
        span.attribute("class_recovery.snapshot_codec.cancellation_probe_calls",
                       static_cast<std::int64_t>(cancellation.probe_calls()));
        span.attribute("class_recovery.snapshot_codec.rows_visited",
                       static_cast<std::int64_t>(cancellation.row_count()));
        span.attribute("class_recovery.snapshot_codec.last_stage", cancellation.stage());
    };
    const auto fail = [&](const Error& error, std::string_view stage) -> Result<std::string> {
        record_progress();
        span.fail(error, stage);
        telemetry::log_diagnostic(error.code == DiagnosticCode::cancelled ? telemetry::Severity::info
                                                                          : telemetry::Severity::warning,
                                  "class_recovery", "snapshot_codec_encode_compact", error);
        return std::unexpected(error);
    };
    try {
        cancellation.set_stage("preflight");
        cancellation.checkpoint();
        if (model.program_identity.empty() || model.model_id.empty() || model.rule_set_version.empty())
            return fail(Error::make(DiagnosticCode::invalid_argument,
                                    "Semantic snapshot requires stable model, program, and rule-set identities"),
                        "invalid_identity");
        if (model.memory_state_epoch_identity != semantic_memory_state_epoch_identity(model.model_id))
            return fail(
                Error::make(DiagnosticCode::invalid_argument,
                            "Semantic snapshot memory-state epoch must identify the exact immutable model generation"),
                        "invalid_memory_epoch");
        auto valid = snapshot_detail::validate_model_handles(model, cancellation);
        if (!valid)
            return fail(valid.error(), "model_validation");

        cancellation.set_stage("compact_binary_output");
        cancellation.checkpoint();
        std::string encoded;
        snapshot_detail::CancellableSnapshotOutputBuffer buffer{encoded, cancellation, maximum_snapshot_bytes};
        std::ostream output{&buffer};
        output.exceptions(std::ios::badbit | std::ios::failbit);
        snapshot_detail::StreamingCompactSnapshotWriter writer{output, buffer};
        try {
            writer.begin();
            snapshot_detail::encode_model_value(model, cancellation, writer);
            writer.finish();
            output.flush();
        } catch (const std::ios_base::failure&) {
            if (buffer.exceeded_limit())
                return fail(Error::make(DiagnosticCode::resource_unavailable,
                                        "Compact semantic snapshot exceeds the configured serialization limit"),
                            "snapshot_size_limit");
            if (cancellation.aborted())
                throw snapshot_detail::SnapshotCodecAbort{};
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Compact semantic snapshot output could not be completed"),
                        "compact_output_failure");
        }
        cancellation.set_stage("serialization_complete");
        cancellation.checkpoint();
        span.attribute("class_recovery.snapshot_codec.snapshot_bytes", static_cast<std::int64_t>(encoded.size()));
        span.attribute("class_recovery.snapshot_codec.streamed_tables",
                       static_cast<std::int64_t>(writer.table_count()));
        span.attribute("class_recovery.snapshot_codec.streamed_rows",
                       static_cast<std::int64_t>(writer.array_row_count()));
        span.attribute("class_recovery.snapshot_codec.largest_table_payload_bytes",
                       static_cast<std::int64_t>(writer.largest_table_payload_bytes()));
        span.attribute("class_recovery.snapshot_codec.compact_key_dictionary_entries",
                       static_cast<std::int64_t>(writer.compact_key_dictionary_entries()));
        record_progress();
        span.result("ok");
        telemetry::log(
            telemetry::Severity::debug, "class_recovery",
                       "Encoded compact semantic snapshot with checksummed table sections",
                       std::array{telemetry::Field{"snapshot_bytes", static_cast<std::int64_t>(encoded.size())},
                                  telemetry::Field{"snapshot_format", std::string{"compact_cbor_tables"}},
                                  telemetry::Field{"streamed_tables",
                                                   static_cast<std::int64_t>(writer.table_count())},
                                  telemetry::Field{"streamed_rows",
                                                   static_cast<std::int64_t>(writer.array_row_count())},
                                  telemetry::Field{"compact_key_dictionary_entries",
                                        static_cast<std::int64_t>(writer.compact_key_dictionary_entries())}});
        return encoded;
    } catch (const snapshot_detail::SnapshotRowReadFailure& row_failure) {
        return fail(row_failure.error, "implicit_entry_ports_read_failure");
    } catch (const snapshot_detail::SnapshotCodecAbort&) {
        return fail(cancellation.abort_error(), cancellation.stage());
    } catch (const std::exception&) {
        return fail(Error::make(DiagnosticCode::invalid_argument,
                                "Semantic model cannot be serialized as a valid compact snapshot"),
                    "compact_serialization_failure");
    }
}

/// Serializes a compact semantic snapshot directly into a bounded store-owned sink.
/// @param model Model whose stable identities and cross-table indexes are persisted.
/// @param sink Append-only output with bounded header patch support supplied by the snapshot store.
/// @param is_cancelled Optional nonblocking probe polled during validation, row traversal, and buffered writes.
/// @return Success after the complete CBOR container has been emitted and its fixed header finalized.
/// @errors Returns cancelled, invalid_argument for malformed model facts/UTF-8, or resource_unavailable for limits/I/O.
[[nodiscard]] Result<void> encode_compact_semantic_snapshot_to(const ProgramSemanticModel& model, ISemanticSnapshotOutput& sink,
    const std::function<bool()>& is_cancelled = {}) {
    telemetry::Span span{"class_recovery.snapshot_codec.encode_compact_stream", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "class_recovery"};
    constexpr std::size_t maximum_snapshot_bytes = 256U * 1024U * 1024U;
    span.attribute("class_recovery.snapshot_codec.snapshot_format", std::string_view{"compact_cbor_tables"});
    span.attribute("class_recovery.snapshot_codec.output_mode", std::string_view{"store_sink"});
    span.attribute("class_recovery.snapshot_codec.cancellation_probe_present", static_cast<bool>(is_cancelled));
    snapshot_detail::SnapshotCodecCancellation cancellation{is_cancelled};
    const auto record_progress = [&] {
        span.attribute("class_recovery.snapshot_codec.cancellation_probe_calls",
                       static_cast<std::int64_t>(cancellation.probe_calls()));
        span.attribute("class_recovery.snapshot_codec.rows_visited",
                       static_cast<std::int64_t>(cancellation.row_count()));
        span.attribute("class_recovery.snapshot_codec.last_stage", cancellation.stage());
    };
    const auto fail = [&](const Error& error, std::string_view stage) -> Result<void> {
        record_progress();
        span.fail(error, stage);
        telemetry::log_diagnostic(error.code == DiagnosticCode::cancelled ? telemetry::Severity::info
                                                                          : telemetry::Severity::warning,
                                  "class_recovery", "snapshot_codec_encode_compact_stream", error);
        return std::unexpected(error);
    };
    try {
        cancellation.set_stage("preflight");
        cancellation.checkpoint();
        if (model.program_identity.empty() || model.model_id.empty() || model.rule_set_version.empty())
            return fail(Error::make(DiagnosticCode::invalid_argument,
                                    "Semantic snapshot requires stable model, program, and rule-set identities"),
                        "invalid_identity");
        if (model.memory_state_epoch_identity != semantic_memory_state_epoch_identity(model.model_id))
            return fail(
                Error::make(DiagnosticCode::invalid_argument,
                            "Semantic snapshot memory-state epoch must identify the exact immutable model generation"),
                        "invalid_memory_epoch");
        auto valid = snapshot_detail::validate_model_handles(model, cancellation);
        if (!valid)
            return fail(valid.error(), "model_validation");

        cancellation.set_stage("compact_stream_output");
        cancellation.checkpoint();
        snapshot_detail::CancellableSnapshotSinkBuffer buffer{sink, cancellation, maximum_snapshot_bytes};
        std::ostream output{&buffer};
        output.exceptions(std::ios::badbit | std::ios::failbit);
        snapshot_detail::StreamingCompactSnapshotWriter writer{output, buffer};
        try {
            writer.begin();
            snapshot_detail::encode_model_value(model, cancellation, writer);
            writer.finish();
            output.flush();
        } catch (const std::ios_base::failure&) {
            if (buffer.exceeded_limit())
                return fail(Error::make(DiagnosticCode::resource_unavailable,
                                        "Compact semantic snapshot exceeds the configured serialization limit"),
                            "snapshot_size_limit");
            if (cancellation.aborted())
                throw snapshot_detail::SnapshotCodecAbort{};
            if (buffer.output_error())
                return fail(*buffer.output_error(), "sink_write_failure");
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Compact semantic snapshot output could not be completed"),
                        "compact_output_failure");
        }
        cancellation.set_stage("serialization_complete");
        cancellation.checkpoint();
        const auto encoded_bytes = buffer.bytes_appended();
        if (sink.bytes_written() != encoded_bytes || encoded_bytes == 0U)
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Compact semantic snapshot sink reported an inconsistent output length"),
                        "sink_length_mismatch");
        span.attribute("class_recovery.snapshot_codec.snapshot_bytes", static_cast<std::int64_t>(encoded_bytes));
        span.attribute("class_recovery.snapshot_codec.streamed_tables",
                       static_cast<std::int64_t>(writer.table_count()));
        span.attribute("class_recovery.snapshot_codec.streamed_rows",
                       static_cast<std::int64_t>(writer.array_row_count()));
        span.attribute("class_recovery.snapshot_codec.largest_table_payload_bytes",
                       static_cast<std::int64_t>(writer.largest_table_payload_bytes()));
        span.attribute("class_recovery.snapshot_codec.compact_key_dictionary_entries",
                       static_cast<std::int64_t>(writer.compact_key_dictionary_entries()));
        record_progress();
        span.result("ok");
        telemetry::log(
            telemetry::Severity::debug, "class_recovery",
                       "Streamed compact semantic snapshot into the bounded store sink",
                       std::array{telemetry::Field{"snapshot_bytes", static_cast<std::int64_t>(encoded_bytes)},
                                  telemetry::Field{"snapshot_format", std::string{"compact_cbor_tables"}},
                                  telemetry::Field{"streamed_tables",
                                                   static_cast<std::int64_t>(writer.table_count())},
                                  telemetry::Field{"streamed_rows",
                                                   static_cast<std::int64_t>(writer.array_row_count())}});
        return {};
    } catch (const snapshot_detail::SnapshotRowReadFailure& row_failure) {
        return fail(row_failure.error, "implicit_entry_ports_read_failure");
    } catch (const snapshot_detail::SnapshotCodecAbort&) {
        return fail(cancellation.abort_error(), cancellation.stage());
    } catch (const std::exception&) {
        return fail(Error::make(DiagnosticCode::invalid_argument,
                                "Semantic model cannot be serialized as a valid compact snapshot"),
                    "compact_serialization_failure");
    }
}

/// Deserializes one supported semantic-model schema and validates every dense query handle.
/// @param encoded_snapshot Versioned JSON bytes or a compact CBOR table container emitted by this codec.
/// @param is_cancelled Optional nonblocking callback polled before parsing and at bounded parser and model rows.
/// @return Mutable model value with all table references checked. The owning service consumes this single-owner
///         result to rebuild query indexes and apply row spilling before exposing it as immutable.
/// @errors Returns cancelled for a requested stop, invalid_argument for malformed content or a throwing callback,
///         and resource_unavailable when the input is empty or exceeds the configured decoding limit.
[[nodiscard]] Result<std::shared_ptr<ProgramSemanticModel>>
decode_semantic_snapshot(std::string_view encoded_snapshot, const std::function<bool()>& is_cancelled = {}) {
    telemetry::Span span{"class_recovery.snapshot_codec.decode", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "class_recovery"};
    constexpr std::size_t maximum_snapshot_bytes = 256U * 1024U * 1024U;
    span.attribute("class_recovery.snapshot_codec.cancellation_probe_present", static_cast<bool>(is_cancelled));
    span.attribute("class_recovery.snapshot_codec.snapshot_bytes", static_cast<std::int64_t>(encoded_snapshot.size()));
    span.attribute("class_recovery.snapshot_codec.snapshot_format",
                   encoded_snapshot.starts_with(snapshot_detail::compact_snapshot_magic)
                       ? std::string_view{"compact_cbor_tables"} : std::string_view{"json"});
    snapshot_detail::SnapshotCodecCancellation cancellation{is_cancelled};
    snapshot_detail::SnapshotDecodeMetrics decode_metrics;
    const auto bounded_integer_attribute = [](std::size_t value) {
        constexpr auto maximum = static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max());
        return static_cast<std::int64_t>(std::min(value, maximum));
    };
    const auto record_progress = [&] {
        span.attribute("class_recovery.snapshot_codec.cancellation_probe_calls",
                       static_cast<std::int64_t>(cancellation.probe_calls()));
        span.attribute("class_recovery.snapshot_codec.rows_visited",
                       static_cast<std::int64_t>(cancellation.row_count()));
        span.attribute("class_recovery.snapshot_codec.parser_events",
                       static_cast<std::int64_t>(cancellation.parser_event_count()));
        span.attribute("class_recovery.snapshot_codec.last_stage", cancellation.stage());
        span.attribute("class_recovery.snapshot_codec.streaming_decode_passes", std::int64_t{2});
        span.attribute("class_recovery.snapshot_codec.streaming_decode_tables",
                       static_cast<std::int64_t>(decode_metrics.tables_seen));
        span.attribute("class_recovery.snapshot_codec.streaming_decode_rows",
                       static_cast<std::int64_t>(decode_metrics.rows_decoded));
        span.attribute("class_recovery.snapshot_codec.streaming_decode_batches",
                       static_cast<std::int64_t>(decode_metrics.batches_decoded));
        span.attribute("class_recovery.snapshot_codec.streaming_decode_split_tables",
                       static_cast<std::int64_t>(decode_metrics.tables_split_across_batches));
        span.attribute("class_recovery.snapshot_codec.largest_decode_row_estimate_bytes",
                       bounded_integer_attribute(decode_metrics.largest_row_estimate_bytes));
        span.attribute("class_recovery.snapshot_codec.largest_decode_batch_estimate_bytes",
                       bounded_integer_attribute(decode_metrics.largest_batch_estimate_bytes));
        span.attribute("class_recovery.snapshot_codec.decode_row_estimate_budget_bytes",
                       std::int64_t{64 * 1024 * 1024});
        span.attribute("class_recovery.snapshot_codec.decode_batch_estimate_budget_bytes",
                       std::int64_t{4 * 1024 * 1024});
    };
    const auto fail = [&](const Error& error, std::string_view stage)
        -> Result<std::shared_ptr<ProgramSemanticModel>> {
        record_progress();
        span.fail(error, stage);
        telemetry::log_diagnostic(error.code == DiagnosticCode::cancelled ? telemetry::Severity::info
                                                                          : telemetry::Severity::warning,
                                  "class_recovery", "snapshot_codec_decode", error);
        return std::unexpected(error);
    };
    try {
        cancellation.set_stage("preflight");
        cancellation.checkpoint();
        if (encoded_snapshot.empty() || encoded_snapshot.size() > maximum_snapshot_bytes)
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Semantic snapshot is empty or exceeds the decoding size limit"),
                        "snapshot_size_limit");

        std::string_view document = encoded_snapshot;
        snapshot_detail::Json::input_format_t input_format{snapshot_detail::Json::input_format_t::json};
        std::optional<snapshot_detail::CompactSnapshotView> compact_container;
        if (encoded_snapshot.starts_with(snapshot_detail::compact_snapshot_magic)) {
            cancellation.set_stage("compact_manifest_validation");
            auto validated_container = snapshot_detail::validate_compact_snapshot(encoded_snapshot);
            if (!validated_container)
                return fail(validated_container.error(), cancellation.stage());
            compact_container = std::move(*validated_container);
            document = compact_container->payload;
            input_format = snapshot_detail::Json::input_format_t::cbor;
        }
        cancellation.set_stage(input_format == snapshot_detail::Json::input_format_t::json ? "json_header_scan"
                                                                                          : "cbor_header_scan");
        cancellation.checkpoint();
        const auto model = snapshot_detail::decode_snapshot_tables_streaming(
            document, cancellation, decode_metrics, input_format,
            compact_container ? std::optional<std::uint32_t>{compact_container->schema_version} : std::nullopt,
            compact_container ? std::span<const std::string>{compact_container->table_names}
                              : std::span<const std::string>{},
            compact_container ? std::span<const std::string>{compact_container->compact_key_names}
                              : std::span<const std::string>{});
        if (!model)
            return fail(model.error(), cancellation.stage());
        cancellation.set_stage("decode_complete");
        cancellation.checkpoint();
        // Keep the decoder's canonical tables mutable until the service has rebuilt derived indexes and applied its
        // configured spill policy. The service transfers this sole owner instead of cloning every decoded row.
        auto result = std::make_shared<ProgramSemanticModel>(std::move(*model));
        span.attribute("class_recovery.snapshot_codec.function_count",
                       static_cast<std::int64_t>(result->functions.size()));
        span.attribute("class_recovery.snapshot_codec.field_count",
                       static_cast<std::int64_t>(result->fields.size()));
        record_progress();
        span.result("ok");
        telemetry::log(
            telemetry::Severity::debug, "class_recovery",
                       "Decoded semantic snapshot with bounded table-row staging",
            std::array{
                telemetry::Field{"snapshot_bytes", static_cast<std::int64_t>(encoded_snapshot.size())},
                                  telemetry::Field{"streaming_decode_tables",
                                                   static_cast<std::int64_t>(decode_metrics.tables_seen)},
                                  telemetry::Field{"streaming_decode_rows",
                                                   static_cast<std::int64_t>(decode_metrics.rows_decoded)},
                                  telemetry::Field{"streaming_decode_batches",
                                                   static_cast<std::int64_t>(decode_metrics.batches_decoded)},
                                  telemetry::Field{"streaming_decode_split_tables",
                                 static_cast<std::int64_t>(decode_metrics.tables_split_across_batches)},
                                  telemetry::Field{"largest_decode_batch_estimate_bytes",
                                 bounded_integer_attribute(decode_metrics.largest_batch_estimate_bytes)}});
        return result;
    } catch (const snapshot_detail::SnapshotCodecAbort&) {
        return fail(cancellation.abort_error(), cancellation.stage());
    } catch (const snapshot_detail::SnapshotDecodeBudgetAbort& abort) {
        return fail(abort.error, cancellation.stage());
    } catch (const std::exception&) {
        return fail(Error::make(DiagnosticCode::invalid_argument,
                                "Semantic snapshot is malformed or exceeds safe parsing limits"),
                    encoded_snapshot.starts_with(snapshot_detail::compact_snapshot_magic)
                        ? "cbor_parse_or_decode_failure" : "json_parse_or_decode_failure");
    }
}

} // namespace recode::services::class_recovery::detail
