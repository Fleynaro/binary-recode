// Module purpose: This module supplies real PE fixtures and reusable setup for analyzer integration tests.
// It keeps production PE/Sleigh decoding separate from the analyzer passes under test, matching Ghidra harnesses that
// explicitly disassemble fixture bytes before scheduling a single target analyzer.
module;

#include <gtest/gtest.h>

export module analyzer_test_support;

export import analyzer;
import analyzer_pdb_universal;
import std;

// The support library also exports inline fixture helpers to test module
// consumers, which requires the same MSVC static-library emission workaround.
#if defined(_MSC_VER)
#define GHIDRA_ANALYZER_TEST_MODULE_EXPORT __declspec(dllexport)
#else
#define GHIDRA_ANALYZER_TEST_MODULE_EXPORT
#endif

export namespace recode::analyzer::tests {

/// Loads a named executable from one analyzer's fixture directory without copying it to shared test data.
/// @param fixture Analyzer directory name whose `tests/data` folder owns the executable.
/// @param executable_name File name within that fixture directory; it must be a file name, not a path.
/// @return An analysis context backed by the parsed PE image and the x86-64 language specification.
/// @throws std::runtime_error When the executable cannot be loaded.
[[nodiscard]] GHIDRA_ANALYZER_TEST_MODULE_EXPORT AnalysisContext load_fixture(std::string_view fixture,
                                                                                std::string_view executable_name) {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / std::string(fixture) / "tests" / "data" /
                      std::string(executable_name);
    auto image = pe::PeLoader::load_file(path);
    if (!image) {
        throw std::runtime_error(image.error().message);
    }
    return AnalysisContext(std::move(*image), "x86-64.sla");
}

/// Loads the conventional checked-in x64 fixture through the production PE/Sleigh providers.
/// @param fixture Analyzer directory name whose `tests/data` folder owns the executable.
/// @return An analysis context backed by the parsed PE image and the x86-64 language specification.
/// @throws std::runtime_error When the conventional fixture cannot be loaded.
[[nodiscard]] GHIDRA_ANALYZER_TEST_MODULE_EXPORT AnalysisContext load_fixture(std::string_view fixture) {
    const std::string executable_name = "test_" + std::string(fixture) + ".exe";
    return load_fixture(fixture, executable_name);
}

/// Resolves a named procedure in the adjacent PDB without adding a symbol or function to the analysis context.
/// @param context PE-backed analysis context whose input executable has the sibling PDB.
/// @param procedure_name Exact readable CodeView procedure name.
/// @return Preferred virtual address for the PDB procedure, or no value if the PDB/name/section is unavailable.
[[nodiscard]] GHIDRA_ANALYZER_TEST_MODULE_EXPORT std::optional<Address>
find_pdb_function_address(const AnalysisContext& context, std::string_view procedure_name) {
    auto pdb_path = context.image().source_path();
    pdb_path.replace_extension(".pdb");
    const auto pdb = recode::pdb::universal::PdbReader::parse(pdb_path);
    if (!pdb)
        return std::nullopt;
    const auto procedure = std::ranges::find_if(pdb->symbols, [procedure_name](const auto& symbol) {
        return symbol.function && symbol.name == procedure_name;
    });
    if (procedure == pdb->symbols.end() || procedure->section == 0U ||
        procedure->section > context.image().sections().size())
        return std::nullopt;
    const auto& section = context.image().sections()[procedure->section - 1U];
    const auto rva = static_cast<std::uint64_t>(section.virtual_address) + procedure->offset;
    const auto address = context.image().rva_to_va(static_cast<pe::Rva>(rva));
    return address ? std::optional<Address>{*address} : std::nullopt;
}

/// Materializes every executable byte before running a Ghidra-equivalent analyzer fixture.
/// @param context PE-backed analysis context whose executable ranges should be decoded in place.
/// @return No direct value; decoded instructions and flow references become available to later analyzer passes.
/// @pre The context has a mapped executable image and a configured Sleigh language.
/// @post Every executable byte has been offered to the decoder while loader-created function bodies remain unchanged.
GHIDRA_ANALYZER_TEST_MODULE_EXPORT void prepare_fixture_listing(AnalysisContext& context) {
    for (const auto& region : context.image().memory_regions()) {
        if (!region.executable || region.size == 0U) {
            // The Ghidra fixture scripts pass executable memory only, leaving readable data bytes unclassified.
            continue;
        }
        const Address end = region.start + region.size - 1U;
        for (Address address = region.start;; ++address) {
            static_cast<void>(context.disassemble(address));
            if (address == end) {
                // Stop before incrementing the final valid address, which could wrap at the address-space boundary.
                break;
            }
        }
    }
}

/// Loads a fixture owned by the shared analyzer-infrastructure tests.
///
/// Shared tests are compiled through the aggregate analyzer support library,
/// while their data lives below `shared/tests/data` rather than a feature
/// analyzer directory. Keeping this path explicit prevents infrastructure
/// tests from depending on an unrelated analyzer's executable fixture.
[[nodiscard]] GHIDRA_ANALYZER_TEST_MODULE_EXPORT AnalysisContext load_shared_fixture(std::string_view fixture) {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "shared" / "tests" / "data" /
                      ("test_" + std::string(fixture) + ".exe");
    auto image = pe::PeLoader::load_file(path);
    if (!image) {
        throw std::runtime_error(image.error().message);
    }
    return AnalysisContext(std::move(*image), "x86-64.sla");
}

/// Describes a function body copied from a fixture's Ghidra Delta report.
struct ExpectedFunctionBody {
    Address entry{};
    std::vector<AddressRange> ranges;
};

/// Verifies complete byte ranges without reading a report at test runtime.
GHIDRA_ANALYZER_TEST_MODULE_EXPORT void expect_function_bodies(const AnalysisContext& context,
                                                               std::span<const ExpectedFunctionBody> expected) {
    for (const auto& row : expected) {
        const auto function = context.function_at(row.entry);
        ASSERT_NE(function, nullptr) << "missing function at 0x" << std::hex << row.entry;
        EXPECT_EQ(function->body_ranges, row.ranges);
    }
}

/// Records scheduler order and emits a data event from the first callback.
class RecordingAnalyzer final : public Analyzer {
public:
    /// Creates a recorder with an externally visible name and priority.
    RecordingAnalyzer(std::string name, std::int32_t priority, std::vector<std::string>& order, bool emit_data = false)
        : name_(std::move(name)), priority_(priority), order_(order), emit_data_(emit_data) {}

    /// Returns the recorder's deterministic scheduling contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return {name_, priority_, {EventKind::memory_added}, {}};
    }

    /// Records execution and optionally emits a new state event.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events, CancellationToken&) override {
        order_.push_back(name_);
        if (emit_data_ && !events.empty()) {
            static_cast<void>(context.add_data(DataObject{events.front().addresses.front(), 1, "test"}));
        }
    }

private:
    std::string name_;
    std::int32_t priority_;
    std::vector<std::string>& order_;
    bool emit_data_;
};

/// Raises a controlled analyzer error so manager failure propagation is tested.
class FailingAnalyzer final : public Analyzer {
public:
    /// Returns a minimal memory-triggered descriptor for the failure test.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return {"failing", 100, {EventKind::memory_added}, {}};
    }

    /// Throws a deterministic error that must be reported by the manager.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override {
        throw std::runtime_error("controlled analyzer failure");
    }
};

/// Observes add/remove lifecycle dispatch and the manager end callback.
class LifecycleAnalyzer final : public Analyzer {
public:
    /// Returns a function-add/change descriptor so lifecycle tests observe both entity creation and later edits.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return {"lifecycle", 100, {EventKind::function_added, EventKind::function_changed}, {}};
    }

    /// Records ordinary changed-state delivery.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override {
        ++added_count;
    }

    /// Records removed-state delivery separately from additions.
    void removed(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override {
        ++removed_count;
    }

    /// Records that all scheduler work has drained.
    void analysis_ended(AnalysisContext&, bool) override {
        ended = true;
    }

    std::size_t added_count{};
    std::size_t removed_count{};
    bool ended{};
};

/// Cancels after emitting a downstream event so pending-event cleanup can be tested.
class CancellingEmitter final : public Analyzer {
public:
    /// Returns a memory-triggered descriptor for the cancellation regression test.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return {"cancelling-emitter", 100, {EventKind::memory_added}, {}};
    }

    /// Emits data and then requests cancellation before downstream work can run.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken& cancellation) override {
        if (!events.empty()) {
            static_cast<void>(context.add_data(DataObject{events.front().addresses.front(), 1, "cancelled"}));
        }
        cancellation.cancel();
    }
};

/// Counts downstream callbacks that must not be replayed after cancellation.
class DataObserver final : public Analyzer {
public:
    /// Returns a data-triggered descriptor for pending-event cleanup verification.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return {"data-observer", 200, {EventKind::data_added}, {}};
    }

    /// Records every data event dispatched to this analyzer.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override {
        ++calls;
    }

    std::size_t calls{};
};

/// Records terminal lifecycle notification when prerequisite validation rejects a run.
class PrerequisiteLifecycleAnalyzer final : public Analyzer {
public:
    /// Returns a descriptor with an intentionally missing prerequisite.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return {"invalid-prerequisite", 100, {EventKind::memory_added}, {"missing-analyzer"}};
    }

    /// This callback must not run when prerequisite validation fails.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override {
        FAIL() << "analyzer ran despite a missing prerequisite";
    }

    /// Records the failed run's terminal lifecycle notification.
    void analysis_ended(AnalysisContext&, bool cancelled) override {
        ended = true;
        ended_as_cancelled = cancelled;
    }

    bool ended{};
    bool ended_as_cancelled{};
};

} // namespace recode::analyzer::tests
