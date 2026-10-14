// Module purpose: This module reduces consecutive target memory observations to stable element patches. It preserves
// the caller/effect/final timeline and fails when the producer's write permissions or cell layouts are inconsistent.
export module recode.service.test_snapshots.state_delta;

import std;
import recode.core;

export namespace recode::services::test_snapshots {
namespace core = recode::core;

/// Compares normalized values without interpreting their raw bit strings.
/// @param left First value to compare.
/// @param right Second value to compare.
/// @return True only when kind, bytes, object identity, offset, and function identity all match.
[[nodiscard]] inline bool same_snapshot_value(const core::SchemaSnapshotValue& left,
                                              const core::SchemaSnapshotValue& right) {
    return left.kind == right.kind && left.bytes == right.bytes && left.object_id == right.object_id &&
           left.object_offset == right.object_offset && left.function.module == right.function.module &&
           left.function.symbol == right.function.symbol &&
           left.function.relative_address == right.function.relative_address;
}

/// Calculates the minimal element changes between two equally shaped target observations.
/// @param before Previous full memory state, normally BASE or the prior AFTER_CALL observation.
/// @param after New full state observed before a call, after a call, or before target RET.
/// @return Changed elements sorted by schema cell key and array index.
/// @errors Returns invalid_argument when layouts differ and conflict when a read-only cell changed.
[[nodiscard]] core::Result<std::vector<core::SchemaSnapshotPatch>>
diff_snapshot_cells(std::span<const core::SchemaSnapshotCell> before,
                    std::span<const core::SchemaSnapshotCell> after) {
    std::unordered_map<std::string, const core::SchemaSnapshotCell*> previous;
    for (const auto& cell : before)
        previous.emplace(cell.cell_id, std::addressof(cell));
    if (previous.size() != before.size() || after.size() != before.size())
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Memory observations must contain one stable entry per target cell."));
    std::vector<core::SchemaSnapshotPatch> patches;
    for (const auto& current : after) {
        const auto old = previous.find(current.cell_id);
        if (old == previous.end() || old->second->object_id != current.object_id ||
            old->second->offset != current.offset || old->second->element_width != current.element_width ||
            old->second->stride != current.stride || old->second->values.size() != current.values.size() ||
            old->second->read != current.read || old->second->write != current.write ||
            old->second->encoding != current.encoding)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Memory observation layout changed during one function invocation."));
        for (std::size_t index = 0U; index < current.values.size(); ++index) {
            if (same_snapshot_value(old->second->values[index], current.values[index]))
                continue;
            if (!current.write)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         std::format(
                                                             "Tracked read-only memory cell '{}' changed during execution.",
                                                             current.cell_id)));
            if (index > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Snapshot cell element index exceeds the portable format."));
            patches.push_back(core::SchemaSnapshotPatch{current.cell_id, static_cast<std::uint32_t>(index),
                                                        current.values[index]});
        }
    }
    std::ranges::sort(patches, [](const auto& left, const auto& right) {
        return std::tie(left.cell_id, left.element_index) < std::tie(right.cell_id, right.element_index);
    });
    return patches;
}

/// Checks that every patch targets a writable cell and an existing element before it enters a record.
/// @param cells Full target memory layout whose role metadata authorizes changes.
/// @param patches Element changes produced from two observations.
/// @return Empty success when all patch references and permissions are valid.
/// @errors Returns invalid_argument for an unknown cell/index and conflict for a write to a read-only cell.
[[nodiscard]] core::Result<void>
validate_snapshot_patches(std::span<const core::SchemaSnapshotCell> cells,
                          std::span<const core::SchemaSnapshotPatch> patches) {
    for (const auto& patch : patches) {
        const auto cell = std::ranges::find(cells, patch.cell_id, &core::SchemaSnapshotCell::cell_id);
        if (cell == cells.end() || patch.element_index >= cell->values.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Snapshot patch references an unknown cell or array element."));
        if (!cell->write)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Snapshot patch attempts to apply a read-only cell."));
    }
    return {};
}

} // namespace recode::services::test_snapshots
