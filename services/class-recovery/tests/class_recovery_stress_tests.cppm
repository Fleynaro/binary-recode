// Module purpose: This module adds adversarial, machine-only stress fixtures for Program Semantic Model invariants
// that are easy to miss in a composed report. Each scenario builds real isolated Global DFG graphs, checks exact
// machine preconditions before semantic expectations, and emits both semantic-model and raw graph reports.
module;

#include <gtest/gtest.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>

export module recode.service.class_recovery.stress_tests;

import std;
import recode.core.abi_calling_convention;
import recode.core.address;
import recode.core.address_space;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.core.function;
import recode.core.flow;
import recode.core.instruction;
import recode.core.pcode;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.service.class_recovery;
import recode.service.class_recovery.tests;
import recode.service.class_recovery.fixture_oracle;
import recode.service.global_dfg;
import recode.runtime.telemetry;
import global_dfg.test_support;
import global_dfg.report_generator;

namespace recode::services::class_recovery::stress_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::FlowInfo;
using recode::core::FlowKind;
using recode::core::FunctionKey;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::schema_v12_snapshot_from_v17;
using recode::services::class_recovery::tests::schema_v13_snapshot_from_v17;
using recode::services::class_recovery::tests::verify_semantic_reports;
using namespace recode::services::class_recovery::tests::fixture_oracle;
namespace telemetry = recode::runtime::telemetry;
using recode::services::global_dfg::tests::conditional_flow;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::instruction;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::one_operation_instruction;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::branch_flow;
using recode::services::global_dfg::tests::storage;

/// Captures one process-memory sample for a focused whole-program stress measurement.
struct ProcessMemorySample final {
    /// Bytes currently charged as private process memory.
    std::uint64_t private_bytes{};
    /// Bytes currently resident in the process working set.
    std::uint64_t working_set_bytes{};
};

/// Captures system-wide commit and physical-memory headroom before an opt-in dense scale phase.
struct SystemMemorySample final {
    /// Bytes the system can still commit across RAM and the configured page file.
    std::uint64_t available_commit_bytes{};
    /// Bytes of physical RAM not currently in use.
    std::uint64_t available_physical_bytes{};
};

/// Reads system-wide memory headroom for a high-memory stress tier.
[[nodiscard]] static std::optional<SystemMemorySample> read_system_memory_sample() {
    MEMORYSTATUSEX status{};
    status.dwLength = sizeof(status);
    if (GlobalMemoryStatusEx(&status) == 0)
        return std::nullopt;
    return SystemMemorySample{static_cast<std::uint64_t>(status.ullAvailPageFile),
                              static_cast<std::uint64_t>(status.ullAvailPhys)};
}

/// Records process counters observed as a long Class Recovery stage span completes.
struct CompletedStageMemorySample final {
    /// Bounded span name used to identify the completed aggregate stage.
    std::string stage_name;
    /// Duration already recorded by the span, in milliseconds.
    double duration_ms{};
    /// Private bytes sampled shortly after the stage span completed.
    std::uint64_t private_bytes{};
    /// Working set sampled shortly after the stage span completed.
    std::uint64_t working_set_bytes{};
};

/// Reads current process memory counters using the Windows process accounting API.
[[nodiscard]] static std::optional<ProcessMemorySample> read_process_memory_sample() {
    PROCESS_MEMORY_COUNTERS_EX counters{};
    counters.cb = sizeof(counters);
    auto* const counters_base = reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters);
    if (GetProcessMemoryInfo(GetCurrentProcess(), counters_base, sizeof(counters)) == 0)
        return std::nullopt;
    return ProcessMemorySample{static_cast<std::uint64_t>(counters.PrivateUsage),
                               static_cast<std::uint64_t>(counters.WorkingSetSize)};
}

/// Samples the test process while a long stress fixture runs and keeps only its high-water memory values.
/// Sampling is confined to the test and writes measurements to the build-tree performance artifact, never a golden.
class ProcessMemoryPeakSampler final {
  public:
    ProcessMemoryPeakSampler() : sampler_([this](std::stop_token stop_token) { sample_until_stopped(stop_token); }) {}

    ProcessMemoryPeakSampler(const ProcessMemoryPeakSampler&) = delete;
    ProcessMemoryPeakSampler& operator=(const ProcessMemoryPeakSampler&) = delete;

    ~ProcessMemoryPeakSampler() {
        if (sampler_.joinable()) {
            sampler_.request_stop();
            sampler_.join();
        }
    }

    /// Stops sampling and returns the largest successfully observed counters.
    [[nodiscard]] ProcessMemorySample stop_and_snapshot() {
        if (sampler_.joinable()) {
            sampler_.request_stop();
            sampler_.join();
        }
        return ProcessMemorySample{peak_private_bytes_.load(std::memory_order_relaxed),
                                  peak_working_set_bytes_.load(std::memory_order_relaxed)};
    }

    /// Returns how many samples came from valid Windows memory-counter reads.
    [[nodiscard]] std::uint64_t sample_count() const noexcept {
        return sample_count_.load(std::memory_order_relaxed);
    }

  private:
    static void record_maximum(std::atomic<std::uint64_t>& maximum, std::uint64_t value) noexcept {
        auto previous = maximum.load(std::memory_order_relaxed);
        while (previous < value &&
               !maximum.compare_exchange_weak(previous, value, std::memory_order_relaxed,
                                              std::memory_order_relaxed)) {
        }
    }

    void sample_once() noexcept {
        const auto sample = read_process_memory_sample();
        if (!sample)
            return;
        record_maximum(peak_private_bytes_, sample->private_bytes);
        record_maximum(peak_working_set_bytes_, sample->working_set_bytes);
        sample_count_.fetch_add(1U, std::memory_order_relaxed);
    }

    void sample_until_stopped(std::stop_token stop_token) noexcept {
        sample_once();
        while (!stop_token.stop_requested()) {
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
            sample_once();
        }
        sample_once();
    }

    std::atomic<std::uint64_t> peak_private_bytes_{};
    std::atomic<std::uint64_t> peak_working_set_bytes_{};
    std::atomic<std::uint64_t> sample_count_{};
    std::jthread sampler_;
};

/// Removes one test-owned Global DFG body-store directory after the service releases its storage capability.
struct TemporaryBodyStoreDirectory final {
    /// Unique root used only by one scale-test invocation.
    std::filesystem::path root;

    /// Best-effort cleanup also runs when a fatal GoogleTest assertion returns from the fixture early.
    ~TemporaryBodyStoreDirectory() {
        std::error_code ignored;
        std::filesystem::remove_all(root, ignored);
    }
};

/// Uses one append-only file for the 200k stress fixture so storage throughput is not dominated by file-per-body
/// create/rename metadata. Writes are flushed once per graph batch rather than once per function, while every read
/// still observes all records committed by the preceding batch. This test backend remains disk-backed.
class AppendOnlyScaleBodyStore final : public recode::core::contracts::IGlobalDfgFunctionBodyStore {
  public:
    /// Opens an empty spool file and creates its test-owned parent directory.
    /// @param path Path to the single append-only record file.
    explicit AppendOnlyScaleBodyStore(const std::filesystem::path& path) {
        std::error_code error;
        std::filesystem::create_directories(path.parent_path(), error);
        if (!error)
            file_.open(path, std::ios::binary | std::ios::in | std::ios::out | std::ios::trunc);
    }

    /// Appends one immutable record and indexes its stable locator in a bounded-per-record test directory.
    /// @param locator Stable content locator supplied by Global DFG.
    /// @param encoded_record Canonical encoded function input.
    /// @param aggregate_telemetry The test store has no per-record spans; the enclosing service stage is measured.
    /// @return Success after the exact encoded bytes are accepted by the bounded spool stream.
    [[nodiscard]] recode::core::Result<void> write_function_body_record(
        std::string_view locator, std::string_view encoded_record, bool aggregate_telemetry = false) override {
        (void)aggregate_telemetry;
        if (!valid_locator(locator) || encoded_record.empty() || encoded_record.size() > maximum_record_bytes)
            return std::unexpected(recode::core::Error::make(
                recode::core::DiagnosticCode::invalid_argument, "Scale body-store record is invalid"));
        std::lock_guard lock{mutex_};
        if (!file_.is_open())
            return std::unexpected(storage_error("Scale body-store spool could not be opened"));
        if (const auto existing = records_.find(std::string{locator}); existing != records_.end()) {
            const auto stored = read_record_locked(existing->second);
            if (!stored)
                return std::unexpected(stored.error());
            if (*stored != encoded_record)
                return std::unexpected(recode::core::Error::make(
                    recode::core::DiagnosticCode::conflict, "Scale body-store locator names different bytes"));
            return {};
        }
        if (append_seek_required_) {
            file_.clear();
            file_.seekp(static_cast<std::streamoff>(encoded_byte_count_), std::ios::beg);
            if (!file_)
                return std::unexpected(storage_error("Scale body-store append offset could not be selected"));
            append_seek_required_ = false;
        }
        const auto offset = encoded_byte_count_;
        file_.write(encoded_record.data(), static_cast<std::streamsize>(encoded_record.size()));
        if (!file_)
            return std::unexpected(storage_error("Scale body-store record could not be written"));
        records_.emplace(std::string{locator}, RecordRange{offset, encoded_record.size()});
        encoded_byte_count_ += encoded_record.size();
        has_unflushed_writes_ = true;
        return {};
    }

    /// Reads one exact record from the append-only spool using its checked locator range.
    /// @param locator Stable body locator previously accepted by this store.
    /// @param aggregate_telemetry The test store has no per-record spans; the enclosing service stage is measured.
    /// @return Encoded canonical function input, or a typed error when it is absent or truncated.
    [[nodiscard]] recode::core::Result<std::string> read_function_body_record(
        std::string_view locator, bool aggregate_telemetry = false) const override {
        (void)aggregate_telemetry;
        std::lock_guard lock{mutex_};
        const auto found = records_.find(std::string{locator});
        if (found == records_.end())
        return std::unexpected(recode::core::Error::make(
            recode::core::DiagnosticCode::resource_unavailable, "Scale body-store record is unavailable"));
        return read_record_locked(found->second);
    }

    /// Removes a locator from the test directory; append-only bytes are reclaimed when the temporary file is removed.
    /// @param locator Stable body locator to forget.
    /// @return Success whether or not the locator was already absent.
    [[nodiscard]] recode::core::Result<void> erase_function_body_record(std::string_view locator) override {
        std::lock_guard lock{mutex_};
        records_.erase(std::string{locator});
        return {};
    }

    /// Flushes the bounded pending write batch before the semantic pass begins reloading graph bodies.
    /// @return Success after every accepted record is visible to subsequent reads.
    [[nodiscard]] recode::core::Result<void> flush_pending_writes() {
        std::lock_guard lock{mutex_};
        return flush_pending_writes_locked();
    }

    /// Returns the number of indexed immutable records for test validation and resource reporting.
    [[nodiscard]] std::size_t record_count() const noexcept {
        std::lock_guard lock{mutex_};
        return records_.size();
    }

    /// Returns the encoded bytes written, excluding the in-memory locator directory and filesystem allocation slack.
    [[nodiscard]] std::uint64_t encoded_byte_count() const noexcept {
        std::lock_guard lock{mutex_};
        return encoded_byte_count_;
    }

  private:
    struct RecordRange final {
        std::uint64_t offset{};
        std::size_t size{};
    };

    [[nodiscard]] static bool valid_locator(std::string_view locator) noexcept {
        return locator.size() == 64U && std::ranges::all_of(locator, [](char character) {
            return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f');
        });
    }

    [[nodiscard]] static recode::core::Error storage_error(std::string message) {
        return recode::core::Error::make(recode::core::DiagnosticCode::resource_unavailable, std::move(message));
    }

    [[nodiscard]] recode::core::Result<std::string> read_record_locked(RecordRange range) const {
        if (!file_.is_open() || range.size > maximum_record_bytes ||
            range.offset > static_cast<std::uint64_t>(std::numeric_limits<std::streamoff>::max()))
            return std::unexpected(storage_error("Scale body-store record range is invalid"));
        if (const auto flushed = flush_pending_writes_locked(); !flushed)
            return std::unexpected(flushed.error());
        std::string encoded(range.size, '\0');
        file_.clear();
        file_.seekg(static_cast<std::streamoff>(range.offset), std::ios::beg);
        if (!file_)
            return std::unexpected(storage_error("Scale body-store record offset could not be selected"));
        append_seek_required_ = true;
        file_.read(encoded.data(), static_cast<std::streamsize>(encoded.size()));
        if (file_.gcount() != static_cast<std::streamsize>(encoded.size()))
            return std::unexpected(storage_error("Scale body-store record is truncated"));
        return encoded;
    }

    [[nodiscard]] recode::core::Result<void> flush_pending_writes_locked() const {
        if (!has_unflushed_writes_)
            return {};
        file_.flush();
        if (!file_)
            return std::unexpected(storage_error("Scale body-store write batch could not be flushed"));
        has_unflushed_writes_ = false;
        return {};
    }

    static constexpr std::size_t maximum_record_bytes{128U * 1024U * 1024U};
    mutable std::mutex mutex_;
    mutable std::fstream file_;
    std::unordered_map<std::string, RecordRange> records_;
    std::uint64_t encoded_byte_count_{};
    mutable bool has_unflushed_writes_{};
    mutable bool append_seek_required_{};
};

TEST(ClassRecoveryScaleBodyStore, FlushesBatchesAndAllowsReadsThenAppends) {
    const auto root = std::filesystem::temp_directory_path() /
                      ("recode-psm-body-store-contract-" +
                       std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    TemporaryBodyStoreDirectory cleanup{root};
    AppendOnlyScaleBodyStore store{root / "records.bin"};
    const std::string first_locator(64U, 'a');
    const std::string second_locator(64U, 'b');
    const std::string third_locator(64U, 'c');

    ASSERT_TRUE(store.write_function_body_record(first_locator, "first-record"));
    ASSERT_TRUE(store.write_function_body_record(second_locator, "second-record"));
    ASSERT_TRUE(store.flush_pending_writes());
    const auto first = store.read_function_body_record(first_locator);
    ASSERT_TRUE(first);
    EXPECT_EQ(*first, "first-record");

    ASSERT_TRUE(store.write_function_body_record(third_locator, "third-record"));
    const auto second = store.read_function_body_record(second_locator);
    ASSERT_TRUE(second);
    EXPECT_EQ(*second, "second-record");
    const auto third = store.read_function_body_record(third_locator);
    ASSERT_TRUE(third);
    EXPECT_EQ(*third, "third-record");
    EXPECT_EQ(store.record_count(), 3U);
    EXPECT_EQ(store.encoded_byte_count(), 37U);
}

/// Confirms malformed raw manifests fail at the prerequisite boundary and return diagnostics to the owning test.
/// The empty case identifier and a nonempty case with no raw observations exercise both fail-fast checks.
TEST(ClassRecoveryFixtureOracle, ReturnsMalformedManifestFailureToTheOwningTest) {
    FixtureOracleManifest manifest;
    manifest.abi_profile_id = "test-abi";
    manifest.pointer_width_bits = 64U;
    const auto result = verify_fixture_machine_manifest(
        manifest, std::span<const FixtureOracleFunctionGraph>{});
    EXPECT_FALSE(result);
    EXPECT_NE(std::string_view{result.message()}.find("case identifier"), std::string_view::npos);

    manifest.case_id = "empty-raw-fixture-oracle";
    const auto empty_raw_result = verify_fixture_machine_manifest(
        manifest, std::span<const FixtureOracleFunctionGraph>{});
    EXPECT_FALSE(empty_raw_result);
    EXPECT_NE(std::string_view{empty_raw_result.message()}.find("raw access or call"), std::string_view::npos);
}

/// Verifies the complete mandatory matrix is represented with typed machine, semantic, mutation, or scale obligations.
/// The stable counts prevent a future fixture cleanup from silently dropping whole S1/S2/S3/M/L scenario families.
TEST(ClassRecoveryFixtureCoverageCatalog, IncludesEveryMandatoryScenarioAndTypedOracleDomain) {
    const auto catalog = std::span<const FixturePlanCoverageCase>{mandatory_fixture_plan_catalog};
    ASSERT_TRUE(verify_fixture_plan_catalog());
    ASSERT_EQ(catalog.size(), 73U);
    // Validate every numeric ID directly so a replacement row cannot preserve family counts while dropping a case.
    const auto require_case_range = [&](std::string_view prefix, std::uint32_t first, std::uint32_t last) {
        for (auto ordinal = first; ordinal <= last; ++ordinal) {
            const auto expected_id = std::string{prefix} + std::to_string(ordinal);
            EXPECT_NE(find_fixture_plan_case(expected_id), nullptr) << "Missing mandatory plan case " << expected_id;
        }
    };
    require_case_range("S1.", 1U, 16U);
    require_case_range("S2.", 1U, 11U);
    require_case_range("S3.", 1U, 14U);
    require_case_range("M", 0U, 21U);
    require_case_range("L", 1U, 10U);

    const auto* phi_case = find_fixture_plan_case("S1.3");
    ASSERT_NE(phi_case, nullptr);
    EXPECT_TRUE(phi_case->required_dimensions.contains(FixtureOracleDimension::cfg_edge_occurrence));
    EXPECT_TRUE(phi_case->required_dimensions.contains(FixtureOracleDimension::negative_relation));
    EXPECT_TRUE(phi_case->required_dimensions.contains(FixtureOracleDimension::explicit_frontier));

    const auto* vbtable_case = find_fixture_plan_case("S2.8");
    ASSERT_NE(vbtable_case, nullptr);
    EXPECT_TRUE(vbtable_case->required_dimensions.contains(FixtureOracleDimension::image_bytes_or_relocations));
    EXPECT_TRUE(vbtable_case->required_dimensions.contains(FixtureOracleDimension::semantic_field_observation));

    const auto* mutation_case = find_fixture_plan_case("M13");
    ASSERT_NE(mutation_case, nullptr);
    EXPECT_TRUE(mutation_case->required_dimensions.contains(FixtureOracleDimension::mutation_result));
    EXPECT_TRUE(mutation_case->required_dimensions.contains(FixtureOracleDimension::negative_relation));

    const auto* scale_case = find_fixture_plan_case("L1");
    ASSERT_NE(scale_case, nullptr);
    EXPECT_TRUE(scale_case->required_dimensions.contains(FixtureOracleDimension::scale_counters));
}

/// Confirms that binding a test to a plan row makes its declared raw and semantic oracle vectors mandatory.
/// This catches a catalog link that looks complete in metadata but no longer owns typed expectation anchors.
TEST(ClassRecoveryFixtureCoverageCatalog, RejectsPlanBoundManifestWithoutRequiredAnchors) {
    FixtureOracleManifest manifest;
    manifest.case_id = "incomplete-s1-1-fixture";
    manifest.plan_case_id = "S1.1";

    const auto raw = verify_fixture_plan_raw_expectations(manifest);
    EXPECT_FALSE(raw);
    EXPECT_NE(std::string_view{raw.message()}.find("raw memory access anchors"), std::string_view::npos);

    manifest.plan_case_id = "S3.14";
    const auto semantic = verify_fixture_plan_semantic_expectations(manifest);
    EXPECT_FALSE(semantic);
    EXPECT_NE(std::string_view{semantic.message()}.find("field observation anchors"), std::string_view::npos);
}

/// Builds one read or write against an absolute process or TLS storage address without inventing a receiver ABI role.
/// @param name Fixture function label used only to identify this local machine graph in assertions and reports.
/// @param entry Unique code entry that scopes the operation and temporary identities.
/// @param data_space Explicit memory address space, such as the process `ram` space or the fixture's `tls` space.
/// @param object_base Absolute base address of the storage object in data_space.
/// @param field_offset Byte displacement from object_base selected by the actual Low P-code address arithmetic.
/// @param is_write Selects a four-byte STORE when true and an eight-byte LOAD when false.
/// @param profile Established Win64 convention attached for consistent graph metadata, not as a type oracle.
/// @return Type-agnostic Low P-code body with one exact access and no source-level argument or type metadata.
[[nodiscard]] GlobalDfgFunctionInput absolute_storage_field(
    std::string name, std::uint64_t entry, std::string data_space,
    std::uint64_t object_base, std::uint64_t field_offset, bool is_write,
    const recode::core::AbiCallingConventionProfile& profile) {
    const auto address = storage("const", object_base + field_offset, 8U);
    std::vector<recode::core::Instruction> instructions;
    if (is_write) {
        // The absolute address is the only owner evidence; the stored literal does not name a source field type.
        instructions.push_back(one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), address, storage("const", 0x2aU, 4U)},
                      memory_space(data_space))));
    } else {
        const auto contents = storage("unique", entry + 0x108U, 8U);
        instructions.push_back(one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::load, contents,
                      {storage("const", 1U, 8U), address}, memory_space(data_space))));
    }
    instructions.push_back(one_operation_instruction(name, "ram", entry + 1U,
        operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()));
    auto input = function_input(std::move(name), "ram", entry, std::move(instructions));
    input.calling_convention_profile = profile;
    return input;
}

/// Builds an established Win64 effect profile that identifies RSP as a frame-relative address root.
/// @param profile Calling convention whose preservation and stack-argument rules apply to the graph.
/// @return Function-local stack-pointer identity with the profile's preserved-register facts.
[[nodiscard]] GlobalDfgMachineEffectProfile stack_frame_effect_profile(
    const recode::core::AbiCallingConventionProfile& profile) {
    GlobalDfgMachineEffectProfile effects;
    effects.id = "class-recovery-stack-origin-fixture";
    effects.return_address_size = 8U;
    effects.stack_pointer = storage("register", 0x20U, 8U);
    effects.preserved_storage = profile.callee_preserved_registers;
    effects.convention_is_established = true;
    return effects;
}

/// Builds one frame-relative access at the same offset used by a separate function activation.
/// @param name Fixture function label used only to identify this frame's machine graph.
/// @param entry Unique code entry that scopes the operation and temporary identities.
/// @param is_write Selects a STORE when true and a LOAD when false.
/// @param access_width_bytes Physical width shared by the selected STORE/LOAD operation.
/// @param profile Established Win64 argument and return convention attached to the function graph.
/// @param effects Machine facts identifying the stack pointer and the current invocation's frame coordinate.
/// @return Low P-code whose only root is the function's entry stack pointer, not a heap object parameter.
[[nodiscard]] GlobalDfgFunctionInput stack_frame_field(
    std::string name, std::uint64_t entry, bool is_write, std::uint32_t access_width_bytes,
    const recode::core::AbiCallingConventionProfile& profile,
    const GlobalDfgMachineEffectProfile& effects) {
    const auto address = storage("unique", entry + 0x100U, 8U);
    std::vector<recode::core::Instruction> instructions;
    instructions.push_back(one_operation_instruction(name, "ram", entry,
        operation(PcodeOpcode::int_sub, storage("register", 0x20U, 8U),
                  {storage("register", 0x20U, 8U), storage("const", 0x38U, 8U)})));
    instructions.push_back(one_operation_instruction(name, "ram", entry + 1U,
        operation(PcodeOpcode::int_add, address,
                  {storage("register", 0x20U, 8U), storage("const", 0x18U, 8U)})));
    if (is_write) {
        instructions.push_back(one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), address,
                       storage("const", 0x2aU, access_width_bytes)},
                      memory_space("ram"))));
    } else {
        const auto contents = storage("unique", entry + 0x108U, access_width_bytes);
        instructions.push_back(one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::load, contents,
                      {storage("const", 1U, 8U), address}, memory_space("ram"))));
    }
    instructions.push_back(one_operation_instruction(name, "ram", entry + 3U,
        operation(PcodeOpcode::int_add, storage("register", 0x20U, 8U),
                  {storage("register", 0x20U, 8U), storage("const", 0x38U, 8U)})));
    instructions.push_back(one_operation_instruction(name, "ram", entry + 4U,
        operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()));
    auto input = function_input(std::move(name), "ram", entry, std::move(instructions), effects);
    input.calling_convention_profile = profile;
    return input;
}

/// Builds a stack access after dynamic downward alignment destroys an exact entry-SP displacement.
/// @param name Fixture function label used only to identify this local graph in reports and assertions.
/// @param entry Unique code entry that scopes operation and temporary identities.
/// @param profile Established Win64 argument and return convention attached to the function graph.
/// @param effects Machine facts identifying the architectural stack pointer and invocation frame coordinate.
/// @return Low P-code that saves RSP, subtracts a frame size, rounds a temporary stack base down to 16 bytes,
///         dereferences that base, and restores RSP; the field remains relative to an opaque aligned base.
[[nodiscard]] GlobalDfgFunctionInput dynamically_realigned_stack_field(
    std::string name, std::uint64_t entry,
    const recode::core::AbiCallingConventionProfile& profile,
    const GlobalDfgMachineEffectProfile& effects) {
    const auto saved_stack = storage("unique", entry + 0x100U, 8U);
    const auto allocated_stack = storage("unique", entry + 0x108U, 8U);
    const auto aligned_stack = storage("unique", entry + 0x110U, 8U);
    const auto field_address = storage("unique", entry + 0x118U, 8U);
    const auto field_value = storage("unique", entry + 0x120U, 4U);
    const auto alignment_mask = std::numeric_limits<std::uint64_t>::max() ^ std::uint64_t{0xFU};
    std::vector<recode::core::Instruction> instructions;
    instructions.push_back(one_operation_instruction(name, "ram", entry,
        operation(PcodeOpcode::copy, saved_stack, {storage("register", 0x20U, 8U)})));
    instructions.push_back(one_operation_instruction(name, "ram", entry + 1U,
        operation(PcodeOpcode::int_sub, allocated_stack,
                  {saved_stack, storage("const", 0x38U, 8U)})));
    instructions.push_back(one_operation_instruction(name, "ram", entry + 2U,
        operation(PcodeOpcode::int_and, aligned_stack,
                  {allocated_stack, storage("const", alignment_mask, 8U)})));
    instructions.push_back(one_operation_instruction(name, "ram", entry + 3U,
        operation(PcodeOpcode::int_add, field_address,
                  {aligned_stack, storage("const", 0x20U, 8U)})));
    instructions.push_back(one_operation_instruction(name, "ram", entry + 4U,
        operation(PcodeOpcode::load, field_value,
                  {storage("const", 1U, 8U), field_address}, memory_space("ram"))));
    instructions.push_back(one_operation_instruction(name, "ram", entry + 5U,
        operation(PcodeOpcode::copy, storage("register", 0x20U, 8U), {saved_stack})));
    instructions.push_back(one_operation_instruction(name, "ram", entry + 6U,
        operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()));
    auto input = function_input(std::move(name), "ram", entry, std::move(instructions), effects);
    input.calling_convention_profile = profile;
    return input;
}

/// Builds an in-place discriminator mutation with guarded reads before and after the write.
/// @param entry Function entry address used to qualify the function and all unique-space temporaries.
/// @param store_width_bytes Physical width of the tag STORE; a partial width deliberately leaves current bytes open.
/// @param store_unknown_value True writes an unconstrained register input; false writes constant value two.
/// @param store_offset_bytes Byte displacement of the write within the discriminator; nonzero offsets use an
///        explicit address-calculation operation so the local graph can prove the overlap.
/// @param opaque_call_after_store True inserts a direct call whose body is absent, creating an unknown memory effect.
/// @return Low P-code where a value loaded before a STORE guards one field and a new post-STORE LOAD guards another.
[[nodiscard]] GlobalDfgFunctionInput memory_epoch_guard_fixture(std::uint64_t entry,
                                                                  std::uint32_t store_width_bytes = 4U,
                                                                  bool store_unknown_value = false,
                                                                  std::uint64_t store_offset_bytes = 0U,
                                                                  bool opaque_call_after_store = false) {
    const std::string name{"memory_epoch_guard"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto tag_address = storage("unique", entry + 0x100U, 8U);
    const auto initial_tag = storage("unique", entry + 0x108U, 4U);
    const auto initial_condition = storage("unique", entry + 0x10cU, 1U);
    const auto first_payload_address = storage("unique", entry + 0x110U, 8U);
    const auto first_payload = storage("unique", entry + 0x118U, 8U);
    const auto current_tag = storage("unique", entry + 0x120U, 4U);
    const auto current_condition = storage("unique", entry + 0x124U, 1U);
    const auto second_payload_address = storage("unique", entry + 0x128U, 8U);
    const auto second_payload = storage("unique", entry + 0x130U, 8U);
    std::vector<recode::core::PcodeOp> mutation_operations;
    auto write_address = tag_address;
    if (store_offset_bytes != 0U) {
        // Preserve the byte offset as a machine-derived address expression so overlap analysis can attribute the write.
        write_address = storage("unique", entry + 0x138U, 8U);
        mutation_operations.push_back(operation(PcodeOpcode::int_add, write_address,
                                                {tag_address, storage("const", store_offset_bytes, 8U)}));
    }
    // An unconstrained register input prevents a partial byte write from appearing constant by accident.
    const auto written_value = store_unknown_value ? storage("register", 0x50U, store_width_bytes)
                                                   : storage("const", 2U, store_width_bytes);
    mutation_operations.push_back(operation(PcodeOpcode::store, std::nullopt,
                                            {storage("const", 1U, 8U), write_address, written_value},
                                            memory_space("ram")));
    if (opaque_call_after_store) {
        // The absent direct target may mutate arbitrary memory, so the old local tag cannot prove later state.
        mutation_operations.push_back(operation(PcodeOpcode::call, std::nullopt,
                                                {storage("const", entry + 0x9000U, 8U)}));
    }
    mutation_operations.push_back(operation(PcodeOpcode::int_add, first_payload_address,
                                            {receiver, storage("const", 0x08U, 8U)}));
    mutation_operations.push_back(operation(PcodeOpcode::load, first_payload,
                                            {storage("const", 1U, 8U), first_payload_address},
                                            memory_space("ram")));
    mutation_operations.push_back(operation(PcodeOpcode::load, current_tag,
                                            {storage("const", 1U, 8U), tag_address}, memory_space("ram")));
    mutation_operations.push_back(operation(PcodeOpcode::int_equal, current_condition,
                                            {current_tag, storage("const", 2U, 4U)}));
    mutation_operations.push_back(operation(PcodeOpcode::cbranch, std::nullopt,
                                            {storage("const", entry + 6U, 8U), current_condition}));
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, tag_address, {receiver, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, initial_tag,
                      {storage("const", 1U, 8U), tag_address}, memory_space("ram")),
            operation(PcodeOpcode::int_equal, initial_condition,
                      {initial_tag, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 3U, 8U), initial_condition}),
        }, conditional_flow("ram", entry + 3U)),
        one_operation_instruction(name, "ram", entry + 1U,
                                  operation(PcodeOpcode::return_op, std::nullopt,
                                            {storage("const", 0U, 8U)}),
                                  return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 3U},
                    std::move(mutation_operations), conditional_flow("ram", entry + 6U)),
        one_operation_instruction(name, "ram", entry + 4U,
                                  operation(PcodeOpcode::return_op, std::nullopt,
                                            {storage("const", 0U, 8U)}),
                                  return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 6U}, {
            operation(PcodeOpcode::int_add, second_payload_address,
                      {receiver, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, second_payload,
                      {storage("const", 1U, 8U), second_payload_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Builds a multi-block constructor-state caller with a call between each discriminator guard and payload read.
/// The fixture stores discriminator one on every path, conditionally overwrites it with two, then branches on the
/// loaded tag before a direct or indirect call. This makes memory-state resolution cross the call while keeping the
/// original path guard explicit.
/// @param entry Caller function entry used to derive instruction addresses and unique temporaries.
/// @param name Stable caller identity distinguishing the closed and unresolved target scenarios in reports.
/// @param no_write_target Entry address of the body-proven no-write direct target; ignored for an open CALLIND.
/// @param unresolved_indirect True emits CALLIND through an unconstrained incoming register; false emits direct CALLs.
/// @param profile Explicit ABI profile that preserves RSI and binds its copied value to RCX at each call boundary.
/// @return Caller graph input with complete local CFG and calls on both tag-selected routes.
[[nodiscard]] GlobalDfgFunctionInput conditional_constructor_state_caller(
    std::uint64_t entry, std::string name, std::uint64_t no_write_target, bool unresolved_indirect,
    const recode::core::AbiCallingConventionProfile& profile) {
    const auto receiver = storage("register", 0x08U, 8U);
    const auto object = storage("register", 0x30U, 8U);
    const auto initial_tag_address = storage("unique", entry + 0x100U, 8U);
    const auto overwrite_tag_address = storage("unique", entry + 0x108U, 8U);
    const auto current_tag_address = storage("unique", entry + 0x110U, 8U);
    const auto external_choice = storage("register", 0x90U, 1U);
    const auto target = storage("register", 0x00U, 8U);
    const auto current_tag = storage("register", 0x10U, 4U);
    const auto equals_one = storage("unique", entry + 0x118U, 1U);
    const auto equals_two = storage("unique", entry + 0x119U, 1U);
    const auto first_field_address = storage("unique", entry + 0x120U, 8U);
    const auto first_field = storage("unique", entry + 0x128U, 8U);
    const auto second_field_address = storage("unique", entry + 0x130U, 8U);
    const auto second_field = storage("unique", entry + 0x138U, 8U);
    const auto shared_field_address = storage("unique", entry + 0x140U, 8U);
    const auto shared_field = storage("unique", entry + 0x148U, 8U);
    const auto call_target = unresolved_indirect ? target : storage("const", no_write_target, 8U);
    const auto call_operation = operation(unresolved_indirect ? PcodeOpcode::call_ind : PcodeOpcode::call,
                                          std::nullopt, {call_target});
    const auto call_flow = unresolved_indirect
        ? FlowInfo{FlowKind::indirect_call, std::nullopt, target, true, false}
        : FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, no_write_target}, std::nullopt, true, false};
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::copy, object, {receiver}),
            operation(PcodeOpcode::int_add, initial_tag_address, {object, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), initial_tag_address, storage("const", 1U, 4U)},
                      memory_space("ram")),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 3U, 8U), external_choice}),
        }, conditional_flow("ram", entry + 3U)),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", entry + 4U, 8U)}),
            branch_flow("ram", entry + 4U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 3U}, {
            operation(PcodeOpcode::int_add, overwrite_tag_address,
                      {object, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), overwrite_tag_address, storage("const", 2U, 4U)},
                      memory_space("ram")),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", entry + 4U, 8U)}),
        }, branch_flow("ram", entry + 4U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 4U}, {
            operation(PcodeOpcode::int_add, current_tag_address,
                      {object, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::load, current_tag,
                      {storage("const", 1U, 8U), current_tag_address}, memory_space("ram")),
            operation(PcodeOpcode::int_equal, equals_one,
                      {current_tag, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 7U, 8U), equals_one}),
        }, conditional_flow("ram", entry + 7U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 5U}, {
            operation(PcodeOpcode::int_equal, equals_two,
                      {current_tag, storage("const", 2U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 9U, 8U), equals_two}),
        }, conditional_flow("ram", entry + 9U)),
        one_operation_instruction(name, "ram", entry + 6U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 7U}, {
            operation(PcodeOpcode::copy, receiver, {object}),
            call_operation,
        }, call_flow),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 8U}, {
            operation(PcodeOpcode::int_add, first_field_address,
                      {object, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::load, first_field,
                      {storage("const", 1U, 8U), first_field_address}, memory_space("ram")),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", entry + 12U, 8U)}),
        }, branch_flow("ram", entry + 12U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 9U}, {
            operation(PcodeOpcode::copy, receiver, {object}),
            call_operation,
        }, call_flow),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 10U}, {
            operation(PcodeOpcode::int_add, second_field_address,
                      {object, storage("const", 0x28U, 8U)}),
            operation(PcodeOpcode::load, second_field,
                      {storage("const", 1U, 8U), second_field_address}, memory_space("ram")),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", entry + 12U, 8U)}),
        }, branch_flow("ram", entry + 12U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 12U}, {
            operation(PcodeOpcode::int_add, shared_field_address,
                      {object, storage("const", 0x30U, 8U)}),
            operation(PcodeOpcode::load, shared_field,
                      {storage("const", 1U, 8U), shared_field_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    input.calling_convention_profile = profile;
    // The caller keeps the object in a nonvolatile register while calls may change volatile argument/result ports.
    GlobalDfgMachineEffectProfile effects;
    effects.id = "s1-6-microsoft-x64-call-preservation";
    effects.preserved_storage = profile.callee_preserved_registers;
    effects.convention_is_established = true;
    input.effect_profile = std::move(effects);
    return input;
}

/// Builds a known call candidate whose body returns a defined scalar without touching caller memory.
/// @param entry Function entry installed as the CALLIND candidate target.
/// @param profile Explicit ABI metadata used to keep call-boundary interpretation consistent with the caller.
/// @return Minimal machine body with an exact RAX return and no local memory STORE.
[[nodiscard]] GlobalDfgFunctionInput no_write_call_target(
    std::uint64_t entry, const recode::core::AbiCallingConventionProfile& profile) {
    const std::string name{"conditional_constructor_no_write_target"};
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::copy, storage("register", 0x00U, 8U), {storage("const", 0U, 8U)}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    input.calling_convention_profile = profile;
    GlobalDfgMachineEffectProfile effects;
    effects.id = "s1-6-microsoft-x64-call-preservation";
    effects.preserved_storage = profile.callee_preserved_registers;
    effects.convention_is_established = true;
    input.effect_profile = std::move(effects);
    return input;
}

/// Builds a guarded object-tag read followed by a path-dependent store through a potentially aliased pointer.
/// @param entry Function entry address used to qualify the body and temporary value identities.
/// @return Low P-code with an exact `p.kind = 1`, a `kind == 1` branch, conditional `q = p`, and `q.kind = 2`.
/// @pre The function has two independent pointer entry registers and one one-byte alias selector.
/// @post The final `p.kind` query must retain both possible writes (or an explicit unresolved alias alternative).
[[nodiscard]] GlobalDfgFunctionInput conditional_alias_tag_fixture(std::uint64_t entry) {
    const std::string name{"conditional_alias_tag"};
    const auto object = storage("register", 0x08U, 8U);
    const auto possible_alias = storage("register", 0x10U, 8U);
    const auto alias_selector = storage("register", 0x48U, 1U);
    const auto tag_address = storage("unique", entry + 0x100U, 8U);
    const auto initial_tag = storage("unique", entry + 0x108U, 4U);
    const auto kind_matches = storage("unique", entry + 0x10cU, 1U);
    const auto payload_address = storage("unique", entry + 0x110U, 8U);
    const auto payload = storage("unique", entry + 0x118U, 8U);
    const auto alias_block = entry + 6U;
    const auto merge_block = entry + 8U;
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, tag_address, {object, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), tag_address, storage("const", 1U, 4U)}, memory_space("ram")),
            operation(PcodeOpcode::load, initial_tag,
                      {storage("const", 1U, 8U), tag_address}, memory_space("ram")),
            operation(PcodeOpcode::int_equal, kind_matches,
                      {initial_tag, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 3U, 8U), kind_matches}),
        }, conditional_flow("ram", entry + 3U)),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 3U}, {
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", alias_block, 8U), alias_selector}),
        }, conditional_flow("ram", alias_block)),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", merge_block, 8U)}),
            branch_flow("ram", merge_block)),
        instruction(name, Address{AddressSpaceId{"ram"}, alias_block}, {
            operation(PcodeOpcode::copy, possible_alias, {object}),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", merge_block, 8U)}),
        }, branch_flow("ram", merge_block)),
        instruction(name, Address{AddressSpaceId{"ram"}, merge_block}, {
            operation(PcodeOpcode::int_add, storage("unique", entry + 0x120U, 8U),
                      {possible_alias, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), storage("unique", entry + 0x120U, 8U),
                       storage("const", 2U, 4U)}, memory_space("ram")),
            operation(PcodeOpcode::int_add, payload_address,
                      {object, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, payload,
                      {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Creates a same-shaped reader whose input register and field access remain ordinary machine evidence.
/// @param name Stable fixture function label used only to address this graph in the independent oracle.
/// @param entry Unique code entry that scopes operation and temporary identities.
/// @return Low-P-code reader that loads a four-byte value from receiver + 0x20.
[[nodiscard]] GlobalDfgFunctionInput same_shape_reader(std::string name, std::uint64_t entry) {
    const auto field_address = storage("unique", entry + 0x100U, 8U);
    const auto field_value = storage("unique", entry + 0x108U, 4U);
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, field_address,
                      {storage("register", 0x08U, 8U), storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::load, field_value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {field_value}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Creates a tagged-pointer access path whose mask changes address bits before a nested field read.
/// @param name Stable fixture function label used only to scope the machine graph.
/// @param entry Unique function address used to qualify local values and operations.
/// @return Low P-code that loads a tagged pointer, clears its low three bits, then reads the pointee at +0x10.
[[nodiscard]] GlobalDfgFunctionInput tagged_pointer_reader(std::string name, std::uint64_t entry) {
    const auto tag_slot = storage("unique", entry + 0x100U, 8U);
    const auto tagged_pointer = storage("unique", entry + 0x108U, 8U);
    const auto untagged_pointer = storage("unique", entry + 0x110U, 8U);
    const auto pointee_address = storage("unique", entry + 0x118U, 8U);
    const auto pointee_value = storage("unique", entry + 0x120U, 4U);
    const auto pointer_mask = std::numeric_limits<std::uint64_t>::max() ^ std::uint64_t{0x7U};
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, tag_slot,
                      {storage("register", 0x08U, 8U), storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, tagged_pointer,
                      {storage("const", 1U, 8U), tag_slot}, memory_space("ram")),
            operation(PcodeOpcode::int_and, untagged_pointer,
                      {tagged_pointer, storage("const", pointer_mask, 8U)}),
            operation(PcodeOpcode::int_add, pointee_address,
                      {untagged_pointer, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, pointee_value,
                      {storage("const", 1U, 8U), pointee_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {pointee_value}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    // Clearing a tag selects payload bits within a pointer loaded from a little-endian target word.
    input.memory_big_endian = false;
    return input;
}

/// Creates a signed relative-pointer access whose pointee is based on the address of the displacement field.
/// @param name Stable fixture function label used only to scope the machine graph.
/// @param entry Unique function address used to qualify local values and operations.
/// @return Low P-code that sign-extends a four-byte relative offset, derives a pointer, then reads its +0x10 field.
[[nodiscard]] GlobalDfgFunctionInput relative_pointer_reader(std::string name, std::uint64_t entry) {
    const auto displacement_address = storage("unique", entry + 0x100U, 8U);
    const auto displacement = storage("unique", entry + 0x108U, 4U);
    const auto signed_displacement = storage("unique", entry + 0x110U, 8U);
    const auto relative_target = storage("unique", entry + 0x118U, 8U);
    const auto payload_address = storage("unique", entry + 0x120U, 8U);
    const auto payload = storage("unique", entry + 0x128U, 4U);
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, displacement_address,
                      {storage("register", 0x08U, 8U), storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, displacement,
                      {storage("const", 1U, 8U), displacement_address}, memory_space("ram")),
            operation(PcodeOpcode::int_sext, signed_displacement, {displacement}),
            operation(PcodeOpcode::int_add, relative_target, {displacement_address, signed_displacement}),
            operation(PcodeOpcode::int_add, payload_address,
                      {relative_target, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, payload,
                      {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {payload}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Creates a compressed-handle access where the handle indexes a separate pool of sixteen-byte objects.
/// @param name Stable fixture function label used only to scope the machine graph.
/// @param entry Unique function address used to qualify local values and operations.
/// @return Low P-code that zero-extends and scales a 32-bit handle before reading its pointee at +0x10.
[[nodiscard]] GlobalDfgFunctionInput compressed_handle_reader(std::string name, std::uint64_t entry) {
    const auto handle_address = storage("unique", entry + 0x100U, 8U);
    const auto handle = storage("unique", entry + 0x108U, 4U);
    const auto expanded_handle = storage("unique", entry + 0x110U, 8U);
    const auto scaled_handle = storage("unique", entry + 0x118U, 8U);
    const auto element_address = storage("unique", entry + 0x120U, 8U);
    const auto payload_address = storage("unique", entry + 0x128U, 8U);
    const auto payload = storage("unique", entry + 0x130U, 4U);
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, handle_address,
                      {storage("register", 0x08U, 8U), storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, handle,
                      {storage("const", 1U, 8U), handle_address}, memory_space("ram")),
            operation(PcodeOpcode::int_zext, expanded_handle, {handle}),
            operation(PcodeOpcode::int_mult, scaled_handle,
                      {expanded_handle, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::int_add, element_address,
                      {storage("register", 0x10U, 8U), scaled_handle}),
            operation(PcodeOpcode::int_add, payload_address,
                      {element_address, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, payload,
                      {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {payload}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Creates a receiver read from the second Win64 integer argument instead of the conventional first argument.
/// @param name Stable fixture function label used only to scope the machine graph.
/// @param entry Unique function address used to qualify local values and operations.
/// @return Low P-code that reads a four-byte field at +0x20 from the second pointer argument in RDX.
[[nodiscard]] GlobalDfgFunctionInput non_first_pointer_reader(std::string name, std::uint64_t entry) {
    const auto field_address = storage("unique", entry + 0x100U, 8U);
    const auto field_value = storage("unique", entry + 0x108U, 4U);
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, field_address,
                      {storage("register", 0x10U, 8U), storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::load, field_value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {field_value}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Creates the explicit ABI control-transfer fact for a direct machine-level call.
/// @param function_name Stable caller identity retained by the instruction snapshot.
/// @param code_address Address of the CALL instruction in the caller body.
/// @param callee_entry Entry address encoded by both the P-code target operand and decoded flow.
/// @return One direct-call instruction with an ordinary continuation after the call.
[[nodiscard]] recode::core::Instruction direct_call_instruction(
    std::string_view function_name, std::uint64_t code_address, std::uint64_t callee_entry) {
    FlowInfo flow;
    flow.kind = FlowKind::call;
    flow.target = Address{AddressSpaceId{"ram"}, callee_entry};
    flow.has_fallthrough = true;
    return one_operation_instruction(
        function_name, "ram", code_address,
        operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)}), std::move(flow));
}

/// Names the direct-call helper used by hidden-result fixtures without duplicating its machine transfer encoding.
/// @param function_name Stable caller identity retained by the instruction snapshot.
/// @param code_address Address of the structure-return CALL in the caller body.
/// @param callee_entry Entry address encoded by both the P-code target operand and decoded flow.
/// @return One direct-call instruction with an ordinary continuation after the structure-return call.
[[nodiscard]] recode::core::Instruction sret_call_instruction(
    std::string_view function_name, std::uint64_t code_address, std::uint64_t callee_entry) {
    return direct_call_instruction(function_name, code_address, callee_entry);
}

/// Creates an established Win64 stack-effect profile for local structure-return storage.
/// @param profile Calling-convention profile whose preserved-register set must remain consistent with this frame.
/// @return Machine-effect facts that identify RSP, the return-address width, and the ABI-preserved registers.
[[nodiscard]] GlobalDfgMachineEffectProfile class_recovery_sret_effect_profile(
    const recode::core::AbiCallingConventionProfile& profile) {
    GlobalDfgMachineEffectProfile effects;
    effects.id = "class-recovery-microsoft-x64-sret-frame";
    effects.return_address_size = 8U;
    effects.stack_pointer = storage("register", 0x20U, 8U);
    effects.preserved_storage = profile.callee_preserved_registers;
    effects.convention_is_established = true;
    return effects;
}

/// Builds the callee body for a Win64 hidden result pointer in RCX and a separate explicit object pointer in RDX.
/// @param entry Function entry used to scope unique-space addresses and operation identities.
/// @param profile Established Win64 argument and return slots installed on this callee graph.
/// @param effects Established stack and preserved-register facts shared with the matching caller.
/// @return Low P-code callee that stores one result field, reads one receiver field, and mirrors the sret pointer in RAX.
[[nodiscard]] GlobalDfgFunctionInput hidden_sret_receiver_callee(
    std::uint64_t entry, const recode::core::AbiCallingConventionProfile& profile,
    const GlobalDfgMachineEffectProfile& effects) {
    const std::string name{"hidden_sret_receiver_callee"};
    const auto result_address = storage("unique", entry + 0x100U, 8U);
    const auto receiver_address = storage("unique", entry + 0x108U, 8U);
    const auto receiver_value = storage("unique", entry + 0x110U, 4U);
    auto input = function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_add, result_address,
                      {storage("register", 0x08U, 8U), storage("const", 0x08U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), result_address, storage("const", 0x2aU, 4U)},
                      memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::int_add, receiver_address,
                      {storage("register", 0x10U, 8U), storage("const", 0x20U, 8U)})),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::load, receiver_value,
                      {storage("const", 1U, 8U), receiver_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::copy, storage("register", 0x00U, 8U),
                      {storage("register", 0x08U, 8U)})),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    }, effects);
    input.calling_convention_profile = profile;
    return input;
}

/// Builds a caller that passes a local return buffer in RCX and an independent receiver in RDX.
/// @param entry Caller entry used to scope stack expressions, temporaries, and operation identities.
/// @param callee_entry Exact direct target encoded at the call site.
/// @param profile Established Win64 argument and return slots installed on this caller graph.
/// @param effects Established stack and preserved-register facts shared with the callee.
/// @return Low P-code caller that reads the result buffer after the call and restores its stack frame.
[[nodiscard]] GlobalDfgFunctionInput hidden_sret_receiver_caller(
    std::uint64_t entry, std::uint64_t callee_entry,
    const recode::core::AbiCallingConventionProfile& profile,
    const GlobalDfgMachineEffectProfile& effects) {
    const std::string name{"hidden_sret_receiver_caller"};
    const auto rsp = storage("register", 0x20U, 8U);
    const auto result_address = storage("unique", entry + 0x100U, 8U);
    const auto result_field_address = storage("unique", entry + 0x108U, 8U);
    const auto result_value = storage("unique", entry + 0x110U, 4U);
    auto input = function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_sub, rsp, {rsp, storage("const", 0x38U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::int_add, result_address, {rsp, storage("const", 0x20U, 8U)})),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::copy, storage("register", 0x10U, 8U),
                      {storage("register", 0x08U, 8U)})),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::copy, storage("register", 0x08U, 8U), {result_address})),
        sret_call_instruction(name, entry + 4U, callee_entry),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::int_add, result_field_address, {rsp, storage("const", 0x28U, 8U)})),
        one_operation_instruction(name, "ram", entry + 6U,
            operation(PcodeOpcode::load, result_value,
                      {storage("const", 1U, 8U), result_field_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 7U,
            operation(PcodeOpcode::int_zext, storage("register", 0x00U, 8U), {result_value})),
        one_operation_instruction(name, "ram", entry + 8U,
            operation(PcodeOpcode::int_add, rsp, {rsp, storage("const", 0x38U, 8U)})),
        one_operation_instruction(name, "ram", entry + 9U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    }, effects);
    input.calling_convention_profile = profile;
    return input;
}

/// Creates a deterministic one-field graph so cancellation can be injected between whole function scans.
/// @param name Stable fixture function name used by the graph identity and report.
/// @param entry Unique code address that scopes operation and temporary identities.
/// @param byte_offset Receiver-relative byte displacement used by the machine LOAD.
/// @return Machine-only Low-P-code body with one exact four-byte field observation.
[[nodiscard]] GlobalDfgFunctionInput cancellation_reader(
    std::string name, std::uint64_t entry, std::uint64_t byte_offset) {
    const auto address = storage("unique", entry + 0x100U, 8U);
    const auto contents = storage("unique", entry + 0x108U, 4U);
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, address,
                      {storage("register", 0x08U, 8U), storage("const", byte_offset, 8U)}),
            operation(PcodeOpcode::load, contents,
                      {storage("const", 1U, 8U), address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {contents}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Creates an indexed set of independent receiver-relative LOADs for commutative body-mutation replay tests.
/// @param name Stable local function identity shared by all revisions of this body.
/// @param entry Unique code address that qualifies operation and temporary identities.
/// @param byte_offsets Ordered machine displacements, including duplicate accesses when testing support counts.
/// @return Low-P-code function whose exact reads can be replaced without changing its stable function anchor.
[[nodiscard]] GlobalDfgFunctionInput mutation_replay_reader(
    std::string name, std::uint64_t entry, std::span<const std::uint64_t> byte_offsets) {
    std::vector<recode::core::PcodeOp> low_operations;
    low_operations.reserve(byte_offsets.size() * 2U + 1U);
    for (std::size_t index = 0U; index < byte_offsets.size(); ++index) {
        const auto address = storage("unique", entry + 0x100U + index * 0x10U, 8U);
        const auto contents = storage("unique", entry + 0x108U + index * 0x10U, 4U);
        low_operations.push_back(operation(PcodeOpcode::int_add, address,
                                           {storage("register", 0x08U, 8U),
                                            storage("const", byte_offsets[index], 8U)}));
        low_operations.push_back(operation(PcodeOpcode::load, contents,
                                           {storage("const", 1U, 8U), address}, memory_space("ram")));
    }
    low_operations.push_back(operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}));
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, std::move(low_operations), return_flow()),
    });
}

/// Creates one recursive SCC member that reads a field and transfers its receiver to the next member.
/// @param name Stable function identity used by the local graph and report.
/// @param entry Unique machine entry address that scopes P-code and temporary identities.
/// @param target_entry Direct call target forming the A-to-B-to-C-to-A component.
/// @param field_offset Receiver-relative byte displacement observed by this member.
/// @return Machine-only function body with one pointer field read and one recursive-component call.
[[nodiscard]] GlobalDfgFunctionInput recursive_support_member(
    std::string name, std::uint64_t entry, std::uint64_t target_entry, std::uint64_t field_offset) {
    const auto receiver = storage("register", 0x08U, 8U);
    const auto field_address = storage("unique", entry + 0x100U, 8U);
    const auto field_value = storage("unique", entry + 0x108U, 4U);
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, field_address,
                      {receiver, storage("const", field_offset, 8U)}),
            operation(PcodeOpcode::load, field_value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::call, std::nullopt, {storage("const", target_entry, 8U)}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Creates the only external entry that injects one concrete object pointer into a recursive component.
/// @param entry Machine entry address for this temporary support function.
/// @param target_entry Address of the first SCC member receiving the injected pointer.
/// @param object_address Constant address value copied into the first Win64 integer argument register.
/// @return Low P-code body whose removal retracts the final non-cyclic source relation to the SCC.
[[nodiscard]] GlobalDfgFunctionInput recursive_external_support(
    std::uint64_t entry, std::uint64_t target_entry, std::uint64_t object_address) {
    constexpr std::string_view name{"recursive_external_support"};
    return function_input(std::string{name}, "ram", entry, {
        instruction(std::string{name}, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::copy, storage("register", 0x08U, 8U),
                      {storage("const", object_address, 8U)}),
            operation(PcodeOpcode::call, std::nullopt, {storage("const", target_entry, 8U)}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Creates a guarded array-of-records access using a zero-extended shift as the element stride.
/// @param entry Function address used to scope the batch pointer, index, and arithmetic temporaries.
/// @return Low P-code reading element `i` fields at batch-relative +0x18/+0x1c and updating flags.
/// @pre RCX is a batch pointer and RDX is an unsigned 32-bit element index under Microsoft x64.
/// @post Both indexed member accesses retain the same 16-byte stride while count and capacity guards stay explicit.
[[nodiscard]] GlobalDfgFunctionInput particle_batch_reader(std::uint64_t entry) {
    const std::string name{"particle_batch_reader"};
    const auto batch = storage("register", 0x08U, 8U);
    const auto index = storage("register", 0x10U, 4U);
    const auto count_address = storage("unique", entry + 0x100U, 8U);
    const auto count = storage("unique", entry + 0x108U, 4U);
    const auto below_count = storage("unique", entry + 0x110U, 1U);
    const auto below_capacity = storage("unique", entry + 0x118U, 1U);
    const auto index_wide = storage("unique", entry + 0x200U, 8U);
    const auto element_stride = storage("unique", entry + 0x208U, 8U);
    const auto elements_base = storage("unique", entry + 0x210U, 8U);
    const auto element = storage("unique", entry + 0x218U, 8U);
    const auto y_address = storage("unique", entry + 0x220U, 8U);
    const auto y_value = storage("unique", entry + 0x228U, 4U);
    const auto flags_address = storage("unique", entry + 0x230U, 8U);
    const auto flags_before = storage("unique", entry + 0x238U, 4U);
    const auto flags_after = storage("unique", entry + 0x240U, 4U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, count_address, {batch, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, count,
                      {storage("const", 1U, 8U), count_address}, memory_space("ram")),
            operation(PcodeOpcode::int_less, below_count, {index, count}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 2U, 8U), below_count}),
        }, conditional_flow("ram", entry + 2U)),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 2U}, {
            operation(PcodeOpcode::int_less, below_capacity, {index, storage("const", 32U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 4U, 8U), below_capacity}),
        }, conditional_flow("ram", entry + 4U)),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 4U}, {
            operation(PcodeOpcode::int_zext, index_wide, {index}),
            operation(PcodeOpcode::int_left, element_stride, {index_wide, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::int_add, elements_base, {batch, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::int_add, element, {elements_base, element_stride}),
            operation(PcodeOpcode::int_add, y_address, {element, storage("const", 8U, 8U)}),
            operation(PcodeOpcode::load, y_value,
                      {storage("const", 1U, 8U), y_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, flags_address, {element, storage("const", 0x0cU, 8U)}),
            operation(PcodeOpcode::load, flags_before,
                      {storage("const", 1U, 8U), flags_address}, memory_space("ram")),
            operation(PcodeOpcode::int_or, flags_after, {flags_before, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), flags_address, flags_after}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    // The fixture's x64 layout is explicitly little-endian so packed flag projections have a justified memory map.
    input.memory_big_endian = false;
    return input;
}

/// Creates a bounded byte-array access whose record stride is strength-reduced as `(i * 5) * 4`.
/// @param entry Function address used to scope the descriptor, index arithmetic, and memory access.
/// @return Low P-code reading one four-byte member at `batch + 0x10 + i * 20 + 8`.
/// @pre RCX is a 20-byte-record descriptor and RDX is an unsigned 32-bit index under Microsoft x64.
/// @post The multiply/add chain is exact after zero-extension and the LOAD remains guarded by the loaded count.
[[nodiscard]] GlobalDfgFunctionInput strength_reduced_stride_reader(std::uint64_t entry) {
    const std::string name{"strength_reduced_stride_reader"};
    const auto batch = storage("register", 0x08U, 8U);
    const auto index = storage("register", 0x10U, 4U);
    const auto count_address = storage("unique", entry + 0x100U, 8U);
    const auto count = storage("unique", entry + 0x108U, 4U);
    const auto below_count = storage("unique", entry + 0x110U, 1U);
    const auto index_wide = storage("unique", entry + 0x200U, 8U);
    const auto index_times_four = storage("unique", entry + 0x208U, 8U);
    const auto index_times_five = storage("unique", entry + 0x210U, 8U);
    const auto stride = storage("unique", entry + 0x218U, 8U);
    const auto elements_base = storage("unique", entry + 0x220U, 8U);
    const auto element = storage("unique", entry + 0x228U, 8U);
    const auto field_address = storage("unique", entry + 0x230U, 8U);
    const auto value = storage("unique", entry + 0x238U, 4U);
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, count_address, {batch, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, count,
                      {storage("const", 1U, 8U), count_address}, memory_space("ram")),
            operation(PcodeOpcode::int_less, below_count, {index, count}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 2U, 8U), below_count}),
        }, conditional_flow("ram", entry + 2U)),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 2U}, {
            operation(PcodeOpcode::int_zext, index_wide, {index}),
            operation(PcodeOpcode::int_left, index_times_four,
                      {index_wide, storage("const", 2U, 8U)}),
            operation(PcodeOpcode::int_add, index_times_five, {index_times_four, index_wide}),
            operation(PcodeOpcode::int_mult, stride,
                      {index_times_five, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::int_add, elements_base, {batch, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::int_add, element, {elements_base, stride}),
            operation(PcodeOpcode::int_add, field_address, {element, storage("const", 8U, 8U)}),
            operation(PcodeOpcode::load, value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Creates an array-looking address whose 32-bit shift wraps before the result is widened for pointer arithmetic.
/// @param entry Function address used to scope the wrapped index and later memory access.
/// @return Low P-code that reads through `zero_extend(i << 4)` without proving a full-domain stride of 16.
/// @pre RCX is a byte-buffer base and RDX is a 32-bit bit-vector index under Microsoft x64.
/// @post The memory read remains visible, while its relation to RCX stays an opaque computed pointer view.
[[nodiscard]] GlobalDfgFunctionInput wrapped_shift_reader(std::uint64_t entry) {
    const std::string name{"wrapped_shift_reader"};
    const auto wrapped_index = storage("unique", entry + 0x100U, 4U);
    const auto widened_index = storage("unique", entry + 0x108U, 8U);
    const auto elements_base = storage("unique", entry + 0x110U, 8U);
    const auto element = storage("unique", entry + 0x118U, 8U);
    const auto field_address = storage("unique", entry + 0x120U, 8U);
    const auto value = storage("unique", entry + 0x128U, 4U);
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_left, wrapped_index,
                      {storage("register", 0x10U, 4U), storage("const", 4U, 4U)}),
            operation(PcodeOpcode::int_zext, widened_index, {wrapped_index}),
            operation(PcodeOpcode::int_add, elements_base,
                      {storage("register", 0x08U, 8U), storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::int_add, element, {elements_base, widened_index}),
            operation(PcodeOpcode::int_add, field_address, {element, storage("const", 8U, 8U)}),
            operation(PcodeOpcode::load, value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Creates a guarded two-dimensional grid access whose two indices have independent record strides.
/// @param entry Function address used to scope the grid pointer, row/column values, and arithmetic temporaries.
/// @return Low P-code guarded by unsigned row < 4 and column < 8 for `grid[row][column].y` at +4, strides 128/16.
[[nodiscard]] GlobalDfgFunctionInput two_dimensional_grid_reader(std::uint64_t entry) {
    const std::string name{"two_dimensional_grid_reader"};
    const auto row_stride = storage("unique", entry + 0x100U, 8U);
    const auto column_stride = storage("unique", entry + 0x108U, 8U);
    const auto row_address = storage("unique", entry + 0x110U, 8U);
    const auto cell_address = storage("unique", entry + 0x118U, 8U);
    const auto field_address = storage("unique", entry + 0x120U, 8U);
    const auto contents = storage("unique", entry + 0x128U, 4U);
    using recode::services::global_dfg::tests::conditional_flow;
    using recode::services::global_dfg::tests::one_operation_instruction;
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_less, storage("unique", entry + 0x130U, 1U),
                      {storage("register", 0x10U, 4U), storage("const", 4U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 3U, 8U), storage("unique", entry + 0x130U, 1U)}),
        }, conditional_flow("ram", entry + 3U)),
        one_operation_instruction(name, "ram", entry + 1U,
                                  operation(PcodeOpcode::return_op, std::nullopt,
                                            {storage("const", 0U, 8U)}),
                                  return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 3U}, {
            operation(PcodeOpcode::int_less, storage("unique", entry + 0x138U, 1U),
                      {storage("register", 0x40U, 4U), storage("const", 8U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 7U, 8U), storage("unique", entry + 0x138U, 1U)}),
        }, conditional_flow("ram", entry + 7U)),
        one_operation_instruction(name, "ram", entry + 5U,
                                  operation(PcodeOpcode::return_op, std::nullopt,
                                            {storage("const", 0U, 8U)}),
                                  return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 7U}, {
            operation(PcodeOpcode::int_mult, row_stride,
                      {storage("register", 0x10U, 4U), storage("const", 128U, 8U)}),
            operation(PcodeOpcode::int_mult, column_stride,
                      {storage("register", 0x40U, 4U), storage("const", 16U, 8U)}),
            operation(PcodeOpcode::int_add, row_address,
                      {storage("register", 0x08U, 8U), row_stride}),
            operation(PcodeOpcode::int_add, cell_address, {row_address, column_stride}),
            operation(PcodeOpcode::int_add, field_address,
                      {cell_address, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::load, contents,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Creates three bounded pointer-backed SOA lanes with equal element strides and distinct pointer-slot owners.
/// @param entry Function address used to qualify the SOA root and all access temporaries.
/// @return Low P-code that checks `i < count`, loads x/y/z pointers from +8/+16/+24, and reads each indexed float.
[[nodiscard]] GlobalDfgFunctionInput struct_of_arrays_reader(std::uint64_t entry) {
    const std::string name{"struct_of_arrays_reader"};
    const auto scaled_index = storage("unique", entry + 0x100U, 8U);
    const auto count_address = storage("unique", entry + 0x108U, 8U);
    const auto count = storage("unique", entry + 0x110U, 4U);
    const auto index_in_range = storage("unique", entry + 0x118U, 1U);
    std::vector<recode::core::PcodeOp> low_operations;
    low_operations.reserve(14U);
    low_operations.push_back(operation(PcodeOpcode::int_mult, scaled_index,
                                       {storage("register", 0x10U, 4U), storage("const", 4U, 8U)}));
    for (std::size_t lane = 0U; lane < 3U; ++lane) {
        const auto lane_base = entry + 0x120U + lane * 0x30U;
        const auto pointer_address = storage("unique", lane_base, 8U);
        const auto array_pointer = storage("unique", lane_base + 0x08U, 8U);
        const auto element_address = storage("unique", lane_base + 0x10U, 8U);
        const auto element = storage("unique", lane_base + 0x18U, 4U);
        const auto slot_offset = 8U + lane * 8U;
        low_operations.push_back(operation(PcodeOpcode::int_add, pointer_address,
                                           {storage("register", 0x08U, 8U), storage("const", slot_offset, 8U)}));
        low_operations.push_back(operation(PcodeOpcode::load, array_pointer,
                                           {storage("const", 1U, 8U), pointer_address}, memory_space("ram")));
        low_operations.push_back(operation(PcodeOpcode::int_add, element_address,
                                           {array_pointer, scaled_index}));
        low_operations.push_back(operation(PcodeOpcode::load, element,
                                           {storage("const", 1U, 8U), element_address}, memory_space("ram")));
    }
    low_operations.push_back(operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}));
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, count_address,
                      {storage("register", 0x08U, 8U), storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, count,
                      {storage("const", 1U, 8U), count_address}, memory_space("ram")),
            operation(PcodeOpcode::int_less, index_in_range,
                      {storage("register", 0x10U, 4U), count}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 2U, 8U), index_in_range}),
        }, conditional_flow("ram", entry + 2U)),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 2U}, std::move(low_operations), return_flow()),
    });
}

/// Builds a local indirect dispatch with one unresolved branch to a field reader and one unresolved return path.
/// @param entry Function address used to scope the branch, memory access, and unique-space temporaries.
/// @return Low-P-code graph with explicit but predicate-unknown successor alternatives.
[[nodiscard]] GlobalDfgFunctionInput unknown_guard_field_fixture(std::uint64_t entry) {
    const std::string name{"unknown_guard_field"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto target = storage("register", 0x40U, 8U);
    const auto address = storage("unique", entry + 0x100U, 8U);
    const auto field = storage("unique", entry + 0x108U, 4U);
    FlowInfo dispatch_flow;
    dispatch_flow.kind = FlowKind::indirect_branch;
    dispatch_flow.has_fallthrough = false;
    dispatch_flow.terminal = true;

    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::branch_ind, std::nullopt, {target}),
        }, dispatch_flow),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 1U}, {
            operation(PcodeOpcode::int_add, address, {receiver, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, field,
                      {storage("const", 1U, 8U), address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 2U}, {
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    input.cfg_successors_complete = true;
    input.explicit_successors = {
        GlobalDfgControlSuccessor{Address{AddressSpaceId{"ram"}, entry},
                                  Address{AddressSpaceId{"ram"}, entry + 1U},
                                  GlobalDfgEdgePredicate::unknown, std::nullopt,
                                  "unknown_jump_table_field_path"},
        GlobalDfgControlSuccessor{Address{AddressSpaceId{"ram"}, entry},
                                  Address{AddressSpaceId{"ram"}, entry + 2U},
                                  GlobalDfgEdgePredicate::unknown, std::nullopt,
                                  "unknown_jump_table_return_path"},
    };
    return input;
}

/// Builds a branch-joined pointer value whose inputs are two distinct ABI object parameters.
/// @param entry Function entry address that scopes instruction identities and unique-space temporaries.
/// @return A four-block function with two exact incoming PHI edges and one common field read.
[[nodiscard]] GlobalDfgFunctionInput phi_owner_fixture(std::uint64_t entry) {
    const std::string name{"phi_owner"};
    const auto selected = storage("unique", entry + 0x100U, 8U);
    const auto condition = storage("unique", entry + 0x108U, 1U);
    const auto address = storage("unique", entry + 0x110U, 8U);
    const auto field = storage("unique", entry + 0x118U, 4U);
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_equal, condition,
                      {storage("register", 0x40U, 4U), storage("const", 1U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 2U, 8U), condition}),
        }, conditional_flow("ram", entry + 2U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 1U}, {
            operation(PcodeOpcode::copy, selected, {storage("register", 0x08U, 8U)}),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", entry + 3U, 8U)}),
        }, branch_flow("ram", entry + 3U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 2U}, {
            operation(PcodeOpcode::copy, selected, {storage("register", 0x10U, 8U)}),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", entry + 3U, 8U)}),
        }, branch_flow("ram", entry + 3U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 3U}, {
            operation(PcodeOpcode::int_add, address, {selected, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, field,
                      {storage("const", 1U, 8U), address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Builds a loop-carried object pointer whose back edge advances by one fixed record stride.
/// @param entry Function entry address that scopes instruction identities and unique-space temporaries.
/// @return A loop with a pointer PHI, one in-loop field read, and a finite-count decrement.
[[nodiscard]] GlobalDfgFunctionInput loop_carried_object_fixture(std::uint64_t entry) {
    const std::string name{"loop_carried_object"};
    const auto condition = storage("unique", entry + 0x100U, 1U);
    const auto field_address = storage("unique", entry + 0x108U, 8U);
    const auto field_value = storage("unique", entry + 0x110U, 4U);
    const auto next_object = storage("unique", entry + 0x118U, 8U);
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", entry + 1U, 8U)}),
        }, branch_flow("ram", entry + 1U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 1U}, {
            operation(PcodeOpcode::int_equal, condition,
                      {storage("register", 0x10U, 8U), storage("const", 0U, 8U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 7U, 8U), condition}),
        }, conditional_flow("ram", entry + 7U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 2U}, {
            operation(PcodeOpcode::int_add, field_address,
                      {storage("register", 0x08U, 8U), storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, field_value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, next_object,
                      {storage("register", 0x08U, 8U), storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::copy, storage("register", 0x08U, 8U), {next_object}),
            operation(PcodeOpcode::int_sub, storage("register", 0x10U, 8U),
                      {storage("register", 0x10U, 8U), storage("const", 1U, 8U)}),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", entry + 1U, 8U)}),
        }, branch_flow("ram", entry + 1U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 7U}, {
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Builds one loop whose receiver PHI has an entry value and two distinct machine-derived back-edge alternatives.
/// The two paths advance the pointer by different strides so a bounded traversal must keep all edge slots separate
/// without treating either computed address as an unconditional same-object copy.
/// @param entry Function entry address that scopes instructions, source identities, and unique-space values.
/// @return Machine-only function with one guarded field read and two back edges into its receiver PHI.
/// @post The PHI has three incoming CFG edge occurrences, exactly two marked as back edges.
[[nodiscard]] GlobalDfgFunctionInput multiple_backedge_object_fixture(std::uint64_t entry) {
    const std::string name{"multiple_backedge_object"};
    const auto field_address = storage("unique", entry + 0x100U, 8U);
    const auto field_value = storage("unique", entry + 0x108U, 4U);
    const auto exit_condition = storage("unique", entry + 0x110U, 1U);
    const auto arm_condition = storage("unique", entry + 0x118U, 1U);
    const auto next_first = storage("unique", entry + 0x120U, 8U);
    const auto next_second = storage("unique", entry + 0x128U, 8U);
    const auto loop_header = entry + 1U;
    const auto second_arm = entry + 5U;
    const auto exit = entry + 0x0aU;

    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", loop_header, 8U)}),
        }, branch_flow("ram", loop_header)),
        instruction(name, Address{AddressSpaceId{"ram"}, loop_header}, {
            operation(PcodeOpcode::int_equal, exit_condition,
                      {storage("register", 0x10U, 8U), storage("const", 0U, 8U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", exit, 8U), exit_condition}),
        }, conditional_flow("ram", exit)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 2U}, {
            operation(PcodeOpcode::int_add, field_address,
                      {storage("register", 0x08U, 8U), storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, field_value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::int_equal, arm_condition,
                      {storage("register", 0x40U, 8U), storage("const", 0U, 8U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", second_arm, 8U), arm_condition}),
        }, conditional_flow("ram", second_arm)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 3U}, {
            operation(PcodeOpcode::int_add, next_first,
                      {storage("register", 0x08U, 8U), storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::copy, storage("register", 0x08U, 8U), {next_first}),
            operation(PcodeOpcode::int_sub, storage("register", 0x10U, 8U),
                      {storage("register", 0x10U, 8U), storage("const", 1U, 8U)}),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", loop_header, 8U)}),
        }, branch_flow("ram", loop_header)),
        instruction(name, Address{AddressSpaceId{"ram"}, second_arm}, {
            operation(PcodeOpcode::int_add, next_second,
                      {storage("register", 0x08U, 8U), storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::copy, storage("register", 0x08U, 8U), {next_second}),
            operation(PcodeOpcode::int_sub, storage("register", 0x10U, 8U),
                      {storage("register", 0x10U, 8U), storage("const", 1U, 8U)}),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", loop_header, 8U)}),
        }, branch_flow("ram", loop_header)),
        instruction(name, Address{AddressSpaceId{"ram"}, exit}, {
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Builds a bounded linked-node walk with nullable head/next/last pointers and one loop-carried node register.
/// @param entry Stable code entry used to scope the walk's Low P-code and unique-space values.
/// @return Machine-only World reader with `head`, `last`, `next`, and null-guarded nested `value` observations.
/// @pre The function uses the Microsoft x64 profile, with the World pointer in RCX.
/// @post The loop has a real back-edge PHI and exits after 64 visits or a null node; node memory stays pointer-rooted.
[[nodiscard]] GlobalDfgFunctionInput linked_world_walk_fixture(std::uint64_t entry) {
    const std::string name{"s1_10_link_world_walk"};
    const auto world = storage("register", 0x08U, 8U);
    const auto head_address = storage("unique", entry + 0x100U, 8U);
    const auto head = storage("unique", entry + 0x108U, 8U);
    const auto last_address = storage("unique", entry + 0x110U, 8U);
    const auto last = storage("unique", entry + 0x118U, 8U);
    const auto null_head = storage("unique", entry + 0x120U, 1U);
    const auto count = storage("unique", entry + 0x128U, 4U);
    const auto limit_reached = storage("unique", entry + 0x130U, 1U);
    const auto value_address = storage("unique", entry + 0x138U, 8U);
    const auto node_value = storage("unique", entry + 0x140U, 8U);
    const auto next_address = storage("unique", entry + 0x148U, 8U);
    const auto next = storage("unique", entry + 0x150U, 8U);
    const auto next_null = storage("unique", entry + 0x158U, 1U);
    const auto next_value_address = storage("unique", entry + 0x160U, 8U);
    const auto next_value = storage("unique", entry + 0x168U, 8U);
    const auto last_null = storage("unique", entry + 0x170U, 1U);
    const auto last_value_address = storage("unique", entry + 0x178U, 8U);
    const auto last_value = storage("unique", entry + 0x180U, 8U);
    const auto done = entry + 0x18U;

    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, head_address, {world, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, head, {storage("const", 1U, 8U), head_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, last_address, {world, storage("const", 8U, 8U)}),
            operation(PcodeOpcode::load, last, {storage("const", 1U, 8U), last_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0x40U, 8U), {head}),
            operation(PcodeOpcode::copy, count, {storage("const", 0U, 4U)}),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", entry + 0x10U, 8U)}),
        }, branch_flow("ram", entry + 0x10U)),
        // The header rejects a null current pointer before the bound check or any node dereference.
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 0x10U}, {
            operation(PcodeOpcode::int_equal, null_head,
                      {storage("register", 0x40U, 8U), storage("const", 0U, 8U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 0x15U, 8U), null_head}),
        }, conditional_flow("ram", entry + 0x15U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 0x11U}, {
            operation(PcodeOpcode::int_equal, limit_reached, {count, storage("const", 64U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 0x15U, 8U), limit_reached}),
        }, conditional_flow("ram", entry + 0x15U)),
        // The nested LOAD is isolated on the non-null edge; a null next pointer skips directly to loop advance.
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 0x12U}, {
            operation(PcodeOpcode::int_add, value_address,
                      {storage("register", 0x40U, 8U), storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, node_value,
                      {storage("const", 1U, 8U), value_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, next_address,
                      {storage("register", 0x40U, 8U), storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, next,
                      {storage("const", 1U, 8U), next_address}, memory_space("ram")),
            operation(PcodeOpcode::int_equal, next_null, {next, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 0x14U, 8U), next_null}),
        }, conditional_flow("ram", entry + 0x14U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 0x13U}, {
            operation(PcodeOpcode::int_add, next_value_address,
                      {next, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, next_value,
                      {storage("const", 1U, 8U), next_value_address}, memory_space("ram")),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", entry + 0x14U, 8U)}),
        }, branch_flow("ram", entry + 0x14U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 0x14U}, {
            operation(PcodeOpcode::copy, storage("register", 0x40U, 8U), {next}),
            operation(PcodeOpcode::int_add, count, {count, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", entry + 0x10U, 8U)}),
        }, branch_flow("ram", entry + 0x10U)),
        // World.last is checked independently because its relationship to the list tail is not a machine fact.
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 0x15U}, {
            operation(PcodeOpcode::int_equal, last_null, {last, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::cbranch, std::nullopt, {storage("const", done, 8U), last_null}),
        }, conditional_flow("ram", done)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 0x16U}, {
            operation(PcodeOpcode::int_add, last_value_address,
                      {last, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, last_value,
                      {storage("const", 1U, 8U), last_value_address}, memory_space("ram")),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", done, 8U)}),
        }, branch_flow("ram", done)),
        instruction(name, Address{AddressSpaceId{"ram"}, done}, {
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Builds the two pointer-field writes that link one node's successor and another node's predecessor.
/// @param entry Stable entry used to scope local addresses and operation identities.
/// @return Low P-code storing RDX into `RCX->next` and RCX into `RDX->previous`.
/// @pre RCX and RDX are independent pointer parameters; the machine input does not claim them equal or disjoint.
/// @post Both pointer slots retain their own field-owner and stored-value provenance.
[[nodiscard]] GlobalDfgFunctionInput linked_node_splice_fixture(std::uint64_t entry) {
    const std::string name{"s1_10_link_splice"};
    const auto first = storage("register", 0x08U, 8U);
    const auto second = storage("register", 0x10U, 8U);
    const auto next_address = storage("unique", entry + 0x100U, 8U);
    const auto previous_address = storage("unique", entry + 0x108U, 8U);
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_add, next_address, {first, storage("const", 0U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), next_address, second}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::int_add, previous_address, {second, storage("const", 8U, 8U)})),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), previous_address, first}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
}

/// Builds a direct-call wrapper that materializes one incoming node into both splice argument registers.
/// @param entry Stable wrapper entry used for local operation identities.
/// @param splice_entry Exact callee address encoded by the direct CALL.
/// @return Low P-code with SSA-visible RCX and RDX copies sourced from the same saved pointer value.
/// @pre The caller and callee use the Microsoft x64 integer-pointer argument convention.
/// @post Call resolution can prove that these two actual values are bit-identical for this one invocation.
[[nodiscard]] GlobalDfgFunctionInput linked_node_self_splice_fixture(std::uint64_t entry,
                                                                     std::uint64_t splice_entry) {
    const std::string name{"s1_10_link_self_splice"};
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rdx = storage("register", 0x10U, 8U);
    const auto saved_node = storage("register", 0x18U, 8U);
    FlowInfo call_flow;
    call_flow.kind = FlowKind::call;
    call_flow.target = Address{AddressSpaceId{"ram"}, splice_entry};
    call_flow.has_fallthrough = true;
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::copy, saved_node, {rcx})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::copy, rcx, {saved_node})),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::copy, rdx, {saved_node})),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", splice_entry, 8U)}),
            std::move(call_flow)),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
}

/// Builds a conditional branch whose taken and fallthrough edge occurrences share one destination block.
/// @param entry Function entry address that scopes instruction identities and unique-space temporaries.
/// @return A valid function where both parallel CFG edges carry the same copied object pointer into a field read.
[[nodiscard]] GlobalDfgFunctionInput parallel_edge_owner_fixture(std::uint64_t entry) {
    const std::string name{"parallel_edge_owner"};
    const auto selected = storage("unique", entry + 0x100U, 8U);
    const auto condition = storage("unique", entry + 0x108U, 1U);
    const auto address = storage("unique", entry + 0x110U, 8U);
    const auto field = storage("unique", entry + 0x118U, 4U);
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::copy, selected, {storage("register", 0x08U, 8U)}),
        }),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 1U}, {
            operation(PcodeOpcode::int_equal, condition,
                      {storage("register", 0x10U, 8U), storage("const", 0U, 8U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 2U, 8U), condition}),
        }, conditional_flow("ram", entry + 2U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 2U}, {
            operation(PcodeOpcode::int_add, address, {selected, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, field,
                      {storage("const", 1U, 8U), address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Finds the value row for one exact machine slice without accepting an operation with a matching numeric ID.
/// @param graph Immutable Global DFG graph built from the fixture's raw P-code.
/// @param kind Expected local value role.
/// @param location Address-space-qualified storage range including its byte width.
/// @return Matching value record or null when the graph did not materialize that exact slice.
[[nodiscard]] const GlobalDfgValue* find_value(const GlobalDfgLocalGraph& graph,
                                               GlobalDfgValueKind kind,
                                               const StorageLocation& location) {
    const auto found = std::ranges::find_if(graph.values, [&](const GlobalDfgValue& value) {
        return value.kind == kind && value.storage == location;
    });
    return found == graph.values.end() ? nullptr : &*found;
}

/// Builds one revision of a scalar field reader while keeping function identity and calling convention unchanged.
/// @param entry Stable machine address shared by both body revisions in the mutation test.
/// @param field_offset Receiver-relative byte offset used by the only memory read.
/// @param temporary_base Revision-specific unique-space base that changes source-body content deterministically.
/// @return Machine-only Low P-code body whose exact field offset can be retracted and replaced.
[[nodiscard]] GlobalDfgFunctionInput replaceable_field_reader(std::uint64_t entry, std::uint64_t field_offset,
                                                              std::uint64_t temporary_base) {
    const std::string name{"replaceable_field_reader"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto address = storage("unique", temporary_base, 8U);
    const auto loaded = storage("unique", temporary_base + 8U, 4U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, address,
                      {receiver, storage("const", field_offset, 8U)}),
            operation(PcodeOpcode::load, loaded,
                      {storage("const", 1U, 8U), address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0x00U, 4U), {loaded}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    return input;
}

/// Builds a reader with two independent memory observations whose source offsets can be changed between revisions.
/// @param entry Stable function address shared by both revisions of the support-retraction fixture.
/// @param field_offsets Receiver-relative offsets for the two ordered LOAD operations.
/// @param temporary_base Revision-specific unique-space base used to keep Low P-code body identity distinct.
/// @return Machine-only function body that consumes both loaded values in one arithmetic result.
/// @pre field_offsets contains exactly two offsets so each observation has one unambiguous LOAD support.
[[nodiscard]] GlobalDfgFunctionInput two_field_support_reader(
    std::uint64_t entry, const std::array<std::uint64_t, 2>& field_offsets, std::uint64_t temporary_base) {
    const std::string name{"two_field_support_reader"};
    const auto receiver = storage("register", 0x08U, 8U);
    std::array<StorageLocation, 2> loaded_values{
        storage("unique", temporary_base + 8U, 4U),
        storage("unique", temporary_base + 0x18U, 4U)};
    std::vector<recode::core::PcodeOp> low_operations;
    low_operations.reserve(7U);
    for (std::size_t index = 0U; index < field_offsets.size(); ++index) {
        const auto address = storage("unique", temporary_base + index * 0x10U, 8U);
        low_operations.push_back(operation(PcodeOpcode::int_add, address,
                                           {receiver, storage("const", field_offsets[index], 8U)}));
        low_operations.push_back(operation(PcodeOpcode::load, loaded_values[index],
                                           {storage("const", 1U, 8U), address}, memory_space("ram")));
    }
    const auto combined = storage("unique", temporary_base + 0x20U, 4U);
    low_operations.push_back(operation(PcodeOpcode::int_add, combined,
                                       {loaded_values[0], loaded_values[1]}));
    low_operations.push_back(operation(PcodeOpcode::copy, storage("register", 0x00U, 4U), {combined}));
    low_operations.push_back(operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}));
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, std::move(low_operations), return_flow()),
    });
    return input;
}

/// Builds a constant-target CALLIND whose destination body may be installed or removed independently.
/// @param entry Stable address of the caller function.
/// @param target_entry Address encoded by the indirect-call target value.
/// @param profile Explicit ABI profile used to bind the caller's object argument.
/// @return Machine-only caller Low P-code with one unresolved CALLIND and a normal continuation.
[[nodiscard]] GlobalDfgFunctionInput late_body_dispatch_caller(
    std::uint64_t entry, std::uint64_t target_entry,
    const recode::core::AbiCallingConventionProfile& profile) {
    const std::string name{"late_body_dispatch_caller"};
    const auto target_register = storage("register", 0x00U, 8U);
    const auto call_flow = FlowInfo{FlowKind::indirect_call, std::nullopt,
                                    target_register, true, false};
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::copy, target_register, {storage("const", target_entry, 8U)}),
        }),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 1U}, {
            operation(PcodeOpcode::call_ind, std::nullopt, {target_register}),
        }, call_flow),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 2U}, {
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Builds a candidate target body with one receiver-relative LOAD that becomes queryable only while installed.
/// @param entry Stable address named by the caller's indirect target expression.
/// @param profile Explicit ABI profile identifying RCX as the incoming object argument.
/// @return Machine-only target body with one four-byte read at owner offset +0x20.
[[nodiscard]] GlobalDfgFunctionInput late_body_field_target(
    std::uint64_t entry, const recode::core::AbiCallingConventionProfile& profile) {
    const std::string name{"late_body_field_target"};
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, storage("unique", entry + 0x100U, 8U),
                      {storage("register", 0x08U, 8U), storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::load, storage("unique", entry + 0x108U, 4U),
                      {storage("const", 1U, 8U), storage("unique", entry + 0x100U, 8U)},
                      memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0x00U, 4U),
                      {storage("unique", entry + 0x108U, 4U)}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Proves semantic staging can consume a body through a short lease and keep only its detached graph projection.
/// The zero-budget Global DFG cache forces the first Class Recovery acquisition to reconstruct the body after the
/// builder handle has left scope; the expected field and reload telemetry ensure the projection preserves evidence.
TEST(ClassRecoveryStress, UsesCompactGraphHandoffWithZeroBodyCacheBudget) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t entry = 0x924f00U;
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());

    GlobalDfgServiceOptions graph_options;
    graph_options.maximum_resident_graph_body_bytes = 0U;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service(std::move(graph_options));
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto input = late_body_field_target(entry, **profile_result);
    {
        const auto built = global_dfg->build_function(input);
        ASSERT_TRUE(built) << built.error().message;
        ASSERT_EQ((*built)->function, input.function.key);
    }

    const auto model_result = semantic_service->build(*global_dfg, "compact-handoff-zero-cache-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto field = std::ranges::find_if(model.fields, [](const SemanticFieldObservation& candidate) {
        return !candidate.is_write && candidate.byte_offset == 0x20U && candidate.access_width_bytes == 4U;
    });
    ASSERT_NE(field, model.fields.end())
        << "Releasing the source graph after handoff must not lose exact field evidence from its compact projection.";
    EXPECT_EQ(field->strength, SemanticEvidenceStrength::must);

    const auto captured = spans.spans();
    const auto handoff = std::ranges::find_if(captured, [](const telemetry::CapturedSpanRecord& candidate) {
        return candidate.name == "class_recovery.compact_graph_handoff" && candidate.outcome == "ok";
    });
    ASSERT_NE(handoff, captured.end());
    EXPECT_TRUE(std::ranges::any_of(handoff->attributes, [](const telemetry::Field& attribute) {
        return attribute.key == "class_recovery.graph_handoff.function_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) == 1;
    }));
    // The dense value descriptor should feed grouping directly, with telemetry making the avoided duplicate row
    // directory visible to residency-focused tests without changing the semantic model's occurrence rows.
    const auto value_grouping = std::ranges::find(
        captured, "class_recovery.group_value_occurrences", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(value_grouping, captured.end());
    ASSERT_EQ(value_grouping->outcome, "ok");
    const auto grouped_count = std::ranges::find(value_grouping->attributes,
                                                "class_recovery.value_grouping.value_occurrence_count",
                                                &telemetry::Field::key);
    ASSERT_NE(grouped_count, value_grouping->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(grouped_count->value));
    EXPECT_GT(std::get<std::int64_t>(grouped_count->value), 0);
    const auto avoided_payload = std::ranges::find(
        value_grouping->attributes, "class_recovery.value_grouping.temporary_row_payload_bytes_avoided",
        &telemetry::Field::key);
    ASSERT_NE(avoided_payload, value_grouping->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(avoided_payload->value));
    EXPECT_EQ(std::get<std::int64_t>(avoided_payload->value),
              std::get<std::int64_t>(grouped_count->value) * static_cast<std::int64_t>(sizeof(std::uint32_t)));
    const auto grouping_strategy = std::ranges::find(
        value_grouping->attributes, "class_recovery.value_grouping.iteration_strategy", &telemetry::Field::key);
    ASSERT_NE(grouping_strategy, value_grouping->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(grouping_strategy->value));
    EXPECT_EQ(std::get<std::string>(grouping_strategy->value), "nested_dense_function_value_ranges");
    ASSERT_EQ(model.functions.size(), 1U);
    const auto dense_value_rows = std::ranges::find(
        value_grouping->attributes, "class_recovery.value_grouping.dense_value_lookup_rows_avoided",
        &telemetry::Field::key);
    ASSERT_NE(dense_value_rows, value_grouping->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(dense_value_rows->value));
    EXPECT_EQ(std::get<std::int64_t>(dense_value_rows->value),
              static_cast<std::int64_t>(model.functions.front().value_count * 2U))
        << "The ABI-backed fixture takes one pointer-formal scan and one quantity scan without retained hash maps.";
    const auto dense_operation_rows = std::ranges::find(
        value_grouping->attributes, "class_recovery.value_grouping.dense_operation_lookup_rows_avoided",
        &telemetry::Field::key);
    ASSERT_NE(dense_operation_rows, value_grouping->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(dense_operation_rows->value));
    EXPECT_EQ(std::get<std::int64_t>(dense_operation_rows->value),
              static_cast<std::int64_t>(model.functions.front().operation_count * 2U));
    const auto build_span = std::ranges::find(captured, "class_recovery.build",
                                              &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, captured.end());
    const auto all_dense_value_rows = std::ranges::find(
        build_span->attributes, "class_recovery.dense_graph_lookup.value_pointer_rows_avoided",
        &telemetry::Field::key);
    ASSERT_NE(all_dense_value_rows, build_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(all_dense_value_rows->value));
    EXPECT_EQ(std::get<std::int64_t>(all_dense_value_rows->value),
              static_cast<std::int64_t>(model.functions.front().value_count * 7U))
        << "The build aggregate includes every converted per-function value-pointer pass.";
    const auto all_dense_operation_rows = std::ranges::find(
        build_span->attributes, "class_recovery.dense_graph_lookup.operation_pointer_rows_avoided",
        &telemetry::Field::key);
    ASSERT_NE(all_dense_operation_rows, build_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(all_dense_operation_rows->value));
    EXPECT_EQ(std::get<std::int64_t>(all_dense_operation_rows->value),
              static_cast<std::int64_t>(model.functions.front().operation_count * 6U));
    // The fixture has exactly one LOAD access, so this exact count proves role extraction borrowed its row instead
    // of allocating a separate pointer-map entry for that machine-memory fact.
    const auto use_observation = std::ranges::find(
        captured, "class_recovery.derive_use_observations", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(use_observation, captured.end());
    const auto avoided_memory_rows = std::ranges::find(
        use_observation->attributes, "class_recovery.use_observation.dense_memory_access_lookup_rows_avoided",
        &telemetry::Field::key);
    ASSERT_NE(avoided_memory_rows, use_observation->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(avoided_memory_rows->value));
    EXPECT_EQ(std::get<std::int64_t>(avoided_memory_rows->value), 1);
    const auto all_dense_memory_rows = std::ranges::find(
        build_span->attributes, "class_recovery.dense_graph_lookup.memory_access_pointer_rows_avoided",
        &telemetry::Field::key);
    ASSERT_NE(all_dense_memory_rows, build_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(all_dense_memory_rows->value));
    EXPECT_EQ(std::get<std::int64_t>(all_dense_memory_rows->value), 1);
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" ||
            !log.message.starts_with("Program Semantic Model build") || log.fields.size() < 3U)
            return false;
        const auto field = std::ranges::find(
            log.fields, "dense_graph_lookup_memory_access_pointer_rows_avoided", &telemetry::Field::key);
        return field != log.fields.end() && std::holds_alternative<std::int64_t>(field->value) &&
               std::get<std::int64_t>(field->value) == 1;
    })) << "The completion log must publish the same aggregate avoided memory-access row count.";
    const auto reloads = std::ranges::count_if(captured, [](const telemetry::CapturedSpanRecord& candidate) {
        return candidate.name == "global_dfg.service.graph_body_reload" &&
               std::ranges::any_of(candidate.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "recode.global_dfg.graph_body.maximum_bytes" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == 0;
               });
    });
    EXPECT_GT(reloads, 0) << "Zero-budget graph residency must reload the released source body on demand.";
    EXPECT_TRUE(std::ranges::all_of(captured, [](const telemetry::CapturedSpanRecord& candidate) {
        if (candidate.name != "global_dfg.service.graph_body_reload")
            return true;
        return std::ranges::any_of(candidate.attributes, [](const telemetry::Field& attribute) {
            return attribute.key == "recode.global_dfg.graph_body.resident_bytes" &&
                   std::holds_alternative<std::int64_t>(attribute.value) &&
                   std::get<std::int64_t>(attribute.value) == 0;
        });
    })) << "The short-lived handoff must not create service-owned body residency above the configured zero budget.";
}

/// Proves persisted semantic queries and exact node provenance remain available after every source graph body has
/// been released under a zero-byte cache policy. Three independent functions ensure the check covers whole-program
/// inventory handoff rather than only a single graph that happens to remain externally pinned.
TEST(ClassRecoverySnapshotTest, ReloadedQueriesAndProvenanceSurviveZeroBodyCache) {
    telemetry::SpanCaptureScope spans;
    constexpr std::size_t function_count = 3U;
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());

    std::vector<GlobalDfgFunctionInput> inputs;
    inputs.reserve(function_count);
    std::string encoded_source_graphs;
    {
        auto source_global_dfg = recode::services::global_dfg::make_global_dfg_service();
        for (std::size_t index = 0U; index < function_count; ++index) {
            const auto entry = 0x924f80U + static_cast<std::uint64_t>(index) * 0x100U;
            inputs.push_back(late_body_field_target(entry, **profile_result));
            const auto built = source_global_dfg->build_function(inputs.back());
            ASSERT_TRUE(built) << built.error().message;
            ASSERT_EQ((*built)->function, inputs.back().function.key);
        }
        const auto source_snapshot = source_global_dfg->save_portable_snapshot();
        ASSERT_TRUE(source_snapshot) << source_snapshot.error().message;
        encoded_source_graphs = *source_snapshot;
    }

    // Loading into a fresh service after the producer is destroyed removes its builder-return handles and makes every
    // body cold. The zero-byte cache then forces each lease to reconstruct its exact body from portable storage.
    GlobalDfgServiceOptions graph_options;
    graph_options.maximum_resident_graph_body_bytes = 0U;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service(std::move(graph_options));
    ASSERT_TRUE(global_dfg->load_portable_snapshot(encoded_source_graphs));
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    for (const auto& input : inputs) {
        const auto lease = global_dfg->lease_local_graph(input.function.key);
        ASSERT_TRUE(lease) << lease.error().message;
        ASSERT_EQ((*lease)->function, input.function.key);
    }

    const auto model_result = semantic_service->build(*global_dfg, "snapshot-query-zero-cache-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    ASSERT_EQ(model.functions.size(), function_count);
    ASSERT_EQ(model.fields.size(), function_count);

    std::vector<SemanticFieldObservation> expected_fields;
    std::vector<StableGlobalDfgNodeRef> expected_provenance;
    expected_fields.reserve(model.fields.size());
    expected_provenance.reserve(model.fields.size());
    for (const auto& field : model.fields) {
        ASSERT_EQ(field.byte_offset, 0x20);
        ASSERT_EQ(field.access_width_bytes, 4U);
        ASSERT_FALSE(field.is_write);
        const auto initial_query = semantic_service->query_fields(
            model, field.owner_group, field.operation_occurrence);
        ASSERT_TRUE(initial_query) << initial_query.error().message;
        ASSERT_EQ(initial_query->total_count, 1U);
        ASSERT_EQ(initial_query->rows.size(), 1U);
        expected_fields.push_back(initial_query->rows.front());

        const auto stable_reference = stable_node_reference(model, field.operation_occurrence);
        ASSERT_TRUE(stable_reference) << stable_reference.error().message;
        expected_provenance.push_back(*stable_reference);
    }

    const auto encoded = semantic_service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    auto restored_service = recode::services::class_recovery::make_class_recovery_service();
    const auto restored_model = restored_service->decode_snapshot(*encoded);
    ASSERT_TRUE(restored_model) << restored_model.error().message;
    EXPECT_EQ((*restored_model)->model_id, model.model_id);
    ASSERT_EQ((*restored_model)->fields.size(), expected_fields.size());

    for (std::size_t index = 0U; index < expected_fields.size(); ++index) {
        const auto& expected = expected_fields[index];
        const auto restored_query = restored_service->query_fields(
            **restored_model, expected.owner_group, expected.operation_occurrence);
        ASSERT_TRUE(restored_query) << restored_query.error().message;
        ASSERT_EQ(restored_query->total_count, 1U);
        ASSERT_EQ(restored_query->rows.size(), 1U);
        const auto& actual = restored_query->rows.front();
        EXPECT_EQ(actual.owner_group, expected.owner_group);
        EXPECT_EQ(actual.operation_occurrence, expected.operation_occurrence);
        EXPECT_EQ(actual.byte_offset, expected.byte_offset);
        EXPECT_EQ(actual.access_width_bytes, expected.access_width_bytes);
        EXPECT_EQ(actual.logical_bits.has_value(), expected.logical_bits.has_value());
        if (actual.logical_bits && expected.logical_bits) {
            EXPECT_EQ(actual.logical_bits->begin_bit, expected.logical_bits->begin_bit);
            EXPECT_EQ(actual.logical_bits->end_bit, expected.logical_bits->end_bit);
        }
        EXPECT_EQ(actual.bit_mappings.size(), expected.bit_mappings.size());
        EXPECT_EQ(actual.array_stride_bytes, expected.array_stride_bytes);
        EXPECT_EQ(actual.address_terms.size(), expected.address_terms.size());
        EXPECT_EQ(actual.content_occurrence, expected.content_occurrence);
        EXPECT_EQ(actual.guard, expected.guard);
        EXPECT_EQ(actual.strength, expected.strength);
        EXPECT_EQ(actual.context_id, expected.context_id);
        EXPECT_EQ(actual.is_write, expected.is_write)
            << "A snapshot-only query must reproduce the exact field fact after source-body eviction.";

        const auto provenance = restored_service->find_node_views(**restored_model, expected_provenance[index]);
        ASSERT_TRUE(provenance) << provenance.error().message;
        EXPECT_FALSE(provenance->empty())
            << "Content-qualified provenance must resolve from the reloaded semantic model without a graph body.";
    }
    const auto reencoded = restored_service->encode_snapshot(**restored_model);
    ASSERT_TRUE(reencoded) << reencoded.error().message;
    EXPECT_EQ(*reencoded, *encoded)
        << "A source-body-free decode and query must preserve every canonical semantic table byte-for-byte.";

    const auto captured = spans.spans();
    const auto successful_body_leases = std::ranges::count_if(
        captured, [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "global_dfg.service.lease_local_graph" && span.outcome == "ok" &&
                   std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                       return attribute.key == "recode.global_dfg.graph_body.maximum_bytes" &&
                              std::get_if<std::int64_t>(&attribute.value) &&
                              *std::get_if<std::int64_t>(&attribute.value) == 0;
                   });
    });
    EXPECT_GE(successful_body_leases, static_cast<std::ptrdiff_t>(function_count))
        << "Each cold source graph must have been available through a bounded lease.";
    EXPECT_TRUE(std::ranges::all_of(captured, [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.service.lease_local_graph")
            return true;
        const auto attribute_value = [&](std::string_view key) -> std::optional<std::int64_t> {
            const auto attribute = std::ranges::find(span.attributes, key, &telemetry::Field::key);
            if (attribute == span.attributes.end())
                return std::nullopt;
            const auto* value = std::get_if<std::int64_t>(&attribute->value);
            return value ? std::optional<std::int64_t>{*value} : std::nullopt;
        };
        const auto resident_bytes = attribute_value("recode.global_dfg.graph_body.resident_bytes");
        const auto maximum_bytes = attribute_value("recode.global_dfg.graph_body.maximum_bytes");
        return resident_bytes && maximum_bytes && *resident_bytes == 0 && *maximum_bytes == 0;
    })) << "Leasing any body must keep the service-owned graph-body residency at the configured zero bytes.";
}

/// Verifies an unresolved branch alternative cannot promote a conditionally reached field to exhaustive evidence.
/// The two explicit successors are known as destinations but have unknown predicates, so the reader's offset is a
/// valid machine observation while its execution coverage and model completeness remain open.
TEST(ClassRecoveryStress, UnknownCfgAlternativesKeepFieldEvidenceUncertain) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x925000U;
    auto input = unknown_guard_field_fixture(entry);
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    input.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    const auto load = std::ranges::find_if(graph->operations, [](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(load, graph->operations.end());
    const auto local_guard = global_dfg->get_local_guard(input.function.key, load->id);
    ASSERT_TRUE(local_guard) << local_guard.error().message;
    EXPECT_FALSE(local_guard->complete);
    EXPECT_TRUE(local_guard->expression.starts_with("unknown")) << local_guard->expression;
    const auto branch = std::ranges::find_if(graph->operations, [](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::branch_ind;
    });
    ASSERT_NE(branch, graph->operations.end());

    FixtureOracleManifest manifest;
    manifest.case_id = "unknown_cfg_field_evidence";
    manifest.abi_profile_id = (**profile_result).id;
    manifest.pointer_width_bits = 64U;
    manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry + 1U}, 1U},
            4U, false, 0x10},
    };
    manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry + 1U}, 1U},
            0x10, 4U, std::nullopt, false, SemanticEvidenceStrength::unknown},
    };
    manifest.frontiers = {
        FixtureExpectedFrontier{"cfg_edge_unknown", input.function.key},
        FixtureExpectedFrontier{"field_guard_unresolved", input.function.key},
    };
    const std::vector<SemanticReportFunction> report_functions{{
        input, graph,
        "unsigned int read_if_dispatch_selects(Object *object) {\n"
        "    // The indirect jump may select this block or a separate return block.\n"
        "    return object->value_0x10;\n"
        "}"}};
    const auto oracle_graphs = oracle_function_graphs(report_functions);
    ASSERT_TRUE(verify_fixture_machine_manifest(manifest, oracle_graphs));

    const auto model_result = semantic_service->build(*global_dfg, "unknown-cfg-field-evidence-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    verify_fixture_semantic_manifest(manifest, model, oracle_graphs);
    const auto field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& observation) {
        return observation.byte_offset == 0x10 && observation.access_width_bytes == 4U &&
               observation.operation_occurrence < model.occurrences.size() &&
               model.occurrences[observation.operation_occurrence].function_index == 0U;
    });
    ASSERT_NE(field, model.fields.end())
        << "The bounded branch uncertainty must not erase the concrete machine access range.";
    EXPECT_EQ(field->strength, SemanticEvidenceStrength::unknown);
    ASSERT_LT(field->owner_group, model.object_groups.size());
    ASSERT_FALSE(model.object_groups[field->owner_group].root_occurrences.empty());
    const auto receiver_occurrence = model.object_groups[field->owner_group].root_occurrences.front();
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == receiver_occurrence &&
               evidence.kind == SemanticTypeKind::data_pointer &&
               evidence.strength == SemanticEvidenceStrength::unknown;
    })) << "Pointer-use interpretation inherits the unresolved access context instead of being promoted to MUST.";
    EXPECT_FALSE(model.complete);
    const auto branch_occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
        return occurrence.kind == SemanticNodeKind::operation && occurrence.local_id == branch->id;
    });
    ASSERT_NE(branch_occurrence, model.occurrences.end());
    const auto branch_occurrence_index = static_cast<std::uint32_t>(branch_occurrence - model.occurrences.begin());
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "cfg_edge_unknown";
    })) << "The unresolved edge needs an actionable branch-operation frontier.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const SemanticFrontier& frontier) {
        return frontier.reason == "cfg_edge_unknown" && frontier.occurrence == branch_occurrence_index;
    }));
    const auto field_frontier = std::ranges::find_if(model.frontiers, [&](const SemanticFrontier& frontier) {
        return frontier.reason == "field_guard_unresolved" &&
               frontier.occurrence == field->operation_occurrence;
    });
    ASSERT_NE(field_frontier, model.frontiers.end())
        << "The unresolved access coverage must remain tied to its exact LOAD occurrence.";
    ASSERT_LT(field->context_id, model.contexts.size());
    EXPECT_EQ(field_frontier->context_id, field->context_id)
        << "A unique field context may qualify the access frontier without declaring the guard complete.";
    EXPECT_FALSE(field_frontier->bit_range)
        << "This byte-wide read has no narrower packed interval to attach to the frontier.";
    const auto build_span = std::ranges::find_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build" && span.outcome == "partial";
    });
    ASSERT_NE(build_span, spans.spans().end());
    const auto frontier_coordinate_attribute = std::ranges::find(
        build_span->attributes, "class_recovery.frontier_coordinate_count", &telemetry::Field::key);
    ASSERT_NE(frontier_coordinate_attribute, build_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(frontier_coordinate_attribute->value));
    EXPECT_GT(std::get<std::int64_t>(frontier_coordinate_attribute->value), 0)
        << "The partial guarded-access build must count its context-qualified frontier.";

    verify_semantic_reports(*global_dfg, "UnknownCfgAlternativesKeepFieldEvidenceUncertain",
                            "An unresolved indirect branch reaches either a field reader or a return path. The "
                            "field offset is grounded in Low P-code, but no exhaustive execution claim is valid.",
                            report_functions, model,
                            {"A four-byte read at owner offset +0x10 remains visible with its LOAD provenance."},
                            {"The field read may execute when the unknown branch selects its block."},
                            {"The conditional field observation is MUST evidence.",
                             "The model is complete despite unresolved branch predicates."});
}

/// Exercises normal, exceptional, and non-returning call routes with a known handler and dead post-noreturn code.
/// The test ensures the service preserves both outcomes of a potentially throwing call, labels the exceptional edge,
/// derives the second call's terminal route from its installed callee metadata, and never upgrades the later field
/// read into reachable MUST evidence.
TEST(ClassRecoveryControlTransferIntegration, ExceptionalAndNoReturnTransfersKeepPathsSeparate) {
    constexpr std::uint64_t caller_entry = 0x936000U;
    constexpr std::uint64_t returning_entry = 0x936100U;
    constexpr std::uint64_t noreturn_entry = 0x936200U;
    constexpr std::uint64_t handler_entry = caller_entry + 6U;
    const auto profile = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile) << profile.error().message;
    ASSERT_TRUE(profile->has_value());

    FlowInfo throwing_call_flow;
    throwing_call_flow.kind = FlowKind::call;
    throwing_call_flow.target = Address{AddressSpaceId{"ram"}, returning_entry};
    throwing_call_flow.has_fallthrough = true;
    FlowInfo terminating_call_flow;
    terminating_call_flow.kind = FlowKind::call;
    terminating_call_flow.target = Address{AddressSpaceId{"ram"}, noreturn_entry};
    terminating_call_flow.has_fallthrough = true;

    const auto normal_field_address = storage("unique", caller_entry + 0x120U, 8U);
    const auto normal_field_value = storage("unique", caller_entry + 0x128U, 4U);
    const auto handler_field_address = storage("unique", caller_entry + 0x140U, 8U);
    const auto handler_field_value = storage("unique", caller_entry + 0x148U, 4U);
    auto caller = function_input(
        "exception_noreturn_caller", "ram", caller_entry,
        {one_operation_instruction("exception_noreturn_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", returning_entry, 8U)}), throwing_call_flow),
         one_operation_instruction("exception_noreturn_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", noreturn_entry, 8U)}), terminating_call_flow),
         instruction("exception_noreturn_caller", Address{AddressSpaceId{"ram"}, caller_entry + 2U}, {
             operation(PcodeOpcode::int_add, normal_field_address,
                       {storage("register", 0x08U, 8U), storage("const", 0x08U, 8U)}),
             operation(PcodeOpcode::load, normal_field_value,
                       {storage("const", 1U, 8U), normal_field_address}, memory_space("ram")),
         }),
         one_operation_instruction("exception_noreturn_caller", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow()),
         instruction("exception_noreturn_caller", Address{AddressSpaceId{"ram"}, handler_entry}, {
             operation(PcodeOpcode::int_add, handler_field_address,
                       {storage("register", 0x08U, 8U), storage("const", 0x10U, 8U)}),
             operation(PcodeOpcode::load, handler_field_value,
                       {storage("const", 1U, 8U), handler_field_address}, memory_space("ram")),
         }),
         one_operation_instruction("exception_noreturn_caller", "ram", handler_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow())});
    caller.calling_convention_profile = **profile;
    // The handler edge augments, rather than replaces, the decoded normal call-return route; only the handler's
    // destination is known, so its execution condition remains explicitly Unknown.
    caller.explicit_successors.push_back(GlobalDfgControlSuccessor{
        Address{AddressSpaceId{"ram"}, caller_entry}, Address{AddressSpaceId{"ram"}, handler_entry},
        GlobalDfgEdgePredicate::unknown, std::nullopt, "unknown(exceptional_handler)",
        GlobalDfgControlTransferKind::exceptional});

    auto returning = function_input(
        "exception_noreturn_returning_callee", "ram", returning_entry,
        {one_operation_instruction("exception_noreturn_returning_callee", "ram", returning_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow())});
    returning.calling_convention_profile = **profile;
    FlowInfo loop_flow;
    loop_flow.kind = FlowKind::branch;
    loop_flow.target = Address{AddressSpaceId{"ram"}, noreturn_entry};
    loop_flow.has_fallthrough = false;
    loop_flow.terminal = true;
    auto noreturn = function_input(
        "exception_noreturn_terminal_callee", "ram", noreturn_entry,
        {one_operation_instruction("exception_noreturn_terminal_callee", "ram", noreturn_entry,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", noreturn_entry, 8U)}), loop_flow)});
    noreturn.function.no_return = true;
    noreturn.calling_convention_profile = **profile;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const std::vector<GlobalDfgFunctionInput> inputs{caller, returning, noreturn};
    const auto graph_batch = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_batch) << graph_batch.error().message;
    const auto caller_graph_result = global_dfg->get_local_graph(caller.function.key);
    ASSERT_TRUE(caller_graph_result) << caller_graph_result.error().message;
    const auto& caller_graph = **caller_graph_result;

    /// Finds the local block that owns one instruction address for route assertions and report annotations.
    /// @param address Instruction address whose containing block is requested.
    /// @return Matching block iterator, or the graph's end iterator when the address is absent.
    const auto block_for = [&](std::uint64_t address) {
        return std::ranges::find_if(caller_graph.blocks, [&](const GlobalDfgBlock& block) {
            return std::ranges::find(block.instructions, Address{AddressSpaceId{"ram"}, address}) !=
                   block.instructions.end();
        });
    };
    const auto throwing_call_block = block_for(caller_entry);
    const auto normal_continuation_block = block_for(caller_entry + 1U);
    const auto dead_after_noreturn_block = block_for(caller_entry + 2U);
    const auto handler_block = block_for(handler_entry);
    ASSERT_NE(throwing_call_block, caller_graph.blocks.end());
    ASSERT_NE(normal_continuation_block, caller_graph.blocks.end());
    ASSERT_NE(dead_after_noreturn_block, caller_graph.blocks.end());
    ASSERT_NE(handler_block, caller_graph.blocks.end());
    const auto no_return_call = std::ranges::find_if(
        caller_graph.call_boundaries, [&](const GlobalDfgCallBoundary& boundary) {
            return boundary.direct_target == std::optional<std::uint64_t>{noreturn_entry};
        });
    ASSERT_NE(no_return_call, caller_graph.call_boundaries.end());
    const auto normal_call_guard = caller_graph.operation_guards.find(no_return_call->operation);
    ASSERT_NE(normal_call_guard, caller_graph.operation_guards.end());
    EXPECT_NE(normal_call_guard->second.expression.find("call_normal_return"), std::string::npos)
        << "The unknown unwind predicate belongs to the handler route and must not remain on the normal route.";
    EXPECT_EQ(normal_call_guard->second.expression.find("unknown"), std::string::npos)
        << "The normal return route must not inherit the exceptional route's unresolved guard.";
    EXPECT_TRUE(normal_call_guard->second.complete)
        << "A complete normal continuation must keep its own guard proof despite a sibling unwind edge.";
    const auto normal_route = std::ranges::find_if(caller_graph.cfg_edges, [&](const GlobalDfgCfgEdge& edge) {
        return edge.source == throwing_call_block->id && edge.destination == normal_continuation_block->id;
    });
    const auto exception_route = std::ranges::find_if(caller_graph.cfg_edges, [&](const GlobalDfgCfgEdge& edge) {
        return edge.source == throwing_call_block->id && edge.destination == handler_block->id;
    });
    ASSERT_NE(normal_route, caller_graph.cfg_edges.end());
    ASSERT_NE(exception_route, caller_graph.cfg_edges.end());
    EXPECT_EQ(normal_route->transfer_kind, GlobalDfgControlTransferKind::normal);
    EXPECT_EQ(exception_route->transfer_kind, GlobalDfgControlTransferKind::exceptional);
    bool has_non_returning_route = false;
    for (const auto& edge : caller_graph.cfg_edges) {
        if (edge.source == normal_continuation_block->id &&
            edge.transfer_kind == GlobalDfgControlTransferKind::non_returning &&
            edge.external_target == Address{AddressSpaceId{"ram"}, noreturn_entry}) {
            has_non_returning_route = true;
            break;
        }
    }
    EXPECT_TRUE(has_non_returning_route)
        << "The installed callee's no-return fact is represented as an explicit typed terminal call route.";
    EXPECT_FALSE(std::ranges::any_of(caller_graph.cfg_edges, [&](const GlobalDfgCfgEdge& edge) {
        return edge.source == normal_continuation_block->id && edge.destination == dead_after_noreturn_block->id;
    })) << "The explicit non-returning call has no normal successor into later instructions.";
    const auto dead_read = std::ranges::find_if(caller_graph.memory_accesses, [&](const GlobalDfgMemoryAccess& access) {
        return !access.is_write && access.normalized_offset == std::optional<std::int64_t>{8};
    });
    ASSERT_NE(dead_read, caller_graph.memory_accesses.end());
    const auto dead_guard = caller_graph.operation_guards.find(dead_read->operation);
    ASSERT_NE(dead_guard, caller_graph.operation_guards.end());
    EXPECT_EQ(dead_guard->second.expression, "unreachable");
    const auto handler_read = std::ranges::find_if(caller_graph.memory_accesses, [&](const GlobalDfgMemoryAccess& access) {
        return !access.is_write && access.normalized_offset == std::optional<std::int64_t>{0x10};
    });
    ASSERT_NE(handler_read, caller_graph.memory_accesses.end());
    const auto handler_guard = caller_graph.operation_guards.find(handler_read->operation);
    ASSERT_NE(handler_guard, caller_graph.operation_guards.end());
    EXPECT_TRUE(handler_guard->second.expression.starts_with("unknown"));
    EXPECT_FALSE(handler_guard->second.complete)
        << "Only the exceptional handler inherits the unresolved unwind predicate.";

    const auto model_result = semantic_service->build(*global_dfg, "exception-noreturn-routes-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 8 && field.guard == "unreachable" &&
               field.strength == SemanticEvidenceStrength::unknown;
    })) << "A syntactically present read after the no-return call remains non-certifying dead-code evidence.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x10 && field.guard.starts_with("unknown") &&
               field.strength == SemanticEvidenceStrength::unknown;
    })) << "The explicit exception handler is reachable, but its throw predicate remains unknown.";
    EXPECT_FALSE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && (field.byte_offset == 8 || field.byte_offset == 0x10) &&
               field.strength == SemanticEvidenceStrength::must;
    }));

    const auto returning_graph = global_dfg->get_local_graph(returning.function.key);
    const auto noreturn_graph = global_dfg->get_local_graph(noreturn.function.key);
    ASSERT_TRUE(returning_graph) << returning_graph.error().message;
    ASSERT_TRUE(noreturn_graph) << noreturn_graph.error().message;
    const std::vector<SemanticReportFunction> report_functions{
        {caller, *caller_graph_result,
         "struct GuardedRecord { unsigned int normal_value; unsigned int exceptional_value; };\n"
         "extern void may_throw(GuardedRecord *p);\n"
         "[[noreturn]] extern void stop_without_return(GuardedRecord *p);\n"
         "void caller(GuardedRecord *p) {\n"
         "    try { may_throw(p); stop_without_return(p); read(p->normal_value); }\n"
         "    catch (...) { read(p->exceptional_value); }\n"
         "}"},
        {returning, *returning_graph, "void may_throw(GuardedRecord *p) { return; }"},
        {noreturn, *noreturn_graph, "[[noreturn]] void stop_without_return(GuardedRecord *p) { for (;;) {} }"}};
    verify_semantic_reports(
        *global_dfg, "ExceptionalAndNoReturnTransfersKeepPathsSeparate",
        "A returning call has both its normal continuation and a provider-supplied exceptional handler edge. The normal "
        "continuation then calls a function whose installed snapshot declares no_return, although decoded machine "
        "flow permits fallthrough; the service derives a terminal no-return edge and the later memory code is "
        "unreachable. The exception route remains possible but its throw condition and type are unknown.",
        report_functions, model,
        {"The throwing call has distinct normal and exceptional CFG edges.",
         "The terminal call has no normal edge to the following read.",
         "The post-noreturn +0x08 read is marked unreachable and cannot become MUST field evidence.",
         "The handler +0x10 read remains visible with an unknown exception predicate."},
        {"The exception route is explicitly typed as exceptional while its runtime condition remains unresolved."},
        {"An exceptional edge is presented as ordinary normal fallthrough.",
         "Instructions after the terminal call are certified as reachable or MUST evidence."});
}

/// Verifies unsupported terminal control flow stays open and cannot make later decoded bytes falsely unreachable.
/// A field read before the transfer keeps its local must context, while a later decoded block stays uncertain because
/// the unresolved transfer may target it.
TEST(ClassRecoveryControlTransferIntegration, UnsupportedTerminalTransferRemainsAnOpenFrontier) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x936300U;
    const std::string function_name{"unsupported_terminal_transfer"};
    const auto rcx = storage("register", 0x08U, 8U);
    const auto early_address = storage("unique", entry + 0x100U, 8U);
    const auto early_value = storage("unique", entry + 0x108U, 4U);
    const auto later_address = storage("unique", entry + 0x110U, 8U);
    const auto later_value = storage("unique", entry + 0x118U, 4U);

    FlowInfo opaque_terminal_flow;
    opaque_terminal_flow.kind = FlowKind::none;
    opaque_terminal_flow.has_fallthrough = false;
    opaque_terminal_flow.terminal = true;
    auto input = function_input(
        function_name, "ram", entry,
        {instruction(function_name, Address{AddressSpaceId{"ram"}, entry}, {
             operation(PcodeOpcode::int_add, early_address, {rcx, storage("const", 0x08U, 8U)}),
             operation(PcodeOpcode::load, early_value,
                       {storage("const", 1U, 8U), early_address}, memory_space("ram"))}),
         one_operation_instruction(function_name, "ram", entry + 1U,
                                   operation(PcodeOpcode::call_other, std::nullopt,
                                             {storage("const", 0xfeedU, 8U)}), opaque_terminal_flow),
         instruction(function_name, Address{AddressSpaceId{"ram"}, entry + 2U}, {
             operation(PcodeOpcode::int_add, later_address, {rcx, storage("const", 0x10U, 8U)}),
             operation(PcodeOpcode::load, later_value,
                       {storage("const", 1U, 8U), later_address}, memory_space("ram"))}),
         one_operation_instruction(function_name, "ram", entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow())});
    const auto profile = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile) << profile.error().message;
    ASSERT_TRUE(profile->has_value());
    input.calling_convention_profile = **profile;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto built = global_dfg->build_function(input);
    ASSERT_TRUE(built) << built.error().message;
    const auto graph = *built;
    EXPECT_TRUE(graph->cfg_incomplete)
        << "A terminal operation without a supported destination must leave an explicit unresolved CFG exit.";
    EXPECT_TRUE(graph->has_unmodeled_control_flow);

    const auto terminal_operation = std::ranges::find_if(graph->operations, [&](const GlobalDfgOperation& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::call_other &&
               candidate.instruction_address == Address{AddressSpaceId{"ram"}, entry + 1U};
    });
    ASSERT_NE(terminal_operation, graph->operations.end());
    const auto terminal_block = std::ranges::find_if(graph->blocks, [&](const GlobalDfgBlock& block) {
        return std::ranges::find(block.instructions, Address{AddressSpaceId{"ram"}, entry + 1U}) !=
               block.instructions.end();
    });
    ASSERT_NE(terminal_block, graph->blocks.end());
    const auto unsupported_edge = std::ranges::find_if(graph->cfg_edges, [&](const GlobalDfgCfgEdge& edge) {
        return edge.source == terminal_block->id && !edge.destination &&
               edge.predicate == GlobalDfgEdgePredicate::unknown &&
               edge.guard_expression == "unknown_terminal_transfer";
    });
    ASSERT_NE(unsupported_edge, graph->cfg_edges.end());

    // Select each read by its normalized object displacement so the assertions do not depend on access ordering.
    const auto access_at = [&](std::int64_t offset) {
        return std::ranges::find_if(graph->memory_accesses, [&](const GlobalDfgMemoryAccess& access) {
            return !access.is_write && access.normalized_offset == std::optional<std::int64_t>{offset};
        });
    };
    const auto early_read = access_at(0x08);
    const auto later_read = access_at(0x10);
    ASSERT_NE(early_read, graph->memory_accesses.end());
    ASSERT_NE(later_read, graph->memory_accesses.end());
    const auto early_guard = graph->operation_guards.find(early_read->operation);
    const auto later_guard = graph->operation_guards.find(later_read->operation);
    ASSERT_NE(early_guard, graph->operation_guards.end());
    ASSERT_NE(later_guard, graph->operation_guards.end());
    EXPECT_EQ(early_guard->second.expression, "true")
        << "An unsupported exit discovered later cannot leave a stale unwind guard on an earlier access.";
    EXPECT_EQ(later_guard->second.expression, "unknown(cfg_path)")
        << "A disconnected decoded block is possible under an unresolved terminal transfer, not proven unreachable.";

    const auto model_result = semantic_service->build(*global_dfg, "s3-8-unsupported-terminal-transfer-frontier");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto early_field = std::ranges::find_if(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x08;
    });
    const auto later_field = std::ranges::find_if(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x10;
    });
    ASSERT_NE(early_field, model.fields.end());
    ASSERT_NE(later_field, model.fields.end());
    EXPECT_EQ(early_field->guard, "true");
    EXPECT_EQ(early_field->strength, SemanticEvidenceStrength::must)
        << "The known read before an unsupported terminal operation remains valid machine evidence.";
    EXPECT_TRUE(later_field->guard.starts_with("unknown"));
    EXPECT_EQ(later_field->strength, SemanticEvidenceStrength::unknown)
        << "The read after the unsupported operation cannot be certified as reachable or dead.";
    EXPECT_FALSE(model.complete);

    const auto cfg_span = std::ranges::find_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.build_cfg" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "recode.global_dfg.unsupported_terminal_transfer_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) == 1;
               });
    });
    ASSERT_NE(cfg_span, spans.spans().end());
    EXPECT_EQ(cfg_span->outcome, "partial");

    const std::vector<SemanticReportFunction> report_functions{{
        input, graph,
        "struct Record { unsigned int before_transfer; unsigned int after_transfer; };\n"
        "void inspect_before_opaque_terminal(Record *p) {\n"
        "    read(p->before_transfer);\n"
        "    opaque_terminal_transfer();\n"
        "    read(p->after_transfer); // Target reachability is intentionally unresolved.\n"
        "}"}};
    std::vector<GlobalDfgSliceOrigin> traversal_origins;
    for (const auto* access : {&*early_read, &*later_read}) {
        ASSERT_TRUE(access->content_value);
        traversal_origins.push_back(GlobalDfgSliceOrigin{
            input.function.key, *access->content_value, false, graph->graph_version});
    }
    verify_semantic_reports(
        *global_dfg, "S3_8UnsupportedTerminalTransferRemainsAnOpenFrontier",
        "A precise +0x08 field read executes before an opaque terminal transfer. The provider identifies neither its "
        "destination nor whether it is an unwind, trap, or architecture-specific transfer. The later decoded +0x10 "
        "read therefore remains an open route: it is not falsely labeled unreachable, and its uncertainty does not "
        "flow backward to the already established read.",
        report_functions, model,
        {"The earlier +0x08 read keeps its exact true context and MUST field evidence.",
         "The terminal opaque transfer creates one explicit unresolved CFG edge and an incomplete-graph frontier."},
        {"The later +0x10 read remains visible under an unknown CFG path and is not certified as reachable or dead."},
        {"The opaque terminal operation is silently treated as an ordinary function exit.",
         "The later read is reported as definitely unreachable despite the unresolved transfer destination.",
         "An unknown unwind guard from the later frontier contaminates the earlier +0x08 read."},
        {}, std::move(traversal_origins),
        {"The CFG diagram keeps the unknown terminal edge separate from all normal edges.",
         "Backward and forward data traversal retain the early and later LOADs with the latter's incomplete-path context."},
        std::numeric_limits<std::size_t>::max(), {}, true);
}

/// Verifies a fresh semantic generation retracts support from a replaced body without mutating the old generation.
/// This covers fixture-plan M11: changing one LOAD offset must remove its unique stale field while preserving the
/// prior immutable model and publishing the replacement observation with the new source-body identity.
TEST(ClassRecoveryMutationTest, ReplacingBodyRetractsOldFieldEvidence) {
    constexpr std::uint64_t entry = 0x927000U;
    auto original_input = replaceable_field_reader(entry, 0x08U, entry + 0x100U);
    const auto profile = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile) << profile.error().message;
    ASSERT_TRUE(profile->has_value());
    original_input.calling_convention_profile = **profile;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto original_graph = global_dfg->build_function(original_input);
    ASSERT_TRUE(original_graph) << original_graph.error().message;
    const auto original_model = semantic_service->build(*global_dfg, "body-replacement-v1");
    ASSERT_TRUE(original_model) << original_model.error().message;
    ASSERT_TRUE(std::ranges::any_of((*original_model)->fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x08 && field.access_width_bytes == 4U;
    })) << "The first installed body must contribute its original +0x08 read.";

    auto replacement_input = replaceable_field_reader(entry, 0x10U, entry + 0x200U);
    replacement_input.calling_convention_profile = **profile;
    const auto replacement_graph = global_dfg->build_function(replacement_input);
    ASSERT_TRUE(replacement_graph) << replacement_graph.error().message;
    EXPECT_NE((*replacement_graph)->graph_version, (*original_graph)->graph_version);
    const auto stale_graph = global_dfg->get_local_graph(original_input.function.key,
                                                         (*original_graph)->graph_version);
    EXPECT_FALSE(stale_graph) << "A graph revision handle must not silently resolve to the replacement body.";

    const auto replacement_model = semantic_service->build(*global_dfg, "body-replacement-v1");
    ASSERT_TRUE(replacement_model) << replacement_model.error().message;
    EXPECT_NE((*replacement_model)->model_id, (*original_model)->model_id)
        << "The stable function identity is retained, but its changed Low P-code content changes the model identity.";
    EXPECT_TRUE(std::ranges::any_of((*replacement_model)->fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x10 && field.access_width_bytes == 4U;
    })) << "The replacement model must expose the new +0x10 read.";
    EXPECT_FALSE(std::ranges::any_of((*replacement_model)->fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x08 && field.access_width_bytes == 4U;
    })) << "No remaining source operation supports the old +0x08 field.";
    EXPECT_TRUE(std::ranges::any_of((*original_model)->fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x08 && field.access_width_bytes == 4U;
    })) << "An already published model is immutable and remains explainable after source replacement.";

    // Rebuild the final source snapshot in an independent service so accidental revision history cannot influence
    // the published canonical content or leave a mutation-only residue in the resulting model.
    auto fresh_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto fresh_semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto fresh_graph = fresh_global_dfg->build_function(replacement_input);
    ASSERT_TRUE(fresh_graph) << fresh_graph.error().message;
    const auto fresh_model = fresh_semantic_service->build(*fresh_global_dfg, "body-replacement-v1");
    ASSERT_TRUE(fresh_model) << fresh_model.error().message;
    EXPECT_EQ((*replacement_model)->model_id, (*fresh_model)->model_id)
        << "Replaying the final Low P-code snapshot from an empty service must match the mutation result.";

    const std::vector<SemanticReportFunction> report_functions{{
        replacement_input, *replacement_graph,
        "struct FxMutableRecord { unsigned long long prefix; unsigned int replacement_value; };\n"
        "unsigned int read_replacement_field(FxMutableRecord *p) { return p->replacement_value; }"}};
    verify_semantic_reports(
        *global_dfg, "BodyReplacementRetractsOldFieldEvidence",
        "The same function identity first read offset +0x08, then its Low P-code body was replaced by a read at +0x10. "
        "The current semantic generation retains only the replacement evidence; the old immutable generation remains "
        "available to clients holding it.",
        report_functions, **replacement_model,
        {"The active body has one four-byte field read at +0x10.",
         "The graph revision and semantic model identity change after body replacement."},
        {"The old model remains available to readers that retained its immutable generation."},
        {"The current model contains stale +0x08 support from the replaced body.",
         "The same function address implies the same graph-content identity."});
}

/// Verifies removing one machine support retracts only that support while an independent read keeps its field alive.
/// This covers fixture-plan M12: a repeated +0x20 read is reduced to one surviving access while +0x38 is introduced.
TEST(ClassRecoveryMutationTest, RemovingOneFieldSupportRetainsOtherObservation) {
    constexpr std::uint64_t entry = 0x928000U;
    auto original_input = two_field_support_reader(entry, {0x20U, 0x20U}, entry + 0x100U);
    const auto profile = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile) << profile.error().message;
    ASSERT_TRUE(profile->has_value());
    original_input.calling_convention_profile = **profile;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto original_graph = global_dfg->build_function(original_input);
    ASSERT_TRUE(original_graph) << original_graph.error().message;
    const auto original_model = semantic_service->build(*global_dfg, "independent-field-support-v1");
    ASSERT_TRUE(original_model) << original_model.error().message;
    /// Counts distinct access observations that support one exact byte offset and physical width.
    /// @param model Immutable semantic generation whose rows are counted.
    /// @param offset Owner-relative byte offset selected by this mutation assertion.
    /// @return Number of read rows with the requested exact width and offset.
    const auto count_field_reads = [](const ProgramSemanticModel& model, std::int64_t offset) {
        return std::ranges::count_if(model.fields, [offset](const SemanticFieldObservation& field) {
            return !field.is_write && field.byte_offset == offset && field.access_width_bytes == 4U;
        });
    };
    EXPECT_EQ(count_field_reads(**original_model, 0x20), 2U)
        << "The baseline contains two distinct LOAD operations supporting the same field range.";

    auto replacement_input = two_field_support_reader(entry, {0x20U, 0x38U}, entry + 0x200U);
    replacement_input.calling_convention_profile = **profile;
    const auto replacement_graph = global_dfg->build_function(replacement_input);
    ASSERT_TRUE(replacement_graph) << replacement_graph.error().message;
    EXPECT_NE((*replacement_graph)->graph_version, (*original_graph)->graph_version);
    const auto replacement_model = semantic_service->build(*global_dfg, "independent-field-support-v1");
    ASSERT_TRUE(replacement_model) << replacement_model.error().message;

    EXPECT_EQ(count_field_reads(**replacement_model, 0x20), 1U)
        << "Removing one supporting operation must not retract the surviving +0x20 LOAD.";
    EXPECT_EQ(count_field_reads(**replacement_model, 0x38), 1U)
        << "The replacement body contributes its new independent +0x38 LOAD.";
    const auto retained_field = std::ranges::find_if((*replacement_model)->fields,
        [](const SemanticFieldObservation& field) {
            return !field.is_write && field.byte_offset == 0x20 && field.access_width_bytes == 4U;
        });
    const auto added_field = std::ranges::find_if((*replacement_model)->fields,
        [](const SemanticFieldObservation& field) {
            return !field.is_write && field.byte_offset == 0x38 && field.access_width_bytes == 4U;
        });
    ASSERT_NE(retained_field, (*replacement_model)->fields.end());
    ASSERT_NE(added_field, (*replacement_model)->fields.end());
    EXPECT_EQ(retained_field->owner_group, added_field->owner_group)
        << "Both observations originate from the same receiver even though their field offsets differ.";
    EXPECT_EQ(retained_field->strength, SemanticEvidenceStrength::must)
        << "The surviving support remains a concrete observation after its sibling is removed.";
    EXPECT_EQ(count_field_reads(**original_model, 0x20), 2U)
        << "The previously published model retains both supports from its own immutable generation.";
    EXPECT_EQ((*replacement_model)->object_groups.size(), (*original_model)->object_groups.size())
        << "The same receiver interpretation remains available across the body revision.";

    // A cold reconstruction must derive the same retained support set without relying on stale cached rows.
    auto fresh_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto fresh_semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto fresh_graph = fresh_global_dfg->build_function(replacement_input);
    ASSERT_TRUE(fresh_graph) << fresh_graph.error().message;
    const auto fresh_model = fresh_semantic_service->build(*fresh_global_dfg, "independent-field-support-v1");
    ASSERT_TRUE(fresh_model) << fresh_model.error().message;
    EXPECT_EQ((*replacement_model)->model_id, (*fresh_model)->model_id);

    const std::vector<SemanticReportFunction> report_functions{{
        replacement_input, *replacement_graph,
        "struct FxSupportRecord { unsigned char prefix[0x20]; unsigned int shared; "
        "unsigned char gap[0x14]; unsigned int added; };\n"
        "unsigned int read_support_fields(FxSupportRecord *p) { return p->shared + p->added; }"}};
    verify_semantic_reports(
        *global_dfg, "RemovingOneFieldSupportRetainsOtherObservation",
        "The original body had two independent four-byte reads at +0x20. Its replacement retains one of those "
        "machine observations and adds a read at +0x38; the old generation remains immutable.",
        report_functions, **replacement_model,
        {"One active +0x20 read remains after its sibling support is removed.",
         "One new four-byte read at +0x38 is grounded in the replacement body.",
         "A cold rebuild of the final snapshot has the same canonical model identity."},
        {"The removed second +0x20 observation remains available only through the prior immutable model."},
        {"The surviving +0x20 observation disappears when one independent LOAD is removed.",
         "The final model retains both old +0x20 support rows.",
         "The replacement creates duplicate evidence without a corresponding Low P-code LOAD."});
}

/// Verifies removing the final external caller retracts its support edge without damaging the recursive SCC.
/// The retained A-to-B-to-C-to-A transfers are independently machine-grounded, while the deleted seed-to-A edge
/// must disappear from the new generation and agree with a cold rebuild rather than survive as cyclic residue.
TEST(ClassRecoveryMutationTest, RemovingFinalExternalSupportRetractsOnlyItsRecursiveSccEvidence) {
    constexpr std::uint64_t support_entry = 0x928000U;
    constexpr std::uint64_t member_a_entry = 0x928100U;
    constexpr std::uint64_t member_b_entry = 0x928200U;
    constexpr std::uint64_t member_c_entry = 0x928300U;
    constexpr std::uint64_t object_address = 0xA12000U;
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());

    std::vector<GlobalDfgFunctionInput> inputs{
        recursive_external_support(support_entry, member_a_entry, object_address),
        recursive_support_member("recursive_member_A", member_a_entry, member_b_entry, 0x20U),
        recursive_support_member("recursive_member_B", member_b_entry, member_c_entry, 0x28U),
        recursive_support_member("recursive_member_C", member_c_entry, member_a_entry, 0x30U),
    };
    for (auto& input : inputs)
        input.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    std::map<std::uint64_t, std::shared_ptr<const GlobalDfgLocalGraph>> graphs;
    for (const auto& input : inputs) {
        const auto graph = global_dfg->build_function(input);
        ASSERT_TRUE(graph) << graph.error().message;
        graphs.emplace(input.function.key.entry.offset, *graph);
    }

    const auto initial_result = semantic_service->build(*global_dfg, "recursive-external-support-v1");
    ASSERT_TRUE(initial_result) << initial_result.error().message;
    const auto& initial = **initial_result;
    const auto support_graph = graphs.at(support_entry);
    const auto support_copy = std::ranges::find_if(support_graph->operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::copy && candidate.output.has_value();
    });
    ASSERT_NE(support_copy, support_graph->operations.end());
    const auto support_value = std::ranges::find_if(support_graph->values, [&](const GlobalDfgValue& candidate) {
        return candidate.id == *support_copy->output;
    });
    ASSERT_NE(support_value, support_graph->values.end());

    const auto occurrence_for = [](const ProgramSemanticModel& model, const FunctionKey& function,
                                   GlobalDfgId value_id) -> std::optional<std::uint32_t> {
        const auto manifest = std::ranges::find(model.functions, function, &SemanticFunctionManifest::function);
        if (manifest == model.functions.end())
            return std::nullopt;
        const auto function_index = static_cast<std::uint32_t>(manifest - model.functions.begin());
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& candidate) {
            return candidate.function_index == function_index && candidate.kind == SemanticNodeKind::value &&
                   candidate.local_id == value_id;
        });
        if (occurrence == model.occurrences.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(occurrence - model.occurrences.begin());
    };
    const auto member_a_graph = graphs.at(member_a_entry);
    const auto member_a_entry_value = std::ranges::find_if(member_a_graph->values, [](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::local_entry &&
               value.storage == std::optional<StorageLocation>{storage("register", 0x08U, 8U)};
    });
    ASSERT_NE(member_a_entry_value, member_a_graph->values.end());
    const auto support_occurrence = occurrence_for(initial, inputs.front().function.key, support_value->id);
    const auto member_a_occurrence = occurrence_for(initial, inputs[1].function.key, member_a_entry_value->id);
    ASSERT_TRUE(support_occurrence);
    ASSERT_TRUE(member_a_occurrence);
    const auto seed_edge = std::ranges::find_if(initial.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.source_occurrence == *support_occurrence &&
               relation.destination_occurrence == *member_a_occurrence;
    });
    ASSERT_NE(seed_edge, initial.relations.end())
        << "The installed external seed must be the exact source support entering member A.";

    const auto component_call_edges = [&](const ProgramSemanticModel& model) {
        return std::ranges::count_if(model.relations, [&](const SemanticRelationFact& relation) {
            if (relation.kind != SemanticRelationKind::call_argument ||
                relation.source_occurrence >= model.occurrences.size() ||
                relation.destination_occurrence >= model.occurrences.size())
                return false;
            const auto source_index = model.occurrences[relation.source_occurrence].function_index;
            const auto destination_index = model.occurrences[relation.destination_occurrence].function_index;
            if (source_index >= model.functions.size() || destination_index >= model.functions.size())
                return false;
            const auto& source_function = model.functions[source_index].function;
            const auto& destination_function = model.functions[destination_index].function;
            return source_function != inputs.front().function.key &&
                   destination_function != inputs.front().function.key;
        });
    };
    EXPECT_GE(component_call_edges(initial), 3U)
        << "Every recursive member transfer has independent Low P-code call evidence.";

    const std::vector<SemanticReportFunction> initial_report_functions{
        {inputs[0], graphs.at(support_entry),
         "void seed_component(Token *token) { recursive_member_A(token); }"},
        {inputs[1], member_a_graph,
         "void recursive_member_A(Token *token) { (void)token->field_0x20; recursive_member_B(token); }"},
        {inputs[2], graphs.at(member_b_entry),
         "void recursive_member_B(Token *token) { (void)token->field_0x28; recursive_member_C(token); }"},
        {inputs[3], graphs.at(member_c_entry),
         "void recursive_member_C(Token *token) { (void)token->field_0x30; recursive_member_A(token); }"}};
    verify_semantic_reports(
        *global_dfg, "M13RecursiveExternalSupportPresent",
        "One external function injects a concrete object pointer into an A-to-B-to-C-to-A call component. The report "
        "shows the seed edge separately from the three recursive transfers.",
        initial_report_functions, initial,
        {"The external COPY value reaches member A through a call-argument relation.",
         "The recursive component contains three independently grounded call transfers."},
        {"The field observations remain attached to their function-local receiver evidence."},
        {"The recursive component's cyclic edges alone are treated as proof of the removed external source."});

    const auto removed = global_dfg->remove_function(inputs.front().function.key);
    ASSERT_TRUE(removed) << removed.error().message;
    const auto removed_result = semantic_service->build(*global_dfg, "recursive-external-support-v1");
    ASSERT_TRUE(removed_result) << removed_result.error().message;
    const auto& after_removal = **removed_result;
    EXPECT_EQ(after_removal.functions.size(), 3U);
    EXPECT_FALSE(occurrence_for(after_removal, inputs.front().function.key, support_value->id));
    EXPECT_FALSE(std::ranges::any_of(after_removal.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.destination_occurrence < after_removal.occurrences.size() &&
               after_removal.occurrences[relation.destination_occurrence].function_index <
                   after_removal.functions.size() &&
               after_removal.functions[after_removal.occurrences[relation.destination_occurrence].function_index]
                       .function == inputs[1].function.key &&
               relation.source_occurrence < after_removal.occurrences.size() &&
               after_removal.functions[after_removal.occurrences[relation.source_occurrence].function_index]
                       .function == inputs.front().function.key;
    })) << "No call-input fact may refer to a source occurrence after its owning graph is removed.";
    EXPECT_GE(component_call_edges(after_removal), 3U)
        << "Removing the external support must leave the independently supported recursive component intact.";
    EXPECT_FALSE(std::ranges::any_of(after_removal.relations, [&](const SemanticRelationFact& relation) {
        if (relation.kind != SemanticRelationKind::same_object ||
            relation.strength != SemanticEvidenceStrength::must ||
            relation.source_occurrence >= after_removal.occurrences.size() ||
            relation.destination_occurrence >= after_removal.occurrences.size())
            return false;
        const auto source_function = after_removal.occurrences[relation.source_occurrence].function_index;
        const auto destination_function = after_removal.occurrences[relation.destination_occurrence].function_index;
        return source_function < after_removal.functions.size() &&
               destination_function < after_removal.functions.size() &&
               after_removal.functions[source_function].function != inputs.front().function.key &&
               after_removal.functions[destination_function].function != inputs.front().function.key;
    })) << "A recursive cycle may retain possible transport, but must not certify object identity without an acyclic proof.";
    const auto retained_old_seed = std::ranges::find_if(initial.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.source_occurrence == *support_occurrence &&
               relation.destination_occurrence == *member_a_occurrence;
    });
    ASSERT_NE(retained_old_seed, initial.relations.end())
        << "Publishing a retracted generation must not mutate the previously returned immutable model.";
    EXPECT_GE(component_call_edges(initial), 3U)
        << "The old immutable generation must retain the recursive facts returned before removal.";

    auto fresh_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto fresh_semantic_service = recode::services::class_recovery::make_class_recovery_service();
    for (std::size_t index = 1U; index < inputs.size(); ++index)
        ASSERT_TRUE(fresh_global_dfg->build_function(inputs[index]));
    const auto cold_result = fresh_semantic_service->build(*fresh_global_dfg, "recursive-external-support-v1");
    ASSERT_TRUE(cold_result) << cold_result.error().message;
    EXPECT_EQ(after_removal.model_id, (*cold_result)->model_id)
        << "Deleting the final external support must match a cold build of the closed recursive component.";

    std::vector<SemanticReportFunction> final_report_functions;
    for (std::size_t index = 1U; index < inputs.size(); ++index)
        final_report_functions.push_back({inputs[index], graphs.at(inputs[index].function.key.entry.offset),
                                          initial_report_functions[index].source_oracle});
    verify_semantic_reports(
        *global_dfg, "M13RecursiveExternalSupportRemoved",
        "The only external entry was removed. The new generation retracts its value and call-argument support while "
        "retaining only the direct machine-supported A-to-B-to-C-to-A component.",
        final_report_functions, after_removal,
        {"The removed source function and its occurrence are absent from the current model.",
         "The recursive members and their local field observations remain available.",
         "Recursive call transport stays may-level and does not certify same-object identity by cycle closure.",
         "The result has the same canonical identity as an independent cold reconstruction."},
        {"The closed recursive cycle remains a supported call component without the deleted external caller."},
        {"The removed external source still appears as a current function or call-input relation.",
         "The recursive cycle alone is promoted to a must same-object proof.",
         "The recursive transfer edges are deleted along with the external seed."});
}

/// Verifies a pending CALLIND address gains and loses body-backed evidence as its target body changes availability.
/// Fixture-plan M17 requires known target addresses to remain pending before installation and wake without
/// rebuilding an unchanged caller graph when the matching function body appears.
TEST(ClassRecoveryMutationTest, LateIndirectTargetBodyCanBeInstalledAndRemoved) {
    constexpr std::uint64_t caller_entry = 0x929000U;
    constexpr std::uint64_t target_entry = 0x92a000U;
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    auto caller_input = late_body_dispatch_caller(caller_entry, target_entry, **profile_result);
    auto target_input = late_body_field_target(target_entry, **profile_result);

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto caller_graph = global_dfg->build_function(caller_input);
    ASSERT_TRUE(caller_graph) << caller_graph.error().message;
    ASSERT_EQ((*caller_graph)->call_boundaries.size(), 1U);
    EXPECT_EQ((*caller_graph)->call_boundaries.front().kind, GlobalDfgCallKind::indirect);
    const auto original_caller_graph = *caller_graph;

    /// Finds the call-target fact for the fixture caller without depending on manifest row order.
    /// @param model Immutable semantic generation whose target table is searched.
    /// @return Owned target fact for the caller's CALLIND, or an empty pointer if no fact was emitted.
    const auto target_fact_for = [&](const ProgramSemanticModel& model)
        -> std::shared_ptr<const SemanticIndirectCallTargetFact> {
        const auto found = std::ranges::find_if(model.indirect_call_targets, [&](const auto& fact) {
            return fact.call_occurrence < model.occurrences.size() &&
                   model.occurrences[fact.call_occurrence].function_index < model.functions.size() &&
                   model.functions[model.occurrences[fact.call_occurrence].function_index].function ==
                       caller_input.function.key;
        });
        return found == model.indirect_call_targets.end()
            ? std::shared_ptr<const SemanticIndirectCallTargetFact>{}
            : std::make_shared<const SemanticIndirectCallTargetFact>(*found);
    };
    /// Checks whether a function manifest owns one concrete four-byte read at the requested object offset.
    /// @param model Immutable semantic model containing the field observations.
    /// @param function Stable owner function whose body must support the observation.
    /// @param offset Signed byte displacement to match from the recovered root view.
    /// @return True only when one machine-backed field observation matches all three coordinates.
    const auto has_field_read = [](const ProgramSemanticModel& model, const recode::core::FunctionKey& function,
                                   std::int64_t offset) {
        return std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
            if (field.is_write || field.byte_offset != offset || field.access_width_bytes != 4U ||
                field.operation_occurrence >= model.occurrences.size())
                return false;
            const auto function_index = model.occurrences[field.operation_occurrence].function_index;
            return function_index < model.functions.size() && model.functions[function_index].function == function;
        });
    };

    const auto pending_model_result = semantic_service->build(*global_dfg, "late-indirect-body-v1");
    ASSERT_TRUE(pending_model_result) << pending_model_result.error().message;
    const auto& pending_model = **pending_model_result;
    EXPECT_EQ(pending_model.functions.size(), 1U)
        << "The absent target body must not appear in the pinned function manifest.";
    const auto pending_target = target_fact_for(pending_model);
    ASSERT_NE(pending_target, nullptr);
    EXPECT_TRUE(std::ranges::any_of(pending_target->candidate_entries, [&](const Address& address) {
        return address.space == target_input.function.key.entry.space && address.offset == target_entry;
    })) << "The known function address remains pending when no target body is installed.";
    EXPECT_TRUE(pending_target->candidate_function_indexes.empty());
    EXPECT_FALSE(has_field_read(pending_model, target_input.function.key, 0x20));
    verify_semantic_reports(
        *global_dfg, "LateIndirectTargetBodyBeforeInstall",
        "The CALLIND expression names a code address for which this program view has no installed function body.",
        {{caller_input, original_caller_graph,
          "void dispatch_if_available(Object *object) { call_indirect(0x92a000, object); }"}},
        pending_model,
        {"The exact pending code address 0x92a000 remains attached to the caller's CALLIND."},
        {"The target can acquire body-backed effects if its Low-P-code graph is installed later."},
        {"A missing function body contributes invented local field observations."});

    const auto target_graph = global_dfg->build_function(target_input);
    ASSERT_TRUE(target_graph) << target_graph.error().message;
    const auto installed_model_result = semantic_service->build(*global_dfg, "late-indirect-body-v1");
    ASSERT_TRUE(installed_model_result) << installed_model_result.error().message;
    const auto& installed_model = **installed_model_result;
    EXPECT_EQ(installed_model.functions.size(), 2U)
        << "Installing the target adds its source graph to the next model generation.";
    const auto installed_target = target_fact_for(installed_model);
    ASSERT_NE(installed_target, nullptr);
    EXPECT_TRUE(std::ranges::any_of(installed_target->candidate_function_indexes, [&](std::uint32_t index) {
        return index < installed_model.functions.size() &&
               installed_model.functions[index].function == target_input.function.key;
    })) << "The newly installed body must resolve the already-known code address.";
    EXPECT_TRUE(has_field_read(installed_model, target_input.function.key, 0x20));
    EXPECT_GT(installed_model.statistics.call_input_queries, 0U);
    const auto caller_after_install = global_dfg->get_local_graph(caller_input.function.key);
    ASSERT_TRUE(caller_after_install) << caller_after_install.error().message;
    EXPECT_EQ(caller_after_install->get(), original_caller_graph.get())
        << "Target arrival must not rebuild the unchanged CALLIND caller graph.";
    verify_semantic_reports(
        *global_dfg, "LateIndirectTargetBodyAfterInstall",
        "The function body matching the pending CALLIND address is now installed. The analysis session resolves its "
        "field use without replacing the caller's local graph.",
        {{caller_input, original_caller_graph,
          "void dispatch_if_available(Object *object) { call_indirect(0x92a000, object); }"},
         {target_input, *target_graph,
          "unsigned int late_method(Object *object) { return object->field_0x20; }"}},
        installed_model,
        {"The CALLIND target resolves to the newly installed function body.",
         "The target's four-byte read at +0x20 is grounded in its Low P-code."},
        {"The same caller graph revision remains installed across target-body arrival."},
        {"The new target requires replacement of the unchanged caller graph."});

    const auto removed = global_dfg->remove_function(target_input.function.key);
    ASSERT_TRUE(removed) << removed.error().message;
    const auto removed_model_result = semantic_service->build(*global_dfg, "late-indirect-body-v1");
    ASSERT_TRUE(removed_model_result) << removed_model_result.error().message;
    const auto& removed_model = **removed_model_result;
    EXPECT_EQ(removed_model.functions.size(), 1U)
        << "Removing the target retracts its body from the current source manifest.";
    const auto removed_target = target_fact_for(removed_model);
    ASSERT_NE(removed_target, nullptr);
    EXPECT_TRUE(std::ranges::any_of(removed_target->candidate_entries, [&](const Address& address) {
        return address.space == target_input.function.key.entry.space && address.offset == target_entry;
    }));
    EXPECT_TRUE(removed_target->candidate_function_indexes.empty());
    EXPECT_TRUE(removed_target->residual_unknown)
        << "A known but bodyless code address has unresolved machine effects.";
    EXPECT_FALSE(has_field_read(removed_model, target_input.function.key, 0x20));
    EXPECT_TRUE(has_field_read(installed_model, target_input.function.key, 0x20))
        << "A previously published immutable model retains the body-backed field observation.";
    const auto caller_after_removal = global_dfg->get_local_graph(caller_input.function.key);
    ASSERT_TRUE(caller_after_removal) << caller_after_removal.error().message;
    EXPECT_EQ(caller_after_removal->get(), original_caller_graph.get());

    // A clean reconstruction rejects any hidden dependency on the add/remove mutation history.
    auto fresh_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto fresh_semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto fresh_caller_graph = fresh_global_dfg->build_function(caller_input);
    ASSERT_TRUE(fresh_caller_graph) << fresh_caller_graph.error().message;
    const auto fresh_removed_model = fresh_semantic_service->build(*fresh_global_dfg, "late-indirect-body-v1");
    ASSERT_TRUE(fresh_removed_model) << fresh_removed_model.error().message;
    EXPECT_EQ(removed_model.model_id, (*fresh_removed_model)->model_id);
    verify_semantic_reports(
        *global_dfg, "LateIndirectTargetBodyAfterRemoval",
        "The target body was removed while the caller still names its entry. That address remains pending, its "
        "body-specific field evidence is retracted, and the previous model remains immutable.",
        {{caller_input, original_caller_graph,
          "void dispatch_if_available(Object *object) { call_indirect(0x92a000, object); }"}},
        removed_model,
        {"The pending target entry remains known but has no installed function body.",
         "The removed body's +0x20 observation is absent from the current model.",
         "A cold rebuild matches the post-removal model identity."},
        {"Readers holding the earlier immutable model can still inspect its field observation."},
        {"The removed body continues to supply field or call-input facts to the current model.",
         "Removing the target body changes the unchanged caller graph revision."});
}

/// Cancels a staging generation after one of three function graphs was indexed and retains the prior immutable model.
/// The callback's deterministic checkpoint proves cancellation happened mid-build; a post-cancel query and durable
/// encoding must still match the completed generation rather than a partially mutated staging result.
TEST(ClassRecoveryMutationTest, MidBuildCancellationPreservesPreviousGeneration) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t first_entry = 0x92b000U;
    std::vector<GlobalDfgFunctionInput> inputs{
        cancellation_reader("cancel_reader_one", first_entry, 0x08U),
        cancellation_reader("cancel_reader_two", first_entry + 0x100U, 0x10U),
        cancellation_reader("cancel_reader_three", first_entry + 0x200U, 0x18U),
    };
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    std::vector<SemanticReportFunction> report_functions;
    for (auto& input : inputs) {
        const auto graph = global_dfg->build_function(input);
        ASSERT_TRUE(graph) << graph.error().message;
        report_functions.push_back({input, *graph,
                                    "struct FxCancellationReader { unsigned int values[8]; };\n"
                                    "unsigned int read_one(FxCancellationReader *object);"});
    }

    const auto baseline = semantic_service->build(*global_dfg, "cancel-preserves-generation-v1");
    ASSERT_TRUE(baseline) << baseline.error().message;
    ASSERT_EQ((*baseline)->functions.size(), 3U);
    ASSERT_EQ((*baseline)->fields.size(), 3U);
    const auto baseline_model_id = (*baseline)->model_id;
    const auto baseline_encoding = semantic_service->encode_snapshot(**baseline);
    ASSERT_TRUE(baseline_encoding) << baseline_encoding.error().message;
    const auto baseline_field = (*baseline)->fields.front();
    const auto baseline_field_query = semantic_service->query_fields(
        **baseline, baseline_field.owner_group, baseline_field.operation_occurrence);
    ASSERT_TRUE(baseline_field_query) << baseline_field_query.error().message;
    ASSERT_EQ(baseline_field_query->total_count, 1U);

    // Build checks cancellation once before discovery, once per inventory row, then once before each node scan.
    // Returning true on check six deterministically stops after the first graph's occurrences were indexed.
    std::uint32_t cancellation_checks{};
    bool cancellation_callback_reentered_global_dfg{};
    ClassRecoveryBuildPolicy policy;
    policy.is_cancelled = [&cancellation_checks, &cancellation_callback_reentered_global_dfg, &global_dfg] {
        ++cancellation_checks;
        if (cancellation_checks == 6U) {
            // The callback is caller-owned code; it must run after internal source locks are released so clients can
            // safely inspect progress or cancel through their own coordination service.
            GlobalDfgFunctionInventoryPageRequest request;
            request.limit = 1U;
            cancellation_callback_reentered_global_dfg =
                static_cast<bool>(global_dfg->get_function_inventory_page(request));
        }
        return cancellation_checks == 6U;
    };
    const auto cancelled_build = semantic_service->build(
        *global_dfg, "cancel-preserves-generation-v1", policy);
    ASSERT_FALSE(cancelled_build);
    EXPECT_EQ(cancelled_build.error().code, recode::core::DiagnosticCode::cancelled);
    EXPECT_EQ(cancellation_checks, 6U)
        << "Cancellation must be observed after staged work has begun, before the next graph scan.";
    EXPECT_TRUE(cancellation_callback_reentered_global_dfg)
        << "A cancellation callback can safely re-enter Global DFG inventory queries at the staging boundary.";

    // The build API returns immutable generations rather than maintaining a mutable current-model slot. Keeping and
    // querying this pre-existing generation proves the failed staging result cannot rewrite client-visible facts.
    EXPECT_EQ((*baseline)->model_id, baseline_model_id)
        << "The immutable model identity remains available after an unrelated staging build is cancelled.";
    const auto after_cancel_encoding = semantic_service->encode_snapshot(**baseline);
    ASSERT_TRUE(after_cancel_encoding) << after_cancel_encoding.error().message;
    EXPECT_EQ(*after_cancel_encoding, *baseline_encoding);
    const auto after_cancel_field_query = semantic_service->query_fields(
        **baseline, baseline_field.owner_group, baseline_field.operation_occurrence);
    ASSERT_TRUE(after_cancel_field_query) << after_cancel_field_query.error().message;
    ASSERT_EQ(after_cancel_field_query->total_count, 1U);
    EXPECT_EQ(after_cancel_field_query->rows.front().operation_occurrence,
              baseline_field_query->rows.front().operation_occurrence);
    EXPECT_EQ(after_cancel_field_query->rows.front().byte_offset, baseline_field_query->rows.front().byte_offset);

    const auto build_span = std::ranges::find_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build" && span.outcome == "error";
    });
    ASSERT_NE(build_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(build_span->attributes, [](const telemetry::Field& field) {
        return field.key == "recode.error.stage" &&
               std::get_if<std::string>(&field.value) != nullptr &&
               std::get<std::string>(field.value) == "cancelled_during_node_scan";
    })) << "Telemetry should identify the bounded stage that observed cancellation.";

    verify_semantic_reports(
        *global_dfg, "MidBuildCancellationPreservesPreviousGeneration",
        "A second semantic build was cancelled while indexing the second of three function graphs. The API returned "
        "a typed cancellation and no partial model; clients retaining the complete earlier generation can still "
        "query and serialize exactly the same field evidence.",
        report_functions, **baseline,
        {"The earlier complete generation retains one four-byte LOAD from each of three graph bodies.",
         "Cancellation is reported at the node-scan boundary and returns no model."},
        {"Clients holding the immutable prior generation may continue querying it after the failed build."},
        {"A cancelled staging build mutates the previous model or its durable snapshot."});
}

/// Cancels one unusually large function during its durable-identity scan instead of waiting for the next function.
/// The callback re-enters the Global DFG inventory API to prove it is invoked without a source-service lock held.
TEST(ClassRecoveryMutationTest, LargeFunctionCancellationIsPolledInsideNodeScan) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x92b800U;
    std::vector<std::uint64_t> offsets;
    offsets.reserve(130U);
    // Each offset contributes two operations, so this fixture crosses the 256-record cancellation polling boundary.
    for (std::uint64_t index = 0U; index < 130U; ++index)
        offsets.push_back(index * 4U);

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    const auto graph = global_dfg->build_function(mutation_replay_reader("large_cancel_scan", entry, offsets));
    ASSERT_TRUE(graph) << graph.error().message;
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();

    // Discovery and the function-boundary scan account for three polls; the fourth occurs after 256 node records.
    std::uint32_t cancellation_checks{};
    bool cancellation_callback_reentered_global_dfg{};
    ClassRecoveryBuildPolicy policy;
    policy.is_cancelled = [&] {
        ++cancellation_checks;
        if (cancellation_checks == 4U) {
            GlobalDfgFunctionInventoryPageRequest request;
            request.limit = 1U;
            cancellation_callback_reentered_global_dfg =
                static_cast<bool>(global_dfg->get_function_inventory_page(request));
        }
        return cancellation_checks == 4U;
    };

    const auto cancelled_build = semantic_service->build(*global_dfg, "large-function-cancel-v1", policy);
    ASSERT_FALSE(cancelled_build);
    EXPECT_EQ(cancelled_build.error().code, recode::core::DiagnosticCode::cancelled);
    EXPECT_EQ(cancellation_checks, 4U)
        << "The analyzer should poll cancellation during a large node scan rather than after the whole graph.";
    EXPECT_TRUE(cancellation_callback_reentered_global_dfg)
        << "Caller-owned cancellation may safely query the source inventory while staging a model.";

    const auto build_span = std::ranges::find_if(spans.spans(), [](const telemetry::CapturedSpanRecord& candidate) {
        return candidate.name == "class_recovery.build";
    });
    ASSERT_NE(build_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(build_span->attributes, [](const telemetry::Field& field) {
        return field.key == "recode.error.stage" && std::get_if<std::string>(&field.value) != nullptr &&
               std::get<std::string>(field.value) == "cancelled_during_node_scan";
    })) << "The public build span should identify the exact stage that observed the cancellation.";
}

/// Cancels semantic value-use extraction after one bounded operation batch and retains the earlier immutable model.
/// Its callback re-enters the source inventory so cancellation is proven to run without holding the DFG service lock.
TEST(ClassRecoveryMutationTest, LargeFunctionCancellationIsPolledInsideValueUseScan) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x92ba00U;
    std::vector<std::uint64_t> offsets;
    offsets.reserve(130U);
    for (std::uint64_t index = 0U; index < 130U; ++index)
        offsets.push_back(index * 4U);

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    const auto input = mutation_replay_reader("large_cancel_use_scan", entry, offsets);
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;
    ASSERT_GE((*graph)->operations.size(), 256U)
        << "The machine fixture must cross the value-use operation polling interval.";
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto baseline = semantic_service->build(*global_dfg, "large-function-use-cancel-v1");
    ASSERT_TRUE(baseline) << baseline.error().message;
    const auto baseline_encoding = semantic_service->encode_snapshot(**baseline);
    ASSERT_TRUE(baseline_encoding) << baseline_encoding.error().message;

    constexpr std::uint64_t cancellation_poll_interval = 256U;
    // Each operation identity is now built once and its occurrence row is reused by defining values.
    const auto identity_scan_records = static_cast<std::uint64_t>((*graph)->operations.size()) +
                                      static_cast<std::uint64_t>((*graph)->values.size());
    const auto identity_scan_polls = identity_scan_records / cancellation_poll_interval;
    // The fixed checkpoints precede discovery, follow inventory, begin identity scanning, enter dispatch
    // feedback, and validate before publication. Identity polls are derived from exact scan size; the next poll is
    // use-role batch one.
    const auto cancel_on_check = 6U + identity_scan_polls;
    std::uint64_t cancellation_checks{};
    bool cancellation_callback_reentered_global_dfg{};
    ClassRecoveryBuildPolicy policy;
    policy.is_cancelled = [&] {
        ++cancellation_checks;
        if (cancellation_checks == cancel_on_check) {
            GlobalDfgFunctionInventoryPageRequest request;
            request.limit = 1U;
            cancellation_callback_reentered_global_dfg =
                static_cast<bool>(global_dfg->get_function_inventory_page(request));
        }
        return cancellation_checks == cancel_on_check;
    };

    const auto cancelled_build = semantic_service->build(*global_dfg, "large-function-use-cancel-v1", policy);
    ASSERT_FALSE(cancelled_build);
    EXPECT_EQ(cancelled_build.error().code, recode::core::DiagnosticCode::cancelled);
    EXPECT_EQ(cancellation_checks, cancel_on_check)
        << "Cancellation should be observed at the first 256-operation value-use boundary.";
    EXPECT_TRUE(cancellation_callback_reentered_global_dfg)
        << "Caller-owned cancellation can re-enter a bounded source inventory query.";
    const auto unchanged_encoding = semantic_service->encode_snapshot(**baseline);
    ASSERT_TRUE(unchanged_encoding) << unchanged_encoding.error().message;
    EXPECT_EQ(*unchanged_encoding, *baseline_encoding)
        << "Cancelled role extraction must not mutate a previously returned immutable model.";

    const auto use_span = std::ranges::find_if(spans.spans(), [](const telemetry::CapturedSpanRecord& candidate) {
        return candidate.name == "class_recovery.derive_use_observations" && candidate.outcome == "error";
    });
    std::string recorded_build_stage;
    for (const auto& candidate : spans.spans())
        for (const auto& attribute : candidate.attributes)
            if (candidate.name == "class_recovery.build" && attribute.key == "recode.error.stage")
                if (const auto* value = std::get_if<std::string>(&attribute.value))
                    recorded_build_stage = *value;
    ASSERT_NE(use_span, spans.spans().end())
        << "Cancellation was observed at " << recorded_build_stage << " after callback " << cancel_on_check
        << "; expected the value-use scan's first bounded operation batch.";
    EXPECT_TRUE(std::ranges::any_of(use_span->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.use_observation.operations_scanned" &&
               std::get_if<std::int64_t>(&field.value) != nullptr && std::get<std::int64_t>(field.value) == 256;
    })) << "The stage span should expose the exact bounded operation batch.";
    EXPECT_TRUE(std::ranges::any_of(use_span->attributes, [](const telemetry::Field& field) {
        return field.key == "recode.error.stage" && std::get_if<std::string>(&field.value) != nullptr &&
               std::get<std::string>(field.value) == "cancelled_during_use_observation_scan";
    })) << "The stage span should name the cancellation checkpoint.";
}

/// Cancels the metadata scan inside its first page and preserves the previously published value-only generation.
/// The callback re-enters the paged inventory after the service returned its page, proving no DFG lock is inherited.
TEST(ClassRecoveryMutationTest, InventoryMetadataCancellationIsPolledWithinPage) {
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t first_entry = 0x92d000U;
    const auto base_name = std::string{"inventory_cancel_base"};
    const auto base_input = function_input(
        base_name, "ram", first_entry,
        {one_operation_instruction(base_name, "ram", first_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}),
                                   return_flow())});
    const auto base_graph = global_dfg->build_function(base_input);
    ASSERT_TRUE(base_graph) << base_graph.error().message;
    telemetry::SpanCaptureScope spans;
    const auto baseline = semantic_service->build(*global_dfg, "inventory-metadata-cancel-v1");
    ASSERT_TRUE(baseline) << baseline.error().message;
    const auto baseline_encoding = semantic_service->encode_snapshot(**baseline);
    ASSERT_TRUE(baseline_encoding) << baseline_encoding.error().message;

    constexpr std::size_t additional_function_count = 256U;
    std::vector<GlobalDfgFunctionInput> additional_functions;
    additional_functions.reserve(additional_function_count);
    for (std::size_t index = 0U; index < additional_function_count; ++index) {
        const auto entry = first_entry + 0x1000U + static_cast<std::uint64_t>(index) * 0x10U;
        const auto name = "inventory_cancel_" + std::to_string(index);
        additional_functions.push_back(function_input(
            name, "ram", entry,
            {one_operation_instruction(name, "ram", entry,
                                       operation(PcodeOpcode::return_op, std::nullopt,
                                                 {storage("const", 0U, 8U)}),
                                       return_flow())}));
    }
    const auto installed = global_dfg->build_functions(additional_functions);
    ASSERT_TRUE(installed) << installed.error().message;

    std::uint64_t cancellation_checks{};
    bool cancellation_callback_reentered_global_dfg{};
    ClassRecoveryBuildPolicy policy;
    policy.is_cancelled = [&] {
        ++cancellation_checks;
        if (cancellation_checks == 2U) {
            GlobalDfgFunctionInventoryPageRequest request;
            request.limit = 1U;
            cancellation_callback_reentered_global_dfg =
                static_cast<bool>(global_dfg->get_function_inventory_page(request));
        }
        return cancellation_checks == 2U;
    };

    const auto cancelled_build = semantic_service->build(*global_dfg, "inventory-metadata-cancel-v1", policy);
    ASSERT_FALSE(cancelled_build);
    EXPECT_EQ(cancelled_build.error().code, recode::core::DiagnosticCode::cancelled);
    EXPECT_EQ(cancellation_checks, 2U)
        << "The first callback runs before discovery; the second must fire after metadata row 256.";
    EXPECT_TRUE(cancellation_callback_reentered_global_dfg)
        << "The cancellation callback can issue a bounded inventory query after the page lock is released.";
    const auto unchanged_encoding = semantic_service->encode_snapshot(**baseline);
    ASSERT_TRUE(unchanged_encoding) << unchanged_encoding.error().message;
    EXPECT_EQ(*unchanged_encoding, *baseline_encoding)
        << "Discarding a cancelled metadata prefix must leave the prior immutable generation byte-for-byte stable.";

    const auto inventory_span = std::ranges::find_if(
        spans.spans(), [](const telemetry::CapturedSpanRecord& candidate) {
            return candidate.name == "class_recovery.read_function_inventory" &&
                   candidate.outcome == "error";
        });
    ASSERT_NE(inventory_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(inventory_span->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.inventory.rows_scanned" &&
               std::get_if<std::int64_t>(&field.value) != nullptr && std::get<std::int64_t>(field.value) == 256;
    })) << "The inventory span should report the exact bounded metadata prefix scanned.";
    EXPECT_TRUE(std::ranges::any_of(inventory_span->attributes, [](const telemetry::Field& field) {
        return field.key == "recode.error.stage" && std::get_if<std::string>(&field.value) != nullptr &&
               std::get<std::string>(field.value) == "cancelled_during_function_inventory_scan";
    })) << "The inventory span should identify the cancellation stage.";
}

/// Reloads both source graphs and semantic facts, then proves content anchors survive exact reconstruction only.
/// The snapshot round trip creates new process-local graph revisions; a later body change deliberately reuses the
/// same function address and local ID shape so the old content-qualified reference must stop resolving.
TEST(ClassRecoverySnapshotTest, ReloadingGraphAndSemanticCachesPreservesContentAndRejectsStaleBodies) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t first_entry = 0x92c000U;
    std::vector<GlobalDfgFunctionInput> inputs{
        cancellation_reader("reload_reader_one", first_entry, 0x08U),
        cancellation_reader("reload_reader_two", first_entry + 0x100U, 0x10U),
        cancellation_reader("reload_reader_three", first_entry + 0x200U, 0x18U),
    };
    auto original_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto original_semantic_service = recode::services::class_recovery::make_class_recovery_service();
    for (const auto& input : inputs) {
        const auto graph = original_global_dfg->build_function(input);
        ASSERT_TRUE(graph) << graph.error().message;
    }
    const auto original_model = original_semantic_service->build(
        *original_global_dfg, "graph-and-semantic-cache-reload-v1");
    ASSERT_TRUE(original_model) << original_model.error().message;
    ASSERT_EQ((*original_model)->fields.size(), 3U);

    const auto original_field = std::ranges::find_if((*original_model)->fields, [](const auto& field) {
        return field.byte_offset == 0x08 && field.access_width_bytes == 4U;
    });
    ASSERT_NE(original_field, (*original_model)->fields.end());
    const auto field_anchor = original_field->operation_occurrence;
    const auto stale_after_mutation = stable_node_reference(**original_model, field_anchor);
    ASSERT_TRUE(stale_after_mutation) << stale_after_mutation.error().message;
    const auto encoded_semantic_model = original_semantic_service->encode_snapshot(**original_model);
    ASSERT_TRUE(encoded_semantic_model) << encoded_semantic_model.error().message;
    const auto encoded_global_graphs = original_global_dfg->save_portable_snapshot();
    ASSERT_TRUE(encoded_global_graphs) << encoded_global_graphs.error().message;

    // A fresh service instance rebuilds local IDs from canonical inputs; graph-version counters are process-local.
    auto reloaded_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    ASSERT_TRUE(reloaded_global_dfg->load_portable_snapshot(*encoded_global_graphs));
    auto reloaded_semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto decoded_semantic_model = reloaded_semantic_service->decode_snapshot(*encoded_semantic_model);
    ASSERT_TRUE(decoded_semantic_model) << decoded_semantic_model.error().message;
    const auto reloaded_model = reloaded_semantic_service->build(
        *reloaded_global_dfg, "graph-and-semantic-cache-reload-v1");
    ASSERT_TRUE(reloaded_model) << reloaded_model.error().message;
    EXPECT_EQ((*reloaded_model)->model_id, (*original_model)->model_id)
        << "Rebuilding the same canonical graph and semantic caches must not depend on process-local revision IDs.";
    EXPECT_EQ((*reloaded_model)->fields.size(), (*original_model)->fields.size());
    EXPECT_EQ((*decoded_semantic_model)->model_id, (*original_model)->model_id);

    const auto reloaded_views = reloaded_semantic_service->find_node_views(
        **reloaded_model, *stale_after_mutation);
    ASSERT_TRUE(reloaded_views) << (reloaded_views ? "" : reloaded_views.error().message);
    ASSERT_FALSE(reloaded_views->empty())
        << "Exact content reconstruction must preserve a previously issued stable node reference.";
    const auto reloaded_field = std::ranges::find_if((*reloaded_model)->fields, [](const auto& field) {
        return field.byte_offset == 0x08 && field.access_width_bytes == 4U;
    });
    ASSERT_NE(reloaded_field, (*reloaded_model)->fields.end());
    const auto reloaded_field_query = reloaded_semantic_service->query_fields(
        **reloaded_model, reloaded_field->owner_group, reloaded_field->operation_occurrence);
    ASSERT_TRUE(reloaded_field_query) << reloaded_field_query.error().message;
    ASSERT_EQ(reloaded_field_query->total_count, 1U);
    EXPECT_EQ(reloaded_field_query->rows.front().byte_offset, 0x08);

    std::vector<SemanticReportFunction> report_functions;
    for (const auto& input : inputs) {
        const auto graph = reloaded_global_dfg->get_local_graph(input.function.key);
        ASSERT_TRUE(graph) << graph.error().message;
        report_functions.push_back({input, *graph,
                                    "struct FxReloadRecord { unsigned int first; unsigned int second; };\n"
                                    "unsigned int read_member(FxReloadRecord *object);"});
    }
    verify_semantic_reports(
        *reloaded_global_dfg, "ProjectAndSemanticCacheReloadReusesDurableIdentity",
        "The Global DFG source snapshot and the semantic model were loaded by fresh service instances. The canonical "
        "model identity and stable node lookup match the pre-reload result even though local graph revisions were "
        "allocated again.",
        report_functions, **reloaded_model,
        {"All three content-qualified field observations survive the source and semantic snapshot reload.",
         "The field at +0x08 is queryable through the stable reference issued before reload."},
        {},
        {"A process-local graph revision number is part of the durable semantic model identity."});

    // Replacing only one function retains its function anchor but changes its content digest and dependent handles.
    const auto changed_input = cancellation_reader("reload_reader_one", first_entry, 0x40U);
    const auto changed_graph = reloaded_global_dfg->build_function(changed_input);
    ASSERT_TRUE(changed_graph) << changed_graph.error().message;
    const auto changed_model = reloaded_semantic_service->build(
        *reloaded_global_dfg, "graph-and-semantic-cache-reload-v1");
    ASSERT_TRUE(changed_model) << changed_model.error().message;
    EXPECT_NE((*changed_model)->model_id, (*reloaded_model)->model_id);
    const auto stale_views = reloaded_semantic_service->find_node_views(
        **changed_model, *stale_after_mutation);
    ASSERT_TRUE(stale_views) << (stale_views ? "" : stale_views.error().message);
    EXPECT_TRUE(stale_views->empty())
        << "Recycled graph-local node IDs must not bind to a new body at the same function address.";
    EXPECT_TRUE(std::ranges::any_of((*changed_model)->fields, [](const SemanticFieldObservation& field) {
        return field.byte_offset == 0x40 && field.access_width_bytes == 4U;
    }));
    EXPECT_TRUE(std::ranges::any_of((*reloaded_model)->fields, [](const SemanticFieldObservation& field) {
        return field.byte_offset == 0x08 && field.access_width_bytes == 4U;
    })) << "The prior immutable generation remains queryable after the replacement.";

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.service.load_portable_snapshot" && span.outcome == "ok";
    }));
}

/// Replays target installation, a reversible layout proposal, target removal, and reload in two valid orders.
/// The final call graph is identical although one trace installs the caller first and the other installs its target
/// first; the comparison rejects insertion-order-dependent semantic grouping and stale target/user rows.
TEST(ClassRecoveryMutationTest, MutationOrderAndCacheReplayProduceSameFinalContent) {
    constexpr std::uint64_t caller_entry = 0x92d000U;
    constexpr std::uint64_t target_entry = 0x92e000U;
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto caller_input = late_body_dispatch_caller(caller_entry, target_entry, **profile_result);
    const auto target_input = late_body_field_target(target_entry, **profile_result);

    auto global_first = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_first = recode::services::class_recovery::make_class_recovery_service();
    const auto caller_graph_first = global_first->build_function(caller_input);
    ASSERT_TRUE(caller_graph_first) << caller_graph_first.error().message;
    const auto pending_first = semantic_first->build(*global_first, "mutation-order-replay-v1");
    ASSERT_TRUE(pending_first) << pending_first.error().message;
    const auto target_graph_first = global_first->build_function(target_input);
    ASSERT_TRUE(target_graph_first) << target_graph_first.error().message;
    const auto installed_first = semantic_first->build(*global_first, "mutation-order-replay-v1");
    ASSERT_TRUE(installed_first) << installed_first.error().message;
    ASSERT_TRUE(std::ranges::any_of((*installed_first)->fields, [&](const auto& field) {
        return field.byte_offset == 0x20 && field.access_width_bytes == 4U &&
               field.operation_occurrence < (*installed_first)->occurrences.size() &&
               (*installed_first)->functions[
                   (*installed_first)->occurrences[field.operation_occurrence].function_index].function ==
                   target_input.function.key;
    })) << "The body-backed field must appear after installation in the caller-first trace.";
    const auto target_field_first = std::ranges::find_if((*installed_first)->fields, [&](const auto& field) {
        return field.byte_offset == 0x20 && field.access_width_bytes == 4U &&
               field.operation_occurrence < (*installed_first)->occurrences.size() &&
               (*installed_first)->functions[
                   (*installed_first)->occurrences[field.operation_occurrence].function_index].function ==
                   target_input.function.key;
    });
    ASSERT_NE(target_field_first, (*installed_first)->fields.end());
    const auto field_reference_first = stable_node_reference(
        **installed_first, target_field_first->operation_occurrence);
    ASSERT_TRUE(field_reference_first) << field_reference_first.error().message;
    SemanticUserHypothesis layout_first;
    layout_first.id = "mutation-order-temporary-field-layout";
    layout_first.kind = SemanticUserHypothesisKind::field_layout;
    layout_first.subject = *field_reference_first;
    layout_first.field_byte_offset = 0x28;
    const std::array first_hypotheses{layout_first};
    const auto projected_first = semantic_first->apply_user_hypotheses(**installed_first, first_hypotheses);
    ASSERT_TRUE(projected_first) << projected_first.error().message;
    const auto machine_only_first = semantic_first->apply_user_hypotheses(
        **projected_first, std::span<const SemanticUserHypothesis>{});
    ASSERT_TRUE(machine_only_first) << machine_only_first.error().message;
    EXPECT_EQ((*machine_only_first)->model_id, (*installed_first)->model_id)
        << "Removing the whole client input set must restore the exact installed-body model.";

    const auto target_removed_first = global_first->remove_function(target_input.function.key);
    ASSERT_TRUE(target_removed_first) << target_removed_first.error().message;
    const auto final_first = semantic_first->build(*global_first, "mutation-order-replay-v1");
    ASSERT_TRUE(final_first) << final_first.error().message;
    ASSERT_EQ((*final_first)->functions.size(), 1U);
    EXPECT_TRUE(std::ranges::none_of((*final_first)->fields, [&](const auto& field) {
        return field.operation_occurrence < (*final_first)->occurrences.size() &&
               (*final_first)->functions[
                   (*final_first)->occurrences[field.operation_occurrence].function_index].function ==
                   target_input.function.key;
    })) << "Removing the target must retract all field observations supported only by its body.";

    // This second valid order begins with the body available, then adds the caller before the same proposal cycle.
    auto global_second = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_second = recode::services::class_recovery::make_class_recovery_service();
    const auto target_graph_second = global_second->build_function(target_input);
    ASSERT_TRUE(target_graph_second) << target_graph_second.error().message;
    const auto target_only = semantic_second->build(*global_second, "mutation-order-replay-v1");
    ASSERT_TRUE(target_only) << target_only.error().message;
    ASSERT_TRUE(std::ranges::any_of((*target_only)->fields, [](const auto& field) {
        return field.byte_offset == 0x20 && field.access_width_bytes == 4U;
    }));
    const auto caller_graph_second = global_second->build_function(caller_input);
    ASSERT_TRUE(caller_graph_second) << caller_graph_second.error().message;
    const auto installed_second = semantic_second->build(*global_second, "mutation-order-replay-v1");
    ASSERT_TRUE(installed_second) << installed_second.error().message;
    const auto target_field_second = std::ranges::find_if((*installed_second)->fields, [&](const auto& field) {
        return field.byte_offset == 0x20 && field.access_width_bytes == 4U &&
               field.operation_occurrence < (*installed_second)->occurrences.size() &&
               (*installed_second)->functions[
                   (*installed_second)->occurrences[field.operation_occurrence].function_index].function ==
                   target_input.function.key;
    });
    ASSERT_NE(target_field_second, (*installed_second)->fields.end());
    const auto field_reference_second = stable_node_reference(
        **installed_second, target_field_second->operation_occurrence);
    ASSERT_TRUE(field_reference_second) << field_reference_second.error().message;
    auto layout_second = layout_first;
    layout_second.subject = *field_reference_second;
    const std::array second_hypotheses{layout_second};
    const auto projected_second = semantic_second->apply_user_hypotheses(**installed_second, second_hypotheses);
    ASSERT_TRUE(projected_second) << projected_second.error().message;
    const auto machine_only_second = semantic_second->apply_user_hypotheses(
        **projected_second, std::span<const SemanticUserHypothesis>{});
    ASSERT_TRUE(machine_only_second) << machine_only_second.error().message;
    EXPECT_EQ((*machine_only_second)->model_id, (*installed_second)->model_id);

    const auto target_removed_second = global_second->remove_function(target_input.function.key);
    ASSERT_TRUE(target_removed_second) << target_removed_second.error().message;
    const auto source_snapshot = global_second->save_portable_snapshot();
    ASSERT_TRUE(source_snapshot) << source_snapshot.error().message;
    auto reloaded_global = recode::services::global_dfg::make_global_dfg_service();
    ASSERT_TRUE(reloaded_global->load_portable_snapshot(*source_snapshot));
    auto reloaded_semantic = recode::services::class_recovery::make_class_recovery_service();
    const auto final_second = reloaded_semantic->build(*reloaded_global, "mutation-order-replay-v1");
    ASSERT_TRUE(final_second) << final_second.error().message;

    EXPECT_EQ((*final_first)->model_id, (*final_second)->model_id)
        << "Different valid graph-install orders and a final portable reload must produce identical canonical facts.";
    EXPECT_EQ((*final_first)->fields.size(), (*final_second)->fields.size());
    EXPECT_EQ((*final_first)->indirect_call_targets.size(), (*final_second)->indirect_call_targets.size());
    EXPECT_TRUE(std::ranges::all_of((*final_second)->indirect_call_targets, [](const auto& fact) {
        return fact.candidate_function_indexes.empty() && fact.residual_unknown;
    })) << "No removed target-body contribution may survive the final replay.";

    const auto reloaded_caller = reloaded_global->get_local_graph(caller_input.function.key);
    ASSERT_TRUE(reloaded_caller) << reloaded_caller.error().message;
    verify_semantic_reports(
        *reloaded_global, "MutationOrderAndCacheReplayProduceSameFinalContent",
        "Two valid traces installed the same caller and target in different orders, temporarily applied and removed "
        "the same client field-layout hypothesis, removed the target body, and rebuilt from a portable source "
        "snapshot. Their final content-addressed semantic models agree.",
        {{caller_input, *reloaded_caller,
          "void dispatch_if_available(Object *object) { call_indirect(0x92e000, object); }"}},
        **final_second,
        {"The final model contains the unchanged caller and a pending CALLIND address with residual Unknown.",
         "The final canonical model identity is equal across both installation orders and reload."},
        {},
        {"The removed target continues to contribute its +0x20 field or client layout hypothesis.",
         "A target address with no body is reported as an exhaustive resolved call."});
}

/// Verifies independent body replacements converge to one canonical model regardless of update order.
/// Two readers initially support +0x20; one replacement removes only one support and adds +0x38, while the other
/// replacement moves its sole support to +0x38. This checks replay determinism without treating equal layouts as
/// evidence that the functions' runtime objects are identical.
TEST(ClassRecoveryMutationTest, IndependentBodyMutationOrdersRemainCanonical) {
    constexpr std::uint64_t support_entry = 0x92f000U;
    constexpr std::uint64_t unique_entry = 0x92f100U;
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const std::array<std::uint64_t, 2U> support_initial_offsets{0x20U, 0x20U};
    const std::array<std::uint64_t, 2U> support_final_offsets{0x20U, 0x38U};
    const std::array<std::uint64_t, 1U> unique_initial_offsets{0x20U};
    const std::array<std::uint64_t, 1U> unique_final_offsets{0x38U};
    auto support_initial = mutation_replay_reader("support_reader", support_entry, support_initial_offsets);
    auto support_final = mutation_replay_reader("support_reader", support_entry, support_final_offsets);
    auto unique_initial = mutation_replay_reader("unique_reader", unique_entry, unique_initial_offsets);
    auto unique_final = mutation_replay_reader("unique_reader", unique_entry, unique_final_offsets);
    support_initial.calling_convention_profile = **profile_result;
    support_final.calling_convention_profile = **profile_result;
    unique_initial.calling_convention_profile = **profile_result;
    unique_final.calling_convention_profile = **profile_result;

    const auto count_function_reads = [](const ProgramSemanticModel& model,
                                         const recode::core::FunctionKey& function,
                                         std::int64_t byte_offset) {
        return std::ranges::count_if(model.fields, [&](const SemanticFieldObservation& field) {
            if (field.is_write || field.byte_offset != byte_offset || field.access_width_bytes != 4U ||
                field.operation_occurrence >= model.occurrences.size())
                return false;
            const auto function_index = model.occurrences[field.operation_occurrence].function_index;
            return function_index < model.functions.size() && model.functions[function_index].function == function;
        });
    };

    auto first_global = recode::services::global_dfg::make_global_dfg_service();
    auto first_semantic = recode::services::class_recovery::make_class_recovery_service();
    ASSERT_TRUE(first_global->build_function(support_initial));
    ASSERT_TRUE(first_global->build_function(unique_initial));
    const auto first_baseline = first_semantic->build(*first_global, "independent-mutation-order-v1");
    ASSERT_TRUE(first_baseline) << first_baseline.error().message;
    ASSERT_EQ(count_function_reads(**first_baseline, support_initial.function.key, 0x20), 2U);
    ASSERT_EQ(count_function_reads(**first_baseline, unique_initial.function.key, 0x20), 1U);

    ASSERT_TRUE(first_global->build_function(support_final));
    const auto first_after_support = first_semantic->build(*first_global, "independent-mutation-order-v1");
    ASSERT_TRUE(first_after_support) << first_after_support.error().message;
    EXPECT_EQ(count_function_reads(**first_after_support, support_final.function.key, 0x20), 1U);
    EXPECT_EQ(count_function_reads(**first_after_support, unique_final.function.key, 0x20), 1U);
    ASSERT_TRUE(first_global->build_function(unique_final));
    const auto final_first = first_semantic->build(*first_global, "independent-mutation-order-v1");
    ASSERT_TRUE(final_first) << final_first.error().message;

    auto second_global = recode::services::global_dfg::make_global_dfg_service();
    auto second_semantic = recode::services::class_recovery::make_class_recovery_service();
    ASSERT_TRUE(second_global->build_function(unique_initial));
    ASSERT_TRUE(second_global->build_function(support_initial));
    const auto second_baseline = second_semantic->build(*second_global, "independent-mutation-order-v1");
    ASSERT_TRUE(second_baseline) << second_baseline.error().message;
    ASSERT_EQ((*first_baseline)->model_id, (*second_baseline)->model_id);
    ASSERT_TRUE(second_global->build_function(unique_final));
    const auto second_after_unique = second_semantic->build(*second_global, "independent-mutation-order-v1");
    ASSERT_TRUE(second_after_unique) << second_after_unique.error().message;
    EXPECT_EQ(count_function_reads(**second_after_unique, support_final.function.key, 0x20), 2U);
    EXPECT_EQ(count_function_reads(**second_after_unique, unique_final.function.key, 0x38), 1U);
    ASSERT_TRUE(second_global->build_function(support_final));
    const auto final_second = second_semantic->build(*second_global, "independent-mutation-order-v1");
    ASSERT_TRUE(final_second) << final_second.error().message;

    EXPECT_EQ((*final_first)->model_id, (*final_second)->model_id)
        << "The final canonical facts must not depend on which independent body was replaced first.";
    EXPECT_EQ(count_function_reads(**final_first, support_final.function.key, 0x20), 1U);
    EXPECT_EQ(count_function_reads(**final_first, support_final.function.key, 0x38), 1U);
    EXPECT_EQ(count_function_reads(**final_first, unique_final.function.key, 0x20), 0U);
    EXPECT_EQ(count_function_reads(**final_first, unique_final.function.key, 0x38), 1U);
    EXPECT_EQ(count_function_reads(**final_second, support_final.function.key, 0x20), 1U);
    EXPECT_EQ(count_function_reads(**final_second, support_final.function.key, 0x38), 1U);
    EXPECT_EQ(count_function_reads(**final_second, unique_final.function.key, 0x20), 0U);
    EXPECT_EQ(count_function_reads(**final_second, unique_final.function.key, 0x38), 1U);
    EXPECT_EQ(count_function_reads(**first_baseline, support_initial.function.key, 0x20), 2U)
        << "Publishing later generations must not mutate the old baseline snapshot.";

    auto cold_global = recode::services::global_dfg::make_global_dfg_service();
    auto cold_semantic = recode::services::class_recovery::make_class_recovery_service();
    ASSERT_TRUE(cold_global->build_function(support_final));
    ASSERT_TRUE(cold_global->build_function(unique_final));
    const auto cold_final = cold_semantic->build(*cold_global, "independent-mutation-order-v1");
    ASSERT_TRUE(cold_final) << cold_final.error().message;
    EXPECT_EQ((*final_first)->model_id, (*cold_final)->model_id)
        << "The replay identity must match a cold reconstruction of the final machine inputs.";

    const auto support_graph = first_global->get_local_graph(support_final.function.key);
    const auto unique_graph = first_global->get_local_graph(unique_final.function.key);
    ASSERT_TRUE(support_graph) << support_graph.error().message;
    ASSERT_TRUE(unique_graph) << unique_graph.error().message;
    const std::vector<SemanticReportFunction> report_functions{
        {support_final, *support_graph,
         "struct SupportRecord { unsigned char prefix[0x20]; unsigned int retained; "
         "unsigned char gap[0x14]; unsigned int replacement; };\n"
         "void read_support_record(SupportRecord *p) { read32((unsigned long long)p + 0x20); "
         "read32((unsigned long long)p + 0x38); }"},
        {unique_final, *unique_graph,
         "struct UniqueRecord { unsigned char prefix[0x38]; unsigned int replacement; };\n"
         "void read_unique_record(UniqueRecord *p) { read32((unsigned long long)p + 0x38); }"}};
    verify_semantic_reports(
        *first_global, "IndependentBodyMutationOrdersRemainCanonical",
        "Two independent reader bodies are replaced in opposite orders. One replacement retains one of two +0x20 "
        "supports and adds +0x38; the other moves its sole access from +0x20 to +0x38. Both orders and a cold "
        "reconstruction converge to the same immutable semantic facts.",
        report_functions, **final_first,
        {"The support reader retains one +0x20 observation and gains one +0x38 observation.",
         "The unique reader retracts its old +0x20 observation and contributes one +0x38 observation.",
         "Reversing body-replacement order produces the same canonical model id."},
        {"The two functions have compatible machine field layouts."},
        {"The removed +0x20 LOAD remains in the final model.",
         "The mutation order changes the final canonical model identity."});
}

/// Verifies AoS shift scaling, nested grid affine terms, and independently guarded SOA pointer owners.
/// Machine comparisons justify each observed route without turning runtime count checks into fixed array extents.
TEST(ClassRecoveryStress, MultidimensionalGridAndSoaUseIndependentAffinePaths) {
    constexpr std::uint64_t batch_entry = 0x932F00U;
    constexpr std::uint64_t wrapped_entry = 0x932F40U;
    constexpr std::uint64_t strength_entry = 0x932F80U;
    constexpr std::uint64_t grid_entry = 0x933000U;
    constexpr std::uint64_t soa_entry = 0x933100U;
    auto batch_input = particle_batch_reader(batch_entry);
    auto wrapped_input = wrapped_shift_reader(wrapped_entry);
    auto strength_input = strength_reduced_stride_reader(strength_entry);
    auto grid_input = two_dimensional_grid_reader(grid_entry);
    auto soa_input = struct_of_arrays_reader(soa_entry);
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    batch_input.calling_convention_profile = **profile_result;
    wrapped_input.calling_convention_profile = **profile_result;
    strength_input.calling_convention_profile = **profile_result;
    grid_input.calling_convention_profile = **profile_result;
    soa_input.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto batch_graph = global_dfg->build_function(batch_input);
    ASSERT_TRUE(batch_graph) << batch_graph.error().message;
    const auto wrapped_graph = global_dfg->build_function(wrapped_input);
    ASSERT_TRUE(wrapped_graph) << wrapped_graph.error().message;
    const auto strength_graph = global_dfg->build_function(strength_input);
    ASSERT_TRUE(strength_graph) << strength_graph.error().message;
    const auto grid_graph = global_dfg->build_function(grid_input);
    ASSERT_TRUE(grid_graph) << grid_graph.error().message;
    const auto soa_graph = global_dfg->build_function(soa_input);
    ASSERT_TRUE(soa_graph) << soa_graph.error().message;
    FixtureOracleManifest machine_oracle;
    machine_oracle.case_id = "s1-11-aos-grid-and-soa-machine-ranges";
    machine_oracle.abi_profile_id = (**profile_result).id;
    machine_oracle.pointer_width_bits = 64U;
    machine_oracle.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{batch_input.function.key, Address{AddressSpaceId{"ram"}, batch_entry}, 1U},
            4U, false, 0, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{batch_input.function.key,
                                   Address{AddressSpaceId{"ram"}, batch_entry + 4U}, 5U},
            4U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{batch_input.function.key,
                                   Address{AddressSpaceId{"ram"}, batch_entry + 4U}, 7U},
            4U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{batch_input.function.key,
                                   Address{AddressSpaceId{"ram"}, batch_entry + 4U}, 9U},
            4U, true, std::nullopt, std::nullopt, false, PcodeOpcode::store, AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{wrapped_input.function.key,
                                   Address{AddressSpaceId{"ram"}, wrapped_entry}, 5U},
            4U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{strength_input.function.key,
                                   Address{AddressSpaceId{"ram"}, strength_entry}, 1U},
            4U, false, 0, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{strength_input.function.key,
                                   Address{AddressSpaceId{"ram"}, strength_entry + 2U}, 7U},
            4U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{grid_input.function.key, Address{AddressSpaceId{"ram"}, grid_entry + 7U}, 5U},
            4U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{soa_input.function.key, Address{AddressSpaceId{"ram"}, soa_entry}, 1U},
            4U, false, 0, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{soa_input.function.key, Address{AddressSpaceId{"ram"}, soa_entry + 2U}, 2U},
            8U, false, 8, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{soa_input.function.key, Address{AddressSpaceId{"ram"}, soa_entry + 2U}, 4U},
            4U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{soa_input.function.key, Address{AddressSpaceId{"ram"}, soa_entry + 2U}, 6U},
            8U, false, 16, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{soa_input.function.key, Address{AddressSpaceId{"ram"}, soa_entry + 2U}, 8U},
            4U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{soa_input.function.key, Address{AddressSpaceId{"ram"}, soa_entry + 2U}, 10U},
            8U, false, 24, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{soa_input.function.key, Address{AddressSpaceId{"ram"}, soa_entry + 2U}, 12U},
            4U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
    };
    const std::vector<FixtureOracleFunctionGraph> raw_functions{
        {batch_input.function.key, *batch_graph}, {wrapped_input.function.key, *wrapped_graph},
        {strength_input.function.key, *strength_graph},
        {grid_input.function.key, *grid_graph}, {soa_input.function.key, *soa_graph}};
    machine_oracle.frontiers = {FixtureExpectedFrontier{"opaque_address_root", wrapped_input.function.key}};
    ASSERT_TRUE(verify_fixture_machine_manifest(machine_oracle, raw_functions));

    const auto model_result = semantic_service->build(*global_dfg, "s1-11-aos-grid-soa-strength-reduced-v3");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    machine_oracle.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{batch_input.function.key, Address{AddressSpaceId{"ram"}, batch_entry}, 1U},
            0, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{batch_input.function.key,
                                   Address{AddressSpaceId{"ram"}, batch_entry + 4U}, 5U},
            0x18, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{batch_input.function.key,
                                   Address{AddressSpaceId{"ram"}, batch_entry + 4U}, 7U},
            0x1c, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{batch_input.function.key,
                                   Address{AddressSpaceId{"ram"}, batch_entry + 4U}, 9U},
            0x1c, 4U, std::nullopt, true, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{strength_input.function.key,
                                   Address{AddressSpaceId{"ram"}, strength_entry}, 1U},
            0, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{strength_input.function.key,
                                   Address{AddressSpaceId{"ram"}, strength_entry + 2U}, 7U},
            0x18, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{grid_input.function.key,
                                   Address{AddressSpaceId{"ram"}, grid_entry + 7U}, 5U},
            4, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{soa_input.function.key, Address{AddressSpaceId{"ram"}, soa_entry}, 1U},
            0, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{soa_input.function.key, Address{AddressSpaceId{"ram"}, soa_entry + 2U}, 2U},
            8, 8U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{soa_input.function.key, Address{AddressSpaceId{"ram"}, soa_entry + 2U}, 4U},
            0, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{soa_input.function.key, Address{AddressSpaceId{"ram"}, soa_entry + 2U}, 6U},
            16, 8U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{soa_input.function.key, Address{AddressSpaceId{"ram"}, soa_entry + 2U}, 8U},
            0, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{soa_input.function.key, Address{AddressSpaceId{"ram"}, soa_entry + 2U}, 10U},
            24, 8U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{soa_input.function.key, Address{AddressSpaceId{"ram"}, soa_entry + 2U}, 12U},
            0, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
    };
    verify_fixture_semantic_manifest(machine_oracle, model, raw_functions);

    std::deque<SemanticFieldObservation> retained_function_field_rows;
    const auto function_fields = [&](const recode::core::FunctionKey& function) {
        std::vector<const SemanticFieldObservation*> result;
        for (std::size_t field_index = 0U; field_index < model.fields.size(); ++field_index) {
            auto field = model.fields.get(field_index);
            if (field.operation_occurrence >= model.occurrences.size())
                continue;
            const auto function_index = model.occurrences[field.operation_occurrence].function_index;
            if (function_index < model.functions.size() && model.functions[function_index].function == function) {
                retained_function_field_rows.push_back(std::move(field));
                result.push_back(&retained_function_field_rows.back());
            }
        }
        return result;
    };

    const auto batch_fields = function_fields(batch_input.function.key);
    const auto grid_fields = function_fields(grid_input.function.key);
    const auto* batch_index = find_value(**batch_graph, GlobalDfgValueKind::local_entry,
                                         storage("register", 0x10U, 4U));
    ASSERT_NE(batch_index, nullptr);
    /// Finds the one field row with the requested physical observation and direction.
    /// @param fields Candidate observations scoped to one function.
    /// @param offset Object-relative byte displacement to match.
    /// @param width Physical access width in bytes.
    /// @param is_write Whether the machine operation stores the bytes.
    /// @return Matching row or null when the model omitted or mislocated the observation.
    const auto find_field = [](const std::vector<const SemanticFieldObservation*>& fields,
                               std::int64_t offset, std::uint32_t width, bool is_write) {
        const auto found = std::ranges::find_if(fields, [&](const SemanticFieldObservation* field) {
            return field->byte_offset == offset && field->access_width_bytes == width &&
                   field->is_write == is_write;
        });
        return found == fields.end() ? nullptr : *found;
    };

    const auto* batch_count = find_field(batch_fields, 0, 4U, false);
    const auto* batch_y = find_field(batch_fields, 0x18, 4U, false);
    const auto* batch_flags_read = find_field(batch_fields, 0x1c, 4U, false);
    const auto* batch_flags_write = find_field(batch_fields, 0x1c, 4U, true);
    ASSERT_NE(batch_count, nullptr) << "The batch count is a concrete scalar at +0x00.";
    ASSERT_NE(batch_y, nullptr) << "The AoS y lane includes the +0x10 array base and +0x08 member offset.";
    ASSERT_NE(batch_flags_read, nullptr);
    ASSERT_NE(batch_flags_write, nullptr);
    EXPECT_TRUE(batch_count->address_terms.empty());
    EXPECT_EQ(batch_y->array_stride_bytes, std::optional<std::int64_t>{16});
    EXPECT_EQ(batch_flags_read->array_stride_bytes, std::optional<std::int64_t>{16});
    EXPECT_EQ(batch_flags_write->array_stride_bytes, std::optional<std::int64_t>{16});
    ASSERT_EQ(batch_y->address_terms.size(), 1U);
    ASSERT_EQ(batch_flags_read->address_terms.size(), 1U);
    ASSERT_EQ(batch_flags_write->address_terms.size(), 1U);
    EXPECT_EQ(batch_y->address_terms.front().stride_bytes, 16);
    ASSERT_LT(batch_y->address_terms.front().index_occurrence, model.occurrences.size());
    EXPECT_EQ(model.occurrences[batch_y->address_terms.front().index_occurrence].local_id, batch_index->id);
    EXPECT_EQ(batch_y->address_terms.front().index_occurrence,
              batch_flags_read->address_terms.front().index_occurrence);
    EXPECT_EQ(batch_y->address_terms.front().index_occurrence,
              batch_flags_write->address_terms.front().index_occurrence)
        << "Both members are reached through the same dynamic element index.";
    EXPECT_EQ(batch_y->owner_group, batch_flags_read->owner_group);
    EXPECT_EQ(batch_y->owner_group, batch_flags_write->owner_group);
    EXPECT_EQ(batch_y->owner_group, batch_count->owner_group);
    EXPECT_FALSE(batch_y->guard.starts_with("unknown"));
    EXPECT_FALSE(batch_flags_read->guard.starts_with("unknown"));
    EXPECT_FALSE(batch_flags_write->guard.starts_with("unknown"));

    // The indexed AoS projection must expose its unpaged static envelope and explicitly leave array/object extent open.
    const auto paged_batch_view = semantic_service->get_group(
        model, batch_y->owner_group, SemanticQueryPage{0U, 1U});
    ASSERT_TRUE(paged_batch_view) << paged_batch_view.error().message;
    ASSERT_GT(model.object_groups[batch_y->owner_group].field_indexes.size(), 1U);
    EXPECT_EQ(paged_batch_view->fields.total_count,
              model.object_groups[batch_y->owner_group].field_indexes.size());
    ASSERT_EQ(paged_batch_view->fields.rows.size(), 1U)
        << "The requested field page is intentionally smaller than the indexed object view.";
    EXPECT_TRUE(paged_batch_view->observed_access_envelope.summary_complete);
    EXPECT_TRUE(paged_batch_view->observed_access_envelope.has_dynamic_index_terms)
        << "Array element accesses have a runtime index and must not look like a fixed-size layout.";
    EXPECT_EQ(paged_batch_view->observed_access_envelope.lowest_observed_offset,
              std::optional<std::int64_t>{0});
    EXPECT_EQ(paged_batch_view->observed_access_envelope.highest_observed_access_end_exclusive,
              std::optional<std::int64_t>{0x20});
    EXPECT_FALSE(paged_batch_view->observed_access_envelope.exact_object_extent_bytes)
        << "The observed element member coordinates do not prove the batch allocation or array length.";
    const auto full_batch_view = semantic_service->get_group(
        model, batch_y->owner_group, SemanticQueryPage{0U, 256U});
    ASSERT_TRUE(full_batch_view) << full_batch_view.error().message;
    EXPECT_EQ(full_batch_view->observed_access_envelope.lowest_observed_offset,
              paged_batch_view->observed_access_envelope.lowest_observed_offset);
    EXPECT_EQ(full_batch_view->observed_access_envelope.highest_observed_access_end_exclusive,
              paged_batch_view->observed_access_envelope.highest_observed_access_end_exclusive)
        << "Evidence summaries are independent of the client-selected fact page.";
    ASSERT_TRUE(model.object_groups[batch_y->owner_group].observed_layout_shape);
    const auto batch_shape_view = semantic_service->get_observed_layout_shape(
        model, *model.object_groups[batch_y->owner_group].observed_layout_shape,
        SemanticQueryPage{0U, 1U});
    ASSERT_TRUE(batch_shape_view) << batch_shape_view.error().message;
    EXPECT_TRUE(batch_shape_view->observed_access_envelope.summary_complete);
    EXPECT_TRUE(batch_shape_view->observed_access_envelope.has_dynamic_index_terms);
    EXPECT_FALSE(batch_shape_view->observed_access_envelope.exact_object_extent_bytes)
        << "Canonical indexed shapes summarize observed slots without inventing a complete array layout.";
    EXPECT_EQ(batch_shape_view->support_field_indexes.total_count,
              model.observed_layout_shapes[*model.object_groups[batch_y->owner_group].observed_layout_shape]
                  .support_field_indexes.size());
    EXPECT_FALSE(std::ranges::any_of(batch_fields, [](const SemanticFieldObservation* field) {
        return field->byte_offset == 0x0c && field->access_width_bytes == 4U;
    })) << "Particle.flags is element-relative +0x0c, not a fixed ParticleBatch field.";

    const auto* batch_count_value = find_value(**batch_graph, GlobalDfgValueKind::operation_output,
                                               storage("unique", batch_entry + 0x108U, 4U));
    const auto* batch_stride = find_value(**batch_graph, GlobalDfgValueKind::operation_output,
                                          storage("unique", batch_entry + 0x208U, 8U));
    ASSERT_NE(batch_count_value, nullptr);
    ASSERT_NE(batch_stride, nullptr);
    ASSERT_TRUE(batch_stride->defining_operation);
    const auto batch_stride_operation = std::ranges::find(
        (*batch_graph)->operations, *batch_stride->defining_operation, &GlobalDfgOperation::id);
    ASSERT_NE(batch_stride_operation, (*batch_graph)->operations.end());
    ASSERT_EQ(batch_stride_operation->low_pcode.opcode, PcodeOpcode::int_left);
    ASSERT_EQ(batch_stride_operation->inputs.size(), 2U);
    const auto extended_index = std::ranges::find((*batch_graph)->values, batch_stride_operation->inputs[0],
                                                  &GlobalDfgValue::id);
    ASSERT_NE(extended_index, (*batch_graph)->values.end());
    ASSERT_TRUE(extended_index->defining_operation);
    const auto extension_operation = std::ranges::find(
        (*batch_graph)->operations, *extended_index->defining_operation, &GlobalDfgOperation::id);
    ASSERT_NE(extension_operation, (*batch_graph)->operations.end());
    ASSERT_EQ(extension_operation->low_pcode.opcode, PcodeOpcode::int_zext);
    ASSERT_EQ(extension_operation->inputs.size(), 1U);
    EXPECT_EQ(extension_operation->inputs.front(), batch_index->id)
        << "The stride proof starts from the original 32-bit index, not an unrelated widened value.";
    const auto shift_amount = std::ranges::find((*batch_graph)->values, batch_stride_operation->inputs[1],
                                                &GlobalDfgValue::id);
    ASSERT_NE(shift_amount, (*batch_graph)->values.end());
    EXPECT_EQ(shift_amount->constant_value, std::optional<std::uint64_t>{4U});

    ASSERT_LT(batch_y->context_id, model.contexts.size());
    const auto& batch_context = model.contexts[batch_y->context_id];
    ASSERT_EQ(batch_context.guard_alternatives.size(), 1U);
    EXPECT_TRUE(batch_context.guard_alternatives.front().complete);
    ASSERT_EQ(batch_context.guard_alternatives.front().predicates.size(), 2U)
        << "The batch member accesses must retain both i < count and i < 32 as one conjunction.";
    ASSERT_EQ(batch_context.typed_predicates.size(), 2U);
    std::set<std::uint64_t> batch_guard_rights;
    for (const auto& predicate : batch_context.guard_alternatives.front().predicates) {
        ASSERT_TRUE(predicate.right_occurrence);
        EXPECT_EQ(predicate.predicate, GlobalDfgPredicateOperator::unsigned_less);
        EXPECT_EQ(predicate.left_width_bits, 32U);
        EXPECT_EQ(predicate.right_width_bits, 32U);
        ASSERT_LT(predicate.left_occurrence, model.occurrences.size());
        EXPECT_EQ(model.occurrences[predicate.left_occurrence].local_id, batch_index->id);
        ASSERT_LT(*predicate.right_occurrence, model.occurrences.size());
        const auto right_id = model.occurrences[*predicate.right_occurrence].local_id;
        const auto right_value = std::ranges::find((*batch_graph)->values, right_id, &GlobalDfgValue::id);
        ASSERT_NE(right_value, (*batch_graph)->values.end());
        if (right_id == batch_count_value->id) {
            batch_guard_rights.insert(0U);
        } else {
            ASSERT_TRUE(right_value->constant_value);
            EXPECT_EQ(*right_value->constant_value, 32U);
            batch_guard_rights.insert(*right_value->constant_value);
        }
    }
    EXPECT_EQ(batch_guard_rights, (std::set<std::uint64_t>{0U, 32U}))
        << "The path uses the loaded count and the explicit machine capacity check.";
    EXPECT_EQ(batch_flags_read->context_id, batch_y->context_id);
    EXPECT_EQ(batch_flags_write->context_id, batch_y->context_id);

    const auto wrapped_fields = function_fields(wrapped_input.function.key);
    const auto* wrapped_index = find_value(**wrapped_graph, GlobalDfgValueKind::local_entry,
                                           storage("register", 0x10U, 4U));
    ASSERT_NE(wrapped_index, nullptr);
    ASSERT_FALSE(wrapped_fields.empty()) << "The real LOAD stays visible even when its pointer equation is opaque.";
    EXPECT_FALSE(std::ranges::any_of(wrapped_fields, [](const SemanticFieldObservation* field) {
        return field->array_stride_bytes == 16 ||
               std::ranges::any_of(field->address_terms, [](const SemanticAddressIndexTerm& term) {
                   return term.stride_bytes == 16;
               });
    })) << "A wrapping 32-bit left shift must not be normalized as a full-domain 16-byte affine index.";
    EXPECT_FALSE(std::ranges::any_of(wrapped_fields, [&](const SemanticFieldObservation* field) {
        return std::ranges::any_of(field->address_terms, [&](const SemanticAddressIndexTerm& term) {
            return term.index_occurrence < model.occurrences.size() &&
                   model.occurrences[term.index_occurrence].local_id == wrapped_index->id;
        });
    })) << "Lossy address arithmetic remains separate from the original ABI index.";
    const auto wrapped_function = std::ranges::find_if(model.functions, [&](const auto& function) {
        return function.function == wrapped_input.function.key;
    });
    ASSERT_NE(wrapped_function, model.functions.end());
    const auto wrapped_function_index = static_cast<std::uint32_t>(wrapped_function - model.functions.begin());
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const SemanticFrontier& frontier) {
        return frontier.reason == "opaque_address_root" && frontier.occurrence &&
               *frontier.occurrence < model.occurrences.size() &&
               model.occurrences[*frontier.occurrence].function_index == wrapped_function_index;
    })) << "The computed wrapped pointer stays queryable with an explicit relationship frontier.";

    const auto strength_fields = function_fields(strength_input.function.key);
    const auto* strength_count = find_field(strength_fields, 0, 4U, false);
    const auto* strength_value_field = find_field(strength_fields, 0x18, 4U, false);
    ASSERT_NE(strength_count, nullptr);
    ASSERT_NE(strength_value_field, nullptr);
    EXPECT_EQ(strength_value_field->array_stride_bytes, std::optional<std::int64_t>{20});
    ASSERT_EQ(strength_value_field->address_terms.size(), 1U);
    EXPECT_EQ(strength_value_field->address_terms.front().stride_bytes, 20);
    EXPECT_NE(strength_value_field->owner_group, batch_y->owner_group)
        << "Equal offsets and integer stride derivations do not identify separate batch objects.";
    const auto* strength_index = find_value(**strength_graph, GlobalDfgValueKind::local_entry,
                                            storage("register", 0x10U, 4U));
    const auto* strength_count_value = find_value(**strength_graph, GlobalDfgValueKind::operation_output,
                                                  storage("unique", strength_entry + 0x108U, 4U));
    const auto* strength_value = find_value(**strength_graph, GlobalDfgValueKind::operation_output,
                                            storage("unique", strength_entry + 0x218U, 8U));
    ASSERT_NE(strength_index, nullptr);
    ASSERT_NE(strength_count_value, nullptr);
    ASSERT_NE(strength_value, nullptr);
    ASSERT_LT(strength_value_field->address_terms.front().index_occurrence, model.occurrences.size());
    EXPECT_EQ(model.occurrences[strength_value_field->address_terms.front().index_occurrence].local_id,
              strength_index->id);
    ASSERT_TRUE(strength_value->defining_operation);
    const auto stride_multiply = std::ranges::find(
        (*strength_graph)->operations, *strength_value->defining_operation, &GlobalDfgOperation::id);
    ASSERT_NE(stride_multiply, (*strength_graph)->operations.end());
    ASSERT_EQ(stride_multiply->low_pcode.opcode, PcodeOpcode::int_mult);
    ASSERT_EQ(stride_multiply->inputs.size(), 2U);
    const auto five_index_value = std::ranges::find((*strength_graph)->values, stride_multiply->inputs[0],
                                                    &GlobalDfgValue::id);
    ASSERT_NE(five_index_value, (*strength_graph)->values.end());
    ASSERT_TRUE(five_index_value->defining_operation);
    const auto add_five = std::ranges::find(
        (*strength_graph)->operations, *five_index_value->defining_operation, &GlobalDfgOperation::id);
    ASSERT_NE(add_five, (*strength_graph)->operations.end());
    ASSERT_EQ(add_five->low_pcode.opcode, PcodeOpcode::int_add);
    ASSERT_EQ(add_five->inputs.size(), 2U);
    const auto shift_value = std::ranges::find((*strength_graph)->values, add_five->inputs[0],
                                               &GlobalDfgValue::id);
    ASSERT_NE(shift_value, (*strength_graph)->values.end());
    ASSERT_TRUE(shift_value->defining_operation);
    const auto shift_two = std::ranges::find(
        (*strength_graph)->operations, *shift_value->defining_operation, &GlobalDfgOperation::id);
    ASSERT_NE(shift_two, (*strength_graph)->operations.end());
    ASSERT_EQ(shift_two->low_pcode.opcode, PcodeOpcode::int_left);
    const auto shift_amount_value = std::ranges::find((*strength_graph)->values, shift_two->inputs[1],
                                                      &GlobalDfgValue::id);
    ASSERT_NE(shift_amount_value, (*strength_graph)->values.end());
    EXPECT_EQ(shift_amount_value->constant_value, std::optional<std::uint64_t>{2U});
    EXPECT_EQ(add_five->inputs[1], shift_two->inputs[0])
        << "The strength-reduced sum adds the same widened index that was shifted by two bits.";
    const auto factor_value = std::ranges::find((*strength_graph)->values, stride_multiply->inputs[1],
                                                &GlobalDfgValue::id);
    ASSERT_NE(factor_value, (*strength_graph)->values.end());
    EXPECT_EQ(factor_value->constant_value, std::optional<std::uint64_t>{4U});
    ASSERT_LT(strength_value_field->context_id, model.contexts.size());
    const auto& strength_context = model.contexts[strength_value_field->context_id];
    ASSERT_EQ(strength_context.guard_alternatives.size(), 1U);
    EXPECT_TRUE(strength_context.guard_alternatives.front().complete);
    ASSERT_EQ(strength_context.guard_alternatives.front().predicates.size(), 1U);
    const auto& strength_guard = strength_context.guard_alternatives.front().predicates.front();
    ASSERT_TRUE(strength_guard.right_occurrence);
    EXPECT_EQ(strength_guard.predicate, GlobalDfgPredicateOperator::unsigned_less);
    ASSERT_LT(strength_guard.left_occurrence, model.occurrences.size());
    EXPECT_EQ(model.occurrences[strength_guard.left_occurrence].local_id, strength_index->id);
    ASSERT_LT(*strength_guard.right_occurrence, model.occurrences.size());
    EXPECT_EQ(model.occurrences[*strength_guard.right_occurrence].local_id, strength_count_value->id)
        << "The 20-byte array field is guarded by the actual count, with no invented fixed length.";

    const auto grid_element = std::ranges::find_if(grid_fields, [](const SemanticFieldObservation* field) {
        return !field->is_write && field->byte_offset == 4 && field->access_width_bytes == 4U;
    });
    ASSERT_NE(grid_element, grid_fields.end())
        << "The grid's scalar field displacement must remain separate from both dynamic indices.";
    EXPECT_FALSE((*grid_element)->array_stride_bytes)
        << "A two-dimensional address has no single stride that can represent both dimensions.";
    ASSERT_EQ((*grid_element)->address_terms.size(), 2U);
    std::vector<std::int64_t> grid_strides;
    for (const auto& term : (*grid_element)->address_terms)
        grid_strides.push_back(term.stride_bytes);
    std::ranges::sort(grid_strides);
    EXPECT_EQ(grid_strides, (std::vector<std::int64_t>{16, 128}));
    EXPECT_NE((*grid_element)->address_terms[0].index_occurrence,
              (*grid_element)->address_terms[1].index_occurrence)
        << "The row and column must remain independent machine values.";
    ASSERT_LT((*grid_element)->context_id, model.contexts.size());
    const auto& grid_context = model.contexts[(*grid_element)->context_id];
    ASSERT_EQ(grid_context.guard_alternatives.size(), 1U)
        << "This access has one route, whose predicates form a conjunction.";
    EXPECT_TRUE(grid_context.guard_alternatives.front().complete);
    ASSERT_EQ(grid_context.guard_alternatives.front().predicates.size(), 2U)
        << "The route must preserve both unsigned extent checks together.";
    ASSERT_EQ(grid_context.typed_predicates.size(), 2U)
        << "The flat compatibility index must expose both atoms in addition to the authoritative route formula.";
    EXPECT_TRUE(std::ranges::all_of(grid_context.typed_predicates, [](const auto& predicate) {
        return predicate.predicate == GlobalDfgPredicateOperator::unsigned_less &&
               predicate.left_width_bits == 32U && predicate.right_width_bits == 32U;
    })) << "The extent predicates retain unsigned 32-bit comparison semantics.";
    std::set<std::uint64_t> proven_extents;
    for (const auto& predicate : grid_context.guard_alternatives.front().predicates) {
        ASSERT_TRUE(predicate.right_occurrence);
        const auto& right_occurrence = model.occurrences[*predicate.right_occurrence];
        const auto constant = std::ranges::find((*grid_graph)->values, right_occurrence.local_id,
                                                &GlobalDfgValue::id);
        ASSERT_NE(constant, (*grid_graph)->values.end());
        ASSERT_TRUE(constant->constant_value);
        proven_extents.insert(*constant->constant_value);
    }
    EXPECT_EQ(proven_extents, (std::set<std::uint64_t>{4U, 8U}))
        << "The independent path atoms must retain their actual row and column limits.";

    const auto soa_fields = function_fields(soa_input.function.key);
    const auto* soa_count = find_field(soa_fields, 0, 4U, false);
    ASSERT_NE(soa_count, nullptr) << "SOA lanes are guarded by the owner's concrete count field.";
    std::set<std::int64_t> pointer_slots;
    std::set<std::uint32_t> array_owner_groups;
    std::size_t indexed_lane_reads{};
    std::vector<const SemanticFieldObservation*> indexed_lanes;
    for (const auto* field : soa_fields) {
        if (field->is_write)
            continue;
        if (field->access_width_bytes == 8U &&
            (field->byte_offset == 8 || field->byte_offset == 16 || field->byte_offset == 24))
            pointer_slots.insert(field->byte_offset);
        if (field->access_width_bytes == 4U && field->byte_offset == 0 &&
            field->array_stride_bytes == 4 && field->address_terms.size() == 1U) {
            ++indexed_lane_reads;
            array_owner_groups.insert(field->owner_group);
            indexed_lanes.push_back(field);
        }
    }
    EXPECT_EQ(pointer_slots, (std::set<std::int64_t>{8, 16, 24}))
        << "The xs, ys, and zs pointers are three concrete fields in the SOA object.";
    EXPECT_EQ(indexed_lane_reads, 3U)
        << "Each independently loaded pointer contributes one four-byte indexed lane read.";
    EXPECT_EQ(array_owner_groups.size(), 3U)
        << "Equal element shapes and strides do not prove that the three backing arrays share an owner.";
    EXPECT_NE(batch_y->owner_group, (*grid_element)->owner_group);
    EXPECT_NE(batch_y->owner_group, soa_count->owner_group)
        << "AoS and SOA descriptors remain separate object views despite sharing a scalar count shape.";
    const auto* soa_index = find_value(**soa_graph, GlobalDfgValueKind::local_entry,
                                       storage("register", 0x10U, 4U));
    const auto* soa_count_value = find_value(**soa_graph, GlobalDfgValueKind::operation_output,
                                             storage("unique", soa_entry + 0x110U, 4U));
    ASSERT_NE(soa_index, nullptr);
    ASSERT_NE(soa_count_value, nullptr);
    ASSERT_EQ(indexed_lanes.size(), 3U);
    for (const auto* lane : indexed_lanes) {
        EXPECT_NE(lane->owner_group, batch_y->owner_group);
        EXPECT_NE(lane->owner_group, (*grid_element)->owner_group);
        ASSERT_LT(lane->address_terms.front().index_occurrence, model.occurrences.size());
        EXPECT_EQ(model.occurrences[lane->address_terms.front().index_occurrence].local_id, soa_index->id);
        ASSERT_LT(lane->context_id, model.contexts.size());
        const auto& lane_context = model.contexts[lane->context_id];
        ASSERT_EQ(lane_context.guard_alternatives.size(), 1U);
        ASSERT_TRUE(lane_context.guard_alternatives.front().complete);
        ASSERT_EQ(lane_context.guard_alternatives.front().predicates.size(), 1U);
        ASSERT_EQ(lane_context.typed_predicates.size(), 1U);
        const auto& predicate = lane_context.guard_alternatives.front().predicates.front();
        ASSERT_TRUE(predicate.right_occurrence);
        EXPECT_EQ(predicate.predicate, GlobalDfgPredicateOperator::unsigned_less);
        EXPECT_EQ(predicate.left_width_bits, 32U);
        EXPECT_EQ(predicate.right_width_bits, 32U);
        ASSERT_LT(predicate.left_occurrence, model.occurrences.size());
        EXPECT_EQ(model.occurrences[predicate.left_occurrence].local_id, soa_index->id);
        ASSERT_LT(*predicate.right_occurrence, model.occurrences.size());
        EXPECT_EQ(model.occurrences[*predicate.right_occurrence].local_id, soa_count_value->id)
            << "The lane's guard must use the actual count loaded from this SOA descriptor.";
    }

    const std::vector<SemanticReportFunction> report_functions{
        {batch_input, *batch_graph,
         "struct Particle {\n"
         "    float x;\n"
         "    float y;\n"
         "    float z;\n"
         "    unsigned int flags;\n"
         "};\n"
         "struct ParticleBatch {\n"
         "    unsigned int count;\n"
         "    unsigned int reserved_04;\n"
         "    unsigned char reserved_08[8];\n"
         "    Particle elements[];\n"
         "};\n"
         "void update_particle(ParticleBatch *batch, unsigned int i) {\n"
         "    if (i < batch->count && i < 32) {\n"
         "        (void)batch->elements[i].z;\n"
         "        batch->elements[i].flags |= 1;\n"
         "    }\n"
         "}"},
        {wrapped_input, *wrapped_graph,
         "void read_after_wrapping_shift(unsigned char *base, unsigned int i) {\n"
         "    unsigned int wrapped = i << 4;\n"
         "    (void)*(unsigned int *)(base + 0x10 + (unsigned long long)wrapped + 8);\n"
         "}"},
        {strength_input, *strength_graph,
         "struct StrideTwentyRecord {\n"
         "    unsigned char prefix[8];\n"
         "    unsigned int value;\n"
         "    unsigned char tail[8];\n"
         "};\n"
         "struct StrideTwentyBatch {\n"
         "    unsigned int count;\n"
         "    unsigned char padding[12];\n"
         "    StrideTwentyRecord records[];\n"
         "};\n"
         "void read_stride_twenty(StrideTwentyBatch *batch, unsigned int i) {\n"
         "    if (i < batch->count) (void)batch->records[i].value;\n"
         "}"},
        {grid_input, *grid_graph,
         "struct GridParticle { float x; float y; float z; unsigned int flags; };\n"
         "struct Grid { GridParticle cells[4][8]; };\n"
         "void read_grid_y(Grid *g, unsigned int row, unsigned int column) { "
         "if (row < 4 && column < 8) (void)g->cells[row][column].y; }"},
        {soa_input, *soa_graph,
         "struct ParticleSoA {\n"
         "    unsigned int count;\n"
         "    unsigned int reserved_04;\n"
         "    float *xs;\n"
         "    float *ys;\n"
         "    float *zs;\n"
         "};\n"
         "void read_soa_lanes(ParticleSoA *p, unsigned int i) {\n"
         "    if (i < p->count) {\n"
         "        (void)p->xs[i]; (void)p->ys[i]; (void)p->zs[i];\n"
         "    }\n"
         "}"}};
    const auto* grid_address = find_value(**grid_graph, GlobalDfgValueKind::operation_output,
                                          storage("unique", grid_entry + 0x120U, 8U));
    const auto* soa_scaled_index = find_value(**soa_graph, GlobalDfgValueKind::operation_output,
                                              storage("unique", soa_entry + 0x100U, 8U));
    const auto* strength_stride = find_value(**strength_graph, GlobalDfgValueKind::operation_output,
                                             storage("unique", strength_entry + 0x218U, 8U));
    const auto* wrapped_value = find_value(**wrapped_graph, GlobalDfgValueKind::operation_output,
                                           storage("unique", wrapped_entry + 0x100U, 4U));
    ASSERT_NE(grid_address, nullptr);
    ASSERT_NE(soa_scaled_index, nullptr);
    ASSERT_NE(strength_stride, nullptr);
    ASSERT_NE(wrapped_value, nullptr);
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        {batch_input.function.key, batch_stride->id, false, (*batch_graph)->graph_version},
        {wrapped_input.function.key, wrapped_value->id, false, (*wrapped_graph)->graph_version},
        {strength_input.function.key, strength_stride->id, false, (*strength_graph)->graph_version},
        {grid_input.function.key, grid_address->id, false, (*grid_graph)->graph_version},
        {soa_input.function.key, soa_scaled_index->id, false, (*soa_graph)->graph_version},
    };
    verify_semantic_reports(
        *global_dfg, "MultidimensionalGridAndSoaUseIndependentAffinePaths",
        "A bounded 16-byte AoS record uses an exact zero-extended shift; a wrapping 32-bit shift remains opaque; "
        "and a separate 20-byte record uses an exact strength-reduced shift/add/multiply chain. A two-dimensional "
        "grid retains independent row and column strides, while three bounded SOA lanes remain separate owners.",
        report_functions, model,
        {"The ParticleBatch count is at +0x00; z is at +0x18 and flags are read and written at +0x1c with stride 16.",
         "The AoS index is zero-extended before its four-bit left shift, making the 16-byte stride exact.",
         "The second record stride normalizes `(i << 2) + i`, then `* 4`, to the original index times 20.",
         "The second affine member is at descriptor-relative +0x18 and remains guarded by the loaded count.",
         "The grid field is at byte displacement +4 with independent strides 128 and 16.",
         "The SOA object exposes pointer slots at +8, +16, and +24.",
         "Three four-byte SOA lane reads use stride 4, one complete i < count route, and distinct candidate owners."},
        {"ParticleBatch reads and writes retain both i < count and i < 32 on one complete route.",
         "The wrapped 32-bit shift remains an opaque pointer view and does not acquire an array stride.",
         "The strength-reduced 20-byte record read retains one complete `i < count` route.",
         "Grid row and column bounds remain separate conjunctive unsigned predicates.",
         "Each SOA lane access retains the descriptor's exact loaded count as its unsigned bound.",
         "The flags read-modify-write keeps its physical four-byte observation beside any projected bit ranges."},
        {"The dynamic element-relative flags offset is reported as a fixed ParticleBatch +0x0c field.",
         "The runtime count or explicit capacity guard is treated as proof of a concrete allocation extent.",
         "The wrapped 32-bit shift is normalized as an exact 16-byte stride after zero-extension.",
         "The computed flags bit-flow projections are declared to be source-level C bitfields.",
         "The AoS record, grid object, and three SOA backing arrays are merged because their fields have similar shapes."},
        {}, traversal_origins,
        {"Backward and forward traversals compare the exact AoS shift, the opaque wrapped shift, and the normalized "
         "20-byte chain; the grid-address route keeps both dimension terms; and the SOA scale fans out to three lanes."});
}

/// Verifies PHI alternatives keep distinct object sources and CFG-edge provenance in the automatic model.
/// The branch join deliberately gives the two pointer parameters the same later field use; layout similarity is
/// useful evidence, but the join must not claim that the two runtime allocations are the same object or type.
TEST(ClassRecoveryStress, PhiEdgeAlternativesDoNotMergeObjects) {
    constexpr std::uint64_t entry = 0x930000U;
    auto input = phi_owner_fixture(entry);
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    input.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;
    const auto phi = std::ranges::find_if((*graph)->values, [](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::phi;
    });
    ASSERT_NE(phi, (*graph)->values.end()) << "The machine precondition requires a real SSA join value.";
    ASSERT_EQ(phi->inputs.size(), 2U);
    ASSERT_EQ(phi->phi_incoming_edges.size(), 2U)
        << "Each branch occurrence must retain the exact CFG edge that supplies its PHI input.";
    EXPECT_NE(phi->phi_incoming_edges[0], phi->phi_incoming_edges[1]);
    const auto phi_address_value = find_value(
        **graph, GlobalDfgValueKind::operation_output, storage("unique", entry + 0x110U, 8U));
    ASSERT_NE(phi_address_value, nullptr);
    ASSERT_TRUE(phi_address_value->defining_operation.has_value());
    const auto phi_address_operation = std::ranges::find(
        (*graph)->operations, *phi_address_value->defining_operation, &GlobalDfgOperation::id);
    ASSERT_NE(phi_address_operation, (*graph)->operations.end());
    ASSERT_EQ(phi_address_operation->low_pcode.opcode, PcodeOpcode::int_add);
    ASSERT_EQ(phi_address_operation->inputs.size(), 2U);
    EXPECT_EQ(phi_address_operation->inputs.front(), phi->id)
        << "The actual address calculation after the join must consume the PHI value.";
    const auto phi_field_load = std::ranges::find_if((*graph)->operations, [&](const GlobalDfgOperation& operation) {
        return operation.instruction_address == Address{AddressSpaceId{"ram"}, entry + 3U} &&
               operation.pcode_ordinal == 1U;
    });
    ASSERT_NE(phi_field_load, (*graph)->operations.end());
    ASSERT_EQ(phi_field_load->low_pcode.opcode, PcodeOpcode::load);
    ASSERT_TRUE(phi_field_load->memory_access.has_value());
    const auto phi_field_access = std::ranges::find(
        (*graph)->memory_accesses, *phi_field_load->memory_access, &GlobalDfgMemoryAccess::id);
    ASSERT_NE(phi_field_access, (*graph)->memory_accesses.end());
    EXPECT_EQ(phi_field_access->size_bytes, 4U);
    EXPECT_FALSE(phi_field_access->is_write);
    EXPECT_EQ(phi_field_access->normalized_offset, 0x08);
    EXPECT_EQ(phi_field_access->address_value, phi_address_value->id);

    // The incoming PHI slots are matched to CFG edge occurrences, not merely to a set of predecessor blocks.
    std::set<GlobalDfgId> phi_edge_sources;
    for (std::size_t slot = 0U; slot < phi->phi_incoming_edges.size(); ++slot) {
        const auto edge = std::ranges::find((*graph)->cfg_edges, phi->phi_incoming_edges[slot],
                                            &GlobalDfgCfgEdge::id);
        ASSERT_NE(edge, (*graph)->cfg_edges.end());
        EXPECT_EQ(edge->destination, phi_address_operation->parent_block);
        EXPECT_EQ(edge->incoming_ordinal, std::optional<std::uint32_t>{static_cast<std::uint32_t>(slot)});
        EXPECT_NE(edge->source, phi_address_operation->parent_block);
        const auto incoming_value = std::ranges::find((*graph)->values, phi->inputs[slot], &GlobalDfgValue::id);
        ASSERT_NE(incoming_value, (*graph)->values.end());
        ASSERT_TRUE(incoming_value->defining_operation.has_value());
        const auto incoming_copy = std::ranges::find(
            (*graph)->operations, *incoming_value->defining_operation, &GlobalDfgOperation::id);
        ASSERT_NE(incoming_copy, (*graph)->operations.end());
        EXPECT_EQ(incoming_copy->parent_block, edge->source)
            << "Each PHI source must be paired with the branch block that owns its incoming edge occurrence.";
        phi_edge_sources.insert(edge->source);
    }
    EXPECT_EQ(phi_edge_sources.size(), 2U)
        << "The branch-local copies must enter the join from two separately retained source blocks.";
    const auto first_input = find_value(**graph, GlobalDfgValueKind::local_entry,
                                        storage("register", 0x08U, 8U));
    const auto second_input = find_value(**graph, GlobalDfgValueKind::local_entry,
                                         storage("register", 0x10U, 8U));
    ASSERT_NE(first_input, nullptr);
    ASSERT_NE(second_input, nullptr);

    FixtureOracleManifest phi_oracle_manifest;
    phi_oracle_manifest.case_id = "phi-edge-alternative-owner-views";
    phi_oracle_manifest.abi_profile_id = (**profile_result).id;
    phi_oracle_manifest.pointer_width_bits = 64U;
    phi_oracle_manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry + 3U}, 1U},
            4U, false, 0x08, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
    };
    const std::vector<FixtureOracleFunctionGraph> raw_machine_functions{{input.function.key, *graph}};
    ASSERT_TRUE(verify_fixture_machine_manifest(phi_oracle_manifest, raw_machine_functions));

    const auto model_result = semantic_service->build(*global_dfg, "stress-phi-owner-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto manifest = std::ranges::find_if(model.functions, [&](const auto& function) {
        return function.function == input.function.key;
    });
    ASSERT_NE(manifest, model.functions.end());
    const auto function_index = static_cast<std::uint32_t>(manifest - model.functions.begin());
    const auto occurrence_for = [&](GlobalDfgId local_id) {
        return std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
            return occurrence.function_index == function_index && occurrence.kind == SemanticNodeKind::value &&
                   occurrence.local_id == local_id;
        });
    };
    const auto phi_occurrence = occurrence_for(phi->id);
    const auto first_occurrence = occurrence_for(first_input->id);
    const auto second_occurrence = occurrence_for(second_input->id);
    ASSERT_NE(phi_occurrence, model.occurrences.end());
    ASSERT_NE(first_occurrence, model.occurrences.end());
    ASSERT_NE(second_occurrence, model.occurrences.end());
    const auto phi_index = static_cast<std::uint32_t>(phi_occurrence - model.occurrences.begin());
    const auto first_index = static_cast<std::uint32_t>(first_occurrence - model.occurrences.begin());
    const auto second_index = static_cast<std::uint32_t>(second_occurrence - model.occurrences.begin());

    phi_oracle_manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry + 3U}, 1U},
            0x08, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
    };
    phi_oracle_manifest.relations = {
        FixtureExpectedRelation{
            FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, first_input->id},
            FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, second_input->id},
            SemanticRelationKind::same_object, FixtureOracleCertainty::must_not},
        FixtureExpectedRelation{
            FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, first_input->id},
            FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, second_input->id},
            SemanticRelationKind::same_type, FixtureOracleCertainty::must_not},
    };
    verify_fixture_semantic_manifest(phi_oracle_manifest, model, raw_machine_functions);

    std::set<std::uint32_t> incoming_contexts;
    std::set<GlobalDfgId> incoming_source_ids;
    for (const auto& relation : model.relations) {
        if (relation.kind != SemanticRelationKind::phi_alternative ||
            relation.destination_occurrence != phi_index)
            continue;
        ASSERT_LT(relation.source_occurrence, model.occurrences.size());
        incoming_source_ids.insert(model.occurrences[relation.source_occurrence].local_id);
        incoming_contexts.insert(relation.context_id);
    }
    EXPECT_EQ(incoming_source_ids, (std::set<GlobalDfgId>{phi->inputs[0], phi->inputs[1]}));
    EXPECT_EQ(incoming_contexts.size(), 2U)
        << "A PHI must keep edge alternatives as separate contexts rather than flattening both inputs.";
    std::set<GlobalDfgId> copy_origins;
    for (const auto phi_input_id : phi->inputs) {
        const auto input_value = std::ranges::find_if((*graph)->values, [&](const GlobalDfgValue& value) {
            return value.id == phi_input_id;
        });
        ASSERT_NE(input_value, (*graph)->values.end());
        ASSERT_TRUE(input_value->defining_operation.has_value());
        const auto definition = std::ranges::find_if((*graph)->operations, [&](const GlobalDfgOperation& op) {
            return op.id == *input_value->defining_operation;
        });
        ASSERT_NE(definition, (*graph)->operations.end());
        ASSERT_EQ(definition->low_pcode.opcode, PcodeOpcode::copy);
        ASSERT_EQ(definition->inputs.size(), 1U);
        copy_origins.insert(definition->inputs.front());
    }
    EXPECT_EQ(copy_origins, (std::set<GlobalDfgId>{first_input->id, second_input->id}))
        << "The immediate PHI inputs are branch-local COPY outputs, whose sources must remain the two ABI entries.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_object &&
               ((relation.source_occurrence == first_index && relation.destination_occurrence == second_index) ||
                (relation.source_occurrence == second_index && relation.destination_occurrence == first_index));
    })) << "Sharing a PHI and one field use does not prove the two actual pointers name one allocation.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_type &&
               ((relation.source_occurrence == first_index && relation.destination_occurrence == second_index) ||
                (relation.source_occurrence == second_index && relation.destination_occurrence == first_index));
    })) << "One common observed range is not a proof of source-language type equality.";
    const auto joined_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.byte_offset == 0x08 && field.access_width_bytes == 4U &&
               field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index == function_index;
    });
    ASSERT_NE(joined_field, model.fields.end())
        << "The join's common field use must remain observable at its physical offset.";
    EXPECT_EQ(joined_field->strength, SemanticEvidenceStrength::must)
        << "Both complementary, completely modeled branch alternatives reach the common field load.";

    const std::vector<SemanticReportFunction> report_functions{{
        input, *graph,
        "struct FxAlpha { unsigned long long common; unsigned int alpha_only; };\n"
        "struct FxBeta { unsigned long long common; unsigned int beta_only; };\n"
        "void inspect_one(FxAlpha *a, FxBeta *b, unsigned int choose) {\n"
        "    void *p = choose == 1 ? (void *)a : (void *)b;\n"
        "    observe32(read32((unsigned long long)p + 0x08));\n"
        "}"}};
    // The guard contains a disjunction; encoding its pipes keeps the newly expanded evidence table parseable.
    const std::array<std::string, 0> no_expectations{};
    const auto rendered = recode::services::class_recovery::tests::render_semantic_model_report(
        "PhiEdgeAlternativesDoNotMergeObjects", "Guard table escaping regression.", report_functions, model,
        no_expectations, no_expectations, no_expectations);
    EXPECT_NE(rendered.find("&#124;&#124;"), std::string::npos)
        << "Logical OR inside a guard must not be mistaken for a Markdown table-column separator.";
    verify_semantic_reports(*global_dfg, "PhiEdgeAlternativesDoNotMergeObjects",
                            "A branch-selected pointer from two distinct register arguments reaches one common field "
                            "access. Exact incoming-edge provenance is required, while object and type equality "
                            "remain unproven.",
                            report_functions,
                            model,
                            {"Global DFG materializes two incoming edges for the joined pointer.",
                             "The common field access retains its exact +0x08 byte offset and width.",
                             "Both PHI inputs remain separately queryable sources."},
                            {"The two owners may share a compatible prefix layout."},
                            {"The two source pointers are not proven to denote one allocation.",
                             "A shared field offset does not prove the source types are equal."});
}

/// Verifies a pointer PHI with a loop back edge is processed finitely and still exposes its in-loop field access.
/// The record stride is machine evidence; the source sketch is only used to make the report's intended layout clear.
TEST(ClassRecoveryStress, LoopCarriedPointerPhiKeepsFieldEvidenceAndTerminates) {
    constexpr std::uint64_t entry = 0x931000U;
    auto input = loop_carried_object_fixture(entry);
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    input.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;
    EXPECT_TRUE((*graph)->dominance_complete);
    EXPECT_FALSE((*graph)->post_dominance_complete)
        << "The loop may diverge, so terminating-path post-dominators must remain explicitly incomplete.";

    const auto pointer_phi = std::ranges::find_if((*graph)->values, [](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::phi &&
               value.storage == std::optional<StorageLocation>{storage("register", 0x08U, 8U)};
    });
    ASSERT_NE(pointer_phi, (*graph)->values.end()) << "The back-edge must create a pointer-state PHI.";
    ASSERT_EQ(pointer_phi->inputs.size(), 2U);
    ASSERT_EQ(pointer_phi->phi_incoming_edges.size(), 2U);
    EXPECT_NE(pointer_phi->phi_incoming_edges[0], pointer_phi->phi_incoming_edges[1]);
    const auto back_edge_slot = std::ranges::find_if(
        pointer_phi->phi_incoming_edges, [&](GlobalDfgId incoming_edge) {
            return std::ranges::any_of((*graph)->cfg_edges, [&](const GlobalDfgCfgEdge& edge) {
                return edge.id == incoming_edge && edge.is_back_edge;
            });
        });
    ASSERT_NE(back_edge_slot, pointer_phi->phi_incoming_edges.end());
    const auto back_edge_index = static_cast<std::size_t>(
        std::distance(pointer_phi->phi_incoming_edges.begin(), back_edge_slot));
    ASSERT_LT(back_edge_index, pointer_phi->inputs.size());
    const auto back_edge_value = std::ranges::find((*graph)->values, pointer_phi->inputs[back_edge_index],
                                                   &GlobalDfgValue::id);
    ASSERT_NE(back_edge_value, (*graph)->values.end());
    ASSERT_TRUE(back_edge_value->defining_operation);
    const auto back_edge_copy = std::ranges::find((*graph)->operations, *back_edge_value->defining_operation,
                                                  &GlobalDfgOperation::id);
    ASSERT_NE(back_edge_copy, (*graph)->operations.end());
    ASSERT_EQ(back_edge_copy->low_pcode.opcode, PcodeOpcode::copy);
    ASSERT_EQ(back_edge_copy->inputs.size(), 1U);
    const auto advanced_pointer = std::ranges::find((*graph)->values, back_edge_copy->inputs.front(),
                                                    &GlobalDfgValue::id);
    ASSERT_NE(advanced_pointer, (*graph)->values.end());
    ASSERT_TRUE(advanced_pointer->defining_operation);
    const auto stride_add = std::ranges::find((*graph)->operations, *advanced_pointer->defining_operation,
                                              &GlobalDfgOperation::id);
    ASSERT_NE(stride_add, (*graph)->operations.end());
    ASSERT_EQ(stride_add->low_pcode.opcode, PcodeOpcode::int_add);
    ASSERT_FALSE(stride_add->inputs.empty());
    EXPECT_EQ(stride_add->inputs.front(), pointer_phi->id)
        << "The back-edge value depends on the PHI itself, so source provenance contains a real cyclic value flow.";
    const auto back_edge_count = std::ranges::count_if((*graph)->cfg_edges, [&](const GlobalDfgCfgEdge& edge) {
        return edge.id == pointer_phi->phi_incoming_edges[0] || edge.id == pointer_phi->phi_incoming_edges[1]
                   ? edge.is_back_edge
                   : false;
    });
    EXPECT_EQ(back_edge_count, 1);

    FixtureOracleManifest loop_oracle_manifest;
    loop_oracle_manifest.case_id = "loop-carried-record-pointer-phi";
    loop_oracle_manifest.plan_case_id = "S1.3";
    loop_oracle_manifest.abi_profile_id = (**profile_result).id;
    loop_oracle_manifest.pointer_width_bits = 64U;
    loop_oracle_manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry + 2U}, 1U},
            4U, false, 0x08, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
    };
    const std::vector<FixtureOracleFunctionGraph> raw_machine_functions{{input.function.key, *graph}};
    ASSERT_TRUE(verify_fixture_machine_manifest(loop_oracle_manifest, raw_machine_functions));

    const auto model_result = semantic_service->build(*global_dfg, "stress-loop-carried-pointer-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto phi_occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
        return occurrence.function_index == 0U && occurrence.kind == SemanticNodeKind::value &&
               occurrence.local_id == pointer_phi->id;
    });
    ASSERT_NE(phi_occurrence, model.occurrences.end());
    const auto stable_phi = stable_node_reference(
        model, static_cast<std::uint32_t>(std::distance(model.occurrences.begin(), phi_occurrence)));
    ASSERT_TRUE(stable_phi) << stable_phi.error().message;
    EXPECT_LT(model.statistics.pointer_propagation_depth, 32U)
        << "The cyclic value relation must be summarized with bounded work, not recursively unfolded.";
    const auto loop_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.byte_offset == 0x08U && field.access_width_bytes == 4U &&
               field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index == 0U;
    });
    ASSERT_NE(loop_field, model.fields.end())
        << "The field read before the stride update must remain attached to the loop-carried object view.";
    EXPECT_EQ(loop_field->strength, SemanticEvidenceStrength::unknown)
        << "A widened loop path cannot promote an exact field offset into MUST execution evidence.";
    EXPECT_FALSE(model.complete)
        << "The unknown loop path must be visible as an incomplete model frontier.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "field_guard_unresolved";
    }));
    loop_oracle_manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry + 2U}, 1U},
            0x08, 4U, std::nullopt, false, SemanticEvidenceStrength::unknown},
    };
    loop_oracle_manifest.relations = {
        FixtureExpectedRelation{
            FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, pointer_phi->inputs[0]},
            FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, pointer_phi->id},
            SemanticRelationKind::phi_alternative, FixtureOracleCertainty::must,
            SemanticEvidenceStrength::may, false, SemanticTransformationKind::phi_alternative},
        FixtureExpectedRelation{
            FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, pointer_phi->inputs[1]},
            FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, pointer_phi->id},
            SemanticRelationKind::phi_alternative, FixtureOracleCertainty::must,
            SemanticEvidenceStrength::may, false, SemanticTransformationKind::phi_alternative},
        FixtureExpectedRelation{
            FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, pointer_phi->id},
            FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, advanced_pointer->id},
            SemanticRelationKind::same_object, FixtureOracleCertainty::must_not},
    };
    loop_oracle_manifest.frontiers = {
        FixtureExpectedFrontier{"field_guard_unresolved", input.function.key},
    };
    verify_fixture_semantic_manifest(loop_oracle_manifest, model, raw_machine_functions);

    // Portable graph reload allocates a fresh service graph revision, while the content-qualified PHI identity must
    // stay reusable because the function digest hashes canonical operations and CFG records without walking SSA.
    const auto graph_snapshot = global_dfg->save_portable_snapshot();
    ASSERT_TRUE(graph_snapshot) << graph_snapshot.error().message;
    auto reloaded_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    ASSERT_TRUE(reloaded_global_dfg->load_portable_snapshot(*graph_snapshot));
    auto reloaded_semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto reloaded_model = reloaded_semantic_service->build(
        *reloaded_global_dfg, "stress-loop-carried-pointer-v1");
    ASSERT_TRUE(reloaded_model) << reloaded_model.error().message;
    EXPECT_EQ((*reloaded_model)->functions.front().function_content_id,
              model.functions.front().function_content_id);
    EXPECT_EQ((*reloaded_model)->model_id, model.model_id)
        << "A PHI cycle must not make durable identity depend on recursive value hashing or process-local revisions.";
    const auto reloaded_phi = reloaded_semantic_service->explain(**reloaded_model, *stable_phi);
    ASSERT_TRUE(reloaded_phi) << reloaded_phi.error().message;
    EXPECT_TRUE(reloaded_phi->source_present)
        << "A stable reference to the loop PHI must resolve after a fresh service reload.";

    const std::vector<SemanticReportFunction> report_functions{{
        input, *graph,
        "struct FxRecord { unsigned int value_0x08; unsigned char padding[4]; };\n"
        "void scan(FxRecord *records, unsigned long long count) {\n"
        "    while (count != 0) {\n"
        "        observe32(records->value_0x08);\n"
        "        records = (FxRecord *)((unsigned char *)records + 0x10);\n"
        "        --count;\n"
        "    }\n"
        "}"}};
    verify_semantic_reports(*global_dfg, "LoopCarriedPointerPhiKeepsFieldEvidenceAndTerminates",
                            "A loop carries a record pointer through an exact back-edge PHI, reads a field at +0x08, "
                            "and advances the pointer by a machine-observed 0x10-byte stride.",
                            report_functions,
                            model,
                            {"The Global DFG has a two-input pointer PHI with distinct entry and loop-back CFG edges.",
                             "The loop may diverge, so post-dominance is marked incomplete.",
                             "The +0x08 four-byte memory read remains visible in the bounded semantic model."},
                            {"The repeated address pattern is compatible with a record array of stride 0x10."},
                            {"The layout does not prove a source-language class or allocation strategy."});
}

/// Verifies one receiver PHI retains an entry alternative and two different loop back-edge definitions.
/// The arms use different pointer strides, so merging them as one exact object identity would overstate the machine
/// evidence even though both paths read the same offset in the loop header.
TEST(ClassRecoveryStress, MultipleBackedgePointerPhiPreservesEveryEdgeAlternative) {
    constexpr std::uint64_t entry = 0x931800U;
    auto input = multiple_backedge_object_fixture(entry);
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    input.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;
    const auto pointer_phi = std::ranges::find_if((*graph)->values, [](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::phi &&
               value.storage == std::optional<StorageLocation>{storage("register", 0x08U, 8U)};
    });
    ASSERT_NE(pointer_phi, (*graph)->values.end()) << "The loop header must merge the receiver's incoming state.";
    ASSERT_EQ(pointer_phi->inputs.size(), 3U)
        << "The receiver state consists of the initial entry value and two independent loop back edges.";
    ASSERT_EQ(pointer_phi->phi_incoming_edges.size(), pointer_phi->inputs.size());

    std::vector<GlobalDfgId> advanced_pointers;
    std::vector<std::uint64_t> backedge_strides;
    for (std::size_t slot = 0U; slot < pointer_phi->phi_incoming_edges.size(); ++slot) {
        const auto incoming_edge_id = pointer_phi->phi_incoming_edges[slot];
        const auto incoming_edge = std::ranges::find((*graph)->cfg_edges, incoming_edge_id,
                                                     &GlobalDfgCfgEdge::id);
        ASSERT_NE(incoming_edge, (*graph)->cfg_edges.end())
            << "Every PHI operand must keep its exact incoming edge occurrence.";
        if (!incoming_edge->is_back_edge)
            continue;

        const auto backedge_value = std::ranges::find((*graph)->values, pointer_phi->inputs[slot],
                                                      &GlobalDfgValue::id);
        ASSERT_NE(backedge_value, (*graph)->values.end());
        ASSERT_TRUE(backedge_value->defining_operation);
        const auto copy = std::ranges::find((*graph)->operations, *backedge_value->defining_operation,
                                            &GlobalDfgOperation::id);
        ASSERT_NE(copy, (*graph)->operations.end());
        ASSERT_EQ(copy->low_pcode.opcode, PcodeOpcode::copy);
        ASSERT_EQ(copy->inputs.size(), 1U);
        const auto advanced = std::ranges::find((*graph)->values, copy->inputs.front(), &GlobalDfgValue::id);
        ASSERT_NE(advanced, (*graph)->values.end());
        ASSERT_TRUE(advanced->defining_operation);
        const auto update = std::ranges::find((*graph)->operations, *advanced->defining_operation,
                                              &GlobalDfgOperation::id);
        ASSERT_NE(update, (*graph)->operations.end());
        ASSERT_EQ(update->low_pcode.opcode, PcodeOpcode::int_add);
        ASSERT_EQ(update->inputs.size(), 2U);
        EXPECT_EQ(update->inputs.front(), pointer_phi->id)
            << "Each loop arm must derive from the joined receiver state, not an unrelated entry register.";
        ASSERT_EQ(update->low_pcode.inputs.size(), 2U);
        backedge_strides.push_back(update->low_pcode.inputs[1].offset);
        advanced_pointers.push_back(advanced->id);
    }
    std::ranges::sort(backedge_strides);
    EXPECT_EQ(backedge_strides, (std::vector<std::uint64_t>{0x10U, 0x20U}));
    ASSERT_EQ(advanced_pointers.size(), 2U);
    EXPECT_EQ(std::ranges::count_if(pointer_phi->phi_incoming_edges, [&](GlobalDfgId edge_id) {
                  const auto edge = std::ranges::find((*graph)->cfg_edges, edge_id, &GlobalDfgCfgEdge::id);
                  return edge != (*graph)->cfg_edges.end() && edge->is_back_edge;
              }), 2);

    FixtureOracleManifest manifest;
    manifest.case_id = "multiple-backedge-receiver-phi";
    manifest.plan_case_id = "S1.3";
    manifest.abi_profile_id = (**profile_result).id;
    manifest.pointer_width_bits = 64U;
    manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry + 2U}, 1U},
            4U, false, 0x08, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
    };
    manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry + 2U}, 1U},
            0x08, 4U, std::nullopt, false, SemanticEvidenceStrength::unknown},
    };
    for (const auto input_id : pointer_phi->inputs) {
        manifest.relations.push_back(FixtureExpectedRelation{
            FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, input_id},
            FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, pointer_phi->id},
            SemanticRelationKind::phi_alternative, FixtureOracleCertainty::must,
            SemanticEvidenceStrength::may, false, SemanticTransformationKind::phi_alternative});
    }
    for (const auto advanced_pointer : advanced_pointers) {
        manifest.relations.push_back(FixtureExpectedRelation{
            FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, pointer_phi->id},
            FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, advanced_pointer},
            SemanticRelationKind::same_object, FixtureOracleCertainty::must_not});
    }
    manifest.frontiers = {FixtureExpectedFrontier{"field_guard_unresolved", input.function.key}};

    const std::vector<FixtureOracleFunctionGraph> raw_functions{{input.function.key, *graph}};
    ASSERT_TRUE(verify_fixture_machine_manifest(manifest, raw_functions));
    const auto model_result = semantic_service->build(*global_dfg, "stress-multiple-backedge-phi-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto phi_occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
        return occurrence.function_index == 0U && occurrence.kind == SemanticNodeKind::value &&
               occurrence.local_id == pointer_phi->id;
    });
    ASSERT_NE(phi_occurrence, model.occurrences.end());
    const auto field = std::ranges::find_if(model.fields, [](const SemanticFieldObservation& candidate) {
        return candidate.byte_offset == 0x08 && candidate.access_width_bytes == 4U;
    });
    ASSERT_NE(field, model.fields.end())
        << "The loop-header LOAD remains visible even when its receiver has multiple back-edge sources.";
    EXPECT_EQ(field->strength, SemanticEvidenceStrength::unknown)
        << "Loop alternatives remain conservative instead of becoming unconditional field certainty.";
    EXPECT_LT(model.statistics.pointer_propagation_depth, 32U)
        << "The receiver cycle must converge under bounded abstract propagation.";
    for (const auto advanced_pointer : advanced_pointers) {
        const auto advanced_occurrence = std::ranges::find_if(
            model.occurrences, [&](const SemanticOccurrence& occurrence) {
                return occurrence.function_index == 0U && occurrence.kind == SemanticNodeKind::value &&
                       occurrence.local_id == advanced_pointer;
            });
        ASSERT_NE(advanced_occurrence, model.occurrences.end());
        const auto phi_index = static_cast<std::uint32_t>(std::distance(model.occurrences.begin(), phi_occurrence));
        const auto advanced_index = static_cast<std::uint32_t>(
            std::distance(model.occurrences.begin(), advanced_occurrence));
        EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
            return relation.kind == SemanticRelationKind::same_object &&
                   relation.strength == SemanticEvidenceStrength::must &&
                   ((relation.source_occurrence == phi_index && relation.destination_occurrence == advanced_index) ||
                    (relation.source_occurrence == advanced_index && relation.destination_occurrence == phi_index));
        })) << "A computed stride update must not be reported as an exact same-object transfer.";
    }
    verify_fixture_semantic_manifest(manifest, model, raw_functions);

    const std::vector<SemanticReportFunction> report_functions{{
        input, *graph,
        "struct FxRecord { unsigned int value_0x08; unsigned char padding[4]; };\n"
        "void scan(FxRecord *current, unsigned long long count, bool alternate) {\n"
        "    while (count != 0) {\n"
        "        observe32(current->value_0x08);\n"
        "        current = (FxRecord *)((unsigned char *)current + (alternate ? 0x20 : 0x10));\n"
        "        --count;\n"
        "    }\n"
        "}"}};
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{{
        input.function.key, pointer_phi->id, false, (*graph)->graph_version}};
    verify_semantic_reports(
        *global_dfg, "MultipleBackedgePointerPhiPreservesEveryEdgeAlternative",
        "The receiver PHI has one entry input and two guarded loop back edges. The paths advance by different strides "
        "while reading the same field offset, so traversal and type evidence must preserve all three edge slots.",
        report_functions, model,
        {"The receiver PHI retains the entry value and both exact back-edge occurrences.",
         "The two back-edge updates preserve their distinct +0x10 and +0x20 address computations.",
         "The loop-header four-byte read at +0x08 remains attached to the joined receiver view.",
         "The PHI traversal shows both cyclic paths and remains bounded."},
        {"Both loop arms observe a compatible field at byte offset +0x08."},
        {"The two stride-updated pointers are exact copies of the PHI receiver.",
         "A shared field offset proves that the entry and back-edge pointer values identify one object."},
        {}, traversal_origins);
}

/// Verifies duplicate CFG edges are retained as separate PHI slots even when they carry the same SSA object value.
/// This prevents a block-predecessor set from silently replacing the graph's ordered edge-occurrence contract.
TEST(ClassRecoveryStress, ParallelPhiEdgesRemainDistinctWithoutInventingObjectAlternatives) {
    constexpr std::uint64_t entry = 0x932000U;
    auto input = parallel_edge_owner_fixture(entry);
    const auto selected = storage("unique", entry + 0x100U, 8U);
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    input.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;
    const auto phi = std::ranges::find_if((*graph)->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::phi && value.storage == selected;
    });
    ASSERT_NE(phi, (*graph)->values.end())
        << "The join must materialize a PHI for the two incoming edge occurrences.";
    ASSERT_EQ(phi->inputs.size(), 2U);
    ASSERT_EQ(phi->phi_incoming_edges.size(), 2U);
    EXPECT_EQ(phi->inputs[0], phi->inputs[1])
        << "Both branch outcomes carry the same reaching definition because no write separates the parallel edges.";
    EXPECT_NE(phi->phi_incoming_edges[0], phi->phi_incoming_edges[1]);
    const auto first_edge = std::ranges::find((*graph)->cfg_edges, phi->phi_incoming_edges[0],
                                              &GlobalDfgCfgEdge::id);
    const auto second_edge = std::ranges::find((*graph)->cfg_edges, phi->phi_incoming_edges[1],
                                               &GlobalDfgCfgEdge::id);
    ASSERT_NE(first_edge, (*graph)->cfg_edges.end());
    ASSERT_NE(second_edge, (*graph)->cfg_edges.end());
    EXPECT_EQ(first_edge->source, second_edge->source);
    EXPECT_EQ(first_edge->destination, second_edge->destination);
    EXPECT_NE(first_edge->outgoing_ordinal, second_edge->outgoing_ordinal);
    EXPECT_NE(first_edge->predicate, second_edge->predicate);

    FixtureOracleManifest parallel_phi_manifest;
    parallel_phi_manifest.case_id = "parallel-phi-edge-occurrences-same-value";
    parallel_phi_manifest.abi_profile_id = (**profile_result).id;
    parallel_phi_manifest.pointer_width_bits = 64U;
    parallel_phi_manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry + 2U}, 1U},
            4U, false, 0x08, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
    };
    const std::vector<FixtureOracleFunctionGraph> raw_machine_functions{{input.function.key, *graph}};
    ASSERT_TRUE(verify_fixture_machine_manifest(parallel_phi_manifest, raw_machine_functions));

    const auto model_result = semantic_service->build(*global_dfg, "stress-parallel-phi-edges-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto manifest = std::ranges::find_if(model.functions, [&](const auto& function) {
        return function.function == input.function.key;
    });
    ASSERT_NE(manifest, model.functions.end());
    const auto function_index = static_cast<std::uint32_t>(manifest - model.functions.begin());
    const auto phi_occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
        return occurrence.function_index == function_index && occurrence.kind == SemanticNodeKind::value &&
               occurrence.local_id == phi->id;
    });
    ASSERT_NE(phi_occurrence, model.occurrences.end());
    const auto phi_index = static_cast<std::uint32_t>(phi_occurrence - model.occurrences.begin());
    std::set<std::uint32_t> source_occurrences;
    std::set<std::uint32_t> phi_contexts;
    for (const auto& relation : model.relations) {
        if (relation.kind != SemanticRelationKind::phi_alternative ||
            relation.destination_occurrence != phi_index)
            continue;
        source_occurrences.insert(relation.source_occurrence);
        phi_contexts.insert(relation.context_id);
    }
    EXPECT_EQ(source_occurrences.size(), 1U)
        << "Duplicate routes to one value must not be misreported as two runtime object candidates.";
    EXPECT_EQ(phi_contexts.size(), 2U)
        << "Distinct predecessor edge occurrences remain separately inspectable at the semantic layer.";
    const auto parallel_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field_observation) {
        return field_observation.byte_offset == 0x08 && field_observation.access_width_bytes == 4U;
    });
    ASSERT_NE(parallel_field, model.fields.end());
    EXPECT_EQ(parallel_field->strength, SemanticEvidenceStrength::must)
        << "Both parallel edge outcomes reach the field load, so its closed-context evidence is exhaustive.";
    parallel_phi_manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry + 2U}, 1U},
            0x08, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
    };
    parallel_phi_manifest.relations = {
        FixtureExpectedRelation{
            FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, phi->inputs[0]},
            FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, phi->id},
            SemanticRelationKind::phi_alternative, FixtureOracleCertainty::must,
            SemanticEvidenceStrength::may, false, SemanticTransformationKind::phi_alternative},
    };
    verify_fixture_semantic_manifest(parallel_phi_manifest, model, raw_machine_functions);

    const std::vector<SemanticReportFunction> report_functions{{
        input, *graph,
        "struct FxOwner { unsigned int value_0x08; };\n"
        "unsigned int read_after_parallel_edges(FxOwner *p, unsigned long long selector) {\n"
        "    if (selector == 0) { } else { }\n"
        "    return p->value_0x08;\n"
        "}"}};
    verify_semantic_reports(*global_dfg, "ParallelPhiEdgesRemainDistinctWithoutInventingObjectAlternatives",
                            "A conditional branch has taken and fallthrough edges to the same join. The SSA value "
                            "is identical on both edges, but the edge occurrences and their guards remain distinct.",
                            report_functions,
                            model,
                            {"Two distinct CFG edge IDs have the same source and destination blocks.",
                             "The PHI has two ordered edge slots containing the same reaching SSA value.",
                             "The common +0x08 field observation is retained."},
                            {"The field access is compatible with a record member at +0x08."},
                            {"Parallel control-flow edges do not establish two object allocations or two types."});
}

/// Verifies a pointer stored in a global slot by one function reaches a pointee field read in another function.
/// The absolute global slot and the pointed-to allocation are separate storage identities and must not be merged.
TEST(ClassRecoveryStress, GlobalPointerSlotTransfersObjectProvenanceAcrossFunctions) {
    constexpr std::uint64_t global_slot_address = 0xA00000U;
    constexpr std::uint64_t writer_entry = 0x940000U;
    constexpr std::uint64_t reader_entry = 0x941000U;
    const auto global_slot = storage("const", global_slot_address, 8U);
    auto writer = function_input("global_pointer_writer", "ram", writer_entry, {
        instruction("global_pointer_writer", Address{AddressSpaceId{"ram"}, writer_entry}, {
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), global_slot, storage("register", 0x08U, 8U)},
                      memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    const auto loaded_pointer = storage("unique", reader_entry + 0x100U, 8U);
    const auto field_address = storage("unique", reader_entry + 0x108U, 8U);
    const auto loaded_field = storage("unique", reader_entry + 0x110U, 4U);
    auto reader = function_input("global_pointer_reader", "ram", reader_entry, {
        instruction("global_pointer_reader", Address{AddressSpaceId{"ram"}, reader_entry}, {
            operation(PcodeOpcode::load, loaded_pointer,
                      {storage("const", 1U, 8U), global_slot}, memory_space("ram")),
            operation(PcodeOpcode::int_add, field_address,
                      {loaded_pointer, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, loaded_field,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    writer.calling_convention_profile = **profile_result;
    reader.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto writer_graph = global_dfg->build_function(writer);
    ASSERT_TRUE(writer_graph) << writer_graph.error().message;
    const auto reader_graph = global_dfg->build_function(reader);
    ASSERT_TRUE(reader_graph) << reader_graph.error().message;
    const auto* writer_input = find_value(**writer_graph, GlobalDfgValueKind::local_entry,
                                          storage("register", 0x08U, 8U));
    ASSERT_NE(writer_input, nullptr);
    const auto global_load = std::ranges::find_if((*reader_graph)->memory_accesses,
                                                  [](const GlobalDfgMemoryAccess& access) {
        return !access.is_write && access.normalized_base ==
                                       std::optional<StorageLocation>{storage("const", global_slot_address, 8U)};
    });
    ASSERT_NE(global_load, (*reader_graph)->memory_accesses.end());
    ASSERT_TRUE(global_load->content_value);

    const auto raw_slice = global_dfg->forward_slice(GlobalDfgSliceOrigin{
        writer.function.key, writer_input->id, false, (*writer_graph)->graph_version});
    const auto reader_global_load_operation = global_load->operation;
    EXPECT_TRUE(std::ranges::any_of(raw_slice.edges, [&](const GlobalDfgSliceEdge& edge) {
        return edge.kind == GlobalDfgEdgeKind::global_memory_content &&
               edge.dependent.function == reader.function.key &&
               edge.dependent.id == reader_global_load_operation;
    })) << "The authoritative slice must cross the shared global-memory vertex to the reader LOAD.";

    const auto model_result = semantic_service->build(*global_dfg, "stress-global-pointer-slot-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto source_manifest = std::ranges::find_if(model.functions, [&](const auto& function) {
        return function.function == writer.function.key;
    });
    const auto destination_manifest = std::ranges::find_if(model.functions, [&](const auto& function) {
        return function.function == reader.function.key;
    });
    ASSERT_NE(source_manifest, model.functions.end());
    ASSERT_NE(destination_manifest, model.functions.end());
    const auto source_index = static_cast<std::uint32_t>(source_manifest - model.functions.begin());
    const auto destination_index = static_cast<std::uint32_t>(destination_manifest - model.functions.begin());
    const auto source_occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
        return occurrence.function_index == source_index && occurrence.kind == SemanticNodeKind::value &&
               occurrence.local_id == writer_input->id;
    });
    const auto destination_occurrence = std::ranges::find_if(
        model.occurrences, [&](const SemanticOccurrence& occurrence) {
            return occurrence.function_index == destination_index && occurrence.kind == SemanticNodeKind::value &&
                   occurrence.local_id == *global_load->content_value;
        });
    ASSERT_NE(source_occurrence, model.occurrences.end());
    ASSERT_NE(destination_occurrence, model.occurrences.end());
    const auto source_index_value = static_cast<std::uint32_t>(source_occurrence - model.occurrences.begin());
    const auto destination_index_value = static_cast<std::uint32_t>(destination_occurrence - model.occurrences.begin());
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.source_occurrence == source_index_value &&
               relation.destination_occurrence == destination_index_value &&
               (relation.kind == SemanticRelationKind::exact_bits ||
                relation.kind == SemanticRelationKind::computed_dependency);
    })) << "The semantic index must persist the Global DFG's cross-function global-memory transfer.";
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_object &&
               relation.source_occurrence == source_index_value &&
               relation.destination_occurrence == destination_index_value;
    })) << "Pointer interpretation at the field access must propagate back through the global-slot relation.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field_observation) {
        return field_observation.byte_offset == 0x08 && field_observation.access_width_bytes == 4U &&
               field_observation.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field_observation.operation_occurrence].function_index == destination_index;
    })) << "The reader's +0x08 field remains attached to the pointer value recovered from the global slot.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "no_caller_for_implicit_entry";
    })) << "The writer is a root-level fixture function, so its stored pointer input has no modeled caller.";

    const std::vector<SemanticReportFunction> report_functions{{
        writer, *writer_graph,
        "struct FxTarget { unsigned int value_0x08; };\n"
        "FxTarget *shared_target;\n"
        "void publish(FxTarget *p) { shared_target = p; }"}, {
        reader, *reader_graph,
        "struct FxTarget { unsigned int value_0x08; };\n"
        "extern FxTarget *shared_target;\n"
        "unsigned int consume(void) { return shared_target->value_0x08; }"}};
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{{
        writer.function.key, writer_input->id, false, (*writer_graph)->graph_version}};
    verify_semantic_reports(*global_dfg, "GlobalPointerSlotTransfersObjectProvenanceAcrossFunctions",
                            "One function stores an object pointer into an absolute global slot; another loads that "
                            "pointer and reads a field from its pointee.",
                            report_functions,
                            model,
                            {"Global DFG value flow connects the writer's pointer input to the reader's global LOAD.",
                             "The reader field is observed at +0x08 with a four-byte access width.",
                             "Pointer identity propagates through the shared global slot with its may certainty."},
                            {"The global slot stores a pointer compatible with FxTarget."},
                            {"The global address is a storage slot and is not the identity of the pointed-to object."},
                            {}, traversal_origins,
                            {"A forward slice from the writer's RCX entry crosses the shared global-memory vertex "
                             "and reaches the reader's absolute LOAD. The route remains may because global memory "
                             "execution order and competing aliases are not closed."});
}

/// Verifies two independent global-slot writers stay alternative object sources when a third function reads the slot.
/// A shared read can may-alias either source, but the unknown write order must not collapse the source allocations.
TEST(ClassRecoveryStress, GlobalSlotWriterAlternativesRemainMayAndSeparate) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t global_slot_address = 0xA10000U;
    constexpr std::uint64_t first_writer_entry = 0x950000U;
    constexpr std::uint64_t second_writer_entry = 0x951000U;
    constexpr std::uint64_t reader_entry = 0x952000U;
    const auto global_slot = storage("const", global_slot_address, 8U);

    // Each writer uses a different ABI input and has no call-order relation to the other writer.
    auto first_writer = function_input("global_slot_writer_A", "ram", first_writer_entry, {
        instruction("global_slot_writer_A", Address{AddressSpaceId{"ram"}, first_writer_entry}, {
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), global_slot, storage("register", 0x08U, 8U)},
                      memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    auto second_writer = function_input("global_slot_writer_B", "ram", second_writer_entry, {
        instruction("global_slot_writer_B", Address{AddressSpaceId{"ram"}, second_writer_entry}, {
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), global_slot, storage("register", 0x10U, 8U)},
                      memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    const auto loaded_pointer = storage("unique", reader_entry + 0x100U, 8U);
    const auto field_address = storage("unique", reader_entry + 0x108U, 8U);
    const auto loaded_field = storage("unique", reader_entry + 0x110U, 4U);
    auto reader = function_input("global_slot_reader", "ram", reader_entry, {
        instruction("global_slot_reader", Address{AddressSpaceId{"ram"}, reader_entry}, {
            operation(PcodeOpcode::load, loaded_pointer,
                      {storage("const", 1U, 8U), global_slot}, memory_space("ram")),
            operation(PcodeOpcode::int_add, field_address,
                      {loaded_pointer, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, loaded_field,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    first_writer.calling_convention_profile = **profile_result;
    second_writer.calling_convention_profile = **profile_result;
    reader.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto first_graph = global_dfg->build_function(first_writer);
    ASSERT_TRUE(first_graph) << first_graph.error().message;
    const auto second_graph = global_dfg->build_function(second_writer);
    ASSERT_TRUE(second_graph) << second_graph.error().message;
    const auto reader_graph = global_dfg->build_function(reader);
    ASSERT_TRUE(reader_graph) << reader_graph.error().message;
    const auto* first_input = find_value(**first_graph, GlobalDfgValueKind::local_entry,
                                         storage("register", 0x08U, 8U));
    const auto* second_input = find_value(**second_graph, GlobalDfgValueKind::local_entry,
                                          storage("register", 0x10U, 8U));
    ASSERT_NE(first_input, nullptr);
    ASSERT_NE(second_input, nullptr);
    const auto global_load = std::ranges::find_if((*reader_graph)->memory_accesses,
                                                  [&](const GlobalDfgMemoryAccess& access) {
        return !access.is_write && access.normalized_base ==
                                       std::optional<StorageLocation>{storage("const", global_slot_address, 8U)};
    });
    ASSERT_NE(global_load, (*reader_graph)->memory_accesses.end());
    ASSERT_TRUE(global_load->content_value);
    const auto reader_load_operation = global_load->operation;

    // Each writer's bounded slice must independently reach the same exact reader LOAD through global memory.
    const auto first_slice = global_dfg->forward_slice(GlobalDfgSliceOrigin{
        first_writer.function.key, first_input->id, false, (*first_graph)->graph_version});
    const auto second_slice = global_dfg->forward_slice(GlobalDfgSliceOrigin{
        second_writer.function.key, second_input->id, false, (*second_graph)->graph_version});
    const auto reaches_reader_load = [&](const GlobalDfgSliceResult& slice) {
        return std::ranges::any_of(slice.edges, [&](const GlobalDfgSliceEdge& edge) {
            return edge.kind == GlobalDfgEdgeKind::global_memory_content &&
                   edge.dependent.function == reader.function.key &&
                   edge.dependent.id == reader_load_operation && edge.dependent.is_operation;
        });
    };
    EXPECT_TRUE(reaches_reader_load(first_slice));
    EXPECT_TRUE(reaches_reader_load(second_slice));

    const auto model_result = semantic_service->build(*global_dfg, "stress-global-slot-alternatives-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto captured_spans = spans.spans();
    const auto flow_key_release = std::ranges::find(
        captured_spans, "class_recovery.release_consumed_flow_relation_keys",
        &telemetry::CapturedSpanRecord::name);
    const auto memory_projection = std::ranges::find(
        captured_spans, "class_recovery.memory_state_projection", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(flow_key_release, captured_spans.end());
    ASSERT_NE(memory_projection, captured_spans.end());
    EXPECT_LT(std::ranges::distance(captured_spans.begin(), flow_key_release),
              std::ranges::distance(captured_spans.begin(), memory_projection))
        << "Flow-relation deduplication keys end after packed/global transfer construction and before later memory analysis.";
    const auto release_metric = [&](std::string_view key) {
        return std::ranges::find(flow_key_release->attributes, key, &telemetry::Field::key);
    };
    const auto released_key_rows = release_metric("class_recovery.flow_relation_key_release.row_count");
    ASSERT_NE(released_key_rows, flow_key_release->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&released_key_rows->value), nullptr);
    EXPECT_GT(*std::get_if<std::int64_t>(&released_key_rows->value), 0)
        << "The shared global-slot transfers must exercise the relation-key deduplication index.";
    const auto remaining_key_rows = release_metric(
        "class_recovery.flow_relation_key_release.remaining_row_count");
    ASSERT_NE(remaining_key_rows, flow_key_release->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&remaining_key_rows->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&remaining_key_rows->value), 0);
    const auto estimated_key_bytes = release_metric(
        "class_recovery.flow_relation_key_release.estimated_capacity_bytes");
    ASSERT_NE(estimated_key_bytes, flow_key_release->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&estimated_key_bytes->value), nullptr);
    EXPECT_GT(*std::get_if<std::int64_t>(&estimated_key_bytes->value), 0);
    const auto last_key_consumer = release_metric("class_recovery.flow_relation_key_release.last_consumer");
    ASSERT_NE(last_key_consumer, flow_key_release->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&last_key_consumer->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&last_key_consumer->value), "global_memory_transfer_indexing");
    const auto flow_key_release_log = std::ranges::find_if(
        logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
            return log.component == "class_recovery" &&
                   log.message == "Released consumed flow-relation deduplication keys";
        });
    ASSERT_NE(flow_key_release_log, logs.logs().end());
    const auto logged_key_rows = std::ranges::find(
        flow_key_release_log->fields, "row_count", &telemetry::Field::key);
    ASSERT_NE(logged_key_rows, flow_key_release_log->fields.end());
    ASSERT_NE(std::get_if<std::int64_t>(&logged_key_rows->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&logged_key_rows->value),
              *std::get_if<std::int64_t>(&released_key_rows->value));
    const auto logged_remaining_key_rows = std::ranges::find(
        flow_key_release_log->fields, "remaining_row_count", &telemetry::Field::key);
    ASSERT_NE(logged_remaining_key_rows, flow_key_release_log->fields.end());
    ASSERT_NE(std::get_if<std::int64_t>(&logged_remaining_key_rows->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&logged_remaining_key_rows->value), 0);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.global_memory_transfers" && span.outcome == "partial" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.global_memory_relations" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) >= 2;
               });
    })) << "The stage span must expose bounded global-transfer counts and its unknown execution-order frontier.";
    const auto manifest_index = [&](const recode::core::FunctionKey& function) {
        const auto manifest = std::ranges::find_if(model.functions, [&](const auto& row) {
            return row.function == function;
        });
        return manifest == model.functions.end()
                   ? std::numeric_limits<std::uint32_t>::max()
                   : static_cast<std::uint32_t>(manifest - model.functions.begin());
    };
    const auto first_function_index = manifest_index(first_writer.function.key);
    const auto second_function_index = manifest_index(second_writer.function.key);
    const auto reader_function_index = manifest_index(reader.function.key);
    ASSERT_NE(first_function_index, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(second_function_index, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(reader_function_index, std::numeric_limits<std::uint32_t>::max());
    const auto occurrence_for = [&](std::uint32_t function_index, GlobalDfgId local_id) {
        return std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
            return occurrence.function_index == function_index && occurrence.kind == SemanticNodeKind::value &&
                   occurrence.local_id == local_id;
        });
    };
    const auto first_occurrence = occurrence_for(first_function_index, first_input->id);
    const auto second_occurrence = occurrence_for(second_function_index, second_input->id);
    const auto destination_occurrence = occurrence_for(reader_function_index, *global_load->content_value);
    ASSERT_NE(first_occurrence, model.occurrences.end());
    ASSERT_NE(second_occurrence, model.occurrences.end());
    ASSERT_NE(destination_occurrence, model.occurrences.end());
    const auto first_index = static_cast<std::uint32_t>(first_occurrence - model.occurrences.begin());
    const auto second_index = static_cast<std::uint32_t>(second_occurrence - model.occurrences.begin());
    const auto destination_index = static_cast<std::uint32_t>(destination_occurrence - model.occurrences.begin());

    // Distinct writes produce two may routes; neither route is promoted to a must identity or a type equality.
    for (const auto source_index : {first_index, second_index}) {
        const auto transfer = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
            return relation.kind == SemanticRelationKind::exact_bits &&
                   relation.transformation == SemanticTransformationKind::memory_load &&
                   relation.source_occurrence == source_index &&
                   relation.destination_occurrence == destination_index;
        });
        ASSERT_NE(transfer, model.relations.end())
            << "Every independent writer must retain a route to the shared global LOAD.";
        EXPECT_EQ(transfer->strength, SemanticEvidenceStrength::may);
        EXPECT_NE(transfer->guard.find("global_memory_execution_context"), std::string::npos);
        EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
            return relation.kind == SemanticRelationKind::same_object && relation.strength ==
                       SemanticEvidenceStrength::may && relation.source_occurrence == source_index &&
                   relation.destination_occurrence == destination_index;
        })) << "Pointer interpretation may project each memory route as an object alternative.";
    }
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return (relation.kind == SemanticRelationKind::same_object ||
                relation.kind == SemanticRelationKind::same_type) &&
               ((relation.source_occurrence == first_index && relation.destination_occurrence == second_index) ||
                (relation.source_occurrence == second_index && relation.destination_occurrence == first_index));
    })) << "A common read of a may-written slot does not prove its independent writers are one object or type.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& observation) {
        return !observation.is_write && observation.byte_offset == 0x08 &&
               observation.access_width_bytes == 4U &&
               model.occurrences[observation.operation_occurrence].function_index == reader_function_index;
    }));
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "global_memory_order_unknown";
    }));

    const std::vector<SemanticReportFunction> report_functions{{
        first_writer, *first_graph,
        "struct FxTargetA { unsigned int value_0x08; };\n"
        "void publish_A(FxTargetA *p) { shared_target = p; }"}, {
        second_writer, *second_graph,
        "struct FxTargetB { unsigned int value_0x08; };\n"
        "void publish_B(FxTargetB *p) { shared_target = p; }"}, {
        reader, *reader_graph,
        "unsigned int consume(void) { return shared_target->value_0x08; }"}};
    verify_semantic_reports(*global_dfg, "GlobalSlotWriterAlternativesRemainMayAndSeparate",
                            "Two unrelated functions may store distinct object pointers into one global slot; a "
                            "third function reads the slot and then reads a field from whichever object was stored.",
                            report_functions,
                            model,
                            {"Both writer inputs reach the reader LOAD through separate may memory routes.",
                             "The reader retains the +0x08 four-byte field observation."},
                            {"The current global slot value may point to either writer's object."},
                            {"The two writer inputs are one proven object or one proven type.",
                             "Either writer is the uniquely last write at the reader."},
                            {},
                            {{first_writer.function.key, first_input->id, false, (*first_graph)->graph_version},
                             {second_writer.function.key, second_input->id, false, (*second_graph)->graph_version}},
                            {"Two independent forward slices reach the same reader LOAD through the shared global "
                             "memory vertex. Their writer order is unknown, so each persisted route is may."});
}

/// Verifies absolute global/TLS storage shares only its address-space-qualified view while stack frames remain
/// activation-local and dynamic realignment stays unresolved. TLS template coordinates must not prove that two
/// distinct observations share one runtime thread instance. The test also checks the public origin query, durable
/// schema migration, and rejection of malformed origin coordinates; repeated shapes ensure address roots, rather
/// than source labels, control each positive identity and negative merge assertion.
TEST(ClassRecoveryStress, SeparatesStaticTlsAndStackStorageOrigins) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t global_base = 0xB00000U;
    constexpr std::uint64_t tls_base = 0xB00000U;
    constexpr std::uint64_t global_reader_entry = 0xA20000U;
    constexpr std::uint64_t global_writer_entry = 0xA20100U;
    constexpr std::uint64_t tls_reader_entry = 0xA20200U;
    constexpr std::uint64_t tls_writer_entry = 0xA20300U;
    constexpr std::uint64_t stack_writer_entry = 0xA20400U;
    constexpr std::uint64_t stack_reader_entry = 0xA20500U;
    constexpr std::uint64_t realigned_stack_entry = 0xA20600U;
    constexpr std::uint64_t tls_call_reader_entry = 0xA20700U;
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;
    const auto stack_effects = stack_frame_effect_profile(profile);

    // Global and TLS slots have identical numeric addresses but different machine data spaces and lifetimes.
    std::vector<GlobalDfgFunctionInput> inputs;
    inputs.push_back(absolute_storage_field("absolute_global_slot_reader", global_reader_entry, "ram",
                                            global_base, 0U, false, profile));
    inputs.push_back(absolute_storage_field("absolute_global_slot_writer", global_writer_entry, "ram",
                                            global_base, 0U, true, profile));
    inputs.push_back(absolute_storage_field("tls_slot_reader", tls_reader_entry, "tls",
                                            tls_base, 0U, false, profile));
    inputs.push_back(absolute_storage_field("tls_slot_writer", tls_writer_entry, "tls",
                                            tls_base, 0U, true, profile));
    inputs.push_back(stack_frame_field("stack_frame_flags_writer", stack_writer_entry, true, 4U,
                                       profile, stack_effects));
    inputs.push_back(stack_frame_field("stack_frame_flags_reader", stack_reader_entry, false, 4U,
                                       profile, stack_effects));
    inputs.push_back(dynamically_realigned_stack_field("dynamically_realigned_stack_reader",
                                                       realigned_stack_entry, profile, stack_effects));
    auto tls_call_reader = function_input("tls_template_call_reader", "ram", tls_call_reader_entry, {
        instruction("tls_template_call_reader", Address{AddressSpaceId{"ram"}, tls_call_reader_entry}, {
            operation(PcodeOpcode::call, std::nullopt, {storage("const", tls_writer_entry, 8U)}),
            operation(PcodeOpcode::load, storage("unique", tls_call_reader_entry + 0x100U, 8U),
                      {storage("const", 1U, 8U), storage("const", tls_base, 8U)}, memory_space("tls")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    tls_call_reader.calling_convention_profile = profile;
    inputs.push_back(std::move(tls_call_reader));

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_batch = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_batch) << graph_batch.error().message;
    ASSERT_EQ(graph_batch->size(), inputs.size());
    std::vector<SemanticReportFunction> report_functions;
    report_functions.reserve(inputs.size());
    for (std::size_t index = 0U; index < inputs.size(); ++index) {
        ASSERT_TRUE((*graph_batch)[index]);
        report_functions.push_back(SemanticReportFunction{inputs[index], (*graph_batch)[index], {}});
        const auto& graph = *(*graph_batch)[index];
        ASSERT_EQ(graph.memory_accesses.size(), 1U);
        const auto& access = graph.memory_accesses.front();
        const bool expected_write = index == 1U || index == 3U || index == 4U;
        const auto expected_width = index == 0U || index == 2U || index == 7U ? 8U : 4U;
        const std::string_view expected_space = index == 2U || index == 3U || index == 7U ? "tls" : "ram";
        EXPECT_EQ(access.is_write, expected_write);
        EXPECT_EQ(access.size_bytes, expected_width);
        ASSERT_TRUE(access.memory_space);
        EXPECT_EQ(access.memory_space->name(), expected_space);
    }

    const auto model_result = semantic_service->build(
        *global_dfg, "stress-static-tls-stack-origins-v1",
        recode::services::class_recovery::tests::schema_migration_uncapped_build_policy());
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    ASSERT_EQ(model.fields.size(), inputs.size());

    /// Keeps one compact-table field value beside its stable model row index for multi-query checks.
    struct SelectedField final {
        /// Stable dense row index used by field-alias APIs.
        std::uint32_t row_index{};
        /// Owning field value copied for readable assertions below.
        SemanticFieldObservation observation;
    };
    std::vector<SelectedField> selected_fields;
    selected_fields.reserve(inputs.size());

    /// Resolves the single observed memory field owned by one fixture function.
    /// @param function_key Function identity naming the exact local graph to inspect.
    /// @return Stable selected row and model index, or no row when the service omitted it.
    const auto field_for_function = [&](const recode::core::FunctionKey& function_key)
        -> const SelectedField* {
        const auto function = std::ranges::find(model.functions, function_key,
                                                 &SemanticFunctionManifest::function);
        if (function == model.functions.end())
            return nullptr;
        const auto function_index = static_cast<std::uint32_t>(function - model.functions.begin());
        const auto field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& candidate) {
            return candidate.operation_occurrence < model.occurrences.size() &&
                   model.occurrences[candidate.operation_occurrence].function_index == function_index;
        });
        if (field == model.fields.end())
            return nullptr;
        const auto row_index = static_cast<std::uint32_t>(std::ranges::distance(model.fields.begin(), field));
        selected_fields.push_back(SelectedField{row_index, *field});
        return &selected_fields.back();
    };
    const auto* global_read = field_for_function(inputs[0].function.key);
    const auto* global_write = field_for_function(inputs[1].function.key);
    const auto* tls_read = field_for_function(inputs[2].function.key);
    const auto* tls_write = field_for_function(inputs[3].function.key);
    const auto* stack_write = field_for_function(inputs[4].function.key);
    const auto* stack_read = field_for_function(inputs[5].function.key);
    const auto* realigned_stack_read = field_for_function(inputs[6].function.key);
    const auto* tls_call_read = field_for_function(inputs[7].function.key);
    ASSERT_NE(global_read, nullptr);
    ASSERT_NE(global_write, nullptr);
    ASSERT_NE(tls_read, nullptr);
    ASSERT_NE(tls_write, nullptr);
    ASSERT_NE(stack_write, nullptr);
    ASSERT_NE(stack_read, nullptr);
    ASSERT_NE(realigned_stack_read, nullptr);
    ASSERT_NE(tls_call_read, nullptr);

    const auto tls_read_index = tls_read->row_index;
    const auto tls_write_index = tls_write->row_index;
    const auto tls_alias = semantic_service->query_memory_alias(model, tls_read_index, tls_write_index);
    ASSERT_TRUE(tls_alias) << (tls_alias ? std::string{} : tls_alias.error().message);
    EXPECT_EQ(tls_alias->kind, SemanticMemoryAliasKind::may_alias)
        << "Equal TLS-template coordinates can name different per-thread instances without a thread binding.";
    EXPECT_FALSE(tls_alias->overlap_bits)
        << "The template-relative overlap is only possible until both observations are tied to one thread.";
    EXPECT_FALSE(tls_alias->complete);
    EXPECT_EQ(tls_alias->reason, "tls_runtime_instance_identity_unknown");

    const auto global_read_index = global_read->row_index;
    const auto global_write_index = global_write->row_index;
    const auto global_alias = semantic_service->query_memory_alias(model, global_read_index, global_write_index);
    ASSERT_TRUE(global_alias) << (global_alias ? std::string{} : global_alias.error().message);
    EXPECT_EQ(global_alias->kind, SemanticMemoryAliasKind::must_overlap)
        << "Process-global addresses remain process-wide; only TLS needs an unknown thread-instance qualifier.";
    EXPECT_TRUE(global_alias->complete);

    const auto memory_overlay = semantic_service->create_memory_region_overlay(
        model, *global_dfg, "static-tls-stack-origin-session");
    ASSERT_TRUE(memory_overlay) << (memory_overlay ? std::string{} : memory_overlay.error().message);
    EXPECT_EQ((*memory_overlay)->source_target_snapshot_version, model.target_snapshot_version);
    ASSERT_EQ((*memory_overlay)->ranges_by_access.size(), 5U)
        << "The two exact RAM fields and three explicit TLS-template fields receive coordinates; stack stays local.";
    ASSERT_TRUE(model.object_groups[global_read->observation.owner_group].abstract_region);
    const auto& global_region = model.abstract_regions[
        *model.object_groups[global_read->observation.owner_group].abstract_region];
    ASSERT_TRUE(model.object_groups[tls_read->observation.owner_group].abstract_region);
    const auto& tls_region = model.abstract_regions[
        *model.object_groups[tls_read->observation.owner_group].abstract_region];
    const auto global_read_binding = (*memory_overlay)->ranges_by_access.find(GlobalDfgMemoryAccessRef{
        inputs[0].function.key, (*graph_batch)[0]->graph_version, (*graph_batch)[0]->memory_accesses.front().id});
    const auto global_write_binding = (*memory_overlay)->ranges_by_access.find(GlobalDfgMemoryAccessRef{
        inputs[1].function.key, (*graph_batch)[1]->graph_version, (*graph_batch)[1]->memory_accesses.front().id});
    const auto tls_read_binding = (*memory_overlay)->ranges_by_access.find(GlobalDfgMemoryAccessRef{
        inputs[2].function.key, (*graph_batch)[2]->graph_version, (*graph_batch)[2]->memory_accesses.front().id});
    const auto tls_write_binding = (*memory_overlay)->ranges_by_access.find(GlobalDfgMemoryAccessRef{
        inputs[3].function.key, (*graph_batch)[3]->graph_version, (*graph_batch)[3]->memory_accesses.front().id});
    const auto tls_call_read_binding = (*memory_overlay)->ranges_by_access.find(GlobalDfgMemoryAccessRef{
        inputs[7].function.key, (*graph_batch)[7]->graph_version, (*graph_batch)[7]->memory_accesses.front().id});
    ASSERT_NE(global_read_binding, (*memory_overlay)->ranges_by_access.end());
    ASSERT_NE(global_write_binding, (*memory_overlay)->ranges_by_access.end());
    ASSERT_NE(tls_read_binding, (*memory_overlay)->ranges_by_access.end());
    ASSERT_NE(tls_write_binding, (*memory_overlay)->ranges_by_access.end());
    ASSERT_NE(tls_call_read_binding, (*memory_overlay)->ranges_by_access.end());
    EXPECT_EQ(global_read_binding->second.region_identity, global_region.stable_identity);
    EXPECT_EQ(global_write_binding->second.region_identity, global_region.stable_identity);
    EXPECT_EQ(global_read_binding->second.byte_offset, std::optional<std::int64_t>{0});
    EXPECT_EQ(global_write_binding->second.byte_offset, std::optional<std::int64_t>{0});
    EXPECT_TRUE(global_read_binding->second.complete_single_target);
    EXPECT_TRUE(global_write_binding->second.complete_single_target);
    EXPECT_EQ(global_read_binding->second.certainty, GlobalDfgProofState::must);
    EXPECT_EQ(global_write_binding->second.certainty, GlobalDfgProofState::must);
    EXPECT_EQ(global_read_binding->second.size_bytes, 8U);
    EXPECT_EQ(global_write_binding->second.size_bytes, 4U);
    EXPECT_EQ(tls_read_binding->second.region_identity, tls_region.stable_identity);
    EXPECT_EQ(tls_write_binding->second.region_identity, tls_region.stable_identity);
    EXPECT_EQ(tls_call_read_binding->second.region_identity, tls_region.stable_identity);
    EXPECT_NE(tls_read_binding->second.region_identity, global_read_binding->second.region_identity)
        << "Equal numeric offsets in RAM and TLS must retain separate abstract-region identities.";
    EXPECT_EQ(tls_read_binding->second.byte_offset, std::optional<std::int64_t>{0});
    EXPECT_EQ(tls_write_binding->second.byte_offset, std::optional<std::int64_t>{0});
    EXPECT_EQ(tls_call_read_binding->second.byte_offset, std::optional<std::int64_t>{0});
    EXPECT_TRUE(tls_read_binding->second.complete_single_target);
    EXPECT_TRUE(tls_write_binding->second.complete_single_target);
    EXPECT_TRUE(tls_call_read_binding->second.complete_single_target);
    EXPECT_EQ(tls_read_binding->second.certainty, GlobalDfgProofState::must);
    EXPECT_EQ(tls_write_binding->second.certainty, GlobalDfgProofState::must);
    EXPECT_EQ(tls_call_read_binding->second.certainty, GlobalDfgProofState::must);
    EXPECT_EQ(tls_read_binding->second.size_bytes, 8U);
    EXPECT_EQ(tls_write_binding->second.size_bytes, 4U);
    EXPECT_EQ(tls_call_read_binding->second.size_bytes, 8U);
    EXPECT_FALSE(std::ranges::any_of((*memory_overlay)->ranges_by_access, [&](const auto& item) {
        return item.first.function == inputs[4].function.key || item.first.function == inputs[5].function.key ||
               item.first.function == inputs[6].function.key;
    })) << "Stack-frame origins have no dynamic invocation token, and dynamic alignment is unresolved, so neither "
           "can be exported as an exact cross-call coordinate.";

    // Exercise the exported row through Global DFG using a synthetic query storage that has no native address.
    const auto writer_return = std::ranges::find_if((*graph_batch)[1]->operations, [](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::return_op;
    });
    ASSERT_NE(writer_return, (*graph_batch)[1]->operations.end());
    const auto exported_store_access = std::ranges::find_if(
        (*graph_batch)[1]->memory_accesses, [&](const GlobalDfgMemoryAccess& access) {
            return access.id == global_write_binding->first.access_id;
        });
    ASSERT_NE(exported_store_access, (*graph_batch)[1]->memory_accesses.end());
    GlobalDfgLocation exported_global_query{storage("unique", 0x900U, 4U), true, AddressSpaceId{"ram"}};
    exported_global_query.semantic_memory_range = global_write_binding->second;
    GlobalDfgQueryPolicy exported_query_policy;
    exported_query_policy.expected_graph_version = (*graph_batch)[1]->graph_version;
    exported_query_policy.expected_target_snapshot_version = model.target_snapshot_version;
    exported_query_policy.memory_region_overlay = *memory_overlay;
    const auto exported_value = global_dfg->resolve_value_at(
        inputs[1].function.key,
        GlobalDfgProgramPoint{writer_return->id, GlobalDfgPointPosition::before,
                              (*graph_batch)[1]->graph_version},
        exported_global_query, exported_query_policy);
    ASSERT_TRUE(exported_value) << (exported_value ? std::string{} : exported_value.error().message);
    EXPECT_FALSE(exported_value->has_unresolved_remainder) << exported_value->incomplete_reason;
    ASSERT_EQ(exported_value->alternatives.size(), 1U);
    EXPECT_EQ(exported_value->alternatives.front().value.constant_value, 0x2aU)
        << "The real Class Recovery binding must let Global DFG match a query without a constant address.";
    EXPECT_TRUE(std::ranges::any_of(exported_value->alternatives.front().provenance,
                                   [&](const GlobalDfgNodeRef& node) {
        return node.function == inputs[1].function.key && node.id == exported_store_access->operation;
    })) << "The resolved route should retain the exact source STORE identity.";

    const auto& tls_caller_graph = *(*graph_batch)[7];
    ASSERT_EQ(tls_caller_graph.call_boundaries.size(), 1U);
    EXPECT_EQ(tls_caller_graph.call_boundaries.front().direct_target,
              std::optional<std::uint64_t>{tls_writer_entry});
    const auto tls_caller_load = std::ranges::find_if(tls_caller_graph.memory_accesses,
        [](const GlobalDfgMemoryAccess& access) { return !access.is_write; });
    ASSERT_NE(tls_caller_load, tls_caller_graph.memory_accesses.end());
    GlobalDfgLocation exported_tls_query{storage("unique", 0x904U, 4U), true, AddressSpaceId{"tls"}};
    exported_tls_query.semantic_memory_range = tls_write_binding->second;
    GlobalDfgQueryPolicy exported_tls_policy;
    exported_tls_policy.expected_graph_version = tls_caller_graph.graph_version;
    exported_tls_policy.expected_target_snapshot_version = model.target_snapshot_version;
    exported_tls_policy.memory_region_overlay = *memory_overlay;
    const auto exported_tls_value = global_dfg->resolve_value_at(
        inputs[7].function.key,
        GlobalDfgProgramPoint{tls_caller_load->operation, GlobalDfgPointPosition::before,
                              tls_caller_graph.graph_version},
        exported_tls_query, exported_tls_policy);
    ASSERT_TRUE(exported_tls_value)
        << (exported_tls_value ? std::string{} : exported_tls_value.error().message);
    EXPECT_FALSE(exported_tls_value->has_unresolved_remainder) << exported_tls_value->incomplete_reason;
    ASSERT_EQ(exported_tls_value->alternatives.size(), 1U);
    EXPECT_EQ(exported_tls_value->alternatives.front().value.constant_value, 0x2aU)
        << "A same-thread direct call must carry its exact TLS-template STORE into a synthetic region query.";
    EXPECT_TRUE(std::ranges::any_of(exported_tls_value->alternatives.front().provenance,
                                   [&](const GlobalDfgNodeRef& node) {
        return node.function == inputs[3].function.key &&
               node.id == (*graph_batch)[3]->memory_accesses.front().operation;
    })) << "The cross-call TLS value must retain the callee STORE as source provenance.";

    EXPECT_EQ(global_read->observation.byte_offset, 0);
    EXPECT_EQ(global_write->observation.byte_offset, 0);
    EXPECT_EQ(tls_read->observation.byte_offset, 0);
    EXPECT_EQ(tls_write->observation.byte_offset, 0);
    EXPECT_EQ(stack_write->observation.byte_offset, -0x20);
    EXPECT_EQ(stack_read->observation.byte_offset, -0x20);
    EXPECT_EQ(realigned_stack_read->observation.byte_offset, 0x20)
        << "The exact displacement is relative to the aligned temporary base, not entry RSP.";

    const auto global_group = global_read->observation.owner_group;
    const auto tls_group = tls_read->observation.owner_group;
    const auto stack_writer_group = stack_write->observation.owner_group;
    const auto stack_reader_group = stack_read->observation.owner_group;
    const auto realigned_stack_group = realigned_stack_read->observation.owner_group;
    EXPECT_EQ(global_write->observation.owner_group, global_group)
        << "Fields at one absolute process address aggregate across independent functions.";
    EXPECT_EQ(tls_write->observation.owner_group, tls_group)
        << "Fields at one explicit TLS slot aggregate into its per-thread storage view.";
    EXPECT_NE(global_group, tls_group)
        << "Equal numeric offsets in `ram` and `tls` are different storage origins.";
    EXPECT_NE(realigned_stack_group, global_group);
    EXPECT_NE(realigned_stack_group, tls_group);
    EXPECT_NE(stack_writer_group, stack_reader_group)
        << "Equal entry-SP-relative slots in different activations are not one runtime stack object.";
    EXPECT_NE(realigned_stack_group, stack_writer_group);
    EXPECT_NE(realigned_stack_group, stack_reader_group);
    EXPECT_TRUE(model.object_groups[realigned_stack_group].incomplete)
        << "Dynamic alignment must preserve the local field view and expose the unresolved frame origin.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const SemanticFrontier& frontier) {
        return frontier.reason == "opaque_address_root" && frontier.object_group == realigned_stack_group;
    })) << "The aligned temporary base must not be silently rebased to entry RSP.";
    ASSERT_LT(global_group, model.object_groups.size());
    ASSERT_LT(tls_group, model.object_groups.size());
    ASSERT_LT(stack_writer_group, model.object_groups.size());
    ASSERT_LT(stack_reader_group, model.object_groups.size());
    ASSERT_LT(realigned_stack_group, model.object_groups.size());
    ASSERT_TRUE(model.object_groups[global_group].origin);
    ASSERT_TRUE(model.object_groups[tls_group].origin);
    ASSERT_TRUE(model.object_groups[stack_writer_group].origin);
    ASSERT_TRUE(model.object_groups[stack_reader_group].origin);
    const std::optional<Address> expected_global_origin_address{
        Address{AddressSpaceId{"ram"}, global_base}};
    const std::optional<Address> expected_tls_origin_address{
        Address{AddressSpaceId{"tls"}, tls_base}};
    EXPECT_EQ(model.object_groups[global_group].origin->kind,
              SemanticObjectOriginKind::absolute_storage);
    EXPECT_EQ(model.object_groups[global_group].origin->address,
              expected_global_origin_address);
    EXPECT_FALSE(model.object_groups[global_group].origin->function_scope);
    EXPECT_EQ(model.object_groups[tls_group].origin->kind,
              SemanticObjectOriginKind::thread_local_storage);
    EXPECT_EQ(model.object_groups[tls_group].origin->address,
              expected_tls_origin_address);
    EXPECT_FALSE(model.object_groups[tls_group].origin->function_scope);
    EXPECT_EQ(model.object_groups[stack_writer_group].origin->kind,
              SemanticObjectOriginKind::stack_frame);
    EXPECT_EQ(model.object_groups[stack_reader_group].origin->kind,
              SemanticObjectOriginKind::stack_frame);
    EXPECT_FALSE(model.object_groups[stack_writer_group].origin->address);
    EXPECT_FALSE(model.object_groups[stack_reader_group].origin->address);
    const auto stack_writer_function = std::ranges::find(
        model.functions, inputs[4].function.key, &SemanticFunctionManifest::function);
    const auto stack_reader_function = std::ranges::find(
        model.functions, inputs[5].function.key, &SemanticFunctionManifest::function);
    ASSERT_NE(stack_writer_function, model.functions.end());
    ASSERT_NE(stack_reader_function, model.functions.end());
    EXPECT_EQ(model.object_groups[stack_writer_group].origin->function_scope,
              std::optional<std::uint32_t>{static_cast<std::uint32_t>(stack_writer_function - model.functions.begin())});
    EXPECT_EQ(model.object_groups[stack_reader_group].origin->function_scope,
              std::optional<std::uint32_t>{static_cast<std::uint32_t>(stack_reader_function - model.functions.begin())});
    EXPECT_FALSE(model.object_groups[realigned_stack_group].origin)
        << "An opaque aligned base must not receive an invented stack-frame origin.";
    const auto origin_snapshot = semantic_service->encode_snapshot(model);
    ASSERT_TRUE(origin_snapshot);
    const auto restored_origin_model = semantic_service->decode_snapshot(*origin_snapshot);
    ASSERT_TRUE(restored_origin_model);
    ASSERT_TRUE(model.object_groups.is_compacted());
    ASSERT_TRUE((*restored_origin_model)->object_groups.is_compacted());
    ASSERT_EQ((*restored_origin_model)->object_groups.size(), model.object_groups.size());
    for (std::size_t group_index = 0U; group_index < model.object_groups.size(); ++group_index)
        EXPECT_EQ((*restored_origin_model)->object_groups.get(group_index), model.object_groups.get(group_index))
            << "Snapshot round-trip must retain every compact group row and membership range.";
    EXPECT_EQ((*restored_origin_model)->object_groups[global_group].origin,
              model.object_groups[global_group].origin);
    EXPECT_EQ((*restored_origin_model)->object_groups[tls_group].origin,
              model.object_groups[tls_group].origin);
    EXPECT_EQ((*restored_origin_model)->object_groups[stack_writer_group].origin,
              model.object_groups[stack_writer_group].origin);
    EXPECT_EQ((*restored_origin_model)->object_groups[stack_reader_group].origin,
              model.object_groups[stack_reader_group].origin);
    EXPECT_FALSE((*restored_origin_model)->object_groups[realigned_stack_group].origin);
    const auto global_group_view = semantic_service->get_group(model, global_group);
    ASSERT_TRUE(global_group_view) << global_group_view.error().message;
    EXPECT_EQ(global_group_view->origin, model.object_groups[global_group].origin)
        << "Public clients must be able to query the persisted static-storage origin without scanning the model.";
    const auto stack_group_view = semantic_service->get_group(model, stack_writer_group);
    ASSERT_TRUE(stack_group_view) << stack_group_view.error().message;
    EXPECT_EQ(stack_group_view->origin, model.object_groups[stack_writer_group].origin)
        << "A function-scoped frame origin belongs in the bounded group view returned to clients.";
    const auto schema_v13_snapshot = schema_v13_snapshot_from_v17(*origin_snapshot);
    ASSERT_TRUE(schema_v13_snapshot)
        << "The schema-v13 migration fixture must remove current memory-state facts while preserving v13 origins.";
    const auto restored_v13_model = semantic_service->decode_snapshot(*schema_v13_snapshot);
    ASSERT_TRUE(restored_v13_model) << restored_v13_model.error().message;
    EXPECT_TRUE((*restored_v13_model)->memory_state_facts.empty())
        << "Schema 13 predates point-specific memory-state facts and must not fabricate them during migration.";
    EXPECT_EQ((*restored_v13_model)->object_groups[global_group].origin,
              model.object_groups[global_group].origin)
        << "Schema 13 includes the origin facts introduced in its own compatibility boundary.";
    const auto schema_v12_snapshot = schema_v12_snapshot_from_v17(*origin_snapshot);
    ASSERT_TRUE(schema_v12_snapshot)
        << "The v13 object-origin contract must preserve a valid migration path to schema 12.";
    const auto restored_v12_model = semantic_service->decode_snapshot(*schema_v12_snapshot);
    ASSERT_TRUE(restored_v12_model) << restored_v12_model.error().message;
    EXPECT_TRUE(std::ranges::all_of((*restored_v12_model)->object_groups,
                                    [](const SemanticObjectGroup& group) { return !group.origin; }))
        << "Schema 12 predates origin facts, so migration must leave origin knowledge absent.";
    auto invalid_absolute_origin = model;
    invalid_absolute_origin.object_groups.edit(global_group, [](SemanticObjectGroup& group) {
        group.origin->address.reset();
    });
    EXPECT_FALSE(semantic_service->encode_snapshot(invalid_absolute_origin))
        << "An absolute-storage origin is invalid without its address-space-qualified coordinate.";
    auto invalid_stack_origin = model;
    invalid_stack_origin.object_groups.edit(stack_writer_group, [&](SemanticObjectGroup& group) {
        group.origin->function_scope = static_cast<std::uint32_t>(model.functions.size());
    });
    EXPECT_FALSE(semantic_service->encode_snapshot(invalid_stack_origin))
        << "A stack-frame origin must name a function activation in this model generation.";
    auto unknown_origin_kind = *origin_snapshot;
    const auto first_origin = unknown_origin_kind.find("\"origin\":{");
    ASSERT_NE(first_origin, std::string::npos);
    const auto kind_property = unknown_origin_kind.find("\"kind\":", first_origin);
    ASSERT_NE(kind_property, std::string::npos);
    const auto kind_value = unknown_origin_kind.find_first_not_of(" \t", kind_property + 7U);
    ASSERT_NE(kind_value, std::string::npos);
    const auto kind_end = unknown_origin_kind.find_first_not_of("0123456789", kind_value);
    ASSERT_NE(kind_end, std::string::npos);
    unknown_origin_kind.replace(kind_value, kind_end - kind_value, "255");
    EXPECT_FALSE(semantic_service->decode_snapshot(unknown_origin_kind))
        << "A schema-v13 payload with an unknown origin kind is malformed, even when its JSON is otherwise valid.";
    EXPECT_GE(model.object_groups[global_group].root_occurrences.size(), 2U);
    EXPECT_GE(model.object_groups[tls_group].root_occurrences.size(), 2U);

    const auto global_roots = model.object_groups[global_group].root_occurrences;
    const auto tls_roots = model.object_groups[tls_group].root_occurrences;
    const auto stack_writer_roots = model.object_groups[stack_writer_group].root_occurrences;
    const auto stack_reader_roots = model.object_groups[stack_reader_group].root_occurrences;
    const auto realigned_stack_roots = model.object_groups[realigned_stack_group].root_occurrences;
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_object &&
               std::ranges::find(global_roots, relation.source_occurrence) != global_roots.end() &&
               std::ranges::find(global_roots, relation.destination_occurrence) != global_roots.end() &&
               model.occurrences[relation.source_occurrence].function_index !=
                   model.occurrences[relation.destination_occurrence].function_index;
    })) << "A process-wide static address is one object across functions.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_object &&
               std::ranges::find(tls_roots, relation.source_occurrence) != tls_roots.end() &&
               std::ranges::find(tls_roots, relation.destination_occurrence) != tls_roots.end() &&
               model.occurrences[relation.source_occurrence].function_index !=
                   model.occurrences[relation.destination_occurrence].function_index;
    })) << "TLS slots share a layout view, but a thread-independent object identity is unavailable.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_object &&
               ((std::ranges::find(global_roots, relation.source_occurrence) != global_roots.end() &&
                 std::ranges::find(tls_roots, relation.destination_occurrence) != tls_roots.end()) ||
                (std::ranges::find(tls_roots, relation.source_occurrence) != tls_roots.end() &&
                 std::ranges::find(global_roots, relation.destination_occurrence) != global_roots.end()));
    }));
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_object &&
               ((std::ranges::find(global_roots, relation.source_occurrence) != global_roots.end() &&
                 (std::ranges::find(stack_writer_roots, relation.destination_occurrence) != stack_writer_roots.end() ||
                  std::ranges::find(stack_reader_roots, relation.destination_occurrence) != stack_reader_roots.end() ||
                  std::ranges::find(realigned_stack_roots, relation.destination_occurrence) != realigned_stack_roots.end())) ||
                (std::ranges::find(global_roots, relation.destination_occurrence) != global_roots.end() &&
                 (std::ranges::find(stack_writer_roots, relation.source_occurrence) != stack_writer_roots.end() ||
                  std::ranges::find(stack_reader_roots, relation.source_occurrence) != stack_reader_roots.end() ||
                  std::ranges::find(realigned_stack_roots, relation.source_occurrence) != realigned_stack_roots.end())));
    })) << "Stack-frame accesses must not be pulled into the global object's owner view.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_type &&
               ((std::ranges::find(global_roots, relation.source_occurrence) != global_roots.end() &&
                 std::ranges::find(tls_roots, relation.destination_occurrence) != tls_roots.end()) ||
                (std::ranges::find(tls_roots, relation.source_occurrence) != tls_roots.end() &&
                 std::ranges::find(global_roots, relation.destination_occurrence) != global_roots.end()));
    })) << "A matching field signature does not establish SameType between global and TLS interpretations.";

    std::vector<std::string> source_sketches{
        "struct GlobalSlot { unsigned long long bits; };\n"
        "unsigned long long read_global_slot(void) { return global_slot.bits; }",
        "struct GlobalSlot { unsigned long long bits; };\n"
        "void write_global_slot(void) { global_slot.bits = 0x2a; }",
        "struct ThreadSlot { unsigned long long bits; };\n"
        "unsigned long long read_tls_slot(void) { return tls_slot.bits; }",
        "struct ThreadSlot { unsigned long long bits; };\n"
        "void write_tls_slot(void) { tls_slot.bits = 0x2a; }",
        "void write_stack_local(void) { unsigned int local_flags = 0x2a; }",
        "unsigned int read_another_stack_activation(void) { unsigned int local_flags = 0; return local_flags; }",
        "unsigned int read_realigned_stack_field(void) { uintptr_t aligned = align_down(current_rsp - 0x38, 16); return *(unsigned int *)(aligned + 0x20); }",
        "struct ThreadSlot { unsigned int bits; };\n"
        "void tls_slot_writer(void) { tls_slot.bits = 0x2a; }\n"
        "unsigned int tls_template_call_reader(void) {\n"
        "    tls_slot_writer();\n"
        "    return tls_slot.bits;\n"
        "}"};
    for (std::size_t index = 0U; index < report_functions.size(); ++index)
        report_functions[index].source_oracle = std::move(source_sketches[index]);
    verify_semantic_reports(
        *global_dfg, "SeparatesGlobalTlsAndStackStorageOrigins",
        "The same numeric absolute address is accessed through process-wide memory and an explicit TLS address "
        "space; matching frame-relative slots are accessed by two independent stack activations, and another stack "
        "access follows a dynamically aligned temporary base. A direct call writes the TLS template before its caller "
        "reads a four-byte subrange through an exported synthetic region coordinate. Storage-space and frame evidence control aggregation; "
        "source sketches are explanatory oracles only.",
        report_functions, model,
        {"A process-global slot read and write share one static storage owner across functions.",
         "A TLS slot read and write share one per-thread storage view, separate from process-global RAM.",
         "Three exact TLS access rows share the template region; the direct call's synthetic four-byte query resolves "
         "the callee STORE value and retains its source operation provenance.",
         "Stack accesses retain entry-SP-relative provenance and remain separated across function activations.",
         "A dynamically realigned stack read retains its +0x20 local view and an explicit opaque-origin frontier."},
        {"The global and TLS views have compatible field offsets, but no source-level SameType or class relation is "
         "proved from matching shapes."},
        {"Equal numeric global/TLS addresses are not the same storage origin.",
         "A frame-relative stack slot is not a heap object or the process-global configuration.",
         "TLS layout aggregation and template-region bindings do not prove one concrete object across threads.",
         "Dynamic stack alignment is not an exact entry-SP-relative address and cannot be merged with other frames."});

    const auto build_span = std::ranges::find_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build";
    });
    ASSERT_NE(build_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(build_span->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.memory_state_fact_count" &&
               std::holds_alternative<std::int64_t>(field.value) &&
               std::get<std::int64_t>(field.value) == 0;
    }));
    const auto overlay_span = std::ranges::find_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.create_memory_region_overlay" && span.outcome == "ok";
    });
    ASSERT_NE(overlay_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(overlay_span->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.memory_overlay.binding_count" &&
               std::holds_alternative<std::int64_t>(field.value) && std::get<std::int64_t>(field.value) == 5;
    })) << "The overlay span reports five exact RAM/TLS bindings without tagging individual storage identities.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.resolve_value_at" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "recode.global_dfg.query.memory_contents" &&
                          std::holds_alternative<bool>(field.value) && std::get<bool>(field.value);
               });
    })) << "Both services must record the semantic-region memory query at their existing aggregate boundaries.";

    // Static RAM/TLS keys only help build durable object groups; they are not
    // needed by later model passes, which must retain the storage origins and region bindings asserted above.
    const auto captured_staging_spans = spans.spans();
    const auto object_view_release = std::ranges::find_if(
        captured_staging_spans, [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "class_recovery.release_consumed_object_view_staging";
        });
    ASSERT_NE(object_view_release, captured_staging_spans.end());
    /// Finds one named attribute on the release span without changing captured telemetry.
    /// @param key Fully qualified attribute name emitted by the object-view lifecycle stage.
    /// @return Iterator to the attribute, or the span's end iterator if it was not emitted.
    /// @pre `object_view_release` refers to this fixture's completed release span.
    /// @post The captured span and its attributes remain unchanged.
    const auto staging_attribute = [&](std::string_view key) {
        return std::ranges::find(object_view_release->attributes, key, &telemetry::Field::key);
    };
    const auto static_root_entries = staging_attribute(
        "class_recovery.object_view_staging_release.absolute_storage_root_entry_count");
    ASSERT_NE(static_root_entries, object_view_release->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(static_root_entries->value));
    EXPECT_GT(std::get<std::int64_t>(static_root_entries->value), 0);
    const auto remaining_staging_rows = staging_attribute(
        "class_recovery.object_view_staging_release.remaining_row_count");
    ASSERT_NE(remaining_staging_rows, object_view_release->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(remaining_staging_rows->value));
    EXPECT_EQ(std::get<std::int64_t>(remaining_staging_rows->value), 0);
    const auto captured_lifecycle_logs = logs.logs();
    const auto static_index_log = std::ranges::find_if(
        captured_lifecycle_logs, [](const telemetry::CapturedDiagnosticLog& record) {
            return record.component == "class_recovery" &&
                   record.message == "Released consumed object-view staging" &&
                   std::ranges::any_of(record.fields, [](const telemetry::Field& field) {
                       return field.key == "absolute_storage_root_entry_count" &&
                              std::holds_alternative<std::int64_t>(field.value) &&
                              std::get<std::int64_t>(field.value) > 0;
                   });
        });
    ASSERT_NE(static_index_log, captured_lifecycle_logs.end());
    const auto logged_static_root_entries = std::ranges::find(
        static_index_log->fields, "absolute_storage_root_entry_count", &telemetry::Field::key);
    ASSERT_NE(logged_static_root_entries, static_index_log->fields.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(logged_static_root_entries->value));
    EXPECT_EQ(std::get<std::int64_t>(static_root_entries->value),
              std::get<std::int64_t>(logged_static_root_entries->value));
}

/// Verifies an unknown call creates an absolute-storage lifetime key that is released after its field view is durable.
/// The static absolute LOAD occurs after the possible lifetime boundary, so this exercises the epoch-qualified map
/// rather than the process-wide absolute-address map used by ordinary RAM/TLS accesses.
TEST(ClassRecoveryStress, ReleasesAbsoluteStorageLifetimeIndexAfterProjection) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t entry = 0xA20800U;
    constexpr std::uint64_t unknown_target = 0xDEAD8000U;
    constexpr std::uint64_t absolute_address = 0xB10000U;
    const std::string function_name{"absolute_storage_after_unknown_lifetime_call"};
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    auto input = function_input(function_name, "ram", entry, {
        one_operation_instruction(function_name, "ram", entry,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", unknown_target, 8U)}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, unknown_target}, std::nullopt, true, false}),
        one_operation_instruction(function_name, "ram", entry + 1U,
            operation(PcodeOpcode::load, storage("unique", entry + 0x100U, 4U),
                      {storage("const", 1U, 8U), storage("const", absolute_address, 8U)},
                      memory_space("ram"))),
        one_operation_instruction(function_name, "ram", entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    input.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;
    ASSERT_EQ((*graph)->call_boundaries.size(), 1U);
    ASSERT_EQ((*graph)->memory_accesses.size(), 1U);
    const auto model_result = service->build(*global_dfg, "stress-absolute-storage-lifetime-index-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    ASSERT_EQ(model.fields.size(), 1U);
    EXPECT_EQ(model.fields.front().byte_offset, 0);
    EXPECT_EQ(model.fields.front().access_width_bytes, 4U);
    ASSERT_LT(model.fields.front().owner_group, model.object_groups.size());
    const auto& owner = model.object_groups[model.fields.front().owner_group];
    EXPECT_GT(owner.lifetime_epoch, 0U);
    ASSERT_TRUE(owner.origin);
    EXPECT_EQ(owner.origin->kind, SemanticObjectOriginKind::absolute_storage);
    const std::optional<Address> expected_origin_address{
        Address{AddressSpaceId{"ram"}, absolute_address}};
    EXPECT_EQ(owner.origin->address, expected_origin_address);

    // The nonzero epoch-key count proves the release metric covers a populated lookup map, not just its empty state.
    const auto captured_spans = spans.spans();
    const auto release_span = std::ranges::find(
        captured_spans, "class_recovery.release_consumed_object_view_staging",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(release_span, captured_spans.end());
    const auto lifetime_entries = std::ranges::find(
        release_span->attributes,
        "class_recovery.object_view_staging_release.absolute_storage_lifetime_entry_count",
        &telemetry::Field::key);
    ASSERT_NE(lifetime_entries, release_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(lifetime_entries->value));
    EXPECT_GT(std::get<std::int64_t>(lifetime_entries->value), 0);
    const auto remaining_rows = std::ranges::find(
        release_span->attributes, "class_recovery.object_view_staging_release.remaining_row_count",
        &telemetry::Field::key);
    ASSERT_NE(remaining_rows, release_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(remaining_rows->value));
    EXPECT_EQ(std::get<std::int64_t>(remaining_rows->value), 0);
    const auto captured_lifecycle_logs = logs.logs();
    const auto lifetime_index_log = std::ranges::find_if(
        captured_lifecycle_logs, [](const telemetry::CapturedDiagnosticLog& record) {
            return record.component == "class_recovery" &&
                   record.message == "Released consumed object-view staging" &&
                   std::ranges::any_of(record.fields, [](const telemetry::Field& field) {
                       return field.key == "absolute_storage_lifetime_entry_count" &&
                              std::holds_alternative<std::int64_t>(field.value) &&
                              std::get<std::int64_t>(field.value) > 0;
                   });
        });
    ASSERT_NE(lifetime_index_log, captured_lifecycle_logs.end());
    const auto logged_lifetime_entries = std::ranges::find(
        lifetime_index_log->fields, "absolute_storage_lifetime_entry_count", &telemetry::Field::key);
    ASSERT_NE(logged_lifetime_entries, lifetime_index_log->fields.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(logged_lifetime_entries->value));
    EXPECT_EQ(std::get<std::int64_t>(lifetime_entries->value),
              std::get<std::int64_t>(logged_lifetime_entries->value));
}

/// Verifies branch-history and current-state predicates name separate memory-read occurrences around a STORE.
/// The two reads use the same object offset, so exact SSA identities prevent contradictory epoch predicates, while
/// the sole complete reaching STORE must remain a must-strength current-state alternative.
TEST(ClassRecoveryStress, KeepsHistoricalAndCurrentDiscriminatorEpochsSeparate) {
    constexpr std::uint64_t entry = 0xA20700U;
    telemetry::SpanCaptureScope spans;
    auto input = memory_epoch_guard_fixture(entry);
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    ASSERT_FALSE(graph->cfg_incomplete);
    ASSERT_EQ(graph->memory_accesses.size(), 5U);
    const auto receiver = storage("register", 0x08U, 8U);
    const auto discriminator = global_dfg->analyze_discriminator(
        GlobalDfgObjectFamilyCandidate{input.function.key, receiver, 8, 0x18, graph->graph_version});
    EXPECT_FALSE(discriminator.incomplete) << discriminator.incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(discriminator.evidence, [](const GlobalDfgDiscriminatorEvidence& evidence) {
        return evidence.kind == GlobalDfgDiscriminatorEvidenceKind::exact_reaching_store &&
               evidence.discriminator_value == 2U && evidence.discriminator_offset == 0 &&
               evidence.state_certainty == GlobalDfgProofState::must && evidence.state_alternatives_complete;
    })) << "An exact post-STORE memory version should replace the stale LOAD as current-state evidence.";

    const auto access_for_value = [&](const StorageLocation& value) -> const GlobalDfgMemoryAccess* {
        const auto matched = std::ranges::find_if(graph->memory_accesses, [&](const GlobalDfgMemoryAccess& access) {
            if (!access.content_value)
                return false;
            const auto graph_value = std::ranges::find(graph->values, *access.content_value, &GlobalDfgValue::id);
            return graph_value != graph->values.end() && graph_value->storage == value;
        });
        return matched == graph->memory_accesses.end() ? nullptr : &*matched;
    };
    const auto* initial_access = access_for_value(storage("unique", entry + 0x108U, 4U));
    const auto* first_payload_access = access_for_value(storage("unique", entry + 0x118U, 8U));
    const auto* current_access = access_for_value(storage("unique", entry + 0x120U, 4U));
    const auto* second_payload_access = access_for_value(storage("unique", entry + 0x130U, 8U));
    ASSERT_NE(initial_access, nullptr);
    ASSERT_NE(first_payload_access, nullptr);
    ASSERT_NE(current_access, nullptr);
    ASSERT_NE(second_payload_access, nullptr);
    const auto write_access = std::ranges::find_if(graph->memory_accesses, [](const GlobalDfgMemoryAccess& access) {
        return access.is_write;
    });
    ASSERT_NE(write_access, graph->memory_accesses.end());
    EXPECT_EQ(initial_access->normalized_offset, std::optional<std::int64_t>{0});
    EXPECT_EQ(write_access->normalized_offset, std::optional<std::int64_t>{0});
    EXPECT_EQ(current_access->normalized_offset, std::optional<std::int64_t>{0});
    EXPECT_EQ(first_payload_access->normalized_offset, std::optional<std::int64_t>{8});
    EXPECT_EQ(second_payload_access->normalized_offset, std::optional<std::int64_t>{16});
    EXPECT_EQ(write_access->size_bytes, 4U);

    const auto model_result = semantic_service->build(*global_dfg, "stress-memory-epochs-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    /// Resolves one function-local value or operation ID to its generation-local semantic occurrence.
    /// @param kind Value/operation namespace that keeps colliding graph IDs distinct.
    /// @param local_id ID assigned by the exact graph installed for this fixture function.
    /// @return Dense occurrence handle, or no value if model construction omitted the source node.
    const auto model_occurrence = [&](SemanticNodeKind kind, GlobalDfgId local_id)
        -> std::optional<std::uint32_t> {
        const auto manifest = std::ranges::find(model.functions, input.function.key,
                                                &SemanticFunctionManifest::function);
        if (manifest == model.functions.end())
            return std::nullopt;
        const auto function_index = static_cast<std::uint32_t>(manifest - model.functions.begin());
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& candidate) {
            return candidate.function_index == function_index && candidate.kind == kind &&
                   candidate.local_id == local_id;
        });
        if (occurrence == model.occurrences.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(occurrence - model.occurrences.begin());
    };
    const auto occurrence_for_access = [&](const GlobalDfgMemoryAccess& access,
                                           SemanticNodeKind kind) -> std::optional<std::uint32_t> {
        const auto graph_index = kind == SemanticNodeKind::operation ? access.operation : *access.content_value;
        return model_occurrence(kind, graph_index);
    };
    const auto initial_occurrence = occurrence_for_access(*initial_access, SemanticNodeKind::value);
    const auto current_occurrence = occurrence_for_access(*current_access, SemanticNodeKind::value);
    const auto store_operation_occurrence = occurrence_for_access(*write_access, SemanticNodeKind::operation);
    const auto first_payload_operation = occurrence_for_access(*first_payload_access, SemanticNodeKind::operation);
    const auto second_payload_operation = occurrence_for_access(*second_payload_access, SemanticNodeKind::operation);
    ASSERT_TRUE(initial_occurrence);
    ASSERT_TRUE(current_occurrence);
    ASSERT_TRUE(store_operation_occurrence);
    ASSERT_TRUE(first_payload_operation);
    ASSERT_TRUE(second_payload_operation);
    EXPECT_NE(*initial_occurrence, *current_occurrence)
        << "The two reads of the same field are distinct observations separated by a write to that field.";

    const auto first_payload_field = std::ranges::find(model.fields, *first_payload_operation,
                                                       &SemanticFieldObservation::operation_occurrence);
    const auto second_payload_field = std::ranges::find(model.fields, *second_payload_operation,
                                                        &SemanticFieldObservation::operation_occurrence);
    const auto store_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == *store_operation_occurrence && field.is_write &&
               !field.projection_source_field && !field.projection_call_occurrence;
    });
    ASSERT_NE(first_payload_field, model.fields.end());
    ASSERT_NE(second_payload_field, model.fields.end());
    ASSERT_NE(store_field, model.fields.end());
    EXPECT_EQ(first_payload_field->byte_offset, 8);
    EXPECT_EQ(second_payload_field->byte_offset, 16);
    ASSERT_LT(first_payload_field->context_id, model.contexts.size());
    ASSERT_LT(second_payload_field->context_id, model.contexts.size());
    const auto state_before_first_payload = std::ranges::find_if(
        model.memory_state_facts, [&](const SemanticMemoryStateFact& fact) {
            return fact.byte_offset == 0 && fact.access_operation_occurrence == *first_payload_operation;
        });
    const auto state_before_second_payload = std::ranges::find_if(
        model.memory_state_facts, [&](const SemanticMemoryStateFact& fact) {
            return fact.byte_offset == 0 && fact.access_operation_occurrence == *second_payload_operation;
        });
    ASSERT_NE(state_before_first_payload, model.memory_state_facts.end())
        << "The first field access must carry the current tag established by the exact STORE.";
    ASSERT_NE(state_before_second_payload, model.memory_state_facts.end())
        << "The later field access must keep the same current-memory epoch separately from branch history.";
    for (const auto* state : {&*state_before_first_payload, &*state_before_second_payload}) {
        EXPECT_EQ(state->access_width_bytes, 4U);
        EXPECT_TRUE(state->complete);
        EXPECT_EQ(state->strength, SemanticEvidenceStrength::must);
        ASSERT_FALSE(state->alternatives.empty());
        EXPECT_TRUE(std::ranges::all_of(state->alternatives, [](const SemanticMemoryStateAlternative& alternative) {
            return alternative.constant_value == std::optional<std::uint64_t>{2U} &&
                   alternative.strength == SemanticEvidenceStrength::must;
        }));
    }
    EXPECT_TRUE(std::ranges::none_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "stale_local_discriminator_evidence";
    })) << "Exact current-state facts close this specific stale-load gap without hiding unresolved aliases.";

    const auto queried_state = semantic_service->query_memory_state_facts(
        model, first_payload_field->owner_group, *first_payload_operation);
    ASSERT_TRUE(queried_state);
    ASSERT_EQ(queried_state->total_count, 1U);
    ASSERT_EQ(queried_state->rows.size(), 1U);
    EXPECT_EQ(queried_state->rows.front().alternatives.front().constant_value,
              std::optional<std::uint64_t>{2U});
    const auto group_view = semantic_service->get_group(model, first_payload_field->owner_group);
    ASSERT_TRUE(group_view);
    EXPECT_TRUE(std::ranges::any_of(group_view->memory_state_facts.rows,
                                    [&](const SemanticMemoryStateFact& fact) {
        return fact.access_operation_occurrence == *first_payload_operation && fact.byte_offset == 0;
    }));
    const auto encoded_model = semantic_service->encode_snapshot(model);
    ASSERT_TRUE(encoded_model);
    const auto decoded_model = semantic_service->decode_snapshot(*encoded_model);
    ASSERT_TRUE(decoded_model);
    EXPECT_EQ((*decoded_model)->memory_state_facts, model.memory_state_facts);
    // The stored source context is a durable handle, so malformed generations cannot silently point it elsewhere.
    auto malformed_store_context_snapshot = *encoded_model;
    const auto memory_facts = malformed_store_context_snapshot.find("\"memory_state_facts\":[");
    ASSERT_NE(memory_facts, std::string::npos);
    const auto alternatives = malformed_store_context_snapshot.find("\"alternatives\":[", memory_facts);
    ASSERT_NE(alternatives, std::string::npos);
    ASSERT_EQ(state_before_first_payload->alternatives.front().sources.size(), 1U);
    ASSERT_EQ(state_before_first_payload->alternatives.front().sources.front().context_ids.size(), 1U);
    const auto source_context_id = state_before_first_payload->alternatives.front().sources.front().context_ids.front();
    ASSERT_LT(source_context_id, model.contexts.size());
    const auto context_marker = "\"contexts\":[" + std::to_string(source_context_id) + "]";
    const auto encoded_store_context = malformed_store_context_snapshot.find(context_marker, alternatives);
    ASSERT_NE(encoded_store_context, std::string::npos);
    malformed_store_context_snapshot.replace(
        encoded_store_context + std::string_view{"\"contexts\":["}.size(),
        std::to_string(source_context_id).size(), std::to_string(model.contexts.size() + 1U));
    EXPECT_FALSE(semantic_service->decode_snapshot(malformed_store_context_snapshot))
        << "A STORE context outside the model's context table is rejected during snapshot validation.";

    const auto predicate_matches = [&](const SemanticGuardPredicate& predicate, std::uint32_t subject,
                                       std::uint64_t constant) {
        if (predicate.left_occurrence != subject || predicate.predicate != GlobalDfgPredicateOperator::equal ||
            !predicate.right_occurrence)
            return false;
        const auto& right = model.occurrences[*predicate.right_occurrence];
        const auto value = std::ranges::find(graph->values, right.local_id, &GlobalDfgValue::id);
        return value != graph->values.end() && value->constant_value == constant;
    };
    const auto contains_predicate = [&](const SemanticContextFact& context, std::uint32_t subject,
                                        std::uint64_t constant) {
        return std::ranges::any_of(context.guard_alternatives, [&](const SemanticGuardAlternative& alternative) {
            return std::ranges::any_of(alternative.predicates, [&](const SemanticGuardPredicate& predicate) {
                return predicate_matches(predicate, subject, constant);
            });
        });
    };
    // A memory alternative's source context belongs to the STORE route even when it differs from the later LOAD context.
    for (const auto* state : {&*state_before_first_payload, &*state_before_second_payload}) {
        for (const auto& alternative : state->alternatives) {
            ASSERT_EQ(alternative.sources.size(), 1U);
            const auto& source = alternative.sources.front();
            ASSERT_EQ(source.context_ids.size(), 1U);
            ASSERT_LT(source.context_ids.front(), model.contexts.size());
            const auto& source_context = model.contexts[source.context_ids.front()];
            ASSERT_LT(source.source_operation_occurrence, model.occurrences.size());
            EXPECT_EQ(source_context.function_index,
                      model.occurrences[source.source_operation_occurrence].function_index);
            EXPECT_TRUE(contains_predicate(source_context, *initial_occurrence, 1U))
                << "The typed STORE context retains the historical branch that allowed this write.";
        }
    }
    const auto& first_context = model.contexts[first_payload_field->context_id];
    const auto& second_context = model.contexts[second_payload_field->context_id];
    ASSERT_LT(store_field->context_id, model.contexts.size());
    const auto& store_context = model.contexts[store_field->context_id];
    EXPECT_TRUE(contains_predicate(store_context, *initial_occurrence, 1U))
        << "The STORE alternative retains the historical branch that authorized kind = 2.";
    EXPECT_TRUE(contains_predicate(first_context, *initial_occurrence, 1U))
        << "The first payload access remains qualified by the historical pre-STORE tag value.";
    EXPECT_FALSE(contains_predicate(first_context, *current_occurrence, 2U))
        << "A post-STORE observation cannot qualify an earlier payload access.";
    EXPECT_TRUE(contains_predicate(second_context, *initial_occurrence, 1U))
        << "The nested access retains the branch history that made the STORE path reachable.";
    EXPECT_TRUE(contains_predicate(second_context, *current_occurrence, 2U))
        << "The nested access uses a fresh LOAD after STORE for the current-state discriminator.";
    EXPECT_FALSE(contains_predicate(second_context, *initial_occurrence, 2U));
    EXPECT_FALSE(contains_predicate(second_context, *current_occurrence, 1U));

    const std::vector<SemanticReportFunction> report_functions{{
        input, graph,
        "struct MutableTag { unsigned int kind; unsigned int pad; unsigned long long a; unsigned long long b; };\n"
        "void epoch_guard(MutableTag *p) {\n"
        "    unsigned int observed = p->kind;\n"
        "    if (observed == 1) {\n"
        "        p->kind = 2;\n"
        "        observe64(p->a);\n"
        "        if (p->kind == 2) observe64(p->b);\n"
        "    }\n"
        "}"}};
    // The report links every reaching STORE row to its independent typed source path instead of showing only text.
    std::ostringstream store_context_report;
    // Keep this test's report labels self-contained because the shared renderer intentionally remains private to its module.
    const auto report_occurrence_label = [&](std::uint32_t occurrence_id) {
        if (occurrence_id >= model.occurrences.size())
            return "invalid occurrence " + std::to_string(occurrence_id);
        const auto& occurrence = model.occurrences[occurrence_id];
        std::string function_name = "F" + std::to_string(occurrence.function_index);
        if (occurrence.function_index < model.functions.size()) {
            const auto& function_key = model.functions[occurrence.function_index].function;
            const auto function = std::ranges::find_if(report_functions, [&](const SemanticReportFunction& item) {
                return item.input.function.key == function_key;
            });
            if (function != report_functions.end())
                function_name = function->input.function.name;
        }
        const auto node_name = occurrence.kind == SemanticNodeKind::operation
                                   ? "op" + std::to_string(occurrence.local_id)
                                   : "V" + std::to_string(occurrence.local_id);
        return "O" + std::to_string(occurrence_id) + " (" + function_name + " / " + node_name + ")";
    };
    // Encode table separators and line breaks so arbitrary fixture names or predicates cannot corrupt Markdown columns.
    const auto report_table_cell = [](std::string_view value) {
        std::string escaped;
        escaped.reserve(value.size());
        for (const char character : value) {
            if (character == '|')
                escaped += "&#124;";
            else if (character == '\r')
                continue;
            else if (character == '\n')
                escaped += "<br>";
            else
                escaped.push_back(character);
        }
        return escaped;
    };
    store_context_report << "\n## Reaching STORE source contexts\n\n"
                            "The access context records why this LOAD is reachable; each reaching STORE alternative "
                            "has a separate source-context handle. Match the `C` handles below with the typed guard "
                            "atom table above to inspect exact SSA operands and CFG edges.\n\n"
                            "| State access | STORE operation | Source context | Source path |\n"
                            "|---|---|---:|---|\n";
    for (const auto* state : {&*state_before_first_payload, &*state_before_second_payload}) {
        for (const auto& alternative : state->alternatives) {
            for (const auto& source : alternative.sources) {
                store_context_report << "| `"
                                     << report_table_cell(report_occurrence_label(state->access_operation_occurrence))
                                     << "` | `"
                                     << report_table_cell(report_occurrence_label(source.source_operation_occurrence))
                                     << "` | ";
                if (!source.context_ids.empty() && source.context_ids.front() < model.contexts.size()) {
                    const auto& source_context = model.contexts[source.context_ids.front()];
                    store_context_report << "C" << source_context.id << " | `"
                                         << report_table_cell(source_context.predicate) << "`";
                } else {
                    store_context_report << "- | unknown";
                }
                store_context_report << " |\n";
            }
        }
    }

    verify_semantic_reports(
        *global_dfg, "HistoricalAndCurrentDiscriminatorEpochsRemainSeparate",
        "A branch reads kind == 1, writes kind = 2, then accesses one field under historical branch reachability and "
        "another under a new post-STORE read. Guard subjects must remain attached to their exact memory-read SSA values.",
        report_functions, model,
        {"The +0x08 access retains its historical pre-STORE kind LOAD equal to 1 and indexes the current kind=2 "
         "value from the exact reaching STORE.",
         "The +0x10 access retains the historical branch predicate, a distinct post-STORE kind LOAD equal to 2, "
         "and the same current STORE-established memory value."},
        {"The two discriminator comparisons refer to different memory-read occurrences and therefore different "
         "observation epochs."},
        {"The post-STORE kind value is substituted into the earlier branch-history predicate.",
         "The access after the write is rejected by conjoining kind == 1 and kind == 2 on one value.",
         "The old tag LOAD is reported as current memory state after an intervening STORE."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, false, store_context_report.str());
    const auto build_span = std::ranges::find_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build";
    });
    ASSERT_NE(build_span, spans.spans().end());
    const auto memory_state_count = std::ranges::find_if(
        build_span->attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.memory_state_fact_count";
        });
    ASSERT_NE(memory_state_count, build_span->attributes.end());
    EXPECT_EQ(std::get<std::int64_t>(memory_state_count->value),
              static_cast<std::int64_t>(model.memory_state_facts.size()));
    std::size_t expected_source_context_count{};
    for (const auto& fact : model.memory_state_facts)
        for (const auto& alternative : fact.alternatives)
            for (const auto& source : alternative.sources)
                expected_source_context_count += source.context_ids.size();
    const auto source_context_count = std::ranges::find_if(
        build_span->attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.memory_state_source_context_alternative_count";
        });
    ASSERT_NE(source_context_count, build_span->attributes.end());
    EXPECT_EQ(std::get<std::int64_t>(source_context_count->value),
              static_cast<std::int64_t>(expected_source_context_count));
    EXPECT_GT(expected_source_context_count, 0U);
    const auto state_query_span = std::ranges::find_if(
        spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "class_recovery.query_memory_state_facts";
        });
    ASSERT_NE(state_query_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(state_query_span->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.memory_state_match_count" &&
               std::holds_alternative<std::int64_t>(field.value) &&
               std::get<std::int64_t>(field.value) == 1;
    }));
}

/// Verifies a one-byte tag overwrite cannot be presented as a complete four-byte current discriminator fact.
/// The earlier branch remains valid history, while the partial memory update leaves the current word unresolved.
TEST(ClassRecoveryStress, PartialTagStoreKeepsCurrentDiscriminatorUncertain) {
    constexpr std::uint64_t entry = 0xA20800U;
    telemetry::SpanCaptureScope spans;
    auto input = memory_epoch_guard_fixture(entry, 1U, true, 1U);
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    ASSERT_FALSE(graph->cfg_incomplete);
    const auto partial_write = std::ranges::find_if(graph->memory_accesses, [](const auto& access) {
        return access.is_write;
    });
    ASSERT_NE(partial_write, graph->memory_accesses.end());
    EXPECT_EQ(partial_write->normalized_offset, std::optional<std::int64_t>{1});
    EXPECT_EQ(partial_write->size_bytes, 1U);

    const auto receiver = storage("register", 0x08U, 8U);
    const auto discriminator = global_dfg->analyze_discriminator(
        GlobalDfgObjectFamilyCandidate{input.function.key, receiver, 8, 0x18, graph->graph_version});
    EXPECT_TRUE(discriminator.incomplete);
    EXPECT_EQ(discriminator.incomplete_reason, "partial_memory_byte_coverage");
    EXPECT_FALSE(std::ranges::any_of(discriminator.evidence, [](const auto& evidence) {
        return evidence.kind == GlobalDfgDiscriminatorEvidenceKind::exact_reaching_store;
    })) << "A one-byte STORE cannot establish the full four-byte tag value by itself.";

    const auto model_result = semantic_service->build(*global_dfg, "stress-partial-tag-store-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_FALSE(model.complete);
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "partial_memory_byte_coverage";
    })) << "The semantic index must keep the affected current-state gap queryable.";
    EXPECT_TRUE(model.memory_state_facts.empty())
        << "No complete point-state row is warranted when only one byte of the tag has a known reaching write.";

    const auto find_operation_occurrence = [&](GlobalDfgId operation_id) -> std::optional<std::uint32_t> {
        const auto function = std::ranges::find(model.functions, input.function.key,
                                                 &SemanticFunctionManifest::function);
        if (function == model.functions.end())
            return std::nullopt;
        const auto function_index = static_cast<std::uint32_t>(function - model.functions.begin());
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& row) {
            return row.function_index == function_index && row.kind == SemanticNodeKind::operation &&
                   row.local_id == operation_id;
        });
        return occurrence == model.occurrences.end()
                   ? std::nullopt
                   : std::optional<std::uint32_t>{static_cast<std::uint32_t>(occurrence - model.occurrences.begin())};
    };
    for (const auto expected_offset : {8, 16}) {
        const auto access = std::ranges::find_if(graph->memory_accesses, [&](const auto& row) {
            return !row.is_write && row.normalized_offset == expected_offset;
        });
        ASSERT_NE(access, graph->memory_accesses.end());
        const auto operation_occurrence = find_operation_occurrence(access->operation);
        ASSERT_TRUE(operation_occurrence);
        EXPECT_FALSE(std::ranges::any_of(model.memory_state_facts, [&](const SemanticMemoryStateFact& state) {
            return state.byte_offset == 0 && state.access_operation_occurrence == *operation_occurrence;
        }));
        EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
            return field.byte_offset == expected_offset &&
                   field.operation_occurrence == *operation_occurrence;
        })) << "The machine-observed payload field remains indexed even though its current tag is uncertain.";
    }
    const std::vector<SemanticReportFunction> report_functions{{
        input, graph,
        "struct MutableTag { unsigned int kind; unsigned int pad; unsigned long long a; unsigned long long b; };\n"
        "void partial_epoch(MutableTag *p) {\n"
        "    unsigned int observed = p->kind;\n"
        "    if (observed == 1) {\n"
        "        write8((unsigned char *)&p->kind + 1, unknown_byte);\n"
        "        observe64(p->a);\n"
        "        if (p->kind == 2) observe64(p->b);\n"
        "    }\n"
        "}"}};
    verify_semantic_reports(
        *global_dfg, "PartialTagStoreKeepsCurrentDiscriminatorUncertain",
        "An unknown one-byte write overlaps byte +1 of a four-byte discriminator after a historical kind == 1 branch. The analyzer must "
        "retain both payload accesses, keep the old branch predicate, and leave the current tag state open.",
        report_functions, model,
        {"The +0x08 and +0x10 payload reads remain present as machine field observations.",
         "The one-byte write is recorded at tag offset +0x01 with width 1 byte and leaves the full current tag unresolved."},
        {"The partial STORE does not erase the historical branch fact or the payload memory observations."},
        {"The unknown byte at tag offset +0x01 is reported as a complete four-byte kind value.",
         "The unresolved overwritten byte is silently replaced with zero.",
         "The partial write causes unrelated payload fields to disappear."});
    const auto build_span = std::ranges::find_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build";
    });
    ASSERT_NE(build_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(build_span->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.memory_state_fact_count" &&
               std::holds_alternative<std::int64_t>(field.value) &&
               std::get<std::int64_t>(field.value) == 0;
    }));
}

/// Verifies an opaque call invalidates current discriminator state without erasing the guard that reached it.
/// The later fresh tag LOAD can still guard its own field, but it cannot recover the unknown memory effects of the call.
TEST(ClassRecoveryStress, OpaqueCallKeepsHistoricalGuardAndLeavesCurrentTagOpen) {
    constexpr std::uint64_t entry = 0xA20900U;
    telemetry::SpanCaptureScope spans;
    auto input = memory_epoch_guard_fixture(entry, 4U, false, 0U, true);
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    ASSERT_EQ(graph->call_boundaries.size(), 1U);
    EXPECT_EQ(graph->call_boundaries.front().kind, GlobalDfgCallKind::direct);
    EXPECT_EQ(graph->call_boundaries.front().direct_target, std::optional<std::uint64_t>{entry + 0x9000U});
    EXPECT_EQ(graph->memory_accesses.size(), 5U);

    const auto receiver = storage("register", 0x08U, 8U);
    const auto discriminator = global_dfg->analyze_discriminator(
        GlobalDfgObjectFamilyCandidate{input.function.key, receiver, 8, 0x18, graph->graph_version});
    EXPECT_TRUE(discriminator.incomplete);
    EXPECT_EQ(discriminator.incomplete_reason, "stale_local_discriminator_evidence");
    EXPECT_TRUE(std::ranges::none_of(discriminator.evidence, [](const GlobalDfgDiscriminatorEvidence& evidence) {
        return evidence.kind == GlobalDfgDiscriminatorEvidenceKind::exact_reaching_store;
    })) << "An unresolved call effect must not be replaced by the pre-call exact STORE.";

    const auto model_result = semantic_service->build(*global_dfg, "stress-opaque-call-memory-epoch-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_TRUE(model.memory_state_facts.empty());
    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return field.byte_offset == 0x08U && field.access_width_bytes == 8U;
    })) << "The field observed under the old branch remains machine evidence even when its current tag is unknown.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return field.byte_offset == 0x10U && field.access_width_bytes == 8U;
    })) << "The fresh post-call tag test still guards its own field access.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "stale_local_discriminator_evidence";
    })) << "The model must expose why the old discriminator cannot establish current state after the call.";
    const auto build_span = std::ranges::find_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build";
    });
    ASSERT_NE(build_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(build_span->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.memory_state_fact_count" &&
               std::holds_alternative<std::int64_t>(field.value) &&
               std::get<std::int64_t>(field.value) == 0;
    }));

    const auto graph_handle = global_dfg->get_local_graph(input.function.key);
    ASSERT_TRUE(graph_handle) << graph_handle.error().message;
    const std::vector<SemanticReportFunction> report_functions{{
        input, *graph_handle,
        "struct MutableTag { unsigned int kind; unsigned int pad; unsigned long long a; unsigned long long b; };\n"
        "void epoch_guard_with_opaque_mutator(MutableTag *p) {\n"
        "    unsigned int observed = p->kind;\n"
        "    if (observed == 1) {\n"
        "        p->kind = 2;\n"
        "        opaque_mutator(p);\n"
        "        observe64(p->a);\n"
        "        if (p->kind == 2) observe64(p->b);\n"
        "    }\n"
        "}"}};
    verify_semantic_reports(
        *global_dfg, "OpaqueCallKeepsHistoricalGuardAndLeavesCurrentTagOpen",
        "An opaque call occurs after the exact tag write and before two payload accesses. The first access retains the "
        "branch history, while a new post-call tag LOAD can guard the second access; neither justifies treating the "
        "pre-call STORE as the complete current state.",
        report_functions, model,
        {"Both payload accesses remain visible as machine observations.",
         "The stale-state frontier identifies the opaque call as a boundary to current-tag proof."},
        {"A post-call equality test retains its own discriminator observation and guard subject."},
        {"The exact pre-call STORE is reported as the current tag value after an unresolved call.",
         "The branch's earlier kind == 1 predicate is rewritten to describe post-call memory."});
}

/// Verifies constructor stores survive a direct body-proven no-write call, while a separate opaque CALLIND keeps the
/// same current tag open. The CFG carries the initial tag through one arm and conditionally overwrites it in the other,
/// so the closed route must retain the complete {1,2} path set and the unknown route must expose a may-clobber frontier.
TEST(ClassRecoveryStress, ConstructorStateSurvivesNoWriteCallAndWidensForUnknownTarget) {
    constexpr std::uint64_t caller_entry = 0xA20A00U;
    constexpr std::uint64_t target_entry = 0xA20B00U;
    constexpr std::uint64_t unknown_entry = 0xA20C00U;
    telemetry::SpanCaptureScope spans;
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    auto caller_input = conditional_constructor_state_caller(
        caller_entry, "conditional_constructor_direct_caller", target_entry, false, **profile_result);
    auto target_input = no_write_call_target(target_entry, **profile_result);
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto target_graph_result = global_dfg->build_function(target_input);
    ASSERT_TRUE(target_graph_result) << target_graph_result.error().message;
    EXPECT_TRUE(std::ranges::none_of((*target_graph_result)->memory_accesses,
                                     [](const GlobalDfgMemoryAccess& access) { return access.is_write; }))
        << "The known target is a memory no-write callee even though its scalar return is modeled.";
    const auto target_return_copy = std::ranges::find_if(
        (*target_graph_result)->operations, [](const GlobalDfgOperation& candidate) {
            return candidate.low_pcode.opcode == PcodeOpcode::copy && candidate.output.has_value();
        });
    ASSERT_NE(target_return_copy, (*target_graph_result)->operations.end());
    const auto target_return_value = std::ranges::find((*target_graph_result)->values, *target_return_copy->output,
                                                       &GlobalDfgValue::id);
    ASSERT_NE(target_return_value, (*target_graph_result)->values.end());
    ASSERT_TRUE(target_return_value->storage);
    EXPECT_EQ(*target_return_value->storage, storage("register", 0x00U, 8U));
    const auto caller_graph_result = global_dfg->build_function(caller_input);
    ASSERT_TRUE(caller_graph_result) << caller_graph_result.error().message;
    const auto caller_graph = *caller_graph_result;
    ASSERT_FALSE(caller_graph->cfg_incomplete);
    ASSERT_TRUE(caller_graph->effect_profile);
    EXPECT_TRUE(caller_graph->effect_profile->convention_is_established);
    EXPECT_NE(std::ranges::find(caller_graph->effect_profile->preserved_storage,
                                storage("register", 0x30U, 8U)),
              caller_graph->effect_profile->preserved_storage.end())
        << "The raw call contract must prove that the object base in RSI survives each direct call.";

    const auto call = std::ranges::find_if(caller_graph->call_boundaries, [](const GlobalDfgCallBoundary& boundary) {
        return boundary.kind == GlobalDfgCallKind::direct;
    });
    ASSERT_NE(call, caller_graph->call_boundaries.end());
    ASSERT_EQ(call->direct_target, std::optional<std::uint64_t>{target_entry});
    ASSERT_EQ(std::ranges::count_if(caller_graph->call_boundaries, [](const GlobalDfgCallBoundary& boundary) {
        return boundary.kind == GlobalDfgCallKind::direct;
    }), 2);
    const auto tag_load = std::ranges::find_if(caller_graph->operations, [&](const GlobalDfgOperation& operation) {
        return operation.instruction_address == Address{AddressSpaceId{"ram"}, caller_entry + 4U} &&
               operation.pcode_ordinal == 1U && operation.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(tag_load, caller_graph->operations.end());
    ASSERT_TRUE(tag_load->memory_access);
    ASSERT_EQ(caller_graph->memory_accesses.size(), 6U)
        << "The raw graph must contain two constructor writes, one tag read and three payload reads.";

    FixtureOracleManifest manifest;
    manifest.case_id = "s1-6-conditional-constructor-state-and-no-write-call";
    manifest.abi_profile_id = (**profile_result).id;
    manifest.pointer_width_bits = 64U;
    manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{caller_input.function.key,
                                   Address{AddressSpaceId{"ram"}, caller_entry}, 2U},
            4U, true, 4, 0U, true, PcodeOpcode::store, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{caller_input.function.key,
                                   Address{AddressSpaceId{"ram"}, caller_entry + 3U}, 1U},
            4U, true, 4, 0U, true, PcodeOpcode::store, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{caller_input.function.key,
                                   Address{AddressSpaceId{"ram"}, caller_entry + 4U}, 1U},
            4U, false, 4, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{caller_input.function.key,
                                   Address{AddressSpaceId{"ram"}, caller_entry + 8U}, 1U},
            8U, false, 0x20, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{caller_input.function.key,
                                   Address{AddressSpaceId{"ram"}, caller_entry + 10U}, 1U},
            8U, false, 0x28, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{caller_input.function.key,
                                   Address{AddressSpaceId{"ram"}, caller_entry + 12U}, 1U},
            8U, false, 0x30, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
    };
    manifest.machine_calls = {
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{caller_input.function.key,
                                   Address{AddressSpaceId{"ram"}, caller_entry + 7U}, 1U},
            GlobalDfgCallKind::direct, target_entry},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{caller_input.function.key,
                                   Address{AddressSpaceId{"ram"}, caller_entry + 9U}, 1U},
            GlobalDfgCallKind::direct, target_entry},
    };
    const std::vector<FixtureOracleFunctionGraph> raw_graphs{
        {caller_input.function.key, caller_graph},
        {target_input.function.key, *target_graph_result},
    };
    std::ostringstream raw_access_summary;
    for (const auto& access : caller_graph->memory_accesses) {
        const auto operation = std::ranges::find(caller_graph->operations, access.operation,
                                                 &GlobalDfgOperation::id);
        raw_access_summary << " op=" << access.operation;
        if (operation != caller_graph->operations.end())
            raw_access_summary << " @" << operation->instruction_address.offset << '/' << operation->pcode_ordinal;
        raw_access_summary << " write=" << access.is_write << " offset=";
        if (access.normalized_offset)
            raw_access_summary << *access.normalized_offset;
        else
            raw_access_summary << "unknown";
        raw_access_summary << " base=";
        if (access.normalized_base)
            raw_access_summary << access.normalized_base->space.name() << ":0x" << std::hex
                               << access.normalized_base->offset << std::dec;
        else
            raw_access_summary << "unknown";
        raw_access_summary << ';';
    }
    ASSERT_TRUE(verify_fixture_machine_manifest(manifest, raw_graphs)) << raw_access_summary.str();

    const auto object = storage("register", 0x30U, 8U);
    const GlobalDfgLocation tag_location{storage("unique", 0U, 4U), true, AddressSpaceId{"ram"}, object, 4};
    std::set<std::uint64_t> preserved_values;
    for (const auto& direct_call : caller_graph->call_boundaries) {
        if (direct_call.kind != GlobalDfgCallKind::direct)
            continue;
        const auto preserved_state = global_dfg->resolve_call_output(direct_call.id, tag_location);
        ASSERT_TRUE(preserved_state) << preserved_state.error().message;
        EXPECT_FALSE(preserved_state->has_unresolved_remainder) << preserved_state->incomplete_reason;
        for (const auto& alternative : preserved_state->alternatives) {
            ASSERT_TRUE(alternative.value.constant_value)
                << "A complete no-write call must preserve the branch's concrete current-tag value.";
            preserved_values.insert(*alternative.value.constant_value);
        }
    }
    EXPECT_EQ(preserved_values, (std::set<std::uint64_t>{1U, 2U}));

    const auto shared_access = std::ranges::find_if(caller_graph->memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == std::optional<std::int64_t>{0x30};
    });
    ASSERT_NE(shared_access, caller_graph->memory_accesses.end());
    const auto merged_raw_state = global_dfg->resolve_value_at(
        caller_input.function.key,
        GlobalDfgProgramPoint{shared_access->operation, GlobalDfgPointPosition::before,
                              caller_graph->graph_version},
        tag_location);
    ASSERT_TRUE(merged_raw_state) << merged_raw_state.error().message;
    EXPECT_FALSE(merged_raw_state->has_unresolved_remainder) << merged_raw_state->incomplete_reason;
    std::set<std::uint64_t> merged_raw_tags;
    for (const auto& alternative : merged_raw_state->alternatives)
        if (alternative.value.constant_value)
            merged_raw_tags.insert(*alternative.value.constant_value);
    EXPECT_EQ(merged_raw_tags, (std::set<std::uint64_t>{1U, 2U}))
        << "The CFG join after two proven no-write calls must retain both exact current tag values.";

    const auto known_discriminator = global_dfg->analyze_discriminator(
        GlobalDfgObjectFamilyCandidate{caller_input.function.key, object, 0x20, 0x38,
                                       caller_graph->graph_version});
    std::set<std::uint64_t> joined_discriminator_values;
    for (const auto& evidence : known_discriminator.evidence) {
        if (evidence.field_access != shared_access->id ||
            evidence.kind != GlobalDfgDiscriminatorEvidenceKind::exact_reaching_store ||
            evidence.state_certainty != GlobalDfgProofState::must || !evidence.state_alternatives_complete)
            continue;
        if (evidence.discriminator_value)
            joined_discriminator_values.insert(*evidence.discriminator_value);
    }
    EXPECT_EQ(joined_discriminator_values, (std::set<std::uint64_t>{1U, 2U}))
        << "Discriminator analysis must report separate exact STORE evidence for each joined tag value.";

    const auto known_model_result = semantic_service->build(*global_dfg, "s1-6-no-write-call-state-v1");
    ASSERT_TRUE(known_model_result) << known_model_result.error().message;
    const auto& known_model = **known_model_result;
    std::ostringstream known_model_frontiers;
    for (const auto& frontier : known_model.frontiers)
        known_model_frontiers << frontier.reason << ": " << frontier.explanation << '\n';
    // This fixture omits a memory-endianness profile, so exact whole-container value sources must stay visible as an
    // explicit mapping frontier even though the discriminator and no-write call routes are otherwise exhaustive.
    EXPECT_FALSE(known_model.complete)
        << "An ordinary STORE-to-LOAD bit map cannot be marked complete without the function's byte order. Frontiers:\n"
        << known_model_frontiers.str();
    ASSERT_EQ(known_model.frontiers.size(), 1U);
    EXPECT_EQ(known_model.frontiers.front().reason, "unknown_memory_endianness");
    bool saw_complete_no_write_hop{};
    std::set<std::uint32_t> no_write_call_occurrences;
    std::set<std::uint32_t> no_write_caller_contexts;
    for (const auto& state : known_model.memory_state_facts) {
        for (const auto& alternative : state.alternatives) {
            if (alternative.invocation_routes.empty())
                continue;
            EXPECT_TRUE(alternative.invocation_routes_complete)
                << "A memory route through the known no-write leaf must remain complete without a pointer binding.";
            for (const auto& route : alternative.invocation_routes) {
                if (!route.binding_complete || (route.caller_memory_base && route.callee_memory_base) ||
                    !route.argument_relation_indexes.empty())
                    continue;
                saw_complete_no_write_hop = true;
                // Even a proven no-write call can execute only under one branch of the caller. Retain that typed
                // path context so the preserved-memory alternative is not misread as globally unconditional.
                ASSERT_TRUE(route.call_occurrence);
                ASSERT_TRUE(route.caller_context_id)
                    << "The no-write shortcut must preserve the callsite's typed caller path context.";
                ASSERT_LT(*route.call_occurrence, known_model.occurrences.size());
                ASSERT_LT(*route.caller_context_id, known_model.contexts.size());
                const auto& caller_occurrence = known_model.occurrences[*route.call_occurrence];
                const auto& caller_context = known_model.contexts[*route.caller_context_id];
                EXPECT_EQ(caller_context.function_index, caller_occurrence.function_index);
                EXPECT_TRUE(std::ranges::any_of(caller_context.guard_alternatives,
                    [](const SemanticGuardAlternative& guard) { return !guard.predicates.empty(); }))
                    << "The callsite context must retain its branch predicate, not only the resolver's guard text.";
                const auto call_operation = std::ranges::find(caller_graph->operations, caller_occurrence.local_id,
                                                              &GlobalDfgOperation::id);
                ASSERT_NE(call_operation, caller_graph->operations.end());
                const auto relative_call_address = call_operation->instruction_address.offset - caller_entry;
                const auto expected_tag = relative_call_address == 7U ? 1U :
                                          relative_call_address == 9U ? 2U : 0U;
                ASSERT_NE(expected_tag, 0U)
                    << "The fixture's two guarded direct calls have stable independent instruction addresses.";
                // Resolve guard operands back to the fixture graph so each route is checked against its own tag.
                const auto operand_is_expected_constant = [&](std::uint32_t occurrence_index) {
                    if (occurrence_index >= known_model.occurrences.size())
                        return false;
                    const auto& occurrence = known_model.occurrences[occurrence_index];
                    if (occurrence.function_index != caller_occurrence.function_index)
                        return false;
                    const auto value = std::ranges::find(caller_graph->values, occurrence.local_id,
                                                         &GlobalDfgValue::id);
                    return value != caller_graph->values.end() &&
                           value->constant_value == std::optional<std::uint64_t>{expected_tag};
                };
                const auto has_expected_tag_guard = std::ranges::any_of(
                    caller_context.guard_alternatives, [&](const SemanticGuardAlternative& guard) {
                        return std::ranges::any_of(guard.predicates, [&](const SemanticGuardPredicate& predicate) {
                            return predicate.predicate == GlobalDfgPredicateOperator::equal &&
                                   (operand_is_expected_constant(predicate.left_occurrence) ||
                                    (predicate.right_occurrence &&
                                     operand_is_expected_constant(*predicate.right_occurrence)));
                        });
                    });
                EXPECT_TRUE(has_expected_tag_guard)
                    << "Each no-write route must retain the exact kind == " << expected_tag
                    << " predicate from its own caller branch.";
                no_write_call_occurrences.insert(*route.call_occurrence);
                no_write_caller_contexts.insert(*route.caller_context_id);
            }
        }
    }
    EXPECT_TRUE(saw_complete_no_write_hop)
        << "The model must record that the exact no-write leaf, rather than an invented pointer substitution, "
           "preserves caller memory.";
    EXPECT_EQ(no_write_call_occurrences.size(), 2U)
        << "Both mutually exclusive direct no-write calls must retain their exact callsite route.";
    EXPECT_EQ(no_write_caller_contexts.size(), 2U)
        << "The two guard alternatives must remain separate caller contexts across no-write resolution.";
    for (const auto offset : {0x20, 0x28, 0x30}) {
        EXPECT_TRUE(std::ranges::any_of(known_model.fields, [&](const SemanticFieldObservation& field) {
            return !field.is_write && field.byte_offset == offset && field.access_width_bytes == 8U;
        })) << "Each branch-selected payload access remains a machine-backed field.";
    }
    std::set<std::uint64_t> indexed_current_tags;
    for (const auto& state : known_model.memory_state_facts) {
        if (state.byte_offset != 4 || state.access_width_bytes != 4U)
            continue;
        for (const auto& alternative : state.alternatives)
            if (alternative.constant_value)
                indexed_current_tags.insert(*alternative.constant_value);
    }
    EXPECT_EQ(indexed_current_tags, (std::set<std::uint64_t>{1U, 2U}))
        << "The semantic index must preserve both current constructor epochs rather than choosing one path.";
    const auto shared_field = std::ranges::find_if(known_model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x30 && field.access_width_bytes == 8U;
    });
    ASSERT_NE(shared_field, known_model.fields.end());
    std::set<std::uint64_t> joined_current_tags;
    for (const auto& state : known_model.memory_state_facts) {
        if (state.access_operation_occurrence != shared_field->operation_occurrence || !state.complete)
            continue;
        for (const auto& alternative : state.alternatives)
            if (alternative.constant_value)
                joined_current_tags.insert(*alternative.constant_value);
    }
    EXPECT_EQ(joined_current_tags, (std::set<std::uint64_t>{1U, 2U}))
        << "The shared post-call access must keep both exact values as separate reaching STORE alternatives.";

    const std::vector<SemanticReportFunction> report_functions{
        {caller_input, caller_graph,
         "struct TaggedObject { unsigned int reserved; unsigned int kind; unsigned long long first; "
         "unsigned long long second; };\n"
         "void constructor_state(TaggedObject *p, bool overwrite) {\n"
         "    p->kind = 1;\n"
         "    if (overwrite) p->kind = 2;\n"
         "    if (p->kind == 1) { proven_no_write_target(p); observe(p->first); }\n"
         "    else if (p->kind == 2) { proven_no_write_target(p); observe(p->second); }\n"
         "    observe(p->shared);\n"
         "}"},
        {target_input, *target_graph_result,
         "unsigned long long proven_no_write_target(TaggedObject *p) {\n"
         "    // The machine body defines its RAX result and performs no memory STORE.\n"
         "    return 0;\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "ConditionalConstructorStateSurvivesNoWriteCall",
        "The graph initializes kind to one, conditionally overwrites it with two across a CFG join, and reaches a "
        "direct call whose installed body has no memory write. The post-call memory query must preserve both "
        "current tag values and the corresponding payload observations.",
        report_functions, known_model,
        {"Both reaching constructor STOREs remain available as the complete current kind set {1,2}.",
         "The +0x20 and +0x28 payload LOADs remain separate branch-guarded field observations.",
         "The exact direct target body proves no memory clobber for this generation."},
        {"The two values are alternatives from different CFG paths, not one object with both tags simultaneously."},
        {"The conditional overwrite is treated as unconditional.",
         "A body-proven no-write call destroys all constructor-state evidence.",
         "The two payload offsets are merged into one field."});

    auto unknown_input = conditional_constructor_state_caller(
        unknown_entry, "conditional_constructor_unknown_caller", target_entry, true, **profile_result);
    const auto unknown_graph_result = global_dfg->build_function(unknown_input);
    ASSERT_TRUE(unknown_graph_result) << unknown_graph_result.error().message;
    const auto unknown_graph = *unknown_graph_result;
    ASSERT_FALSE(unknown_graph->cfg_incomplete);
    const auto unknown_call = std::ranges::find_if(unknown_graph->call_boundaries,
        [](const GlobalDfgCallBoundary& boundary) { return boundary.kind == GlobalDfgCallKind::indirect; });
    ASSERT_NE(unknown_call, unknown_graph->call_boundaries.end());

    FixtureOracleManifest unknown_manifest;
    unknown_manifest.case_id = "s1-6-opaque-indirect-call-opens-current-tag";
    unknown_manifest.abi_profile_id = (**profile_result).id;
    unknown_manifest.pointer_width_bits = 64U;
    unknown_manifest.machine_accesses = manifest.machine_accesses;
    for (auto& access : unknown_manifest.machine_accesses) {
        access.operation.function = unknown_input.function.key;
        access.operation.instruction_address.offset += unknown_entry - caller_entry;
    }
    unknown_manifest.machine_calls = {
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{unknown_input.function.key,
                                   Address{AddressSpaceId{"ram"}, unknown_entry + 7U}, 1U},
            GlobalDfgCallKind::indirect, std::nullopt},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{unknown_input.function.key,
                                   Address{AddressSpaceId{"ram"}, unknown_entry + 9U}, 1U},
            GlobalDfgCallKind::indirect, std::nullopt},
    };
    const std::vector<FixtureOracleFunctionGraph> unknown_raw_graphs{
        {unknown_input.function.key, unknown_graph},
        {target_input.function.key, *target_graph_result},
    };
    ASSERT_TRUE(verify_fixture_machine_manifest(unknown_manifest, unknown_raw_graphs));

    const GlobalDfgLocation unknown_tag_location{
        storage("unique", 0U, 4U), true, AddressSpaceId{"ram"}, object, 4};
    for (const auto& indirect_call : unknown_graph->call_boundaries) {
        if (indirect_call.kind != GlobalDfgCallKind::indirect)
            continue;
        const auto widened_state = global_dfg->resolve_call_output(indirect_call.id, unknown_tag_location);
        ASSERT_TRUE(widened_state) << widened_state.error().message;
        EXPECT_TRUE(widened_state->has_unresolved_remainder)
            << "Adding an open target alternative must invalidate the previous no-clobber proof.";
        EXPECT_TRUE(std::ranges::any_of(widened_state->alternatives, [](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::unknown;
        })) << "The residual target may write through the object pointer and must remain explicit.";
    }

    const auto widened_discriminator = global_dfg->analyze_discriminator(
        GlobalDfgObjectFamilyCandidate{unknown_input.function.key, object, 0x20, 0x38,
                                       unknown_graph->graph_version});
    EXPECT_TRUE(widened_discriminator.incomplete)
        << "An unresolved target prevents a complete current-state discriminator proof.";
    EXPECT_FALSE(std::ranges::any_of(widened_discriminator.evidence, [](const auto& evidence) {
        return evidence.kind == GlobalDfgDiscriminatorEvidenceKind::exact_reaching_store &&
               evidence.state_certainty == GlobalDfgProofState::must && evidence.state_alternatives_complete;
    })) << "The known STORE alternatives cannot remain a must-current certificate after target widening.";

    const auto widened_model_result = semantic_service->build(*global_dfg, "s1-6-open-target-state-v1");
    ASSERT_TRUE(widened_model_result) << widened_model_result.error().message;
    const auto& widened_model = **widened_model_result;
    EXPECT_FALSE(widened_model.complete);
    EXPECT_TRUE(std::ranges::any_of(widened_model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "unknown_call_or_memory_history" ||
               frontier.reason == "stale_local_discriminator_evidence" ||
               frontier.reason == "call_return_incomplete" || frontier.reason == "residual_unknown_call_target";
    })) << "The report must explain why an unknown may-alias target opens the current tag state.";
    EXPECT_FALSE(std::ranges::any_of(widened_model.memory_state_facts, [&](const SemanticMemoryStateFact& state) {
        if (state.complete && state.strength == SemanticEvidenceStrength::must &&
            state.access_operation_occurrence < widened_model.occurrences.size()) {
            const auto function_index = widened_model.occurrences[state.access_operation_occurrence].function_index;
            return function_index < widened_model.functions.size() &&
                   widened_model.functions[function_index].function == unknown_input.function.key;
        }
        return false;
    })) << "No current memory-state row may claim a complete must result under the residual target.";
    const std::vector<SemanticReportFunction> widened_report_functions{
        report_functions.front(), report_functions.back(),
        {unknown_input, unknown_graph,
         "void unknown_target_state(TaggedObject *p) {\n"
         "    p->kind = 1;\n"
         "    if (runtime_choice()) p->kind = 2;\n"
         "    call_indirect(unknown_target, p);\n"
         "    if (p->kind == 1) observe(p->first);\n"
         "    else if (p->kind == 2) observe(p->second);\n"
         "    observe(p->shared);\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "ConditionalConstructorStateAfterUnknownTargetWidening",
        "A separate CALLIND caller uses an unconstrained incoming target after the same conditional constructor "
        "state. Historical STORE and payload observations remain in the graph, while current discriminator state "
        "becomes explicitly incomplete because the unknown target may mutate the object.",
        widened_report_functions, widened_model,
        {"Both raw constructor STORE operations and both payload accesses remain available.",
         "The CALLIND retains an explicit unresolved target remainder."},
        {"The historical branch and path-specific field observations remain machine evidence."},
        {"A direct no-write target's result is applied to the independent CALLIND caller.",
         "The known values {1,2} are reported as a complete must-current tag set after the unknown call.",
         "The unresolved CALLIND is treated as a no-clobber operation."});

    const auto current_caller_graph = global_dfg->get_local_graph(caller_input.function.key);
    ASSERT_TRUE(current_caller_graph) << current_caller_graph.error().message;
    EXPECT_EQ((*current_caller_graph)->graph_version, caller_graph->graph_version)
        << "Adding an independent unknown caller leaves the immutable no-write caller graph revision intact.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build";
    })) << "Both semantic generations remain observable as normal aggregate build spans.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.memory_state_invocation_typed_context_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) >= 2;
               });
    })) << "The build span reports the typed caller contexts retained by these memory routes.";
}

/// Verifies a branch-dependent pointer alias preserves competing current-tag stores instead of selecting one.
/// The `q = p` route is explicit Low P-code, while the independent entry value of q remains a possible alias.
TEST(ClassRecoveryStress, ConditionalAliasRetainsCompetingTagStoreAlternatives) {
    constexpr std::uint64_t entry = 0xA20B00U;
    auto input = conditional_alias_tag_fixture(entry);
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    ASSERT_FALSE(graph->cfg_incomplete);
    ASSERT_EQ(graph->memory_accesses.size(), 4U);
    const auto object = storage("register", 0x08U, 8U);
    const auto payload_access = std::ranges::find_if(graph->memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_base == storage("register", 0x08U, 8U) &&
               access.normalized_offset == std::optional<std::int64_t>{8};
    });
    ASSERT_NE(payload_access, graph->memory_accesses.end());
    const auto state = global_dfg->resolve_value_at(
        input.function.key,
        GlobalDfgProgramPoint{payload_access->operation, GlobalDfgPointPosition::before, graph->graph_version},
        GlobalDfgLocation{storage("unique", 0U, 4U), true, AddressSpaceId{"ram"}, object, 0});
    ASSERT_TRUE(state) << state.error().message;
    EXPECT_TRUE(state->has_unresolved_remainder);
    EXPECT_EQ(state->incomplete_reason, "may_alias_write");
    const auto first_write = std::ranges::find_if(graph->memory_accesses, [](const auto& access) {
        return access.is_write;
    });
    ASSERT_NE(first_write, graph->memory_accesses.end());
    const auto second_write = std::ranges::find_if(graph->memory_accesses, [&](const auto& access) {
        return access.is_write && access.operation != first_write->operation;
    });
    ASSERT_NE(second_write, graph->memory_accesses.end());
    EXPECT_TRUE(std::ranges::any_of(state->alternatives, [](const auto& alternative) {
        return alternative.value.constant_value == std::optional<std::uint64_t>{1U} &&
               alternative.certainty == GlobalDfgProofState::may;
    })) << "The first tag STORE survives only as one of the competing possible routes.";
    std::string alternative_summary;
    for (const auto& alternative : state->alternatives) {
        if (!alternative_summary.empty())
            alternative_summary.append("; ");
        alternative_summary.append(alternative.value.constant_value
                                       ? std::to_string(*alternative.value.constant_value)
                                       : alternative.value.detail);
        alternative_summary.append(" under ").append(alternative.guard);
    }
    EXPECT_TRUE(std::ranges::any_of(state->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown &&
               alternative.certainty == GlobalDfgProofState::may &&
               std::ranges::any_of(alternative.provenance, [&](const GlobalDfgNodeRef& source) {
                   return source.function == input.function.key && source.is_operation &&
                          source.id == second_write->operation;
               });
    })) << "The possible alias kill must name the q STORE that opened this route. Resolved alternatives: "
        << alternative_summary;

    const auto discriminator = global_dfg->analyze_discriminator(
        GlobalDfgObjectFamilyCandidate{input.function.key, object, 8, 0x18, graph->graph_version});
    EXPECT_TRUE(discriminator.incomplete);
    EXPECT_EQ(discriminator.incomplete_reason, "may_alias_write");
    EXPECT_TRUE(std::ranges::none_of(discriminator.evidence, [](const auto& evidence) {
        return evidence.kind == GlobalDfgDiscriminatorEvidenceKind::exact_reaching_store &&
               evidence.state_certainty == GlobalDfgProofState::must;
    })) << "Different alias-guarded tag values cannot collapse to one exact current discriminator.";

    const auto model_result = semantic_service->build(*global_dfg, "stress-conditional-alias-tag-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return field.byte_offset == 0x08 && field.access_width_bytes == 8U;
    })) << "An unresolved tag alias cannot erase the independently observed payload field.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "may_alias_write";
    })) << "The model should expose that q's conditional STORE may alias p.";
    // A possible value remains useful evidence, but the unresolved alias route prevents a complete state claim.
    EXPECT_TRUE(std::ranges::any_of(model.memory_state_facts, [](const SemanticMemoryStateFact& fact) {
        return fact.byte_offset == 0 && fact.access_width_bytes == 4U && !fact.complete &&
               fact.strength == SemanticEvidenceStrength::may &&
               std::ranges::any_of(fact.alternatives, [](const SemanticMemoryStateAlternative& alternative) {
                   return alternative.constant_value == std::optional<std::uint64_t>{1U} &&
                          alternative.strength == SemanticEvidenceStrength::may;
               });
    })) << "The known pre-alias value should remain indexed beside the may-alias frontier.";

    const auto graph_handle = global_dfg->get_local_graph(input.function.key);
    ASSERT_TRUE(graph_handle) << graph_handle.error().message;
    const std::vector<SemanticReportFunction> report_functions{{
        input, *graph_handle,
        "struct AliasTag { unsigned int kind; unsigned int pad; unsigned long long payload; };\n"
        "void conditional_alias_tag(AliasTag *p, AliasTag *q, bool alias) {\n"
        "    p->kind = 1;\n"
        "    if (p->kind == 1) {\n"
        "        if (alias) q = p;\n"
        "        q->kind = 2;\n"
        "        observe64(p->payload);\n"
        "    }\n"
        "}"}};
    verify_semantic_reports(
        *global_dfg, "ConditionalAliasRetainsCompetingTagStoreAlternatives",
        "An exact `p.kind = 1` write and historical equality branch precede a conditional `q = p`, then `q.kind = 2` "
        "and a read through p. Current memory resolution must retain the older value only as a possible route and "
        "attach q's STORE to an unresolved may-alias route rather than treating either write as a must-current "
        "discriminator.",
        report_functions, model,
        {"The prior p.kind value is retained only as a may alternative; the later q STORE is attached to an explicit "
         "may-alias Unknown route."},
        {"The payload at +0x08 remains a machine-backed field observation under the historical branch."},
        {"The q.store is assumed disjoint from p without proof.",
         "The conditional q=p route is flattened into unconditional SameObject evidence.",
         "Either competing tag value is presented as the unique must-current state."});
}

/// Verifies a direct callee's unknown pointer STORE keeps a caller's previous field value only as MAY evidence.
/// The paired Global DFG resolution and semantic memory fact must both expose the unresolved alias route.
TEST(ClassRecoveryStress, InterproceduralUnknownPointerStoreKeepsMayAliasMemoryState) {
    constexpr std::uint64_t writer_entry = 0xA20D00U;
    constexpr std::uint64_t caller_entry = 0xA20E00U;
    const auto receiver = storage("register", 0x08U, 8U);
    const auto second_argument = storage("register", 0x10U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto saved_receiver = storage("unique", caller_entry + 0x100U, 8U);
    const auto initial_field_address = storage("unique", caller_entry + 0x108U, 8U);
    const auto queried_field_address = storage("unique", caller_entry + 0x110U, 8U);
    const auto field_value = storage("unique", caller_entry + 0x118U, 4U);
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());

    const std::string writer_name{"interprocedural_may_alias_writer"};
    const auto writer_address = storage("unique", writer_entry + 0x100U, 8U);
    auto writer = function_input(writer_name, "ram", writer_entry, {
        one_operation_instruction(writer_name, "ram", writer_entry,
            operation(PcodeOpcode::int_add, writer_address,
                      {receiver, storage("const", 0x20U, 8U)})),
        one_operation_instruction(writer_name, "ram", writer_entry + 1U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U), writer_address, storage("const", 42U, 4U)}, memory_space("ram"))),
        one_operation_instruction(writer_name, "ram", writer_entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    writer.calling_convention_profile = **profile_result;
    writer.memory_big_endian = false;

    const std::string caller_name{"interprocedural_unknown_alias_caller"};
    // Keep p in a unique SSA value so RCX can be replaced with the independent q argument at the callsite.
    auto caller = function_input(caller_name, "ram", caller_entry, {
        one_operation_instruction(caller_name, "ram", caller_entry,
            operation(PcodeOpcode::copy, saved_receiver, {receiver})),
        one_operation_instruction(caller_name, "ram", caller_entry + 1U,
            operation(PcodeOpcode::int_add, initial_field_address,
                      {saved_receiver, storage("const", 0x20U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 2U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U), initial_field_address,
                       storage("const", 10U, 4U)}, memory_space("ram"))),
        one_operation_instruction(caller_name, "ram", caller_entry + 3U,
            operation(PcodeOpcode::copy, receiver, {second_argument})),
        direct_call_instruction(caller_name, caller_entry + 4U, writer_entry),
        one_operation_instruction(caller_name, "ram", caller_entry + 5U,
            operation(PcodeOpcode::int_add, queried_field_address,
                      {saved_receiver, storage("const", 0x20U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 6U,
            operation(PcodeOpcode::load, field_value,
                      {storage("const", 1U), queried_field_address}, memory_space("ram"))),
        one_operation_instruction(caller_name, "ram", caller_entry + 7U,
            operation(PcodeOpcode::copy, rax, {field_value})),
        one_operation_instruction(caller_name, "ram", caller_entry + 8U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    caller.calling_convention_profile = **profile_result;
    caller.memory_big_endian = false;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto writer_graph_result = global_dfg->build_function(writer);
    ASSERT_TRUE(writer_graph_result) << writer_graph_result.error().message;
    const auto caller_graph_result = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph_result) << caller_graph_result.error().message;
    const auto writer_graph = *writer_graph_result;
    const auto caller_graph = *caller_graph_result;
    ASSERT_FALSE(writer_graph->cfg_incomplete);
    ASSERT_FALSE(caller_graph->cfg_incomplete);
    ASSERT_EQ(caller_graph->call_boundaries.size(), 1U);
    const auto call = caller_graph->call_boundaries.begin();
    ASSERT_NE(call, caller_graph->call_boundaries.end());
    ASSERT_TRUE(global_dfg->update_call_targets(call->id, {writer.function.key}, false));
    const auto field_load = std::ranges::find_if(caller_graph->memory_accesses, [](const GlobalDfgMemoryAccess& access) {
        return !access.is_write && access.normalized_offset == std::optional<std::int64_t>{0x20} &&
               access.size_bytes == 4U;
    });
    ASSERT_NE(field_load, caller_graph->memory_accesses.end());
    ASSERT_TRUE(field_load->normalized_base);
    const GlobalDfgLocation memory_location{
        storage("unique", 0U, field_load->size_bytes), true, field_load->memory_space,
        field_load->normalized_base, field_load->normalized_offset};
    const auto raw_state = global_dfg->resolve_value_at(
        caller.function.key,
        GlobalDfgProgramPoint{field_load->operation, GlobalDfgPointPosition::before, caller_graph->graph_version},
        memory_location);
    ASSERT_TRUE(raw_state) << raw_state.error().message;
    EXPECT_TRUE(raw_state->has_unresolved_remainder)
        << "The direct callee may write the queried caller field through its unresolved entry pointer.";
    // Raw alternatives keep route-local proof while the result remainder carries the query-wide alias uncertainty.
    std::string raw_state_summary = std::format(
        "reason={} unresolved={} alternatives={}; ", raw_state->incomplete_reason,
        raw_state->has_unresolved_remainder, raw_state->alternatives.size());
    for (const auto& alternative : raw_state->alternatives)
        raw_state_summary += std::format("kind={} constant={} certainty={} detail={}; ",
            static_cast<unsigned>(alternative.value.kind),
            alternative.value.constant_value ? std::to_string(*alternative.value.constant_value) : "unknown",
            static_cast<unsigned>(alternative.certainty), alternative.value.detail);
    EXPECT_TRUE(std::ranges::any_of(raw_state->alternatives, [](const auto& alternative) {
        return alternative.value.constant_value == std::optional<std::uint64_t>{10U};
    })) << "The initial caller STORE remains a listed source, while the result-level unresolved remainder prevents "
        "it from being treated as the complete current value. "
        << raw_state_summary;

    FixtureOracleManifest manifest;
    manifest.case_id = "p4-interprocedural-may-alias-memory-state";
    manifest.abi_profile_id = (**profile_result).id;
    manifest.pointer_width_bits = 64U;
    manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{writer.function.key, Address{AddressSpaceId{"ram"}, writer_entry + 1U}, 0U},
            4U, true, 0x20, 0U, true, PcodeOpcode::store, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{caller.function.key, Address{AddressSpaceId{"ram"}, caller_entry + 2U}, 0U},
            4U, true, 0x20, std::nullopt, false, PcodeOpcode::store, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{caller.function.key, Address{AddressSpaceId{"ram"}, caller_entry + 6U}, 0U},
            4U, false, 0x20, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}},
    };
    manifest.machine_calls = {
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{caller.function.key, Address{AddressSpaceId{"ram"}, caller_entry + 4U}, 0U},
            GlobalDfgCallKind::direct, writer_entry},
    };
    const std::vector<FixtureOracleFunctionGraph> raw_graphs{
        {writer.function.key, writer_graph}, {caller.function.key, caller_graph}};
    ASSERT_TRUE(verify_fixture_machine_manifest(manifest, raw_graphs));

    telemetry::SpanCaptureScope spans;
    const auto model_result = semantic_service->build(*global_dfg, "p4-interprocedural-may-alias-memory-state-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    // One local LOAD can have several context-expanded occurrences, so attach the fact through its own durable key.
    const auto semantic_state = std::ranges::find_if(model.memory_state_facts,
        [&](const SemanticMemoryStateFact& fact) {
            if (fact.access_operation_occurrence >= model.occurrences.size())
                return false;
            const auto& access = model.occurrences[fact.access_operation_occurrence];
            return access.kind == SemanticNodeKind::operation && access.local_id == field_load->operation &&
                   access.function_index < model.functions.size() &&
                   model.functions[access.function_index].function == caller.function.key;
        });
    ASSERT_NE(semantic_state, model.memory_state_facts.end());
    EXPECT_FALSE(semantic_state->complete);
    EXPECT_EQ(semantic_state->strength, SemanticEvidenceStrength::may);
    EXPECT_TRUE(std::ranges::any_of(semantic_state->alternatives, [](const auto& alternative) {
        return alternative.constant_value == std::optional<std::uint64_t>{10U} &&
               alternative.strength == SemanticEvidenceStrength::may && !alternative.sources.empty();
    })) << "Class Recovery must keep the original STORE provenance without presenting it as the current value.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const SemanticFrontier& frontier) {
        return frontier.object_group == semantic_state->owner_group &&
               (frontier.reason == "unknown_store_aliases" || frontier.reason == "may_alias_write" ||
                frontier.reason == "unknown_call_or_memory_history");
    })) << "The unmodeled alias possibility must remain an explicit frontier for this field owner.";
    const auto memory_span = std::ranges::find_if(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.memory_state_projection";
    });
    ASSERT_NE(memory_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(memory_span->attributes, [](const telemetry::Field& attribute) {
        return attribute.key == "class_recovery.memory_state_unresolved_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) >= 1;
    })) << "The build span counts the unresolved memory state without emitting per-STORE telemetry.";

    const std::vector<SemanticReportFunction> report_functions{
        {writer, writer_graph,
         "void interprocedural_may_alias_writer(uint32_t *object) {\n"
         "    *(uint32_t *)((char *)object + 0x20) = 42;\n"
         "}"},
        {caller, caller_graph,
         "uint32_t interprocedural_unknown_alias_caller(uint32_t *p, uint32_t *q) {\n"
         "    p[8] = 10;\n"
         "    interprocedural_may_alias_writer(q);\n"
         "    return p[8];\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "InterproceduralUnknownPointerStoreKeepsMayAliasMemoryState",
        "A direct writer stores 42 through its RCX pointer at +0x20. Its caller initializes p+0x20 to 10, passes a "
        "different unresolved pointer q, and reads p+0x20 after the call. Global DFG and Class Recovery must retain "
        "the historical 10 only as a MAY route beside an explicit unknown-store frontier.",
        report_functions, model,
        {"The callee STORE is a real four-byte Low P-code write through RCX+0x20.",
         "The caller's prior value 10 remains available only as a MAY alternative with STORE provenance.",
         "An unresolved callee pointer prevents a complete current-memory claim."},
        {"The original caller STORE is not discarded when a possible alias write is reported."},
        {"The direct call is treated as a must-alias write to the field.",
         "The old value is reported as the complete current state after the call.",
         "An unresolved pointer is treated as disjoint from the queried field."});
}

/// Verifies a small transfer-depth budget stops pointer-view propagation and leaves an actionable frontier.
/// The field itself remains machine evidence; only the transitive pointer interpretation is intentionally bounded.
TEST(ClassRecoveryStress, PointerPropagationDepthLimitProducesFrontier) {
    constexpr std::uint64_t entry = 0x960000U;
    const auto first_copy = storage("unique", entry + 0x100U, 8U);
    const auto second_copy = storage("unique", entry + 0x108U, 8U);
    const auto third_copy = storage("unique", entry + 0x110U, 8U);
    const auto fourth_copy = storage("unique", entry + 0x118U, 8U);
    const auto field_address = storage("unique", entry + 0x120U, 8U);
    const auto field_value = storage("unique", entry + 0x128U, 4U);
    auto input = function_input("bounded_pointer_transfer", "ram", entry, {
        instruction("bounded_pointer_transfer", Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::copy, first_copy, {storage("register", 0x08U, 8U)}),
            operation(PcodeOpcode::copy, second_copy, {first_copy}),
            operation(PcodeOpcode::copy, third_copy, {second_copy}),
            operation(PcodeOpcode::copy, fourth_copy, {third_copy}),
            operation(PcodeOpcode::int_add, field_address, {fourth_copy, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, field_value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    input.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    ClassRecoveryBuildPolicy policy;
    policy.maximum_pointer_transfer_depth = 1U;
    const auto model_result = semantic_service->build(*global_dfg, "stress-pointer-depth-limit-v1", policy);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_FALSE(model.complete);
    EXPECT_EQ(model.statistics.pointer_propagation_depth, 1U);
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "pointer_transfer_depth" &&
               frontier.explanation.find("configured transfer-depth limit") != std::string::npos;
    })) << "A bounded pointer closure must report where further propagation stopped.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x08 && field.access_width_bytes == 4U &&
               field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index == 0U;
    })) << "Depth limiting type propagation must not erase the raw +0x08 LOAD observation.";

    const std::vector<SemanticReportFunction> report_functions{{
        input, graph,
        "struct Node { unsigned int value_0x08; };\n"
        "unsigned int read_bounded(Node *node) { return node->value_0x08; }"}};
    verify_semantic_reports(*global_dfg, "PointerPropagationDepthLimitProducesFrontier",
                            "A configured pointer-transfer cap preserves local field evidence while explicitly "
                            "marking the semantic pointer closure partial.",
                            report_functions,
                            model,
                            {"The raw +0x08 four-byte field access remains indexed."},
                            {},
                            {"Pointer interpretations continue past the configured one-transfer limit."});
}

/// Verifies a loaded pointer field separates its storage owner from the pointee's later field observations.
/// The Low P-code explicitly performs `child = LOAD(root + 0)` followed by `LOAD(child + 8)`; byte adjacency and
/// dependency alone must not flatten the child's +0x08 field into the root object's address space.
TEST(ClassRecoveryStress, LoadedPointerCreatesDistinctPointeeFieldOwner) {
    constexpr std::uint64_t entry = 0x970000U;
    const std::string name{"pointer_slot_child"};
    const auto pointer_slot_address = storage("unique", entry + 0x100U, 8U);
    const auto child_pointer = storage("unique", entry + 0x108U, 8U);
    const auto child_field_address = storage("unique", entry + 0x110U, 8U);
    const auto child_field_value = storage("unique", entry + 0x118U, 4U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, pointer_slot_address,
                      {storage("register", 0x08U, 8U), storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, child_pointer,
                      {storage("const", 1U, 8U), pointer_slot_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, child_field_address,
                      {child_pointer, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, child_field_value,
                      {storage("const", 1U, 8U), child_field_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    ASSERT_EQ(graph->memory_accesses.size(), 2U);
    ASSERT_EQ(graph->memory_accesses[0].size_bytes, 8U);
    ASSERT_EQ(graph->memory_accesses[1].size_bytes, 4U);
    const auto pointer_value = std::ranges::find_if(graph->values, [&](const GlobalDfgValue& value) {
        return value.storage == child_pointer;
    });
    ASSERT_NE(pointer_value, graph->values.end());
    const auto child_address_operation = std::ranges::find_if(
        graph->operations, [&](const GlobalDfgOperation& candidate) {
            return candidate.low_pcode.opcode == PcodeOpcode::int_add &&
                   candidate.low_pcode.output == child_field_address;
        });
    ASSERT_NE(child_address_operation, graph->operations.end());
    ASSERT_TRUE(child_address_operation->output);
    const auto pointer_route = global_dfg->forward_slice(GlobalDfgSliceOrigin{
        input.function.key, pointer_value->id, false, graph->graph_version});
    ASSERT_FALSE(pointer_route.incomplete) << pointer_route.incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(pointer_route.edges, [&](const GlobalDfgSliceEdge& edge) {
        return edge.dependency.id == pointer_value->id && edge.dependent.is_operation &&
               edge.dependent.id == child_address_operation->id && edge.kind == GlobalDfgEdgeKind::value_def_use;
    })) << "The loaded pointer must be consumed by the child-field address calculation.";
    EXPECT_TRUE(std::ranges::any_of(pointer_route.edges, [&](const GlobalDfgSliceEdge& edge) {
        return edge.dependency.id == *child_address_operation->output &&
               edge.dependent.is_operation && edge.dependent.id == graph->memory_accesses[1].operation &&
               edge.kind == GlobalDfgEdgeKind::address_dependence;
    })) << "The derived child address must reach the second LOAD as an address dependency.";

    const auto model_result = semantic_service->build(*global_dfg, "stress-pointer-slot-child-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto pointer_slot = std::ranges::find_if(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0 && field.access_width_bytes == 8U;
    });
    const auto child_field = std::ranges::find_if(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 8 && field.access_width_bytes == 4U;
    });
    ASSERT_NE(pointer_slot, model.fields.end()) << "The root's pointer slot is an observed 8-byte memory read.";
    ASSERT_NE(child_field, model.fields.end()) << "The pointee's +0x08 member is a separate 4-byte read.";
    EXPECT_NE(pointer_slot->owner_group, child_field->owner_group)
        << "Loading the pointer crosses an object boundary; its pointee field belongs to a distinct owner view.";
    ASSERT_TRUE(pointer_slot->content_occurrence)
        << "The pointer-slot LOAD must retain the SSA value that supplies the pointee address.";
    EXPECT_TRUE(std::ranges::any_of(model.object_groups, [&](const SemanticObjectGroup& group) {
        return std::ranges::find(group.root_occurrences, *pointer_slot->content_occurrence) !=
               group.root_occurrences.end();
    })) << "The loaded pointer value should be queryable as the root of its own object view.";

    const std::vector<SemanticReportFunction> report_functions{{
        input, graph,
        "struct Child { unsigned int value_0x08; };\n"
        "struct Owner { Child *field_0x00; };\n"
        "unsigned int read_child(Owner *owner) { return owner->field_0x00->value_0x08; }"}};
    verify_semantic_reports(*global_dfg, "LoadedPointerCreatesDistinctPointeeFieldOwner",
                            "A pointer slot and the object reached through its loaded contents produce distinct "
                            "owner views and separate field-offset evidence.",
                            report_functions, model,
                            {"The 8-byte pointer load is owned by the root object at +0x00.",
                             "The 4-byte scalar load is owned by the loaded pointee at +0x08."},
                            {},
                            {"The pointee's +0x08 field is a field in the root object."},
                            {},
                            {{input.function.key, pointer_value->id, false, graph->graph_version}},
                            {"Forward traversal from the first LOAD result reaches the child-address calculation "
                             "and then the second LOAD's address input."});
}

/// Verifies nullable linked-list traversal terminates on a real PHI cycle without merging list-node identities.
/// The same program reads World roots, loops through `next`, writes reciprocal links, and calls the splice helper
/// once with an exact same-pointer pair. These paths distinguish reusable recursive layout evidence from allocation
/// identity: a self-link or repeated node may recur without making every node one runtime object.
TEST(ClassRecoveryStress, LinkedNodeCycleKeepsPointerViewsSeparateAndTerminates) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t walk_entry = 0x9b0000U;
    constexpr std::uint64_t splice_entry = 0x9b1000U;
    constexpr std::uint64_t self_splice_entry = 0x9b2000U;
    auto walk = linked_world_walk_fixture(walk_entry);
    auto splice = linked_node_splice_fixture(splice_entry);
    auto self_splice = linked_node_self_splice_fixture(self_splice_entry, splice_entry);

    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;
    walk.calling_convention_profile = profile;
    splice.calling_convention_profile = profile;
    self_splice.calling_convention_profile = profile;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto walk_graph_result = global_dfg->build_function(walk);
    const auto splice_graph_result = global_dfg->build_function(splice);
    const auto self_splice_graph_result = global_dfg->build_function(self_splice);
    ASSERT_TRUE(walk_graph_result) << walk_graph_result.error().message;
    ASSERT_TRUE(splice_graph_result) << splice_graph_result.error().message;
    ASSERT_TRUE(self_splice_graph_result) << self_splice_graph_result.error().message;
    const auto& walk_graph = **walk_graph_result;
    const auto& splice_graph = **splice_graph_result;
    const auto& self_splice_graph = **self_splice_graph_result;
    EXPECT_FALSE(walk_graph.cfg_incomplete);
    EXPECT_FALSE(splice_graph.cfg_incomplete);
    EXPECT_FALSE(self_splice_graph.cfg_incomplete);

    /// Finds the access whose source operation belongs to one exact machine instruction and P-code ordinal.
    /// @param graph Immutable graph that owns the operation and memory table.
    /// @param instruction_address Machine instruction address recorded by the fixture.
    /// @param pcode_ordinal Zero-based operation position inside that instruction.
    /// @return Access row for the anchored LOAD or STORE, or null if the graph omitted the raw operation.
    /// @pre Each requested instruction/ordinal pair identifies exactly one memory operation in this fixture.
    const auto access_at = [](const GlobalDfgLocalGraph& graph, std::uint64_t instruction_address,
                              std::uint32_t pcode_ordinal) -> const GlobalDfgMemoryAccess* {
        const auto operation = std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& candidate) {
            return candidate.instruction_address.offset == instruction_address &&
                   candidate.pcode_ordinal == pcode_ordinal;
        });
        if (operation == graph.operations.end() || !operation->memory_access)
            return nullptr;
        const auto access = std::ranges::find(graph.memory_accesses, *operation->memory_access,
                                              &GlobalDfgMemoryAccess::id);
        return access == graph.memory_accesses.end() ? nullptr : &*access;
    };
    const auto head_slot = access_at(walk_graph, walk_entry, 1U);
    const auto last_slot = access_at(walk_graph, walk_entry, 3U);
    const auto loop_value_access = access_at(walk_graph, walk_entry + 0x12U, 1U);
    const auto loop_next_access = access_at(walk_graph, walk_entry + 0x12U, 3U);
    const auto next_value_access = access_at(walk_graph, walk_entry + 0x13U, 1U);
    const auto last_value_access = access_at(walk_graph, walk_entry + 0x16U, 1U);
    const auto splice_next_access = access_at(splice_graph, splice_entry + 1U, 0U);
    const auto splice_previous_access = access_at(splice_graph, splice_entry + 3U, 0U);
    ASSERT_NE(head_slot, nullptr);
    ASSERT_NE(last_slot, nullptr);
    ASSERT_NE(loop_value_access, nullptr);
    ASSERT_NE(loop_next_access, nullptr);
    ASSERT_NE(next_value_access, nullptr);
    ASSERT_NE(last_value_access, nullptr);
    ASSERT_NE(splice_next_access, nullptr);
    ASSERT_NE(splice_previous_access, nullptr);

    FixtureOracleManifest machine_oracle;
    machine_oracle.case_id = "s1-10-nullable-recursive-linked-nodes";
    machine_oracle.abi_profile_id = profile.id;
    machine_oracle.pointer_width_bits = 64U;
    machine_oracle.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{walk.function.key, Address{AddressSpaceId{"ram"}, walk_entry}, 1U},
            8U, false, 0, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{walk.function.key, Address{AddressSpaceId{"ram"}, walk_entry}, 3U},
            8U, false, 8, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{walk.function.key, Address{AddressSpaceId{"ram"}, walk_entry + 0x12U}, 1U},
            8U, false, 0x10, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{walk.function.key, Address{AddressSpaceId{"ram"}, walk_entry + 0x12U}, 3U},
            8U, false, 0, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{walk.function.key, Address{AddressSpaceId{"ram"}, walk_entry + 0x13U}, 1U},
            8U, false, 0x10, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{walk.function.key, Address{AddressSpaceId{"ram"}, walk_entry + 0x16U}, 1U},
            8U, false, 0x10, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{splice.function.key, Address{AddressSpaceId{"ram"}, splice_entry + 1U}, 0U},
            8U, true, 0, 0U, true, PcodeOpcode::store, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{splice.function.key, Address{AddressSpaceId{"ram"}, splice_entry + 3U}, 0U},
            8U, true, 8, 1U, true, PcodeOpcode::store, AddressSpaceId{"ram"}},
    };
    machine_oracle.machine_calls = {
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{self_splice.function.key,
                                   Address{AddressSpaceId{"ram"}, self_splice_entry + 3U}, 0U},
            GlobalDfgCallKind::direct, splice_entry},
    };
    const std::vector<FixtureOracleFunctionGraph> raw_functions{
        {walk.function.key, *walk_graph_result},
        {splice.function.key, *splice_graph_result},
        {self_splice.function.key, *self_splice_graph_result},
    };
    ASSERT_TRUE(verify_fixture_machine_manifest(machine_oracle, raw_functions));

    const auto node_phi = find_value(
        walk_graph, GlobalDfgValueKind::phi, storage("register", 0x40U, 8U));
    const auto next_pointer = find_value(
        walk_graph, GlobalDfgValueKind::operation_output, storage("unique", walk_entry + 0x150U, 8U));
    ASSERT_NE(node_phi, nullptr) << "The loop's current node must be represented by a bounded SSA PHI.";
    ASSERT_NE(next_pointer, nullptr);
    ASSERT_EQ(node_phi->inputs.size(), 2U);
    ASSERT_EQ(node_phi->phi_incoming_edges.size(), 2U);
    const auto back_edge_slot = std::ranges::find_if(node_phi->phi_incoming_edges, [&](GlobalDfgId edge_id) {
        return std::ranges::any_of(walk_graph.cfg_edges, [&](const GlobalDfgCfgEdge& edge) {
            return edge.id == edge_id && edge.is_back_edge;
        });
    });
    ASSERT_NE(back_edge_slot, node_phi->phi_incoming_edges.end());
    EXPECT_EQ(std::ranges::count_if(node_phi->phi_incoming_edges, [&](GlobalDfgId edge_id) {
                  return std::ranges::any_of(walk_graph.cfg_edges, [&](const GlobalDfgCfgEdge& edge) {
                      return edge.id == edge_id && edge.is_back_edge;
                  });
              }), 1);
    EXPECT_EQ(std::ranges::count_if(walk_graph.operations, [](const GlobalDfgOperation& operation) {
                  return operation.low_pcode.opcode == PcodeOpcode::cbranch;
              }), 4)
        << "The head, iteration bound, next pointer, and last pointer each have explicit branch alternatives.";
    EXPECT_TRUE(walk_graph.dominance_complete)
        << "A closed, machine-described loop should have complete dominance even though it may cycle.";

    const auto model_result = semantic_service->build(*global_dfg, "s1-10-nullable-recursive-links-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    /// Resolves one local graph node through the shared typed fixture oracle.
    /// @param function Function key that scopes the graph-local identity.
    /// @param kind Node namespace that distinguishes operations from SSA values.
    /// @param local_id Identity assigned by the immutable Global DFG graph.
    /// @return Dense occurrence handle in this model generation, or no value if indexing omitted the node.
    const auto occurrence_for = [&](const FunctionKey& function, SemanticNodeKind kind, GlobalDfgId local_id) {
        return fixture_occurrence(model, FixtureNodeAnchor{function, kind, local_id});
    };

    /// Maps one raw memory operation to its exact field observation in the generated model.
    /// @param function Function identity that scopes the local operation ID.
    /// @param access Machine access whose P-code provenance must survive semantic indexing.
    /// @return Matching field observation or null if the operation lost its owner/range fact.
    std::deque<SemanticFieldObservation> retained_field_rows;
    const auto field_for = [&](const FunctionKey& function, const GlobalDfgMemoryAccess& access)
        -> const SemanticFieldObservation* {
        const auto operation_occurrence = occurrence_for(function, SemanticNodeKind::operation, access.operation);
        if (!operation_occurrence)
            return nullptr;
        const auto field = std::ranges::find(model.fields, *operation_occurrence,
                                             &SemanticFieldObservation::operation_occurrence);
        if (field == model.fields.end())
            return nullptr;
        retained_field_rows.push_back(*field);
        return &retained_field_rows.back();
    };
    const auto* head_field = field_for(walk.function.key, *head_slot);
    const auto* last_field = field_for(walk.function.key, *last_slot);
    const auto* value_field = field_for(walk.function.key, *loop_value_access);
    const auto* next_field = field_for(walk.function.key, *loop_next_access);
    const auto* next_value_field = field_for(walk.function.key, *next_value_access);
    const auto* last_value_field = field_for(walk.function.key, *last_value_access);
    const auto* splice_next_field = field_for(splice.function.key, *splice_next_access);
    const auto* splice_previous_field = field_for(splice.function.key, *splice_previous_access);
    ASSERT_NE(head_field, nullptr);
    ASSERT_NE(last_field, nullptr);
    ASSERT_NE(value_field, nullptr);
    ASSERT_NE(next_field, nullptr);
    ASSERT_NE(next_value_field, nullptr);
    ASSERT_NE(last_value_field, nullptr);
    ASSERT_NE(splice_next_field, nullptr);
    ASSERT_NE(splice_previous_field, nullptr);
    EXPECT_EQ(head_field->byte_offset, 0);
    EXPECT_EQ(last_field->byte_offset, 8);
    EXPECT_EQ(value_field->byte_offset, 0x10);
    EXPECT_EQ(next_field->byte_offset, 0);
    EXPECT_EQ(next_value_field->byte_offset, 0x10);
    EXPECT_EQ(last_value_field->byte_offset, 0x10);
    EXPECT_EQ(splice_next_field->byte_offset, 0);
    EXPECT_EQ(splice_previous_field->byte_offset, 8);
    EXPECT_EQ(head_field->owner_group, last_field->owner_group)
        << "Both World slots belong to the World view, not either linked node.";
    EXPECT_NE(head_field->owner_group, value_field->owner_group);
    EXPECT_EQ(value_field->owner_group, next_field->owner_group)
        << "The loop reads value and next from the same current-node pointer view.";
    EXPECT_NE(next_value_field->owner_group, next_field->owner_group)
        << "The null-guarded next->value access is owned by the pointee, not the pointer slot.";
    EXPECT_EQ(splice_next_field->access_width_bytes, 8U);
    EXPECT_EQ(splice_previous_field->access_width_bytes, 8U);
    EXPECT_TRUE(value_field->context_id < model.contexts.size())
        << "The current-node value access remains qualified by the non-null and loop-bound path.";
    EXPECT_TRUE(next_value_field->context_id < model.contexts.size())
        << "The nested value access remains qualified by the next != null branch.";
    EXPECT_TRUE(last_value_field->context_id < model.contexts.size())
        << "The last-node access remains qualified by the last != null branch.";
    EXPECT_LT(model.object_groups.size(), 24U)
        << "The bounded SSA loop must not clone one semantic object view per dynamic list iteration.";
    EXPECT_LT(model.statistics.pointer_propagation_depth, 32U)
        << "Recursive next-pointer provenance must converge within the configured finite transfer budget.";

    const auto object_group = head_field->owner_group;
    EXPECT_FALSE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return field.owner_group == object_group && field.byte_offset >= 0x10;
    })) << "Pointee value offsets must not be flattened into the World layout.";
    ASSERT_TRUE(next_field->content_occurrence);
    const auto next_pointer_occurrence = occurrence_for(
        walk.function.key, SemanticNodeKind::value, next_pointer->id);
    const auto phi_occurrence = occurrence_for(
        walk.function.key, SemanticNodeKind::value, node_phi->id);
    ASSERT_TRUE(next_pointer_occurrence);
    ASSERT_TRUE(phi_occurrence);
    const auto next_pointee_view = std::ranges::find_if(model.object_groups, [&](const SemanticObjectGroup& group) {
        return std::ranges::find(group.root_occurrences, *next_field->content_occurrence) !=
               group.root_occurrences.end();
    });
    ASSERT_NE(next_pointee_view, model.object_groups.end())
        << "The stored next pointer value remains a queryable pointee root.";
    ASSERT_LT(next_field->owner_group, model.object_groups.size());
    ASSERT_LT(next_pointee_view->id, model.object_groups.size());
    EXPECT_NE(next_field->owner_group, next_pointee_view->id)
        << "The next pointer slot's storage owner differs from the object reached by its loaded contents.";
    EXPECT_TRUE(std::ranges::find(model.object_groups[next_field->owner_group].related_object_groups,
                                  next_pointee_view->id) !=
                model.object_groups[next_field->owner_group].related_object_groups.end())
        << "The recursive link path stays navigable while preserving pointer indirection.";
    EXPECT_EQ(next_value_field->owner_group, next_pointee_view->id)
        << "The guarded nested dereference must land on the view rooted at the loaded next pointer.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        const bool endpoints_match =
            (relation.source_occurrence == *phi_occurrence &&
             relation.destination_occurrence == *next_pointer_occurrence) ||
            (relation.source_occurrence == *next_pointer_occurrence &&
             relation.destination_occurrence == *phi_occurrence);
        return endpoints_match && relation.kind == SemanticRelationKind::same_object &&
               relation.strength == SemanticEvidenceStrength::must;
    })) << "A loop back-edge or self-link possibility cannot prove the current and next node are one object.";

    const auto self_call = std::ranges::find_if(self_splice_graph.call_boundaries, [&](const auto& boundary) {
        return boundary.kind == GlobalDfgCallKind::direct && boundary.direct_target == splice_entry;
    });
    ASSERT_NE(self_call, self_splice_graph.call_boundaries.end());
    const auto first_actual = global_dfg->resolve_call_input(
        self_call->id, GlobalDfgLocation{storage("register", 0x08U, 8U), false, {}});
    const auto second_actual = global_dfg->resolve_call_input(
        self_call->id, GlobalDfgLocation{storage("register", 0x10U, 8U), false, {}});
    ASSERT_TRUE(first_actual);
    ASSERT_TRUE(second_actual);
    ASSERT_FALSE(first_actual->has_unresolved_remainder) << first_actual->incomplete_reason;
    ASSERT_FALSE(second_actual->has_unresolved_remainder) << second_actual->incomplete_reason;
    ASSERT_EQ(first_actual->alternatives.size(), 1U);
    ASSERT_EQ(second_actual->alternatives.size(), 1U);
    ASSERT_TRUE(first_actual->alternatives.front().value.value_id);
    ASSERT_TRUE(second_actual->alternatives.front().value.value_id);
    const auto first_actual_occurrence = occurrence_for(
        self_splice.function.key, SemanticNodeKind::value,
        *first_actual->alternatives.front().value.value_id);
    const auto second_actual_occurrence = occurrence_for(
        self_splice.function.key, SemanticNodeKind::value,
        *second_actual->alternatives.front().value.value_id);
    ASSERT_TRUE(first_actual_occurrence);
    ASSERT_TRUE(second_actual_occurrence);
    /// Finds the input node feeding one resolver-selected COPY result at this call boundary.
    /// @param value_id Resolved caller-side SSA value for an actual argument.
    /// @return The COPY's sole source value, or no value if resolution did not land on a direct COPY output.
    /// @pre The fixture deliberately materializes each actual argument with one Low P-code COPY.
    const auto copied_actual_source = [&](GlobalDfgId value_id) -> std::optional<GlobalDfgId> {
        const auto value = std::ranges::find(self_splice_graph.values, value_id, &GlobalDfgValue::id);
        if (value == self_splice_graph.values.end() || !value->defining_operation)
            return std::nullopt;
        const auto definition = std::ranges::find(self_splice_graph.operations, *value->defining_operation,
                                                  &GlobalDfgOperation::id);
        if (definition == self_splice_graph.operations.end() ||
            definition->low_pcode.opcode != PcodeOpcode::copy || definition->inputs.size() != 1U)
            return std::nullopt;
        return definition->inputs.front();
    };
    const auto first_source = copied_actual_source(*first_actual->alternatives.front().value.value_id);
    const auto second_source = copied_actual_source(*second_actual->alternatives.front().value.value_id);
    ASSERT_TRUE(first_source);
    ASSERT_TRUE(second_source);
    EXPECT_EQ(first_source, second_source)
        << "The self-splice case intentionally supplies the same SSA pointer source to both ABI positions.";
    const auto source_occurrence = occurrence_for(self_splice.function.key, SemanticNodeKind::value, *first_source);
    ASSERT_TRUE(source_occurrence);
    for (const auto actual_occurrence : {*first_actual_occurrence, *second_actual_occurrence}) {
        EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
            return relation.kind == SemanticRelationKind::exact_bits &&
                   relation.source_occurrence == *source_occurrence &&
                   relation.destination_occurrence == actual_occurrence;
        })) << "Each resolved argument must preserve exact bits from the shared saved pointer value.";
    }

    const auto build_span = std::ranges::find_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build";
    });
    ASSERT_NE(build_span, spans.spans().end()) << "The recursive fixture must remain observable at build scope.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.type_constraints";
    })) << "Pointer-view propagation must expose its aggregate instrumentation boundary.";

    const auto head_value = find_value(
        walk_graph, GlobalDfgValueKind::operation_output, storage("unique", walk_entry + 0x108U, 8U));
    ASSERT_NE(head_value, nullptr);
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        {walk.function.key, head_value->id, false, walk_graph.graph_version},
        {walk.function.key, next_pointer->id, false, walk_graph.graph_version},
    };
    const std::vector<SemanticReportFunction> report_functions{
        {walk, *walk_graph_result,
         "struct FxLink { FxLink *next; FxLink *previous; unsigned long long value; };\n"
         "struct FxWorld { FxLink *head; FxLink *last; };\n"
         "void fx_link_walk(FxWorld *world) {\n"
         "    FxLink *node = world->head;\n"
         "    for (unsigned int k = 0; node != nullptr && k != 64; ++k) {\n"
         "        (void)node->value;\n"
         "        FxLink *next = node->next;\n"
         "        if (next != nullptr) (void)next->value;\n"
         "        node = next;\n"
         "    }\n"
         "    if (world->last != nullptr) (void)world->last->value;\n"
         "}"},
        {splice, *splice_graph_result,
         "struct FxLink { FxLink *next; FxLink *previous; unsigned long long value; };\n"
         "void fx_link_splice(FxLink *a, FxLink *b) {\n"
         "    a->next = b;\n"
         "    b->previous = a;\n"
         "}"},
        {self_splice, *self_splice_graph_result,
         "void fx_link_self_splice(FxLink *node) {\n"
         "    fx_link_splice(node, node);\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "S1_10LinkedNodeCycleKeepsObjectViewsSeparate",
        "This machine-only program walks nullable World head/last pointers through a bounded loop, reads a guarded "
        "nested next->value path and recursive "
        "Link fields, stores reciprocal next/previous links, and invokes splice once with the same actual pointer in "
        "both argument positions. The report must keep pointer-slot storage, loaded pointee views, loop recurrence, "
        "and call-boundary aliasing inspectable without treating every node as one runtime object.",
        report_functions, model,
        {"World head and last are pointer slots at +0x00 and +0x08; Link next and value are observed at +0x00 and "
         "+0x10. The nested next->value read is dominated by next != null, and the loop is bounded at 64 visits.",
         "The loop's next LOAD is an exact back-edge PHI alternative; a separate null-guarded next->value read "
         "proves that the loaded pointer reaches a pointee view distinct from the pointer slot's owner.",
         "The self-splice resolver binds both callee argument positions to bit-identical caller values at its one "
         "callsite; the generic Link layout remains only a candidate shape."},
        {"A reusable recursive Link layout candidate is compatible with repeated next-pointer observations."},
        {"The linked node, its next pointee, and the World containing head/last are one proven runtime object.",
         "The splice function's two formal pointers are globally equal or disjoint independent of invocation.",
         "The static loop body is duplicated into one semantic object group per dynamic iteration."},
        {}, traversal_origins,
        {"Backward and forward traversal from the loaded head pointer show World.head -> Link.next -> the loop PHI "
         "and the null-guarded child value read.",
         "Traversal from the loaded next pointer follows its null check, child LOAD and loop back-edge route; it "
         "remains finite even when the runtime link can point back to itself."});
}

/// Verifies S1.4 keeps a returned pointee distinct from its parent and preserves conditional return alternatives.
/// The fixture has three real functions: one returns `p->next`, one returns either `p` or `p->next`, and a caller
/// dereferences both results. Matched call/return resolution must retain both alternatives without flattening the
/// pointee's +0x08 field into the parent object's address space.
TEST(ClassRecoveryStress, InterproceduralChildReturnsKeepPointeeViewsSeparate) {
    constexpr std::uint64_t next_entry = 0x980100U;
    constexpr std::uint64_t choose_entry = 0x980200U;
    constexpr std::uint64_t caller_entry = 0x980300U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rdx = storage("register", 0x10U, 8U);
    const auto rax = storage("register", 0x00U, 8U);

    /// Builds a direct call with a real interprocedural boundary and a continuing caller block.
    /// @param function Caller function name used to scope the emitted instruction.
    /// @param address Instruction address of the call operation.
    /// @param target Callee entry address used by the direct target resolver.
    /// @return One Low-P-code call instruction with explicit fallthrough control flow.
    const auto direct_call = [&](std::string_view function, std::uint64_t address, std::uint64_t target) {
        FlowInfo flow;
        flow.kind = FlowKind::call;
        flow.target = Address{AddressSpaceId{"ram"}, target};
        flow.has_fallthrough = true;
        return instruction(function, Address{AddressSpaceId{"ram"}, address},
                           {operation(PcodeOpcode::call, std::nullopt, {storage("const", target, 8U)})},
                           std::move(flow));
    };

    auto get_next = function_input("s1_4_get_next", "ram", next_entry, {
        instruction("s1_4_get_next", Address{AddressSpaceId{"ram"}, next_entry}, {
            operation(PcodeOpcode::int_add, storage("unique", next_entry + 0x100U, 8U),
                      {rcx, storage("const", 0U, 8U)}),
        }),
        instruction("s1_4_get_next", Address{AddressSpaceId{"ram"}, next_entry + 1U}, {
            operation(PcodeOpcode::load, storage("unique", next_entry + 0x108U, 8U),
                      {storage("const", 1U, 8U), storage("unique", next_entry + 0x100U, 8U)},
                      memory_space("ram")),
        }),
        instruction("s1_4_get_next", Address{AddressSpaceId{"ram"}, next_entry + 2U}, {
            operation(PcodeOpcode::copy, rax, {storage("unique", next_entry + 0x108U, 8U)}),
        }),
        instruction("s1_4_get_next", Address{AddressSpaceId{"ram"}, next_entry + 3U}, {
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });

    auto choose_next_or_self = function_input("s1_4_choose_next_or_self", "ram", choose_entry, {
        instruction("s1_4_choose_next_or_self", Address{AddressSpaceId{"ram"}, choose_entry}, {
            operation(PcodeOpcode::int_equal, storage("unique", choose_entry + 0x100U, 1U),
                      {storage("register", 0x10U, 4U), storage("const", 1U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", choose_entry + 3U, 8U), storage("unique", choose_entry + 0x100U, 1U)}),
        }, conditional_flow("ram", choose_entry + 3U)),
        instruction("s1_4_choose_next_or_self", Address{AddressSpaceId{"ram"}, choose_entry + 1U}, {
            operation(PcodeOpcode::copy, rax, {rcx}),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", choose_entry + 4U, 8U)}),
        }, branch_flow("ram", choose_entry + 4U)),
        instruction("s1_4_choose_next_or_self", Address{AddressSpaceId{"ram"}, choose_entry + 3U}, {
            operation(PcodeOpcode::int_add, storage("unique", choose_entry + 0x108U, 8U),
                      {rcx, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, storage("unique", choose_entry + 0x110U, 8U),
                      {storage("const", 1U, 8U), storage("unique", choose_entry + 0x108U, 8U)},
                      memory_space("ram")),
            operation(PcodeOpcode::copy, rax, {storage("unique", choose_entry + 0x110U, 8U)}),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", choose_entry + 4U, 8U)}),
        }, branch_flow("ram", choose_entry + 4U)),
        instruction("s1_4_choose_next_or_self", Address{AddressSpaceId{"ram"}, choose_entry + 4U}, {
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });

    auto caller = function_input("s1_4_child_return_caller", "ram", caller_entry, {
        instruction("s1_4_child_return_caller", Address{AddressSpaceId{"ram"}, caller_entry}, {
            operation(PcodeOpcode::copy, storage("register", 0x18U, 8U), {rcx}),
            operation(PcodeOpcode::copy, storage("register", 0x30U, 8U), {rdx}),
        }),
        direct_call("s1_4_child_return_caller", caller_entry + 1U, next_entry),
        instruction("s1_4_child_return_caller", Address{AddressSpaceId{"ram"}, caller_entry + 2U}, {
            operation(PcodeOpcode::int_add, storage("unique", caller_entry + 0x100U, 8U),
                      {rax, storage("const", 0x08U, 8U)}),
        }),
        instruction("s1_4_child_return_caller", Address{AddressSpaceId{"ram"}, caller_entry + 3U}, {
            operation(PcodeOpcode::load, storage("unique", caller_entry + 0x108U, 4U),
                      {storage("const", 1U, 8U), storage("unique", caller_entry + 0x100U, 8U)},
                      memory_space("ram")),
        }),
        instruction("s1_4_child_return_caller", Address{AddressSpaceId{"ram"}, caller_entry + 4U}, {
            operation(PcodeOpcode::copy, rcx, {storage("register", 0x18U, 8U)}),
            operation(PcodeOpcode::copy, storage("register", 0x10U, 4U), {storage("register", 0x30U, 4U)}),
        }),
        direct_call("s1_4_child_return_caller", caller_entry + 5U, choose_entry),
        instruction("s1_4_child_return_caller", Address{AddressSpaceId{"ram"}, caller_entry + 6U}, {
            operation(PcodeOpcode::int_add, storage("unique", caller_entry + 0x110U, 8U),
                      {rax, storage("const", 0x08U, 8U)}),
        }),
        instruction("s1_4_child_return_caller", Address{AddressSpaceId{"ram"}, caller_entry + 7U}, {
            operation(PcodeOpcode::load, storage("unique", caller_entry + 0x118U, 4U),
                      {storage("const", 1U, 8U), storage("unique", caller_entry + 0x110U, 8U)},
                      memory_space("ram")),
        }),
        instruction("s1_4_child_return_caller", Address{AddressSpaceId{"ram"}, caller_entry + 8U}, {
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });

    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    get_next.calling_convention_profile = **profile_result;
    choose_next_or_self.calling_convention_profile = **profile_result;
    caller.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto get_next_graph = global_dfg->build_function(get_next);
    const auto choose_graph = global_dfg->build_function(choose_next_or_self);
    const auto caller_graph = global_dfg->build_function(caller);
    ASSERT_TRUE(get_next_graph) << get_next_graph.error().message;
    ASSERT_TRUE(choose_graph) << choose_graph.error().message;
    ASSERT_TRUE(caller_graph) << caller_graph.error().message;

    /// Finds one static call boundary by its direct callee entry, keeping later queries callsite-specific.
    /// @param graph Immutable local graph that owns the boundary list.
    /// @param target Callee entry address to match.
    /// @return Iterator to the matching boundary, or graph.call_boundaries.end() when absent.
    const auto find_direct_call = [](const GlobalDfgLocalGraph& graph, std::uint64_t target) {
        return std::ranges::find_if(graph.call_boundaries, [&](const GlobalDfgCallBoundary& call) {
            return call.direct_target == target;
        });
    };
    const auto direct_next_call = find_direct_call(**caller_graph, next_entry);
    const auto conditional_call = find_direct_call(**caller_graph, choose_entry);
    ASSERT_NE(direct_next_call, (*caller_graph)->call_boundaries.end());
    ASSERT_NE(conditional_call, (*caller_graph)->call_boundaries.end());

    /// Resolves an exact source Low P-code operation so raw access manifests cannot alias equal local IDs.
    /// @param graph Immutable function graph that owns the operation.
    /// @param address Instruction address carrying the operation.
    /// @param ordinal Original Low P-code ordinal within that instruction.
    /// @return Iterator to the operation or `graph.operations.end()` when the raw instruction is missing.
    const auto operation_at = [](const GlobalDfgLocalGraph& graph, std::uint64_t address, std::uint32_t ordinal) {
        return std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& operation) {
            return operation.instruction_address == Address{AddressSpaceId{"ram"}, address} &&
                   operation.pcode_ordinal == ordinal;
        });
    };
    const auto next_pointer_load = operation_at(**get_next_graph, next_entry + 1U, 0U);
    const auto conditional_pointer_load = operation_at(**choose_graph, choose_entry + 3U, 1U);
    const auto direct_child_field_load = operation_at(**caller_graph, caller_entry + 3U, 0U);
    const auto conditional_child_field_load = operation_at(**caller_graph, caller_entry + 7U, 0U);
    ASSERT_NE(next_pointer_load, (*get_next_graph)->operations.end());
    ASSERT_NE(conditional_pointer_load, (*choose_graph)->operations.end());
    ASSERT_NE(direct_child_field_load, (*caller_graph)->operations.end());
    ASSERT_NE(conditional_child_field_load, (*caller_graph)->operations.end());
    EXPECT_EQ(next_pointer_load->low_pcode.opcode, PcodeOpcode::load);
    EXPECT_EQ(conditional_pointer_load->low_pcode.opcode, PcodeOpcode::load);
    EXPECT_EQ(direct_child_field_load->low_pcode.opcode, PcodeOpcode::load);
    EXPECT_EQ(conditional_child_field_load->low_pcode.opcode, PcodeOpcode::load);
    ASSERT_EQ(direct_child_field_load->inputs.size(), 2U);
    ASSERT_EQ(conditional_child_field_load->inputs.size(), 2U);
    const auto raw_call_effect = [&](const GlobalDfgCallBoundary& call) {
        return std::ranges::find_if((*caller_graph)->values, [&](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax &&
                   value.call_site == call.id;
        });
    };
    const auto direct_call_effect = raw_call_effect(*direct_next_call);
    const auto conditional_call_effect = raw_call_effect(*conditional_call);
    ASSERT_NE(direct_call_effect, (*caller_graph)->values.end());
    ASSERT_NE(conditional_call_effect, (*caller_graph)->values.end());
    /// Confirms each caller field address is explicitly derived from its matching RAX effect and +0x08 constant.
    /// @param load Exact caller-side field LOAD whose address input is being checked.
    /// @param expected_call_effect RAX call effect that must feed the address calculation.
    /// @return Iterator to the defining INT_ADD when the raw operand route has the required form.
    const auto field_address_add = [&](const GlobalDfgOperation& load, GlobalDfgId expected_call_effect) {
        if (load.inputs.size() != 2U)
            return (*caller_graph)->operations.end();
        const auto address_definition = std::ranges::find_if(
            (*caller_graph)->operations, [&](const GlobalDfgOperation& candidate) {
                return candidate.output == load.inputs.back() && candidate.low_pcode.opcode == PcodeOpcode::int_add;
            });
        if (address_definition == (*caller_graph)->operations.end() || address_definition->inputs.size() != 2U ||
            address_definition->inputs.front() != expected_call_effect)
            return (*caller_graph)->operations.end();
        const auto displacement = std::ranges::find((*caller_graph)->values, address_definition->inputs.back(),
                                                    &GlobalDfgValue::id);
        if (displacement == (*caller_graph)->values.end() || displacement->constant_value != 0x08U)
            return (*caller_graph)->operations.end();
        return address_definition;
    };
    const auto direct_field_address = field_address_add(*direct_child_field_load, direct_call_effect->id);
    const auto conditional_field_address = field_address_add(*conditional_child_field_load,
                                                             conditional_call_effect->id);
    EXPECT_NE(direct_field_address, (*caller_graph)->operations.end())
        << "The direct child's field LOAD must use direct-call RAX plus eight bytes.";
    EXPECT_NE(conditional_field_address, (*caller_graph)->operations.end())
        << "The conditional result's field LOAD must use its own call-site RAX plus eight bytes.";

    FixtureOracleManifest child_return_manifest;
    child_return_manifest.case_id = "s1-4-pointee-and-conditional-return-views";
    child_return_manifest.abi_profile_id = (**profile_result).id;
    child_return_manifest.pointer_width_bits = 64U;
    child_return_manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{get_next.function.key, Address{AddressSpaceId{"ram"}, next_entry + 1U}, 0U},
            8U, false, 0, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{choose_next_or_self.function.key,
                                   Address{AddressSpaceId{"ram"}, choose_entry + 3U}, 1U},
            8U, false, 0, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{caller.function.key, Address{AddressSpaceId{"ram"}, caller_entry + 3U}, 0U},
            4U, false, std::nullopt, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{caller.function.key, Address{AddressSpaceId{"ram"}, caller_entry + 7U}, 0U},
            4U, false, std::nullopt, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
    };
    child_return_manifest.machine_calls = {
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{caller.function.key, Address{AddressSpaceId{"ram"}, caller_entry + 1U}, 0U},
            GlobalDfgCallKind::direct, next_entry},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{caller.function.key, Address{AddressSpaceId{"ram"}, caller_entry + 5U}, 0U},
            GlobalDfgCallKind::direct, choose_entry},
    };
    const std::vector<FixtureOracleFunctionGraph> child_return_graphs{
        {get_next.function.key, *get_next_graph}, {choose_next_or_self.function.key, *choose_graph},
        {caller.function.key, *caller_graph}};
    ASSERT_TRUE(verify_fixture_machine_manifest(child_return_manifest, child_return_graphs));

    const auto direct_return = global_dfg->resolve_call_output(
        direct_next_call->id, GlobalDfgLocation{rax, false, {}});
    const auto conditional_return = global_dfg->resolve_call_output(
        conditional_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(direct_return);
    ASSERT_TRUE(conditional_return);
    EXPECT_FALSE(direct_return->has_unresolved_remainder) << direct_return->incomplete_reason;
    EXPECT_FALSE(conditional_return->has_unresolved_remainder) << conditional_return->incomplete_reason;
    ASSERT_EQ(direct_return->alternatives.size(), 1U);
    ASSERT_EQ(conditional_return->alternatives.size(), 2U)
        << "The conditional callee's self and loaded-child return routes must remain separate.";
    std::set<std::string> return_guards;
    std::set<GlobalDfgId> return_values;
    std::ostringstream return_diagnostics;
    for (const auto& alternative : conditional_return->alternatives) {
        ASSERT_TRUE(alternative.value.function);
        EXPECT_EQ(*alternative.value.function, choose_next_or_self.function.key);
        return_guards.insert(alternative.guard);
        if (alternative.value.value_id)
            return_values.insert(*alternative.value.value_id);
        return_diagnostics << "guard=" << alternative.guard << ", value="
                           << (alternative.value.value_id ? std::to_string(*alternative.value.value_id) : "none")
                           << '\n';
        if (!alternative.value.value_id)
            continue;
        const auto return_value = std::ranges::find((*choose_graph)->values, *alternative.value.value_id,
                                                    &GlobalDfgValue::id);
        ASSERT_NE(return_value, (*choose_graph)->values.end());
        ASSERT_TRUE(return_value->defining_operation);
        const auto return_operation = std::ranges::find((*choose_graph)->operations,
                                                       *return_value->defining_operation,
                                                       &GlobalDfgOperation::id);
        ASSERT_NE(return_operation, (*choose_graph)->operations.end());
        ASSERT_EQ(return_operation->low_pcode.opcode, PcodeOpcode::copy);
        const bool returns_loaded_child = std::ranges::any_of(return_operation->inputs, [&](GlobalDfgId input_id) {
            const auto input = std::ranges::find((*choose_graph)->values, input_id, &GlobalDfgValue::id);
            if (input == (*choose_graph)->values.end() || !input->defining_operation)
                return false;
            const auto definition = std::ranges::find((*choose_graph)->operations, *input->defining_operation,
                                                      &GlobalDfgOperation::id);
            return definition != (*choose_graph)->operations.end() &&
                   definition->low_pcode.opcode == PcodeOpcode::load;
        });
        const bool guard_selects_child = alternative.guard.find("==") != std::string::npos &&
                                         alternative.guard.find("!=") == std::string::npos;
        const bool guard_selects_self = alternative.guard.find("!=") != std::string::npos;
        EXPECT_EQ(returns_loaded_child, guard_selects_child)
            << "Each return value must keep the branch predicate attached to its actual source: "
            << return_diagnostics.str();
        EXPECT_TRUE(guard_selects_child || guard_selects_self)
            << "An unresolved branch must not be presented as a concrete return alternative.";
    }
    ASSERT_EQ(return_guards.size(), 2U) << return_diagnostics.str();
    EXPECT_EQ(return_values.size(), 2U)
        << "Mutually exclusive `return p` and `return p->next` paths must not collapse to one value.";

    const auto model_result = service->build(*global_dfg, "stress-s1-4-child-return-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto parent_slot = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.byte_offset == 0 && field.access_width_bytes == 8U &&
               field.operation_occurrence < model.occurrences.size() &&
               model.functions[model.occurrences[field.operation_occurrence].function_index].function ==
                   get_next.function.key;
    });
    const auto returned_child_read = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x08 && field.access_width_bytes == 4U &&
               field.operation_occurrence < model.occurrences.size() &&
               model.functions[model.occurrences[field.operation_occurrence].function_index].function ==
                   caller.function.key;
    });
    ASSERT_NE(parent_slot, model.fields.end());
    ASSERT_NE(returned_child_read, model.fields.end());
    const auto* parent_receiver_entry = find_value(
        **get_next_graph, GlobalDfgValueKind::local_entry, rcx);
    ASSERT_NE(parent_receiver_entry, nullptr);
    ASSERT_TRUE(next_pointer_load->output);
    ASSERT_TRUE(direct_return->alternatives.front().value.value_id);
    ASSERT_EQ(conditional_return->alternatives.size(), 2U);
    for (const auto& alternative : conditional_return->alternatives)
        ASSERT_TRUE(alternative.value.value_id);

    child_return_manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{get_next.function.key, Address{AddressSpaceId{"ram"}, next_entry + 1U}, 0U},
            0, 8U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{choose_next_or_self.function.key,
                                   Address{AddressSpaceId{"ram"}, choose_entry + 3U}, 1U},
            0, 8U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{caller.function.key, Address{AddressSpaceId{"ram"}, caller_entry + 3U}, 0U},
            0x08, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{caller.function.key, Address{AddressSpaceId{"ram"}, caller_entry + 7U}, 0U},
            0x08, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
    };
    child_return_manifest.relations = {
        FixtureExpectedRelation{
            FixtureNodeAnchor{get_next.function.key, SemanticNodeKind::value,
                              direct_return->alternatives.front().value.value_id.value()},
            FixtureNodeAnchor{caller.function.key, SemanticNodeKind::value, direct_call_effect->id},
            SemanticRelationKind::call_return, FixtureOracleCertainty::must,
            SemanticEvidenceStrength::may, false, SemanticTransformationKind::call_return},
        FixtureExpectedRelation{
            FixtureNodeAnchor{get_next.function.key, SemanticNodeKind::value, parent_receiver_entry->id},
            FixtureNodeAnchor{get_next.function.key, SemanticNodeKind::value, *next_pointer_load->output},
            SemanticRelationKind::same_object, FixtureOracleCertainty::must_not,
            SemanticEvidenceStrength::must, true},
    };
    for (const auto& alternative : conditional_return->alternatives)
        child_return_manifest.relations.push_back(FixtureExpectedRelation{
            FixtureNodeAnchor{choose_next_or_self.function.key, SemanticNodeKind::value,
                              alternative.value.value_id.value()},
            FixtureNodeAnchor{caller.function.key, SemanticNodeKind::value, conditional_call_effect->id},
            SemanticRelationKind::call_return, FixtureOracleCertainty::must,
            SemanticEvidenceStrength::may, false, SemanticTransformationKind::call_return});
    child_return_manifest.frontiers = {
        FixtureExpectedFrontier{"call_return_incomplete", caller.function.key},
    };
    verify_fixture_semantic_manifest(child_return_manifest, model, child_return_graphs);
    EXPECT_NE(parent_slot->owner_group, returned_child_read->owner_group)
        << "The returned pointer's +0x08 payload belongs to the pointee view, not the parent's +0x00 slot owner.";
    ASSERT_TRUE(parent_slot->content_occurrence);
    EXPECT_TRUE(std::ranges::any_of(model.object_groups, [&](const SemanticObjectGroup& group) {
        return group.id != parent_slot->owner_group &&
               std::ranges::find(group.root_occurrences, *parent_slot->content_occurrence) !=
                   group.root_occurrences.end();
    })) << "The loaded `next` value must form a distinct pointee root view.";
    const auto conditional_call_occurrence = std::ranges::find_if(
        model.occurrences, [&](const SemanticOccurrence& occurrence) {
            return occurrence.kind == SemanticNodeKind::operation &&
                   model.functions[occurrence.function_index].function == caller.function.key &&
                   occurrence.local_id == conditional_call->operation;
        });
    ASSERT_NE(conditional_call_occurrence, model.occurrences.end());
    const auto conditional_call_occurrence_id = static_cast<std::uint32_t>(
        conditional_call_occurrence - model.occurrences.begin());
    std::set<std::uint32_t> conditional_return_contexts;
    std::set<std::string> conditional_return_guards;
    for (const auto& relation : model.relations)
        if (relation.kind == SemanticRelationKind::call_return && relation.boundary_occurrence &&
            *relation.boundary_occurrence == conditional_call_occurrence_id &&
            relation.context_id != std::numeric_limits<std::uint32_t>::max()) {
            conditional_return_contexts.insert(relation.context_id);
            conditional_return_guards.insert(relation.guard);
        }
    EXPECT_EQ(conditional_return_contexts.size(), 2U)
        << "Caller-side object views must retain separate context IDs for the two return alternatives.";
    EXPECT_EQ(conditional_return_guards.size(), 2U)
        << "The call-return relations must preserve both return guards at this exact callsite.";

    std::vector<GlobalDfgSliceOrigin> traversal_origins;
    std::vector<GlobalDfgValueFlowOrigin> value_flow_origins;
    for (const auto& alternative : conditional_return->alternatives) {
        ASSERT_TRUE(alternative.value.function);
        ASSERT_TRUE(alternative.value.value_id);
        ASSERT_TRUE(alternative.value.graph_version);
        traversal_origins.push_back(GlobalDfgSliceOrigin{
            *alternative.value.function, *alternative.value.value_id, false, alternative.value.graph_version});
        value_flow_origins.push_back(GlobalDfgValueFlowOrigin{
            *alternative.value.function, *alternative.value.value_id, *alternative.value.graph_version, {}});
    }
    const std::vector<SemanticReportFunction> report_functions{
        {get_next, *get_next_graph,
         "struct Node { Node *next; unsigned int value; };\n"
         "Node *get_next(Node *p) { return p->next; }"},
        {choose_next_or_self, *choose_graph,
         "struct Node { Node *next; unsigned int value; };\n"
         "Node *choose_next_or_self(Node *p, bool choose_next) {\n"
         "    return choose_next ? p->next : p;\n"
         "}"},
        {caller, *caller_graph,
         "struct Node { Node *next; unsigned int value; };\n"
         "unsigned int inspect_children(Node *root, bool choose_next) {\n"
         "    Node *child = get_next(root);\n"
         "    observe(child->value);\n"
         "    Node *selected = choose_next_or_self(root, choose_next);\n"
         "    return selected->value;\n"
         "}"}};
    verify_semantic_reports(*global_dfg, "S1_4InterproceduralChildReturnViews",
                            "A pointer field LOAD returns a child object through one function, while another "
                            "function conditionally returns either its own input or that child. Caller fields stay "
                            "attached to context-qualified object views.",
                            report_functions, model,
                            {"The `next` pointer slot is a field of the parent view at +0x00.",
                             "The returned pointee's four-byte field read remains at +0x08 in a separate view.",
                             "The conditional RAX result has two guarded source alternatives."},
                            {"The two possible return owners have compatible observed +0x08 field use."},
                            {"The returned child is the same object as the parent on every path.",
                             "The conditional return alternatives are an unconditional ExactBits or SameObject fact."},
                            std::move(value_flow_origins), std::move(traversal_origins));
}

/// Verifies comparisons and Boolean operators retain Boolean result evidence independently of operand types.
/// The fixture uses raw Low P-code only: float and integer values enter separate comparisons, and their predicate
/// results then feed Boolean operators. This catches accidental propagation of arithmetic operand kinds to outputs.
TEST(ClassRecoveryStress, ScalarComparisonsProduceBooleanResultsAndTypedOperands) {
    constexpr std::uint64_t entry = 0x9a0000U;
    const std::string function_name{"scalar_type_evidence"};
    const auto float_input = storage("register", 0x80U, 4U);
    const auto integer_input = storage("register", 0x90U, 4U);
    const auto float_predicate = storage("unique", entry + 0x100U, 1U);
    const auto integer_sum = storage("unique", entry + 0x104U, 4U);
    const auto integer_predicate = storage("unique", entry + 0x108U, 1U);
    const auto combined_predicate = storage("unique", entry + 0x10cU, 1U);
    const auto inverted_predicate = storage("unique", entry + 0x110U, 1U);
    const auto converted_float = storage("unique", entry + 0x114U, 4U);
    const auto converted_integer = storage("unique", entry + 0x118U, 4U);

    // Keep the inputs distinct so their machine-use evidence cannot be inferred from storage aliasing.
    auto input = function_input(function_name, "ram", entry, {
        instruction(function_name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::float_equal, float_predicate,
                      {float_input, storage("const", 0x3f800000U, 4U)}),
            operation(PcodeOpcode::float_int_to_float, converted_float, {integer_input}),
            operation(PcodeOpcode::float_trunc, converted_integer, {float_input}),
            operation(PcodeOpcode::int_add, integer_sum,
                      {integer_input, storage("const", 2U, 4U)}),
            operation(PcodeOpcode::int_less, integer_predicate,
                      {integer_sum, storage("const", 10U, 4U)}),
            operation(PcodeOpcode::bool_xor, combined_predicate,
                      {float_predicate, integer_predicate}),
            operation(PcodeOpcode::bool_negate, inverted_predicate, {combined_predicate}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 2U, 8U), inverted_predicate}),
        }, conditional_flow("ram", entry + 2U)),
        instruction(function_name, Address{AddressSpaceId{"ram"}, entry + 1U}, {
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
        instruction(function_name, Address{AddressSpaceId{"ram"}, entry + 2U}, {
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    input.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    const auto model_result = semantic_service->build(*global_dfg, "scalar-type-evidence-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    // Resolve the function's manifest row once; occurrence IDs are dense only within this exact model generation.
    const auto manifest = std::ranges::find(model.functions, input.function.key,
                                            &SemanticFunctionManifest::function);
    ASSERT_NE(manifest, model.functions.end());
    const auto function_index = static_cast<std::uint32_t>(manifest - model.functions.begin());
    /// Checks whether one graph-local value has evidence of a requested interpretation in this function.
    /// @param value_id Graph-local value ID whose durable occurrence is being inspected.
    /// @param expected Type-use category that must appear on the mapped model occurrence.
    /// @return True when the exact function/value occurrence has at least one matching evidence row.
    const auto has_type = [&](GlobalDfgId value_id, SemanticTypeKind expected) {
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& item) {
            return item.function_index == function_index && item.kind == SemanticNodeKind::value &&
                   item.local_id == value_id;
        });
        if (occurrence == model.occurrences.end())
            return false;
        const auto occurrence_id = static_cast<std::uint32_t>(occurrence - model.occurrences.begin());
        return std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
            return evidence.subject_occurrence == occurrence_id && evidence.kind == expected;
        });
    };
    /// Checks that one graph-local value has no evidence of an interpretation that would be a false result type.
    /// @param value_id Graph-local value ID whose durable occurrence is being inspected.
    /// @param forbidden Type-use category that must not appear on the mapped model occurrence.
    /// @return True when the exact function/value occurrence has no matching evidence row.
    const auto lacks_type = [&](GlobalDfgId value_id, SemanticTypeKind forbidden) {
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& item) {
            return item.function_index == function_index && item.kind == SemanticNodeKind::value &&
                   item.local_id == value_id;
        });
        if (occurrence == model.occurrences.end())
            return true;
        const auto occurrence_id = static_cast<std::uint32_t>(occurrence - model.occurrences.begin());
        return std::ranges::none_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
            return evidence.subject_occurrence == occurrence_id && evidence.kind == forbidden;
        });
    };

    const auto float_comparison = std::ranges::find_if(graph->operations, [](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::float_equal;
    });
    const auto integer_addition = std::ranges::find_if(graph->operations, [](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::int_add;
    });
    const auto integer_to_float = std::ranges::find_if(graph->operations, [](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::float_int_to_float;
    });
    const auto float_to_integer = std::ranges::find_if(graph->operations, [](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::float_trunc;
    });
    const auto integer_comparison = std::ranges::find_if(graph->operations, [](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::int_less;
    });
    const auto boolean_xor = std::ranges::find_if(graph->operations, [](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::bool_xor;
    });
    const auto boolean_negate = std::ranges::find_if(graph->operations, [](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::bool_negate;
    });
    const auto conditional_branch = std::ranges::find_if(graph->operations, [](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::cbranch;
    });
    ASSERT_NE(float_comparison, graph->operations.end());
    ASSERT_NE(integer_addition, graph->operations.end());
    ASSERT_NE(integer_to_float, graph->operations.end());
    ASSERT_NE(float_to_integer, graph->operations.end());
    ASSERT_NE(integer_comparison, graph->operations.end());
    ASSERT_NE(boolean_xor, graph->operations.end());
    ASSERT_NE(boolean_negate, graph->operations.end());
    ASSERT_NE(conditional_branch, graph->operations.end());
    ASSERT_EQ(float_comparison->inputs.size(), 2U);
    ASSERT_EQ(integer_addition->inputs.size(), 2U);
    ASSERT_EQ(integer_to_float->inputs.size(), 1U);
    ASSERT_EQ(float_to_integer->inputs.size(), 1U);
    ASSERT_EQ(integer_comparison->inputs.size(), 2U);
    ASSERT_EQ(boolean_xor->inputs.size(), 2U);
    ASSERT_EQ(conditional_branch->inputs.size(), 2U);
    ASSERT_TRUE(float_comparison->output);
    ASSERT_TRUE(integer_addition->output);
    ASSERT_TRUE(integer_to_float->output);
    ASSERT_TRUE(float_to_integer->output);
    ASSERT_TRUE(integer_comparison->output);
    ASSERT_TRUE(boolean_xor->output);
    ASSERT_TRUE(boolean_negate->output);

    EXPECT_TRUE(has_type(float_comparison->inputs[0], SemanticTypeKind::floating_point));
    EXPECT_TRUE(has_type(float_comparison->output.value(), SemanticTypeKind::boolean_value));
    EXPECT_TRUE(lacks_type(float_comparison->output.value(), SemanticTypeKind::floating_point));
    EXPECT_TRUE(has_type(integer_addition->inputs[0], SemanticTypeKind::integer));
    EXPECT_TRUE(has_type(integer_addition->output.value(), SemanticTypeKind::integer));
    EXPECT_TRUE(has_type(integer_comparison->output.value(), SemanticTypeKind::boolean_value));
    EXPECT_TRUE(lacks_type(integer_comparison->output.value(), SemanticTypeKind::integer));
    EXPECT_TRUE(has_type(integer_to_float->inputs[0], SemanticTypeKind::integer));
    EXPECT_TRUE(has_type(integer_to_float->output.value(), SemanticTypeKind::floating_point));
    EXPECT_TRUE(has_type(float_to_integer->inputs[0], SemanticTypeKind::floating_point));
    EXPECT_TRUE(has_type(float_to_integer->output.value(), SemanticTypeKind::integer));
    EXPECT_TRUE(has_type(boolean_xor->output.value(), SemanticTypeKind::boolean_value));
    EXPECT_TRUE(has_type(boolean_negate->output.value(), SemanticTypeKind::boolean_value));
    EXPECT_TRUE(has_type(conditional_branch->inputs[1], SemanticTypeKind::boolean_value));
    EXPECT_EQ(model.rule_set_version, "program-semantic-model.rules.v40");

    const auto encoded_model = semantic_service->encode_snapshot(model);
    ASSERT_TRUE(encoded_model) << encoded_model.error().message;
    const auto decoded_model = semantic_service->decode_snapshot(*encoded_model);
    ASSERT_TRUE(decoded_model) << decoded_model.error().message;
    EXPECT_TRUE(std::ranges::any_of((*decoded_model)->type_evidence, [](const SemanticTypeEvidence& evidence) {
        return evidence.kind == SemanticTypeKind::boolean_value;
    })) << "The appended Boolean evidence enum must survive the durable snapshot codec.";

    const std::vector<SemanticReportFunction> report_functions{{
        input, graph,
        "bool scalar_type_evidence(float f, unsigned int x) {\n"
        "    bool a = (f == 1.0f);\n"
        "    float converted = (float)x;\n"
        "    unsigned int truncated = (unsigned int)f;\n"
        "    unsigned int sum = x + 2;\n"
        "    bool b = (sum < 10);\n"
        "    if (!(a ^ b)) return 0;\n"
        "    return 0;\n"
        "}"}};
    verify_semantic_reports(*global_dfg, "ScalarComparisonsProduceBooleanResultsAndTypedOperands",
                            "Floating and integer comparisons constrain their inputs independently from their Boolean "
                            "results; Boolean XOR and negation preserve predicate use.",
                            report_functions, model,
                            {"FLOAT_EQUAL marks its non-constant operands as floating-point and its result as Boolean.",
                             "FLOAT_INT_TO_FLOAT and FLOAT_TRUNC classify source and destination uses separately.",
                             "INT_ADD marks its inputs and result as integer, while INT_LESS returns Boolean.",
                             "Boolean operators and the CBRANCH condition retain Boolean evidence."},
                            {},
                            {"Comparison results are classified as floating-point or integer values."});
}

/// Verifies three adjacent, unaligned bit fields survive extraction, computation, INSERT composition, and STORE.
/// The fixture uses one 16-bit container with logical spans [0,3), [3,10), and [10,16); it also captures the
/// transparent route from the middle field through arithmetic into the replacement bits.
TEST(ClassRecoveryStress, UnalignedBitFieldsKeepReadComputeAndWriteRanges) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x9b0000U;
    const std::string function_name{"unaligned_bit_fields"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto field_address = storage("unique", entry + 0x100U, 8U);
    const auto loaded_container = storage("unique", entry + 0x108U, 2U);
    const auto field_three_bits = storage("unique", entry + 0x110U, 2U);
    const auto updated_three_bits = storage("unique", entry + 0x112U, 2U);
    const auto shifted_seven_bits = storage("unique", entry + 0x114U, 2U);
    const auto field_seven_bits = storage("unique", entry + 0x116U, 2U);
    const auto updated_seven_bits = storage("unique", entry + 0x118U, 2U);
    const auto shifted_six_bits = storage("unique", entry + 0x11aU, 2U);
    const auto field_six_bits = storage("unique", entry + 0x11cU, 2U);
    const auto inserted_three_bits = storage("unique", entry + 0x120U, 2U);
    const auto inserted_seven_bits = storage("unique", entry + 0x122U, 2U);
    const auto recomposed_container = storage("unique", entry + 0x124U, 2U);

    // Each right-shift and mask exposes one exact low-order logical field before its independent use.
    auto input = function_input(function_name, "ram", entry, {
        instruction(function_name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, field_address,
                      {receiver, storage("const", 3U, 8U)}),
            operation(PcodeOpcode::load, loaded_container,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::int_and, field_three_bits,
                      {loaded_container, storage("const", 0x7U, 2U)}),
            operation(PcodeOpcode::int_add, updated_three_bits,
                      {field_three_bits, storage("const", 1U, 2U)}),
            operation(PcodeOpcode::int_right, shifted_seven_bits,
                      {loaded_container, storage("const", 3U, 2U)}),
            operation(PcodeOpcode::int_and, field_seven_bits,
                      {shifted_seven_bits, storage("const", 0x7fU, 2U)}),
            operation(PcodeOpcode::int_add, updated_seven_bits,
                      {field_seven_bits, storage("const", 1U, 2U)}),
            operation(PcodeOpcode::int_right, shifted_six_bits,
                      {loaded_container, storage("const", 10U, 2U)}),
            operation(PcodeOpcode::int_and, field_six_bits,
                      {shifted_six_bits, storage("const", 0x3fU, 2U)}),
            operation(PcodeOpcode::insert, inserted_three_bits,
                      {loaded_container, updated_three_bits,
                       storage("const", 0U, 4U), storage("const", 3U, 4U)}),
            operation(PcodeOpcode::insert, inserted_seven_bits,
                      {inserted_three_bits, updated_seven_bits,
                       storage("const", 3U, 4U), storage("const", 7U, 4U)}),
            operation(PcodeOpcode::insert, recomposed_container,
                      {inserted_seven_bits, field_six_bits,
                       storage("const", 10U, 4U), storage("const", 6U, 4U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), field_address, recomposed_container}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    // This packed-container fixture is intended to model little-endian memory, not an unspecified byte order.
    input.memory_big_endian = false;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    const auto model_result = semantic_service->build(*global_dfg, "unaligned-bit-fields-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    const auto* container = find_value(*graph, GlobalDfgValueKind::operation_output,
                                       StorageLocation{"unique", entry + 0x108U, 2U});
    const auto* shifted_middle = find_value(*graph, GlobalDfgValueKind::operation_output,
                                            StorageLocation{"unique", entry + 0x114U, 2U});
    const auto* middle_field = find_value(*graph, GlobalDfgValueKind::operation_output,
                                          StorageLocation{"unique", entry + 0x116U, 2U});
    const auto* updated_middle = find_value(*graph, GlobalDfgValueKind::operation_output,
                                            StorageLocation{"unique", entry + 0x118U, 2U});
    const auto* inserted_middle = find_value(*graph, GlobalDfgValueKind::operation_output,
                                             StorageLocation{"unique", entry + 0x122U, 2U});
    const auto* recomposed = find_value(*graph, GlobalDfgValueKind::operation_output,
                                        StorageLocation{"unique", entry + 0x124U, 2U});
    ASSERT_NE(container, nullptr);
    ASSERT_NE(shifted_middle, nullptr);
    ASSERT_NE(middle_field, nullptr);
    ASSERT_NE(updated_middle, nullptr);
    ASSERT_NE(inserted_middle, nullptr);
    ASSERT_NE(recomposed, nullptr);

    // The function has no caller or prior memory definition, so backward flow must stop at the explicit memory
    // frontier. Forward flow is allowed to be partial at the enclosing function boundary, but it must retain the
    // complete modeled bit route through computation, INSERT composition, and STORE.
    const auto backward = global_dfg->backward_value_flow(GlobalDfgValueFlowOrigin{
        input.function.key, middle_field->id, graph->graph_version, {{0U, 7U}}});
    const auto forward = global_dfg->forward_value_flow(GlobalDfgValueFlowOrigin{
        input.function.key, middle_field->id, graph->graph_version, {{0U, 7U}}});
    EXPECT_TRUE(backward.incomplete);
    EXPECT_EQ(backward.incomplete_reason, "unresolved_memory_content_range");
    /// Matches one transparent transition by its exact endpoints, opcode, semantics, and bit-coordinate map.
    /// @param flow Traversal result containing canonical source-to-destination transitions.
    /// @param source Source SSA value ID expected on the transition.
    /// @param destination Destination SSA value ID expected on the transition.
    /// @param opcode Low P-code operation that witnesses the transition.
    /// @param semantics Semantic mapping kind expected for the selected bits.
    /// @param source_bits Exact source interval in least-significant-bit coordinates.
    /// @param destination_bits Exact destination interval in least-significant-bit coordinates.
    /// @return True when one returned transition preserves every expected route detail.
    const auto has_flow_edge = [](const GlobalDfgValueFlowResult& flow, GlobalDfgId source,
                                  GlobalDfgId destination, PcodeOpcode opcode,
                                  GlobalDfgValueFlowSemantics semantics,
                                  GlobalDfgBitRange source_bits, GlobalDfgBitRange destination_bits) {
        return std::ranges::any_of(flow.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
            return transition.source && !transition.source->is_operation &&
                   transition.source->id == source && !transition.destination.is_operation &&
                   transition.destination.id == destination && transition.operation == opcode &&
                   transition.semantics == semantics && transition.source_ranges.size() == 1U &&
                   transition.destination_ranges.size() == 1U && transition.source_ranges.front() == source_bits &&
                   transition.destination_ranges.front() == destination_bits;
        });
    };
    EXPECT_TRUE(has_flow_edge(backward, container->id, shifted_middle->id,
                              PcodeOpcode::int_right,
                              GlobalDfgValueFlowSemantics::extraction_or_composition,
                              {3U, 10U}, {0U, 7U}));
    EXPECT_TRUE(forward.incomplete) << "The query reports its enclosing partial boundary instead of hiding it.";
    EXPECT_FALSE(forward.incomplete_reason.empty());
    EXPECT_TRUE(has_flow_edge(forward, middle_field->id, updated_middle->id, PcodeOpcode::int_add,
                              GlobalDfgValueFlowSemantics::computed_dependency, {0U, 7U}, {0U, 16U}));
    EXPECT_TRUE(has_flow_edge(forward, updated_middle->id, inserted_middle->id, PcodeOpcode::insert,
                              GlobalDfgValueFlowSemantics::extraction_or_composition, {0U, 7U}, {3U, 10U}));
    EXPECT_TRUE(has_flow_edge(forward, inserted_middle->id, recomposed->id, PcodeOpcode::insert,
                              GlobalDfgValueFlowSemantics::extraction_or_composition, {3U, 10U}, {3U, 10U}));
    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 3 && field.access_width_bytes == 2U &&
               field.logical_bits == SemanticBitRange{3U, 10U};
    })) << "The shifted/masked seven-bit read must remain inside the 16-bit field at memory bits [3,10).";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return !field.is_write && field.logical_bits == SemanticBitRange{3U, 10U} &&
               field.content_occurrence && *field.content_occurrence < model.occurrences.size() &&
               model.occurrences[*field.content_occurrence].local_id == middle_field->id;
    })) << "The read projection must identify the masked seven-bit value, not the wider LOAD or shifted carrier.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return field.is_write && field.byte_offset == 3 && field.access_width_bytes == 2U &&
               field.logical_bits == SemanticBitRange{3U, 10U};
    })) << "INSERT must retain the same unaligned destination bits in the two-byte STORE.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return field.is_write && field.logical_bits == SemanticBitRange{3U, 10U} &&
               field.content_occurrence && *field.content_occurrence < model.occurrences.size() &&
               model.occurrences[*field.content_occurrence].local_id == updated_middle->id;
    })) << "The written seven-bit lane must point back to the incremented value inserted into it.";
    for (const auto range : {SemanticBitRange{0U, 3U}, SemanticBitRange{3U, 10U},
                             SemanticBitRange{10U, 16U}}) {
        EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
            return !field.is_write && field.byte_offset == 3 && field.logical_bits == range;
        })) << "Missing read projection for bit range [" << range.begin_bit << ',' << range.end_bit << ").";
        EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
            return field.is_write && field.byte_offset == 3 && field.logical_bits == range;
        })) << "Missing write projection for bit range [" << range.begin_bit << ',' << range.end_bit << ").";
    }
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::computed_dependency &&
               relation.source_occurrence < model.occurrences.size() &&
               model.occurrences[relation.source_occurrence].local_id == middle_field->id &&
               relation.destination_occurrence < model.occurrences.size() &&
               model.occurrences[relation.destination_occurrence].local_id == updated_middle->id;
    })) << "The +1 field update is influence, not an exact source-to-result copy.";
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.transformation == SemanticTransformationKind::composition &&
               relation.source_occurrence < model.occurrences.size() &&
               model.occurrences[relation.source_occurrence].local_id == updated_middle->id &&
               relation.destination_occurrence < model.occurrences.size() &&
               model.occurrences[relation.destination_occurrence].local_id == inserted_middle->id &&
               relation.source_bits == SemanticBitRange{0U, 7U} &&
               relation.destination_bits == SemanticBitRange{3U, 10U};
    })) << "The first INSERT maps the updated seven source bits to [3,10) exactly.";
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.transformation == SemanticTransformationKind::composition &&
               relation.source_occurrence < model.occurrences.size() &&
               model.occurrences[relation.source_occurrence].local_id == inserted_middle->id &&
               relation.destination_occurrence < model.occurrences.size() &&
               model.occurrences[relation.destination_occurrence].local_id == recomposed->id &&
               relation.source_bits == SemanticBitRange{3U, 10U} &&
               relation.destination_bits == SemanticBitRange{3U, 10U};
    })) << "The next INSERT preserves that field's location through the final container.";

    const auto container_occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& item) {
        return item.kind == SemanticNodeKind::value && item.local_id == container->id;
    });
    ASSERT_NE(container_occurrence, model.occurrences.end());
    const auto field_occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& item) {
        return item.kind == SemanticNodeKind::value && item.local_id == middle_field->id;
    });
    ASSERT_NE(field_occurrence, model.occurrences.end());
    const std::vector<SemanticReportFunction> report_functions{{
        input, graph,
        "struct PackedFlags { unsigned short low:3; unsigned short mode:7; unsigned short tail:6; };\n"
        "void update(PackedFlags *p) {\n"
        "    p->low += 1;\n"
        "    p->mode += 1;\n"
        "    write_16_bits((addr)p + 3, compose(p->low, p->mode, p->tail));\n"
        "}"}};
    verify_semantic_reports(
        *global_dfg, "UnalignedBitFieldsKeepReadComputeAndWriteRanges",
        "One unaligned 16-bit memory container holds adjacent 3-, 7-, and 6-bit uses. The middle field is shifted, "
        "masked, incremented, inserted back at bit offset three, and stored without widening its logical field span.",
        report_functions, model,
        {"Reads and writes retain logical ranges [0,3), [3,10), and [10,16) over the same two-byte access.",
         "The seven-bit +1 is computed influence, while INSERT preserves its exact destination placement.",
         "Read and write field rows point to the exact extracted and updated lane values, not a wide container."},
        {"These spans are packed-field candidates supported by Low P-code, not proof of a source-language declaration."},
        {"The middle field is aligned to a byte boundary.",
         "The arithmetic update is an exact copy of the input field."},
        {GlobalDfgValueFlowOrigin{input.function.key, container->id, graph->graph_version, {{0U, 16U}}},
         GlobalDfgValueFlowOrigin{input.function.key, middle_field->id, graph->graph_version, {{0U, 7U}}},
         GlobalDfgValueFlowOrigin{input.function.key, updated_middle->id, graph->graph_version, {{0U, 7U}}}},
        {GlobalDfgSliceOrigin{input.function.key, middle_field->id, false, graph->graph_version}});

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.forward_value_flow";
    })) << "The unaligned field must be analyzed through the transparent range-flow query.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.backward_value_flow";
    })) << "Packed STORE lanes must be projected through the reverse transparent range-flow query.";
}

/// Verifies automatic semantic indexing and Global DFG traversal propagate one pointer through a ten-thousand-function direct-call relay.
/// The test uses one batch publication so the fixture measures whole-program analysis, deep route identities, and
/// bounded compatibility chains rather than repeatedly rebuilding cross-function indexes during setup. Positive
/// input-summary reuse must keep the traversal linear rather than rescanning each remaining relay suffix.
TEST(ClassRecoveryScale, TenThousandFunctionRelayUsesIterativePointerTransfer) {
    constexpr std::size_t function_count = 10000U;
    constexpr std::uint64_t first_entry = 0xa00000U;
    constexpr std::uint64_t entry_stride = 0x10U;
    constexpr std::size_t middle_index = function_count / 2U;
    constexpr std::size_t leaf_index = function_count - 1U;
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;

    std::vector<GlobalDfgFunctionInput> inputs;
    inputs.reserve(function_count);
    std::vector<GlobalDfgFunctionInput> report_inputs;
    report_inputs.reserve(3U);
    for (std::size_t index = 0U; index < function_count; ++index) {
        const auto entry = first_entry + static_cast<std::uint64_t>(index) * entry_stride;
        const auto name = "relay_" + std::to_string(index);
        GlobalDfgFunctionInput input;
        if (index == leaf_index) {
            const auto address = storage("unique", entry + 0x100U, 8U);
            const auto contents = storage("unique", entry + 0x108U, 4U);
            input = function_input(name, "ram", entry, {
                instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
                    operation(PcodeOpcode::int_add, address,
                              {storage("register", 0x08U, 8U), storage("const", 0x10U, 8U)}),
                    operation(PcodeOpcode::load, contents,
                              {storage("const", 1U, 8U), address}, memory_space("ram")),
                    operation(PcodeOpcode::copy, storage("register", 0U, 4U), {contents}),
                    operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
                }, return_flow()),
            });
        } else {
            const auto target = entry + entry_stride;
            const auto forwarded_pointer = storage("unique", entry + 0x100U, 8U);
            input = function_input(name, "ram", entry, {
                one_operation_instruction(
                    name, "ram", entry,
                    operation(PcodeOpcode::copy, forwarded_pointer, {storage("register", 0x08U, 8U)})),
                one_operation_instruction(
                    name, "ram", entry + 1U,
                    operation(PcodeOpcode::call, std::nullopt, {storage("const", target, 8U)}),
                    FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, target}, std::nullopt, true, false}),
                one_operation_instruction(
                    name, "ram", entry + 2U,
                    operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
            });
        }
        input.calling_convention_profile = profile;
        if (index == 0U || index == middle_index || index == leaf_index)
            report_inputs.push_back(input);
        inputs.push_back(std::move(input));
    }

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_batch = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_batch) << graph_batch.error().message;
    ASSERT_EQ(graph_batch->size(), function_count);

    std::vector<SemanticReportFunction> report_functions;
    report_functions.reserve(3U);
    for (const auto selected_index : std::array<std::size_t, 3U>{0U, middle_index, leaf_index}) {
        const auto& graph = (*graph_batch)[selected_index];
        ASSERT_TRUE(graph);
        report_functions.push_back(SemanticReportFunction{
            std::move(report_inputs[report_functions.size()]), graph,
            selected_index == 0U ? "// First function: the incoming RCX pointer is forwarded by the direct call."
            : selected_index == middle_index ? "// Middle function: no local pointer copy interrupts the call relay."
                                             : "// Leaf function: read the four-byte field at receiver offset +0x10."});
    }
    inputs.clear();
    inputs.shrink_to_fit();

    ClassRecoveryBuildPolicy policy;
    policy.maximum_pointer_depth = 4U;
    policy.maximum_work_items = 2000000U;
    policy.maximum_occurrences = 2000000U;
    policy.query.maximum_visited_states = 1000000U;
    // This build emits more than the span test buffer's 4,096-record cap, so validate aggregate lookup telemetry
    // through its one structured completion log instead of assuming the root span survives capture truncation.
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    const auto model_result = semantic_service->build(*global_dfg, "scale-ten-thousand-function-relay-v1", policy);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto lookup_log = std::ranges::find_if(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Resolved function work through compact identity index";
    });
    ASSERT_NE(lookup_log, logs.logs().end());
    /// Reads one integer metric from the aggregate lookup log without accepting missing or differently typed fields.
    /// @param key Exact bounded telemetry field name emitted by the function identity index.
    /// @return Captured integer value, or no value when the instrumentation contract is absent or malformed.
    const auto lookup_log_integer = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto attribute = std::ranges::find(lookup_log->fields, key, &telemetry::Field::key);
        if (attribute == lookup_log->fields.end() ||
            !std::holds_alternative<std::int64_t>(attribute->value))
            return std::nullopt;
        return std::get<std::int64_t>(attribute->value);
    };
    const auto indexed_function_count = lookup_log_integer("indexed_function_count");
    const auto lookup_count = lookup_log_integer("lookup_count");
    const auto comparison_count = lookup_log_integer("binary_comparison_count");
    ASSERT_TRUE(indexed_function_count.has_value());
    ASSERT_TRUE(lookup_count.has_value());
    ASSERT_TRUE(comparison_count.has_value());
    EXPECT_EQ(*indexed_function_count, static_cast<std::int64_t>(function_count));
    EXPECT_GT(*lookup_count, 0);
    // At 10k functions, binary lookup should require far fewer than a linear inventory scan per query.
    EXPECT_LE(*comparison_count, *lookup_count * 32);
    const auto revision_guard_log = std::ranges::find_if(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Retained compact function identities instead of the whole inventory descriptor vector";
    });
    ASSERT_NE(revision_guard_log, logs.logs().end());
    /// Reads one exact inventory-compaction metric from its lifecycle log.
    /// @param key Bounded metric key emitted by the compact revision-guard stage.
    /// @return Integer or boolean value as encoded in the structured log, or no value if absent/malformed.
    const auto revision_guard_metric = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto attribute = std::ranges::find(revision_guard_log->fields, key, &telemetry::Field::key);
        if (attribute == revision_guard_log->fields.end() ||
            !std::holds_alternative<std::int64_t>(attribute->value))
            return std::nullopt;
        return std::get<std::int64_t>(attribute->value);
    };
    const auto compact_guard_rows = revision_guard_metric("retained_row_count");
    const auto compact_guard_entity_bytes = revision_guard_metric("entity_text_bytes");
    const auto compact_guard_address_spaces = revision_guard_metric("unique_address_space_count");
    const auto compact_guard_payload_capacity = revision_guard_metric("retained_payload_capacity_bytes");
    const auto compact_guard_source_strings = revision_guard_metric("source_nested_string_capacity_bytes");
    const auto compact_guard_source_page_capacity = revision_guard_metric("source_page_capacity_peak_bytes");
    const auto source_descriptor_baseline = revision_guard_metric("source_descriptor_baseline_min_capacity_bytes");
    const auto remaining_source_descriptors = revision_guard_metric("remaining_source_descriptor_count");
    ASSERT_TRUE(compact_guard_rows.has_value());
    ASSERT_TRUE(compact_guard_entity_bytes.has_value());
    ASSERT_TRUE(compact_guard_address_spaces.has_value());
    ASSERT_TRUE(compact_guard_payload_capacity.has_value());
    ASSERT_TRUE(compact_guard_source_strings.has_value());
    ASSERT_TRUE(compact_guard_source_page_capacity.has_value());
    ASSERT_TRUE(source_descriptor_baseline.has_value());
    ASSERT_TRUE(remaining_source_descriptors.has_value());
    EXPECT_EQ(*compact_guard_rows, static_cast<std::int64_t>(function_count));
    EXPECT_EQ(*compact_guard_address_spaces, 1)
        << "The large single-image corpus should retain one shared address-space label, not one label per function.";
    EXPECT_GT(*compact_guard_entity_bytes, 0);
    EXPECT_GT(*compact_guard_payload_capacity, 0);
    EXPECT_GT(*compact_guard_source_strings, 0)
        << "The inventory compaction metric must include released nested identity and cursor string buffers.";
    EXPECT_LE(*compact_guard_source_page_capacity,
              static_cast<std::int64_t>(global_dfg_max_function_inventory_page_size *
                                        sizeof(GlobalDfgFunctionInventoryEntry)))
        << "The source metadata working set must remain bounded by one maximum-sized inventory page.";
    EXPECT_EQ(*source_descriptor_baseline,
              static_cast<std::int64_t>(function_count * sizeof(GlobalDfgFunctionInventoryEntry)));
    EXPECT_EQ(*remaining_source_descriptors, 0)
        << "No rich per-function source descriptor may remain after page ingestion.";
    EXPECT_LT(*compact_guard_payload_capacity,
              *source_descriptor_baseline + *compact_guard_source_strings)
        << "Fixed revision rows and shared identity text should consume less estimated capacity than even the "
           "minimum source descriptor rows plus their dynamic identity/cursor buffers.";
    std::uint64_t expected_guard_entity_bytes{};
    for (const auto& manifest : model.functions)
        expected_guard_entity_bytes += manifest.function.entity.value().size();
    EXPECT_EQ(*compact_guard_entity_bytes, static_cast<std::int64_t>(expected_guard_entity_bytes))
        << "Every exact entity key must be retained once in the contiguous guard arena.";
    const auto call_effect_storage_log = std::ranges::find_if(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Released consumed preserved call-effect inputs";
    });
    ASSERT_NE(call_effect_storage_log, logs.logs().end());
    const auto call_effect_storage_integer = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto attribute = std::ranges::find(call_effect_storage_log->fields, key, &telemetry::Field::key);
        if (attribute == call_effect_storage_log->fields.end() ||
            !std::holds_alternative<std::int64_t>(attribute->value))
            return std::nullopt;
        return std::get<std::int64_t>(attribute->value);
    };
    const auto work_function_count = call_effect_storage_integer("work_function_count");
    const auto sparse_map_owner_count = call_effect_storage_integer("sparse_map_owner_count");
    const auto empty_map_owner_count = call_effect_storage_integer("empty_map_owner_count");
    const auto inline_container_bytes_avoided = call_effect_storage_integer("inline_container_bytes_avoided");
    const auto remaining_map_owner_count = call_effect_storage_integer("remaining_map_owner_count");
    ASSERT_TRUE(work_function_count.has_value());
    ASSERT_TRUE(sparse_map_owner_count.has_value());
    ASSERT_TRUE(empty_map_owner_count.has_value());
    ASSERT_TRUE(inline_container_bytes_avoided.has_value());
    ASSERT_TRUE(remaining_map_owner_count.has_value());
    EXPECT_EQ(*work_function_count, static_cast<std::int64_t>(function_count));
    EXPECT_LT(*sparse_map_owner_count, *work_function_count)
        << "Functions without preserved stack-pointer effects must not allocate empty hash maps.";
    EXPECT_GT(*empty_map_owner_count, 0);
    EXPECT_GT(*inline_container_bytes_avoided, 0)
        << "Sparse ownership should reclaim the inline hash-map object payload for empty functions.";
    EXPECT_EQ(*remaining_map_owner_count, 0)
        << "All sparse call-effect maps have been consumed before memory-state expansion.";
    std::ostringstream frontier_summary;
    frontier_summary << "functions=" << model.functions.size() << ", occurrences=" << model.occurrences.size()
                     << ", relations=" << model.relations.size() << ", contexts=" << model.contexts.size()
                     << ", object_groups=" << model.object_groups.size() << ", type_evidence="
                     << model.type_evidence.size() << ", pointer_depth="
                     << model.statistics.pointer_propagation_depth << "; ";
    std::map<std::string, std::size_t, std::less<>> frontier_counts;
    for (const auto& frontier : model.frontiers)
        ++frontier_counts[frontier.reason];
    for (const auto& [reason, count] : frontier_counts)
        frontier_summary << reason << "=" << count << "; ";
    for (const auto& span : spans.spans()) {
        if (span.name != "class_recovery.type_constraints")
            continue;
        const auto pointer_states = std::ranges::find(span.attributes, "class_recovery.pointer_states",
                                                       &telemetry::Field::key);
        if (pointer_states != span.attributes.end() && std::holds_alternative<std::int64_t>(pointer_states->value))
            frontier_summary << "propagated_states=" << std::get<std::int64_t>(pointer_states->value) << "; ";
    }
    for (const auto& frontier : model.frontiers | std::views::take(8U))
        frontier_summary << "\n" << frontier.reason << ": " << frontier.explanation;
    ASSERT_TRUE(model.complete) << "A fully installed direct-call relay must not produce an analysis frontier: "
                                << frontier_summary.str();
    EXPECT_EQ(model.statistics.functions_scanned, function_count);
    const auto local_field_count = std::ranges::count_if(
        model.fields, [](const SemanticFieldObservation& field) { return !field.projection_source_field; });
    EXPECT_EQ(local_field_count, 1U)
        << "The relay has one source memory observation; a caller projection is a view of that same operation.";
    EXPECT_EQ(model.fields.size(), function_count)
        << "The single leaf LOAD must retain one contextual view in each of the 9,999 caller object groups.";
    ASSERT_EQ(model.functions.size(), function_count);

    const auto root_manifest = std::ranges::find_if(model.functions, [&](const SemanticFunctionManifest& function) {
        return function.function.entry.offset == first_entry;
    });
    const auto leaf_manifest = std::ranges::find_if(model.functions, [&](const SemanticFunctionManifest& function) {
        return function.function.entry.offset == first_entry + leaf_index * entry_stride;
    });
    ASSERT_NE(root_manifest, model.functions.end());
    ASSERT_NE(leaf_manifest, model.functions.end());
    const auto root_function_index = static_cast<std::uint32_t>(root_manifest - model.functions.begin());
    const auto leaf_function_index = static_cast<std::uint32_t>(leaf_manifest - model.functions.begin());
    const auto root_field_view = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.projection_source_field && field.owner_group < model.object_groups.size() &&
               std::ranges::any_of(model.object_groups[field.owner_group].root_occurrences,
                   [&](std::uint32_t root) {
                       return root < model.occurrences.size() &&
                              model.occurrences[root].function_index == root_function_index;
                   });
    });
    ASSERT_NE(root_field_view, model.fields.end())
        << "The first relay must receive the leaf observation as a contextual view.";
    std::uint32_t field_projection_depth{};
    auto projected_field_index = static_cast<std::uint32_t>(root_field_view - model.fields.begin());
    while (model.fields[projected_field_index].projection_source_field) {
        const auto parent = *model.fields[projected_field_index].projection_source_field;
        ASSERT_LT(parent, projected_field_index)
            << "The durable field-projection chain must always point to an earlier row.";
        projected_field_index = parent;
        ++field_projection_depth;
    }
    EXPECT_EQ(field_projection_depth, leaf_index)
        << "The root field view must retain every one of the 9,999 exact call boundaries.";
    EXPECT_EQ(model.occurrences[model.fields[projected_field_index].operation_occurrence].function_index,
              leaf_function_index)
        << "Following the root view's parent chain must end at the only real leaf LOAD.";
    const auto root_graph = (*graph_batch)[0U];
    const auto leaf_graph = (*graph_batch)[leaf_index];
    const auto root_value = std::ranges::find_if(root_graph->values, [](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::local_entry &&
               value.storage == StorageLocation{"register", 0x08U, 8U};
    });
    ASSERT_NE(root_value, root_graph->values.end());

    // Traverse the real full-depth flow separately from the report's bounded overview so the acceptance gate proves
    // both the semantic model's iterative propagation and the source DFG's exact parent-linked route reconstruction.
    GlobalDfgQueryPolicy traversal_policy;
    traversal_policy.maximum_call_depth = function_count + 1U;
    traversal_policy.maximum_visited_states = 1000000U;
    traversal_policy.maximum_materialized_call_chain_depth = 32U;
    const auto traversal = global_dfg->forward_slice(
        GlobalDfgSliceOrigin{root_graph->function, root_value->id, false, root_graph->graph_version},
        traversal_policy);
    EXPECT_GE(traversal.summary_cache_hits, leaf_index - 2U)
        << "Each remaining relay should reuse the complete positive input summary learned from its suffix.";
    // A caller-saved RCX value also asks the slice to resolve post-call state; that separate recursive return-effect
    // query reaches the service's stack-safety cap, while the iterative argument-binding route reaches the leaf.
    EXPECT_TRUE(traversal.incomplete);
    EXPECT_EQ(traversal.incomplete_reason, "call_depth_or_cycle");
    EXPECT_GE(std::ranges::count_if(traversal.edges, [](const GlobalDfgSliceEdge& edge) {
                  return edge.kind == GlobalDfgEdgeKind::call_argument_binding;
              }),
              function_count - 1U)
        << "Every relay boundary must remain reachable as a typed argument-binding edge.";
    const auto deepest_context = std::ranges::max_element(
        traversal.call_contexts, {}, &GlobalDfgSliceCallContext::depth);
    ASSERT_NE(deepest_context, traversal.call_contexts.end());
    ASSERT_EQ(deepest_context->depth, leaf_index)
        << "The traversal must carry the selected call context through all 9,999 direct-call boundaries.";
    const auto deepest_route = materialize_slice_call_context(traversal, deepest_context->id);
    ASSERT_TRUE(deepest_route);
    ASSERT_EQ(deepest_route->size(), leaf_index);
    EXPECT_EQ(deepest_route->back(), deepest_context->call_site);
    const auto deepest_binding = std::ranges::find_if(traversal.edges, [&](const GlobalDfgSliceEdge& edge) {
        return edge.kind == GlobalDfgEdgeKind::call_argument_binding &&
               edge.call_context_id == deepest_context->id;
    });
    ASSERT_NE(deepest_binding, traversal.edges.end());
    EXPECT_TRUE(deepest_binding->call_chain_truncated);
    EXPECT_TRUE(deepest_binding->call_chain.empty());
    const auto leaf_load = std::ranges::find_if(leaf_graph->operations, [](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(leaf_load, leaf_graph->operations.end());
    EXPECT_TRUE(std::ranges::any_of(traversal.nodes, [&](const GlobalDfgNodeRef& node) {
        return node.function == leaf_graph->function && node.is_operation && node.id == leaf_load->id;
    })) << "The root RCX value must reach the leaf's actual field LOAD, not stop at call-entry bindings.";

    const auto root_entry = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
        return occurrence.function_index == root_function_index && occurrence.kind == SemanticNodeKind::value &&
               occurrence.local_id == root_value->id;
    });
    ASSERT_NE(root_entry, model.occurrences.end());
    const auto root_entry_occurrence = static_cast<std::uint32_t>(root_entry - model.occurrences.begin());
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == root_entry_occurrence &&
               evidence.kind == SemanticTypeKind::data_pointer && evidence.bit_width == 64U;
    })) << "The pointer seed at the leaf must propagate backward through all exact call-argument transfers.";
    EXPECT_GE(model.statistics.pointer_propagation_depth, leaf_index);

    std::set<std::pair<std::uint64_t, std::uint64_t>> relay_edges;
    for (const auto& relation : model.relations) {
        if (relation.kind != SemanticRelationKind::call_argument ||
            relation.source_occurrence >= model.occurrences.size() ||
            relation.destination_occurrence >= model.occurrences.size())
            continue;
        const auto& source = model.occurrences[relation.source_occurrence];
        const auto& destination = model.occurrences[relation.destination_occurrence];
        if (source.function_index >= model.functions.size() || destination.function_index >= model.functions.size())
            continue;
        const auto source_entry = model.functions[source.function_index].function.entry.offset;
        const auto destination_entry = model.functions[destination.function_index].function.entry.offset;
        if (destination_entry == source_entry + entry_stride)
            relay_edges.emplace(source_entry, destination_entry);
    }
    EXPECT_EQ(relay_edges.size(), function_count - 1U)
        << "Each adjacent caller/callee pair must retain its own matched argument binding without cloning functions.";
    ASSERT_EQ(model.fields.front().byte_offset, 0x10);
    ASSERT_EQ(model.fields.front().access_width_bytes, 4U);
    ASSERT_LT(model.fields.front().operation_occurrence, model.occurrences.size());
    EXPECT_EQ(model.occurrences[model.fields.front().operation_occurrence].function_index, leaf_function_index);

    const auto root_call = std::ranges::find_if(root_graph->call_boundaries, [&](const GlobalDfgCallBoundary& call) {
        return call.direct_target == first_entry + entry_stride;
    });
    ASSERT_NE(root_call, root_graph->call_boundaries.end());
    GlobalDfgQueryPolicy root_call_policy;
    root_call_policy.expected_graph_version = root_graph->graph_version;
    root_call_policy.expected_target_snapshot_version = model.target_snapshot_version;
    const auto root_argument = global_dfg->resolve_call_input(
        root_call->id, GlobalDfgLocation{StorageLocation{"register", 0x08U, 8U}, false, {}}, root_call_policy);
    ASSERT_TRUE(root_argument);
    EXPECT_FALSE(root_argument->has_unresolved_remainder) << root_argument->incomplete_reason;
    ASSERT_EQ(root_argument->alternatives.size(), 1U);
    EXPECT_EQ(root_argument->alternatives.front().value.function, root_graph->function);
    EXPECT_EQ(root_argument->alternatives.front().value.kind, GlobalDfgValueKind::local_entry);
    EXPECT_EQ(root_argument->alternatives.front().value.storage, root_value->storage);

    const auto deep_route_observation =
        "Dedicated 10,000-function forward traversal: states=" + std::to_string(traversal.visited_states) +
        ", nodes=" + std::to_string(traversal.nodes.size()) + ", edges=" +
        std::to_string(traversal.edges.size()) + ", interned call contexts=" +
        std::to_string(traversal.call_contexts.size()) + ", deepest exact route=" +
        std::to_string(deepest_context->depth) +
        " call sites; the leaf LOAD is reached. The overall result is correctly marked partial because separate "
        "caller-saved return-state expansion reaches call_depth_or_cycle.";
    verify_semantic_reports(
        *global_dfg, "TenThousandFunctionRelayUsesIterativePointerTransfer",
        "A 10,000-function direct-call chain carries one Win64 RCX object pointer to a leaf field read. The model "
        "must preserve every adjacent ABI binding, propagate the pointer interpretation to the root without host "
        "recursion, and retain the leaf's +0x10 four-byte field.",
        report_functions, model,
        {"All 10,000 graph manifests are scanned in one model generation.",
         "Exactly 9,999 adjacent call-argument relations connect the root to the leaf.",
         "The leaf's one machine LOAD is represented by 9,999 bounded caller views with an ordered provenance chain.",
         "The root RCX entry is recognized as a 64-bit data pointer from the leaf field use.",
         "Global DFG forward traversal reaches the leaf LOAD and reconstructs the 9,999-call route from compact context IDs.",
         "The sole machine field observation belongs to the leaf at +0x10 with a four-byte access width; contextual caller views do not fabricate LOADs."},
        {},
        {"The analyzer clones a local DFG per callsite.",
         "The pointer-transfer closure stops at the nested pointer-field depth of four."},
        {},
        {{root_graph->function, root_value->id, false, root_graph->graph_version}},
        {"The model relation scan forms a complete 9,999-edge call-argument chain; the raw resolver independently "
         "checks the root edge maps the child's RCX formal to the root's real local-entry value.",
         deep_route_observation},
        128U);

}

/// Verifies one static callee entry can retain one independently contextualized argument binding per caller callsite.
/// The 100,000 calls are distributed across 1,000 caller bodies so each body contributes a distinct incoming object
/// root while repeated callsites exercise the shared callee's context fan-in without cloning its local DFG.
TEST(ClassRecoveryScale, HundredThousandCallerSitesFeedSharedHandler) {
    constexpr std::size_t caller_count = 1000U;
    constexpr std::size_t call_sites_per_caller = 100U;
    constexpr std::size_t expected_call_site_count = caller_count * call_sites_per_caller;
    constexpr std::uint64_t first_caller_entry = 0xb00000U;
    constexpr std::uint64_t caller_entry_stride = 0x1000U;
    constexpr std::uint64_t callee_entry = 0x20000000U;
    constexpr std::uint64_t call_instruction_stride = 2U;
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;

    const std::string callee_name{"shared_pointer_handler"};
    const auto forwarded_receiver = storage("unique", callee_entry + 0x100U, 8U);
    const auto traversal_anchor_storage = storage("unique", callee_entry + 0x108U, 8U);
    const auto traversal_sink_storage = storage("unique", callee_entry + 0x110U, 8U);
    auto callee_input = function_input(callee_name, "ram", callee_entry, {
        instruction(callee_name, Address{AddressSpaceId{"ram"}, callee_entry}, {
            // Keep a small independent arithmetic path so the report can show a complete local traversal without
            // expanding the shared RCX entry into the fixture's 100,000 interprocedural caller alternatives.
            operation(PcodeOpcode::int_add, traversal_anchor_storage,
                      {storage("const", 1U, 8U), storage("const", 2U, 8U)}),
            operation(PcodeOpcode::int_add, traversal_sink_storage,
                      {traversal_anchor_storage, storage("const", 1U, 8U)}),
            operation(PcodeOpcode::copy, forwarded_receiver, {storage("register", 0x08U, 8U)}),
            operation(PcodeOpcode::copy, storage("register", 0x00U, 8U), {forwarded_receiver}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    callee_input.calling_convention_profile = profile;

    std::vector<GlobalDfgFunctionInput> inputs;
    inputs.reserve(caller_count + 1U);
    inputs.push_back(callee_input);
    for (std::size_t caller_index = 0U; caller_index < caller_count; ++caller_index) {
        const auto entry = first_caller_entry + static_cast<std::uint64_t>(caller_index) * caller_entry_stride;
        const auto name = "polymorphic_caller_" + std::to_string(caller_index);
        const auto saved_receiver = storage("unique", entry + caller_entry_stride - 8U, 8U);
        std::vector<recode::core::Instruction> instructions;
        instructions.reserve(call_sites_per_caller * 2U + 2U);
        instructions.push_back(one_operation_instruction(
            name, "ram", entry,
            operation(PcodeOpcode::copy, saved_receiver, {storage("register", 0x08U, 8U)})));

        for (std::size_t call_site = 0U; call_site < call_sites_per_caller; ++call_site) {
            const auto call_address = entry + 1U + static_cast<std::uint64_t>(call_site) * call_instruction_stride;
            // Restore the caller-saved RCX argument before every call; the shared callee receives the same caller
            // object's pointer at each site, while different caller bodies supply distinct incoming roots.
            instructions.push_back(one_operation_instruction(
                name, "ram", call_address,
                operation(PcodeOpcode::copy, storage("register", 0x08U, 8U), {saved_receiver})));
            const auto target_address = call_address + 1U;
            instructions.push_back(one_operation_instruction(
                name, "ram", target_address,
                operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)}),
                FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry}, std::nullopt, true, false}));
        }

        const auto return_address = entry + 1U +
                                    static_cast<std::uint64_t>(call_sites_per_caller) * call_instruction_stride;
        instructions.push_back(one_operation_instruction(
            name, "ram", return_address,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()));
        auto input = function_input(name, "ram", entry, std::move(instructions));
        input.calling_convention_profile = profile;
        inputs.push_back(std::move(input));
    }

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_build_started = std::chrono::steady_clock::now();
    std::clog << "[L2 fan-in] publishing " << expected_call_site_count << " caller callsites across "
              << caller_count << " functions\n" << std::flush;
    const auto graph_batch = global_dfg->build_functions(inputs);
    const auto graph_build_finished = std::chrono::steady_clock::now();
    ASSERT_TRUE(graph_batch) << graph_batch.error().message;
    ASSERT_EQ(graph_batch->size(), caller_count + 1U);
    std::clog << "[L2 fan-in] Global DFG publication completed in "
              << std::chrono::duration_cast<std::chrono::milliseconds>(
                     graph_build_finished - graph_build_started).count()
              << " ms\n" << std::flush;
    const auto callee_graph = (*graph_batch)[0];
    ASSERT_TRUE(callee_graph);
    const auto traversal_anchor = std::ranges::find_if(callee_graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::operation_output &&
               value.storage == std::optional<StorageLocation>{traversal_anchor_storage};
    });
    ASSERT_NE(traversal_anchor, callee_graph->values.end())
        << "The bounded raw-DFG report uses an independent arithmetic value instead of the RCX entry. "
        << "Starting at RCX would fan backward into all 100,000 callsites.";

    std::size_t published_call_site_count = 0U;
    for (std::size_t caller_index = 1U; caller_index < graph_batch->size(); ++caller_index) {
        const auto& graph = (*graph_batch)[caller_index];
        ASSERT_TRUE(graph);
        ASSERT_EQ(graph->call_boundaries.size(), call_sites_per_caller);
        published_call_site_count += graph->call_boundaries.size();
        EXPECT_TRUE(std::ranges::all_of(graph->call_boundaries, [](const GlobalDfgCallBoundary& call) {
            return call.direct_target == std::optional<std::uint64_t>{callee_entry};
        }));
    }
    ASSERT_EQ(published_call_site_count, expected_call_site_count);

    std::vector<SemanticReportFunction> report_functions{{
        callee_input, callee_graph,
        "void *shared_pointer_handler(void *receiver) {\n"
        "    // Fixture-only Low P-code retains u_local = 1 + 2; u_sink = u_local + 1.\n"
        "    return receiver;\n"
        "}\n"
        "// 1,000 distinct caller bodies each pass their own RCX value at 100 callsites.",
    }};
    // The input P-code has already been published. Release the 200,000 caller instruction objects before semantic
    // indexing so the fixture measures the retained graph and its fan-in rather than duplicate input staging.
    inputs.clear();
    inputs.shrink_to_fit();

    ClassRecoveryBuildPolicy policy;
    policy.maximum_pointer_depth = 4U;
    policy.maximum_work_items = 5000000U;
    policy.maximum_occurrences = 2000000U;
    policy.query.maximum_visited_states = 2000000U;
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    // The semantic build is intentionally long at this scale. Stream completed aggregate batches and whole-program
    // stages so an incomplete diagnostic run still identifies which phase is consuming its budget.
    std::jthread progress_monitor([&spans](std::stop_token stop_token) {
        std::size_t observed_span_count{};
        const auto report_completed_batches = [&] {
            const auto captured = spans.snapshot_spans();
            while (observed_span_count < captured.size()) {
                const auto& completed = captured[observed_span_count++];
                if ((!completed.name.starts_with("class_recovery.") &&
                     completed.name != "global_dfg.query.resolve_value_at") ||
                    (!completed.name.ends_with(".batch") && completed.duration_ms < 1.0))
                    continue;
                std::clog << "[L2 fan-in] " << completed.name << " completed in "
                          << completed.duration_ms << " ms (" << completed.outcome << ")\n" << std::flush;
            }
        };
        while (!stop_token.stop_requested()) {
            report_completed_batches();
            std::this_thread::sleep_for(std::chrono::milliseconds{250});
        }
        report_completed_batches();
    });
    const auto semantic_build_started = std::chrono::steady_clock::now();
    std::clog << "[L2 fan-in] starting whole-program semantic model build\n" << std::flush;
    const auto model_result = semantic_service->build(*global_dfg, "scale-hundred-thousand-callsite-fanin-v1", policy);
    progress_monitor.request_stop();
    progress_monitor.join();
    const auto semantic_build_finished = std::chrono::steady_clock::now();
    ASSERT_TRUE(model_result) << model_result.error().message;
    std::clog << "[L2 fan-in] semantic model build completed in "
              << std::chrono::duration_cast<std::chrono::milliseconds>(
                     semantic_build_finished - semantic_build_started).count()
              << " ms\n" << std::flush;
    const auto& model = **model_result;
    ASSERT_EQ(model.functions.size(), caller_count + 1U);

    const auto callee_manifest = std::ranges::find(model.functions, callee_input.function.key,
                                                   &SemanticFunctionManifest::function);
    ASSERT_NE(callee_manifest, model.functions.end());
    const auto callee_function_index = static_cast<std::uint32_t>(callee_manifest - model.functions.begin());
    const auto callee_entry_value = std::ranges::find_if(callee_graph->values, [](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::local_entry &&
               value.storage == std::optional<StorageLocation>{storage("register", 0x08U, 8U)};
    });
    ASSERT_NE(callee_entry_value, callee_graph->values.end());
    const auto callee_entry_occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& item) {
        return item.function_index == callee_function_index && item.kind == SemanticNodeKind::value &&
               item.local_id == callee_entry_value->id;
    });
    ASSERT_NE(callee_entry_occurrence, model.occurrences.end());
    const auto callee_entry_occurrence_id =
        static_cast<std::uint32_t>(callee_entry_occurrence - model.occurrences.begin());
    EXPECT_EQ(std::ranges::count_if(model.occurrences, [&](const SemanticOccurrence& item) {
        return item.function_index == callee_function_index && item.kind == SemanticNodeKind::value &&
               item.local_id == callee_entry_value->id;
    }), 1) << "The shared callee keeps one static RCX entry occurrence instead of one copy per callsite.";

    std::vector<std::uint8_t> seen_contexts(model.contexts.size(), 0U);
    std::vector<std::uint8_t> seen_boundaries(model.occurrences.size(), 0U);
    std::size_t incoming_argument_count = 0U;
    std::size_t distinct_incoming_context_count = 0U;
    std::size_t distinct_call_boundary_count = 0U;
    for (const auto& relation : model.relations) {
        if (relation.kind != SemanticRelationKind::call_argument ||
            relation.destination_occurrence != callee_entry_occurrence_id)
            continue;
        ++incoming_argument_count;
        ASSERT_TRUE(relation.boundary_occurrence.has_value());
        ASSERT_LT(*relation.boundary_occurrence, model.occurrences.size());
        if (seen_boundaries[*relation.boundary_occurrence] == 0U) {
            seen_boundaries[*relation.boundary_occurrence] = 1U;
            ++distinct_call_boundary_count;
        }
        ASSERT_LT(relation.context_id, model.contexts.size())
            << "Each incoming call binding must retain a typed invocation context.";
        if (seen_contexts[relation.context_id] == 0U) {
            seen_contexts[relation.context_id] = 1U;
            ++distinct_incoming_context_count;
        }
    }
    EXPECT_EQ(incoming_argument_count, expected_call_site_count);
    EXPECT_EQ(distinct_call_boundary_count, expected_call_site_count);
    EXPECT_EQ(distinct_incoming_context_count, expected_call_site_count)
        << "Separate static callsites must remain distinct context alternatives at the shared callee entry.";
    EXPECT_GE(model.statistics.call_input_queries, expected_call_site_count);

    const auto tail_page = semantic_service->query_relations(
        model, callee_entry_occurrence_id, SemanticRelationKind::call_argument,
        SemanticQueryPage{expected_call_site_count - 16U, 16U});
    ASSERT_TRUE(tail_page) << tail_page.error().message;
    EXPECT_EQ(tail_page->total_count, expected_call_site_count);
    ASSERT_EQ(tail_page->rows.size(), 16U);
    EXPECT_TRUE(std::ranges::all_of(tail_page->rows, [&](const SemanticRelationFact& relation) {
        return relation.destination_occurrence == callee_entry_occurrence_id && relation.boundary_occurrence &&
               relation.context_id < model.contexts.size();
    })) << "A bounded tail query must return real caller bindings from the complete fan-in index.";

    EXPECT_TRUE(model.fields.empty())
        << "The L2 fixture isolates call-context fan-in; complete field-memory routes have dedicated smaller tests.";
    const auto pointer_index_span = std::ranges::find(
        spans.spans(), "class_recovery.abstract_memory_facts", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(pointer_index_span, spans.spans().end())
        << "The abstract-memory pass must expose the bounded pointer-membership directory.";
    const auto pointer_index_bytes = std::ranges::find(
        pointer_index_span->attributes, "class_recovery.pointer_occurrence_index.storage_bytes",
        &telemetry::Field::key);
    ASSERT_NE(pointer_index_bytes, pointer_index_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(pointer_index_bytes->value));
    const auto expected_pointer_index_word_count = model.occurrences.size() / 64U +
                                                   (model.occurrences.size() % 64U != 0U ? 1U : 0U);
    EXPECT_EQ(std::get<std::int64_t>(pointer_index_bytes->value),
              static_cast<std::int64_t>(expected_pointer_index_word_count * sizeof(std::uint64_t)))
        << "Pointer membership uses one bit per occurrence and is bounded by the model's occurrence count.";
    const auto pointer_evidence_rows = std::ranges::find(
        pointer_index_span->attributes, "class_recovery.pointer_occurrence_index.type_evidence_rows_scanned",
        &telemetry::Field::key);
    ASSERT_NE(pointer_evidence_rows, pointer_index_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(pointer_evidence_rows->value));
    EXPECT_EQ(std::get<std::int64_t>(pointer_evidence_rows->value),
              static_cast<std::int64_t>(model.type_evidence.size()));
    const auto pointer_membership_lookups = std::ranges::find(
        pointer_index_span->attributes, "class_recovery.pointer_occurrence_index.membership_lookup_count",
        &telemetry::Field::key);
    ASSERT_NE(pointer_membership_lookups, pointer_index_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(pointer_membership_lookups->value));
    EXPECT_GE(std::get<std::int64_t>(pointer_membership_lookups->value),
              static_cast<std::int64_t>(expected_call_site_count));

    const auto pointer_input_batch_span = std::ranges::find_if(
        spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "class_recovery.resolve_pointer_call_inputs";
        });
    EXPECT_TRUE(pointer_input_batch_span != spans.spans().end())
        << "Bulk call-input resolution must retain one aggregate stage boundary.";
    EXPECT_EQ(std::ranges::count_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.resolve_call_input";
    }), 0) << "The 100,000-callsite stage must not retain one query span per boundary.";
    EXPECT_EQ(std::ranges::count_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.service.get_call_site_snapshot" ||
               span.name == "global_dfg.service.get_call_targets" ||
               span.name == "global_dfg.query.resolve_call_output";
    }), 0) << "Call-site snapshots, target sets, and return effects must use aggregate boundary telemetry.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Pointer-formal call inputs resolved";
    })) << "The batched resolver stage must remain observable through aggregate counters.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Call-boundary relations resolved";
    })) << "Call-boundary indexing and query counts must remain visible in structured logs.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Projected local and interprocedural field memory sources";
    })) << "The late memory-state projection must remain observable even if span capture reaches its fixed cap.";
    constexpr auto expected_progress_batch_count = expected_call_site_count / 10000U +
                                                   (expected_call_site_count % 10000U != 0U ? 1U : 0U);
    EXPECT_EQ(std::ranges::count_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.resolve_pointer_call_inputs.batch";
    }), expected_progress_batch_count)
        << "Pointer-input progress telemetry should emit one aggregate span per 10,000 boundaries.";
    EXPECT_EQ(std::ranges::count_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.bind_call_boundaries.batch";
    }), expected_progress_batch_count)
        << "Call-binding progress telemetry should emit one aggregate span per 10,000 boundaries.";
    const auto memory_state_span = std::ranges::find(
        spans.spans(), "class_recovery.memory_state_projection", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(memory_state_span, spans.spans().end());
    const auto memory_target_skip = std::ranges::find(
        memory_state_span->attributes, "class_recovery.memory_state_projection.call_target_query_skipped",
        &telemetry::Field::key);
    ASSERT_NE(memory_target_skip, memory_state_span->attributes.end());
    const auto* skipped_memory_target_queries = std::get_if<bool>(&memory_target_skip->value);
    ASSERT_NE(skipped_memory_target_queries, nullptr);
    EXPECT_TRUE(*skipped_memory_target_queries)
        << "This call-fan-in fixture has no LOAD fields, so memory-effect target resolution must be skipped.";
    EXPECT_EQ(std::ranges::count_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.project_memory_call_targets.batch";
    }), 0U)
        << "Do not emit progress spans for the intentionally skipped memory call-target projection.";
    EXPECT_EQ(std::ranges::count_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.index_memory_call_site_occurrences.batch";
    }), expected_progress_batch_count)
        << "Callsite occurrence indexing should expose one bounded progress span per 10,000 boundaries.";
    std::clog << "[L2 fan-in] generating bounded reports\n" << std::flush;
    verify_semantic_reports(
        *global_dfg, "HundredThousandCallerSitesFeedSharedHandler",
        "One static handler forwards its RCX input unchanged to RAX. One thousand distinct caller functions each pass "
        "their own pointer at one hundred direct callsites; the global model must keep one callee entry node while "
        "retaining a separate call binding and typed invocation context for every static site.",
        report_functions, model,
        {"The raw Global DFG publishes exactly 100,000 direct caller-to-handler call boundaries.",
         "The semantic index retains exactly 100,000 call-argument relations and 100,000 distinct callsite contexts "
         "at one static RCX callee entry.",
         "The shared handler has no field accesses and remains one local graph; the callsite fan-in creates no "
         "synthetic field observations.",
         "A bounded query for the final 16 incoming bindings returns the complete indexed fan-in count."},
        {"The callsite contexts distinguish invocation provenance; they do not prove all caller objects are one "
         "runtime allocation."},
        {"The shared callee has one cloned local DFG per incoming callsite.",
         "Distinct caller entries are merged into one must-same-object claim."},
        {},
        {GlobalDfgSliceOrigin{callee_input.function.key, traversal_anchor->id, false,
                              callee_graph->graph_version}},
        {"The raw graph view follows the independent arithmetic chain, keeping the rendered traversal bounded; the "
         "full 100,000-way input fan-in is represented by the semantic relation and context counts."},
        128U);
    std::clog << "[L2 fan-in] semantic and raw-DFG reports generated\n" << std::flush;
}

/// Measures whole-program build behavior for a bounded synthetic function inventory with realistic P-code density.
/// Both the routine 10,000-function sample and opt-in 200,000-function tier use this fixture and paired reports.
void run_representative_density_inventory(const std::size_t function_count, const std::string_view fixture_prefix,
                                          const std::string_view program_identity,
                                          const std::string_view report_name,
                                          const std::string_view performance_name) {
    constexpr std::size_t operations_per_function = 50U;
    constexpr std::size_t copies_per_function = operations_per_function - 1U;
    constexpr std::uint64_t first_entry = 0x50000000U;
    constexpr std::uint64_t entry_stride = 0x100U;
    constexpr std::size_t report_count{3U};
    const std::size_t middle_index = function_count / 2U;
    const std::array<std::size_t, report_count> report_indices{0U, middle_index, function_count - 1U};
    constexpr std::size_t publication_batch_capacity = 256U;
    const std::uint64_t expected_operation_count =
        static_cast<std::uint64_t>(function_count) * operations_per_function;
    constexpr std::uint64_t dense_scale_commit_headroom_bytes = 24ULL * 1024ULL * 1024ULL * 1024ULL;
    const auto insufficient_dense_scale_headroom = [&](std::string_view stage) -> std::optional<std::string> {
        if (function_count != 200000U)
            return std::nullopt;
        const auto system_memory = read_system_memory_sample();
        if (!system_memory)
            return "The 200,000-function dense tier could not read system memory headroom at " +
                std::string{stage} + ".";
        if (system_memory->available_commit_bytes >= dense_scale_commit_headroom_bytes)
            return std::nullopt;
        return "The 200,000-function dense tier requires at least 24 GiB of available system commit; observed " +
            std::to_string(system_memory->available_commit_bytes) + " bytes at " + std::string{stage} + ".";
    };
    if (const auto reason = insufficient_dense_scale_headroom("startup"); reason) {
        GTEST_SKIP() << *reason;
        return;
    }

    const auto graph_phase_before = read_process_memory_sample();
    ASSERT_TRUE(graph_phase_before)
        << "The representative-density measurement requires Windows process counters.";
    ProcessMemoryPeakSampler graph_phase_sampler;
    const auto body_store_root = std::filesystem::temp_directory_path() /
        ("recode-psm-" + std::string{fixture_prefix} + "-body-store-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    TemporaryBodyStoreDirectory body_store_cleanup{body_store_root};
    recode::core::contracts::GlobalDfgServiceOptions global_dfg_options;
    const auto scale_body_store =
        std::make_shared<AppendOnlyScaleBodyStore>(body_store_root / "all-function-bodies.bin");
    global_dfg_options.function_body_store = scale_body_store;
    global_dfg_options.maximum_resident_graph_body_bytes = 256U * 1024U * 1024U;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service(std::move(global_dfg_options));
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    std::array<std::optional<GlobalDfgFunctionInput>, report_count> report_inputs;
    std::array<std::shared_ptr<const GlobalDfgLocalGraph>, report_count> report_graphs;
    std::uint64_t published_function_count{};
    std::uint64_t published_operation_count{};

    // Publish bounded batches so temporary input bodies and returned graph handles never scale with the full corpus.
    for (std::size_t batch_begin = 0U; batch_begin < function_count;) {
        const auto batch_end = std::min(function_count, batch_begin + publication_batch_capacity);
        std::vector<GlobalDfgFunctionInput> inputs;
        inputs.reserve(batch_end - batch_begin);
        for (std::size_t function_index = batch_begin; function_index < batch_end; ++function_index) {
            const auto entry = first_entry + static_cast<std::uint64_t>(function_index) * entry_stride;
            auto name = "dense_function_" + std::to_string(function_index);
            std::vector<recode::core::Instruction> instructions;
            instructions.reserve(operations_per_function);
            instructions.push_back(one_operation_instruction(
                name, "ram", entry,
                operation(PcodeOpcode::copy, storage("register", 0U, 8U), {storage("register", 0x08U, 8U)})));
            for (std::size_t ordinal = 1U; ordinal < copies_per_function; ++ordinal) {
                instructions.push_back(one_operation_instruction(
                    name, "ram", entry + ordinal,
                    operation(PcodeOpcode::copy, storage("register", 0U, 8U), {storage("register", 0U, 8U)})));
            }
            instructions.push_back(one_operation_instruction(
                name, "ram", entry + copies_per_function,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("register", 0U, 8U)}), return_flow()));

            auto input = function_input(std::move(name), "ram", entry, std::move(instructions));
            if (const auto sample = std::ranges::find(report_indices, function_index);
                sample != report_indices.end())
                report_inputs[static_cast<std::size_t>(sample - report_indices.begin())] = input;
            inputs.push_back(std::move(input));
        }

        const auto graph_batch = global_dfg->build_functions(inputs);
        ASSERT_TRUE(graph_batch) << graph_batch.error().message;
        ASSERT_EQ(graph_batch->size(), inputs.size());
        published_function_count += graph_batch->size();
        for (const auto& graph : *graph_batch) {
            ASSERT_TRUE(graph);
            published_operation_count += graph->operations.size();
            ASSERT_EQ(graph->operations.size(), operations_per_function);
            const auto delta = graph->function.entry.offset - first_entry;
            ASSERT_EQ(delta % entry_stride, 0U);
            const auto function_index = static_cast<std::size_t>(delta / entry_stride);
            if (const auto sample = std::ranges::find(report_indices, function_index);
                sample != report_indices.end())
                report_graphs[static_cast<std::size_t>(sample - report_indices.begin())] = graph;
        }
        const auto flushed_body_batch = scale_body_store->flush_pending_writes();
        ASSERT_TRUE(flushed_body_batch) << flushed_body_batch.error().message;
        if ((batch_end / publication_batch_capacity) % 16U == 0U) {
            if (const auto reason = insufficient_dense_scale_headroom("graph publication"); reason) {
                GTEST_SKIP() << *reason;
                return;
            }
        }
        batch_begin = batch_end;
    }
    const auto graph_phase_peak = graph_phase_sampler.stop_and_snapshot();
    const auto graph_phase_samples = graph_phase_sampler.sample_count();
    ASSERT_GT(graph_phase_samples, 0U);
    ASSERT_GE(graph_phase_peak.private_bytes, graph_phase_before->private_bytes);
    ASSERT_GE(graph_phase_peak.working_set_bytes, graph_phase_before->working_set_bytes);
    EXPECT_EQ(published_function_count, function_count);
    EXPECT_EQ(published_operation_count, expected_operation_count);
    EXPECT_EQ(scale_body_store->record_count(), function_count);

    if (const auto reason = insufficient_dense_scale_headroom("before semantic model build"); reason) {
        GTEST_SKIP() << *reason;
        return;
    }

    const auto semantic_phase_before = read_process_memory_sample();
    ASSERT_TRUE(semantic_phase_before);
    ProcessMemoryPeakSampler semantic_phase_sampler;
    ClassRecoveryBuildPolicy policy;
    policy.maximum_functions = function_count;
    const auto semantic_started = std::chrono::steady_clock::now();
    const auto model_result = semantic_service->build(*global_dfg, program_identity, policy);
    const auto semantic_finished = std::chrono::steady_clock::now();
    const auto semantic_phase_peak = semantic_phase_sampler.stop_and_snapshot();
    const auto semantic_phase_samples = semantic_phase_sampler.sample_count();
    ASSERT_GT(semantic_phase_samples, 0U);
    ASSERT_GE(semantic_phase_peak.private_bytes, semantic_phase_before->private_bytes);
    ASSERT_GE(semantic_phase_peak.working_set_bytes, semantic_phase_before->working_set_bytes);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_TRUE(model.complete);
    EXPECT_EQ(model.functions.size(), function_count);
    EXPECT_EQ(model.statistics.operations_scanned, expected_operation_count);
    EXPECT_EQ(model.fields.size(), 0U);
    EXPECT_TRUE(model.frontiers.empty());
    EXPECT_EQ(model.occurrences.size(), model.statistics.operations_scanned + model.statistics.values_scanned);

    std::vector<SemanticReportFunction> report_functions;
    report_functions.reserve(report_indices.size());
    for (std::size_t index = 0U; index < report_indices.size(); ++index) {
        ASSERT_TRUE(report_inputs[index]);
        ASSERT_TRUE(report_graphs[index]);
        report_functions.push_back(SemanticReportFunction{
            std::move(*report_inputs[index]), report_graphs[index],
            "// A dense machine-only body repeatedly copies one register value before returning it."});
    }
    const auto report_phase_before = read_process_memory_sample();
    ASSERT_TRUE(report_phase_before);
    ProcessMemoryPeakSampler report_phase_sampler;
    const auto fixture_description = function_count == 10000U
        ? std::string{
              "Ten thousand independent functions each contain fifty ordered Low P-code operations. The fixture "
              "measures the semantic index at a higher per-function operation density than the separate "
              "200,000-function fan-in case. Reports show the first, middle, and last functions; all function and "
              "operation totals are asserted against the complete model."}
        : std::to_string(function_count) + " independent functions each contain " +
              std::to_string(operations_per_function) +
              " ordered Low P-code operations. Reports show the first, middle, and last functions; all function "
              "and operation totals are asserted against the complete model.";
    std::vector<std::string> must_expectations{
        function_count == 10000U
            ? "The model scans exactly 10,000 functions and 500,000 Low P-code operations."
            : "The model scans exactly " + std::to_string(function_count) + " functions and " +
                  std::to_string(expected_operation_count) + " Low P-code operations.",
        "Every sample contains 49 COPY operations followed by one RETURN operation.",
        "The repeated register copies remain exact value relations and produce no memory-field observations."};
    std::vector<std::string> must_not_expectations{
        "Function names, source types, and compiler prototypes are not supplied to the analyzer.",
        function_count == 10000U
            ? "A 10,000-function dense run is a measured density sample, not proof that the 200,000-function / "
              "10-million-operation target has been completed."
            : "The fixture uses synthetic Low P-code only; it does not claim compiler-lowering or real-program "
              "coverage."};
    verify_semantic_reports(
        *global_dfg, std::string{report_name}, fixture_description,
        report_functions, model, std::move(must_expectations), {}, std::move(must_not_expectations), {}, {}, {},
        128U);
    const auto report_phase_peak = report_phase_sampler.stop_and_snapshot();
    const auto report_phase_samples = report_phase_sampler.sample_count();
    ASSERT_GT(report_phase_samples, 0U);
    ASSERT_GE(report_phase_peak.private_bytes, report_phase_before->private_bytes);
    ASSERT_GE(report_phase_peak.working_set_bytes, report_phase_before->working_set_bytes);

    // Environment-dependent high-water values stay in the build tree and are not compared as golden snapshots.
    const auto performance_directory = std::filesystem::path{RECODE_CLASS_RECOVERY_REPORT_PATH} / "performance";
    std::filesystem::create_directories(performance_directory);
    const auto performance_path = performance_directory /
        (std::string{performance_name} + ".performance.md");
    std::ofstream performance_report{performance_path, std::ios::binary | std::ios::trunc};
    ASSERT_TRUE(performance_report.good()) << "Could not create " << performance_path.string();
    const auto semantic_duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        semantic_finished - semantic_started).count();
    performance_report << "# " << function_count << "-function Program Semantic Model density measurement\n\n"
                       << "This generated build artifact records a bounded dense sample. Process counters are "
                          "machine-dependent and are not golden snapshots.\n\n"
                       << "| Metric | Result |\n|---|---:|\n"
                       << "| Functions | " << function_count << " |\n"
                       << "| Low P-code operations per function | " << operations_per_function << " |\n"
                       << "| Total Low P-code operations | " << published_operation_count << " |\n"
                       << "| Encoded body-store bytes | " << scale_body_store->encoded_byte_count() << " |\n"
                       << "| Semantic model occurrences | " << model.occurrences.size() << " |\n"
                       << "| Semantic relations | " << model.relations.size() << " |\n"
                       << "| Semantic build duration (ms) | " << semantic_duration_ms << " |\n\n"
                       << "| Phase | Baseline private bytes | Peak private bytes | Private delta | Baseline working-set "
                          "bytes | Peak working-set bytes | Working-set delta | Samples |\n"
                       << "|---|---:|---:|---:|---:|---:|---:|---:|\n"
                       << "| Global DFG publication | " << graph_phase_before->private_bytes << " | "
                       << graph_phase_peak.private_bytes << " | "
                       << graph_phase_peak.private_bytes - graph_phase_before->private_bytes << " | "
                       << graph_phase_before->working_set_bytes << " | " << graph_phase_peak.working_set_bytes
                       << " | " << graph_phase_peak.working_set_bytes - graph_phase_before->working_set_bytes << " | "
                       << graph_phase_samples << " |\n"
                       << "| Semantic model build | " << semantic_phase_before->private_bytes << " | "
                       << semantic_phase_peak.private_bytes << " | "
                       << semantic_phase_peak.private_bytes - semantic_phase_before->private_bytes << " | "
                       << semantic_phase_before->working_set_bytes << " | " << semantic_phase_peak.working_set_bytes
                       << " | " << semantic_phase_peak.working_set_bytes - semantic_phase_before->working_set_bytes
                       << " | " << semantic_phase_samples << " |\n"
                       << "| Paired report generation | " << report_phase_before->private_bytes << " | "
                       << report_phase_peak.private_bytes << " | "
                       << report_phase_peak.private_bytes - report_phase_before->private_bytes << " | "
                       << report_phase_before->working_set_bytes << " | " << report_phase_peak.working_set_bytes
                       << " | " << report_phase_peak.working_set_bytes - report_phase_before->working_set_bytes << " | "
                       << report_phase_samples << " |\n\n"
                       << (function_count == 200000U
                               ? "This run meets the 200,000-function representative-density size and 10-million-"
                                 "operation count. Its counters remain machine-dependent samples, not hard memory "
                                 "bounds.\n"
                               : "This bounded sample complements the sparse 200,000-function tier; it does not "
                                 "replace the required 200,000-function representative-density run. Extrapolation "
                                 "must account for per-function indexes, allocator overhead, and interprocedural "
                                 "fan-in rather than multiplying this sample's peak by one ratio.\n");
    performance_report.close();
    ASSERT_TRUE(performance_report.good());
}

/// Keeps the ordinary suite's density sample bounded while exposing the full L11 workload to explicit scale runs.
TEST(ClassRecoveryScale, TenThousandFunctionInventoryKeepsRepresentativeOperationDensity) {
    run_representative_density_inventory(
        10000U, "dense-10k", "dense-ten-thousand-function-inventory-v1",
        "TenThousandFunctionInventoryKeepsRepresentativeOperationDensity",
        "TenThousandFunctionInventoryRepresentativeDensity");
}

/// The 10-million-operation tier is intentionally opt-in because its measured linear estimate is about 20 GiB.
/// Run with --gtest_also_run_disabled_tests and an exact filter on this case to collect the required scale evidence.
TEST(ClassRecoveryScale, DISABLED_TwoHundredThousandFunctionInventoryKeepsRepresentativeOperationDensity) {
    run_representative_density_inventory(
        200000U, "dense-200k", "dense-two-hundred-thousand-function-inventory-v1",
        "TwoHundredThousandFunctionInventoryKeepsRepresentativeOperationDensity",
        "TwoHundredThousandFunctionInventoryRepresentativeDensity");
}

/// Keeps the fast-path proof alive after the bulk CFG block projection is released and rejects nearby shapes safely.
/// One caller enters directly at CALL; another executes an unrelated COPY before CALL in the same block and must use
/// the canonical Global DFG resolver. Both calls pass the same untouched RCX entry value to one shared handler.
TEST(ClassRecoveryScale, EntryOnlyCallInputProofSurvivesCfgReleaseAndRejectsNonEntryCalls) {
    constexpr std::uint64_t handler_entry = 0x2f0000U;
    constexpr std::uint64_t fast_caller_entry = 0x2f0100U;
    constexpr std::uint64_t fallback_caller_entry = 0x2f0200U;
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;

    auto handler = function_input("entry_input_handler", "ram", handler_entry, {
        one_operation_instruction(
            "entry_input_handler", "ram", handler_entry,
            operation(PcodeOpcode::copy, storage("register", 0U, 8U),
                      {storage("register", 0x08U, 8U)})),
        one_operation_instruction(
            "entry_input_handler", "ram", handler_entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("register", 0U, 8U)}), return_flow()),
    });
    handler.calling_convention_profile = profile;

    const auto call_operation = [](std::uint64_t target) {
        return operation(PcodeOpcode::call, std::nullopt, {storage("const", target, 8U)});
    };
    auto fast_caller = function_input("entry_input_fast_caller", "ram", fast_caller_entry, {
        one_operation_instruction(
            "entry_input_fast_caller", "ram", fast_caller_entry,
            call_operation(handler_entry),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, handler_entry}, std::nullopt, true, false}),
        one_operation_instruction(
            "entry_input_fast_caller", "ram", fast_caller_entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    fast_caller.calling_convention_profile = profile;

    auto fallback_caller = function_input("entry_input_fallback_caller", "ram", fallback_caller_entry, {
        instruction("entry_input_fallback_caller", Address{AddressSpaceId{"ram"}, fallback_caller_entry}, {
            operation(PcodeOpcode::copy, storage("unique", fallback_caller_entry + 0x100U, 8U),
                      {storage("const", 1U, 8U)}),
            call_operation(handler_entry),
        }, FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, handler_entry}, std::nullopt, true, false}),
        one_operation_instruction(
            "entry_input_fallback_caller", "ram", fallback_caller_entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    fallback_caller.calling_convention_profile = profile;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const std::array inputs{handler, fast_caller, fallback_caller};
    const auto graph_batch = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_batch) << graph_batch.error().message;
    ASSERT_EQ(graph_batch->size(), inputs.size());
    ASSERT_TRUE(std::ranges::all_of(*graph_batch, [](const auto& graph) { return static_cast<bool>(graph); }));
    EXPECT_EQ((*graph_batch)[1]->call_boundaries.size(), 1U);
    EXPECT_EQ((*graph_batch)[2]->call_boundaries.size(), 1U);

    telemetry::SpanCaptureScope spans;
    const auto model_result = semantic_service->build(*global_dfg, "entry-only-call-input-proof-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    ASSERT_TRUE((*model_result)->complete);
    EXPECT_EQ((*model_result)->statistics.call_input_queries, 2U);

    const auto entry_port_span = std::ranges::find_if(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.index_symbolic_entry_ports";
    });
    ASSERT_NE(entry_port_span, spans.spans().end());
    const auto read_count = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto field = std::ranges::find(entry_port_span->attributes, key, &telemetry::Field::key);
        if (field == entry_port_span->attributes.end())
            return std::nullopt;
        if (const auto* value = std::get_if<std::int64_t>(&field->value))
            return *value;
        return std::nullopt;
    };
    EXPECT_EQ(read_count("class_recovery.call_input_entry_only_fast_path_count"), 1);
    EXPECT_EQ(read_count("class_recovery.call_input_global_dfg_resolver_call_count"), 1);

    const auto memory_state_span = std::ranges::find_if(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.memory_state_projection";
    });
    ASSERT_NE(memory_state_span, spans.spans().end());
    const auto read_memory_state_integer = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto field = std::ranges::find(memory_state_span->attributes, key, &telemetry::Field::key);
        if (field == memory_state_span->attributes.end())
            return std::nullopt;
        if (const auto* value = std::get_if<std::int64_t>(&field->value))
            return *value;
        return std::nullopt;
    };
    const auto memory_target_skip = std::ranges::find(
        memory_state_span->attributes, "class_recovery.memory_state_projection.call_target_query_skipped",
        &telemetry::Field::key);
    ASSERT_NE(memory_target_skip, memory_state_span->attributes.end());
    const auto* skipped_memory_target_queries = std::get_if<bool>(&memory_target_skip->value);
    ASSERT_NE(skipped_memory_target_queries, nullptr);
    EXPECT_TRUE(*skipped_memory_target_queries);
    EXPECT_EQ(read_memory_state_integer("class_recovery.memory_state_call_target_query_count"), 0);
}

/// Exercises the model's configured 200,000-function admission tier with a bounded-depth high-fan-in program.
/// Every distinct caller passes an untouched Win64 RCX input to one shared handler, separating whole-program
/// inventory scale from the deep relay behavior already measured by TenThousandFunctionRelayUsesIterativePointerTransfer.
TEST(ClassRecoveryScale, TwoHundredThousandFunctionInventoryKeepsPerCallContexts) {
    constexpr std::size_t function_count = 200000U;
    constexpr std::uint64_t first_entry = 0x30000000U;
    constexpr std::uint64_t entry_stride = 0x10U;
    constexpr std::size_t handler_index = function_count - 1U;
    constexpr std::size_t caller_count = handler_index;
    constexpr std::size_t middle_index = function_count / 2U;
    constexpr std::size_t expected_call_count = caller_count;

    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;
    const auto graph_phase_before = read_process_memory_sample();
    ASSERT_TRUE(graph_phase_before)
        << "The focused 200,000-function memory measurement requires Windows process counters.";
    ProcessMemoryPeakSampler graph_phase_sampler;

    // Capture aggregate telemetry for progress checks; both capture scopes enforce fixed record caps.
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    const auto body_store_root = std::filesystem::temp_directory_path() /
        ("recode-psm-200k-body-store-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    TemporaryBodyStoreDirectory body_store_cleanup{body_store_root};
    recode::core::contracts::GlobalDfgServiceOptions global_dfg_options;
    const auto scale_body_store =
        std::make_shared<AppendOnlyScaleBodyStore>(body_store_root / "all-function-bodies.bin");
    global_dfg_options.function_body_store = scale_body_store;
    global_dfg_options.maximum_resident_graph_body_bytes = 512U * 1024U * 1024U;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service(std::move(global_dfg_options));
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::array<std::size_t, 3U> report_indices{0U, middle_index, handler_index};
    std::array<std::optional<GlobalDfgFunctionInput>, report_indices.size()> report_inputs;
    std::array<std::shared_ptr<const GlobalDfgLocalGraph>, report_indices.size()> report_graphs;
    constexpr std::size_t publication_batch_capacity = 4096U;
    std::uint64_t published_function_count{};
    std::uint64_t published_call_count{};

    const auto handler_entry = first_entry + static_cast<std::uint64_t>(handler_index) * entry_stride;
    const auto handler_name = "scale_shared_handler";
    auto handler_input = function_input(handler_name, "ram", handler_entry, {
        one_operation_instruction(
            handler_name, "ram", handler_entry,
            operation(PcodeOpcode::copy, storage("register", 0U, 8U), {storage("register", 0x08U, 8U)})),
        one_operation_instruction(
            handler_name, "ram", handler_entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("register", 0U, 8U)}), return_flow()),
    });
    handler_input.calling_convention_profile = profile;
    report_inputs[2U] = handler_input;
    const auto handler_graph_batch = global_dfg->build_functions(std::span{&handler_input, 1U});
    ASSERT_TRUE(handler_graph_batch) << handler_graph_batch.error().message;
    ASSERT_EQ(handler_graph_batch->size(), 1U);
    ASSERT_TRUE(handler_graph_batch->front());
    report_graphs[2U] = handler_graph_batch->front();
    ++published_function_count;

    // The callee is published first; bounded caller batches keep the external graph handle count below its hard cap.
    for (std::size_t batch_begin = 0U; batch_begin < caller_count;) {
        const auto batch_end = std::min(caller_count, batch_begin + publication_batch_capacity);
        std::vector<GlobalDfgFunctionInput> inputs;
        inputs.reserve(batch_end - batch_begin);
        for (auto function_index = batch_begin; function_index < batch_end; ++function_index) {
            const auto entry = first_entry + static_cast<std::uint64_t>(function_index) * entry_stride;
            const auto name = "scale_caller_" + std::to_string(function_index);
            auto input = function_input(name, "ram", entry, {
                one_operation_instruction(
                    name, "ram", entry + 1U,
                    operation(PcodeOpcode::call, std::nullopt, {storage("const", handler_entry, 8U)}),
                    FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, handler_entry}, std::nullopt, true, false}),
                one_operation_instruction(
                    name, "ram", entry + 2U,
                    operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
            });
            input.calling_convention_profile = profile;
            if (const auto sample = std::ranges::find(report_indices, function_index);
                sample != report_indices.end())
                report_inputs[static_cast<std::size_t>(sample - report_indices.begin())] = input;
            inputs.push_back(std::move(input));
        }

        const auto graph_batch = global_dfg->build_functions(inputs);
        ASSERT_TRUE(graph_batch) << graph_batch.error().message;
        ASSERT_EQ(graph_batch->size(), inputs.size());
        published_function_count += graph_batch->size();
        for (const auto& graph : *graph_batch) {
            ASSERT_TRUE(graph);
            published_call_count += graph->call_boundaries.size();
            ASSERT_GE(graph->function.entry.offset, first_entry);
            const auto delta = graph->function.entry.offset - first_entry;
            ASSERT_EQ(delta % entry_stride, 0U);
            const auto function_index = static_cast<std::size_t>(delta / entry_stride);
            if (const auto sample = std::ranges::find(report_indices, function_index);
                sample != report_indices.end())
                report_graphs[static_cast<std::size_t>(sample - report_indices.begin())] = graph;
        }
        batch_begin = batch_end;
    }
    std::clog << "[200k inventory] published " << published_function_count << " function graphs and "
              << published_call_count << " direct call boundaries\n" << std::flush;
    EXPECT_EQ(published_function_count, function_count);
    EXPECT_EQ(published_call_count, expected_call_count);
    EXPECT_EQ(scale_body_store->record_count(), function_count);
    const auto graph_phase_peak = graph_phase_sampler.stop_and_snapshot();
    const auto graph_phase_samples = graph_phase_sampler.sample_count();
    const auto semantic_phase_before = read_process_memory_sample();
    ASSERT_TRUE(semantic_phase_before);
    ASSERT_GT(graph_phase_samples, 0U);
    ASSERT_GE(graph_phase_peak.private_bytes, graph_phase_before->private_bytes);
    ASSERT_GE(graph_phase_peak.working_set_bytes, graph_phase_before->working_set_bytes);

    ClassRecoveryBuildPolicy policy;
    policy.maximum_functions = function_count;
    policy.query.maximum_visited_states = 1000000U;
    // Emit completed aggregate stages while the scale test is running so a slow whole-model phase is diagnosable.
    std::mutex stage_memory_samples_mutex;
    std::vector<CompletedStageMemorySample> stage_memory_samples;
    stage_memory_samples.reserve(64U);
    std::jthread progress_monitor([&spans, &stage_memory_samples_mutex, &stage_memory_samples](
                                      std::stop_token stop_token) {
        std::size_t observed_span_count{};
        const auto report_completed_stages = [&] {
            const auto captured = spans.snapshot_spans();
            while (observed_span_count < captured.size()) {
                const auto& completed = captured[observed_span_count++];
                if ((!completed.name.starts_with("class_recovery.") &&
                     !completed.name.starts_with("global_dfg.")) ||
                    completed.name.ends_with(".batch") || completed.duration_ms < 100.0)
                    continue;
                if (completed.name.starts_with("class_recovery.")) {
                    if (const auto sample = read_process_memory_sample()) {
                        std::lock_guard lock{stage_memory_samples_mutex};
                        stage_memory_samples.push_back(CompletedStageMemorySample{
                            completed.name, completed.duration_ms, sample->private_bytes, sample->working_set_bytes});
                    }
                }
                std::clog << "[200k inventory] " << completed.name << " completed in "
                          << completed.duration_ms << " ms (" << completed.outcome << ")\n" << std::flush;
            }
        };
        while (!stop_token.stop_requested()) {
            report_completed_stages();
            std::this_thread::sleep_for(std::chrono::milliseconds{250});
        }
        report_completed_stages();
    });
    ProcessMemoryPeakSampler semantic_phase_sampler;
    const auto semantic_build_started = std::chrono::steady_clock::now();
    std::clog << "[200k inventory] starting semantic model build\n" << std::flush;
    const auto model_result = semantic_service->build(*global_dfg, "scale-two-hundred-thousand-function-fanin-v2",
                                                       policy);
    progress_monitor.request_stop();
    progress_monitor.join();
    const auto semantic_build_finished = std::chrono::steady_clock::now();
    std::clog << "[200k inventory] semantic model build finished in "
              << std::chrono::duration_cast<std::chrono::milliseconds>(
                     semantic_build_finished - semantic_build_started).count()
              << " ms\n" << std::flush;
    const auto semantic_phase_peak = semantic_phase_sampler.stop_and_snapshot();
    const auto semantic_phase_samples = semantic_phase_sampler.sample_count();
    ASSERT_GT(semantic_phase_samples, 0U);
    ASSERT_GE(semantic_phase_peak.private_bytes, semantic_phase_before->private_bytes);
    ASSERT_GE(semantic_phase_peak.working_set_bytes, semantic_phase_before->working_set_bytes);
    ASSERT_TRUE(model_result) << model_result.error().message;
    EXPECT_EQ(std::ranges::count_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.service.graph_body_reload" ||
               span.name == "global_dfg.service.reload_function_body";
    }), 0) << "Bulk graph leases and call-boundary queries report aggregate stages; their per-body reload spans "
             "must not multiply with the 200,000-function inventory.";
    EXPECT_EQ(spans.truncated_span_count(), 0U)
        << "Aggregate stage telemetry should keep the scale fixture below the bounded span-capture capacity.";
    const auto graph_handoff_span = std::ranges::find_if(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.compact_graph_handoff" && span.outcome == "ok";
    });
    ASSERT_NE(graph_handoff_span, spans.spans().end());
    const auto graph_projection_release_span = std::ranges::find_if(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.release_consumed_graph_projections";
    });
    ASSERT_NE(graph_projection_release_span, spans.spans().end());
    const auto read_integer_span_attribute = [](const auto& span, std::string_view key)
        -> std::optional<std::int64_t> {
        const auto attribute = std::ranges::find(span.attributes, key, &telemetry::Field::key);
        if (attribute == span.attributes.end())
            return std::nullopt;
        if (const auto* value = std::get_if<std::int64_t>(&attribute->value))
            return *value;
        return std::nullopt;
    };
    const auto symbolic_entry_port_span = std::ranges::find_if(spans.spans(), [](const auto& captured) {
        return captured.name == "class_recovery.index_symbolic_entry_ports";
    });
    ASSERT_NE(symbolic_entry_port_span, spans.spans().end());
    const auto identity_sort_span = std::ranges::find_if(spans.spans(), [](const auto& captured) {
        return captured.name == "class_recovery.sort_graph_node_identity_collision_handles";
    });
    ASSERT_NE(identity_sort_span, spans.spans().end());
    const auto identity_sort_duration_ms = identity_sort_span->duration_ms;
    const auto find_stage_duration_ms = [&](std::string_view name) -> std::optional<double> {
        const auto stage = std::ranges::find(spans.spans(), name, &telemetry::CapturedSpanRecord::name);
        if (stage == spans.spans().end())
            return std::nullopt;
        return stage->duration_ms;
    };
    struct StageDurationBound final {
        std::string_view name;
        double maximum_duration_ms;
    };
    constexpr std::array stage_duration_bounds{
        StageDurationBound{"class_recovery.discover_forwarded_abi_formals", 60'000.0},
        StageDurationBound{"class_recovery.resolve_pointer_call_inputs", 60'000.0},
        StageDurationBound{"class_recovery.classify_recursive_stack_activations", 60'000.0},
        StageDurationBound{"class_recovery.bind_call_boundaries", 60'000.0},
        StageDurationBound{"class_recovery.index_symbolic_entry_ports", 60'000.0},
        StageDurationBound{"class_recovery.merge_graph_and_entry_port_identity_anchors", 60'000.0},
        StageDurationBound{"class_recovery.compact_field_index", 60'000.0},
        StageDurationBound{"class_recovery.packed_value_projection", 60'000.0},
        StageDurationBound{"class_recovery.probe_virtual_table_metadata", 60'000.0},
        StageDurationBound{"class_recovery.index_memory_call_site_occurrences", 60'000.0},
        StageDurationBound{"class_recovery.project_field_memory_sources", 60'000.0},
        StageDurationBound{"class_recovery.field_projection", 60'000.0},
        StageDurationBound{"class_recovery.memory_state_projection", 60'000.0},
    };
    for (const auto& bound : stage_duration_bounds) {
        const auto duration_ms = find_stage_duration_ms(bound.name);
        ASSERT_TRUE(duration_ms.has_value()) << "Expected one completed aggregate stage span: " << bound.name;
        EXPECT_LT(*duration_ms, bound.maximum_duration_ms)
            << "The stage span likely retained the enclosing model-build lifetime: " << bound.name;
    }
    const auto memory_state_span = std::ranges::find(spans.spans(), "class_recovery.memory_state_projection",
                                                     &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(memory_state_span, spans.spans().end());
    const auto memory_target_skip = std::ranges::find(
        memory_state_span->attributes, "class_recovery.memory_state_projection.call_target_query_skipped",
        &telemetry::Field::key);
    ASSERT_NE(memory_target_skip, memory_state_span->attributes.end());
    const auto* skipped_memory_target_queries = std::get_if<bool>(&memory_target_skip->value);
    ASSERT_NE(skipped_memory_target_queries, nullptr);
    EXPECT_TRUE(*skipped_memory_target_queries)
        << "A memory-effect call-graph walk cannot affect a program with no memory LOAD fields.";
    const auto memory_target_query_count = read_integer_span_attribute(
        *memory_state_span, "class_recovery.memory_state_call_target_query_count");
    ASSERT_TRUE(memory_target_query_count.has_value());
    EXPECT_EQ(*memory_target_query_count, 0);
    const auto identity_anchor_prefix_count = read_integer_span_attribute(
        *identity_sort_span, "class_recovery.identity_collision_index.captured_anchor_prefix_count");
    const auto identity_prefix_tie_comparison_count = read_integer_span_attribute(
        *identity_sort_span, "class_recovery.identity_collision_index.exact_anchor_prefix_tie_comparison_count");
    const auto identity_prefix_scratch_bytes = read_integer_span_attribute(
        *identity_sort_span, "class_recovery.identity_collision_index.prefix_scratch_peak_bytes");
    ASSERT_TRUE(identity_anchor_prefix_count.has_value());
    ASSERT_TRUE(identity_prefix_tie_comparison_count.has_value());
    ASSERT_TRUE(identity_prefix_scratch_bytes.has_value());
    EXPECT_EQ(*identity_anchor_prefix_count,
              static_cast<std::int64_t>((*model_result)->statistics.operations_scanned +
                                        (*model_result)->statistics.values_scanned));
    EXPECT_EQ(*identity_prefix_scratch_bytes,
              *identity_anchor_prefix_count * static_cast<std::int64_t>(sizeof(std::uint64_t)));
    EXPECT_LT(identity_sort_duration_ms, 60'000.0)
        << "Sorting compact durable-node handles should not repeatedly reconstruct table views for every comparison.";
    const auto entry_only_input_fast_paths = read_integer_span_attribute(
        *symbolic_entry_port_span, "class_recovery.call_input_entry_only_fast_path_count");
    const auto global_dfg_input_resolver_calls = read_integer_span_attribute(
        *symbolic_entry_port_span, "class_recovery.call_input_global_dfg_resolver_call_count");
    ASSERT_TRUE(entry_only_input_fast_paths.has_value());
    ASSERT_TRUE(global_dfg_input_resolver_calls.has_value());
    EXPECT_EQ(*entry_only_input_fast_paths, static_cast<std::int64_t>(expected_call_count));
    EXPECT_EQ(*global_dfg_input_resolver_calls, 0)
        << "The untouched entry-register fan-in should be answered from the pinned detached CFG facts, without "
           "reloading each caller body for a full Global DFG query.";
    const auto estimated_projection_bytes = read_integer_span_attribute(
        *graph_handoff_span, "class_recovery.graph_handoff.estimated_projection_payload_bytes");
    const auto estimated_projection_string_bytes = read_integer_span_attribute(
        *graph_handoff_span, "class_recovery.graph_handoff.estimated_projection_string_payload_bytes");
    const auto projection_graph_manifest_bytes = read_integer_span_attribute(
        *graph_handoff_span, "class_recovery.graph_handoff.projection_graph_manifest_bytes");
    const auto projection_control_flow_bytes = read_integer_span_attribute(
        *graph_handoff_span, "class_recovery.graph_handoff.projection_control_flow_bytes");
    const auto projection_operation_bytes = read_integer_span_attribute(
        *graph_handoff_span, "class_recovery.graph_handoff.projection_operation_bytes");
    const auto projection_value_bytes = read_integer_span_attribute(
        *graph_handoff_span, "class_recovery.graph_handoff.projection_value_bytes");
    const auto projection_memory_access_bytes = read_integer_span_attribute(
        *graph_handoff_span, "class_recovery.graph_handoff.projection_memory_access_bytes");
    const auto projection_call_and_local_input_bytes = read_integer_span_attribute(
        *graph_handoff_span, "class_recovery.graph_handoff.projection_call_and_local_input_bytes");
    const auto projection_profile_and_guard_bytes = read_integer_span_attribute(
        *graph_handoff_span, "class_recovery.graph_handoff.projection_profile_and_guard_bytes");
    const auto projection_string_payload_bytes = read_integer_span_attribute(
        *graph_handoff_span, "class_recovery.graph_handoff.projection_string_payload_bytes");
    const auto pcode_storage_elided_operation_count = read_integer_span_attribute(
        *graph_handoff_span, "class_recovery.graph_handoff.pcode_storage_elided_operation_count");
    const auto pcode_input_storage_rows_elided = read_integer_span_attribute(
        *graph_handoff_span, "class_recovery.graph_handoff.pcode_input_storage_rows_elided");
    const auto pcode_output_storage_rows_elided = read_integer_span_attribute(
        *graph_handoff_span, "class_recovery.graph_handoff.pcode_output_storage_rows_elided");
    const auto pcode_input_storage_capacity_bytes_avoided = read_integer_span_attribute(
        *graph_handoff_span, "class_recovery.graph_handoff.pcode_input_storage_capacity_bytes_avoided");
    const auto machine_profile_function_count = read_integer_span_attribute(
        *graph_projection_release_span,
        "class_recovery.graph_projection_release.machine_profile_function_count");
    const auto machine_profile_unique_count = read_integer_span_attribute(
        *graph_projection_release_span,
        "class_recovery.graph_projection_release.machine_profile_unique_profile_count");
    const auto machine_profile_reused_count = read_integer_span_attribute(
        *graph_projection_release_span,
        "class_recovery.graph_projection_release.machine_profile_reused_profile_count");
    const auto machine_profile_graph_input_vector_bytes = read_integer_span_attribute(
        *graph_projection_release_span,
        "class_recovery.graph_projection_release.machine_profile_graph_input_vector_capacity_bytes");
    const auto machine_profile_unique_vector_bytes = read_integer_span_attribute(
        *graph_projection_release_span,
        "class_recovery.graph_projection_release.machine_profile_unique_vector_capacity_bytes");
    const auto machine_profile_duplicate_vector_bytes_avoided = read_integer_span_attribute(
        *graph_projection_release_span,
        "class_recovery.graph_projection_release.machine_profile_duplicate_vector_capacity_bytes_avoided");
    const auto machine_profile_collision_bypass_count = read_integer_span_attribute(
        *graph_projection_release_span,
        "class_recovery.graph_projection_release.machine_profile_collision_bucket_bypass_count");
    const auto machine_profile_retention_bypass_count = read_integer_span_attribute(
        *graph_projection_release_span,
        "class_recovery.graph_projection_release.machine_profile_retention_capacity_bypass_count");
    const auto machine_profile_interner_retained_capacity_bytes = read_integer_span_attribute(
        *graph_projection_release_span,
        "class_recovery.graph_projection_release.machine_profile_interner_retained_capacity_bytes");
    ASSERT_TRUE(estimated_projection_bytes.has_value());
    ASSERT_TRUE(estimated_projection_string_bytes.has_value());
    ASSERT_TRUE(projection_graph_manifest_bytes.has_value());
    ASSERT_TRUE(projection_control_flow_bytes.has_value());
    ASSERT_TRUE(projection_operation_bytes.has_value());
    ASSERT_TRUE(projection_value_bytes.has_value());
    ASSERT_TRUE(projection_memory_access_bytes.has_value());
    ASSERT_TRUE(projection_call_and_local_input_bytes.has_value());
    ASSERT_TRUE(projection_profile_and_guard_bytes.has_value());
    ASSERT_TRUE(projection_string_payload_bytes.has_value());
    EXPECT_EQ(*projection_string_payload_bytes, *estimated_projection_string_bytes);
    EXPECT_EQ(*projection_graph_manifest_bytes + *projection_control_flow_bytes + *projection_operation_bytes +
                  *projection_value_bytes + *projection_memory_access_bytes +
                  *projection_call_and_local_input_bytes + *projection_profile_and_guard_bytes +
                  *projection_string_payload_bytes,
              *estimated_projection_bytes);
    ASSERT_TRUE(pcode_storage_elided_operation_count.has_value());
    ASSERT_TRUE(pcode_input_storage_rows_elided.has_value());
    ASSERT_TRUE(pcode_output_storage_rows_elided.has_value());
    ASSERT_TRUE(pcode_input_storage_capacity_bytes_avoided.has_value());
    ASSERT_TRUE(machine_profile_function_count.has_value());
    ASSERT_TRUE(machine_profile_unique_count.has_value());
    ASSERT_TRUE(machine_profile_reused_count.has_value());
    ASSERT_TRUE(machine_profile_graph_input_vector_bytes.has_value());
    ASSERT_TRUE(machine_profile_unique_vector_bytes.has_value());
    ASSERT_TRUE(machine_profile_duplicate_vector_bytes_avoided.has_value());
    ASSERT_TRUE(machine_profile_collision_bypass_count.has_value());
    ASSERT_TRUE(machine_profile_retention_bypass_count.has_value());
    ASSERT_TRUE(machine_profile_interner_retained_capacity_bytes.has_value());
    EXPECT_GT(*pcode_storage_elided_operation_count, 0);
    EXPECT_GT(*pcode_input_storage_rows_elided, 0);
    EXPECT_GT(*pcode_output_storage_rows_elided, 0);
    EXPECT_GT(*pcode_input_storage_capacity_bytes_avoided, 0);
    EXPECT_EQ(*machine_profile_function_count, static_cast<std::int64_t>(function_count));
    EXPECT_EQ(*machine_profile_unique_count, 1)
        << "The repeated Windows x64 profile should have exactly one shared model payload.";
    EXPECT_EQ(*machine_profile_reused_count, static_cast<std::int64_t>(function_count - 1U));
    EXPECT_GT(*machine_profile_unique_vector_bytes, 0);
    EXPECT_GT(*machine_profile_duplicate_vector_bytes_avoided, 0);
    EXPECT_EQ(*machine_profile_graph_input_vector_bytes,
              *machine_profile_unique_vector_bytes + *machine_profile_duplicate_vector_bytes_avoided);
    EXPECT_EQ(*machine_profile_collision_bypass_count, 0);
    EXPECT_EQ(*machine_profile_retention_bypass_count, 0);
    EXPECT_GT(*machine_profile_interner_retained_capacity_bytes, 0);
    EXPECT_LE(*machine_profile_interner_retained_capacity_bytes, 8 * 1024 * 1024)
        << "Two profile-family interners each have a 4 MiB retention cap.";
    const auto& model = **model_result;
    std::ostringstream incomplete_summary;
    incomplete_summary << "functions=" << model.statistics.functions_scanned
                       << ", operations=" << model.statistics.operations_scanned
                       << ", values=" << model.statistics.values_scanned
                       << ", call-input-queries=" << model.statistics.call_input_queries
                       << ", symbolic-entry-ports=" << model.implicit_entry_ports.size()
                       << ", expected-operations=" << (caller_count * 2U + 2U)
                       << ", relations=" << model.relations.size() << ", contexts=" << model.contexts.size()
                       << ", frontiers=" << model.frontiers.size() << ";";
    for (const auto& frontier : model.frontiers | std::views::take(8U))
        incomplete_summary << "\n" << frontier.reason << ": " << frontier.explanation;
    ASSERT_TRUE(model.complete)
        << "The 200,000-function inventory must complete under the plan's default work limits: "
        << incomplete_summary.str();
    EXPECT_EQ(model.functions.size(), function_count);
    ASSERT_TRUE(model.functions.is_backed());
    EXPECT_TRUE(model.functions.is_paged_backed())
        << "The function manifest rows and identity text must use bounded page-backed storage at the 200k tier.";
    EXPECT_EQ(model.functions.capacity(), 0U)
        << "Publishing the function directory must release its mutable fixed-row capacity.";
    EXPECT_GT(model.functions.backed_bytes(), 0U);
    EXPECT_EQ(model.functions.calling_convention_profile_count(), 1U)
        << "All functions with the same ABI contract share one model-local profile payload.";
    EXPECT_EQ(model.statistics.functions_scanned, function_count);
    EXPECT_EQ(model.statistics.operations_scanned, caller_count * 2U + 2U);
    EXPECT_EQ(model.statistics.call_input_queries, expected_call_count);
    EXPECT_EQ(model.implicit_entry_ports.size(), expected_call_count)
        << "Each untouched caller RCX slice must receive one demand-created semantic input port.";
    EXPECT_TRUE(model.implicit_entry_ports.is_paged_backed())
        << "The high-fan-in symbolic source facts must live in the bounded page cache.";
    EXPECT_EQ(model.implicit_entry_ports.capacity(), 0U)
        << "Publishing the symbolic-port facts must release the ordinary resident row vector.";
    EXPECT_EQ(model.implicit_entry_ports.backed_bytes(),
              expected_call_count * sizeof(SemanticImplicitEntryPortFact));
    for (const auto port_index : std::array<std::size_t, 3U>{0U, expected_call_count / 2U,
                                                             expected_call_count - 1U}) {
        const auto port = model.implicit_entry_ports.read(port_index);
        ASSERT_TRUE(port) << port.error().message;
        EXPECT_EQ(semantic_implicit_entry_port_storage(model, port->occurrence_index),
                  std::optional<StorageLocation>{storage("register", 0x08U, 8U)});
    }
    const auto symbolic_port_page_stats = model.implicit_entry_ports.page_store_statistics();
    ASSERT_TRUE(symbolic_port_page_stats);
    EXPECT_GT(symbolic_port_page_stats->page_loads, 0U);
    EXPECT_TRUE(model.fields.empty()) << "This scale fixture measures ABI forwarding, not fabricated memory fields.";

    const auto handler_manifest = std::ranges::find(
        model.functions, report_inputs[2U]->function.key, &SemanticFunctionManifest::function);
    ASSERT_NE(handler_manifest, model.functions.end());
    for (const auto sample_index : std::array<std::size_t, 3U>{0U, 1U, 2U}) {
        ASSERT_TRUE(report_inputs[sample_index].has_value());
        const auto manifest = std::ranges::find(
            model.functions, report_inputs[sample_index]->function.key, &SemanticFunctionManifest::function);
        ASSERT_NE(manifest, model.functions.end());
        ASSERT_TRUE(manifest->calling_convention_profile)
            << "Machine profile ownership transfer must preserve the durable ABI manifest.";
        EXPECT_EQ(*manifest->calling_convention_profile, profile)
            << "The manifest must retain the exact profile after its graph projection is released.";
    }
    const auto handler_function_index = static_cast<std::uint32_t>(handler_manifest - model.functions.begin());
    const auto handler_rcx_value = std::ranges::find_if(report_graphs[2U]->values, [](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::local_entry &&
               value.storage == std::optional<StorageLocation>{storage("register", 0x08U, 8U)};
    });
    ASSERT_NE(handler_rcx_value, report_graphs[2U]->values.end());
    const auto handler_rcx_occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& item) {
        return item.function_index == handler_function_index && item.kind == SemanticNodeKind::value &&
               item.local_id == handler_rcx_value->id;
    });
    ASSERT_NE(handler_rcx_occurrence, model.occurrences.end());
    const auto handler_rcx_occurrence_id =
        static_cast<std::uint32_t>(handler_rcx_occurrence - model.occurrences.begin());

    std::vector<std::uint8_t> seen_contexts(model.contexts.size(), 0U);
    std::vector<std::uint8_t> seen_boundaries(model.occurrences.size(), 0U);
    std::size_t incoming_argument_count{};
    std::size_t distinct_context_count{};
    std::size_t distinct_boundary_count{};
    for (const auto& relation : model.relations) {
        if (relation.kind != SemanticRelationKind::call_argument)
            continue;
        ++incoming_argument_count;
        EXPECT_EQ(relation.destination_occurrence, handler_rcx_occurrence_id)
            << "Every caller's RCX relation must terminate at the one shared handler entry value.";
        ASSERT_LT(relation.source_occurrence, model.occurrences.size());
        EXPECT_EQ(model.occurrences[relation.source_occurrence].kind, SemanticNodeKind::implicit_entry_port);
        EXPECT_EQ(semantic_implicit_entry_port_storage(model, relation.source_occurrence),
                  std::optional<StorageLocation>{storage("register", 0x08U, 8U)});
        ASSERT_TRUE(relation.boundary_occurrence.has_value());
        ASSERT_LT(*relation.boundary_occurrence, model.occurrences.size());
        ASSERT_LT(relation.context_id, model.contexts.size());
        if (seen_boundaries[*relation.boundary_occurrence] == 0U) {
            seen_boundaries[*relation.boundary_occurrence] = 1U;
            ++distinct_boundary_count;
        }
        if (seen_contexts[relation.context_id] == 0U) {
            seen_contexts[relation.context_id] = 1U;
            ++distinct_context_count;
        }
    }
    EXPECT_EQ(incoming_argument_count, expected_call_count);
    EXPECT_EQ(distinct_boundary_count, expected_call_count)
        << "Each caller must retain a separate static call boundary in the handler fan-in.";
    EXPECT_EQ(distinct_context_count, expected_call_count)
        << "Each static callsite must retain its own invocation context at the shared handler entry.";
    const auto tail_page = semantic_service->query_relations(
        model, handler_rcx_occurrence_id, SemanticRelationKind::call_argument,
        SemanticQueryPage{expected_call_count - 16U, 16U});
    ASSERT_TRUE(tail_page) << tail_page.error().message;
    EXPECT_EQ(tail_page->total_count, expected_call_count);
    ASSERT_EQ(tail_page->rows.size(), 16U);
    EXPECT_TRUE(std::ranges::all_of(tail_page->rows, [&](const SemanticRelationFact& relation) {
        return relation.destination_occurrence == handler_rcx_occurrence_id && relation.boundary_occurrence &&
               relation.context_id < model.contexts.size();
    }));

    std::vector<SemanticReportFunction> report_functions;
    report_functions.reserve(3U);
    for (std::size_t sample_index = 0U; sample_index < report_indices.size(); ++sample_index) {
        ASSERT_TRUE(report_inputs[sample_index].has_value());
        ASSERT_TRUE(report_graphs[sample_index]);
        const auto selected_index = report_indices[sample_index];
        report_functions.push_back(SemanticReportFunction{
            std::move(*report_inputs[sample_index]), report_graphs[sample_index],
            selected_index == 0U ? "// Caller 0: forwards its untouched symbolic RCX input to the shared handler."
            : selected_index == middle_index ? "// Middle caller: contributes an independent context at the shared handler."
                                             : "// Shared handler: reads RCX and returns the value through RAX."});
    }
    // The caller's untouched RCX source is represented only by the semantic input-port fact, not a fabricated graph
    // value. Anchor the raw DFG traversal at caller 0's RETURN constant so its local forward edge stays inexpensive;
    // a complete empty backward slice is correct for a source-less constant. The semantic relation graph and
    // assertions below show every symbolic-port-to-handler binding.
    GlobalDfgQueryPolicy report_query_policy;
    report_query_policy.maximum_visited_states = 64U;
    const auto caller_return = std::ranges::find_if(report_graphs[0U]->operations, [](const GlobalDfgOperation& op) {
        return op.low_pcode.opcode == PcodeOpcode::return_op && op.inputs.size() == 1U;
    });
    ASSERT_NE(caller_return, report_graphs[0U]->operations.end());
    const auto caller_return_value = std::ranges::find(
        report_graphs[0U]->values, caller_return->inputs.front(), &GlobalDfgValue::id);
    ASSERT_NE(caller_return_value, report_graphs[0U]->values.end());
    const GlobalDfgSliceOrigin report_traversal_origin{
        report_graphs[0U]->function, caller_return_value->id, false, report_graphs[0U]->graph_version};
    const auto report_phase_before = read_process_memory_sample();
    ASSERT_TRUE(report_phase_before);
    ProcessMemoryPeakSampler report_phase_sampler;
    verify_semantic_reports(
        *global_dfg, "TwoHundredThousandFunctionInventoryKeepsPerCallContexts",
        "A 200,000-function program contains 199,999 callers that pass an untouched RCX input to one shared handler. "
        "The semantic index must materialize the demanded caller-entry slices without adding Low P-code COPY rows. "
        "The "
        "test checks the default whole-program function tier, exact Low P-code operation coverage, per-call argument "
        "facts, and distinct invocation contexts without conflating inventory scale with extreme call depth. The "
        "reports show two caller graphs and the handler while their semantic summary records whole-model counts. The "
        "raw DFG traversal starts at caller 0's RETURN constant: its backward slice is complete and source-less, "
        "while the forward diagram shows the local return edge. The semantic relation graph shows the symbolic "
        "caller sources and exact assertions cover all 199,999 bindings.",
        report_functions, model,
        {"Exactly 200,000 function graphs are scanned in one model generation.",
         "The 199,999 direct calls each retain a caller-to-handler RCX argument relation.",
         "Invocation context remains callsite-specific across the shared handler's full fan-in.",
         "No caller or handler performs a LOAD or STORE, so the fixture emits no field observation."},
        {},
        {"The 199,999 call boundaries collapse into one shared invocation context.",
         "Functions are counted without publishing their Low P-code operations and call records."},
        {},
        {report_traversal_origin},
        {"The semantic relation graph shows symbolic caller-entry ports connected to one shared callee RCX value. "
         "The full 199,999-way fan-in is covered by exact relation and context counts."},
        128U, {}, false, {}, report_query_policy);

    const auto report_phase_peak = report_phase_sampler.stop_and_snapshot();
    const auto report_phase_samples = report_phase_sampler.sample_count();
    ASSERT_GT(report_phase_samples, 0U);
    ASSERT_GE(report_phase_peak.private_bytes, report_phase_before->private_bytes);
    ASSERT_GE(report_phase_peak.working_set_bytes, report_phase_before->working_set_bytes);

    const auto report_phase_private_delta = report_phase_peak.private_bytes - report_phase_before->private_bytes;
    const auto report_phase_working_delta = report_phase_peak.working_set_bytes - report_phase_before->working_set_bytes;
    std::map<std::string, std::uint64_t, std::less<>> captured_span_name_counts;
    for (const auto& captured_span : spans.spans())
        ++captured_span_name_counts[captured_span.name];
    std::vector<std::pair<std::string, std::uint64_t>> captured_span_frequencies;
    captured_span_frequencies.reserve(captured_span_name_counts.size());
    for (const auto& [name, count] : captured_span_name_counts)
        captured_span_frequencies.emplace_back(name, count);
    std::ranges::sort(captured_span_frequencies, [](const auto& left, const auto& right) {
        if (left.second != right.second)
            return left.second > right.second;
        return left.first < right.first;
    });
    std::clog << "[200k inventory] memory high-water samples: graph=" << graph_phase_peak.private_bytes
              << " B private/" << graph_phase_peak.working_set_bytes << " B working set, semantic="
              << semantic_phase_peak.private_bytes << " B private/" << semantic_phase_peak.working_set_bytes
              << " B working set, reports=" << report_phase_peak.private_bytes << " B private/"
              << report_phase_peak.working_set_bytes << " B working set\n"
              << "[200k inventory] telemetry capture: spans=" << spans.spans().size() << "/+"
              << spans.truncated_span_count() << ", required_logs=" << logs.logs().size() << "/+"
              << logs.truncated_log_count() << ", events=" << logs.span_events().size() << "/+"
              << logs.truncated_span_event_count() << "\n"
              << "[200k inventory] most common retained span names:" << std::flush;
    for (const auto& [name, count] : captured_span_frequencies | std::views::take(16U))
        std::clog << " " << name << "=" << count;
    std::clog << "\n"
              << std::flush;

    // Keep environment-dependent resource numbers in the build tree instead of the checked-in semantic golden.
    const std::filesystem::path performance_directory =
        std::filesystem::path{RECODE_CLASS_RECOVERY_REPORT_PATH} / "performance";
    std::filesystem::create_directories(performance_directory);
    const auto performance_path = performance_directory / "TwoHundredThousandFunctionInventory.performance.md";
    std::ofstream performance_report{performance_path, std::ios::binary | std::ios::trunc};
    ASSERT_TRUE(performance_report.good()) << "Could not create " << performance_path.string();
    performance_report << "# 200,000-function Program Semantic Model memory measurement\n\n"
                       << "This generated build artifact records live process samples for one focused stress run. "
                          "Values are machine-dependent and are not golden snapshots.\n\n"
                       << "| Phase | Baseline private | Peak private | Private delta | Baseline working set | "
                          "Peak working set | Working set delta | Samples |\n"
                       << "|---|---:|---:|---:|---:|---:|---:|---:|\n"
                       << "| Global DFG function publication | " << graph_phase_before->private_bytes << " | "
                       << graph_phase_peak.private_bytes << " | "
                       << graph_phase_peak.private_bytes - graph_phase_before->private_bytes << " | "
                       << graph_phase_before->working_set_bytes << " | " << graph_phase_peak.working_set_bytes
                       << " | " << graph_phase_peak.working_set_bytes - graph_phase_before->working_set_bytes << " | "
                       << graph_phase_samples << " |\n"
                       << "| Semantic model build | " << semantic_phase_before->private_bytes << " | "
                       << semantic_phase_peak.private_bytes << " | "
                       << semantic_phase_peak.private_bytes - semantic_phase_before->private_bytes << " | "
                       << semantic_phase_before->working_set_bytes << " | " << semantic_phase_peak.working_set_bytes
                       << " | " << semantic_phase_peak.working_set_bytes - semantic_phase_before->working_set_bytes
                       << " | " << semantic_phase_samples << " |\n"
                       << "| Semantic and DFG report generation | " << report_phase_before->private_bytes << " | "
                       << report_phase_peak.private_bytes << " | " << report_phase_private_delta << " | "
                       << report_phase_before->working_set_bytes << " | " << report_phase_peak.working_set_bytes
                       << " | " << report_phase_working_delta << " | " << report_phase_samples << " |\n\n"
                       << "Sampling interval per phase: 25 ms. Values are total process counters; the delta is a "
                          "sampled high-water increase from the phase baseline, not an allocator-exact stage size.\n\n"
                       << "| Body-store metric | Result |\n|---|---:|\n"
                       << "| Encoded function records | " << scale_body_store->record_count() << " |\n"
                       << "| Encoded body bytes | " << scale_body_store->encoded_byte_count() << " |\n\n"
                       << "| Conservative pre-intern projection budget upper bound | Bytes |\n|---|---:|\n"
                       << "| Rows, nested vectors, and strings; profiles assumed unique per function | "
                       << *estimated_projection_bytes << " |\n"
                       << "| Graph header, identity, and source manifest | " << *projection_graph_manifest_bytes
                       << " |\n"
                       << "| CFG blocks, instructions, and edges | " << *projection_control_flow_bytes << " |\n"
                       << "| Operations, SSA operand IDs, and retained P-code storage | "
                       << *projection_operation_bytes << " |\n"
                       << "| SSA values and PHI inputs | " << *projection_value_bytes << " |\n"
                       << "| Memory accesses and may-reach lists | " << *projection_memory_access_bytes << " |\n"
                       << "| Calls and local input reads | " << *projection_call_and_local_input_bytes << " |\n"
                       << "| Per-function effect/ABI profile upper bound and guard-map rows | "
                       << *projection_profile_and_guard_bytes << " |\n"
                       << "| Copied string contents | " << *projection_string_payload_bytes << " |\n\n"
                       << "| P-code storage compaction metric | Result |\n|---|---:|\n"
                       << "| Operations with exact SSA-backed storage | " << *pcode_storage_elided_operation_count
                       << " |\n"
                       << "| Input storage rows omitted | " << *pcode_input_storage_rows_elided << " |\n"
                       << "| Output storage rows omitted | " << *pcode_output_storage_rows_elided << " |\n"
                       << "| Input storage vector capacity avoided (bytes) | "
                       << *pcode_input_storage_capacity_bytes_avoided << " |\n\n"
                       << "| Machine-profile transfer metric | Result |\n|---|---:|\n"
                       << "| Function manifests receiving transferred profiles | "
                       << *machine_profile_function_count << " |\n"
                       << "| Unique shared profile payloads | " << *machine_profile_unique_count << " |\n"
                       << "| Manifests reusing an existing profile payload | " << *machine_profile_reused_count
                       << " |\n"
                       << "| Per-function graph profile vector capacity (bytes) | "
                       << *machine_profile_graph_input_vector_bytes << " |\n"
                       << "| Unique retained profile vector capacity (bytes) | " << *machine_profile_unique_vector_bytes
                       << " |\n"
                       << "| Duplicate profile vector capacity removed (bytes) | "
                       << *machine_profile_duplicate_vector_bytes_avoided << " |\n"
                       << "| Collision-bucket bypasses | " << *machine_profile_collision_bypass_count << " |\n\n"
                       << "| Durable node identity sort metric | Result |\n|---|---:|\n"
                       << "| Sort duration (ms) | " << identity_sort_duration_ms << " |\n"
                       << "| Stable anchor prefixes captured | " << *identity_anchor_prefix_count << " |\n"
                       << "| Exact string comparisons after prefix ties | "
                       << *identity_prefix_tie_comparison_count << " |\n"
                       << "| Temporary prefix-array capacity (bytes) | " << *identity_prefix_scratch_bytes << " |\n\n"
                        << "| Function-manifest storage metric | Result |\n|---|---:|\n"
                        << "| Function rows | " << model.functions.size() << " |\n"
                        << "| Row and flat-text bytes on bounded backing | " << model.functions.backed_bytes()
                        << " |\n"
                        << "| Total compact manifest payload bytes | " << model.functions.payload_bytes() << " |\n"
                        << "| Estimated manifest profile directory resident bytes | "
                        << model.functions.profile_resident_bytes() << " |\n"
                        << "| Total manifest resident capacity estimate after spill | "
                        << model.functions.resident_capacity_bytes() << " |\n"
                        << "| Unique ABI profiles | " << model.functions.calling_convention_profile_count() << " |\n"
                        << "| Unique machine-effect profiles | " << model.functions.machine_effect_profile_count()
                        << " |\n\n"
                       << "The graph-projection estimate excludes allocator slack and shared typed-guard payload; it is "
                          "a tracked payload estimate, not an RSS attribution.\n\n"
                       << "Test-only telemetry capture is independently capped at 4,096 rows per family; omitted "
                          "counts are shown explicitly.\n\n"
                       << "| Captured telemetry family | Retained | Omitted |\n|---|---:|---:|\n"
                       << "| Completed spans | " << spans.spans().size() << " | " << spans.truncated_span_count()
                       << " |\n"
                       << "| Required logs | " << logs.logs().size() << " | " << logs.truncated_log_count()
                       << " |\n"
                       << "| Typed events | " << logs.span_events().size() << " | "
                       << logs.truncated_span_event_count() << " |\n\n"
                       << "| Span name in retained sample | Count |\n|---|---:|\n";
    for (const auto& [name, count] : captured_span_frequencies | std::views::take(16U))
        performance_report << "| `" << name << "` | " << count << " |\n";
    performance_report << "\n| Semantic model count | Result |\n|---|---:|\n"
                       << "| Functions | " << model.functions.size() << " |\n"
                       << "| Occurrences | " << model.occurrences.size() << " |\n"
                       << "| Relations | " << model.relations.size() << " |\n"
                       << "| Contexts | " << model.contexts.size() << " |\n"
                       << "| Implicit entry ports | " << model.implicit_entry_ports.size() << " |\n"
                       << "| Resolved call-input requests | " << model.statistics.call_input_queries << " |\n"
                       << "| Exact entry-only local proofs | " << *entry_only_input_fast_paths << " |\n"
                       << "| Global DFG call-input resolver invocations | "
                       << *global_dfg_input_resolver_calls << " |\n";
    {
        std::lock_guard lock{stage_memory_samples_mutex};
        std::ranges::sort(stage_memory_samples, [](const auto& left, const auto& right) {
            if (left.working_set_bytes != right.working_set_bytes)
                return left.working_set_bytes > right.working_set_bytes;
            return left.stage_name < right.stage_name;
        });
        performance_report << "\n## Memory observed after completed long stages\n\n"
                           << "These point samples are captured shortly after each selected span ends; they do not "
                              "represent that stage's peak memory.\n\n"
                           << "| Stage | Duration (ms) | Private bytes | Working set bytes |\n"
                           << "|---|---:|---:|---:|\n";
        for (const auto& sample : stage_memory_samples | std::views::take(24U))
            performance_report << "| `" << sample.stage_name << "` | " << sample.duration_ms << " | "
                               << sample.private_bytes << " | " << sample.working_set_bytes << " |\n";
    }
    const auto resident_table_bytes = []<typename Table>(const Table& table) -> std::uint64_t {
        if constexpr (requires { table.resident_capacity_bytes(); }) {
            return static_cast<std::uint64_t>(table.resident_capacity_bytes());
        } else if constexpr (requires { typename Table::value_type; table.capacity(); }) {
            if (table.capacity() > std::numeric_limits<std::uint64_t>::max() / sizeof(typename Table::value_type))
                return std::numeric_limits<std::uint64_t>::max();
            return static_cast<std::uint64_t>(table.capacity()) * sizeof(typename Table::value_type);
        } else {
            return 0U;
        }
    };
    const auto backed_table_bytes = []<typename Table>(const Table& table) -> std::uint64_t {
        if constexpr (requires { table.backed_bytes(); })
            return static_cast<std::uint64_t>(table.backed_bytes());
        else
            return 0U;
    };
    const std::vector<std::tuple<std::string_view, std::uint64_t, std::uint64_t>> table_storage{
        {"functions", resident_table_bytes(model.functions), backed_table_bytes(model.functions)},
        {"source_body_ranges", resident_table_bytes(model.source_body_ranges),
         backed_table_bytes(model.source_body_ranges)},
        {"occurrences", resident_table_bytes(model.occurrences), backed_table_bytes(model.occurrences)},
        {"implicit_entry_ports", resident_table_bytes(model.implicit_entry_ports),
         backed_table_bytes(model.implicit_entry_ports)},
        {"cfg_edge_identities", resident_table_bytes(model.cfg_edge_identities),
         backed_table_bytes(model.cfg_edge_identities)},
        {"global_storage_identities", resident_table_bytes(model.global_storage_identities),
         backed_table_bytes(model.global_storage_identities)},
        {"exact_value_groups", resident_table_bytes(model.exact_value_groups),
         backed_table_bytes(model.exact_value_groups)},
        {"exact_value_group_members", resident_table_bytes(model.exact_value_group_members),
         backed_table_bytes(model.exact_value_group_members)},
        {"semantic_domains", resident_table_bytes(model.semantic_domains), backed_table_bytes(model.semantic_domains)},
        {"semantic_domain_members", resident_table_bytes(model.semantic_domain_members),
         backed_table_bytes(model.semantic_domain_members)},
        {"semantic_domain_rules", resident_table_bytes(model.semantic_domain_rules),
         backed_table_bytes(model.semantic_domain_rules)},
        {"tag_assignments", resident_table_bytes(model.tag_assignments), backed_table_bytes(model.tag_assignments)},
        {"object_groups", resident_table_bytes(model.object_groups), backed_table_bytes(model.object_groups)},
        {"abstract_regions", resident_table_bytes(model.abstract_regions), backed_table_bytes(model.abstract_regions)},
        {"observed_layout_shapes", resident_table_bytes(model.observed_layout_shapes),
         backed_table_bytes(model.observed_layout_shapes)},
        {"fields", resident_table_bytes(model.fields), backed_table_bytes(model.fields)},
        {"memory_state_facts", resident_table_bytes(model.memory_state_facts),
         backed_table_bytes(model.memory_state_facts)},
        {"points_to_facts", resident_table_bytes(model.points_to_facts), backed_table_bytes(model.points_to_facts)},
        {"points_to_support_occurrences", resident_table_bytes(model.points_to_support_occurrences),
         backed_table_bytes(model.points_to_support_occurrences)},
        {"escape_facts", resident_table_bytes(model.escape_facts), backed_table_bytes(model.escape_facts)},
        {"pending_dependencies", resident_table_bytes(model.pending_dependencies),
         backed_table_bytes(model.pending_dependencies)},
        {"relations", resident_table_bytes(model.relations), backed_table_bytes(model.relations)},
        {"machine_data_reads", resident_table_bytes(model.machine_data_reads),
         backed_table_bytes(model.machine_data_reads)},
        {"indirect_call_targets", resident_table_bytes(model.indirect_call_targets),
         backed_table_bytes(model.indirect_call_targets)},
        {"virtual_table_metadata", resident_table_bytes(model.virtual_table_metadata),
         backed_table_bytes(model.virtual_table_metadata)},
        {"type_evidence", resident_table_bytes(model.type_evidence), backed_table_bytes(model.type_evidence)},
        {"use_observations", resident_table_bytes(model.use_observations),
         backed_table_bytes(model.use_observations)},
        {"contexts", resident_table_bytes(model.contexts), backed_table_bytes(model.contexts)},
        {"frontiers", resident_table_bytes(model.frontiers), backed_table_bytes(model.frontiers)},
        {"query_relations_by_occurrence", resident_table_bytes(model.query_index.relations_by_occurrence),
         backed_table_bytes(model.query_index.relations_by_occurrence)},
        {"query_call_bindings_by_context", resident_table_bytes(model.query_index.call_bindings_by_context),
         backed_table_bytes(model.query_index.call_bindings_by_context)},
        {"query_fields_by_occurrence", resident_table_bytes(model.query_index.fields_by_occurrence),
         backed_table_bytes(model.query_index.fields_by_occurrence)},
        {"query_fields_by_owner", resident_table_bytes(model.query_index.fields_by_owner_group),
         backed_table_bytes(model.query_index.fields_by_owner_group)},
        {"query_memory_state_by_occurrence", resident_table_bytes(model.query_index.memory_state_facts_by_occurrence),
         backed_table_bytes(model.query_index.memory_state_facts_by_occurrence)},
        {"query_points_to_by_occurrence", resident_table_bytes(model.query_index.points_to_facts_by_occurrence),
         backed_table_bytes(model.query_index.points_to_facts_by_occurrence)},
        {"query_escapes_by_occurrence", resident_table_bytes(model.query_index.escape_facts_by_occurrence),
         backed_table_bytes(model.query_index.escape_facts_by_occurrence)},
        {"query_type_evidence_by_occurrence", resident_table_bytes(model.query_index.type_evidence_by_occurrence),
         backed_table_bytes(model.query_index.type_evidence_by_occurrence)},
        {"query_use_observations_by_occurrence",
         resident_table_bytes(model.query_index.use_observations_by_occurrence),
         backed_table_bytes(model.query_index.use_observations_by_occurrence)},
        {"query_frontiers_by_occurrence", resident_table_bytes(model.query_index.frontiers_by_occurrence),
         backed_table_bytes(model.query_index.frontiers_by_occurrence)},
        {"query_object_groups_by_root", resident_table_bytes(model.query_index.object_groups_by_root),
         backed_table_bytes(model.query_index.object_groups_by_root)},
        {"query_machine_reads_by_occurrence", resident_table_bytes(model.query_index.machine_data_reads_by_occurrence),
         backed_table_bytes(model.query_index.machine_data_reads_by_occurrence)},
        {"query_indirect_targets_by_occurrence",
         resident_table_bytes(model.query_index.indirect_call_targets_by_occurrence),
         backed_table_bytes(model.query_index.indirect_call_targets_by_occurrence)},
        {"query_virtual_metadata_by_occurrence",
         resident_table_bytes(model.query_index.virtual_table_metadata_by_occurrence),
         backed_table_bytes(model.query_index.virtual_table_metadata_by_occurrence)},
        {"query_stable_node_directory", resident_table_bytes(model.query_index.stable_node_index_rows),
         backed_table_bytes(model.query_index.stable_node_index_rows)},
        {"query_stable_cfg_directory", resident_table_bytes(model.query_index.stable_cfg_edge_index_rows),
         backed_table_bytes(model.query_index.stable_cfg_edge_index_rows)},
        {"query_stable_global_storage_directory",
         resident_table_bytes(model.query_index.stable_global_storage_index_rows),
         backed_table_bytes(model.query_index.stable_global_storage_index_rows)},
    };
    performance_report << "\n## Semantic table payload accounting\n\n"
                       << "These table APIs report vector capacity or encoded backing payload; they exclude STL "
                          "allocator metadata and any nested allocations not represented by the owning table API.\n\n"
                       << "| Table family | Resident payload capacity | Backed payload bytes |\n"
                       << "|---|---:|---:|\n";
    for (const auto& [name, resident_bytes, backed_bytes] : table_storage)
        performance_report << "| " << name << " | " << resident_bytes << " | " << backed_bytes << " |\n";
    performance_report.flush();
    ASSERT_TRUE(performance_report.good()) << "Could not flush " << performance_path.string();
}

/// Verifies the S1.16 negative oracle: identical measured shapes can be shared without asserting one nominal type.
/// The test checks explicit Win64 machine accesses first, then pins each semantic field to its source P-code node;
/// this prevents a report or recovered shape from passing by matching only aggregate field counts.
TEST(ClassRecoveryStress, SameLayoutDifferentTypesRemainSeparateInterpretations) {
    constexpr std::uint64_t left_entry = 0xA41000U;
    constexpr std::uint64_t right_entry = 0xA41100U;
    constexpr std::uint64_t field_read_ordinal = 1U;
    const std::string left_name{"same_shape_left_reader"};
    const std::string right_name{"same_shape_right_reader"};
    auto left_input = same_shape_reader(left_name, left_entry);
    auto right_input = same_shape_reader(right_name, right_entry);
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;
    left_input.calling_convention_profile = profile;
    right_input.calling_convention_profile = profile;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto left_graph_result = global_dfg->build_function(left_input);
    ASSERT_TRUE(left_graph_result) << left_graph_result.error().message;
    const auto right_graph_result = global_dfg->build_function(right_input);
    ASSERT_TRUE(right_graph_result) << right_graph_result.error().message;
    const auto left_graph = *left_graph_result;
    const auto right_graph = *right_graph_result;
    std::vector<SemanticReportFunction> report_functions{
        {left_input, left_graph,
         "struct LeftRecord { unsigned char reserved[0x20]; unsigned int observed; };\n"
         "unsigned int inspect_left(LeftRecord *p) { return p->observed; }"},
        {right_input, right_graph,
         "struct RightRecord { unsigned char reserved[0x20]; unsigned int observed; };\n"
         "unsigned int inspect_right(RightRecord *p) { return p->observed; }"},
    };

    FixtureOracleManifest manifest;
    manifest.case_id = "S1.16_same_layout_different_types";
    manifest.abi_profile_id = profile.id;
    manifest.pointer_width_bits = 64U;
    manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{left_input.function.key, Address{AddressSpaceId{"ram"}, left_entry},
                                   field_read_ordinal},
            4U, false, 0x20},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{right_input.function.key, Address{AddressSpaceId{"ram"}, right_entry},
                                   field_read_ordinal},
            4U, false, 0x20},
    };
    manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{left_input.function.key, Address{AddressSpaceId{"ram"}, left_entry},
                                   field_read_ordinal},
            0x20, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{right_input.function.key, Address{AddressSpaceId{"ram"}, right_entry},
                                   field_read_ordinal},
            0x20, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
    };

    const auto find_receiver = [](const GlobalDfgLocalGraph& graph) -> const GlobalDfgValue* {
        const auto found = std::ranges::find_if(graph.values, [](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::local_entry &&
                   value.storage == StorageLocation{"register", 0x08U, 8U};
        });
        return found == graph.values.end() ? nullptr : &*found;
    };
    const auto* left_receiver = find_receiver(*left_graph);
    const auto* right_receiver = find_receiver(*right_graph);
    ASSERT_NE(left_receiver, nullptr) << "The machine fixture must expose the actual first Win64 pointer slot.";
    ASSERT_NE(right_receiver, nullptr);
    manifest.relations = {
        FixtureExpectedRelation{
            FixtureNodeAnchor{left_input.function.key, SemanticNodeKind::value, left_receiver->id},
            FixtureNodeAnchor{right_input.function.key, SemanticNodeKind::value, right_receiver->id},
            SemanticRelationKind::same_type, FixtureOracleCertainty::must_not,
            SemanticEvidenceStrength::must, true},
        FixtureExpectedRelation{
            FixtureNodeAnchor{left_input.function.key, SemanticNodeKind::value, left_receiver->id},
            FixtureNodeAnchor{right_input.function.key, SemanticNodeKind::value, right_receiver->id},
            SemanticRelationKind::same_object, FixtureOracleCertainty::must_not,
            SemanticEvidenceStrength::must, true},
    };

    // Machine facts are a prerequisite: the independent oracle must confirm each exact four-byte read before the
    // semantic model is allowed to claim a shared shape or reject nominal unification.
    const auto oracle_graphs = oracle_function_graphs(report_functions);
    ASSERT_TRUE(verify_fixture_machine_manifest(manifest, oracle_graphs));
    const auto model_result = semantic_service->build(*global_dfg, manifest.case_id);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    verify_fixture_semantic_manifest(manifest, model, oracle_graphs);

    const auto field_for = [&](const FunctionKey& function) {
        return std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
            if (field.operation_occurrence >= model.occurrences.size())
                return false;
            const auto function_index = model.occurrences[field.operation_occurrence].function_index;
            return function_index < model.functions.size() && model.functions[function_index].function == function;
        });
    };
    const auto left_field = field_for(left_input.function.key);
    const auto right_field = field_for(right_input.function.key);
    ASSERT_NE(left_field, model.fields.end());
    ASSERT_NE(right_field, model.fields.end());
    ASSERT_NE(left_field->owner_group, right_field->owner_group)
        << "Equal offsets and widths are structural compatibility evidence, not one runtime object.";
    const auto& left_group = model.object_groups[left_field->owner_group];
    const auto& right_group = model.object_groups[right_field->owner_group];
    ASSERT_TRUE(left_group.observed_layout_shape);
    ASSERT_TRUE(right_group.observed_layout_shape);
    EXPECT_EQ(left_group.observed_layout_shape, right_group.observed_layout_shape)
        << "The index should still expose the reusable measured shape for downstream class/type analysis.";
    ASSERT_LT(*left_group.observed_layout_shape, model.observed_layout_shapes.size());
    const auto& shared_shape = model.observed_layout_shapes[*left_group.observed_layout_shape];
    EXPECT_EQ(shared_shape.fields.size(), 1U);
    EXPECT_EQ(shared_shape.object_groups, (std::vector<std::uint32_t>{left_field->owner_group,
                                                                      right_field->owner_group}));
    EXPECT_EQ(shared_shape.support_field_indexes.size(), 2U);

    verify_semantic_reports(
        *global_dfg, "SameLayoutDifferentTypesRemainSeparateInterpretations",
        "Two unrelated machine entry values have identical four-byte read layouts. The model may share their "
        "observed-shape candidate, but it must preserve separate object views and avoid nominal type or allocation "
        "equality without supporting evidence.",
        report_functions, model,
        {"The independent typed manifest confirms both Win64 readers perform a four-byte read at +0x20.",
         "Each field row is tied to the exact Low P-code operation that produced the raw memory access.",
         "Both object views share one deduplicated observed-layout shape with two provenance rows."},
        {"A downstream analyzer may use the shared shape as compatibility evidence."},
        {"Matching offsets and widths prove SameType.",
         "Separate function-entry values prove SameObject."});
}

/// Verifies S3.5 preserves tagged-pointer masking as a computed transformation, never as exact pointer identity.
/// The independent manifest anchors both memory operations and requires the pointee field to remain owned by the
/// transformed pointer view rather than flattening its +0x10 displacement into the wrapper object.
TEST(ClassRecoveryStress, TaggedPointerMaskKeepsBitMappingAndPointeeOwnerSeparate) {
    constexpr std::uint64_t entry = 0xA42000U;
    const std::string name{"tagged_pointer_reader"};
    auto input = tagged_pointer_reader(name, entry);
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;
    input.calling_convention_profile = profile;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    std::vector<SemanticReportFunction> report_functions{{
        input, graph,
        "struct TaggedOwner { unsigned long long tagged_child; };\n"
        "struct Child { unsigned int value_0x10; };\n"
        "unsigned int read_tagged(TaggedOwner *p) {\n"
        "    Child *child = (Child *)(p->tagged_child & ~0x7ULL);\n"
        "    return child->value_0x10;\n"
        "}"}};

    FixtureOracleManifest manifest;
    manifest.case_id = "S3.5_tagged_pointer_mask";
    manifest.abi_profile_id = profile.id;
    manifest.pointer_width_bits = 64U;
    manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 1U},
            8U, false, 0},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 4U},
            4U, false, 0x10},
    };
    manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 1U},
            0, 8U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 4U},
            0x10, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
    };
    manifest.frontiers = {
        FixtureExpectedFrontier{"opaque_address_root", input.function.key},
    };
    const auto value_for_storage = [&](const StorageLocation& location) -> const GlobalDfgValue* {
        const auto found = std::ranges::find_if(graph->values, [&](const GlobalDfgValue& candidate) {
            return candidate.storage == location;
        });
        return found == graph->values.end() ? nullptr : &*found;
    };
    const auto* tagged_value = value_for_storage(storage("unique", entry + 0x108U, 8U));
    const auto* untagged_value = value_for_storage(storage("unique", entry + 0x110U, 8U));
    ASSERT_NE(tagged_value, nullptr);
    ASSERT_NE(untagged_value, nullptr);
    const FixtureNodeAnchor tagged_anchor{input.function.key, SemanticNodeKind::value, tagged_value->id};
    const FixtureNodeAnchor untagged_anchor{input.function.key, SemanticNodeKind::value, untagged_value->id};
    manifest.relations = {
        FixtureExpectedRelation{tagged_anchor, untagged_anchor, SemanticRelationKind::exact_bits,
                                FixtureOracleCertainty::must, SemanticEvidenceStrength::must, false,
                                SemanticTransformationKind::mask, SemanticBitRange{3U, 64U},
                                SemanticBitRange{3U, 64U}},
        FixtureExpectedRelation{tagged_anchor, untagged_anchor, SemanticRelationKind::exact_bits,
                                FixtureOracleCertainty::must_not, SemanticEvidenceStrength::must, false,
                                std::nullopt, SemanticBitRange{0U, 64U}, SemanticBitRange{0U, 64U}},
    };
    const auto oracle_graphs = oracle_function_graphs(report_functions);
    ASSERT_TRUE(verify_fixture_machine_manifest(manifest, oracle_graphs));

    const auto model_result = semantic_service->build(*global_dfg, manifest.case_id);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    verify_fixture_semantic_manifest(manifest, model, oracle_graphs);
    const auto tagged_occurrence = fixture_occurrence(model, tagged_anchor);
    const auto untagged_occurrence = fixture_occurrence(model, untagged_anchor);
    ASSERT_TRUE(tagged_occurrence);
    ASSERT_TRUE(untagged_occurrence);
    const auto exact_identity = std::ranges::find_if(model.exact_value_groups, [&](const auto& group) {
        const auto members = semantic_exact_value_group_members(model, group);
        return std::ranges::find(members, *tagged_occurrence) != members.end() &&
               std::ranges::find(members, *untagged_occurrence) != members.end();
    });
    EXPECT_EQ(exact_identity, model.exact_value_groups.end())
        << "Clearing tag bits must not union the raw and transformed pointer into one exact-value class.";

    const auto slot_field = std::ranges::find_if(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0 && field.access_width_bytes == 8U;
    });
    const auto pointee_field = std::ranges::find_if(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x10 && field.access_width_bytes == 4U;
    });
    ASSERT_NE(slot_field, model.fields.end());
    ASSERT_NE(pointee_field, model.fields.end());
    EXPECT_NE(slot_field->owner_group, pointee_field->owner_group)
        << "The dereferenced child field is not an adjacent byte range in TaggedOwner.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == *untagged_occurrence &&
               evidence.kind == SemanticTypeKind::data_pointer;
    })) << "The transformed value may be used as a data pointer without claiming exact identity to tagged bits.";
    EXPECT_FALSE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == *tagged_occurrence &&
               evidence.kind == SemanticTypeKind::data_pointer;
    })) << "The raw tagged bits must not inherit the dereferenced pointer role before normalization.";

    verify_semantic_reports(
        *global_dfg, "TaggedPointerMaskKeepsBitMappingAndPointeeOwnerSeparate",
        "A tagged pointer is loaded from an owner slot, normalized by clearing three low bits, and dereferenced. "
        "The index preserves the mask transformation and child owner while refusing to label the bitwise result as "
        "an exact copy of the tagged input.",
        report_functions,
        model,
        {"The tagged-pointer slot is an exact eight-byte read at +0x00.",
         "The pointee payload is a separate four-byte read at +0x10 from the transformed pointer view.",
         "The upper bits retain an exact range map while the full transform remains explicitly marked as a mask.",
         "An opaque-address frontier keeps the exact child view while recording that its parent-object relation is unresolved."},
        {"The mask may represent alignment-tag removal before dereference."},
        {"Clearing tag bits is a full-width exact copy or exact-value identity.",
         "The pointee's +0x10 read is a field at +0x10 in the wrapper object."},
        {},
        {{input.function.key, tagged_value->id, false, graph->graph_version}},
        {"Forward provenance from the tagged LOAD reaches the mask operation, address calculation, and pointee LOAD."});
}

/// Verifies S3.5 keeps a signed relative offset as scalar data while treating the computed pointee as a separate view.
/// The field displacement inside the pointee remains exact, but the relation from the encoded offset to that object
/// is explicitly unresolved because the runtime-relative target is data-dependent.
TEST(ClassRecoveryStress, RelativePointerKeepsEncodedOffsetAndPointeeViewSeparate) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t entry = 0xA43000U;
    const std::string name{"relative_pointer_reader"};
    auto input = relative_pointer_reader(name, entry);
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;
    input.calling_convention_profile = profile;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    std::vector<SemanticReportFunction> report_functions{{
        input, graph,
        "struct RelativeOwner { int relative_child; };\n"
        "struct RelativeChild { unsigned int payload_0x10; };\n"
        "unsigned int read_relative(RelativeOwner *p) {\n"
        "    int *relative = (int *)((char *)&p->relative_child + p->relative_child);\n"
        "    return *(unsigned int *)((char *)relative + 0x10);\n"
        "}"}};

    FixtureOracleManifest manifest;
    manifest.case_id = "S3.5_signed_relative_pointer";
    manifest.abi_profile_id = profile.id;
    manifest.pointer_width_bits = 64U;
    manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 1U},
            4U, false, 0x08},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 5U},
            4U, false, std::nullopt},
    };
    manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 1U},
            0x08, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 5U},
            0x10, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
    };
    manifest.frontiers = {FixtureExpectedFrontier{"opaque_address_root", input.function.key}};
    const auto oracle_graphs = oracle_function_graphs(report_functions);
    ASSERT_TRUE(verify_fixture_machine_manifest(manifest, oracle_graphs));
    EXPECT_EQ(recode::services::global_dfg::report::report_category_for_name(
                  "RelativePointerKeepsEncodedOffsetAndPointeeViewSeparate"),
              "memory");

    const auto model_result = semantic_service->build(*global_dfg, manifest.case_id);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    verify_fixture_semantic_manifest(manifest, model, oracle_graphs);
    const auto value_at = [&](const StorageLocation& location) -> const GlobalDfgValue* {
        const auto found = std::ranges::find_if(graph->values, [&](const GlobalDfgValue& candidate) {
            return candidate.storage == location;
        });
        return found == graph->values.end() ? nullptr : &*found;
    };
    const auto* encoded_offset = value_at(storage("unique", entry + 0x108U, 4U));
    const auto* computed_pointer = value_at(storage("unique", entry + 0x118U, 8U));
    ASSERT_NE(encoded_offset, nullptr);
    ASSERT_NE(computed_pointer, nullptr);
    const auto encoded_occurrence = fixture_occurrence(
        model, FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, encoded_offset->id});
    const auto pointer_occurrence = fixture_occurrence(
        model, FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, computed_pointer->id});
    ASSERT_TRUE(encoded_occurrence);
    ASSERT_TRUE(pointer_occurrence);
    EXPECT_FALSE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == *encoded_occurrence &&
               evidence.kind == SemanticTypeKind::data_pointer;
    })) << "The four-byte relative displacement is an integer encoding, not a directly dereferenceable pointer.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == *pointer_occurrence &&
               evidence.kind == SemanticTypeKind::data_pointer;
    })) << "Address use identifies the computed relative target as a data pointer view.";
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::computed_dependency &&
               relation.destination_occurrence == *pointer_occurrence &&
               relation.transformation == SemanticTransformationKind::address_calculation;
    })) << "Address-value membership must be consumed before its temporary directory is released.";

    // The address relation and pointer role must remain durable after the address-ID directory is reclaimed.
    const auto captured_spans = spans.spans();
    const auto address_directory_release_span = std::ranges::find(
        captured_spans, "class_recovery.release_consumed_address_value_directory",
        &telemetry::CapturedSpanRecord::name);
    const auto memory_projection_span = std::ranges::find(
        captured_spans, "class_recovery.memory_state_projection", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(address_directory_release_span, captured_spans.end());
    ASSERT_NE(memory_projection_span, captured_spans.end());
    EXPECT_LT(std::ranges::distance(captured_spans.begin(), address_directory_release_span),
              std::ranges::distance(captured_spans.begin(), memory_projection_span))
        << "Address-ID rows must be reclaimed after the local relation scan and before later memory projection.";
    const auto release_metric = [&](std::string_view key) {
        return std::ranges::find_if(address_directory_release_span->attributes,
                                    [&](const telemetry::Field& field) { return field.key == key; });
    };
    const auto address_value_rows = release_metric(
        "class_recovery.address_value_directory_release.address_value_row_count");
    ASSERT_NE(address_value_rows, address_directory_release_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&address_value_rows->value), nullptr);
    EXPECT_GT(*std::get_if<std::int64_t>(&address_value_rows->value), 0);
    const auto function_rows = release_metric(
        "class_recovery.address_value_directory_release.function_row_count");
    ASSERT_NE(function_rows, address_directory_release_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&function_rows->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&function_rows->value), 1);
    const auto nonempty_functions = release_metric(
        "class_recovery.address_value_directory_release.nonempty_function_count");
    ASSERT_NE(nonempty_functions, address_directory_release_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&nonempty_functions->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&nonempty_functions->value), 1);
    const auto map_rows_avoided = release_metric(
        "class_recovery.address_value_directory_release.tree_map_rows_avoided");
    ASSERT_NE(map_rows_avoided, address_directory_release_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&map_rows_avoided->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&map_rows_avoided->value), 1);
    const auto remaining_functions = release_metric(
        "class_recovery.address_value_directory_release.remaining_function_row_count");
    ASSERT_NE(remaining_functions, address_directory_release_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&remaining_functions->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&remaining_functions->value), 0);
    const auto remaining_values = release_metric(
        "class_recovery.address_value_directory_release.remaining_address_value_row_count");
    ASSERT_NE(remaining_values, address_directory_release_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&remaining_values->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&remaining_values->value), 0);
    const auto released_capacity = release_metric(
        "class_recovery.address_value_directory_release.estimated_capacity_bytes");
    ASSERT_NE(released_capacity, address_directory_release_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&released_capacity->value), nullptr);
    EXPECT_GT(*std::get_if<std::int64_t>(&released_capacity->value), 0);
    const auto last_consumer = release_metric("class_recovery.address_value_directory_release.last_consumer");
    ASSERT_NE(last_consumer, address_directory_release_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&last_consumer->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&last_consumer->value), "local_operation_relation_scan");
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" || log.message != "Released consumed address-value directory")
            return false;
        const auto remaining = std::ranges::find(log.fields, "remaining_address_value_row_count",
                                                 &telemetry::Field::key);
        return remaining != log.fields.end() && std::get_if<std::int64_t>(&remaining->value) != nullptr &&
               *std::get_if<std::int64_t>(&remaining->value) == 0;
    })) << "The lifecycle log must confirm the address-value directory is empty after reclamation.";

    const auto owner_slot = std::ranges::find_if(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x08 && field.access_width_bytes == 4U;
    });
    const auto child_payload = std::ranges::find_if(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x10 && field.access_width_bytes == 4U;
    });
    ASSERT_NE(owner_slot, model.fields.end());
    ASSERT_NE(child_payload, model.fields.end());
    EXPECT_NE(owner_slot->owner_group, child_payload->owner_group)
        << "A data-dependent relative target starts another object view instead of a huge parent offset.";

    const auto sign_flow = global_dfg->forward_value_flow(GlobalDfgValueFlowOrigin{
        input.function.key, encoded_offset->id, graph->graph_version, {{0U, 32U}}});
    EXPECT_TRUE(std::ranges::any_of(sign_flow.transitions, [](const GlobalDfgValueFlowTransition& transition) {
        return transition.operation == PcodeOpcode::int_sext &&
               transition.semantics == GlobalDfgValueFlowSemantics::sign_replication;
    })) << "Transparent flow must expose sign-bit replication without inventing a copied 64-bit pointer.";
    const auto sign_extended = value_at(storage("unique", entry + 0x110U, 8U));
    ASSERT_NE(sign_extended, nullptr);
    const auto sign_bit_flow = global_dfg->backward_value_flow(GlobalDfgValueFlowOrigin{
        input.function.key, sign_extended->id, graph->graph_version, {{32U, 64U}}});
    EXPECT_TRUE(std::ranges::any_of(sign_bit_flow.transitions, [](const GlobalDfgValueFlowTransition& transition) {
        return transition.operation == PcodeOpcode::int_sext &&
               transition.semantics == GlobalDfgValueFlowSemantics::sign_replication &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{31U, 32U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{32U, 64U}};
    })) << "Backward selection of the extension bits must return their exact sign-bit source.";

    verify_semantic_reports(
        *global_dfg, "RelativePointerKeepsEncodedOffsetAndPointeeViewSeparate",
        "A signed 32-bit displacement is read from an object, extended, and combined with the displacement-field "
        "address to form a data-dependent pointer. The child payload keeps its exact +0x10 offset within that "
        "computed view.",
        report_functions, model,
        {"The encoded displacement remains a four-byte read at owner offset +0x08.",
         "The computed relative pointer is used as an address and its payload read is +0x10 within that view.",
         "Transparent value flow retains the signed-extension semantics from 32-bit input to 64-bit result."},
        {"The relative target may refer to a nested structure whose complete layout is not visible here."},
        {"The displacement value itself is a data pointer.",
         "The pointee payload belongs to the RelativeOwner at an enormous displacement."},
        {GlobalDfgValueFlowOrigin{input.function.key, encoded_offset->id, graph->graph_version, {{0U, 32U}}},
         GlobalDfgValueFlowOrigin{input.function.key, sign_extended->id, graph->graph_version, {{32U, 64U}}}},
        {{input.function.key, encoded_offset->id, false, graph->graph_version}},
        {"The computed target remains an opaque view while its +0x10 child field is retained."});
}

/// Verifies S3.5 keeps a compressed handle as an integer index while preserving its affine pool lookup path.
/// The model must represent the stride separately from the pointee field offset, preventing the encoded handle from
/// becoming a misleading pointer or an inflated scalar field displacement.
TEST(ClassRecoveryStress, CompressedHandleRemainsAnIndexedScalarBeforePoolDereference) {
    constexpr std::uint64_t entry = 0xA44000U;
    const std::string name{"compressed_handle_reader"};
    auto input = compressed_handle_reader(name, entry);
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;
    input.calling_convention_profile = profile;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    std::vector<SemanticReportFunction> report_functions{{
        input, graph,
        "struct HandleOwner { unsigned int compressed_child; };\n"
        "struct PoolEntry { unsigned char reserved[0x10]; unsigned int payload; };\n"
        "unsigned int read_handle(HandleOwner *p, PoolEntry *pool) {\n"
        "    unsigned int handle = p->compressed_child;\n"
        "    return pool[handle].payload;\n"
        "}"}};

    FixtureOracleManifest manifest;
    manifest.case_id = "S3.5_compressed_pool_handle";
    manifest.abi_profile_id = profile.id;
    manifest.pointer_width_bits = 64U;
    manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 1U},
            4U, false, 0x08},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 6U},
            4U, false, std::nullopt},
    };
    manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 1U},
            0x08, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 6U},
            0x10, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
    };
    const auto oracle_graphs = oracle_function_graphs(report_functions);
    ASSERT_TRUE(verify_fixture_machine_manifest(manifest, oracle_graphs));
    EXPECT_EQ(recode::services::global_dfg::report::report_category_for_name(
                  "CompressedHandleRemainsAnIndexedScalarBeforePoolDereference"),
              "memory");

    const auto model_result = semantic_service->build(*global_dfg, manifest.case_id);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    verify_fixture_semantic_manifest(manifest, model, oracle_graphs);
    const auto value_at = [&](const StorageLocation& location) -> const GlobalDfgValue* {
        const auto found = std::ranges::find_if(graph->values, [&](const GlobalDfgValue& candidate) {
            return candidate.storage == location;
        });
        return found == graph->values.end() ? nullptr : &*found;
    };
    const auto* raw_handle = value_at(storage("unique", entry + 0x108U, 4U));
    ASSERT_NE(raw_handle, nullptr);
    const auto raw_handle_occurrence = fixture_occurrence(
        model, FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, raw_handle->id});
    ASSERT_TRUE(raw_handle_occurrence);
    EXPECT_FALSE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == *raw_handle_occurrence &&
               evidence.kind == SemanticTypeKind::data_pointer;
    })) << "A 32-bit compressed handle remains an integer even though it contributes to address calculation.";

    const auto child_field = std::ranges::find_if(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x10 && field.access_width_bytes == 4U;
    });
    const auto handle_field = std::ranges::find_if(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x08 && field.access_width_bytes == 4U;
    });
    ASSERT_NE(child_field, model.fields.end());
    ASSERT_NE(handle_field, model.fields.end());
    EXPECT_NE(child_field->owner_group, handle_field->owner_group)
        << "The pool entry is not an inline byte range of the object that stores its compressed handle.";
    ASSERT_FALSE(child_field->address_terms.empty());
    EXPECT_TRUE(std::ranges::any_of(child_field->address_terms, [](const SemanticAddressIndexTerm& term) {
        return term.stride_bytes == 0x10;
    })) << "Sixteen-byte pool scaling remains an affine index term instead of a large fixed field offset.";

    const auto handle_flow = global_dfg->forward_value_flow(GlobalDfgValueFlowOrigin{
        input.function.key, raw_handle->id, graph->graph_version, {{0U, 32U}}});
    EXPECT_TRUE(std::ranges::any_of(handle_flow.transitions, [](const GlobalDfgValueFlowTransition& transition) {
        return transition.operation == PcodeOpcode::int_zext &&
               transition.semantics == GlobalDfgValueFlowSemantics::exact_identity;
    })) << "The low 32 bits survive zero extension with an exact range map.";
    const auto* expanded_handle = value_at(storage("unique", entry + 0x110U, 8U));
    ASSERT_NE(expanded_handle, nullptr);
    const auto* scaled_index = value_at(storage("unique", entry + 0x118U, 8U));
    const auto* pool_slot_address = value_at(storage("unique", entry + 0x120U, 8U));
    const auto* payload_address = value_at(storage("unique", entry + 0x128U, 8U));
    ASSERT_NE(scaled_index, nullptr);
    ASSERT_NE(pool_slot_address, nullptr);
    ASSERT_NE(payload_address, nullptr);
    /// Resolves one source graph value to its occurrence in the current immutable semantic model.
    /// @param value Graph value whose durable model identity is required by the role assertions below.
    /// @return The matching occurrence, or no value if the model omitted this graph value.
    /// @pre value belongs to the graph used to build `model`.
    const auto occurrence_for_value = [&](const GlobalDfgValue& value) {
        return fixture_occurrence(
            model, FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, value.id});
    };
    const auto expanded_handle_occurrence = occurrence_for_value(*expanded_handle);
    const auto scaled_index_occurrence = occurrence_for_value(*scaled_index);
    const auto pool_slot_occurrence = occurrence_for_value(*pool_slot_address);
    const auto payload_address_occurrence = occurrence_for_value(*payload_address);
    ASSERT_TRUE(expanded_handle_occurrence);
    ASSERT_TRUE(scaled_index_occurrence);
    ASSERT_TRUE(pool_slot_occurrence);
    ASSERT_TRUE(payload_address_occurrence);
    /// Checks only address-use evidence; encoded integer and scaled-offset values must not acquire pointer roles.
    /// @param occurrence Durable model occurrence whose role is being checked.
    /// @return True when the model records a data-pointer interpretation for this exact value occurrence.
    /// @pre occurrence belongs to this immutable semantic model generation.
    const auto has_data_pointer_role = [&](std::uint32_t occurrence) {
        return std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
            return evidence.subject_occurrence == occurrence &&
                   evidence.kind == SemanticTypeKind::data_pointer;
        });
    };
    EXPECT_FALSE(has_data_pointer_role(*expanded_handle_occurrence))
        << "Zero extension changes the handle width but does not turn its integer index into an address.";
    EXPECT_FALSE(has_data_pointer_role(*scaled_index_occurrence))
        << "Multiplying an integer handle by the pool stride still yields an offset, not a pointer.";
    EXPECT_TRUE(has_data_pointer_role(*pool_slot_occurrence))
        << "Combining the scaled index with the pool base creates the actual pool-slot address role.";
    EXPECT_TRUE(has_data_pointer_role(*payload_address_occurrence))
        << "Adding the payload's in-entry displacement preserves the address role for the LOAD.";
    const auto zero_fill_flow = global_dfg->backward_value_flow(GlobalDfgValueFlowOrigin{
        input.function.key, expanded_handle->id, graph->graph_version, {{32U, 64U}}});
    EXPECT_TRUE(std::ranges::any_of(zero_fill_flow.transitions, [](const GlobalDfgValueFlowTransition& transition) {
        return transition.operation == PcodeOpcode::int_zext &&
               transition.semantics == GlobalDfgValueFlowSemantics::constant_fill &&
               transition.constant_bit_value == false &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{32U, 64U}};
    })) << "Backward selection of the upper extension bits must expose the zero-filled constant range.";

    verify_semantic_reports(
        *global_dfg, "CompressedHandleRemainsAnIndexedScalarBeforePoolDereference",
        "A four-byte compressed handle is zero-extended, scaled by the fixed pool-entry stride, combined with a "
        "separate pool base, and dereferenced at +0x10. The index retains the affine slot equation rather than "
        "flattening the handle into a pointer or object displacement.",
        report_functions, model,
        {"The compressed handle is a four-byte read at owner offset +0x08.",
         "The pool payload remains a four-byte read at entry offset +0x10 with a separate pool owner.",
         "The sixteen-byte pool stride is retained as an affine address term."},
        {"The source-level pool entry may have additional fields that are not observed by this function."},
        {"The compressed handle is itself a proven data pointer.",
         "The pool payload is an inline field of HandleOwner at an offset proportional to the handle value."},
        {GlobalDfgValueFlowOrigin{input.function.key, raw_handle->id, graph->graph_version, {{0U, 32U}}},
         GlobalDfgValueFlowOrigin{input.function.key, expanded_handle->id, graph->graph_version, {{32U, 64U}}}},
        {{input.function.key, raw_handle->id, false, graph->graph_version}},
        {"The handle-to-pool route preserves the scale as an index and the payload as a child field."});
}

/// Verifies S3.10 does not assume that an object receiver occupies the first ABI argument register.
/// This fixture passes a scalar in RCX and the object pointer in RDX; the recovered field must follow RDX's exact
/// entry binding, leaving the unused first slot without a fabricated object interpretation.
TEST(ClassRecoveryStress, NonFirstAbiPointerArgumentOwnsItsFieldView) {
    constexpr std::uint64_t entry = 0xA45000U;
    const std::string name{"non_first_pointer_reader"};
    auto input = non_first_pointer_reader(name, entry);
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;
    input.calling_convention_profile = profile;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    std::vector<SemanticReportFunction> report_functions{{
        input, graph,
        "struct Entity { unsigned int field_0x20; };\n"
        "unsigned int read_member(unsigned long long mode, Entity *self) {\n"
        "    return self->field_0x20;\n"
        "}"}};

    FixtureOracleManifest manifest;
    manifest.case_id = "S3.10_non_first_pointer_argument";
    manifest.abi_profile_id = profile.id;
    manifest.pointer_argument_ordinal = 1U;
    manifest.pointer_width_bits = 64U;
    manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 1U},
            4U, false, 0x20},
    };
    manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 1U},
            0x20, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
    };
    const auto oracle_graphs = oracle_function_graphs(report_functions);
    ASSERT_TRUE(verify_fixture_machine_manifest(manifest, oracle_graphs));
    EXPECT_EQ(recode::services::global_dfg::report::report_category_for_name(
                  "NonFirstAbiPointerArgumentOwnsItsFieldView"),
              "memory");

    const auto model_result = semantic_service->build(*global_dfg, manifest.case_id);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    verify_fixture_semantic_manifest(manifest, model, oracle_graphs);
    const auto value_at = [&](const StorageLocation& location) -> const GlobalDfgValue* {
        const auto found = std::ranges::find_if(graph->values, [&](const GlobalDfgValue& candidate) {
            return candidate.storage == location;
        });
        return found == graph->values.end() ? nullptr : &*found;
    };
    const auto* scalar_argument = value_at(storage("register", 0x08U, 8U));
    const auto* object_argument = value_at(storage("register", 0x10U, 8U));
    ASSERT_NE(object_argument, nullptr);
    const auto object_occurrence = fixture_occurrence(
        model, FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, object_argument->id});
    ASSERT_TRUE(object_occurrence);
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == *object_occurrence &&
               evidence.kind == SemanticTypeKind::data_pointer;
    })) << "The second ABI pointer slot must receive pointer-use evidence from its LOAD address role.";

    const auto field = std::ranges::find_if(model.fields, [](const SemanticFieldObservation& candidate) {
        return !candidate.is_write && candidate.byte_offset == 0x20 && candidate.access_width_bytes == 4U;
    });
    ASSERT_NE(field, model.fields.end());
    ASSERT_LT(field->owner_group, model.object_groups.size());
    const auto& owner = model.object_groups[field->owner_group];
    EXPECT_TRUE(std::ranges::find(owner.root_occurrences, *object_occurrence) != owner.root_occurrences.end())
        << "The field owner must retain the RDX entry value as its root provenance.";
    if (scalar_argument) {
        const auto scalar_occurrence = fixture_occurrence(
            model, FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, scalar_argument->id});
        EXPECT_FALSE(scalar_occurrence && std::ranges::any_of(model.type_evidence,
            [&](const SemanticTypeEvidence& evidence) {
                return evidence.subject_occurrence == *scalar_occurrence &&
                       evidence.kind == SemanticTypeKind::data_pointer;
            })) << "An unused first-slot scalar is not promoted to the object pointer by position alone.";
    }

    verify_semantic_reports(
        *global_dfg, "NonFirstAbiPointerArgumentOwnsItsFieldView",
        "The Win64 call interface places a scalar in RCX and the object pointer in RDX. The machine access uses the "
        "second argument as its base, so semantic ownership follows that exact ABI slot rather than a fixed this "
        "register convention.",
        report_functions, model,
        {"The field is a four-byte read at +0x20 from the second ABI pointer argument.",
         "The field owner's root provenance contains the RDX entry value."},
        {"The source declaration's parameter names and member-function status are explanatory only."},
        {"The first argument becomes an object pointer solely because it occupies RCX.",
         "The RDX-owned +0x20 read is a field of an unrelated RCX-rooted object."},
        {},
        {{input.function.key, object_argument->id, false, graph->graph_version}},
        {"The field address is derived from argument ordinal 1 (RDX) using the installed Win64 ABI profile."});
}

/// Verifies that the Win64 hidden structure-result port stays distinct from an explicit receiver port.
/// The caller supplies its stack result buffer through RCX and its object pointer through RDX; the callee writes the
/// returned object's field through RCX and observes a separate receiver field through RDX. Positive and negative
/// call-binding assertions protect ABI port identity from source-level parameter naming or position guesses.
TEST(ClassRecoveryStress, HiddenSretAndExplicitReceiverKeepAbiPortsSeparate) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t caller_entry = 0xA46000U;
    constexpr std::uint64_t callee_entry = 0xA46100U;
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;
    const auto effects = class_recovery_sret_effect_profile(profile);
    auto caller = hidden_sret_receiver_caller(caller_entry, callee_entry, profile, effects);
    auto callee = hidden_sret_receiver_callee(callee_entry, profile, effects);

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto callee_graph_result = global_dfg->build_function(callee);
    ASSERT_TRUE(callee_graph_result) << callee_graph_result.error().message;
    const auto caller_graph_result = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph_result) << caller_graph_result.error().message;
    const auto callee_graph = *callee_graph_result;
    const auto caller_graph = *caller_graph_result;
    const std::vector<SemanticReportFunction> report_functions{
        {caller, caller_graph,
         "typedef struct Result {\n"
         "    unsigned int reserved_00;\n"
         "    unsigned int reserved_04;\n"
         "    unsigned int payload;\n"
         "} Result;\n\n"
         "typedef struct Owner {\n"
         "    unsigned char reserved[0x20];\n"
         "    unsigned int field_0x20;\n"
         "} Owner;\n\n"
         "Result build_for_owner(Owner *owner);\n"
         "unsigned long long exercise(Owner *owner) {\n"
         "    Result result = build_for_owner(owner);\n"
         "    return result.payload;\n"
         "}"},
        {callee, callee_graph,
         "typedef struct Result {\n"
         "    unsigned int reserved_00;\n"
         "    unsigned int reserved_04;\n"
         "    unsigned int payload;\n"
         "} Result;\n\n"
         "typedef struct Owner {\n"
         "    unsigned char reserved[0x20];\n"
         "    unsigned int field_0x20;\n"
         "} Owner;\n\n"
         "Result build_for_owner(Owner *owner) {\n"
         "    Result result;\n"
         "    result.payload = 0x2a;\n"
         "    (void)owner->field_0x20;\n"
         "    return result;\n"
         "}"}};

    FixtureOracleManifest manifest;
    manifest.case_id = "S3.10_hidden_sret_and_explicit_receiver";
    manifest.abi_profile_id = profile.id;
    manifest.pointer_argument_ordinal = 0U;
    manifest.pointer_width_bits = 64U;
    manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{callee.function.key, Address{AddressSpaceId{"ram"}, callee_entry + 1U}, 0U},
            4U, true, 0x08, 0U},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{callee.function.key, Address{AddressSpaceId{"ram"}, callee_entry + 3U}, 0U},
            4U, false, 0x20, 1U},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{caller.function.key, Address{AddressSpaceId{"ram"}, caller_entry + 6U}, 0U},
            4U, false, 0x28, std::nullopt, false},
    };
    manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{callee.function.key, Address{AddressSpaceId{"ram"}, callee_entry + 1U}, 0U},
            0x08, 4U, std::nullopt, true, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{callee.function.key, Address{AddressSpaceId{"ram"}, callee_entry + 3U}, 0U},
            0x20, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{caller.function.key, Address{AddressSpaceId{"ram"}, caller_entry + 6U}, 0U},
            -0x10, 4U, std::nullopt, false, SemanticEvidenceStrength::may},
    };
    const auto oracle_graphs = oracle_function_graphs(report_functions);
    ASSERT_TRUE(verify_fixture_machine_manifest(manifest, oracle_graphs));
    EXPECT_EQ(recode::services::global_dfg::report::report_category_for_name(
                  "HiddenSretAndExplicitReceiverKeepAbiPortsSeparate"),
              "abi");

    const auto call = std::ranges::find_if(caller_graph->call_boundaries, [&](const auto& candidate) {
        return candidate.direct_target == callee_entry;
    });
    ASSERT_NE(call, caller_graph->call_boundaries.end());
    // The semantic scanner may rebase a post-call stack effect only when the local resolver returns one complete
    // pre-call register candidate with no unknown paths. Its MAY certainty must remain attached to derived fields.
    const auto stack_effect = std::ranges::find_if(caller_graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.call_site == call->id &&
               value.storage == std::optional<StorageLocation>{storage("register", 0x20U, 8U)};
    });
    ASSERT_NE(stack_effect, caller_graph->values.end());
    auto stack_state_policy = GlobalDfgQueryPolicy{};
    stack_state_policy.expected_graph_version = caller_graph->graph_version;
    const auto pre_call_stack_pointer = global_dfg->resolve_value_at(
        caller.function.key,
        GlobalDfgProgramPoint{call->operation, GlobalDfgPointPosition::before, caller_graph->graph_version},
        GlobalDfgLocation{storage("register", 0x20U, 8U), false, {}}, stack_state_policy);
    ASSERT_TRUE(pre_call_stack_pointer) << pre_call_stack_pointer.error().message;
    ASSERT_FALSE(pre_call_stack_pointer->has_unresolved_remainder)
        << pre_call_stack_pointer->incomplete_reason;
    ASSERT_EQ(pre_call_stack_pointer->alternatives.size(), 1U);
    EXPECT_EQ(pre_call_stack_pointer->alternatives.front().certainty, GlobalDfgProofState::may);
    ASSERT_TRUE(pre_call_stack_pointer->alternatives.front().value.value_id);
    EXPECT_EQ(pre_call_stack_pointer->alternatives.front().value.storage, stack_effect->storage);
    const auto sret_input = global_dfg->resolve_call_input(
        call->id, GlobalDfgLocation{storage("register", 0x08U, 8U), false, {}});
    const auto receiver_input = global_dfg->resolve_call_input(
        call->id, GlobalDfgLocation{storage("register", 0x10U, 8U), false, {}});
    ASSERT_TRUE(sret_input) << sret_input.error().message;
    ASSERT_TRUE(receiver_input) << receiver_input.error().message;
    ASSERT_FALSE(sret_input->has_unresolved_remainder) << sret_input->incomplete_reason;
    ASSERT_FALSE(receiver_input->has_unresolved_remainder) << receiver_input->incomplete_reason;
    ASSERT_EQ(sret_input->alternatives.size(), 1U);
    ASSERT_EQ(receiver_input->alternatives.size(), 1U);
    const auto& sret_actual = sret_input->alternatives.front().value;
    const auto& receiver_actual = receiver_input->alternatives.front().value;
    ASSERT_TRUE(sret_actual.function);
    ASSERT_TRUE(sret_actual.value_id);
    ASSERT_TRUE(receiver_actual.function);
    ASSERT_TRUE(receiver_actual.value_id);
    EXPECT_EQ(*sret_actual.function, caller.function.key);
    EXPECT_EQ(*receiver_actual.function, caller.function.key);
    EXPECT_NE(*sret_actual.value_id, *receiver_actual.value_id)
        << "The result-buffer address and explicit receiver must be distinct caller machine values.";

    // Resolve the ABI entry SSA values by full storage identity so similarly numbered value IDs cannot swap ports.
    const auto find_formal = [&](std::uint64_t register_offset) -> const GlobalDfgValue* {
        const auto found = std::ranges::find_if(callee_graph->values, [&](const GlobalDfgValue& candidate) {
            return candidate.kind == GlobalDfgValueKind::local_entry && candidate.storage ==
                   std::optional<StorageLocation>{storage("register", register_offset, 8U)};
        });
        return found == callee_graph->values.end() ? nullptr : &*found;
    };
    const auto* sret_formal = find_formal(0x08U);
    const auto* receiver_formal = find_formal(0x10U);
    ASSERT_NE(sret_formal, nullptr);
    ASSERT_NE(receiver_formal, nullptr);
    ASSERT_NE(sret_formal->id, receiver_formal->id);
    // Preserve the resolver's conservative MAY proof and encode crossed ports as explicit negative oracle rows.
    auto add_call_argument_expectation = [&](const GlobalDfgSymbolicValue& actual,
                                             const GlobalDfgValue& formal,
                                             FixtureOracleCertainty certainty) {
        FixtureExpectedRelation relation;
        relation.source = FixtureNodeAnchor{*actual.function, SemanticNodeKind::value, *actual.value_id};
        relation.destination = FixtureNodeAnchor{callee.function.key, SemanticNodeKind::value, formal.id};
        relation.kind = SemanticRelationKind::call_argument;
        relation.certainty = certainty;
        relation.strength = certainty == FixtureOracleCertainty::must
            ? SemanticEvidenceStrength::must : SemanticEvidenceStrength::may;
        relation.transformation = SemanticTransformationKind::call_argument;
        manifest.relations.push_back(std::move(relation));
    };
    add_call_argument_expectation(sret_actual, *sret_formal, FixtureOracleCertainty::may);
    add_call_argument_expectation(receiver_actual, *receiver_formal, FixtureOracleCertainty::may);
    add_call_argument_expectation(sret_actual, *receiver_formal, FixtureOracleCertainty::must_not);
    add_call_argument_expectation(receiver_actual, *sret_formal, FixtureOracleCertainty::must_not);

    const auto model_result = semantic_service->build(*global_dfg, manifest.case_id);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    verify_fixture_semantic_manifest(manifest, model, oracle_graphs);
    const auto stack_effect_occurrence = fixture_occurrence(
        model, FixtureNodeAnchor{caller.function.key, SemanticNodeKind::value, stack_effect->id});
    const auto pre_call_stack_occurrence = fixture_occurrence(
        model, FixtureNodeAnchor{caller.function.key, SemanticNodeKind::value,
                                 *pre_call_stack_pointer->alternatives.front().value.value_id});
    const auto call_occurrence = fixture_occurrence(
        model, FixtureNodeAnchor{caller.function.key, SemanticNodeKind::operation, call->operation});
    ASSERT_TRUE(stack_effect_occurrence);
    ASSERT_TRUE(pre_call_stack_occurrence);
    ASSERT_TRUE(call_occurrence);
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.source_occurrence == *pre_call_stack_occurrence &&
               relation.destination_occurrence == *stack_effect_occurrence &&
               relation.source_bits == std::optional<SemanticBitRange>{SemanticBitRange{0U, 64U}} &&
               relation.destination_bits == std::optional<SemanticBitRange>{SemanticBitRange{0U, 64U}} &&
               relation.boundary_occurrence == call_occurrence &&
               relation.strength == SemanticEvidenceStrength::may &&
               relation.transformation == SemanticTransformationKind::exact_identity;
    })) << "A preserved RSP effect must retain an exact bit map and the resolver's MAY certainty.";

    // The exact semantic relation above must survive after the resolver-only pre-call lookup map is reclaimed.
    const auto captured_spans = spans.spans();
    const auto input_release_span = std::ranges::find(
        captured_spans, "class_recovery.release_consumed_preserved_call_effect_inputs",
        &telemetry::CapturedSpanRecord::name);
    const auto memory_projection_span = std::ranges::find(
        captured_spans, "class_recovery.memory_state_projection", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(input_release_span, captured_spans.end());
    ASSERT_NE(memory_projection_span, captured_spans.end());
    EXPECT_LT(std::ranges::distance(captured_spans.begin(), input_release_span),
              std::ranges::distance(captured_spans.begin(), memory_projection_span))
        << "Call-effect lookup rows must be released after address resolution and before memory-state projection.";
    const auto release_metric = [&](std::string_view key) {
        return std::ranges::find_if(input_release_span->attributes, [&](const telemetry::Field& field) {
            return field.key == key;
        });
    };
    const auto released_input_rows = release_metric(
        "class_recovery.preserved_call_effect_input_release.row_count");
    ASSERT_NE(released_input_rows, input_release_span->attributes.end());
    const auto* released_input_count = std::get_if<std::int64_t>(&released_input_rows->value);
    ASSERT_NE(released_input_count, nullptr);
    EXPECT_EQ(*released_input_count, 1)
        << "The fixture's single proven preserved-RSP call effect must exercise a nonempty lookup row.";
    const auto sparse_map_owners = release_metric(
        "class_recovery.preserved_call_effect_input_release.sparse_map_owner_count");
    ASSERT_NE(sparse_map_owners, input_release_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&sparse_map_owners->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&sparse_map_owners->value), 1)
        << "Only the caller with a preserved-RSP effect should own a call-effect map.";
    const auto remaining_map_owners = release_metric(
        "class_recovery.preserved_call_effect_input_release.remaining_map_owner_count");
    ASSERT_NE(remaining_map_owners, input_release_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&remaining_map_owners->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&remaining_map_owners->value), 0);
    const auto avoided_container_bytes = release_metric(
        "class_recovery.preserved_call_effect_input_release.inline_container_bytes_avoided");
    ASSERT_NE(avoided_container_bytes, input_release_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&avoided_container_bytes->value), nullptr);
    EXPECT_GT(*std::get_if<std::int64_t>(&avoided_container_bytes->value), 0);
    const auto remaining_input_rows = release_metric(
        "class_recovery.preserved_call_effect_input_release.remaining_row_count");
    ASSERT_NE(remaining_input_rows, input_release_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&remaining_input_rows->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&remaining_input_rows->value), 0);
    const auto released_capacity = release_metric(
        "class_recovery.preserved_call_effect_input_release.estimated_capacity_bytes");
    ASSERT_NE(released_capacity, input_release_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&released_capacity->value), nullptr);
    EXPECT_GT(*std::get_if<std::int64_t>(&released_capacity->value), 0);
    const auto release_boundary = release_metric(
        "class_recovery.preserved_call_effect_input_release.last_consumer");
    ASSERT_NE(release_boundary, input_release_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&release_boundary->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&release_boundary->value), "pointer_adjustment_candidate_scan");
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" ||
            log.message != "Released consumed preserved call-effect inputs")
            return false;
        const auto remaining = std::ranges::find(log.fields, "remaining_row_count", &telemetry::Field::key);
        return remaining != log.fields.end() && std::get_if<std::int64_t>(&remaining->value) != nullptr &&
               *std::get_if<std::int64_t>(&remaining->value) == 0;
    })) << "The lifecycle log must report that no preserved call-effect lookup rows remain.";

    const auto sret_formal_occurrence = fixture_occurrence(
        model, FixtureNodeAnchor{callee.function.key, SemanticNodeKind::value, sret_formal->id});
    const auto receiver_formal_occurrence = fixture_occurrence(
        model, FixtureNodeAnchor{callee.function.key, SemanticNodeKind::value, receiver_formal->id});
    ASSERT_TRUE(sret_formal_occurrence);
    ASSERT_TRUE(receiver_formal_occurrence);
    const auto callee_store = std::ranges::find_if(callee_graph->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == callee_entry + 1U &&
               candidate.low_pcode.opcode == PcodeOpcode::store;
    });
    const auto receiver_load = std::ranges::find_if(callee_graph->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == callee_entry + 3U &&
               candidate.low_pcode.opcode == PcodeOpcode::load;
    });
    const auto caller_load = std::ranges::find_if(caller_graph->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == caller_entry + 6U &&
               candidate.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(callee_store, callee_graph->operations.end());
    ASSERT_NE(receiver_load, callee_graph->operations.end());
    ASSERT_NE(caller_load, caller_graph->operations.end());
    const auto store_occurrence = fixture_occurrence(
        model, FixtureNodeAnchor{callee.function.key, SemanticNodeKind::operation, callee_store->id});
    const auto load_occurrence = fixture_occurrence(
        model, FixtureNodeAnchor{callee.function.key, SemanticNodeKind::operation, receiver_load->id});
    ASSERT_TRUE(store_occurrence);
    ASSERT_TRUE(load_occurrence);
    const auto stored_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& candidate) {
        return candidate.operation_occurrence == *store_occurrence;
    });
    const auto receiver_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& candidate) {
        return candidate.operation_occurrence == *load_occurrence;
    });
    const auto caller_load_occurrence = fixture_occurrence(
        model, FixtureNodeAnchor{caller.function.key, SemanticNodeKind::operation, caller_load->id});
    ASSERT_TRUE(caller_load_occurrence);
    const auto caller_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& candidate) {
        return candidate.operation_occurrence == *caller_load_occurrence && !candidate.projection_source_field;
    });
    ASSERT_NE(stored_field, model.fields.end());
    ASSERT_NE(receiver_field, model.fields.end());
    ASSERT_NE(caller_field, model.fields.end());
    EXPECT_EQ(caller_field->byte_offset, -0x10);
    EXPECT_EQ(caller_field->strength, SemanticEvidenceStrength::may);
    const auto projected_sret_field = std::ranges::find_if(
        model.fields, [&](const SemanticFieldObservation& candidate) {
            return candidate.projection_source_field && candidate.projection_call_occurrence == call_occurrence &&
                   candidate.operation_occurrence == *store_occurrence;
        });
    ASSERT_NE(projected_sret_field, model.fields.end());
    EXPECT_EQ(projected_sret_field->byte_offset, -0x10);
    EXPECT_EQ(projected_sret_field->owner_group, caller_field->owner_group)
        << "The caller's stack-buffer read and projected callee write must describe one frame-relative object view.";
    EXPECT_EQ(projected_sret_field->strength, SemanticEvidenceStrength::may);
    EXPECT_NE(stored_field->owner_group, receiver_field->owner_group)
        << "A hidden output object and the explicit input receiver must not become one owner group.";
    ASSERT_LT(stored_field->owner_group, model.object_groups.size());
    ASSERT_LT(receiver_field->owner_group, model.object_groups.size());
    EXPECT_TRUE(std::ranges::find(model.object_groups[stored_field->owner_group].root_occurrences,
                                  *sret_formal_occurrence) !=
                model.object_groups[stored_field->owner_group].root_occurrences.end());
    EXPECT_TRUE(std::ranges::find(model.object_groups[receiver_field->owner_group].root_occurrences,
                                  *receiver_formal_occurrence) !=
                model.object_groups[receiver_field->owner_group].root_occurrences.end());
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_object &&
               ((relation.source_occurrence == *sret_formal_occurrence &&
                 relation.destination_occurrence == *receiver_formal_occurrence) ||
                (relation.source_occurrence == *receiver_formal_occurrence &&
                 relation.destination_occurrence == *sret_formal_occurrence));
    })) << "Distinct ABI ports do not prove that the returned object aliases the receiver.";

    const auto callee_sret_origin = GlobalDfgSliceOrigin{
        callee.function.key, sret_formal->id, false, callee_graph->graph_version};
    const auto callee_receiver_origin = GlobalDfgSliceOrigin{
        callee.function.key, receiver_formal->id, false, callee_graph->graph_version};
    const auto sret_backward = global_dfg->backward_slice(callee_sret_origin);
    const auto sret_forward = global_dfg->forward_slice(callee_sret_origin);
    const auto receiver_backward = global_dfg->backward_slice(callee_receiver_origin);
    const auto receiver_forward = global_dfg->forward_slice(callee_receiver_origin);
    EXPECT_TRUE(std::ranges::any_of(sret_backward.edges, [](const GlobalDfgSliceEdge& edge) {
        return edge.kind == GlobalDfgEdgeKind::call_argument_binding;
    })) << "Backward traversal from the hidden result formal must find the caller's stack-buffer binding.";
    EXPECT_TRUE(std::ranges::any_of(receiver_backward.edges, [](const GlobalDfgSliceEdge& edge) {
        return edge.kind == GlobalDfgEdgeKind::call_argument_binding;
    })) << "Backward traversal from the explicit receiver formal must find its distinct caller binding.";
    EXPECT_TRUE(std::ranges::any_of(sret_forward.edges, [&](const GlobalDfgSliceEdge& edge) {
        return edge.dependent.function == callee.function.key && edge.dependent.is_operation &&
               edge.dependent.id == callee_store->id;
    })) << "The hidden-result route must reach the callee STORE that materializes its field.";
    EXPECT_TRUE(std::ranges::any_of(receiver_forward.edges, [&](const GlobalDfgSliceEdge& edge) {
        return edge.dependent.function == callee.function.key && edge.dependent.is_operation &&
               edge.dependent.id == receiver_load->id;
    })) << "The explicit-receiver route must reach its RDX-rooted LOAD.";
    const auto build_span = std::ranges::find_if(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.build";
    });
    ASSERT_NE(build_span, spans.spans().end())
        << "The generation-level build boundary must emit a structured span for this reportable model.";
    // Current-memory mapping can legitimately mark this model partial when its fixture omits byte order; telemetry
    // must report the same bounded outcome instead of treating successful partial analysis as an error.
    EXPECT_EQ(build_span->outcome, model.complete ? "complete" : "partial");
    verify_semantic_reports(
        *global_dfg, "HiddenSretAndExplicitReceiverKeepAbiPortsSeparate",
        "The Win64 hidden structure-result pointer travels through RCX while the explicit Owner receiver travels "
        "through RDX. The callee writes Result.payload through the hidden destination, reads Owner.field_0x20 "
        "through the receiver, and mirrors the ABI destination in RAX. The source-level result remains a value "
        "object; the raw RAX pointer is only the platform return convention.",
        report_functions, model,
        {"The RCX hidden-result binding owns a four-byte STORE at result offset +0x08.",
         "The RDX explicit receiver binding owns a separate four-byte LOAD at owner offset +0x20.",
         "The caller's post-call LOAD observes the same stack-buffer field at entry-RSP-0x10."},
        {"The caller's RCX/RDX actual values bind to matching callee ABI ports as separate MAY call-argument facts.",
         "Other Result and Owner fields are not observed by this fixture."},
        {"The hidden result pointer is the explicit Owner receiver.",
         "The returned object's +0x08 payload is a field of the input receiver.",
         "The callee's RAX mirror proves that the source function returns a pointer."},
        {},
        {callee_sret_origin, callee_receiver_origin},
        {"Backward and forward traversal from callee RCX and RDX must follow separate ABI bindings and reach the matching STORE or LOAD."});
}

/// Verifies a local BRANCHIND jump table is represented only by CFG edges while a real CALLIND remains a call.
/// The provider supplies every local switch destination but cannot provide its predicates; neither that uncertainty
/// nor the computed branch target may be promoted into a virtual-function target or a call-return boundary.
TEST(ClassRecoveryControlTransferIntegration, BranchindSwitchEdgesStaySeparateFromCallindDispatch) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x937000U;
    const std::string function_name{"switch_then_indirect_call"};
    const auto jump_target = storage("register", 0x40U, 8U);
    const auto indirect_target = storage("register", 0x48U, 8U);
    const auto preserved_dispatch_value = storage("unique", entry + 0x100U, 8U);

    FlowInfo jump_flow;
    jump_flow.kind = FlowKind::indirect_branch;
    jump_flow.has_fallthrough = false;
    jump_flow.terminal = true;
    FlowInfo call_flow;
    call_flow.kind = FlowKind::indirect_call;
    call_flow.has_fallthrough = true;
    auto input = function_input(
        function_name, "ram", entry,
        {one_operation_instruction(
             function_name, "ram", entry,
             operation(PcodeOpcode::copy, preserved_dispatch_value,
                       {storage("register", 0x08U, 8U)})),
         one_operation_instruction(
             function_name, "ram", entry + 1U,
             operation(PcodeOpcode::branch_ind, std::nullopt, {jump_target}), jump_flow),
         one_operation_instruction(
             function_name, "ram", entry + 2U,
             operation(PcodeOpcode::call_ind, std::nullopt, {indirect_target}), call_flow),
         one_operation_instruction(
             function_name, "ram", entry + 3U,
             operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
         one_operation_instruction(
             function_name, "ram", entry + 4U,
             operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow())});
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    input.calling_convention_profile = **profile_result;
    input.cfg_successors_complete = true;
    input.explicit_successors = {
        recode::core::contracts::GlobalDfgControlSuccessor{
            Address{AddressSpaceId{"ram"}, entry + 1U}, Address{AddressSpaceId{"ram"}, entry + 2U},
            recode::core::contracts::GlobalDfgEdgePredicate::unknown, std::nullopt,
            "jump_table_case_call"},
        recode::core::contracts::GlobalDfgControlSuccessor{
            Address{AddressSpaceId{"ram"}, entry + 1U}, Address{AddressSpaceId{"ram"}, entry + 4U},
            recode::core::contracts::GlobalDfgEdgePredicate::unknown, std::nullopt,
            "jump_table_case_return"}};

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    ASSERT_EQ(graph->call_boundaries.size(), 1U)
        << "A BRANCHIND is a local dispatch terminator; only the explicit CALLIND creates a call boundary.";
    const auto& call_boundary = graph->call_boundaries.front();
    EXPECT_EQ(call_boundary.kind, GlobalDfgCallKind::indirect);
    const auto branch_operation = std::ranges::find_if(graph->operations, [](const GlobalDfgOperation& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::branch_ind;
    });
    const auto call_operation = std::ranges::find_if(graph->operations, [](const GlobalDfgOperation& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::call_ind;
    });
    ASSERT_NE(branch_operation, graph->operations.end());
    ASSERT_NE(call_operation, graph->operations.end());
    EXPECT_EQ(call_boundary.operation, call_operation->id);
    EXPECT_NE(call_boundary.operation, branch_operation->id);
    EXPECT_EQ(std::ranges::count_if(graph->cfg_edges, [&](const GlobalDfgCfgEdge& edge) {
        return edge.source == graph->operation_blocks.at(branch_operation->id) && edge.destination.has_value();
    }), 2U);

    FixtureOracleManifest manifest;
    manifest.case_id = "s3-7-branchind-versus-callind";
    manifest.abi_profile_id = (**profile_result).id;
    manifest.pointer_width_bits = 64U;
    manifest.machine_calls = {FixtureExpectedMachineCall{
        FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry + 2U}, 0U},
        GlobalDfgCallKind::indirect, std::nullopt}};
    const std::vector<FixtureOracleFunctionGraph> oracle_graphs{{input.function.key, graph}};
    ASSERT_TRUE(verify_fixture_machine_manifest(manifest, oracle_graphs));

    const auto model_result = semantic_service->build(*global_dfg, manifest.case_id);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto branch_occurrence = fixture_occurrence(
        model, FixtureNodeAnchor{input.function.key, SemanticNodeKind::operation, branch_operation->id});
    const auto call_occurrence = fixture_occurrence(
        model, FixtureNodeAnchor{input.function.key, SemanticNodeKind::operation, call_operation->id});
    ASSERT_TRUE(branch_occurrence);
    ASSERT_TRUE(call_occurrence);
    EXPECT_TRUE(std::ranges::none_of(model.indirect_call_targets, [&](const SemanticIndirectCallTargetFact& target) {
        return target.call_occurrence == *branch_occurrence;
    })) << "A local BRANCHIND must never be indexed as a function target.";
    EXPECT_TRUE(model.indirect_call_targets.empty())
        << "The CALLIND has no target candidate because this fixture supplies no function-pointer evidence.";

    const auto branch_value = std::ranges::find_if(graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == jump_target;
    });
    const auto call_value = std::ranges::find_if(graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == indirect_target;
    });
    ASSERT_NE(branch_value, graph->values.end());
    ASSERT_NE(call_value, graph->values.end());
    ASSERT_EQ(branch_operation->inputs.size(), 1U);
    ASSERT_EQ(call_operation->inputs.size(), 1U);
    EXPECT_EQ(branch_operation->inputs.front(), branch_value->id)
        << "BRANCHIND must consume its own dispatch value, not the separate CALLIND target register.";
    EXPECT_EQ(call_operation->inputs.front(), call_value->id)
        << "CALLIND must consume its own function-pointer value, not BRANCHIND's local switch value.";
    EXPECT_EQ(call_boundary.target_value, std::optional<GlobalDfgId>{call_value->id});
    const std::vector<SemanticReportFunction> report_functions{{
        input, graph,
        "void switch_then_indirect_call(unsigned long long dispatch, void (*target)(void)) {\n"
        "    switch (dispatch) {\n"
        "    case 0: target(); return;\n"
        "    default: return;\n"
        "    }\n"
        "}"}};
    verify_semantic_reports(
        *global_dfg, "S3_7BranchindSwitchEdgesStaySeparateFromCallindDispatch",
        "A recovered local BRANCHIND switch reaches either one block with a real CALLIND or a return block. The "
        "branch target remains local CFG control flow; only CALLIND creates an indirect function-target fact, and "
        "that call remains unresolved without machine evidence for its callee.",
        report_functions, model,
        {"BRANCHIND contributes two local CFG successors and no call boundary.",
         "CALLIND contributes the sole indirect call boundary; no candidate target row is invented without evidence."},
        {"The CALLIND target remains an open unknown function candidate."},
        {"The jump-table/branch target is treated as a virtual-function or CALLIND target.",
         "The two local switch destinations prove a closed indirect function target set."},
        {},
        {GlobalDfgSliceOrigin{input.function.key, branch_value->id, false, graph->graph_version},
         GlobalDfgSliceOrigin{input.function.key, call_value->id, false, graph->graph_version}},
        {}, std::numeric_limits<std::size_t>::max(), {}, true);

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build" && span.outcome == "partial";
    })) << "The semantic build trace must preserve the unresolved indirect function target.";
}

/// Verifies a receiver-adjusting tail thunk returns the real callee's RAX through the caller's one matching frame.
/// The fifth stack argument distinguishes a correct tail continuation from an invented extra return-address shift.
TEST(ClassRecoveryControlTransferIntegration, TailAdjustorKeepsOneReturnFrameAndFifthStackArgument) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t caller_entry = 0x938000U;
    constexpr std::uint64_t adjustor_entry = 0x938100U;
    constexpr std::uint64_t method_entry = 0x938200U;
    const std::string caller_name{"tail_adjustor_caller"};
    const std::string adjustor_name{"tail_adjustor_thunk"};
    const std::string method_name{"tail_adjustor_method"};
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rdx = storage("register", 0x10U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto adjustment = storage("unique", adjustor_entry + 0x100U, 8U);
    const auto receiver_address = storage("unique", method_entry + 0x100U, 8U);
    const auto receiver_value = storage("unique", method_entry + 0x108U, 8U);
    const auto fifth_argument = storage("unique", method_entry + 0x110U, 8U);
    const auto extra_address = storage("unique", method_entry + 0x118U, 8U);
    const auto extra_value = storage("unique", method_entry + 0x120U, 8U);
    const auto combined_value = storage("unique", method_entry + 0x128U, 8U);

    FlowInfo caller_call_flow;
    caller_call_flow.kind = FlowKind::call;
    caller_call_flow.target = Address{AddressSpaceId{"ram"}, adjustor_entry};
    caller_call_flow.has_fallthrough = true;
    auto caller = function_input(
        caller_name, "ram", caller_entry,
        {one_operation_instruction(caller_name, "ram", caller_entry,
                                   operation(PcodeOpcode::copy, storage("stack", 0x20U, 8U), {rdx})),
         one_operation_instruction(caller_name, "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::copy, storage("stack", 0x28U, 8U),
                                             {storage("const", 0xdeadU, 8U)})),
         one_operation_instruction(caller_name, "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", adjustor_entry, 8U)}), caller_call_flow),
         one_operation_instruction(caller_name, "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::int_add, combined_value, {rax, storage("const", 1U, 8U)})),
         one_operation_instruction(caller_name, "ram", caller_entry + 4U,
                                   operation(PcodeOpcode::copy, rax, {combined_value})),
         one_operation_instruction(caller_name, "ram", caller_entry + 5U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow())});

    auto adjustor = function_input(
        adjustor_name, "ram", adjustor_entry,
        {one_operation_instruction(adjustor_name, "ram", adjustor_entry,
                                   operation(PcodeOpcode::int_sub, adjustment, {rcx, storage("const", 0x10U, 8U)})),
         one_operation_instruction(adjustor_name, "ram", adjustor_entry + 1U,
                                   operation(PcodeOpcode::copy, rcx, {adjustment})),
         one_operation_instruction(adjustor_name, "ram", adjustor_entry + 2U,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", method_entry, 8U)}),
                                   branch_flow("ram", method_entry))});

    auto method = function_input(
        method_name, "ram", method_entry,
        {one_operation_instruction(method_name, "ram", method_entry,
                                   operation(PcodeOpcode::int_add, receiver_address,
                                             {rcx, storage("const", 0x20U, 8U)})),
         one_operation_instruction(method_name, "ram", method_entry + 1U,
                                   operation(PcodeOpcode::load, receiver_value,
                                             {storage("const", 1U, 8U), receiver_address}, memory_space("ram"))),
         one_operation_instruction(method_name, "ram", method_entry + 2U,
                                   operation(PcodeOpcode::copy, fifth_argument,
                                             {storage("stack", 0x28U, 8U)})),
         one_operation_instruction(method_name, "ram", method_entry + 3U,
                                   operation(PcodeOpcode::int_add, extra_address,
                                             {fifth_argument, storage("const", 0x40U, 8U)})),
         one_operation_instruction(method_name, "ram", method_entry + 4U,
                                   operation(PcodeOpcode::load, extra_value,
                                             {storage("const", 1U, 8U), extra_address}, memory_space("ram"))),
         one_operation_instruction(method_name, "ram", method_entry + 5U,
                                   operation(PcodeOpcode::int_add, combined_value,
                                             {receiver_value, extra_value})),
         one_operation_instruction(method_name, "ram", method_entry + 6U,
                                   operation(PcodeOpcode::copy, rax, {combined_value})),
         one_operation_instruction(method_name, "ram", method_entry + 7U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow())});

    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;
    const auto effects = stack_frame_effect_profile(profile);
    for (auto* function : {&caller, &adjustor, &method}) {
        function->calling_convention_profile = profile;
        function->effect_profile = effects;
    }
    const std::vector<GlobalDfgFunctionInput> inputs{caller, adjustor, method};
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_batch = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_batch) << graph_batch.error().message;
    ASSERT_EQ(graph_batch->size(), inputs.size());
    const auto caller_graph = (*graph_batch)[0];
    const auto adjustor_graph = (*graph_batch)[1];
    const auto method_graph = (*graph_batch)[2];
    ASSERT_TRUE(caller_graph);
    ASSERT_TRUE(adjustor_graph);
    ASSERT_TRUE(method_graph);
    ASSERT_EQ(caller_graph->call_boundaries.size(), 1U);
    ASSERT_EQ(adjustor_graph->call_boundaries.size(), 1U);
    const auto& caller_call = caller_graph->call_boundaries.front();
    const auto& tail_call = adjustor_graph->call_boundaries.front();
    EXPECT_EQ(caller_call.kind, GlobalDfgCallKind::direct);
    EXPECT_EQ(caller_call.direct_target, std::optional<std::uint64_t>{adjustor_entry});
    EXPECT_EQ(tail_call.kind, GlobalDfgCallKind::tail);
    EXPECT_EQ(tail_call.direct_target, std::optional<std::uint64_t>{method_entry});
    EXPECT_EQ(adjustor_graph->operations.size(), 3U)
        << "The adjustor ends at its BRANCH; no synthetic CALL, post-tail continuation, or RETURN belongs in it.";
    EXPECT_FALSE(std::ranges::any_of(adjustor_graph->operations, [](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::return_op ||
               operation.low_pcode.opcode == PcodeOpcode::call ||
               operation.low_pcode.opcode == PcodeOpcode::call_ind;
    }));
    EXPECT_FALSE(std::ranges::any_of(adjustor_graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.call_site == tail_call.id;
    })) << "A tail transfer preserves its caller continuation and creates no post-call effect frame.";

    const auto caller_stack_argument = std::ranges::find_if(
        caller_graph->values, [](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::operation_output &&
                   value.storage == std::optional<StorageLocation>{storage("stack", 0x20U, 8U)};
        });
    const auto callee_return_value = std::ranges::find_if(
        method_graph->values, [&](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::operation_output &&
                   value.storage == std::optional<StorageLocation>{rax};
        });
    ASSERT_NE(caller_stack_argument, caller_graph->values.end());
    ASSERT_NE(callee_return_value, method_graph->values.end());
    const auto stack_route = global_dfg->resolve_call_input(
        tail_call.id, GlobalDfgLocation{storage("stack", 0x28U, 8U), false, {}});
    ASSERT_TRUE(stack_route) << (stack_route ? "" : stack_route.error().message);
    EXPECT_FALSE(stack_route->has_unresolved_remainder) << stack_route->incomplete_reason;
    ASSERT_EQ(stack_route->alternatives.size(), 1U);
    EXPECT_EQ(stack_route->alternatives.front().value.function, std::optional<FunctionKey>{caller.function.key});
    EXPECT_EQ(stack_route->alternatives.front().value.value_id,
              std::optional<GlobalDfgId>{caller_stack_argument->id})
        << "C's fifth stack argument maps through the tail transfer and the caller's one real CALL frame. The "
           "decoy at caller entry +0x28 must not be selected by an invented second return-address shift.";

    const auto receiver_route = global_dfg->resolve_call_input(
        tail_call.id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(receiver_route) << (receiver_route ? "" : receiver_route.error().message);
    ASSERT_EQ(receiver_route->alternatives.size(), 1U);
    EXPECT_EQ(receiver_route->alternatives.front().value.function,
              std::optional<FunctionKey>{adjustor.function.key});
    ASSERT_TRUE(receiver_route->alternatives.front().value.value_id);
    const auto adjusted_receiver = std::ranges::find(
        adjustor_graph->values, *receiver_route->alternatives.front().value.value_id, &GlobalDfgValue::id);
    ASSERT_NE(adjusted_receiver, adjustor_graph->values.end());
    ASSERT_TRUE(adjusted_receiver->defining_operation);
    const auto receiver_definition = std::ranges::find(
        adjustor_graph->operations, *adjusted_receiver->defining_operation, &GlobalDfgOperation::id);
    ASSERT_NE(receiver_definition, adjustor_graph->operations.end());
    EXPECT_EQ(receiver_definition->low_pcode.opcode, PcodeOpcode::copy)
        << "The callee receiver is the adjusted RCX version produced before the tail transfer.";

    const auto returned = global_dfg->resolve_call_output(caller_call.id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(returned) << (returned ? "" : returned.error().message);
    EXPECT_FALSE(returned->has_unresolved_remainder) << returned->incomplete_reason;
    ASSERT_EQ(returned->alternatives.size(), 1U);
    EXPECT_EQ(returned->alternatives.front().value.function, std::optional<FunctionKey>{method.function.key});
    EXPECT_EQ(returned->alternatives.front().value.value_id,
              std::optional<GlobalDfgId>{callee_return_value->id})
        << "A's ordinary call receives C's RAX definition by following B's terminal tail edge.";

    FixtureOracleManifest manifest;
    manifest.case_id = "s3-7-tail-adjustor-matched-continuation";
    manifest.abi_profile_id = profile.id;
    manifest.pointer_width_bits = 64U;
    manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{method.function.key, Address{AddressSpaceId{"ram"}, method_entry + 1U}, 0U},
            8U, false, 0x20, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{method.function.key, Address{AddressSpaceId{"ram"}, method_entry + 4U}, 0U},
            8U, false, 0x40, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}}};
    manifest.machine_calls = {FixtureExpectedMachineCall{
        FixtureOperationAnchor{caller.function.key, Address{AddressSpaceId{"ram"}, caller_entry + 2U}, 0U},
        GlobalDfgCallKind::direct, adjustor_entry}};
    manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{method.function.key, Address{AddressSpaceId{"ram"}, method_entry + 1U}, 0U},
            0x20, 8U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{method.function.key, Address{AddressSpaceId{"ram"}, method_entry + 4U}, 0U},
            0x40, 8U, std::nullopt, false, SemanticEvidenceStrength::must}};
    const std::vector<FixtureOracleFunctionGraph> oracle_graphs{
        {caller.function.key, caller_graph}, {adjustor.function.key, adjustor_graph},
        {method.function.key, method_graph}};
    ASSERT_TRUE(verify_fixture_machine_manifest(manifest, oracle_graphs));

    const auto model_result = semantic_service->build(*global_dfg, manifest.case_id);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    verify_fixture_semantic_manifest(manifest, model, oracle_graphs);
    EXPECT_FALSE(std::ranges::any_of(model.indirect_call_targets, [&](const SemanticIndirectCallTargetFact& target) {
        return target.call_occurrence < model.occurrences.size() &&
               model.occurrences[target.call_occurrence].function_index < model.functions.size() &&
               model.functions[model.occurrences[target.call_occurrence].function_index].function ==
                   adjustor.function.key;
    })) << "A direct tail BRANCH must not be rewritten into an indirect virtual call.";

    const auto call_effect = std::ranges::find_if(caller_graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == std::optional<StorageLocation>{rax};
    });
    const auto caller_result = std::ranges::find_if(caller_graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::operation_output &&
               value.storage == std::optional<StorageLocation>{rax};
    });
    ASSERT_NE(call_effect, caller_graph->values.end());
    ASSERT_NE(caller_result, caller_graph->values.end());
    const auto callee_return_occurrence = fixture_occurrence(
        model, FixtureNodeAnchor{method.function.key, SemanticNodeKind::value, callee_return_value->id});
    const auto caller_effect_occurrence = fixture_occurrence(
        model, FixtureNodeAnchor{caller.function.key, SemanticNodeKind::value, call_effect->id});
    const auto caller_call_occurrence = fixture_occurrence(
        model, FixtureNodeAnchor{caller.function.key, SemanticNodeKind::operation, caller_call.operation});
    ASSERT_TRUE(callee_return_occurrence);
    ASSERT_TRUE(caller_effect_occurrence);
    ASSERT_TRUE(caller_call_occurrence);
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_return &&
               relation.source_occurrence == *callee_return_occurrence &&
               relation.destination_occurrence == *caller_effect_occurrence &&
               relation.boundary_occurrence == *caller_call_occurrence &&
               relation.transformation == SemanticTransformationKind::call_return;
    })) << "The semantic return relation must preserve the actual C-to-A RAX source under A's CALL boundary.";

    const auto caller_sum = std::ranges::find_if(caller_graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::operation_output &&
               value.storage == std::optional<StorageLocation>{combined_value};
    });
    ASSERT_NE(caller_sum, caller_graph->values.end());
    // The local arithmetic mapping and the matched interprocedural return are asserted separately so the caller's
    // INT_ADD remains a computed dependency instead of being mistaken for exact RAX identity.
    const auto local_return_flow = global_dfg->backward_value_flow(GlobalDfgValueFlowOrigin{
        caller.function.key, caller_result->id, caller_graph->graph_version, {}});
    EXPECT_TRUE(std::ranges::any_of(local_return_flow.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
        return transition.source == std::optional<GlobalDfgNodeRef>{GlobalDfgNodeRef{
                   caller.function.key, caller_graph->graph_version, call_effect->id, false}} &&
               transition.destination == GlobalDfgNodeRef{
                   caller.function.key, caller_graph->graph_version, caller_sum->id, false};
    })) << "A's post-call addition must expose the call result as one of its computed inputs.";

    const auto return_flow = global_dfg->backward_value_flow(GlobalDfgValueFlowOrigin{
        caller.function.key, call_effect->id, caller_graph->graph_version, {}});
    const auto forward_return_flow = global_dfg->forward_value_flow(GlobalDfgValueFlowOrigin{
        method.function.key, callee_return_value->id, method_graph->graph_version, {}});
    std::string return_flow_diagnostics;
    for (const auto& transition : return_flow.transitions) {
        return_flow_diagnostics += "\n  ";
        return_flow_diagnostics += transition.source
                                       ? transition.source->function.entity.value() + "/" +
                                             std::to_string(transition.source->id)
                                       : std::string{"<frontier>"};
        return_flow_diagnostics += " -> " + transition.destination.function.entity.value() + "/" +
                                  std::to_string(transition.destination.id) + " call-sites=" +
                                  std::to_string(transition.call_chain.size()) + " detail=" + transition.detail;
    }
    EXPECT_TRUE(std::ranges::any_of(return_flow.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
        return transition.source == std::optional<GlobalDfgNodeRef>{GlobalDfgNodeRef{
                   method.function.key, method_graph->graph_version, callee_return_value->id, false}} &&
               transition.destination == GlobalDfgNodeRef{
                   caller.function.key, caller_graph->graph_version, call_effect->id, false} &&
               !transition.call_chain.empty() &&
               transition.semantics == GlobalDfgValueFlowSemantics::exact_identity &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
               transition.certainty == GlobalDfgProofState::may;
    })) << "Backward flow must preserve C's exact RAX bit mapping and matched call path while retaining MAY confidence."
        << " visited=" << return_flow.visited_states << " incomplete=" << return_flow.incomplete << "/"
        << return_flow.incomplete_reason << " transitions=" << return_flow.transitions.size()
        << return_flow_diagnostics;
    EXPECT_TRUE(std::ranges::any_of(forward_return_flow.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
        return transition.source == std::optional<GlobalDfgNodeRef>{GlobalDfgNodeRef{
                   method.function.key, method_graph->graph_version, callee_return_value->id, false}} &&
               transition.destination == GlobalDfgNodeRef{
                   caller.function.key, caller_graph->graph_version, call_effect->id, false} &&
               !transition.call_chain.empty() &&
               transition.semantics == GlobalDfgValueFlowSemantics::exact_identity &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
               transition.certainty == GlobalDfgProofState::may;
    })) << "Forward flow must preserve C's exact RAX bit mapping and matched call path while retaining MAY confidence."
        << " visited=" << forward_return_flow.visited_states << " incomplete=" << forward_return_flow.incomplete << "/"
        << forward_return_flow.incomplete_reason << " transitions=" << forward_return_flow.transitions.size();

    const std::vector<SemanticReportFunction> report_functions{
        {caller, caller_graph,
         "struct Object { unsigned long long value_0x20; };\n"
         "struct Extra { unsigned char reserved[0x40]; unsigned long long value_0x40; };\n"
         "unsigned long long call_adjustor(Object *subobject, Extra *extra, uintptr_t ignored3,\n"
         "                                 uintptr_t ignored4) {\n"
         "    // The fixture stages extra in the outgoing fifth-argument slot at caller RSP+0x20.\n"
         "    return adjustor_thunk(subobject, extra, ignored3, ignored4, extra) + 1;\n"
         "}"},
        {adjustor, adjustor_graph,
         "unsigned long long adjustor_thunk(Object *subobject, Extra *second, uintptr_t ignored3,\n"
         "                                   uintptr_t ignored4, Extra *fifth) {\n"
         "    // Low P-code subtracts 0x10 from RCX, then ends with an out-of-body BRANCH.\n"
         "    // There is no local CALL or RETURN frame at this tail-transfer boundary.\n"
         "    return real_method((Object *)((char *)subobject - 0x10), second, ignored3, ignored4, fifth);\n"
         "}"},
        {method, method_graph,
         "unsigned long long real_method(Object *object, uintptr_t ignored2, uintptr_t ignored3,\n"
         "                               uintptr_t ignored4, Extra *fifth) {\n"
         "    return object->value_0x20 + fifth->value_0x40;\n"
         "}"}};
    const auto caller_rdx_entry = std::ranges::find_if(caller_graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::local_entry &&
               value.storage == std::optional<StorageLocation>{rdx};
    });
    const auto method_combined_value = std::ranges::find_if(method_graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::operation_output &&
               value.storage == std::optional<StorageLocation>{combined_value};
    });
    ASSERT_NE(caller_rdx_entry, caller_graph->values.end());
    ASSERT_NE(method_combined_value, method_graph->values.end());
    std::vector<GlobalDfgSliceOrigin> traversal_origins{
        GlobalDfgSliceOrigin{caller.function.key, call_effect->id, false, caller_graph->graph_version},
        GlobalDfgSliceOrigin{caller.function.key, caller_rdx_entry->id, false, caller_graph->graph_version},
        GlobalDfgSliceOrigin{adjustor.function.key, adjusted_receiver->id, false, adjustor_graph->graph_version},
        GlobalDfgSliceOrigin{method.function.key, method_combined_value->id, false, method_graph->graph_version}};
    verify_semantic_reports(
        *global_dfg, "S3_7TailAdjustorKeepsOneReturnFrameAndFifthStackArgument",
        "A calls an RCX-adjusting thunk B with a fifth pointer argument in its outgoing stack slot. B subtracts "
        "0x10 from RCX and tail-branches to C without a local CALL or RETURN. C reads fields at adjusted receiver "
        "+0x20 and fifth-argument pointee +0x40, computes RAX, and returns through A's one real call frame. A "
        "different decoy at entry-RSP+0x28 makes an extra tail return-address shift observable.",
        report_functions, model,
        {"The receiver adjustment is applied before C reads its +0x20 field.",
         "C's entry-RSP+0x28 fifth argument resolves to A's outgoing entry-RSP+0x20 RDX store through one normal "
         "CALL and one frame-preserving tail branch.",
         "A's call-return relation and backward value-flow route preserve C's exact RAX bit mapping with MAY confidence.",
         "The return transition carries exact identity ranges while A's following INT_ADD remains computed."},
        {"The context-qualified field evidence does not name source-level types beyond its observed ranges."},
        {"The tail branch adds a second return-address frame or selects A's +0x28 decoy.",
         "The adjustor receives a synthetic post-tail CALL effect or RETURN instruction.",
         "The branch target is treated as a virtual function or indirect CALL."},
        {}, std::move(traversal_origins),
        {"The C RAX result reaches A's post-call RAX effect through the matched tail continuation.",
         "C's fifth argument traces back through A's stack STORE without an extra return-address displacement."},
        std::numeric_limits<std::size_t>::max(), {}, true);

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.resolve_call_output";
    })) << "The output resolver must expose the nested tail continuation in telemetry.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.backward_value_flow";
    })) << "The backward traversal boundary must be observable while tracing the returned RAX value.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.forward_value_flow";
    })) << "The forward traversal boundary must be observable while tracing the same return route.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build" && span.outcome == "ok";
    })) << "The semantic build boundary must record a successful complete model for the known tail path.";
}

} // namespace recode::services::class_recovery::stress_tests
