// Module purpose: This implementation owns the Glaze BEVE codec for AnalysisContext checkpoints. Keeping Glaze's
// standard-library header implementation details outside the exported context interface protects downstream MSVC
// standard-module imports while preserving a compact, ownership-transfer based checkpoint path.
module;

#include <glaze/glaze.hpp>

module analyzer_context;

import recode.core.address_space;
import recode.core.decoded_instruction;
import recode.core.pcode;
import recode.core.storage_location;
import std;

namespace glz {

/// Serializes interned address spaces by stable spelling instead of process-local pointer identity.
template <>
struct meta<recode::core::AddressSpaceId> {
    /// Maps the canonical name getter and setter onto one portable binary string value.
    static constexpr auto value = glz::custom<&recode::core::AddressSpaceId::set_name,
                                              &recode::core::AddressSpaceId::name>;
};

/// Exposes storage coordinates while preserving the interned address-space adapter above.
template <>
struct meta<recode::core::StorageLocation> {
    /// Serializes the space, offset, and width in stable member order.
    static constexpr auto value = glz::object(&recode::core::StorageLocation::space,
                                              &recode::core::StorageLocation::offset,
                                              &recode::core::StorageLocation::size);
};

/// Registers the public operation fields of p-code records that have convenience constructors.
template <>
struct meta<recode::core::PcodeOp> {
    /// Preserves opcode, output, ordered inputs, memory space, sequence, and source operand.
    static constexpr auto value = glz::object(&recode::core::PcodeOp::opcode,
                                              &recode::core::PcodeOp::output,
                                              &recode::core::PcodeOp::inputs,
                                              &recode::core::PcodeOp::memory_space,
                                              &recode::core::PcodeOp::sequence_index,
                                              &recode::core::PcodeOp::source_operand);
};

/// Registers decoder output fields because the type also provides non-default convenience constructors.
template <>
struct meta<recode::core::DecodedInstruction> {
    /// Preserves every decoded field consumed by disassembly, reference, and p-code analyzers.
    static constexpr auto value = glz::object(&recode::core::DecodedInstruction::address,
                                              &recode::core::DecodedInstruction::length,
                                              &recode::core::DecodedInstruction::bytes,
                                              &recode::core::DecodedInstruction::mnemonic,
                                              &recode::core::DecodedInstruction::assembly,
                                              &recode::core::DecodedInstruction::operands,
                                              &recode::core::DecodedInstruction::instruction_mask,
                                              &recode::core::DecodedInstruction::is_x86,
                                              &recode::core::DecodedInstruction::flow,
                                              &recode::core::DecodedInstruction::pcode);
};

} // namespace glz

namespace recode::analyzer {

/// Moves live state into a compact BEVE snapshot and restores indexes afterward so no large collection is copied.
/// @param path Temporary checkpoint path selected by the opt-in analyzer phase cache.
/// @return No value; the file is complete and live analyzer state is restored when this method returns normally.
/// @throws std::runtime_error When the context is not at a drained boundary or Glaze cannot encode/open the file.
/// @sideeffects Temporarily moves canonical context state while retaining already-built relation indexes for the
/// ownership round trip, then rebuilds pointer-based indexes whose map nodes changed ownership.
void AnalysisContext::write_cache_checkpoint(const std::filesystem::path& path) {
    if (!pending_events_.empty() || !active_analyzer_name_.empty()) {
        throw std::runtime_error(
            "Analyzer cache checkpoint requires a drained callback boundary with no pending context events.");
    }
    CacheSnapshot snapshot = take_cache_snapshot();
    try {
        std::vector<char> buffer;
        const auto write_error = glz::write_file_beve(snapshot, path.string(), buffer);
        if (write_error) {
            throw std::runtime_error("Unable to write analyzer cache checkpoint: " +
                                     glz::format_error(write_error, buffer));
        }
    } catch (...) {
        restore_cache_snapshot(std::move(snapshot), false);
        throw;
    }
    // The pointer-free value indexes moved with the snapshot; rebuilding the millions of reference keys here would
    // erase much of the benefit of checkpointing a phase that already completed successfully.
    restore_cache_snapshot(std::move(snapshot), false);
}

/// Loads a compatible BEVE state checkpoint, replaces pending bootstrap events, and reseeds observers from final entities.
/// @param path Existing cache checkpoint file whose key was validated by the manager.
/// @return No value; canonical facts, statistics, and derived indexes are ready before ordinary work resumes.
/// @throws std::runtime_error When an analyzer callback is active, the file is corrupt, or its schema is unsupported.
/// @sideeffects Replaces mutable analysis facts and calls the installed mutation observer once per final function and
/// defined string, including virtual fields; initial loader events are cleared because their committed facts are saved
/// context, and no analyzer-manager event is queued by these diagnostic notifications.
void AnalysisContext::read_cache_checkpoint(const std::filesystem::path& path) {
    if (!active_analyzer_name_.empty()) {
        throw std::runtime_error(
            "Analyzer cache restore cannot replace context state while an analyzer callback is active.");
    }
    CacheSnapshot snapshot;
    std::vector<char> buffer;
    const auto read_error = glz::read_file_beve(snapshot, path.string(), buffer);
    if (read_error) {
        throw std::runtime_error("Unable to read analyzer cache checkpoint: " +
                                 glz::format_error(read_error, buffer));
    }
    if (snapshot.schema_version != 10U) {
        throw std::runtime_error("Analyzer cache checkpoint uses an unsupported context schema.");
    }
    restore_cache_snapshot(std::move(snapshot));
    notify_cache_checkpoint_observers();
}

} // namespace recode::analyzer
