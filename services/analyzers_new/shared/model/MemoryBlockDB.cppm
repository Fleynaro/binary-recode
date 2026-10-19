/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: transfer analyzer-visible MemoryBlockDB behavior using in-memory
// initialized bytes instead of DBRecord/SubMemoryBlock persistence. Byte-read access
// deliberately does not enforce the display read-permission bit: the original static
// memory model reads initialized bytes independently of that flag. Mapped subblocks,
// block mutation and file-backed persistence remain explicit pending dependencies.
export module analyzers_new.model:MemoryBlockDB;
import std;
export import :MemoryBlock;
export import :MemoryAccessException;
export import :AddressOverflowException;

export namespace ghidra::program::database::mem {
using namespace ghidra::program::model;
/// In-memory storage substitution for one ordinary original MemoryBlockDB record.
class MemoryBlockDB : public model::mem::MemoryBlock {
    /// Source stored block name; immutable for the import-only storage profile.
    std::string name_;
    /// Retained source start address identity.
    address::AddressPtr startAddress_;
    /// Source positive Java long block length.
    std::int64_t length_;
    /// Source flags byte: read=1, write=2, execute=4, volatile=8, artificial=16.
    std::uint8_t flags_;
    /// Original initialized/uninitialized storage distinction; BSS has no byte vector.
    bool initialized_;
    /// Owned byte backing for initialized ordinary blocks; absent for uninitialized memory.
    std::vector<std::int8_t> bytes_;

    /// Verify same-space block membership before reading. @param addr Candidate source byte.
    /// @return Nonnegative byte offset; out-of-block addresses throw MemoryAccessException.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryBlockDB.java
    std::int64_t getBlockOffset(const address::AddressPtr& addr) const {
        if (!addr->hasSameAddressSpace(startAddress_)) throw model::mem::MemoryAccessException("Address not contained in block: " + addr->toString());
        auto offset = addr->subtract(startAddress_);
        if (offset < 0 || offset >= length_) throw model::mem::MemoryAccessException("Address not contained in block: " + addr->toString());
        return offset;
    }
public:
    /// Substitute only DB/subblock storage with owned bytes and explicit flags.
    /// @param name Original block name. @param startAddress Original start identity.
    /// @param length Positive mapped byte length. @param flags Original permission/attribute bits.
    /// @param initialized Source initializedness. @param bytes Complete initialized bytes or empty for BSS.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryBlockDB.java (DBRecord constructor storage substitution)
    MemoryBlockDB(std::string name, address::AddressPtr startAddress, std::int64_t length, std::uint8_t flags, bool initialized, std::vector<std::int8_t> bytes)
        : name_(std::move(name)), startAddress_(std::move(startAddress)), length_(length), flags_(flags), initialized_(initialized), bytes_(std::move(bytes)) {
        if (!startAddress_ || length_ <= 0) throw std::invalid_argument("Memory block requires a start address and positive length");
        startAddress_->addNoWrap(length_ - 1);
        if (initialized_ ? bytes_.size() != std::uint64_t(length_) : !bytes_.empty()) throw std::invalid_argument("Initialized block bytes must match its complete length; uninitialized blocks have no bytes");
    }
    /// Read original block flags. @return Original byte bits, interpreted unsigned by the native storage bridge.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryBlockDB.java
    int getFlags() const { return flags_; }
    /// Read the artificial attribute from the retained source flags byte.
    /// @return True when bit16 is stored in this block's metadata.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryBlockDB.java (isArtificial)
    bool isArtificial() const override { return (flags_ & 16U) != 0; }
    /// Read the starting address space's overlay property rather than inventing an export default.
    /// @return Actual source overlay-space state.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryBlockDB.java (isOverlay)
    bool isOverlay() const override { return startAddress_->getAddressSpace().isOverlaySpace(); }
    /// Test exact source containment. @param addr Candidate byte. @return Same-space signed distance lies in [0,length).
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryBlockDB.java
    bool contains(const address::AddressPtr& addr) const override { if (!addr->hasSameAddressSpace(startAddress_)) return false; auto offset = addr->subtract(startAddress_); return offset >= 0 && offset < length_; }
    /// Read retained start object. @return Original source lower endpoint identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryBlockDB.java
    address::AddressPtr getStart() const override { return startAddress_; }
    /// Compute source end through Address.add, preserving per-call allocation. @return Inclusive end; length-one blocks retain start identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryBlockDB.java
    address::AddressPtr getEnd() const override { return startAddress_->add(length_ - 1); }
    /// Read source byte length. @return Positive original Java long size.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryBlockDB.java
    std::int64_t getSize() const override { return length_; }
    /// Create original immutable block range wrapper. @return Source inclusive range retaining the start object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryBlockDB.java
    address::AddressRangePtr getAddressRange() const override { return std::make_shared<address::AddressRangeImpl>(startAddress_, length_); }
    /// Read source stored name. @return Block text used by external-block checks.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryBlockDB.java
    std::string getName() const override { return name_; }
    /// Read original readable flag. @return Permission bit one; it does not gate static byte reads.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryBlockDB.java
    bool isRead() const override { return (flags_ & 1) != 0; }
    /// Read original writable flag. @return Permission bit two.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryBlockDB.java
    bool isWrite() const override { return (flags_ & 2) != 0; }
    /// Read original executable flag. @return Permission bit four.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryBlockDB.java
    bool isExecute() const override { return (flags_ & 4) != 0; }
    /// Read original volatile flag. @return Attribute bit eight.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryBlockDB.java
    bool isVolatile() const override { return (flags_ & 8) != 0; }
    /// Read original ordinary-subblock initialization. @return False for BSS even when the block is mapped.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryBlockDB.java
    bool isInitialized() const override { return initialized_; }
    /// Classify this explicitly ordinary block profile. @return False; mapped-block construction is not offered until source mapping is ported.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryBlockDB.java
    bool isMapped() const override { return false; }
    /// Classify source loaded-memory space. @return Original namespace predicate independent of permissions.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryBlockDB.java
    bool isLoaded() const override { return startAddress_->getAddressSpace().isLoadedMemorySpace(); }
    /// Classify the original EXTERNAL placeholder block by name. @return True only for exact EXTERNAL text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBlock.java
    bool isExternalBlock() const override { return name_ == model::mem::EXTERNAL_BLOCK_NAME; }
    /// Read source byte after complete block membership validation. @param addr Requested initialized byte. @return Signed Java byte; BSS reads throw the original diagnostic.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryBlockDB.java
    std::int8_t getByte(const address::AddressPtr& addr) const override {
        auto offset = getBlockOffset(addr);
        if (!initialized_) throw model::mem::MemoryAccessException("Attempted to read from uninitialized block");
        return bytes_[std::size_t(offset)];
    }
    /// Read at most the remainder of this ordinary source block. @param addr First byte. @param bytes Destination buffer. @return Source copied count; BSS reads throw.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryBlockDB.java
    int getBytes(const address::AddressPtr& addr, std::span<std::int8_t> bytes) const override {
        auto offset = getBlockOffset(addr);
        if (!initialized_) throw model::mem::MemoryAccessException("Attempted to read from uninitialized block");
        auto len = std::min(bytes.size(), std::size_t(length_ - offset));
        std::copy_n(bytes_.begin() + std::ptrdiff_t(offset), len, bytes.begin());
        return int(len);
    }
};
}
