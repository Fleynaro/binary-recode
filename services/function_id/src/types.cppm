export module function_id:types;

import std;
import recode.core.operand;

// Ported/adapted from Ghidra:
// Features/FunctionID/src/main/java/ghidra/feature/fid/hash/FunctionRecord.java
// Features/FunctionID/src/main/java/ghidra/feature/fid/db/LibraryRecord.java
// Features/FunctionID/src/main/java/ghidra/feature/fid/hash/FidHashQuad.java
// Features/FunctionID/src/main/java/ghidra/feature/fid/service/FidProgramSeeker.java

export namespace fid {

/// Names one byte in a FunctionID instruction or database record.
using Byte = std::uint8_t;

/// Identifies a failure while hashing, opening, or querying a FunctionID database.
enum class ErrorCode : std::uint8_t {
    invalid_input,
    io_failure,
    invalid_packed_item,
    invalid_zip,
    invalid_buffer_file,
    invalid_database,
    unsupported_schema,
    unsupported_architecture,
    malformed_record,
};

/// Carries a stable error category and an actionable diagnostic.
struct Error {
    ErrorCode code{};
    std::string message;
};

/// Reuses the canonical operand object facts while keeping FID-specific instruction masks local.
using OperandObjectKind = recode::core::OperandObject::Kind;
using OperandObject = recode::core::OperandObject;

/// Describes one instruction in the order used by FunctionBodyFunctionExtentGenerator.
/// The instruction mask and operand masks use the same byte ordering as the instruction bytes.
struct Instruction {
    std::vector<Byte> bytes;
    std::vector<Byte> instruction_mask;
    std::vector<std::vector<Byte>> operand_masks;
    std::vector<std::vector<OperandObject>> operands;
    bool is_call{};
    bool skip{};
};

/// Describes a relocation range supplied by the host program's memory model.
struct Relocation {
    std::uint64_t address{};
    std::size_t size{};
};

/// Reuses sorted relocation intervals to answer exact operand-overlap queries during FID hashing.
/// The index is immutable after construction so one analyzer pass can share it across every eligible function.
class RelocationIndex final {
private:
    /// Stores one valid half-open relocation interval, sorted by its first address.
    struct Range final {
        /// First byte included in the relocation interval.
        std::uint64_t begin{};
        /// First byte after the relocation interval.
        std::uint64_t end{};
    };

public:
    /// Builds an immutable interval index from host relocation records.
    /// @param relocations Relocation ranges in any order; zero-sized entries are ignored.
    /// @throws std::bad_alloc if the ranges or prefix maxima cannot be retained.
    /// @remarks Valid ranges are sorted once and paired with monotone prefix maxima. Ranges whose exclusive end
    /// overflows the address type are retained separately so their legacy unsigned-overlap behavior remains exact.
    explicit RelocationIndex(std::span<const Relocation> relocations) {
        ranges_.reserve(relocations.size());
        constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
        for (const auto& relocation : relocations) {
            if (relocation.size == 0U) {
                continue;
            }
            const auto size = static_cast<std::uint64_t>(relocation.size);
            if (size > maximum - relocation.address) {
                // Preserve the old wrapped-end predicate for malformed host metadata instead of normalizing it.
                overflowing_ranges_.push_back(relocation);
                continue;
            }
            ranges_.push_back(Range{relocation.address, relocation.address + size});
        }
        std::sort(ranges_.begin(), ranges_.end(), [](const Range& left, const Range& right) {
            return left.begin < right.begin || (left.begin == right.begin && left.end < right.end);
        });
        prefix_maximum_ends_.reserve(ranges_.size());
        std::uint64_t maximum_end{};
        for (const auto& range : ranges_) {
            maximum_end = std::max(maximum_end, range.end);
            prefix_maximum_ends_.push_back(maximum_end);
        }
    }

    /// Returns the number of ordinary, non-overflowing relocation intervals indexed for binary-search queries.
    /// @return Number of exact half-open ranges in the ordered index; malformed overflowing ranges are excluded.
    [[nodiscard]] std::size_t range_count() const noexcept {
        return ranges_.size();
    }

    /// Returns whether any indexed relocation satisfies the legacy operand-mask overlap predicate.
    /// @param begin First byte that contributes to the operand value mask.
    /// @param end Exclusive end of the operand mask range; must not precede `begin`.
    /// @return True exactly when the legacy relocation predicate finds an intersection or strict containment at an
    /// empty query point.
    /// @remarks Binary searches restrict ordinary ranges to possible starts and prefix ends; each candidate still
    /// uses the original half-open overlap rule. Rare wrapped query/range cases use the legacy predicate directly.
    [[nodiscard]] bool overlaps(std::uint64_t begin, std::uint64_t end) const noexcept {
        if (begin > end) {
            // Malformed decoded address metadata can wrap a masked operand interval; keep its legacy behavior exact.
            for (const auto& range : ranges_) {
                if (range.begin < end && begin < range.end) {
                    return true;
                }
            }
            for (const auto& relocation : overflowing_ranges_) {
                const auto relocation_end = relocation.address + static_cast<std::uint64_t>(relocation.size);
                if (relocation.address < end && begin < relocation_end) {
                    return true;
                }
            }
            return false;
        }
        for (const auto& relocation : overflowing_ranges_) {
            const auto relocation_end = relocation.address + static_cast<std::uint64_t>(relocation.size);
            if (relocation.address < end && begin < relocation_end) {
                return true;
            }
        }
        const auto after_candidates = std::lower_bound(
            ranges_.begin(), ranges_.end(), end,
            [](const Range& range, std::uint64_t query_end) { return range.begin < query_end; });
        const auto candidate_count = static_cast<std::size_t>(std::distance(ranges_.begin(), after_candidates));
        const auto first_candidate = std::upper_bound(prefix_maximum_ends_.begin(),
                                                      prefix_maximum_ends_.begin() + candidate_count, begin);
        // The first prefix maximum above `begin` proves at least one range before `end` intersects the query.
        return first_candidate != prefix_maximum_ends_.begin() + candidate_count;
    }

private:
    /// Ordinary non-overflowing relocation intervals, ordered by start and end.
    std::vector<Range> ranges_;
    /// Prefix maximum exclusive ends used to skip intervals that all end before a query begins.
    std::vector<std::uint64_t> prefix_maximum_ends_;
    /// Malformed overflowing intervals kept to preserve their prior unsigned comparison behavior.
    std::vector<Relocation> overflowing_ranges_;
};

/// Contains the two FNV-1a digests and the size metadata stored in a FID record.
struct HashQuad {
    std::int16_t code_unit_size{};
    std::uint64_t full_hash{};
    std::int8_t specific_hash_additional_size{};
    std::uint64_t specific_hash{};

    /// Compares all FunctionID hash fields.
    friend bool operator==(const HashQuad&, const HashQuad&) = default;
};

/// Identifies one source/compiler context used for library filtering.
struct ProgramInfo {
    std::optional<std::string> language_id;
    std::optional<std::string> compiler_spec;
    /// Null means that every source language is acceptable; an empty set means none are acceptable.
    std::optional<std::set<std::string>> source_languages;
    bool ignore_database_filters{};
};

/// Describes one function's already-hashed call neighborhood.
struct FunctionContext {
    HashQuad hash;
    std::vector<HashQuad> children;
    std::vector<HashQuad> parents;
};

/// Carries all fields stored by the FunctionID Libraries Table.
struct LibraryRecord {
    std::int64_t id{};
    std::string family_name;
    std::string version;
    std::string variant;
    std::string ghidra_version;
    std::string language_id;
    std::int32_t language_version{};
    std::int32_t language_minor_version{};
    std::string metadata;
    std::set<std::string> compiler_specs;
    std::set<std::string> source_languages;
};

/// Carries all fields stored by the FunctionID Functions Table.
struct FunctionRecord {
    std::int64_t id{};
    HashQuad hash;
    std::int64_t library_id{};
    std::string name;
    std::int64_t entry_point{};
    std::string domain_path;
    std::uint8_t flags{};

    /// Returns whether the function body contained a terminator, matching FunctionRecord.hasTerminator().
    [[nodiscard]] bool has_terminator() const noexcept {
        return (flags & 0x01U) != 0;
    }

    /// Returns whether the record receives the medium-size automatic pass floor, matching autoPass().
    [[nodiscard]] bool auto_pass() const noexcept {
        return (flags & 0x02U) != 0;
    }

    /// Returns whether this candidate is rejected before scoring, matching autoFail().
    [[nodiscard]] bool auto_fail() const noexcept {
        return (flags & 0x04U) != 0;
    }

    /// Returns whether the specific hash must match, matching forceSpecific().
    [[nodiscard]] bool force_specific() const noexcept {
        return (flags & 0x08U) != 0;
    }

    /// Returns whether at least one child relation must match, matching forceRelation().
    [[nodiscard]] bool force_relation() const noexcept {
        return (flags & 0x10U) != 0;
    }
};

/// Identifies the lookup mode used for a successful candidate.
enum class MatchMode : std::uint8_t {
    full,
    specific,
};

/// Contains the exact score components calculated by FidProgramSeeker.scoreMatch().
struct Match {
    FunctionRecord function;
    LibraryRecord library;
    MatchMode mode{MatchMode::full};
    float function_score{};
    float child_score{};
    float parent_score{};

    /// Returns the total score used for descending candidate ordering.
    [[nodiscard]] float overall_score() const noexcept {
        return function_score + child_score + parent_score;
    }
};

/// Returns all best-scoring candidates and their deduplicated raw names.
struct IdentificationResult {
    HashQuad hash;
    std::vector<Match> matches;
    std::vector<std::string> names;
};

} // namespace fid
