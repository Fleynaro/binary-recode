/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: bind the reusable bulk masked-pattern state machine to a
// Program's initialized memory. Each permitted address range is scanned in
// bounded chunks, with same-block lookbehind/lookahead so marks at chunk edges
// retain Ghidra's overlap and block-boundary behavior before ordered actions run.
export module analyzers_new.byte_patterns:MemoryBytePatternSearcher;
import std;
export import :AddressMatch;
export import :BulkPatternSearcher;
import :ByteSequence;
import :ExtendedByteSequence;
import :MatchAction;
import :Pattern;
import analyzers_new.model;
import analyzers_new.task;

export namespace ghidra::util::bytesearch {
/// Original action-bearing program-memory pattern search adapter.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/MemoryBytePatternSearcher.java
class MemoryBytePatternSearcher {
    /// Main range size used by the original ProgramMemorySearcher buffer rotation.
    static constexpr std::int32_t BUFFER_SIZE = 4096;
    /// Name reported to the task monitor.
    std::string searchName_;
    /// Existing immutable bulk state machine, reused across program/range searches.
    std::shared_ptr<BulkPatternSearcher<Pattern>> searcher_;
    /// Whether ranges must be intersected with the program's executable set.
    bool executableOnly_ = false;

    /// Immutable byte view backed by one bounded read from a single memory block.
    class MemorySequence final : public ByteSequence {
        /// Owned bytes keep the current triple-buffer snapshot stable through matching.
        std::vector<std::int8_t> bytes_;
    public:
        /// Retain one loaded memory slice for the duration of one matcher call.
        /// @param bytes Bytes copied from one initialized block range.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ProgramMemorySearcher.java (AddressableByteSequence)
        explicit MemorySequence(std::vector<std::int8_t> bytes) : bytes_(std::move(bytes)) {}
        /// Read loaded slice length. @return Number of copied bytes.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ProgramMemorySearcher.java
        std::int32_t getLength() const override { return static_cast<std::int32_t>(bytes_.size()); }
        /// Read a loaded signed Java byte. @param index Zero-based source slice index. @return Byte or bounds failure.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ProgramMemorySearcher.java
        std::int8_t getByte(std::int32_t index) const override { return bytes_.at(static_cast<std::size_t>(index)); }
        /// Test source slice availability. @param index First byte. @param length Requested bytes. @return True for an in-bounds nonnegative range.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ProgramMemorySearcher.java
        bool hasAvailableBytes(std::int32_t index, std::int32_t length) const override {
            return index >= 0 && length >= 0 && static_cast<std::size_t>(index) + static_cast<std::size_t>(length) <= bytes_.size();
        }
        /// Copy one source byte interval. @param start First index. @param length Requested byte count. @return Independent copy.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ProgramMemorySearcher.java
        std::vector<std::int8_t> getBytes(std::int32_t start, std::int32_t length) const override {
            if (!hasAvailableBytes(start, length)) throw std::out_of_range("Program memory byte sequence range");
            return {bytes_.begin() + start, bytes_.begin() + start + length};
        }
    };

    /// Read exactly one bounded initialized slice from its owning memory block.
    /// @param block Single source memory block; slices never cross its boundary.
    /// @param start First address in this block.
    /// @param count Nonnegative byte count not extending past block end.
    /// @return Owned source bytes; a short read is treated as an invalid slice.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ProgramMemorySearcher.java (AddressableByteSequence.setRange)
    static std::shared_ptr<MemorySequence> readSequence(ghidra::program::model::mem::MemoryBlock& block,
        ghidra::program::model::address::AddressPtr const& start, std::int32_t count) {
        std::vector<std::int8_t> bytes(static_cast<std::size_t>(count));
        if (count != 0 && block.getBytes(start, std::span<std::int8_t>(bytes)) != count)
            throw std::runtime_error("Short read from initialized pattern-search memory");
        return std::make_shared<MemorySequence>(std::move(bytes));
    }

    /// Apply source post-rules, pre/post callbacks, and actions to one effective mark.
    /// @param program Program being searched and mutated by original pattern actions.
    /// @param match Matched pattern and mark-relative chunk coordinate.
    /// @param actions Shared source action array, which may be absent for a rule-only pattern.
    /// @return No value; rejected post-rules suppress callbacks and all actions.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/MemoryBytePatternSearcher.java (processMatch)
    virtual void processMatch(ghidra::program::model::listing::Program& program,
        AddressMatch<Pattern> const& match, std::shared_ptr<std::vector<std::shared_ptr<MatchAction>>> const& actions) {
        auto pattern = match.getPattern();
        auto mark = match.getAddress();
        auto rawPatternOffset = mark->getOffset() - pattern->getMarkOffset();
        if (!pattern->checkPostRules(rawPatternOffset)) return;
        static const std::vector<std::shared_ptr<MatchAction>> emptyActions;
        auto const& actionList = actions ? *actions : emptyActions;
        preMatchApply(actionList, mark);
        for (auto const& action : actionList) action->apply(program, mark, match);
        postMatchApply(actionList, mark);
    }

    /// Search one range with bounded main/pre/post memory views.
    /// @param program Program whose memory supplies bytes and whose actions receive matches.
    /// @param block Owning block, limiting all overlap bytes to this boundary.
    /// @param range Initialized/permitted range within the block.
    /// @param monitor Progress and cancellation state.
    /// @return No value; each accepted mark is delivered in bulk-search result order.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ProgramMemorySearcher.java (searchRange)
    void searchRange(ghidra::program::model::listing::Program& program,
        ghidra::program::model::mem::MemoryBlock& block,
        ghidra::program::model::address::AddressRange const& range,
        ghidra::util::task::TaskMonitor& monitor) {
        using namespace ghidra::program::model::address;
        auto rangeStart = range.getMinAddress();
        auto overlap = searcher_->getMaxPatternLength();
        for (std::int64_t processed = 0; processed < range.getLength();) {
            monitor.checkCancelled();
            auto count = static_cast<std::int32_t>(std::min<std::int64_t>(BUFFER_SIZE, range.getLength() - processed));
            auto mainStart = rangeStart->add(processed);
            auto mainEnd = mainStart->add(count - 1);
            auto prefixAvailable = mainStart->subtract(*block.getStart());
            auto prefixCount = static_cast<std::int32_t>(std::min<std::int64_t>(std::max<std::int64_t>(0, prefixAvailable), overlap));
            auto suffixAvailable = block.getEnd()->subtract(*mainEnd);
            auto suffixCount = static_cast<std::int32_t>(std::min<std::int64_t>(std::max<std::int64_t>(0, suffixAvailable), overlap));
            auto preStart = mainStart->subtract(prefixCount);
            auto main = readSequence(block, mainStart, count);
            auto pre = readSequence(block, preStart, prefixCount);
            auto post = readSequence(block, mainEnd->next(), suffixCount);
            ExtendedByteSequence sequence(main, pre, post, overlap);
            std::vector<Match<Pattern>> matches;
            searcher_->search(sequence, matches);
            for (auto const& found : matches) {
                auto pattern = found.getPattern();
                auto effectiveStart = found.getStart() + pattern->getPreSequenceLength();
                auto mark = mainStart->add(effectiveStart);
                AddressMatch<Pattern> addressMatch(pattern, effectiveStart, found.getLength(), mark);
                processMatch(program, addressMatch, pattern->getMatchActions());
            }
            processed += count;
            // The original implementation increments by the whole range length per chunk.
            monitor.incrementProgress(range.getLength());
        }
    }

public:
    /// Construct an action-bearing search over one prebuilt pattern state machine.
    /// @param searchName Human-readable operation label for progress reporting.
    /// @param searcher Reusable state machine; null is rejected.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/MemoryBytePatternSearcher.java
    MemoryBytePatternSearcher(std::string searchName, std::shared_ptr<BulkPatternSearcher<Pattern>> searcher)
        : searchName_(std::move(searchName)), searcher_(std::move(searcher)) {
        if (!searcher_) throw std::invalid_argument("Null bulk pattern searcher");
    }

    /// Restrict matching to executable memory blocks when requested.
    /// @param executableOnly True to intersect the supplied set with executable memory.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/MemoryBytePatternSearcher.java
    void setSearchExecutableOnly(bool executableOnly) { executableOnly_ = executableOnly; }

    /// Search initialized memory in the supplied set and invoke matched action sequences.
    /// @param program Program whose memory is scanned.
    /// @param searchSet Address subset defining legal pattern marks.
    /// @param monitor Cancellation and progress sink.
    /// @return No value; cancellation ends the scan after preserving earlier mutations.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/MemoryBytePatternSearcher.java
    void search(ghidra::program::model::listing::Program& program,
        ghidra::program::model::address::AddressSetView const& searchSet,
        ghidra::util::task::TaskMonitor& monitor) {
        using namespace ghidra::program::model::address;
        auto permitted = AddressSet(searchSet).intersect(program.getMemory().getAllInitializedAddressSet());
        if (executableOnly_) permitted = permitted.intersect(program.getMemory().getExecuteSet());
        monitor.setMessage(searchName_ + " Search");
        monitor.initialize(permitted.getNumAddresses());
        for (auto const& block : program.getMemory().getBlocks()) {
            monitor.checkCancelled();
            auto blockRanges = permitted.intersectRange(block->getStart(), block->getEnd()).getAddressRanges();
            while (blockRanges.hasNext()) searchRange(program, *block, *blockRanges.next(), monitor);
        }
    }

    /// Hook called immediately before each accepted pattern action sequence.
    /// @param actions Ordered actions stored on the matched pattern.
    /// @param address Official mark address.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/MemoryBytePatternSearcher.java
    virtual void preMatchApply(std::vector<std::shared_ptr<MatchAction>> const& actions,
        ghidra::program::model::address::AddressPtr const& address) { static_cast<void>(actions); static_cast<void>(address); }

    /// Hook called after accepted pattern actions, including when that list is empty.
    /// @param actions Ordered actions stored on the matched pattern.
    /// @param address Official mark address.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/MemoryBytePatternSearcher.java
    virtual void postMatchApply(std::vector<std::shared_ptr<MatchAction>> const& actions,
        ghidra::program::model::address::AddressPtr const& address) { static_cast<void>(actions); static_cast<void>(address); }
};
}
