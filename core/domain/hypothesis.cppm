// Module purpose: This module defines portable identities and immutable value records for hypotheses and their
// sufficient derivations. It keeps semantic propositions, required ownership references, and independently activatable
// proof recipes separate so runtime stores can preserve alternatives without embedding selection or lifecycle state in
// the proposition.
module;

#include <openssl/evp.h>

export module recode.core.hypothesis;

import std;
import recode.core.identifiers;

export namespace recode::core {

/// Stores the stable semantic identity fields used to distinguish one proposition from alternatives.
struct HypothesisIdentity {
    /// Stable hypothesis kind name, versioned by the owning feature contract.
    std::string kind;
    /// Stable anchor naming the subject whose interpretation is proposed.
    SubjectRef subject;
    /// Canonical payload key containing only meaning-bearing proposition data.
    std::string payload_key;
    /// Scope in which the proposition can apply; empty scope means project-wide applicability.
    ScopeRef scope;
    /// Exact hypotheses that must remain applicable for this proposition to be valid.
    std::vector<HypothesisId> required_references;

    /// Compares semantic identity fields, excluding runtime handles and activation state.
    friend bool operator==(const HypothesisIdentity&, const HypothesisIdentity&) = default;
};

/// Stores one immutable proposition together with the canonical key used to verify its stable ID.
struct HypothesisRecord {
    /// Stable content-derived identity of this immutable proposition.
    HypothesisId id;
    /// Full canonical identity bytes retained for collision detection during import and deduplication.
    std::string canonical_key;
    /// Meaning-bearing identity fields for this proposition.
    HypothesisIdentity identity;

    /// Creates a proposition and computes its portable version-1 identity.
    /// @param identity Meaning-bearing proposition fields; required references are canonicalized as an unordered set.
    [[nodiscard]] static HypothesisRecord create(HypothesisIdentity identity);

    /// Restores a persisted ID and payload so the store can verify the pair and detect corruption or collisions.
    /// @param persisted_id Stable ID encoded in the durable record being restored.
    /// @param identity Meaning-bearing proposition fields decoded from the durable record.
    [[nodiscard]] static HypothesisRecord restore(HypothesisId persisted_id, HypothesisIdentity identity);
};

/// Copies only one bounded byte range while retaining the immutable identity metadata needed to interpret it.
/// This keeps large graph payload reads proportional to the requested page size instead of the full stored payload.
struct HypothesisPayloadSlice final {
    /// Stable identity of the immutable proposition owning these bytes.
    HypothesisId hypothesis_id;
    /// Versioned schema name used by the caller to select a payload decoder.
    std::string kind;
    /// Stable subject anchor whose interpretation the proposition records.
    SubjectRef subject;
    /// Applicability/history scope copied from the immutable identity.
    ScopeRef scope;
    /// Exact immutable owner hypotheses required for this proposition to remain applicable.
    std::vector<HypothesisId> required_references;
    /// Total byte length of the complete stored payload.
    std::size_t payload_byte_count{};
    /// Byte offset represented by `chunk_bytes` in the complete payload.
    std::size_t byte_offset{};
    /// Exact requested subrange, which may contain arbitrary bytes and is safe to Base64 encode.
    std::string chunk_bytes;
    /// Whether additional payload bytes remain after this slice.
    bool has_more{};
};

/// Stores one immutable AND-recipe that can independently support a target hypothesis.
struct DerivationRecord {
    /// Stable content-derived identity of this recipe.
    DerivationId id;
    /// Hypothesis supported when every premise and required target reference is applicable.
    HypothesisId conclusion;
    /// Stable producer/rule/build key that explains how the recipe was produced.
    std::string recipe_key;
    /// Scope in which the evidence recipe is sufficient; an empty scope is project-wide.
    ScopeRef scope;
    /// Hypotheses that jointly provide evidence for this recipe; order is not semantic.
    std::vector<HypothesisId> premises;

    /// Compares immutable recipe content, including its stable identity.
    friend bool operator==(const DerivationRecord&, const DerivationRecord&) = default;

    /// Creates a recipe and computes its portable version-1 identity.
    /// @param conclusion Hypothesis supported by the complete recipe.
    /// @param recipe_key Stable producer, rule, build, and assumption key for this derivation.
    /// @param premises Evidence hypotheses required together by this recipe; duplicates are removed and order is
    /// canonicalized.
    /// @param scope Applicability scope of this sufficient evidence recipe.
    [[nodiscard]] static DerivationRecord create(HypothesisId conclusion, std::string recipe_key,
                                                 std::vector<HypothesisId> premises, ScopeRef scope = {});

    /// Restores a persisted recipe ID and payload so the store can verify identity consistency.
    /// @param persisted_id Stable ID encoded in the durable record being restored.
    /// @param conclusion Hypothesis supported by the complete recipe.
    /// @param recipe_key Stable producer, rule, build, and assumption key for this derivation.
    /// @param premises Evidence hypotheses required together by this recipe.
    /// @param scope Applicability scope of this sufficient evidence recipe.
    [[nodiscard]] static DerivationRecord restore(DerivationId persisted_id, HypothesisId conclusion,
                                                  std::string recipe_key, std::vector<HypothesisId> premises,
                                                  ScopeRef scope = {});
};

/// Represents one bounded interval of proof recipes indexed by a hypothesis conclusion.
struct SupportingDerivationPage final {
    /// First recipe position represented by this page in stable derivation-ID order.
    std::size_t offset{};
    /// Total alternative recipes indexed for the conclusion in the pinned registry state.
    std::size_t total_items{};
    /// Stable derivation IDs in the requested page.
    std::vector<DerivationId> derivation_ids;
};

/// Selects one direct dependency direction without conflating ownership with proof evidence.
enum class HypothesisDependencyMode : std::uint8_t {
    /// Lists exact child propositions that require the requested hypothesis as an owner.
    ownership,
    /// Lists alternative recipe IDs that conclude the requested hypothesis; each recipe owns its AND-premises.
    premises,
    /// Lists recipes that cite the requested hypothesis as evidence and their dependent conclusions.
    dependents
};

/// Identifies one exact hypothesis that is owned by the requested owner.
struct OwnedHypothesisDependency final {
    /// Stable immutable child proposition that requires the requested owner.
    HypothesisId child_id;
};

/// Identifies one alternative proof recipe for the requested conclusion.
struct PremiseRecipeDependency final {
    /// Stable sufficient-recipe ID whose ordered premise list can be inspected separately.
    DerivationId derivation_id;
};

/// Identifies one recipe that uses the requested hypothesis as evidence for another proposition.
struct PremiseDependentDependency final {
    /// Stable recipe that consumes the requested hypothesis as one of its premises.
    DerivationId derivation_id;
    /// Proposition concluded by the dependent recipe.
    HypothesisId conclusion_id;
};

/// One typed reference returned by a bounded direct dependency query.
using HypothesisDependencyPageItem =
    std::variant<OwnedHypothesisDependency, PremiseRecipeDependency, PremiseDependentDependency>;

/// Holds a bounded, stable page of owner or evidence dependency references.
struct HypothesisDependencyPage final {
    /// Direction selected by the caller and preserved in the page for validation.
    HypothesisDependencyMode mode{};
    /// First stable reference position represented by this page.
    std::size_t offset{};
    /// Total direct references available in the captured registry epoch.
    std::size_t total_items{};
    /// Typed references in stable identity order.
    std::vector<HypothesisDependencyPageItem> items;
};

/// Summarizes one immutable proposition without copying its potentially large canonical payload.
struct HypothesisCandidateSummary final {
    /// Stable public proposition identity that is safe to persist or send over RPC.
    HypothesisId id;
    /// Versioned proposition kind used to interpret its canonical payload.
    std::string kind;
    /// Stable question anchor shared by propositions that represent alternatives.
    SubjectRef subject;
    /// Applicability scope carried by the proposition.
    ScopeRef scope;
    /// Mandatory owner/reference identities kept separate from proof-evidence premises.
    std::vector<HypothesisId> required_references;
    /// Canonical payload byte count for clients deciding whether to fetch bounded payload pages.
    std::size_t payload_byte_count{};
    /// Whether the proposition currently has grounded active support in this registry epoch.
    bool eligible{};
};

/// Holds one stable bounded page of proposition alternatives indexed by semantic subject.
struct HypothesisCandidatePage final {
    /// Stable subject whose proposition alternatives are listed.
    SubjectRef subject;
    /// First filtered proposition position represented by this page.
    std::size_t offset{};
    /// Total candidates matching the subject and the optional filters.
    std::size_t total_items{};
    /// Immutable identity/support summaries in stable hypothesis-ID order.
    std::vector<HypothesisCandidateSummary> candidates;
};

/// Encodes a canonical hypothesis identity as an unambiguous, versioned byte string.
/// @param identity Meaning-bearing proposition fields to serialize deterministically.
/// @return Length-prefixed identity bytes independent of locale, process state, or standard-library hash behavior.
[[nodiscard]] std::string canonical_hypothesis_key(const HypothesisIdentity& identity);

/// Computes the complete SHA-256 digest of canonical identity or payload bytes as lowercase hexadecimal.
/// @param canonical_key Versioned, length-prefixed identity bytes.
/// @return Exactly 64 lowercase hexadecimal characters; throws only if OpenSSL cannot provide SHA-256.
[[nodiscard]] std::string hypothesis_digest_hex(std::string_view canonical_key);

/// Computes the complete SHA-256 digest of a binary byte span without copying it into a text buffer.
/// @param bytes Exact immutable bytes whose identity is required.
/// @return Exactly 64 lowercase hexadecimal characters; throws only if OpenSSL cannot provide SHA-256.
[[nodiscard]] std::string hypothesis_digest_hex(std::span<const std::uint8_t> bytes);

/// Incrementally computes SHA-256 for durable artifacts that are emitted or read in bounded chunks.
/// The builder keeps only OpenSSL digest state, so callers can hash large snapshots without loading them into RAM.
class HypothesisDigestBuilder final {
public:
    /// Creates an empty SHA-256 state for one artifact.
    /// @post The builder accepts byte chunks until finish() is called.
    /// @errors Throws std::runtime_error only when OpenSSL cannot initialize SHA-256 state.
    HypothesisDigestBuilder();

    /// Releases the digest state owned by this builder.
    /// @post Any unfinalized digest is discarded without producing an identity.
    ~HypothesisDigestBuilder() = default;

    /// Transfers the unfinished digest state without copying its accumulated input.
    /// @param other Builder whose state becomes owned by this instance.
    /// @post The moved-from builder is empty and cannot accept or finalize input.
    HypothesisDigestBuilder(HypothesisDigestBuilder&& other) noexcept;

    /// Discards this builder's prior state and takes ownership of another digest state.
    /// @param other Builder whose state becomes owned by this instance.
    /// @return This builder for normal move-assignment chaining.
    /// @post The moved-from builder is empty and cannot accept or finalize input.
    HypothesisDigestBuilder& operator=(HypothesisDigestBuilder&& other) noexcept;

    /// Prevents accidental copies of an incremental digest context.
    HypothesisDigestBuilder(const HypothesisDigestBuilder&) = delete;

    /// Prevents accidental copies of an incremental digest context.
    HypothesisDigestBuilder& operator=(const HypothesisDigestBuilder&) = delete;

    /// Adds one text or binary chunk without interpreting or normalizing its contents.
    /// @param bytes Exact bytes in their canonical persisted order.
    /// @errors Throws std::logic_error after finalization or on a moved-from builder; throws std::runtime_error if
    ///         OpenSSL rejects the chunk.
    void update(std::string_view bytes);

    /// Adds one binary chunk without copying it into a temporary text buffer.
    /// @param bytes Exact immutable bytes to append to the digest input.
    /// @errors Throws std::logic_error after finalization or on a moved-from builder; throws std::runtime_error if
    ///         OpenSSL rejects the chunk.
    void update(std::span<const std::uint8_t> bytes);

    /// Finalizes this byte sequence as the canonical lowercase SHA-256 representation.
    /// @return Exactly 64 lowercase hexadecimal characters matching hypothesis_digest_hex for concatenated chunks.
    /// @errors Throws std::logic_error after a prior finish() or on a moved-from builder; throws std::runtime_error
    ///         if OpenSSL cannot finalize the digest.
    /// @post The builder is finalized and cannot be reused for another artifact.
    [[nodiscard]] std::string finish();

private:
    /// Hides OpenSSL ownership details from clients while keeping one digest context per builder.
    struct State;

    /// OpenSSL state; absent only after move-out.
    std::shared_ptr<State> state_;
    /// Prevents accidental reuse after EVP has finalized this digest context.
    bool finalized_{};
};

/// Computes the stable 128-bit public ID from the leading 128 bits of the canonical SHA-256 digest.
/// Stores retain the full canonical key and fail closed if two unequal keys share the truncated identifier.
/// @param canonical_key Versioned, length-prefixed identity bytes.
/// @return Lowercase hexadecimal identity with an explicit digest-algorithm version.
[[nodiscard]] HypothesisId hypothesis_id_for(std::string_view canonical_key);

/// Computes the stable identity of one derivation recipe.
/// @param conclusion Hypothesis supported by the complete recipe.
/// @param recipe_key Stable producer/rule/build/assumption key.
/// @param premises Evidence hypotheses required together by this recipe.
/// @param scope Applicability scope of this sufficient evidence recipe.
/// @return Lowercase hexadecimal recipe identity with a schema prefix.
[[nodiscard]] DerivationId derivation_id_for(const HypothesisId& conclusion, std::string_view recipe_key,
                                             std::span<const HypothesisId> premises, const ScopeRef& scope = {});

} // namespace recode::core

namespace recode::core::hypothesis_detail {

/// Appends one byte span with a fixed-width little-endian length prefix to prevent ambiguous concatenation.
/// @param destination Canonical byte string being constructed.
/// @param value Byte span to append as one independently framed component.
void append_component(std::string& destination, std::string_view value) {
    const auto length = static_cast<std::uint64_t>(value.size());
    for (unsigned shift = 0; shift < 64U; shift += 8U)
        destination.push_back(static_cast<char>((length >> shift) & 0xffU));
    destination.append(value);
}

/// Appends a sorted set of strong IDs so caller iteration order cannot affect a semantic identity.
/// @param destination Canonical byte string being constructed.
/// @param ids Strong IDs that form one unordered identity component.
void append_sorted_ids(std::string& destination, std::span<const HypothesisId> ids) {
    std::vector<std::string_view> values;
    values.reserve(ids.size());
    for (const auto& id : ids)
        values.push_back(id.value());
    std::ranges::sort(values);
    values.erase(std::unique(values.begin(), values.end()), values.end());
    append_component(destination, std::to_string(values.size()));
    for (const auto value : values)
        append_component(destination, value);
}

/// Uses OpenSSL's maintained EVP implementation so durable identity bytes follow a standard digest algorithm.
/// @param bytes Exact canonical identity or payload bytes to digest.
/// @return Full lowercase SHA-256 representation, independent of locale and standard-library hash behavior.
[[nodiscard]] std::string digest_hex(std::string_view bytes) {
    std::array<unsigned char, 32> digest{};
    unsigned int digest_size{};
    if (EVP_Digest(bytes.data(), bytes.size(), digest.data(), &digest_size, EVP_sha256(), nullptr) != 1 ||
        digest_size != digest.size())
        throw std::runtime_error("OpenSSL could not compute the required SHA-256 hypothesis digest");

    constexpr std::string_view digits = "0123456789abcdef";
    std::string result;
    result.reserve(digest.size() * 2U);
    for (const auto byte : digest) {
        result.push_back(digits[byte >> 4U]);
        result.push_back(digits[byte & 0x0fU]);
    }
    return result;
}

/// Digests original binary input directly so large executable images do not need a temporary string copy.
/// @param bytes Exact binary view whose full digest is requested.
/// @return Full lowercase SHA-256 representation, or a runtime error if OpenSSL rejects the operation.
[[nodiscard]] std::string digest_hex(std::span<const std::uint8_t> bytes) {
    std::array<unsigned char, 32> digest{};
    unsigned int digest_size{};
    if (EVP_Digest(bytes.data(), bytes.size(), digest.data(), &digest_size, EVP_sha256(), nullptr) != 1 ||
        digest_size != digest.size())
        throw std::runtime_error("OpenSSL could not compute the required SHA-256 hypothesis digest");

    constexpr std::string_view digits = "0123456789abcdef";
    std::string result;
    result.reserve(digest.size() * 2U);
    for (const auto byte : digest) {
        result.push_back(digits[byte >> 4U]);
        result.push_back(digits[byte & 0x0fU]);
    }
    return result;
}

/// Removes duplicate evidence IDs and orders the remaining values by their stable serialized IDs.
/// @param ids Caller-provided collection whose order and repetitions have no derivation semantics.
void canonicalize_ids(std::vector<HypothesisId>& ids) {
    std::ranges::sort(ids);
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
}

} // namespace recode::core::hypothesis_detail

namespace recode::core {

/// Owns the OpenSSL context backing one incremental digest without exposing EVP types through the public module.
struct HypothesisDigestBuilder::State final {
    /// Allocates and initializes one OpenSSL context for an independent SHA-256 stream.
    /// @errors Throws std::runtime_error if allocation or digest initialization fails.
    State() : context(EVP_MD_CTX_new()) {
        if (!context || EVP_DigestInit_ex(context, EVP_sha256(), nullptr) != 1) {
            EVP_MD_CTX_free(context);
            context = nullptr;
            throw std::runtime_error("OpenSSL could not initialize the required SHA-256 digest");
        }
    }

    /// Releases the OpenSSL context regardless of whether the digest was finalized.
    ~State() { EVP_MD_CTX_free(context); }

    /// OpenSSL context receiving the ordered artifact chunks.
    EVP_MD_CTX* context{};
};

/// Creates the private EVP state and leaves the public builder ready for its first byte chunk.
HypothesisDigestBuilder::HypothesisDigestBuilder() : state_(std::make_shared<State>()) {}

/// Transfers the accumulated EVP state while permanently invalidating the source builder.
/// @param other Builder whose digest context is moved into this object.
HypothesisDigestBuilder::HypothesisDigestBuilder(HypothesisDigestBuilder&& other) noexcept
    : state_(std::move(other.state_)), finalized_(std::exchange(other.finalized_, true)) {}

/// Replaces any partial digest with the moved builder's exact accumulated byte sequence.
/// @param other Builder whose context becomes owned by this instance.
/// @return This builder after ownership transfer.
HypothesisDigestBuilder& HypothesisDigestBuilder::operator=(HypothesisDigestBuilder&& other) noexcept {
    if (this == &other)
        return *this;
    state_ = std::move(other.state_);
    finalized_ = std::exchange(other.finalized_, true);
    return *this;
}

/// Appends one exact string-view byte range to the current EVP digest state.
/// @param bytes Ordered input bytes; embedded NUL characters are included in the digest.
/// @errors Throws std::logic_error for a finalized/moved-from object and std::runtime_error on EVP failure.
void HypothesisDigestBuilder::update(std::string_view bytes) {
    if (!state_ || finalized_)
        throw std::logic_error("A finalized or moved-from SHA-256 builder cannot accept bytes");
    if (!bytes.empty() && EVP_DigestUpdate(state_->context, bytes.data(), bytes.size()) != 1)
        throw std::runtime_error("OpenSSL could not update the required SHA-256 digest");
}

/// Appends one exact binary span to the current EVP digest state without an intermediate copy.
/// @param bytes Ordered binary input bytes.
/// @errors Throws std::logic_error for a finalized/moved-from object and std::runtime_error on EVP failure.
void HypothesisDigestBuilder::update(std::span<const std::uint8_t> bytes) {
    if (!state_ || finalized_)
        throw std::logic_error("A finalized or moved-from SHA-256 builder cannot accept bytes");
    if (!bytes.empty() && EVP_DigestUpdate(state_->context, bytes.data(), bytes.size()) != 1)
        throw std::runtime_error("OpenSSL could not update the required SHA-256 digest");
}

/// Finalizes the accumulated bytes and renders the standard 32-byte SHA-256 value as lowercase hexadecimal.
/// @return Exactly 64 lowercase hexadecimal characters.
/// @errors Throws std::logic_error for a finalized/moved-from object and std::runtime_error on EVP failure.
std::string HypothesisDigestBuilder::finish() {
    if (!state_ || finalized_)
        throw std::logic_error("A finalized or moved-from SHA-256 builder cannot be finalized");
    finalized_ = true;
    std::array<unsigned char, 32> digest{};
    unsigned int digest_size{};
    if (EVP_DigestFinal_ex(state_->context, digest.data(), &digest_size) != 1 || digest_size != digest.size())
        throw std::runtime_error("OpenSSL could not finalize the required SHA-256 digest");

    constexpr std::string_view digits = "0123456789abcdef";
    std::string result;
    result.reserve(digest.size() * 2U);
    for (const auto byte : digest) {
        result.push_back(digits[byte >> 4U]);
        result.push_back(digits[byte & 0x0fU]);
    }
    return result;
}

std::string canonical_hypothesis_key(const HypothesisIdentity& identity) {
    std::string result;
    hypothesis_detail::append_component(result, "recode.hypothesis.identity.v1");
    hypothesis_detail::append_component(result, identity.kind);
    hypothesis_detail::append_component(result, identity.subject.value());
    hypothesis_detail::append_component(result, identity.payload_key);
    hypothesis_detail::append_component(result, identity.scope.value());
    hypothesis_detail::append_sorted_ids(result, identity.required_references);
    return result;
}

/// Exposes the full SHA-256 value used for immutable hypothesis and payload identity checks.
/// @param canonical_key Versioned canonical bytes whose full digest is needed by a caller.
/// @return Exactly 64 lowercase hexadecimal characters.
std::string hypothesis_digest_hex(std::string_view canonical_key) {
    return hypothesis_detail::digest_hex(canonical_key);
}

/// Exposes the full SHA-256 value for raw immutable binary data without converting it to a string first.
/// @param bytes Exact source bytes owned by the caller's immutable provider.
/// @return Exactly 64 lowercase hexadecimal characters.
std::string hypothesis_digest_hex(std::span<const std::uint8_t> bytes) {
    return hypothesis_detail::digest_hex(bytes);
}

/// Truncates a full SHA-256 digest only after its canonical input has been versioned and framed.
/// @param canonical_key Versioned canonical identity bytes.
/// @return Stable 128-bit hypothesis identity with an explicit SHA-256 version prefix.
HypothesisId hypothesis_id_for(std::string_view canonical_key) {
    const auto digest = hypothesis_detail::digest_hex(canonical_key);
    return HypothesisId{"hyp-sha256-v1-" + digest.substr(0, 32)};
}

/// Builds a stable recipe identity from the target, rule metadata, scope, and unordered premise set.
/// @param conclusion Hypothesis supported by the complete recipe.
/// @param recipe_key Stable producer/rule/build/assumption key.
/// @param premises Evidence hypotheses required together by this recipe.
/// @param scope Applicability scope of this sufficient evidence recipe.
/// @return Stable 128-bit derivation identity with an explicit SHA-256 version prefix.
DerivationId derivation_id_for(const HypothesisId& conclusion, std::string_view recipe_key,
                               std::span<const HypothesisId> premises, const ScopeRef& scope) {
    std::string canonical_key;
    hypothesis_detail::append_component(canonical_key, "recode.hypothesis.derivation.v1");
    hypothesis_detail::append_component(canonical_key, conclusion.value());
    hypothesis_detail::append_component(canonical_key, recipe_key);
    hypothesis_detail::append_component(canonical_key, scope.value());
    hypothesis_detail::append_sorted_ids(canonical_key, premises);
    const auto digest = hypothesis_detail::digest_hex(canonical_key);
    return DerivationId{"drv-sha256-v1-" + digest.substr(0, 32)};
}

/// Creates an immutable proposition and stores its canonical key for collision verification.
/// @param identity Meaning-bearing proposition fields, canonicalized before hashing.
/// @return New record whose stable ID is derived from SHA-256 of its framed identity.
HypothesisRecord HypothesisRecord::create(HypothesisIdentity identity) {
    hypothesis_detail::canonicalize_ids(identity.required_references);
    auto canonical_key = canonical_hypothesis_key(identity);
    return HypothesisRecord{hypothesis_id_for(canonical_key), std::move(canonical_key), std::move(identity)};
}

/// Restores a persisted proposition while recomputing the canonical bytes used for later verification.
/// @param persisted_id Stable ID decoded from the durable record.
/// @param identity Meaning-bearing proposition fields decoded from the durable record.
/// @return Restored record; the store validates the persisted ID against the recomputed identity.
HypothesisRecord HypothesisRecord::restore(HypothesisId persisted_id, HypothesisIdentity identity) {
    hypothesis_detail::canonicalize_ids(identity.required_references);
    auto canonical_key = canonical_hypothesis_key(identity);
    return HypothesisRecord{std::move(persisted_id), std::move(canonical_key), std::move(identity)};
}

/// Creates one immutable sufficient recipe and derives its stable SHA-256 identity.
/// @param conclusion Hypothesis supported by the complete recipe.
/// @param recipe_key Stable producer/rule/build/assumption key.
/// @param premises Evidence hypotheses required together by this recipe.
/// @param scope Applicability scope of this sufficient evidence recipe.
/// @return Canonical recipe record with its deterministic derivation ID.
DerivationRecord DerivationRecord::create(HypothesisId conclusion, std::string recipe_key,
                                          std::vector<HypothesisId> premises, ScopeRef scope) {
    hypothesis_detail::canonicalize_ids(premises);
    const auto id = derivation_id_for(conclusion, recipe_key, premises, scope);
    return DerivationRecord{id, std::move(conclusion), std::move(recipe_key), std::move(scope), std::move(premises)};
}

/// Restores a durable recipe while preserving the persisted identity for store-side verification.
/// @param persisted_id Stable derivation ID decoded from the durable record.
/// @param conclusion Hypothesis supported by the complete recipe.
/// @param recipe_key Stable producer/rule/build/assumption key.
/// @param premises Evidence hypotheses required together by this recipe.
/// @param scope Applicability scope of this sufficient evidence recipe.
/// @return Restored recipe record; the store validates its stable ID before publication.
DerivationRecord DerivationRecord::restore(DerivationId persisted_id, HypothesisId conclusion, std::string recipe_key,
                                           std::vector<HypothesisId> premises, ScopeRef scope) {
    hypothesis_detail::canonicalize_ids(premises);
    return DerivationRecord{std::move(persisted_id), std::move(conclusion), std::move(recipe_key), std::move(scope),
                            std::move(premises)};
}

} // namespace recode::core
