// Module purpose: This module captures and recomputes bounded project, artifact, and decoder input tokens
// against pinned analysis providers. The coordinator uses these tokens to reject analyzer output when any declared
// dependency changed before publication; unsupported or incomplete providers fail closed.
module;

#include <openssl/evp.h>

export module recode.runtime.analysis.read_set_currentness;

import std;
import recode.core;
import recode.observability.telemetry;

export namespace recode::runtime::analysis {

/// Recomputes a supported project-model partition through the pinned project query.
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

/// Checks supported partition tokens through one pinned project query.
/// @param read_set Analyzer-declared partition observations to validate.
/// @param query Immutable project query representing the state immediately before publication.
/// @return Success only if every partition retains the same content; stale or unsupported reads fail closed.
[[nodiscard]] core::Result<void>
validate_analyzer_read_set_currentness(const core::contracts::AnalyzerReadSet& read_set,
                                       const core::contracts::IProjectQuery& query);

/// Validates project-model inputs through the current project query and external inputs through the captured
/// immutable providers before output publication.
/// @param read_set Analyzer-declared typed partition observations.
/// @param query Fresh pinned query captured immediately before publication.
/// @param snapshot Analysis snapshot whose immutable artifact and decoder providers were used for the run.
/// @param allow_generated_source_revision_rebase Whether the caller proved all intervening events were generated-source metadata.
/// @return Success only when every declared input still matches; stale or unsupported reads fail closed.
[[nodiscard]] core::Result<void>
validate_analyzer_read_set_currentness(const core::contracts::AnalyzerReadSet& read_set,
                                       const core::contracts::IProjectQuery& query,
                                       const core::contracts::AnalysisSnapshot& snapshot,
                                       bool allow_generated_source_revision_rebase = false);

} // namespace recode::runtime::analysis

namespace recode::runtime::analysis {
namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;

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


} // namespace

/// Recomputes a supported project-model partition through the pinned project query.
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
    return std::unexpected(core::Error::make(
        core::DiagnosticCode::unsupported,
        "Currentness validation is not implemented for this analyzer partition family",
        "Keep the project mutation lock held and add a provider-backed partition resolver before publishing this "
        "output."));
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
        return "analyzer-artifact-content-sha256-v1-" + core::sha256_digest_hex(canonical);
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
        return "analyzer-decoder-config-sha256-v1-" + core::sha256_digest_hex(canonical);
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

/// Checks supported partition tokens through one pinned project query.
/// @param read_set Analyzer-declared partition observations to validate.
/// @param query Immutable project query representing the state immediately before publication.
/// @return Success only if every partition retains the same content; stale or unsupported reads fail closed.
[[nodiscard]] core::Result<void>
validate_analyzer_read_set_currentness(const core::contracts::AnalyzerReadSet& read_set,
                                       const core::contracts::IProjectQuery& query) {
    telemetry::Span span{"analysis.read_set_currentness", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analysis"};
    if (const auto canonical = core::contracts::analyzer_read_set_fingerprint(read_set); !canonical) {
        span.fail(canonical.error(), "read_set_shape_validation");
        return std::unexpected(canonical.error());
    }
    span.attribute("recode.analysis.read_revision", static_cast<std::int64_t>(query.current_revision().value));
    span.attribute("recode.analysis.read_partition_count", static_cast<std::int64_t>(read_set.partitions.size()));
    span.attribute("recode.analysis.read_item_count", static_cast<std::int64_t>(read_set.partitions.size()));
    for (std::size_t index = 0; index < read_set.partitions.size(); ++index) {
        const auto& partition = read_set.partitions[index];
        const auto current = current_analyzer_partition_fingerprint(partition, query);
        if (!current) {
            span.attribute("recode.analysis.read_set_status", current.error().code == core::DiagnosticCode::unsupported
                                                                  ? "unsupported_partition"
                                                                  : "partition_error");
            span.attribute("recode.analysis.read_set_failure_index",
                           static_cast<std::int64_t>(index));
            span.attribute("recode.analysis.read_set_failure_kind", partition_kind_name(partition.kind));
            span.attribute("recode.analysis.read_set.observed_revision",
                           static_cast<std::int64_t>(query.current_revision().value));
            span.fail(current.error(), "partition_currentness");
            return std::unexpected(current.error());
        }
        if (*current != partition.content_fingerprint) {
            span.attribute("recode.analysis.read_set_status", "stale_partition");
            span.attribute("recode.analysis.read_set_failure_index",
                           static_cast<std::int64_t>(index));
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

/// Validates project-model dependencies through a fresh project view and external dependencies through the
/// immutable providers captured by the analyzer run.
/// @param read_set Analyzer-declared typed partition observations.
/// @param query Fresh pinned project query captured immediately before output publication.
/// @param snapshot Revision-stamped providers used to produce the analyzer output.
/// @return Success only when every declared dependency still matches the captured content.
[[nodiscard]] core::Result<void>
validate_analyzer_read_set_currentness(const core::contracts::AnalyzerReadSet& read_set,
                                       const core::contracts::IProjectQuery& query,
                                       const core::contracts::AnalysisSnapshot& snapshot,
                                       bool allow_generated_source_revision_rebase) {
    telemetry::Span span{"analysis.external_read_set_currentness", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analysis"};
    const auto canonical = core::contracts::analyzer_read_set_fingerprint(read_set);
    if (!canonical) {
        span.fail(canonical.error(), "read_set_shape_validation");
        return std::unexpected(canonical.error());
    }
    span.attribute("recode.analysis.read_set.snapshot_revision", static_cast<std::int64_t>(snapshot.revision.value));
    span.attribute("recode.analysis.read_set.query_revision",
                   static_cast<std::int64_t>(query.current_revision().value));
    span.attribute("recode.analysis.read_set.generated_source_revision_rebase_allowed",
                   allow_generated_source_revision_rebase);
    if (snapshot.revision != query.current_revision() && !allow_generated_source_revision_rebase) {
        span.attribute("recode.analysis.read_set_status", "snapshot_revision_changed");
        span.fail("Analyzer providers and the publication query belong to different revisions");
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::conflict,
            "Analyzer input providers do not match the current project revision",
            "Capture memory, decoder, and project-model providers together before running the analyzer."));
    }

    core::contracts::AnalyzerReadSet project_read_set;
    std::vector<std::pair<std::size_t, const core::contracts::AnalyzerPartitionRead*>> external_partitions;
    for (std::size_t index{}; index < read_set.partitions.size(); ++index) {
        const auto& partition = read_set.partitions[index];
        if (partition.kind == core::contracts::AnalyzerPartitionKind::artifact_content ||
            partition.kind == core::contracts::AnalyzerPartitionKind::decoder_configuration)
            external_partitions.emplace_back(index, &partition);
        else
            project_read_set.partitions.push_back(partition);
    }

    // Avoid invoking the project-only validator when every declared read comes from immutable external providers.
    if (!project_read_set.partitions.empty()) {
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
