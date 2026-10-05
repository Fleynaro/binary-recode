// Module purpose: This module declares the function-similarity search service boundary. It keeps shared callers
// independent of runtime infrastructure so implementations can be composed or replaced without changing the core
// interface.
export module recode.core.contracts.bsim;

import std;
import recode.core.diagnostics;
import recode.core.function;

export namespace recode::core::contracts {

/// Carries one sparse weighted feature entry through an implementation-neutral contract.
struct SimilarityVectorEntry {
    /// Stable hash identifying the function feature represented by this entry.
    std::uint32_t hash{};
    /// Number of times this feature occurs in the function.
    std::uint16_t term_frequency{};
    /// Inverse document frequency weight assigned to this feature.
    std::uint16_t idf{};
    /// Weighted feature value used in similarity comparison.
    double coefficient{};
};

/// Represents a normalized sparse similarity vector and its aggregate statistics.
struct SimilarityVector {
    /// Sparse feature entries and their weights used for similarity comparison.
    std::vector<SimilarityVectorEntry> entries;
    /// Total length of the function feature sequence.
    double length{};
    /// Number of feature hashes in the vector.
    std::uint64_t hash_count{};
    /// Number of distinct feature hashes in the vector.
    std::uint64_t unique_hash{};
};

/// Contains the raw feature hashes emitted by a function feature extractor.
/// The sequence is sorted but intentionally retains duplicate hashes.
struct FunctionSimilarityFeatures {
    /// Function identity or snapshot to which this value applies.
    std::optional<FunctionKey> function;
    /// Deterministic instruction or function hashes used for similarity matching.
    std::vector<std::uint32_t> hashes;
    /// Entry addresses of functions called directly by this function.
    std::vector<std::uint64_t> direct_call_addresses;
    /// Whether feature extraction encountered operations it cannot represent.
    bool has_unimplemented{};
    /// Whether feature extraction encountered invalid or incomplete data.
    bool has_bad_data{};
    /// Feature extraction settings encoded for compatibility with the matching database.
    std::uint32_t settings{};
    /// Combined hash used to identify the complete function feature set.
    std::uint64_t overall_hash{};
};

/// Carries the intermediate counters produced while comparing two sparse vectors.
struct SimilarityComparison {
    /// Cosine similarity between the two function vectors.
    double cosine{};
    /// Dot product of the two function vectors.
    double dot_product{};
    /// Number of hashes in the first vector.
    std::uint64_t first_hash_count{};
    /// Number of hashes in the second vector.
    std::uint64_t second_hash_count{};
    /// Number of hashes shared by the two vectors.
    std::uint64_t intersect_count{};
    /// Smaller hash count of the two vectors.
    std::uint64_t minimum_count{};
    /// Larger hash count of the two vectors.
    std::uint64_t maximum_count{};
    /// Number of shared hashes whose relative ordering differs.
    std::uint64_t flipped_count{};
    /// Number of hashes that differ between the vectors.
    std::uint64_t difference_count{};
    /// Statistical significance assigned to the similarity result.
    double significance{};
};

/// Holds the complete value result for one function.
struct FunctionSimilarityResult {
    /// Canonical features extracted from the function before vectorization.
    FunctionSimilarityFeatures features;
    /// Similarity vector calculated from the function features.
    SimilarityVector vector;
};

/// Configures native Ghidra signature settings and vector resource selection.
struct SimilarityOptions {
    /// Bit flags controlling function-feature extraction and matching.
    std::uint32_t settings{0x49U};
    /// Processor language identity used to select decoding rules.
    std::string language_id{"x86:LE:64:default"};
    /// Directory containing the external similarity resources.
    std::filesystem::path resource_directory;
};

/// Defines an implementation-independent function-similarity service contract.
class IFunctionSimilarityService {
public:
    /// Releases a similarity service through its contract.
    virtual ~IFunctionSimilarityService() = default;

    /// Validates and canonicalizes the sorted feature result produced by analysis.
    /// @param features Extracted function features to analyze for similarity.
    [[nodiscard]] virtual Result<FunctionSimilarityFeatures>
    generate_signature(const FunctionSimilarityFeatures& features) const = 0;

    /// Generates the weighted sparse vector for one analyzed function result.
    /// @param features Extracted function features to analyze for similarity.
    [[nodiscard]] virtual Result<SimilarityVector>
    generate_vector(const FunctionSimilarityFeatures& features) const = 0;

    /// Generates both the analyzed feature result and weighted vector in one pass.
    /// @param features Extracted function features to analyze for similarity.
    [[nodiscard]] virtual Result<FunctionSimilarityResult>
    analyze(const FunctionSimilarityFeatures& features) const = 0;

    /// Compares two vectors using cosine and Ghidra’s significance calculation.
    /// @param first First similarity vector to compare.
    /// @param second Second similarity vector to compare.
    [[nodiscard]] virtual Result<SimilarityComparison> compare(const SimilarityVector& first,
                                                               const SimilarityVector& second) const = 0;
};

} // namespace recode::core::contracts
