/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: translate Ghidra's nonwrapping memory-buffer cache, origin reuse,
// single-byte recaching and scalar fallback behavior. The original getBytes cache
// boundary condition is retained verbatim; cache misses preserve source partial reads.
export module analyzers_new.model:MemoryBufferImpl;
import std;
export import :MemBuffer;
export import :GhidraConverters;
export import :AddressOverflowException;
export import :AddressOutOfBoundsException;

export namespace ghidra::program::model::mem {
/// Source mutable-origin buffered view; borrows Memory, owns only its cache bytes.
class MemoryBufferImpl : public MemBuffer {
    /// Static source cache size used by the two-argument constructor.
    static constexpr int DEFAULT_BUFSIZE = 1024;
    /// Immutable source endian converter identity, selected on construction.
    const ghidra::util::GhidraDataConverter* converter_;
    /// Borrowed backing memory; its Program outlives this buffer.
    Memory* mem_;
    /// Retained origin address object; setPosition preserves supplied identity.
    address::AddressPtr startAddr_;
    /// Owned source byte cache, including cached bytes before a shifted origin.
    std::vector<std::int8_t> buffer_;
    /// Cache-array index corresponding to logical relative offset zero.
    int startAddrIndex_ = 0;
    /// Lowest valid relative cached byte offset.
    int minOffset_ = 0;
    /// Highest valid relative cached byte offset; -1 means no readable cache.
    int maxOffset_ = -1;
    /// Source one-percent threshold for reusing a shifted cache origin.
    int threshold_ = 0;
    /// Preserve Java int addition. @param left First signed int. @param right Second signed int. @return Exact wrapping Java bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBufferImpl.java
    static int intAdd(int left, int right) { return std::bit_cast<std::int32_t>(std::uint32_t(left) + std::uint32_t(right)); }
    /// Validate Java byte-array allocation before native unsigned conversion. @param bufSize Source signed size. @return Nonnegative native size; negative requests throw.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBufferImpl.java
    static std::size_t arraySize(int bufSize) { if (bufSize < 0) throw std::length_error("NegativeArraySizeException"); return std::size_t(bufSize); }
public:
    /// Construct with source's 1024-byte cache. @param mem Borrowed Program memory. @param addr Source origin identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBufferImpl.java
    MemoryBufferImpl(Memory& mem, address::AddressPtr addr) : MemoryBufferImpl(mem, std::move(addr), DEFAULT_BUFSIZE) {}
    /// Construct and prime the source cache. @param mem Borrowed Program memory. @param addr Origin. @param bufSize Original signed cache size, including allowed zero.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBufferImpl.java
    MemoryBufferImpl(Memory& mem, address::AddressPtr addr, int bufSize) : converter_(&ghidra::util::GhidraDataConverter::getInstance(mem.isBigEndian())), mem_(&mem), buffer_(arraySize(bufSize)), threshold_(bufSize / 100) { setPosition(std::move(addr)); }
    /// Clone the source configuration, reloading cache rather than copying stale bytes. @return New independent buffer borrowing the same Memory and origin object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBufferImpl.java
    std::shared_ptr<MemoryBufferImpl> clone() const { return std::make_shared<MemoryBufferImpl>(*mem_, startAddr_, int(buffer_.size())); }
    /// Advance origin with source nonwrapping arithmetic. @param displacement Signed Java int byte distance; overflow is reported unchanged.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBufferImpl.java
    void advance(int displacement) { setPosition(startAddr_->addNoWrap(displacement)); }
    /// Reposition while preserving source cache reuse threshold. @param addr New retained origin; failed cache reads leave maxOffset=-1.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBufferImpl.java
    void setPosition(address::AddressPtr addr) {
        if (minOffset_ <= maxOffset_) {
            if (addr->getAddressSpace().equals(startAddr_->getAddressSpace())) {
                auto diff = addr->subtract(startAddr_);
                if (diff >= minOffset_ && diff < intAdd(maxOffset_, -threshold_)) {
                    startAddr_ = std::move(addr);
                    auto intDiff = std::bit_cast<std::int32_t>(std::uint32_t(diff));
                    minOffset_ = intAdd(minOffset_, std::bit_cast<std::int32_t>(0U - std::uint32_t(intDiff)));
                    maxOffset_ = intAdd(maxOffset_, std::bit_cast<std::int32_t>(0U - std::uint32_t(intDiff)));
                    startAddrIndex_ = intAdd(startAddrIndex_, intDiff);
                    return;
                }
            }
        }
        startAddr_ = std::move(addr);
        startAddrIndex_ = 0;
        minOffset_ = 0;
        maxOffset_ = -1;
        try { maxOffset_ = intAdd(mem_->getBytes(startAddr_, buffer_, 0, int(buffer_.size())), -1); }
        catch (const address::AddressOutOfBoundsException&) { /* Original failed priming leaves an empty cache. */ }
        catch (const MemoryAccessException&) { /* Original deferred read failure is raised on actual access. */ }
    }
    /// Read cached byte or recache at the requested source offset. @param offset Relative signed byte displacement. @return Exact Java byte; nonwrapping overflow becomes MemoryAccessException.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBufferImpl.java
    std::int8_t getByte(int offset) override {
        if (offset >= minOffset_ && offset <= maxOffset_) return buffer_.at(std::size_t(intAdd(startAddrIndex_, offset)));
        try {
            auto addr = startAddr_->addNoWrap(offset);
            int nRead = mem_->getBytes(addr, buffer_, 0, int(buffer_.size()));
            startAddrIndex_ = std::bit_cast<std::int32_t>(0U - std::uint32_t(offset));
            minOffset_ = offset;
            maxOffset_ = intAdd(intAdd(offset, nRead), -1);
            return buffer_.at(0);
        }
        catch (const address::AddressOverflowException& e) { throw MemoryAccessException(e.what()); }
    }
    /// Read current source origin. @return Retained origin address object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBufferImpl.java
    address::AddressPtr getAddress() const override { return startAddr_; }
    /// Read borrowed backing memory. @return Nonnull Memory pointer retained externally.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBufferImpl.java
    Memory* getMemory() const override { return mem_; }
    /// Read bytes with original inclusive-cache boundary test. @param bytes Entire destination span. @param offset Relative first byte. @return Source copied count, or zero for overflow/unreadable initial byte.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBufferImpl.java
    int getBytes(std::span<std::int8_t> bytes, int offset) override {
        if (offset >= minOffset_ && intAdd(int(bytes.size()), offset) <= maxOffset_) {
            auto index = intAdd(startAddrIndex_, offset);
            if (index < 0 || std::size_t(index) > buffer_.size() || bytes.size() > buffer_.size() - std::size_t(index)) throw std::out_of_range("ArrayIndexOutOfBoundsException");
            std::copy_n(buffer_.begin() + index, bytes.size(), bytes.begin());
            return int(bytes.size());
        }
        try { return mem_->getBytes(startAddr_->addNoWrap(offset), bytes); }
        catch (const address::AddressOverflowException&) { return 0; }
        catch (const MemoryAccessException&) { return 0; }
    }
    /// Read source memory byte order. @return Current backing-memory endian flag.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBufferImpl.java
    bool isBigEndian() const override { return mem_->isBigEndian(); }
    /// Read complete source short through the construction-time converter. @param offset Relative first byte. @return Original signed scalar bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBufferImpl.java
    std::int16_t getShort(int offset) override { return converter_->getShort(*this, offset); }
    /// Read complete source int through the construction-time converter. @param offset Relative first byte. @return Original signed scalar bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBufferImpl.java
    std::int32_t getInt(int offset) override { return converter_->getInt(*this, offset); }
    /// Read complete source long through the construction-time converter. @param offset Relative first byte. @return Original signed scalar bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBufferImpl.java
    std::int64_t getLong(int offset) override { return converter_->getLong(*this, offset); }
};
}
