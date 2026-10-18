// Module purpose: This module maps immutable instruction-scope objects to their logical address ranges. Each scope can
// be replaced or repaired independently, so a repack or focused re-decode does not rewrite unrelated listing data.
export module recode.runtime.storage.listing.instruction_chunk_directory;

import std;
import recode.core;
import recode.runtime.storage.listing.instruction_chunk;
import recode.runtime.storage.objects.store;
import recode.runtime.storage.format_versions;

export namespace recode::runtime::storage::listing {

namespace core = recode::core;
namespace objects = recode::runtime::storage::objects;
namespace format_versions = recode::runtime::storage::format_versions;

/// Names one instruction-scope object using its fixed 256 KiB logical address scope.
struct InstructionChunkScopeReference final {
    /// Aligned scope start in the directory's address space.
    std::uint64_t scope_start{};
    /// Verified immutable pack identity and logical chunk byte length.
    objects::ObjectReference object;
};

/// Expresses an atomic single-scope replacement or deletion during partial repair.
struct InstructionChunkScopeRepair final {
    /// Aligned scope whose prior reference is being repaired.
    std::uint64_t scope_start{};
    /// Replacement object, or no value when repair removes an empty scope.
    std::optional<objects::ObjectReference> replacement;
};

/// Identifies the common decode inputs shared by every object in one logical listing directory.
struct InstructionChunkDirectoryIdentity final {
    /// Address-space identity used by every scope key.
    core::AddressSpaceId address_space;
    /// Module or image identity within the selected address space.
    std::string module_id;
    /// Decoder or analysis producer that published these chunks.
    std::string producer_id;
    /// Candidate identity shared by records without per-record alternatives.
    std::string candidate_identity;
    /// SHA-256 of the immutable bytes used to derive the instruction facts.
    std::string input_digest;
    /// Stable decoder configuration fingerprint used for any later reconstruction.
    std::string decoder_fingerprint;
};

/// Owns immutable scope references and supports atomic replacement, partial repair, and address-range selection.
class InstructionChunkDirectory final {
public:
    /// Creates a directory after validating and sorting all independent scope references.
    /// @param identity Shared address, module, producer, candidate, source, and decoder identity.
    /// @param scopes Unique scope-to-object references; callers may supply them in any order.
    /// @return Immutable logical directory or an invalid identity, duplicate scope, or unsupported object error.
    [[nodiscard]] static core::Result<InstructionChunkDirectory>
    create(InstructionChunkDirectoryIdentity identity, std::vector<InstructionChunkScopeReference> scopes) {
        if (identity.address_space.empty() || identity.module_id.empty() || identity.module_id.size() > 4096U ||
            identity.producer_id.empty() || identity.producer_id.size() > 4096U ||
            identity.candidate_identity.empty() || identity.candidate_identity.size() > 4096U ||
            !valid_sha256(identity.input_digest) || !valid_decoder_fingerprint(identity.decoder_fingerprint) ||
            scopes.size() > 1'000'000U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Instruction chunk directory identity or count is invalid"));
        std::ranges::sort(scopes, {}, &InstructionChunkScopeReference::scope_start);
        for (std::size_t index{}; index < scopes.size(); ++index) {
            const auto& scope = scopes[index];
            if (scope.scope_start % instruction_chunk_scope_size != 0U ||
                scope.scope_start > std::numeric_limits<std::uint64_t>::max() -
                                        (instruction_chunk_scope_size - 1U) ||
                scope.object.object_namespace != "instruction-chunk" ||
                scope.object.schema_version != format_versions::instruction_chunk_object_schema ||
                scope.object.byte_length > instruction_chunk_maximum_serialized_bytes ||
                !valid_sha256(scope.object.object_id.value()))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Instruction chunk scope reference is malformed"));
            if (index != 0U && scopes[index - 1U].scope_start == scope.scope_start)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Instruction chunk directory repeats an aligned scope"));
        }
        return InstructionChunkDirectory{std::move(identity), std::move(scopes)};
    }

    /// Returns the common content and decoder identity pinned by all current scope objects.
    /// @return Borrowed immutable directory identity.
    [[nodiscard]] const InstructionChunkDirectoryIdentity& identity() const noexcept {
        return identity_;
    }

    /// Returns all current scope references in stable ascending address order.
    /// @return Borrowed immutable scope-to-object mapping.
    [[nodiscard]] const std::vector<InstructionChunkScopeReference>& scopes() const noexcept {
        return scopes_;
    }

    /// Finds the immutable object that owns the aligned scope containing one address.
    /// @param address_offset Full unsigned offset within the directory address space.
    /// @return Borrowed scope reference, or no value when that scope has no published listing object.
    [[nodiscard]] const InstructionChunkScopeReference* find_scope(std::uint64_t address_offset) const noexcept {
        const auto aligned_start = address_offset - address_offset % instruction_chunk_scope_size;
        const auto iterator = std::ranges::lower_bound(scopes_, aligned_start, {},
                                                       &InstructionChunkScopeReference::scope_start);
        return iterator != scopes_.end() && iterator->scope_start == aligned_start ? &*iterator : nullptr;
    }

    /// Selects objects that may contain starts or overlaps for a closed query interval.
    /// @param start_offset First queried byte address.
    /// @param end_offset_inclusive Last queried byte address.
    /// @return Ordered references from the scope containing the earliest possible instruction start through the end
    /// scope. The one-megabyte look-back includes instructions that begin in a prior scope and cross the query start.
    [[nodiscard]] std::vector<InstructionChunkScopeReference>
    scopes_for_overlap(std::uint64_t start_offset, std::uint64_t end_offset_inclusive) const {
        std::vector<InstructionChunkScopeReference> result;
        if (start_offset > end_offset_inclusive)
            return result;
        const auto lookback = static_cast<std::uint64_t>(instruction_chunk_maximum_instruction_length - 1U);
        const auto earliest_start = start_offset > lookback ? start_offset - lookback : 0U;
        const auto first_scope = earliest_start - earliest_start % instruction_chunk_scope_size;
        const auto last_scope = end_offset_inclusive - end_offset_inclusive % instruction_chunk_scope_size;
        auto iterator = std::ranges::lower_bound(scopes_, first_scope, {},
                                                 &InstructionChunkScopeReference::scope_start);
        for (; iterator != scopes_.end() && iterator->scope_start <= last_scope; ++iterator)
            result.push_back(*iterator);
        return result;
    }

    /// Replaces or inserts one immutable scope while leaving every unrelated object reference unchanged.
    /// @param replacement Scope start and fully formed immutable object reference to publish in the new directory.
    /// @return New directory with one scope changed, or a validation failure; this directory is never mutated.
    [[nodiscard]] core::Result<InstructionChunkDirectory>
    replace_scope(InstructionChunkScopeReference replacement) const {
        auto next = scopes_;
        const auto iterator = std::ranges::lower_bound(next, replacement.scope_start, {},
                                                       &InstructionChunkScopeReference::scope_start);
        if (iterator != next.end() && iterator->scope_start == replacement.scope_start)
            *iterator = std::move(replacement);
        else
            next.insert(iterator, std::move(replacement));
        return create(identity_, std::move(next));
    }

    /// Applies a focused set of scope replacements or deletions as one all-or-nothing directory value.
    /// @param repairs Unique scope changes from a bounded re-decode or corruption repair pass.
    /// @return New directory with the requested scopes changed and all other references retained, or no mutation.
    [[nodiscard]] core::Result<InstructionChunkDirectory>
    repair_scopes(std::span<const InstructionChunkScopeRepair> repairs) const {
        auto next = scopes_;
        std::set<std::uint64_t> seen;
        for (const auto& repair : repairs) {
            if (!seen.insert(repair.scope_start).second)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Partial instruction repair repeats a scope"));
            const auto iterator = std::ranges::lower_bound(next, repair.scope_start, {},
                                                           &InstructionChunkScopeReference::scope_start);
            if (repair.replacement) {
                if (iterator != next.end() && iterator->scope_start == repair.scope_start)
                    *iterator = InstructionChunkScopeReference{repair.scope_start, *repair.replacement};
                else
                    next.insert(iterator, InstructionChunkScopeReference{repair.scope_start, *repair.replacement});
            } else if (iterator != next.end() && iterator->scope_start == repair.scope_start)
                next.erase(iterator);
        }
        return create(identity_, std::move(next));
    }

private:
    /// Creates an already validated immutable directory value.
    /// @param identity Shared content and decoder identity for every scope.
    /// @param scopes Canonical ascending independent scope references.
    InstructionChunkDirectory(InstructionChunkDirectoryIdentity identity,
                              std::vector<InstructionChunkScopeReference> scopes)
        : identity_(std::move(identity)), scopes_(std::move(scopes)) {}

    /// Checks one canonical lowercase SHA-256 content identity.
    /// @param digest Candidate digest text from an input or immutable object.
    /// @return True only for exactly 64 lowercase hexadecimal characters.
    [[nodiscard]] static bool valid_sha256(std::string_view digest) noexcept {
        return digest.size() == 64U && std::ranges::all_of(digest, [](char value) {
                   return (value >= '0' && value <= '9') || (value >= 'a' && value <= 'f');
               });
    }

    /// Accepts plain digest tokens and versioned decoder identities whose final component is a SHA-256 digest.
    /// @param fingerprint Stable decoder identity to validate.
    /// @return True when the token is bounded and its digest suffix is canonical.
    [[nodiscard]] static bool valid_decoder_fingerprint(std::string_view fingerprint) noexcept {
        if (valid_sha256(fingerprint))
            return true;
        return fingerprint.size() > 64U && fingerprint.size() <= 256U && valid_sha256(fingerprint.substr(fingerprint.size() - 64U));
    }

    /// Shared identity used to reject a scope reference from another module or input revision.
    InstructionChunkDirectoryIdentity identity_;
    /// Sparse address-aligned logical scope map; immutable object packs can be repacked independently.
    std::vector<InstructionChunkScopeReference> scopes_;
};

} // namespace recode::runtime::storage::listing
