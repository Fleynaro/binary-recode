/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * See http://www.apache.org/licenses/LICENSE-2.0.
 */
// Module purpose: implement the original address-range string-search engine for
// initialized Program memory. It composes independent width/offset byte matchers,
// preserves cancellation/progress and range resets, and emits exact byte extents.
export module analyzers_new.StringSearcher;
import std;
import analyzers_new.model;
import analyzers_new.task;
import analyzers_new.AsciiCharSetRecognizer;
import analyzers_new.ByteStreamCharMatcher;
import analyzers_new.CharSetRecognizer;
import analyzers_new.CharWidth;
import analyzers_new.FoundString;
import analyzers_new.MultiByteCharMatcher;
import analyzers_new.Sequence;
import analyzers_new.StringDataTypes;

export namespace ghidra::program::util::string {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::data;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::mem;
using namespace ghidra::util::ascii;
using ghidra::util::task::TaskMonitor;

/// Scans discontiguous address ranges with independent source-compatible byte matchers.
class StringSearcher final {
    /// Program owning language byte order, character width, and memory bytes.
    Program& program_;
    /// Independent matcher per encoding width/overlapping byte offset.
    std::vector<std::shared_ptr<ByteStreamCharMatcher>> matchers_;
    /// Required byte alignment for candidate starts and range trimming.
    std::int32_t alignment_;
    /// Minimum accepted character count, excluding the optional terminator.
    std::int32_t minimumStringSize_;
    /// Whether the source callback rejects unterminated sequences.
    bool requireNullTermination_;

    /// Add the source matcher offsets for a selected multi-byte width.
    /// @param width Character byte width.
    /// @param charSet Shared exact printable ASCII recognizer.
    /// @param endian Program source byte order.
    /// @param minimumStringSize Minimum characters excluding null.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/program/util/string/AbstractStringSearcher.java
    void addWidthMatchers(CharWidth width, const std::shared_ptr<CharSetRecognizer>& charSet,
        bool endian, std::int32_t minimumStringSize) {
        const auto size = width.size();
        matchers_.push_back(std::make_shared<MultiByteCharMatcher>(minimumStringSize, charSet, width, endian, alignment_, 0));
        if (size == 2) {
            if (alignment_ == 1)
                matchers_.push_back(std::make_shared<MultiByteCharMatcher>(minimumStringSize, charSet, width, endian, alignment_, 1));
            return;
        }
        if (alignment_ == 1 || alignment_ == 2)
            matchers_.push_back(std::make_shared<MultiByteCharMatcher>(minimumStringSize, charSet, width, endian, alignment_, 2));
        if (alignment_ == 1) {
            matchers_.push_back(std::make_shared<MultiByteCharMatcher>(minimumStringSize, charSet, width, endian, alignment_, 1));
            matchers_.push_back(std::make_shared<MultiByteCharMatcher>(minimumStringSize, charSet, width, endian, alignment_, 3));
        }
    }

    /// Trim the range start to the next source alignment boundary.
    /// @param range Inclusive source memory interval.
    /// @return Original range for alignment one/aligned input, otherwise an interval beginning at the next aligned address.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/program/util/string/AbstractStringSearcher.java
    AddressRangePtr adjustRangeForAlignment(const AddressRangePtr& range) const {
        if (alignment_ == 1) return range;
        const auto offset = range->getMinAddress()->getOffset();
        const auto mod = offset % alignment_;
        if (mod == 0) return range;
        const auto newOffset = std::bit_cast<std::int64_t>(static_cast<std::uint64_t>(offset) +
            static_cast<std::uint64_t>(alignment_) - static_cast<std::uint64_t>(mod));
        const auto start = range->getMinAddress()->getNewAddress(newOffset);
        if (start->compareTo(range->getMaxAddress()) > 0)
            throw std::invalid_argument("Start address must be less than or equal to end address");
        return std::make_shared<AddressRangeImpl>(start, range->getMaxAddress());
    }

    /// Submit a byte-indexed matcher sequence as the original FoundString callback.
    /// @param callback Synchronous source analyzer callback.
    /// @param sequence Inclusive matcher byte interval and datatype.
    /// @param rangeStart First address of the currently adjusted contiguous range.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/program/util/string/AbstractStringSearcher.java
    void processSequence(const std::function<void(const FoundString&)>& callback,
        const std::shared_ptr<Sequence>& sequence, const AddressPtr& rangeStart) const {
        if (!sequence || (requireNullTermination_ && !sequence->isNullTerminated())) return;
        auto address = rangeStart->add(sequence->getStart());
        auto dataType = std::static_pointer_cast<DataType>(sequence->getStringDataType());
        callback(FoundString(std::move(address), sequence->getLength(), std::move(dataType)));
    }

    /// Scan one contiguous interval, preserving matcher reset and inaccessible-byte behavior.
    /// @param range Source inclusive interval.
    /// @param callback Synchronous candidate consumer.
    /// @param monitor Cancellation and progress state.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/program/util/string/AbstractStringSearcher.java
    void searchRange(const AddressRangePtr& range, const std::function<void(const FoundString&)>& callback,
        TaskMonitor& monitor) {
        for (const auto& matcher : matchers_) matcher->reset();
        const auto adjusted = adjustRangeForAlignment(range);
        if (!adjusted) return;
        const auto start = adjusted->getMinAddress();
        const auto length = adjusted->getLength();
        for (std::int32_t i = 0; static_cast<std::int64_t>(i) < length;
             i = std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(i) + 1U)) {
            if (monitor.isCancelled()) return;
            if (i % 1000 == 999) monitor.incrementProgress(1000);
            std::int8_t byte;
            try {
                byte = program_.getMemory().getByte(start->add(i));
            }
            catch (const std::exception&) {
                // Java's search feeds -1 into every matcher when a memory read fails.
                byte = static_cast<std::int8_t>(-1);
            }
            for (const auto& matcher : matchers_) {
                if (matcher->add(byte)) processSequence(callback, matcher->getSequence(), start);
            }
        }
        for (const auto& matcher : matchers_) {
            if (matcher->endSequence()) processSequence(callback, matcher->getSequence(), start);
        }
    }

public:
    /// Select encoding widths from Program organization and construct exact source offsets.
    /// @param program Program supplying memory, endian, and wide-char size.
    /// @param minimumStringSize Minimum accepted characters.
    /// @param alignment Byte alignment applied to starts.
    /// @param allCharSizes Include both UTF-16 and UTF-32 regardless of wide-char size.
    /// @param requireNullTermination Whether emitted candidates must end in zero.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/program/util/string/StringSearcher.java
    StringSearcher(Program& program, std::int32_t minimumStringSize, std::int32_t alignment,
        bool allCharSizes, bool requireNullTermination)
        : program_(program), alignment_(alignment), minimumStringSize_(minimumStringSize),
          requireNullTermination_(requireNullTermination) {
        auto charSet = std::make_shared<AsciiCharSetRecognizer>();
        const bool endian = program_.getLanguage().isBigEndian();
        matchers_.push_back(std::make_shared<MultiByteCharMatcher>(minimumStringSize_, charSet,
            CharWidth::UTF8, endian, alignment_, 0));
        const auto wideCharSize = program_.getDataTypeManager().getDataOrganization().getWideCharSize();
        if (allCharSizes || wideCharSize == 2) addWidthMatchers(CharWidth::UTF16, charSet, endian, minimumStringSize_);
        if (allCharSizes || wideCharSize == 4) addWidthMatchers(CharWidth::UTF32, charSet, endian, minimumStringSize_);
    }

    /// Search the optional address restriction intersected with initialized memory.
    /// @param addressSet Optional requested view; null means all Program memory.
    /// @param callback Synchronous FoundString consumer.
    /// @param searchLoadedMemoryBlocksOnly Whether to intersect loaded or all initialized memory.
    /// @param monitor Source cancellation/progress monitor.
    /// @return Address restriction used for the scan.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/program/util/string/AbstractStringSearcher.java
    AddressSet search(const AddressSetView* addressSet,
        const std::function<void(const FoundString&)>& callback,
        bool searchLoadedMemoryBlocksOnly, TaskMonitor& monitor) {
        const AddressSetView& input = addressSet == nullptr
            ? static_cast<const AddressSetView&>(program_.getMemory()) : *addressSet;
        const auto& memory = program_.getMemory();
        const auto& initialized = searchLoadedMemoryBlocksOnly
            ? memory.getLoadedAndInitializedAddressSet() : memory.getAllInitializedAddressSet();
        auto updated = input.intersect(initialized);
        monitor.initialize(input.getNumAddresses());
        auto ranges = updated.getAddressRanges(true);
        while (ranges.hasNext()) {
            if (monitor.isCancelled()) return updated;
            searchRange(ranges.next(), callback, monitor);
        }
        return updated;
    }
};
}
