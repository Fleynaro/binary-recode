/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: transfer analyzer-facing MemoryMapDB queries and cross-block
// reads using owned ordinary MemoryBlock objects instead of database adapters.
// Initialized, loaded, executable and external-block inventories remain distinct.
// Mapped-subblock creation, overlay mutation and write APIs are explicitly pending.
export module analyzers_new.model:MemoryMapDB;
import std;
export import :Memory;
export import :Program;
export import :MemoryAccessException;
export import :AddressOverflowException;

export namespace ghidra::program::database::mem {
using namespace ghidra::program::model;
/// Source memory-map behavior with persistence replaced by ordered in-memory blocks.
class MemoryMapDB : public model::mem::Memory {
    /// Program identity borrowed for the map's entire lifetime.
    listing::Program* program_;
    /// Original default byte order selected by language/compiler initialization.
    bool bigEndian_;
    /// Existing block identities in source address order.
    std::map<address::AddressPtr, model::mem::MemoryBlockPtr, address::AddressLess> blocks_;
    /// Complete mapped physical address inventory, including uninitialized BSS.
    address::AddressSet addrSet_;
    /// Initialized bytes across all physical spaces.
    address::AddressSet initialized_;
    /// Initialized bytes restricted to loaded memory spaces.
    address::AddressSet initializedAndLoaded_;
    /// Complete ranges of executable blocks, independently of initializedness.
    address::AddressSet execute_;
    /// Complete original EXTERNAL-named placeholder-block ranges.
    address::AddressSet externalBlock_;
    /// Native import event bridge; root Program supplies original ProgramChangeRecord emission.
    std::function<void(const model::mem::MemoryBlockPtr&)> blockAdded_;

    /// Decode a complete scalar through original block reads. @tparam U Unsigned scalar bits.
    /// @param addr First byte. @param bigEndian Selected byte order. @param scalarName Original diagnostic type word.
    /// @return Unsigned bit pattern; short reads throw the original source diagnostic.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    template<class U> U readScalar(const address::AddressPtr& addr, bool bigEndian, std::string_view scalarName) const {
        std::array<std::int8_t, sizeof(U)> bytes{};
        if (getBytes(addr, bytes) != int(bytes.size())) throw model::mem::MemoryAccessException("Could not get " + std::string(scalarName) + " at " + addr->toString(true));
        U value = 0;
        for (std::size_t i = 0; i < bytes.size(); ++i) value = U(value | (U(std::uint8_t(bytes[i])) << ((bigEndian ? bytes.size() - 1 - i : i) * 8)));
        return value;
    }
public:
    /// Replace only DBHandle/AddressMap persistence with a Program-owned ordinary block store.
    /// @param program Owning Program, which outlives the map. @param bigEndian Source default byte order.
    /// @param blockAdded Native bridge emitting the original block-add event after state mutation.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java (constructor storage substitution)
    MemoryMapDB(listing::Program& program, bool bigEndian, std::function<void(const model::mem::MemoryBlockPtr&)> blockAdded)
        : program_(&program), bigEndian_(bigEndian), blockAdded_(std::move(blockAdded)) {}
    /// Import an ordinary source block after validating overlap, then publish its original event.
    /// @param block Existing initialized/uninitialized block identity; mapped/overlay creation remains unsupported.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java (createBlock storage substitution)
    void addBlock(const model::mem::MemoryBlockPtr& block) {
        if (!block) throw std::invalid_argument("Cannot add a null memory block");
        auto start = block->getStart(); auto end = block->getEnd();
        if (block->isMapped() || start->getAddressSpace().isOverlaySpace()) throw std::logic_error("Mapped and overlay memory block creation is pending");
        if (addrSet_.intersects(start, end)) throw std::invalid_argument("Memory block overlaps existing memory");
        blocks_.emplace(start, block);
        addrSet_.addRange(start, end);
        if (block->isInitialized()) {
            initialized_.addRange(start, end);
            if (start->isLoadedMemoryAddress()) initializedAndLoaded_.addRange(start, end);
        }
        if (block->isExecute()) execute_.addRange(start, end);
        if (block->isExternalBlock()) externalBlock_.addRange(start, end);
        if (blockAdded_) blockAdded_(block);
    }
    /// Read original Program identity. @return Borrowed owning Program reference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    listing::Program& getProgram() const override { return *program_; }
    /// Read source default byte order. @return Original endian flag.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    bool isBigEndian() const override { return bigEndian_; }
    /// Read original initialized inventory. @return Memory-owned immutable view.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    const address::AddressSetView& getAllInitializedAddressSet() const override { return initialized_; }
    /// Read initialized loaded bytes only. @return Memory-owned immutable view excluding BSS/OTHER.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    const address::AddressSetView& getLoadedAndInitializedAddressSet() const override { return initializedAndLoaded_; }
    /// Test original external placeholder block membership. @param addr Candidate address. @return Source EXTERNAL-block inventory membership.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    bool isExternalBlockAddress(const address::AddressPtr& addr) const override { return externalBlock_.contains(addr); }
    /// Read executable source inventory. @return Independent complete-range snapshot.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    address::AddressSet getExecuteSet() const override { return address::AddressSet(execute_); }
    /// Read existing blocks in original ascending start-address order. @return Original identities, without copying block values.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    std::vector<model::mem::MemoryBlockPtr> getBlocks() const override { std::vector<model::mem::MemoryBlockPtr> result; result.reserve(blocks_.size()); for (const auto& [start, block] : blocks_) result.push_back(block); return result; }
    /// Find containing source block. @param addr Candidate byte. @return Existing block identity or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    model::mem::MemoryBlockPtr getBlock(const address::AddressPtr& addr) const override { auto it = blocks_.upper_bound(addr); if (it == blocks_.begin()) return nullptr; --it; return it->second->contains(addr) ? it->second : nullptr; }
    /// Find the first original block with an exact name. @param blockName Source name. @return Existing identity or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    model::mem::MemoryBlockPtr getBlock(std::string_view blockName) const override { for (const auto& [start, block] : blocks_) if (block->getName() == blockName) return block; return nullptr; }
    /// Read one original initialized byte, independently of display permissions. @param addr Candidate source byte. @return Java signed byte or original missing-memory error.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    std::int8_t getByte(const address::AddressPtr& addr) const override { auto block = getBlock(addr); if (!block) throw model::mem::MemoryAccessException("Address " + addr->toString(true) + " does not exist in memory"); return block->getByte(addr); }
    /// Read across original adjacent blocks until a gap, BSS or namespace end. @param address First byte. @param bytes Entire destination buffer. @return Original partial count; no readable initial bytes throw.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    int getBytes(const address::AddressPtr& address, std::span<std::int8_t> bytes) const override {
        int numRead = 0; std::int64_t lastRead = 0; auto addr = address;
        while (numRead < int(bytes.size())) {
            try {
                addr = addr->addNoWrap(lastRead);
                auto block = getBlock(addr);
                if (!block) break;
                if (block->isInitialized() || block->isMapped()) lastRead = block->getBytes(addr, bytes.subspan(std::size_t(numRead)));
                else break;
                numRead += int(lastRead);
            }
            catch (const address::AddressOverflowException&) { break; }
        }
        if (numRead == 0 && !bytes.empty()) throw model::mem::MemoryAccessException("Unable to read bytes at " + addr->toString(true));
        return numRead;
    }
    /// Read original destination-array slice. @param addr First byte. @param bytes Destination. @param dIndex First destination index. @param size Requested bytes. @return Source copied count after Java array-bound validation.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    int getBytes(const address::AddressPtr& addr, std::vector<std::int8_t>& bytes, int dIndex, int size) const override {
        if (size <= 0) return 0;
        if (dIndex < 0 || size < 0 || std::size_t(dIndex) > bytes.size() || std::size_t(size) > bytes.size() - std::size_t(dIndex)) throw std::out_of_range("IndexOutOfBoundsException");
        return getBytes(addr, std::span<std::int8_t>(bytes).subspan(std::size_t(dIndex), std::size_t(size)));
    }
    /// Read a complete default-endian source short. @param addr First byte. @return Exact Java signed bits; incomplete reads throw.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    std::int16_t getShort(const address::AddressPtr& addr) const override { return getShort(addr, bigEndian_); }
    /// Read a complete explicit-endian source short. @param addr First byte. @param isBigEndian Requested source order. @return Exact Java signed bits; incomplete reads throw.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    std::int16_t getShort(const address::AddressPtr& addr, bool isBigEndian) const override { return std::bit_cast<std::int16_t>(readScalar<std::uint16_t>(addr, isBigEndian, "short")); }
    /// Read a complete default-endian source int. @param addr First byte. @return Exact Java signed bits; incomplete reads throw.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    std::int32_t getInt(const address::AddressPtr& addr) const override { return getInt(addr, bigEndian_); }
    /// Read a complete explicit-endian source int. @param addr First byte. @param isBigEndian Requested source order. @return Exact Java signed bits; incomplete reads throw.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    std::int32_t getInt(const address::AddressPtr& addr, bool isBigEndian) const override { return std::bit_cast<std::int32_t>(readScalar<std::uint32_t>(addr, isBigEndian, "int")); }
    /// Read a complete default-endian source long. @param addr First byte. @return Exact Java signed bits; incomplete reads throw.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    std::int64_t getLong(const address::AddressPtr& addr) const override { return getLong(addr, bigEndian_); }
    /// Read a complete explicit-endian source long. @param addr First byte. @param isBigEndian Requested source order. @return Exact Java signed bits; incomplete reads throw.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    std::int64_t getLong(const address::AddressPtr& addr, bool isBigEndian) const override { return std::bit_cast<std::int64_t>(readScalar<std::uint64_t>(addr, isBigEndian, "long")); }
    /// Test mapped physical membership. @param addr Candidate byte. @return Original mapped-set containment.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    bool contains(const address::AddressPtr& addr) const override { return addrSet_.contains(addr); }
    /// Test complete mapped interval. @param start First byte. @param end Last byte. @return Original same-space containment.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    bool contains(const address::AddressPtr& start, const address::AddressPtr& end) const override { return addrSet_.contains(start, end); }
    /// Test mapped subset membership. @param set Source restriction. @return Original mapped-set subset predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    bool contains(const address::AddressSetView& set) const override { return addrSet_.contains(set); }
    /// Test mapped memory emptiness. @return True when no block addresses exist.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    bool isEmpty() const override { return addrSet_.isEmpty(); }
    /// Read mapped minimum. @return Existing endpoint or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    address::AddressPtr getMinAddress() const override { return addrSet_.getMinAddress(); }
    /// Read mapped maximum. @return Existing endpoint or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    address::AddressPtr getMaxAddress() const override { return addrSet_.getMaxAddress(); }
    /// Count merged mapped intervals. @return Source range count, not block count.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    int getNumAddressRanges() const override { return addrSet_.getNumAddressRanges(); }
    /// Count all mapped bytes including BSS. @return Original Java long count.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    std::int64_t getNumAddresses() const override { return addrSet_.getNumAddresses(); }
    /// Iterate mapped source ranges. @param forward Direction. @return Live source interval cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    address::AddressRangeIterator getAddressRanges(bool forward = true) const override { return addrSet_.getAddressRanges(forward); }
    /// Iterate mapped ranges from a value. @param start Inclusive search value. @param forward Direction. @return Source interval cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    address::AddressRangeIterator getAddressRanges(const address::AddressPtr& start, bool forward) const override { return addrSet_.getAddressRanges(start, forward); }
    /// Iterate mapped source bytes. @param forward Direction. @return Source byte cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    address::AddressIterator getAddresses(bool forward) const override { return addrSet_.getAddresses(forward); }
    /// Iterate mapped bytes from a value. @param start Search address. @param forward Direction. @return Source byte cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    address::AddressIterator getAddresses(const address::AddressPtr& start, bool forward) const override { return addrSet_.getAddresses(start, forward); }
    /// Test mapped interval overlap. @param start First byte. @param end Last byte. @return Source inclusive overlap.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    bool intersects(const address::AddressPtr& start, const address::AddressPtr& end) const override { return addrSet_.intersects(start, end); }
    /// Test mapped set overlap. @param set Candidate set. @return Source overlap predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    bool intersects(const address::AddressSetView& set) const override { return addrSet_.intersects(set); }
    /// Intersect mapped region. @param start First byte. @param end Last byte. @return Source common-address snapshot.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    address::AddressSet intersectRange(address::AddressPtr start, address::AddressPtr end) const override { return addrSet_.intersectRange(std::move(start), std::move(end)); }
    /// Intersect mapped source sets. @param set Other view. @return Common-address snapshot.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    address::AddressSet intersect(const address::AddressSetView& set) const override { return addrSet_.intersect(set); }
    /// Merge source mapped sets; union is a C++ keyword. @param set Other view. @return Source union snapshot.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    address::AddressSet unionSet(const address::AddressSetView& set) const override { return addrSet_.unionSet(set); }
    /// Subtract source mapped sets. @param set Removed addresses. @return Difference snapshot.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    address::AddressSet subtract(const address::AddressSetView& set) const override { return addrSet_.subtract(set); }
    /// Compute source mapped symmetric difference; xor is a C++ keyword. @param set Other view. @return Source symmetric difference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    address::AddressSet xorSet(const address::AddressSetView& set) const override { return addrSet_.xorSet(set); }
    /// Compare complete mapped addresses. @param set Candidate inventory. @return Source equality.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    bool hasSameAddresses(const address::AddressSetView& set) const override { return addrSet_.hasSameAddresses(set); }
    /// Read mapped merged interval containing a byte. @param addr Candidate address. @return Source interval or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    address::AddressRangePtr getRangeContaining(const address::AddressPtr& addr) const override { return addrSet_.getRangeContaining(addr); }
    /// Read first mapped merged interval. @return Source range or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    address::AddressRangePtr getFirstRange() const override { return addrSet_.getFirstRange(); }
    /// Read final mapped merged interval. @return Source range or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    address::AddressRangePtr getLastRange() const override { return addrSet_.getLastRange(); }
    /// Find earliest common mapped address. @param set Other view. @return Source common address or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    address::AddressPtr findFirstAddressInCommon(const address::AddressSetView& set) const override { return addrSet_.findFirstAddressInCommon(set); }
    /// Format source mapped inventory. @return Original AddressSet interval display.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java
    std::string toString() const override { return addrSet_.toString(); }
};
}

