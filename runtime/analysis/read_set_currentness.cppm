// Module purpose: This module captures and recomputes bounded project, artifact, decoder, and hypothesis input tokens
// against pinned analysis providers. The coordinator uses these tokens to reject analyzer output when any declared
// dependency changed before publication; unsupported or incomplete providers fail closed.
module;

#include <openssl/evp.h>

export module recode.runtime.analysis.read_set_currentness;

import std;
import recode.core;
import recode.runtime.telemetry;

export namespace recode::runtime::analysis {

/// Recomputes one supported project-backed partition token from a pinned hypothesis query.
/// @param partition Typed partition declaration whose stable key and kind select the query scope.
/// @param query Immutable hypothesis query representing the project state used for currentness validation.
/// @return Canonical versioned token for the current partition, or an error for unsupported, malformed, or
/// over-budget queries.
[[nodiscard]] core::Result<std::string>
current_analyzer_partition_fingerprint(const core::contracts::AnalyzerPartitionRead& partition,
                                       const core::contracts::IHypothesisQuery& query);

/// Recomputes a supported partition through the project query that owns both model rows and hypothesis state.
/// @param partition Typed partition declaration whose stable key and kind select the query scope.
/// @param query Immutable project query representing the current pinned project revision.
/// @return Canonical versioned token, or an error for unsupported, malformed, stale, or over-budget queries.
[[nodiscard]] core::Result<std::string>
current_analyzer_partition_fingerprint(const core::contracts::AnalyzerPartitionRead& partition,
                                       const core::contracts::IProjectQuery& query);

/// Recomputes an artifact or decoder partition from the exact immutable providers used for one analyzer run.
/// @param partition Typed external-input partition declaration whose key selects one loaded artifact or decoder.
/// @param snapshot Revision-stamped analysis snapshot that owns the artifact identities, architecture, memory, and
/// decoder used by the analyzer.
/// @return Canonical versioned token, or an error for malformed keys, missing resources, or unsupported providers.
[[nodiscard]] core::Result<std::string>
current_analyzer_partition_fingerprint(const core::contracts::AnalyzerPartitionRead& partition,
                                      const core::contracts::AnalysisSnapshot& snapshot);

/// Captures a complete artifact-content read for a resource visible in the pinned analysis snapshot.
/// @param snapshot Immutable snapshot whose resource set and memory provider identify the loaded image.
/// @param resource_kind Stable resource family from `ResourceIdentity::kind`.
/// @param logical_id Stable resource identity from `ResourceIdentity::logical_id`.
/// @return A typed complete read containing its canonical key and current fingerprint.
[[nodiscard]] core::Result<core::contracts::AnalyzerPartitionRead>
capture_artifact_content_read(const core::contracts::AnalysisSnapshot& snapshot, std::string_view resource_kind,
                              std::string_view logical_id);

/// Captures one configured external file as a resource whose managed path is used only for publication-time checks.
/// @param kind Stable resource family, such as `pdb` or `data_archive`.
/// @param logical_id Stable resource identity that does not contain a machine-specific path.
/// @param path File that the analyzer will consume; it must be a readable regular file.
/// @param format_version Versioned parser/input family used to interpret these exact bytes.
/// @return Resource identity with exact size and SHA-256 content, or a diagnostic when the input cannot be read.
[[nodiscard]] core::Result<core::ResourceIdentity>
capture_external_file_resource(std::string_view kind, std::string_view logical_id,
                               const std::filesystem::path& path, std::string_view format_version);

/// Captures the exact language/compiler decoder configuration used by the pinned analysis snapshot.
/// @param snapshot Immutable snapshot whose architecture and decoder define the loaded configuration.
/// @return A typed complete read containing its canonical key and current fingerprint.
[[nodiscard]] core::Result<core::contracts::AnalyzerPartitionRead>
capture_decoder_configuration_read(const core::contracts::AnalysisSnapshot& snapshot);

/// Checks exact hypothesis references and supported partition tokens against one immutable current-state view.
/// @param read_set Analyzer-declared exact identities and partition observations to validate.
/// @param query Immutable hypothesis query representing the state immediately before publication.
/// @return Success only if every declared dependency still resolves to the same content; stale or unsupported reads
/// fail closed before publication.
[[nodiscard]] core::Result<void>
validate_analyzer_read_set_currentness(const core::contracts::AnalyzerReadSet& read_set,
                                       const core::contracts::IHypothesisQuery& query);

/// Checks exact hypothesis references and supported partition tokens through one pinned project query.
/// @param read_set Analyzer-declared exact identities and partition observations to validate.
/// @param query Immutable project query representing the state immediately before publication.
/// @return Success only if every dependency still resolves to the same content; stale or unsupported reads fail closed.
[[nodiscard]] core::Result<void>
validate_analyzer_read_set_currentness(const core::contracts::AnalyzerReadSet& read_set,
                                       const core::contracts::IProjectQuery& query);

/// Validates model/hypothesis inputs through the current project query and external inputs through the captured
/// immutable providers before output publication.
/// @param read_set Analyzer-declared exact identities and typed partition observations.
/// @param query Fresh pinned query captured immediately before publication.
/// @param snapshot Analysis snapshot whose immutable artifact and decoder providers were used for the run.
/// @return Success only when every exact input still matches; stale or unsupported reads fail closed.
[[nodiscard]] core::Result<void>
validate_analyzer_read_set_currentness(const core::contracts::AnalyzerReadSet& read_set,
                                       const core::contracts::IProjectQuery& query,
                                       const core::contracts::AnalysisSnapshot& snapshot);

} // namespace recode::runtime::analysis

namespace recode::runtime::analysis {
namespace core = recode::core;
namespace telemetry = recode::runtime::telemetry;

namespace {

/// Carries the streamed digest and byte count for a single external analysis input.
struct ExternalFileFingerprint final {
    /// Full lowercase SHA-256 of every byte read from the file.
    std::string sha256;
    /// Number of bytes included in the digest.
    std::uint64_t byte_size{};
};

/// Hashes a file in bounded chunks so large debug and type archives do not need a second in-memory copy.
/// @param path File whose exact contents must be identified.
/// @return Full SHA-256 and exact streamed byte count, or an unavailable-input diagnostic.
[[nodiscard]] core::Result<ExternalFileFingerprint> fingerprint_external_file(const std::filesystem::path& path) {
    std::ifstream input{path, std::ios::binary};
    if (!input)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::resource_unavailable,
            "External analyzer input could not be opened for content verification",
            "Restore the configured input file and retry analysis."));

    using DigestContext = std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)>;
    DigestContext digest{EVP_MD_CTX_new(), &EVP_MD_CTX_free};
    if (!digest || EVP_DigestInit_ex(digest.get(), EVP_sha256(), nullptr) != 1)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unknown, "OpenSSL could not initialize external input SHA-256 verification"));

    std::array<unsigned char, 64U * 1024U> buffer{};
    std::uint64_t byte_size{};
    while (input) {
        input.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
        const auto read_size = input.gcount();
        if (read_size < 0)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::parse_failure, "External analyzer input returned an invalid read length"));
        const auto chunk_size = static_cast<std::uint64_t>(read_size);
        if (chunk_size > std::numeric_limits<std::uint64_t>::max() - byte_size)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "External analyzer input exceeds the supported size"));
        byte_size += chunk_size;
        if (chunk_size != 0U && EVP_DigestUpdate(digest.get(), buffer.data(), static_cast<std::size_t>(chunk_size)) != 1)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unknown, "OpenSSL could not update external input SHA-256 verification"));
        if (input.bad())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::parse_failure,
                "External analyzer input could not be read completely",
                "Check the file permissions and available storage, then retry analysis."));
    }
    if (!input.eof())
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::parse_failure,
            "External analyzer input stopped before end-of-file without a complete read",
            "Check the file permissions and available storage, then retry analysis."));

    std::array<unsigned char, EVP_MAX_MD_SIZE> digest_bytes{};
    unsigned int digest_size{};
    if (EVP_DigestFinal_ex(digest.get(), digest_bytes.data(), &digest_size) != 1 || digest_size != 32U)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unknown, "OpenSSL could not finalize external input SHA-256 verification"));

    constexpr std::string_view digits{"0123456789abcdef"};
    std::string sha256;
    sha256.reserve(64U);
    for (unsigned int index{}; index < digest_size; ++index) {
        sha256.push_back(digits[digest_bytes[index] >> 4U]);
        sha256.push_back(digits[digest_bytes[index] & 0x0fU]);
    }
    return ExternalFileFingerprint{std::move(sha256), byte_size};
}

/// Bounds the number of candidates and total canonical bytes inspected for one partition token.
constexpr std::size_t maximum_partition_candidates{4096U};
/// Keeps one currentness fingerprint bounded even when a project contains large semantic payload identities.
constexpr std::size_t maximum_partition_fingerprint_bytes{4U * 1024U * 1024U};
/// Limits each stable field before adding it to the canonical currentness input.
constexpr std::size_t maximum_partition_component_bytes{256U * 1024U};
/// Bounds canonical key parts for stable external resource and decoder scopes.
constexpr std::size_t maximum_external_key_component_bytes{4096U};

/// Encodes a fixed number of non-empty external partition components without delimiter ambiguity.
/// @param prefix Versioned partition-family prefix ending in a colon.
/// @param components Stable identity components to append in declared order.
/// @return Canonical length-framed key, or a validation/size diagnostic.
[[nodiscard]] core::Result<std::string> encode_external_partition_key(std::string_view prefix,
                                                                       std::span<const std::string_view> components) {
    if (prefix.empty() || !prefix.ends_with(':') || components.empty() || components.size() > 2U)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "External analyzer partition key has an invalid schema"));
    std::string encoded{prefix};
    for (const auto component : components) {
        if (component.empty() || component.size() > maximum_external_key_component_bytes)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "External analyzer partition key contains an empty or oversized identity component"));
        encoded += std::to_string(component.size());
        encoded.push_back(':');
        encoded.append(component);
    }
    return encoded;
}

/// Decodes exactly two length-framed components and rejects non-canonical integer spellings or trailing bytes.
/// @param encoded Complete external partition key to validate.
/// @param prefix Expected versioned schema prefix including its final colon.
/// @return The two stable components, or a diagnostic for malformed/non-canonical input.
[[nodiscard]] core::Result<std::array<std::string, 2U>>
decode_external_partition_key(std::string_view encoded, std::string_view prefix) {
    if (!encoded.starts_with(prefix))
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "External analyzer partition key has an unknown version"));
    std::array<std::string, 2U> parts;
    auto remaining = encoded.substr(prefix.size());
    for (auto& part : parts) {
        const auto separator = remaining.find(':');
        if (separator == std::string_view::npos || separator == 0U || separator > 4U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "External analyzer partition key has a malformed length"));
        std::size_t length{};
        const auto digits = remaining.substr(0U, separator);
        const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), length);
        if (error != std::errc{} || end != digits.data() + digits.size() || length == 0U ||
            length > maximum_external_key_component_bytes || std::to_string(length) != digits ||
            remaining.size() - separator - 1U < length)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "External analyzer partition key is invalid or oversized"));
        part.assign(remaining.substr(separator + 1U, length));
        remaining.remove_prefix(separator + 1U + length);
    }
    if (!remaining.empty())
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "External analyzer partition key contains trailing bytes"));
    return parts;
}

/// Confirms a source digest uses the full hexadecimal SHA-256 representation required for an artifact input.
/// @param digest Resource content digest associated with one immutable artifact identity.
/// @return True when the digest is exactly 64 hexadecimal characters.
[[nodiscard]] bool is_full_sha256(std::string_view digest) noexcept {
    return digest.size() == 64U && std::ranges::all_of(digest, [](unsigned char value) {
               return (value >= '0' && value <= '9') || (value >= 'a' && value <= 'f') ||
                      (value >= 'A' && value <= 'F');
           });
}

/// Maps typed read-set partitions to a stable human-readable diagnostic category.
/// @param kind Partition kind whose currentness contract is being checked.
/// @return A fixed category name that is independent of enum numeric values.
[[nodiscard]] std::string_view partition_kind_name(core::contracts::AnalyzerPartitionKind kind) noexcept {
    switch (kind) {
        case core::contracts::AnalyzerPartitionKind::project_model:
            return "project_model";
        case core::contracts::AnalyzerPartitionKind::hypothesis_subject:
            return "hypothesis_subject";
        case core::contracts::AnalyzerPartitionKind::function_candidate_set:
            return "function_candidate_set";
        case core::contracts::AnalyzerPartitionKind::struct_field_enumeration:
            return "struct_field_enumeration";
        case core::contracts::AnalyzerPartitionKind::struct_field_query:
            return "struct_field_query";
        case core::contracts::AnalyzerPartitionKind::same_type_component:
            return "same_type_component";
        case core::contracts::AnalyzerPartitionKind::call_target_set:
            return "call_target_set";
        case core::contracts::AnalyzerPartitionKind::artifact_content:
            return "artifact_content";
        case core::contracts::AnalyzerPartitionKind::decoder_configuration:
            return "decoder_configuration";
    }
    return "unknown";
}

/// Appends one length-framed value without allowing arithmetic overflow or unbounded allocation.
/// @param destination Canonical byte string being constructed.
/// @param value Component whose exact bytes participate in the partition token.
/// @return True if the framed component fit the fixed byte budget.
[[nodiscard]] bool append_partition_component(std::string& destination, std::string_view value) {
    if (value.size() > maximum_partition_component_bytes || destination.size() > maximum_partition_fingerprint_bytes)
        return false;
    const auto length = std::to_string(value.size());
    const auto remaining = maximum_partition_fingerprint_bytes - destination.size();
    if (value.size() > remaining || length.size() + 1U > remaining - value.size())
        return false;
    destination += length;
    destination.push_back(':');
    destination.append(value);
    return true;
}

/// Recomputes a complete subject candidate partition, including immutable identity and grounded eligibility state.
/// @param kind Stable partition family selecting an optional proposition-kind filter.
/// @param subject Stable subject anchor naming the complete candidate collection.
/// @param scope_filter Optional exact applicability-scope filter; call-target partitions require it.
/// @param query Immutable hypothesis query whose registry state is being fingerprinted.
/// @return Versioned digest over all candidates and eligibility bits, or a bounded-query diagnostic.
[[nodiscard]] core::Result<std::string>
hypothesis_subject_partition_fingerprint(core::contracts::AnalyzerPartitionKind kind, const core::SubjectRef& subject,
                                         const std::optional<core::ScopeRef>& scope_filter,
                                         const core::contracts::IHypothesisQuery& query) {
    std::optional<std::string> kind_filter;
    std::string_view stable_kind;
    switch (kind) {
        case core::contracts::AnalyzerPartitionKind::hypothesis_subject:
            stable_kind = "hypothesis-subject";
            break;
        case core::contracts::AnalyzerPartitionKind::function_candidate_set: {
            const auto body_subject = core::decode_function_body_subject(subject);
            if (!body_subject)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::invalid_argument,
                                      "Function-candidate partition key is not a canonical resource/entry subject"));
            kind_filter = "FunctionBodyHypothesis.v1";
            stable_kind = "function-candidate-set";
            break;
        }
        case core::contracts::AnalyzerPartitionKind::call_target_set:
            if (!scope_filter || scope_filter->empty())
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::invalid_argument,
                                      "Call-target currentness requires the exact non-empty applicability scope"));
            kind_filter = std::string{core::call_target_hypothesis_kind};
            stable_kind = "call-target-set";
            break;
        default:
            // Unsupported providers must never look current merely because their token is unchanged in the result.
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported,
                "Currentness validation is not implemented for this analyzer partition family",
                "Keep the project mutation lock held and add a provider-backed partition resolver before publishing "
                "this output."));
    }

    std::string canonical{"analyzer-hypothesis-partition.v1"};
    constexpr std::size_t candidate_page_size{64U};
    auto page = query.hypothesis_candidates(subject, kind_filter, scope_filter, 0U, candidate_page_size);
    if (!page)
        return std::unexpected(page.error());
    if (page->subject != subject || page->offset != 0U)
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::event_corrupt,
                              "Analyzer subject query returned a page for a different subject or offset"));
    const auto candidate_count = page->total_items;
    if (candidate_count > maximum_partition_candidates)
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::resource_unavailable,
                              "Analyzer subject partition exceeds the currentness candidate limit",
                              "Narrow the analyzer partition or increase its reviewed bounded-query budget."));
    if (!append_partition_component(canonical, stable_kind) ||
        !append_partition_component(canonical, subject.value()) ||
        !append_partition_component(canonical, kind_filter.value_or(std::string{})) ||
        !append_partition_component(canonical, scope_filter ? scope_filter->value() : std::string_view{}) ||
        !append_partition_component(canonical, std::to_string(candidate_count)))
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Analyzer subject partition exceeds its fingerprint byte limit"));

    std::size_t offset{};
    std::optional<core::HypothesisId> previous_id;
    while (true) {
        if (page->subject != subject || page->offset != offset || page->total_items != candidate_count ||
            page->candidates.size() > candidate_page_size || (page->candidates.empty() && offset < candidate_count))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Analyzer subject pages changed identity, completeness, order, or total while being enumerated"));
        for (const auto& candidate : page->candidates) {
            if (previous_id && !(*previous_id < candidate.id))
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "Analyzer subject pages are not in unique stable hypothesis-ID order"));
            const auto record = query.hypothesis(candidate.id);
            if (!record || record->identity.kind != candidate.kind || record->identity.subject != subject ||
                record->identity.scope != candidate.scope ||
                record->identity.required_references != candidate.required_references)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "Analyzer subject index refers to a missing or inconsistent pinned proposition"));
            if (kind_filter && candidate.kind != *kind_filter)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "Analyzer subject index violated its versioned proposition-kind filter"));
            if (scope_filter && candidate.scope != *scope_filter)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "Analyzer subject index violated its exact applicability-scope filter"));
            // The content-derived ID binds the meaning-bearing payload; retaining the canonical key also protects
            // against any future identity-codec migration that preserves a public ID.
            if (!append_partition_component(canonical, candidate.id.value()) ||
                !append_partition_component(canonical, record->canonical_key) ||
                !append_partition_component(canonical, candidate.eligible ? "eligible" : "unsupported"))
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::resource_unavailable,
                                      "Analyzer subject partition exceeds its fingerprint byte limit"));
            previous_id = candidate.id;
        }
        offset += page->candidates.size();
        if (offset == candidate_count)
            break;
        if (offset > candidate_count)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Analyzer subject page exceeded its declared candidate count"));
        // Keep every page under the same exact call-target scope; dropping this filter can make later pages observe a
        // different candidate universe than the first page and must never be treated as a complete partition.
        page = query.hypothesis_candidates(subject, kind_filter, scope_filter, offset, candidate_page_size);
        if (!page)
            return std::unexpected(page.error());
    }
    return "analyzer-partition-sha256-v1-" + core::hypothesis_digest_hex(canonical);
}

/// Recomputes a complete StructField membership or evidence token from its exact logical query.
/// @param partition Stable target/scope/context/budget key and token family declared by the analyzer.
/// @param query Immutable hypothesis query representing the current pinned project state.
/// @return The provider's complete page-independent token, or an error when the query is malformed or incomplete.
[[nodiscard]] core::Result<std::string>
struct_field_partition_fingerprint(const core::contracts::AnalyzerPartitionRead& partition,
                                   const core::contracts::IHypothesisQuery& query) {
    const auto decoded = core::contracts::decode_struct_field_query_partition_key(partition.stable_key);
    if (!decoded)
        return std::unexpected(decoded.error());
    if (partition.kind != core::contracts::AnalyzerPartitionKind::struct_field_enumeration &&
        partition.kind != core::contracts::AnalyzerPartitionKind::struct_field_query)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "StructField currentness received a different partition family"));

    const auto page = query.struct_fields(decoded->target, decoded->options);
    if (!page)
        return std::unexpected(page.error());
    // A provider cannot certify an opaque digest for another target or a malformed first page.
    const auto expected_page_size = std::min<std::size_t>(1U, page->total_items);
    if (page->target != decoded->target || page->offset != 0U || page->fields.size() != expected_page_size ||
        page->total_items > core::maximum_struct_field_query_candidates)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt,
            "StructField query returned a page for a different target, offset, or bounded result shape"));

    if (partition.kind == core::contracts::AnalyzerPartitionKind::struct_field_enumeration) {
        // Membership-only reads remain current when support strength changes but the visible field IDs do not.
        // Enumeration completeness is independent from proof-read-set serialization completeness.
        if (!page->enumeration_complete || !page->enumeration_fingerprint)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "StructField enumeration currentness is unavailable for an incomplete or over-budget query",
                "Narrow the target/scope/context or increase the reviewed traversal and fingerprint bounds."));
        return *page->enumeration_fingerprint;
    }

    // Evidence-sensitive reads include active recipes and exact SameType routes, so support changes stale them.
    if (!page->complete || !page->read_set_fingerprint)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::resource_unavailable,
            "StructField read-set currentness is unavailable for an incomplete or over-budget query",
            "Narrow the target/scope/context or increase the reviewed traversal and fingerprint bounds."));
    return *page->read_set_fingerprint;
}

/// Recomputes one complete SameType component token from the exact scoped query and all available proof routes.
/// @param partition Stable source/scope/context/budget key declared by the analyzer.
/// @param query Immutable hypothesis query representing the current pinned project state.
/// @return Versioned digest over reachable occurrences and grounded routes, or an error if traversal is incomplete or
/// the provider result violates its deterministic bounded contract.
[[nodiscard]] core::Result<std::string>
same_type_partition_fingerprint(const core::contracts::AnalyzerPartitionRead& partition,
                                const core::contracts::IHypothesisQuery& query) {
    const auto decoded = core::contracts::decode_same_type_query_partition_key(partition.stable_key);
    if (!decoded)
        return std::unexpected(decoded.error());
    if (partition.kind != core::contracts::AnalyzerPartitionKind::same_type_component)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "SameType currentness received a different partition family"));

    const auto result = query.related_types(decoded->source, decoded->options);
    if (!result)
        return std::unexpected(result.error());
    if (!result->complete || result->incomplete_reason)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::resource_unavailable,
            "SameType component currentness is unavailable for an incomplete or over-budget traversal",
            "Narrow the scope/context or increase the reviewed state and alternate-route limits."));
    if (result->states_examined == 0U || result->states_examined > decoded->options.maximum_states ||
        result->related.size() > result->states_examined)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt,
            "SameType query returned an impossible state count or oversized reachable occurrence set"));

    std::string canonical{"analyzer-same-type-component.v1"};
    // Reuse the shared length-framed byte cap so large proof components stay bounded before hashing.
    const auto append = [&canonical](std::string_view value) { return append_partition_component(canonical, value); };
    if (!append(partition.stable_key) || !append(std::to_string(result->states_examined)) ||
        !append(std::to_string(result->related.size())))
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "SameType component exceeds its currentness fingerprint byte limit"));

    std::optional<core::TypeOccurrenceRef> previous_target;
    std::size_t route_count{};
    for (const auto& reachable : result->related) {
        if (reachable.target.subject.empty() || !core::is_valid_type_interpretation_level(reachable.target.level) ||
            reachable.target.level != decoded->source.level || reachable.target == decoded->source ||
            (previous_target && !(*previous_target < reachable.target)) || reachable.routes.empty() ||
            reachable.routes.size() > decoded->options.maximum_routes_per_target)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "SameType query returned duplicate, unsorted, or out-of-scope reachable occurrences"));
        previous_target = reachable.target;
        if (reachable.routes.size() > decoded->options.maximum_states - route_count)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "SameType query returned more proof routes than its declared traversal state budget"));
        route_count += reachable.routes.size();
        if (!append(reachable.target.subject.value()) ||
            !append(core::type_interpretation_level_name(reachable.target.level)) ||
            !append(std::to_string(reachable.routes.size())))
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::resource_unavailable,
                                  "SameType component exceeds its currentness fingerprint byte limit"));

        const core::SameTypeProofRoute* previous_route{};
        for (const auto& route : reachable.routes) {
            std::string_view precision;
            switch (route.precision) {
                case core::GuardPrecision::exact:
                    precision = "exact";
                    break;
                case core::GuardPrecision::necessary_overapproximation:
                    precision = "necessary-overapproximation";
                    break;
                case core::GuardPrecision::unknown:
                    precision = "unknown";
                    break;
                default:
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "SameType route has an unknown precision value"));
            }
            // Match query_same_type_relations ordering so the serialized route list remains deterministic.
            const auto route_less = [](const core::SameTypeProofRoute& left, const core::SameTypeProofRoute& right) {
                if (left.precision != right.precision)
                    return left.precision < right.precision;
                if (left.guard_expressions != right.guard_expressions)
                    return left.guard_expressions < right.guard_expressions;
                return left.relation_ids < right.relation_ids;
            };
            if (route.relation_ids.empty() || route.relation_ids.size() != route.relation_contexts.size() ||
                route.relation_ids.size() > decoded->options.maximum_states ||
                std::ranges::any_of(route.relation_ids, [](const auto& id) { return id.empty(); }) ||
                std::set<core::HypothesisId>{route.relation_ids.begin(), route.relation_ids.end()}.size() !=
                    route.relation_ids.size() ||
                !std::ranges::is_sorted(route.guard_expressions) ||
                std::ranges::adjacent_find(route.guard_expressions) != route.guard_expressions.end() ||
                std::ranges::any_of(route.guard_expressions, [](const auto& guard) { return guard.empty(); }) ||
                (previous_route && !route_less(*previous_route, route)))
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "SameType query returned a malformed, duplicate, or unsorted proof route"));
            previous_route = &route;

            if (!append(precision) || !append(std::to_string(route.relation_ids.size())))
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::resource_unavailable,
                                      "SameType component exceeds its currentness fingerprint byte limit"));
            for (std::size_t index{}; index < route.relation_ids.size(); ++index) {
                if (!append(route.relation_ids[index].value()) || !append(route.relation_contexts[index].value()))
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::resource_unavailable,
                                          "SameType component exceeds its currentness fingerprint byte limit"));
            }
            if (!append(std::to_string(route.guard_expressions.size())))
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::resource_unavailable,
                                      "SameType component exceeds its currentness fingerprint byte limit"));
            for (const auto& guard : route.guard_expressions) {
                if (!append(guard.value()))
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::resource_unavailable,
                                          "SameType component exceeds its currentness fingerprint byte limit"));
            }
        }
    }
    return "same-type-component-sha256-v1-" + core::hypothesis_digest_hex(canonical);
}

} // namespace

/// Recomputes one supported project-backed partition token from a pinned hypothesis query.
/// @param partition Typed partition declaration whose stable key and kind select the query scope.
/// @param query Immutable hypothesis query representing the project state used for currentness validation.
/// @return Canonical versioned token for the current partition, or an error for unsupported, malformed, or
/// over-budget queries.
[[nodiscard]] core::Result<std::string>
current_analyzer_partition_fingerprint(const core::contracts::AnalyzerPartitionRead& partition,
                                       const core::contracts::IHypothesisQuery& query) {
    if (partition.stable_key.empty())
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Analyzer partition currentness requires a stable key"));
    if (partition.kind == core::contracts::AnalyzerPartitionKind::hypothesis_subject ||
        partition.kind == core::contracts::AnalyzerPartitionKind::function_candidate_set)
        return hypothesis_subject_partition_fingerprint(partition.kind, core::SubjectRef{partition.stable_key},
                                                        std::nullopt, query);
    if (partition.kind == core::contracts::AnalyzerPartitionKind::call_target_set) {
        const auto decoded = core::contracts::decode_call_target_query_partition_key(partition.stable_key);
        if (!decoded)
            return std::unexpected(decoded.error());
        return hypothesis_subject_partition_fingerprint(partition.kind, decoded->subject, decoded->scope, query);
    }
    if (partition.kind == core::contracts::AnalyzerPartitionKind::struct_field_enumeration ||
        partition.kind == core::contracts::AnalyzerPartitionKind::struct_field_query)
        return struct_field_partition_fingerprint(partition, query);
    if (partition.kind == core::contracts::AnalyzerPartitionKind::same_type_component)
        return same_type_partition_fingerprint(partition, query);
    return std::unexpected(core::Error::make(
        core::DiagnosticCode::unsupported,
        "Currentness validation is not implemented for this analyzer partition family",
        "Keep the project mutation lock held and add a provider-backed partition resolver before publishing this "
        "output."));
}

/// Recomputes a supported partition through the project query that owns both model rows and hypothesis state.
/// @param partition Typed partition declaration whose stable key and kind select the query scope.
/// @param query Immutable project query representing the current pinned project revision.
/// @return Canonical versioned token, or an error for unsupported, malformed, stale, or over-budget queries.
[[nodiscard]] core::Result<std::string>
current_analyzer_partition_fingerprint(const core::contracts::AnalyzerPartitionRead& partition,
                                       const core::contracts::IProjectQuery& query) {
    if (partition.stable_key.empty())
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Analyzer partition currentness requires a stable key"));
    if (partition.kind == core::contracts::AnalyzerPartitionKind::project_model) {
        constexpr std::string_view enumeration_prefix{"project-model-enumeration.v1"};
        if (partition.stable_key.starts_with(enumeration_prefix)) {
            const auto enumeration = core::contracts::decode_project_model_enumeration_key(partition.stable_key);
            if (!enumeration)
                return std::unexpected(enumeration.error());
            return query.project_model_enumeration_fingerprint(*enumeration);
        }
        const auto scope = core::contracts::decode_project_model_partition_key(partition.stable_key);
        if (!scope)
            return std::unexpected(scope.error());
        return query.project_model_partition_fingerprint(*scope);
    }
    const auto hypothesis_query = query.hypothesis_query();
    if (!hypothesis_query || hypothesis_query->revision() != query.current_revision())
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::conflict,
            "Project query provider returned hypothesis state from a different revision",
            "Capture a project query whose model and hypothesis views are pinned to the same revision."));
    return current_analyzer_partition_fingerprint(partition, *hypothesis_query);
}

/// Recomputes exact artifact and decoder input tokens from the pinned analyzer providers.
/// @param partition Typed external-input partition declaration whose key selects one artifact or decoder.
/// @param snapshot Revision-stamped provider set used by the analyzer run.
/// @return Canonical token for the selected input, or a fail-closed diagnostic.
[[nodiscard]] core::Result<std::string>
current_analyzer_partition_fingerprint(const core::contracts::AnalyzerPartitionRead& partition,
                                       const core::contracts::AnalysisSnapshot& snapshot) {
    if (!partition.complete)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::resource_unavailable,
            "External analyzer input was not captured as a complete immutable partition"));
    if (partition.kind == core::contracts::AnalyzerPartitionKind::artifact_content) {
        constexpr std::string_view key_prefix{"artifact-content-partition.v1:"};
        const auto key = decode_external_partition_key(partition.stable_key, key_prefix);
        if (!key)
            return std::unexpected(key.error());
        if (!snapshot.memory)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Artifact-content currentness requires the memory provider used by the analyzer"));
        const auto memory_fingerprint = snapshot.memory->content_fingerprint();
        if (!memory_fingerprint)
            return std::unexpected(memory_fingerprint.error());
        if (memory_fingerprint->empty() || memory_fingerprint->size() > 256U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Memory provider returned an empty or oversized content fingerprint"));
        const core::ResourceIdentity* selected{};
        for (const auto& resource : snapshot.resources.resources) {
            if (resource.kind != (*key)[0] || resource.logical_id != (*key)[1])
                continue;
            if (selected)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Artifact-content partition key selects duplicate resource identities"));
            selected = &resource;
        }
        if (!selected)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "Artifact-content partition does not identify a resource in the pinned snapshot"));
        if (!is_full_sha256(selected->sha256))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Artifact-content currentness requires the full source artifact SHA-256",
                "Reload the artifact with its verified content digest before publishing analyzer output."));

        if (selected->managed_location) {
            const auto current_file = fingerprint_external_file(*selected->managed_location);
            if (!current_file)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "External artifact input became unavailable before analyzer output publication",
                    "Restore the exact input bytes used by the analysis and retry."));
            if (current_file->sha256 != selected->sha256 || current_file->byte_size != selected->byte_size)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "External artifact input changed before analyzer output publication",
                    "Retry analysis after the configured input file has stopped changing."));
        }

        std::string canonical{"analyzer-artifact-content.v1"};
        if (!append_partition_component(canonical, selected->kind) ||
            !append_partition_component(canonical, selected->logical_id) ||
            !append_partition_component(canonical, selected->sha256) ||
            !append_partition_component(canonical, std::to_string(selected->byte_size)) ||
            !append_partition_component(canonical, selected->format_version) ||
            !append_partition_component(canonical, selected->producer_version) ||
            !append_partition_component(canonical, *memory_fingerprint) ||
            !append_partition_component(canonical, selected->required ? "required" : "optional"))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Artifact-content partition exceeds its currentness fingerprint byte limit"));
        // Managed paths are intentionally excluded: they vary by machine while the verified bytes remain identical.
        return "analyzer-artifact-content-sha256-v1-" + core::hypothesis_digest_hex(canonical);
    }

    if (partition.kind == core::contracts::AnalyzerPartitionKind::decoder_configuration) {
        constexpr std::string_view key_prefix{"decoder-configuration-partition.v1:"};
        const auto key = decode_external_partition_key(partition.stable_key, key_prefix);
        if (!key)
            return std::unexpected(key.error());
        if (!snapshot.architecture || !snapshot.decoder)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Decoder-configuration currentness requires the pinned architecture and decoder provider"));
        if (snapshot.architecture->language_id != (*key)[0] ||
            snapshot.architecture->compiler_spec_id != (*key)[1])
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "Decoder-configuration partition does not match the architecture used by this snapshot"));
        const auto decoder_identity = snapshot.decoder->configuration_fingerprint();
        if (!decoder_identity)
            return std::unexpected(decoder_identity.error());
        if (decoder_identity->empty() || decoder_identity->size() > 256U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Decoder provider returned an empty or oversized configuration fingerprint"));

        std::string canonical{"analyzer-decoder-configuration.v1"};
        if (!append_partition_component(canonical, snapshot.architecture->language_id) ||
            !append_partition_component(canonical, snapshot.architecture->compiler_spec_id) ||
            !append_partition_component(canonical, snapshot.architecture->architecture_id) ||
            !append_partition_component(canonical, std::to_string(snapshot.architecture->pointer_size)) ||
            !append_partition_component(canonical, snapshot.architecture->big_endian ? "big-endian" : "little-endian") ||
            !append_partition_component(canonical, *decoder_identity))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Decoder-configuration partition exceeds its currentness fingerprint byte limit"));
        return "analyzer-decoder-config-sha256-v1-" + core::hypothesis_digest_hex(canonical);
    }

    return std::unexpected(core::Error::make(
        core::DiagnosticCode::unsupported,
        "Pinned analysis providers cannot resolve this analyzer partition family"));
}

/// Captures an artifact-content read from the resource set tied to the snapshot's immutable memory image.
/// @param snapshot Immutable snapshot whose resource identities and memory provider define the image.
/// @param resource_kind Stable resource family from `ResourceIdentity::kind`.
/// @param logical_id Stable resource identity from `ResourceIdentity::logical_id`.
/// @return Complete typed partition with its current fingerprint, or a diagnostic if the identity is unavailable.
[[nodiscard]] core::Result<core::contracts::AnalyzerPartitionRead>
capture_artifact_content_read(const core::contracts::AnalysisSnapshot& snapshot, std::string_view resource_kind,
                             std::string_view logical_id) {
    constexpr std::string_view key_prefix{"artifact-content-partition.v1:"};
    const std::array<std::string_view, 2U> components{resource_kind, logical_id};
    const auto key = encode_external_partition_key(key_prefix, components);
    if (!key)
        return std::unexpected(key.error());
    core::contracts::AnalyzerPartitionRead partition{
        core::contracts::AnalyzerPartitionKind::artifact_content, *key, "pending", true};
    const auto fingerprint = current_analyzer_partition_fingerprint(partition, snapshot);
    if (!fingerprint)
        return std::unexpected(fingerprint.error());
    partition.content_fingerprint = *fingerprint;
    return partition;
}

/// Captures one configured external file as a resource whose path remains runtime-only.
/// @param kind Stable resource family, such as `pdb` or `data_archive`.
/// @param logical_id Stable resource identity that does not contain a machine-specific path.
/// @param path File that the analyzer will consume; it must be a readable regular file.
/// @param format_version Versioned parser/input family used to interpret these exact bytes.
/// @return Exact file digest and size, or a diagnostic when the resource cannot be read completely.
core::Result<core::ResourceIdentity>
capture_external_file_resource(std::string_view kind, std::string_view logical_id,
                               const std::filesystem::path& path, std::string_view format_version) {
    if (kind.empty() || logical_id.empty() || format_version.empty())
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "External analyzer resource requires a stable kind, logical ID, and format version"));
    const auto fingerprint = fingerprint_external_file(path);
    if (!fingerprint)
        return std::unexpected(fingerprint.error());
    return core::ResourceIdentity{std::string{kind}, std::string{logical_id}, fingerprint->sha256,
                                  fingerprint->byte_size, std::string{format_version},
                                  "filesystem-content-sha256-v1", false, path.generic_string()};
}

/// Captures a decoder read using the exact language/compiler pair selected for this analysis snapshot.
/// @param snapshot Immutable snapshot whose architecture and decoder define the loaded decoder configuration.
/// @return Complete typed partition with its current fingerprint, or a diagnostic for missing/unsupported providers.
[[nodiscard]] core::Result<core::contracts::AnalyzerPartitionRead>
capture_decoder_configuration_read(const core::contracts::AnalysisSnapshot& snapshot) {
    if (!snapshot.architecture || !snapshot.decoder)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::resource_unavailable,
            "Cannot capture decoder currentness without an architecture and decoder provider"));
    constexpr std::string_view key_prefix{"decoder-configuration-partition.v1:"};
    const std::array<std::string_view, 2U> components{snapshot.architecture->language_id,
                                                      snapshot.architecture->compiler_spec_id};
    const auto key = encode_external_partition_key(key_prefix, components);
    if (!key)
        return std::unexpected(key.error());
    core::contracts::AnalyzerPartitionRead partition{
        core::contracts::AnalyzerPartitionKind::decoder_configuration, *key, "pending", true};
    const auto fingerprint = current_analyzer_partition_fingerprint(partition, snapshot);
    if (!fingerprint)
        return std::unexpected(fingerprint.error());
    partition.content_fingerprint = *fingerprint;
    return partition;
}

/// Checks exact hypothesis references and supported partition tokens against one immutable current-state view.
/// @param read_set Analyzer-declared exact identities and partition observations to validate.
/// @param query Immutable hypothesis query representing the state immediately before publication.
/// @return Success only if every declared dependency still resolves to the same content; stale or unsupported reads
/// fail closed before publication.
[[nodiscard]] core::Result<void>
validate_analyzer_read_set_currentness(const core::contracts::AnalyzerReadSet& read_set,
                                       const core::contracts::IHypothesisQuery& query) {
    telemetry::Span span{"analysis.read_set_currentness", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analysis"};
    if (const auto canonical = core::contracts::analyzer_read_set_fingerprint(read_set); !canonical) {
        span.fail(canonical.error(), "read_set_shape_validation");
        return std::unexpected(canonical.error());
    }
    span.attribute("recode.analysis.read_revision", static_cast<std::int64_t>(query.revision().value));
    span.attribute("recode.analysis.read_hypothesis_count", static_cast<std::int64_t>(read_set.hypotheses.size()));
    span.attribute("recode.analysis.read_partition_count", static_cast<std::int64_t>(read_set.partitions.size()));
    span.attribute("recode.analysis.read_item_count",
                   static_cast<std::int64_t>(read_set.hypotheses.size() + read_set.partitions.size()));
    for (std::size_t index = 0; index < read_set.hypotheses.size(); ++index) {
        const auto& hypothesis_id = read_set.hypotheses[index];
        if (!query.hypothesis(hypothesis_id)) {
            span.attribute("recode.analysis.read_set_status", "stale_hypothesis");
            span.attribute("recode.analysis.read_set_failure_index", static_cast<std::int64_t>(index));
            span.attribute("recode.analysis.read_set_failure_kind", "hypothesis");
            span.attribute("recode.analysis.read_set.hypothesis_id", hypothesis_id.value());
            span.result("stale");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "Analyzer read set references a hypothesis absent from the current project state",
                "Rerun the analyzer against the current pinned hypothesis view before publishing its output."));
        }
    }
    for (std::size_t index = 0; index < read_set.partitions.size(); ++index) {
        const auto& partition = read_set.partitions[index];
        const auto current = current_analyzer_partition_fingerprint(partition, query);
        if (!current) {
            span.attribute("recode.analysis.read_set_status", current.error().code == core::DiagnosticCode::unsupported
                                                                  ? "unsupported_partition"
                                                                  : "partition_error");
            span.attribute("recode.analysis.read_set_failure_index",
                           static_cast<std::int64_t>(read_set.hypotheses.size() + index));
            span.attribute("recode.analysis.read_set_failure_kind", partition_kind_name(partition.kind));
            span.attribute("recode.analysis.read_set.observed_revision", static_cast<std::int64_t>(query.revision().value));
            span.fail(current.error(), "partition_currentness");
            return std::unexpected(current.error());
        }
        if (*current != partition.content_fingerprint) {
            span.attribute("recode.analysis.read_set_status", "stale_partition");
            span.attribute("recode.analysis.read_set_failure_index",
                           static_cast<std::int64_t>(read_set.hypotheses.size() + index));
            span.attribute("recode.analysis.read_set_failure_kind", partition_kind_name(partition.kind));
            span.attribute("recode.analysis.read_set.observed_revision", static_cast<std::int64_t>(query.revision().value));
            span.attribute("recode.analysis.read_set.expected_fingerprint", partition.content_fingerprint);
            span.attribute("recode.analysis.read_set.current_fingerprint", *current);
            span.result("stale");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict, "Analyzer input partition changed before its output could be published",
                "Rerun the analyzer against the current pinned project state; stale producer output cannot replace "
                "the last completed set."));
        }
    }
    span.attribute("recode.analysis.read_set_status", "current");
    span.result("current");
    return {};
}

/// Checks exact hypothesis references and supported partition tokens through one pinned project query.
/// @param read_set Analyzer-declared exact identities and partition observations to validate.
/// @param query Immutable project query representing the state immediately before publication.
/// @return Success only if every dependency still resolves to the same content; stale or unsupported reads fail closed.
[[nodiscard]] core::Result<void>
validate_analyzer_read_set_currentness(const core::contracts::AnalyzerReadSet& read_set,
                                       const core::contracts::IProjectQuery& query) {
    telemetry::Span span{"analysis.read_set_currentness", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analysis"};
    if (const auto canonical = core::contracts::analyzer_read_set_fingerprint(read_set); !canonical) {
        span.fail(canonical.error(), "read_set_shape_validation");
        return std::unexpected(canonical.error());
    }
    const auto hypothesis_query = query.hypothesis_query();
    if (!hypothesis_query || hypothesis_query->revision() != query.current_revision()) {
        span.attribute("recode.analysis.read_set_status", "query_revision_mismatch");
        span.fail("Pinned project query does not expose one consistent currentness revision");
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::conflict,
            "Project query provider returned model and hypothesis state from different revisions",
            "Capture a project query whose model and hypothesis views are pinned to the same revision."));
    }
    span.attribute("recode.analysis.read_revision", static_cast<std::int64_t>(query.current_revision().value));
    span.attribute("recode.analysis.read_hypothesis_count", static_cast<std::int64_t>(read_set.hypotheses.size()));
    span.attribute("recode.analysis.read_partition_count", static_cast<std::int64_t>(read_set.partitions.size()));
    span.attribute("recode.analysis.read_item_count",
                   static_cast<std::int64_t>(read_set.hypotheses.size() + read_set.partitions.size()));
    for (std::size_t index = 0; index < read_set.hypotheses.size(); ++index) {
        const auto& hypothesis_id = read_set.hypotheses[index];
        if (!hypothesis_query->hypothesis(hypothesis_id)) {
            span.attribute("recode.analysis.read_set_status", "stale_hypothesis");
            span.attribute("recode.analysis.read_set_failure_index", static_cast<std::int64_t>(index));
            span.attribute("recode.analysis.read_set_failure_kind", "hypothesis");
            span.attribute("recode.analysis.read_set.hypothesis_id", hypothesis_id.value());
            span.result("stale");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "Analyzer read set references a hypothesis absent from the current project state",
                "Rerun the analyzer against the current pinned hypothesis view before publishing its output."));
        }
    }
    for (std::size_t index = 0; index < read_set.partitions.size(); ++index) {
        const auto& partition = read_set.partitions[index];
        // Reuse one pinned hypothesis view for every registry partition; project-model tokens use the same outer
        // project snapshot and are resolved by their typed provider contract.
        const auto current = partition.kind == core::contracts::AnalyzerPartitionKind::project_model
                                 ? current_analyzer_partition_fingerprint(partition, query)
                                 : current_analyzer_partition_fingerprint(partition, *hypothesis_query);
        if (!current) {
            span.attribute("recode.analysis.read_set_status", current.error().code == core::DiagnosticCode::unsupported
                                                                  ? "unsupported_partition"
                                                                  : "partition_error");
            span.attribute("recode.analysis.read_set_failure_index",
                           static_cast<std::int64_t>(read_set.hypotheses.size() + index));
            span.attribute("recode.analysis.read_set_failure_kind", partition_kind_name(partition.kind));
            span.attribute("recode.analysis.read_set.observed_revision",
                           static_cast<std::int64_t>(query.current_revision().value));
            span.fail(current.error(), "partition_currentness");
            return std::unexpected(current.error());
        }
        if (*current != partition.content_fingerprint) {
            span.attribute("recode.analysis.read_set_status", "stale_partition");
            span.attribute("recode.analysis.read_set_failure_index",
                           static_cast<std::int64_t>(read_set.hypotheses.size() + index));
            span.attribute("recode.analysis.read_set_failure_kind", partition_kind_name(partition.kind));
            span.attribute("recode.analysis.read_set.observed_revision",
                           static_cast<std::int64_t>(query.current_revision().value));
            span.attribute("recode.analysis.read_set.expected_fingerprint", partition.content_fingerprint);
            span.attribute("recode.analysis.read_set.current_fingerprint", *current);
            span.result("stale");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict, "Analyzer input partition changed before its output could be published",
                "Rerun the analyzer against the current pinned project state; stale producer output cannot replace "
                "the last completed set."));
        }
    }
    span.attribute("recode.analysis.read_set_status", "current");
    span.result("current");
    return {};
}

/// Validates model/hypothesis dependencies through a fresh project view and external dependencies through the
/// immutable providers captured by the analyzer run.
/// @param read_set Analyzer-declared exact identities and typed partition observations.
/// @param query Fresh pinned project query captured immediately before proposed output is committed.
/// @param snapshot Revision-stamped providers used to produce the proposed output.
/// @return Success only when every declared dependency still matches the captured content.
[[nodiscard]] core::Result<void>
validate_analyzer_read_set_currentness(const core::contracts::AnalyzerReadSet& read_set,
                                       const core::contracts::IProjectQuery& query,
                                       const core::contracts::AnalysisSnapshot& snapshot) {
    telemetry::Span span{"analysis.external_read_set_currentness", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analysis"};
    const auto canonical = core::contracts::analyzer_read_set_fingerprint(read_set);
    if (!canonical) {
        span.fail(canonical.error(), "read_set_shape_validation");
        return std::unexpected(canonical.error());
    }
    if (snapshot.revision != query.current_revision()) {
        span.attribute("recode.analysis.read_set_status", "snapshot_revision_changed");
        span.fail("Analyzer providers and the publication query belong to different revisions");
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::conflict,
            "Analyzer input providers do not match the current project revision",
            "Capture memory, decoder, model, and hypothesis providers together before running the analyzer."));
    }

    core::contracts::AnalyzerReadSet project_read_set;
    project_read_set.hypotheses = read_set.hypotheses;
    std::vector<std::pair<std::size_t, const core::contracts::AnalyzerPartitionRead*>> external_partitions;
    for (std::size_t index{}; index < read_set.partitions.size(); ++index) {
        const auto& partition = read_set.partitions[index];
        if (partition.kind == core::contracts::AnalyzerPartitionKind::artifact_content ||
            partition.kind == core::contracts::AnalyzerPartitionKind::decoder_configuration)
            external_partitions.emplace_back(index, &partition);
        else
            project_read_set.partitions.push_back(partition);
    }

    // A project-only view checks exact hypotheses and typed model/registry partitions in one pinned query. Avoid
    // invoking its non-empty-read-set contract when all reads are external providers.
    if (!project_read_set.hypotheses.empty() || !project_read_set.partitions.empty()) {
        const auto project_current = validate_analyzer_read_set_currentness(project_read_set, query);
        if (!project_current) {
            span.attribute("recode.analysis.read_set_status", "project_input_stale");
            span.fail(project_current.error(), "project_input_currentness");
            return std::unexpected(project_current.error());
        }
    }

    span.attribute("recode.analysis.read_revision", static_cast<std::int64_t>(query.current_revision().value));
    span.attribute("recode.analysis.external_partition_count",
                   static_cast<std::int64_t>(external_partitions.size()));
    for (const auto& [index, partition] : external_partitions) {
        const auto current = current_analyzer_partition_fingerprint(*partition, snapshot);
        if (!current) {
            span.attribute("recode.analysis.read_set_status",
                           current.error().code == core::DiagnosticCode::unsupported ? "unsupported_provider"
                                                                                     : "provider_error");
            span.attribute("recode.analysis.read_set_failure_index", static_cast<std::int64_t>(index));
            span.attribute("recode.analysis.read_set_failure_kind", partition_kind_name(partition->kind));
            span.fail(current.error(), "external_input_currentness");
            return std::unexpected(current.error());
        }
        if (*current != partition->content_fingerprint) {
            span.attribute("recode.analysis.read_set_status", "stale_external_partition");
            span.attribute("recode.analysis.read_set_failure_index", static_cast<std::int64_t>(index));
            span.attribute("recode.analysis.read_set_failure_kind", partition_kind_name(partition->kind));
            span.result("stale");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "Analyzer external input changed before its output could be published",
                "Rerun analysis with the current artifact and decoder providers; stale output cannot replace a "
                "completed producer set."));
        }
    }
    span.attribute("recode.analysis.read_set_status", "current");
    span.result("current");
    return {};
}

} // namespace recode::runtime::analysis
