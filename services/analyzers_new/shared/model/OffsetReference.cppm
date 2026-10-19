/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: preserve the exact base-plus-offset reference interface consumed
// by switch-table negative-offset classification. The EXTERNAL block exception
// remains a concrete reference manager responsibility rather than changing offsets.
export module analyzers_new.model:OffsetReference;
import std;
export import :Reference;
export namespace ghidra::program::model::symbol {
/// Memory reference retaining a signed displacement and original base identity.
class OffsetReference : public Reference {
public:
    /// Read original signed displacement.
    /// @return Source Java long offset, independent of EXTERNAL destination spacing.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/OffsetReference.java (getOffset)
    virtual std::int64_t getOffset() const = 0;
    /// Read original displacement base.
    /// @return Retained source address identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/OffsetReference.java (getBaseAddress)
    virtual address::AddressPtr getBaseAddress() const = 0;
    /// Resolve base plus signed displacement except in the reserved EXTERNAL block.
    /// @return Base itself for EXTERNAL; computed destination otherwise.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/OffsetReference.java (getToAddress)
    virtual address::AddressPtr getToAddress() const override = 0;
};
}
