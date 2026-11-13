// Module purpose: Isolate compact semantic-snapshot durability checks from cancellation and parser tests so
// compiler resource use remains bounded and failures identify the durable-container contract directly.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.compact_snapshot_tests;

import std;
import recode.core.address;
import recode.core.address_space;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.core.diagnostics;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.observability.telemetry;
import recode.service.class_recovery;
import recode.service.class_recovery.snapshot_codec;
import recode.service.class_recovery.snapshot_store;
import recode.service.global_dfg;
import global_dfg.test_support;

namespace recode::services::class_recovery::compact_snapshot_tests {

using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::DiagnosticCode;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
using recode::core::contracts::GlobalDfgFunctionInput;
namespace telemetry = recode::observability::telemetry;

/// Owns a unique filesystem root so the durability check cannot reuse another test generation.
class ScopedCompactSnapshotDirectory final {
public:
    /// Creates a unique temporary repository path without publishing files before the test starts.
    /// @param suffix Short scenario label used to keep local failures easy to inspect.
    explicit ScopedCompactSnapshotDirectory(std::string_view suffix)
        : path_(std::filesystem::temp_directory_path() /
                ("recode-psm-compact-snapshot-" + std::string{suffix} + "-" +
                 std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))) {}

    /// Removes only the private root created for this fixture after store objects leave scope.
    ~ScopedCompactSnapshotDirectory() {
        std::error_code ignored_error;
        std::filesystem::remove_all(path_, ignored_error);
    }

    /// Returns the owned repository path passed to the store under test.
    /// @return Stable path whose lifetime matches this fixture.
    [[nodiscard]] const std::filesystem::path& path() const noexcept { return path_; }

private:
    /// Unique repository root owned by the fixture.
    std::filesystem::path path_;
};

/// Builds a legal Low P-code function with a shallow, repeatable COPY chain for snapshot serialization.
/// @param operation_count Number of independent COPY operations to emit.
/// @return One Low P-code function with unique-space outputs and a defined return value.
[[nodiscard]] GlobalDfgFunctionInput compact_snapshot_fixture(std::size_t operation_count) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;

    constexpr std::uint64_t entry{0x8c0000U};
    const std::string function_name{"compact_snapshot_fixture"};
    std::vector<recode::core::PcodeOp> operations;
    operations.reserve(operation_count + 1U);
    const auto input = storage("register", 0x08U, 8U);
    StorageLocation last_output = input;
    for (std::size_t index = 0U; index < operation_count; ++index) {
        const auto destination = storage("unique", entry + 0x100U + index * 8U, 8U);
        operations.push_back(operation(PcodeOpcode::copy, destination, {input}));
        last_output = destination;
    }
    operations.push_back(operation(PcodeOpcode::copy, storage("register", 0U, 8U), {last_output}));
    return function_input(function_name, "ram", entry,
                          {instruction(function_name, Address{AddressSpaceId{"ram"}, entry},
                                       std::move(operations), return_flow())});
}

/// Reads a string-valued span attribute without assuming the attribute exists or has the expected type.
/// @param span Captured span emitted by the service boundary.
/// @param key Bounded attribute name being inspected.
/// @return Attribute value or no value when absent or mistyped.
[[nodiscard]] std::optional<std::string_view> string_attribute(
    const telemetry::CapturedSpanRecord& span, std::string_view key) {
    const auto attribute = std::ranges::find(span.attributes, key, &telemetry::Field::key);
    if (attribute == span.attributes.end())
        return std::nullopt;
    const auto* value = std::get_if<std::string>(&attribute->value);
    return value ? std::optional<std::string_view>{*value} : std::nullopt;
}

/// Reads an integer span attribute without assuming the event recorded it.
/// @param span Captured span emitted by the service boundary.
/// @param key Bounded attribute name being inspected.
/// @return Attribute value or no value when absent or mistyped.
[[nodiscard]] std::optional<std::int64_t> integer_attribute(
    const telemetry::CapturedSpanRecord& span, std::string_view key) {
    const auto attribute = std::ranges::find(span.attributes, key, &telemetry::Field::key);
    if (attribute == span.attributes.end())
        return std::nullopt;
    const auto* value = std::get_if<std::int64_t>(&attribute->value);
    return value ? std::optional<std::int64_t>{*value} : std::nullopt;
}

/// Verifies deterministic compact bytes, public decoding, streaming persistence, and corruption rejection.
/// @post Both store APIs preserve the same canonical byte identity and corrupted containers remain rejected.
TEST(ClassRecoverySnapshotCodec, CompactBinaryTableDirectoryRoundTripsAndRejectsCorruption) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph = global_dfg->build_function(compact_snapshot_fixture(96U));
    ASSERT_TRUE(graph) << graph.error().message;
    const auto model = semantic_service->build(*global_dfg, "snapshot-codec-compact-container-v1");
    ASSERT_TRUE(model) << model.error().message;
    ASSERT_NE(*model, nullptr);

    const auto encoded = semantic_service->encode_compact_snapshot(**model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    ASSERT_GE(encoded->size(), 48U);
    EXPECT_EQ(std::string_view{*encoded}.substr(0U, 8U), "RCPMSNP1");
    const auto diagnostic_json = semantic_service->encode_snapshot(**model);
    ASSERT_TRUE(diagnostic_json) << diagnostic_json.error().message;
    EXPECT_LT(encoded->size(), diagnostic_json->size())
        << "Binary integers and table framing should reduce durable bytes for this numeric fact corpus.";

    const auto repeated_encoding = semantic_service->encode_compact_snapshot(**model);
    ASSERT_TRUE(repeated_encoding) << repeated_encoding.error().message;
    EXPECT_EQ(*repeated_encoding, *encoded)
        << "The compact container must be deterministic across identical model generations.";

    const auto restored = semantic_service->decode_snapshot(*encoded);
    ASSERT_TRUE(restored) << restored.error().message;
    EXPECT_EQ((*restored)->model_id, (*model)->model_id);
    EXPECT_EQ((*restored)->functions.size(), (*model)->functions.size());
    EXPECT_EQ((*restored)->statistics.operations_scanned, (*model)->statistics.operations_scanned);
    EXPECT_EQ((*restored)->occurrences.size(), (*model)->occurrences.size());

    const auto reencoded = semantic_service->encode_compact_snapshot(**restored);
    ASSERT_TRUE(reencoded) << reencoded.error().message;
    EXPECT_EQ(*reencoded, *encoded)
        << "Compact decode and reconstruction must preserve every canonical table byte.";

    ScopedCompactSnapshotDirectory repository{"codec-store-roundtrip"};
    std::string locator;
    {
        recode::services::class_recovery::FileSemanticSnapshotStore publisher{repository.path()};
        const auto published = publisher.publish_snapshot_stream([&](auto& output) {
            return recode::services::class_recovery::detail::encode_compact_semantic_snapshot_to(
                **model, output);
        });
        ASSERT_TRUE(published) << published.error().message;
        locator = *published;
        const auto legacy_publish = publisher.publish_snapshot(*encoded);
        ASSERT_TRUE(legacy_publish) << legacy_publish.error().message;
        EXPECT_EQ(*legacy_publish, locator)
            << "The streaming and compatibility publication APIs must use the same exact byte identity.";
    }
    {
        // Recreating the store proves that compact bytes came from the committed generation, not a live cache.
        recode::services::class_recovery::FileSemanticSnapshotStore reloader{repository.path()};
        const auto durable_bytes = reloader.load_snapshot(locator);
        ASSERT_TRUE(durable_bytes) << durable_bytes.error().message;
        EXPECT_EQ(*durable_bytes, *encoded);
        const auto durable_model = semantic_service->decode_snapshot(*durable_bytes);
        ASSERT_TRUE(durable_model) << durable_model.error().message;
        EXPECT_EQ((*durable_model)->model_id, (*model)->model_id);
        EXPECT_EQ((*durable_model)->occurrences.size(), (*model)->occurrences.size());
    }

    auto corrupted = *encoded;
    const auto table_name = corrupted.find("functions");
    ASSERT_NE(table_name, std::string::npos)
        << "The CBOR payload should include the function table key covered by a directory checksum.";
    corrupted[table_name] ^= 0x01;
    const auto rejected = semantic_service->decode_snapshot(corrupted);
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, DiagnosticCode::invalid_argument);

    const auto captured = spans.spans();
    const auto compact_encode_span = std::ranges::find_if(captured, [](const auto& span) {
        return span.name == "class_recovery.snapshot_codec.encode_compact" && span.outcome == "ok";
    });
    ASSERT_NE(compact_encode_span, captured.end());
    EXPECT_EQ(string_attribute(*compact_encode_span, "class_recovery.snapshot_codec.snapshot_format"),
              "compact_cbor_tables");
    const auto compact_dictionary_count = integer_attribute(
        *compact_encode_span, "class_recovery.snapshot_codec.compact_key_dictionary_entries");
    ASSERT_TRUE(compact_dictionary_count);
    EXPECT_GT(*compact_dictionary_count, 0);
    EXPECT_TRUE(std::ranges::any_of(captured, [](const auto& span) {
        return span.name == "class_recovery.snapshot_codec.decode" && span.outcome == "ok";
    })) << "The public decoder should record successful compact-container reconstruction.";
}

} // namespace recode::services::class_recovery::compact_snapshot_tests