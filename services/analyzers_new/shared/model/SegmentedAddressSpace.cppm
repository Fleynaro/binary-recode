/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: provide the source address-space subtype and real-mode bounds
// used by analyzer capability checks. The translated analyzer only asks whether
// its default space is segmented, so this module preserves that concrete type test,
// source pointer width, and flat/segment conversion rules without claiming the
// separate SegmentedAddress display/normalization class has been transferred.
export module analyzers_new.model:SegmentedAddressSpace;
import std;
export import :GenericAddressSpace;

export namespace ghidra::program::model::address {

/// GenericAddressSpace specialization for segmented machine address namespaces.
/// The public real-mode constructor matches the source 21-bit address domain;
/// wider protected-mode spaces are bounded by a derived model specialization.
class SegmentedAddressSpace : public GenericAddressSpace {
    /// Flat real-mode maximum, including the original high-memory extension.
    static constexpr std::int64_t REALMODE_MAXOFFSET = 0x10ffef;
    /// Number of flat address bits represented by the real-mode constructor.
    static constexpr int REALMODE_SIZE = 21;

protected:
    /// Construct a wider RAM space for a source-compatible specialized mapping.
    /// @param name Stable address-space name.
    /// @param size Flat address width in bits.
    /// @param unique Original language-unique space identifier.
    /// @pre Derived constructors must establish their own maximum flat address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/SegmentedAddressSpace.java
    SegmentedAddressSpace(std::string name, int size, int unique)
        : GenericAddressSpace(std::move(name), size, AddressSpace::TYPE_RAM, unique) {}

    /// Map a segment and offset to the source x86 real-mode flat address.
    /// @param segment 16-bit segment selector.
    /// @param offset Segment-relative byte offset.
    /// @return Flat byte address computed as segment times sixteen plus offset.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/SegmentedAddressSpace.java
    virtual std::int64_t getFlatOffset(int segment, std::int64_t offset) const {
        // Java long shifts and addition wrap; unsigned operations reproduce those bits without C++ overflow.
        const auto base = std::uint64_t(std::int64_t(segment)) << 4;
        return std::bit_cast<std::int64_t>(base + std::uint64_t(offset));
    }

    /// Choose the original default segment for a flat real-mode offset.
    /// @param flat Flat byte offset.
    /// @return Source default segment, including the special high-memory case.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/SegmentedAddressSpace.java
    virtual int getDefaultSegmentFromFlat(std::int64_t flat) const {
        if (flat > 0xfffff) return 0xffff;
        return int((std::uint64_t(flat) >> 4) & 0xf000);
    }

    /// Choose the offset paired with the source default segment.
    /// @param flat Flat byte offset.
    /// @return Offset portion in the default segment.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/SegmentedAddressSpace.java
    virtual std::int64_t getDefaultOffsetFromFlat(std::int64_t flat) const {
        return flat > 0xfffff ? flat - 0xffff0 : std::int64_t(std::uint64_t(flat) & 0xffffU);
    }

    /// Compute the offset in a caller-selected segment.
    /// @param flat Flat byte offset.
    /// @param segment Selected segment selector.
    /// @return Flat offset minus the segment base.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/SegmentedAddressSpace.java
    virtual std::int64_t getOffsetFromFlat(std::int64_t flat, int segment) const {
        // Keep Java long subtraction semantics for any segment bits supplied by a derived mapping.
        const auto base = std::uint64_t(std::int64_t(segment)) << 4;
        return std::bit_cast<std::int64_t>(std::uint64_t(flat) - base);
    }

public:
    /// Construct the original x86 real-mode segmented address space.
    /// @param name Stable space name.
    /// @param unique Original space ID index.
    /// @throws std::invalid_argument when the unique index is outside source bounds.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/SegmentedAddressSpace.java
    SegmentedAddressSpace(std::string name, int unique)
        : GenericAddressSpace(std::move(name), REALMODE_SIZE, AddressSpace::TYPE_RAM, unique) {
        maxOffset_ = REALMODE_MAXOFFSET;
        spaceSize_ = REALMODE_MAXOFFSET + 1;
    }

    /// Preserve the source two-byte pointer width regardless of flat address width.
    /// @return Two bytes for segmented address encoding.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/SegmentedAddressSpace.java
    int getPointerSize() const override { return 2; }

};

}
