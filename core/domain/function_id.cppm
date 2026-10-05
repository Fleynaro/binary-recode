// Module purpose: This module defines stable function identity used by matching and analysis. Keeping this vocabulary
// in core lets services and persistence exchange the same meaning without coupling values to project lifecycle or
// native implementations.
export module recode.core.function_id;

import std;
import recode.core.analysis_fact;
import recode.core.function;
import recode.core.identifiers;

export namespace recode::core {

/// Captures parent/child hashes used by relation-aware Function ID scoring.
struct FunctionHashFamily {
    /// Hash of the full function instruction sequence.
    std::string full_hash;
    /// Hash of the function-specific instruction sequence.
    std::string specific_hash;
    /// Hashes of functions called by this function.
    std::vector<std::string> child_hashes;
    /// Hashes of functions that call this function.
    std::vector<std::string> parent_hashes;
};

/// Stores one immutable Function ID candidate and score evidence.
struct FunctionIdCandidate {
    /// Library identity that provides the associated function metadata.
    std::string library;
    /// Name used to identify, display, or resolve this value.
    std::string name;
    /// Similarity score assigned to this function match.
    double score{};
    /// Function ID database used by the matching operation.
    std::string database;
    /// Whether this candidate satisfies the configured trusted-match threshold.
    bool trusted{};
};

/// Selects thresholds, language filters, and relation policy for a query.
struct FunctionIdOptions {
    /// Minimum score required to publish a function label.
    double label_threshold{0.0};
    /// Minimum score required to create a match bookmark.
    double bookmark_threshold{0.0};
    /// Whether relation-based matching is forced for the query.
    bool force_relations{};
    /// Language identities allowed by the resource query.
    std::vector<std::string> language_filters;
    /// Database identities allowed by the resource query.
    std::vector<std::string> database_filters;
};

/// Returns a structured result without directly renaming a project function.
struct FunctionIdResult {
    /// Function identity or snapshot to which this value applies.
    FunctionKey function;
    /// Deterministic instruction or function hashes used for similarity matching.
    FunctionHashFamily hashes;
    /// The candidates associated with this function ID result.
    std::vector<FunctionIdCandidate> candidates;
    /// Value selected from the candidate set.
    std::optional<FunctionIdCandidate> selected;
    /// Whether the best match meets the label threshold.
    bool label_threshold_met{};
    /// Analysis evidence that supports the associated fact or conclusion.
    AnalysisEvidence evidence;
};

} // namespace recode::core
