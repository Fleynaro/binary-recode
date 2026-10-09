/// This module validates BSim signatures and similarity against executable PE fixtures and Ghidra-derived reference values.
module;

#include <gtest/gtest.h>

export module bsim_similarity_integration_tests;

import decompiler;
import pe_loader;
import recode.decompiler;
import recode.core;
import recode.service.bsim;
import recode.service.bsim.decompiler_adapter;
import sleigh_runtime;
import std;

namespace {

/// Bridges the loaded PE image into the decompiler's immutable memory contract.
class PeMemoryProvider final : public recode::decompiler::MemoryProvider {
public:
    /// Keeps the parsed image alive for every Sleigh/decompiler read.
    explicit PeMemoryProvider(std::shared_ptr<const pe::LoadedPeImage> image) : image_(std::move(image)) {}

    /// Reads exactly the requested virtual image range and preserves loader diagnostics.
    [[nodiscard]] std::expected<std::vector<std::uint8_t>, recode::decompiler::ProviderError>
    read(std::uint64_t address, std::size_t size) const override {
        const auto bytes = image_->read_memory(address, size);
        if (!bytes)
            return std::unexpected(recode::decompiler::ProviderError{bytes.error().message});
        return *bytes;
    }

private:
    std::shared_ptr<const pe::LoadedPeImage> image_;
};

/// Creates a stable value identity for one exported fixture function.
[[nodiscard]] recode::core::FunctionSnapshot snapshot_for(std::string name, std::uint64_t address) {
    recode::core::FunctionSnapshot snapshot;
    snapshot.key = {recode::core::EntityId{"bsim-fixture-" + name},
                    recode::core::Address{recode::core::AddressSpaceId{"ram"}, address}};
    snapshot.name = std::move(name);
    return snapshot;
}

/// Finds one named exported fixture address without relying on PE function order.
[[nodiscard]] std::optional<std::uint64_t> exported_address(const pe::LoadedPeImage& image, std::string_view name) {
    for (const auto& symbol : image.exported_symbols())
        if (symbol.name && *symbol.name == name)
            return symbol.address_va;
    return std::nullopt;
}

/// Returns the PE exception-table end address for one exported function.
[[nodiscard]] std::optional<std::uint64_t> runtime_end(const pe::LoadedPeImage& image, std::uint64_t address) {
    for (const auto& entry : image.exception_functions())
        if (entry.begin_va == address)
            return entry.end_va;
    return std::nullopt;
}

/// Finds a conservative scan boundary for an exported leaf function absent from the PE unwind table.
/// @param image Parsed fixture containing exported symbols and runtime-function entries.
/// @param address Export address whose body end needs a fallback.
/// @return The closest later executable entry, or a bounded 0x200-byte fallback when no entry follows.
[[nodiscard]] std::uint64_t fallback_function_bound(const pe::LoadedPeImage& image, std::uint64_t address) {
    constexpr std::uint64_t fallback_size = 0x200U;
    auto bound = address <= std::numeric_limits<std::uint64_t>::max() - fallback_size
                     ? address + fallback_size
                     : std::numeric_limits<std::uint64_t>::max();
    // Leaf exports may have no unwind row, so stop at the first independently known code entry instead of scanning it.
    for (const auto& symbol : image.exported_symbols())
        if (!symbol.forwarded && symbol.address_va > address && image.is_executable(symbol.address_va))
            bound = std::min(bound, symbol.address_va);
    for (const auto& entry : image.exception_functions())
        if (entry.begin_va > address && image.is_executable(entry.begin_va))
            bound = std::min(bound, entry.begin_va);
    return bound;
}

/// Trims exception-table padding so native decompilation receives Ghidra's code body boundary.
/// @param pcode Sleigh decoder used to validate each instruction in the bounded body.
/// @param address Export address where the fixture function begins.
/// @param upper_bound Exclusive end address from the PE exception table or fallback range.
/// @param name Export name included in invalid-range diagnostics.
/// @return Exclusive address after the final terminal instruction, or the supplied bound when none is found.
/// @throws std::runtime_error If decoding fails or the provider returns an invalid instruction range.
[[nodiscard]] std::uint64_t function_body_end(const recode::decompiler::SleighPcodeProvider& pcode,
                                              std::uint64_t address, std::uint64_t upper_bound,
                                              std::string_view name) {
    std::uint64_t cursor = address;
    std::uint64_t last_terminal_end = address;
    while (cursor < upper_bound) {
        const auto decoded = pcode.decode(cursor);
        if (!decoded)
            throw std::runtime_error("Unable to decode fixture while finding function body end: " +
                                     decoded.error().message);
        if (decoded->length == 0 || decoded->length > upper_bound - cursor)
            throw std::runtime_error("Fixture decoder returned an invalid function-body instruction range for " +
                                     std::string(name) + " (entry " + std::to_string(address) + ") at " +
                                     std::to_string(cursor) + " (bound " + std::to_string(upper_bound) + ", length " +
                                     std::to_string(decoded->length) + ")");
        cursor += decoded->length;
        if (decoded->flow.terminal)
            last_terminal_end = cursor;
    }
    return last_terminal_end == address ? upper_bound : last_terminal_end;
}

/// Decompiles every requested fixture export through PE, Sleigh, native Decompiler, and BSim.
/// @param image Parsed executable image whose named exports are decompiled.
/// @param names Export names to analyze; every name must resolve to an executable fixture symbol.
/// @return Similarity results keyed by the requested export name.
/// @throws std::runtime_error If an export is missing, decompilation fails, or BSim analysis rejects a result.
[[nodiscard]] std::map<std::string, recode::core::contracts::FunctionSimilarityResult>
analyze_fixture(const std::shared_ptr<const pe::LoadedPeImage>& image, const std::vector<std::string>& names) {
    auto memory = std::make_shared<PeMemoryProvider>(image);
    auto pcode = std::make_shared<recode::decompiler::SleighPcodeProvider>(
        sleigh_runtime::resolve_sla_path("x86-64.sla"), memory,
        std::vector<std::pair<std::string, std::uint64_t>>{
            {"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}});
    recode::decompiler::ProviderContext providers;
    providers.pcode = pcode;
    providers.memory = memory;
    recode::decompiler::Decompiler decompiler(recode::decompiler::make_x86_64_architecture(), std::move(providers));
    recode::services::bsim::BsimService service;
    std::map<std::string, recode::core::contracts::FunctionSimilarityResult> results;
    for (const auto& name : names) {
        const auto address = exported_address(*image, name);
        if (!address)
            throw std::runtime_error("Fixture export is missing: " + name);
        const auto exception_end = runtime_end(*image, *address).value_or(fallback_function_bound(*image, *address));
        const auto end = function_body_end(*pcode, *address, exception_end, name);
        recode::decompiler::DecompilationResult native;
        try {
            native = decompiler.decompile(
                recode::decompiler::FunctionDescription{name, *address, end, false, true, 0x49, 3, 1, 0});
        } catch (const ghidra::LowlevelError& error) {
            throw std::runtime_error("Native decompiler threw while analyzing fixture export " + name + ": " +
                                     error.explain);
        } catch (const std::exception& error) {
            throw std::runtime_error("Native decompiler threw while analyzing fixture export " + name + ": " +
                                     error.what());
        } catch (...) {
            throw std::runtime_error("Native decompiler threw while analyzing fixture export: " + name);
        }
        auto result = recode::services::bsim::analyze_decompiler(service, snapshot_for(name, *address), native);
        if (!result)
            throw std::runtime_error("BSim analysis failed for " + name + ": " + result.error().message);
        std::cout << name << " features=" << result->features.hashes.size()
                  << " vector_entries=" << result->vector.entries.size() << " vector_length=" << result->vector.length
                  << '\n';
        results.emplace(name, std::move(*result));
    }
    return results;
}

/// Compares a named pair and returns its cosine while retaining diagnostic output.
[[nodiscard]] double cosine(const std::map<std::string, recode::core::contracts::FunctionSimilarityResult>& results,
                            const recode::services::bsim::BsimService& service, std::string_view first,
                            std::string_view second) {
    const auto comparison =
        service.compare(results.at(std::string(first)).vector, results.at(std::string(second)).vector);
    if (!comparison)
        throw std::runtime_error("BSim comparison failed: " + comparison.error().message);
    return comparison->cosine;
}

// Original behavior under test:
// Ghidra/Features/Decompiler/src/main/java/ghidra/app/decompiler/DecompInterface.java
// (`generateSignatures`) and Ghidra/Framework/Generic/src/main/java/generic/lsh/vector/LSHCosineVector.java
// (`compare`).
/// Stores one scalar oracle row generated by the PyGhidra BSim reference script.
struct GhidraCosineReference {
    std::string_view first;
    std::string_view second;
    double expected;
};

} // namespace

/// Verifies semantic twin families outrank an unrelated fixture utility after the real analysis pipeline.
TEST(BsimSimilarityIntegration, SemanticTwinsRankAboveUnrelatedFunctions) {
    auto loaded = pe::PeLoader::load_file(BSIM_FIXTURE_PATH);
    ASSERT_TRUE(loaded.has_value()) << loaded.error().message;
    auto image = std::make_shared<pe::LoadedPeImage>(std::move(*loaded));
    const std::vector<std::string> names{"sort_insertion_ascending",
                                         "sort_selection_ascending",
                                         "find_first_linear",
                                         "find_first_reverse",
                                         "maximum_scan",
                                         "maximum_pairwise",
                                         "absolute_branch",
                                         "absolute_mask",
                                         "checksum_forward",
                                         "checksum_reverse",
                                         "rotate_left32",
                                         "population_count"};
    std::map<std::string, recode::core::contracts::FunctionSimilarityResult> results;
    try {
        results = analyze_fixture(image, names);
    } catch (const std::exception& error) {
        FAIL() << error.what();
    }
    ASSERT_EQ(results.size(), names.size());
    recode::services::bsim::BsimService service;

    const std::vector<std::pair<std::string, std::string>> twin_pairs{
        {"sort_insertion_ascending", "sort_selection_ascending"},
        {"find_first_linear", "find_first_reverse"},
        {"maximum_scan", "maximum_pairwise"},
        {"absolute_branch", "absolute_mask"},
        {"checksum_forward", "checksum_reverse"}};
    for (const auto& [first, second] : twin_pairs) {
        const auto twin_score = cosine(results, service, first, second);
        const auto unrelated_score = cosine(results, service, first, "population_count");
        std::cout << first << " vs " << second << " cosine=" << twin_score
                  << "; vs population_count=" << unrelated_score << '\n';
        SCOPED_TRACE(first + " vs " + second);
        EXPECT_GT(twin_score, unrelated_score);
    }
}

/// Verifies native BSim cosine values against the real Ghidra weighted-vector oracle.
TEST(BsimGhidraDifferential, CosineMatchesGeneratedReference) {
    auto loaded = pe::PeLoader::load_file(BSIM_FIXTURE_PATH);
    ASSERT_TRUE(loaded.has_value()) << loaded.error().message;
    auto image = std::make_shared<pe::LoadedPeImage>(std::move(*loaded));
    const std::vector<std::string> names{"sort_insertion_ascending",
                                         "sort_selection_ascending",
                                         "find_first_linear",
                                         "find_first_reverse",
                                         "maximum_scan",
                                         "maximum_pairwise",
                                         "absolute_branch",
                                         "absolute_mask",
                                         "checksum_forward",
                                         "checksum_reverse",
                                         "hash_fnv_indexed",
                                         "hash_fnv_pointer",
                                         "population_count",
                                         "rotate_left32",
                                         "gcd_unsigned",
                                         "byte_swap32",
                                         "dot_product"};
    std::map<std::string, recode::core::contracts::FunctionSimilarityResult> results;
    try {
        results = analyze_fixture(image, names);
    } catch (const std::exception& error) {
        FAIL() << error.what();
    }
    ASSERT_EQ(results.size(), names.size());
    recode::services::bsim::BsimService service;

    // The report records twelve decimal places.  A 1e-9 absolute tolerance is
    // wider than its rounding error while remaining tight enough to expose a
    // feature, weighting, or sparse-vector semantic discrepancy.
    constexpr double tolerance = 1.0e-9;
    const std::array references{
        GhidraCosineReference{"sort_insertion_ascending", "sort_selection_ascending", 0.468167012437},
        GhidraCosineReference{"find_first_linear", "find_first_reverse", 0.368269612427},
        GhidraCosineReference{"maximum_scan", "maximum_pairwise", 0.506475504474},
        GhidraCosineReference{"absolute_branch", "absolute_mask", 0.278411266547},
        GhidraCosineReference{"checksum_forward", "checksum_reverse", 0.534143648735},
        GhidraCosineReference{"hash_fnv_indexed", "hash_fnv_pointer", 0.463203124201},
        GhidraCosineReference{"sort_insertion_ascending", "population_count", 0.068833330995},
        GhidraCosineReference{"find_first_linear", "rotate_left32", 0.032044763447},
        GhidraCosineReference{"maximum_scan", "byte_swap32", 0.0},
        GhidraCosineReference{"absolute_branch", "dot_product", 0.117323068846},
        GhidraCosineReference{"checksum_forward", "gcd_unsigned", 0.0},
        GhidraCosineReference{"hash_fnv_indexed", "population_count", 0.097416143659}};
    for (const auto& reference : references) {
        const double actual = cosine(results, service, reference.first, reference.second);
        SCOPED_TRACE(std::string(reference.first) + " vs " + std::string(reference.second));
        EXPECT_NEAR(actual, reference.expected, tolerance);
    }
}
